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

#pragma once

#include <core/coresettings.h>

#include <QDialog>
#include <QMap>

#include <limits>

class QCheckBox;
class QComboBox;
class QPlainTextEdit;
class QSpinBox;

namespace Fooyin {
constexpr auto BufferLengthSetting = "ALSA/BufferLength";
constexpr auto DefaultBufferLength = 200;
constexpr auto PeriodLengthSetting = "ALSA/PeriodLength";
constexpr auto DefaultPeriodLength = 40;
// ALSA expresses these durations as unsigned microseconds.
constexpr auto MaxDurationMs = static_cast<int>(std::numeric_limits<unsigned int>::max() / 1000U);

struct AlsaDeviceSettings
{
    int bufferLength{DefaultBufferLength};
    int periodLength{DefaultPeriodLength};
    int sampleRate{0};
    int channels{0};
    bool allowResampling{true};
    bool exact{false};
    bool operator==(const AlsaDeviceSettings&) const = default;
};

[[nodiscard]] AlsaDeviceSettings readAlsaDeviceSettings(const FySettings& settings, const QString& device);

class AlsaSettings : public QDialog
{
    Q_OBJECT

public:
    explicit AlsaSettings(QWidget* parent = nullptr);

    void accept() override;

private:
    void rememberDevice();
    void loadDevice(const QString& device);
    void probeDevice();

    FySettings m_settings;
    QMap<QString, AlsaDeviceSettings> m_edits;
    QString m_device;
    QComboBox* m_devices;
    QSpinBox* m_bufferLength;
    QSpinBox* m_periodLength;
    QSpinBox* m_sampleRate;
    QSpinBox* m_channels;
    QCheckBox* m_allowResampling;
    QCheckBox* m_exact;
    QPlainTextEdit* m_capabilities;
};
} // namespace Fooyin
