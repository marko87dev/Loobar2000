// SPDX-License-Identifier: GPL-3.0-or-later

#include "pcmlevelplugin.h"

#include <gui/dsp/dspsettingsdialog.h>

#include <QCoreApplication>
#include <QDoubleSpinBox>
#include <QFormLayout>

#include <cmath>
#include <optional>

using namespace Qt::StringLiterals;

namespace Fooyin {
namespace {
const auto GainId            = u"loobar2000.pcmgain"_s;
constexpr double MinimumGain = -60.0;
constexpr double MaximumGain = 12.0;

QString gainName()
{
    return QCoreApplication::translate("PcmLevel", "PCM Gain");
}

std::optional<double> readGain(const QByteArray& saved)
{
    if(saved.isEmpty()) {
        return 0.0;
    }
    bool ok           = false;
    const double gain = saved.toDouble(&ok);
    if(!ok || !std::isfinite(gain) || gain < MinimumGain || gain > MaximumGain) {
        return {};
    }
    return gain;
}

class GainNode final : public DspNode
{
public:
    QString id() const override
    {
        return GainId;
    }
    QString name() const override
    {
        return gainName();
    }
    void prepare(const AudioFormat&) override { }

    void process(ProcessingBufferList& chunks) override
    {
        if(m_multiplier == 1.0) {
            return;
        }
        for(size_t index = 0; index < chunks.count(); ++index) {
            for(double& sample : chunks.item(index)->data()) {
                sample *= m_multiplier;
            }
        }
    }

    QByteArray saveSettings() const override
    {
        return QByteArray::number(m_gain);
    }

    bool loadSettings(const QByteArray& settings) override
    {
        if(const auto gain = readGain(settings)) {
            m_gain       = *gain;
            m_multiplier = std::pow(10.0, m_gain / 20.0);
            return true;
        }
        return false;
    }

private:
    double m_gain{0.0};
    double m_multiplier{1.0};
};

class GainSettings final : public DspSettingsDialog
{
public:
    explicit GainSettings(QWidget* parent)
        : DspSettingsDialog{parent}
        , m_gain{new QDoubleSpinBox(this)}
    {
        m_gain->setRange(MinimumGain, MaximumGain);
        m_gain->setDecimals(2);
        m_gain->setSuffix(u" dB"_s);
        auto* layout = new QFormLayout(this);
        layout->addRow(gainName(), m_gain);
    }

    void loadSettings(const QByteArray& saved) override
    {
        m_gain->setValue(readGain(saved).value_or(0.0));
    }
    QByteArray saveSettings() const override
    {
        return QByteArray::number(m_gain->value());
    }
    void restoreDefaults() override
    {
        m_gain->setValue(0.0);
    }

private:
    QDoubleSpinBox* m_gain;
};

class GainSettingsProvider final : public DspSettingsProvider
{
public:
    QString id() const override
    {
        return GainId;
    }
    QString displayName() const override
    {
        return gainName();
    }
    DspSettingsDialog* createSettingsWidget(QWidget* parent) override
    {
        return new GainSettings(parent);
    }
};
} // namespace

std::vector<DspNode::Entry> PcmLevelPlugin::dspCreators() const
{
    return {{.id = GainId, .name = gainName(), .factory = [] { return std::make_unique<GainNode>(); }}};
}

std::vector<std::unique_ptr<DspSettingsProvider>> PcmLevelPlugin::settingsProviders() const
{
    std::vector<std::unique_ptr<DspSettingsProvider>> result;
    result.push_back(std::make_unique<GainSettingsProvider>());
    return result;
}
} // namespace Fooyin
