// SPDX-License-Identifier: GPL-3.0-or-later

#include "outputtestdialog.h"

#include <core/engine/audioconverter.h>
#include <core/engine/enginecontroller.h>

#include <QApplication>
#include <QClipboard>
#include <QComboBox>
#include <QCoreApplication>
#include <QDialog>
#include <QDialogButtonBox>
#include <QElapsedTimer>
#include <QFormLayout>
#include <QFutureWatcher>
#include <QLabel>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSpinBox>
#include <QThread>
#include <QtConcurrentRun>

#include <cmath>
#include <numbers>

using namespace Qt::StringLiterals;

namespace Fooyin {
namespace {
class OutputTestDialog : public QDialog
{
    Q_OBJECT

public:
    OutputTestDialog(EngineController* engine, QString backend, QString device, QWidget* parent);
    ~OutputTestDialog() override;

private:
    struct Result
    {
        AudioFormat format;
        QString transport;
        QString error;
        bool exact{false};
        bool soundFailed{false};
    };

    static Result probe(const OutputCreator& create, const QString& device, const AudioFormat& request, bool playTone);
    void startTest(bool playTone);
    void showResult(const Result& result);

    EngineController* m_engine;
    QString m_backend;
    QString m_device;
    QSpinBox* m_rate;
    QSpinBox* m_channels;
    QComboBox* m_format;
    QPushButton* m_open;
    QPushButton* m_tone;
    QPlainTextEdit* m_result;
    QFutureWatcher<Result> m_watcher;
};

OutputTestDialog::OutputTestDialog(EngineController* engine, QString backend, QString device, QWidget* parent)
    : QDialog{parent}
    , m_engine{engine}
    , m_backend{std::move(backend)}
    , m_device{std::move(device)}
    , m_rate{new QSpinBox(this)}
    , m_channels{new QSpinBox(this)}
    , m_format{new QComboBox(this)}
    , m_open{new QPushButton(tr("Test opening"), this)}
    , m_tone{new QPushButton(tr("Play a quiet test tone"), this)}
    , m_result{new QPlainTextEdit(this)}
{
    setWindowTitle(tr("Test audio output"));
    setProperty("loobarDiagnosticDialog", true);
    setAttribute(Qt::WA_DeleteOnClose);
    resize(530, 320);
    m_rate->setRange(8000, 768000);
    m_rate->setValue(48000);
    m_rate->setSuffix(u" Hz"_s);
    m_channels->setRange(1, AudioFormat::MaxChannels);
    m_channels->setValue(2);
    m_format->addItem(tr("16-bit PCM"), static_cast<int>(SampleFormat::S16));
    m_format->addItem(tr("24-bit PCM"), static_cast<int>(SampleFormat::S24In32));
    m_format->addItem(tr("32-bit PCM"), static_cast<int>(SampleFormat::S32));
    m_format->setCurrentIndex(1);
    m_result->setReadOnly(true);

    auto* layout = new QFormLayout(this);
    layout->addRow(tr("Output"), new QLabel(m_backend, this));
    layout->addRow(tr("Sample rate"), m_rate);
    layout->addRow(tr("Channels"), m_channels);
    layout->addRow(tr("Sample format"), m_format);
    layout->addRow(m_result);
    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Close, this);
    buttons->addButton(m_open, QDialogButtonBox::ActionRole);
    buttons->addButton(m_tone, QDialogButtonBox::ActionRole);
    auto* copy = buttons->addButton(tr("Copy test report"), QDialogButtonBox::ActionRole);
    layout->addRow(buttons);
    connect(m_open, &QPushButton::clicked, this, [this]() { startTest(false); });
    connect(m_tone, &QPushButton::clicked, this, [this]() { startTest(true); });
    connect(copy, &QPushButton::clicked, this,
            [this]() { QApplication::clipboard()->setText(m_backend + u'\n' + m_result->toPlainText()); });
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::close);
    connect(&m_watcher, &QFutureWatcher<Result>::finished, this, [this]() { showResult(m_watcher.result()); });
}

OutputTestDialog::~OutputTestDialog()
{
    if(m_watcher.isRunning()) {
        m_watcher.waitForFinished();
    }
}

OutputTestDialog::Result OutputTestDialog::probe(const OutputCreator& create, const QString& device,
                                                 const AudioFormat& request, bool playTone)
{
    Result result;
    auto output = create();
    if(!output) {
        return result;
    }
    output->setDevice(device);
    if(!output->init(output->negotiateFormat(request))) {
        result.error = output->error();
        return result;
    }
    result.format    = output->format();
    result.transport = output->property(NativePcmFormatProperty).toString();
    result.exact     = output->property(ExactPcmTransportProperty).toBool();

    if(playTone && result.format.isValid()) {
        const auto rate     = result.format.sampleRate();
        const auto channels = result.format.channelCount();
        const auto frames   = rate / 3;
        const auto ramp     = std::max(1, rate / 50);
        std::vector<double> samples(static_cast<size_t>(frames) * channels);
        for(int frame = 0; frame < frames; ++frame) {
            const auto gain = std::min({frame, frames - 1 - frame, ramp}) / static_cast<double>(ramp);
            samples[static_cast<size_t>(frame) * channels]
                = 0.01 * gain * std::sin(2.0 * std::numbers::pi * 440.0 * frame / rate);
        }
        auto source = result.format;
        source.setSampleFormat(SampleFormat::F64);
        const AudioBuffer input{std::as_bytes(std::span{samples}), source, 0};
        result.soundFailed = !playDiagnosticBuffer(*output, input);
    }
    output->uninit();
    return result;
}

void OutputTestDialog::startTest(bool playTone)
{
    if(m_engine->engineState() != Engine::PlaybackState::Stopped) {
        m_result->setPlainText(tr("Stop playback to release the selected output before testing it."));
        return;
    }
    auto create = m_engine->outputCreator(m_backend);
    if(!create) {
        m_result->setPlainText(tr("The selected backend is unavailable."));
        return;
    }
    const AudioFormat request{static_cast<SampleFormat>(m_format->currentData().toInt()), m_rate->value(),
                              m_channels->value()};
    m_open->setEnabled(false);
    m_tone->setEnabled(false);
    m_rate->setEnabled(false);
    m_channels->setEnabled(false);
    m_format->setEnabled(false);
    m_result->setPlainText(tr("Testing…"));
    m_watcher.setFuture(QtConcurrent::run(&OutputTestDialog::probe, std::move(create), m_device, request, playTone));
}

void OutputTestDialog::showResult(const Result& result)
{
    m_open->setEnabled(true);
    m_tone->setEnabled(true);
    m_rate->setEnabled(true);
    m_channels->setEnabled(true);
    m_format->setEnabled(true);
    if(!result.format.isValid()) {
        m_result->setPlainText(result.error.isEmpty() ? tr("Could not open this output.") : result.error);
        return;
    }
    QStringList lines{
        tr("Requested: %L1 Hz · %2 bits · %3 channels")
            .arg(m_rate->value())
            .arg(m_format->currentIndex() == 0   ? 16
                 : m_format->currentIndex() == 1 ? 24
                                                 : 32)
            .arg(m_channels->value()),
        tr("Opened: %1").arg(result.format.prettyFormat()),
        result.exact ? tr("Exact transport reported by the backend") : tr("Exact transport is unconfirmed"),
    };
    if(!result.transport.isEmpty()) {
        lines.push_back(tr("Native format: %1").arg(result.transport));
    }
    if(result.soundFailed) {
        lines.push_back(tr("The device opened, but the test tone did not complete."));
    }
    m_result->setPlainText(lines.join(u'\n'));
}
} // namespace

bool playDiagnosticBuffer(AudioOutput& output, const AudioBuffer& source)
{
    const auto format = output.format();
    if(format.sampleRate() != source.format().sampleRate() || format.channelCount() != source.format().channelCount()) {
        return false;
    }
    const auto converted = Audio::convert(source, format);
    if(!converted.isValid()) {
        return false;
    }
    const int frames = converted.frameCount();
    const auto limit = converted.duration() + 1500;
    QElapsedTimer timer;
    timer.start();
    int sent = 0;
    while(sent < frames && std::cmp_less(timer.elapsed(), limit)) {
        const auto bytes  = converted.constData().subspan(static_cast<size_t>(format.bytesForFrames(sent)));
        const int written = output.write(bytes, frames - sent);
        if(written > 0) {
            if(sent == 0) {
                output.start();
            }
            sent += written;
        }
        else {
            QThread::msleep(5);
        }
    }
    while(output.currentState().queuedFrames > 0 && std::cmp_less(timer.elapsed(), limit)) {
        QThread::msleep(5);
    }
    return sent == frames && output.currentState().queuedFrames == 0;
}

void showOutputTestDialog(EngineController* engine, const QString& backend, const QString& device, QWidget* parent)
{
    auto* dialog = new OutputTestDialog(engine, backend, device, parent->window());
    dialog->setWindowModality(Qt::WindowModal);
    dialog->show();
}
} // namespace Fooyin

#include "outputtestdialog.moc"
