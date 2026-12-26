// SPDX-License-Identifier: GPL-3.0-or-later

#include "playbackdock.h"

#include "outputselector.h"
#include "playercontrol.h"
#include "seekbar.h"
#include "volumecontrol.h"

#include <core/player/playercontroller.h>
#include <gui/coverprovider.h>
#include <gui/iconloader.h>
#include <gui/widgets/elidedlabel.h>

#include <QEvent>
#include <QHBoxLayout>
#include <QJsonObject>
#include <QLocale>
#include <QPainter>
#include <QPainterPath>
#include <QVBoxLayout>

using namespace Qt::StringLiterals;

namespace Fooyin {
namespace {
constexpr int CoverSize = 52;
}

PlaybackDock::PlaybackDock(ActionManager* actions, PlayerController* player, CoverProvider* covers,
                           OutputProfileManager* outputs, SettingsManager* settings, QWidget* parent)
    : FyWidget{parent}
    , m_player{player}
    , m_covers{covers}
    , m_artwork{new QLabel(this)}
    , m_title{new ElidedLabel(this)}
    , m_artist{new ElidedLabel(this)}
    , m_format{new ElidedLabel(this)}
{
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    auto* layout = new QHBoxLayout(this);
    layout->setContentsMargins(24, 13, 24, 13);
    layout->setSpacing(18);

    m_artwork->setFixedSize(CoverSize, CoverSize);
    m_title->setTextFormat(Qt::PlainText);
    m_artist->setTextFormat(Qt::PlainText);
    m_title->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
    m_artist->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
    auto font = m_title->font();
    font.setBold(true);
    m_title->setFont(font);
    m_artist->setForegroundRole(QPalette::PlaceholderText);
    m_format->setForegroundRole(QPalette::PlaceholderText);
    auto* metadata = new QVBoxLayout;
    metadata->setSpacing(2);
    metadata->addStretch();
    metadata->addWidget(m_title);
    metadata->addWidget(m_artist);
    metadata->addWidget(m_format);
    metadata->addStretch();
    auto* identity = new QHBoxLayout;
    identity->setSpacing(11);
    identity->addWidget(m_artwork);
    identity->addLayout(metadata, 1);
    layout->addLayout(identity, 2);

    auto* transport = new PlayerControl(actions, player, settings, this);
    transport->loadLayoutData({{u"ShowStop"_s, false}, {u"Orientation"_s, Qt::Horizontal}});
    transport->setProminent();
    auto* seek = new SeekBar(actions, player, settings, this);
    seek->loadLayoutData({{u"Orientation"_s, Qt::Horizontal}});
    auto* center = new QVBoxLayout;
    center->setSpacing(3);
    center->addWidget(transport, 0, Qt::AlignHCenter);
    center->addWidget(seek);
    layout->addLayout(center, 5);

    auto* output = new OutputSelector(outputs, settings, this);
    output->loadLayoutData({{u"ShowLabel"_s, false}});
    auto* volume = new VolumeControl(actions, settings, this);
    volume->loadLayoutData({{u"Orientation"_s, Qt::Horizontal}});
    auto* right = new QWidget(this);
    right->setMaximumWidth(195);
    auto* rightLayout = new QVBoxLayout(right);
    rightLayout->setContentsMargins(0, 0, 0, 0);
    rightLayout->setSpacing(5);
    rightLayout->addWidget(output);
    rightLayout->addWidget(volume);
    layout->addWidget(right, 2, Qt::AlignVCenter);

    connect(m_player, &PlayerController::currentTrackChanged, this, &PlaybackDock::updateTrack);
    connect(m_player, &PlayerController::currentTrackUpdated, this, &PlaybackDock::updateTrack);
    connect(m_player, &PlayerController::playStateChanged, this, &PlaybackDock::updateTrack);
    connect(m_player, &PlayerController::playbackOutputInfoChanged, this, &PlaybackDock::updateOutputFormat);
    connect(m_covers, &CoverProvider::coverAdded, this, [this](const Track& track) {
        if(track.sameIdentityAs(m_track)) {
            updateArtwork();
        }
    });
    updateTrack();
}

QString PlaybackDock::name() const
{
    return tr("Playback Dock");
}

QString PlaybackDock::layoutName() const
{
    return u"PlaybackDock"_s;
}

void PlaybackDock::updateTrack()
{
    const Track track         = m_player->currentTrack();
    const bool artworkChanged = !track.sameIdentityAs(m_track) || track.isValid() != m_track.isValid();
    m_track                   = track;
    m_title->setText(track.isValid() ? (track.title().isEmpty() ? track.filename() : track.title())
                                     : tr("Nothing playing"));
    m_artist->setText(track.artist());
    m_artist->setVisible(!track.artist().isEmpty());
    if(artworkChanged || m_artwork->pixmap().isNull()) {
        updateArtwork();
    }
    updateOutputFormat();
}

void PlaybackDock::updateArtwork()
{
    const qreal ratio = devicePixelRatioF();
    const int pixels  = qRound(CoverSize * ratio);
    const QSize size{pixels, pixels};
    QPixmap tile(size);
    tile.setDevicePixelRatio(ratio);
    tile.fill(Qt::transparent);
    QPainter painter(&tile);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setRenderHint(QPainter::SmoothPixmapTransform);
    QPainterPath clip;
    const QRectF rect{0, 0, CoverSize, CoverSize};
    clip.addRoundedRect(rect, 9, 9);
    painter.setClipPath(clip);
    painter.fillRect(rect, palette().button());
    if(m_track.isValid()) {
        const auto cover = m_covers->trackCoverThumbnail(m_track, size);
        if(!cover.isNull()) {
            const auto scaled = cover.scaled(size, Qt::KeepAspectRatioByExpanding, Qt::SmoothTransformation);
            painter.drawPixmap(rect, scaled,
                               QRectF{(scaled.width() - pixels) / 2.0, (scaled.height() - pixels) / 2.0, double(pixels),
                                      double(pixels)});
        }
    }
    else {
        Gui::applicationIcon().paint(&painter, QRect{12, 12, 28, 28});
    }
    painter.end();
    m_artwork->setPixmap(tile);
}

void PlaybackDock::updateOutputFormat()
{
    const auto format = m_player->playbackOutputInfo().format;
    m_format->setVisible(m_track.isValid() && format.isValid());
    if(format.isValid()) {
        const auto rate         = locale().toString(format.sampleRate() / 1000.0, 'g', 6);
        const auto sampleFormat = format.sampleFormat();
        const auto bitDepth     = sampleFormat == SampleFormat::S24In32 ? 24 : format.bitsPerSample();
        const bool floating     = sampleFormat == SampleFormat::F32 || sampleFormat == SampleFormat::F64;
        const auto label        = floating ? tr("%1-bit float · %2 kHz") : tr("%1-bit PCM · %2 kHz");
        m_format->setText(label.arg(bitDepth).arg(rate));
    }
}

void PlaybackDock::paintEvent(QPaintEvent* event)
{
    FyWidget::paintEvent(event);
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(palette().color(QPalette::Mid));
    painter.setBrush(palette().alternateBase());
    painter.drawRoundedRect(QRectF{rect()}.adjusted(9.5, 2.5, -9.5, -2.5), 13, 13);
}

void PlaybackDock::changeEvent(QEvent* event)
{
    FyWidget::changeEvent(event);
    if(event->type() == QEvent::PaletteChange) {
        updateArtwork();
    }
}
} // namespace Fooyin

#include "moc_playbackdock.cpp"
