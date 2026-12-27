/*
 * Fooyin
 * Copyright © 2023, Luke Taylor <luket@pm.me>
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

#include "alsaoutput.h"

#include <QVariant>

#include "alsasettings.h"

#include <utils/timeconstants.h>

#include <alsa/asoundlib.h>

#include <QCoreApplication>
#include <QDebug>
#include <QLoggingCategory>

#include <algorithm>
#include <bit>
#include <cerrno>
#include <cstring>
#include <limits>
#include <optional>
#include <ranges>
#include <utility>

Q_LOGGING_CATEGORY(ALSA, "fy.alsa")

using namespace Qt::StringLiterals;

namespace {
using ChannelPosition    = Fooyin::AudioFormat::ChannelPosition;
constexpr auto PackedS24 = std::endian::native == std::endian::little ? SND_PCM_FORMAT_S24_3LE : SND_PCM_FORMAT_S24_3BE;
constexpr std::array PcmFormats{
    std::pair{SND_PCM_FORMAT_U8, 8},       std::pair{SND_PCM_FORMAT_S16, 16},
    std::pair{SND_PCM_FORMAT_S24, 24},     std::pair{PackedS24, 24},
    std::pair{SND_PCM_FORMAT_FLOAT, 24},   std::pair{SND_PCM_FORMAT_S32, 32},
    std::pair{SND_PCM_FORMAT_FLOAT64, 53},
};

int pcmOpenFlags(bool exact, bool allowResampling)
{
    int flags = SND_PCM_NONBLOCK;
    if(exact || !allowResampling) {
        flags |= SND_PCM_NO_AUTO_RESAMPLE;
    }
    if(exact) {
        flags |= SND_PCM_NO_AUTO_CHANNELS | SND_PCM_NO_AUTO_FORMAT | SND_PCM_NO_SOFTVOL;
    }
    return flags;
}

QString deviceText(const char* text)
{
    return QCoreApplication::translate("AlsaDevice", text);
}

snd_pcm_format_t findAlsaFormat(Fooyin::SampleFormat format)
{
    switch(format) {
        case(Fooyin::SampleFormat::U8):
            return SND_PCM_FORMAT_U8;
        case(Fooyin::SampleFormat::S16):
            return SND_PCM_FORMAT_S16;
        case(Fooyin::SampleFormat::S24In32):
            return SND_PCM_FORMAT_S24;
        case(Fooyin::SampleFormat::S32):
            return SND_PCM_FORMAT_S32;
        case(Fooyin::SampleFormat::F32):
            return SND_PCM_FORMAT_FLOAT;
        case(Fooyin::SampleFormat::F64):
            return SND_PCM_FORMAT_FLOAT64;
        case(Fooyin::SampleFormat::Unknown):
        default:
            return SND_PCM_FORMAT_UNKNOWN;
    }
}

Fooyin::SampleFormat findSampleFormat(snd_pcm_format_t format)
{
    switch(format) {
        case(SND_PCM_FORMAT_U8):
            return Fooyin::SampleFormat::U8;
        case(SND_PCM_FORMAT_S16):
            return Fooyin::SampleFormat::S16;
        case(SND_PCM_FORMAT_S24):
        case(PackedS24):
            return Fooyin::SampleFormat::S24In32;
        case(SND_PCM_FORMAT_S32):
            return Fooyin::SampleFormat::S32;
        case(SND_PCM_FORMAT_FLOAT):
            return Fooyin::SampleFormat::F32;
        case(SND_PCM_FORMAT_FLOAT64):
            return Fooyin::SampleFormat::F64;
        case(SND_PCM_FORMAT_UNKNOWN):
        default:
            return Fooyin::SampleFormat::Unknown;
    }
}

struct DeviceHint
{
    void** hints{nullptr};

    ~DeviceHint()
    {
        if(hints) {
            snd_device_name_free_hint(hints);
        }
    }
};

struct DeviceString
{
    char* str{nullptr};

    explicit DeviceString(char* s)
        : str{s}
    { }

    ~DeviceString()
    {
        if(str) {
            std::free(str);
        }
    }

    explicit operator bool() const
    {
        return !!str;
    }
};

void getPcmDevices(Fooyin::OutputDevices& devices)
{
    DeviceHint deviceHint;

    if(snd_device_name_hint(-1, "pcm", &deviceHint.hints) < 0) {
        return;
    }

    for(int n{0}; deviceHint.hints[n]; ++n) {
        const DeviceString name{snd_device_name_get_hint(deviceHint.hints[n], "NAME")};
        const DeviceString desc{snd_device_name_get_hint(deviceHint.hints[n], "DESC")};
        const DeviceString io{snd_device_name_get_hint(deviceHint.hints[n], "IOID")};

        if(!name || !desc || (io && strcmp(io.str, "Output") != 0)) {
            continue;
        }

        if(strcmp(name.str, "default") == 0) {
            devices.insert(devices.begin(), {QString::fromUtf8(name.str), QString::fromUtf8(desc.str)});
        }
        else {
            devices.emplace_back(QString::fromUtf8(name.str),
                                 u"%1 - %2"_s.arg(QString::fromUtf8(name.str), QString::fromUtf8(desc.str)));
        }
    }
}

struct PcmHandleDeleter
{
    void operator()(snd_pcm_t* handle) const
    {
        if(handle) {
            snd_pcm_close(handle);
        }
    }
};
using PcmHandleUPtr = std::unique_ptr<snd_pcm_t, PcmHandleDeleter>;

struct CtlHandleDeleter
{
    void operator()(snd_ctl_t* handle) const
    {
        if(handle) {
            snd_ctl_close(handle);
        }
    }
};
using CtlHandleUPtr = std::unique_ptr<snd_ctl_t, CtlHandleDeleter>;

struct ChmapQueryList
{
    snd_pcm_chmap_query_t** queries{nullptr};

    ~ChmapQueryList()
    {
        if(queries) {
            snd_pcm_free_chmaps(queries);
        }
    }
};

ChannelPosition channelPositionFromAlsa(unsigned int pos)
{
    switch(pos) {
        case SND_CHMAP_MONO:
            return ChannelPosition::FrontCenter;
        case SND_CHMAP_FL:
            return ChannelPosition::FrontLeft;
        case SND_CHMAP_FR:
            return ChannelPosition::FrontRight;
        case SND_CHMAP_FC:
            return ChannelPosition::FrontCenter;
        case SND_CHMAP_LFE:
            return ChannelPosition::LFE;
        case SND_CHMAP_RL:
            return ChannelPosition::BackLeft;
        case SND_CHMAP_RR:
            return ChannelPosition::BackRight;
        case SND_CHMAP_SL:
            return ChannelPosition::SideLeft;
        case SND_CHMAP_SR:
            return ChannelPosition::SideRight;
        case SND_CHMAP_RC:
            return ChannelPosition::BackCenter;
        case SND_CHMAP_FLC:
            return ChannelPosition::FrontLeftOfCenter;
        case SND_CHMAP_FRC:
            return ChannelPosition::FrontRightOfCenter;
#ifdef SND_CHMAP_TC
        case SND_CHMAP_TC:
            return ChannelPosition::TopCenter;
#endif
#ifdef SND_CHMAP_TFL
        case SND_CHMAP_TFL:
            return ChannelPosition::TopFrontLeft;
#endif
#ifdef SND_CHMAP_TFC
        case SND_CHMAP_TFC:
            return ChannelPosition::TopFrontCenter;
#endif
#ifdef SND_CHMAP_TFR
        case SND_CHMAP_TFR:
            return ChannelPosition::TopFrontRight;
#endif
#ifdef SND_CHMAP_TRL
        case SND_CHMAP_TRL:
            return ChannelPosition::TopBackLeft;
#endif
#ifdef SND_CHMAP_TRC
        case SND_CHMAP_TRC:
            return ChannelPosition::TopBackCenter;
#endif
#ifdef SND_CHMAP_TRR
        case SND_CHMAP_TRR:
            return ChannelPosition::TopBackRight;
#endif
        default:
            return ChannelPosition::UnknownPosition;
    }
}

Fooyin::AudioFormat::ChannelLayout channelLayoutFromAlsaMap(const snd_pcm_chmap_t& map)
{
    Fooyin::AudioFormat::ChannelLayout layout;
    if(map.channels == 0) {
        return layout;
    }

    layout.reserve(static_cast<size_t>(map.channels));
    for(unsigned i = 0; i < map.channels; ++i) {
        layout.push_back(channelPositionFromAlsa(map.pos[i]));
    }
    return layout;
}
} // namespace

namespace Fooyin::Alsa {
AlsaOutput::AlsaOutput()
    : m_initialised{false}
    , m_pausable{true}
    , m_started{false}
    , m_reinitRequested{false}
    , m_device{u"default"_s}
    , m_bufferSize{8192}
    , m_periodSize{1024}
{ }

AlsaOutput::~AlsaOutput()
{
    resetAlsa();
}

bool AlsaOutput::init(const AudioFormat& format)
{
    resetAlsa();
    m_initialised = false;
    m_format      = format;

    if(!initAlsa()) {
        m_reservedSubstreams.clear();
        m_pcmHandle.reset();
        return false;
    }

    m_initialised = true;
    setProperty(ExactPcmTransportProperty, m_exclusive);
    return true;
}

void AlsaOutput::uninit()
{
    resetAlsa();
    m_initialised = false;
}

void AlsaOutput::reset()
{
    if(m_pcmHandle) {
        checkError(snd_pcm_drop(m_pcmHandle.get()), "ALSA drop error");
        checkError(snd_pcm_prepare(m_pcmHandle.get()), "ALSA prepare error");
    }

    m_started = false;
    recoverState();
}

void AlsaOutput::start()
{
    m_started = true;
    snd_pcm_start(m_pcmHandle.get());
}

void AlsaOutput::drain()
{
    snd_pcm_drain(m_pcmHandle.get());
}

bool AlsaOutput::initialised() const
{
    return m_initialised;
}

QString AlsaOutput::device() const
{
    return m_device;
}

int AlsaOutput::bufferSize() const
{
    return static_cast<int>(m_bufferSize);
}

OutputState AlsaOutput::currentState()
{
    OutputState state;

    recoverState(&state);

    return state;
}

OutputDevices AlsaOutput::getAllDevices(bool /*isCurrentOutput*/)
{
    OutputDevices devices;

    getPcmDevices(devices);
    getHardwareDevices(devices);

    return devices;
}

int AlsaOutput::write(const std::span<const std::byte> data, const int frameCount)
{
    OutputState state;
    if(!m_pcmHandle || !recoverState(&state)) {
        return 0;
    }

    const int bytesPerFrame = m_format.bytesPerFrame();
    if(frameCount <= 0 || bytesPerFrame <= 0) {
        return 0;
    }

    const size_t availableFrames = data.size() / static_cast<size_t>(bytesPerFrame);
    int framesToWrite            = std::min({frameCount, static_cast<int>(availableFrames), state.freeFrames});
    if(framesToWrite <= 0) {
        return 0;
    }

    const std::byte* output = data.data();
    if(m_alsaFormat == SND_PCM_FORMAT_S24 || m_alsaFormat == PackedS24) {
        const auto outputBytes = m_alsaFormat == PackedS24 ? 3 : 4;
        const int channels     = m_format.channelCount();
        const auto capacity    = m_s24Buffer.size() / (static_cast<size_t>(channels) * outputBytes);
        framesToWrite          = static_cast<int>(std::min(static_cast<size_t>(framesToWrite), capacity));
        if(framesToWrite == 0) {
            return 0;
        }

        const auto samples = static_cast<size_t>(framesToWrite) * channels;
        for(size_t index = 0; index < samples; ++index) {
            int32_t sample;
            std::memcpy(&sample, data.data() + index * sizeof(sample), sizeof(sample));
            const int32_t rightAligned = sample >> 8;
            auto* target               = m_s24Buffer.data() + index * outputBytes;
            if(m_alsaFormat == PackedS24) {
                for(int byte = 0; byte < 3; ++byte) {
                    const int shift = (std::endian::native == std::endian::little ? byte : 2 - byte) * 8;
                    target[byte]    = static_cast<std::byte>((static_cast<uint32_t>(rightAligned) >> shift) & 0xFF);
                }
            }
            else {
                std::memcpy(target, &rightAligned, sizeof(rightAligned));
            }
        }
        output = m_s24Buffer.data();
    }

    const snd_pcm_sframes_t writtenFrames = snd_pcm_writei(m_pcmHandle.get(), output, framesToWrite);
    if(writtenFrames == -EAGAIN) {
        return 0;
    }

    if(checkError(static_cast<int>(writtenFrames), "Write error")) {
        return 0;
    }

    return static_cast<int>(writtenFrames);
}

void AlsaOutput::setPaused(bool pause)
{
    if(!m_pausable) {
        return;
    }

    if(!recoverState()) {
        return;
    }

    const auto state = snd_pcm_state(m_pcmHandle.get());
    if(state == SND_PCM_STATE_RUNNING && pause) {
        checkError(snd_pcm_pause(m_pcmHandle.get(), 1), "Couldn't pause device");
    }
    else if(state == SND_PCM_STATE_PAUSED && !pause) {
        checkError(snd_pcm_pause(m_pcmHandle.get(), 0), "Couldn't unpause device");
    }
}

bool AlsaOutput::supportsVolumeControl() const
{
    return false;
}

void AlsaOutput::setDevice(const QString& device)
{
    if(!device.isEmpty()) {
        m_device    = device;
        m_exclusive = device.endsWith(ExclusiveSuffix);
        m_pcmDevice = m_exclusive ? device.chopped(ExclusiveSuffix.size()) : device;
    }
}

AudioFormat AlsaOutput::negotiateFormat(const AudioFormat& requested) const
{
    if(!requested.isValid() || requested.channelCount() <= 0 || (m_exclusive && !m_pcmDevice.startsWith(u"hw:"))) {
        return requested;
    }

    snd_pcm_t* rawHandle{nullptr};
    if(snd_pcm_open(&rawHandle, m_pcmDevice.toLocal8Bit().constData(), SND_PCM_STREAM_PLAYBACK,
                    pcmOpenFlags(m_exclusive, !m_exclusive))
       < 0) {
        return requested;
    }
    const PcmHandleUPtr handle{rawHandle, PcmHandleDeleter()};

    ChmapQueryList maps{snd_pcm_query_chmaps(handle.get())};
    if(!maps.queries) {
        return requested;
    }

    int bestScore{std::numeric_limits<int>::min()};
    int bestKnown{std::numeric_limits<int>::min()};
    std::optional<AudioFormat::ChannelLayout> bestLayout;

    for(int i = 0; maps.queries[i] != nullptr; ++i) {
        const auto* query = maps.queries[i];
        if(!query || static_cast<int>(query->map.channels) != requested.channelCount()) {
            continue;
        }

        auto layout = channelLayoutFromAlsaMap(query->map);
        if(static_cast<int>(layout.size()) != requested.channelCount()) {
            continue;
        }

        int score = 0;
        int known = 0;
        for(int ch = 0; ch < requested.channelCount(); ++ch) {
            const auto candidate = layout[static_cast<size_t>(ch)];
            if(candidate != ChannelPosition::UnknownPosition) {
                ++known;
            }

            if(requested.hasChannelLayout()) {
                const auto requestedPos = requested.channelPosition(ch);
                if(requestedPos == candidate) {
                    ++score;
                }
            }
        }

        if(score > bestScore || (score == bestScore && known > bestKnown)) {
            bestScore  = score;
            bestKnown  = known;
            bestLayout = std::move(layout);
        }
    }

    if(!bestLayout) {
        return requested;
    }

    AudioFormat negotiated = requested;
    negotiated.setChannelLayout(*bestLayout);
    return negotiated;
}

QString AlsaOutput::error() const
{
    return m_error;
}

AudioFormat AlsaOutput::format() const
{
    return m_format;
}

QString AlsaOutput::probeDevice(const QString& device, int sampleRate, int channels, bool exact, bool allowResampling)
{
    snd_pcm_t* rawHandle{nullptr};
    int result = snd_pcm_open(&rawHandle, device.toLocal8Bit().constData(), SND_PCM_STREAM_PLAYBACK,
                              pcmOpenFlags(exact, allowResampling));
    if(result < 0) {
        return deviceText(QT_TRANSLATE_NOOP("AlsaDevice", "Could not open the ALSA device: %1"))
            .arg(QString::fromLocal8Bit(snd_strerror(result)));
    }

    const PcmHandleUPtr handle{rawHandle, PcmHandleDeleter{}};
    if(exact && snd_pcm_type(handle.get()) != SND_PCM_TYPE_HW) {
        return deviceText(QT_TRANSLATE_NOOP("AlsaDevice", "Exact mode requires a direct ALSA hardware device."));
    }

    snd_pcm_hw_params_t* base;
    snd_pcm_hw_params_alloca(&base);
    result = snd_pcm_hw_params_any(handle.get(), base);
    if(result >= 0) {
        result = snd_pcm_hw_params_set_access(handle.get(), base, SND_PCM_ACCESS_RW_INTERLEAVED);
    }
    if(result >= 0) {
        result = snd_pcm_hw_params_set_rate_resample(handle.get(), base, !exact && allowResampling);
    }
    if(result < 0) {
        return deviceText(QT_TRANSLATE_NOOP("AlsaDevice", "Could not query ALSA parameters: %1"))
            .arg(QString::fromLocal8Bit(snd_strerror(result)));
    }

    const unsigned int channelCount = channels > 0 ? static_cast<unsigned int>(channels) : 2;
    QStringList lines{
        deviceText(QT_TRANSLATE_NOOP("AlsaDevice", "ALSA PCM type: %1"))
            .arg(QString::fromLatin1(snd_pcm_type_name(snd_pcm_type(handle.get())))),
        deviceText(QT_TRANSLATE_NOOP("AlsaDevice", "Tested rates in Hz with %1 channels")).arg(channelCount),
    };
    if(snd_pcm_hw_params_set_channels(handle.get(), base, channelCount) < 0) {
        lines.push_back(deviceText(QT_TRANSLATE_NOOP("AlsaDevice", "This channel count is unavailable.")));
        return lines.join(u'\n');
    }

    constexpr std::array commonRates{8000U,  11025U,  16000U,  22050U,  32000U,  44100U,  48000U, 88200U,
                                     96000U, 176400U, 192000U, 352800U, 384000U, 705600U, 768000U};
    const auto fixedRate = static_cast<unsigned int>(sampleRate);
    const auto rates = sampleRate > 0 ? std::span{&fixedRate, size_t{1}} : std::span<const unsigned int>{commonRates};

    snd_pcm_hw_params_t* trial;
    snd_pcm_hw_params_alloca(&trial);
    for(const auto& [format, precision] : PcmFormats) {
        Q_UNUSED(precision)
        snd_pcm_hw_params_copy(trial, base);
        if(snd_pcm_hw_params_set_format(handle.get(), trial, format) < 0) {
            continue;
        }
        QStringList supported;
        for(const auto rate : rates) {
            if(snd_pcm_hw_params_test_rate(handle.get(), trial, rate, 0) == 0) {
                supported.push_back(QString::number(rate));
            }
        }
        if(!supported.isEmpty()) {
            lines.push_back(u"%1: %2"_s.arg(QString::fromLatin1(snd_pcm_format_name(format)), supported.join(u", "_s)));
        }
    }

    if(lines.size() == 2) {
        lines.push_back(deviceText(QT_TRANSLATE_NOOP("AlsaDevice", "None of the tested combinations is available.")));
    }

    unsigned int minimum{0};
    unsigned int maximum{0};
    if(snd_pcm_hw_params_get_buffer_time_min(base, &minimum, nullptr) == 0
       && snd_pcm_hw_params_get_buffer_time_max(base, &maximum, nullptr) == 0) {
        lines.push_back(deviceText(QT_TRANSLATE_NOOP("AlsaDevice", "Reported buffer range: %1 to %2 µs"))
                            .arg(minimum)
                            .arg(maximum));
    }
    if(snd_pcm_hw_params_get_period_time_min(base, &minimum, nullptr) == 0
       && snd_pcm_hw_params_get_period_time_max(base, &maximum, nullptr) == 0) {
        lines.push_back(deviceText(QT_TRANSLATE_NOOP("AlsaDevice", "Reported period range: %1 to %2 µs"))
                            .arg(minimum)
                            .arg(maximum));
    }
    return lines.join(u'\n');
}

void AlsaOutput::resetAlsa()
{
    m_reservedSubstreams.clear();
    if(m_pcmHandle) {
        m_pcmHandle.reset();
    }
    m_started         = false;
    m_reinitRequested = false;
    m_error.clear();
}

bool AlsaOutput::reservePlaybackSubstreams()
{
    snd_pcm_info_t* info;
    snd_pcm_info_alloca(&info);
    if(checkError(snd_pcm_info(m_pcmHandle.get(), info), "Failed to query playback substreams")) {
        return false;
    }

    const auto card             = snd_pcm_info_get_card(info);
    const auto device           = snd_pcm_info_get_device(info);
    const auto playingSubstream = snd_pcm_info_get_subdevice(info);
    const auto count            = snd_pcm_info_get_subdevices_count(info);
    for(unsigned int substream = 0; substream < count; ++substream) {
        if(substream == playingSubstream) {
            continue;
        }
        const auto address = u"hw:%1,%2,%3"_s.arg(card).arg(device).arg(substream).toLatin1();
        snd_pcm_t* rawHandle;
        const int error
            = snd_pcm_open(&rawHandle, address.constData(), SND_PCM_STREAM_PLAYBACK, pcmOpenFlags(true, false));
        if(error == -EBUSY) {
            m_error = deviceText(QT_TRANSLATE_NOOP("AlsaDevice", "The ALSA device is already in use."));
            return false;
        }
        if(checkError(error, "Failed to reserve playback substream")) {
            return false;
        }
        m_reservedSubstreams.emplace_back(rawHandle);
    }
    return true;
}

bool AlsaOutput::initAlsa()
{
    auto settings  = readAlsaDeviceSettings(m_settings, m_pcmDevice);
    settings.exact = settings.exact || m_exclusive;
    if(m_exclusive && !m_pcmDevice.startsWith(u"hw:")) {
        m_error = deviceText(QT_TRANSLATE_NOOP("AlsaDevice", "Exclusive mode requires a direct ALSA hardware device."));
        return false;
    }
    int err{-1};
    {
        snd_pcm_t* rawHandle;
        err = snd_pcm_open(&rawHandle, m_pcmDevice.toLocal8Bit().constData(), SND_PCM_STREAM_PLAYBACK,
                           pcmOpenFlags(settings.exact, settings.allowResampling));
        if(settings.exact && err == -EBUSY) {
            m_error = deviceText(QT_TRANSLATE_NOOP("AlsaDevice", "The ALSA device is already in use."));
            return false;
        }
        if(checkError(err, "Failed to open device")) {
            return false;
        }
        m_pcmHandle = {rawHandle, PcmHandleDeleter()};
    }
    snd_pcm_t* handle = m_pcmHandle.get();

    if(settings.exact && snd_pcm_type(handle) != SND_PCM_TYPE_HW) {
        m_error = deviceText(QT_TRANSLATE_NOOP("AlsaDevice", "Exact mode requires a direct ALSA hardware device."));
        return false;
    }
    if(m_exclusive && !reservePlaybackSubstreams()) {
        return false;
    }
    if(settings.channels > 0 && m_format.channelCount() != settings.channels) {
        m_error = deviceText(QT_TRANSLATE_NOOP("AlsaDevice",
                                               "The DSP chain produces %1 channels. This device profile requires %2."))
                      .arg(m_format.channelCount())
                      .arg(settings.channels);
        return false;
    }

    snd_pcm_hw_params_t* hwParams;
    snd_pcm_hw_params_alloca(&hwParams);

    err = snd_pcm_hw_params_any(handle, hwParams);
    if(checkError(err, "Failed to initialise hardware parameters")) {
        return false;
    }

    m_pausable = snd_pcm_hw_params_can_pause(hwParams);

    err = snd_pcm_hw_params_set_access(handle, hwParams, SND_PCM_ACCESS_RW_INTERLEAVED);
    if(checkError(err, "Failed to set access mode")) {
        return false;
    }

    err = snd_pcm_hw_params_set_rate_resample(handle, hwParams, !settings.exact && settings.allowResampling);
    if(checkError(err, "Failed to setup resampling")) {
        return false;
    }

    const bool requireRate = settings.exact || settings.sampleRate > 0;
    auto sampleRate = static_cast<uint32_t>(settings.sampleRate > 0 ? settings.sampleRate : m_format.sampleRate());
    if(requireRate && snd_pcm_hw_params_set_rate(handle, hwParams, sampleRate, 0) < 0) {
        m_error = deviceText(QT_TRANSLATE_NOOP("AlsaDevice", "The ALSA device cannot use the required rate of %1 Hz."))
                      .arg(sampleRate);
        return false;
    }

    uint32_t channelCount      = m_format.channelCount();
    const bool requireChannels = settings.exact || settings.channels > 0;
    if(requireChannels && snd_pcm_hw_params_set_channels(handle, hwParams, channelCount) < 0) {
        m_error
            = deviceText(QT_TRANSLATE_NOOP("AlsaDevice", "The ALSA device cannot use %1 channels.")).arg(channelCount);
        return false;
    }
    const auto requestedFormat   = findAlsaFormat(m_format.sampleFormat());
    const int requestedPrecision = snd_pcm_format_linear(requestedFormat) == 1 ? m_format.bitdepth() : 0;
    if(!setAlsaFormat(hwParams, settings.exact)) {
        return false;
    }

    if(!requireRate
       && checkError(snd_pcm_hw_params_set_rate_near(handle, hwParams, &sampleRate, nullptr),
                     "Failed to set sample rate")) {
        return false;
    }
    if(std::cmp_not_equal(sampleRate, m_format.sampleRate())) {
        qCDebug(ALSA) << "Sample rate not supported:" << m_format.sampleRate() << "Hz";
        qCDebug(ALSA) << "Using sample rate:" << sampleRate << "Hz";
        m_format.setSampleRate(static_cast<int>(sampleRate));
    }

    if(!requireChannels
       && checkError(snd_pcm_hw_params_set_channels_near(handle, hwParams, &channelCount),
                     "Failed to set channel count")) {
        return false;
    }

    if(std::cmp_not_equal(channelCount, m_format.channelCount())) {
        if(channelCount == 0 || channelCount > AudioFormat::MaxChannels) {
            m_error = deviceText(QT_TRANSLATE_NOOP("AlsaDevice", "The ALSA device cannot use %1 channels."))
                          .arg(m_format.channelCount());
            return false;
        }
        qCDebug(ALSA) << "Using channels:" << channelCount;
        m_format.setChannelCount(static_cast<int>(channelCount));
    }

    uint32_t maxBufferTime;
    err = snd_pcm_hw_params_get_buffer_time_max(hwParams, &maxBufferTime, nullptr);
    if(checkError(err, "Unable to get max buffer time")) {
        return false;
    }
    uint32_t maxPeriodTime;
    err = snd_pcm_hw_params_get_period_time_max(hwParams, &maxPeriodTime, nullptr);
    if(checkError(err, "Unable to get max period time")) {
        return false;
    }

    uint32_t bufferTime = std::min<uint32_t>(settings.bufferLength * Time::UsPerMs, maxBufferTime);
    err                 = snd_pcm_hw_params_set_buffer_time_near(handle, hwParams, &bufferTime, nullptr);
    if(checkError(err, "Unable to set buffer time")) {
        return false;
    }
    uint32_t periodTime = std::min<uint32_t>(settings.periodLength * Time::UsPerMs, maxPeriodTime);
    err                 = snd_pcm_hw_params_set_period_time_near(handle, hwParams, &periodTime, nullptr);
    if(checkError(err, "Unable to set period time")) {
        return false;
    }

    err = snd_pcm_hw_params(handle, hwParams);
    if(checkError(err, "Failed to apply hardware parameters")) {
        return false;
    }
    const int significantBits = snd_pcm_hw_params_get_sbits(hwParams);
    if(settings.exact && requestedPrecision > 0 && significantBits < requestedPrecision) {
        m_error = deviceText(QT_TRANSLATE_NOOP("AlsaDevice", "The ALSA device cannot use the required PCM format: %1."))
                      .arg(QString::fromLatin1(snd_pcm_format_name(requestedFormat)));
        return false;
    }
    setProperty(NativePcmFormatProperty, QString::fromLatin1(snd_pcm_format_name(m_alsaFormat)));
    setProperty(NativePcmSignificantBitsProperty, std::max(0, significantBits));

    if(checkError(snd_pcm_get_params(handle, &m_bufferSize, &m_periodSize), "Failed to read ALSA buffer size")) {
        return false;
    }
    if(m_bufferSize == 0 || m_periodSize == 0 || std::cmp_greater(m_bufferSize, std::numeric_limits<int>::max())) {
        m_error = deviceText(QT_TRANSLATE_NOOP("AlsaDevice", "ALSA returned an unusable buffer size."));
        return false;
    }
    if(m_alsaFormat == SND_PCM_FORMAT_S24 || m_alsaFormat == PackedS24) {
        const auto bytesPerSample = m_alsaFormat == PackedS24 ? 3 : 4;
        // The output queue supports partial writes. Bound the scratch space independently of device latency.
        constexpr snd_pcm_uframes_t MaxFramesPerWrite = 65536;
        const auto frames                             = std::min(m_periodSize, MaxFramesPerWrite);
        m_s24Buffer.resize(static_cast<size_t>(frames) * m_format.channelCount() * bytesPerSample);
    }

    if(ALSA().isDebugEnabled()) {
        qCDebug(ALSA) << "Negotiated ALSA output:" << "device=" << m_device
                      << "pcmType=" << snd_pcm_type_name(snd_pcm_type(handle))
                      << "sampleFormat=" << snd_pcm_format_name(m_alsaFormat) << "sampleRate=" << m_format.sampleRate()
                      << "channels=" << m_format.channelCount() << "bufferFrames=" << m_bufferSize
                      << "periodFrames=" << m_periodSize;
    }

    snd_pcm_sw_params_t* swParams;
    snd_pcm_sw_params_alloca(&swParams);

    err = snd_pcm_sw_params_current(handle, swParams);
    if(checkError(err, "Unable to get sw-parameters")) {
        return false;
    }

    snd_pcm_uframes_t boundary;
    err = snd_pcm_sw_params_get_boundary(swParams, &boundary);
    if(checkError(err, "Unable to get boundary")) {
        return false;
    }

    // Play silence when underrun
    err = snd_pcm_sw_params_set_silence_size(handle, swParams, boundary);
    if(checkError(err, "Unable to set silence size")) {
        return false;
    }

    err = snd_pcm_sw_params_set_silence_threshold(handle, swParams, 0);
    if(checkError(err, "Unable to set silence threshold")) {
        return false;
    }

    err = snd_pcm_sw_params_set_start_threshold(handle, swParams, INT_MAX);
    if(checkError(err, "Unable to set start threshold")) {
        return false;
    }

    err = snd_pcm_sw_params_set_stop_threshold(handle, swParams, INT_MAX);
    if(checkError(err, "Unable to set stop threshold")) {
        return false;
    }

    err = snd_pcm_sw_params(handle, swParams);
    if(checkError(err, "Failed to apply software parameters")) {
        return false;
    }

    return !checkError(snd_pcm_prepare(m_pcmHandle.get()), "Prepare error");
}

bool AlsaOutput::checkError(int error, const char* message)
{
    if(error < 0) {
        m_error = QString::fromUtf8(message);
        qCWarning(ALSA) << message << ":" << snd_strerror(error);
        Q_EMIT stateChanged(State::Error);
        return true;
    }
    return false;
}

bool AlsaOutput::setAlsaFormat(snd_pcm_hw_params_t* hwParams, bool exact)
{
    auto alsaFormat = findAlsaFormat(m_format.sampleFormat());
    snd_pcm_hw_params_t* trial;
    snd_pcm_hw_params_alloca(&trial);
    const auto applyFormat = [&](snd_pcm_format_t candidate) {
        snd_pcm_hw_params_copy(trial, hwParams);
        if(snd_pcm_hw_params_set_format(m_pcmHandle.get(), trial, candidate) < 0) {
            return false;
        }
        snd_pcm_hw_params_copy(hwParams, trial);
        return true;
    };

    if(!applyFormat(alsaFormat)) {
        qCDebug(ALSA) << "Format not supported:" << m_format.prettyFormat();
        qCDebug(ALSA) << "Trying all supported formats";

        snd_pcm_format_t compatFormat{SND_PCM_FORMAT_UNKNOWN};
        const auto tryFormat = [&](snd_pcm_format_t candidate) {
            if(candidate == alsaFormat || !applyFormat(candidate)) {
                return false;
            }
            compatFormat = candidate;
            return true;
        };

        if(exact) {
            if(snd_pcm_format_linear(alsaFormat) == 1) {
                for(const auto& [format, bits] : PcmFormats) {
                    if(snd_pcm_format_linear(format) == 1 && bits >= m_format.bitdepth() && tryFormat(format)) {
                        m_format.setSampleFormat(findSampleFormat(format));
                        m_alsaFormat = format;
                        qCDebug(ALSA) << "Using lossless integer PCM format:" << snd_pcm_format_name(format);
                        return true;
                    }
                }
            }
            m_error
                = deviceText(QT_TRANSLATE_NOOP("AlsaDevice", "The ALSA device cannot use the required PCM format: %1."))
                      .arg(QString::fromLatin1(snd_pcm_format_name(alsaFormat)));
            return false;
        }
        if(alsaFormat == SND_PCM_FORMAT_FLOAT) {
            tryFormat(SND_PCM_FORMAT_FLOAT64);
        }
        else if(alsaFormat == SND_PCM_FORMAT_FLOAT64) {
            tryFormat(SND_PCM_FORMAT_FLOAT);
        }

        const int precision = alsaFormat == SND_PCM_FORMAT_FLOAT   ? 24
                            : alsaFormat == SND_PCM_FORMAT_FLOAT64 ? 53
                                                                   : m_format.bitdepth();
        if(compatFormat == SND_PCM_FORMAT_UNKNOWN) {
            for(const auto& [format, bits] : PcmFormats) {
                if(bits >= precision && tryFormat(format)) {
                    break;
                }
            }
        }

        if(compatFormat == SND_PCM_FORMAT_UNKNOWN) {
            for(const auto& [format, bits] : PcmFormats | std::views::reverse) {
                if(bits < precision && tryFormat(format)) {
                    break;
                }
            }
        }

        if(compatFormat == SND_PCM_FORMAT_UNKNOWN) {
            checkError(-1, "Fallback format could not be found");
            return false;
        }

        m_format.setSampleFormat(findSampleFormat(compatFormat));
        alsaFormat = compatFormat;
        qCDebug(ALSA) << "Found compatible format:" << m_format.prettyFormat();
    }

    m_alsaFormat = alsaFormat;
    return true;
}

void AlsaOutput::getHardwareDevices(OutputDevices& devices)
{
    snd_pcm_stream_name(SND_PCM_STREAM_PLAYBACK);

    int card{-1};
    snd_ctl_card_info_t* cardinfo{nullptr};
    snd_ctl_card_info_alloca(&cardinfo);

    while(true) {
        int err = snd_card_next(&card);
        if(checkError(err, "Unable to get soundcard")) {
            break;
        }

        if(card < 0) {
            break;
        }

        char str[32];
        snprintf(str, sizeof(str) - 1, "hw:%d", card);

        snd_ctl_t* rawHandle;
        err = snd_ctl_open(&rawHandle, str, 0);
        if(checkError(err, "Unable to open soundcard")) {
            continue;
        }
        const CtlHandleUPtr handle = {rawHandle, CtlHandleDeleter()};

        err = snd_ctl_card_info(handle.get(), cardinfo);
        if(checkError(err, "Control failure for soundcard")) {
            continue;
        }

        int dev{-1};
        snd_pcm_info_t* pcminfo{nullptr};
        snd_pcm_info_alloca(&pcminfo);
        while(true) {
            err = snd_ctl_pcm_next_device(handle.get(), &dev);
            if(checkError(err, "Failed to get device for soundcard")) {
                continue;
            }
            if(dev < 0) {
                break;
            }

            snd_pcm_info_set_device(pcminfo, dev);
            snd_pcm_info_set_subdevice(pcminfo, 0);
            snd_pcm_info_set_stream(pcminfo, SND_PCM_STREAM_PLAYBACK);

            err = snd_ctl_pcm_info(handle.get(), pcminfo);
            if(checkError(err, "Failed to get control info for soundcard (%1)")) {
                continue;
            }

            OutputDevice device;
            device.name = u"hw:%1,%2"_s.arg(card).arg(dev);
            device.desc = u"%1 - %2 %3"_s.arg(device.name, QLatin1String(snd_ctl_card_info_get_name(cardinfo)),
                                              QLatin1String(snd_pcm_info_get_name(pcminfo)));
            devices.emplace_back(device);
            devices.emplace_back(device.name + ExclusiveSuffix,
                                 deviceText(QT_TRANSLATE_NOOP("AlsaDevice", "%1 (Exclusive)")).arg(device.desc));
        }
    }
}

bool AlsaOutput::attemptRecovery(snd_pcm_status_t* status)
{
    if(!status) {
        return false;
    }

    bool autoRecoverAttempted{false};
    snd_pcm_state_t pcmst{SND_PCM_STATE_DISCONNECTED};

    const auto requestReinit = [this]() {
        m_reinitRequested = true;
        QMetaObject::invokeMethod(this, [this]() { Q_EMIT this->stateChanged(State::Disconnected); });
    };

    // Give ALSA a number of chances to recover
    for(int n{0}; n < 5; ++n) {
        if(!m_pcmHandle) {
            return false;
        }
        int err = snd_pcm_status(m_pcmHandle.get(), status);
        if(err == -EPIPE || err == -EINTR || err == -ESTRPIPE) {
            if(!autoRecoverAttempted) {
                autoRecoverAttempted = true;
                snd_pcm_recover(m_pcmHandle.get(), err, 1);
                continue;
            }
            pcmst = SND_PCM_STATE_XRUN;
        }
        else {
            pcmst = snd_pcm_status_get_state(status);
        }

        if(pcmst == SND_PCM_STATE_RUNNING || pcmst == SND_PCM_STATE_PAUSED) {
            return true;
        }

        if(pcmst == SND_PCM_STATE_SETUP) {
            snd_pcm_prepare(m_pcmHandle.get());
            continue;
        }

        if(pcmst == SND_PCM_STATE_PREPARED) {
            if(m_started) {
                err = snd_pcm_start(m_pcmHandle.get());
                if(err < 0) {
                    qCWarning(ALSA) << "Could not restart prepared device:" << snd_strerror(err)
                                    << "- forcing output reinit";
                    requestReinit();
                    return false;
                }
            }
            return true;
        }

        switch(pcmst) {
            // Underrun
            case(SND_PCM_STATE_DRAINING):
            case(SND_PCM_STATE_XRUN):
                checkError(snd_pcm_prepare(m_pcmHandle.get()), "ALSA prepare error");
                continue;
            // Hardware suspend
            case(SND_PCM_STATE_SUSPENDED):
                qCInfo(ALSA) << "Suspended - attempting to resume…";
                err = snd_pcm_resume(m_pcmHandle.get());
                if(err == -EAGAIN) {
                    qCWarning(ALSA) << "Resume failed - retrying…";
                    continue;
                }
                if(err == -ENOSYS) {
                    qCWarning(ALSA) << "Resume not supported - trying prepare…";
                    err = snd_pcm_prepare(m_pcmHandle.get());
                    if(err < 0) {
                        requestReinit();
                        return false;
                    }
                }
                if(err < 0) {
                    qCWarning(ALSA) << "Resume failed:" << snd_strerror(err) << "- forcing output reinit";
                    requestReinit();
                    return false;
                }
                continue;
            // Device lost
            case(SND_PCM_STATE_DISCONNECTED):
            case(SND_PCM_STATE_OPEN):
            default:
                qCWarning(ALSA) << "Device lost - forcing output reinit";
                requestReinit();
                return false;
        }
    }
    return false;
}

bool AlsaOutput::recoverState(OutputState* state)
{
    if(!m_pcmHandle) {
        return false;
    }

    snd_pcm_status_t* status;
    snd_pcm_status_alloca(&status);

    const bool recovered = attemptRecovery(status);

    if(!recovered) {
        if(m_reinitRequested) {
            qCInfo(ALSA) << "Recovery handed off to output reinit";
            m_reinitRequested = false;
        }
        else {
            qCWarning(ALSA) << "Could not recover";
        }
    }

    if(state && recovered) {
        const auto delay  = snd_pcm_status_get_delay(status);
        state->delay      = static_cast<double>(std::max(delay, 0L)) / static_cast<double>(m_format.sampleRate());
        state->freeFrames = static_cast<int>(snd_pcm_status_get_avail(status));
        state->freeFrames = std::clamp(state->freeFrames, 0, static_cast<int>(m_bufferSize));
        // Align to period size
        state->freeFrames   = static_cast<int>(state->freeFrames / m_periodSize * m_periodSize);
        state->queuedFrames = static_cast<int>(m_bufferSize) - state->freeFrames;
    }
    else if(state) {
        *state = {};
    }

    return recovered;
}
} // namespace Fooyin::Alsa
