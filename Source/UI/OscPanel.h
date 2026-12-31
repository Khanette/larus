#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include "SynthwaveLookAndFeel.h"
#include "Visualizers.h"
#include "KnobBox.h"
#include "../DSP/Parameters.h"
#include "../DSP/LarusSynthEngine.h"

namespace larus
{

class OscPanel : public juce::Component
{
public:
    OscPanel(juce::AudioProcessorValueTreeState& apvtsRef,
             LarusSynthEngine& engineRef,
             bool isOscA,
             std::function<void(int, int)> onModDropCb,
             std::function<void(int)> onEditWtCb = {})
        : apvts(apvtsRef),
          engine(engineRef),
          oscA(isOscA),
          accent(isOscA ? LarusColors::cyan : LarusColors::magenta),
          wtDisplay(engineRef.getWavetableBank(), engineRef.getGranularBank(), isOscA ? 0 : 1, isOscA ? LarusColors::cyan : LarusColors::magenta),
          onEditWt(std::move(onEditWtCb))
    {
        setOpaque(true);
        auto p = [&](const char* a, const char* b) { return isOscA ? a : b; };

        powerBtn.setButtonText(isOscA ? "OSC A" : "OSC B");
        LarusColors::tagAccentRole(powerBtn, isOscA ? AccentRole::Primary : AccentRole::Secondary);
        addAndMakeVisible(powerBtn);
        powerAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(
            apvts, p(ParamID::oscAOn, ParamID::oscBOn), powerBtn);

        engineBox.addItemList(getOscEngineNames(), 1);
        addAndMakeVisible(engineBox);
        engineAtt = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(
            apvts, p(ParamID::oscAEngine, ParamID::oscBEngine), engineBox);

        wtBox.addItemList(getWavetableNames(), 1);
        addAndMakeVisible(wtBox);
        wtAtt = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(
            apvts, p(ParamID::oscAWt, ParamID::oscBWt), wtBox);

        warpBox.addItemList(getWarpModeNames(), 1);
        addAndMakeVisible(warpBox);
        warpAtt = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(
            apvts, p(ParamID::oscAWarpMode, ParamID::oscBWarpMode), warpBox);

        loadWavBtn.setButtonText("LOAD WAV");
        loadWavBtn.getProperties().set("larusActionRole", static_cast<int>(AccentRole::Highlight));
        loadWavBtn.onClick = [this]() { openWavFileChooser(); };
        addChildComponent(loadWavBtn);

        unisonModeBox.addItemList(getUnisonModeNames(), 1);
        addAndMakeVisible(unisonModeBox);
        unisonModeAtt = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(
            apvts, p(ParamID::oscAUnisonMode, ParamID::oscBUnisonMode), unisonModeBox);

        editWtBtn.setButtonText("EDIT WT");
        editWtBtn.getProperties().set("larusActionRole", static_cast<int>(isOscA ? AccentRole::Primary : AccentRole::Secondary));
        editWtBtn.onClick = [this]() { if (onEditWt) onEditWt(oscA ? 0 : 1); };
        addAndMakeVisible(editWtBtn);

        wtDisplay.setOnFileDropped([this](const juce::File& f)
        {
            if (engine.getGranularBank().loadFromFile(oscA ? 0 : 1, f))
            {
                if (auto* ep = apvts.getParameter(oscA ? ParamID::oscAEngine : ParamID::oscBEngine))
                    ep->setValueNotifyingHost(ep->convertTo0to1(static_cast<float>(Engine_Granular)));
                wtDisplay.repaint();
            }
        });
        addAndMakeVisible(wtDisplay);

        kWtPos   = std::make_unique<KnobBox>(apvts, p(ParamID::oscAWtPos,   ParamID::oscBWtPos),   "SHAPE/POS", accent);
        kWarpAmt = std::make_unique<KnobBox>(apvts, p(ParamID::oscAWarpAmt, ParamID::oscBWarpAmt), "WARP/FB",   accent);
        kUnison  = std::make_unique<KnobBox>(apvts, p(ParamID::oscAUnison,  ParamID::oscBUnison),  "UNISON",    accent);
        kDetune  = std::make_unique<KnobBox>(apvts, p(ParamID::oscADetune,  ParamID::oscBDetune),  "DETUNE",    accent);
        kBlend   = std::make_unique<KnobBox>(apvts, p(ParamID::oscABlend,   ParamID::oscBBlend),   "BLEND",     accent);
        kWidth   = std::make_unique<KnobBox>(apvts, p(ParamID::oscAWidth,   ParamID::oscBWidth),   "WIDTH",     accent);
        kOct     = std::make_unique<KnobBox>(apvts, p(ParamID::oscAOct,     ParamID::oscBOct),     "OCT",       LarusColors::purple);
        kSemi    = std::make_unique<KnobBox>(apvts, p(ParamID::oscASemi,    ParamID::oscBSemi),    "SEMI",      LarusColors::purple);
        kFine    = std::make_unique<KnobBox>(apvts, p(ParamID::oscAFine,    ParamID::oscBFine),    "FINE",      LarusColors::purple);
        kLevel   = std::make_unique<KnobBox>(apvts, p(ParamID::oscALevel,   ParamID::oscBLevel),   "LEVEL",     accent);
        kPan     = std::make_unique<KnobBox>(apvts, p(ParamID::oscAPan,     ParamID::oscBPan),     "PAN",       accent);

        for (auto* k : { kWtPos.get(), kWarpAmt.get(), kUnison.get(), kDetune.get(), kBlend.get(),
                         kWidth.get(), kOct.get(), kSemi.get(), kFine.get(), kLevel.get(), kPan.get() })
        {
            k->setOnModDropped(onModDropCb);
            addAndMakeVisible(k);
        }
    }

    void refreshDisplay()
    {
        auto getF = [&](const char* a, const char* b) -> float
        {
            if (auto* v = apvts.getRawParameterValue(oscA ? a : b))
                return v->load(std::memory_order_relaxed);
            return 0.0f;
        };
        int eng   = static_cast<int>(std::round(getF(ParamID::oscAEngine, ParamID::oscBEngine)));
        int wtIdx = static_cast<int>(std::round(getF(ParamID::oscAWt, ParamID::oscBWt)));
        float pos = getF(ParamID::oscAWtPos, ParamID::oscBWtPos);
        int wMode = static_cast<int>(std::round(getF(ParamID::oscAWarpMode, ParamID::oscBWarpMode)));
        float wAmt = getF(ParamID::oscAWarpAmt, ParamID::oscBWarpAmt);
        wtDisplay.setState(eng, wtIdx, pos, wMode, wAmt);

        // Update live animated modulation rings on knobs!
        for (auto* k : { kWtPos.get(), kWarpAmt.get(), kDetune.get(), kLevel.get() })
            k->setLiveModOffset(engine.getLiveModOffset(k->getModDest()));

        if (eng != lastEngineLabel)
        {
            lastEngineLabel = eng;
            bool isGran = (eng == Engine_Granular);
            loadWavBtn.setVisible(isGran);
            wtBox.setVisible(!isGran);

            auto setWtLabels = [&](const std::array<const char*, 10>& labels)
            {
                for (int i = 0; i < 10; ++i)
                    wtBox.changeItemText(i + 1, labels[static_cast<size_t>(i)]);
                wtBox.repaint();
            };

            switch (eng)
            {
                case Engine_Analog:
                    kWtPos->label.setText("WAVE", juce::dontSendNotification);
                    kWarpAmt->label.setText("WARP", juce::dontSendNotification);
                    setWtLabels({ "Basic / Ratio 1:1", "Analog / Ratio 2:1", "SuperSaw / Ratio 3:1", "FM Bell / Ratio 3.5:1",
                                  "Formant / Ratio 1.41", "Reese / Ratio 0.5:1", "Chiptune / Ratio 4:1", "Glass / Ratio 7:1",
                                  "AI Custom A", "AI Custom B" });
                    break;
                case Engine_Wavetable:
                    kWtPos->label.setText("WT POS", juce::dontSendNotification);
                    kWarpAmt->label.setText("WARP", juce::dontSendNotification);
                    setWtLabels({ "Basic Shapes", "Analog Synthwave", "Hyper SuperSaw", "FM Metallic",
                                  "Vocal Formant", "Reese Neuro", "Retro Chiptune", "Glass Pluck",
                                  "AI Custom A", "AI Custom B" });
                    break;
                case Engine_FM:
                    kWtPos->label.setText("FM IDX", juce::dontSendNotification);
                    kWarpAmt->label.setText("FM FB", juce::dontSendNotification);
                    setWtLabels({ "Ratio 1:1", "Ratio 2:1", "Ratio 3:1", "Ratio 3.5:1 Bell",
                                  "Ratio 1.41 Metal", "Ratio 0.5:1 Sub", "Ratio 4:1", "Ratio 7:1 Tine",
                                  "Ratio 1.5:1", "Ratio 2.5:1" });
                    break;
                case Engine_Physical:
                    kWtPos->label.setText("BRIGHT", juce::dontSendNotification);
                    kWarpAmt->label.setText("BODY", juce::dontSendNotification);
                    setWtLabels({ "Acoustic Harp", "Nylon Guitar", "Steel String", "Kalimba Mallet",
                                  "Warm Pluck", "Cello Pluck", "Sitar String", "Wood Marimba",
                                  "Acoustic Harp", "Nylon Guitar" });
                    break;
                case Engine_Additive:
                    kWtPos->label.setText("TILT", juce::dontSendNotification);
                    kWarpAmt->label.setText("ODD/EV", juce::dontSendNotification);
                    setWtLabels({ "Hammond Organ", "Warm Choir", "Glass Bell", "Symphonic Brass",
                                  "Pure Flute", "Lush Strings", "Clarinet (Odd)", "Octave Shimmer",
                                  "Hammond Organ", "Warm Choir" });
                    break;
                case Engine_Granular:
                    kWtPos->label.setText("SCAN", juce::dontSendNotification);
                    kWarpAmt->label.setText("GRAIN", juce::dontSendNotification);
                    break;
            }
        }
    }

    void lookAndFeelChanged() override
    {
        rebuildCardCache();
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
        auto r = getLocalBounds().reduced(8);

        auto hdr1 = r.removeFromTop(24);
        powerBtn.setBounds(hdr1.removeFromLeft(68));
        hdr1.removeFromLeft(5);
        warpBox.setBounds(hdr1.removeFromRight(88));
        hdr1.removeFromRight(5);
        engineBox.setBounds(hdr1);

        r.removeFromTop(4);
        auto bankRow = r.removeFromTop(22);
        editWtBtn.setBounds(bankRow.removeFromRight(60));
        bankRow.removeFromRight(4);
        unisonModeBox.setBounds(bankRow.removeFromRight(76));
        bankRow.removeFromRight(4);
        wtBox.setBounds(bankRow);
        loadWavBtn.setBounds(bankRow);
        r.removeFromTop(5);

        auto mid = r.removeFromTop(96);
        auto sideKnobs = mid.removeFromRight(120);
        wtDisplay.setBounds(mid.withTrimmedRight(6));

        auto topSide = sideKnobs.removeFromTop(48);
        kWtPos->setBounds(topSide.removeFromLeft(60));
        kWarpAmt->setBounds(topSide);
        kLevel->setBounds(sideKnobs.removeFromLeft(60));
        kPan->setBounds(sideKnobs);

        r.removeFromTop(5);
        int kw = r.getWidth() / 7;
        KnobBox* row[] = { kUnison.get(), kDetune.get(), kBlend.get(), kWidth.get(),
                           kOct.get(), kSemi.get(), kFine.get() };
        for (int i = 0; i < 7; ++i)
            row[i]->setBounds(r.removeFromLeft(kw));
        cardCache = {};
    }

private:
    void rebuildCardCache()
    {
        int w = getWidth(), h = getHeight();
        if (w <= 0 || h <= 0) return;
        cardCache = juce::Image(juce::Image::RGB, w, h, true, juce::SoftwareImageType());
        juce::Graphics g(cardCache);
        g.fillAll(LarusColors::deckTop.interpolatedWith(LarusColors::deckBot, 0.35f));
        SynthwaveLookAndFeel::drawModuleCard(g, juce::Rectangle<float>(0.0f, 0.0f, static_cast<float>(w), static_cast<float>(h)),
                                             oscA ? LarusColors::cyan : LarusColors::magenta, false);
    }
    void openWavFileChooser()
    {
        chooser = std::make_unique<juce::FileChooser>("Load Granular Audio Sample (.wav, .mp3, .ogg, .flac)",
                                                      juce::File(), "*.wav;*.aiff;*.mp3;*.flac;*.ogg");
        juce::Component::SafePointer<OscPanel> safeThis(this);
        chooser->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                             [safeThis](const juce::FileChooser& fc)
                             {
                                 if (!safeThis) return;
                                 auto file = fc.getResult();
                                 if (file.existsAsFile())
                                 {
                                     safeThis->engine.getGranularBank().loadFromFile(safeThis->oscA ? 0 : 1, file);
                                     safeThis->wtDisplay.repaint();
                                 }
                             });
    }

    juce::AudioProcessorValueTreeState& apvts;
    LarusSynthEngine& engine;
    bool oscA;
    juce::Colour accent;
    int lastEngineLabel = -1;

    juce::ToggleButton powerBtn;
    juce::ComboBox engineBox, wtBox, warpBox, unisonModeBox;
    juce::TextButton loadWavBtn, editWtBtn;
    WavetableDisplay wtDisplay;
    std::function<void(int)> onEditWt;
    std::unique_ptr<juce::FileChooser> chooser;

    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> powerAtt;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> engineAtt, wtAtt, warpAtt, unisonModeAtt;

    std::unique_ptr<KnobBox> kWtPos, kWarpAmt, kUnison, kDetune, kBlend, kWidth;
    std::unique_ptr<KnobBox> kOct, kSemi, kFine, kLevel, kPan;
    juce::Image cardCache;
};

} // namespace larus
