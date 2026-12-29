#include "ClassicSynthDeck.h"
#include "ArturiaButtonSprites.h"
#include "ArturiaHardwareSprites.h"
#include <cmath>

namespace larus
{

// Helper: Draw a real Blender 4.3 Cycles OptiX 3D Chrome-Bezel Convex Glass Jewel LED!
static void drawHardwareDomeLed(juce::Graphics& g, float cx, float cy, float r, juce::Colour col, bool lit)
{
    ArturiaHardwareSprites::drawDomeLed(g, cx, cy, r, col, lit);
}

// ============================================================================
// VintageHardwareControl (Photorealistic 3D Knobs & Sculpted Concave Console Faders)
// ============================================================================
void VintageHardwareControl::paint(juce::Graphics& g)
{
    auto b = getLocalBounds().toFloat();
    const float norm = static_cast<float>(slider.valueToProportionOfLength(slider.getValue()));

    if (style == HorizontalFader)
    {
        // Authentic 1978 ARP 2600 Horizontal Ivory-White Cap Slider (label sits above or neatly inside top margin!)
        auto lblTop = b.removeFromTop(10.0f);
        g.setColour(labelCol.withAlpha(0.88f));
        g.setFont(juce::FontOptions(6.8f, juce::Font::bold));
        g.drawText(labelText, lblTop, juce::Justification::centred, false);

        auto trackArea = b.reduced(4.0f, 1.0f);
        const float cy = trackArea.getCentreY();
        const float leftX = trackArea.getX() + 7.0f;
        const float rightX = trackArea.getRight() - 7.0f;
        const float trackW = std::max(16.0f, rightX - leftX);

        // Subtle crisp white ARP scale ticks above & below horizontal slot
        for (int t = 0; t <= 8; ++t)
        {
            float tx = leftX + (static_cast<float>(t) / 8.0f) * trackW;
            bool maj = (t == 0 || t == 4 || t == 8);
            g.setColour(labelCol.withAlpha(maj ? 0.65f : 0.30f));
            g.drawLine(tx, cy - (maj ? 7.5f : 5.5f), tx, cy - 3.5f, maj ? 1.0f : 0.7f);
            g.drawLine(tx, cy + 3.5f, tx, cy + (maj ? 7.5f : 5.5f), maj ? 1.0f : 0.7f);
        }

        // Deep recessed machined horizontal slot
        g.setColour(juce::Colour(0xFF040507));
        g.fillRoundedRectangle(leftX - 2.0f, cy - 2.2f, trackW + 4.0f, 4.4f, 1.5f);
        g.setColour(juce::Colours::white.withAlpha(0.14f));
        g.drawHorizontalLine(static_cast<int>(cy + 2.5f), leftX - 1.0f, rightX + 1.0f);

        // Real Blender 4.3 Cycles 3D Sculpted Ivory-White ARP 2600 Horizontal Slider Cap!
        const float capX = leftX + norm * trackW;
        const float capW = 12.0f;
        const float capH = std::min(16.0f, std::max(11.0f, trackArea.getHeight() - 1.0f));
        auto capRect = juce::Rectangle<float>(capX - capW * 0.5f, cy - capH * 0.5f, capW, capH);
        ArturiaHardwareSprites::drawHorizFader(g, capRect);
        return;
    }

    if (style == FaderSH101)
    {
        // Authentic 1982 Roland SH-101 Matte-Black Vertical Fader + Crisp White 10/5/0 Ruler + Vivid Orange/Green Inlaid Bar!
        auto lblTop = b.removeFromTop(12.0f);
        g.setColour(labelCol.withAlpha(0.92f));
        g.setFont(juce::FontOptions(6.8f, juce::Font::bold));
        g.drawText(labelText, lblTop, juce::Justification::centred, false);

        auto trackArea = b.reduced(1.0f, 3.0f);
        const float cx = trackArea.getCentreX();
        const float topY = trackArea.getY() + 8.0f;
        const float botY = trackArea.getBottom() - 8.0f;
        const float trackH = std::max(18.0f, botY - topY);

        // Authentic SH-101 crisp white side scale ticks (right-hand graduation lines just like the photo!)
        const float halfSlot = 5.5f;
        for (int t = 0; t <= 10; ++t)
        {
            const float ty = topY + (static_cast<float>(t) / 10.0f) * trackH;
            const bool maj = (t == 0 || t == 5 || t == 10);
            const float len = maj ? 7.0f : 4.2f;
            g.setColour(labelCol.withAlpha(maj ? 0.85f : 0.45f));
            g.drawLine(cx - halfSlot - len, ty, cx - halfSlot, ty, maj ? 1.15f : 0.75f);
            g.drawLine(cx + halfSlot, ty, cx + halfSlot + len, ty, maj ? 1.15f : 0.75f);
        }

        // Deep recessed dark vertical slot + metallic dust slit
        auto slotR = juce::Rectangle<float>(cx - 3.6f, topY - 3.0f, 7.2f, trackH + 6.0f);
        g.setColour(juce::Colour(0xFF0A0B0D));
        g.fillRoundedRectangle(slotR, 1.5f);
        g.setColour(juce::Colours::white.withAlpha(0.14f));
        g.drawVerticalLine(static_cast<int>(slotR.getRight()), slotR.getY(), slotR.getBottom());

        // Real Blender 4.3 Cycles 3D Matte-Black SH-101 Slider Cap + Vivid Inlaid Orange/Emerald Bar!
        const float capY = botY - norm * trackH;
        const float capW = std::min(15.5f, std::max(11.5f, trackArea.getWidth() * 0.46f));
        const float capH = 19.0f;
        auto capR = juce::Rectangle<float>(cx - capW * 0.5f, capY - capH * 0.5f, capW, capH);
        ArturiaHardwareSprites::drawSh101Fader(g, capR, capAccent);
        return;
    }

    const bool topLbl = (style == KnobAcid303 || style == KnobAcid303Bar || style == KnobSH101);
    const bool compactLbl = (style == KnobProphetBlack || style == KnobProphetWhite
                             || style == KnobAcid303 || style == KnobAcid303Bar || style == KnobSH101
                             || style == KnobPolysixCream || style == KnobSynclavierSilver
                             || (style == KnobKorgPointed && b.getHeight() < 115.0f));
    auto lblRect = topLbl ? b.removeFromTop(12.0f) : b.removeFromBottom(compactLbl ? 11.0f : 14.0f);
    g.setColour(labelCol.withAlpha(0.92f));
    g.setFont(juce::FontOptions(compactLbl ? 6.9f : 8.8f, juce::Font::bold));
    g.drawText(labelText, lblRect, juce::Justification::centred, false);

    if (style == VerticalFader)
    {
        auto trackArea = b.reduced(2.0f, 3.0f);
        const float cx = trackArea.getCentreX();
        const float topY = trackArea.getY() + 8.0f;
        const float botY = trackArea.getBottom() - 8.0f;
        const float trackH = std::max(16.0f, botY - topY);

        // Crisp silkscreen console scale markings extending clearly past the fader cap on both sides!
        const float halfCap = std::min(13.0f, trackArea.getWidth() * 0.30f);
        for (int t = 0; t <= 10; ++t)
        {
            float ty = topY + (static_cast<float>(t) / 10.0f) * trackH;
            bool center = (t == 5);
            bool major  = (t == 0 || t == 5 || t == 10);
            float xInner = halfCap + 1.5f;
            float xOuter = halfCap + (major ? 7.8f : 4.2f);
            g.setColour(center ? capAccent.withAlpha(0.85f) : labelCol.withAlpha(major ? 0.82f : 0.42f));
            g.drawLine(cx - xOuter, ty, cx - xInner, ty, center ? 1.55f : (major ? 1.35f : 0.85f));
            g.drawLine(cx + xInner, ty, cx + xOuter, ty, center ? 1.55f : (major ? 1.35f : 0.85f));
        }

        // Recessed machined metal slot + inner shadow + dark dust felt slit
        auto slotOuter = juce::Rectangle<float>(cx - 4.0f, topY - 3.0f, 8.0f, trackH + 6.0f);
        g.setColour(juce::Colours::black.withAlpha(0.85f));
        g.fillRoundedRectangle(slotOuter, 2.5f);
        g.setColour(juce::Colours::white.withAlpha(0.16f));
        g.drawHorizontalLine(static_cast<int>(slotOuter.getBottom()), slotOuter.getX() + 1.0f, slotOuter.getRight() - 1.0f);
        g.drawVerticalLine(static_cast<int>(slotOuter.getRight()), slotOuter.getY() + 1.0f, slotOuter.getBottom() - 1.0f);

        // Deep central dust-felt slit
        g.setColour(juce::Colour(0xFF040507));
        g.fillRect(cx - 1.6f, topY - 1.0f, 3.2f, trackH + 2.0f);

        // Real Blender 4.3 Cycles 3D Concave Sculpted Saddle Fader Cap (with ray-traced soft cast shadow!)
        const float capY = botY - norm * trackH;
        const float capW = std::min(25.0f, std::max(15.0f, trackArea.getWidth() - 4.0f));
        const float capH = 18.0f;
        auto capRect = juce::Rectangle<float>(cx - capW * 0.5f, capY - capH * 0.5f, capW, capH);
        ArturiaHardwareSprites::drawSaddleFader(g, capRect, ledTip ? juce::Colour(0xFF1C1F26) : capAccent);

        // Optional glowing ARP 2600 LED fader tip!
        if (ledTip)
            drawHardwareDomeLed(g, cx, capY, 2.8f, capAccent, true);
        return;
    }

    // Photorealistic 3D Vintage Hardware Rotary Knobs!
    // Harmonious studio proportions: cap diameter cleanly so oversized slots (like Minimoog Glide) match panel scale!
    const float pad = (style == KnobProphetBlack || style == KnobProphetWhite || style == KnobKorgPointed
                       || style == KnobAcid303 || style == KnobAcid303Bar || style == KnobSH101 || style == KnobPolysixCream) ? 9.5f : 12.0f;
    const float maxDiam = (style == KnobProphetBlack || style == KnobProphetWhite || style == KnobPolysixCream) ? 48.0f
                        : (style == KnobSynclavierSilver ? 104.0f
                        : (style == KnobAcid303Bar ? 74.0f
                        : (style == KnobAcid303 ? 70.0f
                        : (style == KnobSH101 ? 46.0f
                        : (style == KnobKorgPointed ? 56.0f : 68.0f)))));
    const float diam = std::min(maxDiam, std::min(b.getWidth(), b.getHeight()) - pad);
    const float rad  = std::max(10.5f, diam * 0.5f);
    const float cx   = b.getCentreX();
    const float cy   = b.getCentreY() + 1.0f;
    const float startAng = juce::MathConstants<float>::pi * 1.25f;
    const float endAng   = juce::MathConstants<float>::pi * 2.75f;
    const float angle    = startAng + norm * (endAng - startAng);

    // Calibrated Hardware Silkscreen Dial Scale (11 ticks + printed vintage dial numbers 0 / 5 / 10 on medium/large knobs!)
    for (int t = 0; t <= 10; ++t)
    {
        float ta = startAng + (static_cast<float>(t) / 10.0f) * (endAng - startAng);
        float s = std::sin(ta), c = -std::cos(ta);
        bool major = (t == 0 || t == 5 || t == 10);
        float r0 = rad + 2.5f;
        float r1 = rad + (major ? 6.5f : 4.2f);
        g.setColour(labelCol.withAlpha(major ? 0.82f : 0.42f));
        g.drawLine(cx + s * r0, cy + c * r0, cx + s * r1, cy + c * r1, major ? 1.45f : 0.9f);
        if (major && rad >= 24.0f)
        {
            float rn = rad + 11.2f;
            g.setColour(labelCol.withAlpha(0.68f));
            g.setFont(juce::FontOptions(7.2f, juce::Font::bold));
            g.drawText(juce::String(t), juce::Rectangle<float>(cx + s * rn - 7.0f, cy + c * rn - 5.0f, 14.0f, 10.0f), juce::Justification::centred);
        }
    }

    // Real Blender 4.3 Cycles OptiX 31-Frame Ray-Traced 3D Hardware Rotary Knob!
    using Hw = ArturiaHardwareSprites;
    Hw::KnobId kid = Hw::KnobMoog;
    switch (style)
    {
        case KnobMoogSkirt:        kid = Hw::KnobMoog;         break;
        case KnobOberheimFluted:   kid = Hw::KnobOberheim;     break;
        case KnobKorgPointed:      kid = Hw::KnobKorg;         break;
        case KnobAcid303:          kid = Hw::KnobTb303;        break;
        case KnobAcid303Bar:       kid = Hw::KnobTb303Bar;     break;
        case KnobProphetBlack:     kid = Hw::KnobProphetBlack; break;
        case KnobProphetWhite:     kid = Hw::KnobProphetWhite; break;
        case KnobSH101:            kid = Hw::KnobSh101;        break;
        case KnobPolysixCream:     kid = Hw::KnobPolysix;      break;
        case KnobSynclavierSilver: kid = Hw::KnobSynclavier;   break;
        default:                   kid = Hw::KnobMoog;         break;
    }

    // Subtle recessed circular panel bezel ring on TB-303 silver faceplate
    if (style == KnobAcid303 || style == KnobAcid303Bar)
    {
        g.setColour(juce::Colour(0xFF3E4246).withAlpha(0.75f));
        g.drawEllipse(cx - rad - 1.4f, cy - rad - 1.4f, (rad + 1.4f) * 2.0f, (rad + 1.4f) * 2.0f, 1.3f);
    }

    Hw::drawKnob(g, cx, cy, diam, kid, norm, (style == KnobSynclavierSilver) ? 1.16f : 1.24f);
}

// ============================================================================
// VintageHardwareSwitch (Real Blender 4.3 Cycles OptiX Ray-Traced 3D Button Sprites!)
// ============================================================================
void VintageHardwareSwitch::paint(juce::Graphics& g)
{
    auto b = getLocalBounds().toFloat().reduced(0.8f);
    const bool isOn = stateGetter ? stateGetter() : false;
    using Spr = ArturiaButtonSprites;

    if (style == RockerMoog)
    {
        auto lbl = b.removeFromBottom(11.0f);
        g.setColour(textCol.withAlpha(0.88f));
        g.setFont(juce::FontOptions(7.5f, juce::Font::bold));
        g.drawText(labelText, lbl, juce::Justification::centred);

        auto dst = b.reduced(1.5f, 0.5f);
        Spr::draw(g, dst, Spr::matchRocker(bodyCol, isOn), hovered);
        return;
    }

    if (style == ToggleMetal)
    {
        auto lbl = b.removeFromBottom(12.0f);
        g.setColour(textCol.withAlpha(0.92f));
        g.setFont(juce::FontOptions(8.2f, juce::Font::bold));
        g.drawText(labelText, lbl, juce::Justification::centred);

        auto toggleZone = b.withTrimmedRight(10.0f);
        const float side = std::min(toggleZone.getWidth(), toggleZone.getHeight());
        auto dst = toggleZone.withSizeKeepingCentre(side * 0.85f, side * 1.08f);
        Spr::draw(g, dst, isOn ? Spr::ToggleUp : Spr::ToggleDown, hovered);
        drawHardwareDomeLed(g, dst.getRight() + 4.0f, toggleZone.getCentreY(), 2.8f, ledCol, isOn);
        return;
    }

    if (style == ProphetButton)
    {
        auto lbl = b.removeFromBottom(10.5f);
        auto ledZone = b.removeFromTop(10.0f);
        drawHardwareDomeLed(g, ledZone.getCentreX(), ledZone.getCentreY() + 0.5f, 2.5f, ledCol, isOn);

        const float capSide = std::min(25.0f, std::min(b.getWidth() - 1.0f, b.getHeight() - 0.5f));
        auto dst = juce::Rectangle<float>(b.getCentreX() - capSide * 0.5f, b.getCentreY() - capSide * 0.5f, capSide, capSide);
        Spr::draw(g, dst, Spr::matchProphet(bodyCol, pressed || isOn), hovered);

        g.setColour(textCol.withAlpha(0.92f));
        g.setFont(juce::FontOptions(6.9f, juce::Font::bold));
        g.drawText(labelText, lbl, juce::Justification::centred, false);
        return;
    }

    if (style == JupiterChiclet)
    {
        auto lbl = b.removeFromBottom(10.5f);
        auto ledZone = b.removeFromTop(7.5f);
        drawHardwareDomeLed(g, ledZone.getCentreX(), ledZone.getCentreY(), 2.1f, ledCol, isOn);

        const float capW = std::min(25.0f, b.getWidth() - 0.5f);
        const float capH = std::min(35.0f, b.getHeight() - 0.5f);
        auto dst = juce::Rectangle<float>(b.getCentreX() - capW * 0.5f, b.getCentreY() - capH * 0.5f, capW, capH);
        Spr::draw(g, dst, Spr::matchJupiter(bodyCol, isOn), hovered, isOn, bodyCol.brighter(0.25f));

        g.setColour(textCol.withAlpha(0.92f));
        g.setFont(juce::FontOptions(6.6f, juce::Font::bold));
        g.drawText(labelText, lbl, juce::Justification::centred, false);
        return;
    }

    if (style == Cs80ToneButton)
    {
        auto dst = b.reduced(0.4f);
        Spr::draw(g, dst, Spr::matchCs80(bodyCol, isOn), hovered, isOn, bodyCol.interpolatedWith(juce::Colour(0xFFFFF0B8), 0.35f));

        auto topFace = dst.reduced(dst.getWidth() * 0.10f, dst.getHeight() * 0.14f).translated(0.0f, -1.0f);
        const bool darkInk = (bodyCol.getBrightness() > 0.46f || isOn);
        g.setFont(juce::FontOptions(6.5f, juce::Font::bold));
        g.setColour((darkInk ? juce::Colours::white : juce::Colours::black).withAlpha(0.26f));
        g.drawText(labelText, topFace.translated(0.0f, 0.7f), juce::Justification::centred, false);
        g.setColour(darkInk ? juce::Colour(0xFF151310) : juce::Colour(0xFFF6F4EE));
        g.drawText(labelText, topFace, juce::Justification::centred, false);
        return;
    }

    if (style == ButtonTB303)
    {
        auto lbl = b.removeFromBottom(12.0f);
        auto ledRow = b.removeFromTop(12.0f);
        drawHardwareDomeLed(g, ledRow.getCentreX(), ledRow.getCentreY(), 3.2f, ledCol, isOn);

        auto dst = b.reduced(2.4f, 1.4f);
        Spr::draw(g, dst, (pressed || isOn) ? Spr::Tb303On : Spr::Tb303Off, hovered);

        g.setColour(textCol);
        g.setFont(juce::FontOptions(7.0f, juce::Font::bold));
        g.drawText(labelText, lbl, juce::Justification::centred, false);
        return;
    }

    if (style == ButtonSH101)
    {
        auto lbl = b.removeFromBottom(11.0f);
        auto ledRow = b.removeFromTop(9.5f);
        auto ledBox = juce::Rectangle<float>(ledRow.getCentreX() - 6.5f, ledRow.getCentreY() - 2.2f, 13.0f, 4.4f);
        g.setColour(juce::Colour(0xFF0A0B0D));
        g.fillRoundedRectangle(ledBox.expanded(1.2f), 1.4f);
        if (isOn)
        {
            juce::ColourGradient lg(ledCol.brighter(0.55f), ledBox.getCentreX(), ledBox.getCentreY(),
                                    ledCol.withAlpha(0.0f), ledBox.getX() - 3.5f, ledBox.getY() - 3.5f, true);
            g.setGradientFill(lg);
            g.fillRect(ledBox.expanded(3.5f));
            juce::ColourGradient barG(juce::Colours::white.interpolatedWith(ledCol, 0.35f), ledBox.getTopLeft(),
                                      ledCol.darker(0.15f), ledBox.getBottomLeft(), false);
            g.setGradientFill(barG);
            g.fillRoundedRectangle(ledBox, 0.9f);
        }
        else
        {
            juce::ColourGradient offL(juce::Colour(0xFF562522), ledBox.getTopLeft(),
                                      juce::Colour(0xFF28100F), ledBox.getBottomLeft(), false);
            g.setGradientFill(offL);
            g.fillRoundedRectangle(ledBox, 0.9f);
        }

        auto dst = b.reduced(2.0f, 1.0f);
        Spr::draw(g, dst, (pressed || isOn) ? Spr::Sh101On : Spr::Sh101Off, hovered);

        g.setColour(textCol.withAlpha(0.92f));
        g.setFont(juce::FontOptions(6.5f, juce::Font::bold));
        g.drawText(labelText, lbl, juce::Justification::centred, false);
        return;
    }

    if (style == SlideSH101)
    {
        auto lbl = b.removeFromBottom(11.0f);
        auto dst = juce::Rectangle<float>(b.getCentreX() - 8.5f, b.getY() + 2.0f, 17.0f, std::max(26.0f, b.getHeight() - 4.0f));
        Spr::draw(g, dst, isOn ? Spr::SlideUp : Spr::SlideDown, hovered);

        g.setColour(textCol.withAlpha(0.88f));
        g.setFont(juce::FontOptions(6.2f, juce::Font::bold));
        g.drawText(labelText, lbl, juce::Justification::centred, false);
        return;
    }

    if (style == ButtonDx7Membrane)
    {
        auto dst = b.reduced(0.6f, 1.2f);
        Spr::drawTinted(g, dst, (pressed || isOn) ? Spr::Dx7On : Spr::Dx7Off,
                        isOn ? bodyCol.brighter(0.16f) : bodyCol, hovered);

        // Iconic Yamaha DX7 crisp silkscreen white inner frame
        g.setColour(isOn ? juce::Colours::white.withAlpha(0.92f) : juce::Colours::white.withAlpha(0.45f));
        g.drawRoundedRectangle(dst.reduced(3.2f, 2.8f), 1.6f, isOn ? 1.25f : 0.8f);

        const bool darkInk = (bodyCol.getBrightness() > 0.50f);
        g.setColour(darkInk ? juce::Colour(0xFF121616) : juce::Colour(0xFFF6F8FA));
        g.setFont(juce::FontOptions(7.2f, juce::Font::bold));
        g.drawText(labelText, dst.reduced(2.0f), juce::Justification::centred, false);
        return;
    }

    if (style == ButtonOrkRed)
    {
        auto lbl = b.removeFromBottom(11.0f);
        const float side = std::min(24.0f, std::min(b.getWidth() - 1.5f, b.getHeight() - 0.5f));
        auto dst = juce::Rectangle<float>(b.getCentreX() - side * 0.5f, b.getCentreY() - side * 0.5f, side, side);
        Spr::draw(g, dst, isOn ? Spr::OrkRedOn : Spr::OrkRedOff, hovered, isOn, juce::Colour(0xFFFF3A24));

        g.setColour(textCol.withAlpha(0.88f));
        g.setFont(juce::FontOptions(6.3f, juce::Font::bold));
        g.drawText(labelText, lbl, juce::Justification::centred, false);
        return;
    }

    if (style == ButtonRoundLed)
    {
        auto lbl = b.removeFromTop(10.5f);
        g.setColour(juce::Colour(0xFFC8D2DE).withAlpha(0.88f));
        g.setFont(juce::FontOptions(6.4f, juce::Font::bold));
        g.drawText(labelText, lbl, juce::Justification::centred, false);

        const float diam = std::min(22.5f, std::min(b.getWidth() - 1.5f, b.getHeight() - 0.5f));
        auto dst = juce::Rectangle<float>(b.getCentreX() - diam * 0.5f, b.getCentreY() - diam * 0.5f, diam, diam);
        Spr::draw(g, dst, Spr::matchM1Round(ledCol, isOn), hovered, isOn, ledCol);
        return;
    }

    if (style == ButtonCursorM1 || style == ButtonPillVL1)
    {
        auto lbl = b.removeFromTop(style == ButtonCursorM1 ? 10.5f : 9.5f);
        g.setColour(isOn ? ledCol.brighter(0.22f) : (style == ButtonCursorM1 ? juce::Colour(0xFFC4CEDB) : textCol).withAlpha(0.86f));
        g.setFont(juce::FontOptions(style == ButtonCursorM1 ? 7.5f : 6.1f, juce::Font::bold));
        g.drawText(labelText, lbl, juce::Justification::centred, false);

        auto dst = b.reduced(0.6f, 1.2f);
        if (dst.getHeight() > 14.5f) dst = dst.withSizeKeepingCentre(dst.getWidth(), 14.5f);
        Spr::draw(g, dst, (pressed || isOn) ? Spr::PillOn : Spr::PillOff, hovered);

        if (isOn)
        {
            g.setColour(ledCol.withAlpha(0.45f));
            g.fillRoundedRectangle(dst.getX() + 4.0f, dst.getCentreY() - 2.2f, std::max(3.0f, dst.getWidth() - 8.0f), 3.6f, 1.4f);
            g.setColour(ledCol.brighter(0.35f));
            g.fillRoundedRectangle(dst.getX() + 5.0f, dst.getCentreY() - 1.4f, std::max(2.0f, dst.getWidth() - 10.0f), 1.9f, 0.9f);
        }
        return;
    }

    if (style == ButtonPpgWhite)
    {
        auto dst = b.reduced(0.5f);
        Spr::draw(g, dst, isOn ? Spr::PpgCyanOn : Spr::PpgIvoryOff, hovered, isOn, juce::Colour(0xFF42BFFF));

        auto topFace = dst.reduced(dst.getWidth() * 0.12f, dst.getHeight() * 0.14f).translated(0.0f, -1.2f);
        g.setColour(isOn ? juce::Colour(0xFF051C52) : juce::Colour(0xFF1A202C));
        g.setFont(juce::FontOptions(std::min(8.2f, topFace.getHeight() * 0.56f), juce::Font::bold));
        g.drawText(labelText, topFace, juce::Justification::centred, false);
        return;
    }

    // ChicletRoland: Wide Blender 4.3 Cycles molded cream/dark hardware switch + embedded 3D glass dome LED!
    const bool isLightCap = (bodyCol.getBrightness() > 0.48f);
    const auto sprId = isLightCap ? ((pressed || isOn) ? Spr::WideCreamOn : Spr::WideCreamOff)
                                  : ((pressed || isOn) ? Spr::WideDarkOn  : Spr::WideDarkOff);
    Spr::drawWide3Slice(g, b, sprId, hovered);

    auto topFace = b.reduced(b.getWidth() * 0.08f, b.getHeight() * 0.16f).translated(0.0f, -1.0f);
    drawHardwareDomeLed(g, topFace.getX() + 7.5f, topFace.getCentreY(), 2.9f, ledCol, isOn);

    juce::Colour ink = isLightCap ? juce::Colour(0xFF14161A) : juce::Colour(0xFFF6F8FA);
    g.setColour(ink);
    g.setFont(juce::FontOptions(8.7f, juce::Font::bold));
    g.drawText(labelText, topFace.withTrimmedLeft(13.0f), juce::Justification::centred);
}

// ============================================================================
// ExpressiveRibbonStrip (Yamaha CS-80 / Solstice 80 Conductive Ribbon Controller!)
// ============================================================================
void ExpressiveRibbonStrip::paint(juce::Graphics& g)
{
    auto b = getLocalBounds().toFloat().reduced(2.0f);
    // Machined satin-black aluminum housing trough
    g.setColour(juce::Colour(0xFF08090B));
    g.fillRoundedRectangle(b, 4.0f);
    g.setColour(juce::Colour(0xFF4A4640));
    g.drawRoundedRectangle(b, 4.0f, 1.2f);

    // Left & Right brushed chrome end-clamp brackets with bolts
    auto clampL = b.removeFromLeft(22.0f).reduced(2.0f, 3.0f);
    auto clampR = b.removeFromRight(22.0f).reduced(2.0f, 3.0f);
    for (auto cl : { clampL, clampR })
    {
        juce::ColourGradient cg(juce::Colour(0xFFD0D6DE), cl.getTopLeft(), juce::Colour(0xFF5D646F), cl.getBottomLeft(), false);
        g.setGradientFill(cg);
        g.fillRoundedRectangle(cl, 2.5f);
        g.setColour(juce::Colour(0xFF1D2025));
        g.fillEllipse(cl.getCentreX() - 2.5f, cl.getCentreY() - 2.5f, 5.0f, 5.0f);
    }

    // Textured matte-graphite conductive ribbon membrane
    auto track = b.reduced(4.0f, 6.0f);
    juce::ColourGradient tg(juce::Colour(0xFF2B282A), track.getTopLeft(),
                            juce::Colour(0xFF141315), track.getBottomLeft(), false);
    g.setGradientFill(tg);
    g.fillRoundedRectangle(track, 2.0f);

    // Tactile horizontal micro-grooves across ribbon surface
    g.setColour(juce::Colours::white.withAlpha(0.05f));
    for (float y = track.getY() + 2.0f; y < track.getBottom() - 1.0f; y += 3.0f)
        g.drawHorizontalLine(static_cast<int>(y), track.getX() + 2.0f, track.getRight() - 2.0f);

    // Precision semitone / octave graduation ruler
    for (int i = 1; i < 24; ++i)
    {
        float x = track.getX() + (static_cast<float>(i) / 24.0f) * track.getWidth();
        bool center = (i == 12);
        bool oct    = (i == 6 || i == 18);
        float hh    = center ? track.getHeight() : (oct ? track.getHeight() * 0.65f : track.getHeight() * 0.30f);
        g.setColour(center ? juce::Colour(0xFFF2A42E).withAlpha(0.75f) : juce::Colours::white.withAlpha(oct ? 0.32f : 0.16f));
        g.drawVerticalLine(static_cast<int>(x), track.getCentreY() - hh * 0.5f, track.getCentreY() + hh * 0.5f);
    }

    // Glowing amber position beam
    float indX = track.getX() + touchNorm * track.getWidth();
    juce::Colour glow = touching ? juce::Colour(0xFFFFC14D) : juce::Colour(0xFFF2A42E).withAlpha(0.55f);
    juce::ColourGradient beam(glow.withAlpha(touching ? 0.55f : 0.22f), indX, track.getCentreY(),
                              glow.withAlpha(0.0f), indX + 26.0f, track.getCentreY(), true);
    g.setGradientFill(beam);
    g.fillRect(indX - 26.0f, track.getY(), 52.0f, track.getHeight());
    g.setColour(glow);
    g.fillRect(indX - 1.8f, track.getY() + 1.0f, 3.6f, track.getHeight() - 2.0f);

    g.setColour(juce::Colour(0xFFE6DEC8).withAlpha(0.62f));
    g.setFont(juce::FontOptions(9.0f, juce::Font::bold));
    g.drawText("TOUCH RIBBON CONTROLLER  (SLIDE FOR EXPRESSIVE PITCH GLIDE)", track, juce::Justification::centred);
}

// ============================================================================
// ChimeraAnatomyCRT — Larus Signature Photorealistic Sculpted Studio Lips
// Ultra-lightweight (<0.15ms active, 0% CPU when idle — zero SpinLock, zero
// constant refresh!) living lip-sync driven by CHIMERA's real vocal physics!
// ============================================================================
void ChimeraAnatomyCRT::rebuildBgCache()
{
    const int w = getWidth(), h = getHeight();
    if (w <= 8 || h <= 8) return;

    bgCache = juce::Image(juce::Image::RGB, w, h, true, juce::SoftwareImageType());
    juce::Graphics g(bgCache);
    auto b = juce::Rectangle<float>(0.0f, 0.0f, static_cast<float>(w), static_cast<float>(h)).reduced(2.0f);

    // 1. Machined Obsidian-Rosewood Recessed Studio Display Frame
    g.setColour(juce::Colour(0xFF0A070B));
    g.fillRoundedRectangle(b, 7.0f);

    auto stage = b.reduced(4.0f);
    // Warm overhead velvet-studio spotlight fading into deep obsidian-plum corners
    juce::ColourGradient velvet(juce::Colour(0xFF281922), stage.getCentreX(), stage.getCentreY() - stage.getHeight() * 0.06f,
                                juce::Colour(0xFF0A0609), stage.getX(), stage.getBottom(), true);
    velvet.addColour(0.42, juce::Colour(0xFF1A1017));
    velvet.addColour(0.78, juce::Colour(0xFF0F090D));
    g.setGradientFill(velvet);
    g.fillRoundedRectangle(stage, 5.0f);

    // Subtle analog laboratory calibration scale ticks along left & right edges
    g.setColour(juce::Colour(0xFFF2B654).withAlpha(0.11f));
    for (int i = 1; i < 8; ++i)
    {
        float y = stage.getY() + 20.0f + (stage.getHeight() - 40.0f) * (static_cast<float>(i) / 8.0f);
        float len = (i == 4) ? 10.0f : 5.5f;
        g.drawHorizontalLine(static_cast<int>(y), stage.getX() + 6.0f, stage.getX() + 6.0f + len);
        g.drawHorizontalLine(static_cast<int>(y), stage.getRight() - 6.0f - len, stage.getRight() - 6.0f);
    }

    // Subtle soft studio-glass overhead reflection + inner recessed bezel shadow
    juce::ColourGradient topGlare(juce::Colours::white.withAlpha(0.06f), stage.getTopLeft(),
                                  juce::Colours::transparentBlack, juce::Point<float>(stage.getX(), stage.getY() + 26.0f), false);
    g.setGradientFill(topGlare);
    g.fillRoundedRectangle(stage.withHeight(26.0f), 5.0f);

    g.setColour(juce::Colours::black.withAlpha(0.55f));
    g.drawRoundedRectangle(stage.reduced(0.5f), 5.0f, 1.5f);
    g.setColour(juce::Colour(0xFF5A404D));
    g.drawRoundedRectangle(b, 7.0f, 1.3f);
}

void ChimeraAnatomyCRT::refreshFrame(bool forceRepaint)
{
    // 100% LOCK-FREE read from audio thread's double-buffered lip telemetry (ZERO SpinLock contention!)
    lipState = engine.getChimeraVocal().getLipStateLockFree();

    const int mode = apvts.getRawParameterValue(ParamID::oscAWt)
        ? juce::jlimit(0, 4, static_cast<int>(std::round(apvts.getRawParameterValue(ParamID::oscAWt)->load()))) : 0;

    float tgtOpen   = 0.30f;
    float tgtSpread = 0.55f;
    float tgtProt   = 0.25f;
    float tgtTX     = 0.45f;
    float tgtTY     = 0.38f;
    float tgtEnergy = 0.0f;
    float tgtVoice  = 0.0f;

    if (lipState.active_voices > 0 || lipState.gate > 0.02f || lipState.out_rms > 0.002f)
    {
        // Live real-time physics from CHIMERA (Play / Sing / Speak / Beatbox / Creatures)!
        // Combine lip_ap (captures B/P/M bilabial closures!) with jaw_open for natural lip-sync!
        const float apNorm = std::clamp((lipState.lip_ap + 0.05f) / 1.75f, 0.0f, 1.0f);
        tgtOpen   = std::clamp(apNorm * 0.72f + lipState.jaw_open * 0.34f, 0.0f, 1.0f);
        if (lipState.lip_ap <= 0.06f) tgtOpen *= 0.12f; // Crisp bilabial seal on B / P / M!
        tgtSpread = std::clamp(lipState.lip_width, 0.0f, 1.0f);
        tgtProt   = std::clamp((lipState.lip_prot + 0.2f) / 1.5f, 0.0f, 1.0f);
        tgtTX     = std::clamp(lipState.tongue_x, 0.0f, 1.0f);
        tgtTY     = std::clamp(lipState.tongue_y, 0.0f, 1.0f);
        tgtEnergy = std::clamp(lipState.out_rms * 3.4f, 0.0f, 1.0f);
        tgtVoice  = std::clamp(lipState.voicing, 0.0f, 1.0f);
    }
    else
    {
        // At rest: smoothly preview user's current vowel/jaw/lip knobs (zero flicker, immediate response!)
        const float jawK = apvts.getRawParameterValue(ParamID::oscADetune)  ? apvts.getRawParameterValue(ParamID::oscADetune)->load()  : 0.48f;
        const float rndK = apvts.getRawParameterValue(ParamID::oscABlend)   ? apvts.getRawParameterValue(ParamID::oscABlend)->load()   : 0.25f;
        const float txK  = apvts.getRawParameterValue(ParamID::oscAWtPos)   ? apvts.getRawParameterValue(ParamID::oscAWtPos)->load()   : 0.44f;
        const float tyK  = apvts.getRawParameterValue(ParamID::oscAWarpAmt) ? apvts.getRawParameterValue(ParamID::oscAWarpAmt)->load() : 0.38f;
        tgtOpen   = std::clamp(jawK * 0.88f, 0.05f, 0.95f);
        tgtSpread = std::clamp(1.0f - rndK, 0.05f, 0.98f);
        tgtProt   = std::clamp(rndK, 0.0f, 1.0f);
        tgtTX     = std::clamp(txK, 0.0f, 1.0f);
        tgtTY     = std::clamp(tyK, 0.0f, 1.0f);
    }

    const float alpha = dragging ? 0.58f : 0.36f;
    const float prevOpen = smOpen, prevSpread = smSpread, prevProt = smProt;
    const float prevTX = smTongueX, prevTY = smTongueY, prevEn = smEnergy;

    smOpen    += (tgtOpen   - smOpen)    * alpha;
    smSpread  += (tgtSpread - smSpread)  * alpha;
    smProt    += (tgtProt   - smProt)    * alpha;
    smTongueX += (tgtTX     - smTongueX) * alpha;
    smTongueY += (tgtTY     - smTongueY) * alpha;
    smEnergy  += (tgtEnergy - smEnergy)  * 0.42f;
    smVoicing += (tgtVoice  - smVoicing) * 0.42f;
    if (smEnergy < 0.0015f) smEnergy = 0.0f;

    juce::String curLabel = juce::String::fromUTF8(reinterpret_cast<const char*>(lipState.active_label)).trim();
    const int f0Bucket = static_cast<int>(std::round(lipState.f0_hz));

    const bool moved = (std::abs(smOpen - prevOpen)     > 0.0015f)
                    || (std::abs(smSpread - prevSpread) > 0.0015f)
                    || (std::abs(smProt - prevProt)     > 0.0020f)
                    || (std::abs(smTongueX - prevTX)    > 0.0025f)
                    || (std::abs(smTongueY - prevTY)    > 0.0025f)
                    || (std::abs(smEnergy - prevEn)     > 0.0020f)
                    || (smEnergy > 0.002f)
                    || (mode != lastMode)
                    || (lipState.active_voices != lastVoices)
                    || (f0Bucket != lastF0Bucket)
                    || (curLabel != lastLabel);

    if (smEnergy > 0.002f)
        wavePhase = std::fmod(wavePhase + 0.22f, juce::MathConstants<float>::twoPi);

    if (moved || forceRepaint)
    {
        lastMode     = mode;
        lastVoices   = lipState.active_voices;
        lastF0Bucket = f0Bucket;
        lastLabel    = curLabel;
        repaint();
    }
}

void ChimeraAnatomyCRT::applyDrag(juce::Point<float> pt)
{
    auto stage = getLocalBounds().toFloat().reduced(16.0f, 22.0f);
    const float nx = juce::jlimit(0.0f, 1.0f, (pt.x - stage.getX()) / std::max(1.0f, stage.getWidth()));
    const float ny = juce::jlimit(0.0f, 1.0f, (pt.y - stage.getY()) / std::max(1.0f, stage.getHeight()));

    // Horizontal drag: Left = pursed OO (round + back), Right = wide EE (spread + front)
    // Vertical drag:   Up = closed mouth (high vowel),   Down = wide open AH (open jaw)
    if (auto* pJaw = apvts.getParameter(ParamID::oscADetune))  pJaw->setValueNotifyingHost(ny);
    if (auto* pRnd = apvts.getParameter(ParamID::oscABlend))   pRnd->setValueNotifyingHost(1.0f - nx);
    if (auto* pTX  = apvts.getParameter(ParamID::oscAWtPos))   pTX->setValueNotifyingHost(nx);
    if (auto* pTY  = apvts.getParameter(ParamID::oscAWarpAmt)) pTY->setValueNotifyingHost(1.0f - ny * 0.85f);

    if (auto* mp = apvts.getParameter(ParamID::oscAWt))
    {
        if (static_cast<int>(std::round(apvts.getRawParameterValue(ParamID::oscAWt)->load())) == 4)
            mp->setValueNotifyingHost(mp->convertTo0to1(0.0f));
    }
    refreshFrame(true);
}

void ChimeraAnatomyCRT::paint(juce::Graphics& g)
{
    if (bgCache.isNull() || bgCache.getWidth() != getWidth() || bgCache.getHeight() != getHeight())
        rebuildBgCache();
    if (!bgCache.isNull())
        g.drawImageAt(bgCache, 0, 0);

    auto stage = getLocalBounds().toFloat().reduced(6.0f);
    const float cx = stage.getCentreX();
    const float cy = stage.getCentreY() + 2.0f;

    const juce::Colour coral (0xFFFF5C72);
    const juce::Colour gold  (0xFFF2B654);
    const juce::Colour ivory (0xFFF6EFEA);

    const int mode = apvts.getRawParameterValue(ParamID::oscAWt)
        ? juce::jlimit(0, 4, static_cast<int>(std::round(apvts.getRawParameterValue(ParamID::oscAWt)->load()))) : 0;

    if (mode == 4 || lipState.is_creature != 0)
    {
        // Creatures Mode: Sleek Sculpted Bio-Acoustic Syrinx Iris (ultra-lightweight!)
        const float maxR = std::min(stage.getWidth(), stage.getHeight()) * 0.34f;
        const float pulse = maxR * (0.62f + 0.35f * smEnergy);

        juce::ColourGradient halo(gold.withAlpha(0.24f + 0.32f * smEnergy), cx, cy,
                                  juce::Colours::transparentBlack, cx + maxR * 1.35f, cy, true);
        g.setGradientFill(halo);
        g.fillEllipse(cx - maxR * 1.35f, cy - maxR * 1.35f, maxR * 2.7f, maxR * 2.7f);

        for (int r = 0; r < 3; ++r)
        {
            float rr = pulse * (0.58f + static_cast<float>(r) * 0.24f);
            g.setColour((r == 1 ? coral : gold).withAlpha(0.28f + 0.45f * smEnergy - static_cast<float>(r) * 0.08f));
            g.drawEllipse(cx - rr, cy - rr, rr * 2.0f, rr * 2.0f, r == 0 ? 2.0f : 1.2f);
        }
        // Organic syrinx membrane waveform across center
        juce::Path wave;
        const float span = maxR * 1.7f;
        for (int i = 0; i <= 36; ++i)
        {
            float u = static_cast<float>(i) / 36.0f;
            float env = std::sin(u * juce::MathConstants<float>::pi);
            float wx = cx - span * 0.5f + u * span;
            float wy = cy + std::sin(u * 14.0f + wavePhase * 2.0f) * env * (6.0f + smEnergy * maxR * 0.55f);
            if (i == 0) wave.startNewSubPath(wx, wy); else wave.lineTo(wx, wy);
        }
        g.setColour(gold.brighter(0.35f).withAlpha(0.90f));
        g.strokePath(wave, juce::PathStrokeType(2.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }
    else
    {
        // ====================================================================
        // LARUS SIGNATURE PHOTOREALISTIC SCULPTED STUDIO LIPS (LIVE LIP-SYNC!)
        // ====================================================================
        const float minDim = std::min(stage.getWidth() * 0.56f, stage.getHeight() * 0.88f);
        const float halfW  = minDim * (0.46f + 0.28f * smSpread - 0.11f * smProt);
        const float gapH   = minDim * (0.015f + 0.34f * std::pow(smOpen, 1.12f)) * (0.86f + 0.24f * (1.0f - smSpread * 0.35f));
        const float upThick = minDim * (0.145f + 0.045f * smProt) * (1.0f - 0.14f * smSpread);
        const float loThick = minDim * (0.195f + 0.055f * smProt) * (1.0f - 0.10f * smSpread);

        const float cornerY = cy + gapH * 0.04f - smSpread * minDim * 0.032f; // Subtle natural lift on EE smile
        const float leftX   = cx - halfW;
        const float rightX  = cx + halfW;
        const float inTopY  = cy - gapH * 0.44f;
        const float inBotY  = cy + gapH * 0.56f;
        const float bowDipY = inTopY - upThick * 0.78f;
        const float bowPkY  = inTopY - upThick * 1.12f;
        const float loBotY  = inBotY + loThick * 1.05f;

        // 1. Soft Studio-Lit Perioral Skin Vignette & Vocal Resonance Aura!
        {
            const float skinRx = halfW * 1.78f;
            const float skinRy = std::max(minDim * 0.68f, (loBotY - bowPkY) * 1.38f);
            juce::ColourGradient skinGlow(juce::Colour(0xFFE6BCA8).withAlpha(0.24f), cx, cy - minDim * 0.06f,
                                          juce::Colours::transparentBlack, cx + skinRx, cy, true);
            skinGlow.addColour(0.45, juce::Colour(0xFFC48B7B).withAlpha(0.12f));
            skinGlow.addColour(0.78, juce::Colour(0xFF5A333A).withAlpha(0.04f));
            g.setGradientFill(skinGlow);
            g.fillEllipse(cx - skinRx, cy - skinRy, skinRx * 2.0f, skinRy * 2.0f);

            // Soft warm vocal luminescence halo when singing/speaking!
            if (smEnergy > 0.01f)
            {
                const float auraR = halfW * (1.25f + 0.35f * smEnergy);
                juce::ColourGradient aura(coral.interpolatedWith(gold, smVoicing * 0.5f).withAlpha(0.28f * smEnergy), cx, cy,
                                          juce::Colours::transparentBlack, cx + auraR, cy, true);
                g.setGradientFill(aura);
                g.fillEllipse(cx - auraR, cy - auraR * 0.72f, auraR * 2.0f, auraR * 1.44f);
            }

            // Soft Diffused Philtrum Dimple (100% feathered gradients — zero stiff lines!)
            const float philTop = bowDipY - minDim * 0.22f;
            const float philW   = halfW * 0.11f;
            juce::ColourGradient philSh(juce::Colours::black.withAlpha(0.24f), cx, bowDipY - 2.0f,
                                        juce::Colours::transparentBlack, cx, philTop, false);
            g.setGradientFill(philSh);
            g.fillEllipse(cx - philW, philTop, philW * 2.0f, bowDipY - philTop);

            juce::ColourGradient philRidgeL(juce::Colour(0xFFFFE4D6).withAlpha(0.10f), cx - philW * 1.1f, bowPkY - minDim * 0.07f,
                                            juce::Colours::transparentBlack, cx - philW * 2.4f, bowPkY - minDim * 0.07f, true);
            g.setGradientFill(philRidgeL);
            g.fillEllipse(cx - philW * 2.2f, philTop + 4.0f, philW * 1.8f, bowPkY - philTop);
            juce::ColourGradient philRidgeR(juce::Colour(0xFFFFE4D6).withAlpha(0.10f), cx + philW * 1.1f, bowPkY - minDim * 0.07f,
                                            juce::Colours::transparentBlack, cx + philW * 2.4f, bowPkY - minDim * 0.07f, true);
            g.setGradientFill(philRidgeR);
            g.fillEllipse(cx + philW * 0.4f, philTop + 4.0f, philW * 1.8f, bowPkY - philTop);

            // Soft Grounded Mentolabial Shadow right beneath Lower Lip contour!
            juce::ColourGradient chinSh(juce::Colours::black.withAlpha(0.42f), cx, loBotY - 1.0f,
                                        juce::Colours::transparentBlack, cx, loBotY + minDim * 0.16f, false);
            g.setGradientFill(chinSh);
            g.fillEllipse(cx - halfW * 0.64f, loBotY - 5.0f, halfW * 1.28f, minDim * 0.18f);

            juce::ColourGradient chinHi(juce::Colour(0xFFFFE2D4).withAlpha(0.09f), cx, loBotY + minDim * 0.16f,
                                        juce::Colours::transparentBlack, cx + halfW * 0.52f, loBotY + minDim * 0.16f, true);
            g.setGradientFill(chinHi);
            g.fillEllipse(cx - halfW * 0.48f, loBotY + minDim * 0.09f, halfW * 0.96f, minDim * 0.14f);
        }

        // 2. Build Exact Anatomical Cubic Bezier Lip Contours (Inner Opening, Upper Lip, Lower Lip!)
        juce::Path mouthCavity;
        mouthCavity.startNewSubPath(leftX + halfW * 0.06f, cornerY);
        mouthCavity.cubicTo(cx - halfW * 0.52f, inTopY + gapH * 0.06f,
                            cx - halfW * 0.18f, inTopY,
                            cx,                 inTopY + upThick * 0.10f); // Subtle central tubercle dip
        mouthCavity.cubicTo(cx + halfW * 0.18f, inTopY,
                            cx + halfW * 0.52f, inTopY + gapH * 0.06f,
                            rightX - halfW * 0.06f, cornerY);
        mouthCavity.cubicTo(cx + halfW * 0.55f, inBotY - gapH * 0.02f,
                            cx + halfW * 0.24f, inBotY,
                            cx,                 inBotY);
        mouthCavity.cubicTo(cx - halfW * 0.24f, inBotY,
                            cx - halfW * 0.55f, inBotY - gapH * 0.02f,
                            leftX + halfW * 0.06f, cornerY);
        mouthCavity.closeSubPath();

        // Upper Lip Silhouette (Cupid's Bow M-Arch + Graceful Taper to Commissures)
        juce::Path upperLip;
        upperLip.startNewSubPath(leftX, cornerY);
        upperLip.cubicTo(cx - halfW * 0.62f, cornerY - upThick * 0.42f,
                         cx - halfW * 0.36f, bowPkY,
                         cx - halfW * 0.19f, bowPkY);
        upperLip.cubicTo(cx - halfW * 0.09f, bowPkY,
                         cx - halfW * 0.05f, bowDipY,
                         cx,                 bowDipY);
        upperLip.cubicTo(cx + halfW * 0.05f, bowDipY,
                         cx + halfW * 0.09f, bowPkY,
                         cx + halfW * 0.19f, bowPkY);
        upperLip.cubicTo(cx + halfW * 0.36f, bowPkY,
                         cx + halfW * 0.62f, cornerY - upThick * 0.42f,
                         rightX,             cornerY);
        // Inner upper lip margin back to left corner
        upperLip.cubicTo(cx + halfW * 0.52f, inTopY + gapH * 0.05f,
                         cx + halfW * 0.18f, inTopY - 0.5f,
                         cx,                 inTopY + upThick * 0.12f);
        upperLip.cubicTo(cx - halfW * 0.18f, inTopY - 0.5f,
                         cx - halfW * 0.52f, inTopY + gapH * 0.05f,
                         leftX,              cornerY);
        upperLip.closeSubPath();

        // Lower Lip Silhouette (Plush Full Central Pillow Cushion)
        juce::Path lowerLip;
        lowerLip.startNewSubPath(leftX, cornerY);
        lowerLip.cubicTo(cx - halfW * 0.54f, inBotY - gapH * 0.02f,
                         cx - halfW * 0.24f, inBotY,
                         cx,                 inBotY);
        lowerLip.cubicTo(cx + halfW * 0.24f, inBotY,
                         cx + halfW * 0.54f, inBotY - gapH * 0.02f,
                         rightX,             cornerY);
        lowerLip.cubicTo(cx + halfW * 0.72f, cornerY + loThick * 0.68f,
                         cx + halfW * 0.42f, loBotY,
                         cx,                 loBotY);
        lowerLip.cubicTo(cx - halfW * 0.42f, loBotY,
                         cx - halfW * 0.72f, cornerY + loThick * 0.68f,
                         leftX,              cornerY);
        lowerLip.closeSubPath();

        // 3. Living Mouth Interior: Deep Oral Cavity, Recessed Ivory Teeth & Sculpted Tongue!
        if (gapH > 1.8f)
        {
            juce::Graphics::ScopedSaveState ss(g);
            g.reduceClipRegion(mouthCavity);

            // Deep dark velvet oral cavity gradient
            juce::ColourGradient cavG(juce::Colour(0xFF1E070D), cx, inTopY,
                                      juce::Colour(0xFF070204), cx, cy + gapH * 0.10f, false);
            cavG.addColour(0.75, juce::Colour(0xFF16050A));
            g.setGradientFill(cavG);
            g.fillPath(mouthCavity);

            // Warm acoustic vocal glow deep inside the throat when sounding!
            if (smEnergy > 0.01f)
            {
                juce::ColourGradient throatGlow(gold.interpolatedWith(coral, 0.55f).withAlpha(0.42f * smEnergy), cx, cy + gapH * 0.06f,
                                                juce::Colours::transparentBlack, cx + halfW * 0.72f, cy, true);
                g.setGradientFill(throatGlow);
                g.fillPath(mouthCavity);
            }

            // Sculpted Tongue Cushion (rises with smTongueY, shifts subtly with smTongueX)
            const float tngX = cx + (smTongueX - 0.5f) * halfW * 0.26f;
            const float tngTop = inBotY - gapH * (0.28f + 0.34f * smTongueY);
            juce::ColourGradient tngG(juce::Colour(0xFF9E3B4B).withAlpha(0.85f), tngX, tngTop,
                                      juce::Colour(0xFF3E101A), tngX, inBotY + 8.0f, false);
            g.setGradientFill(tngG);
            g.fillEllipse(tngX - halfW * 0.62f, tngTop, halfW * 1.24f, gapH * 0.92f + 10.0f);
            // Subtle central tongue median groove shadow
            g.setColour(juce::Colours::black.withAlpha(0.22f));
            g.drawLine(tngX, tngTop + 3.0f, tngX, inBotY, 1.5f);

            // Natural Studio-Lit Recessed Upper Incisor Teeth Arch (organic curved edges + deep upper-lip shadow!)
            const float teethW = halfW * 1.04f;
            const float teethH = std::min(minDim * 0.132f, gapH * 0.48f + minDim * 0.042f);
            const float teethTop = inTopY - minDim * 0.018f;
            juce::Path upperTeeth;
            // Individually sculpted softly rounded incisors (2 central incisors slightly longer, natural curved arch!)
            static constexpr float kTLeft[6]  = { -0.50f, -0.34f, -0.175f,  0.00f,  0.175f,  0.34f };
            static constexpr float kTRight[6] = { -0.34f, -0.175f, 0.00f,   0.175f, 0.34f,   0.50f };
            static constexpr float kTLen[6]   = {  0.86f,  0.90f,  1.00f,   1.00f,  0.90f,   0.86f };
            for (int ti = 0; ti < 6; ++ti)
            {
                float x0 = cx + kTLeft[ti] * teethW + 0.5f;
                float x1 = cx + kTRight[ti] * teethW - 0.5f;
                float th = teethH * kTLen[ti];
                upperTeeth.addRoundedRectangle(x0, teethTop, std::max(2.0f, x1 - x0), th, 3.8f);
            }

            juce::ColourGradient toothG(juce::Colour(0xFF7B6B65), cx - teethW * 0.5f, teethTop + teethH * 0.5f,
                                        juce::Colour(0xFF7B6B65), cx + teethW * 0.5f, teethTop + teethH * 0.5f, false);
            toothG.addColour(0.20, juce::Colour(0xFFC4B6AC));
            toothG.addColour(0.50, juce::Colour(0xFFE7DDD3));
            toothG.addColour(0.80, juce::Colour(0xFFC4B6AC));
            g.setGradientFill(toothG);
            g.fillPath(upperTeeth);

            // Lower Teeth Edge (subtly visible in shadow on wide open AH)
            if (smOpen > 0.44f)
            {
                const float loToothW = halfW * 0.84f;
                const float loToothH = minDim * 0.072f;
                const float loToothY = inBotY - loToothH * 0.36f;
                juce::ColourGradient ltG(juce::Colour(0xFF6B5C57), cx - loToothW * 0.5f, loToothY,
                                         juce::Colour(0xFF6B5C57), cx + loToothW * 0.5f, loToothY, false);
                ltG.addColour(0.50, juce::Colour(0xFFB5A8A0));
                g.setGradientFill(ltG);
                g.fillRoundedRectangle(cx - loToothW * 0.5f, loToothY, loToothW, loToothH, 3.2f);
            }

            // Realistic Deep Cast Shadow from Upper Lip falling across top of mouth interior & teeth!
            juce::ColourGradient lipCast(juce::Colours::black.withAlpha(0.72f), cx, inTopY,
                                         juce::Colours::transparentBlack, cx, inTopY + std::max(10.0f, gapH * 0.46f), false);
            g.setGradientFill(lipCast);
            g.fillRect(stage.getX(), inTopY - 2.0f, stage.getWidth(), std::max(12.0f, gapH * 0.48f));
        }

        // 4. Sculpted 3D Upper Lip Fill, Volume Shading, Micro-Creases & Cupid's Bow Rim Sheen!
        {
            juce::ColourGradient upGrad(juce::Colour(0xFFD66A7C), cx, bowPkY,
                                        juce::Colour(0xFF561524), cx, inTopY + upThick * 0.16f, false);
            upGrad.addColour(0.32, juce::Colour(0xFFB33E54));
            upGrad.addColour(0.72, juce::Colour(0xFF852236));
            g.setGradientFill(upGrad);
            g.fillPath(upperLip);

            // Lateral corner shading (wraps cylindrical 3D volume softly toward both corners!)
            juce::Graphics::ScopedSaveState ss(g);
            g.reduceClipRegion(upperLip);

            juce::ColourGradient cornerShade(juce::Colour(0xFF3A0C16).withAlpha(0.62f), leftX, cornerY,
                                             juce::Colour(0xFF3A0C16).withAlpha(0.62f), rightX, cornerY, false);
            cornerShade.addColour(0.26, juce::Colours::transparentBlack);
            cornerShade.addColour(0.74, juce::Colours::transparentBlack);
            g.setGradientFill(cornerShade);
            g.fillPath(upperLip);

            // Plump central tubercle warm highlight pearl
            juce::ColourGradient tubHi(juce::Colour(0xFFFFB8C4).withAlpha(0.30f), cx, inTopY - upThick * 0.32f,
                                       juce::Colours::transparentBlack, cx + halfW * 0.24f, inTopY - upThick * 0.32f, true);
            g.setGradientFill(tubHi);
            g.fillEllipse(cx - halfW * 0.24f, inTopY - upThick * 0.56f, halfW * 0.48f, upThick * 0.52f);

            // Delicate organic vertical upper-lip micro-creases
            for (int i = -4; i <= 4; ++i)
            {
                float frac = static_cast<float>(i) * 0.15f;
                float lx = cx + frac * halfW;
                g.setColour(juce::Colour(0xFF3F0E19).withAlpha(0.16f));
                g.drawLine(lx, bowPkY + 3.0f, lx - frac * 5.0f, inTopY + 3.0f, 0.9f);
            }
        }

        // Soft feathered Cupid's bow vermilion rim sheen (tightly hugging the M-crest!)
        {
            juce::Path bowRim;
            bowRim.startNewSubPath(cx - halfW * 0.24f, bowPkY + 1.4f);
            bowRim.cubicTo(cx - halfW * 0.18f, bowPkY - 0.2f, cx - halfW * 0.07f, bowDipY + 0.6f, cx, bowDipY + 0.6f);
            bowRim.cubicTo(cx + halfW * 0.07f, bowDipY + 0.6f, cx + halfW * 0.18f, bowPkY - 0.2f, cx + halfW * 0.24f, bowPkY + 1.4f);
            g.setColour(juce::Colour(0xFFFFDCE2).withAlpha(0.32f));
            g.strokePath(bowRim, juce::PathStrokeType(2.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            g.setColour(juce::Colour(0xFFFFEDF0).withAlpha(0.38f));
            g.strokePath(bowRim, juce::PathStrokeType(0.9f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }

        // 5. Sculpted 3D Lower Lip Fill, Plush Cushion Volume, Micro-Creases & Studio Softbox Specular Sheen!
        {
            juce::ColourGradient loGrad(juce::Colour(0xFF6B1A2D), cx, inBotY,
                                        juce::Colour(0xFF691A2B), cx, loBotY, false);
            loGrad.addColour(0.28, juce::Colour(0xFFC84A60));
            loGrad.addColour(0.56, juce::Colour(0xFFDF6478)); // Brightest plush studio-lit cushion!
            loGrad.addColour(0.84, juce::Colour(0xFF9C2C42));
            g.setGradientFill(loGrad);
            g.fillPath(lowerLip);

            juce::Graphics::ScopedSaveState ss(g);
            g.reduceClipRegion(lowerLip);

            // Cylindrical corner falloff shadow
            juce::ColourGradient cornerShade(juce::Colour(0xFF320A13).withAlpha(0.68f), leftX, cornerY,
                                             juce::Colour(0xFF320A13).withAlpha(0.68f), rightX, cornerY, false);
            cornerShade.addColour(0.24, juce::Colours::transparentBlack);
            cornerShade.addColour(0.76, juce::Colours::transparentBlack);
            g.setGradientFill(cornerShade);
            g.fillPath(lowerLip);

            // Organic vertical lower-lip micro-creases (subtle photographic texture!)
            for (int i = -5; i <= 5; ++i)
            {
                float frac = static_cast<float>(i) * 0.135f;
                float lx = cx + frac * halfW;
                g.setColour(juce::Colour(0xFF420E1A).withAlpha(0.15f));
                g.drawLine(lx, inBotY + 1.0f, lx + frac * 6.0f, loBotY - 2.0f, 0.95f);
                g.setColour(juce::Colour(0xFFFFC9D2).withAlpha(0.08f));
                g.drawLine(lx + 1.2f, inBotY + 3.0f, lx + frac * 6.0f + 1.2f, loBotY - 4.0f, 0.8f);
            }

            // Organic Asymmetric Studio Softbox Specular Moisture Sheen on Plush Lower Cushion!
            const float shY = inBotY + loThick * 0.42f;
            const float shW = halfW * 0.42f;
            const float shH = loThick * 0.30f;
            juce::ColourGradient specMain(juce::Colour(0xFFFFEDF0).withAlpha(0.42f), cx - halfW * 0.14f, shY,
                                          juce::Colours::transparentBlack, cx - halfW * 0.14f + shW * 0.60f, shY, true);
            g.setGradientFill(specMain);
            g.fillEllipse(cx - halfW * 0.14f - shW * 0.58f, shY - shH * 0.52f, shW * 1.16f, shH);

            juce::ColourGradient specSec(juce::Colour(0xFFFFE6EA).withAlpha(0.30f), cx + halfW * 0.19f, shY + 1.0f,
                                         juce::Colours::transparentBlack, cx + halfW * 0.19f + shW * 0.44f, shY + 1.0f, true);
            g.setGradientFill(specSec);
            g.fillEllipse(cx + halfW * 0.19f - shW * 0.44f, shY - shH * 0.40f, shW * 0.88f, shH * 0.84f);

            // Subtle feathered studio catchlight streaks along lower lip curve
            g.setColour(juce::Colours::white.withAlpha(0.28f));
            g.fillEllipse(cx - halfW * 0.22f, shY - 2.2f, halfW * 0.14f, 2.6f);
            g.setColour(juce::Colours::white.withAlpha(0.20f));
            g.fillEllipse(cx + halfW * 0.11f, shY - 1.2f, halfW * 0.11f, 2.2f);
        }

        // 6. Soft Commissure Corner Dimples & Lip Parting Line (crisp seal when closed!)
        g.setColour(juce::Colour(0xFF28070F).withAlpha(0.75f));
        g.fillEllipse(leftX - 2.2f,  cornerY - 1.6f, 4.4f, 3.2f);
        g.fillEllipse(rightX - 2.2f, cornerY - 1.6f, 4.4f, 3.2f);

        if (gapH < 4.5f)
        {
            juce::Path sealLine;
            sealLine.startNewSubPath(leftX + 1.0f, cornerY);
            sealLine.cubicTo(cx - halfW * 0.32f, cy + 1.2f, cx + halfW * 0.32f, cy + 1.2f, rightX - 1.0f, cornerY);
            g.setColour(juce::Colour(0xFF24060D).withAlpha(0.88f * (1.0f - gapH / 4.5f)));
            g.strokePath(sealLine, juce::PathStrokeType(1.8f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }
    }

    // 7. Crisp Studio HUD Readouts (Top & Bottom — clean, zero clutter!)
    auto topHud = stage.withHeight(16.0f).reduced(8.0f, 1.0f);
    g.setFont(juce::FontOptions(8.8f, juce::Font::bold));
    g.setColour(gold.withAlpha(0.90f));
    juce::String leftHud = (lipState.f0_hz > 20.0f)
        ? ("F0: " + juce::String(lipState.f0_hz, 1) + " Hz  |  VOICES: " + juce::String(lipState.active_voices))
        : ("CHIMERA VOCAL ENGINE  |  VOICES: " + juce::String(lipState.active_voices));
    g.drawText(leftHud, topHud, juce::Justification::centredLeft);

    juce::String lblStr = juce::String::fromUTF8(reinterpret_cast<const char*>(lipState.active_label)).trim();
    if (lblStr.isEmpty())
    {
        static const char* kModeNames[5] = { "PLAY LIPS", "SING LYRICS", "SPEAK TTS", "BEATBOX", "CREATURES" };
        lblStr = kModeNames[mode];
    }
    g.setColour(coral.brighter(0.25f));
    g.drawText("[ " + lblStr.toUpperCase() + " ]", topHud, juce::Justification::centredRight);

    g.setColour(ivory.withAlpha(0.50f));
    g.setFont(juce::FontOptions(7.6f, juce::Font::bold));
    g.drawText("DRAG LIPS: HORIZONTAL = SPREAD/ROUND  |  VERTICAL = OPEN/CLOSE",
               stage.withTop(stage.getBottom() - 14.0f), juce::Justification::centred);
}

// ============================================================================
// ClassicSynthDeck (All 10 Museum-Grade Photorealistic Desktop Synths!)
// ============================================================================
ClassicSynthDeck::ClassicSynthDeck(juce::AudioProcessorValueTreeState& apvtsRef, LarusSynthEngine& engineRef)
    : apvts(apvtsRef), engine(engineRef)
{
    setOpaque(true);
    setSynthModel(Model_OracleV);
}

void ClassicSynthDeck::setParamRaw(const juce::String& paramId, float rawVal)
{
    if (auto* p = apvts.getParameter(paramId))
        p->setValueNotifyingHost(juce::jlimit(0.0f, 1.0f, p->convertTo0to1(rawVal)));
}

float ClassicSynthDeck::getParamRaw(const juce::String& paramId) const
{
    if (auto* v = apvts.getRawParameterValue(paramId))
        return v->load(std::memory_order_relaxed);
    return 0.0f;
}

void ClassicSynthDeck::addCtrl(const juce::String& paramId, const juce::String& lbl,
                               VintageHardwareControl::Style st, juce::Colour accent,
                               float rx, float ry, float rw, float rh, bool ledTip)
{
    const auto& prof = getSynthModelProfile(currentModel);
    juce::Colour lblCol = (currentModel == Model_Acidline303) ? juce::Colour(0xFF1A1C1F) : juce::Colour(prof.silkscreenText);
    auto c = std::make_unique<VintageHardwareControl>(
        apvts, paramId, lbl, st, accent, lblCol, prof.isLightFace, ledTip);
    addAndMakeVisible(*c);
    controls.push_back({ std::move(c), { rx, ry, rw, rh } });
}

void ClassicSynthDeck::addSwitch(const juce::String& lbl, VintageHardwareSwitch::SwitchStyle st,
                                 juce::Colour bodyCol, juce::Colour ledCol,
                                 float rx, float ry, float rw, float rh,
                                 std::function<bool()> stateGetter, std::function<void()> onClick)
{
    const auto& prof = getSynthModelProfile(currentModel);
    juce::Colour txtCol = (currentModel == Model_Acidline303) ? juce::Colour(0xFF1D2025) : juce::Colour(prof.silkscreenText);
    auto s = std::make_unique<VintageHardwareSwitch>(lbl, st, bodyCol, ledCol, txtCol, std::move(stateGetter), std::move(onClick));
    addAndMakeVisible(*s);
    switches.push_back({ std::move(s), { rx, ry, rw, rh } });
}

void ClassicSynthDeck::addCombo(const juce::String& paramId, const juce::StringArray& items,
                                float rx, float ry, float rw, float rh)
{
    auto cb = std::make_unique<juce::ComboBox>();
    cb->addItemList(items, 1);
    cb->setJustificationType(juce::Justification::centredLeft);
    addAndMakeVisible(*cb);
    auto att = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(apvts, paramId, *cb);
    combos.push_back({ std::move(cb), std::move(att), { rx, ry, rw, rh } });
}

void ClassicSynthDeck::setSynthModel(int modelIdx)
{
    currentModel = juce::jlimit(static_cast<int>(Model_OracleV), static_cast<int>(Model_Count) - 1, modelIdx);
    rebuildControlsForModel();
    faceCache = {};
    resized();
    repaint();
}

void ClassicSynthDeck::rebuildControlsForModel()
{
    controls.clear();
    switches.clear();
    combos.clear();
    modelVActions.clear();
    ribbonStrip.reset();
    anatomyCrt.reset();
    fairlightCrt.reset();
    linear50Joy.reset();
    meridianM1Joy.reset();
    virtuosoVL1Wheels.reset();
    lyricsEdit.reset();
    beatPresetBox.reset();
    lastModelVMode = -1;
    acidStripBounds = {};

    const auto& prof = getSynthModelProfile(currentModel);
    const juce::Colour pri(prof.accentPrimary);
    const juce::Colour sec(prof.accentSecondary);
    const juce::Colour cream(0xFFEDE8DC);
    const juce::Colour gold(0xFFF2B63D);
    const juce::Colour mint(0xFF4EC79A);
    const juce::Colour coral(0xFFFF6845);
    const juce::Colour sky(0xFF42B8EE);
    const juce::Colour crimson(0xFFE03838);
    const juce::Colour cobalt(0xFF347CE0);

    using St = VintageHardwareControl::Style;
    using Sw = VintageHardwareSwitch::SwitchStyle;

    switch (currentModel)
    {
        case Model_OracleV: // Sequential Prophet-5 (Rev 4) — Photo-Faithful American Walnut + Black Steel + White Silkscreen + Programmer!
        {
            const juce::Colour pInk(0xFFECEFF4);
            const juce::Colour pRed(0xFFFF3026);
            const juce::Colour pDarkBtn(0xFF282B32);
            const juce::Colour pRecRed(0xFFC82828);
            const juce::Colour pSilvBtn(0xFFA8AFB8);

            const float r1y = 0.068f, r2y = 0.336f, r3y = 0.604f;
            const float kh  = 0.205f;
            const float bh  = 0.165f;

            // === COL 1: POLY-MOD / LFO / WHEEL-MOD (Left 3 Stacked White-Outlined Prophet Boxes!) ===
            // POLY-MOD (top-left)
            addCtrl(ParamID::modAmt(3),   "FILT ENV", St::KnobProphetBlack, pInk, 0.024f, r1y, 0.056f, kh);
            addCtrl(ParamID::oscAWarpAmt, "OSC B",    St::KnobProphetBlack, pInk, 0.080f, r1y, 0.056f, kh);
            addSwitch("FRQ A", Sw::ProphetButton, pDarkBtn, pRed, 0.138f, r1y + 0.02f, 0.026f, bh,
                [this]() { return static_cast<int>(std::round(getParamRaw(ParamID::modDst(3)))) == ModDst_OscAPitch; },
                [this]() { setParamRaw(ParamID::modSrc(3), static_cast<float>(ModSrc_Env2)); setParamRaw(ParamID::modDst(3), static_cast<float>(ModDst_OscAPitch)); });
            addSwitch("PW A",  Sw::ProphetButton, pDarkBtn, pRed, 0.164f, r1y + 0.02f, 0.026f, bh,
                [this]() { return static_cast<int>(std::round(getParamRaw(ParamID::modDst(3)))) == ModDst_OscAWarp; },
                [this]() { setParamRaw(ParamID::modSrc(3), static_cast<float>(ModSrc_Env2)); setParamRaw(ParamID::modDst(3), static_cast<float>(ModDst_OscAWarp)); });
            addSwitch("FILT",  Sw::ProphetButton, pDarkBtn, pRed, 0.190f, r1y + 0.02f, 0.026f, bh,
                [this]() { return static_cast<int>(std::round(getParamRaw(ParamID::modDst(3)))) == ModDst_FltCutoff; },
                [this]() { setParamRaw(ParamID::modSrc(3), static_cast<float>(ModSrc_Env2)); setParamRaw(ParamID::modDst(3), static_cast<float>(ModDst_FltCutoff)); });

            // LFO (mid-left)
            addCtrl(ParamID::modAmt(2),  "INIT AMT", St::KnobProphetBlack, pInk, 0.024f, r2y, 0.056f, kh);
            addCtrl(ParamID::lfoRate(1), "FREQ",     St::KnobProphetBlack, pInk, 0.080f, r2y, 0.056f, kh);
            addSwitch("SAW", Sw::ProphetButton, pDarkBtn, pRed, 0.138f, r2y + 0.02f, 0.026f, bh,
                [this]() { return static_cast<int>(std::round(getParamRaw(ParamID::lfoShape(1)))) == 2; },
                [this]() { setParamRaw(ParamID::lfoShape(1), 2.0f); });
            addSwitch("TRI", Sw::ProphetButton, pDarkBtn, pRed, 0.164f, r2y + 0.02f, 0.026f, bh,
                [this]() { return static_cast<int>(std::round(getParamRaw(ParamID::lfoShape(1)))) == 1; },
                [this]() { setParamRaw(ParamID::lfoShape(1), 1.0f); });
            addSwitch("SQR", Sw::ProphetButton, pDarkBtn, pRed, 0.190f, r2y + 0.02f, 0.026f, bh,
                [this]() { return static_cast<int>(std::round(getParamRaw(ParamID::lfoShape(1)))) == 4; },
                [this]() { setParamRaw(ParamID::lfoShape(1), 4.0f); });

            // WHEEL-MOD (bottom-left)
            addCtrl(ParamID::oscADetune, "SRC MIX",  St::KnobProphetBlack, pInk, 0.024f, r3y, 0.056f, kh);
            addSwitch("FRQ A", Sw::ProphetButton, pDarkBtn, pRed, 0.086f, r3y + 0.02f, 0.030f, bh,
                [this]() { return static_cast<int>(std::round(getParamRaw(ParamID::modDst(2)))) == ModDst_OscAPitch; },
                [this]() { setParamRaw(ParamID::modSrc(2), static_cast<float>(ModSrc_Lfo1)); setParamRaw(ParamID::modDst(2), static_cast<float>(ModDst_OscAPitch)); });
            addSwitch("FRQ B", Sw::ProphetButton, pDarkBtn, pRed, 0.118f, r3y + 0.02f, 0.030f, bh,
                [this]() { return static_cast<int>(std::round(getParamRaw(ParamID::modDst(2)))) == ModDst_OscBPitch; },
                [this]() { setParamRaw(ParamID::modSrc(2), static_cast<float>(ModSrc_Lfo1)); setParamRaw(ParamID::modDst(2), static_cast<float>(ModDst_OscBPitch)); });
            addSwitch("PW",    Sw::ProphetButton, pDarkBtn, pRed, 0.150f, r3y + 0.02f, 0.030f, bh,
                [this]() { return static_cast<int>(std::round(getParamRaw(ParamID::modDst(2)))) == ModDst_OscAWtPos; },
                [this]() { setParamRaw(ParamID::modSrc(2), static_cast<float>(ModSrc_Lfo1)); setParamRaw(ParamID::modDst(2), static_cast<float>(ModDst_OscAWtPos)); });
            addSwitch("FILT",  Sw::ProphetButton, pDarkBtn, pRed, 0.182f, r3y + 0.02f, 0.030f, bh,
                [this]() { return static_cast<int>(std::round(getParamRaw(ParamID::modDst(2)))) == ModDst_FltCutoff; },
                [this]() { setParamRaw(ParamID::modSrc(2), static_cast<float>(ModSrc_Lfo1)); setParamRaw(ParamID::modDst(2), static_cast<float>(ModDst_FltCutoff)); });

            // === COL 2: OSCILLATOR A / OSCILLATOR B / GLIDE + UNISON ===
            // OSCILLATOR A (top)
            addCtrl(ParamID::oscAOct,   "FREQ",   St::KnobProphetBlack, pInk, 0.228f, r1y, 0.056f, kh);
            addSwitch("SAW", Sw::ProphetButton, pDarkBtn, pRed, 0.286f, r1y + 0.02f, 0.026f, bh,
                [this]() { return getParamRaw(ParamID::oscAWtPos) >= 0.48f && getParamRaw(ParamID::oscAWtPos) <= 0.82f; },
                [this]() { setParamRaw(ParamID::oscAWtPos, 0.66f); });
            addSwitch("PLS", Sw::ProphetButton, pDarkBtn, pRed, 0.312f, r1y + 0.02f, 0.026f, bh,
                [this]() { return getParamRaw(ParamID::oscAWtPos) > 0.82f; },
                [this]() { setParamRaw(ParamID::oscAWtPos, 0.96f); });
            addCtrl(ParamID::oscAWtPos, "PW/SHP", St::KnobProphetBlack, pInk, 0.338f, r1y, 0.052f, kh);
            addSwitch("SYNC", Sw::ProphetButton, pDarkBtn, pRed, 0.391f, r1y + 0.02f, 0.026f, bh,
                [this]() { return static_cast<int>(std::round(getParamRaw(ParamID::oscAWarpMode))) == 1; },
                [this]() {
                    bool on = static_cast<int>(std::round(getParamRaw(ParamID::oscAWarpMode))) == 1;
                    setParamRaw(ParamID::oscAWarpMode, on ? 0.0f : 1.0f);
                    setParamRaw(ParamID::oscAWarpAmt, on ? 0.0f : 0.45f);
                });

            // OSCILLATOR B (mid — clean inner margins inside white silkscreen box!)
            addCtrl(ParamID::oscBSemi,  "FREQ",   St::KnobProphetBlack, pInk, 0.227f, r2y, 0.047f, kh);
            addCtrl(ParamID::oscBFine,  "FINE",   St::KnobProphetBlack, pInk, 0.274f, r2y, 0.047f, kh);
            addSwitch("SAW", Sw::ProphetButton, pDarkBtn, pRed, 0.322f, r2y + 0.02f, 0.023f, bh,
                [this]() { return getParamRaw(ParamID::oscBWtPos) >= 0.50f && getParamRaw(ParamID::oscBWtPos) <= 0.82f; },
                [this]() { setParamRaw(ParamID::oscBWtPos, 0.66f); });
            addSwitch("TRI", Sw::ProphetButton, pDarkBtn, pRed, 0.345f, r2y + 0.02f, 0.023f, bh,
                [this]() { return getParamRaw(ParamID::oscBWtPos) < 0.50f; },
                [this]() { setParamRaw(ParamID::oscBWtPos, 0.33f); });
            addSwitch("PLS", Sw::ProphetButton, pDarkBtn, pRed, 0.368f, r2y + 0.02f, 0.023f, bh,
                [this]() { return getParamRaw(ParamID::oscBWtPos) > 0.82f; },
                [this]() { setParamRaw(ParamID::oscBWtPos, 0.96f); });
            addCtrl(ParamID::oscBWtPos, "PW",     St::KnobProphetBlack, pInk, 0.393f, r2y, 0.047f, kh);

            // GLIDE & UNISON (bottom-left outside Programmer — exact photo placement!)
            addCtrl(ParamID::glideTime, "GLIDE",  St::KnobProphetBlack, pInk, 0.230f, r3y, 0.056f, kh);
            addSwitch("UNISON", Sw::ProphetButton, pDarkBtn, pRed, 0.289f, r3y + 0.02f, 0.032f, bh,
                [this]() { return static_cast<int>(std::round(getParamRaw(ParamID::oscAUnison))) > 1; },
                [this]() {
                    int u = static_cast<int>(std::round(getParamRaw(ParamID::oscAUnison)));
                    setParamRaw(ParamID::oscAUnison, u > 1 ? 1.0f : 5.0f);
                    setParamRaw(ParamID::oscADetune, 0.26f);
                });

            // === COL 3: MIXER (Top) & VINTAGE + DRIVE (Mid — exact Prophet-5 Rev 4 standalone position!) ===
            addCtrl(ParamID::oscALevel,    "OSC A",   St::KnobProphetBlack, pInk, 0.428f, r1y, 0.045f, kh);
            addCtrl(ParamID::oscBLevel,    "OSC B",   St::KnobProphetBlack, pInk, 0.473f, r1y, 0.045f, kh);
            addCtrl(ParamID::noiseLevel,   "NOISE",   St::KnobProphetBlack, pInk, 0.518f, r1y, 0.045f, kh);
            addCtrl(ParamID::vintageDrift, "VINTAGE", St::KnobProphetBlack, pInk, 0.456f, r2y, 0.052f, kh);
            addCtrl(ParamID::fltDrive,     "SAT",     St::KnobProphetBlack, pInk, 0.510f, r2y, 0.052f, kh);

            // === COL 4: FILTER (2-Row Wide Box — REV 1/2 + CUTOFF/RES/ENV/KEYBD + ADSR!) ===
            addSwitch("REV", Sw::ProphetButton, pDarkBtn, pRed, 0.574f, r1y + 0.02f, 0.028f, bh,
                [this]() { return static_cast<int>(std::round(getParamRaw(ParamID::fltMode))) == 0; },
                [this]() {
                    int m = static_cast<int>(std::round(getParamRaw(ParamID::fltMode)));
                    setParamRaw(ParamID::fltMode, m == 1 ? 0.0f : 1.0f);
                });
            addCtrl(ParamID::fltCutoff,   "CUTOFF",  St::KnobProphetBlack, pInk, 0.602f, r1y, 0.048f, kh);
            addCtrl(ParamID::fltRes,      "RESON",   St::KnobProphetBlack, pInk, 0.650f, r1y, 0.048f, kh);
            addCtrl(ParamID::modAmt(1),   "ENV AMT", St::KnobProphetBlack, pInk, 0.698f, r1y, 0.048f, kh);
            addSwitch("KEYBD", Sw::ProphetButton, pDarkBtn, pRed, 0.746f, r1y + 0.02f, 0.028f, bh,
                [this]() { return getParamRaw(ParamID::fltKeytrack) >= 0.45f; },
                [this]() { setParamRaw(ParamID::fltKeytrack, getParamRaw(ParamID::fltKeytrack) >= 0.45f ? 0.0f : 0.75f); });

            addCtrl(ParamID::envAttack(2),  "ATTACK",  St::KnobProphetBlack, pInk, 0.576f, r2y, 0.049f, kh);
            addCtrl(ParamID::envDecay(2),   "DECAY",   St::KnobProphetBlack, pInk, 0.625f, r2y, 0.049f, kh);
            addCtrl(ParamID::envSustain(2), "SUSTAIN", St::KnobProphetBlack, pInk, 0.674f, r2y, 0.049f, kh);
            addCtrl(ParamID::envRelease(2), "RELEASE", St::KnobProphetBlack, pInk, 0.723f, r2y, 0.049f, kh);

            // === BOTTOM CENTER: ICONIC PROPHET-5 PROGRAMMER STRIP (PRESET / RED RECORD / 3-DIGIT LED / 8 SILVER BUTTONS!) ===
            addSwitch("PRESET", Sw::ProphetButton, pDarkBtn, pRed, 0.332f, r3y + 0.02f, 0.030f, bh,
                [this]() { return oracle5ProgramNum >= 111 && oracle5ProgramNum <= 118; },
                [this]() { oracle5ProgramNum = 111; repaint(); });
            addSwitch("RECORD", Sw::ProphetButton, pRecRed, pRed, 0.365f, r3y + 0.02f, 0.030f, bh,
                [this]() { return getParamRaw(ParamID::fxChorusOn) >= 0.5f; },
                [this]() { setParamRaw(ParamID::fxChorusOn, getParamRaw(ParamID::fxChorusOn) < 0.5f ? 1.0f : 0.0f); });
            addSwitch("BANK",   Sw::ProphetButton, pSilvBtn, pRed, 0.398f, r3y + 0.02f, 0.030f, bh,
                [this]() { return getParamRaw(ParamID::fxReverbOn) >= 0.5f; },
                [this]() { setParamRaw(ParamID::fxReverbOn, getParamRaw(ParamID::fxReverbOn) < 0.5f ? 1.0f : 0.0f); });

            // 8 Brushed Light-Silver Prophet Program Select Buttons (1..8) right of the red 3-digit LED!
            auto applyOracleProg = [this](int idx)
            {
                oracle5ProgramNum = 111 + idx;
                switch (idx)
                {
                    case 0: // 111 Classic Prophet Brass
                        setParamRaw(ParamID::oscAWtPos, 0.66f); setParamRaw(ParamID::oscBWtPos, 0.66f);
                        setParamRaw(ParamID::oscAWarpMode, 0.0f); setParamRaw(ParamID::oscBSemi, 0.0f); setParamRaw(ParamID::oscBFine, 9.0f);
                        setParamRaw(ParamID::fltCutoff, 1250.0f); setParamRaw(ParamID::fltRes, 0.22f); setParamRaw(ParamID::modAmt(1), 0.55f);
                        setParamRaw(ParamID::envAttack(1), 0.045f); setParamRaw(ParamID::envRelease(1), 0.42f);
                        setParamRaw(ParamID::envAttack(2), 0.065f); setParamRaw(ParamID::envDecay(2), 0.55f);
                        setParamRaw(ParamID::oscAUnison, 1.0f); setParamRaw(ParamID::fxChorusOn, 0.0f);
                        break;
                    case 1: // 112 Warm Analog Strings
                        setParamRaw(ParamID::oscAWtPos, 0.66f); setParamRaw(ParamID::oscBWtPos, 0.94f);
                        setParamRaw(ParamID::oscAWarpMode, 0.0f); setParamRaw(ParamID::oscBSemi, 0.0f); setParamRaw(ParamID::oscBFine, 14.0f);
                        setParamRaw(ParamID::fltCutoff, 2400.0f); setParamRaw(ParamID::fltRes, 0.14f); setParamRaw(ParamID::modAmt(1), 0.28f);
                        setParamRaw(ParamID::envAttack(1), 0.28f); setParamRaw(ParamID::envRelease(1), 1.15f);
                        setParamRaw(ParamID::fxChorusOn, 1.0f); setParamRaw(ParamID::fxReverbOn, 1.0f);
                        break;
                    case 2: // 113 Iconic Prophet Hard-Sync Lead
                        setParamRaw(ParamID::oscAWtPos, 0.66f); setParamRaw(ParamID::oscAWarpMode, 1.0f); setParamRaw(ParamID::oscAWarpAmt, 0.58f);
                        setParamRaw(ParamID::oscBSemi, 7.0f); setParamRaw(ParamID::fltCutoff, 3800.0f); setParamRaw(ParamID::fltRes, 0.34f);
                        setParamRaw(ParamID::envAttack(1), 0.005f); setParamRaw(ParamID::envRelease(1), 0.28f);
                        setParamRaw(ParamID::polyMode, 1.0f); setParamRaw(ParamID::glideTime, 0.12f);
                        break;
                    case 3: // 114 Poly-Mod Dream Pad
                        setParamRaw(ParamID::oscAWtPos, 0.72f); setParamRaw(ParamID::oscBWtPos, 0.33f);
                        setParamRaw(ParamID::oscAWarpMode, 0.0f); setParamRaw(ParamID::oscBSemi, 12.0f);
                        setParamRaw(ParamID::fltCutoff, 980.0f); setParamRaw(ParamID::fltRes, 0.38f); setParamRaw(ParamID::modAmt(1), 0.42f);
                        setParamRaw(ParamID::envAttack(1), 0.45f); setParamRaw(ParamID::envRelease(1), 1.65f);
                        setParamRaw(ParamID::polyMode, 0.0f); setParamRaw(ParamID::fxChorusOn, 1.0f); setParamRaw(ParamID::fxReverbOn, 1.0f);
                        break;
                    case 4: // 115 Vintage Funk Keys
                        setParamRaw(ParamID::oscAWtPos, 0.92f); setParamRaw(ParamID::oscBWtPos, 0.66f);
                        setParamRaw(ParamID::oscAWarpMode, 0.0f); setParamRaw(ParamID::oscBSemi, 0.0f);
                        setParamRaw(ParamID::fltCutoff, 720.0f); setParamRaw(ParamID::fltRes, 0.44f); setParamRaw(ParamID::modAmt(1), 0.62f);
                        setParamRaw(ParamID::envAttack(1), 0.004f); setParamRaw(ParamID::envDecay(1), 0.52f); setParamRaw(ParamID::envSustain(1), 0.28f);
                        setParamRaw(ParamID::polyMode, 0.0f);
                        break;
                    case 5: // 116 Fat 5-Voice Unison Bass
                        setParamRaw(ParamID::oscAOct, -1.0f); setParamRaw(ParamID::oscAWtPos, 0.66f); setParamRaw(ParamID::oscBWtPos, 0.96f);
                        setParamRaw(ParamID::oscAUnison, 5.0f); setParamRaw(ParamID::oscADetune, 0.24f);
                        setParamRaw(ParamID::fltCutoff, 420.0f); setParamRaw(ParamID::fltRes, 0.32f); setParamRaw(ParamID::modAmt(1), 0.58f);
                        setParamRaw(ParamID::polyMode, 1.0f); setParamRaw(ParamID::fxChorusOn, 0.0f);
                        break;
                    case 6: // 117 80s Chorus Poly
                        setParamRaw(ParamID::oscAOct, 0.0f); setParamRaw(ParamID::oscAWtPos, 0.94f); setParamRaw(ParamID::oscBWtPos, 0.66f);
                        setParamRaw(ParamID::oscAUnison, 1.0f); setParamRaw(ParamID::oscBFine, 11.0f);
                        setParamRaw(ParamID::fltCutoff, 1850.0f); setParamRaw(ParamID::fltRes, 0.20f);
                        setParamRaw(ParamID::polyMode, 0.0f); setParamRaw(ParamID::fxChorusOn, 1.0f); setParamRaw(ParamID::fxReverbOn, 1.0f);
                        break;
                    default: // 118 Rev 1/2 Classic Init
                        setParamRaw(ParamID::oscAOct, 0.0f); setParamRaw(ParamID::oscAWtPos, 0.66f); setParamRaw(ParamID::oscBWtPos, 0.66f);
                        setParamRaw(ParamID::oscAUnison, 1.0f); setParamRaw(ParamID::oscAWarpMode, 0.0f);
                        setParamRaw(ParamID::fltCutoff, 2800.0f); setParamRaw(ParamID::fltRes, 0.16f);
                        setParamRaw(ParamID::polyMode, 0.0f); setParamRaw(ParamID::vintageDrift, 0.36f);
                        break;
                }
                repaint();
            };

            for (int p = 0; p < 8; ++p)
            {
                const float px = 0.528f + static_cast<float>(p) * 0.0298f;
                addSwitch(juce::String(p + 1), Sw::ProphetButton, pSilvBtn, pRed, px, r3y + 0.02f, 0.0275f, bh,
                    [this, p]() { return oracle5ProgramNum == (111 + p); },
                    [applyOracleProg, p]() { applyOracleProg(p); });
            }

            // === COL 5 (FAR RIGHT): ICONIC WHITE-CAP MASTER TUNE, AMPLIFIER ADSR BOX & WHITE-CAP VOLUME! ===
            addCtrl(ParamID::oscAFine, "MASTER", St::KnobProphetWhite, pInk, 0.788f, r1y, 0.052f, kh);
            addSwitch("VEL",    Sw::ProphetButton, pDarkBtn, pRed, 0.848f, r1y + 0.02f, 0.036f, bh,
                [this]() { return getParamRaw(ParamID::modAmt(4)) > 0.12f; },
                [this]() { setParamRaw(ParamID::modSrc(4), static_cast<float>(ModSrc_Velocity)); setParamRaw(ParamID::modDst(4), static_cast<float>(ModDst_FltCutoff)); setParamRaw(ParamID::modAmt(4), getParamRaw(ParamID::modAmt(4)) > 0.12f ? 0.0f : 0.35f); });
            addSwitch("CHORUS", Sw::ProphetButton, pDarkBtn, pRed, 0.892f, r1y + 0.02f, 0.038f, bh,
                [this]() { return getParamRaw(ParamID::fxChorusOn) >= 0.5f; },
                [this]() { setParamRaw(ParamID::fxChorusOn, getParamRaw(ParamID::fxChorusOn) < 0.5f ? 1.0f : 0.0f); });
            addSwitch("REVERB", Sw::ProphetButton, pDarkBtn, pRed, 0.936f, r1y + 0.02f, 0.038f, bh,
                [this]() { return getParamRaw(ParamID::fxReverbOn) >= 0.5f; },
                [this]() { setParamRaw(ParamID::fxReverbOn, getParamRaw(ParamID::fxReverbOn) < 0.5f ? 1.0f : 0.0f); });

            // AMPLIFIER Box (mid-right)
            addCtrl(ParamID::envAttack(1),  "ATTACK",  St::KnobProphetBlack, pInk, 0.785f, r2y, 0.047f, kh);
            addCtrl(ParamID::envDecay(1),   "DECAY",   St::KnobProphetBlack, pInk, 0.832f, r2y, 0.047f, kh);
            addCtrl(ParamID::envSustain(1), "SUSTAIN", St::KnobProphetBlack, pInk, 0.879f, r2y, 0.047f, kh);
            addCtrl(ParamID::envRelease(1), "RELEASE", St::KnobProphetBlack, pInk, 0.926f, r2y, 0.047f, kh);

            // Bottom-Right: HOLD/MONO + Iconic White-Cap VOLUME + DELAY
            addSwitch("MONO",  Sw::ProphetButton, pDarkBtn, pRed, 0.790f, r3y + 0.02f, 0.036f, bh,
                [this]() { return static_cast<int>(std::round(getParamRaw(ParamID::polyMode))) == 1; },
                [this]() { setParamRaw(ParamID::polyMode, static_cast<int>(std::round(getParamRaw(ParamID::polyMode))) == 1 ? 0.0f : 1.0f); });
            addCtrl(ParamID::masterGain, "VOLUME", St::KnobProphetWhite, pInk, 0.854f, r3y, 0.056f, kh);
            addSwitch("DELAY", Sw::ProphetButton, pSilvBtn, pRed, 0.930f, r3y + 0.02f, 0.038f, bh,
                [this]() { return getParamRaw(ParamID::fxDelayOn) >= 0.5f; },
                [this]() { setParamRaw(ParamID::fxDelayOn, getParamRaw(ParamID::fxDelayOn) < 0.5f ? 1.0f : 0.0f); });
            break;
        }

        case Model_Helios8: // Roland Jupiter-8 — Photo-Faithful Gunmetal + Rainbow Vent + Orange Banners + Multicolor Chiclets!
        {
            const juce::Colour jpChar(0xFF282B32);
            const juce::Colour jpOrg(0xFFE85C24);
            const juce::Colour jpYel(0xFFDCE046);
            const juce::Colour jpWht(0xFFE6E8EC);
            const juce::Colour jpGrn(0xFF42B862);
            const juce::Colour jpCob(0xFF3E62CC);
            const juce::Colour jpSky(0xFF34A8EC);
            const juce::Colour jpRed(0xFFFF3828);
            const juce::Colour jpInk(0xFFECEFF4);

            // Top Header Miniature Knobs: CONDITION (Vintage Drift) & TUNING (right beside rainbow vent & HELIOS-8 logo!)
            addCtrl(ParamID::vintageDrift, "COND", St::KnobProphetBlack, jpInk, 0.692f, 0.012f, 0.044f, 0.132f);
            addCtrl(ParamID::oscAFine,     "TUNE", St::KnobProphetBlack, jpInk, 0.742f, 0.012f, 0.044f, 0.132f);

            // === MAIN SYNTHESIS ROW (y: 0.215..0.660) — Exact Jupiter-8 Left-to-Right Orange-Banner Modules! ===
            const float fy = 0.228f, fh = 0.425f;
            const float ky = 0.285f, kh = 0.250f;

            // 1. LFO (x: 0.020..0.108)
            addCtrl(ParamID::lfoRate(1),  "RATE", St::VerticalFader,    jpChar, 0.022f, fy, 0.036f, fh);
            addCtrl(ParamID::lfoShape(1), "WAVE", St::KnobProphetBlack, jpInk,  0.058f, ky, 0.048f, kh);

            // 2. VCO MODULATOR (x: 0.114..0.246)
            addCtrl(ParamID::modAmt(2),   "LFO",  St::VerticalFader, jpChar, 0.116f, fy, 0.032f, fh);
            addCtrl(ParamID::modAmt(3),   "ENV",  St::VerticalFader, jpChar, 0.148f, fy, 0.032f, fh);
            addCtrl(ParamID::oscAWarpAmt, "PW",   St::VerticalFader, jpChar, 0.180f, fy, 0.032f, fh);
            addCtrl(ParamID::oscBWarpAmt, "X-MOD",St::VerticalFader, jpChar, 0.212f, fy, 0.032f, fh);

            // 3. VCO-1 (x: 0.252..0.346)
            addCtrl(ParamID::oscAOct,     "RANGE", St::KnobProphetBlack, jpInk, 0.254f, ky, 0.045f, kh);
            addCtrl(ParamID::oscAWtPos,   "WAVE",  St::KnobProphetBlack, jpInk, 0.300f, ky, 0.045f, kh);

            // 4. VCO-2 (x: 0.352..0.486)
            addCtrl(ParamID::oscBSemi,    "RANGE", St::KnobProphetBlack, jpInk, 0.354f, ky, 0.043f, kh);
            addCtrl(ParamID::oscBFine,    "FINE",  St::KnobProphetBlack, jpInk, 0.398f, ky, 0.043f, kh);
            addCtrl(ParamID::oscBWtPos,   "WAVE",  St::KnobProphetBlack, jpInk, 0.442f, ky, 0.043f, kh);

            // 5. VCO-1/2 MIXER (x: 0.492..0.542)
            addCtrl(ParamID::oscALevel,   "VCO1",  St::KnobProphetBlack, jpInk, 0.494f, 0.228f, 0.046f, 0.205f);
            addCtrl(ParamID::oscBLevel,   "VCO2",  St::KnobProphetBlack, jpInk, 0.494f, 0.448f, 0.046f, 0.205f);

            // 6. HPF (x: 0.548..0.584)
            addCtrl(ParamID::flt2Cutoff,  "HPF",   St::VerticalFader, jpChar, 0.550f, fy, 0.033f, fh);

            // 7. VCF (x: 0.590..0.720)
            addCtrl(ParamID::fltCutoff,   "CUTOFF",St::VerticalFader, jpChar, 0.592f, fy, 0.032f, fh);
            addCtrl(ParamID::fltRes,      "RES",   St::VerticalFader, jpChar, 0.624f, fy, 0.032f, fh);
            addCtrl(ParamID::modAmt(1),   "ENV",   St::VerticalFader, jpChar, 0.656f, fy, 0.032f, fh);
            addCtrl(ParamID::fltKeytrack, "KYBD",  St::VerticalFader, jpChar, 0.688f, fy, 0.032f, fh);

            // 8. VCA (x: 0.726..0.794)
            addCtrl(ParamID::masterGain,  "LEVEL", St::VerticalFader,    jpChar, 0.728f, fy, 0.031f, fh);
            addCtrl(ParamID::fltDrive,    "TONE",  St::KnobProphetBlack, jpInk,  0.758f, ky, 0.038f, kh);

            // 9. ENV-1 (Filter ADSR — x: 0.800..0.888)
            addCtrl(ParamID::envAttack(2),  "A", St::VerticalFader, jpChar, 0.802f, fy, 0.0215f, fh);
            addCtrl(ParamID::envDecay(2),   "D", St::VerticalFader, jpChar, 0.8235f,fy, 0.0215f, fh);
            addCtrl(ParamID::envSustain(2), "S", St::VerticalFader, jpChar, 0.845f, fy, 0.0215f, fh);
            addCtrl(ParamID::envRelease(2), "R", St::VerticalFader, jpChar, 0.8665f,fy, 0.0215f, fh);

            // 10. ENV-2 (Amp ADSR — x: 0.894..0.982)
            addCtrl(ParamID::envAttack(1),  "A", St::VerticalFader, jpChar, 0.896f, fy, 0.0215f, fh);
            addCtrl(ParamID::envDecay(1),   "D", St::VerticalFader, jpChar, 0.9175f,fy, 0.0215f, fh);
            addCtrl(ParamID::envSustain(1), "S", St::VerticalFader, jpChar, 0.939f, fy, 0.0215f, fh);
            addCtrl(ParamID::envRelease(1), "R", St::VerticalFader, jpChar, 0.9605f,fy, 0.0215f, fh);

            // === BOTTOM MULTICOLOR ROLAND JUPITER-8 PERFORMANCE & PATCH RAIL (y: 0.705..0.965!) ===
            const float by = 0.742f, bh = 0.215f, bw = 0.0235f;

            // Left: PORTAMENTO & BEND/DETUNE knobs
            addCtrl(ParamID::glideTime,  "PORTA", St::KnobProphetBlack, jpInk, 0.022f, 0.728f, 0.044f, 0.228f);
            addCtrl(ParamID::oscADetune, "DETUN", St::KnobProphetBlack, jpInk, 0.068f, 0.728f, 0.044f, 0.228f);

            // 4 Iconic Glossy ORANGE Assign Mode Chiclets (MONO / UNI / POLY1 / POLY2!)
            addSwitch("MONO", Sw::JupiterChiclet, jpOrg, jpRed, 0.122f + 0 * bw, by, bw, bh,
                [this]() { return static_cast<int>(std::round(getParamRaw(ParamID::polyMode))) == 1 && static_cast<int>(std::round(getParamRaw(ParamID::oscAUnison))) <= 1; },
                [this]() { setParamRaw(ParamID::polyMode, 1.0f); setParamRaw(ParamID::oscAUnison, 1.0f); repaint(); });
            addSwitch("UNI",  Sw::JupiterChiclet, jpOrg, jpRed, 0.122f + 1 * bw, by, bw, bh,
                [this]() { return static_cast<int>(std::round(getParamRaw(ParamID::oscAUnison))) > 1; },
                [this]() { setParamRaw(ParamID::polyMode, 1.0f); setParamRaw(ParamID::oscAUnison, 4.0f); setParamRaw(ParamID::oscADetune, 0.24f); repaint(); });
            addSwitch("PLY1", Sw::JupiterChiclet, jpOrg, jpRed, 0.122f + 2 * bw, by, bw, bh,
                [this]() { return static_cast<int>(std::round(getParamRaw(ParamID::polyMode))) == 0 && static_cast<int>(std::round(getParamRaw(ParamID::oscAUnison))) <= 1 && static_cast<int>(std::round(getParamRaw(ParamID::fltMode))) == 1; },
                [this]() { setParamRaw(ParamID::polyMode, 0.0f); setParamRaw(ParamID::oscAUnison, 1.0f); setParamRaw(ParamID::fltMode, 1.0f); repaint(); });
            addSwitch("PLY2", Sw::JupiterChiclet, jpOrg, jpRed, 0.122f + 3 * bw, by, bw, bh,
                [this]() { return static_cast<int>(std::round(getParamRaw(ParamID::polyMode))) == 0 && static_cast<int>(std::round(getParamRaw(ParamID::oscAUnison))) <= 1 && static_cast<int>(std::round(getParamRaw(ParamID::fltMode))) == 0; },
                [this]() { setParamRaw(ParamID::polyMode, 0.0f); setParamRaw(ParamID::oscAUnison, 1.0f); setParamRaw(ParamID::fltMode, 0.0f); repaint(); });

            // 4 Iconic Glossy YELLOW Arpeggio / Slope / X-Mod Chiclets!
            addSwitch("ARP",  Sw::JupiterChiclet, jpYel, jpRed, 0.228f + 0 * bw, by, bw, bh,
                [this]() { return getParamRaw(ParamID::arpOn) >= 0.5f; },
                [this]() { setParamRaw(ParamID::arpOn, getParamRaw(ParamID::arpOn) < 0.5f ? 1.0f : 0.0f); repaint(); });
            addSwitch("12dB", Sw::JupiterChiclet, jpYel, jpRed, 0.228f + 1 * bw, by, bw, bh,
                [this]() { return static_cast<int>(std::round(getParamRaw(ParamID::fltMode))) == 0; },
                [this]() { setParamRaw(ParamID::fltMode, 0.0f); repaint(); });
            addSwitch("24dB", Sw::JupiterChiclet, jpYel, jpRed, 0.228f + 2 * bw, by, bw, bh,
                [this]() { return static_cast<int>(std::round(getParamRaw(ParamID::fltMode))) == 1; },
                [this]() { setParamRaw(ParamID::fltMode, 1.0f); repaint(); });
            addSwitch("XMOD", Sw::JupiterChiclet, jpYel, jpRed, 0.228f + 3 * bw, by, bw, bh,
                [this]() { return static_cast<int>(std::round(getParamRaw(ParamID::oscAWarpMode))) == 5; },
                [this]() {
                    bool on = static_cast<int>(std::round(getParamRaw(ParamID::oscAWarpMode))) == 5;
                    setParamRaw(ParamID::oscAWarpMode, on ? 0.0f : 5.0f);
                    repaint();
                });

            // 4 Iconic Glossy CREAM/WHITE Arpeggio Direction Chiclets (UP / DOWN / U&D / RND!)
            addSwitch("UP",   Sw::JupiterChiclet, jpWht, jpRed, 0.332f + 0 * bw, by, bw, bh,
                [this]() { return static_cast<int>(std::round(getParamRaw(ParamID::arpMode))) == 0; },
                [this]() { setParamRaw(ParamID::arpMode, 0.0f); setParamRaw(ParamID::arpOn, 1.0f); repaint(); });
            addSwitch("DOWN", Sw::JupiterChiclet, jpWht, jpRed, 0.332f + 1 * bw, by, bw, bh,
                [this]() { return static_cast<int>(std::round(getParamRaw(ParamID::arpMode))) == 1; },
                [this]() { setParamRaw(ParamID::arpMode, 1.0f); setParamRaw(ParamID::arpOn, 1.0f); repaint(); });
            addSwitch("U&D",  Sw::JupiterChiclet, jpWht, jpRed, 0.332f + 2 * bw, by, bw, bh,
                [this]() { return static_cast<int>(std::round(getParamRaw(ParamID::arpMode))) == 2; },
                [this]() { setParamRaw(ParamID::arpMode, 2.0f); setParamRaw(ParamID::arpOn, 1.0f); repaint(); });
            addSwitch("RND",  Sw::JupiterChiclet, jpWht, jpRed, 0.332f + 3 * bw, by, bw, bh,
                [this]() { return static_cast<int>(std::round(getParamRaw(ParamID::arpMode))) == 3; },
                [this]() { setParamRaw(ParamID::arpMode, 3.0f); setParamRaw(ParamID::arpOn, 1.0f); repaint(); });

            // Orange SYNC button right beside center amber OLED LCD!
            addSwitch("SYNC", Sw::JupiterChiclet, jpOrg, jpRed, 0.436f, by, bw, bh,
                [this]() { return static_cast<int>(std::round(getParamRaw(ParamID::oscAWarpMode))) == 1; },
                [this]() {
                    bool on = static_cast<int>(std::round(getParamRaw(ParamID::oscAWarpMode))) == 1;
                    setParamRaw(ParamID::oscAWarpMode, on ? 0.0f : 1.0f);
                    repaint();
                });

            // Helper to snap 4 iconic Jupiter-8 signature patches & update center amber LCD!
            auto applyHeliosPatch = [this](int idx)
            {
                helios8PatchIdx = juce::jlimit(0, 3, idx);
                switch (helios8PatchIdx)
                {
                    case 0: // JP-8 Neon Strings
                        setParamRaw(ParamID::oscAWtPos, 0.66f); setParamRaw(ParamID::oscBWtPos, 0.94f);
                        setParamRaw(ParamID::oscBFine, 12.0f); setParamRaw(ParamID::oscAWarpMode, 0.0f);
                        setParamRaw(ParamID::fltMode, 0.0f); setParamRaw(ParamID::fltCutoff, 3600.0f); setParamRaw(ParamID::fltRes, 0.18f);
                        setParamRaw(ParamID::envAttack(1), 0.26f); setParamRaw(ParamID::envRelease(1), 1.20f);
                        setParamRaw(ParamID::fxChorusOn, 1.0f); setParamRaw(ParamID::fxReverbOn, 1.0f);
                        break;
                    case 1: // JP-8 Poly Brass
                        setParamRaw(ParamID::oscAWtPos, 0.66f); setParamRaw(ParamID::oscBWtPos, 0.66f);
                        setParamRaw(ParamID::oscBFine, 8.0f); setParamRaw(ParamID::oscAWarpMode, 0.0f);
                        setParamRaw(ParamID::fltMode, 1.0f); setParamRaw(ParamID::fltCutoff, 1450.0f); setParamRaw(ParamID::fltRes, 0.26f);
                        setParamRaw(ParamID::modAmt(1), 0.58f); setParamRaw(ParamID::envAttack(1), 0.032f); setParamRaw(ParamID::envRelease(1), 0.45f);
                        setParamRaw(ParamID::fxChorusOn, 1.0f); setParamRaw(ParamID::fxReverbOn, 1.0f);
                        break;
                    case 2: // JP-8 Cross-Mod Lead
                        setParamRaw(ParamID::oscAWtPos, 0.66f); setParamRaw(ParamID::oscBWtPos, 0.66f);
                        setParamRaw(ParamID::oscAWarpMode, 5.0f); setParamRaw(ParamID::oscAWarpAmt, 0.42f);
                        setParamRaw(ParamID::oscBSemi, 7.0f); setParamRaw(ParamID::fltMode, 1.0f);
                        setParamRaw(ParamID::fltCutoff, 4400.0f); setParamRaw(ParamID::fltRes, 0.34f);
                        setParamRaw(ParamID::envAttack(1), 0.005f); setParamRaw(ParamID::envRelease(1), 0.32f);
                        setParamRaw(ParamID::fxDelayOn, 1.0f);
                        break;
                    default: // JP-8 Dream Glide Pad
                        setParamRaw(ParamID::oscAWtPos, 0.92f); setParamRaw(ParamID::oscBWtPos, 0.66f);
                        setParamRaw(ParamID::oscBFine, 15.0f); setParamRaw(ParamID::oscAWarpMode, 0.0f);
                        setParamRaw(ParamID::fltMode, 0.0f); setParamRaw(ParamID::fltCutoff, 1850.0f); setParamRaw(ParamID::fltRes, 0.22f);
                        setParamRaw(ParamID::envAttack(1), 0.42f); setParamRaw(ParamID::envRelease(1), 1.65f);
                        setParamRaw(ParamID::fxChorusOn, 1.0f); setParamRaw(ParamID::fxReverbOn, 1.0f);
                        break;
                }
                repaint();
            };

            // (Center Amber LCD lives at x: 0.472..0.642!)
            // 2 Iconic Glossy GREEN DEC / INC Patch Step Buttons!
            addSwitch("DEC", Sw::JupiterChiclet, jpGrn, jpRed, 0.652f + 0 * bw, by, bw, bh,
                []() { return false; },
                [this, applyHeliosPatch]() { applyHeliosPatch((helios8PatchIdx + 3) & 3); });
            addSwitch("INC", Sw::JupiterChiclet, jpGrn, jpRed, 0.652f + 1 * bw, by, bw, bh,
                []() { return false; },
                [this, applyHeliosPatch]() { applyHeliosPatch((helios8PatchIdx + 1) & 3); });

            // 1 White + 2 Iconic Glossy COBALT-BLUE FX Buttons (CHORUS / DELAY / REVERB!)
            addSwitch("CHR", Sw::JupiterChiclet, jpWht, jpRed, 0.708f + 0 * bw, by, bw, bh,
                [this]() { return getParamRaw(ParamID::fxChorusOn) >= 0.5f; },
                [this]() { setParamRaw(ParamID::fxChorusOn, getParamRaw(ParamID::fxChorusOn) < 0.5f ? 1.0f : 0.0f); repaint(); });
            addSwitch("DLY", Sw::JupiterChiclet, jpCob, jpRed, 0.708f + 1 * bw, by, bw, bh,
                [this]() { return getParamRaw(ParamID::fxDelayOn) >= 0.5f; },
                [this]() { setParamRaw(ParamID::fxDelayOn, getParamRaw(ParamID::fxDelayOn) < 0.5f ? 1.0f : 0.0f); repaint(); });
            addSwitch("REV", Sw::JupiterChiclet, jpCob, jpRed, 0.708f + 2 * bw, by, bw, bh,
                [this]() { return getParamRaw(ParamID::fxReverbOn) >= 0.5f; },
                [this]() { setParamRaw(ParamID::fxReverbOn, getParamRaw(ParamID::fxReverbOn) < 0.5f ? 1.0f : 0.0f); repaint(); });

            // 4 Iconic Glossy SKY-BLUE Patch Bank Chiclets (STRG / BRAS / LEAD / PAD!)
            static const char* kJpBtns[4] = { "STRG", "BRAS", "LEAD", "PAD" };
            for (int p = 0; p < 4; ++p)
            {
                addSwitch(kJpBtns[p], Sw::JupiterChiclet, jpSky, jpRed, 0.788f + static_cast<float>(p) * bw, by, bw, bh,
                    [this, p]() { return helios8PatchIdx == p; },
                    [applyHeliosPatch, p]() { applyHeliosPatch(p); });
            }

            // Right FX Mix Mini Knobs (CHORUS / REVERB Mix — matches photo's right-end mini FX knobs!)
            addCtrl(ParamID::fxChorusMix, "CHOR", St::KnobProphetBlack, jpInk, 0.892f, 0.728f, 0.044f, 0.228f);
            addCtrl(ParamID::fxReverbMix, "HALL", St::KnobProphetBlack, jpInk, 0.938f, 0.728f, 0.044f, 0.228f);
            break;
        }

        case Model_Solstice80: // Yamaha CS-80 (1977) — 4 Top Grilles, Voice Schematic, Dual Color-Coded Paddle Sliders, 2x8 Glowing Tone Matrix & Ribbon!
        {
            const juce::Colour csWht(0xFFEBE8DF);
            const juce::Colour csGrn(0xFF288B5B);
            const juce::Colour csRed(0xFFC82E38);
            const juce::Colour csYel(0xFFE2C93B);
            const juce::Colour csChr(0xFF3E4046);
            const juce::Colour csTel(0xFF1F7C8A);
            const juce::Colour csAmb(0xFFF6C84C);
            const juce::Colour csInk(0xFFECEAE2);

            // === ROW 1 (CH I: VCO / HPF+LPF / FILTER EG / AMP EG — Color-Coded CS-80 Paddle Sliders!) ===
            const float r1y = 0.148f, r2y = 0.365f, sh = 0.206f;
            const float sw = 0.049f;
            const float x0 = 0.228f;
            addCtrl(ParamID::oscAWarpAmt,   "PWM",   St::VerticalFader, csGrn, x0 + 0 * sw, r1y, sw, sh);
            addCtrl(ParamID::oscAWtPos,     "VCO1",  St::VerticalFader, csWht, x0 + 1 * sw, r1y, sw, sh);
            addCtrl(ParamID::noiseLevel,    "NOISE", St::VerticalFader, csChr, x0 + 2 * sw, r1y, sw, sh);
            addCtrl(ParamID::flt2Cutoff,    "HPF",   St::VerticalFader, csGrn, x0 + 3 * sw, r1y, sw, sh);
            addCtrl(ParamID::flt2Res,       "H-RES", St::VerticalFader, csRed, x0 + 4 * sw, r1y, sw, sh);
            addCtrl(ParamID::fltCutoff,     "LPF",   St::VerticalFader, csGrn, x0 + 5 * sw, r1y, sw, sh);
            addCtrl(ParamID::fltRes,        "L-RES", St::VerticalFader, csRed, x0 + 6 * sw, r1y, sw, sh);
            addCtrl(ParamID::modAmt(1),     "EGAMT", St::VerticalFader, csChr, x0 + 7 * sw, r1y, sw, sh);
            addCtrl(ParamID::envAttack(2),  "F-ATK", St::VerticalFader, csChr, x0 + 8 * sw, r1y, sw, sh);
            addCtrl(ParamID::envDecay(2),   "F-DEC", St::VerticalFader, csChr, x0 + 9 * sw, r1y, sw, sh);
            addCtrl(ParamID::envRelease(2), "F-REL", St::VerticalFader, csYel, x0 + 10* sw, r1y, sw, sh);
            addCtrl(ParamID::envAttack(1),  "A-ATK", St::VerticalFader, csChr, x0 + 11* sw, r1y, sw, sh);
            addCtrl(ParamID::envDecay(1),   "A-DEC", St::VerticalFader, csChr, x0 + 12* sw, r1y, sw, sh);
            addCtrl(ParamID::envSustain(1), "A-SUS", St::VerticalFader, csWht, x0 + 13* sw, r1y, sw, sh);
            addCtrl(ParamID::envRelease(1), "A-REL", St::VerticalFader, csYel, x0 + 14* sw, r1y, sw, sh);

            // === ROW 2 (CH II: VCO II / DRIFT / TOUCH RESPONSE / STUDIO SPACE!) ===
            addCtrl(ParamID::oscBWtPos,     "VCO2",  St::VerticalFader, csGrn, x0 + 0 * sw, r2y, sw, sh);
            addCtrl(ParamID::oscBFine,      "FINE2", St::VerticalFader, csWht, x0 + 1 * sw, r2y, sw, sh);
            addCtrl(ParamID::oscBLevel,     "MIX2",  St::VerticalFader, csWht, x0 + 2 * sw, r2y, sw, sh);
            addCtrl(ParamID::subLevel,      "SUB",   St::VerticalFader, csGrn, x0 + 3 * sw, r2y, sw, sh);
            addCtrl(ParamID::vintageDrift,  "DRIFT", St::VerticalFader, csChr, x0 + 4 * sw, r2y, sw, sh);
            addCtrl(ParamID::fltFat,        "WARM",  St::VerticalFader, csRed, x0 + 5 * sw, r2y, sw, sh);
            addCtrl(ParamID::fltKeytrack,   "KYBD",  St::VerticalFader, csGrn, x0 + 6 * sw, r2y, sw, sh);
            addCtrl(ParamID::fltDrive,      "DRIVE", St::VerticalFader, csRed, x0 + 7 * sw, r2y, sw, sh);
            addCtrl(ParamID::glideTime,     "GLIDE", St::VerticalFader, csWht, x0 + 8 * sw, r2y, sw, sh);
            addCtrl(ParamID::oscADetune,    "DETUN", St::VerticalFader, csChr, x0 + 9 * sw, r2y, sw, sh);
            addCtrl(ParamID::envSustain(2), "F-SUS", St::VerticalFader, csYel, x0 + 10* sw, r2y, sw, sh);
            addCtrl(ParamID::fxChorusMix,   "CHOR",  St::VerticalFader, csGrn, x0 + 11* sw, r2y, sw, sh);
            addCtrl(ParamID::fxDelayMix,    "ECHO",  St::VerticalFader, csChr, x0 + 12* sw, r2y, sw, sh);
            addCtrl(ParamID::fxReverbMix,   "HALL",  St::VerticalFader, csWht, x0 + 13* sw, r2y, sw, sh);
            addCtrl(ParamID::fxShimmerMix,  "SHIM",  St::VerticalFader, csYel, x0 + 14* sw, r2y, sw, sh);

            // === MIDDLE PERFORMANCE STRIP (y: 0.605..0.812): RING MOD + SUB OSC + 2x8 GLOWING TONE SELECTOR + BRILL/VOL! ===
            const float py = 0.625f, ph = 0.175f;
            addCtrl(ParamID::oscAFine,     "PITCH", St::KnobProphetBlack, csInk, 0.024f, py, 0.048f, ph);
            addCtrl(ParamID::oscBWarpAmt,  "RING",  St::VerticalFader,    csWht, 0.082f, py, 0.044f, ph);
            addCtrl(ParamID::lfoRate(2),   "R-SPD", St::VerticalFader,    csChr, 0.128f, py, 0.044f, ph);
            addCtrl(ParamID::lfoRate(1),   "SUB-S", St::VerticalFader,    csGrn, 0.184f, py, 0.044f, ph);
            addCtrl(ParamID::modAmt(2),    "SUB-D", St::VerticalFader,    csWht, 0.230f, py, 0.044f, ph);
            addCtrl(ParamID::oscAOct,      "FEET",  St::VerticalFader,    csWht, 0.284f, py, 0.044f, ph);

            // ICONIC 2x8 ILLUMINATED MULTICOLOR CS-80 TONE SELECTOR PRESET MATRIX (center of strip — exact photo mosaic!)
            static const char* kCsTones[16] = {
                "STR 1", "STR 2", "BRS 1", "FLUTE", "E.PNO", "CLAV",  "HARP",  "ORGN",
                "BLADE", "BRS 2", "BASS",  "GUIT",  "FNK 1", "FNK 2", "MEM 1", "PANEL"
            };
            const juce::Colour kCsCols[16] = {
                csAmb, csYel, csRed, csWht, csYel, csYel, csYel, csWht,
                csAmb, csRed, csRed, csWht, csTel, csTel, csWht, csWht
            };
            auto applyCs80Tone = [this](int idx)
            {
                cs80ToneIdx = juce::jlimit(0, 15, idx);
                switch (cs80ToneIdx)
                {
                    case 0: case 1: // Lush CS-80 Strings 1/2
                        setParamRaw(ParamID::oscAWtPos, 0.66f); setParamRaw(ParamID::oscBWtPos, 0.90f);
                        setParamRaw(ParamID::oscBFine, idx == 0 ? 11.0f : 16.0f);
                        setParamRaw(ParamID::flt2Cutoff, 140.0f); setParamRaw(ParamID::fltCutoff, idx == 0 ? 3400.0f : 2200.0f);
                        setParamRaw(ParamID::fltRes, 0.18f); setParamRaw(ParamID::envAttack(1), 0.34f); setParamRaw(ParamID::envRelease(1), 1.45f);
                        setParamRaw(ParamID::fxChorusOn, 1.0f); setParamRaw(ParamID::fxReverbOn, 1.0f); setParamRaw(ParamID::fxShimmerOn, 0.0f);
                        break;
                    case 2: case 9: // Symphonic Brass 1/2
                        setParamRaw(ParamID::oscAWtPos, 0.66f); setParamRaw(ParamID::oscBWtPos, 0.66f);
                        setParamRaw(ParamID::oscBFine, 9.0f); setParamRaw(ParamID::flt2Cutoff, 75.0f);
                        setParamRaw(ParamID::fltCutoff, idx == 2 ? 1150.0f : 820.0f); setParamRaw(ParamID::fltRes, 0.28f);
                        setParamRaw(ParamID::modAmt(1), 0.62f); setParamRaw(ParamID::envAttack(1), 0.09f); setParamRaw(ParamID::envRelease(1), 0.85f);
                        setParamRaw(ParamID::fxReverbOn, 1.0f);
                        break;
                    case 8: // ICONIC BLADE RUNNER VANGELIS BRASS SWELL!
                        setParamRaw(ParamID::oscAOct, 0.0f); setParamRaw(ParamID::oscAWtPos, 0.66f); setParamRaw(ParamID::oscBWtPos, 0.66f);
                        setParamRaw(ParamID::oscBFine, 14.0f); setParamRaw(ParamID::flt2Cutoff, 90.0f);
                        setParamRaw(ParamID::fltCutoff, 920.0f); setParamRaw(ParamID::fltRes, 0.32f); setParamRaw(ParamID::modAmt(1), 0.58f);
                        setParamRaw(ParamID::envAttack(1), 0.28f); setParamRaw(ParamID::envDecay(1), 1.2f); setParamRaw(ParamID::envSustain(1), 0.85f); setParamRaw(ParamID::envRelease(1), 2.2f);
                        setParamRaw(ParamID::vintageDrift, 0.42f); setParamRaw(ParamID::fxChorusOn, 1.0f); setParamRaw(ParamID::fxReverbOn, 1.0f); setParamRaw(ParamID::fxReverbMix, 0.52f);
                        break;
                    case 3: // Warm Flute
                        setParamRaw(ParamID::oscAWtPos, 0.33f); setParamRaw(ParamID::oscBWtPos, 0.05f);
                        setParamRaw(ParamID::fltCutoff, 1950.0f); setParamRaw(ParamID::fltRes, 0.14f);
                        setParamRaw(ParamID::envAttack(1), 0.08f); setParamRaw(ParamID::envRelease(1), 0.55f);
                        break;
                    case 4: case 5: case 6: // E.Piano / Clav / Harpsichord
                        setParamRaw(ParamID::oscAWtPos, idx == 4 ? 0.45f : 0.94f); setParamRaw(ParamID::oscBWtPos, 0.66f);
                        setParamRaw(ParamID::fltCutoff, idx == 4 ? 1400.0f : 4200.0f); setParamRaw(ParamID::fltRes, 0.34f);
                        setParamRaw(ParamID::envAttack(1), 0.004f); setParamRaw(ParamID::envDecay(1), 0.65f); setParamRaw(ParamID::envSustain(1), 0.18f);
                        break;
                    case 10: // Deep CS-80 Bass
                        setParamRaw(ParamID::oscAOct, -1.0f); setParamRaw(ParamID::oscAWtPos, 0.66f); setParamRaw(ParamID::oscBWtPos, 0.96f);
                        setParamRaw(ParamID::flt2Cutoff, 35.0f); setParamRaw(ParamID::fltCutoff, 520.0f); setParamRaw(ParamID::fltRes, 0.30f);
                        setParamRaw(ParamID::envAttack(1), 0.006f); setParamRaw(ParamID::envRelease(1), 0.32f);
                        break;
                    case 12: case 13: // Funk 1/2 Resonant Filter Keys
                        setParamRaw(ParamID::oscAWtPos, 0.92f); setParamRaw(ParamID::oscBWtPos, 0.66f);
                        setParamRaw(ParamID::fltCutoff, 680.0f); setParamRaw(ParamID::fltRes, 0.56f); setParamRaw(ParamID::modAmt(1), 0.72f);
                        setParamRaw(ParamID::envAttack(1), 0.003f); setParamRaw(ParamID::envDecay(1), 0.36f); setParamRaw(ParamID::envSustain(1), 0.22f);
                        break;
                    default: // Organ / Guitar / Mem 1 / Panel Cosmic Shimmer
                        setParamRaw(ParamID::oscAOct, 0.0f); setParamRaw(ParamID::oscAWtPos, 0.66f); setParamRaw(ParamID::oscBWtPos, 0.92f);
                        setParamRaw(ParamID::fltCutoff, 2600.0f); setParamRaw(ParamID::fltRes, 0.24f);
                        setParamRaw(ParamID::envAttack(1), 0.18f); setParamRaw(ParamID::envRelease(1), 1.85f);
                        setParamRaw(ParamID::fxChorusOn, 1.0f); setParamRaw(ParamID::fxReverbOn, 1.0f); setParamRaw(ParamID::fxShimmerOn, idx >= 14 ? 1.0f : 0.0f);
                        break;
                }
                repaint();
            };

            const float tx0 = 0.345f, tw = 0.0415f, th = 0.078f;
            for (int t = 0; t < 16; ++t)
            {
                const int row = t / 8;
                const int col = t % 8;
                addSwitch(kCsTones[t], Sw::Cs80ToneButton, kCsCols[t], csAmb,
                    tx0 + static_cast<float>(col) * tw,
                    0.638f + static_cast<float>(row) * (th + 0.006f),
                    tw - 0.002f, th,
                    [this, t]() { return cs80ToneIdx == t; },
                    [applyCs80Tone, t]() { applyCs80Tone(t); });
            }

            // Right side of Middle Performance Strip: MIX I/II + BRILLIANCE + TOUCH + MASTER VOLUME!
            addCtrl(ParamID::oscALevel,  "MIX I", St::VerticalFader,    csGrn, 0.692f, py, 0.045f, ph);
            addCtrl(ParamID::modAmt(3),  "BRILL", St::VerticalFader,    csGrn, 0.742f, py, 0.045f, ph);
            addCtrl(ParamID::modAmt(4),  "TOUCH", St::VerticalFader,    csRed, 0.792f, py, 0.045f, ph);
            addCtrl(ParamID::oscBSemi,   "SEMI2", St::VerticalFader,    csWht, 0.842f, py, 0.045f, ph);
            addCtrl(ParamID::masterGain, "VOL",   St::KnobProphetBlack, csInk, 0.902f, py, 0.068f, ph);

            ribbonStrip = std::make_unique<ExpressiveRibbonStrip>(engine);
            addAndMakeVisible(*ribbonStrip);
            break;
        }

        case Model_Aurelia106: // Roland Juno-60 (1982) — Photo-Faithful Walnut Cheeks + Blue/Red-Orange Stripes + Cream/Amber Square Buttons + Red 2-Digit LED!
        {
            const juce::Colour jChar(0xFF282D36);
            const juce::Colour jCream(0xFFE6DCA8);
            const juce::Colour jAmb(0xFFE89834);
            const juce::Colour jGrey(0xFF9EA296);
            const juce::Colour jRed(0xFFFF3026);
            const juce::Colour jDark(0xFF1A1D24);

            const float fy = 0.360f, fh = 0.420f;
            const float byMid = 0.465f, bhMid = 0.210f;

            // 1. KEY / TRANSPOSE (Silver-Grey Stripe, x: 0.022..0.104)
            addSwitch("OCT-", Sw::ProphetButton, jCream, jRed, 0.044f, byMid, 0.027f, bhMid,
                [this]() { return static_cast<int>(std::round(getParamRaw(ParamID::oscAOct))) < 0; },
                [this]() {
                    int o = static_cast<int>(std::round(getParamRaw(ParamID::oscAOct)));
                    setParamRaw(ParamID::oscAOct, o < 0 ? 0.0f : -1.0f);
                });
            addSwitch("MONO", Sw::ProphetButton, jCream, jRed, 0.074f, byMid, 0.027f, bhMid,
                [this]() { return static_cast<int>(std::round(getParamRaw(ParamID::polyMode))) == 1; },
                [this]() { setParamRaw(ParamID::polyMode, static_cast<int>(std::round(getParamRaw(ParamID::polyMode))) == 1 ? 0.0f : 1.0f); });

            // 2. ARPEGGIO (Electric Blue Stripe, x: 0.108..0.194)
            addSwitch("ON/OF", Sw::ProphetButton, jAmb, jRed, 0.112f, byMid, 0.028f, bhMid,
                [this]() { return getParamRaw(ParamID::arpOn) >= 0.5f; },
                [this]() { setParamRaw(ParamID::arpOn, getParamRaw(ParamID::arpOn) < 0.5f ? 1.0f : 0.0f); });
            addSwitch("MODE", Sw::ProphetButton, jDark, jRed, 0.141f, byMid, 0.024f, bhMid,
                [this]() { return static_cast<int>(std::round(getParamRaw(ParamID::arpMode))) == 2; },
                [this]() {
                    int m = (static_cast<int>(std::round(getParamRaw(ParamID::arpMode))) + 1) % 3;
                    setParamRaw(ParamID::arpMode, static_cast<float>(m));
                });
            addCtrl(ParamID::arpRate, "RATE", St::VerticalFader, jChar, 0.166f, fy, 0.026f, fh);

            // 3. LFO (Burnt Red-Orange Stripe, x: 0.198..0.258)
            addCtrl(ParamID::lfoRate(1),   "RATE",  St::VerticalFader, jChar, 0.201f, fy, 0.027f, fh);
            addCtrl(ParamID::vintageDrift, "DRIFT", St::VerticalFader, jChar, 0.229f, fy, 0.027f, fh);

            // 4. DCO (Burnt Red-Orange Stripe, x: 0.262..0.440)
            addCtrl(ParamID::modAmt(2),    "LFO",   St::VerticalFader, jChar, 0.265f, fy, 0.026f, fh);
            addCtrl(ParamID::oscAWarpAmt,  "PWM",   St::VerticalFader, jChar, 0.292f, fy, 0.026f, fh);
            // Iconic Juno-60 Waveform Button Trio: PLS (Cream) + SAW (Cream) + SUB (Orange) with Red LEDs above!
            addSwitch("PLS", Sw::ProphetButton, jCream, jRed, 0.320f, byMid, 0.022f, bhMid,
                [this]() { return getParamRaw(ParamID::oscAWtPos) > 0.80f; },
                [this]() { setParamRaw(ParamID::oscAWtPos, 0.96f); });
            addSwitch("SAW", Sw::ProphetButton, jCream, jRed, 0.343f, byMid, 0.022f, bhMid,
                [this]() { return getParamRaw(ParamID::oscAWtPos) <= 0.80f; },
                [this]() { setParamRaw(ParamID::oscAWtPos, 0.66f); });
            addSwitch("SUB", Sw::ProphetButton, jAmb,   jRed, 0.366f, byMid, 0.022f, bhMid,
                [this]() { return getParamRaw(ParamID::subOn) >= 0.5f; },
                [this]() { setParamRaw(ParamID::subOn, getParamRaw(ParamID::subOn) < 0.5f ? 1.0f : 0.0f); });
            addCtrl(ParamID::subLevel,     "SUB",   St::VerticalFader, jChar, 0.389f, fy, 0.025f, fh);
            addCtrl(ParamID::noiseLevel,   "NOISE", St::VerticalFader, jChar, 0.414f, fy, 0.025f, fh);

            // 5. HPF (Burnt Red-Orange Stripe, x: 0.444..0.478)
            addCtrl(ParamID::flt2Cutoff,   "FREQ",  St::VerticalFader, jChar, 0.448f, fy, 0.026f, fh);

            // 6. VCF (Burnt Red-Orange Stripe, x: 0.482..0.616)
            addCtrl(ParamID::fltCutoff,    "FREQ",  St::VerticalFader, jChar, 0.485f, fy, 0.026f, fh);
            addCtrl(ParamID::fltRes,       "RES",   St::VerticalFader, jChar, 0.511f, fy, 0.026f, fh);
            addCtrl(ParamID::modAmt(1),    "ENV",   St::VerticalFader, jChar, 0.537f, fy, 0.026f, fh);
            addCtrl(ParamID::modAmt(3),    "LFO",   St::VerticalFader, jChar, 0.563f, fy, 0.026f, fh);
            addCtrl(ParamID::fltKeytrack,  "KYBD",  St::VerticalFader, jChar, 0.589f, fy, 0.026f, fh);

            // 7. VCA (Burnt Red-Orange Stripe, x: 0.620..0.654)
            addCtrl(ParamID::masterGain,   "LEVEL", St::VerticalFader, jChar, 0.624f, fy, 0.026f, fh);

            // 8. ENV (Burnt Red-Orange Stripe, x: 0.658..0.752)
            addCtrl(ParamID::envAttack(1), "A",     St::VerticalFader, jChar, 0.660f, fy, 0.023f, fh);
            addCtrl(ParamID::envDecay(1),  "D",     St::VerticalFader, jChar, 0.683f, fy, 0.023f, fh);
            addCtrl(ParamID::envSustain(1),"S",     St::VerticalFader, jChar, 0.706f, fy, 0.023f, fh);
            addCtrl(ParamID::envRelease(1),"R",     St::VerticalFader, jChar, 0.729f, fy, 0.023f, fh);

            // 9. CHORUS (Burnt Red-Orange Stripe, x: 0.756..0.822) — ICONIC JUNO-60 OFF / I / II BUTTON TRIO!
            addSwitch("OFF", Sw::ProphetButton, jCream, jDark, 0.759f, byMid, 0.020f, bhMid,
                [this]() { return getParamRaw(ParamID::fxChorusOn) < 0.5f; },
                [this]() { setParamRaw(ParamID::fxChorusOn, 0.0f); });
            addSwitch("I",   Sw::ProphetButton, jCream, jRed,  0.780f, byMid, 0.020f, bhMid,
                [this]() { return getParamRaw(ParamID::fxChorusOn) >= 0.5f && getParamRaw(ParamID::fxChorusDepth) < 0.62f; },
                [this]() {
                    setParamRaw(ParamID::fxChorusOn, 1.0f); setParamRaw(ParamID::fxChorusRate, 0.42f);
                    setParamRaw(ParamID::fxChorusDepth, 0.48f); setParamRaw(ParamID::fxChorusMix, 0.44f);
                });
            addSwitch("II",  Sw::ProphetButton, jAmb,   jRed,  0.801f, byMid, 0.020f, bhMid,
                [this]() { return getParamRaw(ParamID::fxChorusOn) >= 0.5f && getParamRaw(ParamID::fxChorusDepth) >= 0.62f; },
                [this]() {
                    setParamRaw(ParamID::fxChorusOn, 1.0f); setParamRaw(ParamID::fxChorusRate, 0.72f);
                    setParamRaw(ParamID::fxChorusDepth, 0.78f); setParamRaw(ParamID::fxChorusMix, 0.64f);
                });

            // 10. MEMORY (Electric Blue Stripe, x: 0.826..0.978) — Red 2-Digit LED + Top Bank/FX + 8 Cream Patch Buttons!
            // Top Row right of 2-Digit Red LED: HALL / DLY / SHIM / MAN / WRT!
            addSwitch("HALL", Sw::ProphetButton, jGrey,  jRed, 0.876f, 0.360f, 0.020f, 0.185f,
                [this]() { return getParamRaw(ParamID::fxReverbOn) >= 0.5f; },
                [this]() { setParamRaw(ParamID::fxReverbOn, getParamRaw(ParamID::fxReverbOn) < 0.5f ? 1.0f : 0.0f); });
            addSwitch("DLY",  Sw::ProphetButton, jGrey,  jRed, 0.896f, 0.360f, 0.020f, 0.185f,
                [this]() { return getParamRaw(ParamID::fxDelayOn) >= 0.5f; },
                [this]() { setParamRaw(ParamID::fxDelayOn, getParamRaw(ParamID::fxDelayOn) < 0.5f ? 1.0f : 0.0f); });
            addSwitch("UNI",  Sw::ProphetButton, jGrey,  jRed, 0.916f, 0.360f, 0.020f, 0.185f,
                [this]() { return static_cast<int>(std::round(getParamRaw(ParamID::oscAUnison))) > 1; },
                [this]() {
                    int u = static_cast<int>(std::round(getParamRaw(ParamID::oscAUnison)));
                    setParamRaw(ParamID::oscAUnison, u > 1 ? 1.0f : 4.0f);
                });
            addSwitch("MAN",  Sw::ProphetButton, jCream, jRed, 0.937f, 0.360f, 0.019f, 0.185f,
                []() { return false; },
                [this]() { setParamRaw(ParamID::fltCutoff, 3200.0f); setParamRaw(ParamID::fltRes, 0.15f); });
            addSwitch("WRT",  Sw::ProphetButton, jAmb,   jRed, 0.957f, 0.360f, 0.019f, 0.185f,
                [this]() { return getParamRaw(ParamID::fxVhsOn) >= 0.5f; },
                [this]() { setParamRaw(ParamID::fxVhsOn, getParamRaw(ParamID::fxVhsOn) < 0.5f ? 1.0f : 0.0f); });

            // Bottom Row: 8 Iconic Cream-Yellow Juno-60 PATCH NUMBER Buttons (1..8 -> updates red 2-digit LED 11..18!)
            auto applyJunoPatch = [this](int idx)
            {
                juno60PatchNum = 11 + idx;
                switch (idx)
                {
                    case 0: // 11 Warm Dream Pad (Chorus II!)
                        setParamRaw(ParamID::oscAOct, 0.0f); setParamRaw(ParamID::oscAWtPos, 0.66f); setParamRaw(ParamID::oscAWarpAmt, 0.38f);
                        setParamRaw(ParamID::subOn, 1.0f); setParamRaw(ParamID::subLevel, 0.25f);
                        setParamRaw(ParamID::flt2Cutoff, 110.0f); setParamRaw(ParamID::fltCutoff, 1450.0f); setParamRaw(ParamID::fltRes, 0.20f);
                        setParamRaw(ParamID::envAttack(1), 0.32f); setParamRaw(ParamID::envRelease(1), 1.45f);
                        setParamRaw(ParamID::fxChorusOn, 1.0f); setParamRaw(ParamID::fxChorusDepth, 0.78f); setParamRaw(ParamID::fxChorusMix, 0.62f);
                        setParamRaw(ParamID::fxReverbOn, 1.0f);
                        break;
                    case 1: // 12 Classic Juno Strings (Chorus II)
                        setParamRaw(ParamID::oscAOct, 0.0f); setParamRaw(ParamID::oscAWtPos, 0.94f); setParamRaw(ParamID::oscAWarpAmt, 0.55f);
                        setParamRaw(ParamID::subOn, 0.0f); setParamRaw(ParamID::flt2Cutoff, 180.0f);
                        setParamRaw(ParamID::fltCutoff, 2850.0f); setParamRaw(ParamID::fltRes, 0.16f);
                        setParamRaw(ParamID::envAttack(1), 0.24f); setParamRaw(ParamID::envRelease(1), 1.15f);
                        setParamRaw(ParamID::fxChorusOn, 1.0f); setParamRaw(ParamID::fxChorusDepth, 0.78f); setParamRaw(ParamID::fxReverbOn, 1.0f);
                        break;
                    case 2: // 13 Punchy Juno Sub Bass (Chorus OFF)
                        setParamRaw(ParamID::oscAOct, -1.0f); setParamRaw(ParamID::oscAWtPos, 0.66f);
                        setParamRaw(ParamID::subOn, 1.0f); setParamRaw(ParamID::subLevel, 0.68f);
                        setParamRaw(ParamID::flt2Cutoff, 28.0f); setParamRaw(ParamID::fltCutoff, 440.0f); setParamRaw(ParamID::fltRes, 0.28f);
                        setParamRaw(ParamID::modAmt(1), 0.58f); setParamRaw(ParamID::envAttack(1), 0.003f); setParamRaw(ParamID::envDecay(1), 0.42f);
                        setParamRaw(ParamID::fxChorusOn, 0.0f);
                        break;
                    case 3: // 14 80s Synthwave Poly Brass (Chorus I)
                        setParamRaw(ParamID::oscAOct, 0.0f); setParamRaw(ParamID::oscAWtPos, 0.66f);
                        setParamRaw(ParamID::subOn, 1.0f); setParamRaw(ParamID::subLevel, 0.34f);
                        setParamRaw(ParamID::flt2Cutoff, 85.0f); setParamRaw(ParamID::fltCutoff, 1180.0f); setParamRaw(ParamID::fltRes, 0.24f);
                        setParamRaw(ParamID::modAmt(1), 0.52f); setParamRaw(ParamID::envAttack(1), 0.032f); setParamRaw(ParamID::envRelease(1), 0.55f);
                        setParamRaw(ParamID::fxChorusOn, 1.0f); setParamRaw(ParamID::fxChorusDepth, 0.48f); setParamRaw(ParamID::fxReverbOn, 1.0f);
                        break;
                    case 4: // 15 Snappy Synthwave Arp Pluck
                        setParamRaw(ParamID::oscAOct, 0.0f); setParamRaw(ParamID::oscAWtPos, 0.94f);
                        setParamRaw(ParamID::subOn, 1.0f); setParamRaw(ParamID::subLevel, 0.28f);
                        setParamRaw(ParamID::fltCutoff, 680.0f); setParamRaw(ParamID::fltRes, 0.36f); setParamRaw(ParamID::modAmt(1), 0.68f);
                        setParamRaw(ParamID::envAttack(1), 0.002f); setParamRaw(ParamID::envDecay(1), 0.28f); setParamRaw(ParamID::envSustain(1), 0.12f);
                        setParamRaw(ParamID::fxChorusOn, 1.0f); setParamRaw(ParamID::fxDelayOn, 1.0f);
                        break;
                    case 5: // 16 Lo-Fi Vintage Keys (Chorus I + VHS!)
                        setParamRaw(ParamID::oscAOct, 0.0f); setParamRaw(ParamID::oscAWtPos, 0.90f);
                        setParamRaw(ParamID::fltCutoff, 1320.0f); setParamRaw(ParamID::fltRes, 0.22f);
                        setParamRaw(ParamID::envAttack(1), 0.006f); setParamRaw(ParamID::envDecay(1), 0.65f); setParamRaw(ParamID::envSustain(1), 0.32f);
                        setParamRaw(ParamID::fxChorusOn, 1.0f); setParamRaw(ParamID::fxChorusDepth, 0.48f); setParamRaw(ParamID::fxVhsOn, 1.0f);
                        break;
                    case 6: // 17 Resonant Juno Organ
                        setParamRaw(ParamID::oscAOct, 0.0f); setParamRaw(ParamID::oscAWtPos, 0.96f);
                        setParamRaw(ParamID::subOn, 1.0f); setParamRaw(ParamID::subLevel, 0.55f);
                        setParamRaw(ParamID::fltCutoff, 2100.0f); setParamRaw(ParamID::fltRes, 0.42f);
                        setParamRaw(ParamID::envAttack(1), 0.005f); setParamRaw(ParamID::envSustain(1), 0.92f); setParamRaw(ParamID::envRelease(1), 0.18f);
                        setParamRaw(ParamID::fxChorusOn, 1.0f); setParamRaw(ParamID::fxChorusDepth, 0.48f);
                        break;
                    default: // 18 Liquid PWM Lead
                        setParamRaw(ParamID::oscAOct, 0.0f); setParamRaw(ParamID::oscAWtPos, 0.96f); setParamRaw(ParamID::oscAWarpAmt, 0.65f);
                        setParamRaw(ParamID::fltCutoff, 3600.0f); setParamRaw(ParamID::fltRes, 0.34f);
                        setParamRaw(ParamID::envAttack(1), 0.005f); setParamRaw(ParamID::envRelease(1), 0.38f);
                        setParamRaw(ParamID::fxChorusOn, 1.0f); setParamRaw(ParamID::fxChorusDepth, 0.78f); setParamRaw(ParamID::fxDelayOn, 1.0f);
                        break;
                }
                repaint();
            };

            for (int p = 0; p < 8; ++p)
            {
                addSwitch(juce::String(p + 1), Sw::ProphetButton, jCream, jRed,
                    0.828f + static_cast<float>(p) * 0.0186f, 0.595f, 0.0178f, 0.175f,
                    [this, p]() { return juno60PatchNum == (11 + p); },
                    [applyJunoPatch, p]() { applyJunoPatch(p); });
            }
            break;
        }

        case Model_TitanXa: // Oberheim OB-Xa (1981) — Photo-Faithful Walnut Cheeks + Dense Blue Pinstripes + Hollow Logo + 6-Col OB Panel + Programmer!
        {
            const juce::Colour obInk(0xFFECF2FA);
            const juce::Colour obBtn(0xFF1F2228);
            const juce::Colour obRed(0xFFFF3026);
            const juce::Colour obBlue(0xFF348AE6);

            const float r1k = 0.232f, kh = 0.165f;
            const float bh  = 0.135f;

            // === 1. MANUAL (x: 0.022..0.148): VOLUME / BALANCE + 3 FX BUTTONS + MASTER TUNE ===
            addCtrl(ParamID::masterGain,   "VOLUME",  St::KnobProphetBlack, obInk, 0.026f, r1k, 0.056f, kh);
            addCtrl(ParamID::vintageDrift, "BALANCE", St::KnobProphetBlack, obInk, 0.086f, r1k, 0.056f, kh);
            addSwitch("CHOR", Sw::ProphetButton, obBtn, obRed, 0.030f, 0.425f, 0.034f, bh,
                [this]() { return getParamRaw(ParamID::fxChorusOn) >= 0.5f; },
                [this]() { setParamRaw(ParamID::fxChorusOn, getParamRaw(ParamID::fxChorusOn) < 0.5f ? 1.0f : 0.0f); });
            addSwitch("DLY",  Sw::ProphetButton, obBtn, obRed, 0.068f, 0.425f, 0.034f, bh,
                [this]() { return getParamRaw(ParamID::fxDelayOn) >= 0.5f; },
                [this]() { setParamRaw(ParamID::fxDelayOn, getParamRaw(ParamID::fxDelayOn) < 0.5f ? 1.0f : 0.0f); });
            addSwitch("HALL", Sw::ProphetButton, obBtn, obRed, 0.106f, 0.425f, 0.034f, bh,
                [this]() { return getParamRaw(ParamID::fxReverbOn) >= 0.5f; },
                [this]() { setParamRaw(ParamID::fxReverbOn, getParamRaw(ParamID::fxReverbOn) < 0.5f ? 1.0f : 0.0f); });
            addCtrl(ParamID::oscAFine, "MASTER TUNE", St::KnobProphetBlack, obInk, 0.048f, 0.618f, 0.072f, kh);

            // === 2. CONTROL (x: 0.156..0.236): PORTAMENTO + UNISON + OSC 2 DETUNE ===
            addCtrl(ParamID::glideTime, "PORTA",  St::KnobProphetBlack, obInk, 0.166f, r1k, 0.060f, kh);
            addSwitch("UNISON", Sw::ProphetButton, obBtn, obRed, 0.176f, 0.425f, 0.040f, bh,
                [this]() { return static_cast<int>(std::round(getParamRaw(ParamID::oscAUnison))) > 1; },
                [this]() {
                    int u = static_cast<int>(std::round(getParamRaw(ParamID::oscAUnison)));
                    setParamRaw(ParamID::oscAUnison, u > 1 ? 1.0f : 4.0f);
                    setParamRaw(ParamID::oscADetune, 0.25f);
                });
            addCtrl(ParamID::oscBFine, "OSC2 DET", St::KnobProphetBlack, obInk, 0.166f, 0.618f, 0.060f, kh);

            // === 3. MODULATION (x: 0.244..0.410): LFO RATE / FREQ DEPTH / PW DEPTH + 3x3 OB MATRIX! ===
            addCtrl(ParamID::lfoRate(1), "RATE",   St::KnobProphetBlack, obInk, 0.248f, r1k, 0.052f, kh);
            addCtrl(ParamID::modAmt(2),  "FREQ D", St::KnobProphetBlack, obInk, 0.302f, r1k, 0.052f, kh);
            addCtrl(ParamID::modAmt(3),  "PW D",   St::KnobProphetBlack, obInk, 0.356f, r1k, 0.052f, kh);

            // Row 1 of OB-Xa Modulation switches
            addSwitch("SINE", Sw::ProphetButton, obBtn, obRed, 0.256f, 0.415f, 0.036f, bh,
                [this]() { return static_cast<int>(std::round(getParamRaw(ParamID::lfoShape(1)))) == 0; },
                [this]() { setParamRaw(ParamID::lfoShape(1), 0.0f); });
            addSwitch("OSC 1", Sw::ProphetButton, obBtn, obRed, 0.310f, 0.415f, 0.036f, bh,
                [this]() { return static_cast<int>(std::round(getParamRaw(ParamID::modDst(2)))) == ModDst_OscAPitch; },
                [this]() { setParamRaw(ParamID::modSrc(2), static_cast<float>(ModSrc_Lfo1)); setParamRaw(ParamID::modDst(2), static_cast<float>(ModDst_OscAPitch)); });
            addSwitch("PW 1", Sw::ProphetButton, obBtn, obRed, 0.364f, 0.415f, 0.036f, bh,
                [this]() { return static_cast<int>(std::round(getParamRaw(ParamID::modDst(3)))) == ModDst_OscAWarp; },
                [this]() { setParamRaw(ParamID::modSrc(3), static_cast<float>(ModSrc_Lfo1)); setParamRaw(ParamID::modDst(3), static_cast<float>(ModDst_OscAWarp)); });

            // Row 2
            addSwitch("SQR",  Sw::ProphetButton, obBtn, obRed, 0.256f, 0.555f, 0.036f, bh,
                [this]() { return static_cast<int>(std::round(getParamRaw(ParamID::lfoShape(1)))) == 4; },
                [this]() { setParamRaw(ParamID::lfoShape(1), 4.0f); });
            addSwitch("OSC 2", Sw::ProphetButton, obBtn, obRed, 0.310f, 0.555f, 0.036f, bh,
                [this]() { return static_cast<int>(std::round(getParamRaw(ParamID::modDst(2)))) == ModDst_OscBPitch; },
                [this]() { setParamRaw(ParamID::modSrc(2), static_cast<float>(ModSrc_Lfo1)); setParamRaw(ParamID::modDst(2), static_cast<float>(ModDst_OscBPitch)); });
            addSwitch("PW 2", Sw::ProphetButton, obBtn, obRed, 0.364f, 0.555f, 0.036f, bh,
                [this]() { return static_cast<int>(std::round(getParamRaw(ParamID::modDst(3)))) == ModDst_OscBWarp; },
                [this]() { setParamRaw(ParamID::modSrc(3), static_cast<float>(ModSrc_Lfo1)); setParamRaw(ParamID::modDst(3), static_cast<float>(ModDst_OscBWarp)); });

            // Row 3
            addSwitch("S&H",  Sw::ProphetButton, obBtn, obRed, 0.256f, 0.695f, 0.036f, bh,
                [this]() { return static_cast<int>(std::round(getParamRaw(ParamID::lfoShape(1)))) == 5; },
                [this]() { setParamRaw(ParamID::lfoShape(1), 5.0f); });
            addSwitch("FILT", Sw::ProphetButton, obBtn, obRed, 0.310f, 0.695f, 0.036f, bh,
                [this]() { return static_cast<int>(std::round(getParamRaw(ParamID::modDst(2)))) == ModDst_FltCutoff; },
                [this]() { setParamRaw(ParamID::modSrc(2), static_cast<float>(ModSrc_Lfo1)); setParamRaw(ParamID::modDst(2), static_cast<float>(ModDst_FltCutoff)); });
            addSwitch("SUB",  Sw::ProphetButton, obBtn, obRed, 0.364f, 0.695f, 0.036f, bh,
                [this]() { return getParamRaw(ParamID::subOn) >= 0.5f; },
                [this]() { setParamRaw(ParamID::subOn, getParamRaw(ParamID::subOn) < 0.5f ? 1.0f : 0.0f); });

            // === 4. OSCILLATORS (x: 0.418..0.580, Top Half): FREQ 1 / PW / FREQ 2 + 6 OB WAVE/SYNC SWITCHES ===
            addCtrl(ParamID::oscAOct,     "FREQ 1", St::KnobProphetBlack, obInk, 0.422f, r1k, 0.052f, kh);
            addCtrl(ParamID::oscAWarpAmt, "P-WID",  St::KnobProphetBlack, obInk, 0.474f, r1k, 0.052f, kh);
            addCtrl(ParamID::oscBSemi,    "FREQ 2", St::KnobProphetBlack, obInk, 0.526f, r1k, 0.052f, kh);

            addSwitch("SAW1", Sw::ProphetButton, obBtn, obRed, 0.421f, 0.418f, 0.0255f, bh,
                [this]() { return getParamRaw(ParamID::oscAWtPos) <= 0.82f; },
                [this]() { setParamRaw(ParamID::oscAWtPos, 0.66f); });
            addSwitch("PLS1", Sw::ProphetButton, obBtn, obRed, 0.447f, 0.418f, 0.0255f, bh,
                [this]() { return getParamRaw(ParamID::oscAWtPos) > 0.82f; },
                [this]() { setParamRaw(ParamID::oscAWtPos, 0.96f); });
            addSwitch("SYNC", Sw::ProphetButton, obBtn, obRed, 0.474f, 0.418f, 0.0255f, bh,
                [this]() { return static_cast<int>(std::round(getParamRaw(ParamID::oscAWarpMode))) == 1; },
                [this]() {
                    bool on = static_cast<int>(std::round(getParamRaw(ParamID::oscAWarpMode))) == 1;
                    setParamRaw(ParamID::oscAWarpMode, on ? 0.0f : 1.0f);
                });
            addSwitch("XMOD", Sw::ProphetButton, obBtn, obRed, 0.500f, 0.418f, 0.0255f, bh,
                [this]() { return static_cast<int>(std::round(getParamRaw(ParamID::oscAWarpMode))) == 5; },
                [this]() {
                    bool on = static_cast<int>(std::round(getParamRaw(ParamID::oscAWarpMode))) == 5;
                    setParamRaw(ParamID::oscAWarpMode, on ? 0.0f : 5.0f);
                });
            addSwitch("SAW2", Sw::ProphetButton, obBtn, obRed, 0.527f, 0.418f, 0.0255f, bh,
                [this]() { return getParamRaw(ParamID::oscBWtPos) <= 0.82f; },
                [this]() { setParamRaw(ParamID::oscBWtPos, 0.66f); });
            addSwitch("PLS2", Sw::ProphetButton, obBtn, obRed, 0.553f, 0.418f, 0.0255f, bh,
                [this]() { return getParamRaw(ParamID::oscBWtPos) > 0.82f; },
                [this]() { setParamRaw(ParamID::oscBWtPos, 0.96f); });

            // === 5. FILTER (x: 0.588..0.754, Top Half): FREQ / RES / MOD + 6 OB FILTER SWITCHES (incl. 4-POLE!) ===
            addCtrl(ParamID::fltCutoff, "FREQ",  St::KnobProphetBlack, obInk, 0.592f, r1k, 0.052f, kh);
            addCtrl(ParamID::fltRes,    "RESON", St::KnobProphetBlack, obInk, 0.646f, r1k, 0.052f, kh);
            addCtrl(ParamID::modAmt(1), "MOD",   St::KnobProphetBlack, obInk, 0.700f, r1k, 0.052f, kh);

            addSwitch("OSC1", Sw::ProphetButton, obBtn, obRed, 0.591f, 0.418f, 0.026f, bh,
                [this]() { return getParamRaw(ParamID::oscAOn) >= 0.5f; },
                [this]() { setParamRaw(ParamID::oscAOn, getParamRaw(ParamID::oscAOn) < 0.5f ? 1.0f : 0.0f); });
            addSwitch("OSC2", Sw::ProphetButton, obBtn, obRed, 0.618f, 0.418f, 0.026f, bh,
                [this]() { return getParamRaw(ParamID::oscBOn) >= 0.5f; },
                [this]() { setParamRaw(ParamID::oscBOn, getParamRaw(ParamID::oscBOn) < 0.5f ? 1.0f : 0.0f); });
            addSwitch("NOIS", Sw::ProphetButton, obBtn, obRed, 0.645f, 0.418f, 0.026f, bh,
                [this]() { return getParamRaw(ParamID::noiseOn) >= 0.5f; },
                [this]() { setParamRaw(ParamID::noiseOn, getParamRaw(ParamID::noiseOn) < 0.5f ? 1.0f : 0.0f); setParamRaw(ParamID::noiseLevel, 0.22f); });
            addSwitch("4-PL", Sw::ProphetButton, obBtn, obRed, 0.672f, 0.418f, 0.026f, bh,
                [this]() { return static_cast<int>(std::round(getParamRaw(ParamID::fltMode))) == 1; },
                [this]() {
                    int m = static_cast<int>(std::round(getParamRaw(ParamID::fltMode)));
                    setParamRaw(ParamID::fltMode, m == 1 ? 0.0f : 1.0f); // Iconic OB-Xa 12dB SEM <-> 24dB 4-Pole Curtis!
                });
            addSwitch("TRK",  Sw::ProphetButton, obBtn, obRed, 0.699f, 0.418f, 0.026f, bh,
                [this]() { return getParamRaw(ParamID::fltKeytrack) >= 0.45f; },
                [this]() { setParamRaw(ParamID::fltKeytrack, getParamRaw(ParamID::fltKeytrack) >= 0.45f ? 0.0f : 0.78f); });
            addSwitch("FAT",  Sw::ProphetButton, obBtn, obRed, 0.726f, 0.418f, 0.026f, bh,
                [this]() { return getParamRaw(ParamID::fltFat) >= 0.35f; },
                [this]() { setParamRaw(ParamID::fltFat, getParamRaw(ParamID::fltFat) >= 0.35f ? 0.12f : 0.58f); });

            // === 6. ENVELOPES (x: 0.762..0.974): 2 Rows x 4 Fluted OB Knobs (FILTER ENV + LOUDNESS ENV!) ===
            const float ekw = 0.052f;
            addCtrl(ParamID::envAttack(2),  "ATK", St::KnobProphetBlack, obInk, 0.764f + 0 * ekw, 0.232f, ekw, kh);
            addCtrl(ParamID::envDecay(2),   "DEC", St::KnobProphetBlack, obInk, 0.764f + 1 * ekw, 0.232f, ekw, kh);
            addCtrl(ParamID::envSustain(2), "SUS", St::KnobProphetBlack, obInk, 0.764f + 2 * ekw, 0.232f, ekw, kh);
            addCtrl(ParamID::envRelease(2), "REL", St::KnobProphetBlack, obInk, 0.764f + 3 * ekw, 0.232f, ekw, kh);

            addCtrl(ParamID::envAttack(1),  "ATK", St::KnobProphetBlack, obInk, 0.764f + 0 * ekw, 0.408f, ekw, kh);
            addCtrl(ParamID::envDecay(1),   "DEC", St::KnobProphetBlack, obInk, 0.764f + 1 * ekw, 0.408f, ekw, kh);
            addCtrl(ParamID::envSustain(1), "SUS", St::KnobProphetBlack, obInk, 0.764f + 2 * ekw, 0.408f, ekw, kh);
            addCtrl(ParamID::envRelease(1), "REL", St::KnobProphetBlack, obInk, 0.764f + 3 * ekw, 0.408f, ekw, kh);

            // === 7. LOWER-RIGHT: KEYBOARD (4 Switches) + ICONIC 12-BUTTON OB-Xa PROGRAMMER STRIP! ===
            const float prY = 0.652f;
            addSwitch("POLY", Sw::ProphetButton, obBtn, obRed, 0.423f, prY, 0.028f, bh,
                [this]() { return static_cast<int>(std::round(getParamRaw(ParamID::polyMode))) == 0; },
                [this]() { setParamRaw(ParamID::polyMode, 0.0f); });
            addSwitch("MONO", Sw::ProphetButton, obBtn, obRed, 0.453f, prY, 0.028f, bh,
                [this]() { return static_cast<int>(std::round(getParamRaw(ParamID::polyMode))) == 1; },
                [this]() { setParamRaw(ParamID::polyMode, 1.0f); });
            addSwitch("CHRD", Sw::ProphetButton, obBtn, obRed, 0.483f, prY, 0.028f, bh,
                [this]() { return static_cast<int>(std::round(getParamRaw(ParamID::chordMode))) > 0; },
                [this]() { setParamRaw(ParamID::chordMode, static_cast<int>(std::round(getParamRaw(ParamID::chordMode))) > 0 ? 0.0f : 3.0f); });
            addSwitch("ARP",  Sw::ProphetButton, obBtn, obRed, 0.513f, prY, 0.028f, bh,
                [this]() { return getParamRaw(ParamID::arpOn) >= 0.5f; },
                [this]() { setParamRaw(ParamID::arpOn, getParamRaw(ParamID::arpOn) < 0.5f ? 1.0f : 0.0f); });

            // PROGRAMMER: MANUAL + A/B/C + 1..8 Iconic Inline OB-Xa Program Buttons!
            auto applyObXaProg = [this](int idx)
            {
                obXaProgIdx = juce::jlimit(0, 7, idx);
                switch (obXaProgIdx)
                {
                    case 0: // 1: Van Halen "Jump" Stadium Brass!
                        setParamRaw(ParamID::oscAOct, 0.0f); setParamRaw(ParamID::oscAWtPos, 0.66f); setParamRaw(ParamID::oscBWtPos, 0.66f);
                        setParamRaw(ParamID::oscBSemi, 0.0f); setParamRaw(ParamID::oscBFine, 12.0f); setParamRaw(ParamID::oscAUnison, 1.0f);
                        setParamRaw(ParamID::fltMode, 0.0f); setParamRaw(ParamID::fltCutoff, 3200.0f); setParamRaw(ParamID::fltRes, 0.16f);
                        setParamRaw(ParamID::fltFat, 0.52f); setParamRaw(ParamID::modAmt(1), 0.34f);
                        setParamRaw(ParamID::envAttack(1), 0.008f); setParamRaw(ParamID::envRelease(1), 0.42f);
                        setParamRaw(ParamID::vintageDrift, 0.42f); setParamRaw(ParamID::fxChorusOn, 0.0f); setParamRaw(ParamID::fxReverbOn, 1.0f);
                        break;
                    case 1: // 2: Lush Wide OB-Xa Stereo Strings
                        setParamRaw(ParamID::oscAOct, 0.0f); setParamRaw(ParamID::oscAWtPos, 0.66f); setParamRaw(ParamID::oscBWtPos, 0.92f);
                        setParamRaw(ParamID::oscBFine, 15.0f); setParamRaw(ParamID::fltMode, 0.0f);
                        setParamRaw(ParamID::fltCutoff, 2600.0f); setParamRaw(ParamID::fltRes, 0.18f);
                        setParamRaw(ParamID::envAttack(1), 0.34f); setParamRaw(ParamID::envRelease(1), 1.45f);
                        setParamRaw(ParamID::fxChorusOn, 1.0f); setParamRaw(ParamID::fxReverbOn, 1.0f);
                        break;
                    case 2: // 3: 12dB SEM Silky Analog Pad
                        setParamRaw(ParamID::oscAWtPos, 0.92f); setParamRaw(ParamID::oscBWtPos, 0.66f);
                        setParamRaw(ParamID::oscBFine, 11.0f); setParamRaw(ParamID::fltMode, 0.0f);
                        setParamRaw(ParamID::fltCutoff, 1150.0f); setParamRaw(ParamID::fltRes, 0.28f);
                        setParamRaw(ParamID::envAttack(1), 0.48f); setParamRaw(ParamID::envRelease(1), 1.85f);
                        setParamRaw(ParamID::fxChorusOn, 1.0f); setParamRaw(ParamID::fxReverbOn, 1.0f);
                        break;
                    case 3: // 4: 24dB 4-Pole Punchy Synth Brass
                        setParamRaw(ParamID::oscAWtPos, 0.66f); setParamRaw(ParamID::oscBWtPos, 0.66f);
                        setParamRaw(ParamID::fltMode, 1.0f); setParamRaw(ParamID::fltCutoff, 980.0f); setParamRaw(ParamID::fltRes, 0.24f);
                        setParamRaw(ParamID::modAmt(1), 0.62f); setParamRaw(ParamID::envAttack(1), 0.035f); setParamRaw(ParamID::envRelease(1), 0.45f);
                        break;
                    case 4: // 5: Unison Detuned Monster Bass
                        setParamRaw(ParamID::oscAOct, -1.0f); setParamRaw(ParamID::oscAWtPos, 0.66f); setParamRaw(ParamID::oscBWtPos, 0.96f);
                        setParamRaw(ParamID::oscAUnison, 4.0f); setParamRaw(ParamID::oscADetune, 0.22f);
                        setParamRaw(ParamID::fltMode, 1.0f); setParamRaw(ParamID::fltCutoff, 420.0f); setParamRaw(ParamID::fltRes, 0.30f);
                        setParamRaw(ParamID::polyMode, 1.0f);
                        break;
                    case 5: // 6: OB-Xa Hard Sync Screamer Lead
                        setParamRaw(ParamID::oscAOct, 0.0f); setParamRaw(ParamID::oscAWarpMode, 1.0f); setParamRaw(ParamID::oscAWarpAmt, 0.56f);
                        setParamRaw(ParamID::oscBSemi, 7.0f); setParamRaw(ParamID::fltMode, 1.0f);
                        setParamRaw(ParamID::fltCutoff, 4200.0f); setParamRaw(ParamID::fltRes, 0.34f);
                        setParamRaw(ParamID::polyMode, 1.0f); setParamRaw(ParamID::glideTime, 0.14f);
                        break;
                    case 6: // 7: 80s Poly Keys
                        setParamRaw(ParamID::oscAOct, 0.0f); setParamRaw(ParamID::oscAWarpMode, 0.0f); setParamRaw(ParamID::oscAUnison, 1.0f);
                        setParamRaw(ParamID::oscAWtPos, 0.94f); setParamRaw(ParamID::oscBWtPos, 0.66f);
                        setParamRaw(ParamID::fltMode, 0.0f); setParamRaw(ParamID::fltCutoff, 1400.0f); setParamRaw(ParamID::fltRes, 0.24f);
                        setParamRaw(ParamID::envAttack(1), 0.004f); setParamRaw(ParamID::envDecay(1), 0.55f); setParamRaw(ParamID::envSustain(1), 0.25f);
                        setParamRaw(ParamID::polyMode, 0.0f);
                        break;
                    default: // 8: Wide Horizon Cinema Pad
                        setParamRaw(ParamID::oscAOct, 0.0f); setParamRaw(ParamID::oscAWarpMode, 0.0f); setParamRaw(ParamID::oscAUnison, 1.0f);
                        setParamRaw(ParamID::oscBSemi, 12.0f); setParamRaw(ParamID::fltMode, 0.0f);
                        setParamRaw(ParamID::fltCutoff, 1850.0f); setParamRaw(ParamID::fltRes, 0.22f);
                        setParamRaw(ParamID::envAttack(1), 0.55f); setParamRaw(ParamID::envRelease(1), 2.10f);
                        setParamRaw(ParamID::fxChorusOn, 1.0f); setParamRaw(ParamID::fxReverbOn, 1.0f); setParamRaw(ParamID::fxShimmerOn, 1.0f);
                        break;
                }
                repaint();
            };

            addSwitch("MAN", Sw::ProphetButton, obBtn, obRed, 0.558f, prY, 0.028f, bh,
                []() { return false; },
                [this]() { setParamRaw(ParamID::oscAWarpMode, 0.0f); setParamRaw(ParamID::fltCutoff, 2800.0f); });
            addSwitch("A",   Sw::ProphetButton, obBtn, obRed, 0.590f, prY, 0.026f, bh,
                [this]() { return obXaProgIdx < 4; },
                [applyObXaProg]() { applyObXaProg(0); });
            addSwitch("B",   Sw::ProphetButton, obBtn, obRed, 0.618f, prY, 0.026f, bh,
                [this]() { return obXaProgIdx >= 4; },
                [applyObXaProg]() { applyObXaProg(4); });

            for (int p = 0; p < 8; ++p)
            {
                addSwitch(juce::String(p + 1), Sw::ProphetButton, obBtn, obRed,
                    0.654f + static_cast<float>(p) * 0.0335f, prY, 0.030f, bh,
                    [this, p]() { return obXaProgIdx == p; },
                    [applyObXaProg, p]() { applyObXaProg(p); });
            }
            addSwitch("SHIM", Sw::ProphetButton, obBtn, obBlue, 0.932f, prY, 0.032f, bh,
                [this]() { return getParamRaw(ParamID::fxShimmerOn) >= 0.5f; },
                [this]() { setParamRaw(ParamID::fxShimmerOn, getParamRaw(ParamID::fxShimmerOn) < 0.5f ? 1.0f : 0.0f); });
            break;
        }

        case Model_MonolithD: // 1970 Minimoog Model D — Photo-Faithful Oiled Walnut Cabinet + Silver-Cap Moog Knobs + Orange/Blue-Slate Rockers!
        {
            const juce::Colour mSilver(0xFFEAEFF5);
            const juce::Colour mOrange(0xFFE24E22); // Iconic blazing Moog orange-red modulation/kybd rocker!
            const juce::Colour mSlate(0xFF567A8C);  // Iconic vintage Moog blue-slate mixer/output rocker!
            const juce::Colour mRedLed(0xFFFF3824);

            const float r1y = 0.088f, r2y = 0.305f, r3y = 0.522f;
            const float kh  = 0.200f;
            const float rkh = 0.115f;

            // === 1. CONTROLLERS (x: 0.028..0.168) ===
            addCtrl(ParamID::oscAFine,     "TUNE",    St::KnobMoogSkirt, mSilver, 0.068f, r1y, 0.064f, kh);
            addCtrl(ParamID::glideTime,    "GLIDE",   St::KnobMoogSkirt, mSilver, 0.032f, r2y, 0.064f, kh);
            addCtrl(ParamID::modAmt(2),    "MOD MIX", St::KnobMoogSkirt, mSilver, 0.100f, r2y, 0.064f, kh);
            addCtrl(ParamID::lfoRate(1),   "LFO",     St::KnobMoogSkirt, mSilver, 0.032f, r3y, 0.064f, kh);
            addSwitch("LEGATO", Sw::RockerMoog, mOrange, mRedLed, 0.102f, r3y + 0.055f, 0.056f, rkh,
                [this]() { return static_cast<int>(std::round(getParamRaw(ParamID::polyMode))) == 2; },
                [this]() {
                    int m = static_cast<int>(std::round(getParamRaw(ParamID::polyMode)));
                    setParamRaw(ParamID::polyMode, m == 2 ? 1.0f : 2.0f);
                });

            // === 2. OSCILLATOR BANK (x: 0.172..0.382): Orange Mod Rockers + 3 Horizontal Oscillator Rows! ===
            addSwitch("MOD", Sw::RockerMoog, mOrange, mRedLed, 0.175f, 0.215f, 0.036f, rkh,
                [this]() { return getParamRaw(ParamID::modAmt(2)) > 0.08f; },
                [this]() { setParamRaw(ParamID::modSrc(2), static_cast<float>(ModSrc_Lfo1)); setParamRaw(ParamID::modDst(2), static_cast<float>(ModDst_OscAPitch)); setParamRaw(ParamID::modAmt(2), getParamRaw(ParamID::modAmt(2)) > 0.08f ? 0.0f : 0.28f); });
            addSwitch("O3",  Sw::RockerMoog, mOrange, mRedLed, 0.175f, 0.495f, 0.036f, rkh,
                [this]() { return getParamRaw(ParamID::subOn) >= 0.5f; },
                [this]() { setParamRaw(ParamID::subOn, getParamRaw(ParamID::subOn) < 0.5f ? 1.0f : 0.0f); });

            const float okw = 0.054f;
            // OSCILLATOR-1
            addCtrl(ParamID::oscAOct,   "RANGE", St::KnobMoogSkirt, mSilver, 0.214f + 0 * okw, r1y, okw, kh);
            addCtrl(ParamID::oscASemi,  "FREQ",  St::KnobMoogSkirt, mSilver, 0.214f + 1 * okw, r1y, okw, kh);
            addCtrl(ParamID::oscAWtPos, "WAVE",  St::KnobMoogSkirt, mSilver, 0.214f + 2 * okw, r1y, okw, kh);
            // OSCILLATOR-2
            addCtrl(ParamID::oscBOct,   "RANGE", St::KnobMoogSkirt, mSilver, 0.214f + 0 * okw, r2y, okw, kh);
            addCtrl(ParamID::oscBSemi,  "FREQ",  St::KnobMoogSkirt, mSilver, 0.214f + 1 * okw, r2y, okw, kh);
            addCtrl(ParamID::oscBWtPos, "WAVE",  St::KnobMoogSkirt, mSilver, 0.214f + 2 * okw, r2y, okw, kh);
            // OSCILLATOR-3
            addCtrl(ParamID::subOct,    "RANGE", St::KnobMoogSkirt, mSilver, 0.214f + 0 * okw, r3y, okw, kh);
            addCtrl(ParamID::oscBFine,  "DETUN", St::KnobMoogSkirt, mSilver, 0.214f + 1 * okw, r3y, okw, kh);
            addCtrl(ParamID::subShape,  "WAVE",  St::KnobMoogSkirt, mSilver, 0.214f + 2 * okw, r3y, okw, kh);

            // === 3. MIXER (x: 0.386..0.578): 3 OSC Volumes + Blue-Slate ON Rockers + CP3 OVERLOAD & NOISE! ===
            addCtrl(ParamID::oscALevel, "VOL 1", St::KnobMoogSkirt, mSilver, 0.390f, r1y, 0.054f, kh);
            addSwitch("ON", Sw::RockerMoog, mSlate, mSilver, 0.448f, r1y + 0.055f, 0.036f, rkh,
                [this]() { return getParamRaw(ParamID::oscAOn) >= 0.5f; },
                [this]() { setParamRaw(ParamID::oscAOn, getParamRaw(ParamID::oscAOn) < 0.5f ? 1.0f : 0.0f); });

            addCtrl(ParamID::oscBLevel, "VOL 2", St::KnobMoogSkirt, mSilver, 0.390f, r2y, 0.054f, kh);
            addSwitch("ON", Sw::RockerMoog, mSlate, mSilver, 0.448f, r2y + 0.055f, 0.036f, rkh,
                [this]() { return getParamRaw(ParamID::oscBOn) >= 0.5f; },
                [this]() { setParamRaw(ParamID::oscBOn, getParamRaw(ParamID::oscBOn) < 0.5f ? 1.0f : 0.0f); });

            addCtrl(ParamID::subLevel,  "VOL 3", St::KnobMoogSkirt, mSilver, 0.390f, r3y, 0.054f, kh);
            addSwitch("ON", Sw::RockerMoog, mSlate, mSilver, 0.448f, r3y + 0.055f, 0.036f, rkh,
                [this]() { return getParamRaw(ParamID::subOn) >= 0.5f; },
                [this]() { setParamRaw(ParamID::subOn, getParamRaw(ParamID::subOn) < 0.5f ? 1.0f : 0.0f); });

            // Right Mixer Column: CP3 OVERLOAD + NOISE + DRIFT + Blue-Slate Noise Rockers!
            addCtrl(ParamID::fltDrive,     "OVRLD", St::KnobMoogSkirt, mOrange, 0.490f, r1y, 0.054f, kh);
            addCtrl(ParamID::noiseLevel,   "NOISE", St::KnobMoogSkirt, mSilver, 0.490f, r2y, 0.054f, kh);
            addCtrl(ParamID::vintageDrift, "DRIFT", St::KnobMoogSkirt, mSilver, 0.490f, r3y, 0.054f, kh);

            addSwitch("NOIS", Sw::RockerMoog, mSlate, mSilver, 0.544f, r2y + 0.055f, 0.032f, rkh,
                [this]() { return getParamRaw(ParamID::noiseOn) >= 0.5f; },
                [this]() { setParamRaw(ParamID::noiseOn, getParamRaw(ParamID::noiseOn) < 0.5f ? 1.0f : 0.0f); });
            addSwitch("PINK", Sw::RockerMoog, mSlate, mSilver, 0.544f, r3y + 0.055f, 0.032f, rkh,
                [this]() { return static_cast<int>(std::round(getParamRaw(ParamID::noiseType))) == 1; },
                [this]() { setParamRaw(ParamID::noiseType, static_cast<int>(std::round(getParamRaw(ParamID::noiseType))) == 1 ? 0.0f : 1.0f); });

            // === 4. MODIFIERS (x: 0.582..0.806): 3 Blazing Orange Rockers + Filter + Dual Contour Grids! ===
            addSwitch("F-MD", Sw::RockerMoog, mOrange, mRedLed, 0.586f, 0.135f, 0.036f, rkh,
                [this]() { return getParamRaw(ParamID::modAmt(3)) > 0.08f; },
                [this]() { setParamRaw(ParamID::modSrc(3), static_cast<float>(ModSrc_Lfo1)); setParamRaw(ParamID::modDst(3), static_cast<float>(ModDst_FltCutoff)); setParamRaw(ParamID::modAmt(3), getParamRaw(ParamID::modAmt(3)) > 0.08f ? 0.0f : 0.35f); });
            addSwitch("KB 1", Sw::RockerMoog, mOrange, mRedLed, 0.586f, 0.295f, 0.036f, rkh,
                [this]() { return getParamRaw(ParamID::fltKeytrack) >= 0.30f; },
                [this]() { setParamRaw(ParamID::fltKeytrack, getParamRaw(ParamID::fltKeytrack) >= 0.30f ? 0.0f : 0.35f); });
            addSwitch("KB 2", Sw::RockerMoog, mOrange, mRedLed, 0.586f, 0.455f, 0.036f, rkh,
                [this]() { return getParamRaw(ParamID::fltKeytrack) >= 0.60f; },
                [this]() { setParamRaw(ParamID::fltKeytrack, getParamRaw(ParamID::fltKeytrack) >= 0.60f ? 0.35f : 0.72f); });

            const float mkw = 0.058f;
            // FILTER Row 1: CUTOFF / EMPHASIS / CONTOUR
            addCtrl(ParamID::fltCutoff,    "CUTOFF",  St::KnobMoogSkirt, mSilver, 0.626f + 0 * mkw, r1y, mkw, kh);
            addCtrl(ParamID::fltRes,       "EMPHASIS",St::KnobMoogSkirt, mSilver, 0.626f + 1 * mkw, r1y, mkw, kh);
            addCtrl(ParamID::modAmt(1),    "CONTOUR", St::KnobMoogSkirt, mSilver, 0.626f + 2 * mkw, r1y, mkw, kh);
            // FILTER CONTOUR Row 2
            addCtrl(ParamID::envAttack(2), "ATTACK",  St::KnobMoogSkirt, mSilver, 0.626f + 0 * mkw, r2y, mkw, kh);
            addCtrl(ParamID::envDecay(2),  "DECAY",   St::KnobMoogSkirt, mSilver, 0.626f + 1 * mkw, r2y, mkw, kh);
            addCtrl(ParamID::envSustain(2),"SUSTAIN", St::KnobMoogSkirt, mSilver, 0.626f + 2 * mkw, r2y, mkw, kh);
            // LOUDNESS CONTOUR Row 3
            addCtrl(ParamID::envAttack(1), "ATTACK",  St::KnobMoogSkirt, mSilver, 0.626f + 0 * mkw, r3y, mkw, kh);
            addCtrl(ParamID::envDecay(1),  "DECAY",   St::KnobMoogSkirt, mSilver, 0.626f + 1 * mkw, r3y, mkw, kh);
            addCtrl(ParamID::envSustain(1),"SUSTAIN", St::KnobMoogSkirt, mSilver, 0.626f + 2 * mkw, r3y, mkw, kh);

            // === 5. OUTPUT (x: 0.810..0.968): VOLUME + Blue-Slate Rockers + FAT + REL + PHONES JACK + POWER LAMP! ===
            addCtrl(ParamID::masterGain,   "VOLUME",  St::KnobMoogSkirt, mSilver, 0.814f, r1y, 0.058f, kh);
            addSwitch("HALL", Sw::RockerMoog, mSlate, mSilver, 0.876f, r1y + 0.055f, 0.042f, rkh,
                [this]() { return getParamRaw(ParamID::fxReverbOn) >= 0.5f; },
                [this]() { setParamRaw(ParamID::fxReverbOn, getParamRaw(ParamID::fxReverbOn) < 0.5f ? 1.0f : 0.0f); });

            addSwitch("CHOR", Sw::RockerMoog, mSlate, mSilver, 0.818f, r2y + 0.055f, 0.044f, rkh,
                [this]() { return getParamRaw(ParamID::fxChorusOn) >= 0.5f; },
                [this]() { setParamRaw(ParamID::fxChorusOn, getParamRaw(ParamID::fxChorusOn) < 0.5f ? 1.0f : 0.0f); });
            addCtrl(ParamID::fltFat,       "CP3 FAT", St::KnobMoogSkirt, mSilver, 0.866f, r2y, 0.054f, kh);

            addCtrl(ParamID::envRelease(1),"DECAY",   St::KnobMoogSkirt, mSilver, 0.814f, r3y, 0.058f, kh);
            break;
        }

        case Model_Patchwerk2600: // 1978 Black & Orange ARP 2600 — Tolex Case, Horizontal+Vertical White Sliders, Orange Routing & Twin Speakers!
        {
            const juce::Colour arpWht(0xFFEDEAE0); // Authentic ivory-white ARP 2600 slider caps!
            const juce::Colour arpOrg(0xFFE64628); // Blazing ARP vermilion-orange!
            const juce::Colour arpBtn(0xFF1F2126);
            const juce::Colour arpInk(0xFFECEAE4);

            // === TOP ROW (y: 0.048..0.248): GAIN KNOB + HORIZONTAL WHITE-CAP VCO1/2/3/VCF SLIDERS + TOP-RIGHT ADSR! ===
            addCtrl(ParamID::fltDrive,   "GAIN",      St::KnobProphetBlack, arpInk, 0.082f, 0.045f, 0.058f, 0.140f);

            // VCO-1 Horizontal Sliders
            addCtrl(ParamID::oscAOct,    "INIT FREQ", St::HorizontalFader, arpWht, 0.180f, 0.056f, 0.095f, 0.068f);
            addCtrl(ParamID::oscAWtPos,  "WAVEFORM",  St::HorizontalFader, arpWht, 0.180f, 0.132f, 0.095f, 0.068f);

            // VCO-2 Horizontal Sliders
            addCtrl(ParamID::oscBSemi,   "INIT FREQ", St::HorizontalFader, arpWht, 0.286f, 0.050f, 0.095f, 0.058f);
            addCtrl(ParamID::oscBFine,   "FINE TUNE", St::HorizontalFader, arpWht, 0.286f, 0.112f, 0.095f, 0.058f);
            addCtrl(ParamID::oscBWtPos,  "WAVE / PW", St::HorizontalFader, arpWht, 0.286f, 0.174f, 0.095f, 0.058f);

            // VCO-3 Horizontal Sliders
            addCtrl(ParamID::subOct,     "INIT FREQ", St::HorizontalFader, arpWht, 0.392f, 0.056f, 0.095f, 0.068f);
            addCtrl(ParamID::subShape,   "WAVEFORM",  St::HorizontalFader, arpWht, 0.392f, 0.132f, 0.095f, 0.068f);

            // 4012 VCF Horizontal Sliders
            addCtrl(ParamID::fltCutoff,  "INIT FREQ", St::HorizontalFader, arpWht, 0.514f, 0.056f, 0.106f, 0.068f);
            addCtrl(ParamID::fltRes,     "RESONANCE", St::HorizontalFader, arpWht, 0.514f, 0.132f, 0.106f, 0.068f);

            // Top-Right ADSR (4 Tight Vertical White-Cap ARP Sliders — exact photo placement!)
            addCtrl(ParamID::envAttack(1),  "A", St::VerticalFader, arpWht, 0.654f, 0.050f, 0.022f, 0.205f);
            addCtrl(ParamID::envDecay(1),   "D", St::VerticalFader, arpWht, 0.676f, 0.050f, 0.022f, 0.205f);
            addCtrl(ParamID::envSustain(1), "S", St::VerticalFader, arpWht, 0.698f, 0.050f, 0.022f, 0.205f);
            addCtrl(ParamID::envRelease(1), "R", St::VerticalFader, arpWht, 0.720f, 0.050f, 0.022f, 0.205f);

            // Top-Right VCA INITIAL GAIN + OUTPUT PAN/LEVEL!
            addCtrl(ParamID::masterGain,   "INIT GAIN", St::HorizontalFader, arpWht, 0.752f, 0.062f, 0.078f, 0.068f);
            addCtrl(ParamID::vintageDrift, "DRIFT",     St::HorizontalFader, arpWht, 0.840f, 0.062f, 0.090f, 0.068f);

            // === MIDDLE VERTICAL MIX & MODULATION SLIDER ROW (y: 0.365..0.585) ===
            const float my = 0.365f, mh = 0.215f, vw = 0.026f;
            // Ring Modulator
            addCtrl(ParamID::oscAWarpAmt,  "RING", St::VerticalFader, arpWht, 0.106f, my, vw, mh);
            // VCO-1 FM & Level
            addCtrl(ParamID::modAmt(2),    "FM1",  St::VerticalFader, arpWht, 0.184f, my, vw, mh);
            addCtrl(ParamID::oscALevel,    "VCO1", St::VerticalFader, arpWht, 0.228f, my, vw, mh);
            // VCO-2 FM, PWM & Level
            addCtrl(ParamID::modAmt(3),    "FM2",  St::VerticalFader, arpWht, 0.288f, my, vw, mh);
            addCtrl(ParamID::oscBWarpAmt,  "PWM",  St::VerticalFader, arpWht, 0.320f, my, vw, mh);
            addCtrl(ParamID::oscBLevel,    "VCO2", St::VerticalFader, arpWht, 0.352f, my, vw, mh);
            // VCO-3 Sub Level
            addCtrl(ParamID::subLevel,     "VCO3", St::VerticalFader, arpWht, 0.418f, my, vw, mh);
            // 4012 VCF Audio & Control Sliders
            addCtrl(ParamID::modAmt(1),    "ADSR", St::VerticalFader, arpWht, 0.506f, my, vw, mh);
            addCtrl(ParamID::fltKeytrack,  "KYBD", St::VerticalFader, arpWht, 0.542f, my, vw, mh);
            addCtrl(ParamID::fltFat,       "FAT",  St::VerticalFader, arpWht, 0.578f, my, vw, mh);
            // AR Envelope (ENV 2)
            addCtrl(ParamID::envAttack(2), "ATK",  St::VerticalFader, arpWht, 0.658f, my, vw, mh);
            addCtrl(ParamID::envRelease(2),"REL",  St::VerticalFader, arpWht, 0.706f, my, vw, mh);
            // VCA + MIXER + SPRING REVERB
            addCtrl(ParamID::envDecay(2),  "DEC",  St::VerticalFader, arpWht, 0.766f, my, vw, mh);
            addCtrl(ParamID::fxChorusMix,  "CHOR", St::VerticalFader, arpWht, 0.802f, my, vw, mh);
            addCtrl(ParamID::fxDelayMix,   "DLY",  St::VerticalFader, arpWht, 0.854f, my, vw, mh);
            addCtrl(ParamID::fxReverbMix,  "SPRG", St::VerticalFader, arpWht, 0.892f, my, vw, mh);

            // === BOTTOM MODULAR SECTION (y: 0.745..0.935): NOISE GEN + VOLTAGE PROCESSORS + SAMPLE & HOLD! ===
            addCtrl(ParamID::noiseLevel,   "NOIS",  St::VerticalFader,   arpWht, 0.312f, 0.755f, 0.026f, 0.175f);
            addCtrl(ParamID::noisePitch,   "COLR",  St::VerticalFader,   arpWht, 0.340f, 0.755f, 0.026f, 0.175f);

            // Voltage Processors (3 horizontal white sliders + 3 tactile routing switches!)
            addCtrl(ParamID::glideTime,    "LAG / GLIDE", St::HorizontalFader, arpWht, 0.415f, 0.758f, 0.118f, 0.056f);
            addCtrl(ParamID::oscADetune,   "DETUNE",      St::HorizontalFader, arpWht, 0.415f, 0.816f, 0.118f, 0.056f);
            addSwitch("RING", Sw::ProphetButton, arpBtn, arpOrg, 0.418f, 0.874f, 0.036f, 0.068f,
                [this]() { return static_cast<int>(std::round(getParamRaw(ParamID::oscAWarpMode))) == 5; },
                [this]() {
                    bool on = static_cast<int>(std::round(getParamRaw(ParamID::oscAWarpMode))) == 5;
                    setParamRaw(ParamID::oscAWarpMode, on ? 0.0f : 5.0f);
                    if (!on && getParamRaw(ParamID::oscAWarpAmt) < 0.15f) setParamRaw(ParamID::oscAWarpAmt, 0.55f);
                });
            addSwitch("SYNC", Sw::ProphetButton, arpBtn, arpOrg, 0.456f, 0.874f, 0.036f, 0.068f,
                [this]() { return static_cast<int>(std::round(getParamRaw(ParamID::oscAWarpMode))) == 1; },
                [this]() {
                    bool on = static_cast<int>(std::round(getParamRaw(ParamID::oscAWarpMode))) == 1;
                    setParamRaw(ParamID::oscAWarpMode, on ? 0.0f : 1.0f);
                });
            addSwitch("SPRG", Sw::ProphetButton, arpBtn, arpOrg, 0.494f, 0.874f, 0.036f, 0.068f,
                [this]() { return getParamRaw(ParamID::fxReverbOn) >= 0.5f; },
                [this]() { setParamRaw(ParamID::fxReverbOn, getParamRaw(ParamID::fxReverbOn) < 0.5f ? 1.0f : 0.0f); });

            // Sample & Hold
            addCtrl(ParamID::modAmt(4),    "LVL",  St::VerticalFader, arpWht, 0.606f, 0.755f, 0.026f, 0.175f);
            addCtrl(ParamID::lfoRate(1),   "RATE", St::VerticalFader, arpWht, 0.634f, 0.755f, 0.026f, 0.175f);
            break;
        }

        case Model_Viper20: // 1978 Korg MS-20 — Photo-Faithful Black Slanted Steel Semi-Modular Chassis + 7-Column Grid + Patchbay & ESP!
        {
            const juce::Colour msWht(0xFFEAEFF5);
            const juce::Colour msRed(0xFFFF382A);

            // === COL 1: VOLTAGE CONTROLLED OSCILLATOR 1 + PORTAMENTO (x: 0.018..0.088) ===
            addCtrl(ParamID::oscAWtPos,    "WAVE FORM", St::KnobKorgPointed, msWht, 0.020f, 0.122f, 0.066f, 0.195f);
            addCtrl(ParamID::oscAWarpAmt,  "PW",        St::KnobKorgPointed, msWht, 0.020f, 0.326f, 0.066f, 0.192f);
            addCtrl(ParamID::oscAOct,      "SCALE",     St::KnobKorgPointed, msWht, 0.020f, 0.526f, 0.066f, 0.192f);
            addCtrl(ParamID::glideTime,    "TIME",      St::KnobKorgPointed, msWht, 0.020f, 0.778f, 0.066f, 0.184f);

            // === COL 2: VOLTAGE CONTROLLED OSCILLATOR 2 + MASTER TUNE (x: 0.088..0.158) ===
            addCtrl(ParamID::oscBWtPos,    "WAVE FORM", St::KnobKorgPointed, msWht, 0.090f, 0.122f, 0.066f, 0.195f);
            addCtrl(ParamID::oscBSemi,     "PITCH",     St::KnobKorgPointed, msWht, 0.090f, 0.326f, 0.066f, 0.192f);
            addCtrl(ParamID::oscBOct,      "SCALE",     St::KnobKorgPointed, msWht, 0.090f, 0.526f, 0.066f, 0.192f);
            addCtrl(ParamID::oscBFine,     "TUNE",      St::KnobKorgPointed, msWht, 0.090f, 0.778f, 0.066f, 0.184f);

            // === COL 3: VCO MIXER + FREQUENCY MODULATION (x: 0.158..0.228) ===
            addCtrl(ParamID::oscALevel,    "VCO 1 LVL", St::KnobKorgPointed, msWht, 0.160f, 0.122f, 0.066f, 0.195f);
            addCtrl(ParamID::oscBLevel,    "VCO 2 LVL", St::KnobKorgPointed, msWht, 0.160f, 0.326f, 0.066f, 0.192f);
            addCtrl(ParamID::modAmt(2),    "MG/T.EXT",  St::KnobKorgPointed, msWht, 0.160f, 0.606f, 0.066f, 0.172f);
            addCtrl(ParamID::modAmt(3),    "EG1/EXT",   St::KnobKorgPointed, msWht, 0.160f, 0.786f, 0.066f, 0.172f);

            // === COL 4: VOLTAGE CONTROLLED HIGHPASS FILTER + CUTOFF FREQ MOD (x: 0.228..0.304) ===
            addCtrl(ParamID::flt2Cutoff,   "CUTOFF",    St::KnobKorgPointed, msWht, 0.230f, 0.118f, 0.072f, 0.205f);
            addCtrl(ParamID::flt2Res,      "PEAK",      St::KnobKorgPointed, msWht, 0.230f, 0.328f, 0.072f, 0.190f);
            addCtrl(ParamID::fltFat,       "MG/T.EXT",  St::KnobKorgPointed, msWht, 0.230f, 0.606f, 0.072f, 0.172f);
            addCtrl(ParamID::fltKeytrack,  "EG2/EXT",   St::KnobKorgPointed, msWht, 0.230f, 0.786f, 0.072f, 0.172f);

            // === COL 5: VOLTAGE CONTROLLED LOWPASS FILTER + CUTOFF FREQ MOD (x: 0.304..0.380) ===
            addCtrl(ParamID::fltCutoff,    "CUTOFF",    St::KnobKorgPointed, msWht, 0.306f, 0.118f, 0.072f, 0.205f);
            addCtrl(ParamID::fltRes,       "PEAK",      St::KnobKorgPointed, msWht, 0.306f, 0.328f, 0.072f, 0.190f);
            addCtrl(ParamID::modAmt(4),    "MG/T.EXT",  St::KnobKorgPointed, msWht, 0.306f, 0.606f, 0.072f, 0.172f);
            addCtrl(ParamID::modAmt(1),    "EG2/EXT",   St::KnobKorgPointed, msWht, 0.306f, 0.786f, 0.072f, 0.172f);

            // === COL 6 TOP (VCA): Iconic White Op-Amp Triangle + Twin Authentic Chrome Micro-Toggles (HPF / ESP OD)! ===
            addSwitch("HPF ON", Sw::ToggleMetal, msWht, msRed, 0.386f, 0.228f, 0.048f, 0.115f,
                [this]() { return getParamRaw(ParamID::flt2On) >= 0.5f; },
                [this]() { setParamRaw(ParamID::flt2On, getParamRaw(ParamID::flt2On) < 0.5f ? 1.0f : 0.0f); });
            addSwitch("ESP OD", Sw::ToggleMetal, msWht, msRed, 0.440f, 0.228f, 0.048f, 0.115f,
                [this]() { return getParamRaw(ParamID::fxDistOn) >= 0.5f; },
                [this]() { setParamRaw(ParamID::fxDistOn, getParamRaw(ParamID::fxDistOn) < 0.5f ? 1.0f : 0.0f); });

            // === COL 6a: MODULATION GENERATOR (x: 0.380..0.437, y: 0.355..0.968) ===
            addCtrl(ParamID::lfoShape(1),  "WAVE",      St::KnobKorgPointed, msWht, 0.382f, 0.520f, 0.054f, 0.195f);
            addCtrl(ParamID::lfoRate(1),   "FREQ",      St::KnobKorgPointed, msWht, 0.382f, 0.752f, 0.054f, 0.195f);

            // === COL 6b: ENVELOPE GENERATOR 1 (x: 0.437..0.494, y: 0.355..0.968) ===
            addCtrl(ParamID::envAttack(2), "DELAY",     St::KnobKorgPointed, msWht, 0.439f, 0.442f, 0.054f, 0.172f);
            addCtrl(ParamID::envDecay(2),  "ATTACK",    St::KnobKorgPointed, msWht, 0.439f, 0.614f, 0.054f, 0.172f);
            addCtrl(ParamID::envRelease(2),"RELEASE",   St::KnobKorgPointed, msWht, 0.439f, 0.786f, 0.054f, 0.172f);

            // === COL 7: ENVELOPE GENERATOR 2 (5 Stacked Knobs: HOLD / ATK / DEC / SUS / REL!) ===
            addCtrl(ParamID::vintageDrift, "HOLD",      St::KnobKorgPointed, msWht, 0.496f, 0.118f, 0.062f, 0.165f);
            addCtrl(ParamID::envAttack(1), "ATTACK",    St::KnobKorgPointed, msWht, 0.496f, 0.286f, 0.062f, 0.165f);
            addCtrl(ParamID::envDecay(1),  "DECAY",     St::KnobKorgPointed, msWht, 0.496f, 0.454f, 0.062f, 0.165f);
            addCtrl(ParamID::envSustain(1),"SUSTAIN",   St::KnobKorgPointed, msWht, 0.496f, 0.622f, 0.062f, 0.165f);
            addCtrl(ParamID::envRelease(1),"RELEASE",   St::KnobKorgPointed, msWht, 0.496f, 0.790f, 0.062f, 0.165f);

            // === RIGHT TOP PATCHBAY: Iconic Large VOLUME / POWER-OFF Knob! ===
            addCtrl(ParamID::masterGain,   "VOLUME",    St::KnobKorgPointed, msWht, 0.840f, 0.088f, 0.068f, 0.195f);

            // === RIGHT BOTTOM: EXTERNAL SIGNAL PROCESSOR (ESP) 5-Knob Strip! ===
            const float ekw = 0.055f, eky = 0.795f, ekh = 0.165f;
            addCtrl(ParamID::fltDrive,     "SIG LVL",   St::KnobKorgPointed, msWht, 0.574f + 0 * ekw, eky, ekw, ekh);
            addCtrl(ParamID::noiseLevel,   "LOW CUT",   St::KnobKorgPointed, msWht, 0.574f + 1 * ekw, eky, ekw, ekh);
            addCtrl(ParamID::fxDistDrive,  "HIGH CUT",  St::KnobKorgPointed, msWht, 0.574f + 2 * ekw, eky, ekw, ekh);
            addCtrl(ParamID::fxDelayMix,   "CV ADJ",    St::KnobKorgPointed, msWht, 0.574f + 3 * ekw, eky, ekw, ekh);
            addCtrl(ParamID::fxReverbMix,  "THRESH",    St::KnobKorgPointed, msWht, 0.574f + 4 * ekw, eky, ekw, ekh);
            break;
        }

        case Model_Acidline303: // 1982 Roland TB-303 — Photo-Faithful Brushed Silver Chassis + 6 Top Knobs + Bar Selectors + 1-Octave Sequencer!
        {
            const juce::Colour tbInk(0xFF1B1D20);
            const juce::Colour tbSilver(0xFFC4C4BE);
            const juce::Colour tbRed(0xFFFF2B20);

            // TIER 1 TOP ROW: 6 Recessed Brushed-Silver TB-303 Knobs (exact photo order!)
            const float tkY = 0.022f, tkW = 0.072f, tkH = 0.168f;
            addCtrl(ParamID::oscAFine,    "TUNING",       St::KnobAcid303, tbInk, 0.264f + 0 * tkW, tkY, tkW, tkH);
            addCtrl(ParamID::fltCutoff,   "CUT OFF FREQ", St::KnobAcid303, tbInk, 0.264f + 1 * tkW, tkY, tkW, tkH);
            addCtrl(ParamID::fltRes,      "RESONANCE",    St::KnobAcid303, tbInk, 0.264f + 2 * tkW, tkY, tkW, tkH);
            addCtrl(ParamID::modAmt(1),   "ENV MOD",      St::KnobAcid303, tbInk, 0.264f + 3 * tkW, tkY, tkW, tkH);
            addCtrl(ParamID::envDecay(2), "DECAY",        St::KnobAcid303, tbInk, 0.264f + 4 * tkW, tkY, tkW, tkH);
            addCtrl(ParamID::modAmt(2),   "ACCENT",       St::KnobAcid303, tbInk, 0.264f + 5 * tkW, tkY, tkW, tkH);

            // TIER 2 MIDDLE ROW: Large TEMPO/SLIDE + Sculpted Silver Bar Selectors (TRACK/WAVE & MODE/DRIVE) + VOLUME!
            addCtrl(ParamID::glideTime,   "TEMPO / SLIDE", St::KnobAcid303,    tbInk, 0.088f, 0.222f, 0.118f, 0.248f);
            addCtrl(ParamID::oscAWtPos,   "TRACK / WAVE",  St::KnobAcid303Bar, tbInk, 0.238f, 0.222f, 0.118f, 0.248f);
            addCtrl(ParamID::fxDistDrive, "MODE / DRIVE",  St::KnobAcid303Bar, tbInk, 0.388f, 0.222f, 0.118f, 0.248f);
            addCtrl(ParamID::masterGain,  "VOLUME",        St::KnobAcid303,    tbInk, 0.808f, 0.222f, 0.118f, 0.248f);

            // TIER 3 BOTTOM SEQUENCER FLANKING BUTTONS (Left: CLEAR / RUN-STOP / PITCH / DIST; Right: BACK / WRITE-NEXT!)
            addSwitch("PATT CLEAR", Sw::ButtonTB303, tbSilver, tbRed, 0.026f, 0.562f, 0.088f, 0.120f,
                []() { return false; },
                [this]() { engine.getArpEngine().loadPresetAcidSeq(); repaint(); });
            addSwitch("RUN / STOP", Sw::ButtonTB303, tbSilver, tbRed, 0.026f, 0.722f, 0.088f, 0.204f,
                [this]() { return getParamRaw(ParamID::arpOn) >= 0.5f; },
                [this]() {
                    bool wasOn = getParamRaw(ParamID::arpOn) >= 0.5f;
                    if (!wasOn) { engine.getArpEngine().loadPresetAcidSeq(); setParamRaw(ParamID::arpMode, 5.0f); setParamRaw(ParamID::arpRate, 2.0f); }
                    setParamRaw(ParamID::arpOn, wasOn ? 0.0f : 1.0f);
                });

            addSwitch("SAW / SQR", Sw::ButtonTB303, tbSilver, tbRed, 0.122f, 0.562f, 0.084f, 0.120f,
                [this]() { return getParamRaw(ParamID::oscAWtPos) > 0.82f; },
                [this]() { setParamRaw(ParamID::oscAWtPos, getParamRaw(ParamID::oscAWtPos) > 0.82f ? 0.66f : 1.0f); });
            addSwitch("OVERDRIVE", Sw::ButtonTB303, tbSilver, tbRed, 0.122f, 0.722f, 0.084f, 0.204f,
                [this]() { return getParamRaw(ParamID::fxDistOn) >= 0.5f; },
                [this]() { setParamRaw(ParamID::fxDistOn, getParamRaw(ParamID::fxDistOn) < 0.5f ? 1.0f : 0.0f); });

            addSwitch("BACK / DLY", Sw::ButtonTB303, tbSilver, tbRed, 0.878f, 0.562f, 0.092f, 0.120f,
                [this]() { return getParamRaw(ParamID::fxDelayOn) >= 0.5f; },
                [this]() { setParamRaw(ParamID::fxDelayOn, getParamRaw(ParamID::fxDelayOn) < 0.5f ? 1.0f : 0.0f); });
            addSwitch("WRITE / NEXT", Sw::ButtonTB303, tbSilver, tbRed, 0.878f, 0.722f, 0.092f, 0.204f,
                [this]() { return getParamRaw(ParamID::fxReverbOn) >= 0.5f; },
                [this]() { setParamRaw(ParamID::fxReverbOn, getParamRaw(ParamID::fxReverbOn) < 0.5f ? 1.0f : 0.0f); });
            break;
        }

        case Model_Pulse101: // 1982 Roland SH-101 — Photo-Faithful Battleship-Grey ABS Chassis + Orange/Green Faders + Grey Chicklet Strip!
        default:
        {
            const juce::Colour shOrg(0xFFF5842A);
            const juce::Colour shGrn(0xFF42D97B);
            const juce::Colour shBtn(0xFF8C8E88);
            const juce::Colour shRed(0xFFFF3628);
            const float fy = 0.195f, fh = 0.470f;

            // COL 0: TUNE Knob
            addCtrl(ParamID::oscAFine,   "TUNE",      St::KnobSH101,  shOrg, 0.026f, 0.232f, 0.072f, 0.238f);

            // COL 1: MODULATOR (LFO/CLK Fader + WAVE FORM Knob)
            addCtrl(ParamID::lfoRate(1), "LFO/CLK",   St::FaderSH101, shOrg, 0.108f, fy, 0.042f, fh);
            addCtrl(ParamID::lfoShape(1),"WAVE FORM", St::KnobSH101,  shOrg, 0.151f, 0.232f, 0.055f, 0.238f);

            // COL 2: VCO (MOD Fader + RANGE Knob + PULSE WIDTH Fader + PW MOD Slide)
            addCtrl(ParamID::modAmt(2),    "MOD",   St::FaderSH101, shOrg, 0.214f, fy, 0.042f, fh);
            addCtrl(ParamID::oscAOct,      "RANGE", St::KnobSH101,  shOrg, 0.256f, 0.232f, 0.055f, 0.238f);
            addCtrl(ParamID::oscAWarpAmt,  "PW",    St::FaderSH101, shOrg, 0.313f, fy, 0.042f, fh);
            addSwitch("PW MOD", Sw::SlideSH101, shBtn, shOrg, 0.357f, 0.305f, 0.032f, 0.235f,
                [this]() { return getParamRaw(ParamID::oscAWarpMode) >= 0.5f; },
                [this]() { setParamRaw(ParamID::oscAWarpMode, getParamRaw(ParamID::oscAWarpMode) < 0.5f ? 2.0f : 0.0f); });

            // COL 3: SOURCE MIXER (4 Emerald-Green Faders + Sub Oct Slide!)
            addCtrl(ParamID::oscAWtPos,  "PULSE", St::FaderSH101, shGrn, 0.400f, fy, 0.037f, fh);
            addCtrl(ParamID::oscALevel,  "SAW",   St::FaderSH101, shGrn, 0.438f, fy, 0.037f, fh);
            addCtrl(ParamID::subLevel,   "SUB",   St::FaderSH101, shGrn, 0.476f, fy, 0.037f, fh);
            addSwitch("OCT", Sw::SlideSH101, shBtn, shGrn, 0.514f, 0.305f, 0.026f, 0.235f,
                [this]() { return static_cast<int>(std::round(getParamRaw(ParamID::subOct))) <= -2; },
                [this]() {
                    setParamRaw(ParamID::subOn, 1.0f);
                    int cur = static_cast<int>(std::round(getParamRaw(ParamID::subOct)));
                    setParamRaw(ParamID::subOct, cur <= -2 ? -1.0f : -2.0f);
                });
            addCtrl(ParamID::noiseLevel, "NOISE", St::FaderSH101, shGrn, 0.541f, fy, 0.037f, fh);

            // COL 4: VCF (5 Vivid Orange Faders!)
            addCtrl(ParamID::fltCutoff,   "FREQ", St::FaderSH101, shOrg, 0.584f, fy, 0.031f, fh);
            addCtrl(ParamID::fltRes,      "RES",  St::FaderSH101, shOrg, 0.615f, fy, 0.031f, fh);
            addCtrl(ParamID::modAmt(1),   "ENV",  St::FaderSH101, shOrg, 0.646f, fy, 0.031f, fh);
            addCtrl(ParamID::modAmt(3),   "MOD",  St::FaderSH101, shOrg, 0.677f, fy, 0.031f, fh);
            addCtrl(ParamID::fltKeytrack, "KYBD", St::FaderSH101, shOrg, 0.708f, fy, 0.031f, fh);

            // COL 5: VCA Slide Switch
            addSwitch("CHOR", Sw::SlideSH101, shBtn, shOrg, 0.750f, 0.305f, 0.032f, 0.235f,
                [this]() { return getParamRaw(ParamID::fxChorusOn) >= 0.5f; },
                [this]() { setParamRaw(ParamID::fxChorusOn, getParamRaw(ParamID::fxChorusOn) < 0.5f ? 1.0f : 0.0f); });

            // COL 6: ENV (TRIG Slide + 4 Orange ADSR Faders!)
            addSwitch("HALL", Sw::SlideSH101, shBtn, shOrg, 0.794f, 0.305f, 0.030f, 0.235f,
                [this]() { return getParamRaw(ParamID::fxReverbOn) >= 0.5f; },
                [this]() { setParamRaw(ParamID::fxReverbOn, getParamRaw(ParamID::fxReverbOn) < 0.5f ? 1.0f : 0.0f); });
            addCtrl(ParamID::envAttack(1),  "A", St::FaderSH101, shOrg, 0.830f, fy, 0.036f, fh);
            addCtrl(ParamID::envDecay(1),   "D", St::FaderSH101, shOrg, 0.867f, fy, 0.036f, fh);
            addCtrl(ParamID::envSustain(1), "S", St::FaderSH101, shOrg, 0.904f, fy, 0.036f, fh);
            addCtrl(ParamID::envRelease(1), "R", St::FaderSH101, shOrg, 0.941f, fy, 0.036f, fh);

            // LOWER STRIP: VOLUME & PORTAMENTO Knobs + Iconic SH-101 Grey Sequencer/Arpeggio Chicklet Row!
            addCtrl(ParamID::masterGain, "VOLUME", St::KnobSH101, shOrg, 0.090f, 0.732f, 0.056f, 0.220f);
            addCtrl(ParamID::glideTime,  "PORTA",  St::KnobSH101, shOrg, 0.148f, 0.732f, 0.056f, 0.220f);

            const float by = 0.768f, bw = 0.044f, bh = 0.135f;
            addSwitch("LOAD", Sw::ButtonSH101, shBtn, shRed, 0.222f, by, bw, bh,
                []() { return false; },
                [this]() { engine.getArpEngine().loadPresetAcidSeq(); });
            addSwitch("PLAY", Sw::ButtonSH101, shBtn, shRed, 0.268f, by, bw, bh,
                [this]() { return getParamRaw(ParamID::arpOn) >= 0.5f; },
                [this]() { setParamRaw(ParamID::arpOn, getParamRaw(ParamID::arpOn) < 0.5f ? 1.0f : 0.0f); });
            addSwitch("DOWN", Sw::ButtonSH101, shBtn, shRed, 0.326f, by, bw, bh,
                [this]() { return getParamRaw(ParamID::arpOn) >= 0.5f && static_cast<int>(std::round(getParamRaw(ParamID::arpMode))) == 1; },
                [this]() { setParamRaw(ParamID::arpOn, 1.0f); setParamRaw(ParamID::arpMode, 1.0f); });
            addSwitch("U & D", Sw::ButtonSH101, shBtn, shRed, 0.372f, by, bw, bh,
                [this]() { return getParamRaw(ParamID::arpOn) >= 0.5f && static_cast<int>(std::round(getParamRaw(ParamID::arpMode))) == 2; },
                [this]() { setParamRaw(ParamID::arpOn, 1.0f); setParamRaw(ParamID::arpMode, 2.0f); });
            addSwitch("UP", Sw::ButtonSH101, shBtn, shRed, 0.418f, by, bw, bh,
                [this]() { return getParamRaw(ParamID::arpOn) >= 0.5f && static_cast<int>(std::round(getParamRaw(ParamID::arpMode))) == 0; },
                [this]() { setParamRaw(ParamID::arpOn, 1.0f); setParamRaw(ParamID::arpMode, 0.0f); });
            addSwitch("LEGATO", Sw::ButtonSH101, shBtn, shRed, 0.476f, by, bw, bh,
                [this]() { return static_cast<int>(std::round(getParamRaw(ParamID::polyMode))) == 2; },
                [this]() { setParamRaw(ParamID::polyMode, static_cast<int>(std::round(getParamRaw(ParamID::polyMode))) == 2 ? 1.0f : 2.0f); });
            addSwitch("SUB -1", Sw::ButtonSH101, shBtn, shRed, 0.526f, by, bw, bh,
                [this]() { return getParamRaw(ParamID::subOn) >= 0.5f && static_cast<int>(std::round(getParamRaw(ParamID::subOct))) == -1; },
                [this]() { setParamRaw(ParamID::subOn, 1.0f); setParamRaw(ParamID::subOct, -1.0f); });
            addSwitch("SUB -2", Sw::ButtonSH101, shBtn, shRed, 0.572f, by, bw, bh,
                [this]() { return getParamRaw(ParamID::subOn) >= 0.5f && static_cast<int>(std::round(getParamRaw(ParamID::subOct))) <= -2; },
                [this]() { setParamRaw(ParamID::subOn, 1.0f); setParamRaw(ParamID::subOct, -2.0f); });
            break;
        }

        case Model_ModelV: // Model V — Full CHIMERA Analog Hardware Console + Live Physical CRT Vocal Tract!
        {
            const juce::Colour plumBtn(0xFF3A2C38);
            const juce::Colour darkBtn(0xFF2E232D);

            auto addAct = [&](const juce::String& lbl, juce::Colour bodyC, juce::Colour ledC,
                              float rx, float ry, float rw, float rh, int grp,
                              std::function<bool()> getter, std::function<void()> click)
            {
                auto b = std::make_unique<VintageHardwareSwitch>(
                    lbl, Sw::ChicletRoland, bodyC, ledC, juce::Colour(prof.silkscreenText),
                    std::move(getter), std::move(click));
                addAndMakeVisible(*b);
                modelVActions.push_back({ std::move(b), { rx, ry, rw, rh }, grp });
            };

            // LEFT 43%: Live Analog CRT Physical Vocal Tract Anatomy Display + Quick Calibrated Vowel Strip!
            anatomyCrt = std::make_unique<ChimeraAnatomyCRT>(apvts, engine);
            addAndMakeVisible(*anatomyCrt);

            struct VowelPreset { const char* name; float tx, ty, jaw, lip; };
            static constexpr VowelPreset kV[6] = {
                { "EE [i]", 0.86f, 0.88f, 0.24f, 0.10f },
                { "EH [e]", 0.78f, 0.56f, 0.44f, 0.16f },
                { "AH [a]", 0.44f, 0.18f, 0.76f, 0.22f },
                { "OH [o]", 0.18f, 0.50f, 0.54f, 0.72f },
                { "OO [u]", 0.14f, 0.86f, 0.28f, 0.90f },
                { "UH [@]", 0.50f, 0.46f, 0.42f, 0.35f }
            };
            for (int vi = 0; vi < 6; ++vi)
            {
                const auto vp = kV[vi];
                addAct(vp.name, darkBtn, pri, 0.022f + static_cast<float>(vi) * 0.069f, 0.765f, 0.067f, 0.068f, -1,
                    [this, vp]() {
                        return std::abs(getParamRaw(ParamID::oscAWtPos) - vp.tx) < 0.09f
                            && std::abs(getParamRaw(ParamID::oscAWarpAmt) - vp.ty) < 0.09f;
                    },
                    [this, vp]() {
                        setParamRaw(ParamID::oscAWt, 0.0f);
                        setParamRaw(ParamID::oscAWtPos, vp.tx);
                        setParamRaw(ParamID::oscAWarpAmt, vp.ty);
                        setParamRaw(ParamID::oscADetune, vp.jaw);
                        setParamRaw(ParamID::oscABlend, vp.lip);
                        updateModelVContextualVisibility();
                        if (anatomyCrt) anatomyCrt->refreshFrame();
                    });
            }

            // RIGHT TOP: 5 CHIMERA Hardware Mode Selectors (PLAY / SING / SPEAK / BEATBOX / CREATURES)!
            static const char* kModeBtns[5] = { "PLAY", "SING", "SPEAK", "BEATBOX", "CREATURES" };
            for (int m = 0; m < 5; ++m)
            {
                addAct(kModeBtns[m], plumBtn, (m % 2 == 0) ? pri : gold,
                    0.460f + static_cast<float>(m) * 0.104f, 0.198f, 0.100f, 0.072f, -1,
                    [this, m]() { return static_cast<int>(std::round(getParamRaw(ParamID::oscAWt))) == m; },
                    [this, m]() {
                        setParamRaw(ParamID::oscAWt, static_cast<float>(m));
                        if (m != 3) engine.getChimeraVocal().setBeatPlaying(false);
                        updateModelVContextualVisibility();
                        if (anatomyCrt) anatomyCrt->refreshFrame();
                    });
            }

            // CONTEXT GROUP 0 (PLAY / SING / SPEAK): Live Text Box + Language (TR/EN/ES/FI) + SPEAK NOW!
            lyricsEdit = std::make_unique<juce::TextEditor>();
            lyricsEdit->setMultiLine(false);
            lyricsEdit->setReturnKeyStartsNewLine(false);
            lyricsEdit->setTextToShowWhenEmpty("Type Turkish/English lyrics or speech (Enter to Speak)...", juce::Colour(0xFF907E90));
            lyricsEdit->setText(engine.getChimeraVocal().getLyrics(), juce::dontSendNotification);
            lyricsEdit->onTextChange = [this]()
            {
                if (lyricsEdit)
                    engine.getChimeraVocal().setLyrics(lyricsEdit->getText(), engine.getChimeraVocal().getLang());
            };
            lyricsEdit->onReturnKey = [this]()
            {
                if (lyricsEdit)
                    engine.getChimeraVocal().setLyrics(lyricsEdit->getText(), engine.getChimeraVocal().getLang());
                int curM = static_cast<int>(std::round(getParamRaw(ParamID::oscAWt)));
                if (curM != 1)
                {
                    setParamRaw(ParamID::oscAWt, 2.0f); // Switch to Speak & say immediately!
                    engine.getChimeraVocal().speakNow(1.0);
                    updateModelVContextualVisibility();
                }
            };
            addAndMakeVisible(*lyricsEdit);

            static const char* kLangNames[4] = { "LANG: TR", "LANG: EN", "LANG: ES", "LANG: FI" };
            addAct(kLangNames[std::clamp(engine.getChimeraVocal().getLang(), 0, 3)],
                plumBtn, gold, 0.768f, 0.285f, 0.098f, 0.074f, 0,
                [this]() { return true; },
                [this]() {
                    int nl = (engine.getChimeraVocal().getLang() + 1) % 4;
                    engine.getChimeraVocal().setLyrics(lyricsEdit ? lyricsEdit->getText() : engine.getChimeraVocal().getLyrics(), nl);
                    for (auto& a : modelVActions)
                        if (a.modeGroup == 0 && a.relBounds.getX() > 0.75f && a.relBounds.getX() < 0.80f)
                            a.btn->setLabelText(kLangNames[nl]);
                });
            addAct("SPEAK NOW", juce::Colour(0xFF5A2530), pri, 0.870f, 0.285f, 0.106f, 0.074f, 0,
                []() { return false; },
                [this]() {
                    if (lyricsEdit)
                        engine.getChimeraVocal().setLyrics(lyricsEdit->getText(), engine.getChimeraVocal().getLang());
                    setParamRaw(ParamID::oscAWt, 2.0f);
                    engine.getChimeraVocal().speakNow(1.0);
                    updateModelVContextualVisibility();
                });

            // Quick Demo Phrase / Lyric Preset chips in Group 0 (row 2 at y=0.365)
            addAct("TR MERHABA", darkBtn, mint, 0.460f, 0.364f, 0.125f, 0.056f, 0, []() { return false; },
                [this]() {
                    const juce::String txt = "merhaba larus, sesin harika geliyor";
                    if (lyricsEdit) lyricsEdit->setText(txt, false);
                    engine.getChimeraVocal().setLyrics(txt, 0);
                });
            addAct("EN CHIMERA", darkBtn, sky, 0.590f, 0.364f, 0.125f, 0.056f, 0, []() { return false; },
                [this]() {
                    const juce::String txt = "hello there, I am a voice made of air";
                    if (lyricsEdit) lyricsEdit->setText(txt, false);
                    engine.getChimeraVocal().setLyrics(txt, 1);
                });
            addAct("OPERA LA-AH", darkBtn, gold, 0.720f, 0.364f, 0.125f, 0.056f, 0, []() { return false; },
                [this]() {
                    const juce::String txt = "la ~ ah ~ oh ~ eh ~ oo ~";
                    if (lyricsEdit) lyricsEdit->setText(txt, false);
                    engine.getChimeraVocal().setLyrics(txt, 0);
                });
            addAct("WHISPER", darkBtn, pri, 0.850f, 0.364f, 0.126f, 0.056f, 0,
                [this]() { return getParamRaw(ParamID::oscBOn) < 0.5f; },
                [this]() { setParamRaw(ParamID::oscBOn, getParamRaw(ParamID::oscBOn) < 0.5f ? 1.0f : 0.0f); });

            // CONTEXT GROUP 3 (BEATBOX): 10 Live Mouth-Drum Pads + 7 CHIMERA Beatbox Presets + RUN SEQ!
            static const char* kBeatIds[10]  = { "B", "K", "Pf", "!", "^K", "P!", "t", "tss", "kch", "m" };
            static const char* kBeatLbls[10] = { "B KICK", "K RIM", "Pf SNR", "! CLK", "^K INW", "P! POP", "t HAT", "tss OH", "kch CR", "m BASS" };
            for (int bi = 0; bi < 10; ++bi)
            {
                int row = bi / 5, col = bi % 5;
                juce::String sid = kBeatIds[bi];
                addAct(kBeatLbls[bi], darkBtn, (bi < 5 ? pri : gold),
                    0.460f + static_cast<float>(col) * 0.074f, 0.282f + static_cast<float>(row) * 0.068f, 0.071f, 0.063f, 3,
                    []() { return false; },
                    [this, sid]() { engine.getChimeraVocal().triggerBeatHit(sid, 43); });
            }
            beatPresetBox = std::make_unique<juce::ComboBox>();
            beatPresetBox->addItemList({ "Boots & Cats (96)", "Four On Floor (122)", "Breakbeat (94)",
                                         "Rimshot Shuffle (88)", "Inward Snare (100)", "Clicks & Pops (90)", "Hum Bass (92)" }, 1);
            beatPresetBox->setSelectedId(engine.getChimeraVocal().getBeatPreset() + 1, juce::dontSendNotification);
            beatPresetBox->onChange = [this]()
            {
                if (beatPresetBox)
                    engine.getChimeraVocal().setBeatPreset(beatPresetBox->getSelectedItemIndex());
            };
            addChildComponent(*beatPresetBox);

            addAct("RUN BEAT", juce::Colour(0xFF5A2530), mint, 0.835f, 0.350f, 0.140f, 0.064f, 3,
                [this]() { return engine.getChimeraVocal().isBeatPlaying(); },
                [this]() { engine.getChimeraVocal().setBeatPlaying(!engine.getChimeraVocal().isBeatPlaying()); });

            // CONTEXT GROUP 4 (CREATURES): All 6 CHIMERA Physical Creatures + CALL 1/2/3 Triggers!
            static const char* kCrLbls[6] = { "SONGBIRD", "SEAL", "ALLIGATOR", "ELEPHANT", "CAT", "WHALE" };
            for (int ci = 0; ci < 6; ++ci)
            {
                addAct(kCrLbls[ci], darkBtn, (ci % 2 == 0 ? mint : gold),
                    0.460f + static_cast<float>(ci) * 0.086f, 0.284f, 0.083f, 0.066f, 4,
                    [this, ci]() { return engine.getChimeraVocal().getCreatureIndex() == ci; },
                    [this, ci]() {
                        engine.getChimeraVocal().setCreatureIndex(ci);
                        engine.getChimeraVocal().triggerCreatureCall(0, 1.0);
                        if (anatomyCrt) anatomyCrt->refreshFrame();
                    });
            }
            for (int callI = 0; callI < 3; ++callI)
            {
                addAct("CALL " + juce::String(callI + 1), juce::Colour(0xFF4A2532), pri,
                    0.460f + static_cast<float>(callI) * 0.172f, 0.356f, 0.168f, 0.062f, 4,
                    []() { return false; },
                    [this, callI]() { engine.getChimeraVocal().triggerCreatureCall(callI, 1.0); });
            }

            // RIGHT BOTTOM: 12 Lathe-Turned Analog Synth Knobs (2 Rows x 6 Knobs!)
            const float kw = 0.085f, kh = 0.190f;
            addCtrl(ParamID::oscADetune,   "JAW",      St::KnobMoogSkirt, pri,   0.460f + 0 * kw, 0.458f, kw, kh);
            addCtrl(ParamID::oscABlend,    "LIP RND",  St::KnobMoogSkirt, pri,   0.460f + 1 * kw, 0.458f, kw, kh);
            addCtrl(ParamID::oscBWtPos,    "TENSION",  St::KnobMoogSkirt, gold,  0.460f + 2 * kw, 0.458f, kw, kh);
            addCtrl(ParamID::oscBWarpAmt,  "BREATH",   St::KnobMoogSkirt, sec,   0.460f + 3 * kw, 0.458f, kw, kh);
            addCtrl(ParamID::oscBDetune,   "RING/BRT", St::KnobMoogSkirt, gold,  0.460f + 4 * kw, 0.458f, kw, kh);
            addCtrl(ParamID::oscBBlend,    "NASAL",    St::KnobMoogSkirt, mint,  0.460f + 5 * kw, 0.458f, kw, kh);

            addCtrl(ParamID::fltRes,       "LARYNX",   St::KnobMoogSkirt, cream, 0.460f + 0 * kw, 0.654f, kw, kh);
            addCtrl(ParamID::fltDrive,     "ROUGH/FRY",St::KnobMoogSkirt, pri,   0.460f + 1 * kw, 0.654f, kw, kh);
            addCtrl(ParamID::lfoRate(1),   "VIB RATE", St::KnobMoogSkirt, sec,   0.460f + 2 * kw, 0.654f, kw, kh);
            addCtrl(ParamID::modAmt(1),    "VIB DPTH", St::KnobMoogSkirt, sec,   0.460f + 3 * kw, 0.654f, kw, kh);
            addCtrl(ParamID::fxReverbMix,  "HALL MIX", St::KnobMoogSkirt, pri,   0.460f + 4 * kw, 0.654f, kw, kh);
            addCtrl(ParamID::fxShimmerMix, "SHIMMER",  St::KnobMoogSkirt, gold,  0.460f + 5 * kw, 0.654f, kw, kh);

            // BOTTOM HARDWARE BACKLIT SWITCH RAIL (Body Morph Male/Female/Child + Voiced + FX!)
            addSwitch("MALE BODY", Sw::ChicletRoland, plumBtn, sky, 0.020f, 0.870f, 0.120f, 0.095f,
                [this]() { return static_cast<int>(std::round(getParamRaw(ParamID::oscBWt))) == 0; },
                [this]() { setParamRaw(ParamID::oscBWt, 0.0f); if (anatomyCrt) anatomyCrt->refreshFrame(); });
            addSwitch("FEMALE", Sw::ChicletRoland, plumBtn, pri, 0.146f, 0.870f, 0.115f, 0.095f,
                [this]() { return static_cast<int>(std::round(getParamRaw(ParamID::oscBWt))) == 1; },
                [this]() { setParamRaw(ParamID::oscBWt, 1.0f); if (anatomyCrt) anatomyCrt->refreshFrame(); });
            addSwitch("CHILD", Sw::ChicletRoland, plumBtn, gold, 0.267f, 0.870f, 0.110f, 0.095f,
                [this]() { return static_cast<int>(std::round(getParamRaw(ParamID::oscBWt))) == 2; },
                [this]() { setParamRaw(ParamID::oscBWt, 2.0f); if (anatomyCrt) anatomyCrt->refreshFrame(); });
            addSwitch("VOICED", Sw::ChicletRoland, plumBtn, mint, 0.395f, 0.870f, 0.115f, 0.095f,
                [this]() { return getParamRaw(ParamID::oscBOn) >= 0.5f; },
                [this]() { setParamRaw(ParamID::oscBOn, getParamRaw(ParamID::oscBOn) < 0.5f ? 1.0f : 0.0f); });
            addSwitch("CHORUS", Sw::ChicletRoland, plumBtn, sec, 0.580f, 0.870f, 0.125f, 0.095f,
                [this]() { return getParamRaw(ParamID::fxChorusOn) >= 0.5f; },
                [this]() { setParamRaw(ParamID::fxChorusOn, getParamRaw(ParamID::fxChorusOn) < 0.5f ? 1.0f : 0.0f); });
            addSwitch("FDN HALL", Sw::ChicletRoland, plumBtn, pri, 0.712f, 0.870f, 0.128f, 0.095f,
                [this]() { return getParamRaw(ParamID::fxReverbOn) >= 0.5f; },
                [this]() { setParamRaw(ParamID::fxReverbOn, getParamRaw(ParamID::fxReverbOn) < 0.5f ? 1.0f : 0.0f); });
            addSwitch("SHIMMER +12", Sw::ChicletRoland, plumBtn, gold, 0.846f, 0.870f, 0.134f, 0.095f,
                [this]() { return getParamRaw(ParamID::fxShimmerOn) >= 0.5f; },
                [this]() { setParamRaw(ParamID::fxShimmerOn, getParamRaw(ParamID::fxShimmerOn) < 0.5f ? 1.0f : 0.0f); });

            updateModelVContextualVisibility();
            break;
        }

        case Model_NomadII: // 1978 ARP Odyssey Mk3 — Photo-Faithful Black & Blazing Orange Sliders + PPC Pads + Magenta Power Rocker!
        {
            const juce::Colour arpOrg(0xFFE85A24);
            const juce::Colour arpBlu(0xFF4298EE);
            const juce::Colour arpRed(0xFFE83A32);
            const juce::Colour arpGrn(0xFF42C88A);
            const juce::Colour arpWht(0xFFEDEAE2);
            const juce::Colour arpBtn(0xFF1E2025);

            // === COL 1 (x: 0.024..0.156): NOISE + PORTAMENTO + TRANSPOSE! ===
            addSwitch("PINK/WHT", Sw::SlideSH101, arpBtn, arpWht, 0.092f, 0.090f, 0.044f, 0.145f,
                [this]() { return static_cast<int>(std::round(getParamRaw(ParamID::noiseType))) == 1; },
                [this]() { setParamRaw(ParamID::noiseType, static_cast<int>(std::round(getParamRaw(ParamID::noiseType))) == 1 ? 0.0f : 1.0f); });
            addCtrl(ParamID::glideTime, "PORTA", St::FaderSH101, arpOrg, 0.036f, 0.440f, 0.042f, 0.250f);
            addSwitch("DUO/MONO", Sw::SlideSH101, arpWht, arpOrg, 0.098f, 0.460f, 0.042f, 0.215f,
                [this]() { return static_cast<int>(std::round(getParamRaw(ParamID::polyMode))) == 0; },
                [this]() { setParamRaw(ParamID::polyMode, static_cast<int>(std::round(getParamRaw(ParamID::polyMode))) == 0 ? 2.0f : 0.0f); });

            // === COL 2 (x: 0.160..0.288): VCO-1 Top Coarse/Fine + Bottom FM/PW/PWM! ===
            addCtrl(ParamID::oscAOct,     "COARSE", St::FaderSH101, arpBlu, 0.168f, 0.068f, 0.036f, 0.235f);
            addCtrl(ParamID::oscAFine,    "FINE",   St::FaderSH101, arpBlu, 0.205f, 0.068f, 0.036f, 0.235f);
            addCtrl(ParamID::modAmt(2),   "FM 1",   St::FaderSH101, arpOrg, 0.168f, 0.455f, 0.036f, 0.255f);
            addCtrl(ParamID::oscAWtPos,   "PW 1",   St::FaderSH101, arpBlu, 0.206f, 0.455f, 0.036f, 0.255f);
            addCtrl(ParamID::oscAWarpAmt, "PWM 1",  St::FaderSH101, arpRed, 0.244f, 0.455f, 0.036f, 0.255f);

            // === COL 3 (x: 0.290..0.418): VCO-2 Top Coarse/Fine + SYNC + Bottom FM/PW/PWM! ===
            addCtrl(ParamID::oscBSemi,    "COARSE", St::FaderSH101, arpBlu, 0.298f, 0.068f, 0.036f, 0.235f);
            addCtrl(ParamID::oscBFine,    "FINE",   St::FaderSH101, arpBlu, 0.335f, 0.068f, 0.036f, 0.235f);
            addSwitch("SYNC", Sw::SlideSH101, arpBtn, arpRed, 0.374f, 0.100f, 0.036f, 0.150f,
                [this]() { return static_cast<int>(std::round(getParamRaw(ParamID::oscAWarpMode))) == 1; },
                [this]() {
                    bool on = static_cast<int>(std::round(getParamRaw(ParamID::oscAWarpMode))) == 1;
                    setParamRaw(ParamID::oscAWarpMode, on ? 0.0f : 1.0f);
                    if (!on && getParamRaw(ParamID::oscAWarpAmt) < 0.2f) setParamRaw(ParamID::oscAWarpAmt, 0.42f);
                });
            addCtrl(ParamID::modAmt(3),   "FM 2",   St::FaderSH101, arpOrg, 0.298f, 0.455f, 0.036f, 0.255f);
            addCtrl(ParamID::oscBWtPos,   "PW 2",   St::FaderSH101, arpBlu, 0.336f, 0.455f, 0.036f, 0.255f);
            addCtrl(ParamID::oscBWarpAmt, "PWM 2",  St::FaderSH101, arpRed, 0.374f, 0.455f, 0.036f, 0.255f);

            // === COL 4 (x: 0.422..0.558): LFO FREQ + S&H MIXER + LAG! ===
            addCtrl(ParamID::lfoRate(1),   "LFO",   St::FaderSH101, arpGrn, 0.514f, 0.068f, 0.038f, 0.235f);
            addCtrl(ParamID::oscADetune,   "S/H 1", St::FaderSH101, arpGrn, 0.428f, 0.455f, 0.036f, 0.255f);
            addCtrl(ParamID::modAmt(4),    "S/H 2", St::FaderSH101, arpGrn, 0.466f, 0.455f, 0.036f, 0.255f);
            addCtrl(ParamID::vintageDrift, "LAG",   St::FaderSH101, arpOrg, 0.514f, 0.455f, 0.038f, 0.255f);

            // === COL 5 (x: 0.562..0.784): VCF / HPF / DRIVE / VCA Top + AUDIO MIXER & VCF MOD Bottom! ===
            addCtrl(ParamID::fltCutoff,   "VCF",    St::FaderSH101, arpBlu, 0.566f, 0.068f, 0.036f, 0.235f);
            addCtrl(ParamID::fltRes,      "RES",    St::FaderSH101, arpRed, 0.603f, 0.068f, 0.036f, 0.235f);
            addSwitch("4075", Sw::SlideSH101, arpBtn, arpOrg, 0.640f, 0.100f, 0.034f, 0.150f,
                [this]() { return static_cast<int>(std::round(getParamRaw(ParamID::fltMode))) == 1; },
                [this]() { setParamRaw(ParamID::fltMode, static_cast<int>(std::round(getParamRaw(ParamID::fltMode))) == 1 ? 0.0f : 1.0f); });
            addCtrl(ParamID::flt2Cutoff,  "HPF",    St::FaderSH101, arpBlu, 0.678f, 0.068f, 0.036f, 0.235f);
            addSwitch("DRV", Sw::SlideSH101, arpBtn, arpRed, 0.715f, 0.100f, 0.030f, 0.150f,
                [this]() { return getParamRaw(ParamID::fltDrive) >= 0.45f; },
                [this]() { setParamRaw(ParamID::fltDrive, getParamRaw(ParamID::fltDrive) >= 0.45f ? 0.15f : 0.68f); });
            addCtrl(ParamID::masterGain,  "GAIN",   St::FaderSH101, arpWht, 0.746f, 0.068f, 0.036f, 0.235f);

            addCtrl(ParamID::noiseLevel,  "NOIS",   St::FaderSH101, arpWht, 0.566f, 0.455f, 0.035f, 0.255f);
            addCtrl(ParamID::oscALevel,   "VCO1",   St::FaderSH101, arpBlu, 0.602f, 0.455f, 0.035f, 0.255f);
            addCtrl(ParamID::oscBLevel,   "VCO2",   St::FaderSH101, arpBlu, 0.638f, 0.455f, 0.035f, 0.255f);
            addCtrl(ParamID::fltKeytrack, "KYBD",   St::FaderSH101, arpOrg, 0.674f, 0.455f, 0.035f, 0.255f);
            addCtrl(ParamID::fltFat,      "LFO",    St::FaderSH101, arpGrn, 0.710f, 0.455f, 0.035f, 0.255f);
            addCtrl(ParamID::modAmt(1),   "ADSR",   St::FaderSH101, arpOrg, 0.746f, 0.455f, 0.035f, 0.255f);

            // === COL 6 (x: 0.788..0.974): AR ENVELOPE Top + ADSR ENVELOPE Bottom! ===
            addCtrl(ParamID::envAttack(2),  "ATK",  St::FaderSH101, arpRed, 0.794f, 0.068f, 0.038f, 0.235f);
            addCtrl(ParamID::envRelease(2), "REL",  St::FaderSH101, arpRed, 0.836f, 0.068f, 0.038f, 0.235f);

            addCtrl(ParamID::envAttack(1),  "A",    St::FaderSH101, arpOrg, 0.794f, 0.455f, 0.036f, 0.255f);
            addCtrl(ParamID::envDecay(1),   "D",    St::FaderSH101, arpOrg, 0.832f, 0.455f, 0.036f, 0.255f);
            addCtrl(ParamID::envSustain(1), "S",    St::FaderSH101, arpOrg, 0.870f, 0.455f, 0.036f, 0.255f);
            addCtrl(ParamID::envRelease(1), "R",    St::FaderSH101, arpOrg, 0.908f, 0.455f, 0.036f, 0.255f);

            // Bottom Authentic Mini Slide Toggles (RING MOD / HALL REV / CHORUS!)
            addSwitch("RING MOD", Sw::SlideSH101, arpBtn, arpRed, 0.566f, 0.735f, 0.048f, 0.130f,
                [this]() { return static_cast<int>(std::round(getParamRaw(ParamID::oscAWarpMode))) == 5; },
                [this]() {
                    bool on = static_cast<int>(std::round(getParamRaw(ParamID::oscAWarpMode))) == 5;
                    setParamRaw(ParamID::oscAWarpMode, on ? 0.0f : 5.0f);
                    if (!on && getParamRaw(ParamID::oscAWarpAmt) < 0.2f) setParamRaw(ParamID::oscAWarpAmt, 0.48f);
                });
            addSwitch("CHORUS", Sw::SlideSH101, arpBtn, arpBlu, 0.800f, 0.735f, 0.052f, 0.130f,
                [this]() { return getParamRaw(ParamID::fxChorusOn) >= 0.5f; },
                [this]() { setParamRaw(ParamID::fxChorusOn, getParamRaw(ParamID::fxChorusOn) < 0.5f ? 1.0f : 0.0f); });
            addSwitch("HALL REV", Sw::SlideSH101, arpBtn, arpOrg, 0.862f, 0.735f, 0.056f, 0.130f,
                [this]() { return getParamRaw(ParamID::fxReverbOn) >= 0.5f; },
                [this]() { setParamRaw(ParamID::fxReverbOn, getParamRaw(ParamID::fxReverbOn) < 0.5f ? 1.0f : 0.0f); });
            break;
        }

        case Model_Vektor7: // 1983 Yamaha DX7 — Photo-Faithful Brown-Charcoal Chassis, 32-Alg Chart, Mint-Teal Membrane Matrix & Green LCD!
        {
            const juce::Colour dxTeal (0xFF28B894); // Iconic DX7 turquoise/mint-teal membrane button!
            const juce::Colour dxCoral(0xFFE05246); // Iconic DX7 STORE coral-red membrane!
            const juce::Colour dxLilac(0xFF9E7AC8); // Iconic DX7 EDIT lavender-lilac membrane!
            const juce::Colour dxAmber(0xFFE29D52); // Iconic DX7 FUNCTION peach-amber membrane!
            const juce::Colour dxWht  (0xFFEAECE8);

            // FAR-LEFT: Iconic DX7 Recessed VOLUME & DATA ENTRY (FM INDEX) Vertical Faders + NO/YES Membrane Switches!
            addCtrl(ParamID::masterGain,  "VOLUME",     St::FaderSH101, dxWht,  0.026f, 0.415f, 0.048f, 0.385f);
            addCtrl(ParamID::oscAWarpAmt, "DATA ENTRY", St::FaderSH101, dxTeal, 0.082f, 0.415f, 0.056f, 0.385f);
            addSwitch("CHOR", Sw::ButtonDx7Membrane, dxTeal, dxTeal, 0.026f, 0.832f, 0.052f, 0.090f,
                [this]() { return getParamRaw(ParamID::fxChorusOn) >= 0.5f; },
                [this]() { setParamRaw(ParamID::fxChorusOn, getParamRaw(ParamID::fxChorusOn) < 0.5f ? 1.0f : 0.0f); });
            addSwitch("HALL", Sw::ButtonDx7Membrane, dxTeal, dxTeal, 0.084f, 0.832f, 0.054f, 0.090f,
                [this]() { return getParamRaw(ParamID::fxReverbOn) >= 0.5f; },
                [this]() { setParamRaw(ParamID::fxReverbOn, getParamRaw(ParamID::fxReverbOn) < 0.5f ? 1.0f : 0.0f); });

            // CENTER-LEFT: Iconic DX7 Coral / Lilac / Teal / Amber Function Membrane Buttons (2x4 above Red LED + Green LCD!)
            addSwitch("EP1 TINE", Sw::ButtonDx7Membrane, dxCoral, dxCoral, 0.154f, 0.420f, 0.070f, 0.072f,
                [this]() { return static_cast<int>(std::round(getParamRaw(ParamID::oscAWt))) == 1; },
                [this]() {
                    setParamRaw(ParamID::oscAWt, 1.0f); setParamRaw(ParamID::oscAWtPos, 0.18f);
                    setParamRaw(ParamID::oscBWtPos, 0.96f); setParamRaw(ParamID::oscAWarpAmt, 0.46f);
                    setParamRaw(ParamID::oscABlend, 0.62f); setParamRaw(ParamID::oscBWarpAmt, 0.0f);
                    setParamRaw(ParamID::fltDrive, 0.22f); setParamRaw(ParamID::envDecay(2), 0.34f);
                    setParamRaw(ParamID::envAttack(1), 0.002f); setParamRaw(ParamID::envDecay(1), 2.4f);
                    setParamRaw(ParamID::envSustain(1), 0.12f); setParamRaw(ParamID::envRelease(1), 0.62f);
                    repaint();
                });
            addSwitch("TUBULAR", Sw::ButtonDx7Membrane, dxTeal, dxTeal, 0.228f, 0.420f, 0.070f, 0.072f,
                [this]() { return static_cast<int>(std::round(getParamRaw(ParamID::oscAWt))) == 3; },
                [this]() {
                    setParamRaw(ParamID::oscAWt, 3.0f); setParamRaw(ParamID::oscAWtPos, 0.45f);
                    setParamRaw(ParamID::oscBWtPos, 0.82f); setParamRaw(ParamID::oscAWarpAmt, 0.72f);
                    setParamRaw(ParamID::oscABlend, 0.78f); setParamRaw(ParamID::oscBWarpAmt, 0.65f);
                    setParamRaw(ParamID::fltDrive, 0.36f); setParamRaw(ParamID::envDecay(2), 1.45f);
                    setParamRaw(ParamID::envAttack(1), 0.002f); setParamRaw(ParamID::envDecay(1), 3.4f);
                    setParamRaw(ParamID::envSustain(1), 0.0f); setParamRaw(ParamID::envRelease(1), 1.8f);
                    repaint();
                });
            addSwitch("SLAP BSS", Sw::ButtonDx7Membrane, dxTeal, dxTeal, 0.302f, 0.420f, 0.070f, 0.072f,
                [this]() { return static_cast<int>(std::round(getParamRaw(ParamID::oscAWt))) == 2; },
                [this]() {
                    setParamRaw(ParamID::oscAWt, 2.0f); setParamRaw(ParamID::oscAWtPos, 0.15f);
                    setParamRaw(ParamID::oscBWtPos, 0.30f); setParamRaw(ParamID::oscAWarpAmt, 0.78f);
                    setParamRaw(ParamID::oscABlend, 0.55f); setParamRaw(ParamID::oscBWarpAmt, 0.0f);
                    setParamRaw(ParamID::fltDrive, 0.52f); setParamRaw(ParamID::envDecay(2), 0.16f);
                    setParamRaw(ParamID::envAttack(1), 0.002f); setParamRaw(ParamID::envDecay(1), 0.38f);
                    setParamRaw(ParamID::envSustain(1), 0.28f); setParamRaw(ParamID::envRelease(1), 0.14f);
                    repaint();
                });
            addSwitch("FM BRASS", Sw::ButtonDx7Membrane, dxLilac, dxLilac, 0.376f, 0.420f, 0.070f, 0.072f,
                [this]() { return static_cast<int>(std::round(getParamRaw(ParamID::oscAWt))) == 0 || static_cast<int>(std::round(getParamRaw(ParamID::oscAWt))) == 4; },
                [this]() {
                    setParamRaw(ParamID::oscAWt, 4.0f); setParamRaw(ParamID::oscAWtPos, 0.16f);
                    setParamRaw(ParamID::oscBWtPos, 0.16f); setParamRaw(ParamID::oscAWarpAmt, 0.68f);
                    setParamRaw(ParamID::oscABlend, 0.62f); setParamRaw(ParamID::oscBWarpAmt, 0.0f);
                    setParamRaw(ParamID::fltDrive, 0.64f); setParamRaw(ParamID::envDecay(2), 0.45f);
                    setParamRaw(ParamID::envAttack(1), 0.032f); setParamRaw(ParamID::envDecay(1), 0.70f);
                    setParamRaw(ParamID::envSustain(1), 0.80f); setParamRaw(ParamID::envRelease(1), 0.35f);
                    repaint();
                });

            // Row 2 Left Membrane Controls (SHIMMER + UNISON beside the Green LCD!)
            addSwitch("SHIMMER", Sw::ButtonDx7Membrane, dxLilac, dxLilac, 0.154f, 0.500f, 0.070f, 0.068f,
                [this]() { return getParamRaw(ParamID::fxShimmerOn) >= 0.5f; },
                [this]() { setParamRaw(ParamID::fxShimmerOn, getParamRaw(ParamID::fxShimmerOn) < 0.5f ? 1.0f : 0.0f); });
            addSwitch("DELAY",   Sw::ButtonDx7Membrane, dxAmber, dxAmber, 0.154f, 0.576f, 0.070f, 0.068f,
                [this]() { return getParamRaw(ParamID::fxDelayOn) >= 0.5f; },
                [this]() { setParamRaw(ParamID::fxDelayOn, getParamRaw(ParamID::fxDelayOn) < 0.5f ? 1.0f : 0.0f); });

            // RIGHT TOP: ICONIC 2x8 MINT-TEAL DX7 FLAT MEMBRANE MATRIX (ALG 1..8 + 8 Operator/Voice Membrane Keys!)
            static const char* kAlgLbls[8] = {
                "1 BRASS", "2 EP1", "3 BASS", "4 BELL",
                "5 STRG",  "6 PAD", "7 ORGN", "8 ADD6"
            };
            const float mw = 0.062f;
            for (int a = 0; a < 8; ++a)
            {
                addSwitch(kAlgLbls[a], Sw::ButtonDx7Membrane, dxTeal, dxTeal,
                    0.474f + static_cast<float>(a) * mw, 0.420f, mw - 0.004f, 0.088f,
                    [this, a]() { return static_cast<int>(std::round(getParamRaw(ParamID::oscAWt))) == a; },
                    [this, a]() { setParamRaw(ParamID::oscAWt, static_cast<float>(a)); repaint(); });
            }
            // Second Iconic Mint-Teal Membrane Row (9..16: Quick Ratio / Detune / Poly / Voice Modes!)
            static const char* kRow2Lbls[8] = {
                "9 RAT 1", "10 RAT 2", "11 RAT 7", "12 RAT14",
                "13 FB LO", "14 FB HI", "15 POLY",  "16 UNIS"
            };
            for (int b = 0; b < 8; ++b)
            {
                addSwitch(kRow2Lbls[b], Sw::ButtonDx7Membrane, dxTeal, dxTeal,
                    0.474f + static_cast<float>(b) * mw, 0.520f, mw - 0.004f, 0.088f,
                    [this, b]() {
                        if (b == 6) return static_cast<int>(std::round(getParamRaw(ParamID::oscAUnison))) <= 1;
                        if (b == 7) return static_cast<int>(std::round(getParamRaw(ParamID::oscAUnison))) > 1;
                        if (b == 4) return getParamRaw(ParamID::fltDrive) < 0.35f;
                        if (b == 5) return getParamRaw(ParamID::fltDrive) >= 0.35f;
                        return false;
                    },
                    [this, b]() {
                        if (b == 0) setParamRaw(ParamID::oscAWtPos, 0.15f);
                        else if (b == 1) setParamRaw(ParamID::oscAWtPos, 0.30f);
                        else if (b == 2) setParamRaw(ParamID::oscBWtPos, 0.85f);
                        else if (b == 3) setParamRaw(ParamID::oscBWtPos, 1.00f);
                        else if (b == 4) setParamRaw(ParamID::fltDrive, 0.16f);
                        else if (b == 5) setParamRaw(ParamID::fltDrive, 0.62f);
                        else if (b == 6) { setParamRaw(ParamID::polyMode, 0.0f); setParamRaw(ParamID::oscAUnison, 1.0f); }
                        else if (b == 7) { setParamRaw(ParamID::oscAUnison, 4.0f); setParamRaw(ParamID::oscADetune, 0.22f); }
                        repaint();
                    });
            }

            // RIGHT BOTTOM: Sleek 8-Knob Direct 6-Operator FM Parameter Strip (zero menu diving!)
            const float kw = 0.062f, ky = 0.655f, kh = 0.275f;
            addCtrl(ParamID::fltDrive,     "OP6 FB",   St::KnobProphetBlack, dxWht,  0.474f + 0 * kw, ky, kw, kh);
            addCtrl(ParamID::oscAWtPos,    "MOD RAT",  St::KnobProphetBlack, dxWht,  0.474f + 1 * kw, ky, kw, kh);
            addCtrl(ParamID::oscBWtPos,    "TINE RAT", St::KnobProphetBlack, dxWht,  0.474f + 2 * kw, ky, kw, kh);
            addCtrl(ParamID::oscABlend,    "TINE LVL", St::KnobProphetBlack, dxWht,  0.474f + 3 * kw, ky, kw, kh);
            addCtrl(ParamID::oscBWarpAmt,  "BELL SHF", St::KnobProphetBlack, dxWht,  0.474f + 4 * kw, ky, kw, kh);
            addCtrl(ParamID::envDecay(2),  "TINE DEC", St::KnobProphetBlack, dxWht,  0.474f + 5 * kw, ky, kw, kh);
            addCtrl(ParamID::envAttack(1), "AMP ATK",  St::KnobProphetBlack, dxWht,  0.474f + 6 * kw, ky, kw, kh);
            addCtrl(ParamID::envRelease(1),"AMP REL",  St::KnobProphetBlack, dxWht,  0.474f + 7 * kw, ky, kw, kh);
            break;
        }

        case Model_ClavierII: // 1980 Synclavier II — Photo-Faithful American Mahogany Cabinet + Giant Silver Wheel + Glowing Red ORK Buttons!
        {
            const juce::Colour nedRed(0xFFFF382A);
            const juce::Colour nedInk(0xFFECEAE6);

            // FAR-LEFT: Iconic Giant Spun Brushed-Aluminum Synclavier II Data Entry Wheel (FM INDEX)!
            addCtrl(ParamID::oscAWarpAmt, "DATA / FM INDEX", St::KnobSynclavierSilver, nedInk, 0.032f, 0.215f, 0.114f, 0.370f);

            // MODULE 1 (x: 0.244..0.440): ENVELOPE GENERATORS (4 Compact Knobs) + PITCH & HARMONIC CONTROL (8 Red ORK Bank Buttons!)
            const float ekw = 0.047f;
            addCtrl(ParamID::envAttack(1),  "VE ATK", St::KnobProphetBlack, nedInk, 0.246f + 0 * ekw, 0.130f, ekw, 0.255f);
            addCtrl(ParamID::envRelease(1), "VE REL", St::KnobProphetBlack, nedInk, 0.246f + 1 * ekw, 0.130f, ekw, 0.255f);
            addCtrl(ParamID::envAttack(2),  "HE ATK", St::KnobProphetBlack, nedInk, 0.246f + 2 * ekw, 0.130f, ekw, 0.255f);
            addCtrl(ParamID::envDecay(2),   "HE DEC", St::KnobProphetBlack, nedInk, 0.246f + 3 * ekw, 0.130f, ekw, 0.255f);

            static const char* kBankLbls[8] = {
                "GONG", "GLASS", "BRASS", "FLUTE",
                "ORGAN", "CHOIR", "STRGS", "24H AI"
            };
            for (int b = 0; b < 8; ++b)
            {
                const int row = b / 4, col = b % 4;
                addSwitch(kBankLbls[b], Sw::ButtonOrkRed, nedRed, nedRed,
                    0.246f + static_cast<float>(col) * 0.0475f,
                    0.485f + static_cast<float>(row) * 0.135f,
                    0.046f, 0.125f,
                    [this, b]() { return static_cast<int>(std::round(getParamRaw(ParamID::oscAWt))) == b; },
                    [this, b]() { setParamRaw(ParamID::oscAWt, static_cast<float>(b)); repaint(); });
            }

            // MODULE 2 BOTTOM (under 24-Harmonic Red LED Monitor at x: 0.448..0.668): 4 FM/Harmonic Timbre Knobs!
            const float mkw = 0.054f;
            addCtrl(ParamID::oscBWtPos,   "FM RATIO", St::KnobProphetBlack, nedInk, 0.450f + 0 * mkw, 0.495f, mkw, 0.265f);
            addCtrl(ParamID::oscBWarpAmt, "FM FINE",  St::KnobProphetBlack, nedInk, 0.450f + 1 * mkw, 0.495f, mkw, 0.265f);
            addCtrl(ParamID::oscAWtPos,   "24H MRPH", St::KnobProphetBlack, nedInk, 0.450f + 2 * mkw, 0.495f, mkw, 0.265f);
            addCtrl(ParamID::oscABlend,   "PART 3-4", St::KnobProphetBlack, nedInk, 0.450f + 3 * mkw, 0.495f, mkw, 0.265f);

            // MODULE 3 (x: 0.678..0.786): KEYBOARD INSTRUMENT CONTROL (2x2 Knobs)!
            addCtrl(ParamID::oscBSemi,    "P3-4 SEM", St::KnobProphetBlack, nedInk, 0.680f, 0.130f, 0.052f, 0.255f);
            addCtrl(ParamID::oscADetune,  "STEREO",   St::KnobProphetBlack, nedInk, 0.734f, 0.130f, 0.052f, 0.255f);
            addCtrl(ParamID::fltDrive,    "AIR",      St::KnobProphetBlack, nedInk, 0.680f, 0.495f, 0.052f, 0.265f);
            addCtrl(ParamID::masterGain,  "OUTPUT",   St::KnobProphetBlack, nedInk, 0.734f, 0.495f, 0.052f, 0.265f);

            // MODULE 4 (x: 0.794..0.964): TIMBRE STORE / RECALL — Iconic 2x4 Glowing Ruby-Red ORK Button Grid!
            addSwitch("BEAT GONG", Sw::ButtonOrkRed, nedRed, nedRed, 0.796f, 0.165f, 0.041f, 0.135f,
                [this]() { return static_cast<int>(std::round(getParamRaw(ParamID::oscAWt))) == 0; },
                [this]() {
                    setParamRaw(ParamID::oscAWt, 0.0f); setParamRaw(ParamID::oscAWtPos, 0.80f);
                    setParamRaw(ParamID::oscAWarpAmt, 0.68f); setParamRaw(ParamID::oscBWtPos, 0.30f);
                    setParamRaw(ParamID::oscABlend, 0.64f); setParamRaw(ParamID::oscBSemi, 7.0f);
                    setParamRaw(ParamID::envAttack(1), 0.004f); setParamRaw(ParamID::envRelease(1), 2.4f);
                    repaint();
                });
            addSwitch("GLASS HRP", Sw::ButtonOrkRed, nedRed, nedRed, 0.838f, 0.165f, 0.041f, 0.135f,
                [this]() { return static_cast<int>(std::round(getParamRaw(ParamID::oscAWt))) == 1; },
                [this]() {
                    setParamRaw(ParamID::oscAWt, 1.0f); setParamRaw(ParamID::oscAWtPos, 0.62f);
                    setParamRaw(ParamID::oscAWarpAmt, 0.36f); setParamRaw(ParamID::oscBWtPos, 0.58f);
                    setParamRaw(ParamID::oscABlend, 0.52f); setParamRaw(ParamID::oscBSemi, 12.0f);
                    setParamRaw(ParamID::envAttack(1), 0.008f); setParamRaw(ParamID::envRelease(1), 1.25f);
                    repaint();
                });
            addSwitch("80s BRASS", Sw::ButtonOrkRed, nedRed, nedRed, 0.880f, 0.165f, 0.041f, 0.135f,
                [this]() { return static_cast<int>(std::round(getParamRaw(ParamID::oscAWt))) == 2; },
                [this]() {
                    setParamRaw(ParamID::oscAWt, 2.0f); setParamRaw(ParamID::oscAWtPos, 0.78f);
                    setParamRaw(ParamID::oscAWarpAmt, 0.44f); setParamRaw(ParamID::oscBWtPos, 0.15f);
                    setParamRaw(ParamID::oscABlend, 0.58f); setParamRaw(ParamID::oscBSemi, 0.0f);
                    setParamRaw(ParamID::envAttack(1), 0.045f); setParamRaw(ParamID::envRelease(1), 0.52f);
                    repaint();
                });
            addSwitch("CATHEDRAL", Sw::ButtonOrkRed, nedRed, nedRed, 0.922f, 0.165f, 0.041f, 0.135f,
                [this]() { return static_cast<int>(std::round(getParamRaw(ParamID::oscAWt))) == 5; },
                [this]() {
                    setParamRaw(ParamID::oscAWt, 5.0f); setParamRaw(ParamID::oscAWtPos, 0.68f);
                    setParamRaw(ParamID::oscAWarpAmt, 0.20f); setParamRaw(ParamID::oscBWtPos, 0.43f);
                    setParamRaw(ParamID::oscABlend, 0.62f); setParamRaw(ParamID::oscBSemi, 12.0f);
                    setParamRaw(ParamID::envAttack(1), 0.35f); setParamRaw(ParamID::envRelease(1), 1.65f);
                    repaint();
                });

            // Row 2 ORK FX & Poly Buttons
            addSwitch("CHORUS",  Sw::ButtonOrkRed, nedRed, nedRed, 0.796f, 0.520f, 0.041f, 0.135f,
                [this]() { return getParamRaw(ParamID::fxChorusOn) >= 0.5f; },
                [this]() { setParamRaw(ParamID::fxChorusOn, getParamRaw(ParamID::fxChorusOn) < 0.5f ? 1.0f : 0.0f); });
            addSwitch("FDN HALL",Sw::ButtonOrkRed, nedRed, nedRed, 0.838f, 0.520f, 0.041f, 0.135f,
                [this]() { return getParamRaw(ParamID::fxReverbOn) >= 0.5f; },
                [this]() { setParamRaw(ParamID::fxReverbOn, getParamRaw(ParamID::fxReverbOn) < 0.5f ? 1.0f : 0.0f); });
            addSwitch("SHIMMER", Sw::ButtonOrkRed, nedRed, nedRed, 0.880f, 0.520f, 0.041f, 0.135f,
                [this]() { return getParamRaw(ParamID::fxShimmerOn) >= 0.5f; },
                [this]() { setParamRaw(ParamID::fxShimmerOn, getParamRaw(ParamID::fxShimmerOn) < 0.5f ? 1.0f : 0.0f); });
            addSwitch("DELAY",   Sw::ButtonOrkRed, nedRed, nedRed, 0.922f, 0.520f, 0.041f, 0.135f,
                [this]() { return getParamRaw(ParamID::fxDelayOn) >= 0.5f; },
                [this]() { setParamRaw(ParamID::fxDelayOn, getParamRaw(ParamID::fxDelayOn) < 0.5f ? 1.0f : 0.0f); });
            break;
        }

        case Model_Hexa6: // 1981 Korg Polysix — Photo-Faithful Walnut Cheeks + Midnight Navy-Blue Panel + Cream Knobs & Illuminated Programmer!
        {
            const juce::Colour pCream(0xFFEAE2CC);  // Iconic Korg Polysix warm cream/ivory backlit button!
            const juce::Colour pOrg  (0xFFE89828);  // Iconic Polysix blazing amber-orange ARPEGGIO button!
            const juce::Colour pRed  (0xFFE0322A);  // Iconic Polysix blazing crimson WRITE button!
            const juce::Colour pLed  (0xFFFF3628);
            const juce::Colour pInk  (0xFFEDF2F7);

            const float r1y = 0.155f, r2y = 0.455f, kh = 0.245f;

            // === COL 1: OUTPUT & TUNE / BEND (x: 0.024..0.128) ===
            addCtrl(ParamID::masterGain,   "VOLUME",  St::KnobPolysixCream, pInk, 0.026f, r1y, 0.048f, kh);
            addCtrl(ParamID::oscAFine,     "TUNE",    St::KnobPolysixCream, pInk, 0.076f, r1y, 0.048f, kh);
            addCtrl(ParamID::vintageDrift, "DRIFT",   St::KnobPolysixCream, pInk, 0.076f, r2y, 0.048f, kh);

            // === COL 2: VCO (Top) & MG (Bottom) (x: 0.130..0.340) ===
            const float vkw = 0.041f;
            addCtrl(ParamID::oscAOct,     "OCTAVE",  St::KnobPolysixCream, pInk, 0.134f + 0 * vkw, r1y, vkw, kh);
            addCtrl(ParamID::oscAWtPos,   "WAVE",    St::KnobPolysixCream, pInk, 0.134f + 1 * vkw, r1y, vkw, kh);
            addCtrl(ParamID::oscAWarpAmt, "PW/PWM",  St::KnobPolysixCream, pInk, 0.134f + 2 * vkw, r1y, vkw, kh);
            addCtrl(ParamID::lfoRate(2),  "PWM SPD", St::KnobPolysixCream, pInk, 0.134f + 3 * vkw, r1y, vkw, kh);
            addCtrl(ParamID::subLevel,    "SUB OSC", St::KnobPolysixCream, pInk, 0.134f + 4 * vkw, r1y, vkw, kh);

            addCtrl(ParamID::lfoRate(1),  "FREQ",    St::KnobPolysixCream, pInk, 0.160f, r2y, 0.048f, kh);
            addCtrl(ParamID::glideTime,   "DELAY",   St::KnobPolysixCream, pInk, 0.214f, r2y, 0.048f, kh);
            addCtrl(ParamID::modAmt(2),   "LEVEL",   St::KnobPolysixCream, pInk, 0.268f, r2y, 0.048f, kh);

            // === COL 3: SSM2044 VCF (Top) & SSM2056 EG (Bottom) (x: 0.344..0.526) ===
            const float fkw = 0.044f;
            addCtrl(ParamID::fltCutoff,     "CUTOFF",  St::KnobPolysixCream, pInk, 0.348f + 0 * fkw, r1y, fkw, kh);
            addCtrl(ParamID::fltRes,        "RESON",   St::KnobPolysixCream, pInk, 0.348f + 1 * fkw, r1y, fkw, kh);
            addCtrl(ParamID::modAmt(1),     "EG INT",  St::KnobPolysixCream, pInk, 0.348f + 2 * fkw, r1y, fkw, kh);
            addCtrl(ParamID::fltKeytrack,   "KBD TRK", St::KnobPolysixCream, pInk, 0.348f + 3 * fkw, r1y, fkw, kh);

            addCtrl(ParamID::envAttack(1),  "ATTACK",  St::KnobPolysixCream, pInk, 0.348f + 0 * fkw, r2y, fkw, kh);
            addCtrl(ParamID::envDecay(1),   "DECAY",   St::KnobPolysixCream, pInk, 0.348f + 1 * fkw, r2y, fkw, kh);
            addCtrl(ParamID::envSustain(1), "SUSTAIN", St::KnobPolysixCream, pInk, 0.348f + 2 * fkw, r2y, fkw, kh);
            addCtrl(ParamID::envRelease(1), "RELEASE", St::KnobPolysixCream, pInk, 0.348f + 3 * fkw, r2y, fkw, kh);

            // === COL 4: VCA (Top) & MN3004 BBD EFFECTS (Bottom) (x: 0.530..0.630) ===
            addCtrl(ParamID::fltDrive,    "ATTEN",   St::KnobPolysixCream, pInk, 0.556f, r1y, 0.048f, kh);
            addCtrl(ParamID::oscBWtPos,   "FX SPD",  St::KnobPolysixCream, pInk, 0.534f, r2y, 0.046f, kh);
            addCtrl(ParamID::oscBBlend,   "FX DPTH", St::KnobPolysixCream, pInk, 0.582f, r2y, 0.046f, kh);

            // === COL 5: ARPEGGIATOR & KEY ASSIGN MODE (x: 0.634..0.774) ===
            addCtrl(ParamID::fltFat, "SPEED", St::KnobPolysixCream, pInk, 0.638f, r1y, 0.048f, kh);
            addSwitch("SUB -2", Sw::SlideSH101, pCream, pOrg, 0.692f, 0.175f, 0.036f, 0.180f,
                [this]() { return static_cast<int>(std::round(getParamRaw(ParamID::subOct))) <= -2; },
                [this]() {
                    setParamRaw(ParamID::subOn, 1.0f);
                    int cur = static_cast<int>(std::round(getParamRaw(ParamID::subOct)));
                    setParamRaw(ParamID::subOct, cur <= -2 ? -1.0f : -2.0f);
                });
            addSwitch("SHIM", Sw::SlideSH101, pCream, pOrg, 0.732f, 0.175f, 0.036f, 0.180f,
                [this]() { return getParamRaw(ParamID::fxShimmerOn) >= 0.5f; },
                [this]() { setParamRaw(ParamID::fxShimmerOn, getParamRaw(ParamID::fxShimmerOn) < 0.5f ? 1.0f : 0.0f); });

            // Iconic Amber-Orange ARPEGGIO Button + 4 Cream Backlit KEY ASSIGN MODE Buttons!
            const float kby = 0.495f, kbh = 0.200f;
            addSwitch("ARP",   Sw::JupiterChiclet, pOrg,   pLed, 0.638f, kby, 0.026f, kbh,
                [this]() { return getParamRaw(ParamID::arpOn) >= 0.5f; },
                [this]() { setParamRaw(ParamID::arpOn, getParamRaw(ParamID::arpOn) < 0.5f ? 1.0f : 0.0f); });
            addSwitch("HOLD",  Sw::JupiterChiclet, pCream, pLed, 0.668f, kby, 0.025f, kbh,
                [this]() { return getParamRaw(ParamID::fxDelayOn) >= 0.5f; },
                [this]() { setParamRaw(ParamID::fxDelayOn, getParamRaw(ParamID::fxDelayOn) < 0.5f ? 1.0f : 0.0f); });
            addSwitch("CHRD",  Sw::JupiterChiclet, pCream, pLed, 0.694f, kby, 0.025f, kbh,
                [this]() { return static_cast<int>(std::round(getParamRaw(ParamID::chordMode))) > 0; },
                [this]() { setParamRaw(ParamID::chordMode, static_cast<int>(std::round(getParamRaw(ParamID::chordMode))) == 0 ? 4.0f : 0.0f); });
            addSwitch("UNI",   Sw::JupiterChiclet, pCream, pLed, 0.720f, kby, 0.025f, kbh,
                [this]() { return static_cast<int>(std::round(getParamRaw(ParamID::polyMode))) == 1; },
                [this]() { setParamRaw(ParamID::polyMode, 1.0f); });
            addSwitch("POLY",  Sw::JupiterChiclet, pCream, pLed, 0.746f, kby, 0.025f, kbh,
                [this]() { return static_cast<int>(std::round(getParamRaw(ParamID::polyMode))) == 0; },
                [this]() { setParamRaw(ParamID::polyMode, 0.0f); });

            // === COL 6: PROGRAMMER (x: 0.778..0.976) — Top Bank/BBD + Red WRITE + Bottom 8 Cream Program Buttons! ===
            static const char* kBbdShort[4] = { "OFF", "CHOR", "PHAS", "ENS" };
            for (int m = 0; m < 4; ++m)
            {
                addSwitch(kBbdShort[m], Sw::JupiterChiclet, pCream, pLed,
                    0.784f + static_cast<float>(m) * 0.026f, 0.165f, 0.024f, 0.195f,
                    [this, m]() { return static_cast<int>(std::round(getParamRaw(ParamID::oscBWt))) == m; },
                    [this, m]() { setParamRaw(ParamID::oscBWt, static_cast<float>(m)); repaint(); });
            }
            addSwitch("SUB",  Sw::JupiterChiclet, pCream, pLed, 0.902f, 0.165f, 0.026f, 0.195f,
                [this]() { return getParamRaw(ParamID::subOn) >= 0.5f; },
                [this]() { setParamRaw(ParamID::subOn, getParamRaw(ParamID::subOn) < 0.5f ? 1.0f : 0.0f); });
            addSwitch("HALL", Sw::JupiterChiclet, pRed,   pLed, 0.936f, 0.165f, 0.028f, 0.195f,
                [this]() { return getParamRaw(ParamID::fxReverbOn) >= 0.5f; },
                [this]() { setParamRaw(ParamID::fxReverbOn, getParamRaw(ParamID::fxReverbOn) < 0.5f ? 1.0f : 0.0f); });

            // Iconic 8 Square Cream PROGRAM Buttons (1..8) recalling classic Polysix timbres!
            auto applyHexaProg = [this](int idx)
            {
                hexa6ProgIdx = juce::jlimit(0, 7, idx);
                switch (hexa6ProgIdx)
                {
                    case 0: // Polysix Ensemble Strings
                        setParamRaw(ParamID::oscAWtPos, 0.66f); setParamRaw(ParamID::fltCutoff, 3200.0f); setParamRaw(ParamID::fltRes, 0.24f);
                        setParamRaw(ParamID::oscBWt, 3.0f); setParamRaw(ParamID::envAttack(1), 0.38f); setParamRaw(ParamID::envRelease(1), 1.4f); break;
                    case 1: // Fat SSM2044 Brass
                        setParamRaw(ParamID::oscAWtPos, 0.66f); setParamRaw(ParamID::fltCutoff, 1450.0f); setParamRaw(ParamID::fltRes, 0.36f);
                        setParamRaw(ParamID::oscBWt, 1.0f); setParamRaw(ParamID::envAttack(1), 0.04f); setParamRaw(ParamID::envRelease(1), 0.45f); break;
                    case 2: // Lush BBD Chorus Pad
                        setParamRaw(ParamID::oscAWtPos, 0.92f); setParamRaw(ParamID::fltCutoff, 1850.0f); setParamRaw(ParamID::fltRes, 0.28f);
                        setParamRaw(ParamID::oscBWt, 3.0f); setParamRaw(ParamID::envAttack(1), 0.55f); setParamRaw(ParamID::envRelease(1), 1.9f); break;
                    case 3: // Analog Sub Bass
                        setParamRaw(ParamID::oscAWtPos, 0.66f); setParamRaw(ParamID::fltCutoff, 520.0f); setParamRaw(ParamID::fltRes, 0.44f);
                        setParamRaw(ParamID::oscBWt, 0.0f); setParamRaw(ParamID::subOn, 1.0f); setParamRaw(ParamID::subLevel, 0.72f);
                        setParamRaw(ParamID::envAttack(1), 0.004f); setParamRaw(ParamID::envRelease(1), 0.16f); break;
                    case 4: // Phaser Clav / Keys
                        setParamRaw(ParamID::oscAWtPos, 0.94f); setParamRaw(ParamID::fltCutoff, 2600.0f); setParamRaw(ParamID::fltRes, 0.48f);
                        setParamRaw(ParamID::oscBWt, 2.0f); setParamRaw(ParamID::envAttack(1), 0.005f); setParamRaw(ParamID::envRelease(1), 0.32f); break;
                    case 5: // Warm Organ
                        setParamRaw(ParamID::oscAWtPos, 0.36f); setParamRaw(ParamID::fltCutoff, 4200.0f); setParamRaw(ParamID::fltRes, 0.14f);
                        setParamRaw(ParamID::oscBWt, 1.0f); setParamRaw(ParamID::envAttack(1), 0.006f); setParamRaw(ParamID::envRelease(1), 0.22f); break;
                    case 6: // Unison Synth Lead
                        setParamRaw(ParamID::oscAWtPos, 0.66f); setParamRaw(ParamID::fltCutoff, 2900.0f); setParamRaw(ParamID::fltRes, 0.52f);
                        setParamRaw(ParamID::oscBWt, 1.0f); setParamRaw(ParamID::envAttack(1), 0.008f); setParamRaw(ParamID::envRelease(1), 0.28f); break;
                    default: // Dream Ensemble Arp
                        setParamRaw(ParamID::oscAWtPos, 0.86f); setParamRaw(ParamID::fltCutoff, 2100.0f); setParamRaw(ParamID::fltRes, 0.38f);
                        setParamRaw(ParamID::oscBWt, 3.0f); setParamRaw(ParamID::envAttack(1), 0.010f); setParamRaw(ParamID::envRelease(1), 0.55f); break;
                }
                repaint();
            };
            for (int p = 0; p < 8; ++p)
            {
                addSwitch(juce::String(p + 1), Sw::JupiterChiclet, pCream, pLed,
                    0.784f + static_cast<float>(p) * 0.0235f, kby, 0.022f, kbh,
                    [this, p]() { return hexa6ProgIdx == p; },
                    [applyHexaProg, p]() { applyHexaProg(p); });
            }
            break;
        }

        case Model_PageIIx: // Fairlight CMI Series IIx — Giant 3D Green-Phosphor CRT Monitor + Dual 8" Floppy Mainframe!
        {
            fairlightCrt = std::make_unique<FairlightCrtMonitor>(apvts, engine);
            addAndMakeVisible(*fairlightCrt);

            const juce::Colour p31(0xFF36F268);
            const juce::Colour p31Dim(0xFF1A9E42);
            const juce::Colour cmiBtn(0xFF2B2C28);

            // Right-Hand Mainframe Control Trimmers (below Dual 8" Floppy Drives — 2 cols x 3 rows, clean dark labels on cream putty!)
            const float kw = 0.095f, kh = 0.148f;
            addCtrl(ParamID::oscAWarpAmt,  "CLK kHz",  St::KnobAcid303, p31,    0.778f, 0.365f, kw, kh);
            addCtrl(ParamID::fltDrive,     "8-BIT",    St::KnobAcid303, p31Dim, 0.878f, 0.365f, kw, kh);
            addCtrl(ParamID::fltCutoff,    "SSM2045",  St::KnobAcid303, p31,    0.778f, 0.518f, kw, kh);
            addCtrl(ParamID::oscBWtPos,    "AIR/BOW",  St::KnobAcid303, p31Dim, 0.878f, 0.518f, kw, kh);
            addCtrl(ParamID::envAttack(1), "ATTACK",   St::KnobAcid303, p31,    0.778f, 0.671f, kw, kh);
            addCtrl(ParamID::envRelease(1),"RELEASE",  St::KnobAcid303, p31Dim, 0.878f, 0.671f, kw, kh);

            addSwitch("CHORUS", Sw::ChicletRoland, cmiBtn, p31, 0.776f, 0.848f, 0.098f, 0.092f,
                [this]() { return getParamRaw(ParamID::fxChorusOn) >= 0.5f; },
                [this]() { setParamRaw(ParamID::fxChorusOn, getParamRaw(ParamID::fxChorusOn) < 0.5f ? 1.0f : 0.0f); if (fairlightCrt) fairlightCrt->refreshFrame(true); });
            addSwitch("FDN HALL", Sw::ChicletRoland, cmiBtn, p31, 0.878f, 0.848f, 0.098f, 0.092f,
                [this]() { return getParamRaw(ParamID::fxReverbOn) >= 0.5f; },
                [this]() { setParamRaw(ParamID::fxReverbOn, getParamRaw(ParamID::fxReverbOn) < 0.5f ? 1.0f : 0.0f); if (fairlightCrt) fairlightCrt->refreshFrame(true); });
            break;
        }

        case Model_Linear50: // Roland D-50 (1987) — Matte Black Ribbed Chassis, RAM Card, XY Joystick, Olive LCD & 7-Structure Schematics!
        {
            linear50Joy = std::make_unique<Linear50Joystick>(apvts);
            addAndMakeVisible(*linear50Joy);

            const juce::Colour d50Cyan(0xFF28B4F2);
            const juce::Colour d50Red (0xFFFF3A3A);
            const juce::Colour d50Btn (0xFF262A31);
            const juce::Colour d50Dark(0xFF1D2026);

            // 8 Authentic D-50 PCM Waveform Buttons in a crisp 2x4 grid right below the sleek 40x2 Olive LCD!
            static const char* kPcmLbls[8] = {
                "1 BELL",  "2 VOX",   "3 PIZZ",  "4 GLASS",
                "5 MARMB", "6 BRASS", "7 ORGAN", "8 STEEL"
            };
            for (int i = 0; i < 8; ++i)
            {
                const int row = i / 4;
                const int col = i % 4;
                const float x0 = 0.278f + static_cast<float>(col) * 0.0815f;
                const float y0 = 0.360f + static_cast<float>(row) * 0.084f;
                addSwitch(kPcmLbls[i], Sw::ChicletRoland, d50Btn, d50Cyan, x0, y0, 0.0775f, 0.074f,
                    [this, i]() { return static_cast<int>(std::round(getParamRaw(ParamID::oscBWt))) == i; },
                    [this, i]() { setParamRaw(ParamID::oscBWt, static_cast<float>(i)); repaint(); });
            }

            // Left D-50 Concave Faders (MASTER/LVL & PCM ATTACK, matching D-50's iconic left slider strip!)
            addCtrl(ParamID::oscALevel,   "TONE LVL", St::VerticalFader, cream,   0.022f, 0.568f, 0.060f, 0.275f);
            addCtrl(ParamID::oscAWtPos,   "PCM ATK",  St::VerticalFader, d50Cyan, 0.088f, 0.568f, 0.060f, 0.275f);

            // Center-Right LA Synthesis Tactile Parameter Strip (10 sleek D-50 controls: TVF, RingMod, WG, Detune & TVA!)
            const float kw = 0.080f, kh = 0.275f, ky = 0.568f;
            addCtrl(ParamID::fltCutoff,     "TVF CUT",  St::KnobKorgPointed, d50Cyan, 0.168f + 0 * kw, ky, kw, kh);
            addCtrl(ParamID::fltRes,        "TVF RES",  St::KnobKorgPointed, d50Cyan, 0.168f + 1 * kw, ky, kw, kh);
            addCtrl(ParamID::oscAWarpAmt,   "RING MOD", St::KnobKorgPointed, d50Red,  0.168f + 2 * kw, ky, kw, kh);
            addCtrl(ParamID::oscBWtPos,     "WG SHAPE", St::KnobKorgPointed, cream,   0.168f + 3 * kw, ky, kw, kh);
            addCtrl(ParamID::oscBWarpAmt,   "WG PWM",   St::KnobKorgPointed, cream,   0.168f + 4 * kw, ky, kw, kh);
            addCtrl(ParamID::oscADetune,    "DETUNE",   St::KnobKorgPointed, d50Cyan, 0.168f + 5 * kw, ky, kw, kh);
            addCtrl(ParamID::oscBSemi,      "P2 SEMI",  St::KnobKorgPointed, gold,    0.168f + 6 * kw, ky, kw, kh);
            addCtrl(ParamID::envAttack(1),  "TVA ATK",  St::KnobKorgPointed, cream,   0.168f + 7 * kw, ky, kw, kh);
            addCtrl(ParamID::envDecay(1),   "TVA DEC",  St::KnobKorgPointed, cream,   0.168f + 8 * kw, ky, kw, kh);
            addCtrl(ParamID::envRelease(1), "TVA REL",  St::KnobKorgPointed, d50Cyan, 0.168f + 9 * kw, ky, kw, kh);

            // Bottom Iconic D-50 Patch Bank / Performance Switch Rail (I-11..I-15 + CHASE / CHORUS / REVERB!)
            const float by = 0.865f, bh = 0.095f;
            addSwitch("I-11 FANTASIA", Sw::ChicletRoland, d50Dark, d50Cyan, 0.020f, by, 0.122f, bh,
                [this]() { return static_cast<int>(std::round(getParamRaw(ParamID::oscAWt))) == 2 && static_cast<int>(std::round(getParamRaw(ParamID::oscBWt))) == 0; },
                [this]() {
                    setParamRaw(ParamID::oscAWt, 2.0f); setParamRaw(ParamID::oscBWt, 0.0f);
                    setParamRaw(ParamID::oscABlend, 0.48f); setParamRaw(ParamID::oscAWtPos, 0.62f);
                    setParamRaw(ParamID::oscBSemi, 0.0f); setParamRaw(ParamID::fltCutoff, 2650.0f); setParamRaw(ParamID::fltRes, 0.22f);
                    setParamRaw(ParamID::envAttack(1), 0.008f); setParamRaw(ParamID::envRelease(1), 1.45f);
                    setParamRaw(ParamID::fxChorusOn, 1.0f); setParamRaw(ParamID::fxReverbOn, 1.0f); setParamRaw(ParamID::fxDelayOn, 0.0f);
                    repaint();
                });
            addSwitch("I-12 SOUNDTRK", Sw::ChicletRoland, d50Dark, d50Cyan, 0.146f, by, 0.122f, bh,
                [this]() { return static_cast<int>(std::round(getParamRaw(ParamID::oscAWt))) == 2 && static_cast<int>(std::round(getParamRaw(ParamID::oscBWt))) == 1; },
                [this]() {
                    setParamRaw(ParamID::oscAWt, 2.0f); setParamRaw(ParamID::oscBWt, 1.0f);
                    setParamRaw(ParamID::oscABlend, 0.56f); setParamRaw(ParamID::oscAWtPos, 0.72f);
                    setParamRaw(ParamID::oscBSemi, 7.0f); setParamRaw(ParamID::fltCutoff, 1850.0f); setParamRaw(ParamID::fltRes, 0.26f);
                    setParamRaw(ParamID::envAttack(1), 0.35f); setParamRaw(ParamID::envRelease(1), 2.10f);
                    setParamRaw(ParamID::fxChorusOn, 1.0f); setParamRaw(ParamID::fxReverbOn, 1.0f);
                    repaint();
                });
            addSwitch("I-13 STACCATO", Sw::ChicletRoland, d50Dark, d50Cyan, 0.272f, by, 0.122f, bh,
                [this]() { return static_cast<int>(std::round(getParamRaw(ParamID::oscAWt))) == 3 && static_cast<int>(std::round(getParamRaw(ParamID::oscBWt))) == 3; },
                [this]() {
                    setParamRaw(ParamID::oscAWt, 3.0f); setParamRaw(ParamID::oscBWt, 3.0f);
                    setParamRaw(ParamID::oscABlend, 0.42f); setParamRaw(ParamID::oscAWtPos, 0.52f);
                    setParamRaw(ParamID::oscAWarpAmt, 0.44f); setParamRaw(ParamID::oscBSemi, 12.0f);
                    setParamRaw(ParamID::fltCutoff, 4200.0f); setParamRaw(ParamID::fltRes, 0.18f);
                    setParamRaw(ParamID::envAttack(1), 0.004f); setParamRaw(ParamID::envRelease(1), 1.60f);
                    setParamRaw(ParamID::fxChorusOn, 1.0f); setParamRaw(ParamID::fxReverbOn, 1.0f);
                    repaint();
                });
            addSwitch("I-14 PIZZAGOGO", Sw::ChicletRoland, d50Dark, d50Cyan, 0.398f, by, 0.122f, bh,
                [this]() { return static_cast<int>(std::round(getParamRaw(ParamID::oscAWt))) == 5 && static_cast<int>(std::round(getParamRaw(ParamID::oscBWt))) == 2; },
                [this]() {
                    setParamRaw(ParamID::oscAWt, 5.0f); setParamRaw(ParamID::oscBWt, 2.0f);
                    setParamRaw(ParamID::oscABlend, 0.36f); setParamRaw(ParamID::oscAWtPos, 0.45f);
                    setParamRaw(ParamID::oscBSemi, 0.0f); setParamRaw(ParamID::fltCutoff, 5200.0f);
                    setParamRaw(ParamID::envAttack(1), 0.002f); setParamRaw(ParamID::envDecay(1), 0.52f); setParamRaw(ParamID::envRelease(1), 0.48f);
                    setParamRaw(ParamID::fxChorusOn, 1.0f); setParamRaw(ParamID::fxReverbOn, 1.0f);
                    repaint();
                });
            addSwitch("I-15 DIG NATV", Sw::ChicletRoland, d50Dark, d50Red, 0.524f, by, 0.122f, bh,
                [this]() { return static_cast<int>(std::round(getParamRaw(ParamID::oscAWt))) == 3 && static_cast<int>(std::round(getParamRaw(ParamID::oscBWt))) == 1; },
                [this]() {
                    setParamRaw(ParamID::oscAWt, 3.0f); setParamRaw(ParamID::oscBWt, 1.0f);
                    setParamRaw(ParamID::oscABlend, 0.46f); setParamRaw(ParamID::oscAWtPos, 0.68f);
                    setParamRaw(ParamID::oscAWarpAmt, 0.38f); setParamRaw(ParamID::oscBSemi, 0.0f);
                    setParamRaw(ParamID::fltCutoff, 3100.0f); setParamRaw(ParamID::fltRes, 0.32f);
                    setParamRaw(ParamID::envAttack(1), 0.012f); setParamRaw(ParamID::envRelease(1), 1.25f);
                    setParamRaw(ParamID::fxChorusOn, 1.0f); setParamRaw(ParamID::fxReverbOn, 1.0f); setParamRaw(ParamID::fxDelayOn, 1.0f);
                    repaint();
                });
            addSwitch("CHASE", Sw::ChicletRoland, d50Btn, d50Red, 0.660f, by, 0.100f, bh,
                [this]() { return getParamRaw(ParamID::fxDelayOn) >= 0.5f; },
                [this]() { setParamRaw(ParamID::fxDelayOn, getParamRaw(ParamID::fxDelayOn) < 0.5f ? 1.0f : 0.0f); repaint(); });
            addSwitch("CHORUS", Sw::ChicletRoland, d50Btn, d50Cyan, 0.766f, by, 0.102f, bh,
                [this]() { return getParamRaw(ParamID::fxChorusOn) >= 0.5f; },
                [this]() { setParamRaw(ParamID::fxChorusOn, getParamRaw(ParamID::fxChorusOn) < 0.5f ? 1.0f : 0.0f); repaint(); });
            addSwitch("HALL REV", Sw::ChicletRoland, d50Btn, d50Cyan, 0.874f, by, 0.106f, bh,
                [this]() { return getParamRaw(ParamID::fxReverbOn) >= 0.5f; },
                [this]() { setParamRaw(ParamID::fxReverbOn, getParamRaw(ParamID::fxReverbOn) < 0.5f ? 1.0f : 0.0f); repaint(); });
            break;
        }

        case Model_MeridianM1: // 1988 Korg M1 Music Workstation — Photo-Faithful Satin Matte-Black Chassis, Oval 4-Way Joystick, Yellow-Green 40x2 LCD & Sky-Blue M1 Badge!
        {
            meridianM1Joy = std::make_unique<MeridianM1Joystick>(engine, apvts);
            addAndMakeVisible(*meridianM1Joy);

            const juce::Colour m1Btn  (0xFF23262C);
            const juce::Colour m1Dark (0xFF1A1D22);
            const juce::Colour m1Red  (0xFFFF3632);
            const juce::Colour m1Blue (0xFF6BA8E5);
            const juce::Colour m1Lime (0xFFC8EC52);
            const juce::Colour m1Ink  (0xFFE6ECF4);

            // 1. Left MASTER VOLUME Vertical Slider (just right of recessed oval Korg 4-way Joystick!)
            addCtrl(ParamID::masterGain, "MASTER VOL", St::VerticalFader, m1Ink, 0.118f, 0.145f, 0.056f, 0.355f);

            // 2. Iconic 2x4 Round Red-LED Mode Matrix (INT/CARD, COMBI/EDIT, PROG/EDIT, SEQ/GLOBAL)
            const float mx0 = 0.184f, mx1 = 0.236f, mw = 0.048f, mh = 0.078f;
            addSwitch("INT/DBL", Sw::ButtonRoundLed, m1Btn, m1Red, mx0, 0.150f, mw, mh,
                [this]() { return getParamRaw(ParamID::oscBOn) >= 0.5f && getParamRaw(ParamID::oscABlend) > 0.02f; },
                [this]() {
                    bool dbl = getParamRaw(ParamID::oscBOn) >= 0.5f && getParamRaw(ParamID::oscABlend) > 0.02f;
                    setParamRaw(ParamID::oscBOn, dbl ? 0.0f : 1.0f);
                    setParamRaw(ParamID::oscABlend, dbl ? 0.0f : 0.48f);
                    repaint();
                });
            addSwitch("CARD", Sw::ButtonRoundLed, m1Btn, m1Blue, mx1, 0.150f, mw, mh,
                [this]() { return getParamRaw(ParamID::fltDrive) >= 0.40f; },
                [this]() { setParamRaw(ParamID::fltDrive, getParamRaw(ParamID::fltDrive) >= 0.40f ? 0.20f : 0.55f); repaint(); });
            addSwitch("CHORUS", Sw::ButtonRoundLed, m1Btn, m1Red, mx0, 0.238f, mw, mh,
                [this]() { return getParamRaw(ParamID::fxChorusOn) >= 0.5f; },
                [this]() { setParamRaw(ParamID::fxChorusOn, getParamRaw(ParamID::fxChorusOn) < 0.5f ? 1.0f : 0.0f); repaint(); });
            addSwitch("DELAY", Sw::ButtonRoundLed, m1Btn, m1Red, mx1, 0.238f, mw, mh,
                [this]() { return getParamRaw(ParamID::fxDelayOn) >= 0.5f; },
                [this]() { setParamRaw(ParamID::fxDelayOn, getParamRaw(ParamID::fxDelayOn) < 0.5f ? 1.0f : 0.0f); repaint(); });
            addSwitch("HALL", Sw::ButtonRoundLed, m1Btn, m1Red, mx0, 0.326f, mw, mh,
                [this]() { return getParamRaw(ParamID::fxReverbOn) >= 0.5f; },
                [this]() { setParamRaw(ParamID::fxReverbOn, getParamRaw(ParamID::fxReverbOn) < 0.5f ? 1.0f : 0.0f); repaint(); });
            addSwitch("AIR", Sw::ButtonRoundLed, m1Btn, m1Blue, mx1, 0.326f, mw, mh,
                [this]() { return getParamRaw(ParamID::fxShimmerOn) >= 0.5f; },
                [this]() { setParamRaw(ParamID::fxShimmerOn, getParamRaw(ParamID::fxShimmerOn) < 0.5f ? 1.0f : 0.0f); repaint(); });
            addSwitch("SEQ", Sw::ButtonRoundLed, m1Btn, m1Red, mx0, 0.414f, mw, mh,
                [this]() { return getParamRaw(ParamID::arpOn) >= 0.5f; },
                [this]() { setParamRaw(ParamID::arpOn, getParamRaw(ParamID::arpOn) < 0.5f ? 1.0f : 0.0f); repaint(); });
            addSwitch("MONO", Sw::ButtonRoundLed, m1Btn, m1Red, mx1, 0.414f, mw, mh,
                [this]() { return static_cast<int>(std::round(getParamRaw(ParamID::polyMode))) != 0; },
                [this]() { setParamRaw(ParamID::polyMode, static_cast<int>(std::round(getParamRaw(ParamID::polyMode))) == 0 ? 1.0f : 0.0f); repaint(); });

            // 3. Center Gloss-Black LCD Console: VALUE Slider + UP/DOWN + A..H Multisound Cursor Bar + PAGE+/PAGE-!
            addCtrl(ParamID::fltCutoff, "VALUE", St::VerticalFader, m1Lime, 0.302f, 0.155f, 0.044f, 0.340f);
            addSwitch("UP", Sw::ChicletRoland, m1Dark, m1Lime, 0.350f, 0.165f, 0.036f, 0.105f,
                []() { return false; },
                [this]() {
                    int next = (static_cast<int>(std::round(getParamRaw(ParamID::oscAWt))) + 1) & 7;
                    setParamRaw(ParamID::oscAWt, static_cast<float>(next));
                    repaint();
                });
            addSwitch("DN", Sw::ChicletRoland, m1Dark, m1Lime, 0.350f, 0.280f, 0.036f, 0.105f,
                []() { return false; },
                [this]() {
                    int prev = (static_cast<int>(std::round(getParamRaw(ParamID::oscAWt))) + 7) & 7;
                    setParamRaw(ParamID::oscAWt, static_cast<float>(prev));
                    repaint();
                });

            // 8 Authentic M1 Cursor Position Buttons (A..H) directly below the 40x2 LCD -> 1-click Multisound selector!
            static const char* kCurLbls[8] = { "A", "B", "C", "D", "E", "F", "G", "H" };
            for (int i = 0; i < 8; ++i)
            {
                const float cw = 0.208f / 8.0f;
                addSwitch(kCurLbls[i], Sw::ButtonCursorM1, m1Dark, m1Lime,
                    0.392f + static_cast<float>(i) * cw, 0.402f, cw - 0.002f, 0.076f,
                    [this, i]() { return static_cast<int>(std::round(getParamRaw(ParamID::oscAWt))) == i; },
                    [this, i]() { setParamRaw(ParamID::oscAWt, static_cast<float>(i)); repaint(); });
            }

            // PAGE+ / PAGE- (Steps OSC 2 Multisound 0..7 in Double Mode!)
            addSwitch("PG+", Sw::ChicletRoland, m1Dark, m1Blue, 0.606f, 0.165f, 0.038f, 0.105f,
                []() { return false; },
                [this]() {
                    int next = (static_cast<int>(std::round(getParamRaw(ParamID::oscBWt))) + 1) & 7;
                    setParamRaw(ParamID::oscBOn, 1.0f);
                    if (getParamRaw(ParamID::oscABlend) < 0.05f) setParamRaw(ParamID::oscABlend, 0.45f);
                    setParamRaw(ParamID::oscBWt, static_cast<float>(next));
                    repaint();
                });
            addSwitch("PG-", Sw::ChicletRoland, m1Dark, m1Blue, 0.606f, 0.280f, 0.038f, 0.105f,
                []() { return false; },
                [this]() {
                    int prev = (static_cast<int>(std::round(getParamRaw(ParamID::oscBWt))) + 7) & 7;
                    setParamRaw(ParamID::oscBOn, 1.0f);
                    if (getParamRaw(ParamID::oscABlend) < 0.05f) setParamRaw(ParamID::oscABlend, 0.45f);
                    setParamRaw(ParamID::oscBWt, static_cast<float>(prev));
                    repaint();
                });

            // 4. Right-Center Iconic 3x4 Tactile Round Numeric Program Keypad (Instant 1988 Korg M1 Program Recall!)
            auto loadM1Program = [this](int progSlot)
            {
                meridianM1ProgNum = progSlot;
                if (progSlot == 0) // 1: I00 Universe (Double Choir + Lore Shimmer!)
                {
                    setParamRaw(ParamID::oscAWt, 2.0f); setParamRaw(ParamID::oscBWt, 3.0f); setParamRaw(ParamID::oscBOn, 1.0f);
                    setParamRaw(ParamID::oscABlend, 0.46f); setParamRaw(ParamID::oscBSemi, 12.0f); setParamRaw(ParamID::oscBWarpAmt, 0.28f);
                    setParamRaw(ParamID::oscAWtPos, 0.64f); setParamRaw(ParamID::oscAWarpAmt, 0.14f); setParamRaw(ParamID::oscADetune, 0.32f);
                    setParamRaw(ParamID::fltCutoff, 3800.0f); setParamRaw(ParamID::fltRes, 0.06f); setParamRaw(ParamID::fltDrive, 0.24f);
                    setParamRaw(ParamID::envAttack(1), 0.16f); setParamRaw(ParamID::envDecay(1), 1.90f); setParamRaw(ParamID::envSustain(1), 0.84f); setParamRaw(ParamID::envRelease(1), 1.65f);
                    setParamRaw(ParamID::fxChorusOn, 1.0f); setParamRaw(ParamID::fxReverbOn, 1.0f); setParamRaw(ParamID::fxDelayOn, 0.0f);
                }
                else if (progSlot == 1) // 2: I01 Piano 16' (Iconic 90s House Piano!)
                {
                    setParamRaw(ParamID::oscAWt, 0.0f); setParamRaw(ParamID::oscBWt, 0.0f); setParamRaw(ParamID::oscBOn, 1.0f);
                    setParamRaw(ParamID::oscABlend, 0.26f); setParamRaw(ParamID::oscBSemi, 0.0f); setParamRaw(ParamID::oscBWarpAmt, 0.0f);
                    setParamRaw(ParamID::oscAWtPos, 0.86f); setParamRaw(ParamID::oscAWarpAmt, 0.34f); setParamRaw(ParamID::oscADetune, 0.16f);
                    setParamRaw(ParamID::fltCutoff, 9400.0f); setParamRaw(ParamID::fltRes, 0.10f); setParamRaw(ParamID::fltDrive, 0.42f);
                    setParamRaw(ParamID::envAttack(1), 0.002f); setParamRaw(ParamID::envDecay(1), 1.35f); setParamRaw(ParamID::envSustain(1), 0.18f); setParamRaw(ParamID::envRelease(1), 0.42f);
                    setParamRaw(ParamID::fxChorusOn, 1.0f); setParamRaw(ParamID::fxReverbOn, 1.0f); setParamRaw(ParamID::fxDelayOn, 0.0f);
                }
                else if (progSlot == 2) // 3: I17 Organ 2 (Legendary Robin S House Organ!)
                {
                    setParamRaw(ParamID::oscAWt, 1.0f); setParamRaw(ParamID::oscBWt, 1.0f); setParamRaw(ParamID::oscBOn, 0.0f);
                    setParamRaw(ParamID::oscABlend, 0.0f); setParamRaw(ParamID::oscBSemi, 0.0f); setParamRaw(ParamID::oscBWarpAmt, 0.0f);
                    setParamRaw(ParamID::oscAWtPos, 0.92f); setParamRaw(ParamID::oscAWarpAmt, 0.42f); setParamRaw(ParamID::oscADetune, 0.14f);
                    setParamRaw(ParamID::fltCutoff, 7600.0f); setParamRaw(ParamID::fltRes, 0.14f); setParamRaw(ParamID::fltDrive, 0.48f);
                    setParamRaw(ParamID::envAttack(1), 0.002f); setParamRaw(ParamID::envDecay(1), 0.38f); setParamRaw(ParamID::envSustain(1), 0.34f); setParamRaw(ParamID::envRelease(1), 0.16f);
                    setParamRaw(ParamID::fxChorusOn, 1.0f); setParamRaw(ParamID::fxReverbOn, 1.0f); setParamRaw(ParamID::fxDelayOn, 0.0f);
                }
                else if (progSlot == 3) // 4: I08 Lore (Cinematic Bamboo Bell + Pan Flute!)
                {
                    setParamRaw(ParamID::oscAWt, 3.0f); setParamRaw(ParamID::oscBWt, 5.0f); setParamRaw(ParamID::oscBOn, 1.0f);
                    setParamRaw(ParamID::oscABlend, 0.48f); setParamRaw(ParamID::oscBSemi, 0.0f); setParamRaw(ParamID::oscBWarpAmt, 0.22f);
                    setParamRaw(ParamID::oscAWtPos, 0.78f); setParamRaw(ParamID::oscAWarpAmt, 0.12f); setParamRaw(ParamID::oscADetune, 0.28f);
                    setParamRaw(ParamID::fltCutoff, 5200.0f); setParamRaw(ParamID::fltRes, 0.08f); setParamRaw(ParamID::fltDrive, 0.26f);
                    setParamRaw(ParamID::envAttack(1), 0.015f); setParamRaw(ParamID::envDecay(1), 1.65f); setParamRaw(ParamID::envSustain(1), 0.66f); setParamRaw(ParamID::envRelease(1), 1.55f);
                    setParamRaw(ParamID::fxChorusOn, 1.0f); setParamRaw(ParamID::fxReverbOn, 1.0f); setParamRaw(ParamID::fxDelayOn, 1.0f);
                }
                else if (progSlot == 4) // 5: I31 Slap Bass
                {
                    setParamRaw(ParamID::oscAWt, 4.0f); setParamRaw(ParamID::oscBOn, 0.0f); setParamRaw(ParamID::oscABlend, 0.0f);
                    setParamRaw(ParamID::oscAWtPos, 0.88f); setParamRaw(ParamID::oscAWarpAmt, 0.46f); setParamRaw(ParamID::oscADetune, 0.08f);
                    setParamRaw(ParamID::fltCutoff, 5600.0f); setParamRaw(ParamID::fltRes, 0.16f); setParamRaw(ParamID::fltDrive, 0.44f);
                    setParamRaw(ParamID::envAttack(1), 0.002f); setParamRaw(ParamID::envDecay(1), 0.42f); setParamRaw(ParamID::envSustain(1), 0.28f); setParamRaw(ParamID::envRelease(1), 0.14f);
                    setParamRaw(ParamID::fxChorusOn, 0.0f); setParamRaw(ParamID::fxReverbOn, 0.0f); setParamRaw(ParamID::fxDelayOn, 0.0f);
                }
                else if (progSlot == 5) // 6: I44 Pan Flute
                {
                    setParamRaw(ParamID::oscAWt, 5.0f); setParamRaw(ParamID::oscBWt, 2.0f); setParamRaw(ParamID::oscBOn, 1.0f);
                    setParamRaw(ParamID::oscABlend, 0.24f); setParamRaw(ParamID::oscBSemi, 0.0f); setParamRaw(ParamID::oscBWarpAmt, 0.18f);
                    setParamRaw(ParamID::oscAWtPos, 0.82f); setParamRaw(ParamID::oscAWarpAmt, 0.10f); setParamRaw(ParamID::oscADetune, 0.22f);
                    setParamRaw(ParamID::fltCutoff, 4400.0f); setParamRaw(ParamID::fltRes, 0.04f); setParamRaw(ParamID::fltDrive, 0.18f);
                    setParamRaw(ParamID::envAttack(1), 0.045f); setParamRaw(ParamID::envDecay(1), 1.10f); setParamRaw(ParamID::envSustain(1), 0.82f); setParamRaw(ParamID::envRelease(1), 0.65f);
                    setParamRaw(ParamID::fxChorusOn, 1.0f); setParamRaw(ParamID::fxReverbOn, 1.0f); setParamRaw(ParamID::fxDelayOn, 1.0f);
                }
                else if (progSlot == 6) // 7: I04 M1 Strings
                {
                    setParamRaw(ParamID::oscAWt, 6.0f); setParamRaw(ParamID::oscBWt, 6.0f); setParamRaw(ParamID::oscBOn, 1.0f);
                    setParamRaw(ParamID::oscABlend, 0.48f); setParamRaw(ParamID::oscBSemi, 12.0f); setParamRaw(ParamID::oscBWarpAmt, 0.12f);
                    setParamRaw(ParamID::oscAWtPos, 0.52f); setParamRaw(ParamID::oscAWarpAmt, 0.04f); setParamRaw(ParamID::oscADetune, 0.40f);
                    setParamRaw(ParamID::fltCutoff, 4200.0f); setParamRaw(ParamID::fltRes, 0.05f); setParamRaw(ParamID::fltDrive, 0.22f);
                    setParamRaw(ParamID::envAttack(1), 0.24f); setParamRaw(ParamID::envDecay(1), 1.40f); setParamRaw(ParamID::envSustain(1), 0.88f); setParamRaw(ParamID::envRelease(1), 1.20f);
                    setParamRaw(ParamID::fxChorusOn, 1.0f); setParamRaw(ParamID::fxReverbOn, 1.0f); setParamRaw(ParamID::fxDelayOn, 0.0f);
                }
                else // 8: I22 M1 Brass
                {
                    setParamRaw(ParamID::oscAWt, 7.0f); setParamRaw(ParamID::oscBWt, 7.0f); setParamRaw(ParamID::oscBOn, 1.0f);
                    setParamRaw(ParamID::oscABlend, 0.44f); setParamRaw(ParamID::oscBSemi, 0.0f); setParamRaw(ParamID::oscBWarpAmt, 0.0f);
                    setParamRaw(ParamID::oscAWtPos, 0.70f); setParamRaw(ParamID::oscAWarpAmt, 0.22f); setParamRaw(ParamID::oscADetune, 0.30f);
                    setParamRaw(ParamID::fltCutoff, 3600.0f); setParamRaw(ParamID::fltRes, 0.12f); setParamRaw(ParamID::fltDrive, 0.36f);
                    setParamRaw(ParamID::envAttack(1), 0.028f); setParamRaw(ParamID::envDecay(1), 0.85f); setParamRaw(ParamID::envSustain(1), 0.78f); setParamRaw(ParamID::envRelease(1), 0.42f);
                    setParamRaw(ParamID::fxChorusOn, 1.0f); setParamRaw(ParamID::fxReverbOn, 1.0f); setParamRaw(ParamID::fxDelayOn, 0.0f);
                }
                repaint();
            };

            // Keypad layout matching Korg M1 photo: Row1=[7 8 9], Row2=[4 5 6], Row3=[1 2 3], Row4=[BANK 0 CMP] + [START]
            // Sync active program LED dynamically from live APVTS osca_wt so presets & AI patches ALWAYS stay in sync!
            auto liveM1ProgSlot = [this]() -> int
            {
                static constexpr int kMsToProg[8] = { 1, 2, 0, 3, 4, 5, 6, 7 };
                const int ms1 = juce::jlimit(0, 7, static_cast<int>(std::round(getParamRaw(ParamID::oscAWt))));
                return kMsToProg[ms1];
            };
            const float kx0 = 0.662f, kdx = 0.038f, kdy = 0.088f, kwK = 0.035f, khK = 0.078f;
            addSwitch("7 STR", Sw::ButtonRoundLed, m1Btn, m1Blue, kx0 + 0 * kdx, 0.155f, kwK, khK,
                [liveM1ProgSlot]() { return liveM1ProgSlot() == 6; }, [loadM1Program]() { loadM1Program(6); });
            addSwitch("8 BRS", Sw::ButtonRoundLed, m1Btn, m1Blue, kx0 + 1 * kdx, 0.155f, kwK, khK,
                [liveM1ProgSlot]() { return liveM1ProgSlot() == 7; }, [loadM1Program]() { loadM1Program(7); });
            addSwitch("9 DBL", Sw::ButtonRoundLed, m1Btn, m1Red,  kx0 + 2 * kdx, 0.155f, kwK, khK,
                [this]() { return getParamRaw(ParamID::oscBOn) >= 0.5f && getParamRaw(ParamID::oscABlend) > 0.02f; },
                [this]() {
                    bool dbl = getParamRaw(ParamID::oscBOn) >= 0.5f && getParamRaw(ParamID::oscABlend) > 0.02f;
                    setParamRaw(ParamID::oscBOn, dbl ? 0.0f : 1.0f);
                    setParamRaw(ParamID::oscABlend, dbl ? 0.0f : 0.48f);
                    repaint();
                });

            addSwitch("4 LOR", Sw::ButtonRoundLed, m1Btn, m1Blue, kx0 + 0 * kdx, 0.155f + kdy, kwK, khK,
                [liveM1ProgSlot]() { return liveM1ProgSlot() == 3; }, [loadM1Program]() { loadM1Program(3); });
            addSwitch("5 SLP", Sw::ButtonRoundLed, m1Btn, m1Blue, kx0 + 1 * kdx, 0.155f + kdy, kwK, khK,
                [liveM1ProgSlot]() { return liveM1ProgSlot() == 4; }, [loadM1Program]() { loadM1Program(4); });
            addSwitch("6 FLT", Sw::ButtonRoundLed, m1Btn, m1Blue, kx0 + 2 * kdx, 0.155f + kdy, kwK, khK,
                [liveM1ProgSlot]() { return liveM1ProgSlot() == 5; }, [loadM1Program]() { loadM1Program(5); });

            addSwitch("1 UNI", Sw::ButtonRoundLed, m1Btn, m1Lime, kx0 + 0 * kdx, 0.155f + 2 * kdy, kwK, khK,
                [liveM1ProgSlot]() { return liveM1ProgSlot() == 0; }, [loadM1Program]() { loadM1Program(0); });
            addSwitch("2 PNO", Sw::ButtonRoundLed, m1Btn, m1Lime, kx0 + 1 * kdx, 0.155f + 2 * kdy, kwK, khK,
                [liveM1ProgSlot]() { return liveM1ProgSlot() == 1; }, [loadM1Program]() { loadM1Program(1); });
            addSwitch("3 ORG", Sw::ButtonRoundLed, m1Btn, m1Lime, kx0 + 2 * kdx, 0.155f + 2 * kdy, kwK, khK,
                [liveM1ProgSlot]() { return liveM1ProgSlot() == 2; }, [loadM1Program]() { loadM1Program(2); });

            addSwitch("BANK", Sw::ButtonRoundLed, m1Btn, m1Red,  kx0 + 0 * kdx, 0.155f + 3 * kdy, kwK, khK,
                [this]() { return getParamRaw(ParamID::fxReverbOn) >= 0.5f; },
                [this]() { setParamRaw(ParamID::fxReverbOn, getParamRaw(ParamID::fxReverbOn) < 0.5f ? 1.0f : 0.0f); repaint(); });
            addSwitch("0 CHR", Sw::ButtonRoundLed, m1Btn, m1Blue, kx0 + 1 * kdx, 0.155f + 3 * kdy, kwK, khK,
                [this]() { return getParamRaw(ParamID::fxChorusOn) >= 0.5f; },
                [this]() { setParamRaw(ParamID::fxChorusOn, getParamRaw(ParamID::fxChorusOn) < 0.5f ? 1.0f : 0.0f); repaint(); });
            addSwitch("CMP", Sw::ButtonRoundLed, m1Btn, m1Blue,  kx0 + 2 * kdx, 0.155f + 3 * kdy, kwK, khK,
                [this]() { return getParamRaw(ParamID::fxDelayOn) >= 0.5f; },
                [this]() { setParamRaw(ParamID::fxDelayOn, getParamRaw(ParamID::fxDelayOn) < 0.5f ? 1.0f : 0.0f); repaint(); });
            addSwitch("START", Sw::ButtonRoundLed, m1Btn, m1Red, kx0 + 3 * kdx + 0.004f, 0.155f + 3 * kdy, kwK + 0.004f, khK,
                [this]() { return getParamRaw(ParamID::arpOn) >= 0.5f; },
                [this]() { setParamRaw(ParamID::arpOn, getParamRaw(ParamID::arpOn) < 0.5f ? 1.0f : 0.0f); repaint(); });

            // 5. Lower Recessed Satin-Black AI Synthesis Precision Edit Strip (12 tactile M1 parameters!)
            const float kwM = 0.0795f, khM = 0.270f, kyM = 0.595f;
            addCtrl(ParamID::oscABlend,     "OSC MIX",  St::KnobKorgPointed, m1Blue, 0.022f + 0  * kwM, kyM, kwM, khM);
            addCtrl(ParamID::oscBSemi,      "O2 SEMI",  St::KnobKorgPointed, m1Blue, 0.022f + 1  * kwM, kyM, kwM, khM);
            addCtrl(ParamID::oscBWarpAmt,   "O2 DELAY", St::KnobKorgPointed, m1Blue, 0.022f + 2  * kwM, kyM, kwM, khM);
            addCtrl(ParamID::oscADetune,    "DETUNE",   St::KnobKorgPointed, m1Ink,  0.022f + 3  * kwM, kyM, kwM, khM);
            addCtrl(ParamID::oscAWtPos,     "PCM ATK",  St::KnobKorgPointed, m1Lime, 0.022f + 4  * kwM, kyM, kwM, khM);
            addCtrl(ParamID::oscAWarpAmt,   "P.SNAP",   St::KnobKorgPointed, m1Lime, 0.022f + 5  * kwM, kyM, kwM, khM);
            addCtrl(ParamID::fltCutoff,     "VDF CUT",  St::KnobKorgPointed, m1Blue, 0.022f + 6  * kwM, kyM, kwM, khM);
            addCtrl(ParamID::modAmt(1),     "VDF EG",   St::KnobKorgPointed, m1Blue, 0.022f + 7  * kwM, kyM, kwM, khM);
            addCtrl(ParamID::fltRes,        "VDF COL",  St::KnobKorgPointed, m1Ink,  0.022f + 8  * kwM, kyM, kwM, khM);
            addCtrl(ParamID::fltDrive,      "DAC P54",  St::KnobKorgPointed, m1Red,  0.022f + 9  * kwM, kyM, kwM, khM);
            addCtrl(ParamID::envAttack(1),  "VDA ATK",  St::KnobKorgPointed, m1Ink,  0.022f + 10 * kwM, kyM, kwM, khM);
            addCtrl(ParamID::envRelease(1), "VDA REL",  St::KnobKorgPointed, m1Blue, 0.022f + 11 * kwM, kyM, kwM, khM);
            break;
        }

        case Model_VirtuosoVL1: // 1994 Yamaha VL1 Virtual Acoustic — Champagne Titanium Shell, Gloss Burl-Walnut Console, Triple Wheels & Graphic LCD!
        {
            virtuosoVL1Wheels = std::make_unique<VirtuosoVL1Wheels>(engine, apvts);
            addAndMakeVisible(*virtuosoVL1Wheels);

            const juce::Colour vlDark  (0xFF1F1E1E);
            const juce::Colour vlAmber (0xFFF4B844);
            const juce::Colour vlPurp  (0xFFB57CF0);
            const juce::Colour vlRed   (0xFFFF463A);
            const juce::Colour vlCream (0xFFF0E6D8);

            // 1. Left Champagne Wing OCTAVE DOWN / UP buttons right above Triple-Wheel bay!
            addSwitch("", Sw::ButtonPillVL1, vlDark, vlAmber, 0.026f, 0.415f, 0.056f, 0.066f,
                [this]() { return static_cast<int>(std::round(getParamRaw(ParamID::oscAOct))) < 0; },
                [this]() {
                    int oct = juce::jlimit(-2, 2, static_cast<int>(std::round(getParamRaw(ParamID::oscAOct))) - 1);
                    setParamRaw(ParamID::oscAOct, static_cast<float>(oct));
                    repaint();
                });
            addSwitch("", Sw::ButtonPillVL1, vlDark, vlAmber, 0.090f, 0.415f, 0.056f, 0.066f,
                [this]() { return static_cast<int>(std::round(getParamRaw(ParamID::oscAOct))) > 0; },
                [this]() {
                    int oct = juce::jlimit(-2, 2, static_cast<int>(std::round(getParamRaw(ParamID::oscAOct))) + 1);
                    setParamRaw(ParamID::oscAOct, static_cast<float>(oct));
                    repaint();
                });

            // 2. Left Burl-Walnut Panel: 5 Top Mode Keys (PLAY/EDIT/UTIL/COPY/STORE style) + 3 Iconic Sliders (VOLUME, CS1 Breath, CS2 Embouchure)!
            const float mbY = 0.195f, mbW = 0.029f, mbH = 0.070f;
            addSwitch("PLAY", Sw::ButtonPillVL1, vlDark, vlAmber, 0.188f + 0 * 0.030f, mbY, mbW, mbH,
                [this]() { return static_cast<int>(std::round(getParamRaw(ParamID::polyMode))) == 2; },
                [this]() { setParamRaw(ParamID::polyMode, static_cast<int>(std::round(getParamRaw(ParamID::polyMode))) == 2 ? 0.0f : 2.0f); repaint(); });
            addSwitch("GRWL", Sw::ButtonPillVL1, vlDark, vlPurp,  0.188f + 1 * 0.030f, mbY, mbW, mbH,
                [this]() { return getParamRaw(ParamID::oscBWtPos) > 0.25f; },
                [this]() { setParamRaw(ParamID::oscBWtPos, getParamRaw(ParamID::oscBWtPos) > 0.25f ? 0.08f : 0.55f); repaint(); });
            addSwitch("SCRM", Sw::ButtonPillVL1, vlDark, vlRed,   0.188f + 2 * 0.030f, mbY, mbW, mbH,
                [this]() { return getParamRaw(ParamID::fltDrive) > 0.45f; },
                [this]() { setParamRaw(ParamID::fltDrive, getParamRaw(ParamID::fltDrive) > 0.45f ? 0.18f : 0.72f); repaint(); });
            addSwitch("CHOR", Sw::ButtonPillVL1, vlDark, vlPurp,  0.188f + 3 * 0.030f, mbY, mbW, mbH,
                [this]() { return getParamRaw(ParamID::fxChorusOn) >= 0.5f; },
                [this]() { setParamRaw(ParamID::fxChorusOn, getParamRaw(ParamID::fxChorusOn) < 0.5f ? 1.0f : 0.0f); repaint(); });
            addSwitch("HALL", Sw::ButtonPillVL1, vlDark, vlAmber, 0.188f + 4 * 0.030f, mbY, mbW, mbH,
                [this]() { return getParamRaw(ParamID::fxReverbOn) >= 0.5f; },
                [this]() { setParamRaw(ParamID::fxReverbOn, getParamRaw(ParamID::fxReverbOn) < 0.5f ? 1.0f : 0.0f); repaint(); });

            addCtrl(ParamID::masterGain,   "VOLUME", St::VerticalFader, vlCream, 0.192f, 0.278f, 0.044f, 0.280f);
            addCtrl(ParamID::oscAWtPos,    "CS1 BR", St::VerticalFader, vlAmber, 0.246f, 0.278f, 0.044f, 0.280f);
            addCtrl(ParamID::oscAWarpAmt,  "CS2 EM", St::VerticalFader, vlPurp,  0.294f, 0.278f, 0.044f, 0.280f);

            // 3. Center 8 Matte-Black Soft-Function Keys (F1..F8) directly beneath the wide VL1 Graphic LCD -> Instant Physical Model Select!
            auto loadVL1Voice = [this](int modelId)
            {
                setParamRaw(ParamID::oscAWt, static_cast<float>(modelId));
                if (modelId == 0) // F1: Breathy Tenor Sax
                {
                    setParamRaw(ParamID::polyMode, 2.0f); setParamRaw(ParamID::oscAWtPos, 0.68f); setParamRaw(ParamID::oscAWarpAmt, 0.52f);
                    setParamRaw(ParamID::oscBWtPos, 0.16f); setParamRaw(ParamID::oscBWarpAmt, 0.28f); setParamRaw(ParamID::oscABlend, 0.46f);
                    setParamRaw(ParamID::oscADetune, 0.50f); setParamRaw(ParamID::fltCutoff, 2600.0f); setParamRaw(ParamID::fltRes, 0.32f);
                    setParamRaw(ParamID::fltDrive, 0.22f); setParamRaw(ParamID::envAttack(1), 0.042f); setParamRaw(ParamID::envRelease(1), 0.26f);
                }
                else if (modelId == 1) // F2: Concert Clarinet
                {
                    setParamRaw(ParamID::polyMode, 2.0f); setParamRaw(ParamID::oscAWtPos, 0.62f); setParamRaw(ParamID::oscAWarpAmt, 0.44f);
                    setParamRaw(ParamID::oscBWtPos, 0.02f); setParamRaw(ParamID::oscBWarpAmt, 0.16f); setParamRaw(ParamID::oscABlend, 0.40f);
                    setParamRaw(ParamID::oscADetune, 0.52f); setParamRaw(ParamID::fltCutoff, 2200.0f); setParamRaw(ParamID::fltRes, 0.26f);
                    setParamRaw(ParamID::fltDrive, 0.12f); setParamRaw(ParamID::envAttack(1), 0.036f); setParamRaw(ParamID::envRelease(1), 0.22f);
                }
                else if (modelId == 2) // F3: Solo Jazz Trumpet
                {
                    setParamRaw(ParamID::polyMode, 2.0f); setParamRaw(ParamID::oscAWtPos, 0.78f); setParamRaw(ParamID::oscAWarpAmt, 0.66f);
                    setParamRaw(ParamID::oscBWtPos, 0.08f); setParamRaw(ParamID::oscBWarpAmt, 0.14f); setParamRaw(ParamID::oscABlend, 0.72f);
                    setParamRaw(ParamID::oscADetune, 0.44f); setParamRaw(ParamID::fltCutoff, 3600.0f); setParamRaw(ParamID::fltRes, 0.36f);
                    setParamRaw(ParamID::fltDrive, 0.34f); setParamRaw(ParamID::envAttack(1), 0.024f); setParamRaw(ParamID::envRelease(1), 0.20f);
                }
                else if (modelId == 3) // F4: Concert Flute
                {
                    setParamRaw(ParamID::polyMode, 2.0f); setParamRaw(ParamID::oscAWtPos, 0.64f); setParamRaw(ParamID::oscAWarpAmt, 0.48f);
                    setParamRaw(ParamID::oscBWtPos, 0.04f); setParamRaw(ParamID::oscBWarpAmt, 0.46f); setParamRaw(ParamID::oscABlend, 0.58f);
                    setParamRaw(ParamID::oscADetune, 0.46f); setParamRaw(ParamID::fltCutoff, 3100.0f); setParamRaw(ParamID::fltRes, 0.22f);
                    setParamRaw(ParamID::fltDrive, 0.10f); setParamRaw(ParamID::envAttack(1), 0.055f); setParamRaw(ParamID::envRelease(1), 0.32f);
                }
                else if (modelId == 4) // F5: Shakuhachi
                {
                    setParamRaw(ParamID::polyMode, 2.0f); setParamRaw(ParamID::oscAWtPos, 0.72f); setParamRaw(ParamID::oscAWarpAmt, 0.58f);
                    setParamRaw(ParamID::oscBWtPos, 0.18f); setParamRaw(ParamID::oscBWarpAmt, 0.68f); setParamRaw(ParamID::oscABlend, 0.52f);
                    setParamRaw(ParamID::oscADetune, 0.56f); setParamRaw(ParamID::fltCutoff, 2400.0f); setParamRaw(ParamID::fltRes, 0.38f);
                    setParamRaw(ParamID::fltDrive, 0.20f); setParamRaw(ParamID::envAttack(1), 0.048f); setParamRaw(ParamID::envRelease(1), 0.45f);
                }
                else if (modelId == 5) // F6: Solo Violin (Stick-Slip Bow!)
                {
                    setParamRaw(ParamID::polyMode, 0.0f); setParamRaw(ParamID::oscAWtPos, 0.70f); setParamRaw(ParamID::oscAWarpAmt, 0.56f);
                    setParamRaw(ParamID::oscBWtPos, 0.0f);  setParamRaw(ParamID::oscBWarpAmt, 0.24f); setParamRaw(ParamID::oscABlend, 0.64f);
                    setParamRaw(ParamID::oscADetune, 0.48f); setParamRaw(ParamID::fltCutoff, 2900.0f); setParamRaw(ParamID::fltRes, 0.44f);
                    setParamRaw(ParamID::fltDrive, 0.16f); setParamRaw(ParamID::envAttack(1), 0.120f); setParamRaw(ParamID::envRelease(1), 0.48f);
                }
                else if (modelId == 6) // F7: French Horn
                {
                    setParamRaw(ParamID::polyMode, 0.0f); setParamRaw(ParamID::oscAWtPos, 0.66f); setParamRaw(ParamID::oscAWarpAmt, 0.42f);
                    setParamRaw(ParamID::oscBWtPos, 0.0f);  setParamRaw(ParamID::oscBWarpAmt, 0.10f); setParamRaw(ParamID::oscABlend, 0.34f);
                    setParamRaw(ParamID::oscADetune, 0.64f); setParamRaw(ParamID::fltCutoff, 1650.0f); setParamRaw(ParamID::fltRes, 0.30f);
                    setParamRaw(ParamID::fltDrive, 0.18f); setParamRaw(ParamID::envAttack(1), 0.095f); setParamRaw(ParamID::envRelease(1), 0.42f);
                }
                else // F8: Nylon Acoustic Guitar / Harp
                {
                    setParamRaw(ParamID::polyMode, 0.0f); setParamRaw(ParamID::oscAWtPos, 0.78f); setParamRaw(ParamID::oscAWarpAmt, 0.38f);
                    setParamRaw(ParamID::oscBWtPos, 0.0f);  setParamRaw(ParamID::oscBWarpAmt, 0.04f); setParamRaw(ParamID::oscABlend, 0.62f);
                    setParamRaw(ParamID::oscADetune, 0.54f); setParamRaw(ParamID::fltCutoff, 2500.0f); setParamRaw(ParamID::fltRes, 0.24f);
                    setParamRaw(ParamID::fltDrive, 0.08f); setParamRaw(ParamID::envAttack(1), 0.002f); setParamRaw(ParamID::envRelease(1), 0.65f);
                }
                repaint();
            };

            static const char* kFKeys[8] = { "F1", "F2", "F3", "F4", "F5", "F6", "F7", "F8" };
            for (int i = 0; i < 8; ++i)
            {
                const float fwK = 0.228f / 8.0f;
                addSwitch(kFKeys[i], Sw::ButtonPillVL1, vlDark, vlAmber,
                    0.354f + static_cast<float>(i) * fwK, 0.478f, fwK - 0.002f, 0.072f,
                    [this, i]() { return static_cast<int>(std::round(getParamRaw(ParamID::oscAWt))) == i; },
                    [loadVL1Voice, i]() { loadVL1Voice(i); });
            }

            // 4. Center-Right Oversized Circular VL1 Data Jog Wheel (Throat Formant) + DEC/INC Arrow Keys!
            addCtrl(ParamID::fltCutoff, "DATA / THROAT", St::KnobProphetBlack, vlAmber, 0.594f, 0.195f, 0.084f, 0.215f);
            addSwitch("DEC", Sw::ButtonPillVL1, vlDark, vlAmber, 0.596f, 0.435f, 0.038f, 0.085f,
                []() { return false; },
                [this, loadVL1Voice]() {
                    int prev = (static_cast<int>(std::round(getParamRaw(ParamID::oscAWt))) + 7) & 7;
                    loadVL1Voice(prev);
                });
            addSwitch("INC", Sw::ButtonPillVL1, vlDark, vlAmber, 0.638f, 0.435f, 0.038f, 0.085f,
                []() { return false; },
                [this, loadVL1Voice]() {
                    int next = (static_cast<int>(std::round(getParamRaw(ParamID::oscAWt))) + 1) & 7;
                    loadVL1Voice(next);
                });

            // 5. Right Iconic 3x8 Matrix of Matte-Black VL1 Pill Buttons with Purple Silkscreen Brackets!
            const float rx0 = 0.688f, rdx = 0.0255f, rwB = 0.024f, rhB = 0.072f;
            static const char* kRow1[8] = { "SAX", "CLR", "TRP", "FLT", "SHK", "VLN", "HRN", "GTR" };
            for (int c = 0; c < 8; ++c)
            {
                addSwitch(kRow1[c], Sw::ButtonPillVL1, vlDark, vlAmber, rx0 + static_cast<float>(c) * rdx, 0.205f, rwB, rhB,
                    [this, c]() { return static_cast<int>(std::round(getParamRaw(ParamID::oscAWt))) == c; },
                    [loadVL1Voice, c]() { loadVL1Voice(c); });
            }

            // Row 2: ELEMENT / EFFECT ON-OFF (purple bracket underneath!)
            const float ry2 = 0.318f;
            addSwitch("BR+", Sw::ButtonPillVL1, vlDark, vlAmber, rx0 + 0 * rdx, ry2, rwB, rhB,
                [this]() { return getParamRaw(ParamID::oscAWtPos) > 0.78f; },
                [this]() { setParamRaw(ParamID::oscAWtPos, getParamRaw(ParamID::oscAWtPos) > 0.78f ? 0.64f : 0.88f); repaint(); });
            addSwitch("EMB", Sw::ButtonPillVL1, vlDark, vlAmber, rx0 + 1 * rdx, ry2, rwB, rhB,
                [this]() { return getParamRaw(ParamID::oscAWarpAmt) > 0.62f; },
                [this]() { setParamRaw(ParamID::oscAWarpAmt, getParamRaw(ParamID::oscAWarpAmt) > 0.62f ? 0.45f : 0.74f); repaint(); });
            addSwitch("GRW", Sw::ButtonPillVL1, vlDark, vlPurp,  rx0 + 2 * rdx, ry2, rwB, rhB,
                [this]() { return getParamRaw(ParamID::oscBWtPos) > 0.25f; },
                [this]() { setParamRaw(ParamID::oscBWtPos, getParamRaw(ParamID::oscBWtPos) > 0.25f ? 0.05f : 0.55f); repaint(); });
            addSwitch("SCR", Sw::ButtonPillVL1, vlDark, vlRed,   rx0 + 3 * rdx, ry2, rwB, rhB,
                [this]() { return getParamRaw(ParamID::fltDrive) > 0.45f; },
                [this]() { setParamRaw(ParamID::fltDrive, getParamRaw(ParamID::fltDrive) > 0.45f ? 0.18f : 0.72f); repaint(); });
            addSwitch("CHR", Sw::ButtonPillVL1, vlDark, vlPurp,  rx0 + 4 * rdx, ry2, rwB, rhB,
                [this]() { return getParamRaw(ParamID::fxChorusOn) >= 0.5f; },
                [this]() { setParamRaw(ParamID::fxChorusOn, getParamRaw(ParamID::fxChorusOn) < 0.5f ? 1.0f : 0.0f); repaint(); });
            addSwitch("DLY", Sw::ButtonPillVL1, vlDark, vlPurp,  rx0 + 5 * rdx, ry2, rwB, rhB,
                [this]() { return getParamRaw(ParamID::fxDelayOn) >= 0.5f; },
                [this]() { setParamRaw(ParamID::fxDelayOn, getParamRaw(ParamID::fxDelayOn) < 0.5f ? 1.0f : 0.0f); repaint(); });
            addSwitch("REV", Sw::ButtonPillVL1, vlDark, vlPurp,  rx0 + 6 * rdx, ry2, rwB, rhB,
                [this]() { return getParamRaw(ParamID::fxReverbOn) >= 0.5f; },
                [this]() { setParamRaw(ParamID::fxReverbOn, getParamRaw(ParamID::fxReverbOn) < 0.5f ? 1.0f : 0.0f); repaint(); });
            addSwitch("AIR", Sw::ButtonPillVL1, vlDark, vlAmber, rx0 + 7 * rdx, ry2, rwB, rhB,
                [this]() { return getParamRaw(ParamID::oscBWarpAmt) > 0.40f; },
                [this]() { setParamRaw(ParamID::oscBWarpAmt, getParamRaw(ParamID::oscBWarpAmt) > 0.40f ? 0.16f : 0.60f); repaint(); });

            // Row 3: MODIFIER ON-OFF (purple bracket underneath!)
            const float ry3 = 0.440f;
            addSwitch("LEG", Sw::ButtonPillVL1, vlDark, vlAmber, rx0 + 0 * rdx, ry3, rwB, rhB,
                [this]() { return static_cast<int>(std::round(getParamRaw(ParamID::polyMode))) == 2; },
                [this]() { setParamRaw(ParamID::polyMode, static_cast<int>(std::round(getParamRaw(ParamID::polyMode))) == 2 ? 0.0f : 2.0f); repaint(); });
            addSwitch("GLD", Sw::ButtonPillVL1, vlDark, vlAmber, rx0 + 1 * rdx, ry3, rwB, rhB,
                [this]() { return getParamRaw(ParamID::glideTime) > 0.08f; },
                [this]() { setParamRaw(ParamID::glideTime, getParamRaw(ParamID::glideTime) > 0.08f ? 0.02f : 0.16f); repaint(); });
            addSwitch("THR", Sw::ButtonPillVL1, vlDark, vlPurp,  rx0 + 2 * rdx, ry3, rwB, rhB,
                [this]() { return getParamRaw(ParamID::fltRes) > 0.42f; },
                [this]() { setParamRaw(ParamID::fltRes, getParamRaw(ParamID::fltRes) > 0.42f ? 0.25f : 0.62f); repaint(); });
            addSwitch("DMP", Sw::ButtonPillVL1, vlDark, vlPurp,  rx0 + 3 * rdx, ry3, rwB, rhB,
                [this]() { return getParamRaw(ParamID::oscABlend) > 0.62f; },
                [this]() { setParamRaw(ParamID::oscABlend, getParamRaw(ParamID::oscABlend) > 0.62f ? 0.38f : 0.78f); repaint(); });
            addSwitch("BDY", Sw::ButtonPillVL1, vlDark, vlPurp,  rx0 + 4 * rdx, ry3, rwB, rhB,
                [this]() { return getParamRaw(ParamID::oscADetune) > 0.58f; },
                [this]() { setParamRaw(ParamID::oscADetune, getParamRaw(ParamID::oscADetune) > 0.58f ? 0.42f : 0.70f); repaint(); });
            addSwitch("MPE", Sw::ButtonPillVL1, vlDark, vlAmber, rx0 + 5 * rdx, ry3, rwB, rhB,
                [this]() { return getParamRaw(ParamID::mpeEnabled) >= 0.5f; },
                [this]() { setParamRaw(ParamID::mpeEnabled, getParamRaw(ParamID::mpeEnabled) < 0.5f ? 1.0f : 0.0f); repaint(); });
            addSwitch("ARP", Sw::ButtonPillVL1, vlDark, vlRed,   rx0 + 6 * rdx, ry3, rwB, rhB,
                [this]() { return getParamRaw(ParamID::arpOn) >= 0.5f; },
                [this]() { setParamRaw(ParamID::arpOn, getParamRaw(ParamID::arpOn) < 0.5f ? 1.0f : 0.0f); repaint(); });
            addSwitch("MON", Sw::ButtonPillVL1, vlDark, vlRed,   rx0 + 7 * rdx, ry3, rwB, rhB,
                [this]() { return static_cast<int>(std::round(getParamRaw(ParamID::polyMode))) == 1; },
                [this]() { setParamRaw(ParamID::polyMode, static_cast<int>(std::round(getParamRaw(ParamID::polyMode))) == 1 ? 0.0f : 1.0f); repaint(); });

            // 6. Clean Recessed Lower Burl-Walnut Physical-Modifier Strip (8 tactile acoustic controls!)
            const float kwV = 0.0875f, khV = 0.285f, kyV = 0.620f;
            addCtrl(ParamID::oscBWtPos,     "GROWL",     St::KnobKorgPointed, vlPurp,  0.192f + 0 * kwV, kyV, kwV, khV);
            addCtrl(ParamID::oscBWarpAmt,   "AIR/ROSIN", St::KnobKorgPointed, vlCream, 0.192f + 1 * kwV, kyV, kwV, khV);
            addCtrl(ParamID::oscABlend,     "DAMPING",   St::KnobKorgPointed, vlAmber, 0.192f + 2 * kwV, kyV, kwV, khV);
            addCtrl(ParamID::oscADetune,    "BODY SIZE", St::KnobKorgPointed, vlAmber, 0.192f + 3 * kwV, kyV, kwV, khV);
            addCtrl(ParamID::fltRes,        "FORMANT Q", St::KnobKorgPointed, vlPurp,  0.192f + 4 * kwV, kyV, kwV, khV);
            addCtrl(ParamID::fltDrive,      "SCREAM",    St::KnobKorgPointed, vlRed,   0.192f + 5 * kwV, kyV, kwV, khV);
            addCtrl(ParamID::envAttack(1),  "ATTACK",    St::KnobKorgPointed, vlCream, 0.192f + 6 * kwV, kyV, kwV, khV);
            addCtrl(ParamID::envRelease(1), "RELEASE",   St::KnobKorgPointed, vlAmber, 0.192f + 7 * kwV, kyV, kwV, khV);
            break;
        }

        case Model_Colossus55: // 1973 Moog System 55 — Two-Tier American Walnut Modular Cabinet (914 FFB, 904A/B/C, 902, 911, 921A/B, CP3A & 960 Seq!)
        {
            const juce::Colour moogCream (0xFFF2ECE0);
            const juce::Colour moogRed   (0xFFE83A2E);
            const juce::Colour moogBlue  (0xFF4298E8);
            const juce::Colour moogGold  (0xFFE6B655);
            const juce::Colour moogDark  (0xFF1A1B1E);

            // =========================================================================
            // TOP TIER (y = 0.036 .. 0.474): 914 FFB | 904A LP | 904C/904B HP | 902 | 911 EG1 | 911 EG2
            // =========================================================================

            // 1. 914 FIXED FILTER BANK (x = 0.022 .. 0.252) — Top half shows live 12-band mini-dials; bottom half has MIX/TILT + 8 FFB voicings!
            addCtrl(ParamID::oscABlend, "914 MIX",  St::KnobMoogSkirt, moogGold,  0.024f, 0.258f, 0.056f, 0.178f);
            addCtrl(ParamID::oscBWtPos, "914 TILT", St::KnobMoogSkirt, moogCream, 0.080f, 0.258f, 0.056f, 0.178f);

            static const char* kFfbLbls[8] = { "OFF", "CEL", "BRL", "VOX", "BRS", "HLW", "CSM", "SUB" };
            for (int i = 0; i < 8; ++i)
            {
                const int row = i / 4;
                const int col = i % 4;
                const float bx = 0.138f + static_cast<float>(col) * 0.0282f;
                const float by = 0.274f + static_cast<float>(row) * 0.080f;
                addSwitch(kFfbLbls[i], Sw::ButtonCursorM1, moogDark, i == 0 ? moogCream : moogRed,
                    bx, by, 0.0265f, 0.070f,
                    [this, i]() { return static_cast<int>(std::round(getParamRaw(ParamID::oscBWt))) == i; },
                    [this, i]() {
                        setParamRaw(ParamID::oscBWt, static_cast<float>(i));
                        if (i > 0 && getParamRaw(ParamID::oscABlend) < 0.08f)
                            setParamRaw(ParamID::oscABlend, 0.45f);
                        repaint();
                    });
            }

            // 2. 904A VOLTAGE CONTROLLED LOW PASS FILTER (x = 0.258 .. 0.398)
            addCtrl(ParamID::fltCutoff, "904A CUT", St::KnobMoogSkirt, moogCream, 0.262f, 0.074f, 0.068f, 0.176f);
            addCtrl(ParamID::fltRes,    "REGEN",    St::KnobMoogSkirt, moogRed,   0.330f, 0.074f, 0.064f, 0.176f);
            addCtrl(ParamID::modAmt(1), "EG2 AMT",  St::KnobMoogSkirt, moogGold,  0.262f, 0.254f, 0.068f, 0.174f);
            addCtrl(ParamID::fltFat,    "BASS FAT", St::KnobMoogSkirt, moogCream, 0.330f, 0.254f, 0.064f, 0.174f);

            // 3. 904C FILTER COUPLER + 904B 24dB HIGH PASS FILTER (x = 0.402 .. 0.562)
            static const char* kCplLbls[4] = { "904A LP", "SER BP", "NOTCH", "904B HP" };
            for (int m = 0; m < 4; ++m)
            {
                const int row = m / 2;
                const int col = m % 2;
                addSwitch(kCplLbls[m], Sw::ChicletRoland, moogDark, m == 0 ? moogBlue : moogRed,
                    0.408f + static_cast<float>(col) * 0.074f, 0.082f + static_cast<float>(row) * 0.078f, 0.070f, 0.070f,
                    [this, m]() { return (static_cast<int>(std::round(getParamRaw(ParamID::fltMode))) & 3) == m; },
                    [this, m]() { setParamRaw(ParamID::fltMode, static_cast<float>(m)); repaint(); });
            }
            addCtrl(ParamID::flt2Cutoff,  "904B HPF", St::KnobMoogSkirt, moogCream, 0.408f, 0.254f, 0.074f, 0.174f);
            addCtrl(ParamID::fltKeytrack, "KEYTRK",   St::KnobMoogSkirt, moogBlue,  0.484f, 0.254f, 0.074f, 0.174f);

            // 4. 902 VCA (x = 0.566 .. 0.652)
            addCtrl(ParamID::masterGain,   "902 GAIN", St::KnobMoogSkirt, moogCream, 0.574f, 0.074f, 0.070f, 0.176f);
            addCtrl(ParamID::vintageDrift, "DRIFT",    St::KnobMoogSkirt, moogGold,  0.574f, 0.254f, 0.070f, 0.174f);

            // 5. 911 ENVELOPE GENERATOR 1 (VCA, x = 0.656 .. 0.816)
            addCtrl(ParamID::envAttack(1),  "T1 ATK", St::KnobMoogSkirt, moogCream, 0.660f, 0.074f, 0.074f, 0.176f);
            addCtrl(ParamID::envDecay(1),   "T2 DEC", St::KnobMoogSkirt, moogCream, 0.736f, 0.074f, 0.074f, 0.176f);
            addCtrl(ParamID::envSustain(1), "ESUS",   St::KnobMoogSkirt, moogGold,  0.660f, 0.254f, 0.074f, 0.174f);
            addCtrl(ParamID::envRelease(1), "T3 REL", St::KnobMoogSkirt, moogCream, 0.736f, 0.254f, 0.074f, 0.174f);

            // 6. 911 ENVELOPE GENERATOR 2 (VCF, x = 0.820 .. 0.978)
            addCtrl(ParamID::envAttack(2),  "T1 ATK", St::KnobMoogSkirt, moogCream, 0.824f, 0.074f, 0.074f, 0.176f);
            addCtrl(ParamID::envDecay(2),   "T2 DEC", St::KnobMoogSkirt, moogCream, 0.900f, 0.074f, 0.074f, 0.176f);
            addCtrl(ParamID::envSustain(2), "ESUS",   St::KnobMoogSkirt, moogGold,  0.824f, 0.254f, 0.074f, 0.174f);
            addCtrl(ParamID::envRelease(2), "T3 REL", St::KnobMoogSkirt, moogCream, 0.900f, 0.254f, 0.074f, 0.174f);

            // =========================================================================
            // BOTTOM TIER (y = 0.522 .. 0.954): 921A/B VCO BANK | CP3A MIXER | 960 SEQUENTIAL CONTROLLER
            // =========================================================================

            // 7. 921A OSCILLATOR DRIVER + 3x 921B OSCILLATORS (x = 0.022 .. 0.398)
            addCtrl(ParamID::oscAOct,     "921A RNG", St::KnobMoogSkirt, moogCream, 0.026f, 0.562f, 0.062f, 0.176f);
            addCtrl(ParamID::oscAWarpAmt, "CLAMP",    St::KnobMoogSkirt, moogRed,   0.026f, 0.742f, 0.062f, 0.168f);

            static const char* kWfLbls[4] = { "3x SAW", "SAW+SQ", "PLS+TR", "HOLLOW" };
            for (int w = 0; w < 4; ++w)
            {
                addSwitch(kWfLbls[w], Sw::ChicletRoland, moogDark, moogBlue,
                    0.096f + static_cast<float>(w) * 0.074f, 0.556f, 0.070f, 0.062f,
                    [this, w]() { return (static_cast<int>(std::round(getParamRaw(ParamID::oscAWt))) & 3) == w; },
                    [this, w]() { setParamRaw(ParamID::oscAWt, static_cast<float>(w)); repaint(); });
            }

            addCtrl(ParamID::oscADetune,  "DETUNE",   St::KnobMoogSkirt, moogCream, 0.096f, 0.622f, 0.072f, 0.146f);
            addCtrl(ParamID::oscAWtPos,   "PW / SYM", St::KnobMoogSkirt, moogCream, 0.170f, 0.622f, 0.072f, 0.146f);
            addCtrl(ParamID::oscBSemi,    "VCO2 INT", St::KnobMoogSkirt, moogGold,  0.244f, 0.622f, 0.072f, 0.146f);
            addCtrl(ParamID::oscBLevel,   "VCO2 LVL", St::KnobMoogSkirt, moogCream, 0.318f, 0.622f, 0.072f, 0.146f);

            addCtrl(ParamID::subLevel,    "VCO3 SUB", St::KnobMoogSkirt, moogCream, 0.096f, 0.770f, 0.072f, 0.144f);
            addCtrl(ParamID::oscBWarpAmt, "VCO3 FM",  St::KnobMoogSkirt, moogRed,   0.170f, 0.770f, 0.072f, 0.144f);
            addCtrl(ParamID::glideTime,   "GLIDE",    St::KnobMoogSkirt, moogBlue,  0.244f, 0.770f, 0.072f, 0.144f);
            addCtrl(ParamID::oscALevel,   "VCO1 LVL", St::KnobMoogSkirt, moogCream, 0.318f, 0.770f, 0.072f, 0.144f);

            // 8. CP3A DISCRETE TRANSISTOR MIXER (x = 0.402 .. 0.578)
            addSwitch("POLY", Sw::RockerMoog, moogBlue, moogBlue, 0.408f, 0.556f, 0.040f, 0.062f,
                [this]() { return static_cast<int>(std::round(getParamRaw(ParamID::polyMode))) == 0; },
                [this]() { setParamRaw(ParamID::polyMode, static_cast<int>(std::round(getParamRaw(ParamID::polyMode))) == 0 ? 1.0f : 0.0f); repaint(); });
            addSwitch("NOIS", Sw::RockerMoog, moogRed, moogRed, 0.451f, 0.556f, 0.040f, 0.062f,
                [this]() { return getParamRaw(ParamID::noiseOn) >= 0.5f; },
                [this]() { setParamRaw(ParamID::noiseOn, getParamRaw(ParamID::noiseOn) < 0.5f ? 1.0f : 0.0f); repaint(); });
            addSwitch("REV", Sw::RockerMoog, moogBlue, moogBlue, 0.494f, 0.556f, 0.040f, 0.062f,
                [this]() { return getParamRaw(ParamID::fxReverbOn) >= 0.5f; },
                [this]() { setParamRaw(ParamID::fxReverbOn, getParamRaw(ParamID::fxReverbOn) < 0.5f ? 1.0f : 0.0f); repaint(); });
            addSwitch("DLY", Sw::RockerMoog, moogRed, moogRed, 0.537f, 0.556f, 0.038f, 0.062f,
                [this]() { return getParamRaw(ParamID::fxDelayOn) >= 0.5f; },
                [this]() { setParamRaw(ParamID::fxDelayOn, getParamRaw(ParamID::fxDelayOn) < 0.5f ? 1.0f : 0.0f); repaint(); });

            addCtrl(ParamID::fltDrive,    "CP3A DRV", St::KnobMoogSkirt, moogRed,   0.410f, 0.624f, 0.080f, 0.146f);
            addCtrl(ParamID::noiseLevel,  "NOISE",    St::KnobMoogSkirt, moogCream, 0.492f, 0.624f, 0.080f, 0.146f);
            addCtrl(ParamID::fxReverbMix, "HALL MIX", St::KnobMoogSkirt, moogBlue,  0.410f, 0.772f, 0.080f, 0.142f);
            addCtrl(ParamID::fxDelayMix,  "TAPE DLY", St::KnobMoogSkirt, moogGold,  0.492f, 0.772f, 0.080f, 0.142f);

            // 9. 960 SEQUENTIAL CONTROLLER (x = 0.582 .. 0.978) — Live 3x8 matrix + glowing red lamps on top; interactive RUN/PATTERNS/CLOCK below!
            auto load960ModularPatch = [this](int slot)
            {
                colossus960PatternIdx = slot;
                if (slot == 0) // 1 BERLIN: Tangerine Dream / Klaus Schulze 16th pulsing modular sequence!
                {
                    setParamRaw(ParamID::polyMode, 1.0f); setParamRaw(ParamID::oscAWt, 0.0f); setParamRaw(ParamID::oscBWt, 2.0f);
                    setParamRaw(ParamID::oscABlend, 0.44f); setParamRaw(ParamID::oscAWarpAmt, 0.24f); setParamRaw(ParamID::fltDrive, 0.48f);
                    setParamRaw(ParamID::fltMode, 0.0f); setParamRaw(ParamID::fltCutoff, 920.0f); setParamRaw(ParamID::fltRes, 0.44f);
                    setParamRaw(ParamID::envAttack(1), 0.002f); setParamRaw(ParamID::envDecay(1), 0.24f); setParamRaw(ParamID::envSustain(1), 0.18f); setParamRaw(ParamID::envRelease(1), 0.18f);
                    setParamRaw(ParamID::arpOn, 1.0f); setParamRaw(ParamID::arpMode, 5.0f); setParamRaw(ParamID::arpRate, 2.0f);
                    setParamRaw(ParamID::fxDelayOn, 1.0f); setParamRaw(ParamID::fxReverbOn, 1.0f);
                    engine.getArpEngine().loadPresetOutrun();
                }
                else if (slot == 1) // 2 CARLOS: Wendy Carlos Switched-On Bach 914 Cello / Baroque Strings!
                {
                    setParamRaw(ParamID::polyMode, 0.0f); setParamRaw(ParamID::oscAWt, 2.0f); setParamRaw(ParamID::oscBWt, 1.0f);
                    setParamRaw(ParamID::oscABlend, 0.62f); setParamRaw(ParamID::oscAWarpAmt, 0.10f); setParamRaw(ParamID::fltDrive, 0.34f);
                    setParamRaw(ParamID::fltMode, 0.0f); setParamRaw(ParamID::fltCutoff, 1850.0f); setParamRaw(ParamID::fltRes, 0.18f);
                    setParamRaw(ParamID::envAttack(1), 0.048f); setParamRaw(ParamID::envDecay(1), 0.90f); setParamRaw(ParamID::envSustain(1), 0.84f); setParamRaw(ParamID::envRelease(1), 0.42f);
                    setParamRaw(ParamID::arpOn, 0.0f); setParamRaw(ParamID::fxDelayOn, 0.0f); setParamRaw(ParamID::fxReverbOn, 1.0f);
                }
                else if (slot == 2) // 3 EMERSON: Keith Emerson Monumental CP3A + 904A Modular Lead Brass!
                {
                    setParamRaw(ParamID::polyMode, 1.0f); setParamRaw(ParamID::oscAWt, 1.0f); setParamRaw(ParamID::oscBWt, 4.0f);
                    setParamRaw(ParamID::oscABlend, 0.36f); setParamRaw(ParamID::oscAWarpAmt, 0.42f); setParamRaw(ParamID::fltDrive, 0.68f);
                    setParamRaw(ParamID::fltMode, 0.0f); setParamRaw(ParamID::fltCutoff, 1650.0f); setParamRaw(ParamID::fltRes, 0.36f);
                    setParamRaw(ParamID::oscBSemi, 7.0f); setParamRaw(ParamID::glideTime, 0.065f);
                    setParamRaw(ParamID::envAttack(1), 0.005f); setParamRaw(ParamID::envDecay(1), 0.65f); setParamRaw(ParamID::envSustain(1), 0.88f); setParamRaw(ParamID::envRelease(1), 0.36f);
                    setParamRaw(ParamID::arpOn, 0.0f); setParamRaw(ParamID::fxDelayOn, 1.0f); setParamRaw(ParamID::fxReverbOn, 1.0f);
                }
                else // 4 COSMIC: 904C Series Bandpass + 914 Cosmic Shimmer + 960 Dream Sequence!
                {
                    setParamRaw(ParamID::polyMode, 0.0f); setParamRaw(ParamID::oscAWt, 0.0f); setParamRaw(ParamID::oscBWt, 6.0f);
                    setParamRaw(ParamID::oscABlend, 0.58f); setParamRaw(ParamID::oscAWarpAmt, 0.16f); setParamRaw(ParamID::fltDrive, 0.32f);
                    setParamRaw(ParamID::fltMode, 1.0f); setParamRaw(ParamID::fltCutoff, 2600.0f); setParamRaw(ParamID::flt2Cutoff, 160.0f); setParamRaw(ParamID::fltRes, 0.48f);
                    setParamRaw(ParamID::envAttack(1), 0.020f); setParamRaw(ParamID::envDecay(1), 0.85f); setParamRaw(ParamID::envSustain(1), 0.72f); setParamRaw(ParamID::envRelease(1), 0.95f);
                    setParamRaw(ParamID::arpOn, 1.0f); setParamRaw(ParamID::arpMode, 5.0f); setParamRaw(ParamID::arpRate, 1.0f);
                    setParamRaw(ParamID::fxDelayOn, 1.0f); setParamRaw(ParamID::fxReverbOn, 1.0f);
                    engine.getArpEngine().loadPresetDreamArp();
                }
                repaint();
            };

            addSwitch("960 RUN", Sw::ButtonRoundLed, moogDark, moogRed, 0.590f, 0.836f, 0.056f, 0.098f,
                [this]() { return getParamRaw(ParamID::arpOn) >= 0.5f; },
                [this]() {
                    bool on = getParamRaw(ParamID::arpOn) >= 0.5f;
                    setParamRaw(ParamID::arpOn, on ? 0.0f : 1.0f);
                    if (!on) setParamRaw(ParamID::arpMode, 5.0f);
                    repaint();
                });

            static const char* k960Pats[4] = { "1 BRLN", "2 CRLS", "3 EMRN", "4 CSM" };
            for (int p = 0; p < 4; ++p)
            {
                addSwitch(k960Pats[p], Sw::ChicletRoland, moogDark, moogRed,
                    0.652f + static_cast<float>(p) * 0.050f, 0.844f, 0.047f, 0.084f,
                    [this, p]() { return colossus960PatternIdx == p; },
                    [load960ModularPatch, p]() { load960ModularPatch(p); });
            }

            addCtrl(ParamID::arpRate, "960 CLK",  St::KnobMoogSkirt, moogRed,   0.856f, 0.810f, 0.058f, 0.135f);
            addCtrl(ParamID::arpGate, "960 GATE", St::KnobMoogSkirt, moogCream, 0.916f, 0.810f, 0.058f, 0.135f);
            break;
        }

        case Model_Cobalt22: // 1982 PPG Wave 2.2 — Electric German Cobalt-Blue Angled Control Panel, Backlit LCD & Glossy White Keypad!
        {
            const juce::Colour ppgInk   (0xFFF6FAFF);
            const juce::Colour ppgCyan  (0xFF68D0FF);
            const juce::Colour ppgAmber (0xFFFFC852);
            const juce::Colour ppgWhite (0xFFEEECE4);

            // =========================================================================
            // LEFT ZONE: MULTIPLE FUNCTION ANALOG CONTROL PANEL (x = 0.024 .. 0.526)
            // 3 clean rows x 7 authentic matte-black fluted PPG knobs with crisp white stripes!
            // =========================================================================
            const float kw = 0.071f, kh = 0.238f;
            const float xA = 0.026f;

            // Row 1 (y = 0.170): OSCILLATORS / WAVETABLES (WT POS, WAVES ENV, 8-BIT GRIT, DETUNE, OSC B INT, OSC B LVL, SUB LVL)
            addCtrl(ParamID::oscAWtPos,   "WT POS",    St::KnobKorgPointed, ppgCyan,  xA + 0 * kw, 0.170f, kw, kh);
            addCtrl(ParamID::oscAWarpAmt, "WAVES ENV", St::KnobKorgPointed, ppgCyan,  xA + 1 * kw, 0.170f, kw, kh);
            addCtrl(ParamID::oscBWarpAmt, "8-BIT",     St::KnobKorgPointed, ppgAmber, xA + 2 * kw, 0.170f, kw, kh);
            addCtrl(ParamID::oscADetune,  "DETUNE",    St::KnobKorgPointed, ppgInk,   xA + 3 * kw, 0.170f, kw, kh);
            addCtrl(ParamID::oscBSemi,    "OSC B INT", St::KnobKorgPointed, ppgCyan,  xA + 4 * kw, 0.170f, kw, kh);
            addCtrl(ParamID::oscBLevel,   "OSC B LVL", St::KnobKorgPointed, ppgInk,   xA + 5 * kw, 0.170f, kw, kh);
            addCtrl(ParamID::subLevel,    "SUB LVL",   St::KnobKorgPointed, ppgInk,   xA + 6 * kw, 0.170f, kw, kh);

            // Row 2 (y = 0.422): ANALOG SSM2044 FILTER & MODIFIERS (VCF CUT, EMPHASIS, VCF ENV, KEYF KF, SSM DRV, LFO RATE, LFO->WT)
            addCtrl(ParamID::fltCutoff,   "VCF CUT",   St::KnobKorgPointed, ppgCyan,  xA + 0 * kw, 0.422f, kw, kh);
            addCtrl(ParamID::fltRes,      "EMPHASIS",  St::KnobKorgPointed, ppgAmber, xA + 1 * kw, 0.422f, kw, kh);
            addCtrl(ParamID::modAmt(1),   "VCF ENV",   St::KnobKorgPointed, ppgCyan,  xA + 2 * kw, 0.422f, kw, kh);
            addCtrl(ParamID::fltKeytrack, "KEYF KF",   St::KnobKorgPointed, ppgInk,   xA + 3 * kw, 0.422f, kw, kh);
            addCtrl(ParamID::fltDrive,    "SSM DRV",   St::KnobKorgPointed, ppgAmber, xA + 4 * kw, 0.422f, kw, kh);
            addCtrl(ParamID::lfoRate(1),  "LFO RATE",  St::KnobKorgPointed, ppgInk,   xA + 5 * kw, 0.422f, kw, kh);
            addCtrl(ParamID::oscABlend,   "LFO->WT",   St::KnobKorgPointed, ppgCyan,  xA + 6 * kw, 0.422f, kw, kh);

            // Row 3 (y = 0.680): ENVELOPES & MASTER (VCF ATK, VCF DEC, VCA ATK, VCA DEC, VCA SUS, VCA REL, VOLUME)
            addCtrl(ParamID::envAttack(2),  "VCF ATK", St::KnobKorgPointed, ppgInk,   xA + 0 * kw, 0.680f, kw, kh);
            addCtrl(ParamID::envDecay(2),   "VCF DEC", St::KnobKorgPointed, ppgInk,   xA + 1 * kw, 0.680f, kw, kh);
            addCtrl(ParamID::envAttack(1),  "VCA ATK", St::KnobKorgPointed, ppgInk,   xA + 2 * kw, 0.680f, kw, kh);
            addCtrl(ParamID::envDecay(1),   "VCA DEC", St::KnobKorgPointed, ppgInk,   xA + 3 * kw, 0.680f, kw, kh);
            addCtrl(ParamID::envSustain(1), "VCA SUS", St::KnobKorgPointed, ppgCyan,  xA + 4 * kw, 0.680f, kw, kh);
            addCtrl(ParamID::envRelease(1), "VCA REL", St::KnobKorgPointed, ppgInk,   xA + 5 * kw, 0.680f, kw, kh);
            addCtrl(ParamID::masterGain,    "VOLUME",  St::KnobKorgPointed, ppgAmber, xA + 6 * kw, 0.680f, kw, kh);

            // =========================================================================
            // RIGHT ZONE: ICONIC GLOSSY WHITE PPG NUMERIC KEYPAD (3x4) + DISPLAY-SELECT (2x5)!
            // =========================================================================
            auto selectPpgWavetable = [this](int wt)
            {
                setParamRaw(ParamID::oscAWt, static_cast<float>(wt));
                setParamRaw(ParamID::oscBWt, static_cast<float>(wt));
                repaint();
            };

            // Numeric Keypad (matching photo layout: Row1=[7 8 9], Row2=[4 5 6], Row3=[1 2 3], Row4=[- 0 +])
            const float kx0 = 0.742f, kdx = 0.036f, kdy = 0.118f, kwP = 0.034f, khP = 0.110f, ky0 = 0.235f;
            addSwitch("7 SLP", Sw::ButtonPpgWhite, ppgWhite, ppgCyan, kx0 + 0 * kdx, ky0 + 0 * kdy, kwP, khP,
                [this]() { return static_cast<int>(std::round(getParamRaw(ParamID::oscAWt))) == 6; }, [selectPpgWavetable]() { selectPpgWavetable(6); });
            addSwitch("8 VOX", Sw::ButtonPpgWhite, ppgWhite, ppgCyan, kx0 + 1 * kdx, ky0 + 0 * kdy, kwP, khP,
                [this]() { return static_cast<int>(std::round(getParamRaw(ParamID::oscAWt))) == 7; }, [selectPpgWavetable]() { selectPpgWavetable(7); });
            addSwitch("9 8B",  Sw::ButtonPpgWhite, ppgWhite, ppgCyan, kx0 + 2 * kdx, ky0 + 0 * kdy, kwP, khP,
                [this]() { return getParamRaw(ParamID::oscBWarpAmt) >= 0.45f; },
                [this]() { setParamRaw(ParamID::oscBWarpAmt, getParamRaw(ParamID::oscBWarpAmt) >= 0.45f ? 0.10f : 0.72f); repaint(); });

            addSwitch("4 BRS", Sw::ButtonPpgWhite, ppgWhite, ppgCyan, kx0 + 0 * kdx, ky0 + 1 * kdy, kwP, khP,
                [this]() { return static_cast<int>(std::round(getParamRaw(ParamID::oscAWt))) == 3; }, [selectPpgWavetable]() { selectPpgWavetable(3); });
            addSwitch("5 STR", Sw::ButtonPpgWhite, ppgWhite, ppgCyan, kx0 + 1 * kdx, ky0 + 1 * kdy, kwP, khP,
                [this]() { return static_cast<int>(std::round(getParamRaw(ParamID::oscAWt))) == 4; }, [selectPpgWavetable]() { selectPpgWavetable(4); });
            addSwitch("6 ORG", Sw::ButtonPpgWhite, ppgWhite, ppgCyan, kx0 + 2 * kdx, ky0 + 1 * kdy, kwP, khP,
                [this]() { return static_cast<int>(std::round(getParamRaw(ParamID::oscAWt))) == 5; }, [selectPpgWavetable]() { selectPpgWavetable(5); });

            addSwitch("1 RES", Sw::ButtonPpgWhite, ppgWhite, ppgCyan, kx0 + 0 * kdx, ky0 + 2 * kdy, kwP, khP,
                [this]() { return static_cast<int>(std::round(getParamRaw(ParamID::oscAWt))) == 0; }, [selectPpgWavetable]() { selectPpgWavetable(0); });
            addSwitch("2 CHR", Sw::ButtonPpgWhite, ppgWhite, ppgCyan, kx0 + 1 * kdx, ky0 + 2 * kdy, kwP, khP,
                [this]() { return static_cast<int>(std::round(getParamRaw(ParamID::oscAWt))) == 1; }, [selectPpgWavetable]() { selectPpgWavetable(1); });
            addSwitch("3 BEL", Sw::ButtonPpgWhite, ppgWhite, ppgCyan, kx0 + 2 * kdx, ky0 + 2 * kdy, kwP, khP,
                [this]() { return static_cast<int>(std::round(getParamRaw(ParamID::oscAWt))) == 2; }, [selectPpgWavetable]() { selectPpgWavetable(2); });

            addSwitch("-", Sw::ButtonPpgWhite, ppgWhite, ppgCyan, kx0 + 0 * kdx, ky0 + 3 * kdy, kwP, khP,
                []() { return false; },
                [this, selectPpgWavetable]() {
                    int prev = (static_cast<int>(std::round(getParamRaw(ParamID::oscAWt))) + 7) & 7;
                    selectPpgWavetable(prev);
                });
            addSwitch("0 OCT", Sw::ButtonPpgWhite, ppgWhite, ppgCyan, kx0 + 1 * kdx, ky0 + 3 * kdy, kwP, khP,
                [this]() { return static_cast<int>(std::round(getParamRaw(ParamID::oscBSemi))) == 12; },
                [this]() { setParamRaw(ParamID::oscBSemi, static_cast<int>(std::round(getParamRaw(ParamID::oscBSemi))) == 12 ? 0.0f : 12.0f); repaint(); });
            addSwitch("+", Sw::ButtonPpgWhite, ppgWhite, ppgCyan, kx0 + 2 * kdx, ky0 + 3 * kdy, kwP, khP,
                []() { return false; },
                [this, selectPpgWavetable]() {
                    int next = (static_cast<int>(std::round(getParamRaw(ParamID::oscAWt))) + 1) & 7;
                    selectPpgWavetable(next);
                });

            // DISPLAY-SELECT Iconic 2x4 Glossy White Button Bank (far-right, right above the retro "COBALT wave 2.2" logo strip!)
            const float dx0 = 0.858f, ddx = 0.029f, ddy = 0.118f, dwP = 0.027f, dhP = 0.106f, dy0 = 0.353f;
            addSwitch("CHR", Sw::ButtonPpgWhite, ppgWhite, ppgCyan, dx0 + 0 * ddx, dy0, dwP, dhP,
                [this]() { return getParamRaw(ParamID::fxChorusOn) >= 0.5f; },
                [this]() { setParamRaw(ParamID::fxChorusOn, getParamRaw(ParamID::fxChorusOn) < 0.5f ? 1.0f : 0.0f); repaint(); });
            addSwitch("DLY", Sw::ButtonPpgWhite, ppgWhite, ppgCyan, dx0 + 1 * ddx, dy0, dwP, dhP,
                [this]() { return getParamRaw(ParamID::fxDelayOn) >= 0.5f; },
                [this]() { setParamRaw(ParamID::fxDelayOn, getParamRaw(ParamID::fxDelayOn) < 0.5f ? 1.0f : 0.0f); repaint(); });
            addSwitch("REV", Sw::ButtonPpgWhite, ppgWhite, ppgCyan, dx0 + 2 * ddx, dy0, dwP, dhP,
                [this]() { return getParamRaw(ParamID::fxReverbOn) >= 0.5f; },
                [this]() { setParamRaw(ParamID::fxReverbOn, getParamRaw(ParamID::fxReverbOn) < 0.5f ? 1.0f : 0.0f); repaint(); });
            addSwitch("SHM", Sw::ButtonPpgWhite, ppgWhite, ppgCyan, dx0 + 3 * ddx, dy0, dwP, dhP,
                [this]() { return getParamRaw(ParamID::fxShimmerOn) >= 0.5f; },
                [this]() { setParamRaw(ParamID::fxShimmerOn, getParamRaw(ParamID::fxShimmerOn) < 0.5f ? 1.0f : 0.0f); repaint(); });

            addSwitch("SEQ", Sw::ButtonPpgWhite, ppgWhite, ppgCyan, dx0 + 0 * ddx, dy0 + ddy, dwP, dhP,
                [this]() { return getParamRaw(ParamID::arpOn) >= 0.5f; },
                [this]() { setParamRaw(ParamID::arpOn, getParamRaw(ParamID::arpOn) < 0.5f ? 1.0f : 0.0f); repaint(); });
            addSwitch("MON", Sw::ButtonPpgWhite, ppgWhite, ppgCyan, dx0 + 1 * ddx, dy0 + ddy, dwP, dhP,
                [this]() { return static_cast<int>(std::round(getParamRaw(ParamID::polyMode))) != 0; },
                [this]() { setParamRaw(ParamID::polyMode, static_cast<int>(std::round(getParamRaw(ParamID::polyMode))) == 0 ? 1.0f : 0.0f); repaint(); });
            addSwitch("SUB", Sw::ButtonPpgWhite, ppgWhite, ppgCyan, dx0 + 2 * ddx, dy0 + ddy, dwP, dhP,
                [this]() { return getParamRaw(ParamID::subOn) >= 0.5f; },
                [this]() { setParamRaw(ParamID::subOn, getParamRaw(ParamID::subOn) < 0.5f ? 1.0f : 0.0f); repaint(); });
            addSwitch("LFO", Sw::ButtonPpgWhite, ppgWhite, ppgCyan, dx0 + 3 * ddx, dy0 + ddy, dwP, dhP,
                [this]() { return getParamRaw(ParamID::oscABlend) > 0.20f; },
                [this]() { setParamRaw(ParamID::oscABlend, getParamRaw(ParamID::oscABlend) > 0.20f ? 0.0f : 0.52f); repaint(); });
            break;
        }
    }
}

void ClassicSynthDeck::drawDomeLed(juce::Graphics& g, float cx, float cy, float r, juce::Colour col, bool lit)
{
    drawHardwareDomeLed(g, cx, cy, r, col, lit);
}

// Authentic 2-Digit Vintage Red 7-Segment LED Patch Display inside Recessed Smoke-Glass Window!
void ClassicSynthDeck::drawSevenSegDisplay(juce::Graphics& g, juce::Rectangle<float> box, const juce::String& digits, juce::Colour ledCol)
{
    g.setColour(juce::Colour(0xFF060708));
    g.fillRoundedRectangle(box, 3.0f);
    g.setColour(juce::Colour(0xFF525864));
    g.drawRoundedRectangle(box, 3.0f, 1.2f);

    // Subtle smoked glass top reflection
    g.setColour(juce::Colours::white.withAlpha(0.08f));
    g.fillRect(box.getX() + 2.0f, box.getY() + 2.0f, box.getWidth() - 4.0f, box.getHeight() * 0.35f);

    // Dim unlit "88" segments behind active glow (fit both width & height, never ellipsize!)
    const float maxByW = (box.getWidth() - 4.0f) / (static_cast<float>(std::max(2, digits.length())) * 0.72f);
    const float fontH  = std::min(box.getHeight() * 0.72f, maxByW);
    g.setFont(juce::FontOptions(juce::Font::getDefaultMonospacedFontName(), fontH, juce::Font::bold));
    g.setColour(ledCol.withAlpha(0.10f));
    g.drawText(digits.length() >= 3 ? "888" : "88", box, juce::Justification::centred, false);

    // Glowing lit LED digits!
    g.setColour(ledCol.withAlpha(0.32f));
    g.drawText(digits, box.translated(0.0f, 0.8f), juce::Justification::centred, false);
    g.setColour(ledCol.brighter(0.25f));
    g.drawText(digits, box, juce::Justification::centred, false);
}

void ClassicSynthDeck::drawWoodTrimBar(juce::Graphics& g, juce::Rectangle<float> r, juce::Colour hi, juce::Colour lo)
{
    juce::ColourGradient wg(hi, r.getTopLeft(), lo, r.getBottomLeft(), false);
    g.setGradientFill(wg);
    g.fillRect(r);

    // Multi-layered organic walnut wood grain streaks + satin varnish specular
    for (int i = 0; i < 6; ++i)
    {
        float y = r.getY() + (static_cast<float>(i) + 0.5f) * (r.getHeight() / 6.0f);
        g.setColour(lo.darker(0.35f).withAlpha(0.38f));
        g.drawHorizontalLine(static_cast<int>(y), r.getX(), r.getRight());
    }
    g.setColour(juce::Colours::white.withAlpha(0.20f));
    g.drawHorizontalLine(static_cast<int>(r.getY()) + 1, r.getX(), r.getRight());
    g.setColour(juce::Colours::black.withAlpha(0.65f));
    g.drawHorizontalLine(static_cast<int>(r.getBottom()) - 1, r.getX(), r.getRight());
}

// Authentic Screen-Printed Hardware Section Graphics (crisp ruled hairlines & solid printed header bars — ZERO software boxes!)
void ClassicSynthDeck::drawSilkscreenSection(juce::Graphics& g, juce::Rectangle<float> r, const juce::String& title,
                                             juce::Colour lineCol, juce::Colour bannerFill, juce::Colour titleInk, bool filledHeader)
{
    // Subtle recessed silkscreen border with crisp 1.2px hairlines (sharp 1.5px radius like real screen-print!)
    g.setColour(juce::Colours::black.withAlpha(0.16f));
    g.fillRoundedRectangle(r, 2.0f);
    g.setColour(lineCol);
    g.drawRoundedRectangle(r, 2.0f, 1.25f);

    auto hdr = r.removeFromTop(17.0f);
    if (filledHeader)
    {
        g.setColour(bannerFill);
        g.fillRect(hdr.reduced(1.0f, 1.0f));
    }
    else
    {
        g.setColour(lineCol.withAlpha(0.55f));
        g.drawHorizontalLine(static_cast<int>(hdr.getBottom()), r.getX() + 4.0f, r.getRight() - 4.0f);
    }
    g.setColour(titleInk);
    g.setFont(juce::FontOptions(9.2f, juce::Font::bold));
    g.drawText(title, hdr, juce::Justification::centred);
}

void ClassicSynthDeck::drawWaveformIcons(juce::Graphics& g, float x, float y, juce::Colour col)
{
    g.setColour(col.withAlpha(0.65f));
    // Sawtooth icon
    juce::Path saw;
    saw.startNewSubPath(x, y + 6.0f); saw.lineTo(x + 9.0f, y); saw.lineTo(x + 9.0f, y + 6.0f);
    g.strokePath(saw, juce::PathStrokeType(1.2f));
    // Square/Pulse icon
    juce::Path sq;
    sq.startNewSubPath(x + 15.0f, y + 6.0f); sq.lineTo(x + 15.0f, y); sq.lineTo(x + 20.0f, y);
    sq.lineTo(x + 20.0f, y + 6.0f); sq.lineTo(x + 25.0f, y + 6.0f);
    g.strokePath(sq, juce::PathStrokeType(1.2f));
    // Triangle icon
    juce::Path tri;
    tri.startNewSubPath(x + 31.0f, y + 6.0f); tri.lineTo(x + 35.5f, y); tri.lineTo(x + 40.0f, y + 6.0f);
    g.strokePath(tri, juce::PathStrokeType(1.2f));
}

void ClassicSynthDeck::drawPatchbayAndCables(juce::Graphics& g, juce::Rectangle<float> bay, bool isMs20Style)
{
    g.setColour(juce::Colour(0xFF0C0E11));
    g.fillRoundedRectangle(bay, 2.5f);
    g.setColour(isMs20Style ? juce::Colours::white.withAlpha(0.62f) : juce::Colour(0xFFFF7A1F).withAlpha(0.75f));
    g.drawRoundedRectangle(bay, 2.5f, 1.35f);

    auto hdr = bay.removeFromTop(17.0f);
    g.setColour(isMs20Style ? juce::Colours::white.withAlpha(0.14f) : juce::Colour(0xFFFF7A1F).withAlpha(0.22f));
    g.fillRect(hdr.reduced(1.0f, 1.0f));
    g.setColour(isMs20Style ? juce::Colours::white : juce::Colour(0xFFFF9040));
    g.setFont(juce::FontOptions(9.2f, juce::Font::bold));
    g.drawText(isMs20Style ? "SIGNAL PATH & PATCH PANEL" : "3.5mm SEMI-MODULAR PATCHBAY", hdr, juce::Justification::centred);

    const int cols = isMs20Style ? 4 : 10;
    const int rows = isMs20Style ? 4 : 2;
    static const char* kMsLabels[16] = {
        "VCO1", "VCO2", "FREQ", "TRIG",
        "HPF",  "LPF",  "MG",   "EG1",
        "EG2",  "S&H",  "PINK", "WHITE",
        "EXT",  "VCA",  "MOD",  "OUT"
    };
    static const char* kArpLabels[20] = {
        "VCO1", "VCO2", "VCO3", "RING", "NOISE", "S&H", "ADSR", "AR", "VCF", "VCA",
        "FM IN","PWM",  "SYNC", "CUT",  "RES",   "LFO", "GATE", "TRIG","REV", "OUT"
    };

    auto grid = bay.reduced(8.0f, 4.0f);
    float cw = grid.getWidth() / static_cast<float>(cols);
    float ch = grid.getHeight() / static_cast<float>(rows);

    // Authentic Korg MS-20 white silkscreen signal-flow schematic lines & directional arrows!
    if (isMs20Style)
    {
        g.setColour(juce::Colours::white.withAlpha(0.24f));
        for (int r = 0; r < rows; ++r)
        {
            float y = grid.getY() + (static_cast<float>(r) + 0.58f) * ch;
            g.drawHorizontalLine(static_cast<int>(y), grid.getX() + cw * 0.5f, grid.getRight() - cw * 0.5f);
            for (int c = 0; c < cols - 1; ++c)
            {
                float ax = grid.getX() + (static_cast<float>(c) + 1.0f) * cw;
                juce::Path arr;
                arr.addTriangle(ax - 3.0f, y - 2.6f, ax - 3.0f, y + 2.6f, ax + 2.5f, y);
                g.fillPath(arr);
            }
        }
    }

    std::vector<juce::Point<float>> jackCenters;
    for (int r = 0; r < rows; ++r)
    {
        for (int c = 0; c < cols; ++c)
        {
            float cx = grid.getX() + (static_cast<float>(c) + 0.5f) * cw;
            // On ARP 2600 (2 rows), place row 0 labels ABOVE jacks and row 1 labels BELOW jacks -> ZERO cable overlap!
            float cy = (!isMs20Style)
                ? (grid.getY() + (r == 0 ? 0.36f : 0.68f) * grid.getHeight())
                : (grid.getY() + (static_cast<float>(r) + 0.58f) * ch);
            jackCenters.push_back({ cx, cy });

            int idx = r * cols + c;
            g.setColour(juce::Colours::white.withAlpha(0.88f));
            g.setFont(juce::FontOptions(7.6f, juce::Font::bold));
            float lblY = (!isMs20Style && r == 1) ? (cy + 11.5f) : (cy - 20.5f);
            g.drawText(isMs20Style ? kMsLabels[idx % 16] : kArpLabels[idx % 20],
                       juce::Rectangle<float>(cx - cw * 0.48f, lblY, cw * 0.96f, 10.0f),
                       juce::Justification::centred);

            // Real Blender 4.3 Cycles 3D Switchcraft 1/4" Chrome Hex-Nut Patch Jack!
            ArturiaHardwareSprites::drawPatchJack(g, cx, cy, 8.6f, false);
        }
    }

    // Realistic Thick Specular Draped 3D Patch Cables + Grounded Shadows!
    auto drawCable = [&](int i0, int i1, juce::Colour col, float sagX, float sagY)
    {
        if (i0 >= static_cast<int>(jackCenters.size()) || i1 >= static_cast<int>(jackCenters.size())) return;
        auto p0 = jackCenters[static_cast<size_t>(i0)];
        auto p1 = jackCenters[static_cast<size_t>(i1)];
        juce::Point<float> mid((p0.x + p1.x) * 0.5f + sagX, std::max(p0.y, p1.y) + sagY);

        juce::Path shadow, cable;
        shadow.startNewSubPath(p0.translated(3.0f, 6.0f));
        shadow.quadraticTo(mid.translated(3.0f, 8.0f), p1.translated(3.0f, 6.0f));
        g.setColour(juce::Colours::black.withAlpha(0.52f));
        g.strokePath(shadow, juce::PathStrokeType(6.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        cable.startNewSubPath(p0);
        cable.quadraticTo(mid, p1);
        g.setColour(col.darker(0.38f));
        g.strokePath(cable, juce::PathStrokeType(5.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setColour(col);
        g.strokePath(cable, juce::PathStrokeType(3.4f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setColour(col.brighter(0.55f).withAlpha(0.75f));
        g.strokePath(cable, juce::PathStrokeType(1.3f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        for (auto pt : { p0, p1 })
        {
            g.setColour(juce::Colour(0xFF14161A));
            g.fillEllipse(pt.x - 6.0f, pt.y - 6.0f, 12.0f, 12.0f);
            g.setColour(col.darker(0.18f));
            g.fillEllipse(pt.x - 4.6f, pt.y - 4.6f, 9.2f, 9.2f);
            g.setColour(juce::Colours::white.withAlpha(0.55f));
            g.fillEllipse(pt.x - 2.2f, pt.y - 2.6f, 2.4f, 2.0f);
        }
    };

    if (isMs20Style)
    {
        drawCable(6, 5, juce::Colour(0xFFFF4638),  0.0f, 28.0f); // MG -> LPF
        drawCable(8, 4, juce::Colour(0xFFF2C23E), -22.0f, 10.0f); // EG2 -> HPF (sweeps cleanly left of EG2 label!)
        drawCable(9, 2, juce::Colour(0xFFE6ECF5),  18.0f, 26.0f); // S&H -> FREQ
    }
    else
    {
        drawCable(6, 13, juce::Colour(0xFFFF7A1F), 0.0f, 16.0f); // ADSR -> CUT
        drawCable(5, 10, juce::Colour(0xFF48C79E), 0.0f, 20.0f); // S&H -> FM IN
        drawCable(3, 8,  juce::Colour(0xFFF5D042), 0.0f, 14.0f); // RING -> VCF
    }
}

void ClassicSynthDeck::drawAcid303StepStrip(juce::Graphics& g, juce::Rectangle<float> strip)
{
    // Photo-Faithful 1982 Roland TB-303 Interactive 1-Octave Piano Keyboard + TIME MODE / TRANSPOSE / ACCENT / SLIDE Bay!
    auto steps = engine.getArpEngine().getSteps();
    const juce::Colour tbDark(0xFF1D2024);
    const juce::Colour tbPanel(0xFFCECEC8);
    const juce::Colour tbOrange(0xFFD85828);

    // Split strip into Left 1-Octave Piano Bay (67.5%) and Right TIME MODE 4-Key Bay (32.5%)!
    const float splitX = strip.getX() + strip.getWidth() * 0.678f;
    auto pianoBay = juce::Rectangle<float>(strip.getX(), strip.getY(), splitX - strip.getX() - 4.0f, strip.getHeight());
    auto timeBay  = juce::Rectangle<float>(splitX + 2.0f, strip.getY(), strip.getRight() - splitX - 2.0f, strip.getHeight());

    // Helper: realistic brushed-silver vertical TB-303 tactile keycap + red dome LED
    auto drawTbKey = [&](float cx, float yTop, float keyW, float keyH, bool active, bool accent)
    {
        drawHardwareDomeLed(g, cx, yTop - 9.5f, 3.3f, accent ? juce::Colour(0xFFFF9A28) : juce::Colour(0xFFFF2B20), active);
        auto well = juce::Rectangle<float>(cx - keyW * 0.5f - 1.8f, yTop, keyW + 3.6f, keyH + 3.6f);
        g.setColour(juce::Colour(0xFF15171A));
        g.fillRoundedRectangle(well, 1.8f);
        auto cap = well.reduced(1.8f);
        g.setColour(juce::Colours::black.withAlpha(0.45f));
        g.fillRoundedRectangle(cap.translated(0.8f, 1.8f), 1.4f);
        juce::ColourGradient cg(active ? juce::Colour(0xFFEAE7DC) : juce::Colour(0xFFD2D0C5), cap.getTopLeft(),
                                active ? juce::Colour(0xFFAFAEA3) : juce::Colour(0xFF919087), cap.getBottomLeft(), false);
        g.setGradientFill(cg);
        g.fillRoundedRectangle(cap, 1.3f);
        g.setColour(juce::Colours::white.withAlpha(0.75f));
        g.drawHorizontalLine(static_cast<int>(cap.getY()) + 1, cap.getX() + 1.0f, cap.getRight() - 1.0f);
        g.setColour(accent ? tbOrange : juce::Colour(0xFF3E4248));
        g.drawRoundedRectangle(cap, 1.3f, accent ? 1.3f : 0.8f);
    };

    // === LEFT: 1-OCTAVE TB-303 PIANO KEYBOARD (8 Natural Keys C..C + 5 Dark Sharp Wells C#, D#, F#, G#, A#)! ===
    const float hdrH = 16.0f;
    const float botH = 34.0f;
    const float whiteW = pianoBay.getWidth() / 8.0f;

    // Dark top note-name header bar + bottom dark PATTERN 1..8 & SELECTOR bar!
    g.setColour(tbDark);
    g.fillRect(pianoBay.getX(), pianoBay.getY(), pianoBay.getWidth(), hdrH);
    g.fillRect(pianoBay.getX(), pianoBay.getBottom() - botH, pianoBay.getWidth(), 16.0f);
    g.setColour(tbPanel);
    g.fillRect(pianoBay.getX(), pianoBay.getBottom() - 18.0f, pianoBay.getWidth(), 18.0f);

    static const int kWhiteStepIdx[8] = { 0, 2, 4, 5, 7, 9, 11, 12 };
    static const char* kWhiteNoteLbl[8] = { "C", "D", "E", "F", "G", "A", "B", "C" };

    // 8 White Natural-Note Columns
    for (int wIdx = 0; wIdx < 8; ++wIdx)
    {
        const float kx = pianoBay.getX() + static_cast<float>(wIdx) * whiteW;
        const float cx = kx + whiteW * 0.5f;
        const auto st = steps[static_cast<size_t>(kWhiteStepIdx[wIdx])];

        // Light silver natural key background + vertical hairline divider
        g.setColour(juce::Colour(0xFFDCDCD6));
        g.fillRect(kx + 0.5f, pianoBay.getY() + hdrH, whiteW - 1.0f, pianoBay.getHeight() - hdrH - botH);
        g.setColour(tbDark.withAlpha(0.75f));
        g.drawVerticalLine(static_cast<int>(kx), pianoBay.getY() + hdrH, pianoBay.getBottom() - botH);

        // Top white note letter
        g.setColour(juce::Colour(0xFFF0F2F5));
        g.setFont(juce::FontOptions(8.2f, juce::Font::bold));
        g.drawText(kWhiteNoteLbl[wIdx], juce::Rectangle<float>(kx, pianoBay.getY(), whiteW, hdrH), juce::Justification::centred);

        // Lower silver tactile key + ruby LED!
        drawTbKey(cx, pianoBay.getBottom() - botH - 42.0f, std::min(22.0f, whiteW * 0.42f), 34.0f, st.active, st.accent);

        // Orange PATTERN 1..8 number + Black SELECTOR box!
        g.setColour(tbOrange);
        g.setFont(juce::FontOptions(8.0f, juce::Font::bold));
        g.drawText(juce::String(wIdx + 1), juce::Rectangle<float>(kx, pianoBay.getBottom() - botH, whiteW, 16.0f), juce::Justification::centred);

        auto selBox = juce::Rectangle<float>(cx - 10.0f, pianoBay.getBottom() - 15.0f, 20.0f, 12.0f);
        g.setColour(tbDark);
        g.fillRect(selBox);
        g.setColour(juce::Colours::white);
        g.setFont(juce::FontOptions(7.6f, juce::Font::bold));
        g.drawText(juce::String(wIdx + 1), selBox, juce::Justification::centred);
    }

    // 5 Dark Charcoal Sharp-Key Wells (C#, D#, F#, G#, A#) sitting cleanly between white keys!
    static const int   kSharpStepIdx[5] = { 1, 3, 6, 8, 10 };
    static const float kSharpPos[5]     = { 1.0f, 2.0f, 4.0f, 5.0f, 6.0f };
    static const char* kSharpLbl[5]     = { "C#", "D#", "F#", "G#", "A#" };
    const float sharpW = whiteW * 0.56f;
    const float sharpH = (pianoBay.getHeight() - hdrH - botH) * 0.52f;
    for (int sIdx = 0; sIdx < 5; ++sIdx)
    {
        const float cx = pianoBay.getX() + kSharpPos[sIdx] * whiteW;
        const auto st = steps[static_cast<size_t>(kSharpStepIdx[sIdx])];
        auto sWell = juce::Rectangle<float>(cx - sharpW * 0.5f, pianoBay.getY() + hdrH, sharpW, sharpH);
        g.setColour(tbDark);
        g.fillRect(sWell);

        g.setColour(juce::Colour(0xFFF0F2F5));
        g.setFont(juce::FontOptions(7.8f, juce::Font::bold));
        g.drawText(kSharpLbl[sIdx], juce::Rectangle<float>(cx - 14.0f, pianoBay.getY(), 28.0f, hdrH), juce::Justification::centred);

        drawTbKey(cx, sWell.getY() + 18.0f, std::min(18.0f, sharpW * 0.62f), std::min(30.0f, sharpH - 24.0f), st.active, st.accent);
    }
    g.setColour(tbDark);
    g.drawRect(pianoBay, 1.2f);

    // === RIGHT: TIME MODE / TRANSPOSE (DOWN / UP) / ACCENT / SLIDE 4-KEY BLOCK! ===
    g.setColour(tbPanel);
    g.fillRect(timeBay);
    g.setColour(tbDark);
    g.drawRect(timeBay, 1.2f);

    // Top TIME MODE header + LED + 3-note icons
    g.setFont(juce::FontOptions(7.5f, juce::Font::bold));
    g.drawText("TIME MODE", juce::Rectangle<float>(timeBay.getX(), timeBay.getY() + 3.0f, timeBay.getWidth(), 13.0f), juce::Justification::centred);
    drawHardwareDomeLed(g, timeBay.getCentreX(), timeBay.getY() + 23.0f, 3.2f, juce::Colour(0xFFFF2B20), true);

    const float barY = timeBay.getY() + 44.0f;
    g.setColour(tbDark);
    g.fillRect(timeBay.getX(), barY, timeBay.getWidth(), 16.0f);

    static const char* kTimeHdrs[4] = { "DOWN", "UP", "ACCENT", "SLIDE" };
    static const char* kTimeSels[4] = { "9", "0", "100", "200" };
    const float colW = timeBay.getWidth() / 4.0f;
    for (int t = 0; t < 4; ++t)
    {
        const float tx = timeBay.getX() + static_cast<float>(t) * colW;
        const float cx = tx + colW * 0.5f;
        const int stIdx = std::min(15, 12 + t);
        const auto st = steps[static_cast<size_t>(stIdx)];

        g.setColour(juce::Colours::white);
        g.setFont(juce::FontOptions(6.6f, juce::Font::bold));
        g.drawText(kTimeHdrs[t], juce::Rectangle<float>(tx, barY, colW, 16.0f), juce::Justification::centred);

        g.setColour(tbDark.withAlpha(0.65f));
        if (t > 0) g.drawVerticalLine(static_cast<int>(tx), barY + 16.0f, timeBay.getBottom() - botH);

        drawTbKey(cx, timeBay.getBottom() - botH - 42.0f, std::min(20.0f, colW * 0.42f), 34.0f, st.active, st.accent);

        auto selBox = juce::Rectangle<float>(cx - 12.0f, timeBay.getBottom() - 15.0f, 24.0f, 12.0f);
        g.setColour(tbDark);
        g.fillRect(selBox);
        g.setColour(juce::Colours::white);
        g.setFont(juce::FontOptions(7.0f, juce::Font::bold));
        g.drawText(kTimeSels[t], selBox, juce::Justification::centred);
    }
}

// =================================================================================================
// PBR-INSPIRED PROCEDURAL HARDWARE MATERIAL SHADERS (Cached once into faceCache -> 0.00% live CPU!)
// =================================================================================================
namespace
{
    inline float hash2D(int x, int y, uint32_t seed) noexcept
    {
        uint32_t h = static_cast<uint32_t>(x) * 374761393u + static_cast<uint32_t>(y) * 668265263u + seed * 1442695041u;
        h = (h ^ (h >> 13)) * 1274126177u;
        return static_cast<float>((h ^ (h >> 16)) & 0xFFFFu) * (1.0f / 65535.0f);
    }

    inline float smoothNoise2D(float x, float y, uint32_t seed) noexcept
    {
        const int ix = static_cast<int>(std::floor(x));
        const int iy = static_cast<int>(std::floor(y));
        const float fx = x - static_cast<float>(ix);
        const float fy = y - static_cast<float>(iy);
        const float ux = fx * fx * (3.0f - 2.0f * fx);
        const float uy = fy * fy * (3.0f - 2.0f * fy);
        const float a = hash2D(ix,     iy,     seed);
        const float b = hash2D(ix + 1, iy,     seed);
        const float c = hash2D(ix,     iy + 1, seed);
        const float d = hash2D(ix + 1, iy + 1, seed);
        return a + (b - a) * ux + (c - a) * uy + (a - b - c + d) * ux * uy;
    }

    // Arturia Analog Lab Grade Domain-Warped Hardwood Shader (Cathedral Walnut/Rosewood + Medullary Rays + Satin Oil Specular Crown!)
    void renderPhotorealisticWood(juce::Image& img, juce::Rectangle<int> rect,
                                  juce::Colour lightWood, juce::Colour midWood, juce::Colour darkWood,
                                  bool vertical, uint32_t seed)
    {
        auto r = rect.getIntersection(img.getBounds());
        if (r.isEmpty()) return;

        juce::Image::BitmapData bd(img, juce::Image::BitmapData::readWrite);
        const float rL = lightWood.getFloatRed(), gL = lightWood.getFloatGreen(), bL = lightWood.getFloatBlue();
        const float rM = midWood.getFloatRed(),   gM = midWood.getFloatGreen(),   bM = midWood.getFloatBlue();
        const float rD = darkWood.getFloatRed(),  gD = darkWood.getFloatGreen(),  bD = darkWood.getFloatBlue();
        const float rw = std::max(1.0f, static_cast<float>(r.getWidth()));
        const float rh = std::max(1.0f, static_cast<float>(r.getHeight()));

        for (int y = r.getY(); y < r.getBottom(); ++y)
        {
            const float ny = static_cast<float>(y - r.getY()) / rh;
            uint8_t* rowPtr = bd.getLinePointer(y);
            for (int x = r.getX(); x < r.getRight(); ++x)
            {
                const float nx = static_cast<float>(x - r.getX()) / rw;
                const float along  = vertical ? static_cast<float>(y) : static_cast<float>(x);
                const float across = vertical ? static_cast<float>(x) : static_cast<float>(y);

                // 3-octave organic cathedral walnut growth rings + medullary ray sheen!
                const float w1 = smoothNoise2D(along * 0.0080f, across * 0.046f, seed);
                const float w2 = smoothNoise2D(along * 0.024f,  across * 0.145f, seed + 37u);
                const float warp = (w1 * 0.72f + w2 * 0.28f);

                const float ringPhase = across * 0.215f + warp * 8.8f;
                const float sRing = 0.5f + 0.5f * std::sin(ringPhase);
                const float ring = std::pow(sRing, 0.62f);

                // Open wood pores & subtle satin-oiled medullary ray flecks
                const float poreRaw = smoothNoise2D(along * 0.13f, across * 0.88f, seed + 91u);
                const float medRay  = (smoothNoise2D(along * 0.055f, across * 0.018f, seed + 251u) - 0.5f) * 0.09f;
                const float fineGrain = hash2D(x, y, seed + 173u) * 0.050f - 0.025f;
                const float poreDip = (poreRaw > 0.75f) ? -0.24f * ((poreRaw - 0.75f) / 0.25f) : 0.0f;
                const float blotch = (smoothNoise2D(along * 0.0042f, across * 0.016f, seed + 211u) - 0.5f) * 0.24f;

                // 3D Sculpted Rounded-Bevel Hardwood Profile + Warm Satin Oil Specular Crown!
                const float edgeCoord = vertical ? nx : ny;
                float shade = 1.0f;
                float specCrown = 0.0f;
                if (edgeCoord < 0.18f)
                {
                    const float u = edgeCoord / 0.18f;
                    shade = 0.62f + u * 0.46f;
                    specCrown = 0.095f * std::exp(-std::pow((u - 0.72f) * 4.5f, 2.0f)); // Warm oiled wood crown catchlight!
                }
                else if (edgeCoord > 0.80f)
                {
                    const float u = (edgeCoord - 0.80f) / 0.20f;
                    shade = 1.0f - u * 0.48f;
                }

                // Overhead warm studio softbox keylight + natural lower-edge vignette
                const float studioSpot = 0.86f + 0.22f * std::exp(-std::pow((nx - 0.40f) * 1.75f, 2.0f) - std::pow((ny - 0.24f) * 1.55f, 2.0f));
                const float totalShade = shade * studioSpot;

                const float t = juce::jlimit(0.0f, 1.0f, ring + blotch + medRay + poreDip + fineGrain);
                float cr, cg, cb;
                if (t < 0.5f)
                {
                    const float u = t * 2.0f;
                    cr = rD + (rM - rD) * u; cg = gD + (gM - gD) * u; cb = bD + (bM - bD) * u;
                }
                else
                {
                    const float u = (t - 0.5f) * 2.0f;
                    cr = rM + (rL - rM) * u; cg = gM + (gL - gM) * u; cb = bM + (bL - bM) * u;
                }

                auto* px = rowPtr + x * bd.pixelStride;
                auto outCol = juce::Colour::fromFloatRGBA(
                    juce::jlimit(0.0f, 1.0f, cr * totalShade + specCrown * 1.05f),
                    juce::jlimit(0.0f, 1.0f, cg * totalShade + specCrown * 0.86f),
                    juce::jlimit(0.0f, 1.0f, cb * totalShade + specCrown * 0.62f), 1.0f);
                reinterpret_cast<juce::PixelRGB*>(px)->set(outCol.getPixelARGB());
            }
        }
    }

    // Arturia Analog Lab Grade Anodized Metal / Micro-Bump Powder-Coated Steel Shader (Studio Softbox Key + Fill + Vignette!)
    void renderPhotorealisticMetal(juce::Image& img, juce::Rectangle<int> rect,
                                   juce::Colour topCol, juce::Colour botCol,
                                   bool brushedAlum, float grainStrength, uint32_t seed)
    {
        auto r = rect.getIntersection(img.getBounds());
        if (r.isEmpty()) return;

        juce::Image::BitmapData bd(img, juce::Image::BitmapData::readWrite);
        const float rT = topCol.getFloatRed(), gT = topCol.getFloatGreen(), bT = topCol.getFloatBlue();
        const float rB = botCol.getFloatRed(), gB = botCol.getFloatGreen(), bB = botCol.getFloatBlue();
        const float rw = std::max(1.0f, static_cast<float>(r.getWidth()));
        const float rh = std::max(1.0f, static_cast<float>(r.getHeight()));

        for (int y = r.getY(); y < r.getBottom(); ++y)
        {
            const float ny = static_cast<float>(y - r.getY()) / rh;
            const float baseR = rT + (rB - rT) * ny;
            const float baseG = gT + (gB - gT) * ny;
            const float baseB = bT + (bB - bT) * ny;
            const float rowStreak = brushedAlum ? ((hash2D(0, y, seed) - 0.5f) * grainStrength * 1.25f) : 0.0f;
            uint8_t* rowPtr = bd.getLinePointer(y);

            for (int x = r.getX(); x < r.getRight(); ++x)
            {
                const float nx = static_cast<float>(x - r.getX()) / rw;
                // Arturia Dual-Softbox Studio Lighting: Primary overhead-left key + subtle right fill + gentle corner vignette!
                const float dxK = (nx - 0.34f) * 1.48f;
                const float dyK = (ny - 0.16f) * 1.38f;
                const float keyLight  = 0.18f * std::exp(-(dxK * dxK + dyK * dyK));
                const float dxF = (nx - 0.78f) * 1.85f;
                const float dyF = (ny - 0.32f) * 1.65f;
                const float fillLight = 0.06f * std::exp(-(dxF * dxF + dyF * dyF));
                const float vigDist   = std::pow((nx - 0.5f) * 1.25f, 2.0f) + std::pow((ny - 0.45f) * 1.20f, 2.0f);
                const float vignette  = juce::jlimit(0.84f, 1.0f, 1.0f - vigDist * 0.14f);
                const float studioLight = (0.89f + keyLight + fillLight) * vignette;

                float micro = 0.0f;
                if (brushedAlum)
                {
                    // Anisotropic CNC brushed aluminum hairlines + subtle diagonal specular ribbon
                    const float streak = (smoothNoise2D(static_cast<float>(x) * 0.028f, static_cast<float>(y) * 0.96f, seed + 19u) - 0.5f) * grainStrength * 1.55f;
                    const float speck  = (hash2D(x, y, seed + 71u) - 0.5f) * grainStrength * 0.48f;
                    const float diagSheen = 0.024f * std::exp(-std::pow((nx * 0.85f + ny * 0.35f - 0.44f) * 3.8f, 2.0f));
                    micro = rowStreak + streak + speck + diagSheen;
                }
                else
                {
                    // Micro-Bump Powder-Coated / Crinkle Steel Finish (real 2D directional micro-normal bevel lighting!)
                    const float p0 = smoothNoise2D(static_cast<float>(x) * 0.52f, static_cast<float>(y) * 0.52f, seed + 53u);
                    const float p1 = smoothNoise2D(static_cast<float>(x - 1) * 0.52f, static_cast<float>(y - 1) * 0.52f, seed + 53u);
                    const float microBump = (p0 - p1) * grainStrength * 2.25f;
                    const float peb = (p0 - 0.5f) * grainStrength * 1.15f;
                    const float fine = (hash2D(x, y, seed + 131u) - 0.5f) * grainStrength * 0.82f;
                    micro = microBump + peb + fine;
                }

                auto outCol = juce::Colour::fromFloatRGBA(
                    juce::jlimit(0.0f, 1.0f, baseR * studioLight + micro),
                    juce::jlimit(0.0f, 1.0f, baseG * studioLight + micro),
                    juce::jlimit(0.0f, 1.0f, baseB * studioLight + micro), 1.0f);
                reinterpret_cast<juce::PixelRGB*>(rowPtr + x * bd.pixelStride)->set(outCol.getPixelARGB());
            }
        }
    }

    // Arturia Architectural Multi-Tier Recessed-Panel Ambient Occlusion (Tight Crevice + Soft Penumbra + Bottom Catchlight Lip!)
    void drawRecessedPanelAO(juce::Graphics& g, juce::Rectangle<float> panel, float depthPx = 10.0f)
    {
        // 1. Wide soft architectural penumbra from top & sides
        juce::ColourGradient topWide(juce::Colours::black.withAlpha(0.50f), 0.0f, panel.getY(),
                                     juce::Colours::transparentBlack, 0.0f, panel.getY() + depthPx * 1.85f, false);
        g.setGradientFill(topWide);
        g.fillRect(panel.getX(), panel.getY(), panel.getWidth(), depthPx * 1.85f);

        // 2. Tight deep contact shadow right under top bezel overhang
        juce::ColourGradient topTight(juce::Colours::black.withAlpha(0.76f), 0.0f, panel.getY(),
                                      juce::Colours::transparentBlack, 0.0f, panel.getY() + depthPx * 0.55f, false);
        g.setGradientFill(topTight);
        g.fillRect(panel.getX(), panel.getY(), panel.getWidth(), depthPx * 0.55f);

        // 3. Soft directional left & right cheek cast shadows onto recessed faceplate
        juce::ColourGradient leftSh(juce::Colours::black.withAlpha(0.64f), panel.getX(), 0.0f,
                                    juce::Colours::transparentBlack, panel.getX() + depthPx * 1.35f, 0.0f, false);
        g.setGradientFill(leftSh);
        g.fillRect(panel.getX(), panel.getY(), depthPx * 1.35f, panel.getHeight());

        juce::ColourGradient rightSh(juce::Colours::transparentBlack, panel.getRight() - depthPx * 1.25f, 0.0f,
                                     juce::Colours::black.withAlpha(0.62f), panel.getRight(), 0.0f, false);
        g.setGradientFill(rightSh);
        g.fillRect(panel.getRight() - depthPx * 1.25f, panel.getY(), depthPx * 1.25f, panel.getHeight());

        // 4. Bottom crevice grounding shadow + crisp 1px metallic inner-bevel catchlight!
        juce::ColourGradient botSh(juce::Colours::transparentBlack, 0.0f, panel.getBottom() - depthPx * 0.90f,
                                   juce::Colours::black.withAlpha(0.66f), 0.0f, panel.getBottom(), false);
        g.setGradientFill(botSh);
        g.fillRect(panel.getX(), panel.getBottom() - depthPx * 0.90f, panel.getWidth(), depthPx * 0.90f);

        g.setColour(juce::Colours::white.withAlpha(0.11f));
        g.drawHorizontalLine(static_cast<int>(panel.getBottom()) - 1, panel.getX() + 1.0f, panel.getRight() - 1.0f);
        g.setColour(juce::Colours::black.withAlpha(0.82f));
        g.drawRect(panel, 0.95f);
    }

    // Authentic Hardwood Cabinet Joinery Seam (miter/butt shadow groove where cheek meets front apron!)
    void drawWoodJoinerySeam(juce::Graphics& g, float x, float y0, float y1)
    {
        g.setColour(juce::Colours::black.withAlpha(0.65f));
        g.drawVerticalLine(static_cast<int>(x), y0, y1);
        g.setColour(juce::Colour(0xFFD6A87C).withAlpha(0.22f));
        g.drawVerticalLine(static_cast<int>(x) + 1, y0, y1);
    }
}

void ClassicSynthDeck::rebuildFaceplateCache()
{
    int w = getWidth(), h = getHeight();
    if (w <= 8 || h <= 8) return;

    faceCache = juce::Image(juce::Image::RGB, w, h, true, juce::SoftwareImageType());
    juce::Graphics g(faceCache);
    auto b = juce::Rectangle<float>(0.0f, 0.0f, static_cast<float>(w), static_cast<float>(h));

    const auto& prof = getSynthModelProfile(currentModel);
    const juce::Colour faceTop(prof.faceplateTop);
    const juce::Colour faceBot(prof.faceplateBot);
    const juce::Colour pri(prof.accentPrimary);
    const juce::Colour sec(prof.accentSecondary);
    const juce::Colour ink(prof.silkscreenText);
    const juce::Colour dimInk(prof.silkscreenDim);

    // 1. Studio-Lit Anodized Metal Faceplate (Overhead directional studio key light + brushed micro-grain!)
    juce::ColourGradient baseG(faceTop.brighter(0.08f), b.getTopLeft(), faceBot.darker(0.08f), b.getBottomLeft(), false);
    g.setGradientFill(baseG);
    g.fillRect(b);

    // Subtle overhead studio softbox sheen across upper center of faceplate
    juce::ColourGradient studioLight(juce::Colours::white.withAlpha(prof.isLightFace ? 0.24f : 0.055f),
                                     static_cast<float>(w) * 0.45f, 0.0f,
                                     juce::Colours::transparentBlack,
                                     static_cast<float>(w) * 0.45f, static_cast<float>(h) * 0.65f, true);
    g.setGradientFill(studioLight);
    g.fillRect(b);

    // Fine horizontal brushed metal grain
    g.setColour(juce::Colours::white.withAlpha(prof.isLightFace ? 0.14f : 0.022f));
    for (int y = 0; y < h; y += 2)
        g.drawHorizontalLine(y, 0.0f, static_cast<float>(w));

    // 4-Edge Ambient Occlusion Shadow (makes faceplate look physically recessed INSIDE the hardware cabinet & side cheeks!)
    juce::ColourGradient aoTop(juce::Colours::black.withAlpha(0.48f), 0.0f, 0.0f, juce::Colours::transparentBlack, 0.0f, 14.0f, false);
    g.setGradientFill(aoTop); g.fillRect(0.0f, 0.0f, static_cast<float>(w), 14.0f);
    juce::ColourGradient aoBot(juce::Colours::transparentBlack, 0.0f, static_cast<float>(h) - 16.0f, juce::Colours::black.withAlpha(0.55f), 0.0f, static_cast<float>(h), false);
    g.setGradientFill(aoBot); g.fillRect(0.0f, static_cast<float>(h) - 16.0f, static_cast<float>(w), 16.0f);
    juce::ColourGradient aoLeft(juce::Colours::black.withAlpha(0.38f), 0.0f, 0.0f, juce::Colours::transparentBlack, 10.0f, 0.0f, false);
    g.setGradientFill(aoLeft); g.fillRect(0.0f, 0.0f, 10.0f, static_cast<float>(h));
    juce::ColourGradient aoRight(juce::Colours::transparentBlack, static_cast<float>(w) - 10.0f, 0.0f, juce::Colours::black.withAlpha(0.38f), static_cast<float>(w), 0.0f, false);
    g.setGradientFill(aoRight); g.fillRect(static_cast<float>(w) - 10.0f, 0.0f, 10.0f, static_cast<float>(h));

    // Real Blender 4.3 Cycles 3D Countersunk Phillips Machine Screws
    auto drawScrew = [&](float sx, float sy)
    {
        ArturiaHardwareSprites::drawScrew(g, sx, sy, 4.8f);
    };
    drawScrew(12.0f, 12.0f); drawScrew(static_cast<float>(w) - 12.0f, 12.0f);
    drawScrew(12.0f, static_cast<float>(h) - 12.0f); drawScrew(static_cast<float>(w) - 12.0f, static_cast<float>(h) - 12.0f);

    // Special Full-Height 3D Fairlight CMI IIx Cream CRT Monitor + Dual 8-Inch Floppy Mainframe Chassis!
    if (currentModel == Model_PageIIx)
    {
        const float fw = static_cast<float>(w);
        const float fh = static_cast<float>(h);

        // 1. Sculpted 3D Warm Putty-Cream Monitor Casing (Left 74%)
        auto monOuter = juce::Rectangle<float>(0.014f * fw, 0.022f * fh, 0.736f * fw, 0.956f * fh);
        g.setColour(juce::Colours::black.withAlpha(0.50f));
        g.fillRoundedRectangle(monOuter.translated(3.0f, 5.0f), 11.0f);
        juce::ColourGradient monBody(juce::Colour(0xFFE0DACB), monOuter.getTopLeft(),
                                     juce::Colour(0xFFA7A08F), monOuter.getBottomRight(), false);
        g.setGradientFill(monBody);
        g.fillRoundedRectangle(monOuter, 10.0f);
        // 3D Molded ABS Top/Left Specular Bevel + Bottom/Right Shadow Chamfer!
        g.setColour(juce::Colours::white.withAlpha(0.55f));
        g.drawRoundedRectangle(monOuter.reduced(0.8f), 10.0f, 1.4f);
        g.setColour(juce::Colour(0xFF5D584D));
        g.drawRoundedRectangle(monOuter, 10.0f, 1.3f);

        // Top Cooling Vent Louvers on CRT Monitor Hood
        g.setColour(juce::Colour(0xFF4B473E).withAlpha(0.75f));
        for (int s = 0; s < 18; ++s)
        {
            float vx = monOuter.getX() + 0.14f * monOuter.getWidth() + static_cast<float>(s) * (0.040f * monOuter.getWidth());
            g.fillRoundedRectangle(vx, monOuter.getY() + 5.0f, 0.024f * monOuter.getWidth(), 5.0f, 2.0f);
        }

        // Deep 3D Recessed Dark Charcoal Inner CRT Tube Cowl (gives authentic 1983 deep-set curved CRT depth!)
        auto cowlOuter = juce::Rectangle<float>(0.028f * fw, 0.062f * fh, 0.708f * fw, 0.822f * fh);
        juce::ColourGradient cowlBevel(juce::Colour(0xFF6B665A), cowlOuter.getTopLeft(),
                                       juce::Colour(0xFFEAE5D8), cowlOuter.getBottomRight(), false);
        g.setGradientFill(cowlBevel);
        g.fillRoundedRectangle(cowlOuter.expanded(3.0f), 12.0f);

        juce::ColourGradient cowlDark(juce::Colour(0xFF282B28), cowlOuter.getTopLeft(),
                                      juce::Colour(0xFF0E110E), cowlOuter.getBottomRight(), false);
        g.setGradientFill(cowlDark);
        g.fillRoundedRectangle(cowlOuter, 10.0f);
        g.setColour(juce::Colours::black.withAlpha(0.85f));
        g.drawRoundedRectangle(cowlOuter.reduced(3.0f), 8.0f, 2.5f);

        // Bottom CRT Monitor Chin: Brushed Silver Nameplate + Contrast Ticks + Glowing Green Power LED!
        auto chin = juce::Rectangle<float>(cowlOuter.getX(), cowlOuter.getBottom() + 5.0f, cowlOuter.getWidth(), monOuter.getBottom() - cowlOuter.getBottom() - 9.0f);
        auto badge = chin.withWidth(220.0f).reduced(0.0f, 2.0f);
        g.setColour(juce::Colour(0xFF1A1C1A));
        g.fillRoundedRectangle(badge, 3.0f);
        g.setColour(juce::Colour(0xFF565A54));
        g.drawRoundedRectangle(badge, 3.0f, 1.0f);
        g.setColour(juce::Colour(0xFF36F268));
        g.setFont(juce::FontOptions(13.0f, juce::Font::bold));
        g.drawText("PAGE IIx", badge.reduced(8.0f, 0.0f), juce::Justification::centredLeft);
        g.setColour(juce::Colour(0xFFD6D2C5));
        g.setFont(juce::FontOptions(8.5f, juce::Font::bold));
        g.drawText("SERIES IIx  3D GREEN CRT", badge.reduced(8.0f, 0.0f), juce::Justification::centredRight);

        // Subtle Contrast / Brightness Recessed Monitor Trim Knobs on Chin Center
        g.setColour(juce::Colour(0xFF4C483F));
        g.setFont(juce::FontOptions(8.0f, juce::Font::bold));
        g.drawText("CONTRAST   /   P31 PHOSPHOR   /   LIGHT PEN READY", chin.withTrimmedLeft(230.0f).withTrimmedRight(95.0f), juce::Justification::centred);

        // Monitor Power Jewel LED (Glowing P31 Green!) + Power Rocker Switch on Right Chin
        auto pwrBox = chin.withLeft(chin.getRight() - 86.0f).reduced(2.0f, 3.0f);
        g.setColour(juce::Colour(0xFF232622));
        g.fillRoundedRectangle(pwrBox, 3.0f);
        drawDomeLed(g, pwrBox.getX() + 14.0f, pwrBox.getCentreY(), 4.2f, juce::Colour(0xFF36F268), true);
        g.setColour(juce::Colour(0xFFD6D2C5));
        g.setFont(juce::FontOptions(8.2f, juce::Font::bold));
        g.drawText("POWER ON", pwrBox.withTrimmedLeft(22.0f), juce::Justification::centredLeft);

        // 2. Sculpted 3D Fairlight Dual 8-Inch Floppy Mainframe Tower (Right 22.5%)
        auto tower = juce::Rectangle<float>(0.762f * fw, 0.022f * fh, 0.224f * fw, 0.956f * fh);
        g.setColour(juce::Colours::black.withAlpha(0.48f));
        g.fillRoundedRectangle(tower.translated(3.0f, 5.0f), 8.0f);
        juce::ColourGradient towerG(juce::Colour(0xFFDCD6C7), tower.getTopLeft(),
                                    juce::Colour(0xFF9F9888), tower.getBottomRight(), false);
        g.setGradientFill(towerG);
        g.fillRoundedRectangle(tower, 8.0f);
        g.setColour(juce::Colours::white.withAlpha(0.50f));
        g.drawRoundedRectangle(tower.reduced(0.8f), 8.0f, 1.3f);
        g.setColour(juce::Colour(0xFF5D584D));
        g.drawRoundedRectangle(tower, 8.0f, 1.3f);

        // Docked 3D Brushed-Aluminum Fairlight Light Pen clipped on the left edge of the tower!
        {
            float px = 0.752f * fw;
            float py = 0.18f * fh;
            float ph = 0.30f * fh;
            g.setColour(juce::Colours::black.withAlpha(0.45f));
            g.fillRoundedRectangle(px - 2.0f, py + 2.0f, 8.0f, ph, 3.0f);
            juce::ColourGradient penG(juce::Colour(0xFFE6E9EE), px - 3.0f, py, juce::Colour(0xFF5A5E66), px + 5.0f, py, false);
            g.setGradientFill(penG);
            g.fillRoundedRectangle(px - 3.0f, py, 7.5f, ph, 3.5f);
            // Glowing green optical light-pen tip at bottom!
            g.setColour(juce::Colour(0xFF36F268));
            g.fillEllipse(px - 1.8f, py + ph - 4.0f, 5.0f, 6.0f);
            // Coiled black light-pen cable curving down into the monitor housing
            juce::Path cord;
            cord.startNewSubPath(px + 0.8f, py + ph + 2.0f);
            cord.cubicTo(px + 0.8f, py + ph + 32.0f, px - 12.0f, py + ph + 44.0f, px - 4.0f, py + ph + 68.0f);
            g.setColour(juce::Colour(0xFF1D1F1D));
            g.strokePath(cord, juce::PathStrokeType(2.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }

        // Dual 8-Inch Floppy Disk Drives (DRIVE 0: SYSTEM IIx | DRIVE 1: VOICE LIB)
        auto drawFloppyDrive = [&](juce::Rectangle<float> r, const char* title, bool ledLit)
        {
            g.setColour(juce::Colour(0xFF222422));
            g.fillRoundedRectangle(r, 4.0f);
            g.setColour(juce::Colour(0xFF5C584F));
            g.drawRoundedRectangle(r, 4.0f, 1.1f);

            g.setColour(juce::Colour(0xFFC5C0B4));
            g.setFont(juce::FontOptions(8.2f, juce::Font::bold));
            g.drawText(title, r.withHeight(15.0f).reduced(6.0f, 1.0f), juce::Justification::centredLeft);
            drawDomeLed(g, r.getRight() - 12.0f, r.getY() + 8.5f, 3.3f, juce::Colour(0xFFFF3A30), ledLit);

            // Authentic wide 8-inch horizontal floppy slot + center thumb cutout + cream latch lever!
            float slotY = r.getY() + r.getHeight() * 0.56f;
            g.setColour(juce::Colour(0xFF070807));
            g.fillRoundedRectangle(r.getX() + 10.0f, slotY, r.getWidth() - 20.0f, 6.5f, 2.0f);
            // Center rectangular latch handle
            auto latch = juce::Rectangle<float>(r.getCentreX() - 18.0f, slotY - 4.0f, 36.0f, 14.5f);
            g.setColour(juce::Colour(0xFF3E403B));
            g.fillRoundedRectangle(latch, 2.5f);
            g.setColour(juce::Colour(0xFFD6D0C2));
            g.fillRoundedRectangle(latch.reduced(3.0f, 4.0f), 1.5f);
        };
        drawFloppyDrive({ 0.774f * fw, 0.044f * fh, 0.200f * fw, 0.130f * fh }, "DRIVE 0: CMI-OS IIx", true);
        drawFloppyDrive({ 0.774f * fw, 0.186f * fh, 0.200f * fw, 0.130f * fh }, "DRIVE 1: VOICE LIB",  false);

        // Clean recessed panel framing the 6 studio trimmers below the floppy drives
        auto trimBox = juce::Rectangle<float>(0.772f * fw, 0.332f * fh, 0.204f * fw, 0.502f * fh);
        drawSilkscreenSection(g, trimBox, "CMI IIx / SSM2045", juce::Colour(0xFF4B473F), juce::Colour(0xFF282B27), juce::Colour(0xFF36F268), true);
        return;
    }

    // Special Photorealistic 1987 Roland D-50 3D Matte-Black Ribbed Chassis + Memory Card + Blue Logo + Schematics!
    if (currentModel == Model_OracleV)
        oracle5LedBounds = { 0.440f * w, 0.630f * h, 0.078f * w, 0.115f * h };
    if (currentModel == Model_Helios8)
        helios8LcdBounds = { 0.472f * w, 0.746f * h, 0.170f * w, 0.172f * h };
    if (currentModel == Model_Aurelia106)
        juno60LedBounds = { 0.831f * w, 0.432f * h, 0.042f * w, 0.088f * h };
    if (currentModel == Model_Linear50)
    {
        const float fw = static_cast<float>(w);
        const float fh = static_cast<float>(h);

        // 1. Sculpted 3D Rear Sloped Ribbed Cooling Louver Ledge (iconic D-50 top silhouette!)
        auto topLedge = juce::Rectangle<float>(0.0f, 0.0f, fw, 0.112f * fh);
        juce::ColourGradient ledgeG(juce::Colour(0xFF2B2F37), 0.0f, 0.0f, juce::Colour(0xFF0C0E12), 0.0f, topLedge.getBottom(), false);
        g.setGradientFill(ledgeG);
        g.fillRect(topLedge);

        // 7 horizontal 3D machined ribbed cooling grooves with crisp specular top edges!
        for (int r = 0; r < 7; ++r)
        {
            float ry = 4.0f + static_cast<float>(r) * ((topLedge.getHeight() - 10.0f) / 7.0f);
            g.setColour(juce::Colours::black.withAlpha(0.75f));
            g.fillRect(10.0f, ry, fw - 20.0f, 2.2f);
            g.setColour(juce::Colours::white.withAlpha(0.11f));
            g.drawHorizontalLine(static_cast<int>(ry + 2.5f), 10.0f, fw - 10.0f);
        }
        // Sharp 3D chassis fold bevel separating top cooling ledge from angled main control panel!
        g.setColour(juce::Colours::white.withAlpha(0.18f));
        g.drawHorizontalLine(static_cast<int>(topLedge.getBottom()), 0.0f, fw);
        g.setColour(juce::Colours::black.withAlpha(0.85f));
        g.drawHorizontalLine(static_cast<int>(topLedge.getBottom()) + 1, 0.0f, fw);

        // 2. Iconic Protruding Silver-Grey "PN-LA50-00" RAM Memory Card in Top-Left Slot!
        {
            auto card = juce::Rectangle<float>(0.095f * fw, 2.0f, 0.072f * fw, topLedge.getHeight() - 3.0f);
            // Recessed slot dark shadow under card
            g.setColour(juce::Colours::black.withAlpha(0.85f));
            g.fillRoundedRectangle(card.getX() - 4.0f, topLedge.getBottom() - 4.0f, card.getWidth() + 8.0f, 7.0f, 2.0f);
            // Molded metallic grey RAM card body
            juce::ColourGradient cardG(juce::Colour(0xFFB5BBC2), card.getTopLeft(),
                                       juce::Colour(0xFF646A73), card.getBottomRight(), false);
            g.setGradientFill(cardG);
            g.fillRoundedRectangle(card, 3.0f);
            g.setColour(juce::Colours::white.withAlpha(0.45f));
            g.drawRoundedRectangle(card.reduced(0.8f), 2.5f, 1.0f);
            g.setColour(juce::Colour(0xFF1A1D22));
            g.drawRoundedRectangle(card, 3.0f, 1.1f);
            g.setFont(juce::FontOptions(7.6f, juce::Font::bold));
            g.drawText("PN-LA50-00", card.withHeight(card.getHeight() * 0.55f), juce::Justification::centred);
            g.setFont(juce::FontOptions(6.5f, juce::Font::bold));
            g.setColour(juce::Colour(0xFF282D35));
            g.drawText("RAM CARD", card.withTop(card.getCentreY()), juce::Justification::centred);
            g.setColour(juce::Colour(0xFF9EA8B5));
            g.setFont(juce::FontOptions(7.0f, juce::Font::bold));
            g.drawText("MEMORY CARD", juce::Rectangle<float>(card.getX() - 8.0f, topLedge.getBottom() + 3.0f, card.getWidth() + 16.0f, 10.0f), juce::Justification::centred);
        }

        // 3. Main Matte Powder-Coated Charcoal-Black Steel Angled Faceplate (tactile real Roland steel texture!)
        auto bodyRect = juce::Rectangle<float>(0.0f, topLedge.getBottom() + 2.0f, fw, fh - topLedge.getBottom() - 2.0f);
        renderPhotorealisticMetal(faceCache, bodyRect.toNearestInt(),
                                  juce::Colour(0xFF24272F), juce::Colour(0xFF14161C), false, 0.032f, 501u);
        drawRecessedPanelAO(g, bodyRect, 9.0f);

        // Iconic Horizontal Dark-Cyan Pinstripe Divider across the Upper Faceplate!
        g.setColour(juce::Colour(0xFF28B4F2).withAlpha(0.32f));
        g.drawHorizontalLine(static_cast<int>(0.542f * fh), 16.0f, fw - 16.0f);
        g.setColour(juce::Colours::black.withAlpha(0.65f));
        g.drawHorizontalLine(static_cast<int>(0.542f * fh) + 1, 16.0f, fw - 16.0f);

        // 4. Iconic 1987 Electric-Blue "LINEAR 50 / LINEAR SYNTHESIZER" Brand Plaque (Far Left!)
        {
            auto logoBox = juce::Rectangle<float>(0.018f * fw, 0.165f * fh, 0.145f * fw, 0.340f * fh);
            g.setColour(juce::Colour(0xFF28B4F2));
            g.setFont(juce::FontOptions(11.0f, juce::Font::bold));
            g.drawText("LARUS", logoBox.withHeight(18.0f), juce::Justification::centredLeft);

            // Bold Electric Cyan-Blue Gradient "L-50" Emblem with retro scanline glow!
            juce::ColourGradient logoG(juce::Colour(0xFF66DCFF), logoBox.getX(), logoBox.getY() + 18.0f,
                                       juce::Colour(0xFF1482D8), logoBox.getX(), logoBox.getY() + 62.0f, false);
            g.setGradientFill(logoG);
            g.setFont(juce::FontOptions(34.0f, juce::Font::bold));
            g.drawText("L-50", logoBox.withTop(logoBox.getY() + 14.0f).withHeight(44.0f), juce::Justification::centredLeft);

            g.setColour(juce::Colour(0xFF28B4F2).brighter(0.25f));
            g.fillRect(logoBox.getX(), logoBox.getY() + 60.0f, logoBox.getWidth() * 0.88f, 2.2f);
            g.setColour(juce::Colour(0xFFE6ECF2));
            g.setFont(juce::FontOptions(9.2f, juce::Font::bold));
            g.drawText("LINEAR SYNTHESIZER", logoBox.withTop(logoBox.getY() + 66.0f).withHeight(16.0f), juce::Justification::centredLeft);
            g.setColour(juce::Colour(0xFF8C97A6));
            g.setFont(juce::FontOptions(7.6f, juce::Font::bold));
            g.drawText("LA PCM + SYNTH + RING MOD", logoBox.withTop(logoBox.getY() + 83.0f).withHeight(14.0f), juce::Justification::centredLeft);
            g.drawText("8-VOICE DIGITAL WORKSTATION", logoBox.withTop(logoBox.getY() + 97.0f).withHeight(14.0f), juce::Justification::centredLeft);
        }

        // 5. Recessed Frame around Sleek Horizontal 40x2 Center LCD + Red EDIT Status LED + PCM Bank Rule!
        auto lcdFrame = juce::Rectangle<float>(0.274f * fw, 0.145f * fh, 0.328f * fw, 0.172f * fh);
        g.setColour(juce::Colour(0xFF0A0C0F));
        g.fillRoundedRectangle(lcdFrame.expanded(2.0f), 4.0f);
        g.setColour(juce::Colours::white.withAlpha(0.14f));
        g.drawRoundedRectangle(lcdFrame.expanded(2.0f), 4.0f, 1.0f);

        // Red EDIT indicator LED right next to LCD (just like the photo!)
        drawDomeLed(g, 0.262f * fw, 0.228f * fh, 3.6f, juce::Colour(0xFFFF3838), true);
        g.setColour(juce::Colour(0xFF9EA8B5));
        g.setFont(juce::FontOptions(6.8f, juce::Font::bold));
        g.drawText("EDIT", juce::Rectangle<float>(0.248f * fw, 0.248f * fh, 0.028f * fw, 12.0f), juce::Justification::centred);

        // White Silkscreen "PCM ATTACK / LOOP WAVEFORM BANK (1 - 8)" rule above the 2x4 PCM buttons
        g.setColour(juce::Colour(0xFFDCE4EE).withAlpha(0.75f));
        g.setFont(juce::FontOptions(7.6f, juce::Font::bold));
        g.drawText("PCM ATTACK / LOOP WAVEFORM BANK (1 - 8)",
                   juce::Rectangle<float>(0.278f * fw, 0.327f * fh, 0.322f * fw, 14.0f), juce::Justification::centred);

        // Lower section silkscreen frames
        drawSilkscreenSection(g, { 0.016f * fw, 0.554f * fh, 0.138f * fw, 0.298f * fh }, "LEVEL / PCM", juce::Colour(0xFF3E4652), juce::Colour(0xFF181B21), juce::Colour(0xFF28B4F2), true);
        drawSilkscreenSection(g, { 0.162f * fw, 0.554f * fh, 0.820f * fw, 0.298f * fh }, "LA SYNTHESIS EDIT (TVF / RING MOD / SYNTH WG / TVA)", juce::Colour(0xFF3E4652), juce::Colour(0xFF181B21), juce::Colour(0xFFE6ECF2), true);
        return;
    }

    // === DEDICATED 1988 KORG M1 MUSIC WORKSTATION PHOTOREALISTIC 3D HARDWARE CHASSIS (Model_MeridianM1) ===
    if (currentModel == Model_MeridianM1)
    {
        const float fw = static_cast<float>(w);
        const float fh = static_cast<float>(h);

        // 1. Sleek Curved Satin Matte-Black Anodized Aluminum / Charcoal Workstation Body (matches reference photo!)
        renderPhotorealisticMetal(faceCache, { 0, 0, w, h },
                                  juce::Colour(0xFF24272D), juce::Colour(0xFF131519), false, 0.026f, 881u);

        // Soft curved upper-bevel highlight catch-light (signature Korg M1 sculpted top shoulder!)
        juce::ColourGradient topBev(juce::Colours::white.withAlpha(0.14f), 0.0f, 0.0f,
                                    juce::Colours::transparentBlack, 0.0f, 18.0f, false);
        g.setGradientFill(topBev);
        g.fillRect(0.0f, 0.0f, fw, 18.0f);
        g.setColour(juce::Colours::black.withAlpha(0.75f));
        g.drawHorizontalLine(0, 0.0f, fw);

        // Subtle side shoulder darkening for realistic 3D workstation curvature
        juce::ColourGradient leftSh(juce::Colours::black.withAlpha(0.45f), 0.0f, 0.0f,
                                    juce::Colours::transparentBlack, 22.0f, 0.0f, false);
        g.setGradientFill(leftSh);
        g.fillRect(0.0f, 0.0f, 22.0f, fh);
        juce::ColourGradient rightSh(juce::Colours::transparentBlack, fw - 22.0f, 0.0f,
                                     juce::Colours::black.withAlpha(0.45f), fw, 0.0f, false);
        g.setGradientFill(rightSh);
        g.fillRect(fw - 22.0f, 0.0f, 22.0f, fh);

        // 2. Center Gloss-Black Recessed LCD & Value Console Housing (exact Korg M1 centerpiece!)
        auto centerBezel = juce::Rectangle<float>(0.294f * fw, 0.128f * fh, 0.358f * fw, 0.384f * fh);
        juce::ColourGradient bezG(juce::Colour(0xFF121418), centerBezel.getTopLeft(),
                                  juce::Colour(0xFF08090C), centerBezel.getBottomLeft(), false);
        g.setGradientFill(bezG);
        g.fillRoundedRectangle(centerBezel, 3.0f);
        g.setColour(juce::Colours::white.withAlpha(0.10f));
        g.drawRoundedRectangle(centerBezel.reduced(0.5f), 3.0f, 1.0f);
        g.setColour(juce::Colours::black.withAlpha(0.85f));
        g.drawRoundedRectangle(centerBezel.expanded(1.0f), 3.5f, 1.4f);

        // Subtle "CURSOR POSITION" white micro-silkscreen below A..H buttons (just like photo!)
        g.setColour(juce::Colour(0xFFB5BFC9).withAlpha(0.78f));
        g.setFont(juce::FontOptions(7.2f, juce::Font::bold));
        g.drawText("CURSOR POSITION   (A:PIANO  B:ORG2  C:UNIV  D:LORE  E:SLAP  F:FLUTE  G:STRG  H:BRAS)",
                   juce::Rectangle<float>(0.355f * fw, 0.484f * fh, 0.285f * fw, 12.0f), juce::Justification::centred);

        // 3. Top-Right Recessed Horizontal "PROG / SEQ DATA" PCM/ROM Card Slot!
        {
            auto slot = juce::Rectangle<float>(0.686f * fw, 0.068f * fh, 0.114f * fw, 0.036f * fh);
            g.setColour(juce::Colour(0xFFB4BEC8).withAlpha(0.78f));
            g.setFont(juce::FontOptions(7.0f, juce::Font::bold));
            g.drawText("PROG / SEQ DATA", slot.translated(0.0f, -12.0f).withHeight(11.0f), juce::Justification::centred);
            g.setColour(juce::Colour(0xFF050608));
            g.fillRoundedRectangle(slot, 2.0f);
            g.setColour(juce::Colour(0xFF424852));
            g.drawRoundedRectangle(slot.expanded(1.0f), 2.5f, 1.0f);
            g.setColour(juce::Colour(0xFF8C95A2).withAlpha(0.45f));
            g.drawHorizontalLine(static_cast<int>(slot.getBottom() + 1.0f), slot.getX(), slot.getRight());
        }

        // 4. Far-Right Iconic 1988 Korg M1 Silkscreen Branding + "MUSIC WORKSTATION" Sky-Blue & Silver Twin-Square Badge!
        {
            const float bx = 0.836f * fw;
            const float bw = 0.146f * fw;

            // Top-right crisp satin-silver "LARUS" mark (in the exact Korg corner position!)
            g.setColour(juce::Colour(0xFFC8D0DC));
            g.setFont(juce::FontOptions(13.5f, juce::Font::bold));
            g.drawText("LARUS", juce::Rectangle<float>(bx, 0.048f * fh, bw, 18.0f), juce::Justification::centredRight);

            // Bold iconic brushed-silver "M1" logotype hugging the MUSIC WORKSTATION pill just like the photo!
            juce::ColourGradient m1G(juce::Colour(0xFFF2F6FC), bx, 0.190f * fh,
                                     juce::Colour(0xFF9EA7B6), bx, 0.315f * fh, false);
            g.setGradientFill(m1G);
            g.setFont(juce::FontOptions(50.0f, juce::Font::bold));
            g.drawText("M1", juce::Rectangle<float>(bx, 0.188f * fh, bw, 0.132f * fh), juce::Justification::centredRight);

            // Iconic silver "MUSIC WORKSTATION" pill with signature Sky-Blue & Light-Silver twin squares!
            auto pill = juce::Rectangle<float>(bx + 0.008f * fw, 0.318f * fh, bw - 0.008f * fw, 0.056f * fh);
            g.setColour(juce::Colour(0xFFCBD2DC));
            g.fillRoundedRectangle(pill, 1.8f);
            // Twin signature M1 squares on right of pill (Sky-Blue + Pearl-Silver!)
            const float sqW = pill.getHeight() * 0.92f;
            auto sqRight = pill.withLeft(pill.getRight() - sqW * 2.05f).reduced(1.5f);
            auto sqBlue  = sqRight.removeFromLeft(sqRight.getWidth() * 0.5f);
            g.setColour(juce::Colour(0xFF6BA8E5));
            g.fillRect(sqBlue);
            g.setColour(juce::Colour(0xFFEBF0F6));
            g.fillRect(sqRight);
            g.setColour(juce::Colour(0xFF1A1D22));
            g.setFont(juce::FontOptions(7.8f, juce::Font::bold));
            g.drawText("MUSIC WORKSTATION", pill.withRight(sqBlue.getX() - 3.0f).reduced(3.0f, 0.0f), juce::Justification::centredLeft);

            // Authentic micro white-silver technical spec lines underneath badge!
            g.setColour(juce::Colour(0xFF9EA8B6));
            g.setFont(juce::FontOptions(7.2f, juce::Font::bold));
            g.drawText("AI SYNTHESIS SYSTEM",     juce::Rectangle<float>(bx, 0.390f * fh, bw, 11.0f), juce::Justification::centredRight);
            g.drawText("VARIABLE DIGITAL FILTER", juce::Rectangle<float>(bx, 0.416f * fh, bw, 11.0f), juce::Justification::centredRight);
            g.drawText("MULTI DIGITAL EFFECTOR",  juce::Rectangle<float>(bx, 0.442f * fh, bw, 11.0f), juce::Justification::centredRight);
            g.drawText("16-BIT PCM WORKSTATION",  juce::Rectangle<float>(bx, 0.468f * fh, bw, 11.0f), juce::Justification::centredRight);
        }

        // 5. Clean Recessed Satin-Black Lower AI Synthesis Parameter Deck
        auto editBox = juce::Rectangle<float>(0.016f * fw, 0.548f * fh, 0.968f * fw, 0.338f * fh);
        drawSilkscreenSection(g, editBox, "AI SYNTHESIS ENGINE  (OSC 1/2 DOUBLE  |  VDF 12dB DIGITAL FILTER  |  BURR-BROWN PCM54HP DAC  |  VDA)",
                              juce::Colour(0xFF3A404B), juce::Colour(0xFF14171C), juce::Colour(0xFFD6DEE8), true);

        // 6. Iconic Full-Width Embossed Horizontal Ribbed Molding Strip along Lower Front Bezel (signature Korg M1!)
        const float ribTop = 0.910f * fh;
        const float ribH   = 0.072f * fh;
        for (int r = 0; r < 5; ++r)
        {
            float ry = ribTop + static_cast<float>(r) * (ribH / 5.0f);
            g.setColour(juce::Colours::black.withAlpha(0.72f));
            g.fillRect(0.0f, ry, fw, 1.8f);
            g.setColour(juce::Colours::white.withAlpha(0.09f));
            g.drawHorizontalLine(static_cast<int>(ry + 2.0f), 0.0f, fw);
        }

        meridianM1LcdBounds = { 0.392f * fw, 0.160f * fh, 0.208f * fw, 0.228f * fh };
        return;
    }

    // === DEDICATED 1994 YAMAHA VL1 VIRTUAL ACOUSTIC 3D HARDWARE CABINET (Model_VirtuosoVL1) ===
    if (currentModel == Model_VirtuosoVL1)
    {
        const float fw = static_cast<float>(w);
        const float fh = static_cast<float>(h);

        // 1. Sculpted Champagne-Titanium / Warm Pewter Outer Aerospace Shell (exact VL1 photo color & sheen!)
        renderPhotorealisticMetal(faceCache, { 0, 0, w, h },
                                  juce::Colour(0xFFB4AA9C), juce::Colour(0xFF7D7468), false, 0.018f, 941u);

        // Soft sculpted 3D highlight along top curved shoulders & chamfered outer edges
        juce::ColourGradient topSheen(juce::Colours::white.withAlpha(0.28f), 0.0f, 0.0f,
                                      juce::Colours::transparentBlack, 0.0f, 22.0f, false);
        g.setGradientFill(topSheen);
        g.fillRect(0.0f, 0.0f, fw, 22.0f);
        juce::ColourGradient botShade(juce::Colours::transparentBlack, 0.0f, fh - 16.0f,
                                      juce::Colours::black.withAlpha(0.32f), 0.0f, fh, false);
        g.setGradientFill(botShade);
        g.fillRect(0.0f, fh - 16.0f, fw, 16.0f);

        // 2. Top Rear Dark Burl-Walnut Jack Trim Strip (exact VL1 rear rail!)
        auto rearWood = juce::Rectangle<float>(0.174f * fw, 0.0f, 0.732f * fw, 0.056f * fh);
        renderPhotorealisticWood(faceCache, rearWood.toNearestInt(),
                                 juce::Colour(0xFF5D2D19), juce::Colour(0xFF39180B), juce::Colour(0xFF1E0B05), false, 947u);
        g.setColour(juce::Colour(0xFFD6C8B8).withAlpha(0.75f));
        g.setFont(juce::FontOptions(6.6f, juce::Font::bold));
        g.drawText("OUTPUT       FOOT CONTROLLER       FOOT SWITCH       MIDI IN / OUT / THRU                                      POWER",
                   rearWood.reduced(14.0f, 2.0f), juce::Justification::centredLeft);

        // Sculpted metallic divider seam separating champagne upper deck from burl-walnut main panel
        const float woodTopY = 0.145f * fh;
        g.setColour(juce::Colours::black.withAlpha(0.55f));
        g.drawHorizontalLine(static_cast<int>(rearWood.getBottom()), 0.174f * fw, 0.906f * fw);
        g.drawVerticalLine(static_cast<int>(0.174f * fw), 0.0f, fh);
        g.drawVerticalLine(static_cast<int>(0.906f * fw), 0.0f, fh);
        g.setColour(juce::Colours::white.withAlpha(0.28f));
        g.drawVerticalLine(static_cast<int>(0.174f * fw) - 1, 0.0f, fh);
        g.drawVerticalLine(static_cast<int>(0.906f * fw) + 1, 0.0f, fh);

        // 3. Center Deep Gloss-Lacquered Dark Burl-Walnut / Rosewood Control Console Inset!
        auto woodDeck = juce::Rectangle<float>(0.175f * fw, woodTopY, 0.730f * fw, fh - woodTopY - 8.0f);
        renderPhotorealisticWood(faceCache, woodDeck.toNearestInt(),
                                 juce::Colour(0xFF63301A), juce::Colour(0xFF3B190B), juce::Colour(0xFF1B0904), false, 953u);
        // Gloss piano-lacquer top sheen across dark burl wood (signature Yamaha VL1 luxury finish!)
        juce::ColourGradient lacqG(juce::Colour(0xFFFFE5CC).withAlpha(0.11f), woodDeck.getX(), woodDeck.getY(),
                                   juce::Colours::transparentBlack, woodDeck.getX(), woodDeck.getY() + woodDeck.getHeight() * 0.42f, false);
        g.setGradientFill(lacqG);
        g.fillRect(woodDeck);
        drawRecessedPanelAO(g, woodDeck, 9.0f);
        g.setColour(juce::Colours::black.withAlpha(0.75f));
        g.drawRect(woodDeck, 1.3f);

        // 4. Far-Left Champagne Metallic Wing: Engraved Brand Plaque ("VIRTUOSO / Virtual Acoustic Synthesizer / VL1")
        {
            auto brand = juce::Rectangle<float>(0.014f * fw, 0.165f * fh, 0.148f * fw, 0.210f * fh);
            g.setColour(juce::Colour(0xFF2B2723));
            g.setFont(juce::FontOptions(17.5f, juce::Font::bold));
            g.drawText("VIRTUOSO", brand.withHeight(24.0f), juce::Justification::centred);
            g.setFont(juce::FontOptions(8.4f, juce::Font::italic));
            g.setColour(juce::Colour(0xFF3C3630));
            g.drawText("Virtual Acoustic Synthesizer", brand.translated(0.0f, 22.0f).withHeight(14.0f), juce::Justification::centred);
            g.setFont(juce::FontOptions(20.0f, juce::Font::bold));
            g.setColour(juce::Colour(0xFF231F1B));
            g.drawText("VL1", brand.translated(0.0f, 36.0f).withHeight(24.0f), juce::Justification::centred);

            // Crisp dark-engraved OCTAVE / DOWN / UP legend on the champagne titanium wing!
            g.setFont(juce::FontOptions(6.8f, juce::Font::bold));
            g.setColour(juce::Colour(0xFF28231E));
            g.drawText("OCTAVE", juce::Rectangle<float>(0.026f * fw, 0.392f * fh, 0.120f * fw, 10.0f), juce::Justification::centred);
            g.setFont(juce::FontOptions(6.2f, juce::Font::bold));
            g.drawText("DOWN", juce::Rectangle<float>(0.026f * fw, 0.412f * fh, 0.056f * fw, 10.0f), juce::Justification::centred);
            g.drawText("UP",   juce::Rectangle<float>(0.090f * fw, 0.412f * fh, 0.056f * fw, 10.0f), juce::Justification::centred);
        }

        // 5. Recessed Gloss-Black Graphic LCD Bezel Frame (Center)
        auto lcdFrame = juce::Rectangle<float>(0.350f * fw, 0.212f * fh, 0.236f * fw, 0.252f * fh);
        g.setColour(juce::Colour(0xFF0A0909));
        g.fillRoundedRectangle(lcdFrame, 3.5f);
        g.setColour(juce::Colours::white.withAlpha(0.14f));
        g.drawRoundedRectangle(lcdFrame, 3.5f, 1.0f);

        // 6. Signature Yamaha VL1 Purple-Lilac Silkscreen Brackets under Right 3x8 Matrix!
        const juce::Colour vlPurpLine(0xFFA66CE8);
        auto drawPurpleBracket = [&](float x1, float x2, float y, const juce::String& title)
        {
            g.setColour(vlPurpLine.withAlpha(0.82f));
            g.drawHorizontalLine(static_cast<int>(y), x1, x2);
            g.drawVerticalLine(static_cast<int>(x1), y - 4.0f, y);
            g.drawVerticalLine(static_cast<int>(x2), y - 4.0f, y);
            g.setFont(juce::FontOptions(6.2f, juce::Font::bold));
            g.drawText(title, juce::Rectangle<float>(x1, y + 1.5f, x2 - x1, 10.0f), juce::Justification::centred);
        };
        drawPurpleBracket(0.688f * fw, 0.890f * fw, 0.285f * fh, "VIRTUAL ACOUSTIC VOICE SELECT (1 - 8)");
        drawPurpleBracket(0.688f * fw, 0.786f * fw, 0.398f * fh, "ELEMENT ON/OFF");
        drawPurpleBracket(0.790f * fw, 0.890f * fw, 0.398f * fh, "EFFECT ON/OFF");
        drawPurpleBracket(0.688f * fw, 0.890f * fw, 0.520f * fh, "PHYSICAL MODIFIER ON/OFF");

        // Subtle lower physical-modifier section divider inside burl walnut
        auto modBox = juce::Rectangle<float>(0.186f * fw, 0.580f * fh, 0.708f * fw, 0.352f * fh);
        drawSilkscreenSection(g, modBox, "VIRTUAL ACOUSTIC WAVEGUIDE MODIFIERS  (GROWL  |  BREATH AIR  |  BORE DAMP  |  THROAT FORMANT  |  SCREAM)",
                              juce::Colour(0xFF7D4B32).withAlpha(0.65f), juce::Colour(0xFF1A0B05).withAlpha(0.75f), juce::Colour(0xFFF0D4A8), true);

        virtuosoVL1LcdBounds = { 0.356f * fw, 0.220f * fh, 0.224f * fw, 0.236f * fh };
        return;
    }

    // === DEDICATED 1973 MOOG SYSTEM 55 TWO-TIER AMERICAN WALNUT MODULAR CABINET (Model_Colossus55) ===
    if (currentModel == Model_Colossus55)
    {
        const float fw = static_cast<float>(w);
        const float fh = static_cast<float>(h);

        // 1. Photorealistic 1973 Hand-Oiled Golden American Walnut Modular Cabinetry (exact photo wood tone & stepped 2-tier frame!)
        const juce::Colour walHi (0xFFA06E3C);
        const juce::Colour walMid(0xFF734822);
        const juce::Colour walLo (0xFF3E240E);
        const int cheekW  = std::max(14, static_cast<int>(fw * 0.015f));
        const int topH    = std::max(12, static_cast<int>(fh * 0.032f));
        const int midY    = static_cast<int>(fh * 0.478f);
        const int midH    = std::max(14, static_cast<int>(fh * 0.042f));
        const int botY    = static_cast<int>(fh * 0.958f);

        renderPhotorealisticWood(faceCache, { 0, 0, w, topH },         walHi, walMid, walLo, false, 551u);
        renderPhotorealisticWood(faceCache, { 0, midY, w, midH },      walHi, walMid, walLo, false, 557u);
        renderPhotorealisticWood(faceCache, { 0, botY, w, h - botY },  walHi, walMid, walLo, false, 563u);
        renderPhotorealisticWood(faceCache, { 0, 0, cheekW, h },       walHi, walMid, walLo, true,  569u);
        renderPhotorealisticWood(faceCache, { w - cheekW, 0, cheekW, h }, walHi, walMid, walLo, true, 577u);

        // Stepped 3D shadow cast by upper walnut cabinet overhanging lower cabinet (iconic System 55 silhouette!)
        juce::ColourGradient midShadow(juce::Colours::black.withAlpha(0.75f), 0.0f, static_cast<float>(midY + midH),
                                       juce::Colours::transparentBlack,       0.0f, static_cast<float>(midY + midH + 10), false);
        g.setGradientFill(midShadow);
        g.fillRect(static_cast<float>(cheekW), static_cast<float>(midY + midH), fw - 2.0f * static_cast<float>(cheekW), 10.0f);
        g.setColour(juce::Colour(0xFFE0B482).withAlpha(0.32f));
        g.drawHorizontalLine(midY + 1, static_cast<float>(cheekW), fw - static_cast<float>(cheekW));
        g.drawHorizontalLine(botY + 1, static_cast<float>(cheekW), fw - static_cast<float>(cheekW));

        // 2. Matte Anodized Satin-Black Moog Modular Panel Bays (Top Tier & Bottom Tier)
        auto topBay = juce::Rectangle<float>(static_cast<float>(cheekW), static_cast<float>(topH),
                                             fw - 2.0f * static_cast<float>(cheekW), static_cast<float>(midY - topH));
        auto botBay = juce::Rectangle<float>(static_cast<float>(cheekW), static_cast<float>(midY + midH),
                                             fw - 2.0f * static_cast<float>(cheekW), static_cast<float>(botY - (midY + midH)));
        renderPhotorealisticMetal(faceCache, topBay.toNearestInt(), juce::Colour(0xFF1F2126), juce::Colour(0xFF101215), false, 0.020f, 587u);
        renderPhotorealisticMetal(faceCache, botBay.toNearestInt(), juce::Colour(0xFF1E2025), juce::Colour(0xFF0E1013), false, 0.020f, 593u);
        drawRecessedPanelAO(g, topBay, 7.0f);
        drawRecessedPanelAO(g, botBay, 7.0f);

        // Brushed Aluminum Horizontal Mounting Rails + Slotted Rack Screws at top & bottom of both tiers!
        auto drawRackRail = [&](float yPos)
        {
            g.setColour(juce::Colour(0xFF8C929C).withAlpha(0.55f));
            g.fillRect(static_cast<float>(cheekW), yPos, fw - 2.0f * static_cast<float>(cheekW), 2.5f);
            for (int i = 1; i <= 11; ++i)
            {
                float sx = static_cast<float>(cheekW) + (fw - 2.0f * static_cast<float>(cheekW)) * (static_cast<float>(i) / 12.0f);
                drawScrew(sx, yPos + 5.0f);
            }
        };
        drawRackRail(topBay.getY() + 1.0f);
        drawRackRail(botBay.getY() + 1.0f);

        // 3. Crisp White Silkscreen Vertical Moog Module Dividers & Classic Module Titles + Bottom Model Numbers!
        auto drawMoogModuleFrame = [&](float rx0, float rx1, juce::Rectangle<float> bay,
                                       const juce::String& topTitle, const juce::String& botCode, bool drawJacks)
        {
            const float x0 = rx0 * fw;
            const float x1 = rx1 * fw;
            const float mw = x1 - x0;
            g.setColour(juce::Colour(0xFFE8E4DC).withAlpha(0.70f));
            g.drawVerticalLine(static_cast<int>(x0), bay.getY() + 6.0f, bay.getBottom() - 6.0f);
            g.drawVerticalLine(static_cast<int>(x1), bay.getY() + 6.0f, bay.getBottom() - 6.0f);

            // Top silkscreen header
            g.setColour(juce::Colour(0xFFF0ECE4).withAlpha(0.92f));
            g.setFont(juce::FontOptions(7.2f, juce::Font::bold));
            g.drawText(topTitle, juce::Rectangle<float>(x0 + 3.0f, bay.getY() + 9.0f, mw - 6.0f, 11.0f), juce::Justification::centred);
            g.setColour(juce::Colour(0xFFE8E4DC).withAlpha(0.28f));
            g.drawHorizontalLine(static_cast<int>(bay.getY() + 21.0f), x0 + 6.0f, x1 - 6.0f);

            // Bottom classic Moog module code ("COLOSSUS 904A" etc.) + 1/4" nickel/gold jacks cleanly below all knob labels!
            g.setColour(juce::Colour(0xFFD6D0C4).withAlpha(0.75f));
            g.setFont(juce::FontOptions(6.2f, juce::Font::bold));
            g.drawText(botCode, juce::Rectangle<float>(x0 + 3.0f, bay.getBottom() - 10.5f, mw - 6.0f, 9.0f), juce::Justification::centred);

            if (drawJacks)
            {
                const int nJacks = std::max(2, std::min(4, static_cast<int>(mw / 44.0f)));
                for (int j = 0; j < nJacks; ++j)
                {
                    const float jx = x0 + mw * (static_cast<float>(j + 1) / static_cast<float>(nJacks + 1));
                    const float jy = bay.getBottom() - 15.5f;
                    ArturiaHardwareSprites::drawPatchJack(g, jx, jy, 4.8f, true);
                }
            }
        };

        // Top Tier Module Frames (exact left-to-right order of Moog System 55 photo!)
        drawMoogModuleFrame(0.020f, 0.254f, topBay, "914 FIXED FILTER BANK (125Hz - 5.6kHz)", "COLOSSUS 914", false);
        drawMoogModuleFrame(0.256f, 0.400f, topBay, "904A LOW PASS FILTER",                   "COLOSSUS 904A", true);
        drawMoogModuleFrame(0.402f, 0.564f, topBay, "904C COUPLER / 904B HPF",                "COLOSSUS 904B/C", true);
        drawMoogModuleFrame(0.566f, 0.654f, topBay, "902 VCA",                                "COLOSSUS 902", true);
        drawMoogModuleFrame(0.656f, 0.818f, topBay, "911 ENVELOPE GEN 1 (VCA)",               "COLOSSUS 911", true);
        drawMoogModuleFrame(0.820f, 0.980f, topBay, "911 ENVELOPE GEN 2 (VCF)",               "COLOSSUS 911", true);

        // Bottom Tier Module Frames (exact left-to-right order of Moog System 55 photo!)
        drawMoogModuleFrame(0.020f, 0.092f, botBay, "921A DRV",                               "921A", true);
        drawMoogModuleFrame(0.094f, 0.400f, botBay, "921B TRIPLE OSCILLATOR BANK (VCO 1-3)",  "COLOSSUS 921B x3", true);
        drawMoogModuleFrame(0.402f, 0.580f, botBay, "CP3A DISCRETE MIXER",                    "COLOSSUS CP3A", true);
        drawMoogModuleFrame(0.582f, 0.980f, botBay, "960 SEQUENTIAL CONTROLLER  (8-STAGE ANALOG CV)", "COLOSSUS 960", false);

        // 4. Subtle Realistic Draped Modular Patch Cords along the Walnut Mid-Deck Rail (connects 921B -> CP3A -> 904A -> 914 without obstructing controls!)
        auto drawPatchCord = [&](float x1, float y1, float x2, float y2, float sag, juce::Colour col)
        {
            juce::Path p;
            p.startNewSubPath(x1, y1);
            p.quadraticTo(0.5f * (x1 + x2), std::max(y1, y2) + sag, x2, y2);
            g.setColour(juce::Colours::black.withAlpha(0.45f));
            g.strokePath(p, juce::PathStrokeType(3.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded), juce::AffineTransform::translation(1.5f, 2.5f));
            g.setColour(col.withAlpha(0.72f));
            g.strokePath(p, juce::PathStrokeType(2.4f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            g.setColour(juce::Colours::white.withAlpha(0.24f));
            g.strokePath(p, juce::PathStrokeType(0.8f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded), juce::AffineTransform::translation(0.0f, -0.7f));
        };
        const float jackTopY = topBay.getBottom() - 15.5f;
        const float jackBotY = botBay.getBottom() - 15.5f;
        drawPatchCord(0.300f * fw, jackTopY, 0.440f * fw, jackTopY, 14.0f, juce::Colour(0xFFD64538)); // 904A -> 904C/B
        drawPatchCord(0.520f * fw, jackTopY, 0.608f * fw, jackTopY, 12.0f, juce::Colour(0xFFE6B645)); // 904C -> 902 VCA
        drawPatchCord(0.240f * fw, jackBotY, 0.448f * fw, jackBotY, 10.0f, juce::Colour(0xFF3E8EE0)); // 921B -> CP3A Mixer

        // 5. Center Walnut Stepped Badge Plaque ("COLOSSUS SYSTEM 55 MODULAR SYNTHESIZER") — pure ASCII!
        g.setColour(juce::Colour(0xFFF6E8D0).withAlpha(0.88f));
        g.setFont(juce::FontOptions(8.2f, juce::Font::bold));
        g.drawText("COLOSSUS SYSTEM 55   |   914 FIXED FILTER BANK   /   904A/B/C LADDER   /   921A/B VCO   /   CP3A MIXER   /   960 SEQUENCER",
                   juce::Rectangle<float>(static_cast<float>(cheekW), static_cast<float>(midY),
                                          fw - 2.0f * static_cast<float>(cheekW), static_cast<float>(midH)),
                   juce::Justification::centred);

        colossus914Bounds = { 0.025f * fw, 0.072f * fh, 0.224f * fw, 0.178f * fh };
        colossus960Bounds = { 0.588f * fw, 0.562f * fh, 0.386f * fw, 0.244f * fh };
        return;
    }

    // === DEDICATED 1982 PPG WAVE 2.2 COBALT-BLUE STEEL HYBRID HARDWARE CABINET (Model_Cobalt22) ===
    if (currentModel == Model_Cobalt22)
    {
        const float fw = static_cast<float>(w);
        const float fh = static_cast<float>(h);

        // 1. Matte-Black Folded German Steel Outer Chassis (Top Rear Overhang Deck + Angled Steel Side Cheeks!)
        renderPhotorealisticMetal(faceCache, { 0, 0, w, h },
                                  juce::Colour(0xFF202228), juce::Colour(0xFF0C0D10), false, 0.024f, 821u);

        const int cheekW = std::max(14, static_cast<int>(fw * 0.015f));
        const int topDeckH = std::max(28, static_cast<int>(fh * 0.098f));
        const int botLipH  = std::max(10, static_cast<int>(fh * 0.030f));

        // Subtle overhead specular catchlight along the matte-black angled top steel hood!
        juce::ColourGradient hoodSheen(juce::Colours::white.withAlpha(0.16f), 0.0f, 0.0f,
                                       juce::Colours::transparentBlack, 0.0f, static_cast<float>(topDeckH) * 0.55f, false);
        g.setGradientFill(hoodSheen);
        g.fillRect(0.0f, 0.0f, fw, static_cast<float>(topDeckH) * 0.55f);
        g.setColour(juce::Colours::white.withAlpha(0.18f));
        g.drawHorizontalLine(topDeckH - 1, static_cast<float>(cheekW), fw - static_cast<float>(cheekW));

        // 2. Iconic 1982 Electric German Cobalt-Blue Powder-Coated Main Control Panel!
        auto bluePanel = juce::Rectangle<float>(static_cast<float>(cheekW), static_cast<float>(topDeckH),
                                                fw - 2.0f * static_cast<float>(cheekW), fh - static_cast<float>(topDeckH + botLipH));
        renderPhotorealisticMetal(faceCache, bluePanel.toNearestInt(),
                                  juce::Colour(0xFF184EB8), juce::Colour(0xFF0B2A76), false, 0.020f, 829u);
        drawRecessedPanelAO(g, bluePanel, 10.0f);

        // 4 Corner Steel Mounting Screws on the Cobalt-Blue Panel
        drawScrew(bluePanel.getX() + 9.0f, bluePanel.getY() + 9.0f);
        drawScrew(bluePanel.getRight() - 9.0f, bluePanel.getY() + 9.0f);
        drawScrew(bluePanel.getX() + 9.0f, bluePanel.getBottom() - 9.0f);
        drawScrew(bluePanel.getRight() - 9.0f, bluePanel.getBottom() - 9.0f);

        // 3. Authentic 1982 PPG Crisp White Architectural Silkscreen Framing & Zone Titles!
        const juce::Colour lineW = juce::Colour(0xFFF4F8FF).withAlpha(0.86f);
        auto analogBox  = juce::Rectangle<float>(0.022f * fw, 0.122f * fh, 0.506f * fw, 0.818f * fh);
        auto digitalBox = juce::Rectangle<float>(0.532f * fw, 0.122f * fh, 0.446f * fw, 0.818f * fh);

        g.setColour(lineW);
        g.drawRoundedRectangle(analogBox, 2.0f, 1.3f);
        g.drawRoundedRectangle(digitalBox, 2.0f, 1.3f);

        // Top section headers breaking the white border line (exact PPG Wave 2.2 typography!)
        auto drawPpgHeader = [&](float cx, float y, float tw, const juce::String& title)
        {
            auto hr = juce::Rectangle<float>(cx - tw * 0.5f, y - 6.0f, tw, 12.0f);
            g.setColour(juce::Colour(0xFF1342A0));
            g.fillRect(hr);
            g.setColour(juce::Colours::white);
            g.setFont(juce::FontOptions(8.4f, juce::Font::bold));
            g.drawText(title, hr, juce::Justification::centred);
        };
        drawPpgHeader(analogBox.getCentreX(), analogBox.getY(), 255.0f, "MULTIPLE FUNCTION ANALOG CONTROL PANEL");
        drawPpgHeader(digitalBox.getCentreX(), digitalBox.getY(), 255.0f, "MULTIPLE FUNCTION DIGITAL CONTROL PANEL");

        // Internal Analog Panel Sub-Row Dividers (OSCILLATORS / SSM2044 FILTER / ENVELOPES)
        g.setColour(lineW.withAlpha(0.32f));
        g.drawHorizontalLine(static_cast<int>(0.412f * fh), analogBox.getX() + 6.0f, analogBox.getRight() - 6.0f);
        g.drawHorizontalLine(static_cast<int>(0.668f * fh), analogBox.getX() + 6.0f, analogBox.getRight() - 6.0f);
        g.setColour(juce::Colour(0xFFD8EAFF).withAlpha(0.86f));
        g.setFont(juce::FontOptions(6.8f, juce::Font::bold));
        g.drawText("WAVETABLE OSCILLATORS (8-BIT / 64-WAVE)", juce::Rectangle<float>(analogBox.getX() + 10.0f, 0.145f * fh, 260.0f, 10.0f), juce::Justification::centredLeft);
        g.drawText("ANALOG SSM2044 24dB FILTER & MODIFIERS",  juce::Rectangle<float>(analogBox.getX() + 10.0f, 0.415f * fh, 260.0f, 10.0f), juce::Justification::centredLeft);
        g.drawText("VCF / VCA ENVELOPE GENERATORS",           juce::Rectangle<float>(analogBox.getX() + 10.0f, 0.671f * fh, 260.0f, 10.0f), juce::Justification::centredLeft);

        // 4. Center Digital Panel Reference Silkscreen Tables + Recessed Gloss-Black LCD Bezel (matching photo!)
        g.setColour(juce::Colour(0xFFE6F0FF).withAlpha(0.82f));
        g.setFont(juce::FontOptions(6.3f, juce::Font::bold));
        g.drawText("KEYBOARD MODES          SEQUENCE MODES", juce::Rectangle<float>(0.542f * fw, 0.155f * fh, 0.192f * fw, 10.0f), juce::Justification::centredLeft);
        g.setFont(juce::FontOptions(5.7f, juce::Font::plain));
        g.drawMultiLineText("0 POLY   1 DUAL\n2 SPLIT  3 QUAD", static_cast<int>(0.542f * fw), static_cast<int>(0.184f * fh), 90);
        g.drawMultiLineText("WT 00-07  64-WAVE\n8-BIT DAC  SSM2044", static_cast<int>(0.638f * fw), static_cast<int>(0.184f * fh), 115);

        auto lcdFrame = juce::Rectangle<float>(0.540f * fw, 0.258f * fh, 0.194f * fw, 0.340f * fh);
        g.setColour(juce::Colour(0xFF070B14));
        g.fillRoundedRectangle(lcdFrame, 3.0f);
        g.setColour(juce::Colours::white.withAlpha(0.24f));
        g.drawRoundedRectangle(lcdFrame, 3.0f, 1.1f);

        // Digital Parameter List Legend below LCD (iconic PPG Wave 2.2 silkscreen!)
        g.setColour(juce::Colour(0xFFE6F0FF).withAlpha(0.84f));
        g.setFont(juce::FontOptions(6.4f, juce::Font::bold));
        g.drawText("DIGITAL PARAMETER LIST (WT 00 - 07)", juce::Rectangle<float>(0.540f * fw, 0.625f * fh, 0.194f * fw, 11.0f), juce::Justification::centredLeft);
        g.setFont(juce::FontOptions(5.9f, juce::Font::plain));
        g.drawMultiLineText("1: RES SWEEP   5: PPG STR\n2: GLASS CHR   6: DIG ORG\n3: METAL BEL   7: SLAP CLV\n4: ANLG BRS    8: FORM VOX",
                            static_cast<int>(0.542f * fw), static_cast<int>(0.662f * fh), 210);

        // 5. Right White-Bordered Keypad Frame + DISPLAY-SELECT Frame + Iconic White Retro "COBALT wave 2.2" Logo Strip!
        g.setColour(lineW.withAlpha(0.85f));
        g.drawRoundedRectangle(juce::Rectangle<float>(0.738f * fw, 0.222f * fh, 0.114f * fw, 0.502f * fh), 2.0f, 1.15f);
        g.drawRoundedRectangle(juce::Rectangle<float>(0.854f * fw, 0.330f * fh, 0.120f * fw, 0.270f * fh), 2.0f, 1.15f);
        g.setFont(juce::FontOptions(6.5f, juce::Font::bold));
        g.drawText("WAVETABLE / DATA", juce::Rectangle<float>(0.738f * fw, 0.200f * fh, 0.114f * fw, 12.0f), juce::Justification::centred);
        g.drawText("DISPLAY - SELECT", juce::Rectangle<float>(0.854f * fw, 0.308f * fh, 0.120f * fw, 12.0f), juce::Justification::centred);

        // Signature PPG Retro Lower-Right White Block Badge ("COBALT wave 2.2")!
        auto badgeR = juce::Rectangle<float>(0.738f * fw, 0.752f * fh, 0.236f * fw, 0.165f * fh);
        g.setColour(juce::Colour(0xFF0A2464).withAlpha(0.75f));
        g.fillRoundedRectangle(badgeR, 2.5f);
        g.setColour(juce::Colours::white.withAlpha(0.90f));
        g.drawRoundedRectangle(badgeR, 2.5f, 1.5f);
        g.setFont(juce::FontOptions(20.0f, juce::Font::bold));
        g.drawText("COBALT", badgeR.reduced(8.0f, 6.0f).removeFromTop(24.0f), juce::Justification::centredLeft);
        g.setColour(juce::Colour(0xFF7AD8FF));
        g.setFont(juce::FontOptions(17.5f, juce::Font::bold | juce::Font::italic));
        g.drawText("wave 2.2", badgeR.reduced(8.0f, 6.0f).removeFromTop(24.0f), juce::Justification::centredRight);
        g.setColour(juce::Colour(0xFFD6E6FF).withAlpha(0.85f));
        g.setFont(juce::FontOptions(6.8f, juce::Font::bold));
        g.drawText("8-VOICE 8-BIT WAVETABLE / ANALOG SSM2044 HYBRID", badgeR.reduced(8.0f, 5.0f).removeFromBottom(14.0f), juce::Justification::centred);

        cobalt22LcdBounds = { 0.546f * fw, 0.268f * fh, 0.182f * fw, 0.320f * fh };
        return;
    }

    // === DEDICATED SEQUENTIAL PROPHET-5 (Rev 4) 3D PHOTOREALISTIC HARDWARE CABINET (Model_OracleV) ===
    if (currentModel == Model_OracleV)
    {
        const float fw = static_cast<float>(w);
        const float fh = static_cast<float>(h);

        // 1. Photorealistic Oiled American Black Walnut Cabinet (Domain-Warped Cathedral Grain + Real Open Wood Pores!)
        const juce::Colour walHi(0xFF8C5B3A);
        const juce::Colour walMid(0xFF623B22);
        const juce::Colour walLo(0xFF3A1F10);
        const int cheekW   = 15;
        const int topWoodH = 11;
        const int apronY   = static_cast<int>(fh * 0.840f);

        renderPhotorealisticWood(faceCache, { 0, 0, w, topWoodH }, walHi, walMid, walLo, false, 101u);
        renderPhotorealisticWood(faceCache, { 0, apronY, w, h - apronY }, walHi, walMid, walLo, false, 109u);
        renderPhotorealisticWood(faceCache, { 0, 0, cheekW, h }, walHi, walMid, walLo, true, 117u);
        renderPhotorealisticWood(faceCache, { w - cheekW, 0, cheekW, h }, walHi, walMid, walLo, true, 127u);

        // Realistic mitered/butt cabinet joinery seams + soft shadow under metal panel onto walnut apron
        drawWoodJoinerySeam(g, static_cast<float>(cheekW), static_cast<float>(apronY), fh);
        drawWoodJoinerySeam(g, fw - static_cast<float>(cheekW) - 1.0f, static_cast<float>(apronY), fh);
        juce::ColourGradient apronSh(juce::Colours::black.withAlpha(0.68f), 0.0f, static_cast<float>(apronY),
                                     juce::Colours::transparentBlack, 0.0f, static_cast<float>(apronY) + 10.0f, false);
        g.setGradientFill(apronSh);
        g.fillRect(static_cast<float>(cheekW), static_cast<float>(apronY), fw - 2.0f * static_cast<float>(cheekW), 10.0f);
        g.setColour(juce::Colour(0xFFC89B74).withAlpha(0.24f));
        g.drawHorizontalLine(apronY + 1, static_cast<float>(cheekW), fw - static_cast<float>(cheekW));

        // 2. Recessed Matte Powder-Coated Charcoal Steel Control Faceplate + Feathered Cabinet AO Shadow!
        auto panel = juce::Rectangle<float>(static_cast<float>(cheekW), static_cast<float>(topWoodH),
                                            fw - 2.0f * static_cast<float>(cheekW), static_cast<float>(apronY - topWoodH));
        renderPhotorealisticMetal(faceCache, panel.toNearestInt(),
                                  juce::Colour(0xFF23262C), juce::Colour(0xFF16181D), false, 0.036f, 201u);
        drawRecessedPanelAO(g, panel, 11.0f);

        // 3. Authentic Sequential Prophet-5 Crisp Rounded White-Silkscreen Module Outlines (Screen-Printed ONTO Textured Steel!)
        auto drawProphetBox = [&](float rx, float ry, float rw, float rh, const char* title)
        {
            auto r = juce::Rectangle<float>(rx * fw, ry * fh, rw * fw, rh * fh);
            const juce::Colour lineCol(0xFFDCE2EB);
            g.setColour(lineCol.withAlpha(0.68f));
            g.drawRoundedRectangle(r, 4.5f, 0.95f);

            g.setFont(juce::FontOptions(8.1f, juce::Font::bold));
            const float tw = static_cast<float>(title ? std::strlen(title) : 0) * 5.6f + 12.0f;
            auto titleRect = juce::Rectangle<float>(r.getCentreX() - tw * 0.5f, r.getY() - 5.5f, tw, 11.0f);
            g.setColour(juce::Colour(0xFF1D1F24).withAlpha(0.92f));
            g.fillRect(titleRect);
            g.setColour(lineCol.withAlpha(0.92f));
            g.drawText(title, titleRect, juce::Justification::centred, false);
        };

        // Exact photo-faithful white-outlined module grid!
        drawProphetBox(0.020f, 0.040f, 0.199f, 0.244f, "POLY-MOD");
        drawProphetBox(0.020f, 0.308f, 0.199f, 0.244f, "LFO");
        drawProphetBox(0.020f, 0.576f, 0.199f, 0.244f, "WHEEL-MOD");
        drawProphetBox(0.225f, 0.040f, 0.197f, 0.244f, "OSCILLATOR A");
        drawProphetBox(0.225f, 0.308f, 0.222f, 0.244f, "OSCILLATOR B");
        drawProphetBox(0.426f, 0.040f, 0.140f, 0.244f, "MIXER");
        drawProphetBox(0.571f, 0.040f, 0.207f, 0.512f, "FILTER");
        drawProphetBox(0.326f, 0.576f, 0.452f, 0.244f, "PROGRAMMER");
        drawProphetBox(0.783f, 0.308f, 0.194f, 0.244f, "AMPLIFIER");

        // Recessed Dark-Ruby Bezel Housing for the 3-Digit Red 7-Segment Programmer LED!
        auto ledBezel = juce::Rectangle<float>(0.440f * fw, 0.630f * fh, 0.078f * fw, 0.115f * fh);
        g.setColour(juce::Colour(0xFF080405));
        g.fillRoundedRectangle(ledBezel.expanded(2.0f), 3.0f);
        g.setColour(juce::Colour(0xFF6B2A2A).withAlpha(0.65f));
        g.drawRoundedRectangle(ledBezel.expanded(2.0f), 3.0f, 1.0f);
        g.setColour(juce::Colour(0xFFDCE2EC).withAlpha(0.85f));
        g.setFont(juce::FontOptions(6.7f, juce::Font::bold));
        g.drawText("GROUP | BANK | PRGM", juce::Rectangle<float>(ledBezel.getX() - 10.0f, ledBezel.getBottom() + 4.0f, ledBezel.getWidth() + 20.0f, 11.0f), juce::Justification::centred);
        g.drawText("PROGRAM SELECT", juce::Rectangle<float>(0.528f * fw, 0.788f * fh, 0.236f * fw, 11.0f), juce::Justification::centred);

        // 4. Iconic Brushed-Aluminum Pill-Shaped "oracle-5" Nameplate Badge on the Bottom-Right Walnut Wood Apron!
        {
            const float bw = 152.0f, bh = 32.0f;
            auto badge = juce::Rectangle<float>(fw - cheekW - bw - 26.0f, apronY + (fh - apronY - bh) * 0.5f, bw, bh);
            // Grounded drop shadow onto walnut wood
            g.setColour(juce::Colours::black.withAlpha(0.55f));
            g.fillRoundedRectangle(badge.translated(1.5f, 3.0f), 9.0f);
            // Brushed aluminum anodized silver pill plate
            juce::ColourGradient plateG(juce::Colour(0xFFEAEFF5), badge.getTopLeft(),
                                        juce::Colour(0xFFA7B0BC), badge.getBottomLeft(), false);
            plateG.addColour(0.48, juce::Colour(0xFFD5DCE4));
            g.setGradientFill(plateG);
            g.fillRoundedRectangle(badge, 9.0f);
            g.setColour(juce::Colours::white.withAlpha(0.75f));
            g.drawRoundedRectangle(badge.reduced(0.8f), 8.5f, 1.1f);
            g.setColour(juce::Colour(0xFF282C32).withAlpha(0.70f));
            g.drawRoundedRectangle(badge, 9.0f, 1.2f);
            // Classic italic engraved lowercase serif-feel badge lettering (homage to iconic 'prophet-5' badge!)
            g.setColour(juce::Colour(0xFF14161A));
            g.setFont(juce::FontOptions(juce::Font::getDefaultSerifFontName(), 21.5f, juce::Font::bold | juce::Font::italic));
            g.drawText("oracle-5", badge.translated(0.0f, -1.0f), juce::Justification::centred, false);
        }
        return;
    }

    // === DEDICATED ROLAND JUPITER-8 3D PHOTOREALISTIC HARDWARE CONSOLE (Model_Helios8) ===
    if (currentModel == Model_Helios8)
    {
        const float fw = static_cast<float>(w);
        const float fh = static_cast<float>(h);
        const int cheekWi = 11;
        const float cheekW = static_cast<float>(cheekWi);

        // 1. Photorealistic Brushed Gunmetal Anodized Steel Chassis + Brushed Satin Aluminum End Cheeks!
        renderPhotorealisticMetal(faceCache, { cheekWi, 0, w - 2 * cheekWi, h },
                                  juce::Colour(0xFF2C2F36), juce::Colour(0xFF1C1F25), true, 0.030f, 301u);
        renderPhotorealisticMetal(faceCache, { 0, 0, cheekWi, h },
                                  juce::Colour(0xFFD2D8E0), juce::Colour(0xFF8C94A0), true, 0.042f, 311u);
        renderPhotorealisticMetal(faceCache, { w - cheekWi, 0, cheekWi, h },
                                  juce::Colour(0xFFD2D8E0), juce::Colour(0xFF8C94A0), true, 0.042f, 319u);
        drawRecessedPanelAO(g, { cheekW, 0.0f, fw - 2.0f * cheekW, fh }, 9.0f);

        // 2. Top Header Strip (y: 0..0.148): LARUS Logo + POLY-8 Pill + Slotted Vents + Rainbow Gradient LEDs + HELIOS-8!
        const float hdrH = fh * 0.148f;
        renderPhotorealisticMetal(faceCache, { cheekWi, 0, w - 2 * cheekWi, static_cast<int>(hdrH) },
                                  juce::Colour(0xFF383C44), juce::Colour(0xFF25282F), true, 0.028f, 329u);
        g.setColour(juce::Colours::black.withAlpha(0.72f));
        g.fillRect(cheekW, hdrH - 2.0f, fw - 2.0f * cheekW, 2.0f);
        g.setColour(juce::Colours::white.withAlpha(0.10f));
        g.drawHorizontalLine(static_cast<int>(hdrH), cheekW, fw - cheekW);

        // Left: Crisp Silver-White "LARUS" emblem + metallic pill "COMPUPHONIC"
        g.setColour(juce::Colour(0xFFECEFF4));
        g.setFont(juce::FontOptions(20.0f, juce::Font::bold));
        g.drawText("LARUS", juce::Rectangle<float>(cheekW + 14.0f, 6.0f, 92.0f, hdrH - 12.0f), juce::Justification::centredLeft);
        auto pill = juce::Rectangle<float>(cheekW + 106.0f, hdrH * 0.30f, 76.0f, hdrH * 0.40f);
        g.setColour(juce::Colour(0xFF9EA6B0));
        g.drawRoundedRectangle(pill, pill.getHeight() * 0.5f, 1.4f);
        g.setColour(juce::Colour(0xFFD6DCE4));
        g.setFont(juce::FontOptions(7.6f, juce::Font::bold));
        g.drawText("POLY-8", pill, juce::Justification::centred);

        // Iconic Jupiter-8 Vertical Slotted Cooling Louvers (left) + Rainbow Gradient LED Vent Array (center-right)!
        const float ventX0 = 0.195f * fw;
        const float ventX1 = 0.675f * fw;
        const float ventY  = hdrH * 0.24f;
        const float ventH  = hdrH * 0.52f;
        const int numSlots = 62;
        const float slotPitch = (ventX1 - ventX0) / static_cast<float>(numSlots);
        for (int s = 0; s < numSlots; ++s)
        {
            const float sx = ventX0 + static_cast<float>(s) * slotPitch;
            if (s < 32)
            {
                // Dark machined aluminum cooling louver slot
                g.setColour(juce::Colour(0xFF0A0B0E));
                g.fillRoundedRectangle(sx, ventY, std::max(2.0f, slotPitch * 0.56f), ventH, 1.2f);
                g.setColour(juce::Colours::white.withAlpha(0.10f));
                g.drawVerticalLine(static_cast<int>(sx + slotPitch * 0.56f), ventY, ventY + ventH);
            }
            else
            {
                // Signature Jupiter-8 Glowing Rainbow Gradient Vertical LED Bar (cyan -> emerald -> yellow -> orange -> crimson!)
                const float t = static_cast<float>(s - 32) / 29.0f;
                juce::Colour ledC;
                if (t < 0.35f)      ledC = juce::Colour(0xFF28E0D8).interpolatedWith(juce::Colour(0xFF4CE868), t / 0.35f);
                else if (t < 0.65f) ledC = juce::Colour(0xFF4CE868).interpolatedWith(juce::Colour(0xFFF5E638), (t - 0.35f) / 0.30f);
                else if (t < 0.85f) ledC = juce::Colour(0xFFF5E638).interpolatedWith(juce::Colour(0xFFFF6828), (t - 0.65f) / 0.20f);
                else                ledC = juce::Colour(0xFFFF6828).interpolatedWith(juce::Colour(0xFFC82858), (t - 0.85f) / 0.15f);

                g.setColour(juce::Colour(0xFF0A0B0E));
                g.fillRect(sx - 0.5f, ventY, std::max(2.5f, slotPitch * 0.62f), ventH);
                const float barW = std::max(2.0f, slotPitch * 0.50f);
                const bool dimTail = (s >= 57);
                g.setColour(ledC.withAlpha(dimTail ? 0.35f : 0.92f));
                for (int seg = 0; seg < 4; ++seg)
                {
                    float sy = ventY + 1.5f + static_cast<float>(seg) * ((ventH - 3.0f) / 4.0f);
                    g.fillRect(sx, sy, barW, (ventH - 8.0f) / 4.0f);
                }
            }
        }

        // Far-Right Bold Iconic Metallic-White "HELIOS-8" Logo (exact typography & weight of "JUPITER-8"!)
        g.setColour(juce::Colours::black.withAlpha(0.65f));
        g.setFont(juce::FontOptions(25.0f, juce::Font::bold));
        g.drawText("HELIOS-8", juce::Rectangle<float>(0.798f * fw + 1.5f, 7.5f, 0.185f * fw, hdrH - 12.0f), juce::Justification::centredRight);
        g.setColour(juce::Colour(0xFFECEFF4));
        g.drawText("HELIOS-8", juce::Rectangle<float>(0.798f * fw, 6.0f, 0.185f * fw, hdrH - 12.0f), juce::Justification::centredRight);

        // 3. Signature Continuous Burnt-Orange Jupiter-8 Module Header Banners + Crisp Section Dividers!
        const juce::Colour jpOrange(0xFFE85A20);
        auto drawJpModule = [&](float rx, float rw, const char* title)
        {
            const float x = rx * fw;
            const float mw = rw * fw;
            auto ban = juce::Rectangle<float>(x, 0.162f * fh, mw, 0.042f * fh);
            juce::ColourGradient bg(jpOrange.brighter(0.12f), ban.getTopLeft(), jpOrange.darker(0.14f), ban.getBottomLeft(), false);
            g.setGradientFill(bg);
            g.fillRoundedRectangle(ban, 2.2f);
            g.setColour(juce::Colour(0xFF141518));
            g.setFont(juce::FontOptions(8.4f, juce::Font::bold));
            g.drawText(title, ban, juce::Justification::centred, false);

            // Thin subtle vertical white silkscreen divider line between modules
            g.setColour(juce::Colours::white.withAlpha(0.22f));
            g.drawVerticalLine(static_cast<int>(x + mw + 2.5f), 0.165f * fh, 0.672f * fh);
        };

        drawJpModule(0.018f, 0.090f, "LFO");
        drawJpModule(0.113f, 0.133f, "VCO MODULATOR");
        drawJpModule(0.251f, 0.095f, "VCO-1");
        drawJpModule(0.351f, 0.135f, "VCO-2");
        drawJpModule(0.491f, 0.052f, "MIX");
        drawJpModule(0.548f, 0.036f, "HPF");
        drawJpModule(0.589f, 0.131f, "VCF");
        drawJpModule(0.725f, 0.070f, "VCA");
        drawJpModule(0.800f, 0.088f, "ENV-1");
        drawJpModule(0.893f, 0.089f, "ENV-2");

        // Warm Orange Sub-Labels along bottom of synthesis section (exact Jupiter-8 visual cue!)
        g.setFont(juce::FontOptions(7.0f, juce::Font::bold));
        g.setColour(jpOrange.brighter(0.10f));
        g.drawText("LFO   ENV-1", juce::Rectangle<float>(0.116f * fw, 0.654f * fh, 0.064f * fw, 12.0f), juce::Justification::centred);
        g.drawText("VCO-2",       juce::Rectangle<float>(0.212f * fw, 0.654f * fh, 0.032f * fw, 12.0f), juce::Justification::centred);
        g.drawText("ENV-1",       juce::Rectangle<float>(0.656f * fw, 0.654f * fh, 0.032f * fw, 12.0f), juce::Justification::centred);
        g.drawText("KYBD",        juce::Rectangle<float>(0.688f * fw, 0.654f * fh, 0.032f * fw, 12.0f), juce::Justification::centred);
        g.drawText("FILTER EG",   juce::Rectangle<float>(0.800f * fw, 0.654f * fh, 0.088f * fw, 12.0f), juce::Justification::centred);
        g.drawText("AMP EG",      juce::Rectangle<float>(0.893f * fw, 0.654f * fh, 0.089f * fw, 12.0f), juce::Justification::centred);

        // 4. Bottom Metallic-Divided Multicolor Performance & Patch Rail (y: 0.686..0.982!)
        const float railY = 0.686f * fh;
        g.setColour(juce::Colour(0xFF8C94A0).withAlpha(0.55f));
        g.fillRect(cheekW + 4.0f, railY, fw - 2.0f * cheekW - 8.0f, 1.8f);
        g.setColour(juce::Colours::black.withAlpha(0.65f));
        g.fillRect(cheekW + 4.0f, railY + 2.0f, fw - 2.0f * cheekW - 8.0f, 2.0f);

        auto drawRailTitle = [&](float rx, float rw, const char* txt)
        {
            g.setColour(juce::Colour(0xFFDDE3EC).withAlpha(0.90f));
            g.setFont(juce::FontOptions(7.2f, juce::Font::bold));
            g.drawText(txt, juce::Rectangle<float>(rx * fw, railY + 5.0f, rw * fw, 11.0f), juce::Justification::centred);
            g.setColour(juce::Colours::white.withAlpha(0.18f));
            g.drawHorizontalLine(static_cast<int>(railY + 16.0f), rx * fw + 2.0f, (rx + rw) * fw - 2.0f);
        };
        drawRailTitle(0.122f, 0.094f, "ASSIGN MODE");
        drawRailTitle(0.228f, 0.094f, "ARP / SLOPE");
        drawRailTitle(0.332f, 0.094f, "ARPEGGIO MODE");
        drawRailTitle(0.708f, 0.070f, "STUDIO FX");
        drawRailTitle(0.788f, 0.094f, "PATCH SELECT");

        // Recessed Brushed-Silver Bezel around Center Amber Patch OLED/LCD Display!
        auto lcdFrame = juce::Rectangle<float>(0.470f * fw, 0.742f * fh, 0.174f * fw, 0.180f * fh);
        juce::ColourGradient bezelG(juce::Colour(0xFFD6DCE4), lcdFrame.getTopLeft(),
                                    juce::Colour(0xFF6E7580), lcdFrame.getBottomLeft(), false);
        g.setGradientFill(bezelG);
        g.fillRoundedRectangle(lcdFrame.expanded(4.0f), 4.0f);
        g.setColour(juce::Colour(0xFF0A0B0E));
        g.fillRoundedRectangle(lcdFrame.expanded(1.5f), 2.5f);
        return;
    }

    // === DEDICATED 1977 YAMAHA CS-80 3D PHOTOREALISTIC HARDWARE CONSOLE (Model_Solstice80) ===
    if (currentModel == Model_Solstice80)
    {
        const float fw = static_cast<float>(w);
        const float fh = static_cast<float>(h);
        const int cheekWi = 14;
        const int topTrimHi = 9;
        const float cheekW = static_cast<float>(cheekWi);
        const float topTrimH = static_cast<float>(topTrimHi);

        // 1. Photorealistic Rosewood/Teak Woodgrain Side Cheeks & Top Hood Rail!
        const juce::Colour woodHi(0xFF945C39);
        const juce::Colour woodMid(0xFF6A3D22);
        const juce::Colour woodLo(0xFF3F2010);
        renderPhotorealisticWood(faceCache, { 0, 0, w, topTrimHi }, woodHi, woodMid, woodLo, false, 401u);
        renderPhotorealisticWood(faceCache, { 0, 0, cheekWi, h }, woodHi, woodMid, woodLo, true, 409u);
        renderPhotorealisticWood(faceCache, { w - cheekWi, 0, cheekWi, h }, woodHi, woodMid, woodLo, true, 419u);

        // 2. Tactile Matte Charcoal-Black Wrinkle-Finish CS-80 Console Faceplate + Recessed Cabinet AO!
        auto panel = juce::Rectangle<float>(cheekW, topTrimH, fw - 2.0f * cheekW, fh - topTrimH);
        renderPhotorealisticMetal(faceCache, panel.toNearestInt(),
                                  juce::Colour(0xFF2C2B2A), juce::Colour(0xFF191817), false, 0.042f, 431u);
        drawRecessedPanelAO(g, panel, 11.0f);

        // 3. Top Console Hood: 4 Iconic Recessed Slotted Ventilation Grilles + 2 Chrome Music-Stand Studs!
        const float hoodY = topTrimH + 5.0f;
        const float hoodH = fh * 0.095f;
        const float gMargin = cheekW + 12.0f;
        const float gTotalW = fw - 2.0f * gMargin;
        const float gGap = 20.0f;
        const float gW = (gTotalW - 3.0f * gGap) / 4.0f;

        for (int i = 0; i < 4; ++i)
        {
            auto gr = juce::Rectangle<float>(gMargin + static_cast<float>(i) * (gW + gGap), hoodY, gW, hoodH);
            g.setColour(juce::Colour(0xFF101010));
            g.fillRoundedRectangle(gr, 3.0f);
            g.setColour(juce::Colours::white.withAlpha(0.14f));
            g.drawRoundedRectangle(gr, 3.0f, 1.0f);
            // Dense vertical slotted cooling louvers inside each grille
            g.setColour(juce::Colour(0xFF040404));
            for (float sx = gr.getX() + 4.0f; sx < gr.getRight() - 4.0f; sx += 4.2f)
                g.fillRect(sx, gr.getY() + 3.0f, 2.0f, gr.getHeight() - 6.0f);
        }
        // Iconic 2 Brushed-Chrome Circular Music-Stand Stud Grommets (between grilles 1-2 and 3-4!)
        auto drawStandStud = [&](float sx, float sy)
        {
            g.setColour(juce::Colours::black.withAlpha(0.8f));
            g.fillEllipse(sx - 6.0f, sy - 6.0f, 12.0f, 12.0f);
            juce::ColourGradient cg(juce::Colour(0xFFF0F2F5), sx - 4.0f, sy - 4.0f, juce::Colour(0xFF6B7078), sx + 4.0f, sy + 4.0f, false);
            g.setGradientFill(cg);
            g.fillEllipse(sx - 5.0f, sy - 5.0f, 10.0f, 10.0f);
            g.setColour(juce::Colour(0xFF141518));
            g.fillEllipse(sx - 2.2f, sy - 2.2f, 4.4f, 4.4f);
        };
        drawStandStud(gMargin + gW + gGap * 0.5f, hoodY + hoodH * 0.72f);
        drawStandStud(gMargin + 3.0f * gW + 2.5f * gGap, hoodY + hoodH * 0.72f);

        // Horizontal Chrome Lid-Hinge Molding separating top grille hood from synthesis panel
        const float hingeY = hoodY + hoodH + 6.0f;
        g.setColour(juce::Colours::black.withAlpha(0.85f));
        g.fillRect(cheekW, hingeY, fw - 2.0f * cheekW, 3.0f);
        g.setColour(juce::Colours::white.withAlpha(0.18f));
        g.drawHorizontalLine(static_cast<int>(hingeY) + 3, cheekW, fw - cheekW);

        // 4. FAR-LEFT ICONIC CS-80 WHITE-SILKSCREEN SIGNAL FLOW BLOCK DIAGRAM (VCO -> VCF -> VCA!)
        const juce::Colour silk(0xFFEAE6DC);
        auto diag = juce::Rectangle<float>(0.020f * fw, 0.138f * fh, 0.198f * fw, 0.440f * fh);
        g.setColour(juce::Colour(0xFF1A1918));
        g.fillRoundedRectangle(diag, 3.0f);
        g.setColour(silk.withAlpha(0.62f));
        g.drawRoundedRectangle(diag, 3.0f, 1.0f);

        // Draw authentic VCO / VCF / VCA block-diagram boxes & routing lines!
        auto dInner = diag.reduced(7.0f, 8.0f);
        const float dw = dInner.getWidth() / 3.0f;
        static const char* kDiagHdrs[3] = { "VCO", "VCF", "VCA" };
        for (int c = 0; c < 3; ++c)
        {
            auto colR = juce::Rectangle<float>(dInner.getX() + static_cast<float>(c) * dw, dInner.getY(), dw, dInner.getHeight());
            g.setColour(silk.withAlpha(0.88f));
            g.setFont(juce::FontOptions(7.6f, juce::Font::bold));
            g.drawText(kDiagHdrs[c], colR.withHeight(11.0f), juce::Justification::centred);
            if (c < 2)
            {
                g.setColour(silk.withAlpha(0.28f));
                g.drawVerticalLine(static_cast<int>(colR.getRight()), colR.getY() + 2.0f, colR.getBottom() - 2.0f);
            }
        }
        // Mini schematic blocks inside VCO / VCF / VCA columns
        g.setColour(silk.withAlpha(0.80f));
        const float by1 = dInner.getY() + 26.0f;
        const float by2 = dInner.getY() + 92.0f;
        const float by3 = dInner.getY() + 150.0f;
        auto sBox = [&](float x, float y, float bw, float bh, const char* txt)
        {
            juce::Rectangle<float> r(x, y, bw, bh);
            g.drawRect(r, 0.9f);
            g.setFont(juce::FontOptions(6.5f, juce::Font::bold));
            g.drawText(txt, r, juce::Justification::centred);
            return r;
        };
        auto bVco = sBox(dInner.getX() + 6.0f, by1, dw - 14.0f, 26.0f, "VCO");
        auto bPwm = sBox(dInner.getX() + 6.0f, by2, dw - 14.0f, 24.0f, "PWM");
        auto bSub = sBox(dInner.getX() + 6.0f, by3, dw - 14.0f, 22.0f, "NOISE");

        auto bHpf = sBox(dInner.getX() + dw + 5.0f, by1, dw * 0.44f, 26.0f, "HPF");
        auto bLpf = sBox(dInner.getX() + dw + dw * 0.52f, by1, dw * 0.44f, 26.0f, "LPF");
        auto bEgF = sBox(dInner.getX() + dw + 8.0f, by2, dw - 16.0f, 26.0f, "EG VCF");
        auto bTch = sBox(dInner.getX() + dw + 8.0f, by3, dw - 16.0f, 22.0f, "TOUCH");

        auto bVc1 = sBox(dInner.getX() + 2.0f * dw + 6.0f, by1, dw - 14.0f, 26.0f, "VCA 1");
        auto bEgA = sBox(dInner.getX() + 2.0f * dw + 6.0f, by2, dw - 14.0f, 26.0f, "EG VCA");
        auto bOut = sBox(dInner.getX() + 2.0f * dw + 6.0f, by3, dw - 14.0f, 22.0f, "OUT");

        // Signal arrows connecting VCO -> HPF -> LPF -> VCA 1 -> OUT + EG modulation feeds!
        g.drawLine(bVco.getRight(), bVco.getCentreY(), bHpf.getX(), bHpf.getCentreY(), 0.9f);
        g.drawLine(bHpf.getRight(), bHpf.getCentreY(), bLpf.getX(), bLpf.getCentreY(), 0.9f);
        g.drawLine(bLpf.getRight(), bLpf.getCentreY(), bVc1.getX(), bVc1.getCentreY(), 0.9f);
        g.drawLine(bPwm.getCentreX(), bPwm.getY(), bVco.getCentreX(), bVco.getBottom(), 0.9f);
        g.drawLine(bEgF.getCentreX(), bEgF.getY(), (bHpf.getRight() + bLpf.getX()) * 0.5f, bHpf.getBottom(), 0.9f);
        g.drawLine(bEgA.getCentreX(), bEgA.getY(), bVc1.getCentreX(), bVc1.getBottom(), 0.9f);
        g.drawLine(bVc1.getRight(), bVc1.getCentreY(), bOut.getRight() + 3.0f, bVc1.getCentreY(), 0.9f);
        g.drawLine(bSub.getRight(), bSub.getCentreY(), bHpf.getX(), bHpf.getBottom(), 0.7f);
        g.drawLine(bTch.getCentreX(), bTch.getY(), bEgF.getCentreX(), bEgF.getBottom(), 0.7f);

        // 5. Crisp White-Silkscreen Outlines around CH I & CH II Dual-Row Color-Coded Sliders!
        auto drawCsSection = [&](float rx, float ry, float rw, float rh, const char* title)
        {
            auto r = juce::Rectangle<float>(rx * fw, ry * fh, rw * fw, rh * fh);
            g.setColour(silk.withAlpha(0.52f));
            g.drawRoundedRectangle(r, 3.0f, 0.95f);
            g.setFont(juce::FontOptions(7.6f, juce::Font::bold));
            const float tw = static_cast<float>(std::strlen(title)) * 5.2f + 10.0f;
            auto tr = juce::Rectangle<float>(r.getCentreX() - tw * 0.5f, r.getY() - 5.0f, tw, 10.0f);
            g.setColour(juce::Colour(0xFF232221));
            g.fillRect(tr);
            g.setColour(silk.withAlpha(0.90f));
            g.drawText(title, tr, juce::Justification::centred);
        };
        drawCsSection(0.224f, 0.138f, 0.750f, 0.218f, "CHANNEL I  (VCO  /  12dB HPF + LPF  /  VCF EG  /  VCA EG)");
        drawCsSection(0.224f, 0.362f, 0.750f, 0.216f, "CHANNEL II  (LAYER II  /  DRIFT & TOUCH  /  CHORUS & HALL)");

        // 6. Middle Performance Strip Frame (y: 0.596..0.814): RING MOD / SUB OSC / TONE SELECTOR / PERFORMANCE!
        drawCsSection(0.020f, 0.600f, 0.314f, 0.210f, "RING MODULATOR  /  SUB OSCILLATOR  /  FEET");
        drawCsSection(0.340f, 0.600f, 0.342f, 0.210f, "TONE SELECTOR");
        drawCsSection(0.688f, 0.600f, 0.286f, 0.210f, "MIX  /  BRILLIANCE  /  TOUCH  /  VOLUME");

        // 7. Bottom Ribbon Controller Bay Frame + Iconic Centered Metallic-White "SOLSTICE-80" Logo (matches "YAMAHA" above ribbon!)
        auto ribBay = juce::Rectangle<float>(0.020f * fw, 0.822f * fh, 0.954f * fw, 0.162f * fh);
        g.setColour(silk.withAlpha(0.42f));
        g.drawRoundedRectangle(ribBay, 3.0f, 1.0f);
        g.setColour(juce::Colour(0xFFF2F0EA));
        g.setFont(juce::FontOptions(14.5f, juce::Font::bold));
        g.drawText("SOLSTICE-80", juce::Rectangle<float>(0.36f * fw, 0.825f * fh, 0.28f * fw, 0.055f * fh), juce::Justification::centred);
        return;
    }

    // === DEDICATED 1982 ROLAND JUNO-60 3D PHOTOREALISTIC HARDWARE CONSOLE (Model_Aurelia106) ===
    if (currentModel == Model_Aurelia106)
    {
        const float fw = static_cast<float>(w);
        const float fh = static_cast<float>(h);
        const int cheekWi = 16;
        const float cheekW = static_cast<float>(cheekWi);

        // 1. Photorealistic Satin American Walnut Side Cheeks (organic warped walnut grain + open pores!)
        const juce::Colour walHi(0xFF916042);
        const juce::Colour walMid(0xFF69412A);
        const juce::Colour walLo(0xFF422616);
        renderPhotorealisticWood(faceCache, { 0, 0, cheekWi, h }, walHi, walMid, walLo, true, 601u);
        renderPhotorealisticWood(faceCache, { w - cheekWi, 0, cheekWi, h }, walHi, walMid, walLo, true, 613u);

        // 2. Photorealistic Brushed Blue-Slate Anodized Steel Chassis + Soft Recessed Cabinet AO!
        auto body = juce::Rectangle<float>(cheekW, 0.0f, fw - 2.0f * cheekW, fh * 0.850f);
        renderPhotorealisticMetal(faceCache, body.toNearestInt(),
                                  juce::Colour(0xFF3E4552), juce::Colour(0xFF272C35), true, 0.032f, 629u);
        drawRecessedPanelAO(g, body, 10.0f);

        // 3. Full-Width Row of Crisp Vertical Cooling Vent Slots along the Top Edge (signature Juno-60!)
        const float ventY = 8.0f;
        const float ventH = fh * 0.072f;
        for (float vx = cheekW + 26.0f; vx < fw - cheekW - 26.0f; vx += 6.0f)
        {
            g.setColour(juce::Colour(0xFF0A0C0F));
            g.fillRoundedRectangle(vx, ventY, 2.8f, ventH, 1.0f);
        }

        // 4. Iconic Top Brand Typography: Left Silver "LARUS" + Right Futuristic Retro-Striped "AURELIA-60"!
        g.setColour(juce::Colour(0xFFDDE3EC));
        g.setFont(juce::FontOptions(22.0f, juce::Font::bold));
        g.drawText("LARUS", juce::Rectangle<float>(cheekW + 24.0f, fh * 0.105f, 140.0f, fh * 0.125f), juce::Justification::centredLeft);

        auto logoR = juce::Rectangle<float>(fw - cheekW - 265.0f, fh * 0.095f, 245.0f, fh * 0.145f);
        g.setColour(juce::Colour(0xFFBDC5D2));
        g.setFont(juce::FontOptions(32.0f, juce::Font::bold));
        g.drawText("AURELIA-60", logoR, juce::Justification::centredRight);
        // Signature 1982 Juno-60 horizontal scanline stripes cutting subtly across the metallic letters!
        g.setColour(juce::Colour(0xFF333944).withAlpha(0.55f));
        for (float sy = logoR.getY() + 8.0f; sy < logoR.getBottom() - 6.0f; sy += 4.0f)
            g.drawHorizontalLine(static_cast<int>(sy), logoR.getX(), logoR.getRight());

        // 5. THE ICONIC JUNO-60 COLOR-CODED TOP & BOTTOM STRIPES + VERTICAL MODULE DIVIDERS (y: 0.258..0.818)!
        const juce::Colour jSilv(0xFFAAB2BC);
        const juce::Colour jBlue(0xFF3B6AE0);
        const juce::Colour jRedO(0xFFC84020);
        const float topBarY = 0.258f * fh;
        const float topBarH = 0.056f * fh;
        const float botBarY = 0.796f * fh;
        const float botBarH = 0.022f * fh;

        auto drawJunoBand = [&](float rx, float rw, juce::Colour col, const char* title, bool darkTxt = false)
        {
            const float x = rx * fw;
            const float bw = rw * fw;
            // Top colored header strip
            g.setColour(col);
            g.fillRect(x, topBarY, bw, topBarH);
            // Matching bottom colored footer strip!
            g.fillRect(x, botBarY, bw, botBarH);

            // Title text inside header band
            g.setColour(darkTxt ? juce::Colour(0xFF1D2128) : juce::Colour(0xFFF2F5FA));
            g.setFont(juce::FontOptions(9.2f, juce::Font::bold));
            g.drawText(title, juce::Rectangle<float>(x, topBarY, bw, topBarH), juce::Justification::centred, false);

            // Crisp white vertical divider between sections
            g.setColour(juce::Colours::white.withAlpha(0.42f));
            g.drawVerticalLine(static_cast<int>(x + bw + 1.0f), topBarY, botBarY + botBarH);
        };

        drawJunoBand(0.018f, 0.086f, jSilv, "KEY", true);
        drawJunoBand(0.107f, 0.088f, jBlue, "ARPEGGIO");
        drawJunoBand(0.198f, 0.061f, jRedO, "LFO");
        drawJunoBand(0.262f, 0.179f, jRedO, "DCO");
        drawJunoBand(0.444f, 0.035f, jRedO, "HPF");
        drawJunoBand(0.482f, 0.135f, jRedO, "VCF");
        drawJunoBand(0.620f, 0.035f, jRedO, "VCA");
        drawJunoBand(0.658f, 0.095f, jRedO, "ENV");
        drawJunoBand(0.756f, 0.067f, jRedO, "CHORUS");
        drawJunoBand(0.826f, 0.154f, jBlue, "MEMORY");

        // Decorative Vintage Black POWER Rocker on Far Left (matches real Juno-60 left of KEY TRANSPOSE!)
        {
            auto pwr = juce::Rectangle<float>(0.023f * fw, 0.495f * fh, 0.016f * fw, 0.115f * fh);
            g.setColour(juce::Colour(0xFF0A0B0E));
            g.fillRoundedRectangle(pwr, 2.0f);
            g.setColour(juce::Colour(0xFF282C34));
            g.fillRoundedRectangle(pwr.reduced(2.0f), 1.5f);
            g.setColour(juce::Colour(0xFFE0E5EC).withAlpha(0.85f));
            g.setFont(juce::FontOptions(6.5f, juce::Font::bold));
            g.drawText("PWR", juce::Rectangle<float>(pwr.getX() - 4.0f, pwr.getY() - 12.0f, pwr.getWidth() + 8.0f, 10.0f), juce::Justification::centred);
        }

        // Recessed Dark-Ruby Bezel Housing for 2-Digit Red 7-Segment "PATCH BANK NUMBER" LED inside MEMORY!
        auto ledBezel = juce::Rectangle<float>(0.831f * fw, 0.432f * fh, 0.042f * fw, 0.088f * fh);
        g.setColour(juce::Colour(0xFF080405));
        g.fillRoundedRectangle(ledBezel.expanded(2.0f), 2.5f);
        g.setColour(juce::Colour(0xFF6B2A2A).withAlpha(0.75f));
        g.drawRoundedRectangle(ledBezel.expanded(2.0f), 2.5f, 1.0f);
        g.setColour(juce::Colour(0xFFDCE3EC).withAlpha(0.88f));
        g.setFont(juce::FontOptions(6.5f, juce::Font::bold));
        g.drawText("PATCH", juce::Rectangle<float>(ledBezel.getX() - 4.0f, ledBezel.getY() - 12.0f, ledBezel.getWidth() + 8.0f, 10.0f), juce::Justification::centred);
        g.drawText("PATCH NUMBER", juce::Rectangle<float>(0.830f * fw, 0.562f * fh, 0.145f * fw, 10.0f), juce::Justification::centred);

        // 6. Bottom Black Front Rail with Signature Right-Aligned "PROGRAMMABLE POLYPHONIC SYNTHESIZER" Legend!
        g.setColour(juce::Colour(0xFF0B0D10));
        g.fillRect(cheekW, 0.850f * fh, fw - 2.0f * cheekW, fh - 0.850f * fh);
        g.setColour(juce::Colour(0xFFECEFF4).withAlpha(0.92f));
        g.setFont(juce::FontOptions(11.5f, juce::Font::bold));
        g.drawText("PROGRAMMABLE POLYPHONIC SYNTHESIZER",
                   juce::Rectangle<float>(fw - cheekW - 340.0f, 0.870f * fh, 320.0f, 0.10f * fh),
                   juce::Justification::centredRight);
        g.setColour(juce::Colour(0xFF8C96A6));
        g.setFont(juce::FontOptions(8.5f, juce::Font::bold));
        g.drawText("6-VOICE DCO  /  IR3109 24dB VCF  /  MN3009 DUAL-BBD CHORUS I & II",
                   juce::Rectangle<float>(cheekW + 20.0f, 0.870f * fh, 420.0f, 0.10f * fh),
                   juce::Justification::centredLeft);
        return;
    }

    // === DEDICATED 1981 OBERHEIM OB-Xa 3D PHOTOREALISTIC HARDWARE CONSOLE (Model_TitanXa) ===
    if (currentModel == Model_TitanXa)
    {
        const float fw = static_cast<float>(w);
        const float fh = static_cast<float>(h);
        const int cheekWi = 15;
        const float cheekW = static_cast<float>(cheekWi);

        // 1. Photorealistic Dark American Walnut Side Cheeks (organic walnut figure + pores!)
        const juce::Colour walHi(0xFF834E2E);
        const juce::Colour walMid(0xFF5B321A);
        const juce::Colour walLo(0xFF361A0C);
        renderPhotorealisticWood(faceCache, { 0, 0, cheekWi, h }, walHi, walMid, walLo, true, 701u);
        renderPhotorealisticWood(faceCache, { w - cheekWi, 0, cheekWi, h }, walHi, walMid, walLo, true, 719u);

        // 2. Tactile Jet-Black Matte Powder-Coated Steel Chassis + Feathered Recessed Cabinet AO!
        auto body = juce::Rectangle<float>(cheekW, 0.0f, fw - 2.0f * cheekW, fh);
        renderPhotorealisticMetal(faceCache, body.toNearestInt(),
                                  juce::Colour(0xFF171A21), juce::Colour(0xFF0C0E12), false, 0.036f, 733u);
        drawRecessedPanelAO(g, body, 11.0f);

        // 3. SIGNATURE DENSE HORIZONTAL ELECTRIC-BLUE OBERHEIM OB-Xa PINSTRIPES!
        const juce::Colour obBlue(0xFF2E86E0);
        // 4 crisp blue pinstripes right along the top edge above the hollow logo (just like the photo!)
        for (int i = 0; i < 4; ++i)
        {
            g.setColour(obBlue.withAlpha(0.75f));
            g.drawHorizontalLine(6 + i * 4, cheekW + 6.0f, fw - cheekW - 6.0f);
        }

        // Dense blue horizontal pinstripe field across the ENTIRE synthesis deck (y: 0.180..0.835)!
        const float stripeTop = 0.182f * fh;
        const float stripeBot = 0.832f * fh;
        for (float y = stripeTop; y <= stripeBot; y += 4.6f)
        {
            g.setColour(obBlue.withAlpha(0.54f));
            g.drawHorizontalLine(static_cast<int>(y), cheekW + 10.0f, fw - cheekW - 10.0f);
        }

        // Clean Jet-Black Vertical Gutters separating the 6 OB-Xa module columns (stripes break cleanly between sections!)
        auto cutGutter = [&](float rx, float y0, float y1)
        {
            g.setColour(juce::Colour(0xFF0E1014));
            g.fillRect(rx * fw - 3.0f, y0 * fh, 6.0f, (y1 - y0) * fh);
        };
        cutGutter(0.152f, 0.180f, 0.835f);
        cutGutter(0.240f, 0.180f, 0.835f);
        cutGutter(0.414f, 0.180f, 0.835f);
        cutGutter(0.584f, 0.180f, 0.568f);
        cutGutter(0.758f, 0.180f, 0.568f);
        cutGutter(0.548f, 0.578f, 0.835f);

        // Horizontal black gutter separating upper OSC/FILTER/ENV from lower KEYBOARD & PROGRAMMER!
        g.setColour(juce::Colour(0xFF0E1014));
        g.fillRect(0.414f * fw, 0.566f * fh, 0.570f * fw, 9.0f);

        // 4. ICONIC HOLLOW WHITE-OUTLINED TOP-LEFT "TITAN-Xa" LOGO (signature OB-Xa typography!)
        {
            auto logoR = juce::Rectangle<float>(cheekW + 24.0f, fh * 0.042f, 240.0f, fh * 0.125f);
            juce::Font logoFont(juce::FontOptions(juce::Font::getDefaultSerifFontName(), 36.0f, juce::Font::bold | juce::Font::italic));
            g.setFont(logoFont);
            // Crisp white 1.5px outline around dark jet-black fill -> authentic hollow OB-Xa look!
            g.setColour(juce::Colour(0xFFEFF4FA));
            for (int dx = -1; dx <= 1; ++dx)
                for (int dy = -1; dy <= 1; ++dy)
                    if (dx != 0 || dy != 0)
                        g.drawText("TITAN-Xa", logoR.translated(static_cast<float>(dx) * 1.4f, static_cast<float>(dy) * 1.4f),
                                   juce::Justification::centredLeft, false);
            g.setColour(juce::Colour(0xFF0E1116));
            g.drawText("TITAN-Xa", logoR, juce::Justification::centredLeft, false);
        }

        // 5. Crisp White OB-Xa Module Headers sitting on Jet-Black Masked Strips inside the Blue Pinstripes!
        auto drawObHdr = [&](float rx, float rw, float ry, const char* title)
        {
            const float tw = static_cast<float>(std::strlen(title)) * 6.0f + 16.0f;
            const float cx = (rx + rw * 0.5f) * fw;
            auto tr = juce::Rectangle<float>(cx - tw * 0.5f, ry * fh, tw, 13.0f);
            g.setColour(juce::Colour(0xFF0E1014));
            g.fillRect(tr);
            g.setColour(juce::Colour(0xFFEFF4FA));
            g.setFont(juce::FontOptions(8.4f, juce::Font::bold));
            g.drawText(title, tr, juce::Justification::centred, false);
        };
        drawObHdr(0.022f, 0.126f, 0.184f, "MANUAL");
        drawObHdr(0.156f, 0.080f, 0.184f, "CONTROL");
        drawObHdr(0.244f, 0.166f, 0.184f, "MODULATION");
        drawObHdr(0.418f, 0.162f, 0.184f, "OSCILLATORS");
        drawObHdr(0.588f, 0.166f, 0.184f, "FILTER");
        drawObHdr(0.762f, 0.212f, 0.184f, "ENVELOPES");
        drawObHdr(0.418f, 0.126f, 0.594f, "KEYBOARD");
        drawObHdr(0.554f, 0.420f, 0.594f, "PROGRAMMER");

        // Sub-labels for FILTER ENVELOPE vs LOUDNESS ENVELOPE
        g.setFont(juce::FontOptions(6.8f, juce::Font::bold));
        auto drawSubTag = [&](float rx, float rw, float ry, const char* txt)
        {
            const float tw = static_cast<float>(std::strlen(txt)) * 4.6f + 10.0f;
            auto r = juce::Rectangle<float>((rx + rw * 0.5f) * fw - tw * 0.5f, ry * fh, tw, 10.0f);
            g.setColour(juce::Colour(0xFF0E1014));
            g.fillRect(r);
            g.setColour(juce::Colour(0xFFD2DCE8));
            g.drawText(txt, r, juce::Justification::centred, false);
        };
        drawSubTag(0.762f, 0.212f, 0.210f, "FILTER ENVELOPE");
        drawSubTag(0.762f, 0.212f, 0.390f, "LOUDNESS ENVELOPE");
        drawSubTag(0.588f, 0.072f, 0.625f, "GROUP");
        drawSubTag(0.654f, 0.270f, 0.625f, "PROGRAM");

        // 6. Bottom Jet-Black Keybed Header Bar + Silver "120 PROGRAMS" Pill + Crisp White "LARUS" Serif Emblem!
        const float botY = 0.848f * fh;
        g.setColour(juce::Colour(0xFF080A0D));
        g.fillRect(cheekW, botY, fw - 2.0f * cheekW, fh - botY);
        g.setColour(juce::Colours::white.withAlpha(0.14f));
        g.drawHorizontalLine(static_cast<int>(botY), cheekW, fw - cheekW);

        // Brushed-silver "120 PROGRAMS" badge right beside the serif emblem (exact OB-Xa bottom-right signature!)
        auto progBadge = juce::Rectangle<float>(fw - cheekW - 258.0f, botY + (fh - botY - 18.0f) * 0.5f, 94.0f, 18.0f);
        juce::ColourGradient pbG(juce::Colour(0xFFD5DCE4), progBadge.getTopLeft(),
                                 juce::Colour(0xFF939CA8), progBadge.getBottomLeft(), false);
        g.setGradientFill(pbG);
        g.fillRoundedRectangle(progBadge, 3.0f);
        g.setColour(juce::Colour(0xFF14161A));
        g.setFont(juce::FontOptions(8.2f, juce::Font::bold));
        g.drawText("120 PROGRAMS", progBadge, juce::Justification::centred);

        // Bold White Classic Serif Brand Signature (homage to bottom-right 'Oberheim'!)
        g.setColour(juce::Colour(0xFFF2F5FA));
        g.setFont(juce::FontOptions(juce::Font::getDefaultSerifFontName(), 23.0f, juce::Font::bold));
        g.drawText("Larus", juce::Rectangle<float>(fw - cheekW - 154.0f, botY + 4.0f, 134.0f, fh - botY - 8.0f), juce::Justification::centredRight);
        return;
    }

    // === DEDICATED 1970 MINIMOOG MODEL D 3D PHOTOREALISTIC WALNUT CABINET (Model_MonolithD) ===
    if (currentModel == Model_MonolithD)
    {
        const float fw = static_cast<float>(w);
        const float fh = static_cast<float>(h);
        const int cheekWi  = 18;
        const int topWoodi = 18;
        const int apronYi  = static_cast<int>(fh * 0.798f);
        const float cheekW  = static_cast<float>(cheekWi);
        const float topWood = static_cast<float>(topWoodi);
        const float apronY  = static_cast<float>(apronYi);

        // 1. Photorealistic Oiled American Walnut Hardwood Cabinet (Cathedral Growth Rings + Open Wood Pores + Satin Lacquer!)
        const juce::Colour walHi(0xFF9C6639);
        const juce::Colour walMid(0xFF6F4220);
        const juce::Colour walLo(0xFF3E220E);
        renderPhotorealisticWood(faceCache, { 0, 0, w, topWoodi }, walHi, walMid, walLo, false, 809u);
        renderPhotorealisticWood(faceCache, { 0, apronYi, w, h - apronYi }, walHi, walMid, walLo, false, 821u);
        renderPhotorealisticWood(faceCache, { 0, 0, cheekWi, h }, walHi, walMid, walLo, true, 829u);
        renderPhotorealisticWood(faceCache, { w - cheekWi, 0, cheekWi, h }, walHi, walMid, walLo, true, 839u);

        // Authentic cabinet miter/butt joinery seams + soft overhang shadow cast onto walnut front apron!
        drawWoodJoinerySeam(g, cheekW, apronY, fh);
        drawWoodJoinerySeam(g, fw - cheekW - 1.0f, apronY, fh);
        juce::ColourGradient apronSh(juce::Colours::black.withAlpha(0.70f), 0.0f, apronY,
                                     juce::Colours::transparentBlack, 0.0f, apronY + 12.0f, false);
        g.setGradientFill(apronSh);
        g.fillRect(cheekW, apronY, fw - 2.0f * cheekW, 12.0f);
        g.setColour(juce::Colour(0xFFD6A472).withAlpha(0.24f));
        g.drawHorizontalLine(apronYi + 1, cheekW, fw - cheekW);

        // 2. Authentic Brushed Satin Charcoal-Anodized Aluminum Control Panel + Feathered Recessed Cabinet AO!
        auto panel = juce::Rectangle<float>(cheekW, topWood, fw - 2.0f * cheekW, apronY - topWood);
        renderPhotorealisticMetal(faceCache, panel.toNearestInt(),
                                  juce::Colour(0xFF383E48), juce::Colour(0xFF20242B), true, 0.040f, 853u);
        drawRecessedPanelAO(g, panel, 13.0f);

        // Crisp Brushed-Silver Inset Perimeter Trim Line (screen-printed ONTO brushed aluminum!)
        g.setColour(juce::Colour(0xFFD6DCE4).withAlpha(0.68f));
        g.drawRoundedRectangle(panel.reduced(5.0f), 1.5f, 1.15f);

        // 3. Exact 5 Minimoog Vertical White Hairline Section Dividers + Bottom Wide-Tracked White Section Titles!
        const juce::Colour silk(0xFFEFF3F8);
        auto drawMoogDiv = [&](float rx)
        {
            g.setColour(silk.withAlpha(0.70f));
            g.drawVerticalLine(static_cast<int>(rx * fw), panel.getY() + 6.0f, panel.getBottom() - 6.0f);
        };
        drawMoogDiv(0.170f);
        drawMoogDiv(0.384f);
        drawMoogDiv(0.580f);
        drawMoogDiv(0.808f);

        // Classic Minimoog Bottom Section Titles (wide uppercase crisp white silkscreen!)
        const float titleY = panel.getBottom() - 22.0f;
        g.setColour(silk.withAlpha(0.95f));
        g.setFont(juce::FontOptions(11.8f, juce::Font::bold));
        g.drawText("CONTROLLERS",     juce::Rectangle<float>(0.024f * fw, titleY, 0.144f * fw, 16.0f), juce::Justification::centred);
        g.drawText("OSCILLATOR BANK", juce::Rectangle<float>(0.174f * fw, titleY, 0.208f * fw, 16.0f), juce::Justification::centred);
        g.drawText("MIXER",           juce::Rectangle<float>(0.388f * fw, titleY, 0.190f * fw, 16.0f), juce::Justification::centred);
        g.drawText("MODIFIERS",       juce::Rectangle<float>(0.584f * fw, titleY, 0.222f * fw, 16.0f), juce::Justification::centred);
        g.drawText("OUTPUT",          juce::Rectangle<float>(0.812f * fw, titleY, 0.156f * fw, 16.0f), juce::Justification::centred);

        // Subtle Authentic Row Headers inside OSCILLATOR BANK & MODIFIERS (just like the photo!)
        g.setFont(juce::FontOptions(7.2f, juce::Font::bold));
        g.setColour(silk.withAlpha(0.82f));
        g.drawText("OSCILLATOR - 1", juce::Rectangle<float>(0.214f * fw, 0.064f * fh, 0.162f * fw, 11.0f), juce::Justification::centred);
        g.drawText("OSCILLATOR - 2", juce::Rectangle<float>(0.214f * fw, 0.282f * fh, 0.162f * fw, 11.0f), juce::Justification::centred);
        g.drawText("OSCILLATOR - 3", juce::Rectangle<float>(0.214f * fw, 0.500f * fh, 0.162f * fw, 11.0f), juce::Justification::centred);

        g.drawText("FILTER",           juce::Rectangle<float>(0.626f * fw, 0.064f * fh, 0.174f * fw, 11.0f), juce::Justification::centred);
        g.drawText("FILTER CONTOUR",   juce::Rectangle<float>(0.626f * fw, 0.282f * fh, 0.174f * fw, 11.0f), juce::Justification::centred);
        g.drawText("LOUDNESS CONTOUR", juce::Rectangle<float>(0.626f * fw, 0.500f * fh, 0.174f * fw, 11.0f), juce::Justification::centred);

        // Glowing Red CP3 OVERLOAD Indicator LED right beside OVERLOAD knob!
        drawHardwareDomeLed(g, 0.558f * fw, 0.185f * fh, 3.6f, juce::Colour(0xFFFF3020), getParamRaw(ParamID::fltDrive) > 0.28f);
        g.setFont(juce::FontOptions(6.2f, juce::Font::bold));
        g.setColour(silk.withAlpha(0.75f));
        g.drawText("OVLD", juce::Rectangle<float>(0.542f * fw, 0.145f * fh, 0.032f * fw, 10.0f), juce::Justification::centred);

        // 4. Far-Right OUTPUT Hardware Jewels: Realistic 3D Chrome 1/4" PHONES Jack + Glowing Ruby POWER Jewel + Black Power Rocker!
        {
            // 1/4" Chrome PHONES Socket
            const float jx = 0.896f * fw, jy = 0.618f * fh;
            g.setColour(juce::Colours::black.withAlpha(0.70f));
            g.fillEllipse(jx - 11.0f, jy - 11.0f, 22.0f, 22.0f);
            juce::ColourGradient nutG(juce::Colour(0xFFEDF2F7), jx - 9.0f, jy - 9.0f, juce::Colour(0xFF68707C), jx + 9.0f, jy + 9.0f, false);
            g.setGradientFill(nutG);
            g.fillEllipse(jx - 9.5f, jy - 9.5f, 19.0f, 19.0f);
            g.setColour(juce::Colour(0xFF060709));
            g.fillEllipse(jx - 5.2f, jy - 5.2f, 10.4f, 10.4f);
            g.setColour(silk.withAlpha(0.82f));
            g.setFont(juce::FontOptions(6.8f, juce::Font::bold));
            g.drawText("PHONES", juce::Rectangle<float>(jx - 24.0f, jy - 24.0f, 48.0f, 10.0f), juce::Justification::centred);

            // Iconic Glowing Ruby-Orange POWER Pilot Lamp Jewel + Black Vertical Power Rocker!
            const float px = 0.946f * fw;
            drawHardwareDomeLed(g, px, 0.455f * fh, 6.2f, juce::Colour(0xFFFF4B1F), true);
            g.setColour(silk.withAlpha(0.88f));
            g.setFont(juce::FontOptions(6.8f, juce::Font::bold));
            g.drawText("POWER", juce::Rectangle<float>(px - 22.0f, 0.492f * fh, 44.0f, 11.0f), juce::Justification::centred);
            auto pwrSw = juce::Rectangle<float>(px - 8.5f, 0.548f * fh, 17.0f, 44.0f);
            g.setColour(juce::Colour(0xFF08090B));
            g.fillRoundedRectangle(pwrSw, 2.5f);
            juce::ColourGradient pG(juce::Colour(0xFF32363D), pwrSw.getTopLeft(), juce::Colour(0xFF0E1014), pwrSw.getBottomLeft(), false);
            g.setGradientFill(pG);
            g.fillRoundedRectangle(pwrSw.reduced(2.0f), 1.8f);
        }

        // 5. ICONIC BLACK-AND-SILVER "LARUS / monolith d" BADGE MOUNTED ON THE BOTTOM-RIGHT WALNUT WOOD APRON!
        {
            const float bw = 166.0f, bh = 54.0f;
            auto badge = juce::Rectangle<float>(fw - cheekW - bw - 26.0f, apronY + (fh - apronY - bh) * 0.5f, bw, bh);
            g.setColour(juce::Colours::black.withAlpha(0.62f));
            g.fillRoundedRectangle(badge.translated(2.0f, 4.0f), 4.5f);
            juce::ColourGradient bg(juce::Colour(0xFF282A30), badge.getTopLeft(), juce::Colour(0xFF101216), badge.getBottomLeft(), false);
            g.setGradientFill(bg);
            g.fillRoundedRectangle(badge, 4.5f);
            g.setColour(juce::Colours::white.withAlpha(0.28f));
            g.drawRoundedRectangle(badge.reduced(1.0f), 4.0f, 1.0f);
            g.setColour(juce::Colours::black.withAlpha(0.85f));
            g.drawRoundedRectangle(badge, 4.5f, 1.2f);

            g.setColour(juce::Colour(0xFFEAEFF5));
            g.setFont(juce::FontOptions(20.0f, juce::Font::bold));
            g.drawText("LARUS", badge.withHeight(28.0f).translated(0.0f, 4.0f), juce::Justification::centred);
            g.setColour(juce::Colour(0xFFBDC5D0));
            g.setFont(juce::FontOptions(12.5f, juce::Font::bold));
            g.drawText("monolith d", badge.withTop(badge.getY() + 28.0f).withHeight(22.0f), juce::Justification::centred);
        }
        return;
    }

    // === DEDICATED 1978 BLACK & ORANGE ARP 2600 PHOTOREALISTIC TOLEX SUITCASE (Model_Patchwerk2600) ===
    if (currentModel == Model_Patchwerk2600)
    {
        const float fw = static_cast<float>(w);
        const float fh = static_cast<float>(h);
        const int rimX = 14, rimTop = 10, rimBot = 14;

        // 1. Black Pebbled Tolex Suitcase Outer Cabinet (coarse matte vinyl texture!)
        renderPhotorealisticMetal(faceCache, { 0, 0, w, h },
                                  juce::Colour(0xFF1F2124), juce::Colour(0xFF111214), false, 0.062f, 901u);

        // Subtle Chrome Luggage Latches on Top Suitcase Rim!
        auto drawLatch = [&](float lx)
        {
            auto r = juce::Rectangle<float>(lx, 0.0f, 28.0f, 8.0f);
            juce::ColourGradient lg(juce::Colour(0xFFDFE4EB), r.getTopLeft(), juce::Colour(0xFF6B727D), r.getBottomLeft(), false);
            g.setGradientFill(lg);
            g.fillRoundedRectangle(r, 2.0f);
        };
        drawLatch(fw * 0.16f);
        drawLatch(fw * 0.81f);

        // 2. Recessed Matte Powder-Coated Black ARP Steel Faceplate + Deep Suitcase AO Shadow!
        auto panel = juce::Rectangle<float>(static_cast<float>(rimX), static_cast<float>(rimTop),
                                            fw - 2.0f * static_cast<float>(rimX), fh - static_cast<float>(rimTop + rimBot));
        renderPhotorealisticMetal(faceCache, panel.toNearestInt(),
                                  juce::Colour(0xFF1C1E23), juce::Colour(0xFF111317), false, 0.036f, 919u);
        drawRecessedPanelAO(g, panel, 11.0f);

        // 6 Machined Silver Panel Mounting Screws along left & right edges (just like the photo!)
        for (float sy : { 0.22f, 0.46f, 0.72f })
        {
            drawScrew(panel.getX() + 10.0f, sy * fh);
            drawScrew(panel.getRight() - 10.0f, sy * fh);
        }

        // 3. Signature Blazing ARP Vermilion-Orange Vertical Module Lines & Block Headers!
        const juce::Colour arpOrg(0xFFE64628);
        const juce::Colour arpWht(0xFFECEAE2);

        for (float rx : { 0.175f, 0.281f, 0.388f, 0.495f, 0.648f, 0.745f, 0.834f })
        {
            g.setColour(arpOrg.withAlpha(0.78f));
            g.drawVerticalLine(static_cast<int>(rx * fw), panel.getY() + 8.0f, 0.725f * fh);
        }

        auto drawArpBlock = [&](float rx, float ry, float rw, float rh, const char* txt)
        {
            auto r = juce::Rectangle<float>(rx * fw, ry * fh, rw * fw, rh * fh);
            g.setColour(arpOrg);
            g.fillRoundedRectangle(r, 1.8f);
            g.setColour(juce::Colour(0xFFFAF6F0));
            g.setFont(juce::FontOptions(6.6f, juce::Font::bold));
            g.drawFittedText(txt, r.reduced(2.0f, 1.0f).toNearestInt(), juce::Justification::centred, 2);
        };

        // Iconic Orange Module Header Blocks across the entire ARP 2600 faceplate!
        drawArpBlock(0.088f, 0.205f, 0.056f, 0.034f, "PREAMP");
        drawArpBlock(0.044f, 0.275f, 0.048f, 0.046f, "ENV\nFOLLOWER");
        drawArpBlock(0.098f, 0.275f, 0.056f, 0.046f, "RING\nMODULATOR");
        drawArpBlock(0.184f, 0.268f, 0.068f, 0.056f, "VOLTAGE CTRL\nOSC VCO-1");
        drawArpBlock(0.290f, 0.268f, 0.068f, 0.056f, "VOLTAGE CTRL\nOSC VCO-2");
        drawArpBlock(0.398f, 0.268f, 0.068f, 0.056f, "VOLTAGE CTRL\nOSC VCO-3");
        drawArpBlock(0.542f, 0.268f, 0.082f, 0.056f, "VOLTAGE CTRL\nFILTER 4012");
        drawArpBlock(0.654f, 0.270f, 0.082f, 0.040f, "ADSR ENV\nGENERATOR");
        drawArpBlock(0.664f, 0.318f, 0.062f, 0.032f, "AR ENV");
        drawArpBlock(0.754f, 0.268f, 0.064f, 0.056f, "VOLTAGE CTRL\nAMPLIFIER");
        drawArpBlock(0.840f, 0.274f, 0.046f, 0.036f, "MIXER");
        drawArpBlock(0.890f, 0.274f, 0.046f, 0.036f, "REVERB");

        // Bottom section orange banners
        drawArpBlock(0.308f, 0.728f, 0.066f, 0.024f, "NOISE GEN");
        drawArpBlock(0.420f, 0.728f, 0.112f, 0.024f, "VOLTAGE PROCESSORS");
        drawArpBlock(0.598f, 0.728f, 0.072f, 0.024f, "SAMPLE & HOLD");

        // Fanning Vermilion-Orange Routing Hairlines connecting orange header blocks down to sliders!
        g.setColour(arpOrg.withAlpha(0.72f));
        auto fanLines = [&](float srcX, float srcY, std::initializer_list<float> dstXs, float dstY)
        {
            for (float dx : dstXs)
                g.drawLine(srcX * fw, srcY * fh, dx * fw, dstY * fh, 0.9f);
        };
        fanLines(0.218f, 0.324f, { 0.197f, 0.241f }, 0.365f);
        fanLines(0.324f, 0.324f, { 0.301f, 0.333f, 0.365f }, 0.365f);
        fanLines(0.432f, 0.324f, { 0.431f }, 0.365f);
        fanLines(0.583f, 0.324f, { 0.519f, 0.555f, 0.591f }, 0.365f);
        fanLines(0.786f, 0.324f, { 0.779f, 0.815f }, 0.365f);

        // 4. HORIZONTAL ROW OF 22 GLEAMING 3.5mm CHROME PATCH JACKS + SOLID ORANGE NORMALLED SOURCE TAGS (y: 0.608..0.708)!
        static const char* kArpJackTags[22] = {
            "PRE",  "VCO1", "KYBD", "FM1",  "S&H",  "ADSR", "VCO2", "KYBD", "S&H",  "ADSR", "PWM",
            "VCO3", "KYBD", "NOIS", "RING", "VCO1", "VCO2", "VCO3", "ADSR", "AR",   "VCF",  "VCA"
        };
        const float jStart = 0.045f * fw;
        const float jEnd   = 0.935f * fw;
        const float jStep  = (jEnd - jStart) / 21.0f;
        const float jY     = 0.625f * fh;

        for (int j = 0; j < 22; ++j)
        {
            const float jx = jStart + static_cast<float>(j) * jStep;
            // Gleaming 3.5mm chrome jack nut + dark socket hole
            g.setColour(juce::Colours::black.withAlpha(0.75f));
            g.fillEllipse(jx - 6.8f, jY - 6.8f, 13.6f, 13.6f);
            juce::ColourGradient nut(juce::Colour(0xFFE8EDF4), jx - 5.5f, jY - 5.5f, juce::Colour(0xFF5A6270), jx + 5.5f, jY + 5.5f, false);
            g.setGradientFill(nut);
            g.fillEllipse(jx - 5.8f, jY - 5.8f, 11.6f, 11.6f);
            g.setColour(juce::Colour(0xFF060709));
            g.fillEllipse(jx - 3.0f, jY - 3.0f, 6.0f, 6.0f);

            // Solid vermilion-orange ARP source box directly underneath jack!
            auto tagR = juce::Rectangle<float>(jx - 13.5f, jY + 10.0f, 27.0f, 15.0f);
            g.setColour(arpOrg);
            g.fillRoundedRectangle(tagR, 1.5f);
            g.setColour(juce::Colour(0xFFFAF6F0));
            g.setFont(juce::FontOptions(6.0f, juce::Font::bold));
            g.drawText(kArpJackTags[j], tagR, juce::Justification::centred, false);
        }

        // 5. ICONIC TWIN PERFORATED BUILT-IN MONITOR SPEAKER GRILLES (Bottom-Left & Bottom-Right!)
        auto drawSpeakerGrille = [&](float rx, float ry, float rw, float rh)
        {
            const float x0 = rx * fw, y0 = ry * fh, gw = rw * fw, gh = rh * fh;
            const int cols = 14, rows = 6;
            const float dx = gw / static_cast<float>(cols);
            const float dy = gh / static_cast<float>(rows);
            for (int r = 0; r < rows; ++r)
            {
                for (int c = 0; c < cols; ++c)
                {
                    const float hx = x0 + (static_cast<float>(c) + 0.5f) * dx;
                    const float hy = y0 + (static_cast<float>(r) + 0.5f) * dy;
                    g.setColour(juce::Colours::white.withAlpha(0.08f));
                    g.fillEllipse(hx - 3.0f, hy - 2.3f, 6.0f, 6.0f);
                    g.setColour(juce::Colour(0xFF050608));
                    g.fillEllipse(hx - 2.8f, hy - 2.8f, 5.6f, 5.6f);
                }
            }
        };
        drawSpeakerGrille(0.095f, 0.768f, 0.175f, 0.155f);
        drawSpeakerGrille(0.715f, 0.768f, 0.185f, 0.155f);

        // Signature White + Orange "PATCHWERK 2600" Silkscreen directly over the right monitor speaker grille!
        {
            auto logoR = juce::Rectangle<float>(0.715f * fw, 0.818f * fh, 0.185f * fw, 24.0f);
            g.setColour(juce::Colour(0xFF14161A).withAlpha(0.82f));
            g.fillRoundedRectangle(logoR.reduced(14.0f, 1.0f), 2.0f);
            g.setFont(juce::FontOptions(14.0f, juce::Font::bold));
            g.setColour(arpWht);
            g.drawText("PATCHWERK", logoR.withTrimmedRight(56.0f), juce::Justification::centredRight);
            g.setColour(arpOrg);
            g.drawText("2600", logoR.withLeft(logoR.getRight() - 52.0f), juce::Justification::centredLeft);

            g.setColour(arpWht.withAlpha(0.75f));
            g.setFont(juce::FontOptions(7.2f, juce::Font::bold));
            g.drawText("LARUS INSTRUMENTS, INC.  SEMI-MODULAR",
                       juce::Rectangle<float>(0.700f * fw, 0.922f * fh, 0.215f * fw, 12.0f), juce::Justification::centred);
        }

        // Far-Right Power Ruby LED + Black Power Switch + 1/4" STEREO PHONES Chrome Socket!
        {
            const float px = 0.944f * fw;
            drawHardwareDomeLed(g, px, 0.698f * fh, 4.5f, juce::Colour(0xFFFF3020), true);
            g.setColour(arpWht.withAlpha(0.85f));
            g.setFont(juce::FontOptions(6.5f, juce::Font::bold));
            g.drawText("POWER", juce::Rectangle<float>(px - 18.0f, 0.728f * fh, 36.0f, 10.0f), juce::Justification::centred);
            auto pSw = juce::Rectangle<float>(px - 6.0f, 0.762f * fh, 12.0f, 26.0f);
            g.setColour(juce::Colour(0xFF07080A));
            g.fillRoundedRectangle(pSw, 2.0f);
            g.setColour(juce::Colour(0xFF2B2E35));
            g.fillRoundedRectangle(pSw.reduced(2.0f), 1.5f);

            const float jy = 0.878f * fh;
            g.setColour(juce::Colours::black.withAlpha(0.75f));
            g.fillEllipse(px - 10.0f, jy - 10.0f, 20.0f, 20.0f);
            juce::ColourGradient phNut(juce::Colour(0xFFECF1F7), px - 8.5f, jy - 8.5f, juce::Colour(0xFF5F6773), px + 8.5f, jy + 8.5f, false);
            g.setGradientFill(phNut);
            g.fillEllipse(px - 8.8f, jy - 8.8f, 17.6f, 17.6f);
            g.setColour(juce::Colour(0xFF060709));
            g.fillEllipse(px - 4.8f, jy - 4.8f, 9.6f, 9.6f);
            g.setColour(arpWht.withAlpha(0.80f));
            g.drawText("PHONES", juce::Rectangle<float>(px - 20.0f, jy + 12.0f, 40.0f, 10.0f), juce::Justification::centred);
        }
        return;
    }

    // === DEDICATED 1978 KORG MS-20 PHOTOREALISTIC SLANTED STEEL SEMI-MODULAR FACEPLATE (Model_Viper20) ===
    if (currentModel == Model_Viper20)
    {
        const float fw = static_cast<float>(w);
        const float fh = static_cast<float>(h);
        const int cheekWi  = 14;
        const int topHoodi = 16;
        const int botRimi  = 8;
        const float cheekW  = static_cast<float>(cheekWi);
        const float topHood = static_cast<float>(topHoodi);

        // 1. Folded Matte-Black Steel Top Hood & Side End-Cheeks (with 4 authentic rubber top bumpers!)
        renderPhotorealisticMetal(faceCache, { 0, 0, w, h },
                                  juce::Colour(0xFF1D2025), juce::Colour(0xFF0E1014), false, 0.030f, 941u);
        for (float bx : { 0.16f, 0.36f, 0.58f, 0.77f })
        {
            auto padR = juce::Rectangle<float>(bx * fw, 3.0f, 34.0f, 10.0f);
            g.setColour(juce::Colour(0xFF0A0B0E));
            g.fillRoundedRectangle(padR.translated(0.0f, 1.5f), 2.5f);
            juce::ColourGradient pg(juce::Colour(0xFF343840), padR.getTopLeft(), juce::Colour(0xFF16181D), padR.getBottomLeft(), false);
            g.setGradientFill(pg);
            g.fillRoundedRectangle(padR, 2.2f);
            g.setColour(juce::Colours::white.withAlpha(0.14f));
            g.drawHorizontalLine(4, padR.getX() + 2.0f, padR.getRight() - 2.0f);
        }

        // Subtle machined anodized sheen along angled left & right black side cheeks
        juce::ColourGradient cL(juce::Colour(0xFF2E323A), 0.0f, 0.0f, juce::Colour(0xFF0F1115), cheekW, 0.0f, false);
        g.setGradientFill(cL);
        g.fillRect(0.0f, 0.0f, cheekW, fh);
        juce::ColourGradient cR(juce::Colour(0xFF0F1115), fw - cheekW, 0.0f, juce::Colour(0xFF2E323A), fw, 0.0f, false);
        g.setGradientFill(cR);
        g.fillRect(fw - cheekW, 0.0f, cheekW, fh);

        // 2. Satin Charcoal-Slate Painted Steel Front Panel + Subtle Studio Sheen + Feathered Recessed AO!
        auto panel = juce::Rectangle<float>(cheekW, topHood, fw - 2.0f * cheekW, fh - topHood - static_cast<float>(botRimi));
        renderPhotorealisticMetal(faceCache, panel.toNearestInt(),
                                  juce::Colour(0xFF242932), juce::Colour(0xFF15181F), false, 0.028f, 953u);
        // Subtle soft studio reflection across upper-right patchbay steel (just like the photo!)
        juce::ColourGradient sheen(juce::Colour(0xFF9EB4CC).withAlpha(0.075f), fw * 0.72f, topHood,
                                   juce::Colours::transparentBlack, fw * 0.35f, fh * 0.75f, true);
        g.setGradientFill(sheen);
        g.fillRect(panel);
        drawRecessedPanelAO(g, panel, 10.0f);

        // 6 Authentic Panel Mounting Screws (3 left edge, 3 right edge)
        for (float sy : { 0.14f, 0.50f, 0.86f })
        {
            drawScrew(panel.getX() + 7.5f, sy * fh);
            drawScrew(panel.getRight() - 7.5f, sy * fh);
        }

        // 3. CRISP WHITE KORG MS-20 ARCHITECTURAL GRID LINES (Exact 7-Column Left Synthesis Section!)
        const juce::Colour msLine(0xFFD6DCE4);
        const juce::Colour msTxt(0xFFECEFF4);
        const float gridTop = 0.048f * fh;
        const float gridBot = 0.966f * fh;

        g.setColour(msLine.withAlpha(0.62f));
        // Outer synthesis grid top & bottom hairlines
        g.drawHorizontalLine(static_cast<int>(gridTop), 0.018f * fw, 0.560f * fw);
        g.drawHorizontalLine(static_cast<int>(gridBot), 0.018f * fw, 0.980f * fw);
        // Vertical column hairlines
        for (float rx : { 0.018f, 0.088f, 0.158f, 0.228f, 0.304f, 0.380f, 0.494f, 0.560f })
            g.drawVerticalLine(static_cast<int>(rx * fw), gridTop, gridBot);

        // Internal horizontal module dividers (exact photo proportions!)
        g.drawHorizontalLine(static_cast<int>(0.738f * fh), 0.018f * fw, 0.158f * fw); // VCO1/2 -> PORTAMENTO / MASTER TUNE
        g.drawHorizontalLine(static_cast<int>(0.540f * fh), 0.158f * fw, 0.380f * fw); // MIXER/HPF/LPF -> FREQ/CUTOFF MOD
        g.drawHorizontalLine(static_cast<int>(0.350f * fh), 0.380f * fw, 0.494f * fw); // VCA -> MG + EG1
        g.drawVerticalLine(static_cast<int>(0.437f * fw), 0.350f * fh, gridBot);        // Split MG | EG1

        // Crisp White MS-20 Section Headers!
        auto drawMsHdr = [&](float rx0, float rx1, float ry, const char* txt, float fs = 6.7f)
        {
            g.setColour(msTxt.withAlpha(0.90f));
            g.setFont(juce::FontOptions(fs, juce::Font::bold));
            g.drawFittedText(txt, juce::Rectangle<float>(rx0 * fw + 2.0f, ry * fh, (rx1 - rx0) * fw - 4.0f, 24.0f).toNearestInt(),
                             juce::Justification::centredTop, 2);
        };
        drawMsHdr(0.018f, 0.088f, 0.056f, "VOLTAGE CONTROLLED\nOSCILLATOR 1", 6.1f);
        drawMsHdr(0.088f, 0.158f, 0.056f, "VOLTAGE CONTROLLED\nOSCILLATOR 2", 6.1f);
        drawMsHdr(0.158f, 0.228f, 0.062f, "VCO MIXER", 6.8f);
        drawMsHdr(0.228f, 0.304f, 0.056f, "VOLTAGE CONTROLLED\nHIGHPASS FILTER", 6.1f);
        drawMsHdr(0.304f, 0.380f, 0.056f, "VOLTAGE CONTROLLED\nLOWPASS FILTER", 6.1f);
        drawMsHdr(0.380f, 0.494f, 0.060f, "VOLTAGE CONTROLLED AMPLIFIER", 6.6f);
        drawMsHdr(0.494f, 0.560f, 0.056f, "ENVELOPE\nGENERATOR 2", 6.4f);

        drawMsHdr(0.018f, 0.088f, 0.744f, "PORTAMENTO", 6.5f);
        drawMsHdr(0.088f, 0.158f, 0.744f, "MASTER TUNE", 6.5f);
        drawMsHdr(0.158f, 0.228f, 0.548f, "FREQUENCY\nMODULATION", 6.2f);
        drawMsHdr(0.228f, 0.304f, 0.548f, "CUTOFF FREQ\nMODULATION", 6.2f);
        drawMsHdr(0.304f, 0.380f, 0.548f, "CUTOFF FREQ\nMODULATION", 6.2f);
        drawMsHdr(0.380f, 0.437f, 0.360f, "MODULATION\nGENERATOR", 6.1f);
        drawMsHdr(0.437f, 0.494f, 0.360f, "ENVELOPE\nGENERATOR 1", 6.1f);

        // Iconic White Op-Amp Triangle Schematic inside VOLTAGE CONTROLLED AMPLIFIER (`—▷—` + `EG 2 & EXT`)!
        {
            const float vx = 0.437f * fw;
            const float vy = 0.145f * fh;
            g.setColour(msLine.withAlpha(0.82f));
            g.drawLine(vx - 30.0f, vy, vx - 12.0f, vy, 1.15f);
            g.drawLine(vx + 12.0f, vy, vx + 30.0f, vy, 1.15f);
            g.drawLine(vx, vy + 9.0f, vx, vy + 22.0f, 1.0f);
            juce::Path tri;
            tri.startNewSubPath(vx - 12.0f, vy - 11.0f);
            tri.lineTo(vx + 12.0f, vy);
            tri.lineTo(vx - 12.0f, vy + 11.0f);
            tri.closeSubPath();
            g.strokePath(tri, juce::PathStrokeType(1.25f));
            g.setFont(juce::FontOptions(6.5f, juce::Font::bold));
            g.drawText("EG 2 & EXT", juce::Rectangle<float>(vx - 36.0f, vy + 23.0f, 72.0f, 11.0f), juce::Justification::centred);
        }

        // Iconic Red Modulation Generator Blinking Pilot LED above MG WAVE knob!
        drawHardwareDomeLed(g, 0.4085f * fw, 0.472f * fh, 3.2f, juce::Colour(0xFFFF3224), true);

        // 4. RIGHT SEMI-MODULAR PATCHBAY MATRIX (x: 0.568..0.976, y: 0.048..0.668)!
        auto drawHexJack = [&](float jx, float jy, const char* topLbl = nullptr, const char* botLbl = nullptr)
        {
            // Real Blender 4.3 Cycles 3D Switchcraft 1/4" Chrome Hex-Nut Patchbay Jack!
            ArturiaHardwareSprites::drawPatchJack(g, jx, jy, 9.2f, false);

            g.setFont(juce::FontOptions(5.6f, juce::Font::bold));
            g.setColour(msTxt.withAlpha(0.78f));
            if (topLbl)
                g.drawText(topLbl, juce::Rectangle<float>(jx - 24.0f, jy - 20.5f, 48.0f, 10.0f), juce::Justification::centred, false);
            if (botLbl)
                g.drawText(botLbl, juce::Rectangle<float>(jx - 24.0f, jy + 10.5f, 48.0f, 10.0f), juce::Justification::centred, false);
        };

        auto drawDiagBox = [&](float rx, float ry, float rw, float rh, const char* txt)
        {
            auto r = juce::Rectangle<float>(rx * fw, ry * fh, rw * fw, rh * fh);
            g.setColour(msLine.withAlpha(0.55f));
            g.drawRect(r, 0.9f);
            g.setColour(msTxt.withAlpha(0.78f));
            g.setFont(juce::FontOptions(5.7f, juce::Font::bold));
            g.drawFittedText(txt, r.reduced(2.0f, 1.0f).toNearestInt(), juce::Justification::centred, 3);
        };

        // Top patchbay schematic signal-flow boxes (VCO 1 -> VCO 2 -> MIXER -> HPF -> LPF -> VCA!)
        drawDiagBox(0.576f, 0.068f, 0.044f, 0.070f, "VCO 1");
        drawDiagBox(0.628f, 0.068f, 0.044f, 0.070f, "VCO 2");
        drawDiagBox(0.680f, 0.068f, 0.040f, 0.070f, "VCO\nMIXER");
        drawDiagBox(0.728f, 0.068f, 0.044f, 0.070f, "VC\nHPF");
        drawDiagBox(0.780f, 0.068f, 0.044f, 0.070f, "VC\nLPF");
        g.setColour(msLine.withAlpha(0.45f));
        for (float lx : { 0.620f, 0.672f, 0.720f, 0.772f })
            g.drawLine(lx * fw, 0.103f * fh, (lx + 0.008f) * fw, 0.103f * fh, 1.0f);

        // Row 1 Patchbay Jacks (y = 0.215)
        drawHexJack(0.594f * fw, 0.215f * fh, "TOTAL",   "-5V/+5V");
        drawHexJack(0.642f * fw, 0.215f * fh, "FREQ",    "-5V/+5V");
        drawHexJack(0.690f * fw, 0.215f * fh, "EXT IN",  "3VPP");
        drawHexJack(0.738f * fw, 0.215f * fh, "HPF CUT", "-5V/+5V");
        drawHexJack(0.786f * fw, 0.215f * fh, "LPF CUT", "-5V/+5V");
        drawHexJack(0.946f * fw, 0.115f * fh, "SIG OUT", nullptr);
        drawHexJack(0.946f * fw, 0.215f * fh, "PHONES",  nullptr);

        // Middle Patchbay Boxes (MOD GEN, EG1, EG2, S&H, NOISE) + Row 2 & Row 3 Jacks!
        drawDiagBox(0.614f, 0.308f, 0.056f, 0.056f, "MODULATION\nGENERATOR");
        drawDiagBox(0.724f, 0.308f, 0.052f, 0.056f, "ENVELOPE\nGEN 1");
        drawDiagBox(0.782f, 0.308f, 0.052f, 0.056f, "ENVELOPE\nGEN 2");
        drawDiagBox(0.614f, 0.525f, 0.052f, 0.052f, "SAMPLE\n& HOLD");
        drawDiagBox(0.808f, 0.525f, 0.052f, 0.052f, "NOISE\nGEN");

        // Row 2 Jacks (y = 0.345)
        drawHexJack(0.594f * fw, 0.345f * fh, "OUT",     nullptr);
        drawHexJack(0.696f * fw, 0.345f * fh, "MG OUT",  nullptr);
        drawHexJack(0.860f * fw, 0.345f * fh, "REV OUT", nullptr);
        drawHexJack(0.904f * fw, 0.345f * fh, "VCO CV",  nullptr);
        drawHexJack(0.946f * fw, 0.345f * fh, "KBD CV",  nullptr);

        // Row 3 Jacks (y = 0.445)
        drawHexJack(0.630f * fw, 0.445f * fh, "CLK",     nullptr);
        drawHexJack(0.696f * fw, 0.445f * fh, "REV OUT", nullptr);
        drawHexJack(0.746f * fw, 0.445f * fh, "EG1 TRG", nullptr);
        drawHexJack(0.796f * fw, 0.445f * fh, "EG2 OUT", nullptr);
        drawHexJack(0.860f * fw, 0.445f * fh, "PINK",    nullptr);
        drawHexJack(0.904f * fw, 0.445f * fh, "WHITE",   nullptr);
        drawHexJack(0.946f * fw, 0.445f * fh, "TRG OUT", nullptr);

        // Row 4 Jacks (y = 0.558)
        drawHexJack(0.594f * fw, 0.558f * fh, "S&H IN",  nullptr);
        drawHexJack(0.696f * fw, 0.558f * fh, "S&H OUT", nullptr);
        drawHexJack(0.746f * fw, 0.558f * fh, "VCA IN",  nullptr);
        drawHexJack(0.786f * fw, 0.558f * fh, "VCA OUT", nullptr);
        drawHexJack(0.880f * fw, 0.558f * fh, "WHEEL",   nullptr);
        drawHexJack(0.946f * fw, 0.558f * fh, "SW OUT",  nullptr);

        // 5. BOTTOM-RIGHT EXTERNAL SIGNAL PROCESSOR (ESP) SECTION (y: 0.652..0.966)!
        g.setColour(msLine.withAlpha(0.62f));
        g.drawHorizontalLine(static_cast<int>(0.652f * fh), 0.560f * fw, 0.980f * fw);
        g.drawVerticalLine(static_cast<int>(0.980f * fw), gridTop, gridBot);

        g.setColour(msTxt.withAlpha(0.90f));
        g.setFont(juce::FontOptions(7.2f, juce::Font::bold));
        g.drawText("EXTERNAL SIGNAL PROCESSOR", juce::Rectangle<float>(0.570f * fw, 0.656f * fh, 0.290f * fw, 12.0f), juce::Justification::centredLeft);

        // ESP Patch Jacks & Miniature Block Diagrams (y = 0.728)
        drawHexJack(0.594f * fw, 0.728f * fh, "SIG IN",  nullptr);
        drawHexJack(0.656f * fw, 0.728f * fh, "OUT",     nullptr);
        drawDiagBox(0.676f, 0.704f, 0.042f, 0.048f, "BPF");
        drawHexJack(0.738f * fw, 0.728f * fh, "BPF OUT", nullptr);
        drawDiagBox(0.758f, 0.704f, 0.044f, 0.048f, "F-V\nCONV");
        drawHexJack(0.822f * fw, 0.728f * fh, "CV OUT",  nullptr);
        drawDiagBox(0.842f, 0.704f, 0.046f, 0.048f, "ENV\nFOLL");
        drawHexJack(0.906f * fw, 0.728f * fh, "ENV OUT", nullptr);
        drawHexJack(0.946f * fw, 0.728f * fh, "TRG OUT", nullptr);

        // 6. ICONIC BOLD WHITE BOTTOM-RIGHT "VIPER 20 / SYNTHESIZER" LOGO (Exact Korg MS-20 corner badge!)
        {
            auto badgeR = juce::Rectangle<float>(0.858f * fw, 0.800f * fh, 0.118f * fw, 0.155f * fh);
            g.setColour(juce::Colour(0xFFF0F4FA));
            g.setFont(juce::FontOptions(22.0f, juce::Font::bold));
            g.drawText("VIPER 20", badgeR.withHeight(badgeR.getHeight() * 0.56f), juce::Justification::centredRight, false);
            g.setColour(juce::Colour(0xFFD2DAE6));
            g.setFont(juce::FontOptions(11.0f, juce::Font::bold));
            g.drawText("SYNTHESIZER", badgeR.withTop(badgeR.getY() + badgeR.getHeight() * 0.54f), juce::Justification::centredRight, false);
        }

        // 7. REALISTIC DRAPED 3D BLACK PATCH CABLES (Strictly inside the upper patchbay jack field, never obstructing knobs!)
        auto drawMsCable = [&](juce::Point<float> p0, juce::Point<float> p1, float sagPx, juce::Colour cordCol)
        {
            juce::Point<float> ctrl((p0.x + p1.x) * 0.5f, std::max(p0.y, p1.y) + sagPx);
            juce::Path cable;
            cable.startNewSubPath(p0);
            cable.quadraticTo(ctrl, p1);

            // Soft grounded shadow onto steel faceplate
            g.setColour(juce::Colours::black.withAlpha(0.55f));
            g.strokePath(cable, juce::PathStrokeType(7.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded),
                         juce::AffineTransform::translation(3.0f, 6.5f));
            // Outer rubber cable jacket
            g.setColour(cordCol.darker(0.55f));
            g.strokePath(cable, juce::PathStrokeType(5.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            g.setColour(cordCol);
            g.strokePath(cable, juce::PathStrokeType(3.8f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            // Subtle glossy PVC specular glint along top of cable
            g.setColour(juce::Colours::white.withAlpha(0.24f));
            g.strokePath(cable, juce::PathStrokeType(1.1f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded),
                         juce::AffineTransform::translation(-0.6f, -1.0f));

            // Molded 1/4" plug caps seated cleanly over both sockets
            for (auto pt : { p0, p1 })
            {
                g.setColour(juce::Colours::black.withAlpha(0.75f));
                g.fillEllipse(pt.x - 7.5f, pt.y - 6.5f, 15.0f, 15.0f);
                juce::ColourGradient plug(juce::Colour(0xFF3E4658), pt.x - 6.0f, pt.y - 6.0f,
                                          juce::Colour(0xFF0E1118), pt.x + 6.0f, pt.y + 6.0f, false);
                g.setGradientFill(plug);
                g.fillEllipse(pt.x - 6.6f, pt.y - 6.6f, 13.2f, 13.2f);
                g.setColour(juce::Colours::white.withAlpha(0.22f));
                g.drawEllipse(pt.x - 6.0f, pt.y - 6.0f, 12.0f, 12.0f, 0.9f);
            }
        };

        drawMsCable({ 0.594f * fw, 0.345f * fh }, { 0.860f * fw, 0.445f * fh }, 48.0f, juce::Colour(0xFF1F2430));
        drawMsCable({ 0.630f * fw, 0.445f * fh }, { 0.904f * fw, 0.345f * fh }, 62.0f, juce::Colour(0xFF232938));
        return;
    }

    // === DEDICATED 1982 ROLAND TB-303 PHOTOREALISTIC BRUSHED-SILVER CHASSIS (Model_Acidline303) ===
    if (currentModel == Model_Acidline303)
    {
        const float fw = static_cast<float>(w);
        const float fh = static_cast<float>(h);
        const juce::Colour tbInk(0xFF1A1C1F);

        // 1. Satin Warm Silver-Grey Molded ABS Chassis (authentic TB-303 metallic silver finish!)
        renderPhotorealisticMetal(faceCache, { 0, 0, w, h },
                                  juce::Colour(0xFFD2D2CC), juce::Colour(0xFFB4B4AE), false, 0.022f, 967u);
        // Subtle 3D outer rim chamfer bevel
        g.setColour(juce::Colours::white.withAlpha(0.65f));
        g.drawHorizontalLine(1, 2.0f, fw - 2.0f);
        g.drawVerticalLine(1, 2.0f, fh - 2.0f);
        g.setColour(juce::Colours::black.withAlpha(0.38f));
        g.drawRect(0.0f, 0.0f, fw, fh, 2.0f);

        // 2. Iconic Molded Horizontal Seam Grooves separating the 3 TB-303 chassis tiers!
        auto drawGroove = [&](float gy)
        {
            g.setColour(juce::Colour(0xFF6B6D69));
            g.fillRect(4.0f, gy, fw - 8.0f, 2.2f);
            g.setColour(juce::Colours::white.withAlpha(0.62f));
            g.drawHorizontalLine(static_cast<int>(gy) + 2, 4.0f, fw - 4.0f);
        };
        drawGroove(0.200f * fh);
        drawGroove(0.494f * fh);

        // 3. TIER 1 TOP STRIP: Rear-Jack Arrows + Bold "LARUS" Left + Vertical Dividers + "Bass Line" Right!
        g.setColour(tbInk);
        g.setFont(juce::FontOptions(7.2f, juce::Font::bold));
        g.drawText("MIX IN        WAVEFORM        SYNC IN",
                   juce::Rectangle<float>(0.028f * fw, 0.024f * fh, 0.215f * fw, 14.0f), juce::Justification::centredLeft);
        g.drawText("CV     GATE   HEADPHONE   OUTPUT     DC 9V",
                   juce::Rectangle<float>(0.715f * fw, 0.024f * fh, 0.265f * fw, 14.0f), juce::Justification::centredRight);

        // Vertical hairlines framing the 6 top control knobs!
        g.setColour(tbInk.withAlpha(0.75f));
        g.drawVerticalLine(static_cast<int>(0.256f * fw), 0.022f * fh, 0.188f * fh);
        g.drawVerticalLine(static_cast<int>(0.706f * fw), 0.022f * fh, 0.188f * fh);

        // Bold Dark "LARUS" Brand Mark Left + Iconic "Bass Line" Right!
        g.setColour(tbInk);
        g.setFont(juce::FontOptions(28.0f, juce::Font::bold));
        g.drawText("LARUS", juce::Rectangle<float>(0.036f * fw, 0.068f * fh, 0.200f * fw, 0.115f * fh), juce::Justification::centredLeft);
        g.setFont(juce::FontOptions(26.0f, juce::Font::bold));
        g.drawText("Bass Line", juce::Rectangle<float>(0.720f * fw, 0.068f * fh, 0.248f * fw, 0.115f * fh), juce::Justification::centredRight);

        // 4. TIER 2 MIDDLE DECK: "AL-303 / Computer Controlled" Typography + Selector Legends!
        {
            const float lx = 0.548f * fw, ly = 0.298f * fh, lw = 0.235f * fw;
            g.setColour(tbInk);
            g.setFont(juce::FontOptions(26.0f, juce::Font::bold));
            g.drawText("AL-303", juce::Rectangle<float>(lx, ly, lw, 32.0f), juce::Justification::centredRight);
            g.fillRect(lx + 10.0f, ly + 36.0f, lw - 10.0f, 1.6f);
            g.setFont(juce::FontOptions(17.5f, juce::Font::plain));
            g.drawText("Computer Controlled", juce::Rectangle<float>(lx, ly + 40.0f, lw, 26.0f), juce::Justification::centredRight);

            // Subtle authentic printed legends beside TEMPO / VOLUME
            g.setFont(juce::FontOptions(6.8f, juce::Font::bold));
            g.drawText("SLOW                 FAST", juce::Rectangle<float>(0.088f * fw, 0.452f * fh, 0.118f * fw, 12.0f), juce::Justification::centred);
            g.drawText("POWER SW OFF        MAX", juce::Rectangle<float>(0.795f * fw, 0.452f * fh, 0.145f * fw, 12.0f), juce::Justification::centred);
        }

        // 5. TIER 3 BOTTOM RECESSED SEQUENCER FRAME!
        auto seqFrame = juce::Rectangle<float>(0.016f * fw, 0.514f * fh, 0.968f * fw, 0.448f * fh);
        g.setColour(juce::Colour(0xFF727470));
        g.drawRoundedRectangle(seqFrame.expanded(1.5f), 2.5f, 1.5f);
        g.setColour(tbInk);
        g.drawRect(seqFrame, 1.2f);
        // Dark header strip over PITCH MODE & left/right framing dividers
        g.fillRect(0.118f * fw, 0.524f * fh, 0.092f * fw, 16.0f);
        g.setColour(juce::Colours::white);
        g.setFont(juce::FontOptions(7.6f, juce::Font::bold));
        g.drawText("PITCH MODE", juce::Rectangle<float>(0.118f * fw, 0.524f * fh, 0.092f * fw, 16.0f), juce::Justification::centred);

        g.setColour(tbInk);
        g.drawRect(0.022f * fw, 0.524f * fh, 0.094f * fw, 0.168f * fh, 1.0f);
        g.drawRect(0.022f * fw, 0.696f * fh, 0.094f * fw, 0.252f * fh, 1.0f);
        g.drawRect(0.118f * fw, 0.524f * fh, 0.092f * fw, 0.424f * fh, 1.0f);
        g.drawRect(0.872f * fw, 0.524f * fh, 0.106f * fw, 0.168f * fh, 1.0f);
        g.drawRect(0.872f * fw, 0.696f * fh, 0.106f * fw, 0.252f * fh, 1.0f);

        g.setFont(juce::FontOptions(6.8f, juce::Font::bold));
        g.drawText("D.C.  BAR RESET", juce::Rectangle<float>(0.024f * fw, 0.528f * fh, 0.090f * fw, 12.0f), juce::Justification::centred);
        g.drawText("D.S.",            juce::Rectangle<float>(0.874f * fw, 0.700f * fh, 0.102f * fw, 12.0f), juce::Justification::centred);
        g.drawText("BACK",            juce::Rectangle<float>(0.874f * fw, 0.528f * fh, 0.102f * fw, 12.0f), juce::Justification::centred);

        acidStripBounds = { 0.214f * fw, 0.524f * fh, 0.654f * fw, 0.424f * fh };
        return;
    }

    // === DEDICATED 1982 ROLAND SH-101 PHOTOREALISTIC BATTLESHIP-GREY ABS CHASSIS (Model_Pulse101) ===
    if (currentModel == Model_Pulse101)
    {
        const float fw = static_cast<float>(w);
        const float fh = static_cast<float>(h);
        const juce::Colour shInk(0xFFECEFE8);
        const juce::Colour shGroove(0xFF222422);

        // 1. Authentic Warm Battleship-Grey Matte Molded ABS Body!
        renderPhotorealisticMetal(faceCache, { 0, 0, w, h },
                                  juce::Colour(0xFF595B56), juce::Colour(0xFF454743), false, 0.024f, 977u);

        // Top dark recessed rear-jack rail (y: 0.000..0.102)
        renderPhotorealisticMetal(faceCache, { 0, 0, w, static_cast<int>(0.102f * fh) },
                                  juce::Colour(0xFF3E403D), juce::Colour(0xFF2D2F2C), false, 0.022f, 983u);
        g.setColour(juce::Colours::black.withAlpha(0.70f));
        g.fillRect(0.0f, 0.102f * fh, fw, 2.5f);
        g.setColour(juce::Colours::white.withAlpha(0.16f));
        g.drawHorizontalLine(static_cast<int>(0.102f * fh) + 3, 0.0f, fw);

        // Top rear-panel jacks & crisp white legends (exact photo placement!)
        auto drawTopJack = [&](float rx, const char* lbl)
        {
            const float jx = rx * fw, jy = 0.036f * fh;
            g.setColour(juce::Colour(0xFF141618));
            g.fillEllipse(jx - 7.5f, jy - 7.5f, 15.0f, 15.0f);
            g.setColour(juce::Colour(0xFF8C929A));
            g.drawEllipse(jx - 6.8f, jy - 6.8f, 13.6f, 13.6f, 1.4f);
            g.setColour(juce::Colour(0xFF060708));
            g.fillEllipse(jx - 3.8f, jy - 3.8f, 7.6f, 7.6f);
            g.setColour(shInk.withAlpha(0.84f));
            g.setFont(juce::FontOptions(6.2f, juce::Font::bold));
            g.drawText(lbl, juce::Rectangle<float>(jx - 26.0f, jy + 10.0f, 52.0f, 12.0f), juce::Justification::centred, false);
        };
        g.setColour(shInk.withAlpha(0.82f));
        g.setFont(juce::FontOptions(6.5f, juce::Font::bold));
        g.drawText("MODULATION GRIP", juce::Rectangle<float>(0.024f * fw, 0.056f * fh, 0.120f * fw, 12.0f), juce::Justification::centredLeft);
        drawTopJack(0.655f, "DC IN");
        drawTopJack(0.702f, "EXT CLK");
        drawTopJack(0.742f, "HOLD");
        drawTopJack(0.785f, "CV IN");
        drawTopJack(0.822f, "GATE IN");
        drawTopJack(0.862f, "CV OUT");
        drawTopJack(0.900f, "GATE OUT");
        drawTopJack(0.936f, "PHONES");
        drawTopJack(0.968f, "OUTPUT");

        // 2. Main Synthesis Panel Recessed Molded Gridlines (y: 0.114..0.692)!
        const float topY = 0.114f * fh;
        const float hdrY = 0.178f * fh;
        const float botY = 0.692f * fh;
        g.setColour(shGroove);
        g.drawHorizontalLine(static_cast<int>(topY), 0.016f * fw, 0.984f * fw);
        g.drawHorizontalLine(static_cast<int>(hdrY), 0.016f * fw, 0.984f * fw);
        g.drawHorizontalLine(static_cast<int>(botY), 0.016f * fw, 0.984f * fw);
        g.setColour(juce::Colours::white.withAlpha(0.14f));
        g.drawHorizontalLine(static_cast<int>(botY) + 1, 0.016f * fw, 0.984f * fw);

        for (float rx : { 0.016f, 0.104f, 0.208f, 0.394f, 0.580f, 0.742f, 0.788f, 0.984f })
        {
            g.setColour(shGroove);
            g.drawVerticalLine(static_cast<int>(rx * fw), topY, botY);
            g.setColour(juce::Colours::white.withAlpha(0.08f));
            g.drawVerticalLine(static_cast<int>(rx * fw) + 1, topY, botY);
        }

        // Bold Clean White SH-101 Section Titles in Header Strip!
        auto drawShHdr = [&](float rx0, float rx1, const char* title)
        {
            g.setColour(shInk.withAlpha(0.94f));
            g.setFont(juce::FontOptions(11.5f, juce::Font::bold));
            g.drawText(title, juce::Rectangle<float>(rx0 * fw, topY + 2.0f, (rx1 - rx0) * fw, hdrY - topY - 4.0f), juce::Justification::centred);
        };
        drawShHdr(0.104f, 0.208f, "MODULATOR");
        drawShHdr(0.208f, 0.394f, "VCO");
        drawShHdr(0.394f, 0.580f, "SOURCE MIXER");
        drawShHdr(0.580f, 0.742f, "VCF");
        drawShHdr(0.742f, 0.788f, "VCA");
        drawShHdr(0.788f, 0.984f, "ENV");

        // 3. Lower Deck Strip: POWER Switch + SEQUENCER / ARPEGGIO Brackets + Iconic Striped "PULSE-101" Logo!
        {
            // Far-left authentic black POWER pushbutton + glowing red horizontal LED
            auto pLed = juce::Rectangle<float>(0.044f * fw - 6.0f, 0.740f * fh, 12.0f, 4.5f);
            g.setColour(juce::Colour(0xFF101214));
            g.fillRect(pLed.expanded(1.2f));
            g.setColour(juce::Colour(0xFFFF3628));
            g.fillRect(pLed);
            auto pBtn = juce::Rectangle<float>(0.044f * fw - 14.0f, 0.772f * fh, 28.0f, 22.0f);
            g.setColour(juce::Colour(0xFF0A0B0D));
            g.fillRect(pBtn.expanded(2.0f));
            juce::ColourGradient pbg(juce::Colour(0xFF34373C), pBtn.getTopLeft(), juce::Colour(0xFF121417), pBtn.getBottomLeft(), false);
            g.setGradientFill(pbg);
            g.fillRect(pBtn);
            g.setColour(shInk.withAlpha(0.90f));
            g.setFont(juce::FontOptions(7.6f, juce::Font::bold));
            g.drawText("POWER", juce::Rectangle<float>(0.018f * fw, 0.840f * fh, 0.054f * fw, 14.0f), juce::Justification::centred);

            // Crisp white SEQUENCER & ARPEGGIO grouping brackets underneath chicklets (exact photo detail!)
            const float brY = 0.916f * fh;
            g.setColour(shInk.withAlpha(0.78f));
            g.drawHorizontalLine(static_cast<int>(brY), 0.224f * fw, 0.310f * fw);
            g.drawHorizontalLine(static_cast<int>(brY), 0.328f * fw, 0.460f * fw);
            g.drawHorizontalLine(static_cast<int>(brY), 0.478f * fw, 0.614f * fw);
            g.setFont(juce::FontOptions(7.2f, juce::Font::bold));
            g.drawText("SEQUENCER", juce::Rectangle<float>(0.224f * fw, brY + 2.0f, 0.086f * fw, 12.0f), juce::Justification::centred);
            g.drawText("ARPEGGIO",  juce::Rectangle<float>(0.328f * fw, brY + 2.0f, 0.132f * fw, 12.0f), juce::Justification::centred);
            g.drawText("TRANSPOSE / SUB", juce::Rectangle<float>(0.478f * fw, brY + 2.0f, 0.136f * fw, 12.0f), juce::Justification::centred);

            // Iconic 1982 White Halftone Horizontal-Striped "LARUS  P-101" Badge!
            auto brandR = juce::Rectangle<float>(0.680f * fw, 0.805f * fh, 0.122f * fw, 0.100f * fh);
            g.setColour(shInk);
            g.setFont(juce::FontOptions(22.0f, juce::Font::bold));
            g.drawText("LARUS", brandR, juce::Justification::centredRight);

            auto bigLogo = juce::Rectangle<float>(0.818f * fw, 0.768f * fh, 0.150f * fw, 0.145f * fh);
            g.setColour(shInk);
            g.setFont(juce::FontOptions(44.0f, juce::Font::bold));
            g.drawText("P-101", bigLogo, juce::Justification::centredRight, false);
            // Authentic Roland SH-101 horizontal halftone scanline stripes strictly over the white glyphs!
            g.setColour(juce::Colour(0xFF494B47));
            for (float sy = bigLogo.getY() + 14.0f; sy < bigLogo.getBottom() - 14.0f; sy += 4.2f)
                g.fillRect(bigLogo.getX() + 10.0f, sy, bigLogo.getWidth() - 10.0f, 1.45f);
        }
        return;
    }

    // === DEDICATED 1978 ARP ODYSSEY MK3 PHOTOREALISTIC BLACK & ORANGE FACEPLATE (Model_NomadII) ===
    if (currentModel == Model_NomadII)
    {
        const float fw = static_cast<float>(w);
        const float fh = static_cast<float>(h);
        const juce::Colour arpOrg(0xFFE45724);
        const juce::Colour arpWht(0xFFECEAE4);
        const int cheekWi = 14;

        // 1. Matte Powder-Coated Black Steel Chassis + Sleek End Cheeks!
        renderPhotorealisticMetal(faceCache, { 0, 0, w, h },
                                  juce::Colour(0xFF1E2025), juce::Colour(0xFF111317), false, 0.032f, 1009u);
        juce::ColourGradient chL(juce::Colour(0xFF2B2E35), 0.0f, 0.0f, juce::Colour(0xFF0D0F12), static_cast<float>(cheekWi), 0.0f, false);
        g.setGradientFill(chL);
        g.fillRect(0.0f, 0.0f, static_cast<float>(cheekWi), fh);
        juce::ColourGradient chR(juce::Colour(0xFF0D0F12), fw - static_cast<float>(cheekWi), 0.0f, juce::Colour(0xFF2B2E35), fw, 0.0f, false);
        g.setGradientFill(chR);
        g.fillRect(fw - static_cast<float>(cheekWi), 0.0f, static_cast<float>(cheekWi), fh);

        // 2. Iconic Vermilion-Orange Outer Perimeter Frame & Vertical Module Dividers (y: 0.028..0.885)!
        auto frame = juce::Rectangle<float>(0.020f * fw, 0.028f * fh, 0.960f * fw, 0.858f * fh);
        g.setColour(arpOrg.withAlpha(0.86f));
        g.drawRect(frame, 1.35f);
        for (float rx : { 0.160f, 0.290f, 0.420f, 0.560f, 0.786f })
            g.drawVerticalLine(static_cast<int>(rx * fw), frame.getY(), frame.getBottom());

        // 3. Signature Blazing ARP Orange Module Blocks across the Center Horizon!
        auto drawOdBlock = [&](float rx, float ry, float rw, float rh, const char* txt)
        {
            auto r = juce::Rectangle<float>(rx * fw, ry * fh, rw * fw, rh * fh);
            g.setColour(arpOrg);
            g.fillRoundedRectangle(r, 1.6f);
            g.setColour(juce::Colour(0xFFFAF6F0));
            g.setFont(juce::FontOptions(6.5f, juce::Font::bold));
            g.drawFittedText(txt, r.reduced(2.0f, 1.0f).toNearestInt(), juce::Justification::centred, 3);
        };
        drawOdBlock(0.168f, 0.340f, 0.070f, 0.088f, "VOLTAGE\nCONTROLLED\nOSC 1");
        drawOdBlock(0.298f, 0.340f, 0.070f, 0.088f, "VOLTAGE\nCONTROLLED\nOSC 2");
        drawOdBlock(0.428f, 0.185f, 0.070f, 0.088f, "LOW\nFREQUENCY\nOSCILLATOR");
        drawOdBlock(0.428f, 0.340f, 0.056f, 0.088f, "S/H\nMIXER");
        drawOdBlock(0.502f, 0.340f, 0.052f, 0.088f, "SAMPLE/\nHOLD");
        drawOdBlock(0.570f, 0.340f, 0.078f, 0.088f, "AUDIO\nMIXER");
        drawOdBlock(0.654f, 0.340f, 0.052f, 0.088f, "VOLTAGE\nCTRL\nFILTER");
        drawOdBlock(0.710f, 0.340f, 0.032f, 0.088f, "HIGH\nPASS\nFLT");
        drawOdBlock(0.746f, 0.340f, 0.036f, 0.088f, "VCA");

        // Crisp White Section Captions (NOISE GENERATOR, AR ENVELOPE GENERATOR, ADSR ENVELOPE GENERATOR)
        g.setColour(arpWht.withAlpha(0.88f));
        g.setFont(juce::FontOptions(6.6f, juce::Font::bold));
        g.drawText("NOISE GENERATOR", juce::Rectangle<float>(0.050f * fw, 0.048f * fh, 0.100f * fw, 14.0f), juce::Justification::centred);
        g.drawText("AR ENVELOPE GENERATOR", juce::Rectangle<float>(0.790f * fw, 0.042f * fh, 0.130f * fw, 14.0f), juce::Justification::centredLeft);
        g.drawText("ADSR ENVELOPE GENERATOR", juce::Rectangle<float>(0.790f * fw, 0.412f * fh, 0.160f * fw, 14.0f), juce::Justification::centredLeft);

        // Iconic 3 White Sculpted Rubber PPC (Proportional Pitch Control) Pads in Bottom-Left!
        {
            const char* ppcSym[3] = { "b", "~", "#" };
            for (int p = 0; p < 3; ++p)
            {
                auto padR = juce::Rectangle<float>((0.032f + static_cast<float>(p) * 0.040f) * fw, 0.748f * fh, 0.034f * fw, 0.088f * fh);
                g.setColour(juce::Colours::black.withAlpha(0.65f));
                g.fillRoundedRectangle(padR.translated(1.0f, 2.5f), 2.5f);
                juce::ColourGradient pg(juce::Colour(0xFFF4F1E8), padR.getTopLeft(), juce::Colour(0xFFCBC6B8), padR.getBottomLeft(), false);
                g.setGradientFill(pg);
                g.fillRoundedRectangle(padR, 2.2f);
                g.setColour(arpWht.withAlpha(0.85f));
                g.drawText(ppcSym[p], juce::Rectangle<float>(padR.getX(), padR.getY() - 14.0f, padR.getWidth(), 12.0f), juce::Justification::centred);
            }
            g.setColour(arpWht.withAlpha(0.75f));
            g.setFont(juce::FontOptions(6.2f, juce::Font::bold));
            g.drawText("PROPORTIONAL PITCH CONTROL", juce::Rectangle<float>(0.024f * fw, 0.844f * fh, 0.132f * fw, 14.0f), juce::Justification::centred);
        }

        // Iconic Far-Right Blazing Magenta-Pink Illuminated Power Rocker Switch (just like the photo!)
        {
            auto pwr = juce::Rectangle<float>(0.946f * fw, 0.185f * fh, 14.0f, 34.0f);
            g.setColour(juce::Colour(0xFFE83292).withAlpha(0.35f));
            g.fillRoundedRectangle(pwr.expanded(4.0f), 4.0f);
            juce::ColourGradient mg(juce::Colour(0xFFFF68B8), pwr.getTopLeft(), juce::Colour(0xFFC01E72), pwr.getBottomLeft(), false);
            g.setGradientFill(mg);
            g.fillRoundedRectangle(pwr, 2.0f);
            g.setColour(juce::Colours::white.withAlpha(0.55f));
            g.drawRoundedRectangle(pwr, 2.0f, 0.8f);
        }

        // Bottom-Right Iconic White + Orange "LARUS NOMAD II" Apron Logo!
        {
            auto apron = juce::Rectangle<float>(0.680f * fw, 0.900f * fh, 0.295f * fw, 0.088f * fh);
            g.setFont(juce::FontOptions(22.0f, juce::Font::bold));
            g.setColour(arpWht);
            g.drawText("LARUS", apron.withTrimmedRight(138.0f), juce::Justification::centredRight);
            g.setColour(arpOrg);
            g.drawText("NOMAD II", apron.withLeft(apron.getRight() - 134.0f), juce::Justification::centredLeft);
        }
        return;
    }

    // === DEDICATED 1983 YAMAHA DX7 PHOTOREALISTIC BROWN-CHARCOAL FM CONSOLE (Model_Vektor7) ===
    if (currentModel == Model_Vektor7)
    {
        const float fw = static_cast<float>(w);
        const float fh = static_cast<float>(h);
        const juce::Colour dxTeal(0xFF28B894);
        const juce::Colour dxInk (0xFFEAECE8);

        // 1. Authentic 1983 Warm Espresso-Brown / Dark Charcoal Anodized Metal Chassis!
        renderPhotorealisticMetal(faceCache, { 0, 0, w, h },
                                  juce::Colour(0xFF2B2725), juce::Colour(0xFF1A1817), false, 0.026f, 1021u);

        // Subtle stepped horizontal hood crease separating Upper Algorithm Chart from Lower Membrane Deck!
        const float divY = 0.382f * fh;
        g.setColour(juce::Colour(0xFF0E0D0C));
        g.fillRect(0.0f, divY, fw, 3.0f);
        g.setColour(dxTeal.withAlpha(0.55f));
        g.drawHorizontalLine(static_cast<int>(divY) + 3, 18.0f, fw - 18.0f);

        // 2. UPPER-LEFT ICONIC "LARUS  VX7" HOLLOW GEOMETRIC LOGO!
        {
            g.setColour(dxInk);
            g.setFont(juce::FontOptions(20.0f, juce::Font::bold));
            g.drawText("LARUS", juce::Rectangle<float>(0.026f * fw, 0.145f * fh, 0.110f * fw, 0.110f * fh), juce::Justification::centredLeft);

            // Signature hollow silver-outlined "VX7" retro 1983 FM emblem!
            auto vxR = juce::Rectangle<float>(0.132f * fw, 0.105f * fh, 0.165f * fw, 0.180f * fh);
            g.setFont(juce::FontOptions(52.0f, juce::Font::bold | juce::Font::italic));
            g.setColour(juce::Colour(0xFFC8CECA));
            for (int dx = -1; dx <= 1; ++dx)
                for (int dy = -1; dy <= 1; ++dy)
                    if (dx != 0 || dy != 0)
                        g.drawText("VX7", vxR.translated(static_cast<float>(dx) * 1.4f, static_cast<float>(dy) * 1.4f), juce::Justification::centredLeft, false);
            g.setColour(juce::Colour(0xFF221F1E));
            g.drawText("VX7", vxR, juce::Justification::centredLeft, false);

            g.setColour(dxInk.withAlpha(0.72f));
            g.setFont(juce::FontOptions(7.6f, juce::Font::bold));
            g.drawText("DIGITAL PROGRAMMABLE ALGORITHM SYNTHESIZER",
                       juce::Rectangle<float>(0.292f * fw, 0.215f * fh, 0.175f * fw, 24.0f), juce::Justification::centredLeft);
        }

        // 3. UPPER-RIGHT ICONIC 32-ALGORITHM SILKSCREEN DIAGRAM CHART (Signature DX7 visual DNA!)
        {
            auto chart = juce::Rectangle<float>(0.474f * fw, 0.042f * fh, 0.500f * fw, 0.312f * fh);
            g.setColour(dxInk.withAlpha(0.32f));
            g.drawRect(chart, 0.9f);
            g.setFont(juce::FontOptions(6.2f, juce::Font::bold));
            g.setColour(dxInk.withAlpha(0.65f));
            g.drawText("ALGORITHM  1 - 32  OPERATOR TOPOLOGY CHART", chart.withHeight(12.0f).translated(4.0f, 1.0f), juce::Justification::centredLeft);

            // Draw 2 rows x 14 miniature authentic 6-Op FM algorithm block schematics + right EG/KBD graph!
            const float cellW = (chart.getWidth() * 0.80f) / 14.0f;
            const float cellH = (chart.getHeight() - 16.0f) * 0.5f;
            for (int row = 0; row < 2; ++row)
            {
                for (int col = 0; col < 14; ++col)
                {
                    const float cx = chart.getX() + 4.0f + static_cast<float>(col) * cellW;
                    const float cy = chart.getY() + 14.0f + static_cast<float>(row) * cellH;
                    const int algN = row * 14 + col + 1;
                    g.setColour(dxInk.withAlpha(0.45f));
                    g.setFont(juce::FontOptions(5.6f, juce::Font::plain));
                    g.drawText(juce::String(algN), juce::Rectangle<float>(cx, cy, cellW - 2.0f, 8.0f), juce::Justification::centredLeft);
                    // Miniature crisp white operator nodes & vertical carrier/modulator stems
                    for (int op = 0; op < 6; ++op)
                    {
                        const float ox = cx + 4.0f + static_cast<float>((op + algN) % 3) * 8.5f;
                        const float oy = cy + 12.0f + static_cast<float>(op / 2) * 10.5f;
                        g.setColour(dxInk.withAlpha(0.42f));
                        g.drawRect(ox, oy, 5.5f, 4.5f, 0.7f);
                        if (op >= 2)
                            g.drawLine(ox + 2.7f, oy, ox + 2.7f, oy - 5.5f, 0.6f);
                    }
                }
            }
            // Right-side iconic EG envelope & Keyboard Level Scaling silkscreen curve graphs!
            auto egBox = juce::Rectangle<float>(chart.getX() + chart.getWidth() * 0.815f, chart.getY() + 14.0f, chart.getWidth() * 0.172f, chart.getHeight() - 20.0f);
            g.setColour(dxInk.withAlpha(0.32f));
            g.drawRect(egBox, 0.8f);
            juce::Path egCurve;
            egCurve.startNewSubPath(egBox.getX() + 6.0f, egBox.getBottom() - 8.0f);
            egCurve.lineTo(egBox.getX() + egBox.getWidth() * 0.28f, egBox.getY() + 12.0f);
            egCurve.lineTo(egBox.getX() + egBox.getWidth() * 0.56f, egBox.getCentreY());
            egCurve.lineTo(egBox.getX() + egBox.getWidth() * 0.78f, egBox.getCentreY() - 6.0f);
            egCurve.lineTo(egBox.getRight() - 6.0f, egBox.getBottom() - 8.0f);
            g.setColour(dxTeal.withAlpha(0.68f));
            g.strokePath(egCurve, juce::PathStrokeType(1.1f));
        }

        // 4. Live 2-Digit Red LED Patch Number Window (`01`..`08`) beside the Glowing Green DX7 LCD!
        const int curAlg = juce::jlimit(0, 7, static_cast<int>(std::round(getParamRaw(ParamID::oscAWt))));
        drawSevenSegDisplay(g, { 0.154f * fw, 0.672f * fh, 0.070f * fw, 0.145f * fh },
                            juce::String(curAlg + 1).paddedLeft('0', 2), juce::Colour(0xFFFF3A28));
        g.setColour(dxInk.withAlpha(0.68f));
        g.setFont(juce::FontOptions(6.5f, juce::Font::bold));
        g.drawText("ALGORITHM", juce::Rectangle<float>(0.154f * fw, 0.824f * fh, 0.070f * fw, 12.0f), juce::Justification::centred);

        dx7LcdBounds = { 0.232f * fw, 0.506f * fh, 0.228f * fw, 0.422f * fh };
        return;
    }

    // === DEDICATED 1980 SYNCLAVIER II PHOTOREALISTIC MAHOGANY CABINET & RED ORK PANEL (Model_ClavierII) ===
    if (currentModel == Model_ClavierII)
    {
        const float fw = static_cast<float>(w);
        const float fh = static_cast<float>(h);
        const int cheekWi  = 22;
        const int topWoodi = 18;
        const int apronYi  = static_cast<int>(fh * 0.812f);
        const float cheekW  = static_cast<float>(cheekWi);
        const float topWood = static_cast<float>(topWoodi);
        const float apronY  = static_cast<float>(apronYi);

        // 1. Rich Warm American Mahogany / Cherry-Walnut Hardwood Cabinet (Cathedral Grain + Wide Front Bolster!)
        const juce::Colour mahHi (0xFFB46534);
        const juce::Colour mahMid(0xFF823F1B);
        const juce::Colour mahLo (0xFF4B1F0B);
        renderPhotorealisticWood(faceCache, { 0, 0, w, topWoodi }, mahHi, mahMid, mahLo, false, 1031u);
        renderPhotorealisticWood(faceCache, { 0, apronYi, w, h - apronYi }, mahHi, mahMid, mahLo, false, 1039u);
        renderPhotorealisticWood(faceCache, { 0, 0, cheekWi, h }, mahHi, mahMid, mahLo, true, 1049u);
        renderPhotorealisticWood(faceCache, { w - cheekWi, 0, cheekWi, h }, mahHi, mahMid, mahLo, true, 1051u);

        drawWoodJoinerySeam(g, cheekW, apronY, fh);
        drawWoodJoinerySeam(g, fw - cheekW - 1.0f, apronY, fh);
        juce::ColourGradient apronSh(juce::Colours::black.withAlpha(0.68f), 0.0f, apronY,
                                     juce::Colours::transparentBlack, 0.0f, apronY + 12.0f, false);
        g.setGradientFill(apronSh);
        g.fillRect(cheekW, apronY, fw - 2.0f * cheekW, 12.0f);
        g.setColour(juce::Colour(0xFFE0A068).withAlpha(0.24f));
        g.drawHorizontalLine(apronYi + 1, cheekW, fw - cheekW);

        // 2. Matte Charcoal-Black Anodized Steel ORK Control Panel + Recessed Cabinet AO!
        auto panel = juce::Rectangle<float>(cheekW, topWood, fw - 2.0f * cheekW, apronY - topWood);
        renderPhotorealisticMetal(faceCache, panel.toNearestInt(),
                                  juce::Colour(0xFF1F1D20), juce::Colour(0xFF111012), false, 0.028f, 1061u);
        drawRecessedPanelAO(g, panel, 11.0f);

        // 3. Far-Left Iconic 4-Digit Glowing Red "440.0" LED Display + Status LEDs + Classic "Clavier II" Serif Emblem!
        drawSevenSegDisplay(g, { 0.152f * fw, 0.205f * fh, 0.072f * fw, 0.125f * fh }, "440.0", juce::Colour(0xFFFF3226));
        for (int i = 0; i < 4; ++i)
            drawHardwareDomeLed(g, 0.232f * fw, (0.215f + static_cast<float>(i) * 0.032f) * fh, 2.4f, juce::Colour(0xFFFF3226), i == 1);

        g.setColour(juce::Colour(0xFFF0EDE8));
        g.setFont(juce::FontOptions(juce::Font::getDefaultSerifFontName(), 22.0f, juce::Font::bold));
        g.drawText("Clavier II", juce::Rectangle<float>(0.095f * fw, 0.605f * fh, 0.145f * fw, 0.090f * fh), juce::Justification::centred);
        g.setColour(juce::Colour(0xFFB8B4B0));
        g.setFont(juce::FontOptions(7.2f, juce::Font::bold));
        g.drawText("DIGITAL SYNTHESIZER", juce::Rectangle<float>(0.095f * fw, 0.688f * fh, 0.145f * fw, 14.0f), juce::Justification::centred);

        // 4. Crisp White Synclavier II ORK Module Bracket Headers!
        auto drawOrkHdr = [&](float rx0, float rx1, float ry, const char* title)
        {
            const float x0 = rx0 * fw, x1 = rx1 * fw, y = ry * fh;
            g.setColour(juce::Colour(0xFFDAD6D0).withAlpha(0.65f));
            g.drawHorizontalLine(static_cast<int>(y + 13.0f), x0 + 4.0f, x1 - 4.0f);
            g.setColour(juce::Colour(0xFFF2EFEA));
            g.setFont(juce::FontOptions(7.2f, juce::Font::bold));
            g.drawText(title, juce::Rectangle<float>(x0, y, x1 - x0, 12.0f), juce::Justification::centred);
        };
        drawOrkHdr(0.244f, 0.438f, 0.068f, "ENVELOPE GENERATORS");
        drawOrkHdr(0.244f, 0.438f, 0.422f, "PITCH AND HARMONIC CONTROL");
        drawOrkHdr(0.448f, 0.668f, 0.068f, "24-HARMONIC ADDITIVE MONITOR");
        drawOrkHdr(0.676f, 0.788f, 0.068f, "INSTRUMENT CTRL");
        drawOrkHdr(0.794f, 0.964f, 0.068f, "TIMBRE STORE / RECALL");
        drawOrkHdr(0.794f, 0.964f, 0.422f, "REAL TIME EFFECTS");

        clavierMonBounds = { 0.450f * fw, 0.118f * fh, 0.216f * fw, 0.355f * fh };
        return;
    }

    // === DEDICATED 1981 KORG POLYSIX PHOTOREALISTIC WALNUT & PRUSSIAN NAVY-BLUE FACEPLATE (Model_Hexa6) ===
    if (currentModel == Model_Hexa6)
    {
        const float fw = static_cast<float>(w);
        const float fh = static_cast<float>(h);
        const int cheekWi = 18;
        const int topBari = static_cast<int>(fh * 0.095f);
        const int botBari = static_cast<int>(fh * 0.768f);
        const float cheekW = static_cast<float>(cheekWi);
        const float topBar = static_cast<float>(topBari);
        const float botBar = static_cast<float>(botBari);

        // 1. Oiled Dark Walnut Wooden Side Cheeks (with organic cathedral hardwood grain!)
        const juce::Colour walHi(0xFF7B4E2D);
        const juce::Colour walMid(0xFF54321A);
        const juce::Colour walLo(0xFF2E1A0C);
        renderPhotorealisticWood(faceCache, { 0, 0, cheekWi, h }, walHi, walMid, walLo, true, 1069u);
        renderPhotorealisticWood(faceCache, { w - cheekWi, 0, cheekWi, h }, walHi, walMid, walLo, true, 1087u);

        // 2. Matte Jet-Black Top Rear-Label Hood & Bottom Front Logo Bezel (exact Polysix silhouette!)
        renderPhotorealisticMetal(faceCache, { cheekWi, 0, w - 2 * cheekWi, topBari },
                                  juce::Colour(0xFF1F2228), juce::Colour(0xFF111317), false, 0.025f, 1091u);
        renderPhotorealisticMetal(faceCache, { cheekWi, botBari, w - 2 * cheekWi, h - botBari },
                                  juce::Colour(0xFF1A1D22), juce::Colour(0xFF0C0E11), false, 0.025f, 1093u);

        // 3. SIGNATURE DEEP PRUSSIAN / MIDNIGHT NAVY-BLUE KORG POLYSIX STEEL PANEL!
        auto panel = juce::Rectangle<float>(cheekW, topBar, fw - 2.0f * cheekW, botBar - topBar);
        renderPhotorealisticMetal(faceCache, panel.toNearestInt(),
                                  juce::Colour(0xFF1B3A5C), juce::Colour(0xFF0F253E), false, 0.024f, 1097u);
        drawRecessedPanelAO(g, panel, 9.0f);

        // Top rear-jack micro-labels (OUTPUT / PHONES / VCF / ARPEGGIO / TO TAPE / POWER)
        g.setColour(juce::Colour(0xFFD6DEE8).withAlpha(0.75f));
        g.setFont(juce::FontOptions(6.4f, juce::Font::bold));
        g.drawText("OUTPUT    PHONES      VCF      ARPEGGIO    TO TAPE    FROM TAPE",
                   juce::Rectangle<float>(cheekW + 14.0f, topBar - 16.0f, fw * 0.48f, 12.0f), juce::Justification::centredLeft);
        g.drawText("POWER", juce::Rectangle<float>(fw - cheekW - 60.0f, topBar - 16.0f, 48.0f, 12.0f), juce::Justification::centredRight);

        // 4. Crisp White Polysix Module Dividers & Lower Section Captions on Midnight Navy Steel!
        const juce::Colour pxLine(0xFFCBD8E8);
        g.setColour(pxLine.withAlpha(0.55f));
        g.drawHorizontalLine(static_cast<int>(topBar + 5.0f), cheekW + 6.0f, fw - cheekW - 6.0f);
        g.drawHorizontalLine(static_cast<int>(botBar - 5.0f), cheekW + 6.0f, fw - cheekW - 6.0f);
        // Horizontal sub-divider separating upper VCO/VCF/VCA from lower MG/EG/EFFECTS!
        g.drawHorizontalLine(static_cast<int>(0.425f * fh), 0.130f * fw, 0.630f * fw);

        for (float rx : { 0.075f, 0.130f, 0.343f, 0.528f, 0.632f, 0.778f })
            g.drawVerticalLine(static_cast<int>(rx * fw), topBar + 6.0f, botBar - 6.0f);

        auto drawPxLbl = [&](float rx0, float rx1, float ry, const char* txt)
        {
            g.setColour(juce::Colour(0xFFEFF4FA).withAlpha(0.92f));
            g.setFont(juce::FontOptions(7.6f, juce::Font::bold));
            g.drawText(txt, juce::Rectangle<float>(rx0 * fw, ry * fh, (rx1 - rx0) * fw, 13.0f), juce::Justification::centred);
        };
        drawPxLbl(0.022f, 0.075f, 0.720f, "OUTPUT");
        drawPxLbl(0.075f, 0.130f, 0.720f, "BEND");
        drawPxLbl(0.130f, 0.343f, 0.398f, "VCO");
        drawPxLbl(0.130f, 0.343f, 0.720f, "MG");
        drawPxLbl(0.343f, 0.528f, 0.398f, "VCF");
        drawPxLbl(0.343f, 0.528f, 0.720f, "EG");
        drawPxLbl(0.528f, 0.632f, 0.398f, "VCA");
        drawPxLbl(0.528f, 0.632f, 0.720f, "EFFECTS");
        drawPxLbl(0.632f, 0.778f, 0.398f, "ARPEGGIATOR");
        drawPxLbl(0.632f, 0.778f, 0.720f, "KEY ASSIGN MODE");
        drawPxLbl(0.778f, 0.976f, 0.398f, "BBD EFFECTS / BANK");
        drawPxLbl(0.778f, 0.976f, 0.720f, "PROGRAMMER");

        // 5. ICONIC BOLD WHITE LOWER-RIGHT "LARUS  Hexa6" ON JET-BLACK BEZEL (Exact Korg Polysix signature!)
        {
            auto logoR = juce::Rectangle<float>(0.680f * fw, botBar + (fh - botBar - 36.0f) * 0.5f, 0.285f * fw, 36.0f);
            g.setColour(juce::Colour(0xFFF2F5FA));
            g.setFont(juce::FontOptions(17.0f, juce::Font::bold));
            g.drawText("LARUS", logoR.withTrimmedRight(158.0f), juce::Justification::centredRight);
            g.setFont(juce::FontOptions(32.0f, juce::Font::bold));
            g.drawText("Hexa6", logoR.withLeft(logoR.getRight() - 150.0f), juce::Justification::centredLeft);
        }
        return;
    }

    // 2. Signature Per-Synth Hardware Header Trim, Wood Molding, Pinstripes & 7-Segment LED Displays!
    float hdrH = static_cast<float>(h) * 0.145f;
    auto hdrBar = juce::Rectangle<float>(20.0f, 8.0f, static_cast<float>(w) - 40.0f, hdrH - 8.0f);

    if (currentModel == Model_MonolithD || currentModel == Model_OracleV || currentModel == Model_ModelV
        || currentModel == Model_ClavierII || currentModel == Model_Hexa6)
    {
        drawWoodTrimBar(g, { 0.0f, 0.0f, static_cast<float>(w), 9.0f }, juce::Colour(prof.sideCheekHi), juce::Colour(prof.sideCheekLo));
        drawWoodTrimBar(g, { 0.0f, static_cast<float>(h) - 9.0f, static_cast<float>(w), 9.0f }, juce::Colour(prof.sideCheekHi), juce::Colour(prof.sideCheekLo));
        if (currentModel == Model_MonolithD)
            drawDomeLed(g, hdrBar.getX() + 152.0f, hdrBar.getCentreY() - 3.0f, 4.2f, juce::Colour(0xFFFF2E20), true); // Iconic Minimoog glowing ruby power jewel!
        if (currentModel == Model_ModelV)
        {
            // Engraved Vocal Formant Spectrum Emblem + Glowing Ruby "V4" 4-Voice LED Readout!
            float rx = hdrBar.getX() + 148.0f;
            float ry = hdrBar.getCentreY() - 3.0f;
            g.setColour(juce::Colour(0xFF0A070C));
            g.fillRoundedRectangle(rx - 16.0f, ry - 12.0f, 32.0f, 24.0f, 4.0f);
            g.setColour(pri.withAlpha(0.85f));
            g.drawRoundedRectangle(rx - 16.0f, ry - 12.0f, 32.0f, 24.0f, 4.0f, 1.2f);
            static constexpr float kBars[7] = { 4.0f, 9.0f, 14.0f, 18.0f, 13.0f, 8.0f, 5.0f };
            for (int bIdx = 0; bIdx < 7; ++bIdx)
            {
                float bx = rx - 12.0f + static_cast<float>(bIdx) * 4.0f;
                float bh = kBars[bIdx];
                g.setColour((bIdx % 2 == 0) ? pri : sec);
                g.fillRect(bx - 1.0f, ry - bh * 0.5f, 2.0f, bh);
            }
            drawSevenSegDisplay(g, { hdrBar.getCentreX() - 126.0f, hdrBar.getY() + 10.0f, 48.0f, 25.0f }, "V1", juce::Colour(0xFFFF5C72));
        }
    }

    if (currentModel == Model_Helios8)
    {
        float sy = hdrBar.getBottom() - 6.0f;
        float sw = hdrBar.getWidth() / 5.0f;
        const uint32_t cols[5] = { 0xFFFF5E2Bu, 0xFFFF9632u, 0xFFF5D142u, 0xFFEDE8DCu, 0xFF3FB8EEu };
        for (int i = 0; i < 5; ++i)
        {
            g.setColour(juce::Colour(cols[i]));
            g.fillRect(hdrBar.getX() + static_cast<float>(i) * sw, sy, sw + 1.0f, 5.5f);
        }
        drawSevenSegDisplay(g, { hdrBar.getCentreX() - 120.0f, hdrBar.getY() + 10.0f, 46.0f, 25.0f }, "88", juce::Colour(0xFFFF3A28));
    }
    else if (currentModel == Model_OracleV)
    {
        drawSevenSegDisplay(g, { hdrBar.getCentreX() - 120.0f, hdrBar.getY() + 10.0f, 46.0f, 25.0f }, "05", juce::Colour(0xFFFF3A28));
        g.setColour(pri.withAlpha(0.75f));
        g.fillRect(hdrBar.getX(), hdrBar.getBottom() - 2.5f, hdrBar.getWidth(), 2.0f);
    }
    else if (currentModel == Model_Aurelia106)
    {
        drawSevenSegDisplay(g, { hdrBar.getCentreX() - 120.0f, hdrBar.getY() + 10.0f, 46.0f, 25.0f }, "61", juce::Colour(0xFFFF3A28));
        g.setColour(pri);
        g.fillRect(hdrBar.getX(), hdrBar.getBottom() - 7.0f, hdrBar.getWidth(), 3.2f);
        g.setColour(sec);
        g.fillRect(hdrBar.getX(), hdrBar.getBottom() - 3.0f, hdrBar.getWidth(), 2.6f);
    }
    else if (currentModel == Model_TitanXa)
    {
        // Iconic dense Oberheim OB-Xa electric-blue horizontal pinstripes across the entire matte black panel!
        g.setColour(pri.withAlpha(0.65f));
        for (int line = 0; line < 3; ++line)
            g.fillRect(12.0f, hdrBar.getBottom() - 8.0f + static_cast<float>(line) * 3.2f, static_cast<float>(w) - 24.0f, 1.5f);
        g.setColour(pri.withAlpha(0.28f));
        g.fillRect(12.0f, static_cast<float>(h) * 0.525f, static_cast<float>(w) - 24.0f, 1.4f);
        g.fillRect(12.0f, static_cast<float>(h) * 0.865f, static_cast<float>(w) - 24.0f, 1.4f);

        // 8 Glowing Red Oberheim Voice-Card Status LEDs!
        for (int v = 0; v < 8; ++v)
            drawDomeLed(g, hdrBar.getCentreX() - 155.0f + static_cast<float>(v) * 14.0f, hdrBar.getCentreY() - 3.0f, 3.0f, juce::Colour(0xFFFF3224), v < 5);
    }
    else if (currentModel == Model_Acidline303)
    {
        // Brushed natural silver aluminum chassis + machined charcoal recessed knob bay!
        auto trough = juce::Rectangle<float>(16.0f, hdrH + 4.0f, static_cast<float>(w) - 32.0f, static_cast<float>(h) * 0.43f);
        g.setColour(juce::Colour(0xFF252930));
        g.fillRoundedRectangle(trough, 5.0f);
        g.setColour(juce::Colour(0xFF0E1014));
        g.drawRoundedRectangle(trough, 5.0f, 1.5f);
        g.setColour(juce::Colours::white.withAlpha(0.42f));
        g.drawHorizontalLine(static_cast<int>(trough.getBottom()) + 1, trough.getX() + 4.0f, trough.getRight() - 4.0f);
        g.setColour(pri);
        g.fillRect(hdrBar.getX(), hdrBar.getBottom() - 4.0f, hdrBar.getWidth(), 2.5f);
    }
    else if (currentModel == Model_NomadII)
    {
        drawSevenSegDisplay(g, { hdrBar.getCentreX() - 120.0f, hdrBar.getY() + 10.0f, 46.0f, 25.0f }, "02", juce::Colour(0xFFFF6A1A));
        g.setColour(pri);
        g.fillRect(hdrBar.getX(), hdrBar.getBottom() - 6.0f, hdrBar.getWidth(), 3.2f);
        g.setColour(juce::Colours::white.withAlpha(0.70f));
        g.fillRect(hdrBar.getX(), hdrBar.getBottom() - 2.2f, hdrBar.getWidth(), 1.4f);
    }
    else if (currentModel == Model_Vektor7)
    {
        drawSevenSegDisplay(g, { hdrBar.getCentreX() - 120.0f, hdrBar.getY() + 10.0f, 46.0f, 25.0f }, "07", juce::Colour(0xFF3EF0A8));
        g.setColour(pri);
        g.fillRect(hdrBar.getX(), hdrBar.getBottom() - 6.5f, hdrBar.getWidth(), 3.5f);
        g.setColour(sec.withAlpha(0.85f));
        g.fillRect(hdrBar.getX(), hdrBar.getBottom() - 2.4f, hdrBar.getWidth(), 1.8f);
    }
    else if (currentModel == Model_ClavierII)
    {
        drawSevenSegDisplay(g, { hdrBar.getCentreX() - 120.0f, hdrBar.getY() + 10.0f, 46.0f, 25.0f }, "24", juce::Colour(0xFFFF3838));
        g.setColour(pri);
        g.fillRect(hdrBar.getX(), hdrBar.getBottom() - 6.0f, hdrBar.getWidth(), 3.2f);
        g.setColour(juce::Colours::white.withAlpha(0.65f));
        g.fillRect(hdrBar.getX(), hdrBar.getBottom() - 2.2f, hdrBar.getWidth(), 1.2f);
    }
    else if (currentModel == Model_Hexa6)
    {
        drawSevenSegDisplay(g, { hdrBar.getCentreX() - 120.0f, hdrBar.getY() + 10.0f, 46.0f, 25.0f }, "06", juce::Colour(0xFFFF3838));
        g.setColour(pri);
        g.fillRect(hdrBar.getX(), hdrBar.getBottom() - 6.0f, hdrBar.getWidth(), 3.0f);
        g.setColour(sec.withAlpha(0.88f));
        g.fillRect(hdrBar.getX(), hdrBar.getBottom() - 2.4f, hdrBar.getWidth(), 1.8f);
    }
    else
    {
        g.setColour(pri.withAlpha(0.75f));
        g.fillRect(hdrBar.getX(), hdrBar.getBottom() - 3.0f, hdrBar.getWidth(), 2.0f);
    }

    // Crisp Engraved Hardware Nameplate Typography
    g.setColour(prof.isLightFace ? juce::Colours::white.withAlpha(0.55f) : juce::Colours::black.withAlpha(0.75f));
    g.setFont(juce::FontOptions(20.5f, juce::Font::bold));
    g.drawText(juce::String(prof.name).toUpperCase(), hdrBar.withTrimmedBottom(7.0f).translated(1.0f, 1.5f), juce::Justification::centredLeft);
    g.setColour(ink);
    g.drawText(juce::String(prof.name).toUpperCase(), hdrBar.withTrimmedBottom(7.0f), juce::Justification::centredLeft);

    g.setColour(pri);
    g.setFont(juce::FontOptions(11.0f, juce::Font::bold));
    g.drawText(prof.badgeCode, hdrBar.withTrimmedBottom(7.0f), juce::Justification::centred);

    g.setColour(dimInk);
    g.setFont(juce::FontOptions(9.5f, juce::Font::bold));
    g.drawText(prof.tagline, hdrBar.withTrimmedBottom(7.0f), juce::Justification::centredRight);

    // 3. Authentic Silkscreen Ruled Hardware Sections + Waveform Icons!
    auto rel = [&](float rx, float ry, float rw, float rh) -> juce::Rectangle<float>
    {
        return { rx * static_cast<float>(w), ry * static_cast<float>(h),
                 rw * static_cast<float>(w), rh * static_cast<float>(h) };
    };

    switch (currentModel)
    {
        case Model_OracleV:
            drawSilkscreenSection(g, rel(0.015f, 0.155f, 0.195f, 0.70f), "OSCILLATOR A",   pri.withAlpha(0.65f), pri.withAlpha(0.16f), pri, true);
            drawSilkscreenSection(g, rel(0.215f, 0.155f, 0.195f, 0.70f), "OSCILLATOR B",   pri.withAlpha(0.65f), pri.withAlpha(0.16f), pri, true);
            drawSilkscreenSection(g, rel(0.415f, 0.155f, 0.168f, 0.70f), "POLY-MOD / LFO", sec.withAlpha(0.65f), sec.withAlpha(0.16f), sec, true);
            drawSilkscreenSection(g, rel(0.588f, 0.155f, 0.196f, 0.70f), "24dB LOWPASS",   pri.withAlpha(0.65f), pri.withAlpha(0.16f), pri, true);
            drawSilkscreenSection(g, rel(0.788f, 0.155f, 0.198f, 0.70f), "AMP & FLT ADSR", ink.withAlpha(0.48f), ink.withAlpha(0.12f), ink, true);
            drawWaveformIcons(g, 0.088f * static_cast<float>(w), 0.192f * static_cast<float>(h), pri);
            break;

        case Model_Helios8:
            drawSilkscreenSection(g, rel(0.018f, 0.165f, 0.182f, 0.67f), "VCO-1 / X-MOD", pri.withAlpha(0.75f), pri.withAlpha(0.22f), ink, true);
            drawSilkscreenSection(g, rel(0.203f, 0.165f, 0.174f, 0.67f), "VCO-2",         juce::Colour(0xFFF2B63D).withAlpha(0.75f), juce::Colour(0xFFF2B63D).withAlpha(0.22f), ink, true);
            drawSilkscreenSection(g, rel(0.382f, 0.165f, 0.232f, 0.67f), "HPF + VCF",     sec.withAlpha(0.75f), sec.withAlpha(0.22f), ink, true);
            drawSilkscreenSection(g, rel(0.619f, 0.165f, 0.192f, 0.67f), "ENV-1 (VCF)",   ink.withAlpha(0.55f), ink.withAlpha(0.14f), ink, true);
            drawSilkscreenSection(g, rel(0.815f, 0.165f, 0.172f, 0.67f), "ENV-2 (VCA)",   pri.withAlpha(0.68f), pri.withAlpha(0.20f), ink, true);
            break;

        case Model_Solstice80:
            drawSilkscreenSection(g, rel(0.018f, 0.155f, 0.238f, 0.61f), "VCO I + VCO II",     ink.withAlpha(0.45f), ink.withAlpha(0.10f), ink, true);
            drawSilkscreenSection(g, rel(0.260f, 0.155f, 0.242f, 0.61f), "DUAL 12dB HPF + LPF",pri.withAlpha(0.72f), pri.withAlpha(0.18f), pri, true);
            drawSilkscreenSection(g, rel(0.506f, 0.155f, 0.176f, 0.61f), "BRILLIANCE & DRIFT", juce::Colour(0xFFF2B63D).withAlpha(0.68f), juce::Colour(0xFFF2B63D).withAlpha(0.16f), juce::Colour(0xFFF2B63D), true);
            drawSilkscreenSection(g, rel(0.686f, 0.155f, 0.298f, 0.61f), "EXPRESSION & HALL",  sec.withAlpha(0.68f), sec.withAlpha(0.16f), sec, true);
            break;

        case Model_Aurelia106:
            drawSilkscreenSection(g, rel(0.018f, 0.165f, 0.128f, 0.65f), "LFO",       ink.withAlpha(0.45f), ink.withAlpha(0.12f), ink, true);
            drawSilkscreenSection(g, rel(0.150f, 0.165f, 0.252f, 0.65f), "DCO BANK",  pri.withAlpha(0.80f), pri.withAlpha(0.24f), ink, true);
            drawSilkscreenSection(g, rel(0.408f, 0.165f, 0.308f, 0.65f), "HPF + VCF", sec.withAlpha(0.80f), sec.withAlpha(0.24f), ink, true);
            drawSilkscreenSection(g, rel(0.722f, 0.165f, 0.264f, 0.65f), "ENV & HALL",pri.withAlpha(0.60f), pri.withAlpha(0.16f), ink, true);
            drawWaveformIcons(g, 0.250f * static_cast<float>(w), 0.205f * static_cast<float>(h), pri);
            break;

        case Model_TitanXa:
            drawSilkscreenSection(g, rel(0.015f, 0.165f, 0.200f, 0.70f), "OSCILLATOR 1",   pri.withAlpha(0.80f), pri.withAlpha(0.18f), ink, true);
            drawSilkscreenSection(g, rel(0.220f, 0.165f, 0.195f, 0.70f), "OSCILLATOR 2",   pri.withAlpha(0.80f), pri.withAlpha(0.18f), ink, true);
            drawSilkscreenSection(g, rel(0.422f, 0.165f, 0.215f, 0.70f), "12/24dB FILTER", pri.withAlpha(0.90f), pri.withAlpha(0.24f), ink, true);
            drawSilkscreenSection(g, rel(0.644f, 0.165f, 0.098f, 0.70f), "PAN/UNI",        ink.withAlpha(0.45f), ink.withAlpha(0.10f), ink, true);
            drawSilkscreenSection(g, rel(0.748f, 0.165f, 0.238f, 0.70f), "ADSR ENVELOPES", pri.withAlpha(0.70f), pri.withAlpha(0.16f), ink, true);
            break;

        case Model_MonolithD:
            drawSilkscreenSection(g, rel(0.015f, 0.160f, 0.138f, 0.69f), "CONTROLLERS",     ink.withAlpha(0.75f), ink.withAlpha(0.12f), ink, false);
            drawSilkscreenSection(g, rel(0.158f, 0.160f, 0.282f, 0.69f), "OSCILLATOR BANK", ink.withAlpha(0.75f), ink.withAlpha(0.12f), ink, false);
            drawSilkscreenSection(g, rel(0.446f, 0.160f, 0.160f, 0.69f), "MIXER",           sec.withAlpha(0.80f), sec.withAlpha(0.18f), ink, true);
            drawSilkscreenSection(g, rel(0.612f, 0.160f, 0.200f, 0.69f), "24dB LADDER",     pri.withAlpha(0.82f), pri.withAlpha(0.20f), ink, true);
            drawSilkscreenSection(g, rel(0.818f, 0.160f, 0.168f, 0.69f), "CONTOURS",        ink.withAlpha(0.75f), ink.withAlpha(0.12f), ink, false);
            drawWaveformIcons(g, 0.276f * static_cast<float>(w), 0.198f * static_cast<float>(h), ink);
            break;

        case Model_Patchwerk2600:
            drawSilkscreenSection(g, rel(0.016f, 0.138f, 0.190f, 0.54f), "VCO 1",         pri.withAlpha(0.80f), pri.withAlpha(0.20f), ink, true);
            drawSilkscreenSection(g, rel(0.210f, 0.138f, 0.246f, 0.54f), "VCO 2/3 RING",  juce::Colour(0xFFF2B63D).withAlpha(0.75f), juce::Colour(0xFFF2B63D).withAlpha(0.18f), ink, true);
            drawSilkscreenSection(g, rel(0.460f, 0.138f, 0.262f, 0.54f), "4012 VCF",      sec.withAlpha(0.80f), sec.withAlpha(0.20f), ink, true);
            drawSilkscreenSection(g, rel(0.726f, 0.138f, 0.258f, 0.54f), "ADSR & SPRING", ink.withAlpha(0.55f), ink.withAlpha(0.12f), ink, true);
            drawPatchbayAndCables(g, rel(0.016f, 0.692f, 0.968f, 0.278f), false);
            break;

        case Model_Viper20:
            drawSilkscreenSection(g, rel(0.015f, 0.150f, 0.200f, 0.69f), "VCO 1 & 2",           ink.withAlpha(0.72f), ink.withAlpha(0.12f), ink, false);
            drawSilkscreenSection(g, rel(0.220f, 0.150f, 0.212f, 0.69f), "DUAL PEAK HPF + LPF", sec.withAlpha(0.85f), sec.withAlpha(0.24f), ink, true);
            drawSilkscreenSection(g, rel(0.438f, 0.150f, 0.200f, 0.69f), "EG & KORG-35 GRIT",   ink.withAlpha(0.72f), ink.withAlpha(0.12f), ink, false);
            drawPatchbayAndCables(g, rel(0.648f, 0.150f, 0.336f, 0.805f), true);
            drawWaveformIcons(g, 0.088f * static_cast<float>(w), 0.188f * static_cast<float>(h), ink);
            break;

        case Model_Acidline303:
            acidStripBounds = rel(0.03f, 0.74f, 0.94f, 0.225f);
            break;

        case Model_Pulse101:
            drawSilkscreenSection(g, rel(0.018f, 0.165f, 0.138f, 0.65f), "MODULATOR",   ink.withAlpha(0.55f), ink.withAlpha(0.12f), ink, true);
            drawSilkscreenSection(g, rel(0.160f, 0.165f, 0.318f, 0.65f), "VCO & MIXER", pri.withAlpha(0.80f), pri.withAlpha(0.22f), ink, true);
            drawSilkscreenSection(g, rel(0.484f, 0.165f, 0.264f, 0.65f), "24dB VCF",    pri.withAlpha(0.80f), pri.withAlpha(0.22f), ink, true);
            drawSilkscreenSection(g, rel(0.754f, 0.165f, 0.232f, 0.65f), "ENV / VCA",   sec.withAlpha(0.68f), sec.withAlpha(0.16f), ink, true);
            drawWaveformIcons(g, 0.280f * static_cast<float>(w), 0.205f * static_cast<float>(h), ink);
            break;

        case Model_ModelV:
            drawSilkscreenSection(g, rel(0.014f, 0.155f, 0.432f, 0.695f), "VOCAL APERTURE STUDIO  (LIVE LIP-SYNC)", pri.withAlpha(0.84f), pri.withAlpha(0.18f), pri, true);
            drawSilkscreenSection(g, rel(0.452f, 0.155f, 0.534f, 0.275f), "CHIMERA ENGINE  (PLAY / SING / SPEAK / BEATBOX / CREATURES)", sec.withAlpha(0.78f), sec.withAlpha(0.16f), sec, true);
            drawSilkscreenSection(g, rel(0.452f, 0.436f, 0.534f, 0.414f), "ANALOG VOCAL TRACT, GLOTTIS & SPACE CONTROLS", pri.withAlpha(0.72f), pri.withAlpha(0.14f), ink, true);
            break;

        case Model_NomadII:
            drawSilkscreenSection(g, rel(0.014f, 0.155f, 0.288f, 0.695f), "VCO-1 & VCO-2  (SYNC / RING)", pri.withAlpha(0.85f), pri.withAlpha(0.20f), pri, true);
            drawSilkscreenSection(g, rel(0.306f, 0.155f, 0.240f, 0.695f), "S&H / AUDIO MIXER", sec.withAlpha(0.80f), sec.withAlpha(0.18f), sec, true);
            drawSilkscreenSection(g, rel(0.550f, 0.155f, 0.240f, 0.695f), "4023/4075 VCF + HPF", pri.withAlpha(0.85f), pri.withAlpha(0.20f), ink, true);
            drawSilkscreenSection(g, rel(0.794f, 0.155f, 0.192f, 0.695f), "ADSR & AR EG", ink.withAlpha(0.65f), ink.withAlpha(0.14f), ink, true);
            break;

        case Model_Vektor7:
            drawSilkscreenSection(g, rel(0.014f, 0.155f, 0.428f, 0.695f), "FM LCD MONITOR & 6-OP ALGORITHM MATRIX", pri.withAlpha(0.85f), pri.withAlpha(0.20f), pri, true);
            drawSilkscreenSection(g, rel(0.448f, 0.155f, 0.538f, 0.695f), "6-OPERATOR PHASE MODULATION & ENVELOPE MATRIX", sec.withAlpha(0.80f), sec.withAlpha(0.16f), ink, true);
            dx7LcdBounds = rel(0.024f, 0.205f, 0.408f, 0.352f);
            break;

        case Model_ClavierII:
            drawSilkscreenSection(g, rel(0.014f, 0.155f, 0.428f, 0.695f), "24-HARMONIC ADDITIVE MONITOR & ORK TIMBRE BANK", pri.withAlpha(0.88f), pri.withAlpha(0.22f), pri, true);
            drawSilkscreenSection(g, rel(0.448f, 0.155f, 0.538f, 0.695f), "4-PARTIAL TIMBRE, FM RATIO & HARMONIC ENVELOPE", sec.withAlpha(0.80f), sec.withAlpha(0.16f), ink, true);
            clavierMonBounds = rel(0.024f, 0.205f, 0.408f, 0.352f);
            break;

        case Model_Hexa6:
        default:
            drawSilkscreenSection(g, rel(0.014f, 0.155f, 0.232f, 0.695f), "VCO & SUB OSC",      pri.withAlpha(0.88f), pri.withAlpha(0.20f), ink, true);
            drawSilkscreenSection(g, rel(0.250f, 0.155f, 0.232f, 0.695f), "SSM2044 24dB VCF",   sec.withAlpha(0.85f), sec.withAlpha(0.20f), ink, true);
            drawSilkscreenSection(g, rel(0.486f, 0.155f, 0.232f, 0.695f), "SSM2056 EG & MG",    pri.withAlpha(0.75f), pri.withAlpha(0.16f), ink, true);
            drawSilkscreenSection(g, rel(0.722f, 0.155f, 0.264f, 0.695f), "MN3004 BBD EFFECTS", sec.withAlpha(0.88f), sec.withAlpha(0.22f), ink, true);
            break;
    }
}

void ClassicSynthDeck::drawVektor7Lcd(juce::Graphics& g, juce::Rectangle<float> lcd)
{
    // Authentic Yamaha DX7 Backlit Green Dot-Matrix LCD Bezel + Live 6-Op FM Algorithm Block Diagram!
    g.setColour(juce::Colour(0xFF0B0E0C));
    g.fillRoundedRectangle(lcd, 5.0f);
    g.setColour(juce::Colour(0xFF4F5E56));
    g.drawRoundedRectangle(lcd, 5.0f, 1.3f);

    auto scr = lcd.reduced(5.0f);
    juce::ColourGradient bg(juce::Colour(0xFF2B593E), scr.getCentreX(), scr.getY(),
                            juce::Colour(0xFF173624), scr.getCentreX(), scr.getBottom(), false);
    g.setGradientFill(bg);
    g.fillRoundedRectangle(scr, 3.0f);

    // Subtle LCD scanline grid
    g.setColour(juce::Colours::black.withAlpha(0.16f));
    for (int y = static_cast<int>(scr.getY()) + 2; y < static_cast<int>(scr.getBottom()) - 2; y += 3)
        g.drawHorizontalLine(y, scr.getX() + 2.0f, scr.getRight() - 2.0f);

    const int alg = juce::jlimit(0, 7, static_cast<int>(std::round(getParamRaw(ParamID::oscAWt))));
    static const char* kAlgTitles[8] = {
        "ALG 01 [DX7 #1]: 4+2 BRASS/LEAD",
        "ALG 02 [DX7 #5]: 3x2 E.PIANO 1",
        "ALG 03 [DX7 #16]: Y-BASS/MARIMBA",
        "ALG 04 [DX7 #7]: TUBULAR BELLS",
        "ALG 05 [DX7 #19]: FM BRASS/STRG",
        "ALG 06 [DX7 #22]: 1->3 FAN PAD",
        "ALG 07 [DX7 #3]: DUAL 3-OP ORGN",
        "ALG 08 [DX7 #32]: 6-OP ADDITIVE"
    };
    static constexpr float kRatios[8] = { 0.5f, 1.0f, 2.0f, 3.0f, 4.0f, 5.0f, 7.0f, 14.0f };
    const float rMod  = kRatios[juce::jlimit(0, 7, static_cast<int>(std::round(getParamRaw(ParamID::oscAWtPos) * 7.0f)))];
    const float rTine = kRatios[juce::jlimit(0, 7, static_cast<int>(std::round(getParamRaw(ParamID::oscBWtPos) * 7.0f)))];
    const int fbPct   = static_cast<int>(std::round(getParamRaw(ParamID::fltDrive) * 100.0f));
    const int fmPct   = static_cast<int>(std::round(getParamRaw(ParamID::oscAWarpAmt) * 100.0f));

    const juce::Colour lcdInk(0xFFB5FFCE);
    const juce::Colour lcdDim(0xFF72D99A);
    const juce::Colour carCol(0xFF52FFB8);
    const juce::Colour modCol(0xFFFFD466);

    // Top 2-line retro dot-matrix readout
    auto txtArea = scr.reduced(8.0f, 5.0f);
    auto line1 = txtArea.removeFromTop(16.0f);
    auto line2 = txtArea.removeFromTop(14.0f);
    g.setFont(juce::FontOptions(11.0f, juce::Font::bold));
    g.setColour(lcdInk);
    g.drawText(kAlgTitles[alg], line1, juce::Justification::centredLeft);
    g.setFont(juce::FontOptions(9.5f, juce::Font::bold));
    g.setColour(lcdDim);
    g.drawText("FM:" + juce::String(fmPct) + "%  MOD:" + juce::String(rMod, 1)
               + "  TINE:" + juce::String(rTine, 1) + "  FB:" + juce::String(fbPct) + "%",
               line2, juce::Justification::centredLeft);

    // Live 6-Operator FM Topology Diagram!
    auto diag = txtArea.reduced(4.0f, 3.0f);
    struct OpNode { float nx, ny; bool isCarrier; };
    // Normalized positions [0..1] for OP1..OP6 per algorithm
    static constexpr OpNode kLayouts[8][6] = {
        { {0.22f,0.82f,true}, {0.22f,0.44f,false}, {0.68f,0.82f,true}, {0.68f,0.56f,false}, {0.68f,0.32f,false}, {0.68f,0.10f,false} }, // Alg 1
        { {0.18f,0.78f,true}, {0.18f,0.28f,false}, {0.50f,0.78f,true}, {0.50f,0.28f,false}, {0.82f,0.78f,true},  {0.82f,0.28f,false} }, // Alg 2 (EP1)
        { {0.50f,0.84f,true}, {0.20f,0.48f,false}, {0.50f,0.48f,false},{0.50f,0.16f,false}, {0.80f,0.48f,false}, {0.80f,0.16f,false} }, // Alg 3 (Bass)
        { {0.22f,0.80f,true}, {0.22f,0.36f,false}, {0.66f,0.80f,true}, {0.54f,0.42f,false}, {0.78f,0.42f,false}, {0.78f,0.12f,false} }, // Alg 4 (Bell)
        { {0.24f,0.82f,true}, {0.24f,0.48f,false}, {0.24f,0.16f,false},{0.60f,0.76f,true},  {0.84f,0.76f,true},  {0.72f,0.24f,false} }, // Alg 5 (Brass)
        { {0.16f,0.80f,true}, {0.16f,0.30f,false}, {0.44f,0.80f,true}, {0.66f,0.80f,true},  {0.88f,0.80f,true},  {0.66f,0.22f,false} }, // Alg 6 (Pad)
        { {0.28f,0.82f,true}, {0.28f,0.48f,false}, {0.28f,0.16f,false},{0.72f,0.82f,true},  {0.72f,0.48f,false}, {0.72f,0.16f,false} }, // Alg 7 (Organ)
        { {0.10f,0.62f,true}, {0.26f,0.62f,true},  {0.42f,0.62f,true}, {0.58f,0.62f,true},  {0.74f,0.62f,true},  {0.90f,0.62f,true}  }  // Alg 8 (Add6)
    };
    static constexpr int kEdges[8][5][2] = {
        { {5,4},{4,3},{3,2},{1,0},{-1,-1} },
        { {5,4},{3,2},{1,0},{-1,-1},{-1,-1} },
        { {5,4},{4,0},{3,2},{2,0},{1,0} },
        { {5,4},{4,2},{3,2},{1,0},{-1,-1} },
        { {5,4},{5,3},{2,1},{1,0},{-1,-1} },
        { {5,4},{5,3},{5,2},{1,0},{-1,-1} },
        { {5,4},{4,3},{2,1},{1,0},{-1,-1} },
        { {-1,-1},{-1,-1},{-1,-1},{-1,-1},{-1,-1} }
    };

    auto ptOf = [&](int op) -> juce::Point<float> {
        return { diag.getX() + kLayouts[alg][op].nx * diag.getWidth(),
                 diag.getY() + kLayouts[alg][op].ny * diag.getHeight() };
    };

    // Draw modulation arrows
    g.setColour(lcdDim.withAlpha(0.85f));
    for (int e = 0; e < 5; ++e)
    {
        int src = kEdges[alg][e][0], dst = kEdges[alg][e][1];
        if (src < 0 || dst < 0) continue;
        auto p0 = ptOf(src), p1 = ptOf(dst);
        g.drawLine(p0.x, p0.y, p1.x, p1.y, 1.5f);
    }

    // Draw Op6 self-feedback loop indicator
    {
        auto p6 = ptOf(5);
        g.setColour(modCol.withAlpha(0.85f));
        g.drawRoundedRectangle(p6.x + 8.0f, p6.y - 7.0f, 11.0f, 11.0f, 2.0f, 1.2f);
    }

    // Draw OP1..OP6 glowing boxes
    g.setFont(juce::FontOptions(8.5f, juce::Font::bold));
    for (int op = 0; op < 6; ++op)
    {
        auto p = ptOf(op);
        const bool isCar = kLayouts[alg][op].isCarrier;
        juce::Rectangle<float> box(p.x - 12.0f, p.y - 8.5f, 24.0f, 17.0f);
        g.setColour(isCar ? juce::Colour(0xFF1A4B33) : juce::Colour(0xFF2E3B1F));
        g.fillRoundedRectangle(box, 2.5f);
        g.setColour(isCar ? carCol : modCol);
        g.drawRoundedRectangle(box, 2.5f, isCar ? 1.5f : 1.1f);
        g.drawText("OP" + juce::String(op + 1), box, juce::Justification::centred);
    }
}

void ClassicSynthDeck::drawClavier2Monitor(juce::Graphics& g, juce::Rectangle<float> mon)
{
    // Iconic Synclavier II Smoked-Glass Red/Amber 24-Harmonic Additive LED Bar-Graph & Partial Timbre Readout!
    g.setColour(juce::Colour(0xFF0A080A));
    g.fillRoundedRectangle(mon, 5.0f);
    g.setColour(juce::Colour(0xFF5A2A2C));
    g.drawRoundedRectangle(mon, 5.0f, 1.3f);

    auto scr = mon.reduced(5.0f);
    juce::ColourGradient bg(juce::Colour(0xFF1D0D0F), scr.getCentreX(), scr.getY(),
                            juce::Colour(0xFF0D0708), scr.getCentreX(), scr.getBottom(), false);
    g.setGradientFill(bg);
    g.fillRoundedRectangle(scr, 3.0f);

    // Subtle LED matrix grid lines
    g.setColour(juce::Colour(0xFFFF3838).withAlpha(0.07f));
    for (int y = static_cast<int>(scr.getY()) + 3; y < static_cast<int>(scr.getBottom()) - 2; y += 5)
        g.drawHorizontalLine(y, scr.getX() + 2.0f, scr.getRight() - 2.0f);

    const int bank = juce::jlimit(0, 7, static_cast<int>(std::round(getParamRaw(ParamID::oscAWt))));
    static const char* kBankTitles[8] = {
        "TIMBRE 01: BEAT IT METALLIC GONG",
        "TIMBRE 02: GLASS HARP 24-PARTIAL",
        "TIMBRE 03: SYNCLAVIER POLY BRASS",
        "TIMBRE 04: HOLLOW DIGITAL FLUTE",
        "TIMBRE 05: CATHEDRAL PIPE ORGAN",
        "TIMBRE 06: DIGITAL VOCAL CHOIR",
        "TIMBRE 07: SILK HOLLYWOOD STRINGS",
        "TIMBRE 08: AI CUSTOM 24-HARMONICS"
    };
    static constexpr float kNedRatios[8] = { 0.50f, 1.00f, 1.41f, 2.00f, 2.76f, 3.14f, 5.00f, 7.00f };
    const float fmRatio = kNedRatios[juce::jlimit(0, 7, static_cast<int>(std::round(getParamRaw(ParamID::oscBWtPos) * 7.0f)))];
    const int fmPct   = static_cast<int>(std::round(getParamRaw(ParamID::oscAWarpAmt) * 100.0f));
    const float morph = getParamRaw(ParamID::oscAWtPos);
    const int dacPct  = static_cast<int>(std::round(getParamRaw(ParamID::fltDrive) * 100.0f));

    auto txtArea = scr.reduced(7.0f, 4.0f);
    auto line1 = txtArea.removeFromTop(16.0f);
    auto line2 = txtArea.removeFromTop(14.0f);

    g.setFont(juce::FontOptions(10.5f, juce::Font::bold));
    g.setColour(juce::Colour(0xFFFF5A5A));
    g.drawText(kBankTitles[bank], line1, juce::Justification::centredLeft);

    g.setFont(juce::FontOptions(9.2f, juce::Font::bold));
    g.setColour(juce::Colour(0xFFFFB266));
    g.drawText("4 PARTIALS  |  FM:" + juce::String(fmPct) + "%  RATIO:" + juce::String(fmRatio, 2)
               + "  AIR:" + juce::String(dacPct) + "%",
               line2, juce::Justification::centredLeft);

    // Compute exact 24 harmonic bar heights matching the DSP engine!
    std::array<float, 24> h24 {};
    if (bank == 7)
    {
        auto hA = engine.getWavetableBank().getCustomHarmonicsStart(0);
        for (int i = 0; i < 24; ++i)
            h24[static_cast<size_t>(i)] = (i < static_cast<int>(hA.size())) ? std::abs(hA[static_cast<size_t>(i)]) : 0.0f;
    }
    else
    {
        getClavier24Harmonics(bank, morph, h24);
    }

    auto barArea = txtArea.reduced(2.0f, 3.0f);
    auto labelRow = barArea.removeFromBottom(12.0f);
    const float slotW = barArea.getWidth() / 24.0f;
    const float barW  = std::max(3.0f, slotW - 3.0f);

    for (int i = 0; i < 24; ++i)
    {
        float x = barArea.getX() + static_cast<float>(i) * slotW + 1.5f;
        float amp = juce::jlimit(0.0f, 1.0f, h24[static_cast<size_t>(i)]);
        float bh = std::max(2.0f, amp * (barArea.getHeight() - 4.0f));
        float by = barArea.getBottom() - bh;

        // Dim unlit LED column track
        g.setColour(juce::Colour(0xFF2C1315));
        g.fillRoundedRectangle(x, barArea.getY() + 2.0f, barW, barArea.getHeight() - 4.0f, 1.5f);

        // Glowing crimson-to-amber additive LED bar!
        juce::ColourGradient barG(juce::Colour(0xFFFFB84D), x, barArea.getY(),
                                  juce::Colour(0xFFE82222), x, barArea.getBottom(), false);
        g.setGradientFill(barG);
        g.fillRoundedRectangle(x, by, barW, bh, 1.5f);

        // Bright top LED segment cap
        g.setColour(juce::Colour(0xFFFFD8A8).withAlpha(0.75f));
        g.fillRect(x, by, barW, std::min(2.2f, bh));
    }

    g.setFont(juce::FontOptions(7.8f, juce::Font::bold));
    g.setColour(juce::Colour(0xFFC27E7E));
    for (int i : { 0, 3, 7, 11, 15, 19, 23 })
    {
        float x = labelRow.getX() + static_cast<float>(i) * slotW;
        g.drawText("H" + juce::String(i + 1), juce::Rectangle<float>(x - 4.0f, labelRow.getY(), slotW + 8.0f, labelRow.getHeight()),
                   juce::Justification::centred);
    }
}

void ClassicSynthDeck::paint(juce::Graphics& g)
{
    if (faceCache.isNull() || faceCache.getWidth() != getWidth() || faceCache.getHeight() != getHeight())
        rebuildFaceplateCache();
    if (!faceCache.isNull())
        g.drawImageAt(faceCache, 0, 0);

    if (currentModel == Model_Acidline303 && !acidStripBounds.isEmpty())
        drawAcid303StepStrip(g, acidStripBounds);
    else if (currentModel == Model_Vektor7 && !dx7LcdBounds.isEmpty())
        drawVektor7Lcd(g, dx7LcdBounds);
    else if (currentModel == Model_ClavierII && !clavierMonBounds.isEmpty())
        drawClavier2Monitor(g, clavierMonBounds);
    else if (currentModel == Model_OracleV && !oracle5LedBounds.isEmpty())
    {
        drawSevenSegDisplay(g, oracle5LedBounds, juce::String(oracle5ProgramNum), juce::Colour(0xFFFF2B20));
    }
    else if (currentModel == Model_Helios8 && !helios8LcdBounds.isEmpty())
    {
        drawHelios8Lcd(g, helios8LcdBounds);
    }
    else if (currentModel == Model_Aurelia106 && !juno60LedBounds.isEmpty())
    {
        drawSevenSegDisplay(g, juno60LedBounds, juce::String(juno60PatchNum), juce::Colour(0xFFFF2B20));
    }
    else if (currentModel == Model_Linear50)
    {
        if (!linear50LcdBounds.isEmpty())    drawLinear50Lcd(g, linear50LcdBounds);
        if (!linear50StructBounds.isEmpty()) drawLinear50Schematics(g, linear50StructBounds);
    }
    else if (currentModel == Model_MeridianM1)
    {
        if (!meridianM1LcdBounds.isEmpty())  drawMeridianM1Lcd(g, meridianM1LcdBounds);
    }
    else if (currentModel == Model_VirtuosoVL1)
    {
        if (!virtuosoVL1LcdBounds.isEmpty()) drawVirtuosoVL1Lcd(g, virtuosoVL1LcdBounds);
    }
    else if (currentModel == Model_Colossus55)
    {
        if (!colossus914Bounds.isEmpty()) drawColossus914Bank(g, colossus914Bounds);
        if (!colossus960Bounds.isEmpty()) drawColossus960Sequencer(g, colossus960Bounds);
    }
    else if (currentModel == Model_Cobalt22)
    {
        if (!cobalt22LcdBounds.isEmpty()) drawCobalt22Lcd(g, cobalt22LcdBounds);
    }
}

void ClassicSynthDeck::resized()
{
    const float w = static_cast<float>(getWidth());
    const float h = static_cast<float>(getHeight());
    if (w <= 8.0f || h <= 8.0f) return;

    for (auto& slot : controls)
    {
        auto r = slot.relBounds;
        slot.ctrl->setBounds(static_cast<int>(r.getX() * w), static_cast<int>(r.getY() * h),
                             static_cast<int>(r.getWidth() * w), static_cast<int>(r.getHeight() * h));
    }
    for (auto& slot : switches)
    {
        auto r = slot.relBounds;
        slot.sw->setBounds(static_cast<int>(r.getX() * w), static_cast<int>(r.getY() * h),
                           static_cast<int>(r.getWidth() * w), static_cast<int>(r.getHeight() * h));
    }
    for (auto& slot : combos)
    {
        auto r = slot.relBounds;
        slot.box->setBounds(static_cast<int>(r.getX() * w), static_cast<int>(r.getY() * h),
                            static_cast<int>(r.getWidth() * w), static_cast<int>(r.getHeight() * h));
    }
    for (auto& slot : modelVActions)
    {
        auto r = slot.relBounds;
        slot.btn->setBounds(static_cast<int>(r.getX() * w), static_cast<int>(r.getY() * h),
                            static_cast<int>(r.getWidth() * w), static_cast<int>(r.getHeight() * h));
    }
    if (anatomyCrt)
    {
        anatomyCrt->setBounds(static_cast<int>(0.022f * w), static_cast<int>(0.200f * h),
                              static_cast<int>(0.416f * w), static_cast<int>(0.558f * h));
    }
    if (fairlightCrt)
    {
        fairlightCrt->setBounds(static_cast<int>(0.040f * w), static_cast<int>(0.078f * h),
                                static_cast<int>(0.684f * w), static_cast<int>(0.790f * h));
    }
    if (linear50Joy)
    {
        linear50Joy->setBounds(static_cast<int>(0.168f * w), static_cast<int>(0.148f * h),
                               static_cast<int>(0.088f * w), static_cast<int>(0.370f * h));
    }
    if (meridianM1Joy)
    {
        meridianM1Joy->setBounds(static_cast<int>(0.016f * w), static_cast<int>(0.155f * h),
                                 static_cast<int>(0.098f * w), static_cast<int>(0.340f * h));
    }
    if (virtuosoVL1Wheels)
    {
        virtuosoVL1Wheels->setBounds(static_cast<int>(0.014f * w), static_cast<int>(0.486f * h),
                                     static_cast<int>(0.146f * w), static_cast<int>(0.460f * h));
    }
    if (lyricsEdit)
    {
        lyricsEdit->setBounds(static_cast<int>(0.460f * w), static_cast<int>(0.286f * h),
                              static_cast<int>(0.302f * w), static_cast<int>(0.072f * h));
    }
    if (beatPresetBox)
    {
        beatPresetBox->setBounds(static_cast<int>(0.835f * w), static_cast<int>(0.282f * h),
                                 static_cast<int>(0.140f * w), static_cast<int>(0.062f * h));
    }
    if (currentModel == Model_ModelV)
        updateModelVContextualVisibility();
    if (ribbonStrip)
    {
        ribbonStrip->setBounds(static_cast<int>(0.060f * w), static_cast<int>(0.884f * h),
                               static_cast<int>(0.880f * w), static_cast<int>(0.088f * h));
    }
    if (currentModel == Model_Acidline303)
        acidStripBounds = { 0.214f * w, 0.524f * h, 0.654f * w, 0.424f * h };
    if (currentModel == Model_Vektor7)
        dx7LcdBounds = { 0.232f * w, 0.506f * h, 0.228f * w, 0.422f * h };
    if (currentModel == Model_ClavierII)
        clavierMonBounds = { 0.450f * w, 0.118f * h, 0.216f * w, 0.355f * h };
    if (currentModel == Model_OracleV)
        oracle5LedBounds = { 0.440f * w, 0.630f * h, 0.078f * w, 0.115f * h };
    if (currentModel == Model_Helios8)
        helios8LcdBounds = { 0.472f * w, 0.746f * h, 0.170f * w, 0.172f * h };
    if (currentModel == Model_Aurelia106)
        juno60LedBounds = { 0.831f * w, 0.432f * h, 0.042f * w, 0.088f * h };
    if (currentModel == Model_Linear50)
    {
        linear50LcdBounds    = { 0.278f * w, 0.151f * h, 0.320f * w, 0.160f * h };
        linear50StructBounds = { 0.614f * w, 0.145f * h, 0.368f * w, 0.382f * h };
    }
    if (currentModel == Model_MeridianM1)
    {
        meridianM1LcdBounds  = { 0.392f * w, 0.160f * h, 0.208f * w, 0.228f * h };
    }
    if (currentModel == Model_VirtuosoVL1)
    {
        virtuosoVL1LcdBounds = { 0.356f * w, 0.220f * h, 0.224f * w, 0.236f * h };
    }
    if (currentModel == Model_Colossus55)
    {
        colossus914Bounds = { 0.025f * w, 0.072f * h, 0.224f * w, 0.178f * h };
        colossus960Bounds = { 0.588f * w, 0.562f * h, 0.386f * w, 0.244f * h };
    }
    if (currentModel == Model_Cobalt22)
    {
        cobalt22LcdBounds = { 0.546f * w, 0.268f * h, 0.182f * w, 0.320f * h };
    }

    faceCache = {};
}

void ClassicSynthDeck::updateModelVContextualVisibility()
{
    if (currentModel != Model_ModelV) return;
    int m = juce::jlimit(0, 4, static_cast<int>(std::round(getParamRaw(ParamID::oscAWt))));
    lastModelVMode = m;
    const bool showTextGroup = (m <= 2);
    const bool showBeatGroup = (m == 3);
    const bool showCreature  = (m == 4);

    if (lyricsEdit)    lyricsEdit->setVisible(showTextGroup);
    if (beatPresetBox) beatPresetBox->setVisible(showBeatGroup);
    for (auto& a : modelVActions)
    {
        if (a.modeGroup < 0)      a.btn->setVisible(true);
        else if (a.modeGroup == 0) a.btn->setVisible(showTextGroup);
        else if (a.modeGroup == 3) a.btn->setVisible(showBeatGroup);
        else if (a.modeGroup == 4) a.btn->setVisible(showCreature);
    }
    repaint();
}

void ClassicSynthDeck::refreshLiveTelemetry()
{
    if (currentModel == Model_PageIIx)
    {
        if (fairlightCrt)
            fairlightCrt->refreshFrame();
        return;
    }
    if (currentModel == Model_Linear50)
    {
        const int st  = juce::jlimit(0, 6, static_cast<int>(std::round(getParamRaw(ParamID::oscAWt))));
        const int pcm = juce::jlimit(0, 7, static_cast<int>(std::round(getParamRaw(ParamID::oscBWt))));
        const float bal = getParamRaw(ParamID::oscABlend);
        const float cut = getParamRaw(ParamID::fltCutoff);
        const float res = getParamRaw(ParamID::fltRes);
        const int key = st * 16 + pcm;
        if (key != lastDx7Alg || std::abs(bal - lastDx7Fm) > 0.005f || std::abs(cut - lastDx7Fb) > 25.0f || std::abs(res - lastDx7ModR) > 0.005f)
        {
            lastDx7Alg = key; lastDx7Fm = bal; lastDx7Fb = cut; lastDx7ModR = res;
            if (!linear50LcdBounds.isEmpty())    repaint(linear50LcdBounds.toNearestInt().expanded(2));
            if (!linear50StructBounds.isEmpty()) repaint(linear50StructBounds.toNearestInt().expanded(2));
            if (linear50Joy) linear50Joy->repaint();
        }
        return;
    }
    if (currentModel == Model_MeridianM1)
    {
        const int ms1 = juce::jlimit(0, 7, static_cast<int>(std::round(getParamRaw(ParamID::oscAWt))));
        const int ms2 = juce::jlimit(0, 7, static_cast<int>(std::round(getParamRaw(ParamID::oscBWt))));
        const int dbl = (getParamRaw(ParamID::oscBOn) >= 0.5f && getParamRaw(ParamID::oscABlend) > 0.02f) ? 1 : 0;
        const float mix = getParamRaw(ParamID::oscABlend);
        const float cut = getParamRaw(ParamID::fltCutoff);
        const float drv = getParamRaw(ParamID::fltDrive);
        const int key = (dbl << 8) + (ms1 << 4) + ms2;
        if (key != lastDx7Alg || std::abs(mix - lastDx7Fm) > 0.005f || std::abs(cut - lastDx7Fb) > 25.0f || std::abs(drv - lastDx7ModR) > 0.005f)
        {
            lastDx7Alg = key; lastDx7Fm = mix; lastDx7Fb = cut; lastDx7ModR = drv;
            if (!meridianM1LcdBounds.isEmpty()) repaint(meridianM1LcdBounds.toNearestInt().expanded(2));
            if (meridianM1Joy) meridianM1Joy->repaint();
        }
        return;
    }
    if (currentModel == Model_VirtuosoVL1)
    {
        const int inst = juce::jlimit(0, 7, static_cast<int>(std::round(getParamRaw(ParamID::oscAWt))));
        const float br = getParamRaw(ParamID::oscAWtPos);
        const float em = getParamRaw(ParamID::oscAWarpAmt);
        const float gr = getParamRaw(ParamID::oscBWtPos);
        const float sc = getParamRaw(ParamID::fltDrive);
        if (inst != lastDx7Alg || std::abs(br - lastDx7Fm) > 0.005f || std::abs(em - lastDx7Fb) > 0.005f
            || std::abs(gr - lastDx7ModR) > 0.005f || std::abs(sc - lastDx7TinR) > 0.005f)
        {
            lastDx7Alg = inst; lastDx7Fm = br; lastDx7Fb = em; lastDx7ModR = gr; lastDx7TinR = sc;
            if (!virtuosoVL1LcdBounds.isEmpty()) repaint(virtuosoVL1LcdBounds.toNearestInt().expanded(2));
            if (virtuosoVL1Wheels) virtuosoVL1Wheels->repaint();
        }
        return;
    }
    if (currentModel == Model_Colossus55)
    {
        const int prof = juce::jlimit(0, 7, static_cast<int>(std::round(getParamRaw(ParamID::oscBWt))));
        const float mix = getParamRaw(ParamID::oscABlend);
        const float tlt = getParamRaw(ParamID::oscBWtPos);
        const int seqSt = engine.getArpEngine().getCurrentPlayStep();
        const int arpOn = (getParamRaw(ParamID::arpOn) >= 0.5f) ? 1 : 0;
        const int key = (arpOn << 4) + prof;
        if (key != lastDx7Alg || std::abs(mix - lastDx7Fm) > 0.005f || std::abs(tlt - lastDx7Fb) > 0.005f)
        {
            lastDx7Alg = key; lastDx7Fm = mix; lastDx7Fb = tlt;
            if (!colossus914Bounds.isEmpty()) repaint(colossus914Bounds.toNearestInt().expanded(2));
            if (!colossus960Bounds.isEmpty()) repaint(colossus960Bounds.toNearestInt().expanded(2));
        }
        if (seqSt != lastColossus960Step)
        {
            lastColossus960Step = seqSt;
            if (!colossus960Bounds.isEmpty()) repaint(colossus960Bounds.toNearestInt().expanded(2));
        }
        return;
    }
    if (currentModel == Model_Cobalt22)
    {
        const int wt = juce::jlimit(0, 7, static_cast<int>(std::round(getParamRaw(ParamID::oscAWt))));
        const float pos = getParamRaw(ParamID::oscAWtPos);
        const float grit = getParamRaw(ParamID::oscBWarpAmt);
        const float cut = getParamRaw(ParamID::fltCutoff);
        const float res = getParamRaw(ParamID::fltRes);
        if (wt != lastDx7Alg || std::abs(pos - lastDx7Fm) > 0.005f || std::abs(grit - lastDx7Fb) > 0.005f
            || std::abs(cut - lastDx7ModR) > 25.0f || std::abs(res - lastDx7TinR) > 0.005f)
        {
            lastDx7Alg = wt; lastDx7Fm = pos; lastDx7Fb = grit; lastDx7ModR = cut; lastDx7TinR = res;
            if (!cobalt22LcdBounds.isEmpty()) repaint(cobalt22LcdBounds.toNearestInt().expanded(2));
        }
        return;
    }
    if (currentModel == Model_Vektor7 || currentModel == Model_ClavierII)
    {
        const int alg = juce::jlimit(0, 7, static_cast<int>(std::round(getParamRaw(ParamID::oscAWt))));
        const float fm = getParamRaw(ParamID::oscAWarpAmt);
        const float fb = getParamRaw(ParamID::fltDrive);
        const float mr = getParamRaw(ParamID::oscAWtPos);
        const float tr = getParamRaw(ParamID::oscBWtPos);
        if (alg != lastDx7Alg || std::abs(fm - lastDx7Fm) > 0.005f || std::abs(fb - lastDx7Fb) > 0.005f
            || std::abs(mr - lastDx7ModR) > 0.005f || std::abs(tr - lastDx7TinR) > 0.005f)
        {
            lastDx7Alg = alg; lastDx7Fm = fm; lastDx7Fb = fb; lastDx7ModR = mr; lastDx7TinR = tr;
            const auto& r = (currentModel == Model_Vektor7) ? dx7LcdBounds : clavierMonBounds;
            if (!r.isEmpty())
                repaint(r.toNearestInt().expanded(2));
        }
        return;
    }

    if (currentModel != Model_ModelV) return;
    int m = juce::jlimit(0, 4, static_cast<int>(std::round(getParamRaw(ParamID::oscAWt))));
    if (m != lastModelVMode)
        updateModelVContextualVisibility();
    if (lyricsEdit && !lyricsEdit->hasKeyboardFocus(true))
    {
        juce::String curLyr = engine.getChimeraVocal().getLyrics();
        if (lyricsEdit->getText() != curLyr)
            lyricsEdit->setText(curLyr, juce::dontSendNotification);
    }
    if (beatPresetBox)
    {
        int bp = engine.getChimeraVocal().getBeatPreset();
        if (beatPresetBox->getSelectedItemIndex() != bp)
            beatPresetBox->setSelectedItemIndex(bp, juce::dontSendNotification);
    }
    if (anatomyCrt)
        anatomyCrt->refreshFrame();
}

void ClassicSynthDeck::mouseDown(const juce::MouseEvent& e)
{
    if (currentModel == Model_Acidline303 && acidStripBounds.contains(e.position))
    {
        auto inner = acidStripBounds.reduced(8.0f, 6.0f);
        if (inner.contains(e.position))
        {
            int idx = juce::jlimit(0, 15, static_cast<int>(((e.position.x - inner.getX()) / inner.getWidth()) * 16.0f));
            auto st = engine.getArpEngine().getSteps()[static_cast<size_t>(idx)];
            if (!st.active)      { st.active = true;  st.accent = false; }
            else if (!st.accent) { st.accent = true; }
            else                 { st.active = false; st.accent = false; }
            engine.getArpEngine().setStep(idx, st);
            repaint();
        }
    }
    else if (currentModel == Model_NomadII)
    {
        // Interactive ARP Odyssey Mk3 PPC (Proportional Pitch Control) Pads: [b = Bend Down] [~ = Vibrato] [# = Bend Up]!
        const float fw = static_cast<float>(getWidth());
        const float fh = static_cast<float>(getHeight());
        for (int p = 0; p < 3; ++p)
        {
            auto padR = juce::Rectangle<float>((0.032f + static_cast<float>(p) * 0.040f) * fw, 0.748f * fh, 0.034f * fw, 0.088f * fh);
            if (padR.contains(e.position))
            {
                activePpcPad = p;
                if (p == 0)      engine.setUiPitchBend(-1.0f);
                else if (p == 1) engine.setUiModWheel(0.75f);
                else if (p == 2) engine.setUiPitchBend(1.0f);
                break;
            }
        }
    }
    else if (currentModel == Model_Linear50 && linear50StructBounds.contains(e.position))
    {
        // Click any of the 7 LA Structure schematic boxes (1..7) on the right D-50 panel!
        auto topHalf = linear50StructBounds.withHeight(linear50StructBounds.getHeight() * 0.52f).reduced(6.0f, 14.0f);
        if (topHalf.contains(e.position))
        {
            const int idx = juce::jlimit(0, 6, static_cast<int>(((e.position.x - topHalf.getX()) / topHalf.getWidth()) * 7.0f));
            setParamRaw(ParamID::oscAWt, static_cast<float>(idx));
            repaint();
        }
    }
}

void ClassicSynthDeck::mouseUp(const juce::MouseEvent&)
{
    if (activePpcPad >= 0)
    {
        if (activePpcPad == 0 || activePpcPad == 2)
            engine.setUiPitchBend(0.0f);
        else if (activePpcPad == 1)
            engine.setUiModWheel(0.0f);
        activePpcPad = -1;
    }
}

// =================================================================================================
// FairlightCrtMonitor — Authentic 1983 Fairlight CMI Series IIx 3D Curved P31 Green-Phosphor CRT!
// =================================================================================================
float FairlightCrtMonitor::getParamRaw(const juce::String& id) const
{
    if (auto* v = apvts.getRawParameterValue(id))
        return v->load(std::memory_order_relaxed);
    return 0.0f;
}

void FairlightCrtMonitor::setParamRaw(const juce::String& id, float rawVal)
{
    if (auto* p = apvts.getParameter(id))
        p->setValueNotifyingHost(juce::jlimit(0.0f, 1.0f, p->convertTo0to1(rawVal)));
}

void FairlightCrtMonitor::rebuildCrtShellCache()
{
    const int w = getWidth();
    const int h = getHeight();
    if (w <= 8 || h <= 8) return;

    crtShellCache = juce::Image(juce::Image::RGB, w, h, true, juce::SoftwareImageType());
    juce::Graphics g(crtShellCache);
    const float fw = static_cast<float>(w);
    const float fh = static_cast<float>(h);

    // 1. Deep Recessed P31 Green-Phosphor Curved CRT Glass Base (brighter center glow -> dark tube corners!)
    g.fillAll(juce::Colour(0xFF040905));
    juce::ColourGradient tubeGlow(juce::Colour(0xFF082812), fw * 0.48f, fh * 0.44f,
                                  juce::Colour(0xFF010803), fw * 0.02f, fh * 0.02f, true);
    g.setGradientFill(tubeGlow);
    g.fillRoundedRectangle(2.0f, 2.0f, fw - 4.0f, fh - 4.0f, 16.0f);

    // 2. Authentic 1983 Horizontal CRT Raster Scanlines (zero per-frame cost!)
    g.setColour(juce::Colours::black.withAlpha(0.24f));
    for (int y = 4; y < h - 4; y += 2)
        g.drawHorizontalLine(y, 5.0f, fw - 5.0f);

    // 3. Curved 3D Glass Tube Edge Vignette + Top-Left Studio Softbox Glass Specular Arc!
    juce::Path glassArc;
    glassArc.startNewSubPath(16.0f, fh * 0.34f);
    glassArc.quadraticTo(22.0f, 14.0f, fw * 0.48f, 12.0f);
    glassArc.quadraticTo(fw * 0.24f, 24.0f, 16.0f, fh * 0.34f);
    glassArc.closeSubPath();
    juce::ColourGradient specG(juce::Colour(0xFF8CFFAC).withAlpha(0.095f), 20.0f, 14.0f,
                               juce::Colours::transparentBlack, fw * 0.38f, fh * 0.26f, false);
    g.setGradientFill(specG);
    g.fillPath(glassArc);

    // Curved inner CRT tube rim shadow (gives physical glass dome depth!)
    g.setColour(juce::Colours::black.withAlpha(0.88f));
    g.drawRoundedRectangle(1.0f, 1.0f, fw - 2.0f, fh - 2.0f, 16.0f, 4.0f);
    g.setColour(juce::Colour(0xFF28753F).withAlpha(0.32f));
    g.drawRoundedRectangle(4.5f, 4.5f, fw - 9.0f, fh - 9.0f, 13.0f, 1.2f);
}

void FairlightCrtMonitor::refreshFrame(bool forceRepaint)
{
    const int vc = juce::jlimit(0, 7, static_cast<int>(std::round(getParamRaw(ParamID::oscAWt))));
    const int vOn = engine.getActiveVoiceCount();
    const float mr = getParamRaw(ParamID::oscAWtPos);
    const float ck = getParamRaw(ParamID::oscAWarpAmt);
    const float gr = getParamRaw(ParamID::fltDrive);
    const float ct = getParamRaw(ParamID::fltCutoff);
    const float ar = getParamRaw(ParamID::oscBWtPos);
    const bool  ch = getParamRaw(ParamID::fxChorusOn) >= 0.5f;
    const bool  hl = getParamRaw(ParamID::fxReverbOn) >= 0.5f;

    if (forceRepaint || vc != lastVoice || vOn != lastVoicesOn
        || std::abs(mr - lastMorph) > 0.005f || std::abs(ck - lastClk) > 0.005f
        || std::abs(gr - lastGrit) > 0.005f || std::abs(ct - lastCut) > 20.0f
        || std::abs(ar - lastAir) > 0.005f || ch != lastChorus || hl != lastHall)
    {
        lastVoice = vc; lastVoicesOn = vOn; lastMorph = mr; lastClk = ck;
        lastGrit = gr; lastCut = ct; lastAir = ar; lastChorus = ch; lastHall = hl;
        repaint();
    }
}

void FairlightCrtMonitor::handleLightPenAt(juce::Point<float> pt, bool isClick)
{
    const float fw = static_cast<float>(getWidth());
    const float fh = static_cast<float>(getHeight());
    if (fw < 40.0f || fh < 40.0f) return;

    const auto screen = juce::Rectangle<float>(12.0f, 10.0f, fw - 24.0f, fh - 20.0f);
    const auto tabBar = juce::Rectangle<float>(screen.getX(), screen.getY() + 22.0f, screen.getWidth(), 21.0f);
    const auto diskBar = juce::Rectangle<float>(screen.getX(), screen.getBottom() - 36.0f, screen.getWidth(), 22.0f);
    const auto plotArea = juce::Rectangle<float>(screen.getX() + 4.0f, tabBar.getBottom() + 5.0f,
                                                 screen.getWidth() - 8.0f, diskBar.getY() - tabBar.getBottom() - 10.0f);

    if (isClick && tabBar.contains(pt))
    {
        const float relX = (pt.x - tabBar.getX()) / tabBar.getWidth();
        if (relX < 0.333f)      activePage = 0; // Page D: 3D Waterfall
        else if (relX < 0.666f) activePage = 1; // Page 6: Waveform
        else                    activePage = 2; // Page 4: 32H Light Pen
        repaint();
        return;
    }

    if (isClick && diskBar.contains(pt))
    {
        const int idx = juce::jlimit(0, 7, static_cast<int>(((pt.x - diskBar.getX()) / diskBar.getWidth()) * 8.0f));
        setParamRaw(ParamID::oscAWt, static_cast<float>(idx));
        refreshFrame(true);
        return;
    }

    if (plotArea.contains(pt))
    {
        const float nx = juce::jlimit(0.0f, 1.0f, (pt.x - plotArea.getX()) / plotArea.getWidth());
        const float ny = juce::jlimit(0.0f, 1.0f, 1.0f - (pt.y - plotArea.getY()) / plotArea.getHeight());
        penPos = { nx, 1.0f - ny };

        if (activePage == 2)
        {
            // PAGE 4 LIGHT-PEN HARMONIC PAINTER! Paint any of the 32 harmonics directly on the CRT!
            int hIdx = juce::jlimit(0, 31, static_cast<int>(nx * 32.0f));
            auto curH = engine.getWavetableBank().getCustomHarmonicsStart(0);
            if (curH.size() < 32)
            {
                std::array<float, 32> seed {};
                int curVoice = juce::jlimit(0, 6, static_cast<int>(std::round(getParamRaw(ParamID::oscAWt))));
                getFairlight32Harmonics(curVoice, getParamRaw(ParamID::oscAWtPos), seed);
                curH.assign(seed.begin(), seed.end());
            }
            curH[static_cast<size_t>(hIdx)] = juce::jlimit(0.0f, 1.0f, ny);
            engine.getWavetableBank().setCustomHarmonics(0, curH, curH, "CMI LightPen 32H");
            setParamRaw(ParamID::oscAWt, 7.0f); // Switch to AI32H.VC custom voice!
            refreshFrame(true);
        }
        else
        {
            // PAGE D & PAGE 6 LIGHT-PEN LIVE CONTROL: X = Time Morph, Y = SSM2045 Filter Cutoff!
            setParamRaw(ParamID::oscAWtPos, nx);
            const float cutHz = 180.0f * std::pow(90.0f, ny); // 180 Hz .. 16.2 kHz logarithmic!
            setParamRaw(ParamID::fltCutoff, juce::jlimit(180.0f, 16500.0f, cutHz));
            refreshFrame(true);
        }
    }
}

void FairlightCrtMonitor::mouseDown(const juce::MouseEvent& e)
{
    penActive = true;
    handleLightPenAt(e.position, true);
}

void FairlightCrtMonitor::mouseDrag(const juce::MouseEvent& e)
{
    penActive = true;
    handleLightPenAt(e.position, false);
}

void FairlightCrtMonitor::paint(juce::Graphics& g)
{
    if (crtShellCache.isNull() || crtShellCache.getWidth() != getWidth() || crtShellCache.getHeight() != getHeight())
        rebuildCrtShellCache();
    if (!crtShellCache.isNull())
        g.drawImageAt(crtShellCache, 0, 0);

    const float fw = static_cast<float>(getWidth());
    const float fh = static_cast<float>(getHeight());
    if (fw < 40.0f || fh < 40.0f) return;

    const juce::Colour p31Bright(0xFF4EFF84);
    const juce::Colour p31Glow(0xFF2AE864);
    const juce::Colour p31Mid(0xFF1AA846);
    const juce::Colour p31Dim(0xFF0E5C27);
    const juce::Colour p31DarkBg(0xFF031408);

    const int voiceIdx = juce::jlimit(0, 7, static_cast<int>(std::round(getParamRaw(ParamID::oscAWt))));
    const float morph  = getParamRaw(ParamID::oscAWtPos);
    const float clk01  = getParamRaw(ParamID::oscAWarpAmt);
    const float clkKhz = (9500.0f + clk01 * clk01 * 26500.0f) * 0.001f;
    const int gritPct  = static_cast<int>(std::round(getParamRaw(ParamID::fltDrive) * 100.0f));
    const float cutKhz = getParamRaw(ParamID::fltCutoff) * 0.001f;
    const int vActive  = engine.getActiveVoiceCount();

    static const char* kDiskFiles[8] = {
        "ARR1.VC", "ORCH5.VC", "SARARR.VC", "FLUTE.VC",
        "CELLO.VC", "GLASS.VC", "BRASS.VC", "AI32H.VC"
    };
    static const char* kPageTitles[3] = {
        "PAGE D  --  3D HARMONIC TIME DISPLAY",
        "PAGE 6  --  WAVEFORM & 8-BIT MONITOR",
        "PAGE 4  --  32-HARMONIC LIGHT-PEN EDITOR"
    };

    const auto screen = juce::Rectangle<float>(12.0f, 10.0f, fw - 24.0f, fh - 20.0f);

    // 1. Authentic Fairlight CMI Top Monospace OS Header Line
    auto hdrRow = juce::Rectangle<float>(screen.getX(), screen.getY(), screen.getWidth(), 18.0f);
    g.setFont(juce::FontOptions(juce::Font::getDefaultMonospacedFontName(), 11.2f, juce::Font::bold));
    g.setColour(p31Bright);
    g.drawText(kPageTitles[activePage], hdrRow, juce::Justification::centredLeft);

    g.setFont(juce::FontOptions(juce::Font::getDefaultMonospacedFontName(), 10.0f, juce::Font::bold));
    g.setColour(p31Glow);
    g.drawText("FILE:" + juce::String(kDiskFiles[voiceIdx])
               + "  CLK:" + juce::String(clkKhz, 1) + "kHz"
               + "  8B:" + juce::String(gritPct) + "%"
               + "  SSM:" + juce::String(cutKhz, 1) + "k"
               + "  V:" + juce::String(vActive) + "/8",
               hdrRow, juce::Justification::centredRight);

    g.setColour(p31Mid.withAlpha(0.75f));
    g.drawHorizontalLine(static_cast<int>(hdrRow.getBottom()) + 1, screen.getX(), screen.getRight());

    // 2. Interactive Light-Pen Page Selector Tabs (Inverted Green Phosphor Block on Active Page!)
    auto tabBar = juce::Rectangle<float>(screen.getX(), screen.getY() + 22.0f, screen.getWidth(), 21.0f);
    static const char* kTabLabels[3] = {
        "[ PAGE D: 3D WATERFALL ]",
        "[ PAGE 6: WAVEFORM ]",
        "[ PAGE 4: 32H LIGHT PEN ]"
    };
    const float tw = tabBar.getWidth() / 3.0f;
    g.setFont(juce::FontOptions(juce::Font::getDefaultMonospacedFontName(), 10.0f, juce::Font::bold));
    for (int t = 0; t < 3; ++t)
    {
        auto tb = juce::Rectangle<float>(tabBar.getX() + static_cast<float>(t) * tw, tabBar.getY(), tw, tabBar.getHeight()).reduced(3.0f, 1.5f);
        if (t == activePage)
        {
            g.setColour(p31Glow);
            g.fillRect(tb);
            g.setColour(p31DarkBg);
            g.drawText(kTabLabels[t], tb, juce::Justification::centred);
        }
        else
        {
            g.setColour(p31Dim);
            g.drawRect(tb, 1.0f);
            g.setColour(p31Mid);
            g.drawText(kTabLabels[t], tb, juce::Justification::centred);
        }
    }

    auto diskBar = juce::Rectangle<float>(screen.getX(), screen.getBottom() - 36.0f, screen.getWidth(), 22.0f);
    auto plotArea = juce::Rectangle<float>(screen.getX() + 4.0f, tabBar.getBottom() + 5.0f,
                                           screen.getWidth() - 8.0f, diskBar.getY() - tabBar.getBottom() - 10.0f);

    // Helper to fetch 32 harmonics at normalized time t01 (works for both ROM voices 0..6 and AI/Light-Pen voice 7!)
    auto getVoiceH32 = [&](float t01, std::array<float, 32>& outH)
    {
        if (voiceIdx == 7)
        {
            auto h0 = engine.getWavetableBank().getCustomHarmonicsStart(0);
            auto h1 = engine.getWavetableBank().getCustomHarmonicsEnd(0);
            for (int i = 0; i < 32; ++i)
            {
                float a0 = (i < static_cast<int>(h0.size())) ? std::abs(h0[static_cast<size_t>(i)]) : 0.0f;
                float a1 = (i < static_cast<int>(h1.size())) ? std::abs(h1[static_cast<size_t>(i)]) : a0;
                outH[static_cast<size_t>(i)] = juce::jlimit(0.0f, 1.0f, a0 + t01 * (a1 - a0));
            }
        }
        else
        {
            getFairlight32Harmonics(voiceIdx, t01, outH);
        }
    };

    // 3. MAIN GREEN-PHOSPHOR CRT VIEWPORT (PAGE D / PAGE 6 / PAGE 4!)
    g.setColour(p31Dim.withAlpha(0.55f));
    g.drawRect(plotArea, 1.0f);

    if (activePage == 0)
    {
        // === PAGE D: THE ICONIC 1983 FAIRLIGHT CMI 3D ISOMETRIC SPECTRAL WATERFALL PLOT! ===
        const float px = plotArea.getX() + 24.0f;
        const float py = plotArea.getY() + 10.0f;
        const float pw = plotArea.getWidth() - 46.0f;
        const float ph = plotArea.getHeight() - 26.0f;

        constexpr int kSlices = 14;
        const float depthShiftX = pw * 0.24f;
        const float depthShiftY = ph * 0.44f;
        const float waveSpanX   = pw - depthShiftX;
        const float peakHeight  = ph * 0.50f;
        const float cutScale    = juce::jlimit(0.28f, 1.0f, std::log2(std::max(180.0f, getParamRaw(ParamID::fltCutoff)) / 180.0f) / 6.5f);

        // Isometric 3D Floor Reference Grid (back-left to front-right!)
        const float frontLeftX  = px;
        const float frontLeftY  = py + ph;
        const float backLeftX   = px + depthShiftX;
        const float backLeftY   = py + ph - depthShiftY;

        g.setColour(p31Dim.withAlpha(0.42f));
        g.drawLine(frontLeftX, frontLeftY, backLeftX, backLeftY, 1.0f);
        g.drawLine(frontLeftX, frontLeftY, frontLeftX + waveSpanX, frontLeftY, 1.0f);
        g.drawLine(backLeftX, backLeftY, backLeftX + waveSpanX, backLeftY, 0.8f);
        g.drawLine(frontLeftX + waveSpanX, frontLeftY, backLeftX + waveSpanX, backLeftY, 0.8f);

        // Highlighted active TIME MORPH slice index
        const int activeSlice = juce::jlimit(0, kSlices - 1, static_cast<int>(std::round((1.0f - morph) * static_cast<float>(kSlices - 1))));

        // Painter's Algorithm BACK-TO-FRONT (s = kSlices-1 at rear -> s = 0 at front) for crisp 3D hidden-line mountain occlusion!
        std::array<float, 32> h32 {};
        for (int s = kSlices - 1; s >= 0; --s)
        {
            const float depth01 = static_cast<float>(s) / static_cast<float>(kSlices - 1); // 0 = front (attack), 1 = back (sustain)
            const float t01 = juce::jlimit(0.0f, 1.0f, depth01 * 0.85f + morph * 0.15f);
            getVoiceH32(t01, h32);

            const float ox = frontLeftX + depth01 * depthShiftX;
            const float oy = frontLeftY - depth01 * depthShiftY;

            juce::Path ridge;
            juce::Path fillMask;
            for (int h = 0; h < 32; ++h)
            {
                const float hx = ox + (static_cast<float>(h) / 31.0f) * waveSpanX;
                // Gentle SSM2045 low-pass visual slope on upper harmonics!
                const float lpfVis = (h > 4) ? juce::jlimit(0.15f, 1.0f, cutScale + (1.0f - static_cast<float>(h) / 31.0f) * (1.0f - cutScale)) : 1.0f;
                const float amp = h32[static_cast<size_t>(h)] * lpfVis;
                const float hy = oy - amp * peakHeight;
                if (h == 0)
                {
                    ridge.startNewSubPath(hx, hy);
                    fillMask.startNewSubPath(hx, oy + 1.0f);
                    fillMask.lineTo(hx, hy);
                }
                else
                {
                    ridge.lineTo(hx, hy);
                    fillMask.lineTo(hx, hy);
                }
            }
            fillMask.lineTo(ox + waveSpanX, oy + 1.0f);
            fillMask.closeSubPath();

            // Hidden-line dark phosphor fill occludes slices behind this mountain!
            g.setColour(p31DarkBg.withAlpha(0.94f));
            g.fillPath(fillMask);

            const bool isActiveSlice = (s == activeSlice);
            if (isActiveSlice)
            {
                g.setColour(p31Bright.withAlpha(0.32f));
                g.strokePath(ridge, juce::PathStrokeType(3.6f));
                g.setColour(juce::Colour(0xFFA8FFC4));
                g.strokePath(ridge, juce::PathStrokeType(1.75f));
            }
            else
            {
                const float alpha = 0.42f + (1.0f - depth01) * 0.56f;
                g.setColour(p31Glow.withAlpha(alpha));
                g.strokePath(ridge, juce::PathStrokeType(1.25f));
            }
        }

        // Authentic Fairlight Isometric Axis Labels
        g.setFont(juce::FontOptions(juce::Font::getDefaultMonospacedFontName(), 9.0f, juce::Font::bold));
        g.setColour(p31Mid);
        g.drawText("HARMONICS  1  -  8  -  16  -  24  -  32",
                   juce::Rectangle<float>(frontLeftX, frontLeftY + 2.0f, waveSpanX, 13.0f), juce::Justification::centred);
        g.drawText("TIME 0..128", juce::Rectangle<float>(plotArea.getX() + 6.0f, py + 2.0f, 92.0f, 13.0f), juce::Justification::centredLeft);

        // Glowing Light-Pen Reticle on CRT when dragging (or subtle parked indicator)
        if (penActive)
        {
            const float lx = plotArea.getX() + penPos.x * plotArea.getWidth();
            const float ly = plotArea.getY() + penPos.y * plotArea.getHeight();
            g.setColour(p31Bright.withAlpha(0.35f));
            g.fillEllipse(lx - 11.0f, ly - 11.0f, 22.0f, 22.0f);
            g.setColour(juce::Colour(0xFFB8FFD0));
            g.drawLine(lx - 9.0f, ly, lx + 9.0f, ly, 1.3f);
            g.drawLine(lx, ly - 9.0f, lx, ly + 9.0f, 1.3f);
            g.drawEllipse(lx - 5.0f, ly - 5.0f, 10.0f, 10.0f, 1.1f);
        }
    }
    else if (activePage == 1)
    {
        // === PAGE 6: AUTHENTIC FAIRLIGHT CMI WAVEFORM & 8-BIT MONITOR ===
        auto inner = plotArea.reduced(10.0f, 10.0f);
        g.setColour(p31Dim.withAlpha(0.45f));
        for (int gx = 1; gx < 8; ++gx)
        {
            float x = inner.getX() + (static_cast<float>(gx) / 8.0f) * inner.getWidth();
            g.drawVerticalLine(static_cast<int>(x), inner.getY(), inner.getBottom());
        }
        g.drawHorizontalLine(static_cast<int>(inner.getCentreY()), inner.getX(), inner.getRight());

        std::array<float, 32> h32 {};
        getVoiceH32(morph, h32);

        const int steps = std::max(32, static_cast<int>(36.0f + clk01 * 180.0f));
        const float grit = getParamRaw(ParamID::fltDrive);
        juce::Path wave;
        for (int i = 0; i <= steps; ++i)
        {
            const float ph = static_cast<float>(i) / static_cast<float>(steps);
            float y = 0.0f;
            for (int h = 0; h < 20; ++h)
                y += h32[static_cast<size_t>(h)] * std::sin(6.2831853f * static_cast<float>(h + 1) * ph * 2.0f);
            y = juce::jlimit(-1.0f, 1.0f, y * 0.42f);
            if (grit > 0.05f)
            {
                float q = 32.0f - grit * 22.0f;
                y = std::round(y * q) / q;
            }
            const float wx = inner.getX() + ph * inner.getWidth();
            const float wy = inner.getCentreY() - y * (inner.getHeight() * 0.42f);
            if (i == 0) wave.startNewSubPath(wx, wy);
            else        wave.lineTo(wx, wy);
        }
        g.setColour(p31Bright.withAlpha(0.28f));
        g.strokePath(wave, juce::PathStrokeType(4.0f));
        g.setColour(p31Bright);
        g.strokePath(wave, juce::PathStrokeType(1.6f));

        // Loop markers
        const float loopX = inner.getX() + morph * inner.getWidth();
        g.setColour(juce::Colour(0xFFA8FFC4).withAlpha(0.75f));
        g.drawVerticalLine(static_cast<int>(loopX), inner.getY(), inner.getBottom());
        g.setFont(juce::FontOptions(juce::Font::getDefaultMonospacedFontName(), 9.2f, juce::Font::bold));
        g.drawText("LOOP POS: " + juce::String(static_cast<int>(morph * 128.0f)) + "/128",
                   inner.withHeight(14.0f), juce::Justification::centredLeft);
    }
    else
    {
        // === PAGE 4: 32-HARMONIC ADDITIVE LIGHT-PEN PAINTER! ===
        auto inner = plotArea.reduced(10.0f, 12.0f);
        auto lblRow = inner.removeFromBottom(13.0f);
        std::array<float, 32> h32 {};
        getVoiceH32(morph, h32);

        const float slotW = inner.getWidth() / 32.0f;
        const float bw = std::max(3.0f, slotW - 3.0f);
        for (int i = 0; i < 32; ++i)
        {
            const float x = inner.getX() + static_cast<float>(i) * slotW + 1.5f;
            const float amp = h32[static_cast<size_t>(i)];
            const float bh = std::max(2.0f, amp * (inner.getHeight() - 4.0f));
            const float by = inner.getBottom() - bh;
            g.setColour(p31Dim.withAlpha(0.32f));
            g.fillRect(x, inner.getY() + 2.0f, bw, inner.getHeight() - 4.0f);
            g.setColour(p31Glow);
            g.fillRect(x, by, bw, bh);
            g.setColour(juce::Colour(0xFFB2FFD0));
            g.fillRect(x, by, bw, std::min(2.5f, bh));
        }
        g.setFont(juce::FontOptions(juce::Font::getDefaultMonospacedFontName(), 8.5f, juce::Font::bold));
        g.setColour(p31Mid);
        g.drawText("LIGHT PEN: CLICK OR DRAG ACROSS BARS H1..H32 TO PAINT CUSTOM FAIRLIGHT TIMBRE", lblRow, juce::Justification::centred);
    }

    // 4. Bottom-Inside-CRT 8-Inch Floppy Disk Voice Selector Bar (.VC Files!)
    const float dw = diskBar.getWidth() / 8.0f;
    g.setFont(juce::FontOptions(juce::Font::getDefaultMonospacedFontName(), 9.2f, juce::Font::bold));
    for (int d = 0; d < 8; ++d)
    {
        auto db = juce::Rectangle<float>(diskBar.getX() + static_cast<float>(d) * dw, diskBar.getY(), dw, diskBar.getHeight()).reduced(2.0f, 1.5f);
        if (d == voiceIdx)
        {
            g.setColour(p31Bright);
            g.fillRect(db);
            g.setColour(p31DarkBg);
            g.drawText(kDiskFiles[d], db, juce::Justification::centred);
        }
        else
        {
            g.setColour(p31Dim);
            g.drawRect(db, 1.0f);
            g.setColour(p31Glow.withAlpha(0.85f));
            g.drawText(kDiskFiles[d], db, juce::Justification::centred);
        }
    }

    // 5. Authentic Fairlight CMI Command Line Footer inside CRT
    auto foot = juce::Rectangle<float>(screen.getX(), diskBar.getBottom() + 1.0f, screen.getWidth(), 13.0f);
    g.setFont(juce::FontOptions(juce::Font::getDefaultMonospacedFontName(), 8.6f, juce::Font::bold));
    g.setColour(p31Mid);
    g.drawText("CMI-OS IIx> LIGHT PEN: DRAG CRT (X=TIME MORPH, Y=SSM2045) | CLICK .VC DISK OR PAGE TABS", foot, juce::Justification::centred);
}

// =================================================================================================
// Linear50Joystick — Photorealistic 1987 Roland D-50 3D Recessed Circular XY Vector Joystick!
// =================================================================================================
void Linear50Joystick::mouseDown(const juce::MouseEvent& e)
{
    dragging = true;
    if (auto* pBal = apvts.getParameter(ParamID::oscABlend)) pBal->beginChangeGesture();
    if (auto* pCut = apvts.getParameter(ParamID::fltCutoff)) pCut->beginChangeGesture();
    applyPos(e.position);
}

void Linear50Joystick::mouseUp(const juce::MouseEvent&)
{
    if (dragging)
    {
        dragging = false;
        if (auto* pBal = apvts.getParameter(ParamID::oscABlend)) pBal->endChangeGesture();
        if (auto* pCut = apvts.getParameter(ParamID::fltCutoff)) pCut->endChangeGesture();
        repaint();
    }
}

void Linear50Joystick::mouseDoubleClick(const juce::MouseEvent&)
{
    if (auto* pBal = apvts.getParameter(ParamID::oscABlend))
    {
        pBal->beginChangeGesture();
        pBal->setValueNotifyingHost(0.48f);
        pBal->endChangeGesture();
    }
    if (auto* pCut = apvts.getParameter(ParamID::fltCutoff))
    {
        pCut->beginChangeGesture();
        pCut->setValueNotifyingHost(pCut->convertTo0to1(2650.0f));
        pCut->endChangeGesture();
    }
    repaint();
}

void Linear50Joystick::applyPos(juce::Point<float> pt)
{
    // Exact 1:1 geometric match with paint(): dome center tracks directly under the mouse cursor!
    auto b = getLocalBounds().toFloat().reduced(2.0f);
    const float side   = std::min(b.getWidth() - 10.0f, b.getHeight() - 26.0f);
    const float cx     = b.getCentreX();
    const float cy     = b.getCentreY() - 5.0f;
    const float rad    = std::max(14.0f, side * 0.48f);
    const float travel = rad * 0.56f;
    const float nx = juce::jlimit(0.0f, 1.0f, 0.5f + (pt.x - cx) / (2.0f * travel));
    const float ny = juce::jlimit(0.0f, 1.0f, 0.5f - (pt.y - cy) / (2.0f * travel));

    if (auto* pBal = apvts.getParameter(ParamID::oscABlend))
        pBal->setValueNotifyingHost(nx);
    if (auto* pCut = apvts.getParameter(ParamID::fltCutoff))
        pCut->setValueNotifyingHost(ny);
    repaint();
}

void Linear50Joystick::paint(juce::Graphics& g)
{
    auto b = getLocalBounds().toFloat().reduced(2.0f);
    const float bal = apvts.getRawParameterValue(ParamID::oscABlend)
        ? juce::jlimit(0.0f, 1.0f, apvts.getRawParameterValue(ParamID::oscABlend)->load(std::memory_order_relaxed)) : 0.5f;
    float cutNorm = 0.5f;
    if (auto* pCut = apvts.getParameter(ParamID::fltCutoff))
        cutNorm = juce::jlimit(0.0f, 1.0f, pCut->getValue());

    // Recessed molded charcoal housing frame
    g.setColour(juce::Colour(0xFF0E1014));
    g.fillRoundedRectangle(b, 5.0f);
    g.setColour(juce::Colours::white.withAlpha(0.14f));
    g.drawRoundedRectangle(b, 5.0f, 1.0f);

    const float side = std::min(b.getWidth() - 10.0f, b.getHeight() - 26.0f);
    const float cx = b.getCentreX();
    const float cy = b.getCentreY() - 5.0f;
    const float rad = std::max(14.0f, side * 0.48f);

    // Iconic 4 white D-50 directional triangles around the joystick dish (N / S / E / W!)
    auto drawTri = [&](float x0, float y0, float x1, float y1, float x2, float y2)
    {
        juce::Path tri; tri.addTriangle(x0, y0, x1, y1, x2, y2);
        g.setColour(juce::Colour(0xFFE6ECF2).withAlpha(0.85f));
        g.fillPath(tri);
    };
    const float aOff = rad + 4.5f;
    drawTri(cx, cy - aOff - 4.0f, cx - 3.5f, cy - aOff + 1.0f, cx + 3.5f, cy - aOff + 1.0f); // Up (TVF+)
    drawTri(cx, cy + aOff + 4.0f, cx - 3.5f, cy + aOff - 1.0f, cx + 3.5f, cy + aOff - 1.0f); // Down (TVF-)
    drawTri(cx - aOff - 4.0f, cy, cx - aOff + 1.0f, cy - 3.5f, cx - aOff + 1.0f, cy + 3.5f); // Left (PCM)
    drawTri(cx + aOff + 4.0f, cy, cx + aOff - 1.0f, cy - 3.5f, cx + aOff - 1.0f, cy + 3.5f); // Right (SYN)

    // Deep concave circular machined dish
    juce::ColourGradient wellG(juce::Colour(0xFF060709), cx - rad * 0.4f, cy - rad * 0.4f,
                               juce::Colour(0xFF282D35), cx + rad * 0.7f, cy + rad * 0.7f, false);
    g.setGradientFill(wellG);
    g.fillEllipse(cx - rad, cy - rad, rad * 2.0f, rad * 2.0f);
    g.setColour(juce::Colours::black.withAlpha(0.85f));
    g.drawEllipse(cx - rad, cy - rad, rad * 2.0f, rad * 2.0f, 1.6f);

    // Subtle concentric cyan vector crosshair inside dish
    g.setColour(juce::Colour(0xFF28B4F2).withAlpha(dragging ? 0.36f : 0.16f));
    g.drawLine(cx - rad * 0.78f, cy, cx + rad * 0.78f, cy, 0.8f);
    g.drawLine(cx, cy - rad * 0.78f, cx, cy + rad * 0.78f, 0.8f);
    g.drawEllipse(cx - rad * 0.46f, cy - rad * 0.46f, rad * 0.92f, rad * 0.92f, 0.7f);

    // Sculpted 3D Glossy Black Joystick Nub + Cast Shadow!
    const float travel = rad * 0.56f;
    const float jx = cx + (bal * 2.0f - 1.0f) * travel;
    const float jy = cy - (cutNorm * 2.0f - 1.0f) * travel;
    const float nubR = std::max(8.5f, rad * 0.34f);

    // Shaft connecting center socket to stick dome
    g.setColour(juce::Colour(0xFF0A0C0F));
    g.drawLine(cx, cy, jx, jy, nubR * 0.55f);
    // Soft grounded shadow inside dish
    g.setColour(juce::Colours::black.withAlpha(0.68f));
    g.fillEllipse(jx - nubR + 2.5f, jy - nubR + 4.0f, nubR * 2.0f, nubR * 2.0f);

    // Glossy 3D spherical joystick cap with recessed dimple
    juce::ColourGradient nubG(juce::Colour(0xFF4D5460), jx - nubR * 0.35f, jy - nubR * 0.40f,
                              juce::Colour(0xFF0A0B0E), jx + nubR * 0.7f,  jy + nubR * 0.7f, true);
    g.setGradientFill(nubG);
    g.fillEllipse(jx - nubR, jy - nubR, nubR * 2.0f, nubR * 2.0f);
    g.setColour(juce::Colour(0xFF28B4F2).withAlpha(dragging ? 0.95f : 0.48f));
    g.drawEllipse(jx - nubR * 0.52f, jy - nubR * 0.52f, nubR * 1.04f, nubR * 1.04f, 1.2f);
    g.setColour(juce::Colours::white.withAlpha(0.55f));
    g.fillEllipse(jx - nubR * 0.38f, jy - nubR * 0.42f, nubR * 0.36f, nubR * 0.24f);

    g.setColour(juce::Colour(0xFF9EA8B5));
    g.setFont(juce::FontOptions(7.2f, juce::Font::bold));
    g.drawText("JOYSTICK (P1/P2 / TVF)", b.withTop(b.getBottom() - 14.0f), juce::Justification::centred);
}

// =================================================================================================
// ClassicSynthDeck::drawLinear50Lcd — Authentic 1987 40x2 Backlit Olive-Sage Dot-Matrix LCD!
// =================================================================================================
void ClassicSynthDeck::drawLinear50Lcd(juce::Graphics& g, juce::Rectangle<float> lcd)
{
    static const char* kStructTxt[7] = { "1:S+S", "2:S+S+R", "3:P+S", "4:P+S+R", "5:S+P+R", "6:P+P", "7:P+P+R" };
    static const char* kPcmTxt[8]    = { "FANTASIA", "BRTH VOX", "PIZZAGOG", "BOW GLAS", "MARIMBA", "BRAS BIT", "PIPE ORG", "STL PLUK" };

    const int st  = juce::jlimit(0, 6, static_cast<int>(std::round(getParamRaw(ParamID::oscAWt))));
    const int pcm = juce::jlimit(0, 7, static_cast<int>(std::round(getParamRaw(ParamID::oscBWt))));
    const int bal = static_cast<int>(std::round(juce::jlimit(0.0f, 1.0f, getParamRaw(ParamID::oscABlend)) * 100.0f));
    const float cut = getParamRaw(ParamID::fltCutoff);
    const int res = static_cast<int>(std::round(juce::jlimit(0.0f, 1.0f, getParamRaw(ParamID::fltRes)) * 100.0f));
    const bool ch = getParamRaw(ParamID::fxChorusOn) >= 0.5f;
    const bool rv = getParamRaw(ParamID::fxReverbOn) >= 0.5f;
    const bool dl = getParamRaw(ParamID::fxDelayOn) >= 0.5f;

    // Authentic 1987 D-50 dark-olive / sage backlit LCD glass gradient
    juce::ColourGradient lcdG(juce::Colour(0xFF34472F), lcd.getCentreX(), lcd.getY(),
                              juce::Colour(0xFF1F2B1C), lcd.getCentreX(), lcd.getBottom(), false);
    g.setGradientFill(lcdG);
    g.fillRoundedRectangle(lcd, 3.0f);

    // Subtle LCD character-cell matrix grid lines
    g.setColour(juce::Colours::black.withAlpha(0.14f));
    g.drawHorizontalLine(static_cast<int>(lcd.getCentreY()), lcd.getX() + 4.0f, lcd.getRight() - 4.0f);
    g.setColour(juce::Colours::white.withAlpha(0.06f));
    g.fillRect(lcd.getX() + 2.0f, lcd.getY() + 2.0f, lcd.getWidth() - 4.0f, lcd.getHeight() * 0.34f);
    g.setColour(juce::Colours::black.withAlpha(0.75f));
    g.drawRoundedRectangle(lcd, 3.0f, 1.4f);

    const juce::String cutStr = (cut >= 1000.0f) ? (juce::String(cut / 1000.0f, 1) + "k") : (juce::String(static_cast<int>(cut)) + "Hz");
    juce::String fxTag;
    if (ch) fxTag += "CHR ";
    if (rv) fxTag += "REV ";
    if (dl) fxTag += "CHS";
    if (fxTag.isEmpty()) fxTag = "DRY";

    juce::String line1 = "I-1" + juce::String(pcm + 1) + " " + juce::String(kPcmTxt[pcm]).paddedRight(' ', 9)
                       + " STR:" + juce::String(kStructTxt[st]);
    juce::String line2 = "BAL:" + juce::String(bal).paddedLeft('0', 2) + "% TVF:" + cutStr.paddedRight(' ', 5)
                       + " Q:" + juce::String(res) + "% " + fxTag.trim();

    auto inner = lcd.reduced(10.0f, 7.0f);
    auto r1 = inner.removeFromTop(inner.getHeight() * 0.50f);
    auto r2 = inner;
    const auto monoFont = juce::FontOptions(juce::Font::getDefaultMonospacedFontName(), std::min(12.2f, r1.getHeight() * 0.62f), juce::Font::bold);
    g.setFont(monoFont);
    // Faint LCD drop-shadow behind active liquid-crystal pixels
    g.setColour(juce::Colour(0xFF0A1408).withAlpha(0.55f));
    g.drawText(line1, r1.translated(1.0f, 1.0f), juce::Justification::centredLeft, false);
    g.drawText(line2, r2.translated(1.0f, 1.0f), juce::Justification::centredLeft, false);

    g.setColour(juce::Colour(0xFFB4F59B));
    g.drawText(line1, r1, juce::Justification::centredLeft, false);
    g.setColour(juce::Colour(0xFF9BE682));
    g.drawText(line2, r2, juce::Justification::centredLeft, false);
}

// =================================================================================================
// ClassicSynthDeck::drawLinear50Schematics — Signature White-Silkscreen 7 LA Structures + TVF/EQ!
// =================================================================================================
void ClassicSynthDeck::drawLinear50Schematics(juce::Graphics& g, juce::Rectangle<float> panel)
{
    const int activeSt = juce::jlimit(0, 6, static_cast<int>(std::round(getParamRaw(ParamID::oscAWt))));
    const juce::Colour ink(0xFFE6ECF2);
    const juce::Colour cyan(0xFF28B4F2);
    const juce::Colour red (0xFFFF4B4B);

    g.setColour(juce::Colour(0xFF101318));
    g.fillRoundedRectangle(panel, 4.0f);
    g.setColour(ink.withAlpha(0.55f));
    g.drawRoundedRectangle(panel, 4.0f, 1.0f);

    // Header: "STRUCTURE (CLICK 1 - 7)"
    g.setFont(juce::FontOptions(7.6f, juce::Font::bold));
    g.setColour(ink.withAlpha(0.90f));
    g.drawText("STRUCTURE (CLICK 1 - 7)    S:SYNTH   P:PCM   R:RING MOD",
               panel.withHeight(13.0f).reduced(6.0f, 1.0f), juce::Justification::centredLeft);

    // Top Half: 7 Clickable Authentic D-50 LA Structure Routing Diagrams!
    auto structStrip = panel.withHeight(panel.getHeight() * 0.52f).reduced(6.0f, 14.0f);
    const float cellW = structStrip.getWidth() / 7.0f;
    static constexpr bool kP1Pcm[7] = { false, false, true,  true,  false, true,  true  };
    static constexpr bool kP2Pcm[7] = { false, false, false, false, true,  true,  true  };
    static constexpr bool kRing[7]  = { false, true,  false, true,  true,  false, true  };

    for (int s = 0; s < 7; ++s)
    {
        auto cell = juce::Rectangle<float>(structStrip.getX() + static_cast<float>(s) * cellW, structStrip.getY(),
                                           cellW, structStrip.getHeight()).reduced(1.5f, 0.5f);
        const bool isAct = (s == activeSt);
        g.setColour(isAct ? cyan.withAlpha(0.22f) : juce::Colour(0xFF171B22));
        g.fillRoundedRectangle(cell, 2.5f);
        g.setColour(isAct ? cyan : ink.withAlpha(0.45f));
        g.drawRoundedRectangle(cell, 2.5f, isAct ? 1.5f : 0.8f);

        // Structure number badge
        g.setFont(juce::FontOptions(7.5f, juce::Font::bold));
        g.setColour(isAct ? cyan.brighter(0.35f) : ink.withAlpha(0.85f));
        g.drawText(juce::String(s + 1), cell.withHeight(10.0f), juce::Justification::centred);

        // Mini [S] / [P] blocks & (R) Ring Mod symbol inside cell!
        const float midY1 = cell.getY() + cell.getHeight() * 0.44f;
        const float midY2 = cell.getY() + cell.getHeight() * 0.78f;
        const float bx = cell.getX() + 3.0f;
        const float bw = cell.getWidth() * 0.42f;
        const float bh = 11.0f;
        auto b1 = juce::Rectangle<float>(bx, midY1 - bh * 0.5f, bw, bh);
        auto b2 = juce::Rectangle<float>(bx, midY2 - bh * 0.5f, bw, bh);

        g.setColour(isAct ? cyan : ink.withAlpha(0.80f));
        g.drawRect(b1, 0.9f);
        g.drawRect(b2, 0.9f);
        g.setFont(juce::FontOptions(7.0f, juce::Font::bold));
        g.drawText(kP1Pcm[s] ? "P" : "S", b1, juce::Justification::centred);
        g.drawText(kP2Pcm[s] ? "P" : "S", b2, juce::Justification::centred);

        const float rx = cell.getRight() - 9.0f;
        const float ry = 0.5f * (midY1 + midY2);
        g.drawLine(b1.getRight(), midY1, rx - 4.0f, ry, 0.8f);
        g.drawLine(b2.getRight(), midY2, rx - 4.0f, ry, 0.8f);
        if (kRing[s])
        {
            g.setColour(isAct ? red.brighter(0.25f) : red.withAlpha(0.75f));
            g.drawEllipse(rx - 5.0f, ry - 5.0f, 10.0f, 10.0f, 1.0f);
            g.setFont(juce::FontOptions(6.4f, juce::Font::bold));
            g.drawText("R", juce::Rectangle<float>(rx - 5.0f, ry - 5.0f, 10.0f, 10.0f), juce::Justification::centred);
        }
        else
        {
            g.fillEllipse(rx - 2.0f, ry - 2.0f, 4.0f, 4.0f);
        }
    }

    // Bottom Half: Crisp White-Silkscreen TVF / TVA Envelope & 2-Band Parametric EQ Schematic (just like the photo!)
    auto botRow = panel.withTop(panel.getY() + panel.getHeight() * 0.53f).reduced(6.0f, 4.0f);
    auto envBox = botRow.removeFromLeft(botRow.getWidth() * 0.54f).reduced(1.0f, 0.0f);
    auto eqBox  = botRow.reduced(2.0f, 0.0f);

    g.setColour(ink.withAlpha(0.35f));
    g.drawRect(envBox, 0.8f);
    g.drawRect(eqBox, 0.8f);
    g.setFont(juce::FontOptions(7.0f, juce::Font::bold));
    g.setColour(ink.withAlpha(0.80f));
    g.drawText("TVF / TVA ENVELOPE", envBox.withHeight(11.0f).reduced(3.0f, 0.0f), juce::Justification::centredLeft);
    g.drawText("TVF RESPONSE & EQ",  eqBox.withHeight(11.0f).reduced(3.0f, 0.0f),  juce::Justification::centredLeft);

    // Live-animated ADSR / TVF envelope polyline
    const float atk = juce::jlimit(0.05f, 0.35f, getParamRaw(ParamID::envAttack(1)) * 0.35f + 0.08f);
    const float sus = juce::jlimit(0.15f, 0.88f, getParamRaw(ParamID::envSustain(1)));
    auto ep = envBox.withTrimmedTop(12.0f).reduced(5.0f, 4.0f);
    juce::Path envP;
    envP.startNewSubPath(ep.getX(), ep.getBottom());
    envP.lineTo(ep.getX() + ep.getWidth() * atk, ep.getY() + 2.0f);
    envP.lineTo(ep.getX() + ep.getWidth() * (atk + 0.24f), ep.getBottom() - ep.getHeight() * sus);
    envP.lineTo(ep.getX() + ep.getWidth() * 0.76f, ep.getBottom() - ep.getHeight() * sus);
    envP.lineTo(ep.getRight(), ep.getBottom());
    g.setColour(cyan.withAlpha(0.90f));
    g.strokePath(envP, juce::PathStrokeType(1.3f));

    // Live-animated TVF Cutoff + Resonance curve in right schematic box!
    const float cutN = juce::jlimit(0.12f, 0.88f, std::log2(std::max(40.0f, getParamRaw(ParamID::fltCutoff)) / 40.0f) / 9.0f);
    const float resN = juce::jlimit(0.0f, 0.88f, getParamRaw(ParamID::fltRes));
    auto qp = eqBox.withTrimmedTop(12.0f).reduced(5.0f, 4.0f);
    const float cxCut = qp.getX() + qp.getWidth() * cutN;
    const float baseY = qp.getY() + qp.getHeight() * 0.48f;
    const float pkY   = std::max(qp.getY() + 1.0f, baseY - qp.getHeight() * 0.44f * resN);
    juce::Path tvfP;
    tvfP.startNewSubPath(qp.getX(), baseY);
    tvfP.lineTo(std::max(qp.getX(), cxCut - 14.0f), baseY);
    tvfP.quadraticTo(cxCut, pkY, std::min(qp.getRight(), cxCut + 12.0f), qp.getBottom());
    tvfP.lineTo(qp.getRight(), qp.getBottom());
    g.setColour(ink.withAlpha(0.90f));
    g.strokePath(tvfP, juce::PathStrokeType(1.3f));
    g.setColour(cyan);
    g.fillEllipse(cxCut - 2.5f, pkY - 2.5f, 5.0f, 5.0f);
}

// =================================================================================================
// ClassicSynthDeck::drawHelios8Lcd — Authentic Jupiter-8 Center Amber-Gold Backlit Patch Display!
// =================================================================================================
void ClassicSynthDeck::drawHelios8Lcd(juce::Graphics& g, juce::Rectangle<float> lcd)
{
    static const char* kPatchNames[4] = {
        "ST Helios Neon Strg",
        "BR Helios Poly Brass",
        "LD Cross-Mod Sync",
        "PD Helios Glide Pad"
    };
    const float cut = getParamRaw(ParamID::fltCutoff);
    const bool is12 = static_cast<int>(std::round(getParamRaw(ParamID::fltMode))) == 0;
    const bool arp  = getParamRaw(ParamID::arpOn) >= 0.5f;
    const bool chr  = getParamRaw(ParamID::fxChorusOn) >= 0.5f;
    const juce::String cutStr = (cut >= 1000.0f) ? (juce::String(cut / 1000.0f, 1) + "kHz") : (juce::String(static_cast<int>(cut)) + "Hz");

    juce::ColourGradient scrG(juce::Colour(0xFF1F1810), lcd.getTopLeft(),
                              juce::Colour(0xFF110D08), lcd.getBottomLeft(), false);
    g.setGradientFill(scrG);
    g.fillRoundedRectangle(lcd, 2.0f);

    // Subtle warm amber OLED glass glare
    g.setColour(juce::Colour(0xFFFFB240).withAlpha(0.08f));
    g.fillRect(lcd.getX() + 2.0f, lcd.getY() + 2.0f, lcd.getWidth() - 4.0f, lcd.getHeight() * 0.38f);
    g.setColour(juce::Colours::black.withAlpha(0.80f));
    g.drawRoundedRectangle(lcd, 2.0f, 1.0f);

    auto inner = lcd.reduced(7.0f, 5.0f);
    auto r1 = inner.removeFromTop(inner.getHeight() * 0.54f);
    auto r2 = inner;
    g.setFont(juce::FontOptions(juce::Font::getDefaultMonospacedFontName(), 11.2f, juce::Font::bold));
    g.setColour(juce::Colour(0xFFFFC66B));
    g.drawText(kPatchNames[juce::jlimit(0, 3, helios8PatchIdx)], r1, juce::Justification::centredLeft, false);

    g.setFont(juce::FontOptions(juce::Font::getDefaultMonospacedFontName(), 9.0f, juce::Font::bold));
    g.setColour(juce::Colour(0xFFD99A42));
    juce::String info = juce::String(is12 ? "12dB " : "24dB ") + cutStr + (arp ? " ARP" : "") + (chr ? " CHR" : "");
    g.drawText(info, r2, juce::Justification::centredLeft, false);
}

// =================================================================================================
// MeridianM1Joystick — Photorealistic 1988 Korg M1 Recessed Oval 4-Way Vector Pitch/Mod/VDF Stick!
// =================================================================================================
void MeridianM1Joystick::mouseDown(const juce::MouseEvent& e)
{
    dragging = true;
    if (auto* pCut = apvts.getParameter(ParamID::fltCutoff))
    {
        savedCutoffNorm = pCut->getValue();
        pCut->beginChangeGesture();
    }
    applyPos(e.position);
}

void MeridianM1Joystick::mouseUp(const juce::MouseEvent&)
{
    const bool wasDragging = dragging;
    dragging = false;
    joyX = 0.0f;
    joyY = 0.0f;
    engine.setUiPitchBend(0.0f); // Authentic spring-loaded Korg M1 X-axis pitch return!
    engine.setUiModWheel(0.0f);
    if (wasDragging)
    {
        if (auto* pCut = apvts.getParameter(ParamID::fltCutoff))
        {
            pCut->setValueNotifyingHost(savedCutoffNorm);
            pCut->endChangeGesture();
        }
    }
    repaint();
}

void MeridianM1Joystick::mouseDoubleClick(const juce::MouseEvent&)
{
    joyX = joyY = 0.0f;
    engine.setUiPitchBend(0.0f);
    engine.setUiModWheel(0.0f);
    repaint();
}

void MeridianM1Joystick::applyPos(juce::Point<float> pt)
{
    auto b = getLocalBounds().toFloat().reduced(3.0f);
    const float cx = b.getCentreX();
    const float cy = b.getCentreY() - 5.0f;
    const float rx = std::max(14.0f, b.getWidth() * 0.34f);
    const float ry = std::max(14.0f, (b.getHeight() - 18.0f) * 0.34f);
    joyX = juce::jlimit(-1.0f, 1.0f, (pt.x - cx) / rx);
    joyY = juce::jlimit(-1.0f, 1.0f, (cy - pt.y) / ry);

    // X-Axis: Real Pitch Bend (-1..+1)!
    engine.setUiPitchBend(joyX);
    // +Y-Axis: Pitch MG Vibrato / Mod Wheel!
    engine.setUiModWheel(joyY > 0.0f ? joyY : 0.0f);
    // -Y-Axis: Expressive VDF Filter Sweep down!
    if (auto* pCut = apvts.getParameter(ParamID::fltCutoff))
    {
        float target = (joyY < 0.0f) ? juce::jlimit(0.08f, 1.0f, savedCutoffNorm + joyY * 0.42f) : savedCutoffNorm;
        pCut->setValueNotifyingHost(target);
    }
    repaint();
}

void MeridianM1Joystick::paint(juce::Graphics& g)
{
    auto b = getLocalBounds().toFloat().reduced(2.0f);
    const float cx = b.getCentreX();
    const float cy = b.getCentreY() - 5.0f;
    const float ow = std::max(38.0f, b.getWidth() - 10.0f);
    const float oh = std::max(38.0f, b.getHeight() - 24.0f);

    // Iconic Korg M1 sculpted recessed matte-black oval joystick basin (just like bottom-left of photo!)
    auto oval = juce::Rectangle<float>(cx - ow * 0.5f, cy - oh * 0.5f, ow, oh);
    juce::ColourGradient outerG(juce::Colour(0xFF0A0C0F), oval.getTopLeft(),
                                juce::Colour(0xFF2B2F37), oval.getBottomRight(), false);
    g.setGradientFill(outerG);
    g.fillRoundedRectangle(oval, std::min(ow, oh) * 0.45f);
    g.setColour(juce::Colours::black.withAlpha(0.85f));
    g.drawRoundedRectangle(oval, std::min(ow, oh) * 0.45f, 1.4f);

    // Deep recessed square gimbal boot inside the oval well
    const float bootW = std::min(ow, oh) * 0.58f;
    auto boot = juce::Rectangle<float>(cx - bootW * 0.5f, cy - bootW * 0.5f, bootW, bootW);
    g.setColour(juce::Colour(0xFF050608));
    g.fillRoundedRectangle(boot, 4.0f);
    g.setColour(juce::Colours::white.withAlpha(0.10f));
    g.drawRoundedRectangle(boot, 4.0f, 0.9f);

    // Subtle sky-blue axis indicators inside gimbal
    g.setColour(juce::Colour(0xFF6BA8E5).withAlpha(dragging ? 0.55f : 0.22f));
    g.drawLine(boot.getX() + 4.0f, cy, boot.getRight() - 4.0f, cy, 0.9f);
    g.drawLine(cx, boot.getY() + 4.0f, cx, boot.getBottom() - 4.0f, 0.9f);

    // Sculpted 3D Black Korg Joystick Lever + Shaft + Specular Catchlight
    const float liveX = dragging ? joyX : engine.getUiPitchBend();
    const float liveY = dragging ? joyY : engine.getUiModWheel();
    const float travelX = bootW * 0.34f;
    const float travelY = bootW * 0.34f;
    const float jx = cx + liveX * travelX;
    const float jy = cy - liveY * travelY;
    const float rCap = std::max(7.5f, bootW * 0.24f);

    g.setColour(juce::Colour(0xFF0F1116));
    g.drawLine(cx, cy, jx, jy, rCap * 0.65f);
    g.setColour(juce::Colours::black.withAlpha(0.70f));
    g.fillEllipse(jx - rCap + 2.0f, jy - rCap + 3.0f, rCap * 2.0f, rCap * 2.0f);

    juce::ColourGradient capG(juce::Colour(0xFF4A505C), jx - rCap * 0.35f, jy - rCap * 0.40f,
                              juce::Colour(0xFF0C0E12), jx + rCap * 0.7f,  jy + rCap * 0.7f, true);
    g.setGradientFill(capG);
    g.fillEllipse(jx - rCap, jy - rCap, rCap * 2.0f, rCap * 2.0f);
    g.setColour(juce::Colour(0xFF6BA8E5).withAlpha(dragging ? 0.90f : 0.35f));
    g.drawEllipse(jx - rCap * 0.55f, jy - rCap * 0.55f, rCap * 1.10f, rCap * 1.10f, 1.1f);
    g.setColour(juce::Colours::white.withAlpha(0.45f));
    g.fillEllipse(jx - rCap * 0.38f, jy - rCap * 0.42f, rCap * 0.38f, rCap * 0.24f);

    g.setColour(juce::Colour(0xFF9EA8B6));
    g.setFont(juce::FontOptions(7.0f, juce::Font::bold));
    g.drawText("PITCH / MOD STICK", b.withTop(b.getBottom() - 13.0f), juce::Justification::centred);
}

// =================================================================================================
// ClassicSynthDeck::drawMeridianM1Lcd — Iconic 1988 Korg M1 Backlit Olive-Chartreuse 40x2 LCD!
// =================================================================================================
void ClassicSynthDeck::drawMeridianM1Lcd(juce::Graphics& g, juce::Rectangle<float> lcd)
{
    static const char* kMsNames[8] = {
        "PIANO16'", "ORGAN 2", "UNIVERSE", "LORE",
        "SLAPBS", "PANFLUT", "STRINGS", "M1BRASS"
    };
    static const char* kProgIds[8] = { "I00", "I01", "I17", "I08", "I31", "I44", "I04", "I22" };
    static const char* kProgTit[8] = { "Universe", "Piano 16'", "Organ 2", "Lore", "Slap Bass", "Pan Flute", "Strings", "M1 Brass" };

    static constexpr int kMsToProg[8] = { 1, 2, 0, 3, 4, 5, 6, 7 };
    const int ms1 = juce::jlimit(0, 7, static_cast<int>(std::round(getParamRaw(ParamID::oscAWt))));
    const int ms2 = juce::jlimit(0, 7, static_cast<int>(std::round(getParamRaw(ParamID::oscBWt))));
    const float mix = juce::jlimit(0.0f, 1.0f, getParamRaw(ParamID::oscABlend));
    const bool isDbl = (getParamRaw(ParamID::oscBOn) >= 0.5f && mix > 0.02f);
    const float cut = getParamRaw(ParamID::fltCutoff);
    const int pIdx = kMsToProg[ms1];

    // Authentic 1988 Korg M1 backlit yellow-green / olive-chartreuse LCD glass (exact photo color!)
    juce::ColourGradient lcdG(juce::Colour(0xFF4F5E24), lcd.getCentreX(), lcd.getY(),
                              juce::Colour(0xFF333F16), lcd.getCentreX(), lcd.getBottom(), false);
    g.setGradientFill(lcdG);
    g.fillRoundedRectangle(lcd, 2.5f);

    // Subtle LCD character row divider & recessed glass shadow
    g.setColour(juce::Colours::black.withAlpha(0.18f));
    g.drawHorizontalLine(static_cast<int>(lcd.getCentreY()), lcd.getX() + 4.0f, lcd.getRight() - 4.0f);
    g.setColour(juce::Colour(0xFFD8F568).withAlpha(0.07f));
    g.fillRect(lcd.getX() + 2.0f, lcd.getY() + 2.0f, lcd.getWidth() - 4.0f, lcd.getHeight() * 0.36f);
    g.setColour(juce::Colours::black.withAlpha(0.82f));
    g.drawRoundedRectangle(lcd, 2.5f, 1.4f);

    const juce::String cutStr = (cut >= 1000.0f) ? (juce::String(cut / 1000.0f, 1) + "k") : (juce::String(static_cast<int>(cut)) + "Hz");
    const juce::String line1 = "PROG " + juce::String(kProgIds[pIdx]) + " " + juce::String(kProgTit[pIdx]).paddedRight(' ', 10)
                             + (isDbl ? " [DBL]" : " [SGL]");
    const juce::String line2 = "O1:" + juce::String(kMsNames[ms1]).paddedRight(' ', 8)
                             + (isDbl ? (" O2:" + juce::String(kMsNames[ms2]).substring(0, 6)) : " O2:OFF   ")
                             + " F:" + cutStr;

    auto inner = lcd.reduced(7.0f, 6.0f);
    auto r1 = inner.removeFromTop(inner.getHeight() * 0.50f);
    auto r2 = inner;
    const auto monoFont = juce::FontOptions(juce::Font::getDefaultMonospacedFontName(), std::min(10.6f, r1.getHeight() * 0.52f), juce::Font::bold);
    g.setFont(monoFont);
    g.setColour(juce::Colour(0xFF141C08).withAlpha(0.55f));
    g.drawText(line1, r1.translated(1.0f, 1.0f), juce::Justification::centredLeft, false);
    g.drawText(line2, r2.translated(1.0f, 1.0f), juce::Justification::centredLeft, false);

    g.setColour(juce::Colour(0xFFDDF76A));
    g.drawText(line1, r1, juce::Justification::centredLeft, false);
    g.setColour(juce::Colour(0xFFC5E654));
    g.drawText(line2, r2, juce::Justification::centredLeft, false);
}

// =================================================================================================
// VirtuosoVL1Wheels — Photorealistic 1994 Yamaha VL1 Recessed Oval Triple-Wheel Bay (PITCH / MOD1 / MOD2)!
// =================================================================================================
void VirtuosoVL1Wheels::mouseDown(const juce::MouseEvent& e)
{
    const float w = static_cast<float>(std::max(1, getWidth()));
    const float nx = e.position.x / w;
    activeWheel = (nx < 0.34f) ? 0 : (nx < 0.67f ? 1 : 2);
    dragStartY = e.position.y;
    if (activeWheel == 0)      dragStartVal = engine.getUiPitchBend();
    else if (activeWheel == 1) dragStartVal = engine.getUiModWheel();
    else
    {
        if (auto* p = apvts.getParameter(ParamID::oscAWtPos))
        {
            dragStartVal = p->getValue();
            p->beginChangeGesture();
        }
    }
    applyWheelDrag(e.position.y);
}

void VirtuosoVL1Wheels::mouseDrag(const juce::MouseEvent& e)
{
    if (activeWheel >= 0) applyWheelDrag(e.position.y);
}

void VirtuosoVL1Wheels::mouseUp(const juce::MouseEvent&)
{
    if (activeWheel == 0)
    {
        engine.setUiPitchBend(0.0f); // Spring-loaded Yamaha VL1 Pitch Wheel!
        repaint();
    }
    else if (activeWheel == 2)
    {
        if (auto* p = apvts.getParameter(ParamID::oscAWtPos))
            p->endChangeGesture();
    }
    activeWheel = -1;
}

void VirtuosoVL1Wheels::mouseDoubleClick(const juce::MouseEvent& e)
{
    const float nx = e.position.x / static_cast<float>(std::max(1, getWidth()));
    if (nx >= 0.34f && nx < 0.67f) engine.setUiModWheel(0.0f);
    else if (nx >= 0.67f)
        if (auto* p = apvts.getParameter(ParamID::oscAWtPos)) p->setValueNotifyingHost(0.68f);
    repaint();
}

void VirtuosoVL1Wheels::applyWheelDrag(float curY)
{
    const float dy = (dragStartY - curY) / 56.0f;
    if (activeWheel == 0)
        engine.setUiPitchBend(juce::jlimit(-1.0f, 1.0f, dragStartVal + dy * 2.0f));
    else if (activeWheel == 1)
        engine.setUiModWheel(juce::jlimit(0.0f, 1.0f, dragStartVal + dy));
    else if (activeWheel == 2)
    {
        if (auto* p = apvts.getParameter(ParamID::oscAWtPos))
            p->setValueNotifyingHost(juce::jlimit(0.08f, 1.0f, dragStartVal + dy));
    }
    repaint();
}

void VirtuosoVL1Wheels::paint(juce::Graphics& g)
{
    auto b = getLocalBounds().toFloat().reduced(2.0f);
    // Iconic Yamaha VL1 sculpted recessed oval champagne-titanium triple-wheel basin!
    juce::ColourGradient wellG(juce::Colour(0xFF7D7468), b.getTopLeft(),
                               juce::Colour(0xFFBCB2A4), b.getBottomRight(), false);
    g.setGradientFill(wellG);
    g.fillRoundedRectangle(b, std::min(b.getWidth(), b.getHeight()) * 0.32f);
    g.setColour(juce::Colours::black.withAlpha(0.45f));
    g.drawRoundedRectangle(b, std::min(b.getWidth(), b.getHeight()) * 0.32f, 1.2f);

    auto inner = b.reduced(10.0f, 14.0f);
    const float colW = (inner.getWidth() - 10.0f) / 3.0f;
    const float pb01 = (engine.getUiPitchBend() + 1.0f) * 0.5f;
    const float m101 = engine.getUiModWheel();
    const float m201 = apvts.getRawParameterValue(ParamID::oscAWtPos)
        ? juce::jlimit(0.0f, 1.0f, apvts.getRawParameterValue(ParamID::oscAWtPos)->load(std::memory_order_relaxed)) : 0.68f;

    const float vals[3] = { pb01, m101, m201 };
    const char* lbls[3] = { "PITCH", "MOD 1", "MOD 2" };
    const juce::Colour leds[3] = { juce::Colour(0xFFF4B844), juce::Colour(0xFFB57CF0), juce::Colour(0xFF68D6A2) };

    for (int i = 0; i < 3; ++i)
    {
        auto slot = juce::Rectangle<float>(inner.getX() + static_cast<float>(i) * (colW + 5.0f), inner.getY(), colW, inner.getHeight());
        auto lblR = slot.removeFromBottom(12.0f);
        g.setColour(juce::Colour(0xFF28231E));
        g.setFont(juce::FontOptions(6.5f, juce::Font::bold));
        g.drawText(lbls[i], lblR, juce::Justification::centred);

        slot.removeFromBottom(2.0f);
        // Deep dark recessed wheel slot
        g.setColour(juce::Colour(0xFF0A0908));
        g.fillRoundedRectangle(slot, 4.0f);

        // Sculpted curved 3D matte-black rubberized Yamaha wheel drum
        auto drum = slot.reduced(2.2f, 3.0f);
        juce::ColourGradient drumG(juce::Colour(0xFF0A0A0B), drum.getTopLeft(),
                                   juce::Colour(0xFF0A0A0B), drum.getBottomLeft(), false);
        drumG.addColour(0.35, juce::Colour(0xFF3E3D3B));
        drumG.addColour(0.55, juce::Colour(0xFF252423));
        g.setGradientFill(drumG);
        g.fillRoundedRectangle(drum, 2.5f);

        for (int r = 1; r < 9; ++r)
        {
            float frac = static_cast<float>(r) / 9.0f;
            float ry = drum.getY() + frac * drum.getHeight();
            g.setColour(juce::Colours::white.withAlpha(0.11f * (1.0f - std::abs(frac - 0.5f) * 1.4f)));
            g.drawHorizontalLine(static_cast<int>(ry), drum.getX() + 1.5f, drum.getRight() - 1.5f);
        }

        // Crisp indented position notch + warm LED highlight
        const float indY = drum.getBottom() - 4.0f - juce::jlimit(0.0f, 1.0f, vals[i]) * (drum.getHeight() - 8.0f);
        g.setColour(leds[i].withAlpha(0.85f));
        g.fillRoundedRectangle(drum.getX() + 1.5f, indY - 1.5f, drum.getWidth() - 3.0f, 3.0f, 1.0f);
    }
}

// =================================================================================================
// ClassicSynthDeck::drawVirtuosoVL1Lcd — Authentic 1994 Yamaha VL1 Graphic Virtual Acoustic LCD!
// =================================================================================================
void ClassicSynthDeck::drawVirtuosoVL1Lcd(juce::Graphics& g, juce::Rectangle<float> lcd)
{
    static const char* kInstNames[8] = {
        "BREATHY TENOR SAX", "CONCERT CLARINET", "SOLO JAZZ TRUMPET", "CONCERT FLUTE",
        "SHAKUHACHI BAMBOO", "SOLO VIOLIN BOW",  "FRENCH HORN",       "NYLON ACOUSTIC"
    };
    static const char* kDriverTags[8] = {
        "CONICAL REED", "CYLIND REED", "BRASS LIP", "AIR JET",
        "BAMBOO JET",   "STICK-SLIP",  "HORN LIP",  "PLUCK WG"
    };

    const int inst = juce::jlimit(0, 7, static_cast<int>(std::round(getParamRaw(ParamID::oscAWt))));
    const float br = juce::jlimit(0.0f, 1.0f, getParamRaw(ParamID::oscAWtPos));
    const float em = juce::jlimit(0.0f, 1.0f, getParamRaw(ParamID::oscAWarpAmt));
    const float gr = juce::jlimit(0.0f, 1.0f, getParamRaw(ParamID::oscBWtPos));
    const float sc = juce::jlimit(0.0f, 1.0f, getParamRaw(ParamID::fltDrive));

    // Authentic 1994 Yamaha VL1 dark slate-green / warm amber-backlit graphic LCD glass!
    juce::ColourGradient lcdG(juce::Colour(0xFF2B352D), lcd.getCentreX(), lcd.getY(),
                              juce::Colour(0xFF18201A), lcd.getCentreX(), lcd.getBottom(), false);
    g.setGradientFill(lcdG);
    g.fillRoundedRectangle(lcd, 2.5f);
    g.setColour(juce::Colours::white.withAlpha(0.05f));
    g.fillRect(lcd.getX() + 2.0f, lcd.getY() + 2.0f, lcd.getWidth() - 4.0f, lcd.getHeight() * 0.32f);
    g.setColour(juce::Colours::black.withAlpha(0.85f));
    g.drawRoundedRectangle(lcd, 2.5f, 1.3f);

    auto inner = lcd.reduced(7.0f, 5.0f);
    auto topBar = inner.removeFromTop(16.0f);
    // Inverted VL1 graphic header bar!
    g.setColour(juce::Colour(0xFFB8E69A).withAlpha(0.90f));
    g.fillRoundedRectangle(topBar, 1.5f);
    g.setColour(juce::Colour(0xFF141D16));
    g.setFont(juce::FontOptions(juce::Font::getDefaultMonospacedFontName(), 9.2f, juce::Font::bold));
    g.drawText("INT-0" + juce::String(inst + 1) + " " + juce::String(kInstNames[inst]),
               topBar.reduced(4.0f, 0.0f), juce::Justification::centredLeft, false);

    inner.removeFromTop(4.0f);
    // Middle: Live Physical Waveguide Bore & Exciter Schematic Graphic + 4 Vertical Meter Bars!
    auto barsArea = inner.removeFromRight(inner.getWidth() * 0.44f);
    auto waveBox  = inner.reduced(2.0f, 1.0f);

    // Driver icon -> Acoustic Bore Tube -> Bell Flare graphic!
    g.setColour(juce::Colour(0xFF9AD986).withAlpha(0.75f));
    g.setFont(juce::FontOptions(juce::Font::getDefaultMonospacedFontName(), 7.4f, juce::Font::bold));
    g.drawText(kDriverTags[inst], waveBox.removeFromTop(10.0f), juce::Justification::centredLeft);

    const float cy = waveBox.getCentreY();
    const float x0 = waveBox.getX() + 2.0f;
    const float x1 = waveBox.getRight() - 4.0f;
    // Standing acoustic waveguide oscillation curve inside the bore!
    juce::Path wgPath;
    const int pts = 28;
    const float amp = (waveBox.getHeight() * 0.34f) * (0.35f + 0.65f * br);
    for (int k = 0; k <= pts; ++k)
    {
        float t = static_cast<float>(k) / static_cast<float>(pts);
        float px = x0 + t * (x1 - x0);
        float harm = std::sin(6.2831853f * (2.0f + em * 2.0f) * t)
                   + sc * 0.45f * std::sin(6.2831853f * 5.0f * t);
        float envW = std::sin(3.14159265f * t);
        float py = cy + harm * amp * envW * 0.72f;
        if (k == 0) wgPath.startNewSubPath(px, py);
        else        wgPath.lineTo(px, py);
    }
    g.setColour(juce::Colour(0xFFD6FF9E));
    g.strokePath(wgPath, juce::PathStrokeType(1.4f));
    g.setColour(juce::Colour(0xFF9AD986).withAlpha(0.35f));
    g.drawLine(x0, cy - amp * 0.85f, x1, cy - amp * (inst == 1 ? 0.85f : 1.15f), 0.9f);
    g.drawLine(x0, cy + amp * 0.85f, x1, cy + amp * (inst == 1 ? 0.85f : 1.15f), 0.9f);

    // 4 Crisp VL1 Graphic Modifier Bar-Graphs (BR / EM / GR / SC)
    const char* bLbls[4] = { "BR", "EM", "GR", "SC" };
    const float bVals[4] = { br, em, gr, sc };
    const float bw = barsArea.getWidth() / 4.0f;
    for (int i = 0; i < 4; ++i)
    {
        auto col = juce::Rectangle<float>(barsArea.getX() + static_cast<float>(i) * bw, barsArea.getY(), bw, barsArea.getHeight()).reduced(2.0f, 0.0f);
        auto lR = col.removeFromBottom(10.0f);
        g.setColour(juce::Colour(0xFF9AD986));
        g.setFont(juce::FontOptions(juce::Font::getDefaultMonospacedFontName(), 7.2f, juce::Font::bold));
        g.drawText(bLbls[i], lR, juce::Justification::centred);
        g.setColour(juce::Colour(0xFF9AD986).withAlpha(0.22f));
        g.drawRect(col, 0.8f);
        float fhB = col.getHeight() * juce::jlimit(0.05f, 1.0f, bVals[i]);
        g.setColour(i == 3 ? juce::Colour(0xFFFFB25E) : juce::Colour(0xFFC5F596));
        g.fillRect(col.getX() + 1.5f, col.getBottom() - fhB, col.getWidth() - 3.0f, fhB);
    }
}

// =================================================================================================
// ClassicSynthDeck::drawColossus914Bank — Live 1973 Moog 914 12-Band Fixed Filter Bank Mini-Dial Matrix!
// =================================================================================================
void ClassicSynthDeck::drawColossus914Bank(juce::Graphics& g, juce::Rectangle<float> bank)
{
    static const char* kFreqLbls[12] = {
        "125", "175", "250", "350", "500", "700",
        "1.0K", "1.4K", "2.0K", "2.8K", "4.0K", "5.6K"
    };
    const int prof = juce::jlimit(0, 7, static_cast<int>(std::round(getParamRaw(ParamID::oscBWt))));
    const float mix = juce::jlimit(0.0f, 1.0f, getParamRaw(ParamID::oscABlend));
    const float tlt = juce::jlimit(0.0f, 1.0f, getParamRaw(ParamID::oscBWtPos));
    std::array<float, 12> gains {};
    getMoog914BandGains(prof, tlt, gains);
    const bool active = (prof > 0 && mix > 0.01f);

    g.setColour(juce::Colour(0xFF0C0D10).withAlpha(0.72f));
    g.fillRoundedRectangle(bank, 3.0f);
    g.setColour(juce::Colour(0xFFE8E4DC).withAlpha(0.24f));
    g.drawRoundedRectangle(bank, 3.0f, 0.9f);

    const float cw = bank.getWidth() / 6.0f;
    const float ch = bank.getHeight() / 2.0f;
    const float startAng = juce::MathConstants<float>::pi * 1.25f;
    const float endAng   = juce::MathConstants<float>::pi * 2.75f;

    for (int i = 0; i < 12; ++i)
    {
        const int row = i / 6;
        const int col = i % 6;
        auto cell = juce::Rectangle<float>(bank.getX() + static_cast<float>(col) * cw,
                                           bank.getY() + static_cast<float>(row) * ch, cw, ch);
        const float norm = active ? juce::jlimit(0.0f, 1.0f, (gains[static_cast<size_t>(i)] - 0.15f) / 1.35f) : 0.5f;
        const float cx = cell.getCentreX();
        const float cy = cell.getY() + cell.getHeight() * 0.44f;
        const float rad = std::min(cw, ch) * 0.28f;

        // Authentic miniature Moog fluted silver-cap 914 dial!
        g.setColour(juce::Colours::black.withAlpha(0.75f));
        g.fillEllipse(cx - rad - 1.2f, cy - rad - 0.5f, (rad + 1.2f) * 2.0f, (rad + 1.2f) * 2.0f);
        juce::ColourGradient capG(juce::Colour(0xFFE6EAF0), cx - rad * 0.4f, cy - rad * 0.6f,
                                  juce::Colour(0xFF7D8590), cx + rad * 0.5f, cy + rad * 0.6f, false);
        g.setGradientFill(capG);
        g.fillEllipse(cx - rad * 0.76f, cy - rad * 0.76f, rad * 1.52f, rad * 1.52f);

        const float ang = startAng + norm * (endAng - startAng);
        const float s = std::sin(ang), c = -std::cos(ang);
        g.setColour(active && norm > 0.65f ? juce::Colour(0xFFE83A2E) : juce::Colour(0xFF14161A));
        g.drawLine(cx + s * (rad * 0.15f), cy + c * (rad * 0.15f), cx + s * (rad * 0.96f), cy + c * (rad * 0.96f), 1.6f);

        g.setColour(active && norm > 0.65f ? juce::Colour(0xFFF6D690) : juce::Colour(0xFFC8C4BC));
        g.setFont(juce::FontOptions(6.2f, juce::Font::bold));
        g.drawText(kFreqLbls[i], cell.withTop(cell.getBottom() - 10.5f), juce::Justification::centred);
    }
}

// =================================================================================================
// ClassicSynthDeck::drawColossus960Sequencer — Live 1973 Moog 960 3x8 Analog CV Matrix + Glowing Red Lamps!
// =================================================================================================
void ClassicSynthDeck::drawColossus960Sequencer(juce::Graphics& g, juce::Rectangle<float> seq)
{
    g.setColour(juce::Colour(0xFF0B0C0F).withAlpha(0.76f));
    g.fillRoundedRectangle(seq, 3.0f);
    g.setColour(juce::Colour(0xFFE8E4DC).withAlpha(0.24f));
    g.drawRoundedRectangle(seq, 3.0f, 0.9f);

    const bool running = (getParamRaw(ParamID::arpOn) >= 0.5f);
    const int playStep = engine.getArpEngine().getCurrentPlayStep();
    const int activeStage = (running && playStep >= 0) ? (playStep & 7) : -1;
    const auto steps = engine.getArpEngine().getSteps();

    static constexpr float kRowBCv[8] = { 0.85f, 0.35f, 0.66f, 0.25f, 0.92f, 0.30f, 0.74f, 0.48f };
    const float rowLblW = 24.0f;
    const float colW = (seq.getWidth() - rowLblW - 8.0f) / 8.0f;
    const float knobRowH = seq.getHeight() * 0.245f;
    const float startAng = juce::MathConstants<float>::pi * 1.25f;
    const float endAng   = juce::MathConstants<float>::pi * 2.75f;

    const char* rowLbls[3] = { "A", "B", "C" };
    for (int r = 0; r < 3; ++r)
    {
        const float ry = seq.getY() + 4.0f + static_cast<float>(r) * knobRowH;
        g.setColour(juce::Colour(0xFFD6D0C4).withAlpha(0.80f));
        g.setFont(juce::FontOptions(7.0f, juce::Font::bold));
        g.drawText(rowLbls[r], juce::Rectangle<float>(seq.getX() + 3.0f, ry, rowLblW - 4.0f, knobRowH), juce::Justification::centred);

        for (int c = 0; c < 8; ++c)
        {
            const float cx = seq.getX() + rowLblW + (static_cast<float>(c) + 0.5f) * colW;
            const float cy = ry + knobRowH * 0.50f;
            const float rad = std::min(colW, knobRowH) * 0.34f;

            float norm = 0.5f;
            if (r == 0)      norm = juce::jlimit(0.0f, 1.0f, static_cast<float>(steps[static_cast<size_t>(c)].semitoneOffset + 12) / 24.0f);
            else if (r == 1) norm = kRowBCv[c];
            else             norm = juce::jlimit(0.0f, 1.0f, steps[static_cast<size_t>(c)].velocity);

            g.setColour(juce::Colours::black.withAlpha(0.80f));
            g.fillEllipse(cx - rad - 1.0f, cy - rad - 0.5f, (rad + 1.0f) * 2.0f, (rad + 1.0f) * 2.0f);
            juce::ColourGradient capG(juce::Colour(0xFFEAEFF5), cx - rad * 0.4f, cy - rad * 0.5f,
                                      juce::Colour(0xFF7B838E), cx + rad * 0.5f, cy + rad * 0.6f, false);
            g.setGradientFill(capG);
            g.fillEllipse(cx - rad * 0.74f, cy - rad * 0.74f, rad * 1.48f, rad * 1.48f);

            const float ang = startAng + norm * (endAng - startAng);
            g.setColour(c == activeStage ? juce::Colour(0xFFFF3A2E) : juce::Colour(0xFF14161A));
            g.drawLine(cx, cy, cx + std::sin(ang) * rad * 0.94f, cy - std::cos(ang) * rad * 0.94f, 1.5f);
        }
    }

    // Bottom Strip of 960 Panel: 8 Glowing Red Incandescent Stage Lamps + 8 Nickel 1/4" Stage Trigger Jacks!
    const float lampY = seq.getY() + 4.0f + 3.0f * knobRowH + 7.0f;
    const float jackY = seq.getBottom() - 9.0f;
    for (int c = 0; c < 8; ++c)
    {
        const float cx = seq.getX() + rowLblW + (static_cast<float>(c) + 0.5f) * colW;
        const bool lit = (c == activeStage) || (!running && c == 0);
        drawDomeLed(g, cx, lampY, 4.2f, juce::Colour(0xFFFF3026), lit);

        // Chrome 1/4" stage trigger jack socket
        g.setColour(juce::Colour(0xFFC8CED6));
        g.fillEllipse(cx - 4.0f, jackY - 4.0f, 8.0f, 8.0f);
        g.setColour(juce::Colour(0xFF0A0B0D));
        g.fillEllipse(cx - 2.1f, jackY - 2.1f, 4.2f, 4.2f);
    }
}

// =================================================================================================
// ClassicSynthDeck::drawCobalt22Lcd — Iconic 1982 PPG Wave 2.2 Backlit LCD + Live 8-Bit Wavetable Scope!
// =================================================================================================
void ClassicSynthDeck::drawCobalt22Lcd(juce::Graphics& g, juce::Rectangle<float> lcd)
{
    static const char* kWtNames[8] = {
        "RES SWEEP", "GLASS CHR", "METAL BEL", "ANLG BRS",
        "PPG STRNG", "DIG ORGAN", "SLAP CLAV", "FORM VOX"
    };
    const int wt = juce::jlimit(0, 7, static_cast<int>(std::round(getParamRaw(ParamID::oscAWt))));
    const float pos = juce::jlimit(0.0f, 1.0f, getParamRaw(ParamID::oscAWtPos));
    const float grit = juce::jlimit(0.0f, 1.0f, getParamRaw(ParamID::oscBWarpAmt));
    const float cut = getParamRaw(ParamID::fltCutoff);
    const float res = getParamRaw(ParamID::fltRes);
    const int waveNum = static_cast<int>(std::round(pos * 63.0f));

    // Authentic 1982 PPG olive-grey / warm phosphor backlit LCD glass + subtle studio glass reflection!
    juce::ColourGradient lcdG(juce::Colour(0xFF566448), lcd.getCentreX(), lcd.getY(),
                              juce::Colour(0xFF39442E), lcd.getCentreX(), lcd.getBottom(), false);
    g.setGradientFill(lcdG);
    g.fillRoundedRectangle(lcd, 2.5f);
    g.setColour(juce::Colours::white.withAlpha(0.08f));
    g.fillRect(lcd.getX() + 2.0f, lcd.getY() + 2.0f, lcd.getWidth() - 4.0f, lcd.getHeight() * 0.28f);
    g.setColour(juce::Colours::black.withAlpha(0.80f));
    g.drawRoundedRectangle(lcd, 2.5f, 1.2f);

    auto inner = lcd.reduced(6.0f, 5.0f);
    auto r1 = inner.removeFromTop(14.0f);
    auto r2 = inner.removeFromTop(14.0f);
    auto rBot = inner.removeFromBottom(13.0f);

    const auto mono = juce::FontOptions(juce::Font::getDefaultMonospacedFontName(), 9.2f, juce::Font::bold);
    g.setFont(mono);
    const juce::String l1 = "WT:0" + juce::String(wt) + " " + juce::String(kWtNames[wt]);
    const juce::String l2 = "WV:" + juce::String(waveNum).paddedLeft('0', 2) + "/63  8B:" + juce::String(static_cast<int>(std::round(grit * 99.0f))).paddedLeft('0', 2);
    const juce::String cutStr = (cut >= 1000.0f) ? (juce::String(cut / 1000.0f, 1) + "k") : (juce::String(static_cast<int>(cut)) + "Hz");
    const juce::String l3 = "SSM:" + cutStr + " EMP:" + juce::String(static_cast<int>(std::round(res * 99.0f))).paddedLeft('0', 2);

    g.setColour(juce::Colour(0xFF141C0E));
    g.drawText(l1, r1, juce::Justification::centredLeft, false);
    g.drawText(l2, r2, juce::Justification::centredLeft, false);
    g.setFont(juce::FontOptions(juce::Font::getDefaultMonospacedFontName(), 8.4f, juce::Font::bold));
    g.drawText(l3, rBot, juce::Justification::centredLeft, false);

    // Live 8-Bit Stepped PPG Single-Cycle Wavetable Scope in middle of LCD!
    auto scopeR = inner.reduced(1.0f, 3.0f);
    g.setColour(juce::Colour(0xFF222B1A).withAlpha(0.55f));
    g.fillRoundedRectangle(scopeR, 1.5f);
    g.setColour(juce::Colour(0xFF12180D).withAlpha(0.45f));
    g.drawHorizontalLine(static_cast<int>(scopeR.getCentreY()), scopeR.getX(), scopeR.getRight());

    std::array<float, 16> h16 {};
    getCobalt22WaveHarmonics(wt, pos, h16);
    juce::Path wf;
    constexpr int kPts = 48;
    float maxV = 0.001f;
    float pts[kPts + 1];
    for (int i = 0; i <= kPts; ++i)
    {
        float ph = static_cast<float>(i) / static_cast<float>(kPts);
        float s = 0.0f;
        for (int h = 0; h < 16; ++h)
            s += h16[static_cast<size_t>(h)] * std::sin(6.2831853f * static_cast<float>(h + 1) * ph);
        if (grit > 0.25f)
            s = std::round(s * 12.0f) / 12.0f; // Authentic visual 8-bit stair-step!
        pts[i] = s;
        maxV = std::max(maxV, std::abs(s));
    }
    const float midY = scopeR.getCentreY();
    const float ampY = scopeR.getHeight() * 0.42f / maxV;
    for (int i = 0; i <= kPts; ++i)
    {
        float px = scopeR.getX() + (static_cast<float>(i) / static_cast<float>(kPts)) * scopeR.getWidth();
        float py = midY - pts[i] * ampY;
        if (i == 0) wf.startNewSubPath(px, py);
        else        wf.lineTo(px, py);
    }
    g.setColour(juce::Colour(0xFF141D0E));
    g.strokePath(wf, juce::PathStrokeType(1.65f));
}

} // namespace larus
