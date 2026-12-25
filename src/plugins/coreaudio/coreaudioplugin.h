// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <core/engine/outputplugin.h>
#include <core/plugins/plugin.h>

namespace Fooyin::CoreAudio {
class CoreAudioPlugin : public QObject,
                        public Plugin,
                        public OutputPlugin
{
    Q_OBJECT
    Q_PLUGIN_METADATA(IID FOOYIN_PLUGIN_IID FILE "coreaudio.json")
    Q_INTERFACES(Fooyin::Plugin Fooyin::OutputPlugin)

public:
    [[nodiscard]] QString name() const override;
    [[nodiscard]] OutputCreator creator() const override;
};
} // namespace Fooyin::CoreAudio
