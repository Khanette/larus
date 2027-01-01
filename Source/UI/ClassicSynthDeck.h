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
        KnobAcid303,           // Roland TB-303 (recessed well + ribbed silver skirt + brushed aluminum top cap)
        KnobAcid303Bar,        // Roland TB-303 iconic sculpted diagonal silver bar selector (TRACK / MODE)
        KnobProphetBlack,      // Sequential Prophet-5 (matte black fluted skirt + dark gunmetal insert + crisp white pointer)
        KnobProphetWhite,      // Sequential Prophet-5 MASTER TUNE & VOLUME (black fluted skirt + iconic pearlescent white cap!)
        KnobSH101,             // Roland SH-101 matte charcoal knob with vivid orange pointer bar
        KnobPolysixCream,      // 1981 Korg Polysix black fluted skirt + warm vintage cream-ivory cap + dark pointer!
        KnobSynclavierSilver,  // 1980 Synclavier II oversized spun brushed-aluminum Data Entry dial!
        KnobUdoOrange,         // Modern UDO Super Gemini vibrant vermilion-orange fluted Lower Layer knob!
        KnobOm1White,          // Onde Magnetique OM-1 tall all-white 10-flute Davies pointer knob with black top line!
        KnobSwiftyBig,         // Novation Bass Station II Swifty Edition oversized matte-black + amber-gold Filter Frequency knob!
        KnobVcs3Vernier,       // 1969 EMS VCS 3 iconic Bourns-style multiturn chrome vernier dial + inner black silver-cap knob!
        KnobModernLed,         // Flagship modern CNC anodized rotary encoder with glowing 270-deg LED value ring (Bratty!)
        VerticalFader,         // Roland / Yamaha / ARP sculpted concave saddle fader
        HorizontalFader,       // ARP 2600 horizontal ivory-white cap slider!
        FaderSH101             // Roland SH-101 / ARP Odyssey matte-black fader with vivid colored inlaid center stripe!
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
        if (style == VerticalFader || style == FaderSH101)
            slider.setSliderStyle(juce::Slider::LinearVertical);
        else if (style == HorizontalFader)
            slider.setSliderStyle(juce::Slider::LinearHorizontal);
        else
            slider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);

        slider.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
        slider.setPopupDisplayEnabled(true, false, nullptr);
        slider.setVelocityBasedMode(false);
        slider.setDoubleClickReturnValue(true, 0.5);
        slider.setMouseCursor(juce::MouseCursor::PointingHandCursor);
        slider.setInterceptsMouseClicks(true, false);
        slider.addMouseListener(this, false);
        slider.onValueChange = [this]() { repaint(); };
        slider.setAlpha(0.0f);
        addAndMakeVisible(slider);
        setPaintingIsUnclipped(true);

        attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, paramId, slider);
        if (auto* p = apvts.getParameter(paramId))
            slider.setDoubleClickReturnValue(true, p->convertFrom0to1(p->getDefaultValue()));
    }

    ~VintageHardwareControl() override
    {
        slider.removeMouseListener(this);
    }

    void setLabelText(const juce::String& t) { labelText = t; repaint(); }
    void setLabelColour(juce::Colour c) { labelCol = c; repaint(); }
    void paint(juce::Graphics& g) override;
    void resized() override { slider.setBounds(getLocalBounds()); }
    void mouseDown(const juce::MouseEvent& e) override
    {
        if (e.mods.isPopupMenu() || e.mods.isRightButtonDown())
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
    enum SwitchStyle { RockerMoog = 0, ChicletRoland, ToggleMetal, ProphetButton, JupiterChiclet, Cs80ToneButton,
                       ButtonTB303, ButtonSH101, SlideSH101, ButtonDx7Membrane, ButtonOrkRed, ButtonRoundLed, ButtonCursorM1, ButtonPillVL1, ButtonPpgWhite,
                       ButtonModernPad };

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
        setPaintingIsUnclipped(true);
    }

    void setLabelText(const juce::String& t) { labelText = t; repaint(); }
    void setLabelColour(juce::Colour c) { textCol = c; repaint(); }
    void setLedColour(juce::Colour c) { ledCol = c; repaint(); }
    void paint(juce::Graphics& g) override;
    void mouseEnter(const juce::MouseEvent&) override { hovered = true; repaint(); }
    void mouseExit(const juce::MouseEvent&) override  { hovered = false; pressed = false; repaint(); }
    void mouseDown(const juce::MouseEvent&) override
    {
        pressed = true;
        if (onClick) onClick();
        if (auto* p = getParentComponent()) p->repaint();
        repaint();
    }
    void mouseUp(const juce::MouseEvent&) override { pressed = false; repaint(); }

private:
    juce::String labelText;
    SwitchStyle style;
    juce::Colour bodyCol, ledCol, textCol;
    std::function<bool()> stateGetter;
    std::function<void()> onClick;
    bool hovered = false;
    bool pressed = false;
};

// Photorealistic Yamaha CS-80 / Solstice 80 Expressive Touch Ribbon Controller with Metal End-Clamps & Amber LED Bar!
class ExpressiveRibbonStrip : public juce::Component
{
public:
    explicit ExpressiveRibbonStrip(LarusSynthEngine& eng) : engine(eng)
    {
        setMouseCursor(juce::MouseCursor::LeftRightResizeCursor);
    }
    ~ExpressiveRibbonStrip() override { releaseTouch(); }

    void setAccentColour(juce::Colour c, bool alsoModWheel = false)
    {
        accentCol = c;
        driveModWheel = alsoModWheel;
        repaint();
    }

    void paint(juce::Graphics& g) override;
    void mouseDown(const juce::MouseEvent& e) override { updateTouch(e.position.x, true); }
    void mouseDrag(const juce::MouseEvent& e) override { updateTouch(e.position.x, true); }
    void mouseUp(const juce::MouseEvent&) override { releaseTouch(); }
    void visibilityChanged() override { if (!isVisible()) releaseTouch(); }
    void focusLost(FocusChangeType) override { releaseTouch(); }

private:
    void releaseTouch()
    {
        if (!touching) return;
        touching = false;
        touchNorm = 0.5f;
        engine.setUiPitchBend(0.0f);
        if (driveModWheel) engine.setUiModWheel(0.0f);
        repaint();
    }
    void updateTouch(float x, bool down)
    {
        touching = down;
        touchNorm = juce::jlimit(0.0f, 1.0f, x / std::max(1.0f, static_cast<float>(getWidth())));
        const float bend = touchNorm * 2.0f - 1.0f;
        engine.setUiPitchBend(bend);
        if (driveModWheel) engine.setUiModWheel(std::abs(bend) * 0.52f);
        repaint();
    }

    LarusSynthEngine& engine;
    juce::Colour accentCol { 0xFFF2A42E };
    bool driveModWheel = false;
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

// Photorealistic 1983 Fairlight CMI Series IIx 3D Green-Phosphor (P31) Curved CRT Monitor + Interactive Light-Pen UI!
// Zero-idle-repaint (<0.2ms active, 0% CPU at rest) with Page D 3D Isometric Waterfall, Page 6 Waveform & Page 4 32H Light-Pen Editor!
class FairlightCrtMonitor : public juce::Component
{
public:
    FairlightCrtMonitor(juce::AudioProcessorValueTreeState& apvtsRef, LarusSynthEngine& engineRef)
        : apvts(apvtsRef), engine(engineRef)
    {
        setOpaque(true);
        setMouseCursor(juce::MouseCursor::CrosshairCursor);
        refreshFrame(true);
    }

    void refreshFrame(bool forceRepaint = false);
    void paint(juce::Graphics& g) override;
    void resized() override { crtShellCache = {}; }
    void mouseDown(const juce::MouseEvent& e) override;
    void mouseDrag(const juce::MouseEvent& e) override;
    void mouseUp(const juce::MouseEvent&) override { penActive = false; repaint(); }

private:
    void rebuildCrtShellCache();
    void handleLightPenAt(juce::Point<float> pt, bool isClick);
    float getParamRaw(const juce::String& id) const;
    void setParamRaw(const juce::String& id, float rawVal);

    juce::AudioProcessorValueTreeState& apvts;
    LarusSynthEngine& engine;
    juce::Image crtShellCache;

    int activePage = 0; // 0 = Page D (3D Isometric Waterfall), 1 = Page 6 (Waveform), 2 = Page 4 (32H Light-Pen Editor)
    bool penActive = false;
    juce::Point<float> penPos { 0.5f, 0.5f };

    // Dirty-check state for 0% idle CPU
    int   lastVoice  = -1;
    int   lastVoicesOn = -1;
    float lastMorph  = -1.0f;
    float lastClk    = -1.0f;
    float lastGrit   = -1.0f;
    float lastCut    = -1.0f;
    float lastAir    = -1.0f;
    bool  lastChorus = false;
    bool  lastHall   = false;
    bool  lastClkTrk = false;
    int   lastLoopMode = -1;
};

// 1980s Digital Phosphor Vector CRT Monitor rendering SLAP's Real-Time Physical Bass Model!
// Authentic Fairlight/Yamaha/Tektronix P31/Amber Vector CAD horizontal Jazz Bass schematic:
// full headstock + tuners, 18-fret logarithmic neck with live fret press marker, curved offset body,
// pickguard, control plate, dual single-coil pickups with live magnetic flux, 4 gauge-graduated strings
// driven by 32 real-time DSP nodes, interactive strike-position cursor & live mini oscilloscope!
class SlapCrt3DMonitor : public juce::Component
{
public:
    SlapCrt3DMonitor(juce::AudioProcessorValueTreeState& apvtsRef, LarusSynthEngine& engineRef)
        : apvts(apvtsRef), engine(engineRef)
    {
        setOpaque(true);
        setMouseCursor(juce::MouseCursor::PointingHandCursor);
        refreshFrame(true);
    }

    void refreshFrame(bool forceRepaint = false);
    void paint(juce::Graphics& g) override;
    void resized() override { crtShellCache = {}; }
    void mouseDown(const juce::MouseEvent& e) override;
    void mouseDrag(const juce::MouseEvent& e) override;
    void mouseDoubleClick(const juce::MouseEvent&) override;

private:
    void rebuildCrtShellCache();
    float getParamRaw(const juce::String& id) const;
    void setParamRaw(const juce::String& id, float rawVal);
    void applyStrikeFromMouseX(float mouseX);

    juce::AudioProcessorValueTreeState& apvts;
    LarusSynthEngine& engine;
    juce::Image crtShellCache;
    juce::Rectangle<float> phosphorToggleRect;
    juce::Rectangle<float> activeScreenRect;
    bool draggingStrike = false;

    // Smooth visual interpolation + ghost persistence + dirty check (0% idle CPU when silent!)
    std::array<float, 32> smMesh {};
    std::array<float, 32> ghostMesh {};
    float smFretFlash  = 0.0f;
    float smBodyEnergy = 0.0f;
    float idleBreath   = 0.0f;
    int   lastStateKey = -1;
};

// Modern Flush-Glass LED/OLED 3D Instrument Showcase for Bratty (12 Photorealistic 3D Brass & Woodwind Instruments!)
class BrattyOled3DMonitor : public juce::Component
{
public:
    BrattyOled3DMonitor(juce::AudioProcessorValueTreeState& apvtsRef, LarusSynthEngine& engRef)
        : apvts(apvtsRef), engine(engRef)
    {
        setMouseCursor(juce::MouseCursor::PointingHandCursor);
        refreshFrame(true);
    }

    void refreshFrame(bool forceRepaint = false);
    void paint(juce::Graphics& g) override;
    void mouseDown(const juce::MouseEvent& e) override;
    void mouseMove(const juce::MouseEvent& e) override;
    void mouseExit(const juce::MouseEvent&) override;

private:
    float getParamRaw(const juce::String& id) const;
    void setParamRaw(const juce::String& id, float rawVal);
    static juce::Image getInstrumentRender(int instId);
    static juce::Image getTromboneBodyRender();
    static juce::Image getTromboneSlideRender();
    static juce::Image getTrumpetBodyRender();
    static juce::Image getTrumpetPistonRender(int idx);
    static juce::Image getFlugelBodyRender();
    static juce::Image getFlugelPistonRender(int idx);

    juce::AudioProcessorValueTreeState& apvts;
    LarusSynthEngine& engine;
    std::array<float, 12> smBars {};
    std::array<float, 12> peakBars {};
    std::array<float, 6>  smValves {};
    std::array<float, 32> smWave {};
    float smBreath     = 0.0f;
    float smGlow       = 0.0f;
    float smChiff      = 0.0f;
    float smVib        = 0.0f;
    float smSlidePos   = 0.0f;
    float animPhase    = 0.0f;
    int   lastInstId   = -1;
    int   lastMuteMode = -1;
    int   lastMidiNote = -1;
    int   hoverZone    = 0; // 0=none, 1=left arrow, 2=right arrow, 3=mute pill
    juce::Rectangle<float> leftArrowRect;
    juce::Rectangle<float> rightArrowRect;
    juce::Rectangle<float> mutePillRect;
};

// Photorealistic 1987 Roland D-50 3D Recessed Circular XY Vector / Partial Balance Joystick!
// Drag X = Partial 1 (PCM Attack) <-> Partial 2 (Warm Synth Pad); Drag Y = Digital 24dB TVF Cutoff/Brilliance!
class Linear50Joystick : public juce::Component
{
public:
    explicit Linear50Joystick(juce::AudioProcessorValueTreeState& apvtsRef) : apvts(apvtsRef)
    {
        setMouseCursor(juce::MouseCursor::PointingHandCursor);
    }
    ~Linear50Joystick() override { finishDrag(); }

    void paint(juce::Graphics& g) override;
    void mouseDown(const juce::MouseEvent& e) override;
    void mouseDrag(const juce::MouseEvent& e) override { applyPos(e.position); }
    void mouseUp(const juce::MouseEvent&) override;
    void mouseDoubleClick(const juce::MouseEvent&) override;
    void visibilityChanged() override { if (!isVisible()) finishDrag(); }

private:
    void finishDrag();
    void applyPos(juce::Point<float> pt);
    juce::AudioProcessorValueTreeState& apvts;
    bool dragging = false;
};

// Photorealistic 1988 Korg M1 Recessed Oval 4-Way Vector Joystick (Left/Right = Spring Pitch Bend, Up = Mod/Vib, Down = VDF Sweep!)
class MeridianM1Joystick : public juce::Component
{
public:
    MeridianM1Joystick(LarusSynthEngine& engRef, juce::AudioProcessorValueTreeState& apvtsRef)
        : engine(engRef), apvts(apvtsRef)
    {
        setMouseCursor(juce::MouseCursor::PointingHandCursor);
    }
    ~MeridianM1Joystick() override { finishDrag(); }

    void paint(juce::Graphics& g) override;
    void mouseDown(const juce::MouseEvent& e) override;
    void mouseDrag(const juce::MouseEvent& e) override { applyPos(e.position); }
    void mouseUp(const juce::MouseEvent&) override;
    void mouseDoubleClick(const juce::MouseEvent&) override;
    void visibilityChanged() override { if (!isVisible()) finishDrag(); }

private:
    void finishDrag();
    void applyPos(juce::Point<float> pt);
    LarusSynthEngine& engine;
    juce::AudioProcessorValueTreeState& apvts;
    bool dragging = false;
    float joyX = 0.0f; // -1..+1 pitch bend (spring-returns to 0!)
    float joyY = 0.0f; // +1 = mod wheel, -1 = VDF sweep
    float savedCutoffNorm = 0.5f;
};

// Photorealistic 1994 Yamaha VL1 Recessed Oval Triple-Wheel Bay (PITCH + MODULATION 1 + MODULATION 2 Breath!)
class VirtuosoVL1Wheels : public juce::Component
{
public:
    VirtuosoVL1Wheels(LarusSynthEngine& engRef, juce::AudioProcessorValueTreeState& apvtsRef)
        : engine(engRef), apvts(apvtsRef)
    {
        setMouseCursor(juce::MouseCursor::UpDownResizeCursor);
    }
    ~VirtuosoVL1Wheels() override { finishDrag(); }

    void paint(juce::Graphics& g) override;
    void mouseDown(const juce::MouseEvent& e) override;
    void mouseDrag(const juce::MouseEvent& e) override;
    void mouseUp(const juce::MouseEvent&) override;
    void mouseDoubleClick(const juce::MouseEvent& e) override;
    void visibilityChanged() override { if (!isVisible()) finishDrag(); }

private:
    void finishDrag();
    void applyWheelDrag(float curY);
    LarusSynthEngine& engine;
    juce::AudioProcessorValueTreeState& apvts;
    int activeWheel = -1; // 0=PITCH, 1=MOD1, 2=MOD2(Breath)
    float dragStartY = 0.0f;
    float dragStartVal = 0.0f;
};

// Photorealistic 2024 Arturia PolyBrute 12 Interactive 3D Walnut "Morphee" XYZ Expression Touchpad!
// Drag X -> MORPH (A<->B), Drag Y -> Filter Expression, Hold/Press Z -> FullTouch Pressure & Brute Factor Swell!
class PolyBruteMorpheePad : public juce::Component
{
public:
    explicit PolyBruteMorpheePad(juce::AudioProcessorValueTreeState& apvtsRef) : apvts(apvtsRef)
    {
        setMouseCursor(juce::MouseCursor::CrosshairCursor);
    }
    ~PolyBruteMorpheePad() override { releaseTouch(); }

    void paint(juce::Graphics& g) override;
    void mouseDown(const juce::MouseEvent& e) override
    {
        if (!pressed)
        {
            if (auto* p = apvts.getParameter(ParamID::oscABlend)) p->beginChangeGesture();
            if (auto* p = apvts.getParameter(ParamID::macro(2)))  p->beginChangeGesture();
            if (auto* p = apvts.getParameter(ParamID::macro(3)))  p->beginChangeGesture();
        }
        applyTouch(e.position, true);
    }
    void mouseDrag(const juce::MouseEvent& e) override { applyTouch(e.position, true); }
    void mouseUp(const juce::MouseEvent&) override { releaseTouch(); }
    void visibilityChanged() override { if (!isVisible()) releaseTouch(); }
    void focusLost(FocusChangeType) override { releaseTouch(); }

private:
    void releaseTouch()
    {
        if (!pressed) return;
        pressed = false;
        if (auto* p = apvts.getParameter(ParamID::macro(3)))
        {
            p->setValueNotifyingHost(0.0f);
            p->endChangeGesture();
        }
        if (auto* p = apvts.getParameter(ParamID::macro(2)))  p->endChangeGesture();
        if (auto* p = apvts.getParameter(ParamID::oscABlend)) p->endChangeGesture();
        repaint();
    }
    void applyTouch(juce::Point<float> pt, bool down)
    {
        pressed = down;
        const float w = std::max(1.0f, static_cast<float>(getWidth()));
        const float h = std::max(1.0f, static_cast<float>(getHeight()));
        const float nx = juce::jlimit(0.0f, 1.0f, pt.x / w);
        const float ny = juce::jlimit(0.0f, 1.0f, 1.0f - (pt.y / h));
        if (auto* p = apvts.getParameter(ParamID::oscABlend)) p->setValueNotifyingHost(nx);
        if (auto* p = apvts.getParameter(ParamID::macro(2)))  p->setValueNotifyingHost(ny);
        if (auto* p = apvts.getParameter(ParamID::macro(3)))  p->setValueNotifyingHost(down ? 0.85f : 0.0f);
        repaint();
    }

    juce::AudioProcessorValueTreeState& apvts;
    juce::Image woodCache;
    bool pressed = false;
};

// Photorealistic Onde Magnetique OM-1 Matte-Black Portable Cassette Deck + Spinning White Sound Tape Shell!
class Om1CassetteDeckDisplay : public juce::Component
{
public:
    Om1CassetteDeckDisplay(juce::AudioProcessorValueTreeState& apvtsRef, LarusSynthEngine& engineRef)
        : apvts(apvtsRef), engine(engineRef)
    {
        setMouseCursor(juce::MouseCursor::PointingHandCursor);
    }

    void advanceReel(float dtSec);
    void paint(juce::Graphics& g) override;
    void mouseDown(const juce::MouseEvent& e) override;

private:
    float getRaw(const juce::String& id) const;
    void  setRaw(const juce::String& id, float v);

    juce::AudioProcessorValueTreeState& apvts;
    LarusSynthEngine& engine;
    float reelAngle = 0.0f;
    float lastSpeed = 0.0f;
    int   lastStateKey = -1;
};

// Photorealistic Onde Magnetique OM-1 Circular Hatched Interlink FSR Force-Sensitive Volume Control Pad (#3)!
class Om1FsvcPressurePad : public juce::Component
{
public:
    explicit Om1FsvcPressurePad(juce::AudioProcessorValueTreeState& apvtsRef) : apvts(apvtsRef)
    {
        setMouseCursor(juce::MouseCursor::UpDownResizeCursor);
    }

    void paint(juce::Graphics& g) override;
    void mouseDown(const juce::MouseEvent& e) override { dragging = true; dragStartY = e.position.y; dragStartVal = getVal(); applyClickOrDrag(e.position, true); }
    void mouseDrag(const juce::MouseEvent& e) override { applyClickOrDrag(e.position, false); }
    void mouseUp(const juce::MouseEvent&) override { dragging = false; repaint(); }
    void mouseDoubleClick(const juce::MouseEvent&) override { setVal(0.85f); repaint(); }

private:
    float getVal() const;
    void  setVal(float v);
    void  applyClickOrDrag(juce::Point<float> pt, bool isClick);

    juce::AudioProcessorValueTreeState& apvts;
    bool  dragging = false;
    float dragStartY = 0.0f;
    float dragStartVal = 0.85f;
};

// Photorealistic Onde Magnetique OM-1 Staggered 2x4 Circular White Momentary Performance Buttons (#2)!
class Om1PerformanceKeyPad : public juce::Component
{
public:
    explicit Om1PerformanceKeyPad(juce::MidiKeyboardState* kbStateIn) : kbState(kbStateIn)
    {
        setMouseCursor(juce::MouseCursor::PointingHandCursor);
    }
    ~Om1PerformanceKeyPad() override { releaseActiveNote(); }

    void paint(juce::Graphics& g) override;
    void mouseDown(const juce::MouseEvent& e) override { handlePointer(e.position); }
    void mouseDrag(const juce::MouseEvent& e) override { handlePointer(e.position); }
    void mouseUp(const juce::MouseEvent&) override { releaseActiveNote(); }
    void visibilityChanged() override { if (!isVisible()) releaseActiveNote(); }
    void focusLost(FocusChangeType) override { releaseActiveNote(); }

private:
    int  hitTestButton(juce::Point<float> pt) const;
    void handlePointer(juce::Point<float> pt);
    void releaseActiveNote();

    juce::MidiKeyboardState* kbState = nullptr;
    int activeIdx = -1;
};

// Photorealistic Onde Magnetique OM-1 Optional 8" Ondes Martenot Pitch Ribbon Strip (#5, +-12 st)!
class Om1PitchRibbon : public juce::Component
{
public:
    explicit Om1PitchRibbon(juce::AudioProcessorValueTreeState& apvtsRef) : apvts(apvtsRef)
    {
        setMouseCursor(juce::MouseCursor::LeftRightResizeCursor);
    }
    ~Om1PitchRibbon() override { releaseTouch(true); }

    void paint(juce::Graphics& g) override;
    void mouseDown(const juce::MouseEvent& e) override
    {
        if (!touching)
        {
            touching = true;
            if (auto* p = apvts.getParameter(ParamID::macro(2))) p->beginChangeGesture();
        }
        applyX(e.position.x);
    }
    void mouseDrag(const juce::MouseEvent& e) override { applyX(e.position.x); }
    void mouseUp(const juce::MouseEvent& e) override { releaseTouch(!e.mods.isShiftDown()); }
    void visibilityChanged() override { if (!isVisible()) releaseTouch(true); }
    void focusLost(FocusChangeType) override { releaseTouch(true); }
    void mouseDoubleClick(const juce::MouseEvent&) override
    {
        if (auto* p = apvts.getParameter(ParamID::macro(2)))
        {
            p->beginChangeGesture();
            p->setValueNotifyingHost(0.5f);
            p->endChangeGesture();
        }
        repaint();
    }

private:
    void releaseTouch(bool resetCenter)
    {
        if (!touching) return;
        touching = false;
        if (resetCenter) setVal(0.5f);
        if (auto* p = apvts.getParameter(ParamID::macro(2))) p->endChangeGesture();
        repaint();
    }
    float getVal() const;
    void  setVal(float v);
    void  applyX(float x);

    juce::AudioProcessorValueTreeState& apvts;
    bool touching = false;
};

// Photorealistic 1969 EMS VCS 3 ("The Putney") Interactive 16x16 Matrix Patchboard + Spare Pin Strip & Blue Thumb-Nuts!
// Every active color-coded pin reflects a LIVE APVTS audio/modulation connection; click pins to patch/unpatch in real time!
class Vcs3PinMatrix : public juce::Component
{
public:
    explicit Vcs3PinMatrix(juce::AudioProcessorValueTreeState& apvtsRef) : apvts(apvtsRef)
    {
        setMouseCursor(juce::MouseCursor::PointingHandCursor);
    }

    void paint(juce::Graphics& g) override;
    void mouseDown(const juce::MouseEvent& e) override;

private:
    float getRaw(const juce::String& id) const;
    void  setRaw(const juce::String& id, float v);
    juce::Rectangle<float> getGridBounds() const;

    juce::AudioProcessorValueTreeState& apvts;
    juce::String lastPinInfo { "CLICK MATRIX HOLES TO PATCH PINS" };
};

// Photorealistic 1969 EMS VCS 3 Interactive 2-Axis Metal-Shaft Gimbal Joystick (X = macro1, Y = macro2)!
class Vcs3Joystick : public juce::Component
{
public:
    explicit Vcs3Joystick(juce::AudioProcessorValueTreeState& apvtsRef) : apvts(apvtsRef)
    {
        setMouseCursor(juce::MouseCursor::CrosshairCursor);
    }

    void paint(juce::Graphics& g) override;
    void mouseDown(const juce::MouseEvent& e) override { dragging = true; applyPos(e.position); }
    void mouseDrag(const juce::MouseEvent& e) override { applyPos(e.position); }
    void mouseUp(const juce::MouseEvent&) override { dragging = false; repaint(); }
    void mouseDoubleClick(const juce::MouseEvent&) override;

private:
    void applyPos(juce::Point<float> pt);
    juce::AudioProcessorValueTreeState& apvts;
    bool dragging = false;
};

// Photorealistic 1969 EMS VCS 3 Momentary Red Dome "ATTACK" Manual Trapezoid Trigger Button!
class Vcs3AttackButton : public juce::Component
{
public:
    explicit Vcs3AttackButton(juce::MidiKeyboardState* kbStateIn) : kbState(kbStateIn)
    {
        setMouseCursor(juce::MouseCursor::PointingHandCursor);
    }
    ~Vcs3AttackButton() override { releaseNote(); }

    void paint(juce::Graphics& g) override;
    void mouseDown(const juce::MouseEvent&) override;
    void mouseUp(const juce::MouseEvent&) override { releaseNote(); }
    void visibilityChanged() override { if (!isVisible()) releaseNote(); }
    void focusLost(FocusChangeType) override { releaseNote(); }

private:
    void releaseNote();
    juce::MidiKeyboardState* kbState = nullptr;
    bool held = false;
};

// Photorealistic KOMA Elektronik x Passepartout Duo CHROMAPLANE Brushed-Aluminum Electromagnetic Playing Surface!
// Features 10 staggered 4-3-3 pinholes, bottom-right 10 slotted brass 30-turn tuning screws, 4 corner hex screws,
// live magnetic flux ripples, and TWO draggable 3D black cylindrical pickup coils (Pickup A & Pickup B) w/ cables!
class ChromaPlaneSurface : public juce::Component
{
public:
    ChromaPlaneSurface(juce::AudioProcessorValueTreeState& apvtsRef, LarusSynthEngine& engineRef)
        : apvts(apvtsRef), engine(engineRef)
    {
        setMouseCursor(juce::MouseCursor::CrosshairCursor);
    }
    ~ChromaPlaneSurface() override { releasePickups(); }
    void visibilityChanged() override { if (!isVisible()) releasePickups(); }
    void releasePickups()
    {
        if (activePickup >= 0 && !latched)
        {
            if (activePickup == 0) engine.setChromaPickupA(pickAX, pickAY, 0.0f);
            if (activePickup == 1) engine.setChromaPickupB(pickBX, pickBY, 0.0f);
        }
        activePickup = -1;
    }

    void setLatched(bool latchedIn);
    bool isLatched() const noexcept { return latched; }
    void syncFromParams();

    void paint(juce::Graphics& g) override;
    void mouseDown(const juce::MouseEvent& e) override;
    void mouseDrag(const juce::MouseEvent& e) override;
    void mouseUp(const juce::MouseEvent& e) override;
    void mouseDoubleClick(const juce::MouseEvent& e) override;
    void mouseWheelMove(const juce::MouseEvent& e, const juce::MouseWheelDetails& wheel) override;

private:
    float getRaw(const juce::String& id) const;
    void  setRaw(const juce::String& id, float v);
    juce::Rectangle<float> getPlateBounds() const;
    void updateActivePickup(juce::Point<float> pt);

    juce::AudioProcessorValueTreeState& apvts;
    LarusSynthEngine& engine;
    juce::Image plateCache;
    int   activePickup = -1; // -1=none, 0=Pickup A, 1=Pickup B
    bool  latched = false;
    float hoverZ  = 0.86f;
    float pickAX = 0.28f, pickAY = 0.56f;
    float pickBX = 0.66f, pickBY = 0.38f;
};

// Museum-Grade Photorealistic Desktop Hardware Deck for all Classic, Modern, Vocal, Physical & Experimental Synths!
class ClassicSynthDeck : public juce::Component
{
public:
    ClassicSynthDeck(juce::AudioProcessorValueTreeState& apvtsRef, LarusSynthEngine& engineRef,
                     juce::MidiKeyboardState* kbStateIn = nullptr);
    ~ClassicSynthDeck() override { releaseActiveInteractions(); }

    void setSynthModel(int modelIdx);
    int getSynthModel() const noexcept { return currentModel; }
    void refreshLiveTelemetry();
    void releaseActiveInteractions();
    // Supplies the processor's currently loaded patch name so hardware LCDs show the real preset (not a stale panel slot)!
    void setPatchNameProvider(std::function<juce::String()> fn)
    {
        patchNameProvider = std::move(fn);
        lastKnownPatchName = patchNameProvider ? patchNameProvider() : juce::String();
        panelSlotPatchActive = false;
    }

    void paint(juce::Graphics& g) override;
    void resized() override;
    void mouseDown(const juce::MouseEvent& e) override;
    void mouseDrag(const juce::MouseEvent& e) override;
    void mouseUp(const juce::MouseEvent& e) override;
    void visibilityChanged() override { if (!isVisible()) releaseActiveInteractions(); }
    void focusLost(FocusChangeType) override { releaseActiveInteractions(); }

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
    void drawVektor7Lcd(juce::Graphics& g, juce::Rectangle<float> lcd);
    void drawClavier2Monitor(juce::Graphics& g, juce::Rectangle<float> mon);
    void drawLinear50Lcd(juce::Graphics& g, juce::Rectangle<float> lcd);
    void drawLinear50Schematics(juce::Graphics& g, juce::Rectangle<float> panel);
    void drawMeridianM1Lcd(juce::Graphics& g, juce::Rectangle<float> lcd);
    void drawVirtuosoVL1Lcd(juce::Graphics& g, juce::Rectangle<float> lcd);
    void drawColossus914Bank(juce::Graphics& g, juce::Rectangle<float> bank);
    void drawColossus960Sequencer(juce::Graphics& g, juce::Rectangle<float> seq);
    void drawCobalt22Lcd(juce::Graphics& g, juce::Rectangle<float> lcd);
    void drawPhaseZ1Lcd(juce::Graphics& g, juce::Rectangle<float> lcd);
    void drawClavD6Monitor(juce::Graphics& g, juce::Rectangle<float> r);
    void drawTitanX8Oled(juce::Graphics& g, juce::Rectangle<float> r);
    void drawGrandMPatchStrip(juce::Graphics& g, juce::Rectangle<float> r);
    void drawBrute12MatrixOled(juce::Graphics& g, juce::Rectangle<float> oledR, juce::Rectangle<float> gridR);
    void drawHelios8Lcd(juce::Graphics& g, juce::Rectangle<float> lcd);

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
    juce::MidiKeyboardState* keyboardState = nullptr;
    std::function<juce::String()> patchNameProvider;
    juce::String lastKnownPatchName;
    bool panelSlotPatchActive = false; // true only after a front-panel patch slot button was pressed since the last preset load
    juce::String lcdPatchName(const juce::String& slotName) const
    {
        if (panelSlotPatchActive || lastKnownPatchName.isEmpty()) return slotName;
        return lastKnownPatchName;
    }
    int currentModel = Model_OracleV;
    int oracle5ProgramNum = 111;
    int helios8PatchIdx = 0;
    int cs80ToneIdx = 8; // Default: Iconic Blade Runner Brass Swell (Row 2 Col 1!)
    int juno60PatchNum = 11; // Live 2-digit red 7-segment Juno-60 MEMORY readout!
    int obXaProgIdx = 0;     // Active OB-Xa Programmer slot (0..7)!
    int hexa6ProgIdx = 0;    // Active Korg Polysix Programmer slot (0..7)!
    int activePpcPad = -1;   // Active Nomad II ARP Odyssey PPC pad (-1=none, 0=Down, 1=Vib, 2=Up)
    int lastModelVMode = -1;
    int   lastDx7Alg  = -1;
    float lastDx7Fm   = -1.0f;
    float lastDx7Fb   = -1.0f;
    float lastDx7ModR = -1.0f;
    float lastDx7TinR = -1.0f;

    std::vector<ControlSlot> controls;
    std::vector<SwitchSlot> switches;
    std::vector<ComboSlot> combos;
    std::vector<ActionSlot> modelVActions;
    std::unique_ptr<ExpressiveRibbonStrip> ribbonStrip;
    std::unique_ptr<ChimeraAnatomyCRT> anatomyCrt;
    std::unique_ptr<FairlightCrtMonitor> fairlightCrt;
    std::unique_ptr<SlapCrt3DMonitor> slapCrt;
    std::unique_ptr<BrattyOled3DMonitor> brattyOled;
    std::unique_ptr<Linear50Joystick> linear50Joy;
    std::unique_ptr<MeridianM1Joystick> meridianM1Joy;
    std::unique_ptr<VirtuosoVL1Wheels> virtuosoVL1Wheels;
    std::unique_ptr<PolyBruteMorpheePad> morpheePad;
    std::unique_ptr<Om1CassetteDeckDisplay> om1Cassette;
    std::unique_ptr<Om1FsvcPressurePad> om1FsvcPad;
    std::unique_ptr<Om1PerformanceKeyPad> om1KeyPad;
    std::unique_ptr<Om1PitchRibbon> om1PitchRibbon;
    std::unique_ptr<Vcs3PinMatrix> vcs3Matrix;
    std::unique_ptr<Vcs3Joystick> vcs3Joystick;
    std::unique_ptr<Vcs3AttackButton> vcs3AttackBtn;
    std::unique_ptr<ChromaPlaneSurface> chromaSurface;
    std::unique_ptr<juce::TextEditor> lyricsEdit;
    std::unique_ptr<juce::ComboBox> beatPresetBox;
    juce::Rectangle<float> acidStripBounds;
    juce::Rectangle<float> dx7LcdBounds;
    juce::Rectangle<float> clavierMonBounds;
    juce::Rectangle<float> linear50LcdBounds;
    juce::Rectangle<float> linear50StructBounds;
    juce::Rectangle<float> meridianM1LcdBounds;
    juce::Rectangle<float> virtuosoVL1LcdBounds;
    juce::Rectangle<float> colossus914Bounds;
    juce::Rectangle<float> colossus960Bounds;
    juce::Rectangle<float> cobalt22LcdBounds;
    juce::Rectangle<float> phaseZ1LcdBounds;
    juce::Rectangle<float> clavMonitorBounds;
    juce::Rectangle<float> titanX8OledBounds;
    juce::Rectangle<float> grandMStatusBounds;
    juce::Rectangle<float> brute12OledBounds;
    juce::Rectangle<float> brute12MatrixBounds;
    int   titanX8ProgIdx = 0;
    int   titanX8Page2Mode = 0;
    int   lastTitanX8StateKey = -1;
    int   lastGrandMStateKey = -1;
    float lastGrandMSpringEnv = -1.0f;
    int   lastBrute12StateKey = -1;
    float lastOm1LedLevel = -1.0f;
    int   lastOm1StateKey = -1;
    juce::Rectangle<float> om1LedBounds;
    juce::Rectangle<float> swiftyLedBounds;
    int   swiftyPatchNum = 23;
    int   lastSwiftyStateKey = -1;
    juce::Rectangle<float> vcs3MeterBounds;
    juce::Rectangle<float> vcs3AttackLedBounds;
    int   lastVcs3StateKey = -1;
    float lastVcs3Meter = -2.0f;
    float lastVcs3Trap  = -1.0f;
    juce::Rectangle<float> chromaTunerBounds;
    int   lastChromaStateKey = -1;
    float lastChromaEnv = -1.0f;
    float lastChromaHz  = -1.0f;
    juce::Rectangle<float> nordicLedBounds;
    int   nordicProgNum = 1;
    int   nordicSlotIdx = 0;
    int   lastNordicStateKey = -1;
    int   lastSubhStateKey = -1;
    int   lastSubhSeq1 = -1;
    int   lastSubhSeq2 = -1;
    float lastSubhTrig = -1.0f;
    int      lastMelloStateKey = -1;
    float    lastMelloMeterA   = -1.0f;
    float    lastMelloMeterB   = -1.0f;
    uint32_t lastMelloKeyMask  = 0u;
    juce::Rectangle<float> matrixIIGridBounds;
    juce::Rectangle<float> matrixIIJoyBounds;
    bool     draggingMatrixJoy  = false;
    bool     matrixIIScopeCvMode = false;
    int      lastMatrixIIStateKey = -1;
    float    lastMatrixIIScope    = -1.0f;
    float    lastMatrixIITrap     = -1.0f;
    std::array<juce::Rectangle<float>, 12> cosmoPlateBounds {};
    juce::Rectangle<float> cosmoOledBounds;
    juce::Rectangle<float> cosmoReelBounds;
    int      lastCosmoStateKey  = -1;
    float    lastCosmoEnv       = -1.0f;
    float    lastCosmoReel      = -1.0f;
    int      activeCosmoUiPlate = -1;
    juce::Rectangle<float> lv8WaveOledBounds;
    juce::Rectangle<float> lv8MacroOledBounds;
    juce::Rectangle<float> lv8FlowBoxBounds;
    int      lastLv8StateKey    = -1;
    juce::Rectangle<float> opBoxOledBounds;
    std::array<juce::Rectangle<float>, 16> opBoxTrigBounds {};
    int      opBoxActivePage    = 0; // 0=SYN, 1=FLTR, 2=AMP, 3=FX, 4=MOD
    int      activeOpBoxUiTrig  = -1;
    int      lastOpBoxStateKey  = -1;
    float    lastOpBoxEnv       = -1.0f;
    int      lastSlapStateKey   = -1;
    int      lastBrattyStateKey = -1;
    int   lastClavStateKey = -1;
    float lastClavStrEnv = -1.0f;
    float lastClavWahNorm = -1.0f;
    float lastClavMute = -1.0f;
    int colossus960PatternIdx = 0;
    int lastColossus960Step = -2;
    int meridianM1ProgNum = 0; // Active M1 Program number shown in LCD (I00..I44)!
    juce::Rectangle<float> oracle5LedBounds;
    juce::Rectangle<float> helios8LcdBounds;
    juce::Rectangle<float> juno60LedBounds;
    bool  lastMs20MgLit  = false;
    bool  lastMs20EspLit = false;
    juce::Image faceCache;
};

} // namespace larus
