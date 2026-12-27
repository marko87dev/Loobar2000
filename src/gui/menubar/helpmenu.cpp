/*
 * Fooyin
 * Copyright © 2023, Luke Taylor <luket@pm.me>
 *
 * Fooyin is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * Fooyin is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with Fooyin.  If not, see <http://www.gnu.org/licenses/>.
 *
 */

#include "helpmenu.h"

#include "dialog/aboutdialog.h"

#include <core/coresettings.h>
#include <gui/guiconstants.h>
#include <gui/iconloader.h>
#include <utils/actions/actioncontainer.h>
#include <utils/actions/actionmanager.h>
#include <utils/utils.h>

#include <QAction>
#include <QCoreApplication>
#include <QDateTime>
#include <QDesktopServices>
#include <QIcon>
#include <QJsonDocument>
#include <QJsonObject>
#include <QMainWindow>
#include <QMessageBox>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QPushButton>
#include <QRegularExpression>
#include <QTimer>
#include <QUrl>
#include <QVersionNumber>

#include <chrono>
#include <utility>

namespace {
constexpr auto AutoUpdatesKey       = "Updates/AutomaticCheck";
constexpr auto LastCheckKey         = "Updates/LastCheck";
constexpr auto LastNotificationKey  = "Updates/LastNotification";
constexpr auto CheckIntervalSeconds = 24 * 60 * 60;
constexpr auto MaxReleaseResponse   = 1024 * 1024;
} // namespace

namespace Fooyin {
HelpMenu::HelpMenu(ActionManager* actionManager, QObject* parent)
    : QObject{parent}
    , m_actionManager{actionManager}
    , m_aboutAction{new QAction(tr("&About"), this)}
    , m_updateNetwork{new QNetworkAccessManager(this)}
{
    auto* helpMenu = m_actionManager->actionContainer(Constants::Menus::Help);

    auto* quickStart = new QAction(tr("&Quick start"), this);
    quickStart->setStatusTip(tr("Open the quick start guide"));
    QObject::connect(quickStart, &QAction::triggered, this,
                     []() { QDesktopServices::openUrl(QString::fromLatin1(Constants::Urls::QuickStart)); });

    auto* scripting = new QAction(tr("&Scripting help"), this);
    scripting->setStatusTip(tr("Open the scripting documentation"));
    QObject::connect(scripting, &QAction::triggered, this,
                     []() { QDesktopServices::openUrl(QString::fromLatin1(Constants::Urls::Scripting)); });

    auto* searching = new QAction(tr("S&earching help"), this);
    searching->setStatusTip(tr("Open the search documentation"));
    QObject::connect(searching, &QAction::triggered, this,
                     []() { QDesktopServices::openUrl(QString::fromLatin1(Constants::Urls::Searching)); });

    auto* faq = new QAction(tr("&Frequently asked questions"), this);
    faq->setStatusTip(tr("Open the FAQ"));
    QObject::connect(faq, &QAction::triggered, this,
                     []() { QDesktopServices::openUrl(QString::fromLatin1(Constants::Urls::Faq)); });

    m_aboutAction->setIcon(Gui::applicationIcon());
    m_aboutAction->setStatusTip(tr("Open the about dialog"));
    QObject::connect(m_aboutAction, &QAction::triggered, this, &HelpMenu::showAboutDialog);

    helpMenu->addAction(quickStart);
    helpMenu->addAction(scripting);
    helpMenu->addAction(searching);
    helpMenu->addAction(faq);
    auto* checkUpdates = new QAction(tr("Check for updates"), this);
    connect(checkUpdates, &QAction::triggered, this, [this]() { checkForUpdates(true); });
    helpMenu->addAction(checkUpdates);

    auto* automaticUpdates = new QAction(tr("Automatically check for updates"), this);
    automaticUpdates->setCheckable(true);
    automaticUpdates->setChecked(FySettings{}.value(QLatin1String(AutoUpdatesKey), true).toBool());
    connect(automaticUpdates, &QAction::toggled, this, [this](bool enabled) {
        FySettings settings;
        settings.setValue(QLatin1String(AutoUpdatesKey), enabled);
        if(enabled) {
            checkForUpdates(false);
        }
    });
    helpMenu->addAction(automaticUpdates);
    helpMenu->addAction(m_aboutAction);

    auto* updateTimer = new QTimer(this);
    updateTimer->setInterval(std::chrono::hours{24});
    connect(updateTimer, &QTimer::timeout, this, [this]() { checkForUpdates(false); });
    updateTimer->start();
    QTimer::singleShot(std::chrono::seconds{15}, this, [this]() { checkForUpdates(false); });
}

void HelpMenu::checkForUpdates(bool manual)
{
    if(m_updateReply) {
        m_manualUpdateCheck = m_manualUpdateCheck || manual;
        return;
    }

    FySettings settings;
    const auto now       = QDateTime::currentSecsSinceEpoch();
    const auto lastCheck = settings.value(QLatin1String(LastCheckKey)).toLongLong();
    if(!manual
       && (!settings.value(QLatin1String(AutoUpdatesKey), true).toBool()
           || (lastCheck <= now && now - lastCheck < CheckIntervalSeconds))) {
        return;
    }

    settings.setValue(QLatin1String(LastCheckKey), now);
    m_manualUpdateCheck = manual;
    QNetworkRequest request{QUrl{QStringLiteral("https://api.github.com/repos/marko87dev/Loobar2000/releases/latest")}};
    request.setRawHeader("Accept", "application/vnd.github+json");
    request.setRawHeader("User-Agent", "loobar2000");
    request.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::ManualRedirectPolicy);
    request.setTransferTimeout(10000);
    m_updateReply = m_updateNetwork->get(request);
    m_updateReply->setReadBufferSize(MaxReleaseResponse);
    connect(m_updateReply, &QNetworkReply::readyRead, this, [this]() {
        if(m_updateReply->bytesAvailable() >= MaxReleaseResponse) {
            m_updateReply->abort();
        }
    });
    connect(m_updateReply, &QNetworkReply::finished, this, [this]() {
        auto* reply            = std::exchange(m_updateReply, nullptr);
        const bool manualCheck = std::exchange(m_manualUpdateCheck, false);
        const bool success     = reply->error() == QNetworkReply::NoError
                              && reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt() == 200;
        const auto release     = success ? QJsonDocument::fromJson(reply->readAll()).object() : QJsonObject{};
        reply->deleteLater();

        FySettings settings;
        if(!manualCheck && !settings.value(QLatin1String(AutoUpdatesKey), true).toBool()) {
            return;
        }

        const auto tag = release.value(QStringLiteral("tag_name")).toString();
        static const QRegularExpression stableTag{QStringLiteral(R"(^v([0-9]{1,6}\.[0-9]{1,6}(?:\.[0-9]{1,6})?)$)")};
        const auto match     = stableTag.match(tag);
        const auto version   = QVersionNumber::fromString(match.captured(1)).normalized();
        const auto installed = QVersionNumber::fromString(QCoreApplication::applicationVersion()).normalized();

        QString message;
        QUrl download;
        if(version.isNull() || installed.isNull() || release.value(QStringLiteral("draft")).toBool(true)
           || release.value(QStringLiteral("prerelease")).toBool(true)) {
            if(manualCheck) {
                message = tr("Could not check for updates. Please try again later.");
            }
        }
        else if(version <= installed) {
            if(manualCheck) {
                message = tr("You already have the latest version.");
            }
        }
        else if(manualCheck || settings.value(QLatin1String(LastNotificationKey)).toString() != tag) {
            settings.setValue(QLatin1String(LastNotificationKey), tag);
            message  = tr("loobar2000 %1 is available. You have version %2.")
                           .arg(match.captured(1), QCoreApplication::applicationVersion());
            download = QUrl{QStringLiteral("https://github.com/marko87dev/Loobar2000/releases/tag/") + tag};
        }

        if(message.isEmpty()) {
            return;
        }
        auto* dialog = new QMessageBox(QMessageBox::Information, tr("Software updates"), message, QMessageBox::Close,
                                       Utils::getMainWindow());
        dialog->setAttribute(Qt::WA_DeleteOnClose);
        dialog->setModal(manualCheck);
        if(!download.isEmpty()) {
            auto* openRelease = dialog->addButton(tr("Open release page"), QMessageBox::ActionRole);
            connect(openRelease, &QPushButton::clicked, dialog, [download]() { QDesktopServices::openUrl(download); });
        }
        dialog->show();
    });
}

void HelpMenu::refreshApplicationIcon()
{
    m_aboutAction->setIcon(Gui::applicationIcon());
    if(m_aboutDialog) {
        m_aboutDialog->refreshApplicationIcon();
    }
}

void HelpMenu::showAboutDialog()
{
    if(m_aboutDialog) {
        m_aboutDialog->show();
        m_aboutDialog->raise();
        m_aboutDialog->activateWindow();
        return;
    }

    m_aboutDialog = new AboutDialog(Utils::getMainWindow());
    m_aboutDialog->setAttribute(Qt::WA_DeleteOnClose);
    m_aboutDialog->show();
}
} // namespace Fooyin

#include "moc_helpmenu.cpp"
