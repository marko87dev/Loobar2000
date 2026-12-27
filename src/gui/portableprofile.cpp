// SPDX-License-Identifier: GPL-3.0-or-later

#include <gui/portableprofile.h>

#include "internalguisettings.h"

#include <core/coresettings.h>
#include <core/engine/enginecontroller.h>
#include <gui/guipaths.h>
#include <gui/layout/fylayout.h>
#include <gui/theme/fythemefile.h>
#include <utils/fypaths.h>

#include <QCoreApplication>
#include <QDataStream>
#include <QDir>
#include <QFileDialog>
#include <QInputDialog>
#include <QJsonDocument>
#include <QJsonObject>
#include <QMessageBox>
#include <QSaveFile>
#include <QtEndian>

#include <zlib.h>

using namespace Qt::StringLiterals;

namespace Fooyin::Gui {
namespace {
constexpr qint64 MaxProfileSize = 32 * 1024 * 1024;
constexpr auto Kind             = "loobar2000-portable-profile";

QString text(const char* source)
{
    return QCoreApplication::translate("PortableProfile", source);
}

QString pendingPath()
{
    return Utils::configPath() + u"/profile-pending.json"_s;
}

QString backupPath()
{
    return Utils::configPath() + u"/profile-rollback.json"_s;
}

QString transactionPath()
{
    return Utils::configPath() + u"/profile-transaction.json"_s;
}

bool allowedKey(const QString& key)
{
    static const QStringList keys{
        u"Theme/CustomTheme"_s,
        u"Interface/DarkMode"_s,
        u"Engine/AudioOutput"_s,
        u"Engine/OutputVolume"_s,
        u"Engine/OutputBitDepth"_s,
        u"Engine/OutputDither"_s,
        u"Engine/VolumeControlEnabled"_s,
        u"Engine/BufferLength"_s,
        u"Engine/GaplessPlayback"_s,
        u"DSP/ActiveChain"_s,
        u"DSP/ActivePreset"_s,
        u"DSP/ChainPresets"_s,
        u"Interface/WindowTitleTrackScript"_s,
    };
    return keys.contains(key) || key.startsWith(u"KeyboardShortcuts/") || key.startsWith(u"KeyboardShortcutTargets/")
        || key.startsWith(u"GlobalShortcuts/") || key.startsWith(u"GlobalShortcutTargets/");
}

bool skipValue(QDataStream& stream)
{
    quint32 length = 0;
    stream >> length;
    return stream.status() == QDataStream::Ok
        && (length == 0xffffffffU
            || (length <= stream.device()->bytesAvailable()
                && stream.skipRawData(static_cast<int>(length)) == static_cast<int>(length)));
}

bool validDspData(const QByteArray& data, bool presets)
{
    if(data.isEmpty()) {
        return true;
    }
    if(data.size() < 5) {
        return false;
    }
    const auto length = qFromBigEndian<quint32>(data.constData());
    if(length < 4 || length > 4 * 1024 * 1024) {
        return false;
    }
    QByteArray bytes(length, Qt::Uninitialized);
    uLongf decodedLength = length;
    if(uncompress(reinterpret_cast<Bytef*>(bytes.data()), &decodedLength,
                  reinterpret_cast<const Bytef*>(data.constData() + 4), static_cast<uLong>(data.size() - 4))
           != Z_OK
       || decodedLength != length) {
        return false;
    }
    QDataStream stream{bytes};
    stream.setVersion(QDataStream::Qt_6_0);
    const auto readChain = [&stream, presets]() {
        for(int scope = 0; scope < 2; ++scope) {
            quint32 count = 0;
            stream >> count;
            if(count > stream.device()->bytesAvailable() / (presets ? 22 : 18)) {
                return false;
            }
            for(quint32 index = 0; index < count; ++index) {
                if(!skipValue(stream) || (presets && !skipValue(stream)) || stream.skipRawData(10) != 10
                   || !skipValue(stream)) {
                    return false;
                }
            }
        }
        return stream.status() == QDataStream::Ok;
    };
    quint32 first = 0;
    stream >> first;
    if(!presets) {
        return first == 1 && readChain() && stream.atEnd();
    }
    if(first > stream.device()->bytesAvailable() / 20) {
        return false;
    }
    for(quint32 index = 0; index < first; ++index) {
        if(stream.skipRawData(8) != 8 || !skipValue(stream) || !readChain()) {
            return false;
        }
    }
    return stream.status() == QDataStream::Ok && stream.atEnd();
}

QJsonValue encode(const QString& key, const QVariant& value)
{
    if(!value.isValid()) {
        return QJsonValue::Null;
    }
    if(key == u"Theme/CustomTheme") {
        return QJsonDocument::fromJson(FyThemeFile::toJson(value.value<FyTheme>())).object();
    }
    if(key == u"DSP/ActiveChain" || key == u"DSP/ChainPresets") {
        return QString::fromLatin1(value.toByteArray().toBase64());
    }
    return QJsonValue::fromVariant(value);
}

QVariant decode(const QString& key, const QJsonValue& value)
{
    if(key == u"Theme/CustomTheme") {
        const auto theme = FyThemeFile::fromJson(QJsonDocument{value.toObject()}.toJson());
        return theme ? QVariant::fromValue(*theme) : QVariant{};
    }
    if(key == u"DSP/ActiveChain" || key == u"DSP/ChainPresets") {
        const auto bytes
            = QByteArray::fromBase64Encoding(value.toString().toLatin1(), QByteArray::AbortOnBase64DecodingErrors);
        return value.isString() && bytes && validDspData(bytes.decoded, key == u"DSP/ChainPresets")
                 ? QVariant{bytes.decoded}
                 : QVariant{};
    }
    return value.toVariant();
}

bool safeLayoutName(const QString& name)
{
    return name.endsWith(u".fyl", Qt::CaseInsensitive) && !name.startsWith(u'.') && !name.contains(u'/')
        && !name.contains(u'\\') && !name.contains(u':') && !QFileInfo{layoutsPath() + name}.isSymLink();
}

bool save(const QString& path, const QJsonObject& data)
{
    QSaveFile file{path};
    const auto json = QJsonDocument{data}.toJson();
    return json.size() <= MaxProfileSize && file.open(QIODevice::WriteOnly) && file.write(json) == json.size()
        && file.commit();
}

QJsonObject readProfile(const QString& path, bool internal)
{
    QFile file{path};
    if(!file.open(QIODevice::ReadOnly) || file.size() > MaxProfileSize) {
        return {};
    }
    const auto profile = QJsonDocument::fromJson(file.readAll()).object();
    if(profile.value(u"kind"_s).toString() != QLatin1String(Kind) || profile.value(u"version"_s).toInt() != 1
       || !profile.value(u"settings"_s).isObject() || !profile.value(u"layouts"_s).isObject()) {
        return {};
    }
    const auto settings = profile.value(u"settings"_s).toObject();
    for(auto it = settings.begin(); it != settings.end(); ++it) {
        if(!allowedKey(it.key()) || (it.value().isNull() && !internal)
           || (!it.value().isNull() && !decode(it.key(), it.value()).isValid())) {
            return {};
        }
    }
    const auto layouts = profile.value(u"layouts"_s).toObject();
    for(auto it = layouts.begin(); it != layouts.end(); ++it) {
        if(!safeLayoutName(it.key())
           || ((!it.value().isNull() || !internal)
               && !FyLayout{QJsonDocument{it.value().toObject()}.toJson()}.isValid())) {
            return {};
        }
    }
    return profile;
}

QJsonObject snapshot(const QJsonObject& targets = {})
{
    FySettings source;
    QJsonObject settings;
    const auto keys = targets.isEmpty() ? source.allKeys() : targets.value(u"settings"_s).toObject().keys();
    for(const auto& key : keys) {
        if(allowedKey(key)) {
            const auto value = encode(key, source.value(key));
            if(!targets.isEmpty() || !value.isNull()) {
                settings.insert(key, value);
            }
        }
    }
    QDir directory{layoutsPath()};
    QJsonObject layouts;
    const auto files = targets.isEmpty() ? directory.entryList({u"*.fyl"_s}, QDir::Files | QDir::NoSymLinks)
                                         : targets.value(u"layouts"_s).toObject().keys();
    for(const auto& name : files) {
        if(!safeLayoutName(name)) {
            continue;
        }
        QFile layout{directory.filePath(name)};
        if(layout.open(QIODevice::ReadOnly) && layout.size() <= MaxProfileSize) {
            const auto value = QJsonDocument::fromJson(layout.readAll()).object();
            if(FyLayout{QJsonDocument{value}.toJson()}.isValid()) {
                layouts.insert(name, value);
                continue;
            }
        }
        if(!targets.isEmpty()) {
            if(QFileInfo::exists(layout.fileName())) {
                return {};
            }
            layouts.insert(name, QJsonValue::Null);
        }
    }
    return {{u"kind"_s, QLatin1String(Kind)}, {u"version"_s, 1}, {u"settings"_s, settings}, {u"layouts"_s, layouts}};
}

bool applyProfile(const QJsonObject& profile)
{
    const auto layouts = profile.value(u"layouts"_s).toObject();
    for(auto it = layouts.begin(); it != layouts.end(); ++it) {
        const auto path = layoutsPath() + it.key();
        if(!safeLayoutName(it.key())) {
            return false;
        }
        if(it.value().isNull()) {
            if(QFileInfo::exists(path) && !QFile::remove(path)) {
                return false;
            }
        }
        else if(!save(path, it.value().toObject())) {
            return false;
        }
    }
    FySettings destination;
    destination.setAtomicSyncRequired(true);
    const auto settings = profile.value(u"settings"_s).toObject();
    for(auto it = settings.begin(); it != settings.end(); ++it) {
        if(it.value().isNull()) {
            destination.remove(it.key());
        }
        else {
            destination.setValue(it.key(), decode(it.key(), it.value()));
        }
    }
    destination.sync();
    return destination.status() == QSettings::NoError;
}

void stage(const QJsonObject& profile, QWidget* parent)
{
    const auto title = text("Portable profile");
    if(QFileInfo::exists(pendingPath()) && QFileInfo::exists(transactionPath())) {
        QMessageBox::warning(parent, title, text("Restart to finish recovering the pending profile first."));
        return;
    }
    if(QFileInfo::exists(transactionPath()) && !QFile::remove(transactionPath())) {
        QMessageBox::warning(parent, title, text("Could not save the pending profile."));
        return;
    }
    if(!save(pendingPath(), profile)) {
        QMessageBox::warning(parent, title, text("Could not save the pending profile."));
        return;
    }
    QMessageBox::information(parent, title, text("The profile is ready. Restart loobar2000 to apply it."));
}
} // namespace

void applyScheduledProfile()
{
    const auto path = pendingPath();
    if(!QFileInfo::exists(path)) {
        return;
    }
    qRegisterMetaType<FyTheme>("FyTheme");
    const auto pending      = readProfile(path, true);
    const auto recoveryPath = transactionPath();
    auto original           = readProfile(recoveryPath, true);
    if(original.isEmpty() && !pending.isEmpty()) {
        original = snapshot(pending);
        if(!original.isEmpty() && !save(recoveryPath, original)) {
            original = {};
        }
    }
    if(pending.isEmpty() || original.isEmpty()) {
        QMessageBox::warning(nullptr, text("Portable profile"),
                             text("The pending profile could not be validated or backed up."));
        return;
    }
    if(!applyProfile(pending) || !save(backupPath(), original)) {
        const bool restored = applyProfile(original);
        QMessageBox::warning(nullptr, text("Portable profile"),
                             restored ? text("Import failed. The previous profile was restored.")
                                      : text("Import failed. The recovery copy is kept for the next startup."));
        if(!restored) {
            return;
        }
    }
    if(QFile::remove(path)) {
        QFile::remove(recoveryPath);
    }
}

void exportPortableProfile(QWidget* parent)
{
    auto path = QFileDialog::getSaveFileName(parent, text("Export portable profile"), {},
                                             text("loobar2000 profiles (*.loobarprofile)"));
    if(path.isEmpty()) {
        return;
    }
    if(!path.endsWith(u".loobarprofile", Qt::CaseInsensitive)) {
        path += u".loobarprofile";
    }
    if(!save(path, snapshot())) {
        QMessageBox::warning(parent, text("Portable profile"), text("Could not export the profile."));
    }
}

void importPortableProfile(EngineController* engine, QWidget* parent)
{
    const auto path = QFileDialog::getOpenFileName(parent, text("Import portable profile"), {},
                                                   text("loobar2000 profiles (*.loobarprofile)"));
    if(path.isEmpty()) {
        return;
    }
    auto profile = readProfile(path, false);
    if(profile.isEmpty()) {
        QMessageBox::warning(parent, text("Portable profile"),
                             text("This profile is invalid or uses an unsupported version."));
        return;
    }
    auto settings           = profile.value(u"settings"_s).toObject();
    const auto sourceOutput = settings.take(u"Engine/AudioOutput"_s).toString();
    if(!sourceOutput.isEmpty()) {
        QStringList names{text("Keep current output")};
        QStringList addresses;
        for(const auto& backend : engine->getAllOutputs()) {
            for(const auto& device : engine->getOutputDevices(backend)) {
                addresses.push_back(backend + u'|' + device.name);
                names.push_back(u"%1 · %2 [%3]"_s.arg(backend, device.desc, device.name));
            }
        }
        bool confirmed  = false;
        const auto name = QInputDialog::getItem(parent, text("Match the audio output"),
                                                text("Output in the saved profile: %1").arg(sourceOutput), names, 0,
                                                false, &confirmed);
        if(!confirmed) {
            return;
        }
        const int index = names.indexOf(name);
        if(index > 0) {
            settings.insert(u"Engine/AudioOutput"_s, addresses.at(index - 1));
        }
    }
    profile.insert(u"settings"_s, settings);
    const auto summary = text("Apply %1 settings and %2 layouts after restarting? A recovery copy will be saved.")
                             .arg(settings.size())
                             .arg(profile.value(u"layouts"_s).toObject().size());
    if(QMessageBox::question(parent, text("Import portable profile"), summary) == QMessageBox::Yes) {
        stage(profile, parent);
    }
}

void restorePortableProfile(QWidget* parent)
{
    const auto backup = readProfile(backupPath(), true);
    if(backup.isEmpty()) {
        QMessageBox::information(parent, text("Portable profile"), text("There is no profile backup to restore."));
        return;
    }
    if(QMessageBox::question(parent, text("Portable profile"), text("Restore the previous profile after restarting?"))
       == QMessageBox::Yes) {
        stage(backup, parent);
    }
}
} // namespace Fooyin::Gui
