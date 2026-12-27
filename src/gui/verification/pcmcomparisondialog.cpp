// SPDX-License-Identifier: GPL-3.0-or-later

#include "pcmcomparisondialog.h"

#include "dialog/outputtestdialog.h"

#include <core/engine/audioconverter.h>
#include <core/engine/enginecontroller.h>
#include <core/engine/verification/audioverifier.h>

#include <QDialog>
#include <QDialogButtonBox>
#include <QFutureWatcher>
#include <QHBoxLayout>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QRandomGenerator>
#include <QTemporaryFile>
#include <QVBoxLayout>
#include <QtConcurrentRun>

#include <array>
#include <atomic>
#include <cmath>
#include <cstring>

using namespace Qt::StringLiterals;

namespace Fooyin {
namespace {
constexpr qsizetype BlockBytes = 32768 * sizeof(double);
constexpr int AuditionSeconds  = 4;
constexpr int AbxTrials        = 10;

struct Comparison
{
    AudioFormat format;
    std::array<uint64_t, 2> frames{};
    std::array<AudioBuffer, 2> excerpts;
    std::optional<uint64_t> firstDifference;
    double maximumDifference{0.0};
    QString error;
};

class CapturePcm : public ConversionInputObserver
{
public:
    void trackStarted(const Track&, const AudioFormat& format) override
    {
        m_format = format;
        m_format.setSampleFormat(SampleFormat::F64);
    }

    void sourceAudio(const Track&, const AudioBuffer& buffer) override
    {
        const auto pcm   = Audio::convert(buffer, m_format);
        const auto bytes = pcm.constData();
        if(!pcm.isValid() || file.write(reinterpret_cast<const char*>(bytes.data()), bytes.size()) != bytes.size()) {
            failed = true;
        }
    }

    void trackFinished(const Track&, bool success) override
    {
        failed = failed || !success;
    }

    QTemporaryFile file;
    bool failed{false};

private:
    AudioFormat m_format;
};

double readSample(const QByteArray& buffer, qsizetype offset)
{
    double value;
    std::memcpy(&value, buffer.constData() + offset, sizeof(value));
    return value;
}

class PcmComparisonDialog : public QDialog
{
    Q_OBJECT

public:
    PcmComparisonDialog(std::shared_ptr<AudioLoader> loader, const TrackList& tracks, EngineController* engine,
                        const QString& outputSetting, QWidget* parent);
    ~PcmComparisonDialog() override;

private:
    static Comparison compare(AudioLoader* loader, const TrackList& tracks, const std::atomic_bool& cancelled);
    void showComparison();
    void listen(int source);
    void answer(int guess);
    void updateAuditionControls();

    EngineController* m_engine;
    QString m_output;
    QString m_device;
    QPlainTextEdit* m_result;
    QPlainTextEdit* m_abxStatus;
    std::array<QPushButton*, 5> m_controls;
    QFutureWatcher<Comparison> m_comparing;
    QFutureWatcher<bool> m_listening;
    std::atomic_bool m_cancelled{false};
    Comparison m_comparison;
    int m_unknown{QRandomGenerator::global()->bounded(2)};
    int m_trials{0};
    int m_correct{0};
    bool m_heardX{false};
    QStringList m_answers;
};

Comparison PcmComparisonDialog::compare(AudioLoader* loader, const TrackList& tracks, const std::atomic_bool& cancelled)
{
    Comparison result;
    std::array captures{std::make_shared<CapturePcm>(), std::make_shared<CapturePcm>()};
    for(size_t index = 0; index < captures.size(); ++index) {
        const auto& capture = captures[index];
        if(!capture->file.open()) {
            result.error = capture->file.errorString();
            return result;
        }
        const auto decoded = AudioVerifier::run({.audioLoader     = loader,
                                                 .tracks          = {tracks.at(index)},
                                                 .verifyIntegrity = true,
                                                 .cancelCallback  = [&cancelled]() { return cancelled.load(); },
                                                 .observer        = capture});
        if(decoded.empty() || decoded.front().status != AudioVerificationStatus::Succeeded || capture->failed
           || decoded.front().decodedFrames == 0) {
            result.error = decoded.empty() || decoded.front().error.isEmpty()
                             ? tr("Could not decode track %1.").arg(index + 1)
                             : decoded.front().error;
            return result;
        }
        auto format = decoded.front().format;
        if(!format.hasChannelLayout()) {
            format.setChannelLayout(AudioFormat::defaultChannelLayoutForChannelCount(format.channelCount()));
        }
        format.setSampleFormat(SampleFormat::F64);
        if(index == 0) {
            result.format = format;
        }
        else if(result.format != format) {
            result.error = tr("Sample rate or channel layout differs between the two tracks.");
            return result;
        }
        result.frames[index] = decoded.front().decodedFrames;
        if(!capture->file.seek(0)) {
            result.error = capture->file.errorString();
            return result;
        }
    }

    uint64_t position       = 0;
    const uint64_t channels = result.format.channelCount();
    auto& left              = captures[0]->file;
    auto& right             = captures[1]->file;
    while(!cancelled.load()) {
        const auto first  = left.read(BlockBytes);
        const auto second = right.read(BlockBytes);
        if(left.error() != QFileDevice::NoError || right.error() != QFileDevice::NoError) {
            result.error = tr("Could not read the decoded PCM.");
            return result;
        }
        const auto size = std::min(first.size(), second.size());
        if(size == 0) {
            break;
        }
        for(qsizetype offset = 0; offset < size; offset += sizeof(double)) {
            const double a = readSample(first, offset);
            const double b = readSample(second, offset);
            if(!std::isfinite(a) || !std::isfinite(b)) {
                result.error = tr("A track contains non-finite samples.");
                return result;
            }
            if(a != b) {
                if(!result.firstDifference) {
                    result.firstDifference = position / channels;
                }
                result.maximumDifference = std::max(result.maximumDifference, std::abs(a - b));
            }
            ++position;
        }
    }
    if(result.frames[0] != result.frames[1] && !result.firstDifference) {
        result.firstDifference = std::min(result.frames[0], result.frames[1]);
    }

    const auto excerptFrames = std::min<uint64_t>(
        {result.frames[0], result.frames[1], static_cast<uint64_t>(result.format.sampleRate()) * AuditionSeconds});
    const auto excerptBytes = result.format.bytesForFrames(static_cast<int>(excerptFrames));
    std::array<QByteArray, 2> excerpts;
    double peak = 0.0;
    for(size_t index = 0; index < captures.size(); ++index) {
        auto& file = captures[index]->file;
        if(!file.seek(0)) {
            break;
        }
        excerpts[index] = file.read(excerptBytes);
        for(qsizetype offset = 0; offset + static_cast<qsizetype>(sizeof(double)) <= excerpts[index].size();
            offset += sizeof(double)) {
            peak = std::max(peak, std::abs(readSample(excerpts[index], offset)));
        }
    }
    if(excerpts[0].size() == excerptBytes && excerpts[1].size() == excerptBytes && !cancelled.load()) {
        const double gain = peak > 0.1 ? 0.1 / peak : 1.0;
        for(size_t index = 0; index < excerpts.size(); ++index) {
            auto& excerpt = excerpts[index];
            for(qsizetype offset = 0; offset < excerpt.size(); offset += sizeof(double)) {
                const double sample = readSample(excerpt, offset) * gain;
                std::memcpy(excerpt.data() + offset, &sample, sizeof(sample));
            }
            const auto bytes       = std::as_bytes(std::span{excerpt.constData(), static_cast<size_t>(excerpt.size())});
            result.excerpts[index] = AudioBuffer{bytes, result.format, 0};
        }
    }
    return result;
}

PcmComparisonDialog::PcmComparisonDialog(std::shared_ptr<AudioLoader> loader, const TrackList& tracks,
                                         EngineController* engine, const QString& outputSetting, QWidget* parent)
    : QDialog{parent}
    , m_engine{engine}
    , m_output{outputSetting.section(u'|', 0, 0)}
    , m_device{outputSetting.section(u'|', 1)}
    , m_result{new QPlainTextEdit(this)}
    , m_abxStatus{new QPlainTextEdit(this)}
    , m_controls{new QPushButton(tr("Listen to A"), this), new QPushButton(tr("Listen to B"), this),
                 new QPushButton(tr("Listen to X"), this), new QPushButton(tr("X is A"), this),
                 new QPushButton(tr("X is B"), this)}
{
    setWindowTitle(tr("PCM comparison and ABX"));
    setProperty("loobarDiagnosticDialog", true);
    setWindowModality(Qt::WindowModal);
    setAttribute(Qt::WA_DeleteOnClose);
    resize(620, 360);
    auto* layout  = new QVBoxLayout(this);
    auto* actions = new QHBoxLayout;
    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Close, this);
    layout->addWidget(m_result);
    layout->addLayout(actions);
    layout->addWidget(m_abxStatus);
    layout->addWidget(buttons);
    m_result->setReadOnly(true);
    m_result->setPlainText(tr("Decoding and comparing PCM…"));
    m_abxStatus->setReadOnly(true);
    for(int index = 0; std::cmp_less(index, m_controls.size()); ++index) {
        auto* button = m_controls[index];
        actions->addWidget(button);
        if(index < 3) {
            connect(button, &QPushButton::clicked, this, [this, index]() { listen(index); });
        }
        else {
            connect(button, &QPushButton::clicked, this, [this, index]() { answer(index - 3); });
        }
    }
    if(m_output.isEmpty()) {
        const auto outputs = engine->getAllOutputs();
        if(!outputs.empty()) {
            m_output = outputs.front();
            m_device = u"default"_s;
        }
    }
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::close);
    connect(&m_comparing, &QFutureWatcher<Comparison>::finished, this, &PcmComparisonDialog::showComparison);
    connect(&m_listening, &QFutureWatcher<bool>::finished, this, [this]() {
        if(!m_listening.result()) {
            m_heardX = false;
            m_abxStatus->setPlainText(tr("The selected output could not play the excerpt. Check the output settings."));
        }
        updateAuditionControls();
    });
    updateAuditionControls();
    m_comparing.setFuture(QtConcurrent::run(
        [this, loader = std::move(loader), tracks]() { return compare(loader.get(), tracks, m_cancelled); }));
}

PcmComparisonDialog::~PcmComparisonDialog()
{
    m_cancelled.store(true);
    if(m_comparing.isRunning()) {
        m_comparing.waitForFinished();
    }
    if(m_listening.isRunning()) {
        m_listening.waitForFinished();
    }
}

void PcmComparisonDialog::showComparison()
{
    m_comparison = m_comparing.result();
    if(!m_comparison.error.isEmpty()) {
        m_result->setPlainText(m_comparison.error);
        return;
    }
    QStringList lines{
        tr("%L1 Hz · %2 channels").arg(m_comparison.format.sampleRate()).arg(m_comparison.format.channelCount()),
        tr("Frames in A: %L1 · Frames in B: %L2").arg(m_comparison.frames[0]).arg(m_comparison.frames[1]),
    };
    if(m_comparison.firstDifference) {
        lines.push_back(tr("First difference at frame %L1 (counting from zero).").arg(*m_comparison.firstDifference));
        lines.push_back(tr("Maximum sample difference: %1").arg(QString::number(m_comparison.maximumDifference)));
    }
    else {
        lines.push_back(tr("The decoded samples are identical."));
    }
    m_result->setPlainText(lines.join(u'\n'));
    m_abxStatus->setPlainText(
        tr("ABX uses the same opening excerpt and gain for both sources. Identify X in %1 trials.").arg(AbxTrials));
    updateAuditionControls();
}

void PcmComparisonDialog::listen(int source)
{
    if(m_engine->engineState() != Engine::PlaybackState::Stopped) {
        m_abxStatus->setPlainText(tr("Stop playback before listening to the ABX excerpts."));
        return;
    }
    auto create = m_engine->outputCreator(m_output);
    if(!create) {
        return;
    }
    m_heardX |= source == 2;
    const auto excerpt = m_comparison.excerpts[source == 2 ? m_unknown : source];
    m_listening.setFuture(QtConcurrent::run([create = std::move(create), device = m_device, excerpt]() {
        auto output = create();
        if(!output) {
            return false;
        }
        output->setDevice(device);
        auto format = excerpt.format();
        format.setSampleFormat(SampleFormat::S24In32);
        if(!output->init(output->negotiateFormat(format))) {
            return false;
        }
        const bool finished = playDiagnosticBuffer(*output, excerpt);
        output->uninit();
        return finished;
    }));
    updateAuditionControls();
}

void PcmComparisonDialog::answer(int guess)
{
    m_correct += guess == m_unknown ? 1 : 0;
    m_answers.push_back(tr("Trial %1. X was %2. Your answer was %3.")
                            .arg(m_trials + 1)
                            .arg(m_unknown == 0 ? u"A"_s : u"B"_s, guess == 0 ? u"A"_s : u"B"_s));
    m_heardX = false;
    if(++m_trials == AbxTrials) {
        double probability = 0.0;
        double term        = std::ldexp(1.0, -AbxTrials);
        for(int correct = 0; correct <= AbxTrials; ++correct) {
            if(correct >= m_correct) {
                probability += term;
            }
            term *= (AbxTrials - correct) / static_cast<double>(correct + 1);
        }
        m_abxStatus->setPlainText(tr("%1 of %2 correct. Probability of at least this score by chance: %L3%.")
                                      .arg(m_correct)
                                      .arg(m_trials)
                                      .arg(probability * 100.0, 0, 'f', 2)
                                  + u"\n\n"_s + m_answers.join(u'\n'));
    }
    else {
        m_unknown = QRandomGenerator::global()->bounded(2);
        m_abxStatus->setPlainText(
            tr("Trial %1 of %2. Listen to the new X before answering.").arg(m_trials + 1).arg(AbxTrials));
    }
    updateAuditionControls();
}

void PcmComparisonDialog::updateAuditionControls()
{
    const bool ready = m_comparison.excerpts[0].isValid() && !m_listening.isRunning() && m_trials < AbxTrials;
    for(size_t index = 0; index < m_controls.size(); ++index) {
        m_controls[index]->setEnabled(ready && (index < 3 || m_heardX));
    }
}
} // namespace

void showPcmComparison(std::shared_ptr<AudioLoader> loader, const TrackList& tracks, EngineController* engine,
                       const QString& outputSetting, QWidget* parent)
{
    if(tracks.size() == 2) {
        auto* dialog = new PcmComparisonDialog(std::move(loader), tracks, engine, outputSetting, parent);
        dialog->show();
    }
}
} // namespace Fooyin

#include "pcmcomparisondialog.moc"
