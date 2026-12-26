// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <core/track.h>
#include <gui/fywidget.h>

class QLabel;

namespace Fooyin {
class ActionManager;
class CoverProvider;
class ElidedLabel;
class OutputProfileManager;
class PlayerController;
class SettingsManager;

class PlaybackDock : public FyWidget
{
    Q_OBJECT

public:
    PlaybackDock(ActionManager* actions, PlayerController* player, CoverProvider* covers, OutputProfileManager* outputs,
                 SettingsManager* settings, QWidget* parent = nullptr);

    [[nodiscard]] QString name() const override;
    [[nodiscard]] QString layoutName() const override;

protected:
    void paintEvent(QPaintEvent* event) override;
    void changeEvent(QEvent* event) override;

private:
    void updateTrack();
    void updateArtwork();
    void updateOutputFormat();

    PlayerController* m_player;
    CoverProvider* m_covers;
    QLabel* m_artwork;
    ElidedLabel* m_title;
    ElidedLabel* m_artist;
    ElidedLabel* m_format;
    Track m_track;
};
} // namespace Fooyin
