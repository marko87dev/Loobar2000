// SPDX-License-Identifier: GPL-3.0-or-later

#define NOMINMAX

#include "winproaudioplugin.h"

#include "../winwaveformat.h"

#include <utils/lockfreeringbuffer.h>

#include <QCoreApplication>
#include <QLoggingCategory>
#include <QThread>
#include <QVariant>

#include <pa_win_wdmks.h>
#include <portaudio.h>

#include <cstring>
#include <mutex>

extern "C" const wchar_t* PaLoobarWdmks_GetDevicePath(PaDeviceIndex device, unsigned long* pin, int* endpoint);
extern "C" double PaLoobarAsio_GetSampleRate();

using namespace Qt::StringLiterals;
using namespace std::chrono_literals;

namespace Fooyin::WindowsAudio {
class Runtime
{
public:
    Runtime()
        : m_worker{new QObject()}
    {
        m_worker->moveToThread(&m_thread);
        QObject::connect(&m_thread, &QThread::finished, m_worker, &QObject::deleteLater);
        m_thread.setObjectName(u"Windows audio driver"_s);
        m_thread.start();
    }

    ~Runtime()
    {
        shutdown();
    }

    void shutdown()
    {
        const std::scoped_lock lock{m_mutex};
        if(!m_worker) {
            return;
        }
        QMetaObject::invokeMethod(
            m_worker,
            [this] {
                if(m_ready) {
                    Pa_Terminate();
                }
            },
            Qt::BlockingQueuedConnection);
        m_thread.quit();
        m_thread.wait();
        m_worker = nullptr;
    }

    template <typename Function>
    bool run(Function&& function) const
    {
        const std::scoped_lock lock{m_mutex};
        return m_worker
            && QMetaObject::invokeMethod(m_worker, std::forward<Function>(function), Qt::BlockingQueuedConnection);
    }

    // Called on the driver thread. ASIO's COM and lifecycle calls stay on this thread.
    PaError ensureInitialised()
    {
        if(m_ready) {
            return paNoError;
        }
        const PaError result = Pa_Initialize();
        m_ready              = result == paNoError;
        return result;
    }

private:
    mutable std::mutex m_mutex;
    QThread m_thread;
    QObject* m_worker;
    bool m_ready{false};
};

namespace {
Q_LOGGING_CATEGORY(DIRECT_OUTPUT, "loobar2000.windowsdirectoutput")

QString outputText(const char* message)
{
    return QCoreApplication::translate("WindowsDirectOutput", message);
}

QString describeError(PaError error)
{
    switch(error) {
        case paInvalidSampleRate:
        case paInvalidChannelCount:
        case paSampleFormatNotSupported:
        case paBadIODeviceCombination:
            return outputText(
                QT_TRANSLATE_NOOP("WindowsDirectOutput", "The driver does not support the requested PCM format."));
        case paDeviceUnavailable:
            return outputText(QT_TRANSLATE_NOOP("WindowsDirectOutput", "The audio device is busy or unavailable."));
        default:
            break;
    }
    qCWarning(DIRECT_OUTPUT) << Pa_GetErrorText(error);
    return outputText(QT_TRANSLATE_NOOP("WindowsDirectOutput", "Audio driver error (%1).")).arg(error);
}

QString deviceId(PaHostApiTypeId host, PaDeviceIndex device, const PaDeviceInfo& info)
{
    if(host == paASIO) {
        return u"driver:"_s + QString::fromLocal8Bit(info.name);
    }
    unsigned long pin{};
    int endpoint{};
    const wchar_t* path = PaLoobarWdmks_GetDevicePath(device, &pin, &endpoint);
    if(!path) {
        return {};
    }
    return u"pin:%1:%2:%3"_s.arg(QString::fromWCharArray(path).toCaseFolded()).arg(pin).arg(endpoint);
}

PaSampleFormat streamSampleFormat(SampleFormat format)
{
    switch(format) {
        case SampleFormat::S16:
            return paInt16;
        case SampleFormat::S24In32:
            return paInt24;
        case SampleFormat::S32:
            return paInt32;
        case SampleFormat::F32:
            return paFloat32;
        default:
            return 0;
    }
}

DWORD orderedChannelMask(const AudioFormat& format)
{
    DWORD mask{};
    DWORD previous{};
    for(int channel{0}; channel < format.channelCount(); ++channel) {
        const DWORD bit = channelMaskForPosition(format.channelPosition(channel));
        if(bit <= previous) {
            return 0;
        }
        mask |= bit;
        previous = bit;
    }
    return mask;
}

struct IoContext
{
    IoContext(int frames, size_t frameBytes)
        : queue(static_cast<size_t>(frames) * frameBytes)
        , bytesPerFrame{frameBytes}
    { }

    LockFreeRingBuffer<std::byte> queue;
    const size_t bytesPerFrame;
    std::atomic<bool> paused{false};
};

int render(const void*, void* buffer, unsigned long frames, const PaStreamCallbackTimeInfo*, PaStreamCallbackFlags,
           void* userData)
{
    auto& io             = *static_cast<IoContext*>(userData);
    const auto bytes     = frames * io.bytesPerFrame;
    auto* out            = static_cast<std::byte*>(buffer);
    const size_t written = io.paused.load(std::memory_order_relaxed) ? 0 : io.queue.reader().read(out, bytes);
    std::memset(out + written, 0, bytes - written);
    return paContinue;
}

class DirectOutput : public AudioOutput
{
public:
    DirectOutput(std::shared_ptr<Runtime> runtime, PaHostApiTypeId host)
        : m_runtime{std::move(runtime)}
        , m_host{host}
    { }

    ~DirectOutput() override
    {
        uninit();
    }

    bool init(const AudioFormat& requested) override;
    void uninit() override;
    void reset() override;
    void drain() override;
    void start() override;
    OutputState currentState() override;
    OutputDevices getAllDevices(bool) override;
    int write(std::span<const std::byte> data, int frameCount) override;

    bool initialised() const override
    {
        return m_stream != nullptr;
    }
    QString device() const override
    {
        return m_device;
    }
    int bufferSize() const override
    {
        return m_bufferFrames;
    }
    bool supportsVolumeControl() const override
    {
        return false;
    }
    void setDevice(const QString& device) override
    {
        m_device = device;
    }
    AudioFormat format() const override
    {
        return m_format;
    }
    QString error() const override
    {
        return m_error;
    }
    void setPaused(bool pause) override
    {
        m_io->paused.store(pause, std::memory_order_relaxed);
    }

private:
    void fatalError(const QString& error);

    const std::shared_ptr<Runtime> m_runtime;
    const PaHostApiTypeId m_host;
    QString m_device;
    QString m_error;
    AudioFormat m_format;
    PaStream* m_stream{nullptr};
    std::unique_ptr<IoContext> m_io;
    std::vector<std::byte> m_packed24;
    int m_bufferFrames{};
    double m_outputLatency{};
    bool m_started{false};
    bool m_failed{false};
    std::chrono::steady_clock::time_point m_nextCheck{};
};

OutputDevices DirectOutput::getAllDevices(bool)
{
    OutputDevices result;
    m_runtime->run([this, &result] {
        if(m_runtime->ensureInitialised() != paNoError) {
            return;
        }
        const PaHostApiIndex index = Pa_HostApiTypeIdToHostApiIndex(m_host);
        const PaHostApiInfo* api   = index >= 0 ? Pa_GetHostApiInfo(index) : nullptr;
        if(!api) {
            return;
        }
        for(int i{0}; i < api->deviceCount; ++i) {
            const auto device = Pa_HostApiDeviceIndexToDeviceIndex(index, i);
            const auto* info  = Pa_GetDeviceInfo(device);
            if(!info || info->maxOutputChannels <= 0) {
                continue;
            }
            const QString id = deviceId(m_host, device, *info);
            if(!id.isEmpty()) {
                const QString name
                    = m_host == paASIO ? QString::fromLocal8Bit(info->name) : QString::fromUtf8(info->name);
                result.emplace_back(id, name);
            }
        }
    });
    return result;
}

bool DirectOutput::init(const AudioFormat& requested)
{
    uninit();
    m_error.clear();
    if(m_device.isEmpty() || m_device == u"default") {
        m_error = outputText(QT_TRANSLATE_NOOP("WindowsDirectOutput", "Select an audio device for this output."));
        return false;
    }

    m_format = requested;
    if(m_format.sampleFormat() == SampleFormat::U8) {
        m_format.setSampleFormat(SampleFormat::S16);
    }
    const auto sampleFormat = streamSampleFormat(m_format.sampleFormat());
    const auto channelMask  = orderedChannelMask(m_format);
    if(!m_format.isValid() || !sampleFormat || (m_host == paWDMKS && m_format.hasChannelLayout() && !channelMask)) {
        m_error = describeError(paSampleFormatNotSupported);
        return false;
    }

    const bool pack24     = sampleFormat == paInt24;
    const auto frameBytes = static_cast<size_t>(pack24 ? 3 * m_format.channelCount() : m_format.bytesPerFrame());
    m_bufferFrames        = m_format.framesForDuration(120);
    m_io                  = std::make_unique<IoContext>(m_bufferFrames, frameBytes);
    if(pack24) {
        m_packed24.resize(m_io->queue.capacity());
    }

    m_runtime->run([this, sampleFormat, channelMask] {
        const PaError ready = m_runtime->ensureInitialised();
        if(ready != paNoError) {
            m_error = describeError(ready);
            return;
        }
        const auto host = Pa_HostApiTypeIdToHostApiIndex(m_host);
        const auto* api = host >= 0 ? Pa_GetHostApiInfo(host) : nullptr;
        if(!api) {
            m_error
                = outputText(QT_TRANSLATE_NOOP("WindowsDirectOutput", "The audio driver interface is unavailable."));
            return;
        }

        PaDeviceIndex selected{paNoDevice};
        const PaDeviceInfo* deviceInfo{nullptr};
        for(int i{0}; i < api->deviceCount; ++i) {
            const auto device = Pa_HostApiDeviceIndexToDeviceIndex(host, i);
            const auto* info  = Pa_GetDeviceInfo(device);
            if(info && info->maxOutputChannels > 0 && m_device == deviceId(m_host, device, *info)) {
                selected   = device;
                deviceInfo = info;
                break;
            }
        }
        if(!deviceInfo) {
            m_error = describeError(paDeviceUnavailable);
            return;
        }
        if(m_format.channelCount() > deviceInfo->maxOutputChannels) {
            m_error = describeError(paInvalidChannelCount);
            return;
        }

        PaWinWDMKSInfo ksInfo{
            .size        = sizeof(PaWinWDMKSInfo),
            .hostApiType = paWDMKS,
            .version     = 1,
            .flags       = channelMask ? paWinWDMKSUseGivenChannelMask : 0UL,
            .noOfPackets = 0,
            .channelMask = channelMask,
        };
        const PaStreamParameters output{
            .device                    = selected,
            .channelCount              = m_format.channelCount(),
            .sampleFormat              = sampleFormat,
            .suggestedLatency          = deviceInfo->defaultLowOutputLatency,
            .hostApiSpecificStreamInfo = m_host == paWDMKS ? &ksInfo : nullptr,
        };
        const PaError result = Pa_OpenStream(&m_stream, nullptr, &output, m_format.sampleRate(),
                                             paFramesPerBufferUnspecified, paClipOff | paDitherOff, render, m_io.get());
        if(result != paNoError) {
            m_error  = describeError(result);
            m_stream = nullptr;
            return;
        }
        const auto* streamInfo = Pa_GetStreamInfo(m_stream);
        if(!streamInfo || streamInfo->sampleRate != m_format.sampleRate()) {
            Pa_CloseStream(m_stream);
            m_stream = nullptr;
            m_error  = describeError(paInvalidSampleRate);
            return;
        }
        m_outputLatency = streamInfo->outputLatency;
    });
    if(!m_stream) {
        uninit();
        if(m_error.isEmpty()) {
            m_error = describeError(paNotInitialized);
        }
        return false;
    }
    setProperty(ExactPcmTransportProperty, true);
    return true;
}

void DirectOutput::uninit()
{
    if(m_stream) {
        m_runtime->run([this] { Pa_CloseStream(m_stream); });
    }
    m_stream = nullptr;
    m_io.reset();
    m_packed24.clear();
    m_started      = false;
    m_failed       = false;
    m_nextCheck    = {};
    m_bufferFrames = 0;
}

void DirectOutput::fatalError(const QString& error)
{
    m_failed = true;
    m_error  = error;
    setPaused(true);
    Q_EMIT stateChanged(State::FatalError);
}

void DirectOutput::start()
{
    if(m_started || m_failed) {
        return;
    }
    PaError result{paNotInitialized};
    m_runtime->run([this, &result] { result = Pa_StartStream(m_stream); });
    if(result == paNoError) {
        m_started = true;
    }
    else {
        fatalError(describeError(result));
    }
}

void DirectOutput::reset()
{
    if(m_started) {
        PaError result{paNotInitialized};
        m_runtime->run([this, &result] { result = Pa_AbortStream(m_stream); });
        if(result != paNoError && result != paStreamIsStopped) {
            fatalError(describeError(result));
            return;
        }
        m_started = false;
    }
    m_io->queue.reader().skip(m_io->queue.readAvailable());
    setPaused(false);
}

void DirectOutput::drain()
{
    if(m_started && !m_failed && !m_io->paused.load(std::memory_order_relaxed)) {
        const auto limit = std::chrono::steady_clock::now() + 500ms;
        while(!m_io->queue.empty() && std::chrono::steady_clock::now() < limit) {
            QThread::msleep(2);
        }
    }
}

OutputState DirectOutput::currentState()
{
    const auto now = std::chrono::steady_clock::now();
    if(m_started && !m_failed && now >= m_nextCheck) {
        m_nextCheck = now + 250ms;
        PaError active{paNotInitialized};
        bool rateChanged{false};
        m_runtime->run([this, &active, &rateChanged] {
            active      = Pa_IsStreamActive(m_stream);
            rateChanged = active == 1 && m_host == paASIO && PaLoobarAsio_GetSampleRate() != m_format.sampleRate();
        });
        if(active != 1) {
            fatalError(active < 0 ? describeError(active)
                                  : outputText(QT_TRANSLATE_NOOP("WindowsDirectOutput",
                                                                 "The audio driver stopped playback.")));
        }
        else if(rateChanged) {
            fatalError(outputText(
                QT_TRANSLATE_NOOP("WindowsDirectOutput", "The ASIO clock changed the sample rate during playback.")));
        }
    }
    if(m_failed) {
        return {};
    }
    const auto queued = static_cast<int>(m_io->queue.readAvailable() / m_io->bytesPerFrame);
    return {m_bufferFrames - queued, queued, m_outputLatency + static_cast<double>(queued) / m_format.sampleRate()};
}

int DirectOutput::write(std::span<const std::byte> data, int frameCount)
{
    if(m_failed || frameCount <= 0) {
        return 0;
    }
    const auto frames = std::min({static_cast<size_t>(frameCount), data.size() / m_format.bytesPerFrame(),
                                  m_io->queue.writeAvailable() / m_io->bytesPerFrame});
    const auto bytes  = frames * m_io->bytesPerFrame;
    if(!m_packed24.empty()) {
        for(size_t sample{0}; sample < bytes / 3; ++sample) {
            // Drop the padding byte of each left-aligned little-endian 24-bit sample.
            std::memcpy(m_packed24.data() + sample * 3, data.data() + sample * 4 + 1, 3);
        }
        data = m_packed24;
    }
    return static_cast<int>(m_io->queue.writer().write(data.data(), bytes) / m_io->bytesPerFrame);
}
} // namespace

WindowsAudioPlugin::WindowsAudioPlugin()
    : m_runtime{std::make_shared<Runtime>()}
{ }

WindowsAudioPlugin::~WindowsAudioPlugin() = default;

void WindowsAudioPlugin::shutdown()
{
    m_runtime->shutdown();
}

std::vector<std::pair<QString, OutputCreator>> WindowsAudioPlugin::outputs() const
{
    return {
        {u"Windows ASIO"_s,
         [runtime = m_runtime] {
             return std::make_unique<DirectOutput>(runtime, paASIO);
         }},
        {u"Windows Kernel Streaming"_s,
         [runtime = m_runtime] {
             return std::make_unique<DirectOutput>(runtime, paWDMKS);
         }},
    };
}
} // namespace Fooyin::WindowsAudio

#include "moc_winproaudioplugin.cpp"
