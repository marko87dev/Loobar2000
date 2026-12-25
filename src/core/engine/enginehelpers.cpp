/*
 * Fooyin
 * Copyright © 2026, Luke Taylor <luket@pm.me>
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

#include "enginehelpers.h"

#include <core/track.h>

namespace Fooyin {
Engine::PcmPathState classifyPcmPath(const AudioFormat& source, const Engine::PlaybackOutputInfo& output,
                                     bool exactTransport, bool dither, bool fades)
{
    using enum Engine::PcmPathState;
    if(!source.isValid() || !output.format.isValid()) {
        return Unavailable;
    }
    if(!exactTransport) {
        return OutputUnconfirmed;
    }
    auto expected = normaliseChannelLayout(source);
    expected.setSampleFormat(output.format.sampleFormat());
    const auto integerPrecision = [](SampleFormat sampleFormat) {
        switch(sampleFormat) {
            case SampleFormat::U8:
                return 8;
            case SampleFormat::S16:
                return 16;
            case SampleFormat::S24In32:
                return 24;
            case SampleFormat::S32:
                return 32;
            default:
                return 0;
        }
    };
    const int sourceBits = integerPrecision(source.sampleFormat());
    if(sourceBits == 0 || integerPrecision(output.format.sampleFormat()) < sourceBits
       || expected != normaliseChannelLayout(output.format)) {
        return FormatChanged;
    }
    if(!output.dsps.empty()) {
        return Dsp;
    }
    if(output.replayGain.source != Engine::ReplayGainSource::None
       && output.replayGain.processing != Engine::NoProcessing) {
        return ReplayGain;
    }
    if(output.volume != 1.0) {
        return Volume;
    }
    if(dither) {
        return Dither;
    }
    if(fades) {
        return Fades;
    }
    return BitPerfect;
}

bool sameTrackIdentity(const Track& lhs, const Track& rhs)
{
    return lhs.sameIdentityAs(rhs);
}

bool sameTrackSegment(const Track& lhs, const Track& rhs)
{
    if(!lhs.isValid() || !rhs.isValid()) {
        return false;
    }

    return lhs.filepath() == rhs.filepath() && lhs.subsong() == rhs.subsong() && lhs.offset() == rhs.offset()
        && lhs.duration() == rhs.duration();
}

bool isContiguousSameFileSegment(const Track& currentTrack, const Track& nextTrack)
{
    if(!currentTrack.isValid() || !nextTrack.isValid()) {
        return false;
    }

    return currentTrack.isSameStreamSegment() && nextTrack.isSameStreamSegment()
        && currentTrack.segmentType() == nextTrack.segmentType() && nextTrack.filepath() == currentTrack.filepath()
        && nextTrack.offset() == currentTrack.offset() + currentTrack.duration();
}

bool isMultiTrackFileTransition(const Track& currentTrack, const Track& nextTrack)
{
    if(!currentTrack.isValid() || !nextTrack.isValid()) {
        return false;
    }

    if(nextTrack.filepath() != currentTrack.filepath()) {
        return false;
    }

    // Same physical file, but different logical segment metadata.
    return !sameTrackSegment(currentTrack, nextTrack);
}

uint64_t relativeTrackPositionMs(uint64_t absolutePosMs, uint64_t offsetMs)
{
    return absolutePosMs >= offsetMs ? absolutePosMs - offsetMs : 0;
}

uint64_t absoluteTrackPositionMs(uint64_t streamPosMs, uint64_t streamOriginMs)
{
    return saturatingAdd(streamOriginMs, streamPosMs);
}

uint64_t relativeTrackPositionMs(uint64_t streamPosMs, uint64_t streamOriginMs, uint64_t trackOffsetMs)
{
    return relativeTrackPositionMs(absoluteTrackPositionMs(streamPosMs, streamOriginMs), trackOffsetMs);
}

bool shouldEmitTrackEndOnce(Track& lastEndedTrack, const Track& currentTrack)
{
    if(sameTrackSegment(lastEndedTrack, currentTrack)) {
        return false;
    }

    lastEndedTrack = currentTrack;
    return true;
}

AudioFormat normaliseChannelLayout(const AudioFormat& format)
{
    if(!format.isValid()) {
        return format;
    }

    const int channels = format.channelCount();
    if(channels <= 0 || channels > 8) {
        return format;
    }

    bool needsInference = !format.hasChannelLayout();
    if(!needsInference) {
        for(int i{0}; i < channels; ++i) {
            if(format.channelPosition(i) == Fooyin::AudioFormat::ChannelPosition::UnknownPosition) {
                needsInference = true;
                break;
            }
        }
    }

    if(!needsInference) {
        return format;
    }

    auto inferred{format};
    const auto fallback = Fooyin::AudioFormat::defaultChannelLayoutForChannelCount(channels);
    inferred.setChannelLayout(fallback);

    return inferred;
}
} // namespace Fooyin
