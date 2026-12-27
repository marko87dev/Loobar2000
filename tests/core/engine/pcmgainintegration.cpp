// SPDX-License-Identifier: GPL-3.0-or-later

#include <core/engine/dsp/dspplugin.h>

#include <QCoreApplication>
#include <QPluginLoader>

#include <algorithm>
#include <array>

int main(int argc, char** argv)
{
    const QCoreApplication app{argc, argv};
    if(app.arguments().size() != 2) {
        return 1;
    }

    QPluginLoader library{app.arguments().at(1)};
    const auto* plugin = qobject_cast<Fooyin::DspPlugin*>(library.instance());
    if(!plugin || plugin->dspCreators().size() != 1) {
        return 2;
    }
    const auto node = plugin->dspCreators().front().factory();
    if(!node || !node->loadSettings("0") || node->loadSettings("NaN") || node->loadSettings("13")) {
        return 3;
    }

    using namespace Fooyin;
    const AudioFormat format{SampleFormat::F64, 96000, 2};
    constexpr std::array<double, 4> Input{0.25, -0.5, 0, 0.125};
    ProcessingBufferList pcm;
    pcm.addChunk(ProcessingBuffer{Input, format, 123});
    node->prepare(format);
    node->process(pcm);
    if(!std::ranges::equal(pcm.item(0)->constData(), Input)) {
        return 4;
    }
    if(!node->loadSettings("-20") || node->saveSettings() != QByteArray{"-20"}) {
        return 5;
    }
    node->process(pcm);
    auto expected = Input;
    std::ranges::transform(expected, expected.begin(), [](double sample) { return sample * 0.1; });
    const auto* result = pcm.item(0);
    if(result->format() != format || result->frameCount() != 2 || result->startTimeNs() != 123
       || !std::ranges::equal(result->constData(), expected)) {
        return 6;
    }
    return 0;
}
