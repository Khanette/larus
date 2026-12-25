#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include "SynthwaveLookAndFeel.h"
#include "KnobBox.h"
#include "../DSP/Parameters.h"

namespace larus
{

// 10-Pedal Studio FX Rack (2x5 Grid: Chorus, Dist, Phaser, VHS Tape, Shimmer | Delay, Reverb, OTT, Sidechain Pump, 3-Band EQ)
class FXRackPage : public juce::Component
{
public:
    explicit FXRackPage(juce::AudioProcessorValueTreeState& apvts)
    {
        setOpaque(true);
        auto initToggle = [&](juce::ToggleButton& b, const juce::String& name, const char* id,
                              std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment>& att, juce::Colour col)
        {
            b.setButtonText(name);
            LarusColors::tagAccentRole(b, LarusColors::guessRoleFromColour(col));
            addAndMakeVisible(b);
            att = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts, id, b);
        };

        // Top Row (0..4)
        initToggle(chorusBtn, "HYPER CHORUS", ParamID::fxChorusOn, chorusAtt, LarusColors::cyan);
        kChRate  = std::make_unique<KnobBox>(apvts, ParamID::fxChorusRate,  "RATE",  LarusColors::cyan);
        kChDepth = std::make_unique<KnobBox>(apvts, ParamID::fxChorusDepth, "DEPTH", LarusColors::cyan);
        kChMix   = std::make_unique<KnobBox>(apvts, ParamID::fxChorusMix,   "MIX",   LarusColors::cyan);

        initToggle(distBtn, "DISTORT", ParamID::fxDistOn, distAtt, LarusColors::amber);
        distTypeBox.addItemList(getDistTypeNames(), 1);
        addAndMakeVisible(distTypeBox);
        distTypeAtt = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(apvts, ParamID::fxDistType, distTypeBox);
        kDistDrive = std::make_unique<KnobBox>(apvts, ParamID::fxDistDrive, "DRIVE", LarusColors::amber);
        kDistMix   = std::make_unique<KnobBox>(apvts, ParamID::fxDistMix,   "MIX",   LarusColors::amber);

        initToggle(phaserBtn, "NEON PHASER", ParamID::fxPhaserOn, phaserAtt, LarusColors::magenta);
        kPhRate  = std::make_unique<KnobBox>(apvts, ParamID::fxPhaserRate,  "RATE",  LarusColors::magenta);
        kPhDepth = std::make_unique<KnobBox>(apvts, ParamID::fxPhaserDepth, "DEPTH", LarusColors::magenta);
        kPhFb    = std::make_unique<KnobBox>(apvts, ParamID::fxPhaserFb,    "FDBK",  LarusColors::magenta);
        kPhMix   = std::make_unique<KnobBox>(apvts, ParamID::fxPhaserMix,   "MIX",   LarusColors::magenta);

        initToggle(vhsBtn, "VHS TAPE 84", ParamID::fxVhsOn, vhsAtt, LarusColors::amber);
        kVhsWow  = std::make_unique<KnobBox>(apvts, ParamID::fxVhsWow,     "WOW",   LarusColors::amber);
        kVhsFlut = std::make_unique<KnobBox>(apvts, ParamID::fxVhsFlutter, "FLUT",  LarusColors::amber);
        kVhsAge  = std::make_unique<KnobBox>(apvts, ParamID::fxVhsAge,     "AGE",   LarusColors::magenta);
        kVhsMix  = std::make_unique<KnobBox>(apvts, ParamID::fxVhsMix,     "MIX",   LarusColors::amber);

        initToggle(shimmerBtn, "SHIMMER +12", ParamID::fxShimmerOn, shimmerAtt, LarusColors::cyan);
        kShimAmt  = std::make_unique<KnobBox>(apvts, ParamID::fxShimmerAmt,  "AMT",   LarusColors::cyan);
        kShimTone = std::make_unique<KnobBox>(apvts, ParamID::fxShimmerTone, "TONE",  LarusColors::purple);
        kShimMix  = std::make_unique<KnobBox>(apvts, ParamID::fxShimmerMix,  "MIX",   LarusColors::cyan);

        // Bottom Row (5..9)
        initToggle(delayBtn, "PING-PONG", ParamID::fxDelayOn, delayAtt, LarusColors::purple);
        kDelL    = std::make_unique<KnobBox>(apvts, ParamID::fxDelayTimeL, "TIME L", LarusColors::purple);
        kDelR    = std::make_unique<KnobBox>(apvts, ParamID::fxDelayTimeR, "TIME R", LarusColors::purple);
        kDelFb   = std::make_unique<KnobBox>(apvts, ParamID::fxDelayFb,    "FDBK",   LarusColors::purple);
        kDelTone = std::make_unique<KnobBox>(apvts, ParamID::fxDelayTone,  "TONE",   LarusColors::purple);
        kDelMix  = std::make_unique<KnobBox>(apvts, ParamID::fxDelayMix,   "MIX",    LarusColors::purple);

        initToggle(revBtn, "COSMIC VERB", ParamID::fxReverbOn, revAtt, LarusColors::cyan);
        kRevSize  = std::make_unique<KnobBox>(apvts, ParamID::fxReverbSize,  "SIZE",  LarusColors::cyan);
        kRevDamp  = std::make_unique<KnobBox>(apvts, ParamID::fxReverbDamp,  "DAMP",  LarusColors::cyan);
        kRevWidth = std::make_unique<KnobBox>(apvts, ParamID::fxReverbWidth, "WIDTH", LarusColors::cyan);
        kRevMix   = std::make_unique<KnobBox>(apvts, ParamID::fxReverbMix,   "MIX",   LarusColors::cyan);

        initToggle(ottBtn, "OTT COMP", ParamID::fxOttOn, ottAtt, LarusColors::magenta);
        kOttDepth = std::make_unique<KnobBox>(apvts, ParamID::fxOttDepth, "DEPTH", LarusColors::magenta);
        kOttTime  = std::make_unique<KnobBox>(apvts, ParamID::fxOttTime,  "TIME",  LarusColors::purple);
        kOttMix   = std::make_unique<KnobBox>(apvts, ParamID::fxOttMix,   "MIX",   LarusColors::magenta);

        initToggle(pumpBtn, "PUMP SC", ParamID::fxPumpOn, pumpAtt, LarusColors::magenta);
        pumpRateBox.addItemList(getPumpRateNames(), 1);
        addAndMakeVisible(pumpRateBox);
        pumpRateAtt = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(apvts, ParamID::fxPumpRate, pumpRateBox);
        kPumpDepth = std::make_unique<KnobBox>(apvts, ParamID::fxPumpDepth, "DEPTH", LarusColors::magenta);
        kPumpShape = std::make_unique<KnobBox>(apvts, ParamID::fxPumpShape, "SHAPE", LarusColors::cyan);

        initToggle(eqBtn, "3-BAND EQ", ParamID::fxEqOn, eqAtt, LarusColors::lime);
        kEqLow  = std::make_unique<KnobBox>(apvts, ParamID::fxEqLow,  "LOW",  LarusColors::lime);
        kEqMid  = std::make_unique<KnobBox>(apvts, ParamID::fxEqMid,  "MID",  LarusColors::lime);
        kEqHigh = std::make_unique<KnobBox>(apvts, ParamID::fxEqHigh, "HIGH", LarusColors::lime);

        for (auto* k : { kChRate.get(), kChDepth.get(), kChMix.get(),
                         kDistDrive.get(), kDistMix.get(),
                         kPhRate.get(), kPhDepth.get(), kPhFb.get(), kPhMix.get(),
                         kVhsWow.get(), kVhsFlut.get(), kVhsAge.get(), kVhsMix.get(),
                         kShimAmt.get(), kShimTone.get(), kShimMix.get(),
                         kDelL.get(), kDelR.get(), kDelFb.get(), kDelTone.get(), kDelMix.get(),
                         kRevSize.get(), kRevDamp.get(), kRevWidth.get(), kRevMix.get(),
                         kOttDepth.get(), kOttTime.get(), kOttMix.get(),
                         kPumpDepth.get(), kPumpShape.get(),
                         kEqLow.get(), kEqMid.get(), kEqHigh.get() })
            addAndMakeVisible(k);
    }

    void lookAndFeelChanged() override
    {
        cardCache = {};
        repaint();
    }

    void visibilityChanged() override
    {
        if (!isVisible())
            cardCache = {};
    }

    void paint(juce::Graphics& g) override
    {
        if (cardCache.getWidth() != getWidth() || cardCache.getHeight() != getHeight())
            rebuildCardCache();
        if (cardCache.isValid())
            g.drawImageAt(cardCache, 0, 0);
    }

    void resized() override
    {
        auto area = getLocalBounds().reduced(8);
        int rowH = area.getHeight() / 2;
        auto top = area.removeFromTop(rowH);
        auto bot = area;

        int colW = top.getWidth() / 5;
        for (int i = 0; i < 5; ++i)
        {
            cards[static_cast<size_t>(i)]     = (i == 4 ? top : top.removeFromLeft(colW)).reduced(3);
            cards[static_cast<size_t>(i + 5)] = (i == 4 ? bot : bot.removeFromLeft(colW)).reduced(3);
        }

        auto layoutKnobs = [](juce::Rectangle<int> box, std::initializer_list<KnobBox*> ks)
        {
            int n = static_cast<int>(ks.size());
            int w = box.getWidth() / std::max(1, n);
            auto kRow = box.withSizeKeepingCentre(box.getWidth(), std::min(box.getHeight(), 86));
            for (auto* k : ks) k->setBounds(kRow.removeFromLeft(w).reduced(1));
        };

        // Top Row
        { auto r = cards[0].reduced(8); chorusBtn.setBounds(r.removeFromTop(24).removeFromLeft(130)); r.removeFromTop(6); layoutKnobs(r, { kChRate.get(), kChDepth.get(), kChMix.get() }); }
        { auto r = cards[1].reduced(8); auto h = r.removeFromTop(24); distBtn.setBounds(h.removeFromLeft(90)); h.removeFromLeft(4); distTypeBox.setBounds(h); r.removeFromTop(6); layoutKnobs(r, { kDistDrive.get(), kDistMix.get() }); }
        { auto r = cards[2].reduced(8); phaserBtn.setBounds(r.removeFromTop(24).removeFromLeft(126)); r.removeFromTop(6); layoutKnobs(r, { kPhRate.get(), kPhDepth.get(), kPhFb.get(), kPhMix.get() }); }
        { auto r = cards[3].reduced(8); vhsBtn.setBounds(r.removeFromTop(24).removeFromLeft(122)); r.removeFromTop(6); layoutKnobs(r, { kVhsWow.get(), kVhsFlut.get(), kVhsAge.get(), kVhsMix.get() }); }
        { auto r = cards[4].reduced(8); shimmerBtn.setBounds(r.removeFromTop(24).removeFromLeft(126)); r.removeFromTop(6); layoutKnobs(r, { kShimAmt.get(), kShimTone.get(), kShimMix.get() }); }

        // Bottom Row
        { auto r = cards[5].reduced(8); delayBtn.setBounds(r.removeFromTop(24).removeFromLeft(124)); r.removeFromTop(6); layoutKnobs(r, { kDelL.get(), kDelR.get(), kDelFb.get(), kDelTone.get(), kDelMix.get() }); }
        { auto r = cards[6].reduced(8); revBtn.setBounds(r.removeFromTop(24).removeFromLeft(126)); r.removeFromTop(6); layoutKnobs(r, { kRevSize.get(), kRevDamp.get(), kRevWidth.get(), kRevMix.get() }); }
        { auto r = cards[7].reduced(8); ottBtn.setBounds(r.removeFromTop(24).removeFromLeft(116)); r.removeFromTop(6); layoutKnobs(r, { kOttDepth.get(), kOttTime.get(), kOttMix.get() }); }
        { auto r = cards[8].reduced(8); auto h = r.removeFromTop(24); pumpBtn.setBounds(h.removeFromLeft(96)); h.removeFromLeft(4); pumpRateBox.setBounds(h); r.removeFromTop(6); layoutKnobs(r, { kPumpDepth.get(), kPumpShape.get() }); }
        { auto r = cards[9].reduced(8); eqBtn.setBounds(r.removeFromTop(24).removeFromLeft(114)); r.removeFromTop(6); layoutKnobs(r, { kEqLow.get(), kEqMid.get(), kEqHigh.get() }); }

        cardCache = {};
    }

private:
    void rebuildCardCache()
    {
        int w = getWidth(), h = getHeight();
        if (w <= 0 || h <= 0) return;
        cardCache = juce::Image(juce::Image::RGB, w, h, true, juce::SoftwareImageType());
        juce::Graphics g(cardCache);
        juce::ColourGradient dg(LarusColors::deckTop.interpolatedWith(LarusColors::deckBot, 0.25f), 0.0f, 0.0f,
                                LarusColors::deckBot, 0.0f, static_cast<float>(h), false);
        g.setGradientFill(dg);
        g.fillAll();
        juce::Colour cols[10] = {
            LarusColors::cyan, LarusColors::amber, LarusColors::magenta, LarusColors::amber, LarusColors::cyan,
            LarusColors::purple, LarusColors::cyan, LarusColors::magenta, LarusColors::magenta, LarusColors::lime
        };
        for (int i = 0; i < 10; ++i)
            SynthwaveLookAndFeel::drawModuleCard(g, cards[static_cast<size_t>(i)].toFloat(), cols[i], false);
    }

    std::array<juce::Rectangle<int>, 10> cards;
    juce::Image cardCache;

    juce::ToggleButton chorusBtn, distBtn, phaserBtn, vhsBtn, shimmerBtn;
    juce::ToggleButton delayBtn, revBtn, ottBtn, pumpBtn, eqBtn;
    juce::ComboBox distTypeBox, pumpRateBox;

    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> chorusAtt, distAtt, phaserAtt, vhsAtt, shimmerAtt;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> delayAtt, revAtt, ottAtt, pumpAtt, eqAtt;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> distTypeAtt, pumpRateAtt;

    std::unique_ptr<KnobBox> kChRate, kChDepth, kChMix;
    std::unique_ptr<KnobBox> kDistDrive, kDistMix;
    std::unique_ptr<KnobBox> kPhRate, kPhDepth, kPhFb, kPhMix;
    std::unique_ptr<KnobBox> kVhsWow, kVhsFlut, kVhsAge, kVhsMix;
    std::unique_ptr<KnobBox> kShimAmt, kShimTone, kShimMix;
    std::unique_ptr<KnobBox> kDelL, kDelR, kDelFb, kDelTone, kDelMix;
    std::unique_ptr<KnobBox> kRevSize, kRevDamp, kRevWidth, kRevMix;
    std::unique_ptr<KnobBox> kOttDepth, kOttTime, kOttMix;
    std::unique_ptr<KnobBox> kPumpDepth, kPumpShape;
    std::unique_ptr<KnobBox> kEqLow, kEqMid, kEqHigh;
};

} // namespace larus
