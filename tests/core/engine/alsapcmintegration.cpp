// SPDX-License-Identifier: GPL-3.0-or-later

#include <core/engine/audiooutput.h>
#include <core/engine/outputplugin.h>

#include <QCoreApplication>
#include <QFile>
#include <QPluginLoader>
#include <QStandardPaths>
#include <QTemporaryDir>

#include <array>
#include <limits>

int main(int argc, char** argv)
{
    const QCoreApplication app{argc, argv};
    if(app.arguments().size() != 2) {
        return 1;
    }
    QTemporaryDir directory;
    if(!directory.isValid()) {
        return 2;
    }
    QStandardPaths::setTestModeEnabled(true);
    qputenv("XDG_CONFIG_HOME", QFile::encodeName(directory.path()));

    const auto capturePath = directory.filePath(QStringLiteral("capture.raw"));
    QFile configuration{directory.filePath(QStringLiteral("asound.conf"))};
    QByteArray contents{R"(pcm.test_capture { type file slave.pcm { type null } file "@CAPTURE@" format "raw" })"};
    contents.replace("@CAPTURE@", QFile::encodeName(capturePath));
    if(!configuration.open(QIODevice::WriteOnly) || configuration.write(contents) != contents.size()) {
        return 3;
    }
    configuration.close();
    qputenv("ALSA_CONFIG_PATH", QFile::encodeName(configuration.fileName()));

    QPluginLoader library{app.arguments().at(1)};
    const auto* plugin = qobject_cast<Fooyin::OutputPlugin*>(library.instance());
    if(!plugin) {
        qCritical().noquote() << library.errorString();
        return 4;
    }

    auto output = plugin->creator()();
    output->setDevice(QStringLiteral("test_capture"));
    const Fooyin::AudioFormat format{Fooyin::SampleFormat::S24In32, 96000, 2};
    if(!output->init(format) || output->format() != format) {
        qCritical().noquote() << output->error();
        return 5;
    }
    constexpr std::array<int32_t, 4> samples{std::numeric_limits<int32_t>::min(), 2147483392, 256, -256};
    if(output->write(std::as_bytes(std::span{samples}), 2) != 2) {
        return 6;
    }
    output->start();
    output->drain();
    output->uninit();

    QFile capture{capturePath};
    if(!capture.open(QIODevice::ReadOnly)) {
        return 7;
    }
    constexpr std::array<int32_t, 4> expected{-8388608, 8388607, 1, -1};
    const auto data = capture.readAll();
    const QByteArray expectedBytes{reinterpret_cast<const char*>(expected.data()), sizeof(expected)};
    return data == expectedBytes ? 0 : 8;
}
