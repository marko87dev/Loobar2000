// SPDX-License-Identifier: GPL-3.0-or-later

#include <core/engine/dsp/dspplugin.h>
#include <gui/plugins/dspguiplugin.h>

#include <bs2b/bs2b.h>

#include <QApplication>
#include <QComboBox>
#include <QPluginLoader>

#include <algorithm>
#include <array>
#include <cmath>
#include <memory>

namespace {
bool sameSample(double actual, double expected)
{
    return std::abs(actual - expected) < 1e-12;
}
} // namespace

int main(int argc, char** argv)
{
    const QApplication app{argc, argv};
    const auto arguments = app.arguments();
    if(arguments.size() != 2) {
        return 1;
    }

    QPluginLoader library{arguments.at(1)};
    auto* instance     = library.instance();
    const auto* plugin = qobject_cast<Fooyin::DspPlugin*>(instance);
    const auto* gui    = qobject_cast<Fooyin::DspGuiPlugin*>(instance);
    if(!plugin || !gui) {
        qCritical().noquote() << library.errorString();
        return 2;
    }

    auto dsp             = plugin->dspCreators().at(0).factory();
    const auto providers = gui->settingsProviders();
    auto dialog          = std::unique_ptr<Fooyin::DspSettingsDialog>{providers.at(0)->createSettingsWidget(nullptr)};
    auto* presets        = dialog->findChild<QComboBox*>();
    if(!presets || dsp->id() != providers.at(0)->id()) {
        return 3;
    }
    presets->setCurrentIndex(2);
    presets->activated(2);
    const auto settings = dialog->saveSettings();
    if(!dsp->loadSettings(settings) || dsp->saveSettings() != settings || dsp->loadSettings("broken")) {
        return 4;
    }

    using namespace Fooyin;
    constexpr std::array<double, 8> Input{0.75, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0};
    for(int rate : {48000, 96000}) {
        const AudioFormat stereo{SampleFormat::F64, rate, 2};
        dsp->prepare(stereo);
        auto reference = std::unique_ptr<t_bs2bd, decltype(&bs2b_close)>{bs2b_open(), &bs2b_close};
        if(!reference) {
            return 5;
        }
        bs2b_set_srate(reference.get(), rate);
        bs2b_set_level(reference.get(), BS2B_JMEIER_CLEVEL);
        auto expected = Input;
        bs2b_cross_feed_d(reference.get(), expected.data(), 4);
        if(sameSample(expected.at(1), 0.0)) {
            return 6;
        }

        for(int repeat = 0; repeat < 2; ++repeat) {
            for(size_t offset : {0, 4}) {
                constexpr uint64_t Timestamp = 123456;
                ProcessingBufferList chunks;
                chunks.addChunk(ProcessingBuffer{std::span{Input}.subspan(offset, 4), stereo, Timestamp});
                dsp->process(chunks);
                const auto* chunk = chunks.item(0);
                if(chunk->frameCount() != 2 || chunk->startTimeNs() != Timestamp || chunk->format() != stereo
                   || !std::ranges::equal(chunk->constData(), std::span{expected}.subspan(offset, 4), sameSample)) {
                    return 7;
                }
            }
            dsp->reset();
        }
    }

    const AudioFormat mono{SampleFormat::F64, 48000, 1};
    dsp->prepare(mono);
    ProcessingBufferList chunks;
    chunks.addChunk(ProcessingBuffer{Input, mono, 0});
    dsp->process(chunks);
    return std::ranges::equal(chunks.item(0)->constData(), Input) ? 0 : 8;
}
