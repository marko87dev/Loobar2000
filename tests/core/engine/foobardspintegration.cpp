// SPDX-License-Identifier: GPL-3.0-or-later

#include <core/engine/dsp/dspplugin.h>

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QPluginLoader>
#include <QStandardPaths>
#include <QTemporaryDir>

#include <algorithm>
#include <array>

int main(int argc, char** argv)
{
    const QCoreApplication app{argc, argv};
    const auto arguments = app.arguments();
    const bool utility = arguments.size() == 4 && arguments.at(3) == QStringLiteral("utility132");
    if(arguments.size() != 3 && !utility) {
        return 1;
    }

    QTemporaryDir profile;
    if(!profile.isValid()) {
        return 2;
    }
    QStandardPaths::setTestModeEnabled(true);
    qputenv("XDG_CONFIG_HOME", QFile::encodeName(profile.path()));
#ifdef Q_OS_LINUX
    const auto winePrefix = QFile::decodeName(qgetenv("LOOBAR2000_TEST_WINE_PREFIX"));
    if(!QDir{winePrefix}.isAbsolute() || !QFile::link(winePrefix, profile.filePath(QStringLiteral("foobar-dsp-wine")))) {
        return 2;
    }
#endif
    const QDir directory{profile.filePath(QStringLiteral("foobar-dsp-components"))};
    const auto file = QFileInfo{arguments.at(2)}.fileName();
    if(!QDir{}.mkpath(directory.absolutePath())
       || !QFile::copy(arguments.at(2), directory.filePath(file))) {
        return 3;
    }

    QPluginLoader library{arguments.at(1)};
    const auto* plugin = qobject_cast<Fooyin::DspPlugin*>(library.instance());
    if(!plugin) {
        qCritical().noquote() << library.errorString();
        return 4;
    }

    auto dsp = plugin->dspCreators().at(0).factory();
    using namespace Fooyin;
    const AudioFormat format{SampleFormat::F64, 48000, 2};
    constexpr std::array<double, 4> Input{0.25, -0.5, 0.75, -1.0};
    constexpr std::array<double, 4> Expected{0.125, -0.25, 0.375, -0.5};
    QJsonObject gain{{QStringLiteral("file"), file}, {QStringLiteral("entry"), 0}};
    if(utility) {
        // Utility DSP Array 1.3.2 exposes Gain / Scale at index 6.
        // Its default preset is an eight-byte little-endian double after the owner GUID.
        const auto halfGain = QByteArray::fromHex("9ca916178e5ef04f825027c928be959a000000000000e03f");
        gain[QStringLiteral("entry")] = 6;
        gain[QStringLiteral("preset")] = QString::fromLatin1(halfGain.toBase64());
    }

    const auto settings = QJsonDocument{gain}.toJson(QJsonDocument::Compact);
    if(dsp->loadSettings(R"({"file":"../foo_dsp_ref.dll","entry":0})") || !dsp->loadSettings(settings)) {
        return 5;
    }
    dsp->prepare(format);
    for(int block = 0; block < 2; ++block) {
        ProcessingBufferList chunks;
        chunks.addChunk(ProcessingBuffer{Input, format, 123});
        dsp->process(chunks);
        if(chunks.item(0)->startTimeNs() != 123 || chunks.item(0)->format() != format
           || !std::ranges::equal(chunks.item(0)->constData(), Expected)) {
            return 6;
        }
        dsp->reset();
    }

    if(!dsp->loadSettings(R"({"file":"missing.dll","entry":0})")) {
        return 7;
    }
    dsp->prepare(format);
    ProcessingBufferList chunks;
    chunks.addChunk(ProcessingBuffer{Input, format, 123});
    dsp->process(chunks);
    if(!std::ranges::equal(chunks.item(0)->constData(), Input)) {
        return 8;
    }

    if(utility) {
        // The same component's index 0 upmixes stereo to 5.1. The fixed-format bridge must bypass it.
        gain[QStringLiteral("entry")] = 0;
        gain.remove(QStringLiteral("preset"));
        if(!dsp->loadSettings(QJsonDocument{gain}.toJson(QJsonDocument::Compact))) {
            return 9;
        }
        dsp->prepare(format);
        dsp->process(chunks);
        if(chunks.item(0)->format() != format || !std::ranges::equal(chunks.item(0)->constData(), Input)) {
            return 10;
        }
    }
    return 0;
}
