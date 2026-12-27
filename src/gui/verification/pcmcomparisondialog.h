// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <core/track.h>

#include <memory>

class QWidget;

namespace Fooyin {
class AudioLoader;
class EngineController;

void showPcmComparison(std::shared_ptr<AudioLoader> loader, const TrackList& tracks, EngineController* engine,
                       const QString& outputSetting, QWidget* parent);
} // namespace Fooyin
