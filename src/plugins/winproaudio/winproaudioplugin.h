// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <core/engine/outputplugin.h>
#include <core/plugins/plugin.h>

namespace Fooyin::WindowsAudio {
class Runtime;

class WindowsAudioPlugin : public QObject,
                           public Plugin,
                           public MultipleOutputPlugin
{
    Q_OBJECT
    Q_PLUGIN_METADATA(IID FOOYIN_PLUGIN_IID FILE "winproaudio.json")
    Q_INTERFACES(Fooyin::Plugin Fooyin::MultipleOutputPlugin)

public:
    WindowsAudioPlugin();
    ~WindowsAudioPlugin() override;
    void shutdown() override;
    [[nodiscard]] std::vector<std::pair<QString, OutputCreator>> outputs() const override;

private:
    std::shared_ptr<Runtime> m_runtime;
};
} // namespace Fooyin::WindowsAudio
