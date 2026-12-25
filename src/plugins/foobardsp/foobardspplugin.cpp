// SPDX-License-Identifier: GPL-3.0-or-later

#include "foobardspplugin.h"

#include <utils/fypaths.h>

#include <QComboBox>
#include <QCoreApplication>
#include <QDeadlineTimer>
#include <QDesktopServices>
#include <QDir>
#include <QFileInfo>
#include <QFormLayout>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QLoggingCategory>
#include <QMessageBox>
#include <QProcess>
#include <QPushButton>
#include <QSpinBox>
#include <QStandardPaths>
#include <QTimer>
#include <QUrl>
#include <QVBoxLayout>
#include <QtEndian>

#include <algorithm>
#include <bit>
#include <cmath>
#include <optional>
#include <utility>

Q_LOGGING_CATEGORY(FOOBAR_DSP, "loobar.dsp.foobar")

using namespace Qt::StringLiterals;

namespace Fooyin {
namespace {
constexpr char Id[] = "loobar2000.foobar2000.dsp";
constexpr int StartupTimeoutMs = 3000;
constexpr int BlockTimeoutMs = 100;
constexpr int MaxFrames = 4096;
constexpr int MaxNameBytes = 4096;
constexpr int MaxEntry = 65535;
constexpr int MaxPresetBytes = 64 * 1024;

QString displayName()
{
    return QCoreApplication::translate("FoobarDsp", "foobar2000 DSP (Windows x64)");
}

QDir componentDirectory()
{
    return QDir{QDir{Utils::configPath()}.filePath(u"foobar-dsp-components"_s)};
}

QDir workerDirectory()
{
    const QDir application{QCoreApplication::applicationDirPath()};
    const QDir adjacent{application.filePath(u"foobar-dsp-worker"_s)};
#ifdef Q_OS_LINUX
    if(!adjacent.exists()) {
        return QDir{application.filePath(QString::fromLatin1(LOOBAR2000_RELATIVE_DSP_WORKER_DIR))};
    }
#endif
    return adjacent;
}

#ifdef Q_OS_LINUX
QString winePrefix()
{
    return QDir{Utils::configPath()}.filePath(u"foobar-dsp-wine"_s);
}

bool wineReady()
{
    const QDir prefix{winePrefix()};
    return QFileInfo{prefix.filePath(u"system.reg"_s)}.isFile()
        && QFileInfo{prefix.filePath(u"dosdevices/z:"_s)}.canonicalFilePath() == u"/"_s;
}

QString wineProgram()
{
    return QStandardPaths::findExecutable(u"wine"_s);
}

QProcessEnvironment wineEnvironment()
{
    auto environment = QProcessEnvironment::systemEnvironment();
    environment.insert(u"WINEPREFIX"_s, winePrefix());
    environment.insert(u"WINEARCH"_s, u"win64"_s);
    environment.insert(u"WINEDEBUG"_s, u"-all"_s);
    environment.insert(u"WINEDLLOVERRIDES"_s, u"mscoree,mshtml="_s);
    if(environment.contains(u"APPIMAGE"_s) || environment.contains(u"SHARUN_DIR"_s)) {
        environment.remove(u"LD_LIBRARY_PATH"_s);
        environment.remove(u"LD_PRELOAD"_s);
    }
    return environment;
}
#endif

struct Settings
{
    QString file;
    int entry{0};
    QByteArray preset;
};

std::optional<Settings> readSettings(const QByteArray& data)
{
    if(data.isEmpty()) {
        return Settings{};
    }

    const auto json = QJsonDocument::fromJson(data);
    if(!json.isObject()) {
        return {};
    }
    const auto object = json.object();
    const auto file = object.value(u"file"_s).toString();
    const int entry = object.value(u"entry"_s).toInt(-1);
    const auto encoded = object.value(u"preset"_s).toString().toLatin1();
    if(entry < 0 || entry > MaxEntry
       || (!file.isEmpty() && (QFileInfo{file}.fileName() != file || file.contains(u':') || file.contains(u'\\')
                               || !file.endsWith(u".dll"_s, Qt::CaseInsensitive)))
       || encoded.size() > MaxPresetBytes * 2) {
        return {};
    }
    auto preset = QByteArray::fromBase64Encoding(encoded, QByteArray::AbortOnBase64DecodingErrors);
    if(!preset || preset.decoded.size() > MaxPresetBytes || (!preset.decoded.isEmpty() && preset.decoded.size() < 16)) {
        return {};
    }
    return Settings{file, entry, std::move(preset.decoded)};
}

QString componentPath(const QString& fileName)
{
    const auto directory = componentDirectory();
    const QFileInfo file{directory.filePath(fileName)};
    const QString path = file.canonicalFilePath();
    return file.isFile() && QFileInfo{path}.absolutePath() == directory.canonicalPath() ? path : QString{};
}

void appendWord(QByteArray& buffer, quint32 word)
{
    const auto encoded = qToLittleEndian(word);
    buffer.append(reinterpret_cast<const char*>(&encoded), sizeof(encoded));
}

class Worker
{
public:
    ~Worker()
    {
        m_configured = {};
        if(m_process.state() != QProcess::NotRunning) {
            m_process.closeWriteChannel();
            if(!m_process.waitForFinished(BlockTimeoutMs)) {
                m_process.kill();
                m_process.waitForFinished(BlockTimeoutMs);
            }
        }
    }

    bool start(const QString& path, int rate, int channels, const Settings& settings)
    {
        const QDir workerDir = workerDirectory();
        const QString executable = workerDir.filePath(u"foo_dsp_host.exe"_s);
        m_process.setWorkingDirectory(workerDir.absolutePath());
        m_process.setStandardErrorFile(QProcess::nullDevice());
#ifdef Q_OS_LINUX
        const QString wine = wineProgram();
        if(wine.isEmpty() || !wineReady()) {
            return false;
        }
        m_process.setProcessEnvironment(wineEnvironment());
        m_process.start(wine, {executable, u"--worker"_s});
#else
        m_process.start(executable, {u"--worker"_s});
#endif
        if(!m_process.waitForStarted(StartupTimeoutMs)) {
            return false;
        }

        QByteArray hello{"VERS"};
        appendWord(hello, 1);
        appendWord(hello, 2);
        QDeadlineTimer deadline{StartupTimeoutMs};
        if(!send(hello, deadline) || read(4, deadline) != "VOK "
           || readWord(deadline) != 1 || readWord(deadline) != 2 || !readString(deadline)) {
            return false;
        }

        QByteArray load{"CHAN"};
#ifdef Q_OS_LINUX
        QString windowsPath = u"Z:"_s + path;
        windowsPath.replace(u'/', u'\\');
        const auto name = windowsPath.toUtf8();
#else
        const auto name = QDir::toNativeSeparators(path).toUtf8();
#endif
        appendWord(load, rate);
        appendWord(load, channels);
        appendWord(load, 1);
        appendWord(load, static_cast<quint32>(name.size()));
        load += name;
        appendWord(load, settings.entry);
        appendWord(load, static_cast<quint32>(settings.preset.size()));
        load += settings.preset;
        return send(load, deadline) && read(4, deadline) == "COK " && readWord(deadline) == 1
            && readString(deadline).has_value();
    }

    void configure(std::function<void(std::optional<QByteArray>)> done)
    {
        m_configured = std::move(done);
        QObject::connect(&m_process, &QProcess::readyReadStandardOutput, &m_process, [this] {
            m_configReply += m_process.readAllStandardOutput();
            if(m_configReply.size() < 8) {
                return;
            }
            const auto size = qFromLittleEndian<quint32>(m_configReply.constData() + 4);
            if(!m_configReply.startsWith("PRE ") || size < 16 || size > MaxPresetBytes) {
                finishConfiguration({});
            }
            else if(m_configReply.size() >= 8 + size) {
                finishConfiguration(m_configReply.mid(8, size));
            }
        });
        QObject::connect(&m_process, &QProcess::finished, &m_process, [this] { finishConfiguration({}); });
        QByteArray command{"CFG "};
        appendWord(command, 0);
        if(m_process.write(command) != command.size()) {
            finishConfiguration({});
        }
    }

    bool process(std::span<double> samples, int channels, QDeadlineTimer deadline)
    {
        QByteArray request{"PROC"};
        request.reserve(8 + static_cast<qsizetype>(samples.size()) * 4);
        const auto frames = static_cast<quint32>(samples.size() / channels);
        appendWord(request, frames);
        for(const double sample : samples) {
            appendWord(request, std::bit_cast<quint32>(static_cast<float>(sample)));
        }
        if(!send(request, deadline) || read(4, deadline) != "POK " || readWord(deadline) != frames) {
            return false;
        }
        const auto reply = read(static_cast<qsizetype>(samples.size()) * 4, deadline);
        if(!reply) {
            return false;
        }
        const auto sampleAt = [&](size_t i) {
            return std::bit_cast<float>(qFromLittleEndian<quint32>(reply->constData() + 4 * i));
        };
        for(size_t i = 0; i < samples.size(); ++i) {
            if(!std::isfinite(sampleAt(i))) {
                return false;
            }
        }
        for(size_t i = 0; i < samples.size(); ++i) {
            samples[i] = sampleAt(i);
        }
        return true;
    }

    bool reset()
    {
        const QDeadlineTimer deadline{BlockTimeoutMs};
        return send("RST ", deadline) && read(4, deadline) == "OK  ";
    }

private:
    void finishConfiguration(std::optional<QByteArray> preset)
    {
        if(auto done = std::exchange(m_configured, {})) {
            done(std::move(preset));
        }
    }

    bool send(const QByteArray& message, QDeadlineTimer deadline)
    {
        if(m_process.state() != QProcess::Running || m_process.write(message) != message.size()) {
            return false;
        }
        while(m_process.bytesToWrite() > 0) {
            if(deadline.hasExpired() || !m_process.waitForBytesWritten(static_cast<int>(deadline.remainingTime()))) {
                return false;
            }
        }
        return true;
    }

    std::optional<QByteArray> read(qsizetype size, QDeadlineTimer deadline)
    {
        QByteArray data;
        data.reserve(size);
        while(data.size() < size) {
            data += m_process.read(size - data.size());
            if(data.size() < size
               && (deadline.hasExpired()
                   || !m_process.waitForReadyRead(static_cast<int>(deadline.remainingTime())))) {
                return {};
            }
        }
        return data;
    }

    std::optional<quint32> readWord(QDeadlineTimer deadline)
    {
        const auto data = read(4, deadline);
        if(!data) {
            return {};
        }
        return qFromLittleEndian<quint32>(data->constData());
    }

    std::optional<QByteArray> readString(QDeadlineTimer deadline)
    {
        const auto size = readWord(deadline);
        return size && *size <= MaxNameBytes ? read(*size, deadline) : std::nullopt;
    }

    QProcess m_process;
    QByteArray m_configReply;
    std::function<void(std::optional<QByteArray>)> m_configured;
};

class FoobarDsp final : public DspNode
{
public:
    QString name() const override
    {
        return displayName();
    }

    QString id() const override
    {
        return QString::fromLatin1(Id);
    }

    bool loadSettings(const QByteArray& preset) override
    {
        if(!readSettings(preset)) {
            return false;
        }
        m_preset = preset;
        return true;
    }

    QByteArray saveSettings() const override
    {
        return m_preset;
    }

    void prepare(const AudioFormat& format) override
    {
        m_worker.reset();
        m_channels = format.channelCount();
        const auto settings = readSettings(m_preset);
        if(!settings || settings->file.isEmpty() || !format.isValid() || m_channels < 1 || m_channels > 2
           || format.channelLayout() != AudioFormat::defaultChannelLayoutForChannelCount(m_channels)) {
            return;
        }

        const auto path = componentPath(settings->file);
        if(path.isEmpty()) {
            qCWarning(FOOBAR_DSP) << "Component unavailable in the local DSP directory:" << settings->file;
            return;
        }
        m_worker = std::make_unique<Worker>();
        if(!m_worker->start(path, format.sampleRate(), m_channels, *settings)) {
            qCWarning(FOOBAR_DSP) << "Unable to initialize the DSP component:" << settings->file;
            m_worker.reset();
        }
    }

    void process(ProcessingBufferList& chunks) override
    {
        if(!m_worker) {
            return;
        }
        const QDeadlineTimer deadline{BlockTimeoutMs};
        for(size_t i = 0; i < chunks.count(); ++i) {
            auto samples = chunks.item(i)->data();
            if(samples.empty()) {
                continue;
            }
            // Commit the audio only once every worker block has been accepted.
            std::vector<double> processed{samples.begin(), samples.end()};
            std::span<double> remaining{processed};
            while(!remaining.empty()) {
                const auto block = remaining.first(std::min(remaining.size(), size_t{MaxFrames} * m_channels));
                if(deadline.hasExpired() || !m_worker->process(block, m_channels, deadline)) {
                    qCWarning(FOOBAR_DSP) << "DSP processing failed; passing through the original audio";
                    m_worker.reset();
                    return;
                }
                remaining = remaining.subspan(block.size());
            }
            std::ranges::copy(processed, samples.begin());
        }
    }

    void reset() override
    {
        if(m_worker && !m_worker->reset()) {
            m_worker.reset();
        }
    }

    void flush(ProcessingBufferList&, FlushMode) override
    {
        reset();
    }

private:
    QByteArray m_preset;
    int m_channels{0};
    std::unique_ptr<Worker> m_worker;
};

class SettingsDialog final : public DspSettingsDialog
{
public:
    explicit SettingsDialog(QWidget* parent)
        : DspSettingsDialog{parent}
        , m_component{new QComboBox{this}}
        , m_entry{new QSpinBox{this}}
        , m_configure{new QPushButton{
              QCoreApplication::translate("FoobarDsp", "Configure DSP"), this}}
    {
        const auto translate = [](const char* text) { return QCoreApplication::translate("FoobarDsp", text); };
        const auto directory = componentDirectory();
        m_component->addItem(translate(QT_TRANSLATE_NOOP("FoobarDsp", "No component")), QString{});
        for(const QString& file : directory.entryList({u"*.dll"_s}, QDir::Files, QDir::Name)) {
            m_component->addItem(file, file);
        }
        m_entry->setRange(0, MaxEntry);
        auto* form = new QFormLayout;
        form->addRow(translate(QT_TRANSLATE_NOOP("FoobarDsp", "Component")), m_component);
        form->addRow(translate(QT_TRANSLATE_NOOP("FoobarDsp", "DSP entry index")), m_entry);
        contentLayout()->addLayout(form);

        auto* label = new QLabel{
            translate(QT_TRANSLATE_NOOP("FoobarDsp", "Copy trusted Windows x64 DSP DLLs to this folder, then reopen this dialog.")),
            this};
        label->setWordWrap(true);
        contentLayout()->addWidget(label);
        auto* folder = new QPushButton{translate(QT_TRANSLATE_NOOP("FoobarDsp", "Open component folder")), this};
        contentLayout()->addWidget(folder);
#ifdef Q_OS_LINUX
        addWineSetup();
#endif
        contentLayout()->addWidget(m_configure);
        connect(m_configure, &QPushButton::clicked, this, [this] { configureComponent(); });
        const auto selectionChanged = [this] {
            m_preset.clear();
            updateConfigureButton();
        };
        connect(m_component, &QComboBox::currentIndexChanged, this, selectionChanged);
        connect(m_entry, &QSpinBox::valueChanged, this, selectionChanged);
        selectionChanged();
        connect(folder, &QPushButton::clicked, this, [directory] {
            if(QDir{}.mkpath(directory.absolutePath())) {
                QDesktopServices::openUrl(QUrl::fromLocalFile(directory.absolutePath()));
            }
        });
    }

    void loadSettings(const QByteArray& settings) override
    {
        restoreDefaults();
        if(const auto saved = readSettings(settings)) {
            if(!saved->file.isEmpty() && m_component->findData(saved->file) < 0) {
                m_component->addItem(saved->file, saved->file);
            }
            m_component->setCurrentIndex(m_component->findData(saved->file));
            m_entry->setValue(saved->entry);
            m_preset = saved->preset;
        }
    }

    QByteArray saveSettings() const override
    {
        return QJsonDocument{QJsonObject{{u"file"_s, m_component->currentData().toString()},
                                        {u"entry"_s, m_entry->value()},
                                        {u"preset"_s, QString::fromLatin1(m_preset.toBase64())}}}
            .toJson(QJsonDocument::Compact);
    }

    void restoreDefaults() override
    {
        m_component->setCurrentIndex(0);
        m_entry->setValue(0);
        m_preset.clear();
    }

private:
    void updateConfigureButton()
    {
        bool available = !m_component->currentData().toString().isEmpty();
#ifdef Q_OS_LINUX
        available = available && wineReady();
#endif
        m_configure->setEnabled(available);
    }

#ifdef Q_OS_LINUX
    void addWineSetup()
    {
        auto* setup = new QPushButton{QCoreApplication::translate("FoobarDsp", "Prepare Wine for DSP components"), this};
        auto* status = new QLabel{this};
        status->setWordWrap(true);
        contentLayout()->addWidget(status);
        contentLayout()->addWidget(setup);

        const QString wine = wineProgram();
        if(wine.isEmpty()) {
            status->setText(QCoreApplication::translate("FoobarDsp", "Install Wine x86-64 to load these components."));
            setup->setEnabled(false);
            return;
        }
        if(wineReady()) {
            status->setText(QCoreApplication::translate("FoobarDsp", "Wine is ready."));
            setup->setEnabled(false);
            return;
        }

        auto* process = new QProcess{this};
        process->setProcessEnvironment(wineEnvironment());
        process->setStandardOutputFile(QProcess::nullDevice());
        process->setStandardErrorFile(QProcess::nullDevice());
        const auto finished = [this, status, setup](bool success) {
            const bool ready = success && wineReady();
            status->setText(ready ? QCoreApplication::translate("FoobarDsp", "Wine is ready.")
                                  : QCoreApplication::translate("FoobarDsp", "Wine setup failed."));
            setup->setEnabled(!ready);
            updateConfigureButton();
        };
        connect(process, &QProcess::finished, this,
                [finished](int exit, QProcess::ExitStatus state) { finished(exit == 0 && state == QProcess::NormalExit); });
        connect(process, &QProcess::errorOccurred, this, [finished](QProcess::ProcessError error) {
            if(error == QProcess::FailedToStart) {
                finished(false);
            }
        });
        connect(setup, &QPushButton::clicked, this, [setup, status, process, wine] {
            setup->setEnabled(false);
            status->setText(QCoreApplication::translate("FoobarDsp", "Preparing Wine…"));
            process->start(wine, {u"wineboot"_s, u"--init"_s});
        });
    }
#endif

    void configureComponent()
    {
        const Settings settings{m_component->currentData().toString(), m_entry->value(), m_preset};
        const auto path = componentPath(settings.file);
        auto worker = std::make_unique<Worker>();
        if(path.isEmpty() || !worker->start(path, 44100, 2, settings)) {
            showConfigurationError();
            return;
        }

        m_component->setEnabled(false);
        m_entry->setEnabled(false);
        m_configure->setEnabled(false);
        setButtonsVisible(false);
        m_worker = std::move(worker);
        m_worker->configure([this](std::optional<QByteArray> preset) {
            QTimer::singleShot(0, this, [this, preset = std::move(preset)] {
                m_worker.reset();
                m_component->setEnabled(true);
                m_entry->setEnabled(true);
                m_configure->setEnabled(true);
                setButtonsVisible(true);
                if(preset) {
                    m_preset = *preset;
                }
                else {
                    showConfigurationError();
                }
            });
        });
    }

    void showConfigurationError()
    {
        QMessageBox::warning(this, displayName(),
                             QCoreApplication::translate("FoobarDsp", "The component could not be configured."));
    }

    QComboBox* m_component;
    QSpinBox* m_entry;
    QPushButton* m_configure;
    QByteArray m_preset;
    std::unique_ptr<Worker> m_worker;
};

class SettingsProvider final : public DspSettingsProvider
{
public:
    QString id() const override
    {
        return QString::fromLatin1(Id);
    }

    QString displayName() const override
    {
        return ::Fooyin::displayName();
    }

    DspSettingsDialog* createSettingsWidget(QWidget* parent) override
    {
        return new SettingsDialog{parent};
    }
};
} // namespace

std::vector<DspNode::Entry> FoobarDspPlugin::dspCreators() const
{
    return {{.id = QString::fromLatin1(Id), .name = displayName(),
             .factory = [] { return std::make_unique<FoobarDsp>(); }}};
}

std::vector<std::unique_ptr<DspSettingsProvider>> FoobarDspPlugin::settingsProviders() const
{
    std::vector<std::unique_ptr<DspSettingsProvider>> providers;
    providers.push_back(std::make_unique<SettingsProvider>());
    return providers;
}
} // namespace Fooyin
