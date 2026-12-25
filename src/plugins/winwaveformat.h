// SPDX-License-Identifier: GPL-3.0-or-later
// Channel positions from the Fooyin WASAPI backend, copyright 2026 Luke Taylor.

#pragma once

#include <core/engine/audioformat.h>

// clang-format off
#include <windows.h>
#include <mmreg.h>
#include <ks.h>
#include <ksmedia.h>
// clang-format on

namespace Fooyin::WindowsAudio {
using ChannelPosition = AudioFormat::ChannelPosition;

inline DWORD channelMaskForPosition(const ChannelPosition position)
{
    switch(position) {
        case(ChannelPosition::FrontLeft):
            return SPEAKER_FRONT_LEFT;
        case(ChannelPosition::FrontRight):
            return SPEAKER_FRONT_RIGHT;
        case(ChannelPosition::FrontCenter):
            return SPEAKER_FRONT_CENTER;
        case(ChannelPosition::LFE):
            return SPEAKER_LOW_FREQUENCY;
        case(ChannelPosition::BackLeft):
            return SPEAKER_BACK_LEFT;
        case(ChannelPosition::BackRight):
            return SPEAKER_BACK_RIGHT;
        case(ChannelPosition::FrontLeftOfCenter):
            return SPEAKER_FRONT_LEFT_OF_CENTER;
        case(ChannelPosition::FrontRightOfCenter):
            return SPEAKER_FRONT_RIGHT_OF_CENTER;
        case(ChannelPosition::BackCenter):
            return SPEAKER_BACK_CENTER;
        case(ChannelPosition::SideLeft):
            return SPEAKER_SIDE_LEFT;
        case(ChannelPosition::SideRight):
            return SPEAKER_SIDE_RIGHT;
        case(ChannelPosition::TopCenter):
            return SPEAKER_TOP_CENTER;
        case(ChannelPosition::TopFrontLeft):
            return SPEAKER_TOP_FRONT_LEFT;
        case(ChannelPosition::TopFrontCenter):
            return SPEAKER_TOP_FRONT_CENTER;
        case(ChannelPosition::TopFrontRight):
            return SPEAKER_TOP_FRONT_RIGHT;
        case(ChannelPosition::TopBackLeft):
            return SPEAKER_TOP_BACK_LEFT;
        case(ChannelPosition::TopBackCenter):
            return SPEAKER_TOP_BACK_CENTER;
        case(ChannelPosition::TopBackRight):
            return SPEAKER_TOP_BACK_RIGHT;
        case(ChannelPosition::UnknownPosition):
        case(ChannelPosition::LFE2):
        case(ChannelPosition::TopSideLeft):
        case(ChannelPosition::TopSideRight):
        case(ChannelPosition::BottomFrontCenter):
        case(ChannelPosition::BottomFrontLeft):
        case(ChannelPosition::BottomFrontRight):
        default:
            return 0;
    }
}

} // namespace Fooyin::WindowsAudio
