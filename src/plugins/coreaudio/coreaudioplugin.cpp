// SPDX-License-Identifier: GPL-3.0-or-later

#include "coreaudioplugin.h"

#include <utils/lockfreeringbuffer.h>

#include <CoreAudio/CoreAudio.h>
#include <CoreFoundation/CoreFoundation.h>
#include <QCoreApplication>
#include <QLoggingCategory>
#include <QVariant>

#include <algorithm>
#include <cstring>
#include <optional>
#include <string>
#include <thread>
#include <unistd.h>

namespace {
Q_LOGGING_CATEGORY(CORE_AUDIO, "loobar2000.coreaudio")

using namespace std::chrono_literals;
using namespace Qt::StringLiterals;
using Fooyin::SampleFormat;

constexpr AudioObjectPropertyAddress propertyAddress(AudioObjectPropertySelector selector,
                                                     AudioObjectPropertyScope scope = kAudioObjectPropertyScopeGlobal)
{
    return {selector, scope, kAudioObjectPropertyElementMain};
}

constexpr auto HogMode        = propertyAddress(kAudioDevicePropertyHogMode);
constexpr auto NominalRate    = propertyAddress(kAudioDevicePropertyNominalSampleRate);
constexpr auto OutputStreams  = propertyAddress(kAudioDevicePropertyStreams, kAudioDevicePropertyScopeOutput);
constexpr auto PhysicalFormat = propertyAddress(kAudioStreamPropertyPhysicalFormat);
constexpr auto VirtualFormat  = propertyAddress(kAudioStreamPropertyVirtualFormat);

template <typename T>
std::optional<T> readProperty(AudioObjectID object, const AudioObjectPropertyAddress& address)
{
    T value{};
    UInt32 size = sizeof(value);
    if(AudioObjectGetPropertyData(object, &address, 0, nullptr, &size, &value) != noErr || size != sizeof(value)) {
        return std::nullopt;
    }
    return value;
}

template <typename T>
bool writeProperty(AudioObjectID object, const AudioObjectPropertyAddress& address, const T& value)
{
    return AudioObjectSetPropertyData(object, &address, 0, nullptr, sizeof(value), &value) == noErr;
}

std::optional<AudioStreamID> outputStream(AudioDeviceID device)
{
    UInt32 size{};
    if(AudioObjectGetPropertyDataSize(device, &OutputStreams, 0, nullptr, &size) != noErr
       || size != sizeof(AudioStreamID)) {
        return std::nullopt;
    }
    return readProperty<AudioStreamID>(device, OutputStreams);
}

QString readString(AudioObjectID object, AudioObjectPropertySelector selector)
{
    const auto value = readProperty<CFStringRef>(object, propertyAddress(selector));
    if(!value || !*value) {
        return {};
    }

    const auto length = CFStringGetLength(*value);
    std::u16string result(static_cast<size_t>(length), u'\0');
    CFStringGetCharacters(*value, CFRangeMake(0, length), reinterpret_cast<UniChar*>(result.data()));
    CFRelease(*value);
    return QString::fromStdU16String(result);
}

std::vector<AudioDeviceID> devices()
{
    constexpr auto address = propertyAddress(kAudioHardwarePropertyDevices);
    UInt32 size{};
    if(AudioObjectGetPropertyDataSize(kAudioObjectSystemObject, &address, 0, nullptr, &size) != noErr || !size) {
        return {};
    }
    std::vector<AudioDeviceID> result(size / sizeof(AudioDeviceID));
    if(size % sizeof(AudioDeviceID) != 0
       || AudioObjectGetPropertyData(kAudioObjectSystemObject, &address, 0, nullptr, &size, result.data()) != noErr) {
        return {};
    }
    result.resize(size / sizeof(AudioDeviceID));
    return result;
}

bool samePcmLayout(const AudioStreamBasicDescription& a, const AudioStreamBasicDescription& b)
{
    constexpr auto relevantFlags = kAudioFormatFlagIsFloat | kAudioFormatFlagIsBigEndian
                                 | kAudioFormatFlagIsSignedInteger | kAudioFormatFlagIsPacked
                                 | kAudioFormatFlagIsAlignedHigh | kAudioFormatFlagIsNonInterleaved;
    return a.mSampleRate == b.mSampleRate && a.mFormatID == b.mFormatID
        && (a.mFormatFlags & relevantFlags) == (b.mFormatFlags & relevantFlags) && a.mBytesPerFrame == b.mBytesPerFrame
        && a.mChannelsPerFrame == b.mChannelsPerFrame && a.mBitsPerChannel == b.mBitsPerChannel
        && a.mFramesPerPacket == b.mFramesPerPacket && a.mBytesPerPacket == b.mBytesPerPacket;
}

SampleFormat physicalSampleFormat(const AudioStreamBasicDescription& format)
{
    if(format.mFormatID != kAudioFormatLinearPCM || format.mFramesPerPacket != 1
       || format.mBytesPerFrame != format.mBytesPerPacket || format.mChannelsPerFrame < 1
       || format.mChannelsPerFrame > 2 || format.mBytesPerFrame % format.mChannelsPerFrame != 0
       || (format.mFormatFlags & (kAudioFormatFlagIsBigEndian | kAudioFormatFlagIsNonInterleaved))) {
        return SampleFormat::Unknown;
    }

    const auto bytes = format.mBytesPerFrame / format.mChannelsPerFrame;
    if(format.mFormatFlags & kAudioFormatFlagIsFloat) {
        if(bytes == 4 && format.mBitsPerChannel == 32) {
            return SampleFormat::F32;
        }
        return bytes == 8 && format.mBitsPerChannel == 64 ? SampleFormat::F64 : SampleFormat::Unknown;
    }
    if(!(format.mFormatFlags & kAudioFormatFlagIsSignedInteger)) {
        return SampleFormat::Unknown;
    }
    if(bytes == 2 && format.mBitsPerChannel == 16) {
        return SampleFormat::S16;
    }
    if(format.mBitsPerChannel == 24
       && (bytes == 3 || (bytes == 4 && (format.mFormatFlags & kAudioFormatFlagIsAlignedHigh)))) {
        return SampleFormat::S24In32;
    }
    return bytes == 4 && format.mBitsPerChannel == 32 ? SampleFormat::S32 : SampleFormat::Unknown;
}

bool preservesPrecision(SampleFormat requested, SampleFormat physical)
{
    if(requested == physical) {
        return physical != SampleFormat::Unknown;
    }
    switch(physical) {
        case SampleFormat::S16:
            return requested == SampleFormat::U8;
        case SampleFormat::S24In32:
            return requested == SampleFormat::U8 || requested == SampleFormat::S16;
        case SampleFormat::S32:
            return requested == SampleFormat::U8 || requested == SampleFormat::S16
                || requested == SampleFormat::S24In32;
        default:
            return false;
    }
}

template <typename Condition>
bool waitForHardware(Condition condition)
{
    for(int attempt{0}; attempt < 50; ++attempt) {
        if(condition()) {
            return true;
        }
        std::this_thread::sleep_for(10ms);
    }
    return condition();
}

QString outputText(const char* message)
{
    return QCoreApplication::translate("CoreAudioOutput", message);
}

struct IoContext
{
    IoContext(int frames, UInt32 frameBytes, UInt32 channelCount)
        : ring(static_cast<size_t>(frames) * frameBytes)
        , bytesPerFrame{frameBytes}
        , channels{channelCount}
    { }

    Fooyin::LockFreeRingBuffer<std::byte> ring;
    const size_t bytesPerFrame;
    const UInt32 channels;
    std::atomic<bool> paused{false};
    std::atomic<bool> layoutChanged{false};
};

OSStatus render(AudioObjectID, const AudioTimeStamp*, const AudioBufferList*, const AudioTimeStamp*,
                AudioBufferList* output, const AudioTimeStamp*, void* clientData)
{
    auto& context = *static_cast<IoContext*>(clientData);
    if(!output || output->mNumberBuffers == 0) {
        return noErr;
    }
    for(UInt32 index{0}; index < output->mNumberBuffers; ++index) {
        const auto& buffer = output->mBuffers[index];
        if(buffer.mData) {
            std::memset(buffer.mData, 0, buffer.mDataByteSize);
        }
    }
    const auto& buffer = output->mBuffers[0];
    if(output->mNumberBuffers != 1 || buffer.mNumberChannels != context.channels
       || buffer.mDataByteSize % context.bytesPerFrame != 0) {
        context.layoutChanged.store(true, std::memory_order_relaxed);
        return noErr;
    }
    if(buffer.mData && !context.paused.load(std::memory_order_relaxed)) {
        context.ring.reader().read(static_cast<std::byte*>(buffer.mData), buffer.mDataByteSize);
    }
    return noErr;
}

class CoreAudioOutput : public Fooyin::AudioOutput
{
public:
    ~CoreAudioOutput() override
    {
        uninit();
    }

    bool init(const Fooyin::AudioFormat& format) override;
    void uninit() override;
    void reset() override;
    void start() override;
    void drain() override;
    Fooyin::OutputState currentState() override;
    Fooyin::OutputDevices getAllDevices(bool) override;
    int write(std::span<const std::byte> data, int frameCount) override;

    bool initialised() const override
    {
        return m_proc != nullptr;
    }
    int bufferSize() const override
    {
        return m_bufferFrames;
    }
    QString device() const override
    {
        return m_uid;
    }
    QString error() const override
    {
        return m_error;
    }
    Fooyin::AudioFormat format() const override
    {
        return m_format;
    }
    bool supportsVolumeControl() const override
    {
        return false;
    }
    void setDevice(const QString& uid) override
    {
        m_uid = uid;
    }
    void setPaused(bool pause) override
    {
        m_io->paused.store(pause, std::memory_order_relaxed);
    }

private:
    bool fail(const QString& error);
    void runtimeError(const QString& error);

    QString m_uid;
    QString m_error;
    Fooyin::AudioFormat m_format;
    AudioDeviceID m_device{kAudioObjectUnknown};
    AudioStreamID m_stream{kAudioObjectUnknown};
    AudioDeviceIOProcID m_proc{nullptr};
    std::optional<Float64> m_originalRate;
    std::optional<AudioStreamBasicDescription> m_originalVirtual;
    AudioStreamBasicDescription m_streamFormat{};
    std::unique_ptr<IoContext> m_io;
    std::vector<std::byte> m_packed24;
    int m_bufferFrames{};
    UInt32 m_latencyFrames{};
    bool m_started{false};
    bool m_ownsDevice{false};
    bool m_failed{false};
    std::chrono::steady_clock::time_point m_nextCheck{};
};

bool CoreAudioOutput::init(const Fooyin::AudioFormat& format)
{
    uninit();
    m_error.clear();
    if(m_uid.isEmpty() || m_uid == u"default") {
        return fail(
            outputText(QT_TRANSLATE_NOOP("CoreAudioOutput", "Select a Core Audio device for exclusive playback.")));
    }
    for(const auto candidate : devices()) {
        if(readString(candidate, kAudioDevicePropertyDeviceUID) == m_uid) {
            m_device = candidate;
            break;
        }
    }
    if(m_device == kAudioObjectUnknown) {
        return fail(outputText(QT_TRANSLATE_NOOP("CoreAudioOutput", "The selected Core Audio device is unavailable.")));
    }

    const auto owner = readProperty<pid_t>(m_device, HogMode);
    if(owner && *owner != -1) {
        return fail(outputText(QT_TRANSLATE_NOOP("CoreAudioOutput", "The Core Audio device is already reserved.")));
    }
    const pid_t toggle{-1};
    if(!owner || !writeProperty(m_device, HogMode, toggle)) {
        return fail(outputText(QT_TRANSLATE_NOOP("CoreAudioOutput", "Core Audio could not reserve exclusive access.")));
    }
    m_ownsDevice = true;
    if(readProperty<pid_t>(m_device, HogMode) != getpid()) {
        return fail(outputText(QT_TRANSLATE_NOOP("CoreAudioOutput", "Core Audio could not reserve exclusive access.")));
    }

    const auto unsupported = [] {
        return outputText(QT_TRANSLATE_NOOP(
            "CoreAudioOutput", "The device cannot use the exact sample rate, channel layout or PCM precision."));
    };
    const auto originalRate = readProperty<Float64>(m_device, NominalRate);
    const auto stream       = outputStream(m_device);
    if(!format.isValid() || format.channelCount() > 2 || !originalRate || !stream) {
        return fail(unsupported());
    }
    const Float64 requestedRate = format.sampleRate();
    if(*originalRate != requestedRate) {
        if(!writeProperty(m_device, NominalRate, requestedRate)) {
            return fail(unsupported());
        }
        m_originalRate = originalRate;
        if(!waitForHardware(
               [this, requestedRate] { return readProperty<Float64>(m_device, NominalRate) == requestedRate; })) {
            return fail(unsupported());
        }
    }

    m_stream                   = *stream;
    const auto physical        = readProperty<AudioStreamBasicDescription>(m_stream, PhysicalFormat);
    const auto originalVirtual = readProperty<AudioStreamBasicDescription>(m_stream, VirtualFormat);
    if(!physical || !originalVirtual || physical->mSampleRate != requestedRate
       || physical->mChannelsPerFrame != static_cast<UInt32>(format.channelCount())) {
        return fail(unsupported());
    }
    const auto sampleFormat = physicalSampleFormat(*physical);
    if(!preservesPrecision(format.sampleFormat(), sampleFormat)) {
        return fail(unsupported());
    }
    if(!samePcmLayout(*physical, *originalVirtual)) {
        if(!writeProperty(m_stream, VirtualFormat, *physical)) {
            return fail(unsupported());
        }
        m_originalVirtual = originalVirtual;
        if(!waitForHardware([this, &physical] {
               const auto actual = readProperty<AudioStreamBasicDescription>(m_stream, VirtualFormat);
               return actual && samePcmLayout(*actual, *physical);
           })) {
            return fail(unsupported());
        }
    }

    const auto period = readProperty<UInt32>(m_device, propertyAddress(kAudioDevicePropertyBufferFrameSize));
    if(!period || *period == 0 || *period > 65536) {
        return fail(outputText(QT_TRANSLATE_NOOP("CoreAudioOutput", "Core Audio returned an unusable buffer size.")));
    }
    constexpr auto scope = kAudioObjectPropertyScopeOutput;
    m_latencyFrames = *period
                    + readProperty<UInt32>(m_device, propertyAddress(kAudioDevicePropertyLatency, scope)).value_or(0)
                    + readProperty<UInt32>(m_stream, propertyAddress(kAudioStreamPropertyLatency)).value_or(0);
    m_bufferFrames  = std::max(static_cast<int>(*period) * 2, format.framesForDuration(100));
    m_format        = format;
    m_format.setSampleFormat(sampleFormat);
    m_streamFormat = *physical;
    m_io           = std::make_unique<IoContext>(m_bufferFrames, physical->mBytesPerFrame, physical->mChannelsPerFrame);
    if(sampleFormat == SampleFormat::S24In32 && m_format.bytesPerFrame() != static_cast<int>(m_io->bytesPerFrame)) {
        m_packed24.resize(m_io->ring.capacity());
    }
    if(AudioDeviceCreateIOProcID(m_device, render, m_io.get(), &m_proc) != noErr) {
        return fail(
            outputText(QT_TRANSLATE_NOOP("CoreAudioOutput", "Could not create the Core Audio playback stream.")));
    }
    setProperty(Fooyin::ExactPcmTransportProperty, true);
    return true;
}

void CoreAudioOutput::uninit()
{
    if(m_proc) {
        if(m_started) {
            AudioDeviceStop(m_device, m_proc);
        }
        const auto status = AudioDeviceDestroyIOProcID(m_device, m_proc);
        if(status != noErr && status != kAudioHardwareBadDeviceError && status != kAudioHardwareBadObjectError) {
            // A driver retaining the callback must retain its data, which contains no backend pointers.
            m_io->paused.store(true, std::memory_order_relaxed);
            (void)m_io.release();
            qCWarning(CORE_AUDIO) << "Could not destroy Core Audio IOProc:" << status;
        }
    }
    if(m_ownsDevice && readProperty<pid_t>(m_device, HogMode) == getpid()) {
        if(m_originalVirtual && !writeProperty(m_stream, VirtualFormat, *m_originalVirtual)) {
            qCWarning(CORE_AUDIO) << "Could not restore the Core Audio virtual format";
        }
        if(m_originalRate && !writeProperty(m_device, NominalRate, *m_originalRate)) {
            qCWarning(CORE_AUDIO) << "Could not restore the Core Audio sample rate";
        }
        if(!writeProperty(m_device, HogMode, pid_t{-1})) {
            qCWarning(CORE_AUDIO) << "Could not release exclusive Core Audio access";
        }
    }
    m_io.reset();
    m_packed24.clear();
    m_originalVirtual.reset();
    m_originalRate.reset();
    m_device       = kAudioObjectUnknown;
    m_stream       = kAudioObjectUnknown;
    m_proc         = nullptr;
    m_ownsDevice   = false;
    m_started      = false;
    m_failed       = false;
    m_nextCheck    = {};
    m_bufferFrames = 0;
}

bool CoreAudioOutput::fail(const QString& error)
{
    uninit();
    m_error = error;
    return false;
}

void CoreAudioOutput::runtimeError(const QString& error)
{
    if(!m_failed) {
        m_failed = true;
        m_error  = error;
        setPaused(true);
        Q_EMIT stateChanged(State::FatalError);
    }
}

void CoreAudioOutput::start()
{
    if(!m_started && !m_failed) {
        if(AudioDeviceStart(m_device, m_proc) == noErr) {
            m_started = true;
        }
        else {
            runtimeError(
                outputText(QT_TRANSLATE_NOOP("CoreAudioOutput", "Could not start exclusive Core Audio playback.")));
        }
    }
}

void CoreAudioOutput::reset()
{
    if(m_started && AudioDeviceStop(m_device, m_proc) != noErr) {
        runtimeError(outputText(QT_TRANSLATE_NOOP("CoreAudioOutput", "Could not stop the Core Audio stream.")));
        return;
    }
    m_started = false;
    m_io->ring.reader().skip(m_io->ring.readAvailable());
    setPaused(false);
}

void CoreAudioOutput::drain()
{
    if(m_started && !m_io->paused.load(std::memory_order_relaxed)) {
        const auto limit = std::chrono::steady_clock::now() + 500ms;
        while(!m_io->ring.empty() && std::chrono::steady_clock::now() < limit) {
            std::this_thread::sleep_for(2ms);
        }
    }
}

Fooyin::OutputState CoreAudioOutput::currentState()
{
    const auto now = std::chrono::steady_clock::now();
    if(!m_failed && now >= m_nextCheck) {
        m_nextCheck         = now + 250ms;
        const auto actual   = readProperty<AudioStreamBasicDescription>(m_stream, VirtualFormat);
        const auto physical = readProperty<AudioStreamBasicDescription>(m_stream, PhysicalFormat);
        if(readProperty<pid_t>(m_device, HogMode) != getpid() || !actual || !physical
           || !samePcmLayout(*actual, m_streamFormat) || !samePcmLayout(*physical, m_streamFormat)
           || m_io->layoutChanged.load(std::memory_order_relaxed)) {
            runtimeError(outputText(QT_TRANSLATE_NOOP(
                "CoreAudioOutput", "The exclusive Core Audio device or format changed during playback.")));
        }
    }
    if(m_failed) {
        return {};
    }
    const int queued = static_cast<int>(m_io->ring.readAvailable() / m_io->bytesPerFrame);
    return {m_bufferFrames - queued, queued, (static_cast<double>(queued) + m_latencyFrames) / m_format.sampleRate()};
}

int CoreAudioOutput::write(std::span<const std::byte> data, int frameCount)
{
    if(m_failed || frameCount <= 0) {
        return 0;
    }
    const auto inputStride = static_cast<size_t>(m_format.bytesPerFrame());
    const auto frames      = std::min({static_cast<size_t>(frameCount), data.size() / inputStride,
                                       m_io->ring.writeAvailable() / m_io->bytesPerFrame});
    const auto bytes       = frames * m_io->bytesPerFrame;
    if(!m_packed24.empty()) {
        // The engine delivers left-aligned 24-bit values in little-endian 32-bit words.
        // Drop the padding byte without converting the sample.
        for(size_t sample{0}; sample < bytes / 3; ++sample) {
            std::memcpy(m_packed24.data() + sample * 3, data.data() + sample * 4 + 1, 3);
        }
        data = m_packed24;
    }
    return static_cast<int>(m_io->ring.writer().write(data.data(), bytes) / m_io->bytesPerFrame);
}

Fooyin::OutputDevices CoreAudioOutput::getAllDevices(bool)
{
    Fooyin::OutputDevices result;
    for(const auto device : devices()) {
        Boolean settable{false};
        if(AudioObjectIsPropertySettable(device, &HogMode, &settable) != noErr || !settable || !outputStream(device)) {
            continue;
        }
        const auto uid  = readString(device, kAudioDevicePropertyDeviceUID);
        const auto name = readString(device, kAudioObjectPropertyName);
        if(!uid.isEmpty() && !name.isEmpty()) {
            result.emplace_back(
                uid, outputText(QT_TRANSLATE_NOOP("CoreAudioOutput", "%1 (Exclusive, exact format)")).arg(name));
        }
    }
    return result;
}
} // namespace

namespace Fooyin::CoreAudio {
QString CoreAudioPlugin::name() const
{
    return u"macOS Core Audio"_s;
}

OutputCreator CoreAudioPlugin::creator() const
{
    return [] {
        return std::make_unique<CoreAudioOutput>();
    };
}
} // namespace Fooyin::CoreAudio

#include "moc_coreaudioplugin.cpp"
