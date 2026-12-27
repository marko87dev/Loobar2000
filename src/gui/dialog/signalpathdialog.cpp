// SPDX-License-Identifier: GPL-3.0-or-later

#include "signalpathdialog.h"

#include <core/player/playercontroller.h>

#include <QDialog>
#include <QDialogButtonBox>
#include <QPlainTextEdit>
#include <QStringList>
#include <QVBoxLayout>

using namespace Qt::StringLiterals;

namespace Fooyin {
namespace {
class SignalPathDialog : public QDialog
{
    Q_OBJECT

public:
    SignalPathDialog(PlayerController* player, QWidget* parent)
        : QDialog{parent}
        , m_text{new QPlainTextEdit(this)}
    {
        setObjectName(u"audioSignalPath"_s);
        setWindowTitle(tr("Audio signal path"));
        setAttribute(Qt::WA_DeleteOnClose);
        resize(620, 420);
        auto* buttons = new QDialogButtonBox(QDialogButtonBox::Close, this);
        auto* layout  = new QVBoxLayout(this);
        m_text->setReadOnly(true);
        m_text->setAccessibleName(windowTitle());
        layout->addWidget(m_text);
        layout->addWidget(buttons);
        connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::close);
        connect(player, &PlayerController::playbackSignalPathChanged, this, &SignalPathDialog::updatePath);
        connect(player, &PlayerController::playStateChanged, this,
                [this, player]() { updatePath(player->playbackSignalPath()); });
        updatePath(player->playbackSignalPath());
    }

private:
    static QString formatText(const AudioFormat& format)
    {
        if(!format.isValid()) {
            return tr("Unavailable");
        }
        const auto type     = format.sampleFormat();
        const bool floating = type == SampleFormat::F32 || type == SampleFormat::F64;
        return (floating ? tr("%L1 Hz · %2-bit float · %3 channels") : tr("%L1 Hz · %2-bit PCM · %3 channels"))
            .arg(format.sampleRate())
            .arg(format.bitdepth())
            .arg(format.channelCount());
    }

    void updatePath(const Engine::PlaybackSignalPath& path)
    {
        using enum Engine::PcmPathState;
        QString status;
        switch(path.state) {
            case BitPerfect:
                status = tr("Bit-perfect PCM to the output backend");
                break;
            case Unavailable:
                status = tr("No active output");
                break;
            case OutputUnconfirmed:
                status = tr("Exact PCM transport is unconfirmed");
                break;
            case FormatChanged:
                status = tr("The output rate, channel layout or PCM precision differs from the decoded signal.");
                break;
            case Dsp:
                status = tr("Audio processing changes the signal");
                break;
            case ReplayGain:
                status = tr("ReplayGain processing is enabled");
                break;
            case Volume:
                status = tr("Playback gain differs from unity");
                break;
            case Dither:
                status = tr("Output dithering is enabled");
                break;
            case Fades:
                status = tr("A fade or crossfade is enabled");
                break;
        }

        const auto& output = path.output;
        QStringList lines{
            status,
            {},
            tr("Decoded source: %1").arg(formatText(path.source)),
            tr("Requested output: %1").arg(formatText(path.requested)),
            tr("Negotiated output: %1").arg(formatText(output.format)),
        };
        if(!path.backend.isEmpty()) {
            lines.push_back(tr("Backend: %1").arg(path.backend));
        }
        if(!output.device.isEmpty()) {
            lines.push_back(tr("Device: %1").arg(output.device));
        }
        if(!path.transportFormat.isEmpty()) {
            lines.push_back(tr("Native PCM format: %1").arg(path.transportFormat));
        }
        if(path.significantBits > 0) {
            lines.push_back(tr("Significant bits reported by the driver: %1").arg(path.significantBits));
        }
        if(path.source.isValid() && output.format.isValid() && path.source.sampleRate() != output.format.sampleRate()) {
            lines.push_back(
                tr("Sample rate change: %L1 → %L2 Hz").arg(path.source.sampleRate()).arg(output.format.sampleRate()));
        }
        if(path.requested.isValid() && output.format.isValid()
           && path.requested.sampleRate() == output.format.sampleRate()
           && path.requested.bitdepth() < output.format.bitdepth() && path.exact && path.state == BitPerfect) {
            lines.push_back(tr("Wider integer transport preserves the source precision."));
        }
        if(output.bufferLengthMs > 0) {
            lines.push_back(tr("Device buffer: %L1 ms").arg(output.bufferLengthMs));
        }
        if(!path.error.isEmpty()) {
            lines.push_back(tr("Output error: %1").arg(path.error));
        }
        if(output.format.isValid()) {
            lines.push_back({});
            if(!output.dsps.empty()) {
                const QStringList names{output.dsps.begin(), output.dsps.end()};
                lines.push_back(tr("DSP: %1").arg(names.join(u", "_s)));
            }
            if(output.replayGain.source != Engine::ReplayGainSource::None
               && output.replayGain.processing != Engine::NoProcessing) {
                lines.push_back(tr("ReplayGain: %L1 dB").arg(output.replayGain.gainDb, 0, 'f', 1));
            }
            lines.push_back(tr("Playback gain: %L1%").arg(output.volume * 100.0, 0, 'f', 1));
            if(path.dither) {
                lines.push_back(tr("Dither enabled"));
            }
            if(path.fades) {
                lines.push_back(tr("Fades or crossfade enabled"));
            }
            lines.push_back({});
            lines.push_back(tr("The status describes the player and its output backend. It does not measure the DAC."));
        }
        const auto text = lines.join(u'\n');
        if(m_text->toPlainText() != text) {
            m_text->setPlainText(text);
        }
    }

    QPlainTextEdit* m_text;
};
} // namespace

void showSignalPathDialog(PlayerController* player, QWidget* parent)
{
    auto* window = parent->window();
    auto* dialog = window->findChild<QDialog*>(u"audioSignalPath"_s, Qt::FindDirectChildrenOnly);
    if(!dialog) {
        dialog = new SignalPathDialog(player, window);
    }
    dialog->show();
    dialog->raise();
    dialog->activateWindow();
}
} // namespace Fooyin

#include "signalpathdialog.moc"
