// SPDX-License-Identifier: GPL-3.0-or-later

#include <core/engine/outputplugin.h>
#include <core/plugins/plugin.h>

#include <QCoreApplication>
#include <QDebug>
#include <QPluginLoader>
#include <QScopeGuard>

int main(int argc, char** argv)
{
    const QCoreApplication app{argc, argv};
    if(app.arguments().size() != 3) {
        return 1;
    }

    QPluginLoader directLibrary{app.arguments().at(1)};
    auto* instance      = directLibrary.instance();
    const auto* direct  = qobject_cast<Fooyin::MultipleOutputPlugin*>(instance);
    auto* lifecycle     = qobject_cast<Fooyin::Plugin*>(instance);
    const auto shutdown = qScopeGuard([lifecycle] {
        if(lifecycle) {
            lifecycle->shutdown();
        }
    });
    QPluginLoader wasapiLibrary{app.arguments().at(2)};
    const auto* wasapi = qobject_cast<Fooyin::OutputPlugin*>(wasapiLibrary.instance());
    if(!direct || !lifecycle || !wasapi) {
        qCritical().noquote() << directLibrary.errorString() << wasapiLibrary.errorString();
        return 2;
    }

    const auto outputs = direct->outputs();
    if(outputs.size() != 2 || outputs[0].first != QStringLiteral("Windows ASIO")
       || outputs[1].first != QStringLiteral("Windows Kernel Streaming")
       || wasapi->name() != QStringLiteral("WASAPI")) {
        return 3;
    }
    const Fooyin::AudioFormat format{Fooyin::SampleFormat::S24In32, 48000, 2};
    for(const auto& [name, create] : outputs) {
        qInfo().noquote() << "Checking" << name;
        const auto output = create();
        output->setDevice(QStringLiteral("default"));
        if(output->init(format) || output->initialised() || output->error().isEmpty()) {
            return 4;
        }
        output->setDevice(QStringLiteral("loobar2000-invalid-device"));
        if(output->init(format) || output->initialised() || output->error().isEmpty()) {
            return 5;
        }
        const auto devices = output->getAllDevices(false);
        for(const auto& [id, description] : devices) {
            if(id.isEmpty() || description.isEmpty() || id == QStringLiteral("default")) {
                return 6;
            }
        }
        qInfo().noquote() << name << "devices:" << devices.size();
    }
    return 0;
}
