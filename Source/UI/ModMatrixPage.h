#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include "SynthwaveLookAndFeel.h"
#include "../DSP/Parameters.h"

namespace larus
{

class ModMatrixPage : public juce::Component
{
public:
    explicit ModMatrixPage(juce::AudioProcessorValueTreeState& apvtsRef)
        : apvts(apvtsRef)
    {
        setOpaque(true);
        for (int i = 0; i < 8; ++i)
        {
            auto& row = rows[static_cast<size_t>(i)];
            row.idxLabel.setText("SLOT " + juce::String(i + 1), juce::dontSendNotification);
            row.idxLabel.setFont(juce::FontOptions(12.0f, juce::Font::bold));
            row.idxLabel.setColour(juce::Label::textColourId, (i % 2 == 0) ? LarusColors::cyan : LarusColors::magenta);
            addAndMakeVisible(row.idxLabel);

            row.srcBox.addItemList(getModSourceNames(), 1);
            addAndMakeVisible(row.srcBox);
            row.srcAtt = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(
                apvts, ParamID::modSrc(i + 1), row.srcBox);

            row.amtSlider.setSliderStyle(juce::Slider::LinearHorizontal);
            row.amtSlider.setTextBoxStyle(juce::Slider::TextBoxRight, false, 52, 22);
            row.amtSlider.setColour(juce::Slider::thumbColourId, LarusColors::cyan);
            addAndMakeVisible(row.amtSlider);
            row.amtAtt = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
                apvts, ParamID::modAmt(i + 1), row.amtSlider);

            row.dstBox.addItemList(getModDestNames(), 1);
            addAndMakeVisible(row.dstBox);
            row.dstAtt = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(
                apvts, ParamID::modDst(i + 1), row.dstBox);

            row.clearBtn.setButtonText("X");
            row.clearBtn.onClick = [this, i]()
            {
                if (auto* p = apvts.getParameter(ParamID::modSrc(i + 1))) p->setValueNotifyingHost(0.0f);
                if (auto* p = apvts.getParameter(ParamID::modDst(i + 1))) p->setValueNotifyingHost(0.0f);
                if (auto* p = apvts.getParameter(ParamID::modAmt(i + 1))) p->setValueNotifyingHost(p->convertTo0to1(0.0f));
            };
            addAndMakeVisible(row.clearBtn);
        }
    }

    void lookAndFeelChanged() override
    {
        for (int i = 0; i < 8; ++i)
            rows[static_cast<size_t>(i)].idxLabel.setColour(juce::Label::textColourId, (i % 2 == 0) ? LarusColors::cyan : LarusColors::magenta);
        repaint();
    }

    void paint(juce::Graphics& g) override
    {
        g.fillAll(LarusColors::bgDeep);
        bool is3D = SynthwaveLookAndFeel::is3DActive(*this);
        auto b = getLocalBounds().toFloat().reduced(10.0f);
        SynthwaveLookAndFeel::drawModuleCard(g, b, LarusColors::purple, is3D);

        auto hdr = b.reduced(16.0f, 10.0f).removeFromTop(22.0f);
        g.setColour(LarusColors::textDim);
        g.setFont(juce::FontOptions(11.5f, juce::Font::bold));
        g.drawText("SLOT", hdr.removeFromLeft(80.0f), juce::Justification::centredLeft);
        g.drawText("MODULATION SOURCE", hdr.removeFromLeft(220.0f), juce::Justification::centredLeft);
        g.drawText("BIPOLAR AMOUNT (-100% .. +100%)", hdr.removeFromLeft(hdr.getWidth() - 280.0f), juce::Justification::centred);
        g.drawText("DESTINATION", hdr, juce::Justification::centredLeft);
    }

    void resized() override
    {
        auto area = getLocalBounds().reduced(24, 46);
        int rowH = std::min(44, area.getHeight() / 8);
        for (int i = 0; i < 8; ++i)
        {
            auto r = area.removeFromTop(rowH).reduced(0, 4);
            auto& row = rows[static_cast<size_t>(i)];
            row.idxLabel.setBounds(r.removeFromLeft(72));
            row.srcBox.setBounds(r.removeFromLeft(210));
            r.removeFromLeft(16);
            row.clearBtn.setBounds(r.removeFromRight(32));
            r.removeFromRight(10);
            row.dstBox.setBounds(r.removeFromRight(230));
            r.removeFromRight(16);
            row.amtSlider.setBounds(r);
        }
    }

private:
    struct ModRow
    {
        juce::Label idxLabel;
        juce::ComboBox srcBox, dstBox;
        juce::Slider amtSlider;
        juce::TextButton clearBtn;
        std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> srcAtt, dstAtt;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> amtAtt;
    };

    juce::AudioProcessorValueTreeState& apvts;
    std::array<ModRow, 8> rows;
};

} // namespace larus
