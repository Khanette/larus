#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "SynthwaveLookAndFeel.h"
#include "../DSP/LarusSynthEngine.h"

namespace larus
{

// Arturia-Style 3D Pitch & Modulation Wheel Bay (sits cleanly to the left of the hardware keybed!)
class HardwareWheelsPanel : public juce::Component,
                            public juce::SettableTooltipClient
{
public:
    explicit HardwareWheelsPanel(LarusSynthEngine& engineRef, juce::AudioProcessorValueTreeState* apvtsPtr = nullptr)
        : engine(engineRef), apvts(apvtsPtr)
    {
        setOpaque(true);
        setMouseCursor(juce::MouseCursor::UpDownResizeCursor);
        setTooltip("Pitch Bend (Right-Click to set +/-2..48 st range) & Mod Wheel (CC #1, Double-Click to reset).");
    }

    void syncFromEngine()
    {
        float pb = engine.getUiPitchBend();
        float mw = engine.getUiModWheel();
        int pbIdx = getPbRangeIndex();
        if (std::abs(pb - lastDrawnPb) > 0.002f || std::abs(mw - lastDrawnMw) > 0.002f || pbIdx != lastDrawnPbIdx)
            repaint();
    }

    void paint(juce::Graphics& g) override
    {
        auto b = getLocalBounds().toFloat();
        // Brushed dark metal wheel housing bay
        juce::ColourGradient bayG(LarusColors::bgCard.darker(0.08f), b.getTopLeft(),
                                  LarusColors::bgInset, b.getBottomLeft(), false);
        g.setGradientFill(bayG);
        g.fillRect(b);

        // Top bevel highlight & side bezel border
        g.setColour(juce::Colours::white.withAlpha(0.10f));
        g.drawHorizontalLine(0, 0.0f, b.getWidth());
        g.setColour(LarusColors::chassisRim.withAlpha(0.75f));
        g.drawRect(b.reduced(0.5f), 1.0f);

        auto drawWheel = [&](juce::Rectangle<float> well, float norm01, const juce::String& lbl, juce::Colour ledCol)
        {
            // Silkscreen label below well
            auto lblRect = well.removeFromBottom(12.0f);
            g.setColour(LarusColors::textDim);
            g.setFont(juce::FontOptions(8.5f, juce::Font::bold));
            g.drawText(lbl, lblRect, juce::Justification::centred);

            well.removeFromBottom(2.0f);
            // Deep dark recessed wheel slot
            g.setColour(juce::Colours::black.withAlpha(0.92f));
            g.fillRoundedRectangle(well, 4.0f);
            g.setColour(LarusColors::chassisRim.withAlpha(0.65f));
            g.drawRoundedRectangle(well, 4.0f, 1.0f);

            // 3D cylindrical rubberized wheel drum inside slot
            auto drum = well.reduced(2.5f, 3.0f);
            juce::ColourGradient drumG(juce::Colour(0xFF0A0A0C), drum.getTopLeft(),
                                       juce::Colour(0xFF0A0A0C), drum.getBottomLeft(), false);
            drumG.addColour(0.32, LarusColors::knobSkirtTop.brighter(0.22f));
            drumG.addColour(0.55, LarusColors::knobSkirtTop.brighter(0.05f));
            g.setGradientFill(drumG);
            g.fillRoundedRectangle(drum, 2.5f);

            // Machined horizontal grip ribs across wheel circumference
            for (int r = 1; r < 9; ++r)
            {
                float frac = static_cast<float>(r) / 9.0f;
                float ry = drum.getY() + frac * drum.getHeight();
                float distFromCenter = std::abs(frac - 0.5f) * 2.0f;
                g.setColour(juce::Colours::white.withAlpha(0.14f * (1.0f - distFromCenter * 0.7f)));
                g.drawHorizontalLine(static_cast<int>(ry), drum.getX() + 1.5f, drum.getRight() - 1.5f);
                g.setColour(juce::Colours::black.withAlpha(0.45f));
                g.drawHorizontalLine(static_cast<int>(ry) + 1, drum.getX() + 1.5f, drum.getRight() - 1.5f);
            }

            // Luminous moving center indicator bar!
            float indY = drum.getBottom() - 4.0f - juce::jlimit(0.0f, 1.0f, norm01) * (drum.getHeight() - 8.0f);
            g.setColour(ledCol.withAlpha(0.40f));
            g.fillRoundedRectangle(drum.getX() + 1.0f, indY - 3.0f, drum.getWidth() - 2.0f, 6.0f, 2.0f);
            g.setColour(ledCol.brighter(0.35f));
            g.fillRoundedRectangle(drum.getX() + 2.0f, indY - 1.5f, drum.getWidth() - 4.0f, 3.0f, 1.2f);
        };

        auto inner = b.reduced(6.0f, 5.0f);
        float halfW = (inner.getWidth() - 6.0f) * 0.5f;
        pitchWell = inner.removeFromLeft(halfW);
        inner.removeFromLeft(6.0f);
        modWell = inner;

        lastDrawnPb = engine.getUiPitchBend();
        lastDrawnMw = engine.getUiModWheel();
        lastDrawnPbIdx = getPbRangeIndex();
        static const char* kPbLbls[5] = { "PB 2", "PB 7", "PB12", "PB24", "PB48" };
        float pbNorm = (lastDrawnPb + 1.0f) * 0.5f;
        float mwNorm = lastDrawnMw;
        drawWheel(pitchWell, pbNorm, kPbLbls[juce::jlimit(0, 4, lastDrawnPbIdx)], LarusColors::cyan);
        drawWheel(modWell,   mwNorm, "MOD",   LarusColors::magenta);
    }

    void mouseDown(const juce::MouseEvent& e) override
    {
        if (e.mods.isRightButtonDown() && apvts != nullptr && e.position.x < static_cast<float>(getWidth()) * 0.5f)
        {
            juce::PopupMenu menu;
            const auto names = getPbRangeNames();
            const int cur = getPbRangeIndex();
            for (int i = 0; i < names.size(); ++i)
                menu.addItem(i + 1, "Pitch Bend Range: " + names[i], true, i == cur);
            juce::Component::SafePointer<HardwareWheelsPanel> safeThis(this);
            menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(this),
                [safeThis](int chosen)
                {
                    if (!safeThis) return;
                    if (chosen >= 1 && chosen <= 5 && safeThis->apvts != nullptr)
                    {
                        if (auto* p = safeThis->apvts->getParameter(ParamID::pbRange))
                        {
                            p->beginChangeGesture();
                            p->setValueNotifyingHost(p->convertTo0to1(static_cast<float>(chosen - 1)));
                            p->endChangeGesture();
                        }
                        safeThis->repaint();
                    }
                });
            return;
        }
        activeWheel = (e.position.x < static_cast<float>(getWidth()) * 0.5f) ? 0 : 1;
        dragStartY = e.position.y;
        dragStartVal = (activeWheel == 0) ? engine.getUiPitchBend() : engine.getUiModWheel();
        updateDrag(e.position.y);
    }

    void mouseDoubleClick(const juce::MouseEvent& e) override
    {
        if (e.position.x >= static_cast<float>(getWidth()) * 0.5f)
        {
            engine.setUiModWheel(0.0f);
            repaint();
        }
    }

    void mouseDrag(const juce::MouseEvent& e) override
    {
        if (activeWheel >= 0) updateDrag(e.position.y);
    }

    void mouseUp(const juce::MouseEvent&) override
    {
        if (activeWheel == 0)
        {
            engine.setUiPitchBend(0.0f); // Authentic spring-loaded pitch wheel return!
            repaint();
        }
        activeWheel = -1;
    }

    ~HardwareWheelsPanel() override
    {
        if (activeWheel == 0)
            engine.setUiPitchBend(0.0f);
    }

private:
    void updateDrag(float curY)
    {
        float dy = (dragStartY - curY) / 42.0f;
        if (activeWheel == 0)
            engine.setUiPitchBend(juce::jlimit(-1.0f, 1.0f, dragStartVal + dy * 2.0f));
        else if (activeWheel == 1)
            engine.setUiModWheel(juce::jlimit(0.0f, 1.0f, dragStartVal + dy));
        repaint();
    }

    int getPbRangeIndex() const noexcept
    {
        if (apvts != nullptr)
            if (auto* v = apvts->getRawParameterValue(ParamID::pbRange))
                return juce::jlimit(0, 4, static_cast<int>(std::round(v->load(std::memory_order_relaxed))));
        return 0;
    }

    LarusSynthEngine& engine;
    juce::AudioProcessorValueTreeState* apvts = nullptr;
    juce::Rectangle<float> pitchWell, modWell;
    int activeWheel = -1;
    float dragStartY = 0.0f;
    float dragStartVal = 0.0f;
    float lastDrawnPb = 0.0f;
    float lastDrawnMw = 0.0f;
    int lastDrawnPbIdx = 0;
};

// Full-width gap-free Arturia-Style 3D Sculpted Hardware Piano Keybed with Velvet Felt Strip!
class SynthwaveKeyboard : public juce::MidiKeyboardComponent
{
public:
    static constexpr int kLowestNote  = 24; // C1
    static constexpr int kHighestNote = 96; // C7 -> 6 octaves + top C = 43 white keys!
    static constexpr int kNumWhiteKeys = 43;

    explicit SynthwaveKeyboard(juce::MidiKeyboardState& state)
        : juce::MidiKeyboardComponent(state, juce::MidiKeyboardComponent::horizontalKeyboard),
          kbdState(state)
    {
        setOpaque(true);
        setAvailableRange(kLowestNote, kHighestNote);
        setScrollButtonsVisible(false);
        setLowestVisibleKey(kLowestNote);
        setKeyPressBaseOctave(4);
    }

    // Bulletproof stuck-key prevention: release all UI-held keys when focus/window/mouse is interrupted!
    void releaseAllStuckUiKeys()
    {
        mouseHoldActive = false;
        kbdState.allNotesOff(0);
        repaint();
    }

    void focusLost(FocusChangeType cause) override
    {
        juce::MidiKeyboardComponent::focusLost(cause);
        releaseAllStuckUiKeys();
    }

    void visibilityChanged() override
    {
        juce::MidiKeyboardComponent::visibilityChanged();
        if (!isShowing())
            releaseAllStuckUiKeys();
    }

    void parentHierarchyChanged() override
    {
        juce::MidiKeyboardComponent::parentHierarchyChanged();
        if (!isShowing())
            releaseAllStuckUiKeys();
    }

    void mouseDown(const juce::MouseEvent& e) override
    {
        if (e.mods.isRightButtonDown())
        {
            releaseAllStuckUiKeys(); // Right-click on keybed = instant Panic / All Notes Off!
            return;
        }
        mouseHoldActive = true;
        auto nv = getNoteAndVelocityAtPosition(e.position);
        lastMouseNote = nv.note;
        juce::MidiKeyboardComponent::mouseDown(e);
    }

    void mouseDrag(const juce::MouseEvent& e) override
    {
        if (mouseHoldActive)
        {
            auto nv = getNoteAndVelocityAtPosition(e.position);
            if (nv.note >= 0 && nv.note != lastMouseNote)
            {
                if (lastMouseNote >= 0)
                    kbdState.noteOff(getMidiChannel(), lastMouseNote, 0.0f);
                lastMouseNote = nv.note;
            }
        }
        juce::MidiKeyboardComponent::mouseDrag(e);
    }

    void mouseUp(const juce::MouseEvent& e) override
    {
        juce::MidiKeyboardComponent::mouseUp(e);
        if (mouseHoldActive)
        {
            mouseHoldActive = false;
            // Release ONLY the mouse-triggered note (NEVER kill held external MIDI / QWERTY notes!)
            if (lastMouseNote >= 0 && !juce::ModifierKeys::getCurrentModifiersRealtime().isAnyMouseButtonDown())
            {
                kbdState.noteOff(getMidiChannel(), lastMouseNote, 0.0f);
                lastMouseNote = -1;
                repaint();
            }
        }
    }

    void mouseExit(const juce::MouseEvent& e) override
    {
        juce::MidiKeyboardComponent::mouseExit(e);
        if (mouseHoldActive && !juce::ModifierKeys::getCurrentModifiersRealtime().isAnyMouseButtonDown())
        {
            mouseHoldActive = false;
            if (lastMouseNote >= 0)
            {
                kbdState.noteOff(getMidiChannel(), lastMouseNote, 0.0f);
                lastMouseNote = -1;
            }
            repaint();
        }
    }

    bool keyPressed(const juce::KeyPress& key) override
    {
        if (key == juce::KeyPress::escapeKey)
        {
            releaseAllStuckUiKeys();
            return true;
        }
        return juce::MidiKeyboardComponent::keyPressed(key);
    }

    void resized() override
    {
        float w = static_cast<float>(getWidth());
        if (w > 100.0f)
            setKeyWidth(w / static_cast<float>(kNumWhiteKeys));
        setLowestVisibleKey(kLowestNote);
        juce::MidiKeyboardComponent::resized();
    }

private:
    juce::MidiKeyboardState& kbdState;
    bool mouseHoldActive = false;
    int  lastMouseNote = -1;

public:

    void paintOverChildren(juce::Graphics& g) override
    {
        // Signature Arturia / Moog / Prophet-5 plush velvet keybed felt strip running right above the keys!
        auto w = static_cast<float>(getWidth());
        juce::ColourGradient feltG(LarusColors::keybedFelt.darker(0.35f), 0.0f, 0.0f,
                                   LarusColors::keybedFelt.brighter(0.15f), 0.0f, 4.5f, false);
        g.setGradientFill(feltG);
        g.fillRect(0.0f, 0.0f, w, 4.5f);

        // Deep shadow under top metal rail & felt strip onto the rear of the keys
        juce::ColourGradient lipShadow(juce::Colours::black.withAlpha(0.62f), 0.0f, 4.5f,
                                       juce::Colours::transparentBlack, 0.0f, 13.0f, false);
        g.setGradientFill(lipShadow);
        g.fillRect(0.0f, 4.5f, w, 8.5f);
    }

protected:
    void drawWhiteNote(int midiNoteNumber, juce::Graphics& g,
                       juce::Rectangle<float> area,
                       bool isDown, bool isOver,
                       juce::Colour /*lineColour*/,
                       juce::Colour /*textColour*/) override
    {
        // Dark physical keybed recess slot between keys
        g.setColour(juce::Colour(0xFF070606));
        g.fillRect(area);

        const float lipH      = isDown ? 3.0f : 7.0f;
        const float pressDrop = isDown ? 3.0f : 0.0f;

        auto keyRect  = area.reduced(0.85f, 0.0f).withTrimmedTop(pressDrop);
        auto topFace  = keyRect.withTrimmedBottom(lipH);
        auto frontLip = keyRect.removeFromBottom(lipH);

        // 3D Sculpted Ivory / Acrylic Top Surface
        auto cTop = isDown ? LarusColors::keyWhiteTop.interpolatedWith(LarusColors::cyan, 0.45f)
                           : (isOver ? LarusColors::keyWhiteTop.interpolatedWith(LarusColors::cyan, 0.16f)
                                     : LarusColors::keyWhiteTop.darker(0.08f));
        auto cBot = isDown ? LarusColors::cyan.withAlpha(0.85f)
                           : (isOver ? LarusColors::keyWhiteTop : LarusColors::keyWhiteBot);
        juce::ColourGradient topG(cTop, topFace.getTopLeft(), cBot, topFace.getBottomLeft(), false);
        g.setGradientFill(topG);
        g.fillRoundedRectangle(topFace.withTrimmedTop(-2.0f), 2.0f);

        // Subtle left-to-right convex key surface highlight
        g.setColour(juce::Colours::white.withAlpha(isDown ? 0.18f : 0.32f));
        g.drawVerticalLine(static_cast<int>(topFace.getX() + 1.0f), topFace.getY() + 4.0f, topFace.getBottom() - 1.0f);

        // 3D Physical Front Key Lip Thickness!
        juce::ColourGradient lipG(isDown ? LarusColors::cyan.darker(0.15f) : LarusColors::keyWhiteBot.darker(0.18f),
                                  frontLip.getTopLeft(),
                                  isDown ? LarusColors::cyan.darker(0.55f) : LarusColors::keyWhiteBot.darker(0.52f),
                                  frontLip.getBottomLeft(), false);
        g.setGradientFill(lipG);
        g.fillRoundedRectangle(frontLip, 1.5f);

        // Crisp front bevel catchlight edge
        g.setColour(juce::Colours::white.withAlpha(isDown ? 0.45f : 0.72f));
        g.drawHorizontalLine(static_cast<int>(frontLip.getY()), frontLip.getX() + 0.5f, frontLip.getRight() - 0.5f);

        if (isDown)
        {
            g.setColour(LarusColors::cyan.withAlpha(0.70f));
            g.drawRoundedRectangle(topFace, 2.0f, 1.2f);
        }

        // Crisp C-octave labels cleanly above front lip
        if (midiNoteNumber % 12 == 0)
        {
            int oct = (midiNoteNumber / 12) - 1;
            g.setColour(isDown ? juce::Colours::black : LarusColors::keyBlackTop.withAlpha(0.65f));
            g.setFont(juce::FontOptions(9.0f, juce::Font::bold));
            auto lblRect = topFace.removeFromBottom(13.0f);
            g.drawText("C" + juce::String(oct), lblRect, juce::Justification::centred);
        }
    }

    void drawBlackNote(int /*midiNoteNumber*/, juce::Graphics& g,
                       juce::Rectangle<float> area,
                       bool isDown, bool isOver,
                       juce::Colour /*noteFillColour*/) override
    {
        const float press = isDown ? 2.4f : 0.0f;

        // Realistic angled 3D cast drop shadow onto adjacent white keys!
        g.setColour(juce::Colours::black.withAlpha(isDown ? 0.28f : 0.54f));
        g.fillRoundedRectangle(area.translated(2.4f, 3.8f - press * 0.4f), 3.0f);

        auto outer = area.reduced(0.6f, 0.0f).withTrimmedTop(press);

        // Dark beveled sides & slanted front apron of ebony black key
        juce::ColourGradient sideG(LarusColors::keyBlackBot, outer.getTopLeft(),
                                   isDown ? LarusColors::cyan.darker(0.35f) : LarusColors::keyBlackTop.brighter(0.18f),
                                   outer.getBottomRight(), false);
        g.setGradientFill(sideG);
        g.fillRoundedRectangle(outer.withTrimmedTop(-2.0f), 2.5f);

        // Raised glossy ebony top plateau
        auto topCap = outer.reduced(2.0f, 0.0f).withTrimmedBottom(isDown ? 4.0f : 8.0f);
        juce::ColourGradient capG(isDown ? LarusColors::cyan
                                         : (isOver ? LarusColors::keyBlackTop.brighter(0.30f) : LarusColors::keyBlackTop.brighter(0.12f)),
                                  topCap.getTopLeft(),
                                  isDown ? LarusColors::magenta : LarusColors::keyBlackBot,
                                  topCap.getBottomLeft(), false);
        g.setGradientFill(capG);
        g.fillRoundedRectangle(topCap.withTrimmedTop(-2.0f), 1.8f);

        // Glossy specular ridge along left edge + front nose bevel
        g.setColour(juce::Colours::white.withAlpha(isDown ? 0.55f : 0.24f));
        g.fillRect(topCap.getX() + 1.2f, topCap.getY() + 3.0f, 1.5f, std::max(4.0f, topCap.getHeight() - 6.0f));
        g.setColour(juce::Colours::white.withAlpha(isDown ? 0.45f : 0.14f));
        g.drawHorizontalLine(static_cast<int>(topCap.getBottom()), topCap.getX() + 1.0f, topCap.getRight() - 1.0f);

        if (isDown)
        {
            g.setColour(LarusColors::cyan);
            g.drawRoundedRectangle(outer, 2.5f, 1.2f);
        }
    }
};

} // namespace larus
