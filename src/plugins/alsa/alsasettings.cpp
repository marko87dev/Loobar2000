/*
 * Fooyin
 * Copyright © 2024, Luke Taylor <luket@pm.me>
 *
 * Fooyin is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * Fooyin is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with Fooyin.  If not, see <http://www.gnu.org/licenses/>.
 *
 */

#include "alsasettings.h"

#include "alsaoutput.h"

#include <QCheckBox>
#include <QComboBox>
#include <QDialogButtonBox>
#include <QGridLayout>
#include <QLabel>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSpinBox>

#include <algorithm>
#include <limits>

using namespace Qt::StringLiterals;

namespace Fooyin {
namespace {
QString deviceGroup(const QString& device)
{
    return u"ALSA/Devices/"_s + QString::fromLatin1(device.toUtf8().toHex()) + u'/';
}
} // namespace

AlsaDeviceSettings readAlsaDeviceSettings(const FySettings& settings, const QString& device)
{
    const auto group = deviceGroup(device);
    return {
        .bufferLength = std::clamp(
            settings.value(group + u"BufferLength"_s, settings.value(BufferLengthSetting, DefaultBufferLength)).toInt(),
            1, MaxDurationMs),
        .periodLength = std::clamp(
            settings.value(group + u"PeriodLength"_s, settings.value(PeriodLengthSetting, DefaultPeriodLength)).toInt(),
            1, MaxDurationMs),
        .sampleRate      = std::max(0, settings.value(group + u"SampleRate"_s, 0).toInt()),
        .channels        = std::clamp(settings.value(group + u"Channels"_s, 0).toInt(), 0, AudioFormat::MaxChannels),
        .allowResampling = settings.value(group + u"AllowResampling"_s, true).toBool(),
        .exact           = settings.value(group + u"Exact"_s, false).toBool(),
    };
}

AlsaSettings::AlsaSettings(QWidget* parent)
    : QDialog{parent}
    , m_devices{new QComboBox(this)}
    , m_bufferLength{new QSpinBox(this)}
    , m_periodLength{new QSpinBox(this)}
    , m_sampleRate{new QSpinBox(this)}
    , m_channels{new QSpinBox(this)}
    , m_allowResampling{new QCheckBox(tr("Allow ALSA resampling"), this)}
    , m_exact{new QCheckBox(tr("Require exact hardware format"), this)}
    , m_capabilities{new QPlainTextEdit(this)}
{
    setWindowTitle(tr("ALSA Settings"));

    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    QObject::connect(buttons, &QDialogButtonBox::accepted, this, &AlsaSettings::accept);
    QObject::connect(buttons, &QDialogButtonBox::rejected, this, &AlsaSettings::reject);

    auto* bufferLabel = new QLabel(tr("Buffer length") + ":"_L1, this);
    auto* periodLabel = new QLabel(tr("Period length") + ":"_L1, this);

    Alsa::AlsaOutput backend;
    for(const auto& device : backend.getAllDevices(true)) {
        if(!device.name.endsWith(Alsa::ExclusiveSuffix)) {
            m_devices->addItem(device.desc, device.name);
        }
    }
    if(m_devices->findData(u"default"_s) < 0) {
        m_devices->addItem(tr("Default device"), u"default"_s);
    }

    m_bufferLength->setRange(1, MaxDurationMs);
    m_bufferLength->setObjectName(u"alsaBufferLength"_s);
    m_bufferLength->setSuffix(u" ms"_s);
    m_periodLength->setRange(1, MaxDurationMs);
    m_periodLength->setObjectName(u"alsaPeriodLength"_s);
    m_periodLength->setSuffix(u" ms"_s);
    m_sampleRate->setRange(0, std::numeric_limits<int>::max());
    m_sampleRate->setObjectName(u"alsaSampleRate"_s);
    m_sampleRate->setSpecialValueText(tr("Follow the audio stream"));
    m_sampleRate->setSuffix(u" Hz"_s);
    m_channels->setRange(0, AudioFormat::MaxChannels);
    m_channels->setObjectName(u"alsaChannels"_s);
    m_channels->setSpecialValueText(tr("Follow the audio stream"));
    m_channels->setToolTip(tr("The DSP chain must produce the chosen channel count."));
    m_exact->setToolTip(tr("Use a hardware PCM device and reject incompatible sample formats, rates or channels."));
    m_capabilities->setReadOnly(true);
    m_capabilities->setObjectName(u"alsaCapabilities"_s);
    m_exact->setObjectName(u"alsaExact"_s);
    m_allowResampling->setObjectName(u"alsaAllowResampling"_s);
    m_capabilities->setMinimumSize(420, 105);
    auto* probe = new QPushButton(tr("Check device capabilities"), this);
    probe->setObjectName(u"alsaProbe"_s);
    connect(probe, &QPushButton::clicked, this, &AlsaSettings::probeDevice);
    connect(m_exact, &QCheckBox::toggled, m_allowResampling, &QCheckBox::setDisabled);
    connect(m_sampleRate, &QSpinBox::valueChanged, m_capabilities, &QPlainTextEdit::clear);
    connect(m_channels, &QSpinBox::valueChanged, m_capabilities, &QPlainTextEdit::clear);
    connect(m_allowResampling, &QCheckBox::toggled, m_capabilities, &QPlainTextEdit::clear);
    connect(m_exact, &QCheckBox::toggled, m_capabilities, &QPlainTextEdit::clear);

    auto* layout = new QGridLayout(this);

    int row{0};
    layout->addWidget(new QLabel(tr("Device"), this), row, 0);
    layout->addWidget(m_devices, row++, 1);
    layout->addWidget(new QLabel(tr("Sample rate"), this), row, 0);
    layout->addWidget(m_sampleRate, row++, 1);
    layout->addWidget(new QLabel(tr("Channels"), this), row, 0);
    layout->addWidget(m_channels, row++, 1);
    layout->addWidget(bufferLabel, row, 0);
    layout->addWidget(m_bufferLength, row++, 1);
    layout->addWidget(periodLabel, row, 0);
    layout->addWidget(m_periodLength, row++, 1);
    layout->addWidget(m_allowResampling, row++, 0, 1, 2);
    layout->addWidget(m_exact, row++, 0, 1, 2);
    layout->addWidget(probe, row++, 0, 1, 2);
    layout->addWidget(m_capabilities, row++, 0, 1, 2);
    layout->addWidget(buttons, row, 0, 1, 2, Qt::AlignBottom);

    const auto selectedOutput = m_settings.value(u"Engine/AudioOutput"_s).toString();
    auto preferred            = selectedOutput.startsWith(u"ALSA|"_s) ? selectedOutput.mid(5) : u"default"_s;
    if(preferred.endsWith(Alsa::ExclusiveSuffix)) {
        preferred.chop(Alsa::ExclusiveSuffix.size());
    }
    if(!preferred.isEmpty() && m_devices->findData(preferred) < 0) {
        m_devices->addItem(preferred, preferred);
    }
    m_devices->setCurrentIndex(std::max(0, m_devices->findData(preferred)));
    loadDevice(m_devices->currentData().toString());
    connect(m_devices, &QComboBox::currentIndexChanged, this, [this] {
        rememberDevice();
        loadDevice(m_devices->currentData().toString());
    });
}

void AlsaSettings::accept()
{
    rememberDevice();
    for(auto edit = m_edits.cbegin(); edit != m_edits.cend(); ++edit) {
        const auto group   = deviceGroup(edit.key());
        const auto& device = edit.value();
        m_settings.setValue(group + u"BufferLength"_s, device.bufferLength);
        m_settings.setValue(group + u"PeriodLength"_s, device.periodLength);
        m_settings.setValue(group + u"SampleRate"_s, device.sampleRate);
        m_settings.setValue(group + u"Channels"_s, device.channels);
        m_settings.setValue(group + u"AllowResampling"_s, device.allowResampling);
        m_settings.setValue(group + u"Exact"_s, device.exact);
    }
    done(Accepted);
}

void AlsaSettings::rememberDevice()
{
    if(m_device.isEmpty()) {
        return;
    }
    const AlsaDeviceSettings config{
        .bufferLength    = m_bufferLength->value(),
        .periodLength    = m_periodLength->value(),
        .sampleRate      = m_sampleRate->value(),
        .channels        = m_channels->value(),
        .allowResampling = m_allowResampling->isChecked(),
        .exact           = m_exact->isChecked(),
    };
    if(config == readAlsaDeviceSettings(m_settings, m_device)) {
        m_edits.remove(m_device);
    }
    else {
        m_edits.insert(m_device, config);
    }
}

void AlsaSettings::loadDevice(const QString& device)
{
    m_device          = device;
    const auto config = m_edits.value(device, readAlsaDeviceSettings(m_settings, device));
    m_bufferLength->setValue(config.bufferLength);
    m_periodLength->setValue(config.periodLength);
    m_sampleRate->setValue(config.sampleRate);
    m_channels->setValue(config.channels);
    m_allowResampling->setChecked(config.allowResampling);
    m_exact->setChecked(config.exact);
    m_capabilities->clear();
}

void AlsaSettings::probeDevice()
{
    m_capabilities->setPlainText(Alsa::AlsaOutput::probeDevice(m_device, m_sampleRate->value(), m_channels->value(),
                                                               m_exact->isChecked(), m_allowResampling->isChecked()));
}
} // namespace Fooyin
