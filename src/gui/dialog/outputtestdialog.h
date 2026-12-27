// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <core/engine/audiooutput.h>

#include <QString>

class QWidget;

namespace Fooyin {
class EngineController;
class AudioBuffer;

void showOutputTestDialog(EngineController* engine, const QString& backend, const QString& device, QWidget* parent);
[[nodiscard]] bool playDiagnosticBuffer(AudioOutput& output, const AudioBuffer& source);
} // namespace Fooyin
