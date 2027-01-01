#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include "SynthwaveLookAndFeel.h"
#include "../DSP/Parameters.h"
#include <functional>

namespace larus
{

// Interface implemented by PluginEditor so ANY KnobBox anywhere gets Right-Click MIDI Learn & Context Menu!
class KnobContextMenuHost
{
public:
    virtual ~KnobContextMenuHost() = default;
    virtual void showKnobContextMenu(const juce::String& paramId, int modDest, juce::Component* anchor) = 0;
};

// Rotary Knob with Drag & Drop Modulation Target, Live Animated Ring & Right-Click MIDI Learn!
class KnobBox : public juce::Component,
                public juce::DragAndDropTarget
{
public:
    class ContextSlider : public juce::Slider
    {
    public:
        std::function<void()> onRightClick;
        void mouseDown(const juce::MouseEvent& e) override
        {
            if (e.mods.isPopupMenu() && onRightClick)
            {
                onRightClick();
                return;
            }
            juce::Slider::mouseDown(e);
        }
    };

    KnobBox(juce::AudioProcessorValueTreeState& apvts,
            const juce::String& paramIdIn,
            const juce::String& labelText,
            juce::Colour accentColour = LarusColors::cyan)
        : paramId(paramIdIn),
          role(LarusColors::guessRoleFromColour(accentColour)),
          modDest(paramIdToModDest(paramIdIn))
    {
        slider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
        slider.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
        LarusColors::tagAccentRole(slider, role);
        slider.setPopupDisplayEnabled(true, true, nullptr);
        slider.onRightClick = [this]()
        {
            if (auto* host = findParentComponentOfClass<KnobContextMenuHost>())
                host->showKnobContextMenu(paramId, modDest, this);
        };
        addAndMakeVisible(slider);

        label.setText(labelText, juce::dontSendNotification);
        label.setJustificationType(juce::Justification::centred);
        label.setFont(juce::FontOptions(10.5f, juce::Font::bold));
        label.setColour(juce::Label::textColourId, LarusColors::textDim);
        addAndMakeVisible(label);

        attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, paramIdIn, slider);
    }

    void lookAndFeelChanged() override
    {
        label.setColour(juce::Label::textColourId, resolveLabelColour());
        repaint();
    }

    // Top-bar knobs sit on the themed header chrome: auto-pick dark ink on light headers (Putney / Chroma / Fairlight!)
    void setLabelContrastsWithHeader(bool shouldContrast)
    {
        contrastWithHeader = shouldContrast;
        label.setColour(juce::Label::textColourId, resolveLabelColour());
    }

    void setOnModDropped(std::function<void(int modSrc, int modDst)> cb)
    {
        onModDropped = std::move(cb);
    }

    void setLiveModOffset(float modVal)
    {
        float snapped = (std::abs(modVal) < 0.008f) ? 0.0f : modVal;
        if (std::abs(liveMod - snapped) > 0.015f || (snapped == 0.0f && liveMod != 0.0f))
        {
            liveMod = snapped;
            repaint();
        }
    }

    int getModDest() const noexcept { return modDest; }

    // DragAndDropTarget interface (accepts "LARUS_MOD_SRC:<index>")
    bool isInterestedInDragSource(const SourceDetails& dragSourceDetails) override
    {
        if (modDest == ModDst_None) return false;
        return dragSourceDetails.description.toString().startsWith("LARUS_MOD_SRC:");
    }

    void itemDragEnter(const SourceDetails&) override { dragHover = true; repaint(); }
    void itemDragExit(const SourceDetails&) override  { dragHover = false; repaint(); }

    void itemDropped(const SourceDetails& details) override
    {
        dragHover = false;
        auto desc = details.description.toString();
        if (desc.startsWith("LARUS_MOD_SRC:"))
        {
            int src = desc.fromFirstOccurrenceOf(":", false, false).getIntValue();
            if (src > ModSrc_Off && modDest > ModDst_None && onModDropped)
            {
                onModDropped(src, modDest);
                dropFlashFrames = 1;
                juce::Timer::callAfterDelay(350, [safeThis = juce::Component::SafePointer<KnobBox>(this)]()
                {
                    if (safeThis)
                    {
                        safeThis->dropFlashFrames = 0;
                        safeThis->repaint();
                    }
                });
            }
        }
        repaint();
    }

    void paintOverChildren(juce::Graphics& g) override
    {
        auto sb = slider.getBounds().toFloat().reduced(2.0f);
        float r = std::min(sb.getWidth(), sb.getHeight()) * 0.5f;
        auto c = sb.getCentre();

        // Live animated modulation ring around knob!
        if (std::abs(liveMod) > 0.01f && r > 8.0f)
        {
            auto params = slider.getRotaryParameters();
            float baseNorm = static_cast<float>(slider.valueToProportionOfLength(slider.getValue()));
            float modNorm  = juce::jlimit(0.0f, 1.0f, baseNorm + liveMod * 0.45f);
            float a0 = params.startAngleRadians + baseNorm * (params.endAngleRadians - params.startAngleRadians);
            float a1 = params.startAngleRadians + modNorm  * (params.endAngleRadians - params.startAngleRadians);

            juce::Path modArc;
            modArc.addCentredArc(c.x, c.y, r + 0.5f, r + 0.5f, 0.0f, std::min(a0, a1), std::max(a0, a1), true);
            g.setColour(LarusColors::lime.withAlpha(0.85f));
            g.strokePath(modArc, juce::PathStrokeType(2.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }

        // Neon highlight ring while dragging a mod source over this knob!
        if (dragHover || dropFlashFrames > 0)
        {
            g.setColour((dragHover ? LarusColors::cyan : LarusColors::lime).withAlpha(0.85f));
            g.drawEllipse(c.x - r, c.y - r, r * 2.0f, r * 2.0f, 2.2f);
        }
    }

    void resized() override
    {
        auto b = getLocalBounds();
        label.setBounds(b.removeFromBottom(14));
        slider.setBounds(b);
    }

    ContextSlider slider;
    juce::Label label;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;

private:
    juce::Colour resolveLabelColour() const
    {
        if (!contrastWithHeader) return LarusColors::textDim;
        const float hdrLum = 0.5f * (LarusColors::headerTop.getPerceivedBrightness() + LarusColors::headerBot.getPerceivedBrightness());
        const float txtLum = LarusColors::textDim.getPerceivedBrightness();
        if (std::abs(hdrLum - txtLum) >= 0.38f) return LarusColors::textDim;
        return (hdrLum > 0.5f) ? juce::Colour(0xFF1C222B) : juce::Colour(0xFFE8EDF3);
    }

    bool contrastWithHeader = false;
    juce::String paramId;
    AccentRole role = AccentRole::Primary;
    int modDest = ModDst_None;
    float liveMod = 0.0f;
    bool dragHover = false;
    int dropFlashFrames = 0;
    std::function<void(int, int)> onModDropped;
};

// Draggable Modulation Source Pill (ENV 1..3, LFO 1..3, MACRO 1..4)
class ModSourceDragChip : public juce::Component
{
public:
    ModSourceDragChip(const juce::String& textIn, int modSourceEnum, juce::Colour colIn)
        : text(textIn), srcId(modSourceEnum), role(LarusColors::guessRoleFromColour(colIn))
    {
        setMouseCursor(juce::MouseCursor::DraggingHandCursor);
    }

    void paint(juce::Graphics& g) override
    {
        auto col = LarusColors::forRole(role);
        auto b = getLocalBounds().toFloat().reduced(1.0f);
        g.setColour(col.withAlpha(isMouseOver() ? 0.34f : 0.18f));
        g.fillRoundedRectangle(b, LarusColors::isMatrixStyle ? 2.5f : 5.0f);
        g.setColour(col.withAlpha(isMouseOver() ? 0.95f : 0.68f));
        g.drawRoundedRectangle(b, LarusColors::isMatrixStyle ? 2.5f : 5.0f, 1.1f);
        g.setColour(LarusColors::textMain);
        g.setFont(juce::FontOptions(9.5f, juce::Font::bold));
        g.drawText(text, b, juce::Justification::centred);
    }

    void mouseDrag(const juce::MouseEvent&) override
    {
        if (auto* container = juce::DragAndDropContainer::findParentDragContainerFor(this))
        {
            if (!container->isDragAndDropActive())
                container->startDragging("LARUS_MOD_SRC:" + juce::String(srcId), this);
        }
    }

private:
    juce::String text;
    int srcId;
    AccentRole role = AccentRole::Primary;
};

} // namespace larus
