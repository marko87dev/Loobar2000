// SPDX-License-Identifier: GPL-3.0-or-later

#include <core/engine/outputplugin.h>

#include <QCoreApplication>
#include <QDebug>
#include <QPluginLoader>

int main(int argc, char** argv)
{
    const QCoreApplication app{argc, argv};
    if(app.arguments().size() != 2) {
        return 1;
    }

    QPluginLoader library{app.arguments().at(1)};
    const auto* plugin = qobject_cast<Fooyin::OutputPlugin*>(library.instance());
    if(!plugin) {
        qCritical().noquote() << library.errorString();
        return 2;
    }
    const auto output = plugin->creator()();
    const Fooyin::AudioFormat format{Fooyin::SampleFormat::S24In32, 48000, 2};
    for(const auto* device : {"default", "loobar2000-invalid-device"}) {
        output->setDevice(QString::fromLatin1(device));
        if(output->init(format) || output->initialised() || output->error().isEmpty()) {
            return 3;
        }
    }
    for(const auto& [uid, description] : output->getAllDevices(false)) {
        if(uid.isEmpty() || uid == QStringLiteral("default") || description.isEmpty()) {
            return 4;
        }
    }
    return 0;
}
