#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include "SynthwaveLookAndFeel.h"
#include "OscPanel.h"
#include "Visualizers.h"
#include "KnobBox.h"
#include "../DSP/Parameters.h"
#include "../DSP/LarusSynthEngine.h"

namespace larus
{

class MainSynthPage : public juce::Component
{
public:
    MainSynthPage(juce::AudioProcessorValueTreeState& apvtsRef,
                  LarusSynthEngine& engineRef,
                  std::function<void(int, int)> onModDropCb,
                  std::function<void(int)> onEditWtCb = {})
        : apvts(apvtsRef),
          engine(engineRef),
          oscAPanel(apvtsRef, engineRef, true, onModDropCb, onEditWtCb),
          oscBPanel(apvtsRef, engineRef, false, onModDropCb, onEditWtCb)
    {
        setOpaque(true);
        addAndMakeVisible(oscAPanel);
        addAndMakeVisible(oscBPanel);

        // --- DUAL FILTER (FLT 1 / FLT 2 tabs!) ---
        fltTab1Btn.setButtonText("FLT 1");
        fltTab1Btn.onClick = [this]() { selectFilterTab(0); };
        fltTab2Btn.setButtonText("FLT 2");
        fltTab2Btn.onClick = [this]() { selectFilterTab(1); };
        addAndMakeVisible(fltTab1Btn);
        addAndMakeVisible(fltTab2Btn);

        fltOnBtn.setButtonText("ON");
        LarusColors::tagAccentRole(fltOnBtn, AccentRole::Tertiary);
        addAndMakeVisible(fltOnBtn);
        fltOnAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts, ParamID::fltOn, fltOnBtn);

        fltModeBox.addItemList(getFilterModeNames(), 1);
        addAndMakeVisible(fltModeBox);
        fltModeAtt = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(apvts, ParamID::fltMode, fltModeBox);

        flt2OnBtn.setButtonText("ON");
        LarusColors::tagAccentRole(flt2OnBtn, AccentRole::Secondary);
        addChildComponent(flt2OnBtn);
        flt2OnAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts, ParamID::flt2On, flt2OnBtn);

        flt2ModeBox.addItemList(getFilterModeNames(), 1);
        addChildComponent(flt2ModeBox);
        flt2ModeAtt = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(apvts, ParamID::flt2Mode, flt2ModeBox);

        flt2ParBtn.setButtonText("PARALLEL");
        LarusColors::tagAccentRole(flt2ParBtn, AccentRole::Primary);
        addChildComponent(flt2ParBtn);
        flt2ParAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts, ParamID::flt2Parallel, flt2ParBtn);

        addAndMakeVisible(fltDisplay);

        auto setupRoute = [&](juce::ToggleButton& btn, const juce::String& txt, const char* id,
                              std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment>& att, AccentRole r)
        {
            btn.setButtonText(txt);
            LarusColors::tagAccentRole(btn, r);
            addAndMakeVisible(btn);
            att = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts, id, btn);
        };
        setupRoute(rtABtn, "A", ParamID::fltRouteA, rtAAtt, AccentRole::Primary);
        setupRoute(rtBBtn, "B", ParamID::fltRouteB, rtBAtt, AccentRole::Secondary);
        setupRoute(rtSBtn, "S", ParamID::fltRouteSub, rtSAtt, AccentRole::Warm);
        setupRoute(rtNBtn, "N", ParamID::fltRouteNoise, rtNAtt, AccentRole::Highlight);

        kCutoff = std::make_unique<KnobBox>(apvts, ParamID::fltCutoff,   "CUTOFF", LarusColors::cyan);
        kRes    = std::make_unique<KnobBox>(apvts, ParamID::fltRes,      "RES",    LarusColors::purple);
        kDrive  = std::make_unique<KnobBox>(apvts, ParamID::fltDrive,    "DRIVE",  LarusColors::amber);
        kFat    = std::make_unique<KnobBox>(apvts, ParamID::fltFat,      "FAT",    LarusColors::magenta);
        kKt     = std::make_unique<KnobBox>(apvts, ParamID::fltKeytrack, "KEYTRK", LarusColors::purple);
        kFltMix = std::make_unique<KnobBox>(apvts, ParamID::fltMix,      "MIX",    LarusColors::cyan);
        for (auto* k : { kCutoff.get(), kRes.get(), kDrive.get(), kFat.get(), kKt.get(), kFltMix.get() })
        {
            k->setOnModDropped(onModDropCb);
            addAndMakeVisible(k);
        }

        kF2Cut = std::make_unique<KnobBox>(apvts, ParamID::flt2Cutoff, "CUT 2",   LarusColors::magenta);
        kF2Res = std::make_unique<KnobBox>(apvts, ParamID::flt2Res,    "RES 2",   LarusColors::purple);
        kF2Drv = std::make_unique<KnobBox>(apvts, ParamID::flt2Drive,  "DRV 2",   LarusColors::amber);
        kF2Mix = std::make_unique<KnobBox>(apvts, ParamID::flt2Mix,    "MIX 2",   LarusColors::cyan);
        for (auto* k : { kF2Cut.get(), kF2Res.get(), kF2Drv.get(), kF2Mix.get() })
        {
            k->setOnModDropped(onModDropCb);
            addChildComponent(k);
        }

        // --- SUB & NOISE ---
        subOnBtn.setButtonText("SUB");
        LarusColors::tagAccentRole(subOnBtn, AccentRole::Warm);
        addAndMakeVisible(subOnBtn);
        subOnAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts, ParamID::subOn, subOnBtn);

        subDirBtn.setButtonText("DIRECT");
        LarusColors::tagAccentRole(subDirBtn, AccentRole::Warm);
        addAndMakeVisible(subDirBtn);
        subDirAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts, ParamID::subDirect, subDirBtn);

        subShapeBox.addItemList(getSubShapeNames(), 1);
        addAndMakeVisible(subShapeBox);
        subShapeAtt = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(apvts, ParamID::subShape, subShapeBox);

        kSubOct  = std::make_unique<KnobBox>(apvts, ParamID::subOct,       "OCT",     LarusColors::amber);
        kSubLvl  = std::make_unique<KnobBox>(apvts, ParamID::subLevel,     "LEVEL",   LarusColors::amber);
        kVintage = std::make_unique<KnobBox>(apvts, ParamID::vintageDrift, "VINTAGE", LarusColors::magenta);
        kSubLvl->setOnModDropped(onModDropCb);
        addAndMakeVisible(kSubOct.get());
        addAndMakeVisible(kSubLvl.get());
        addAndMakeVisible(kVintage.get());

        noiseOnBtn.setButtonText("NOISE");
        LarusColors::tagAccentRole(noiseOnBtn, AccentRole::Highlight);
        addAndMakeVisible(noiseOnBtn);
        noiseOnAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts, ParamID::noiseOn, noiseOnBtn);

        noiseTypeBox.addItemList(getNoiseTypeNames(), 1);
        addAndMakeVisible(noiseTypeBox);
        noiseTypeAtt = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(apvts, ParamID::noiseType, noiseTypeBox);

        pbRangeBox.addItemList(getPbRangeNames(), 1);
        addAndMakeVisible(pbRangeBox);
        pbRangeAtt = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(apvts, ParamID::pbRange, pbRangeBox);

        kNoiseLvl   = std::make_unique<KnobBox>(apvts, ParamID::noiseLevel, "LEVEL", LarusColors::lime);
        kNoisePitch = std::make_unique<KnobBox>(apvts, ParamID::noisePitch, "TONE",  LarusColors::lime);
        kNoiseLvl->setOnModDropped(onModDropCb);
        addAndMakeVisible(kNoiseLvl.get());
        addAndMakeVisible(kNoisePitch.get());

        // --- ENVELOPES 1..3 + DRAG CHIPS ---
        addAndMakeVisible(envDisplay);
        for (int i = 0; i < 3; ++i)
        {
            auto& btn = envTabBtns[static_cast<size_t>(i)];
            btn.setButtonText(i == 0 ? "ENV 1" : ("ENV " + juce::String(i + 1)));
            btn.onClick = [this, i]() { selectEnvTab(i); };
            addAndMakeVisible(btn);

            envDragChips[static_cast<size_t>(i)] = std::make_unique<ModSourceDragChip>(
                "DRAG ENV " + juce::String(i + 1), ModSrc_Env1 + i, LarusColors::cyan);
            addChildComponent(envDragChips[static_cast<size_t>(i)].get());

            envA[static_cast<size_t>(i)] = std::make_unique<KnobBox>(apvts, ParamID::envAttack(i + 1),  "ATK", LarusColors::cyan);
            envD[static_cast<size_t>(i)] = std::make_unique<KnobBox>(apvts, ParamID::envDecay(i + 1),   "DEC", LarusColors::cyan);
            envS[static_cast<size_t>(i)] = std::make_unique<KnobBox>(apvts, ParamID::envSustain(i + 1), "SUS", LarusColors::purple);
            envR[static_cast<size_t>(i)] = std::make_unique<KnobBox>(apvts, ParamID::envRelease(i + 1), "REL", LarusColors::magenta);
            addChildComponent(envA[static_cast<size_t>(i)].get());
            addChildComponent(envD[static_cast<size_t>(i)].get());
            addChildComponent(envS[static_cast<size_t>(i)].get());
            addChildComponent(envR[static_cast<size_t>(i)].get());
        }

        // --- LFOs 1..3 + DRAWABLE MSEG + DRAG CHIPS ---
        addAndMakeVisible(lfoDisplay);
        for (int i = 0; i < 3; ++i)
        {
            auto& btn = lfoTabBtns[static_cast<size_t>(i)];
            btn.setButtonText("LFO " + juce::String(i + 1));
            btn.onClick = [this, i]() { selectLfoTab(i); };
            addAndMakeVisible(btn);

            lfoDragChips[static_cast<size_t>(i)] = std::make_unique<ModSourceDragChip>(
                "DRAG LFO " + juce::String(i + 1), ModSrc_Lfo1 + i, LarusColors::magenta);
            addChildComponent(lfoDragChips[static_cast<size_t>(i)].get());

            auto& sb = lfoShapeBox[static_cast<size_t>(i)];
            sb.addItemList(getLfoShapeNames(), 1);
            addChildComponent(sb);
            lfoShapeAtt[static_cast<size_t>(i)] = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(
                apvts, ParamID::lfoShape(i + 1), sb);

            auto& mb = lfoModeBox[static_cast<size_t>(i)];
            mb.addItemList(getLfoModeNames(), 1);
            addChildComponent(mb);
            lfoModeAtt[static_cast<size_t>(i)] = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(
                apvts, ParamID::lfoMode(i + 1), mb);

            auto& syncBtn = lfoSyncBtn[static_cast<size_t>(i)];
            syncBtn.setButtonText("BPM");
            LarusColors::tagAccentRole(syncBtn, AccentRole::Secondary);
            addChildComponent(syncBtn);
            lfoSyncAtt[static_cast<size_t>(i)] = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(
                apvts, ParamID::lfoSync(i + 1), syncBtn);

            auto& db = lfoDivBox[static_cast<size_t>(i)];
            db.addItemList(getLfoSyncDivNames(), 1);
            addChildComponent(db);
            lfoDivAtt[static_cast<size_t>(i)] = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(
                apvts, ParamID::lfoSyncDiv(i + 1), db);

            lfoRateK[static_cast<size_t>(i)] = std::make_unique<KnobBox>(apvts, ParamID::lfoRate(i + 1), "RATE", LarusColors::magenta);
            addChildComponent(lfoRateK[static_cast<size_t>(i)].get());
        }
        selectLfoTab(0);

        // --- 4 SERUM MACROS + DRAG CHIPS ---
        juce::Colour macroCols[4] = { LarusColors::cyan, LarusColors::magenta, LarusColors::purple, LarusColors::amber };
        for (int i = 0; i < 4; ++i)
        {
            macroK[static_cast<size_t>(i)] = std::make_unique<KnobBox>(apvts, ParamID::macro(i + 1),
                                                                       "MACRO " + juce::String(i + 1), macroCols[i]);
            addAndMakeVisible(macroK[static_cast<size_t>(i)].get());

            macroDragChips[static_cast<size_t>(i)] = std::make_unique<ModSourceDragChip>(
                "M" + juce::String(i + 1), ModSrc_Macro1 + i, macroCols[i]);
            addAndMakeVisible(macroDragChips[static_cast<size_t>(i)].get());
        }

        // Select initial tabs only AFTER all child knobs and chips exist!
        selectFilterTab(0);
        selectEnvTab(0);
        selectLfoTab(0);
    }

    void setMacroLabels(const juce::String& m1, const juce::String& m2, const juce::String& m3, const juce::String& m4)
    {
        if (macroK[0]) macroK[0]->label.setText(m1, juce::dontSendNotification);
        if (macroK[1]) macroK[1]->label.setText(m2, juce::dontSendNotification);
        if (macroK[2]) macroK[2]->label.setText(m3, juce::dontSendNotification);
        if (macroK[3]) macroK[3]->label.setText(m4, juce::dontSendNotification);
    }

    void refreshVisualizers()
    {
        oscAPanel.refreshDisplay();
        oscBPanel.refreshDisplay();

        auto getF = [&](const juce::String& id) -> float
        {
            if (auto* v = apvts.getRawParameterValue(id))
                return v->load(std::memory_order_relaxed);
            return 0.0f;
        };

        if (activeFltTab == 0)
            fltDisplay.setState(static_cast<int>(std::round(getF(ParamID::fltMode))),
                                getF(ParamID::fltCutoff), getF(ParamID::fltRes));
        else
            fltDisplay.setState(static_cast<int>(std::round(getF(ParamID::flt2Mode))),
                                getF(ParamID::flt2Cutoff), getF(ParamID::flt2Res));

        // Live animated mod rings on filter & sub/noise knobs!
        if (kCutoff)   kCutoff->setLiveModOffset(engine.getLiveModOffset(ModDst_FltCutoff));
        if (kRes)      kRes->setLiveModOffset(engine.getLiveModOffset(ModDst_FltRes));
        if (kDrive)    kDrive->setLiveModOffset(engine.getLiveModOffset(ModDst_FltDrive));
        if (kF2Cut)    kF2Cut->setLiveModOffset(engine.getLiveModOffset(ModDst_Flt2Cutoff));
        if (kSubLvl)   kSubLvl->setLiveModOffset(engine.getLiveModOffset(ModDst_SubLevel));
        if (kNoiseLvl) kNoiseLvl->setLiveModOffset(engine.getLiveModOffset(ModDst_NoiseLevel));

        int ei = activeEnvIdx + 1;
        juce::Colour envCols[3] = { LarusColors::cyan, LarusColors::purple, LarusColors::magenta };
        envDisplay.setADSR(getF(ParamID::envAttack(ei)), getF(ParamID::envDecay(ei)),
                           getF(ParamID::envSustain(ei)), getF(ParamID::envRelease(ei)),
                           envCols[activeEnvIdx]);

        int li = activeLfoIdx + 1;
        juce::Colour lfoCols[3] = { LarusColors::magenta, LarusColors::cyan, LarusColors::amber };
        lfoDisplay.setCurveTarget(&engine.getCustomLfoCurve(activeLfoIdx));
        lfoDisplay.setShape(static_cast<int>(std::round(getF(ParamID::lfoShape(li)))), lfoCols[activeLfoIdx]);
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
        auto area = getLocalBounds().reduced(6);
        int topH = static_cast<int>(area.getHeight() * 0.56f);
        auto topRow = area.removeFromTop(topH);
        area.removeFromTop(6);
        auto botRow = area;

        int wA = static_cast<int>(topRow.getWidth() * 0.35f);
        int wB = static_cast<int>(topRow.getWidth() * 0.35f);
        oscAPanel.setBounds(topRow.removeFromLeft(wA).reduced(3));
        oscBPanel.setBounds(topRow.removeFromLeft(wB).reduced(3));
        fltCardBounds = topRow.reduced(3);

        // Layout Dual Filter card
        {
            auto r = fltCardBounds.reduced(8);
            auto hdr = r.removeFromTop(24);
            fltTab1Btn.setBounds(hdr.removeFromLeft(46));
            hdr.removeFromLeft(2);
            fltTab2Btn.setBounds(hdr.removeFromLeft(46));
            hdr.removeFromLeft(5);
            auto onArea = hdr.removeFromLeft(48);
            fltOnBtn.setBounds(onArea);
            flt2OnBtn.setBounds(onArea);
            hdr.removeFromLeft(4);
            fltModeBox.setBounds(hdr);
            flt2ModeBox.setBounds(hdr);
            r.removeFromTop(5);

            auto routeRow = r.removeFromTop(22);
            int rw = routeRow.getWidth() / 4;
            rtABtn.setBounds(routeRow.removeFromLeft(rw).reduced(2, 0));
            rtBBtn.setBounds(routeRow.removeFromLeft(rw).reduced(2, 0));
            rtSBtn.setBounds(routeRow.removeFromLeft(rw).reduced(2, 0));
            rtNBtn.setBounds(routeRow.reduced(2, 0));
            flt2ParBtn.setBounds(fltCardBounds.reduced(8).withTrimmedTop(29).removeFromTop(22).removeFromLeft(110));
            r.removeFromTop(5);

            fltDisplay.setBounds(r.removeFromTop(88));
            r.removeFromTop(5);

            auto r1 = r;
            int kw = r1.getWidth() / 6;
            KnobBox* fk[] = { kCutoff.get(), kRes.get(), kDrive.get(), kFat.get(), kKt.get(), kFltMix.get() };
            for (int i = 0; i < 6; ++i) fk[i]->setBounds(r1.removeFromLeft(kw));

            auto r2 = r;
            int kw2 = r2.getWidth() / 4;
            KnobBox* fk2[] = { kF2Cut.get(), kF2Res.get(), kF2Drv.get(), kF2Mix.get() };
            for (int i = 0; i < 4; ++i) fk2[i]->setBounds(r2.removeFromLeft(kw2));
        }

        // Bottom row: SUB/NOISE (24%) | ENVS (30%) | LFOS (28%) | MACROS (18%)
        int bw = botRow.getWidth();
        subCardBounds   = botRow.removeFromLeft(static_cast<int>(bw * 0.24f)).reduced(3);
        envCardBounds   = botRow.removeFromLeft(static_cast<int>(bw * 0.30f)).reduced(3);
        lfoCardBounds   = botRow.removeFromLeft(static_cast<int>(bw * 0.28f)).reduced(3);
        macroCardBounds = botRow.reduced(3);

        // Layout Sub & Noise
        {
            auto r = subCardBounds.reduced(8);
            auto subHalf = r.removeFromTop(r.getHeight() / 2);
            auto sHdr = subHalf.removeFromTop(24);
            subOnBtn.setBounds(sHdr.removeFromLeft(62));
            sHdr.removeFromLeft(4);
            subDirBtn.setBounds(sHdr.removeFromRight(64));
            sHdr.removeFromRight(4);
            subShapeBox.setBounds(sHdr);
            subHalf.removeFromTop(4);
            int sw = subHalf.getWidth() / 3;
            kSubOct->setBounds(subHalf.removeFromLeft(sw));
            kSubLvl->setBounds(subHalf.removeFromLeft(sw));
            kVintage->setBounds(subHalf);

            r.removeFromTop(4);
            auto nHdr = r.removeFromTop(24);
            noiseOnBtn.setBounds(nHdr.removeFromLeft(66));
            nHdr.removeFromLeft(3);
            pbRangeBox.setBounds(nHdr.removeFromRight(74));
            nHdr.removeFromRight(3);
            noiseTypeBox.setBounds(nHdr);
            r.removeFromTop(4);
            kNoiseLvl->setBounds(r.removeFromLeft(r.getWidth() / 2));
            kNoisePitch->setBounds(r);
        }

        // Layout Envelopes + Drag Chip
        {
            auto r = envCardBounds.reduced(8);
            auto tabs = r.removeFromTop(24);
            auto dragSlot = tabs.removeFromRight(76);
            for (int i = 0; i < 3; ++i) envDragChips[static_cast<size_t>(i)]->setBounds(dragSlot.reduced(1));
            tabs.removeFromRight(4);
            int tw = tabs.getWidth() / 3;
            for (int i = 0; i < 3; ++i)
                envTabBtns[static_cast<size_t>(i)].setBounds(tabs.removeFromLeft(tw).reduced(2, 0));

            r.removeFromTop(5);
            envDisplay.setBounds(r.removeFromTop(70));
            r.removeFromTop(5);
            int kw = r.getWidth() / 4;
            for (int i = 0; i < 3; ++i)
            {
                auto row = r;
                envA[static_cast<size_t>(i)]->setBounds(row.removeFromLeft(kw));
                envD[static_cast<size_t>(i)]->setBounds(row.removeFromLeft(kw));
                envS[static_cast<size_t>(i)]->setBounds(row.removeFromLeft(kw));
                envR[static_cast<size_t>(i)]->setBounds(row);
            }
        }

        // Layout LFOs + Drag Chip
        {
            auto r = lfoCardBounds.reduced(8);
            auto tabs = r.removeFromTop(24);
            auto dragSlot = tabs.removeFromRight(74);
            for (int i = 0; i < 3; ++i) lfoDragChips[static_cast<size_t>(i)]->setBounds(dragSlot.reduced(1));
            tabs.removeFromRight(4);
            int tw = tabs.getWidth() / 3;
            for (int i = 0; i < 3; ++i)
                lfoTabBtns[static_cast<size_t>(i)].setBounds(tabs.removeFromLeft(tw).reduced(2, 0));

            r.removeFromTop(5);
            lfoDisplay.setBounds(r.removeFromTop(68));
            r.removeFromTop(5);

            for (int i = 0; i < 3; ++i)
            {
                auto ctrl = r;
                auto leftCol = ctrl.removeFromLeft(ctrl.getWidth() - 68);
                auto row1 = leftCol.removeFromTop(24);
                lfoShapeBox[static_cast<size_t>(i)].setBounds(row1.removeFromLeft(row1.getWidth() * 62 / 100).reduced(1));
                lfoModeBox[static_cast<size_t>(i)].setBounds(row1.reduced(1));
                leftCol.removeFromTop(4);
                auto row2 = leftCol.removeFromTop(24);
                lfoSyncBtn[static_cast<size_t>(i)].setBounds(row2.removeFromLeft(54).reduced(1));
                lfoDivBox[static_cast<size_t>(i)].setBounds(row2.reduced(1));
                lfoRateK[static_cast<size_t>(i)]->setBounds(ctrl);
            }
        }

        // Layout Macros + 4 Drag Chips
        {
            auto r = macroCardBounds.reduced(8, 8);
            auto hdr = r.removeFromTop(18);
            hdr.removeFromLeft(72);
            int cw = hdr.getWidth() / 4;
            for (int i = 0; i < 4; ++i)
                macroDragChips[static_cast<size_t>(i)]->setBounds(hdr.removeFromLeft(cw).reduced(1, 0));

            r.removeFromTop(4);
            int halfH = r.getHeight() / 2;
            auto topM = r.removeFromTop(halfH).reduced(0, 1);
            auto botM = r.reduced(0, 1);
            macroK[0]->setBounds(topM.removeFromLeft(topM.getWidth() / 2));
            macroK[1]->setBounds(topM);
            macroK[2]->setBounds(botM.removeFromLeft(botM.getWidth() / 2));
            macroK[3]->setBounds(botM);
        }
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
        SynthwaveLookAndFeel::drawModuleCard(g, fltCardBounds.toFloat(),   LarusColors::purple,  false);
        SynthwaveLookAndFeel::drawModuleCard(g, subCardBounds.toFloat(),   LarusColors::amber,   false);
        SynthwaveLookAndFeel::drawModuleCard(g, envCardBounds.toFloat(),   LarusColors::cyan,    false);
        SynthwaveLookAndFeel::drawModuleCard(g, lfoCardBounds.toFloat(),   LarusColors::magenta, false);
        SynthwaveLookAndFeel::drawModuleCard(g, macroCardBounds.toFloat(), LarusColors::purple,  false, "MACROS");
    }
    void selectFilterTab(int idx)
    {
        activeFltTab = idx;
        bool f1 = (idx == 0);
        fltTab1Btn.setToggleState(f1, juce::dontSendNotification);
        fltTab2Btn.setToggleState(!f1, juce::dontSendNotification);

        fltOnBtn.setVisible(f1); fltModeBox.setVisible(f1);
        rtABtn.setVisible(f1); rtBBtn.setVisible(f1); rtSBtn.setVisible(f1); rtNBtn.setVisible(f1);
        for (auto* k : { kCutoff.get(), kRes.get(), kDrive.get(), kFat.get(), kKt.get(), kFltMix.get() })
            k->setVisible(f1);

        flt2OnBtn.setVisible(!f1); flt2ModeBox.setVisible(!f1); flt2ParBtn.setVisible(!f1);
        for (auto* k : { kF2Cut.get(), kF2Res.get(), kF2Drv.get(), kF2Mix.get() })
            k->setVisible(!f1);

        refreshVisualizers();
    }

    void selectEnvTab(int idx)
    {
        activeEnvIdx = idx;
        for (int i = 0; i < 3; ++i)
        {
            bool vis = (i == idx);
            envTabBtns[static_cast<size_t>(i)].setToggleState(vis, juce::dontSendNotification);
            envDragChips[static_cast<size_t>(i)]->setVisible(vis);
            envA[static_cast<size_t>(i)]->setVisible(vis);
            envD[static_cast<size_t>(i)]->setVisible(vis);
            envS[static_cast<size_t>(i)]->setVisible(vis);
            envR[static_cast<size_t>(i)]->setVisible(vis);
        }
        refreshVisualizers();
    }

    void selectLfoTab(int idx)
    {
        activeLfoIdx = idx;
        for (int i = 0; i < 3; ++i)
        {
            bool vis = (i == idx);
            lfoTabBtns[static_cast<size_t>(i)].setToggleState(vis, juce::dontSendNotification);
            lfoDragChips[static_cast<size_t>(i)]->setVisible(vis);
            lfoShapeBox[static_cast<size_t>(i)].setVisible(vis);
            lfoModeBox[static_cast<size_t>(i)].setVisible(vis);
            lfoSyncBtn[static_cast<size_t>(i)].setVisible(vis);
            lfoDivBox[static_cast<size_t>(i)].setVisible(vis);
            lfoRateK[static_cast<size_t>(i)]->setVisible(vis);
        }
        refreshVisualizers();
    }

    juce::AudioProcessorValueTreeState& apvts;
    LarusSynthEngine& engine;
    OscPanel oscAPanel;
    OscPanel oscBPanel;

    juce::Rectangle<int> fltCardBounds, subCardBounds, envCardBounds, lfoCardBounds, macroCardBounds;

    // Dual Filter
    int activeFltTab = 0;
    juce::TextButton fltTab1Btn, fltTab2Btn;
    juce::ToggleButton fltOnBtn, flt2OnBtn, flt2ParBtn, rtABtn, rtBBtn, rtSBtn, rtNBtn;
    juce::ComboBox fltModeBox, flt2ModeBox;
    FilterCurveDisplay fltDisplay;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> fltOnAtt, flt2OnAtt, flt2ParAtt, rtAAtt, rtBAtt, rtSAtt, rtNAtt;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> fltModeAtt, flt2ModeAtt;
    std::unique_ptr<KnobBox> kCutoff, kRes, kDrive, kFat, kKt, kFltMix;
    std::unique_ptr<KnobBox> kF2Cut, kF2Res, kF2Drv, kF2Mix;

    // Sub, Noise, Vintage Drift & Pitch Bend Range
    juce::ToggleButton subOnBtn, subDirBtn, noiseOnBtn;
    juce::ComboBox subShapeBox, noiseTypeBox, pbRangeBox;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> subOnAtt, subDirAtt, noiseOnAtt;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> subShapeAtt, noiseTypeAtt, pbRangeAtt;
    std::unique_ptr<KnobBox> kSubOct, kSubLvl, kVintage, kNoiseLvl, kNoisePitch;

    // Envelopes
    int activeEnvIdx = 0;
    std::array<juce::TextButton, 3> envTabBtns;
    std::array<std::unique_ptr<ModSourceDragChip>, 3> envDragChips;
    EnvelopeDisplay envDisplay;
    std::array<std::unique_ptr<KnobBox>, 3> envA, envD, envS, envR;

    // LFOs
    int activeLfoIdx = 0;
    std::array<juce::TextButton, 3> lfoTabBtns;
    std::array<std::unique_ptr<ModSourceDragChip>, 3> lfoDragChips;
    LfoDisplay lfoDisplay;
    std::array<juce::ComboBox, 3> lfoShapeBox, lfoModeBox, lfoDivBox;
    std::array<juce::ToggleButton, 3> lfoSyncBtn;
    std::array<std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment>, 3> lfoShapeAtt, lfoModeAtt, lfoDivAtt;
    std::array<std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment>, 3> lfoSyncAtt;
    std::array<std::unique_ptr<KnobBox>, 3> lfoRateK;

    // Macros
    std::array<std::unique_ptr<KnobBox>, 4> macroK;
    std::array<std::unique_ptr<ModSourceDragChip>, 4> macroDragChips;
    juce::Image cardCache;
};

} // namespace larus
