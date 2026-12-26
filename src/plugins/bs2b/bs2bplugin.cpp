// SPDX-License-Identifier: GPL-3.0-or-later

#include "bs2bplugin.h"

#include <bs2b/bs2b.h>

#include <QComboBox>
#include <QCoreApplication>
#include <QDataStream>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QIODevice>
#include <QSignalBlocker>
#include <QSpinBox>
#include <QVBoxLayout>

#include <array>
#include <cmath>
#include <optional>

using namespace Qt::StringLiterals;

namespace Fooyin {
namespace {
constexpr char DspId[]         = "loobar2000.bs2b";
constexpr qint32 PresetVersion = 1;

struct Level
{
    qint32 cutoff;
    qint32 feed;
    bool operator==(const Level&) const = default;
};

struct Preset
{
    const char* name;
    Level level;
};

constexpr std::array Presets{
    Preset{QT_TRANSLATE_NOOP("Bs2b", "Default (700 Hz, 4.5 dB)"), {700, 45}},
    Preset{QT_TRANSLATE_NOOP("Bs2b", "Chu Moy (700 Hz, 6.0 dB)"), {700, 60}},
    Preset{QT_TRANSLATE_NOOP("Bs2b", "Jan Meier (650 Hz, 9.5 dB)"), {650, 95}},
};

QString dspName()
{
    return QCoreApplication::translate("Bs2b", "Bauer Crossfeed (BS2B)");
}

QByteArray encode(Level level)
{
    QByteArray data;
    QDataStream stream{&data, QIODevice::WriteOnly};
    stream << PresetVersion << level.cutoff << level.feed;
    return data;
}

std::optional<Level> decode(const QByteArray& data)
{
    if(data.isEmpty()) {
        return Presets.front().level;
    }

    QDataStream stream{data};
    qint32 version{};
    Level level{};
    stream >> version >> level.cutoff >> level.feed;
    if(stream.status() != QDataStream::Ok || !stream.atEnd() || version != PresetVersion || level.cutoff < BS2B_MINFCUT
       || level.cutoff > BS2B_MAXFCUT || level.feed < BS2B_MINFEED || level.feed > BS2B_MAXFEED) {
        return {};
    }
    return level;
}

class Bs2bDsp final : public DspNode
{
public:
    QString name() const override
    {
        return dspName();
    }

    QString id() const override
    {
        return QString::fromLatin1(DspId);
    }

    void prepare(const AudioFormat& format) override
    {
        m_processor.reset();
        if(format.isValid() && format.channelCount() == 2 && format.sampleRate() >= BS2B_MINSRATE
           && format.sampleRate() <= BS2B_MAXSRATE
           && format.channelLayout() == AudioFormat::defaultChannelLayoutForChannelCount(2)) {
            m_processor.reset(bs2b_open());
            if(m_processor) {
                bs2b_set_srate(m_processor.get(), format.sampleRate());
                configure();
            }
        }
    }

    void process(ProcessingBufferList& chunks) override
    {
        if(!m_processor) {
            return;
        }
        for(size_t index = 0; index < chunks.count(); ++index) {
            auto* chunk = chunks.item(index);
            if(chunk->format().channelCount() == 2 && chunk->frameCount() > 0) {
                bs2b_cross_feed_d(m_processor.get(), chunk->data().data(), chunk->frameCount());
            }
        }
    }

    void reset() override
    {
        if(m_processor) {
            bs2b_clear(m_processor.get());
        }
    }

    void flush(ProcessingBufferList&, FlushMode mode) override
    {
        if(mode == FlushMode::Flush) {
            reset();
        }
    }

    QByteArray saveSettings() const override
    {
        return encode(m_level);
    }

    bool loadSettings(const QByteArray& data) override
    {
        if(const auto level = decode(data)) {
            m_level = *level;
            if(m_processor) {
                configure();
            }
            return true;
        }
        return false;
    }

private:
    void configure()
    {
        const auto level = static_cast<uint32_t>(m_level.cutoff) | (static_cast<uint32_t>(m_level.feed) << 16);
        bs2b_set_level(m_processor.get(), level);
        reset();
    }

    Level m_level{Presets.front().level};
    std::unique_ptr<t_bs2bd, decltype(&bs2b_close)> m_processor{nullptr, &bs2b_close};
};

class SettingsDialog final : public DspSettingsDialog
{
public:
    explicit SettingsDialog(QWidget* parent)
        : DspSettingsDialog{parent}
        , m_presets{new QComboBox{this}}
        , m_cutoff{new QSpinBox{this}}
        , m_feed{new QDoubleSpinBox{this}}
    {
        for(const auto& preset : Presets) {
            m_presets->addItem(QCoreApplication::translate("Bs2b", preset.name));
        }
        m_presets->addItem(QCoreApplication::translate("Bs2b", "Custom"));
        m_cutoff->setRange(BS2B_MINFCUT, BS2B_MAXFCUT);
        m_cutoff->setSuffix(u" Hz"_s);
        m_feed->setRange(BS2B_MINFEED / 10.0, BS2B_MAXFEED / 10.0);
        m_feed->setDecimals(1);
        m_feed->setSingleStep(0.1);
        m_feed->setSuffix(u" dB"_s);

        auto* form = new QFormLayout;
        form->addRow(QCoreApplication::translate("Bs2b", "Preset"), m_presets);
        form->addRow(QCoreApplication::translate("Bs2b", "Cutoff frequency"), m_cutoff);
        form->addRow(QCoreApplication::translate("Bs2b", "Crossfeed level"), m_feed);
        contentLayout()->addLayout(form);

        connect(m_presets, &QComboBox::activated, this, [this](int index) {
            if(index < static_cast<int>(Presets.size())) {
                setLevel(Presets.at(index).level);
            }
        });
        connect(m_cutoff, &QSpinBox::valueChanged, this, [this] { updatePreset(); });
        connect(m_feed, &QDoubleSpinBox::valueChanged, this, [this] { updatePreset(); });
        restoreDefaults();
    }

    void loadSettings(const QByteArray& data) override
    {
        setLevel(decode(data).value_or(Presets.front().level));
    }

    QByteArray saveSettings() const override
    {
        return encode(level());
    }

    void restoreDefaults() override
    {
        setLevel(Presets.front().level);
    }

private:
    [[nodiscard]] Level level() const
    {
        return {m_cutoff->value(), static_cast<qint32>(std::lround(10 * m_feed->value()))};
    }

    void setLevel(Level value)
    {
        const QSignalBlocker blockCutoff{m_cutoff};
        const QSignalBlocker blockFeed{m_feed};
        m_cutoff->setValue(value.cutoff);
        m_feed->setValue(value.feed / 10.0);
        updatePreset();
    }

    void updatePreset()
    {
        const auto value = level();
        for(size_t index = 0; index < Presets.size(); ++index) {
            if(Presets.at(index).level == value) {
                m_presets->setCurrentIndex(static_cast<int>(index));
                return;
            }
        }
        m_presets->setCurrentIndex(static_cast<int>(Presets.size()));
    }

    QComboBox* m_presets;
    QSpinBox* m_cutoff;
    QDoubleSpinBox* m_feed;
};

class SettingsProvider final : public DspSettingsProvider
{
public:
    QString id() const override
    {
        return QString::fromLatin1(DspId);
    }

    QString displayName() const override
    {
        return dspName();
    }

    DspSettingsDialog* createSettingsWidget(QWidget* parent) override
    {
        return new SettingsDialog{parent};
    }
};
} // namespace

std::vector<DspNode::Entry> Bs2bPlugin::dspCreators() const
{
    return {
        {.id = QString::fromLatin1(DspId), .name = dspName(), .factory = [] { return std::make_unique<Bs2bDsp>(); }}};
}

std::vector<std::unique_ptr<DspSettingsProvider>> Bs2bPlugin::settingsProviders() const
{
    std::vector<std::unique_ptr<DspSettingsProvider>> providers;
    providers.push_back(std::make_unique<SettingsProvider>());
    return providers;
}
} // namespace Fooyin
