#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include "SynthwaveLookAndFeel.h"
#include "KnobBox.h"
#include "../DSP/Parameters.h"
#include "../DSP/ArpChordEngine.h"
#include <functional>

namespace larus
{

// Interactive 16-Step Synthwave Arpeggiator, Step Sequencer, Chord Memory & Scale Lock Page!
class ArpChordPage : public juce::Component
{
public:
    ArpChordPage(juce::AudioProcessorValueTreeState& apvts,
                 ArpChordEngine& arpRef,
                 std::function<void(const juce::String& prompt)> onAiArpCb)
        : arp(arpRef), onAiArp(std::move(onAiArpCb))
    {
        setOpaque(true);
        arpOnBtn.setButtonText("ARP / SEQ ON");
        LarusColors::tagAccentRole(arpOnBtn, AccentRole::Primary);
        addAndMakeVisible(arpOnBtn);
        arpOnAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts, ParamID::arpOn, arpOnBtn);

        arpModeBox.addItemList(getArpModeNames(), 1);
        addAndMakeVisible(arpModeBox);
        arpModeAtt = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(apvts, ParamID::arpMode, arpModeBox);

        arpRateBox.addItemList(getArpRateNames(), 1);
        addAndMakeVisible(arpRateBox);
        arpRateAtt = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(apvts, ParamID::arpRate, arpRateBox);

        kOct   = std::make_unique<KnobBox>(apvts, ParamID::arpOctaves,  "OCTAVES", LarusColors::cyan);
        kGate  = std::make_unique<KnobBox>(apvts, ParamID::arpGate,     "GATE",    LarusColors::magenta);
        kSwing = std::make_unique<KnobBox>(apvts, ParamID::arpSwing,    "SWING",   LarusColors::amber);
        kStrum = std::make_unique<KnobBox>(apvts, ParamID::chordStrum,  "STRUM",   LarusColors::cyan);
        kHuman = std::make_unique<KnobBox>(apvts, ParamID::arpHumanize, "HUMAN",   LarusColors::lime);
        addAndMakeVisible(kOct.get());
        addAndMakeVisible(kGate.get());
        addAndMakeVisible(kSwing.get());
        addAndMakeVisible(kStrum.get());
        addAndMakeVisible(kHuman.get());

        // Chord Memory & Scale Lock
        chordModeBox.addItemList(getChordModeNames(), 1);
        addAndMakeVisible(chordModeBox);
        chordModeAtt = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(apvts, ParamID::chordMode, chordModeBox);

        scaleLockBox.addItemList(getScaleLockNames(), 1);
        addAndMakeVisible(scaleLockBox);
        scaleLockAtt = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(apvts, ParamID::scaleLock, scaleLockBox);

        scaleRootBox.addItemList(getNoteRootNames(), 1);
        addAndMakeVisible(scaleRootBox);
        scaleRootAtt = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(apvts, ParamID::scaleRoot, scaleRootBox);

        // Quick Pattern Presets
        presetOutrunBtn.setButtonText("OUTRUN 16");
        presetOutrunBtn.onClick = [this]() { arp.loadPresetOutrun(); repaint(); };
        presetDreamBtn.setButtonText("DREAM ARP");
        presetDreamBtn.onClick  = [this]() { arp.loadPresetDreamArp(); repaint(); };
        presetAcidBtn.setButtonText("ACID SEQ");
        presetAcidBtn.onClick   = [this]() { arp.loadPresetAcidSeq(); repaint(); };
        presetBerlinBtn.setButtonText("BERLIN 8");
        presetBerlinBtn.onClick = [this]() { arp.loadPresetBerlin8(); repaint(); };
        presetTechnoBtn.setButtonText("TECHNO FM");
        presetTechnoBtn.onClick = [this]() { arp.loadPresetTechnoFm(); repaint(); };
        addAndMakeVisible(presetOutrunBtn);
        addAndMakeVisible(presetDreamBtn);
        addAndMakeVisible(presetAcidBtn);
        addAndMakeVisible(presetBerlinBtn);
        addAndMakeVisible(presetTechnoBtn);

        // AI Arp Pattern Generator
        aiArpEdit.setTextToShowWhenEmpty("Describe an AI arpeggio / sequence (e.g. 'Kavinsky dark 16th bassline' - any language)...", LarusColors::textDim);
        aiArpEdit.setFont(juce::FontOptions(14.5f));
        aiArpEdit.setJustification(juce::Justification::centredLeft);
        aiArpEdit.setIndents(7, 0);
        aiArpEdit.onReturnKey = [this]()
        {
            if (onAiArp && aiArpEdit.getText().trim().isNotEmpty())
                onAiArp(aiArpEdit.getText().trim());
        };
        addAndMakeVisible(aiArpEdit);

        aiArpBtn.setButtonText("AI GEN ARP");
        aiArpBtn.getProperties().set("larusActionRole", static_cast<int>(AccentRole::Secondary));
        aiArpBtn.onClick = [this]()
        {
            if (onAiArp && aiArpEdit.getText().trim().isNotEmpty())
                onAiArp(aiArpEdit.getText().trim());
        };
        addAndMakeVisible(aiArpBtn);
    }

    void refreshPlayhead()
    {
        int step = arp.getCurrentPlayStep();
        if (step != lastPlayStep)
        {
            lastPlayStep = step;
            repaint(gridBounds);
        }
    }

    void mouseDown(const juce::MouseEvent& e) override { handleStepGridMouse(e, true); }
    void mouseDrag(const juce::MouseEvent& e) override { handleStepGridMouse(e, false); }

    void paint(juce::Graphics& g) override
    {
        g.fillAll(LarusColors::bgDeep);
        SynthwaveLookAndFeel::drawModuleCard(g, topCard.toFloat(), LarusColors::cyan, false, "ARPEGGIATOR / 16-STEP SEQUENCER & CHORD / SCALE LOCK");
        SynthwaveLookAndFeel::drawModuleCard(g, seqCard.toFloat(), LarusColors::magenta, false, "16-STEP SEQUENCER  (Top: Gate  |  A: Accent  |  S: Slide/Tie  |  Drag: Pitch -12..+12)");

        // Labels above Chord / Scale combos
        g.setColour(LarusColors::textDim);
        g.setFont(juce::FontOptions(10.0f, juce::Font::bold));
        g.drawText("CHORD MODE", chordModeBox.getBounds().withY(chordModeBox.getY() - 18).withHeight(16), juce::Justification::centredLeft);
        g.drawText("SCALE LOCK", scaleLockBox.getBounds().withY(scaleLockBox.getY() - 18).withHeight(16), juce::Justification::centredLeft);
        g.drawText("ROOT",       scaleRootBox.getBounds().withY(scaleRootBox.getY() - 18).withHeight(16), juce::Justification::centredLeft);

        // Draw 16-Step Neon Sequencer Grid
        auto steps = arp.getSteps();
        int playStep = arp.getCurrentPlayStep();
        auto grid = gridBounds.toFloat();
        float colW = grid.getWidth() / 16.0f;

        for (int i = 0; i < 16; ++i)
        {
            auto col = juce::Rectangle<float>(grid.getX() + static_cast<float>(i) * colW, grid.getY(), colW, grid.getHeight()).reduced(3.0f, 2.0f);
            const auto& st = steps[static_cast<size_t>(i)];
            bool isPlaying = (i == playStep);

            // Top step toggle LED button (22px)
            auto ledRect = col.removeFromTop(22.0f);
            g.setColour(st.active ? (isPlaying ? LarusColors::lime : ((i % 4 == 0) ? LarusColors::cyan : LarusColors::magenta)).withAlpha(0.30f)
                                  : LarusColors::bgInset);
            g.fillRoundedRectangle(ledRect, 5.0f);
            g.setColour(st.active ? (isPlaying ? LarusColors::lime : ((i % 4 == 0) ? LarusColors::cyan : LarusColors::magenta))
                                  : LarusColors::borderDim);
            g.drawRoundedRectangle(ledRect, 5.0f, isPlaying ? 2.0f : 1.1f);
            g.setColour(st.active ? juce::Colours::white : LarusColors::textDim);
            g.setFont(juce::FontOptions(10.2f, juce::Font::bold));
            g.drawText(juce::String(i + 1), ledRect, juce::Justification::centred);

            col.removeFromTop(3.0f);

            // Accent (A) & Slide/Tie (S) toggle row (16px)
            auto modRow = col.removeFromTop(16.0f);
            auto accR = modRow.removeFromLeft(modRow.getWidth() * 0.5f).reduced(1.0f, 0.0f);
            auto sldR = modRow.reduced(1.0f, 0.0f);
            g.setColour(st.accent ? LarusColors::amber.withAlpha(0.36f) : LarusColors::bgInset);
            g.fillRoundedRectangle(accR, 3.0f);
            g.setColour(st.accent ? LarusColors::amber : LarusColors::borderDim);
            g.drawRoundedRectangle(accR, 3.0f, 0.9f);
            g.setColour(st.accent ? juce::Colours::white : LarusColors::textDim);
            g.setFont(juce::FontOptions(8.2f, juce::Font::bold));
            g.drawText("A", accR, juce::Justification::centred);

            g.setColour(st.slide ? LarusColors::cyan.withAlpha(0.36f) : LarusColors::bgInset);
            g.fillRoundedRectangle(sldR, 3.0f);
            g.setColour(st.slide ? LarusColors::cyan : LarusColors::borderDim);
            g.drawRoundedRectangle(sldR, 3.0f, 0.9f);
            g.setColour(st.slide ? juce::Colours::white : LarusColors::textDim);
            g.drawText("S", sldR, juce::Justification::centred);

            col.removeFromTop(4.0f);

            // Pitch/Offset bipolar bar (-12 .. +12 semitones)
            g.setColour(LarusColors::bgInset);
            g.fillRoundedRectangle(col, 5.0f);
            g.setColour(isPlaying ? LarusColors::lime : LarusColors::borderDim);
            g.drawRoundedRectangle(col, 5.0f, isPlaying ? 1.8f : 1.0f);

            float midY = col.getCentreY();
            g.setColour(LarusColors::borderGlow.withAlpha(0.35f));
            g.drawHorizontalLine(static_cast<int>(midY), col.getX() + 3.0f, col.getRight() - 3.0f);

            if (st.active)
            {
                float norm = static_cast<float>(st.semitoneOffset) / 12.0f; // -1..+1
                float barY = midY - norm * (col.getHeight() * 0.42f);
                float topY = std::min(midY, barY);
                float botY = std::max(midY, barY);
                auto barCol = (i % 4 == 0) ? LarusColors::cyan : LarusColors::magenta;
                if (isPlaying) barCol = LarusColors::lime;
                g.setColour(barCol.withAlpha(0.75f));
                g.fillRoundedRectangle(col.getX() + 4.0f, topY, col.getWidth() - 8.0f, std::max(4.0f, botY - topY), 3.0f);
                g.setColour(juce::Colours::white);
                g.setFont(juce::FontOptions(9.5f, juce::Font::bold));
                juce::String sTxt = (st.semitoneOffset > 0 ? "+" : "") + juce::String(st.semitoneOffset);
                g.drawText(sTxt, col.removeFromBottom(16.0f), juce::Justification::centred);
            }
        }
    }

    void resized() override
    {
        auto area = getLocalBounds().reduced(10);
        topCard = area.removeFromTop(154).reduced(2);
        area.removeFromTop(6);
        seqCard = area.reduced(2);

        // Layout Top Card
        {
            auto r = topCard.reduced(14, 10);
            r.removeFromTop(22);
            auto left = r.removeFromLeft(static_cast<int>(r.getWidth() * 0.56f));
            auto row1 = left.removeFromTop(28);
            arpOnBtn.setBounds(row1.removeFromLeft(142));
            row1.removeFromLeft(8);
            arpModeBox.setBounds(row1.removeFromLeft(118));
            row1.removeFromLeft(8);
            arpRateBox.setBounds(row1.removeFromLeft(80));
            left.removeFromTop(6);

            auto knobArea = left;
            kOct->setBounds(knobArea.removeFromLeft(78));
            kGate->setBounds(knobArea.removeFromLeft(78));
            kSwing->setBounds(knobArea.removeFromLeft(78));
            knobArea.removeFromLeft(12);

            auto preArea = knobArea.withSizeKeepingCentre(knobArea.getWidth(), 54);
            auto preRow1 = preArea.removeFromTop(25);
            preArea.removeFromTop(4);
            auto preRow2 = preArea;
            int pw1 = std::min(92, preRow1.getWidth() / 3);
            presetOutrunBtn.setBounds(preRow1.removeFromLeft(pw1).reduced(2, 0));
            presetDreamBtn.setBounds(preRow1.removeFromLeft(pw1).reduced(2, 0));
            presetAcidBtn.setBounds(preRow1.removeFromLeft(pw1).reduced(2, 0));
            int pw2 = std::min(110, preRow2.getWidth() / 2);
            presetBerlinBtn.setBounds(preRow2.removeFromLeft(pw2).reduced(2, 0));
            presetTechnoBtn.setBounds(preRow2.removeFromLeft(pw2).reduced(2, 0));

            r.removeFromLeft(14);
            auto rightTop = r.withTrimmedTop(18).removeFromTop(26);
            chordModeBox.setBounds(rightTop.removeFromLeft(155));
            rightTop.removeFromLeft(8);
            scaleLockBox.setBounds(rightTop.removeFromLeft(155));
            rightTop.removeFromLeft(8);
            scaleRootBox.setBounds(rightTop.removeFromLeft(66));

            auto rightBot = r.withTrimmedTop(48);
            kStrum->setBounds(rightBot.removeFromLeft(78));
            rightBot.removeFromLeft(8);
            kHuman->setBounds(rightBot.removeFromLeft(78));
        }

        // Layout Sequencer Card + AI Pattern Bar
        {
            auto r = seqCard.reduced(14);
            r.removeFromTop(24);
            auto aiRow = r.removeFromBottom(30);
            aiArpBtn.setBounds(aiRow.removeFromRight(120));
            aiRow.removeFromRight(8);
            aiArpEdit.setBounds(aiRow);
            r.removeFromBottom(8);
            gridBounds = r;
        }
    }

private:
    void handleStepGridMouse(const juce::MouseEvent& e, bool isClick)
    {
        if (!gridBounds.toFloat().contains(e.position)) return;
        float colW = static_cast<float>(gridBounds.getWidth()) / 16.0f;
        int idx = juce::jlimit(0, 15, static_cast<int>((e.position.x - static_cast<float>(gridBounds.getX())) / colW));
        auto steps = arp.getSteps();
        auto st = steps[static_cast<size_t>(idx)];

        float relY = e.position.y - static_cast<float>(gridBounds.getY());
        float relXInCol = (e.position.x - static_cast<float>(gridBounds.getX())) - static_cast<float>(idx) * colW;
        if (isClick && relY < 25.0f)
        {
            st.active = !st.active;
            arp.setStep(idx, st);
            repaint();
        }
        else if (isClick && relY >= 25.0f && relY < 45.0f)
        {
            if (relXInCol < colW * 0.5f) st.accent = !st.accent;
            else                         st.slide  = !st.slide;
            arp.setStep(idx, st);
            repaint();
        }
        else if (relY >= 45.0f)
        {
            float barTop = static_cast<float>(gridBounds.getY()) + 47.0f;
            float barH   = std::max(10.0f, static_cast<float>(gridBounds.getHeight()) - 47.0f);
            float norm = 1.0f - 2.0f * juce::jlimit(0.0f, 1.0f, (e.position.y - barTop) / barH); // -1..+1
            st.semitoneOffset = juce::jlimit(-12, 12, static_cast<int>(std::round(norm * 12.0f)));
            st.active = true;
            arp.setStep(idx, st);
            repaint();
        }
    }

    ArpChordEngine& arp;
    std::function<void(const juce::String&)> onAiArp;
    int lastPlayStep = -1;

    juce::Rectangle<int> topCard, seqCard, gridBounds;
    juce::ToggleButton arpOnBtn;
    juce::ComboBox arpModeBox, arpRateBox, chordModeBox, scaleLockBox, scaleRootBox;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> arpOnAtt;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> arpModeAtt, arpRateAtt, chordModeAtt, scaleLockAtt, scaleRootAtt;
    std::unique_ptr<KnobBox> kOct, kGate, kSwing, kStrum, kHuman;
    juce::TextButton presetOutrunBtn, presetDreamBtn, presetAcidBtn, presetBerlinBtn, presetTechnoBtn;
    juce::TextEditor aiArpEdit;
    juce::TextButton aiArpBtn;
};

} // namespace larus
