#include "ClassicSynthDeck.h"
#include <cmath>

namespace larus
{

// Helper: Draw a photorealistic 3D glass dome LED with recessed metal bezel, glow halo & specular dot!
static void drawHardwareDomeLed(juce::Graphics& g, float cx, float cy, float r, juce::Colour col, bool lit)
{
    // Recessed brushed chrome bezel ring
    g.setColour(juce::Colour(0xFF0A0C0F));
    g.fillEllipse(cx - r - 1.8f, cy - r - 1.8f, (r + 1.8f) * 2.0f, (r + 1.8f) * 2.0f);
    g.setColour(juce::Colour(0xFF7A828E).withAlpha(0.75f));
    g.drawEllipse(cx - r - 1.2f, cy - r - 1.2f, (r + 1.2f) * 2.0f, (r + 1.2f) * 2.0f, 1.0f);

    if (lit)
    {
        // Soft radial bloom onto faceplate around LED
        juce::ColourGradient halo(col.withAlpha(0.45f), cx, cy, col.withAlpha(0.0f), cx + r * 3.0f, cy, true);
        g.setGradientFill(halo);
        g.fillEllipse(cx - r * 3.0f, cy - r * 3.0f, r * 6.0f, r * 6.0f);

        juce::ColourGradient dome(col.brighter(0.65f), cx - r * 0.25f, cy - r * 0.30f,
                                  col.darker(0.35f),   cx + r * 0.7f,  cy + r * 0.7f, true);
        g.setGradientFill(dome);
        g.fillEllipse(cx - r, cy - r, r * 2.0f, r * 2.0f);

        // Crisp glass specular highlight dot
        g.setColour(juce::Colours::white.withAlpha(0.88f));
        g.fillEllipse(cx - r * 0.42f, cy - r * 0.48f, r * 0.50f, r * 0.38f);
    }
    else
    {
        juce::ColourGradient offDome(col.darker(0.72f), cx - r * 0.2f, cy - r * 0.25f,
                                     col.darker(0.92f), cx + r * 0.8f, cy + r * 0.8f, true);
        g.setGradientFill(offDome);
        g.fillEllipse(cx - r, cy - r, r * 2.0f, r * 2.0f);
        g.setColour(juce::Colours::white.withAlpha(0.22f));
        g.fillEllipse(cx - r * 0.35f, cy - r * 0.42f, r * 0.38f, r * 0.28f);
    }
}

// ============================================================================
// VintageHardwareControl (Photorealistic 3D Knobs & Sculpted Concave Console Faders)
// ============================================================================
void VintageHardwareControl::paint(juce::Graphics& g)
{
    auto b = getLocalBounds().toFloat();
    const float norm = static_cast<float>(slider.valueToProportionOfLength(slider.getValue()));

    auto lblRect = b.removeFromBottom(14.0f);
    g.setColour(labelCol.withAlpha(0.92f));
    g.setFont(juce::FontOptions(8.8f, juce::Font::bold));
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

        // 3D Concave Sculpted Saddle Fader Cap (classic Roland / Yamaha / ARP physical geometry!)
        const float capY = botY - norm * trackH;
        const float capW = std::min(25.0f, std::max(15.0f, trackArea.getWidth() - 4.0f));
        const float capH = 18.0f;
        auto capRect = juce::Rectangle<float>(cx - capW * 0.5f, capY - capH * 0.5f, capW, capH);

        // Multi-layer soft grounded cast shadow downward-right onto metal deck
        g.setColour(juce::Colours::black.withAlpha(0.32f));
        g.fillRoundedRectangle(capRect.translated(2.5f, 6.0f).expanded(1.5f, 1.0f), 3.0f);
        g.setColour(juce::Colours::black.withAlpha(0.62f));
        g.fillRoundedRectangle(capRect.translated(1.5f, 3.2f), 2.5f);

        // Side 3D skirt thickness of molded plastic cap
        g.setColour(capAccent.darker(0.55f));
        g.fillRoundedRectangle(capRect.translated(0.0f, 1.5f), 2.2f);

        // Concave top saddle surface (bright top ridge -> recessed shadowed middle valley -> bright lower lip!)
        juce::ColourGradient saddle(capAccent.brighter(0.30f), capRect.getTopLeft(),
                                    capAccent.darker(0.18f),   capRect.getBottomLeft(), false);
        saddle.addColour(0.22, capAccent.brighter(0.12f));
        saddle.addColour(0.50, capAccent.darker(0.36f)); // Deep concave finger groove!
        saddle.addColour(0.78, capAccent.brighter(0.08f));
        g.setGradientFill(saddle);
        g.fillRoundedRectangle(capRect, 2.2f);

        // Specular top & lower-ridge bevels + crisp dark outline for razor-sharp 3D concave fader relief!
        g.setColour(juce::Colours::white.withAlpha(0.55f));
        g.drawHorizontalLine(static_cast<int>(capRect.getY()) + 1, capRect.getX() + 1.5f, capRect.getRight() - 1.5f);
        g.setColour(juce::Colours::white.withAlpha(0.28f));
        g.drawHorizontalLine(static_cast<int>(capRect.getBottom()) - 3, capRect.getX() + 2.0f, capRect.getRight() - 2.0f);
        g.setColour(juce::Colours::black.withAlpha(0.68f));
        g.drawRoundedRectangle(capRect, 2.2f, 1.0f);

        // Crisp center index line (or glowing ARP 2600 LED tip!)
        if (ledTip)
        {
            drawHardwareDomeLed(g, cx, capY, 3.0f, capAccent, true);
        }
        else
        {
            juce::Colour stripeCol = (capAccent.getBrightness() > 0.65f) ? juce::Colour(0xFF14161A) : juce::Colours::white;
            g.setColour(stripeCol.withAlpha(0.95f));
            g.fillRect(capRect.getX() + 2.0f, capY - 1.1f, capRect.getWidth() - 4.0f, 2.2f);
        }
        return;
    }

    // Photorealistic 3D Vintage Hardware Rotary Knobs!
    // Harmonious studio proportions: cap diameter cleanly so oversized slots (like Minimoog Glide) match panel scale!
    const float diam = std::min(68.0f, std::min(b.getWidth(), b.getHeight()) - 12.0f);
    const float rad  = std::max(12.0f, diam * 0.5f);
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

    // Multi-Pass Soft Ambient Occlusion Drop Shadow + Tight Shaft Contact Ring!
    g.setColour(juce::Colours::black.withAlpha(lightFace ? 0.16f : 0.36f));
    g.fillEllipse(cx - rad + 3.5f, cy - rad + 6.5f, rad * 2.04f, rad * 2.04f);
    g.setColour(juce::Colours::black.withAlpha(lightFace ? 0.34f : 0.68f));
    g.fillEllipse(cx - rad + 1.8f, cy - rad + 3.6f, rad * 2.00f, rad * 2.00f);
    g.setColour(juce::Colours::black.withAlpha(0.82f));
    g.fillEllipse(cx - rad - 1.1f, cy - rad - 0.6f, (rad + 1.1f) * 2.0f, (rad + 1.1f) * 2.0f);

    // Outer Machined Base Ring / Bakelite Skirt
    juce::ColourGradient skirtG(juce::Colour(0xFF3A3E46), cx - rad * 0.3f, cy - rad,
                                juce::Colour(0xFF0A0B0E), cx + rad * 0.4f, cy + rad, false);
    g.setGradientFill(skirtG);
    g.fillEllipse(cx - rad, cy - rad, rad * 2.0f, rad * 2.0f);

    // Authentic Knurling / Scalloped Bakelite Flutes (rotates with knob!)
    const int numFlutes = (style == KnobOberheimFluted) ? 12 : (style == KnobKorgPointed ? 8 : 10);
    for (int f = 0; f < numFlutes; ++f)
    {
        float fa = angle + static_cast<float>(f) * (juce::MathConstants<float>::twoPi / static_cast<float>(numFlutes));
        float s = std::sin(fa), c = -std::cos(fa);
        // Alternating light-catch & dark shadow edge per flute!
        g.setColour(juce::Colours::black.withAlpha(0.55f));
        g.drawLine(cx + s * (rad * 0.68f), cy + c * (rad * 0.68f),
                   cx + s * (rad * 0.98f), cy + c * (rad * 0.98f), 2.2f);
        g.setColour(juce::Colours::white.withAlpha(0.14f));
        g.drawLine(cx + s * (rad * 0.72f) + 0.8f, cy + c * (rad * 0.72f) - 0.5f,
                   cx + s * (rad * 0.96f) + 0.8f, cy + c * (rad * 0.96f) - 0.5f, 0.9f);
    }

    // Specular rim highlight on top-left of bakelite skirt
    g.setColour(juce::Colours::white.withAlpha(0.20f));
    g.drawEllipse(cx - rad + 0.6f, cy - rad + 0.6f, rad * 2.0f - 1.2f, rad * 2.0f - 1.2f, 1.0f);

    // Machined Conical Top Insert Cap (Lathe-Turned Anisotropic Metal Sheen!)
    const float capR = rad * ((style == KnobKorgPointed) ? 0.66f : 0.72f);
    if (style == KnobAcid303)
    {
        // Authentic Roland TB-303: Brushed silver machined outer bezel + recessed satin dark-anodized cap with subtle sheen!
        juce::ColourGradient rimG(juce::Colour(0xFFF0F4F8), cx - capR, cy - capR,
                                  juce::Colour(0xFF9AA2AE), cx + capR, cy + capR, false);
        g.setGradientFill(rimG);
        g.fillEllipse(cx - capR - 2.2f, cy - capR - 2.2f, (capR + 2.2f) * 2.0f, (capR + 2.2f) * 2.0f);
        juce::ColourGradient capG(juce::Colour(0xFF525864), cx - capR * 0.5f, cy - capR * 0.8f,
                                  juce::Colour(0xFF1C2026), cx + capR * 0.5f, cy + capR * 0.8f, false);
        g.setGradientFill(capG);
        g.fillEllipse(cx - capR, cy - capR, capR * 2.0f, capR * 2.0f);
        juce::Path s303;
        s303.addPieSegment(cx - capR, cy - capR, capR * 2.0f, capR * 2.0f, -0.80f, -0.20f, 0.0f);
        g.setColour(juce::Colours::white.withAlpha(0.16f));
        g.fillPath(s303);
    }
    else if (style == KnobKorgPointed)
    {
        // Authentic Korg MS-20: Glossy sculpted conical black skirt + bright machined chrome ring + matte center dome!
        juce::ColourGradient ringG(juce::Colour(0xFFEEF2F7), cx - capR, cy - capR,
                                   juce::Colour(0xFF6B7380), cx + capR, cy + capR, false);
        g.setGradientFill(ringG);
        g.fillEllipse(cx - capR - 2.0f, cy - capR - 2.0f, (capR + 2.0f) * 2.0f, (capR + 2.0f) * 2.0f);
        juce::ColourGradient capG(juce::Colour(0xFF393D47), cx - capR * 0.4f, cy - capR * 0.8f,
                                  juce::Colour(0xFF111317), cx + capR * 0.4f, cy + capR * 0.8f, false);
        g.setGradientFill(capG);
        g.fillEllipse(cx - capR, cy - capR, capR * 2.0f, capR * 2.0f);
        g.setColour(juce::Colours::white.withAlpha(0.16f));
        g.drawEllipse(cx - capR * 0.72f, cy - capR * 0.72f, capR * 1.44f, capR * 1.44f, 0.8f);
    }
    else
    {
        // Moog / Prophet / OB-Xa: True Lathe-Turned Spun Silver Aluminum Insert with Conical Sheen!
        juce::ColourGradient baseMetal(juce::Colour(0xFFEAEFF5), cx - capR * 0.6f, cy - capR * 0.8f,
                                       juce::Colour(0xFF7D8591), cx + capR * 0.6f, cy + capR * 0.8f, false);
        baseMetal.addColour(0.45, juce::Colour(0xFFC0C7D2));
        baseMetal.addColour(0.55, juce::Colour(0xFF9EA6B2));
        g.setGradientFill(baseMetal);
        g.fillEllipse(cx - capR, cy - capR, capR * 2.0f, capR * 2.0f);

        // Anisotropic specular lathe wedge (classic real brushed-metal bowtie reflection!)
        juce::Path sheen1, sheen2;
        sheen1.addPieSegment(cx - capR, cy - capR, capR * 2.0f, capR * 2.0f, -0.85f, -0.25f, 0.0f);
        sheen2.addPieSegment(cx - capR, cy - capR, capR * 2.0f, capR * 2.0f,  2.29f,  2.89f, 0.0f);
        g.setColour(juce::Colours::white.withAlpha(0.32f));
        g.fillPath(sheen1);
        g.setColour(juce::Colours::white.withAlpha(0.18f));
        g.fillPath(sheen2);

        // Subtle concentric CNC lathe micro-grooves & beveled chamfer
        g.setColour(juce::Colours::black.withAlpha(0.38f));
        g.drawEllipse(cx - capR, cy - capR, capR * 2.0f, capR * 2.0f, 1.0f);
        g.setColour(juce::Colours::white.withAlpha(0.48f));
        g.drawEllipse(cx - capR * 0.88f, cy - capR * 0.88f, capR * 1.76f, capR * 1.76f, 0.7f);
        g.setColour(juce::Colours::black.withAlpha(0.15f));
        g.drawEllipse(cx - capR * 0.56f, cy - capR * 0.56f, capR * 1.12f, capR * 1.12f, 0.65f);
        g.setColour(juce::Colours::white.withAlpha(0.22f));
        g.drawEllipse(cx - capR * 0.52f, cy - capR * 0.52f, capR * 1.04f, capR * 1.04f, 0.55f);
    }

    // Crisp Engraved 3D Pointer Notch (with shadow groove + bright high-contrast inlay!)
    const float s = std::sin(angle), c = -std::cos(angle);
    const float p0 = (style == KnobKorgPointed || style == KnobAcid303) ? (capR * 0.12f) : (capR * 0.25f);
    const float p1 = rad * 0.95f;
    g.setColour(juce::Colours::black.withAlpha(0.55f));
    g.drawLine(cx + s * p0 + 1.0f, cy + c * p0 + 1.2f, cx + s * p1 + 1.0f, cy + c * p1 + 1.2f, 3.0f);

    juce::Colour ptrCol = (style == KnobKorgPointed) ? juce::Colours::white
                        : (style == KnobAcid303 ? capAccent : juce::Colour(0xFF15171C));
    g.setColour(ptrCol);
    g.drawLine(cx + s * p0, cy + c * p0, cx + s * p1, cy + c * p1, 2.6f);

    if (style == KnobMoogSkirt || style == KnobOberheimFluted)
    {
        // High-visibility color pointer tip dot on outer skirt!
        g.setColour(capAccent);
        g.fillEllipse(cx + s * (rad * 0.84f) - 2.3f, cy + c * (rad * 0.84f) - 2.3f, 4.6f, 4.6f);
    }
}

// ============================================================================
// VintageHardwareSwitch (3D Moog Glossy Rocker / Roland Backlit Chiclet / Chrome Toggle!)
// ============================================================================
void VintageHardwareSwitch::paint(juce::Graphics& g)
{
    auto b = getLocalBounds().toFloat().reduced(1.5f);
    const bool isOn = stateGetter ? stateGetter() : false;

    if (style == RockerMoog)
    {
        // Label crisp above or below rocker
        auto lbl = b.removeFromBottom(12.0f);
        g.setColour(textCol.withAlpha(0.90f));
        g.setFont(juce::FontOptions(8.5f, juce::Font::bold));
        g.drawText(labelText, lbl, juce::Justification::centred);

        // Recessed black switch bezel housing
        auto bezel = b.reduced(3.0f, 2.0f);
        g.setColour(juce::Colour(0xFF07080A));
        g.fillRoundedRectangle(bezel, 3.5f);
        g.setColour(juce::Colours::white.withAlpha(0.18f));
        g.drawRoundedRectangle(bezel, 3.5f, 0.9f);

        // Glossy 3D plastic rocker paddle (tilts light gradient depending on ON/OFF!)
        auto paddle = bezel.reduced(2.5f, 2.5f);
        juce::Colour base = isOn ? bodyCol.brighter(0.18f) : bodyCol.darker(0.32f);
        juce::ColourGradient pg(isOn ? base.brighter(0.45f) : base.darker(0.35f), paddle.getTopLeft(),
                                isOn ? base.darker(0.28f)   : base.brighter(0.25f), paddle.getBottomLeft(), false);
        pg.addColour(0.48, base);
        g.setGradientFill(pg);
        g.fillRoundedRectangle(paddle, 2.5f);

        // Specular plastic gloss edge
        g.setColour(juce::Colours::white.withAlpha(isOn ? 0.55f : 0.22f));
        g.drawHorizontalLine(static_cast<int>(isOn ? paddle.getY() + 2.0f : paddle.getBottom() - 2.0f),
                             paddle.getX() + 3.0f, paddle.getRight() - 3.0f);
        g.setColour(juce::Colours::black.withAlpha(0.55f));
        g.drawRoundedRectangle(paddle, 2.5f, 1.0f);

        // Tiny glowing indicator dot on active side
        if (isOn)
            drawHardwareDomeLed(g, paddle.getRight() - 7.0f, paddle.getCentreY(), 2.6f, ledCol, true);
        return;
    }

    if (style == ToggleMetal)
    {
        auto lbl = b.removeFromBottom(12.0f);
        g.setColour(textCol.withAlpha(0.92f));
        g.setFont(juce::FontOptions(8.5f, juce::Font::bold));
        g.drawText(labelText, lbl, juce::Justification::centred);

        float cx = b.getCentreX(), cy = b.getCentreY();
        // Hex nut base collar
        g.setColour(juce::Colour(0xFF101216));
        g.fillEllipse(cx - 9.0f, cy - 9.0f, 18.0f, 18.0f);
        juce::ColourGradient nutG(juce::Colour(0xFFE0E5EC), cx - 7.0f, cy - 7.0f,
                                  juce::Colour(0xFF636B78), cx + 7.0f, cy + 7.0f, false);
        g.setGradientFill(nutG);
        g.fillEllipse(cx - 7.2f, cy - 7.2f, 14.4f, 14.4f);
        g.setColour(juce::Colour(0xFF0A0C0F));
        g.fillEllipse(cx - 3.8f, cy - 3.8f, 7.6f, 7.6f);

        // Chrome bat handle angled up (ON) or down (OFF)
        float tipY = isOn ? (cy - 10.5f) : (cy + 10.5f);
        g.setColour(juce::Colours::black.withAlpha(0.55f));
        g.drawLine(cx + 1.5f, cy + 1.5f, cx + 1.5f, tipY + 1.5f, 4.8f);
        g.setColour(juce::Colour(0xFFCFD6E0));
        g.drawLine(cx, cy, cx, tipY, 4.4f);
        g.setColour(juce::Colours::white.withAlpha(0.85f));
        g.drawLine(cx - 0.8f, cy, cx - 0.8f, tipY, 1.5f);
        g.fillEllipse(cx - 3.0f, tipY - 3.0f, 6.0f, 6.0f);

        drawHardwareDomeLed(g, cx + 14.0f, cy, 2.8f, ledCol, isOn);
        return;
    }

    // ChicletRoland: Iconic chunky glossy square Roland / Yamaha pushbutton with glowing 3D dome LED!
    g.setColour(juce::Colours::black.withAlpha(0.55f));
    g.fillRoundedRectangle(b.translated(1.5f, 2.8f), 4.0f);

    // Molded dark plastic well
    g.setColour(juce::Colour(0xFF0D0F13));
    g.fillRoundedRectangle(b, 4.0f);

    auto cap = b.reduced(2.0f, 2.0f);
    juce::Colour capBase = isOn ? bodyCol.brighter(0.18f) : bodyCol.darker(0.18f);
    juce::ColourGradient capG(capBase.brighter(0.28f), cap.getTopLeft(),
                              capBase.darker(0.32f),   cap.getBottomLeft(), false);
    g.setGradientFill(capG);
    g.fillRoundedRectangle(cap, 3.0f);

    // Top specular plastic edge bevel
    g.setColour(juce::Colours::white.withAlpha(isOn ? 0.55f : 0.28f));
    g.drawHorizontalLine(static_cast<int>(cap.getY()) + 1, cap.getX() + 2.5f, cap.getRight() - 2.5f);
    g.setColour(juce::Colours::black.withAlpha(0.55f));
    g.drawRoundedRectangle(cap, 3.0f, 1.0f);

    // Embedded 3D glowing glass dome LED on left side of chiclet
    drawHardwareDomeLed(g, cap.getX() + 10.5f, cap.getCentreY(), 3.2f, ledCol, isOn);

    // Crisp silkscreen legend
    juce::Colour ink = (capBase.getBrightness() > 0.62f) ? juce::Colour(0xFF14161A) : juce::Colours::white;
    g.setColour(ink);
    g.setFont(juce::FontOptions(9.0f, juce::Font::bold));
    g.drawText(labelText, cap.withTrimmedLeft(18.0f), juce::Justification::centred);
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
    juce::Colour lblCol = (currentModel == Model_Acidline303) ? juce::Colour(0xFFF2F5FA) : juce::Colour(prof.silkscreenText);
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
        case Model_OracleV: // Sequential Prophet-5
        {
            addCtrl(ParamID::oscAOct,      "FREQ OCT", St::KnobMoogSkirt, pri, 0.025f, 0.21f, 0.085f, 0.30f);
            addCtrl(ParamID::oscAWtPos,    "SHAPE A",  St::KnobMoogSkirt, pri, 0.115f, 0.21f, 0.085f, 0.30f);
            addCtrl(ParamID::oscAWarpAmt,  "PULSE W",  St::KnobMoogSkirt, pri, 0.025f, 0.54f, 0.085f, 0.30f);
            addCtrl(ParamID::oscALevel,    "LEVEL A",  St::KnobMoogSkirt, pri, 0.115f, 0.54f, 0.085f, 0.30f);

            addCtrl(ParamID::oscBSemi,     "FREQ B",   St::KnobMoogSkirt, pri, 0.225f, 0.21f, 0.085f, 0.30f);
            addCtrl(ParamID::oscBFine,     "FINE",     St::KnobMoogSkirt, pri, 0.315f, 0.21f, 0.085f, 0.30f);
            addCtrl(ParamID::oscBWtPos,    "SHAPE B",  St::KnobMoogSkirt, pri, 0.225f, 0.54f, 0.085f, 0.30f);
            addCtrl(ParamID::oscBLevel,    "LEVEL B",  St::KnobMoogSkirt, pri, 0.315f, 0.54f, 0.085f, 0.30f);

            addCtrl(ParamID::modAmt(1),    "FILT ENV", St::KnobMoogSkirt, sec, 0.425f, 0.21f, 0.075f, 0.30f);
            addCtrl(ParamID::vintageDrift, "VINTAGE",  St::KnobMoogSkirt, sec, 0.502f, 0.21f, 0.075f, 0.30f);
            addCtrl(ParamID::lfoRate(1),   "LFO FREQ", St::KnobMoogSkirt, sec, 0.425f, 0.54f, 0.075f, 0.30f);
            addCtrl(ParamID::glideTime,    "GLIDE",    St::KnobMoogSkirt, sec, 0.502f, 0.54f, 0.075f, 0.30f);

            addCtrl(ParamID::fltCutoff,    "CUTOFF",   St::KnobMoogSkirt, pri, 0.595f, 0.21f, 0.090f, 0.31f);
            addCtrl(ParamID::fltRes,       "RESONANCE",St::KnobMoogSkirt, pri, 0.688f, 0.21f, 0.090f, 0.31f);
            addCtrl(ParamID::fltDrive,     "SATURATE", St::KnobMoogSkirt, sec, 0.595f, 0.54f, 0.090f, 0.30f);
            addCtrl(ParamID::fltKeytrack,  "KEYTRACK", St::KnobMoogSkirt, pri, 0.688f, 0.54f, 0.090f, 0.30f);

            addCtrl(ParamID::envAttack(1),  "AMP ATK", St::KnobMoogSkirt, cream, 0.792f, 0.21f, 0.046f, 0.28f);
            addCtrl(ParamID::envDecay(1),   "AMP DEC", St::KnobMoogSkirt, cream, 0.840f, 0.21f, 0.046f, 0.28f);
            addCtrl(ParamID::envSustain(1), "AMP SUS", St::KnobMoogSkirt, cream, 0.888f, 0.21f, 0.046f, 0.28f);
            addCtrl(ParamID::envRelease(1), "AMP REL", St::KnobMoogSkirt, cream, 0.936f, 0.21f, 0.046f, 0.28f);

            addCtrl(ParamID::envAttack(2),  "FLT ATK", St::KnobMoogSkirt, sec, 0.792f, 0.54f, 0.046f, 0.28f);
            addCtrl(ParamID::envDecay(2),   "FLT DEC", St::KnobMoogSkirt, sec, 0.840f, 0.54f, 0.046f, 0.28f);
            addCtrl(ParamID::envSustain(2), "FLT SUS", St::KnobMoogSkirt, sec, 0.888f, 0.54f, 0.046f, 0.28f);
            addCtrl(ParamID::envRelease(2), "FLT REL", St::KnobMoogSkirt, sec, 0.936f, 0.54f, 0.046f, 0.28f);

            addSwitch("SYNC", Sw::RockerMoog, crimson, crimson, 0.030f, 0.87f, 0.075f, 0.105f,
                [this]() { return static_cast<int>(std::round(getParamRaw(ParamID::oscAWarpMode))) == 1; },
                [this]() {
                    bool on = static_cast<int>(std::round(getParamRaw(ParamID::oscAWarpMode))) == 1;
                    setParamRaw(ParamID::oscAWarpMode, on ? 0.0f : 1.0f);
                    setParamRaw(ParamID::oscAWarpAmt, on ? 0.0f : 0.45f);
                });
            addSwitch("UNISON", Sw::RockerMoog, gold, gold, 0.115f, 0.87f, 0.080f, 0.105f,
                [this]() { return static_cast<int>(std::round(getParamRaw(ParamID::oscAUnison))) > 1; },
                [this]() {
                    int u = static_cast<int>(std::round(getParamRaw(ParamID::oscAUnison)));
                    setParamRaw(ParamID::oscAUnison, u > 1 ? 1.0f : 5.0f);
                    setParamRaw(ParamID::oscADetune, 0.26f);
                });
            addSwitch("CHORUS", Sw::RockerMoog, cream, gold, 0.795f, 0.87f, 0.085f, 0.105f,
                [this]() { return getParamRaw(ParamID::fxChorusOn) >= 0.5f; },
                [this]() { setParamRaw(ParamID::fxChorusOn, getParamRaw(ParamID::fxChorusOn) < 0.5f ? 1.0f : 0.0f); });
            addSwitch("REVERB", Sw::RockerMoog, cream, crimson, 0.890f, 0.87f, 0.085f, 0.105f,
                [this]() { return getParamRaw(ParamID::fxReverbOn) >= 0.5f; },
                [this]() { setParamRaw(ParamID::fxReverbOn, getParamRaw(ParamID::fxReverbOn) < 0.5f ? 1.0f : 0.0f); });
            break;
        }

        case Model_Helios8: // Roland Jupiter-8
        {
            float fy = 0.23f, fh = 0.59f;
            addCtrl(ParamID::oscAWtPos,   "VCO1 WV",  St::VerticalFader, coral, 0.028f, fy, 0.052f, fh);
            addCtrl(ParamID::oscAWarpAmt, "X-MOD",    St::VerticalFader, coral, 0.084f, fy, 0.052f, fh);
            addCtrl(ParamID::oscALevel,   "VCO1 LVL", St::VerticalFader, coral, 0.140f, fy, 0.052f, fh);
            addCtrl(ParamID::oscBWtPos,   "VCO2 WV",  St::VerticalFader, gold,  0.205f, fy, 0.052f, fh);
            addCtrl(ParamID::oscBFine,    "VCO2 DET", St::VerticalFader, gold,  0.261f, fy, 0.052f, fh);
            addCtrl(ParamID::oscBLevel,   "VCO2 LVL", St::VerticalFader, gold,  0.317f, fy, 0.052f, fh);

            addCtrl(ParamID::flt2Cutoff,  "HPF FREQ", St::VerticalFader, sky,   0.388f, fy, 0.052f, fh);
            addCtrl(ParamID::fltCutoff,   "VCF FREQ", St::VerticalFader, sky,   0.444f, fy, 0.052f, fh);
            addCtrl(ParamID::fltRes,      "VCF RES",  St::VerticalFader, sky,   0.500f, fy, 0.052f, fh);
            addCtrl(ParamID::modAmt(1),   "ENV MOD",  St::VerticalFader, sky,   0.556f, fy, 0.052f, fh);

            addCtrl(ParamID::envAttack(2),  "E1 ATK", St::VerticalFader, cream, 0.625f, fy, 0.044f, fh);
            addCtrl(ParamID::envDecay(2),   "E1 DEC", St::VerticalFader, cream, 0.671f, fy, 0.044f, fh);
            addCtrl(ParamID::envSustain(2), "E1 SUS", St::VerticalFader, cream, 0.717f, fy, 0.044f, fh);
            addCtrl(ParamID::envRelease(2), "E1 REL", St::VerticalFader, cream, 0.763f, fy, 0.044f, fh);

            addCtrl(ParamID::envAttack(1),  "E2 ATK", St::VerticalFader, pri,   0.818f, fy, 0.041f, fh);
            addCtrl(ParamID::envDecay(1),   "E2 DEC", St::VerticalFader, pri,   0.861f, fy, 0.041f, fh);
            addCtrl(ParamID::envSustain(1), "E2 SUS", St::VerticalFader, pri,   0.904f, fy, 0.041f, fh);
            addCtrl(ParamID::envRelease(1), "E2 REL", St::VerticalFader, pri,   0.947f, fy, 0.041f, fh);

            // Iconic Jupiter-8 glossy backlit multicolor chiclet buttons!
            addSwitch("CROSS FM", Sw::ChicletRoland, coral, gold, 0.025f, 0.86f, 0.110f, 0.095f,
                [this]() { return static_cast<int>(std::round(getParamRaw(ParamID::oscAWarpMode))) == 5; },
                [this]() {
                    bool on = static_cast<int>(std::round(getParamRaw(ParamID::oscAWarpMode))) == 5;
                    setParamRaw(ParamID::oscAWarpMode, on ? 0.0f : 5.0f);
                });
            addSwitch("12dB SLOPE", Sw::ChicletRoland, gold, gold, 0.388f, 0.86f, 0.105f, 0.095f,
                [this]() { return static_cast<int>(std::round(getParamRaw(ParamID::fltMode))) == 0; },
                [this]() { setParamRaw(ParamID::fltMode, 0.0f); });
            addSwitch("24dB SLOPE", Sw::ChicletRoland, sky, sky, 0.502f, 0.86f, 0.105f, 0.095f,
                [this]() { return static_cast<int>(std::round(getParamRaw(ParamID::fltMode))) == 1; },
                [this]() { setParamRaw(ParamID::fltMode, 1.0f); });
            addSwitch("ENSEMBLE", Sw::ChicletRoland, cream, sky, 0.770f, 0.86f, 0.102f, 0.095f,
                [this]() { return getParamRaw(ParamID::fxChorusOn) >= 0.5f; },
                [this]() { setParamRaw(ParamID::fxChorusOn, getParamRaw(ParamID::fxChorusOn) < 0.5f ? 1.0f : 0.0f); });
            addSwitch("HALL REV", Sw::ChicletRoland, coral, coral, 0.880f, 0.86f, 0.102f, 0.095f,
                [this]() { return getParamRaw(ParamID::fxReverbOn) >= 0.5f; },
                [this]() { setParamRaw(ParamID::fxReverbOn, getParamRaw(ParamID::fxReverbOn) < 0.5f ? 1.0f : 0.0f); });
            break;
        }

        case Model_Solstice80: // Yamaha CS-80
        {
            float fy = 0.21f, fh = 0.54f;
            addCtrl(ParamID::oscAWtPos,    "VCO I",   St::VerticalFader, cream, 0.030f, fy, 0.052f, fh);
            addCtrl(ParamID::oscAWarpAmt,  "PWM I",   St::VerticalFader, cream, 0.086f, fy, 0.052f, fh);
            addCtrl(ParamID::oscBWtPos,    "VCO II",  St::VerticalFader, cream, 0.142f, fy, 0.052f, fh);
            addCtrl(ParamID::oscBLevel,    "MIX II",  St::VerticalFader, cream, 0.198f, fy, 0.052f, fh);

            addCtrl(ParamID::flt2Cutoff,   "HPF 12",  St::VerticalFader, coral, 0.268f, fy, 0.054f, fh);
            addCtrl(ParamID::flt2Res,      "HPF RES", St::VerticalFader, coral, 0.326f, fy, 0.054f, fh);
            addCtrl(ParamID::fltCutoff,    "LPF 12",  St::VerticalFader, pri,   0.384f, fy, 0.054f, fh);
            addCtrl(ParamID::fltRes,       "LPF RES", St::VerticalFader, pri,   0.442f, fy, 0.054f, fh);

            addCtrl(ParamID::modAmt(1),    "BRILL",   St::VerticalFader, gold,  0.512f, fy, 0.052f, fh);
            addCtrl(ParamID::vintageDrift, "DRIFT",   St::VerticalFader, gold,  0.568f, fy, 0.052f, fh);
            addCtrl(ParamID::lfoRate(1),   "SUB OSC", St::VerticalFader, gold,  0.624f, fy, 0.052f, fh);

            addCtrl(ParamID::envAttack(1), "ATTACK",  St::VerticalFader, mint,  0.692f, fy, 0.048f, fh);
            addCtrl(ParamID::envDecay(1),  "DECAY",   St::VerticalFader, mint,  0.742f, fy, 0.048f, fh);
            addCtrl(ParamID::envSustain(1),"SUSTAIN", St::VerticalFader, mint,  0.792f, fy, 0.048f, fh);
            addCtrl(ParamID::envRelease(1),"RELEASE", St::VerticalFader, mint,  0.842f, fy, 0.048f, fh);
            addCtrl(ParamID::fxReverbMix,  "HALL",    St::VerticalFader, sky,   0.896f, fy, 0.044f, fh);
            addCtrl(ParamID::fxShimmerMix, "SHIMMER", St::VerticalFader, sky,   0.942f, fy, 0.044f, fh);

            ribbonStrip = std::make_unique<ExpressiveRibbonStrip>(engine);
            addAndMakeVisible(*ribbonStrip);
            break;
        }

        case Model_Aurelia106: // Roland Juno-60 / 106
        {
            float fy = 0.23f, fh = 0.56f;
            addCtrl(ParamID::lfoRate(1),   "LFO RATE", St::VerticalFader, cream, 0.030f, fy, 0.052f, fh);
            addCtrl(ParamID::modAmt(2),    "PWM LFO",  St::VerticalFader, cream, 0.086f, fy, 0.052f, fh);

            addCtrl(ParamID::oscAWtPos,    "PULSE/SAW",St::VerticalFader, cream, 0.158f, fy, 0.056f, fh);
            addCtrl(ParamID::oscAWarpAmt,  "PW DEPTH", St::VerticalFader, cream, 0.218f, fy, 0.056f, fh);
            addCtrl(ParamID::subLevel,     "SUB OSC",  St::VerticalFader, sky,   0.278f, fy, 0.056f, fh);
            addCtrl(ParamID::noiseLevel,   "NOISE",    St::VerticalFader, cream, 0.338f, fy, 0.056f, fh);

            addCtrl(ParamID::flt2Cutoff,   "HPF",      St::VerticalFader, sec,   0.415f, fy, 0.052f, fh);
            addCtrl(ParamID::fltCutoff,    "VCF FREQ", St::VerticalFader, sec,   0.475f, fy, 0.056f, fh);
            addCtrl(ParamID::fltRes,       "VCF RES",  St::VerticalFader, sec,   0.535f, fy, 0.056f, fh);
            addCtrl(ParamID::modAmt(1),    "VCF ENV",  St::VerticalFader, sec,   0.595f, fy, 0.056f, fh);
            addCtrl(ParamID::fltKeytrack,  "KYBD",     St::VerticalFader, sec,   0.655f, fy, 0.052f, fh);

            addCtrl(ParamID::envAttack(1), "ATK",      St::VerticalFader, cream, 0.728f, fy, 0.048f, fh);
            addCtrl(ParamID::envDecay(1),  "DEC",      St::VerticalFader, cream, 0.780f, fy, 0.048f, fh);
            addCtrl(ParamID::envSustain(1),"SUS",      St::VerticalFader, cream, 0.832f, fy, 0.048f, fh);
            addCtrl(ParamID::envRelease(1),"REL",      St::VerticalFader, cream, 0.884f, fy, 0.048f, fh);
            addCtrl(ParamID::fxReverbMix,  "SPACE",    St::VerticalFader, sky,   0.936f, fy, 0.048f, fh);

            // Iconic Juno-106 Glossy Backlit Square Pushbuttons (CHORUS OFF / I / II + SUB)!
            addSwitch("CHORUS OFF", Sw::ChicletRoland, juce::Colour(0xFF474E5A), juce::Colour(0xFF9EAAB8), 0.155f, 0.85f, 0.115f, 0.10f,
                [this]() { return getParamRaw(ParamID::fxChorusOn) < 0.5f; },
                [this]() { setParamRaw(ParamID::fxChorusOn, 0.0f); });
            addSwitch("CHORUS I", Sw::ChicletRoland, gold, gold, 0.278f, 0.85f, 0.108f, 0.10f,
                [this]() { return getParamRaw(ParamID::fxChorusOn) >= 0.5f && getParamRaw(ParamID::fxChorusDepth) < 0.62f; },
                [this]() {
                    setParamRaw(ParamID::fxChorusOn, 1.0f); setParamRaw(ParamID::fxChorusRate, 0.42f);
                    setParamRaw(ParamID::fxChorusDepth, 0.48f); setParamRaw(ParamID::fxChorusMix, 0.42f);
                });
            addSwitch("CHORUS II", Sw::ChicletRoland, sec, crimson, 0.394f, 0.85f, 0.112f, 0.10f,
                [this]() { return getParamRaw(ParamID::fxChorusOn) >= 0.5f && getParamRaw(ParamID::fxChorusDepth) >= 0.62f; },
                [this]() {
                    setParamRaw(ParamID::fxChorusOn, 1.0f); setParamRaw(ParamID::fxChorusRate, 0.72f);
                    setParamRaw(ParamID::fxChorusDepth, 0.78f); setParamRaw(ParamID::fxChorusMix, 0.62f);
                });
            addSwitch("SUB OSC", Sw::ChicletRoland, pri, sky, 0.535f, 0.85f, 0.110f, 0.10f,
                [this]() { return getParamRaw(ParamID::subOn) >= 0.5f; },
                [this]() { setParamRaw(ParamID::subOn, getParamRaw(ParamID::subOn) < 0.5f ? 1.0f : 0.0f); });
            break;
        }

        case Model_TitanXa: // Oberheim OB-Xa
        {
            addCtrl(ParamID::oscAOct,      "OSC1 OCT", St::KnobOberheimFluted, pri, 0.025f, 0.22f, 0.088f, 0.30f);
            addCtrl(ParamID::oscAWtPos,    "OSC1 WV",  St::KnobOberheimFluted, pri, 0.118f, 0.22f, 0.088f, 0.30f);
            addCtrl(ParamID::oscAWarpAmt,  "PWM 1",    St::KnobOberheimFluted, pri, 0.025f, 0.55f, 0.088f, 0.30f);
            addCtrl(ParamID::oscALevel,    "OSC1 LVL", St::KnobOberheimFluted, pri, 0.118f, 0.55f, 0.088f, 0.30f);

            addCtrl(ParamID::oscBSemi,     "OSC2 FRQ", St::KnobOberheimFluted, pri, 0.225f, 0.22f, 0.088f, 0.30f);
            addCtrl(ParamID::oscBFine,     "DETUNE",   St::KnobOberheimFluted, pri, 0.318f, 0.22f, 0.088f, 0.30f);
            addCtrl(ParamID::oscBWtPos,    "OSC2 WV",  St::KnobOberheimFluted, pri, 0.225f, 0.55f, 0.088f, 0.30f);
            addCtrl(ParamID::oscBLevel,    "OSC2 LVL", St::KnobOberheimFluted, pri, 0.318f, 0.55f, 0.088f, 0.30f);

            addCtrl(ParamID::fltCutoff,    "CUTOFF",   St::KnobOberheimFluted, pri, 0.435f, 0.22f, 0.095f, 0.31f);
            addCtrl(ParamID::fltRes,       "RESONANCE",St::KnobOberheimFluted, pri, 0.535f, 0.22f, 0.095f, 0.31f);
            addCtrl(ParamID::modAmt(1),    "MOD DEPTH",St::KnobOberheimFluted, pri, 0.435f, 0.55f, 0.095f, 0.30f);
            addCtrl(ParamID::fltFat,       "BRASS FAT",St::KnobOberheimFluted, pri, 0.535f, 0.55f, 0.095f, 0.30f);

            addCtrl(ParamID::vintageDrift, "SPREAD",   St::KnobOberheimFluted, cream, 0.652f, 0.22f, 0.080f, 0.30f);
            addCtrl(ParamID::oscADetune,   "UNISON DT",St::KnobOberheimFluted, cream, 0.652f, 0.55f, 0.080f, 0.30f);

            addCtrl(ParamID::envAttack(1),  "AMP ATK", St::KnobOberheimFluted, pri, 0.752f, 0.22f, 0.056f, 0.28f);
            addCtrl(ParamID::envDecay(1),   "AMP DEC", St::KnobOberheimFluted, pri, 0.810f, 0.22f, 0.056f, 0.28f);
            addCtrl(ParamID::envSustain(1), "AMP SUS", St::KnobOberheimFluted, pri, 0.868f, 0.22f, 0.056f, 0.28f);
            addCtrl(ParamID::envRelease(1), "AMP REL", St::KnobOberheimFluted, pri, 0.926f, 0.22f, 0.056f, 0.28f);

            addCtrl(ParamID::envAttack(2),  "FLT ATK", St::KnobOberheimFluted, cream, 0.752f, 0.55f, 0.056f, 0.28f);
            addCtrl(ParamID::envDecay(2),   "FLT DEC", St::KnobOberheimFluted, cream, 0.810f, 0.55f, 0.056f, 0.28f);
            addCtrl(ParamID::envSustain(2), "FLT SUS", St::KnobOberheimFluted, cream, 0.868f, 0.55f, 0.056f, 0.28f);
            addCtrl(ParamID::envRelease(2), "FLT REL", St::KnobOberheimFluted, cream, 0.926f, 0.55f, 0.056f, 0.28f);

            addSwitch("12dB SEM", Sw::ChicletRoland, pri, pri, 0.432f, 0.885f, 0.100f, 0.088f,
                [this]() { return static_cast<int>(std::round(getParamRaw(ParamID::fltMode))) == 0; },
                [this]() { setParamRaw(ParamID::fltMode, 0.0f); });
            addSwitch("24dB CURTIS", Sw::ChicletRoland, juce::Colour(0xFF3E4654), crimson, 0.538f, 0.885f, 0.105f, 0.088f,
                [this]() { return static_cast<int>(std::round(getParamRaw(ParamID::fltMode))) == 1; },
                [this]() { setParamRaw(ParamID::fltMode, 1.0f); });
            break;
        }

        case Model_MonolithD: // Minimoog Model D — Authentic Walnut Cabinet + Glossy Red/Blue/White Moog Rockers!
        {
            addCtrl(ParamID::glideTime,    "GLIDE",    St::KnobMoogSkirt, cream, 0.025f, 0.22f, 0.115f, 0.29f);
            addCtrl(ParamID::vintageDrift, "TUNE DRFT",St::KnobMoogSkirt, cream, 0.025f, 0.54f, 0.115f, 0.29f);

            addCtrl(ParamID::oscAOct,      "OSC1 RNG", St::KnobMoogSkirt, cream, 0.168f, 0.22f, 0.082f, 0.29f);
            addCtrl(ParamID::oscAWtPos,    "OSC1 WV",  St::KnobMoogSkirt, cream, 0.256f, 0.22f, 0.082f, 0.29f);
            addCtrl(ParamID::oscBOct,      "OSC2 RNG", St::KnobMoogSkirt, cream, 0.344f, 0.22f, 0.082f, 0.29f);

            addCtrl(ParamID::oscBFine,     "OSC2 DET", St::KnobMoogSkirt, cream, 0.168f, 0.54f, 0.082f, 0.29f);
            addCtrl(ParamID::oscBWtPos,    "OSC2 WV",  St::KnobMoogSkirt, cream, 0.256f, 0.54f, 0.082f, 0.29f);
            addCtrl(ParamID::subOct,       "OSC3 OCT", St::KnobMoogSkirt, cream, 0.344f, 0.54f, 0.082f, 0.29f);

            addCtrl(ParamID::oscALevel,    "OSC 1",    St::KnobMoogSkirt, cobalt,  0.458f, 0.22f, 0.068f, 0.29f);
            addCtrl(ParamID::oscBLevel,    "OSC 2",    St::KnobMoogSkirt, cobalt,  0.530f, 0.22f, 0.068f, 0.29f);
            addCtrl(ParamID::subLevel,     "OSC 3 SUB",St::KnobMoogSkirt, cobalt,  0.458f, 0.54f, 0.068f, 0.29f);
            addCtrl(ParamID::fltDrive,     "OVERLOAD", St::KnobMoogSkirt, crimson, 0.530f, 0.54f, 0.068f, 0.29f);

            addCtrl(ParamID::fltCutoff,    "CUTOFF",   St::KnobMoogSkirt, crimson, 0.618f, 0.22f, 0.092f, 0.30f);
            addCtrl(ParamID::fltRes,       "EMPHASIS", St::KnobMoogSkirt, crimson, 0.714f, 0.22f, 0.092f, 0.30f);
            addCtrl(ParamID::modAmt(1),    "CONTOUR",  St::KnobMoogSkirt, crimson, 0.618f, 0.54f, 0.092f, 0.29f);
            addCtrl(ParamID::fltFat,       "FAT BASS", St::KnobMoogSkirt, crimson, 0.714f, 0.54f, 0.092f, 0.29f);

            addCtrl(ParamID::envAttack(2), "FLT ATK",  St::KnobMoogSkirt, cream, 0.822f, 0.22f, 0.050f, 0.28f);
            addCtrl(ParamID::envDecay(2),  "FLT DEC",  St::KnobMoogSkirt, cream, 0.874f, 0.22f, 0.050f, 0.28f);
            addCtrl(ParamID::envSustain(2),"FLT SUS",  St::KnobMoogSkirt, cream, 0.926f, 0.22f, 0.050f, 0.28f);

            addCtrl(ParamID::envAttack(1), "AMP ATK",  St::KnobMoogSkirt, cream, 0.822f, 0.54f, 0.050f, 0.28f);
            addCtrl(ParamID::envDecay(1),  "AMP DEC",  St::KnobMoogSkirt, cream, 0.874f, 0.54f, 0.050f, 0.28f);
            addCtrl(ParamID::envSustain(1),"AMP SUS",  St::KnobMoogSkirt, cream, 0.926f, 0.54f, 0.050f, 0.28f);

            // Iconic Minimoog Glossy Red, Blue & White Physical Rocker Switches!
            addSwitch("LEGATO", Sw::RockerMoog, crimson, crimson, 0.035f, 0.865f, 0.095f, 0.10f,
                [this]() { return static_cast<int>(std::round(getParamRaw(ParamID::polyMode))) == 2; },
                [this]() {
                    int m = static_cast<int>(std::round(getParamRaw(ParamID::polyMode)));
                    setParamRaw(ParamID::polyMode, m == 2 ? 1.0f : 2.0f);
                });
            addSwitch("OSC 2", Sw::RockerMoog, cobalt, sky, 0.455f, 0.865f, 0.072f, 0.10f,
                [this]() { return getParamRaw(ParamID::oscBOn) >= 0.5f; },
                [this]() { setParamRaw(ParamID::oscBOn, getParamRaw(ParamID::oscBOn) < 0.5f ? 1.0f : 0.0f); });
            addSwitch("OSC 3", Sw::RockerMoog, cobalt, sky, 0.532f, 0.865f, 0.072f, 0.10f,
                [this]() { return getParamRaw(ParamID::subOn) >= 0.5f; },
                [this]() { setParamRaw(ParamID::subOn, getParamRaw(ParamID::subOn) < 0.5f ? 1.0f : 0.0f); });
            addSwitch("DECAY ON", Sw::RockerMoog, cream, gold, 0.840f, 0.865f, 0.115f, 0.10f,
                [this]() { return getParamRaw(ParamID::envRelease(1)) > 0.22f; },
                [this]() { setParamRaw(ParamID::envRelease(1), getParamRaw(ParamID::envRelease(1)) > 0.22f ? 0.12f : 0.65f); });
            break;
        }

        case Model_Patchwerk2600: // ARP 2600 — Glowing LED-Tip Vertical Sliders + Bottom Chrome Patchbay & Cables!
        {
            float fy = 0.185f, fh = 0.475f;
            addCtrl(ParamID::oscAOct,      "VCO1 OCT", St::VerticalFader, pri,  0.025f, fy, 0.056f, fh, true);
            addCtrl(ParamID::oscAWtPos,    "VCO1 WV",  St::VerticalFader, pri,  0.084f, fy, 0.056f, fh, true);
            addCtrl(ParamID::oscALevel,    "VCO1 LVL", St::VerticalFader, pri,  0.143f, fy, 0.056f, fh, true);

            addCtrl(ParamID::oscBSemi,     "VCO2 FRQ", St::VerticalFader, gold, 0.215f, fy, 0.056f, fh, true);
            addCtrl(ParamID::oscAWarpAmt,  "RING MOD", St::VerticalFader, gold, 0.274f, fy, 0.056f, fh, true);
            addCtrl(ParamID::oscBLevel,    "VCO2 LVL", St::VerticalFader, gold, 0.333f, fy, 0.056f, fh, true);
            addCtrl(ParamID::subLevel,     "VCO3 SUB", St::VerticalFader, gold, 0.392f, fy, 0.056f, fh, true);

            addCtrl(ParamID::fltCutoff,    "4012 VCF", St::VerticalFader, mint, 0.466f, fy, 0.060f, fh, true);
            addCtrl(ParamID::fltRes,       "RESON",    St::VerticalFader, mint, 0.530f, fy, 0.060f, fh, true);
            addCtrl(ParamID::modAmt(1),    "ADSR>VCF", St::VerticalFader, mint, 0.594f, fy, 0.060f, fh, true);
            addCtrl(ParamID::fltDrive,     "VCF DRV",  St::VerticalFader, mint, 0.658f, fy, 0.056f, fh, true);

            addCtrl(ParamID::envAttack(1), "ATK",      St::VerticalFader, cream,0.730f, fy, 0.046f, fh, true);
            addCtrl(ParamID::envDecay(1),  "DEC",      St::VerticalFader, cream,0.778f, fy, 0.046f, fh, true);
            addCtrl(ParamID::envSustain(1),"SUS",      St::VerticalFader, cream,0.826f, fy, 0.046f, fh, true);
            addCtrl(ParamID::envRelease(1),"REL",      St::VerticalFader, cream,0.874f, fy, 0.046f, fh, true);
            addCtrl(ParamID::fxReverbMix,  "SPRING",   St::VerticalFader, pri,  0.926f, fy, 0.052f, fh, true);
            break;
        }

        case Model_Viper20: // Korg MS-20 — Chrome-ringed black Korg knobs + Chrome Metal Toggles + Right-Side Patchbay!
        {
            addCtrl(ParamID::oscAWtPos,    "VCO1 WV",  St::KnobKorgPointed, cream, 0.025f, 0.21f, 0.088f, 0.29f);
            addCtrl(ParamID::oscAOct,      "VCO1 OCT", St::KnobKorgPointed, cream, 0.118f, 0.21f, 0.088f, 0.29f);
            addCtrl(ParamID::oscBWtPos,    "VCO2 WV",  St::KnobKorgPointed, cream, 0.025f, 0.53f, 0.088f, 0.29f);
            addCtrl(ParamID::oscBFine,     "VCO2 PIT", St::KnobKorgPointed, cream, 0.118f, 0.53f, 0.088f, 0.29f);

            addCtrl(ParamID::flt2Cutoff,   "HPF CUT",  St::KnobKorgPointed, sec,   0.228f, 0.21f, 0.095f, 0.30f);
            addCtrl(ParamID::flt2Res,      "HPF PEAK", St::KnobKorgPointed, sec,   0.328f, 0.21f, 0.095f, 0.30f);
            addCtrl(ParamID::fltCutoff,    "LPF CUT",  St::KnobKorgPointed, sec,   0.228f, 0.53f, 0.095f, 0.30f);
            addCtrl(ParamID::fltRes,       "LPF PEAK", St::KnobKorgPointed, sec,   0.328f, 0.53f, 0.095f, 0.30f);

            addCtrl(ParamID::modAmt(1),    "EG2>LPF",  St::KnobKorgPointed, cream, 0.445f, 0.21f, 0.090f, 0.29f);
            addCtrl(ParamID::fltDrive,     "K35 GRIT", St::KnobKorgPointed, sec,   0.540f, 0.21f, 0.090f, 0.29f);
            addCtrl(ParamID::envAttack(1), "ATK",      St::KnobKorgPointed, cream, 0.442f, 0.53f, 0.062f, 0.28f);
            addCtrl(ParamID::envDecay(1),  "DEC",      St::KnobKorgPointed, cream, 0.506f, 0.53f, 0.062f, 0.28f);
            addCtrl(ParamID::envRelease(1),"REL",      St::KnobKorgPointed, cream, 0.570f, 0.53f, 0.062f, 0.28f);

            addSwitch("HPF ON", Sw::ToggleMetal, cream, sec, 0.240f, 0.855f, 0.095f, 0.11f,
                [this]() { return getParamRaw(ParamID::flt2On) >= 0.5f; },
                [this]() { setParamRaw(ParamID::flt2On, getParamRaw(ParamID::flt2On) < 0.5f ? 1.0f : 0.0f); });
            addSwitch("OVERDRIVE", Sw::ToggleMetal, cream, sec, 0.505f, 0.855f, 0.110f, 0.11f,
                [this]() { return getParamRaw(ParamID::fxDistOn) >= 0.5f; },
                [this]() { setParamRaw(ParamID::fxDistOn, getParamRaw(ParamID::fxDistOn) < 0.5f ? 1.0f : 0.0f); });
            break;
        }

        case Model_Acidline303: // Roland TB-303 — Brushed Silver Aluminum + 8 Silver-Ring Acid Knobs + 16-Step Dome LED Bar!
        {
            addCtrl(ParamID::oscAFine,     "TUNING",   St::KnobAcid303, pri, 0.038f, 0.19f, 0.112f, 0.39f);
            addCtrl(ParamID::fltCutoff,    "CUTOFF",   St::KnobAcid303, pri, 0.156f, 0.19f, 0.112f, 0.39f);
            addCtrl(ParamID::fltRes,       "RESONANCE",St::KnobAcid303, sec, 0.274f, 0.19f, 0.112f, 0.39f);
            addCtrl(ParamID::modAmt(1),    "ENV MOD",  St::KnobAcid303, pri, 0.392f, 0.19f, 0.112f, 0.39f);
            addCtrl(ParamID::envDecay(2),  "DECAY",    St::KnobAcid303, pri, 0.510f, 0.19f, 0.112f, 0.39f);
            addCtrl(ParamID::modAmt(2),    "ACCENT",   St::KnobAcid303, sec, 0.628f, 0.19f, 0.112f, 0.39f);
            addCtrl(ParamID::glideTime,    "SLIDE",    St::KnobAcid303, pri, 0.746f, 0.19f, 0.105f, 0.39f);
            addCtrl(ParamID::fxDistDrive,  "OVERDRIVE",St::KnobAcid303, sec, 0.856f, 0.19f, 0.105f, 0.39f);

            addSwitch("SAW / SQR", Sw::ChicletRoland, juce::Colour(0xFF3E444F), pri, 0.038f, 0.62f, 0.115f, 0.095f,
                [this]() { return getParamRaw(ParamID::oscAWtPos) > 0.82f; },
                [this]() { setParamRaw(ParamID::oscAWtPos, getParamRaw(ParamID::oscAWtPos) > 0.82f ? 0.66f : 1.0f); });
            addSwitch("RUN 303 SEQ", Sw::ChicletRoland, juce::Colour(0xFF3E444F), crimson, 0.165f, 0.62f, 0.130f, 0.095f,
                [this]() { return getParamRaw(ParamID::arpOn) >= 0.5f; },
                [this]() {
                    bool wasOn = getParamRaw(ParamID::arpOn) >= 0.5f;
                    if (!wasOn) { engine.getArpEngine().loadPresetAcidSeq(); setParamRaw(ParamID::arpMode, 5.0f); setParamRaw(ParamID::arpRate, 2.0f); }
                    setParamRaw(ParamID::arpOn, wasOn ? 0.0f : 1.0f);
                });
            addSwitch("ACID PATTERN", Sw::ChicletRoland, juce::Colour(0xFF4A505C), gold, 0.308f, 0.62f, 0.138f, 0.095f,
                []() { return false; },
                [this]() { engine.getArpEngine().loadPresetAcidSeq(); });
            addSwitch("DISTORTION", Sw::ChicletRoland, juce::Colour(0xFF3E444F), crimson, 0.835f, 0.62f, 0.125f, 0.095f,
                [this]() { return getParamRaw(ParamID::fxDistOn) >= 0.5f; },
                [this]() { setParamRaw(ParamID::fxDistOn, getParamRaw(ParamID::fxDistOn) < 0.5f ? 1.0f : 0.0f); });
            break;
        }

        case Model_Pulse101: // Roland SH-101
        default:
        {
            float fy = 0.23f, fh = 0.56f;
            addCtrl(ParamID::lfoRate(1),   "MOD RATE", St::VerticalFader, cream, 0.030f, fy, 0.056f, fh);
            addCtrl(ParamID::glideTime,    "PORTA",    St::VerticalFader, cream, 0.090f, fy, 0.056f, fh);

            addCtrl(ParamID::oscAWtPos,    "PULSE/SAW",St::VerticalFader, pri,   0.168f, fy, 0.058f, fh);
            addCtrl(ParamID::oscAWarpAmt,  "PW WIDTH", St::VerticalFader, pri,   0.230f, fy, 0.058f, fh);
            addCtrl(ParamID::oscALevel,    "VCO LVL",  St::VerticalFader, pri,   0.292f, fy, 0.058f, fh);
            addCtrl(ParamID::subLevel,     "SUB DIV",  St::VerticalFader, sec,   0.354f, fy, 0.058f, fh);
            addCtrl(ParamID::noiseLevel,   "NOISE",    St::VerticalFader, cream, 0.416f, fy, 0.054f, fh);

            addCtrl(ParamID::fltCutoff,    "VCF FREQ", St::VerticalFader, pri,   0.494f, fy, 0.060f, fh);
            addCtrl(ParamID::fltRes,       "RESONANCE",St::VerticalFader, pri,   0.558f, fy, 0.060f, fh);
            addCtrl(ParamID::modAmt(1),    "VCF ENV",  St::VerticalFader, pri,   0.622f, fy, 0.060f, fh);
            addCtrl(ParamID::fltKeytrack,  "KYBD",     St::VerticalFader, sec,   0.686f, fy, 0.054f, fh);

            addCtrl(ParamID::envAttack(1), "ATK",      St::VerticalFader, cream, 0.762f, fy, 0.052f, fh);
            addCtrl(ParamID::envDecay(1),  "DEC",      St::VerticalFader, cream, 0.818f, fy, 0.052f, fh);
            addCtrl(ParamID::envSustain(1),"SUS",      St::VerticalFader, cream, 0.874f, fy, 0.052f, fh);
            addCtrl(ParamID::envRelease(1),"REL",      St::VerticalFader, cream, 0.930f, fy, 0.052f, fh);

            addSwitch("101 SEQ", Sw::ChicletRoland, juce::Colour(0xFF474E58), crimson, 0.025f, 0.85f, 0.118f, 0.095f,
                [this]() { return getParamRaw(ParamID::arpOn) >= 0.5f; },
                [this]() {
                    bool wasOn = getParamRaw(ParamID::arpOn) >= 0.5f;
                    if (!wasOn) { setParamRaw(ParamID::arpMode, 0.0f); setParamRaw(ParamID::arpRate, 2.0f); }
                    setParamRaw(ParamID::arpOn, wasOn ? 0.0f : 1.0f);
                });
            addSwitch("SUB -1 OCT", Sw::ChicletRoland, juce::Colour(0xFF474E58), sky, 0.345f, 0.85f, 0.115f, 0.095f,
                [this]() { return getParamRaw(ParamID::subOn) >= 0.5f && static_cast<int>(std::round(getParamRaw(ParamID::subOct))) == -1; },
                [this]() { setParamRaw(ParamID::subOn, 1.0f); setParamRaw(ParamID::subOct, -1.0f); });
            addSwitch("SUB -2 OCT", Sw::ChicletRoland, juce::Colour(0xFF474E58), crimson, 0.468f, 0.85f, 0.115f, 0.095f,
                [this]() { return getParamRaw(ParamID::subOn) >= 0.5f && static_cast<int>(std::round(getParamRaw(ParamID::subOct))) == -2; },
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

        case Model_NomadII: // ARP Odyssey Mk3 — Black & Blazing Orange LED-Fader Duophonic Console!
        {
            const float fy = 0.215f, fh = 0.605f;
            const juce::Colour arpOrg(0xFFFF6A1A);
            const juce::Colour arpMint(0xFF2CC8A8);
            const juce::Colour arpRed(0xFFE83A3A);
            const juce::Colour darkSw(0xFF222428);

            // Section 1: VCO-1 & VCO-2 (SYNC / RING) — 6 Glowing LED Faders!
            addCtrl(ParamID::oscAOct,     "VCO1 OCT",  St::VerticalFader, arpOrg,  0.022f, fy, 0.044f, fh, true);
            addCtrl(ParamID::oscAWtPos,   "VCO1 WV",   St::VerticalFader, arpOrg,  0.068f, fy, 0.044f, fh, true);
            addCtrl(ParamID::oscBSemi,    "VCO2 SEMI", St::VerticalFader, gold,    0.114f, fy, 0.044f, fh, true);
            addCtrl(ParamID::oscBFine,    "VCO2 FINE", St::VerticalFader, gold,    0.160f, fy, 0.044f, fh, true);
            addCtrl(ParamID::oscBWtPos,   "VCO2 WV",   St::VerticalFader, gold,    0.206f, fy, 0.044f, fh, true);
            addCtrl(ParamID::oscAWarpAmt, "SYNC/FM",   St::VerticalFader, arpRed,  0.252f, fy, 0.044f, fh, true);

            // Section 2: S&H & AUDIO MIXER — 5 Glowing LED Faders!
            addCtrl(ParamID::lfoRate(1),  "S&H RATE",  St::VerticalFader, arpMint, 0.312f, fy, 0.044f, fh, true);
            addCtrl(ParamID::modAmt(2),   "S&H->VCF",  St::VerticalFader, arpMint, 0.358f, fy, 0.044f, fh, true);
            addCtrl(ParamID::oscALevel,   "VCO1 LVL",  St::VerticalFader, arpOrg,  0.404f, fy, 0.044f, fh, true);
            addCtrl(ParamID::oscBLevel,   "VCO2 LVL",  St::VerticalFader, gold,    0.450f, fy, 0.044f, fh, true);
            addCtrl(ParamID::noiseLevel,  "NOISE",     St::VerticalFader, cream,   0.496f, fy, 0.044f, fh, true);

            // Section 3: 4023/4075 VCF + HPF — 5 Glowing LED Faders!
            addCtrl(ParamID::flt2Cutoff,  "HPF FREQ",  St::VerticalFader, sky,     0.556f, fy, 0.044f, fh, true);
            addCtrl(ParamID::fltCutoff,   "VCF FREQ",  St::VerticalFader, arpOrg,  0.602f, fy, 0.044f, fh, true);
            addCtrl(ParamID::fltRes,      "VCF RES",   St::VerticalFader, arpRed,  0.648f, fy, 0.044f, fh, true);
            addCtrl(ParamID::fltDrive,    "VCF DRV",   St::VerticalFader, arpRed,  0.694f, fy, 0.044f, fh, true);
            addCtrl(ParamID::modAmt(1),   "ENV->VCF",  St::VerticalFader, gold,    0.740f, fy, 0.044f, fh, true);

            // Section 4: ADSR & AR ENVELOPES — 4 Glowing LED Faders!
            addCtrl(ParamID::envAttack(1),  "ATK",     St::VerticalFader, cream,   0.800f, fy, 0.044f, fh, true);
            addCtrl(ParamID::envDecay(1),   "DEC",     St::VerticalFader, cream,   0.846f, fy, 0.044f, fh, true);
            addCtrl(ParamID::envSustain(1), "SUS",     St::VerticalFader, cream,   0.892f, fy, 0.044f, fh, true);
            addCtrl(ParamID::envRelease(1), "REL",     St::VerticalFader, arpOrg,  0.938f, fy, 0.044f, fh, true);

            // Bottom Illuminated Odyssey Hardware Switches!
            addSwitch("DUOPHONIC", Sw::ChicletRoland, darkSw, arpOrg, 0.020f, 0.870f, 0.125f, 0.095f,
                [this]() { return static_cast<int>(std::round(getParamRaw(ParamID::polyMode))) == 0; },
                [this]() { setParamRaw(ParamID::polyMode, 0.0f); });
            addSwitch("MONO LEG", Sw::ChicletRoland, darkSw, gold, 0.152f, 0.870f, 0.125f, 0.095f,
                [this]() { return static_cast<int>(std::round(getParamRaw(ParamID::polyMode))) != 0; },
                [this]() { setParamRaw(ParamID::polyMode, 2.0f); });
            addSwitch("VCO2 SYNC", Sw::ChicletRoland, darkSw, arpRed, 0.286f, 0.870f, 0.125f, 0.095f,
                [this]() { return static_cast<int>(std::round(getParamRaw(ParamID::oscAWarpMode))) == 1; },
                [this]() {
                    bool on = static_cast<int>(std::round(getParamRaw(ParamID::oscAWarpMode))) == 1;
                    setParamRaw(ParamID::oscAWarpMode, on ? 0.0f : 1.0f);
                    if (!on && getParamRaw(ParamID::oscAWarpAmt) < 0.2f) setParamRaw(ParamID::oscAWarpAmt, 0.42f);
                });
            addSwitch("RING MOD", Sw::ChicletRoland, darkSw, arpMint, 0.420f, 0.870f, 0.125f, 0.095f,
                [this]() { return static_cast<int>(std::round(getParamRaw(ParamID::oscAWarpMode))) == 5; },
                [this]() {
                    bool on = static_cast<int>(std::round(getParamRaw(ParamID::oscAWarpMode))) == 5;
                    setParamRaw(ParamID::oscAWarpMode, on ? 0.0f : 5.0f);
                    if (!on && getParamRaw(ParamID::oscAWarpAmt) < 0.2f) setParamRaw(ParamID::oscAWarpAmt, 0.48f);
                });
            addSwitch("4075 LP24", Sw::ChicletRoland, darkSw, arpOrg, 0.556f, 0.870f, 0.130f, 0.095f,
                [this]() { return static_cast<int>(std::round(getParamRaw(ParamID::fltMode))) == 1; },
                [this]() { setParamRaw(ParamID::fltMode, 1.0f); });
            addSwitch("4023 LP12", Sw::ChicletRoland, darkSw, sky, 0.694f, 0.870f, 0.130f, 0.095f,
                [this]() { return static_cast<int>(std::round(getParamRaw(ParamID::fltMode))) == 0; },
                [this]() { setParamRaw(ParamID::fltMode, 0.0f); });
            addSwitch("HALL REV", Sw::ChicletRoland, darkSw, cream, 0.836f, 0.870f, 0.144f, 0.095f,
                [this]() { return getParamRaw(ParamID::fxReverbOn) >= 0.5f; },
                [this]() { setParamRaw(ParamID::fxReverbOn, getParamRaw(ParamID::fxReverbOn) < 0.5f ? 1.0f : 0.0f); });
            break;
        }

        case Model_Vektor7: // Yamaha DX7 — Charcoal & Mint-Teal 6-Op FM Console + Glowing Green LCD!
        {
            const juce::Colour dxTeal(0xFF1D6B5E);
            const juce::Colour dxMint(0xFF28C8A0);
            const juce::Colour dxLav(0xFFC098D8);
            const juce::Colour dxDark(0xFF262322);

            // LEFT BOTTOM (below LCD): Iconic DX7 Flat Teal Membrane Algorithm Selector Matrix (ALG 1..8)!
            static const char* kAlgLbls[8] = {
                "1: BRASS", "2: EP1", "3: BASS", "4: BELL",
                "5: STRG",  "6: PAD", "7: ORGN", "8: ADD6"
            };
            for (int a = 0; a < 8; ++a)
            {
                int row = a / 4, col = a % 4;
                addSwitch(kAlgLbls[a], Sw::ChicletRoland, dxTeal, dxMint,
                    0.022f + static_cast<float>(col) * 0.104f,
                    0.575f + static_cast<float>(row) * 0.125f,
                    0.099f, 0.112f,
                    [this, a]() { return static_cast<int>(std::round(getParamRaw(ParamID::oscAWt))) == a; },
                    [this, a]() { setParamRaw(ParamID::oscAWt, static_cast<float>(a)); repaint(); });
            }

            // RIGHT SIDE: 12 Machined 6-Operator FM Parameter Knobs (2 Rows x 6 Knobs!)
            const float kw = 0.086f, kh = 0.285f;
            addCtrl(ParamID::oscAWarpAmt,  "FM INDEX",  St::KnobMoogSkirt, dxMint, 0.456f + 0 * kw, 0.215f, kw, kh);
            addCtrl(ParamID::fltDrive,     "OP6 FDBK",  St::KnobMoogSkirt, dxLav,  0.456f + 1 * kw, 0.215f, kw, kh);
            addCtrl(ParamID::oscAWtPos,    "MOD RATIO", St::KnobMoogSkirt, dxMint, 0.456f + 2 * kw, 0.215f, kw, kh);
            addCtrl(ParamID::oscBWtPos,    "TINE RAT",  St::KnobMoogSkirt, gold,   0.456f + 3 * kw, 0.215f, kw, kh);
            addCtrl(ParamID::oscABlend,    "TINE LVL",  St::KnobMoogSkirt, gold,   0.456f + 4 * kw, 0.215f, kw, kh);
            addCtrl(ParamID::oscBWarpAmt,  "BELL SHFT", St::KnobMoogSkirt, dxLav,  0.456f + 5 * kw, 0.215f, kw, kh);

            addCtrl(ParamID::oscADetune,   "OP DETUNE", St::KnobMoogSkirt, dxMint, 0.456f + 0 * kw, 0.525f, kw, kh);
            addCtrl(ParamID::modAmt(2),    "VEL->FM",   St::KnobMoogSkirt, gold,   0.456f + 1 * kw, 0.525f, kw, kh);
            addCtrl(ParamID::envDecay(2),  "TINE DEC",  St::KnobMoogSkirt, dxLav,  0.456f + 2 * kw, 0.525f, kw, kh);
            addCtrl(ParamID::envAttack(1), "AMP ATK",   St::KnobMoogSkirt, cream,  0.456f + 3 * kw, 0.525f, kw, kh);
            addCtrl(ParamID::envRelease(1),"AMP REL",   St::KnobMoogSkirt, cream,  0.456f + 4 * kw, 0.525f, kw, kh);
            addCtrl(ParamID::fltCutoff,    "DAC TONE",  St::KnobMoogSkirt, dxMint, 0.456f + 5 * kw, 0.525f, kw, kh);

            // BOTTOM DX7 MEMBRANE VOICE SNAP & STUDIO FX STRIP!
            addSwitch("EP1 TINE", Sw::ChicletRoland, dxDark, dxMint, 0.020f, 0.870f, 0.125f, 0.095f,
                [this]() { return static_cast<int>(std::round(getParamRaw(ParamID::oscAWt))) == 1 && getParamRaw(ParamID::oscBWtPos) > 0.85f; },
                [this]() {
                    setParamRaw(ParamID::oscAWt, 1.0f); setParamRaw(ParamID::oscAWtPos, 0.18f);
                    setParamRaw(ParamID::oscBWtPos, 0.96f); setParamRaw(ParamID::oscAWarpAmt, 0.46f);
                    setParamRaw(ParamID::oscABlend, 0.62f); setParamRaw(ParamID::oscBWarpAmt, 0.0f);
                    setParamRaw(ParamID::fltDrive, 0.22f); setParamRaw(ParamID::envDecay(2), 0.34f);
                    setParamRaw(ParamID::envAttack(1), 0.002f); setParamRaw(ParamID::envDecay(1), 2.4f);
                    setParamRaw(ParamID::envSustain(1), 0.12f); setParamRaw(ParamID::envRelease(1), 0.62f);
                    repaint();
                });
            addSwitch("TUBULAR", Sw::ChicletRoland, dxDark, dxLav, 0.152f, 0.870f, 0.125f, 0.095f,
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
            addSwitch("SLAP BASS", Sw::ChicletRoland, dxDark, gold, 0.284f, 0.870f, 0.125f, 0.095f,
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
            addSwitch("FM BRASS", Sw::ChicletRoland, dxDark, crimson, 0.416f, 0.870f, 0.125f, 0.095f,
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
            addSwitch("CHORUS", Sw::ChicletRoland, dxDark, dxMint, 0.576f, 0.870f, 0.126f, 0.095f,
                [this]() { return getParamRaw(ParamID::fxChorusOn) >= 0.5f; },
                [this]() { setParamRaw(ParamID::fxChorusOn, getParamRaw(ParamID::fxChorusOn) < 0.5f ? 1.0f : 0.0f); });
            addSwitch("FDN HALL", Sw::ChicletRoland, dxDark, dxLav, 0.708f, 0.870f, 0.128f, 0.095f,
                [this]() { return getParamRaw(ParamID::fxReverbOn) >= 0.5f; },
                [this]() { setParamRaw(ParamID::fxReverbOn, getParamRaw(ParamID::fxReverbOn) < 0.5f ? 1.0f : 0.0f); });
            addSwitch("SHIMMER", Sw::ChicletRoland, dxDark, gold, 0.842f, 0.870f, 0.138f, 0.095f,
                [this]() { return getParamRaw(ParamID::fxShimmerOn) >= 0.5f; },
                [this]() { setParamRaw(ParamID::fxShimmerOn, getParamRaw(ParamID::fxShimmerOn) < 0.5f ? 1.0f : 0.0f); });
            break;
        }

        case Model_ClavierII: // Synclavier II — American Walnut & Iconic Glowing Crimson-Red ORK Pushbutton Console!
        {
            const juce::Colour nedRed(0xFF8C1717);
            const juce::Colour nedLed(0xFFFF3838);
            const juce::Colour nedAmb(0xFFFF9A38);
            const juce::Colour nedDark(0xFF1F2026);

            // LEFT BOTTOM (below 24-Harmonic LED Monitor): 8 Iconic Illuminated Red ORK Harmonic Bank Buttons!
            static const char* kBankLbls[8] = {
                "1: GONG",  "2: GLASS", "3: BRASS", "4: FLUTE",
                "5: ORGAN", "6: CHOIR", "7: STRGS", "8: 24H AI"
            };
            for (int b = 0; b < 8; ++b)
            {
                int row = b / 4, col = b % 4;
                addSwitch(kBankLbls[b], Sw::ChicletRoland, nedRed, nedLed,
                    0.022f + static_cast<float>(col) * 0.104f,
                    0.575f + static_cast<float>(row) * 0.125f,
                    0.099f, 0.112f,
                    [this, b]() { return static_cast<int>(std::round(getParamRaw(ParamID::oscAWt))) == b; },
                    [this, b]() { setParamRaw(ParamID::oscAWt, static_cast<float>(b)); repaint(); });
            }

            // RIGHT SIDE: 12 Machined Silver-Cap Synclavier Partial Timbre, FM & Harmonic Envelope Knobs (2 Rows x 6!)
            const float kw = 0.086f, kh = 0.285f;
            addCtrl(ParamID::oscAWarpAmt,  "FM INDEX",  St::KnobMoogSkirt, nedLed, 0.456f + 0 * kw, 0.215f, kw, kh);
            addCtrl(ParamID::oscBWtPos,    "FM RATIO",  St::KnobMoogSkirt, nedAmb, 0.456f + 1 * kw, 0.215f, kw, kh);
            addCtrl(ParamID::oscBWarpAmt,  "FM FINE",   St::KnobMoogSkirt, nedAmb, 0.456f + 2 * kw, 0.215f, kw, kh);
            addCtrl(ParamID::oscAWtPos,    "24H MORPH", St::KnobMoogSkirt, nedLed, 0.456f + 3 * kw, 0.215f, kw, kh);
            addCtrl(ParamID::oscABlend,    "PART 3-4",  St::KnobMoogSkirt, cream,  0.456f + 4 * kw, 0.215f, kw, kh);
            addCtrl(ParamID::oscBSemi,     "P3-4 SEMI", St::KnobMoogSkirt, gold,   0.456f + 5 * kw, 0.215f, kw, kh);

            addCtrl(ParamID::oscADetune,   "STEREO DT", St::KnobMoogSkirt, cream,  0.456f + 0 * kw, 0.525f, kw, kh);
            addCtrl(ParamID::envAttack(2), "HE ATK",    St::KnobMoogSkirt, nedAmb, 0.456f + 1 * kw, 0.525f, kw, kh);
            addCtrl(ParamID::envDecay(2),  "HE DEC",    St::KnobMoogSkirt, nedLed, 0.456f + 2 * kw, 0.525f, kw, kh);
            addCtrl(ParamID::envAttack(1), "VE ATK",    St::KnobMoogSkirt, cream,  0.456f + 3 * kw, 0.525f, kw, kh);
            addCtrl(ParamID::envRelease(1),"VE REL",    St::KnobMoogSkirt, cream,  0.456f + 4 * kw, 0.525f, kw, kh);
            addCtrl(ParamID::fltDrive,     "AIR SHEEN", St::KnobMoogSkirt, nedLed, 0.456f + 5 * kw, 0.525f, kw, kh);

            // BOTTOM SYNCLAVIER II ILLUMINATED ORK VOICE SNAP & STUDIO FX STRIP!
            addSwitch("BEAT GONG", Sw::ChicletRoland, nedDark, nedLed, 0.020f, 0.870f, 0.125f, 0.095f,
                [this]() { return static_cast<int>(std::round(getParamRaw(ParamID::oscAWt))) == 0; },
                [this]() {
                    setParamRaw(ParamID::oscAWt, 0.0f); setParamRaw(ParamID::oscAWtPos, 0.80f);
                    setParamRaw(ParamID::oscAWarpAmt, 0.68f); setParamRaw(ParamID::oscBWtPos, 0.30f); // 1.414 irrational!
                    setParamRaw(ParamID::oscBWarpAmt, 0.08f); setParamRaw(ParamID::oscABlend, 0.64f);
                    setParamRaw(ParamID::oscBSemi, 7.0f); setParamRaw(ParamID::fltCutoff, 9200.0f); setParamRaw(ParamID::fltDrive, 0.25f);
                    setParamRaw(ParamID::envAttack(1), 0.004f); setParamRaw(ParamID::envDecay(1), 3.6f);
                    setParamRaw(ParamID::envSustain(1), 0.06f); setParamRaw(ParamID::envRelease(1), 2.4f);
                    setParamRaw(ParamID::envDecay(2), 1.15f); setParamRaw(ParamID::envSustain(2), 0.10f);
                    repaint();
                });
            addSwitch("GLASS HARP", Sw::ChicletRoland, nedDark, nedAmb, 0.152f, 0.870f, 0.125f, 0.095f,
                [this]() { return static_cast<int>(std::round(getParamRaw(ParamID::oscAWt))) == 1; },
                [this]() {
                    setParamRaw(ParamID::oscAWt, 1.0f); setParamRaw(ParamID::oscAWtPos, 0.62f);
                    setParamRaw(ParamID::oscAWarpAmt, 0.36f); setParamRaw(ParamID::oscBWtPos, 0.58f); // 2.756 glassy!
                    setParamRaw(ParamID::oscBWarpAmt, 0.04f); setParamRaw(ParamID::oscABlend, 0.52f);
                    setParamRaw(ParamID::oscBSemi, 12.0f); setParamRaw(ParamID::fltCutoff, 9800.0f); setParamRaw(ParamID::fltDrive, 0.22f);
                    setParamRaw(ParamID::envAttack(1), 0.008f); setParamRaw(ParamID::envDecay(1), 2.2f);
                    setParamRaw(ParamID::envSustain(1), 0.36f); setParamRaw(ParamID::envRelease(1), 1.25f);
                    setParamRaw(ParamID::envDecay(2), 0.68f);
                    repaint();
                });
            addSwitch("80s BRASS", Sw::ChicletRoland, nedDark, gold, 0.284f, 0.870f, 0.125f, 0.095f,
                [this]() { return static_cast<int>(std::round(getParamRaw(ParamID::oscAWt))) == 2; },
                [this]() {
                    setParamRaw(ParamID::oscAWt, 2.0f); setParamRaw(ParamID::oscAWtPos, 0.78f);
                    setParamRaw(ParamID::oscAWarpAmt, 0.44f); setParamRaw(ParamID::oscBWtPos, 0.15f); // 1.00 harmonic!
                    setParamRaw(ParamID::oscBWarpAmt, 0.01f); setParamRaw(ParamID::oscABlend, 0.58f);
                    setParamRaw(ParamID::oscBSemi, 0.0f); setParamRaw(ParamID::fltCutoff, 7200.0f); setParamRaw(ParamID::fltDrive, 0.24f);
                    setParamRaw(ParamID::envAttack(1), 0.045f); setParamRaw(ParamID::envDecay(1), 0.85f);
                    setParamRaw(ParamID::envSustain(1), 0.82f); setParamRaw(ParamID::envRelease(1), 0.52f);
                    setParamRaw(ParamID::envAttack(2), 0.08f); setParamRaw(ParamID::envDecay(2), 0.65f);
                    repaint();
                });
            addSwitch("CATHEDRAL", Sw::ChicletRoland, nedDark, sky, 0.416f, 0.870f, 0.125f, 0.095f,
                [this]() { return static_cast<int>(std::round(getParamRaw(ParamID::oscAWt))) == 4 || static_cast<int>(std::round(getParamRaw(ParamID::oscAWt))) == 5; },
                [this]() {
                    setParamRaw(ParamID::oscAWt, 5.0f); setParamRaw(ParamID::oscAWtPos, 0.68f);
                    setParamRaw(ParamID::oscAWarpAmt, 0.20f); setParamRaw(ParamID::oscBWtPos, 0.43f); // 2.00 harmonic!
                    setParamRaw(ParamID::oscBWarpAmt, 0.02f); setParamRaw(ParamID::oscABlend, 0.62f);
                    setParamRaw(ParamID::oscBSemi, 12.0f); setParamRaw(ParamID::fltCutoff, 6800.0f); setParamRaw(ParamID::fltDrive, 0.16f);
                    setParamRaw(ParamID::envAttack(1), 0.35f); setParamRaw(ParamID::envDecay(1), 1.4f);
                    setParamRaw(ParamID::envSustain(1), 0.86f); setParamRaw(ParamID::envRelease(1), 1.65f);
                    repaint();
                });
            addSwitch("CHORUS", Sw::ChicletRoland, nedDark, nedAmb, 0.576f, 0.870f, 0.126f, 0.095f,
                [this]() { return getParamRaw(ParamID::fxChorusOn) >= 0.5f; },
                [this]() { setParamRaw(ParamID::fxChorusOn, getParamRaw(ParamID::fxChorusOn) < 0.5f ? 1.0f : 0.0f); });
            addSwitch("FDN HALL", Sw::ChicletRoland, nedDark, nedLed, 0.708f, 0.870f, 0.128f, 0.095f,
                [this]() { return getParamRaw(ParamID::fxReverbOn) >= 0.5f; },
                [this]() { setParamRaw(ParamID::fxReverbOn, getParamRaw(ParamID::fxReverbOn) < 0.5f ? 1.0f : 0.0f); });
            addSwitch("SHIMMER", Sw::ChicletRoland, nedDark, gold, 0.842f, 0.870f, 0.138f, 0.095f,
                [this]() { return getParamRaw(ParamID::fxShimmerOn) >= 0.5f; },
                [this]() { setParamRaw(ParamID::fxShimmerOn, getParamRaw(ParamID::fxShimmerOn) < 0.5f ? 1.0f : 0.0f); });
            break;
        }

        case Model_Hexa6: // Korg Polysix (1981) — Dark Walnut Cheeks, Matte Blue-Black Korg Panel, Ice-Cyan Silkscreen & Red LEDs!
        {
            const juce::Colour kCyan(0xFF52C4F2);
            const juce::Colour kRed(0xFFFF3838);
            const juce::Colour kBtn(0xFF202530);
            const juce::Colour kBtnFx(0xFF262D3B);

            const float kw = 0.072f, kh = 0.282f;
            const float r1y = 0.215f, r2y = 0.525f;

            // Section 1: VCO & SUB OSC (6 Korg Pointed Knobs — 2x3!)
            addCtrl(ParamID::oscAOct,      "OCTAVE",   St::KnobKorgPointed, kCyan, 0.022f + 0 * kw, r1y, kw, kh);
            addCtrl(ParamID::oscAWtPos,    "WAVE/PW",  St::KnobKorgPointed, kCyan, 0.022f + 1 * kw, r1y, kw, kh);
            addCtrl(ParamID::subLevel,     "SUB LVL",  St::KnobKorgPointed, kCyan, 0.022f + 2 * kw, r1y, kw, kh);
            addCtrl(ParamID::oscAWarpAmt,  "PWM DPTH", St::KnobKorgPointed, kCyan, 0.022f + 0 * kw, r2y, kw, kh);
            addCtrl(ParamID::lfoRate(2),   "PWM SPD",  St::KnobKorgPointed, kCyan, 0.022f + 1 * kw, r2y, kw, kh);
            addCtrl(ParamID::vintageDrift, "DRIFT",    St::KnobKorgPointed, cream, 0.022f + 2 * kw, r2y, kw, kh);

            // Section 2: SSM2044 24dB VCF (6 Korg Pointed Knobs — 2x3!)
            addCtrl(ParamID::fltCutoff,    "CUTOFF",   St::KnobKorgPointed, kRed,  0.258f + 0 * kw, r1y, kw, kh);
            addCtrl(ParamID::fltRes,       "RESON",    St::KnobKorgPointed, kRed,  0.258f + 1 * kw, r1y, kw, kh);
            addCtrl(ParamID::modAmt(1),    "EG INT",   St::KnobKorgPointed, kRed,  0.258f + 2 * kw, r1y, kw, kh);
            addCtrl(ParamID::fltKeytrack,  "KBD TRK",  St::KnobKorgPointed, kCyan, 0.258f + 0 * kw, r2y, kw, kh);
            addCtrl(ParamID::fltDrive,     "OTA DRV",  St::KnobKorgPointed, gold,  0.258f + 1 * kw, r2y, kw, kh);
            addCtrl(ParamID::modAmt(2),    "MG DPTH",  St::KnobKorgPointed, cream, 0.258f + 2 * kw, r2y, kw, kh);

            // Section 3: SSM2056 EG & MG (6 Korg Pointed Knobs — 2x3!)
            addCtrl(ParamID::envAttack(1),  "ATTACK",  St::KnobKorgPointed, cream, 0.494f + 0 * kw, r1y, kw, kh);
            addCtrl(ParamID::envDecay(1),   "DECAY",   St::KnobKorgPointed, cream, 0.494f + 1 * kw, r1y, kw, kh);
            addCtrl(ParamID::envSustain(1), "SUSTAIN", St::KnobKorgPointed, cream, 0.494f + 2 * kw, r1y, kw, kh);
            addCtrl(ParamID::envRelease(1), "RELEASE", St::KnobKorgPointed, cream, 0.494f + 0 * kw, r2y, kw, kh);
            addCtrl(ParamID::lfoRate(1),    "MG FREQ", St::KnobKorgPointed, kCyan, 0.494f + 1 * kw, r2y, kw, kh);
            addCtrl(ParamID::glideTime,     "GLIDE",   St::KnobKorgPointed, cream, 0.494f + 2 * kw, r2y, kw, kh);

            // Section 4: MN3004 BBD EFFECTS (2 Knobs + 4 Iconic Illuminated Square Korg Mode Buttons!)
            addCtrl(ParamID::oscBWtPos,    "FX SPEED", St::KnobKorgPointed, kCyan, 0.752f, r1y, 0.095f, kh);
            addCtrl(ParamID::oscBBlend,    "FX DEPTH", St::KnobKorgPointed, kRed,  0.862f, r1y, 0.095f, kh);

            static const char* kBbdModes[4] = { "FX OFF", "CHORUS", "PHASER", "ENSEMBLE" };
            for (int m = 0; m < 4; ++m)
            {
                int row = m / 2, col = m % 2;
                addSwitch(kBbdModes[m], Sw::ChicletRoland, kBtnFx, (m == 3 ? kRed : kCyan),
                    0.742f + static_cast<float>(col) * 0.118f,
                    0.545f + static_cast<float>(row) * 0.132f,
                    0.112f, 0.116f,
                    [this, m]() { return static_cast<int>(std::round(getParamRaw(ParamID::oscBWt))) == m; },
                    [this, m]() { setParamRaw(ParamID::oscBWt, static_cast<float>(m)); repaint(); });
            }

            // BOTTOM ICONIC KORG POLYSIX KEY-ASSIGN, SUB-OCT, CHORD MEMORY & ARPEGGIATOR SWITCH RAIL!
            const float bw = 0.114f, bgap = 0.0074f, bx0 = 0.018f, by = 0.870f, bh = 0.095f;
            addSwitch("SUB -1 OCT", Sw::ChicletRoland, kBtn, kCyan, bx0 + 0 * (bw + bgap), by, bw, bh,
                [this]() { return getParamRaw(ParamID::subOn) >= 0.5f && static_cast<int>(std::round(getParamRaw(ParamID::subOct))) == -1; },
                [this]() { setParamRaw(ParamID::subOn, 1.0f); setParamRaw(ParamID::subOct, -1.0f); });
            addSwitch("SUB -2 OCT", Sw::ChicletRoland, kBtn, kCyan, bx0 + 1 * (bw + bgap), by, bw, bh,
                [this]() { return getParamRaw(ParamID::subOn) >= 0.5f && static_cast<int>(std::round(getParamRaw(ParamID::subOct))) <= -2; },
                [this]() { setParamRaw(ParamID::subOn, 1.0f); setParamRaw(ParamID::subOct, -2.0f); });
            addSwitch("POLY 6V", Sw::ChicletRoland, kBtn, kRed, bx0 + 2 * (bw + bgap), by, bw, bh,
                [this]() { return static_cast<int>(std::round(getParamRaw(ParamID::polyMode))) == 0; },
                [this]() { setParamRaw(ParamID::polyMode, 0.0f); });
            addSwitch("UNISON", Sw::ChicletRoland, kBtn, kRed, bx0 + 3 * (bw + bgap), by, bw, bh,
                [this]() { return static_cast<int>(std::round(getParamRaw(ParamID::polyMode))) == 1; },
                [this]() { setParamRaw(ParamID::polyMode, 1.0f); });
            addSwitch("CHORD MEM", Sw::ChicletRoland, kBtn, gold, bx0 + 4 * (bw + bgap), by, bw, bh,
                [this]() { return static_cast<int>(std::round(getParamRaw(ParamID::chordMode))) > 0; },
                [this]() {
                    int cm = static_cast<int>(std::round(getParamRaw(ParamID::chordMode)));
                    setParamRaw(ParamID::chordMode, cm == 0 ? 4.0f : 0.0f); // Classic Polysix Min7 Chord Memory toggle!
                });
            addSwitch("ARP ON", Sw::ChicletRoland, kBtn, kRed, bx0 + 5 * (bw + bgap), by, bw, bh,
                [this]() { return getParamRaw(ParamID::arpOn) >= 0.5f; },
                [this]() { setParamRaw(ParamID::arpOn, getParamRaw(ParamID::arpOn) < 0.5f ? 1.0f : 0.0f); });
            addSwitch("ENSEMBLE", Sw::ChicletRoland, kBtn, kRed, bx0 + 6 * (bw + bgap), by, bw, bh,
                [this]() { return static_cast<int>(std::round(getParamRaw(ParamID::oscBWt))) == 3; },
                [this]() {
                    int cur = static_cast<int>(std::round(getParamRaw(ParamID::oscBWt)));
                    setParamRaw(ParamID::oscBWt, cur == 3 ? 0.0f : 3.0f);
                });
            addSwitch("FDN HALL", Sw::ChicletRoland, kBtn, kCyan, bx0 + 7 * (bw + bgap), by, bw, bh,
                [this]() { return getParamRaw(ParamID::fxReverbOn) >= 0.5f; },
                [this]() { setParamRaw(ParamID::fxReverbOn, getParamRaw(ParamID::fxReverbOn) < 0.5f ? 1.0f : 0.0f); });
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

    // Dim unlit "88" segments behind active glow
    g.setFont(juce::FontOptions(box.getHeight() * 0.72f, juce::Font::bold));
    g.setColour(ledCol.withAlpha(0.10f));
    g.drawText("88", box, juce::Justification::centred);

    // Glowing lit LED digits!
    g.setColour(ledCol.withAlpha(0.32f));
    g.drawText(digits, box.translated(0.0f, 0.8f), juce::Justification::centred);
    g.setColour(ledCol.brighter(0.25f));
    g.drawText(digits, box, juce::Justification::centred);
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

            // Machined Chrome 3.5mm Hex Nut + Washer + Deep Socket Hole!
            juce::Path hex;
            const float hr = 8.4f;
            for (int k = 0; k < 6; ++k)
            {
                float a = static_cast<float>(k) * (juce::MathConstants<float>::twoPi / 6.0f);
                float px = cx + std::cos(a) * hr, py = cy + std::sin(a) * hr;
                if (k == 0) hex.startNewSubPath(px, py); else hex.lineTo(px, py);
            }
            hex.closeSubPath();
            g.setColour(juce::Colours::black.withAlpha(0.65f));
            g.fillEllipse(cx - hr + 1.2f, cy - hr + 2.0f, hr * 2.0f, hr * 2.0f);
            juce::ColourGradient nutG(juce::Colour(0xFFE2E7EE), cx - hr, cy - hr, juce::Colour(0xFF5D6570), cx + hr, cy + hr, false);
            g.setGradientFill(nutG);
            g.fillPath(hex);
            g.setColour(juce::Colour(0xFF3A4049));
            g.strokePath(hex, juce::PathStrokeType(0.9f));
            g.setColour(juce::Colour(0xFF050608));
            g.fillEllipse(cx - 4.0f, cy - 4.0f, 8.0f, 8.0f);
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
    // Authentic Roland TB-303 recessed charcoal micro-keyboard bay with silver-beige 3D rubberized keys & red dome LEDs!
    g.setColour(juce::Colour(0xFF1D2026));
    g.fillRoundedRectangle(strip, 4.0f);
    g.setColour(juce::Colour(0xFF5D6472));
    g.drawRoundedRectangle(strip, 4.0f, 1.3f);

    static const char* k303Notes[16] = {
        "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B", "C2", "ACC", "SLD", "RST"
    };
    static const bool k303Sharp[16] = {
        false, true, false, true, false, false, true, false, true, false, true, false, false, false, false, false
    };

    auto inner = strip.reduced(8.0f, 5.0f);
    float sw = inner.getWidth() / 16.0f;
    auto steps = engine.getArpEngine().getSteps();

    for (int i = 0; i < 16; ++i)
    {
        auto slot = juce::Rectangle<float>(inner.getX() + static_cast<float>(i) * sw, inner.getY(), sw, inner.getHeight()).reduced(2.2f, 0.5f);
        auto st = steps[static_cast<size_t>(i)];

        // Top LED housing strip above each micro-key (just like a real TB-303!)
        auto ledZone = slot.removeFromTop(20.0f);
        drawHardwareDomeLed(g, ledZone.getCentreX(), ledZone.getCentreY(), 3.8f,
                            st.accent ? juce::Colour(0xFFFFA826) : juce::Colour(0xFFFF3020), st.active);

        // Tactile 3D Molded TB-303 Micro-Key (ivory-silver for natural notes, anodized charcoal for sharps, amber-accent for ACC/SLD!)
        auto keyRect = slot.reduced(0.5f, 1.5f);
        g.setColour(juce::Colours::black.withAlpha(0.60f));
        g.fillRoundedRectangle(keyRect.translated(1.0f, 2.5f), 3.0f);

        juce::Colour kTop = k303Sharp[i] ? juce::Colour(0xFF3E444F)
                          : (i >= 13 ? juce::Colour(0xFF7B8392) : juce::Colour(0xFFDDE2EA));
        juce::Colour kBot = k303Sharp[i] ? juce::Colour(0xFF1F232A)
                          : (i >= 13 ? juce::Colour(0xFF4F5663) : juce::Colour(0xFFAAB2BE));
        if (st.accent) { kTop = kTop.interpolatedWith(juce::Colour(0xFFFF9840), 0.35f); }

        juce::ColourGradient keyG(kTop, keyRect.getTopLeft(), kBot, keyRect.getBottomLeft(), false);
        g.setGradientFill(keyG);
        g.fillRoundedRectangle(keyRect, 3.0f);

        // Crisp 3D top specular bevel & bottom tactile lip
        g.setColour(juce::Colours::white.withAlpha(k303Sharp[i] ? 0.25f : 0.72f));
        g.drawHorizontalLine(static_cast<int>(keyRect.getY()) + 1, keyRect.getX() + 2.0f, keyRect.getRight() - 2.0f);
        g.setColour(st.accent ? juce::Colour(0xFFFF7A1F) : juce::Colours::black.withAlpha(0.58f));
        g.drawRoundedRectangle(keyRect, 3.0f, st.accent ? 1.5f : 1.0f);

        // Silkscreen note name + step number
        juce::Colour keyInk = k303Sharp[i] ? juce::Colour(0xFFE8EEF5) : juce::Colour(0xFF1A1D24);
        g.setColour(keyInk);
        g.setFont(juce::FontOptions(9.5f, juce::Font::bold));
        g.drawText(k303Notes[i], keyRect.removeFromTop(keyRect.getHeight() * 0.56f), juce::Justification::centred);
        g.setColour(keyInk.withAlpha(0.65f));
        g.setFont(juce::FontOptions(7.6f, juce::Font::bold));
        g.drawText(juce::String(i + 1), keyRect, juce::Justification::centred);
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

    // Realistic 4-Corner Countersunk Philips Machine Screws
    auto drawScrew = [&](float sx, float sy)
    {
        g.setColour(juce::Colour(0xFF0A0C0F));
        g.fillEllipse(sx - 5.2f, sy - 5.2f, 10.4f, 10.4f);
        juce::ColourGradient sg(juce::Colour(0xFFBDC5D0), sx - 4.0f, sy - 4.0f, juce::Colour(0xFF3E444E), sx + 4.0f, sy + 4.0f, false);
        g.setGradientFill(sg);
        g.fillEllipse(sx - 4.4f, sy - 4.4f, 8.8f, 8.8f);
        g.setColour(juce::Colour(0xFF15181E));
        g.drawLine(sx - 2.6f, sy - 2.2f, sx + 2.6f, sy + 2.2f, 1.3f);
        g.drawLine(sx + 2.2f, sy - 2.6f, sx - 2.2f, sy + 2.6f, 1.1f);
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
        ribbonStrip->setBounds(static_cast<int>(0.018f * w), static_cast<int>(0.790f * h),
                               static_cast<int>(0.964f * w), static_cast<int>(0.172f * h));
    }
    if (currentModel == Model_Acidline303)
        acidStripBounds = { 0.03f * w, 0.74f * h, 0.94f * w, 0.225f * h };
    if (currentModel == Model_Vektor7)
        dx7LcdBounds = { 0.024f * w, 0.205f * h, 0.408f * w, 0.352f * h };
    if (currentModel == Model_ClavierII)
        clavierMonBounds = { 0.024f * w, 0.205f * h, 0.408f * w, 0.352f * h };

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

} // namespace larus
