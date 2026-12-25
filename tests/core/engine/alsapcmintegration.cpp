// SPDX-License-Identifier: GPL-3.0-or-later

#include <core/coresettings.h>
#include <core/engine/audiooutput.h>
#include <core/engine/outputplugin.h>
#include <gui/plugins/pluginconfigguiplugin.h>

#include <QApplication>
#include <QCheckBox>
#include <QFile>
#include <QPlainTextEdit>
#include <QPluginLoader>
#include <QPushButton>
#include <QSpinBox>
#include <QStandardPaths>
#include <QTemporaryDir>

#include <algorithm>
#include <array>
#include <limits>

namespace {
int checkExclusiveHardware(Fooyin::OutputPlugin& plugin, const QString& device)
{
    const auto selection = device + QStringLiteral("|exclusive");
    const Fooyin::AudioFormat format{Fooyin::SampleFormat::S16, 48000, 2};
    auto first = plugin.creator()();
    const auto devices = first->getAllDevices(false);
    if(std::ranges::none_of(devices, [&selection](const auto& entry) { return entry.name == selection; })) {
        qCritical().noquote() << "Exclusive entry missing for" << selection;
        return 18;
    }
    first->setDevice(selection);
    if(!first->init(format) || first->format() != format) {
        qCritical().noquote() << first->error();
        return 19;
    }

    auto second = plugin.creator()();
    second->setDevice(selection);
    if(second->init(format) || !second->error().contains(QStringLiteral("already in use"))) {
        qCritical().noquote() << second->error();
        return 20;
    }
    first->uninit();
    if(!second->init(format)) {
        qCritical().noquote() << second->error();
        return 21;
    }
    second->uninit();
    return 0;
}
} // namespace

int main(int argc, char** argv)
{
    const QApplication app{argc, argv};
    if(app.arguments().size() < 2 || app.arguments().size() > 3) {
        return 1;
    }
    QTemporaryDir directory;
    if(!directory.isValid()) {
        return 2;
    }
    QStandardPaths::setTestModeEnabled(true);
    qputenv("XDG_CONFIG_HOME", QFile::encodeName(directory.path()));

    if(app.arguments().size() == 3) {
        QPluginLoader library{app.arguments().at(1)};
        auto* plugin = qobject_cast<Fooyin::OutputPlugin*>(library.instance());
        if(!plugin) {
            qCritical().noquote() << library.errorString();
            return 4;
        }
        return checkExclusiveHardware(*plugin, app.arguments().at(2));
    }

    const auto capturePath = directory.filePath(QStringLiteral("capture.raw"));
    QFile configuration{directory.filePath(QStringLiteral("asound.conf"))};
    QByteArray contents{R"(pcm.test_capture { type file slave.pcm { type null } file "@CAPTURE@" format "raw" }
pcm.default { type null })"};
    contents.replace("@CAPTURE@", QFile::encodeName(capturePath));
    if(!configuration.open(QIODevice::WriteOnly) || configuration.write(contents) != contents.size()) {
        return 3;
    }
    configuration.close();
    qputenv("ALSA_CONFIG_PATH", QFile::encodeName(configuration.fileName()));

    QPluginLoader library{app.arguments().at(1)};
    auto* instance = library.instance();
    const auto* plugin = qobject_cast<Fooyin::OutputPlugin*>(instance);
    const auto* gui = qobject_cast<Fooyin::PluginConfigGuiPlugin*>(instance);
    if(!plugin || !gui) {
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
    if(data != expectedBytes) {
        return 8;
    }
    capture.close();

    Fooyin::FySettings preferences;
    preferences.setValue(QStringLiteral("Engine/AudioOutput"), QStringLiteral("ALSA|test_capture"));
    preferences.sync();
    auto provider = gui->settingsProvider();
    provider->showSettings(nullptr);
    auto* dialog = qobject_cast<QDialog*>(QApplication::activeWindow());
    if(!dialog) {
        const auto windows = QApplication::topLevelWidgets();
        for(auto* window : windows) {
            if((dialog = qobject_cast<QDialog*>(window))) {
                break;
            }
        }
    }
    if(!dialog) {
        return 9;
    }
    auto* sampleRate = dialog->findChild<QSpinBox*>(QStringLiteral("alsaSampleRate"));
    auto* channels = dialog->findChild<QSpinBox*>(QStringLiteral("alsaChannels"));
    auto* buffer = dialog->findChild<QSpinBox*>(QStringLiteral("alsaBufferLength"));
    auto* period = dialog->findChild<QSpinBox*>(QStringLiteral("alsaPeriodLength"));
    auto* allowResampling = dialog->findChild<QCheckBox*>(QStringLiteral("alsaAllowResampling"));
    auto* exact = dialog->findChild<QCheckBox*>(QStringLiteral("alsaExact"));
    auto* probe = dialog->findChild<QPushButton*>(QStringLiteral("alsaProbe"));
    auto* capabilities = dialog->findChild<QPlainTextEdit*>(QStringLiteral("alsaCapabilities"));
    if(!sampleRate || !channels || !buffer || !period || !allowResampling || !exact || !probe || !capabilities) {
        return 10;
    }
    sampleRate->setValue(48000);
    channels->setValue(2);
    buffer->setValue(80);
    period->setValue(20);
    allowResampling->setChecked(false);
    probe->click();
    if(!capabilities->toPlainText().contains(QStringLiteral("S24_LE: 48000"))) {
        qCritical().noquote() << capabilities->toPlainText();
        return 11;
    }
    dialog->accept();
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);

    if(!output->init(format) || output->format().sampleRate() != 48000 || output->bufferSize() != 3840) {
        qCritical().noquote() << output->error() << "buffer frames:" << output->bufferSize();
        return 12;
    }
    output->uninit();
    output->setDevice(QStringLiteral("default"));
    if(!output->init(format) || output->format().sampleRate() != 96000) {
        return 13;
    }
    output->uninit();

    const auto group = QStringLiteral("ALSA/Devices/") + QString::fromLatin1(QByteArray{"test_capture"}.toHex());
    preferences.setValue(group + QStringLiteral("/Channels"), 1);
    preferences.sync();
    output->setDevice(QStringLiteral("test_capture"));
    if(output->init(format) || output->error().isEmpty()) {
        return 14;
    }
    preferences.setValue(group + QStringLiteral("/Channels"), 2);
    preferences.setValue(group + QStringLiteral("/Exact"), true);
    preferences.sync();
    if(output->init(format) || !output->error().contains(QStringLiteral("direct ALSA hardware device"))) {
        return 15;
    }
    output->setDevice(QStringLiteral("test_capture|exclusive"));
    if(output->init(format) || !output->error().contains(QStringLiteral("Exclusive mode requires"))
       || output->device() != QStringLiteral("test_capture|exclusive")) {
        return 16;
    }
    output->setDevice(QStringLiteral("default"));
    if(!output->init(format)) {
        return 17;
    }
    output->uninit();
    return 0;
}
