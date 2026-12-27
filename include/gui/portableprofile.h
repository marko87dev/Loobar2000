// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "fygui_export.h"

class QWidget;

namespace Fooyin {
class EngineController;
namespace Gui {
FYGUI_EXPORT void applyScheduledProfile();
void exportPortableProfile(QWidget* parent);
void importPortableProfile(EngineController* engine, QWidget* parent);
void restorePortableProfile(QWidget* parent);
} // namespace Gui
} // namespace Fooyin
