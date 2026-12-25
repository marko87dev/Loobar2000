// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <core/engine/dsp/dspplugin.h>
#include <core/plugins/plugin.h>
#include <gui/plugins/dspguiplugin.h>

namespace Fooyin {
class FoobarDspPlugin : public QObject,
                        public Plugin,
                        public DspPlugin,
                        public DspGuiPlugin
{
    Q_OBJECT
    Q_PLUGIN_METADATA(IID FOOYIN_PLUGIN_IID FILE "foobardsp.json")
    Q_INTERFACES(Fooyin::Plugin Fooyin::DspPlugin Fooyin::DspGuiPlugin)

public:
    [[nodiscard]] std::vector<DspNode::Entry> dspCreators() const override;
    [[nodiscard]] std::vector<std::unique_ptr<DspSettingsProvider>> settingsProviders() const override;
};
} // namespace Fooyin
