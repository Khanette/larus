#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "../DSP/Parameters.h"
#include "../DSP/SynthModelProfiles.h"
#include "../DSP/LarusSynthEngine.h"
#include "SynthwaveLookAndFeel.h"
#include "KnobBox.h"
#include <vector>
#include <memory>

namespace larus
{

// Photorealistic 3D Vintage Hardware Control:
// Supports Moog/Prophet Silver-Cap Skirted Knobs, Oberheim Fluted Knobs, Korg MS-20 Chrome-Ringed Knobs,
// TB-303 Acid Knobs, and Sculpted Concave Roland/Yamaha/ARP Console Faders (with optional ARP LED tip!)
class VintageHardwareControl : public juce::Component
{
public:
    enum Style
    {
        KnobMoogSkirt = 0,     // Minimoog Model D / Prophet-5 (scalloped bakelite + spun silver conical cap + scale ticks)
        KnobOberheimFluted,    // OB-Xa (deep 12-flute black barrel + silver crown + bold pointer)
        KnobKorgPointed,       // Korg MS-20 (matte black drum + chrome ring + bold white pointer + white 0..10 scale)
        KnobAcid303,           // Roland TB-303 (silver bezel + dark brushed cap + high-contrast orange/red pointer)
        VerticalFader          // Roland / Yamaha / ARP sculpted concave saddle fader
    };

    VintageHardwareControl(juce::AudioProcessorValueTreeState& apvts,
                           const juce::String& paramIdIn,
                           const juce::String& labelIn,
                           Style styleIn,
                           juce::Colour capAccentIn,
                           juce::Colour labelColIn,
                           bool lightFaceIn = false,
                           bool ledTipIn = false)
        : paramId(paramIdIn), labelText(labelIn), style(styleIn),
          capAccent(capAccentIn), labelCol(labelColIn), lightFace(lightFaceIn), ledTip(ledTipIn)
    {
        if (style == VerticalFader)
            slider.setSliderStyle(juce::Slider::LinearVertical);
        else
            slider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);

        slider.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
        slider.setPopupDisplayEnabled(true, false, nullptr);
        slider.setVelocityBasedMode(false);
        slider.setDoubleClickReturnValue(true, 0.5);
        slider.setMouseCursor(juce::MouseCursor::PointingHandCursor);
        slider.setInterceptsMouseClicks(true, false);
        slider.onValueChange = [this]() { repaint(); };
        slider.setAlpha(0.0f);
        addAndMakeVisible(slider);

        attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, paramId, slider);
        if (auto* p = apvts.getParameter(paramId))
            slider.setDoubleClickReturnValue(true, p->convertFrom0to1(p->getDefaultValue()));
    }

    void setLabelText(const juce::String& t) { labelText = t; repaint(); }
    void paint(juce::Graphics& g) override;
    void resized() override { slider.setBounds(getLocalBounds()); }
    void mouseDown(const juce::MouseEvent& e) override
    {
        if (e.mods.isRightButtonDown())
        {
            if (auto* host = findParentComponentOfClass<KnobContextMenuHost>())
                host->showKnobContextMenu(paramId, paramIdToModDest(paramId), this);
        }
    }

private:
    juce::String paramId;
    juce::String labelText;
    Style style;
    juce::Colour capAccent;
    juce::Colour labelCol;
    bool lightFace = false;
    bool ledTip = false;

    juce::Slider slider;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
};

// Photorealistic 3D Physical Hardware Switch (Moog Glossy Rocker Paddle / Roland Backlit Chiclet Button / Metal Toggle!)
class VintageHardwareSwitch : public juce::Component
{
public:
    enum SwitchStyle { RockerMoog = 0, ChicletRoland, ToggleMetal };

    VintageHardwareSwitch(const juce::String& labelIn,
                          SwitchStyle styleIn,
                          juce::Colour bodyColIn,
                          juce::Colour ledColIn,
                          juce::Colour textColIn,
                          std::function<bool()> stateGetterIn,
                          std::function<void()> onClickIn)
        : labelText(labelIn), style(styleIn), bodyCol(bodyColIn), ledCol(ledColIn),
          textCol(textColIn), stateGetter(std::move(stateGetterIn)), onClick(std::move(onClickIn))
    {
        setMouseCursor(juce::MouseCursor::PointingHandCursor);
    }

    void setLabelText(const juce::String& t) { labelText = t; repaint(); }
    void paint(juce::Graphics& g) override;
    void mouseDown(const juce::MouseEvent&) override
    {
        if (onClick) onClick();
        if (auto* p = getParentComponent()) p->repaint();
        repaint();
    }

private:
    juce::String labelText;
    SwitchStyle style;
    juce::Colour bodyCol, ledCol, textCol;
    std::function<bool()> stateGetter;
    std::function<void()> onClick;
};

// Photorealistic Yamaha CS-80 / Solstice 80 Expressive Touch Ribbon Controller with Metal End-Clamps & Amber LED Bar!
class ExpressiveRibbonStrip : public juce::Component
{
public:
    explicit ExpressiveRibbonStrip(LarusSynthEngine& eng) : engine(eng)
    {
        setMouseCursor(juce::MouseCursor::LeftRightResizeCursor);
    }

    void paint(juce::Graphics& g) override;
    void mouseDown(const juce::MouseEvent& e) override { updateTouch(e.position.x, true); }
    void mouseDrag(const juce::MouseEvent& e) override { updateTouch(e.position.x, true); }
    void mouseUp(const juce::MouseEvent&) override
    {
        touching = false;
        touchNorm = 0.5f;
        engine.setUiPitchBend(0.0f);
        repaint();
    }

private:
    void updateTouch(float x, bool down)
    {
        touching = down;
        touchNorm = juce::jlimit(0.0f, 1.0f, x / std::max(1.0f, static_cast<float>(getWidth())));
        engine.setUiPitchBend(touchNorm * 2.0f - 1.0f);
        repaint();
    }

    LarusSynthEngine& engine;
    bool touching = false;
    float touchNorm = 0.5f;
};

// Larus Signature Photorealistic Interactive Sculpted Studio Lips Display for Model V (CHIMERA)!
// Zero-lock, zero-idle-repaint (<0.15ms/frame active, 0% CPU at rest) living lip-sync to CHIMERA physics!
class ChimeraAnatomyCRT : public juce::Component
{
public:
    ChimeraAnatomyCRT(juce::AudioProcessorValueTreeState& apvtsRef, LarusSynthEngine& engineRef)
        : apvts(apvtsRef), engine(engineRef)
    {
        setOpaque(true);
        setMouseCursor(juce::MouseCursor::PointingHandCursor);
        refreshFrame(true);
    }

    void refreshFrame(bool forceRepaint = false);

    void paint(juce::Graphics& g) override;
    void resized() override { bgCache = {}; }
    void mouseDown(const juce::MouseEvent& e) override { dragging = true; applyDrag(e.position); }
    void mouseDrag(const juce::MouseEvent& e) override { applyDrag(e.position); }
    void mouseUp(const juce::MouseEvent&) override { dragging = false; repaint(); }

private:
    void rebuildBgCache();
    void applyDrag(juce::Point<float> pt);

    juce::AudioProcessorValueTreeState& apvts;
    LarusSynthEngine& engine;
    ChimeraLipStateC lipState {};
    juce::Image bgCache;
    bool dragging = false;

    // Smoothly interpolated visual state (dirty-checked so idle repaint = 0% CPU!)
    float smOpen    = 0.32f; // 0 = pressed shut, 1 = wide open AH
    float smSpread  = 0.55f; // 0 = pursed OO kiss, 1 = wide smile EE
    float smProt    = 0.25f; // lip cushion protrusion
    float smTongueX = 0.45f;
    float smTongueY = 0.38f;
    float smEnergy  = 0.0f;
    float smVoicing = 0.0f;
    float wavePhase = 0.0f;
    int   lastMode  = -1;
    int   lastVoices = -1;
    int   lastF0Bucket = -1;
    juce::String lastLabel;
};

// Museum-Grade Photorealistic Desktop Hardware Deck for all 10 Legendary Classic Synth Emulations!
class ClassicSynthDeck : public juce::Component
{
public:
    ClassicSynthDeck(juce::AudioProcessorValueTreeState& apvtsRef, LarusSynthEngine& engineRef);

    void setSynthModel(int modelIdx);
    int getSynthModel() const noexcept { return currentModel; }
    void refreshLiveTelemetry();

    void paint(juce::Graphics& g) override;
    void resized() override;
    void mouseDown(const juce::MouseEvent& e) override;

private:
    struct ControlSlot
    {
        std::unique_ptr<VintageHardwareControl> ctrl;
        juce::Rectangle<float> relBounds;
    };

    struct SwitchSlot
    {
        std::unique_ptr<VintageHardwareSwitch> sw;
        juce::Rectangle<float> relBounds;
    };

    struct ComboSlot
    {
        std::unique_ptr<juce::ComboBox> box;
        std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> att;
        juce::Rectangle<float> relBounds;
    };

    void rebuildControlsForModel();
    void rebuildFaceplateCache();

    // High-craft hardware graphic helpers (authentic silkscreen, LED displays, wood grain, dome LEDs, patchbay, 303 strip!)
    static void drawDomeLed(juce::Graphics& g, float cx, float cy, float r, juce::Colour col, bool lit);
    static void drawSevenSegDisplay(juce::Graphics& g, juce::Rectangle<float> box, const juce::String& digits, juce::Colour ledCol);
    static void drawWoodTrimBar(juce::Graphics& g, juce::Rectangle<float> r, juce::Colour hi, juce::Colour lo);
    static void drawSilkscreenSection(juce::Graphics& g, juce::Rectangle<float> r, const juce::String& title,
                                      juce::Colour lineCol, juce::Colour bannerFill, juce::Colour titleInk, bool filledHeader);
    static void drawWaveformIcons(juce::Graphics& g, float x, float y, juce::Colour col);
    void drawPatchbayAndCables(juce::Graphics& g, juce::Rectangle<float> bay, bool isMs20Style);
    void drawAcid303StepStrip(juce::Graphics& g, juce::Rectangle<float> strip);

    void addCtrl(const juce::String& paramId, const juce::String& lbl,
                 VintageHardwareControl::Style st, juce::Colour accent,
                 float rx, float ry, float rw, float rh, bool ledTip = false);
    void addSwitch(const juce::String& lbl, VintageHardwareSwitch::SwitchStyle st,
                   juce::Colour bodyCol, juce::Colour ledCol,
                   float rx, float ry, float rw, float rh,
                   std::function<bool()> stateGetter, std::function<void()> onClick);
    void addCombo(const juce::String& paramId, const juce::StringArray& items,
                  float rx, float ry, float rw, float rh);
    void setParamRaw(const juce::String& paramId, float rawVal);
    float getParamRaw(const juce::String& paramId) const;

    struct ActionSlot
    {
        std::unique_ptr<VintageHardwareSwitch> btn;
        juce::Rectangle<float> relBounds;
        int modeGroup = -1; // -1=always visible, 0=Play/Sing/Speak, 3=Beatbox, 4=Creatures
    };

    void updateModelVContextualVisibility();

    juce::AudioProcessorValueTreeState& apvts;
    LarusSynthEngine& engine;
    int currentModel = Model_OracleV;
    int lastModelVMode = -1;

    std::vector<ControlSlot> controls;
    std::vector<SwitchSlot> switches;
    std::vector<ComboSlot> combos;
    std::vector<ActionSlot> modelVActions;
    std::unique_ptr<ExpressiveRibbonStrip> ribbonStrip;
    std::unique_ptr<ChimeraAnatomyCRT> anatomyCrt;
    std::unique_ptr<juce::TextEditor> lyricsEdit;
    std::unique_ptr<juce::ComboBox> beatPresetBox;
    juce::Rectangle<float> acidStripBounds;
    juce::Image faceCache;
};

} // namespace larus
