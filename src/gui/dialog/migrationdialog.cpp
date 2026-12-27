// SPDX-License-Identifier: GPL-3.0-or-later

#include "migrationdialog.h"

#include "internalguisettings.h"

#include <core/application.h>
#include <core/engine/audioloader.h>
#include <core/playlist/playlisthandler.h>
#include <core/playlist/playlistloader.h>
#include <core/playlist/playlistparser.h>
#include <core/scripting/scriptregistry.h>
#include <core/scripting/scripttypes.h>
#include <utils/settings/settingsmanager.h>

#include <QBuffer>
#include <QDialog>
#include <QDialogButtonBox>
#include <QDir>
#include <QFileDialog>
#include <QFileInfo>
#include <QFormLayout>
#include <QFutureWatcher>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QRegularExpression>
#include <QSet>
#include <QtConcurrentRun>

#include <atomic>

using namespace Qt::StringLiterals;

namespace Fooyin {
namespace {
struct ImportedPlaylist
{
    QString file;
    TrackList tracks;
    QStringList problems;
};

class MigrationDialog : public QDialog
{
    Q_OBJECT

public:
    MigrationDialog(Application* core, QWidget* parent);
    ~MigrationDialog() override;

private:
    void preview();
    Q_INVOKABLE void previewFiles(const QStringList& paths);
    void showPreview();
    void import();
    void undo();
    QStringList unsupportedFunctions() const;

    Application* m_core;
    QLineEdit* m_oldRoot;
    QLineEdit* m_newRoot;
    QPlainTextEdit* m_script;
    QPlainTextEdit* m_report;
    QPushButton* m_preview;
    QPushButton* m_apply;
    QPushButton* m_undo;
    QFutureWatcher<std::vector<ImportedPlaylist>> m_pending;
    std::atomic_bool m_cancelled{false};
    std::vector<ImportedPlaylist> m_plan;
    std::vector<UId> m_created;
};

QString mappedPath(QString path, const QString& oldRoot, const QString& newRoot)
{
    if(oldRoot.isEmpty() || newRoot.isEmpty()) {
        return path;
    }
    const auto normal      = QString{path}.replace(u'\\', u'/');
    const bool windowsPath = oldRoot.startsWith(u"//") || (oldRoot.size() >= 2 && oldRoot[1] == u':');
    const auto sensitivity = windowsPath ? Qt::CaseInsensitive : Qt::CaseSensitive;
    if(normal.startsWith(oldRoot + u'/', sensitivity)) {
        return newRoot + normal.mid(oldRoot.size());
    }
    return path;
}

QByteArray mappedPlaylist(QFile& file, const QString& extension, const QString& oldRoot, const QString& newRoot)
{
    if(oldRoot.isEmpty() || newRoot.isEmpty()) {
        return file.readAll();
    }
    static const QRegularExpression cueFile{u"^(\\s*FILE\\s+\"?)(.*?)(\"?\\s+\\w+\\s*)$"_s,
                                            QRegularExpression::CaseInsensitiveOption};
    static const QRegularExpression plsFile{u"^(File[0-9]+=)(.*)$"_s, QRegularExpression::CaseInsensitiveOption};
    auto content = QString::fromUtf8(PlaylistParser::toUtf8(&file)).split(u'\n');
    for(auto& line : content) {
        line = line.trimmed();
        if(extension == u"cue" || extension == u"pls") {
            const auto match = (extension == u"cue" ? cueFile : plsFile).match(line);
            if(match.hasMatch()) {
                line = match.captured(1) + mappedPath(match.captured(2), oldRoot, newRoot) + match.captured(3);
            }
        }
        else if(!line.startsWith(u'#')) {
            line = mappedPath(line, oldRoot, newRoot);
        }
    }
    return content.join(u'\n').toUtf8();
}

MigrationDialog::MigrationDialog(Application* core, QWidget* parent)
    : QDialog{parent}
    , m_core{core}
    , m_oldRoot{new QLineEdit(this)}
    , m_newRoot{new QLineEdit(this)}
    , m_script{new QPlainTextEdit(this)}
    , m_report{new QPlainTextEdit(this)}
    , m_preview{new QPushButton(tr("Choose playlists and preview…"), this)}
    , m_apply{new QPushButton(tr("Create new playlists"), this)}
    , m_undo{new QPushButton(tr("Undo this import"), this)}
{
    setWindowTitle(tr("Import from foobar2000"));
    setProperty("loobarDiagnosticDialog", true);
    setAttribute(Qt::WA_DeleteOnClose);
    resize(710, 490);
    m_script->setPlaceholderText(tr("Paste a Title Formatting script to check its functions."));
    m_report->setReadOnly(true);
    m_report->setPlainText(tr(
        "Export your playlists as M3U8, M3U, PLS or CUE. Use the optional path fields when moving between computers."));
    m_apply->setEnabled(false);
    m_undo->setEnabled(false);
    auto* layout = new QFormLayout(this);
    layout->addRow(tr("Old path prefix"), m_oldRoot);
    layout->addRow(tr("New path prefix"), m_newRoot);
    layout->addRow(tr("Title Formatting"), m_script);
    auto* useTitle = new QPushButton(tr("Use script for the window title"), this);
    layout->addRow(useTitle);
    layout->addRow(m_preview);
    layout->addRow(m_report);
    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Close, this);
    buttons->addButton(m_apply, QDialogButtonBox::ActionRole);
    buttons->addButton(m_undo, QDialogButtonBox::ActionRole);
    layout->addRow(buttons);
    connect(m_preview, &QPushButton::clicked, this, &MigrationDialog::preview);
    connect(m_apply, &QPushButton::clicked, this, &MigrationDialog::import);
    connect(m_undo, &QPushButton::clicked, this, &MigrationDialog::undo);
    useTitle->setEnabled(false);
    connect(m_script, &QPlainTextEdit::textChanged, this, [this, useTitle]() {
        useTitle->setEnabled(!m_script->toPlainText().trimmed().isEmpty() && unsupportedFunctions().isEmpty());
    });
    connect(useTitle, &QPushButton::clicked, this, [this]() {
        m_core->settingsManager()->set<Settings::Gui::Internal::WindowTitleTrackScript>(m_script->toPlainText());
        m_report->appendPlainText(tr("The script is now used for the window title."));
    });
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::close);
    connect(&m_pending, &QFutureWatcher<std::vector<ImportedPlaylist>>::finished, this, &MigrationDialog::showPreview);
    for(auto* field : {m_oldRoot, m_newRoot}) {
        connect(field, &QLineEdit::textChanged, this, [this]() { m_apply->setEnabled(false); });
    }
    connect(m_script, &QPlainTextEdit::textChanged, this, [this]() {
        if(!m_pending.isRunning() && m_plan.empty()) {
            const auto problems = unsupportedFunctions();
            m_report->setPlainText(problems.empty() && !m_script->toPlainText().isEmpty()
                                       ? tr("All function names in the script were recognised.")
                                       : problems.join(u'\n'));
        }
    });
}

MigrationDialog::~MigrationDialog()
{
    m_cancelled.store(true);
    if(m_pending.isRunning()) {
        m_pending.waitForFinished();
    }
}

QStringList MigrationDialog::unsupportedFunctions() const
{
    static const QRegularExpression function{u"('[^']*')|\\$([a-zA-Z][a-zA-Z0-9_]*)\\("_s};
    QSet<QString> unknown;
    const auto script = m_script->toPlainText();
    auto tokens       = function.globalMatch(script);
    while(tokens.hasNext()) {
        const auto token = tokens.next();
        const auto name  = token.captured(2);
        if(!name.isEmpty() && ScriptRegistry::instance().resolveFunctionId(name.toLower()) == InvalidScriptFunctionId) {
            unknown.insert(u"$"_s + name);
        }
    }
    auto names = unknown.values();
    names.sort();
    if(!names.empty()) {
        return {tr("Unrecognised functions: %1").arg(names.join(u", "_s))};
    }
    return {};
}

void MigrationDialog::preview()
{
    previewFiles(QFileDialog::getOpenFileNames(this, windowTitle(), {},
                                               tr("Playlist exports (*.m3u *.m3u8 *.pls *.cue *.fpl)")));
}

void MigrationDialog::previewFiles(const QStringList& paths)
{
    if(paths.empty()) {
        return;
    }
    const auto cleanRoot = [](QString prefix) {
        prefix = prefix.trimmed().replace(u'\\', u'/');
        while(prefix.endsWith(u'/')) {
            prefix.chop(1);
        }
        return prefix;
    };
    const auto oldRoot = cleanRoot(m_oldRoot->text());
    const auto newRoot = cleanRoot(m_newRoot->text());
    if(oldRoot.isEmpty() != newRoot.isEmpty()) {
        m_report->setPlainText(tr("Fill both path prefixes or leave them both empty."));
        return;
    }
    m_report->setPlainText(tr("Reading playlist exports…"));
    m_preview->setEnabled(false);
    m_apply->setEnabled(false);
    m_oldRoot->setEnabled(false);
    m_newRoot->setEnabled(false);
    m_pending.setFuture(QtConcurrent::run(
        [this, paths, oldRoot, newRoot, playlists = m_core->playlistLoader(), audio = m_core->audioLoader()]() {
            std::vector<ImportedPlaylist> result;
            for(const auto& path : paths) {
                if(m_cancelled.load()) {
                    break;
                }
                ImportedPlaylist entry{.file = path};
                const QFileInfo info{path};
                const auto extension = info.suffix().toLower();
                auto* parser         = playlists->parserForExtension(extension);
                QFile file{path};
                if(extension == u"fpl" || !parser) {
                    entry.problems.push_back(tr("Export this playlist as M3U8 in foobar2000 first."));
                }
                else if(!file.open(QIODevice::ReadOnly)) {
                    entry.problems.push_back(file.errorString());
                }
                else {
                    auto content = mappedPlaylist(file, extension, oldRoot, newRoot);
                    QBuffer input{&content};
                    input.open(QIODevice::ReadOnly);
                    PlaylistParser::ReadPlaylistEntry reader;
                    reader.readTrack = [this, &reader, &entry, &audio, &oldRoot, &newRoot](const Track& original) {
                        if(m_cancelled.load()) {
                            reader.cancel = true;
                            return original;
                        }
                        auto track = original;
                        if(!track.isRemote()) {
                            track.setFilePath(mappedPath(track.filepath(), oldRoot, newRoot));
                        }
                        if(!track.isRemote() && QFileInfo::exists(track.filepath())) {
                            if(!audio->readTrackMetadata(track)) {
                                entry.problems.push_back(tr("Metadata unavailable: %1").arg(track.filepath()));
                            }
                            track.generateHash();
                        }
                        return track;
                    };
                    reader.canLoadTrack = [&audio](const Track& track) {
                        return track.isRemote()
                            || (QFileInfo::exists(track.filepath()) && audio->loadDecoderForTrack(track).decoder);
                    };
                    entry.tracks = parser->readPlaylist(&input, path, info.absoluteDir(), reader, false);
                    for(const auto& track : entry.tracks) {
                        if(!track.isRemote() && !QFileInfo::exists(track.filepath())) {
                            entry.problems.push_back(tr("File missing: %1").arg(track.filepath()));
                        }
                    }
                    if(entry.tracks.empty()) {
                        entry.problems.push_back(tr("No tracks could be read from this export."));
                    }
                }
                result.push_back(std::move(entry));
            }
            return result;
        }));
}

void MigrationDialog::showPreview()
{
    m_plan = m_pending.result();
    QStringList report;
    size_t count = 0;
    for(const auto& entry : m_plan) {
        count += entry.tracks.size();
        report.push_back(tr("%1 — %L2 track entries").arg(QFileInfo{entry.file}.fileName()).arg(entry.tracks.size()));
        report.append(entry.problems);
        report.push_back({});
    }
    report.append(unsupportedFunctions());
    m_report->setPlainText(report.join(u'\n'));
    m_preview->setEnabled(true);
    m_oldRoot->setEnabled(true);
    m_newRoot->setEnabled(true);
    m_apply->setEnabled(count > 0);
}

void MigrationDialog::import()
{
    auto* handler = m_core->playlistHandler();
    m_created.clear();
    for(const auto& entry : m_plan) {
        if(!entry.tracks.empty()) {
            const auto name = QFileInfo{entry.file}.completeBaseName();
            QString unique  = name;
            for(int number = 2; handler->playlistByName(unique); ++number) {
                unique = tr("%1 (%2)").arg(name).arg(number);
            }
            if(auto* playlist = handler->createPlaylist(unique, entry.tracks)) {
                m_created.push_back(playlist->id());
            }
        }
    }
    m_apply->setEnabled(false);
    m_undo->setEnabled(!m_created.empty());
    m_report->appendPlainText(tr("New playlists created: %L1").arg(m_created.size()));
}

void MigrationDialog::undo()
{
    for(const auto& id : m_created) {
        m_core->playlistHandler()->removePlaylist(id);
    }
    m_created.clear();
    m_undo->setEnabled(false);
    m_apply->setEnabled(false);
    m_report->appendPlainText(tr("The imported playlists were moved to the removed playlists list."));
}
} // namespace

void showMigrationDialog(Application* core, QWidget* parent)
{
    auto* dialog = new MigrationDialog(core, parent);
    dialog->setWindowModality(Qt::WindowModal);
    dialog->show();
}
} // namespace Fooyin

#include "migrationdialog.moc"
