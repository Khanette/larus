#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include "SynthwaveLookAndFeel.h"
#include "../DSP/WavetableBank.h"
#include "../DSP/WavetableOscillator.h"
#include "../DSP/GranularSampler.h"
#include "../DSP/Modulation.h"
#include "../DSP/CustomLfoCurve.h"
#include "../DSP/LarusSynthEngine.h"
#include <array>
#include <cmath>
#include <functional>

namespace larus
{

static inline void drawScreenGrid(juce::Graphics& g, juce::Rectangle<float> b, juce::Colour accent, bool is3D)
{
    if (!is3D)
    {
        g.setColour(LarusColors::borderGlow.withAlpha(0.22f));
        for (int i = 1; i < 4; ++i)
            g.drawHorizontalLine(static_cast<int>(b.getY() + b.getHeight() * (static_cast<float>(i) / 4.0f)), b.getX() + 4.0f, b.getRight() - 4.0f);
        for (int i = 1; i < 6; ++i)
            g.drawVerticalLine(static_cast<int>(b.getX() + b.getWidth() * (static_cast<float>(i) / 6.0f)), b.getY() + 4.0f, b.getBottom() - 4.0f);
    }
    else
    {
        float horizonY = b.getY() + b.getHeight() * 0.42f;
        float vpX = b.getCentreX();
        g.setColour(accent.withAlpha(0.16f));
        for (int i = -4; i <= 4; ++i)
        {
            float bx = vpX + static_cast<float>(i) * (b.getWidth() * 0.18f);
            g.drawLine(vpX + static_cast<float>(i) * 8.0f, horizonY, bx, b.getBottom() - 2.0f, 0.9f);
        }
        for (int r = 1; r <= 4; ++r)
        {
            float t = static_cast<float>(r) / 4.0f;
            float gy = horizonY + (b.getBottom() - 3.0f - horizonY) * (t * t);
            g.drawHorizontalLine(static_cast<int>(gy), b.getX() + 3.0f, b.getRight() - 3.0f);
        }
    }
}

// Multi-Engine Synthwave Display (6 Engines + Drag-and-Drop WAV Loader for Granular!)
class WavetableDisplay : public juce::Component,
                         public juce::FileDragAndDropTarget
{
public:
    WavetableDisplay(const WavetableBank& bankRef, const GranularSampleBank& granRef, int oscIndexIn, juce::Colour accentCol)
        : bank(bankRef), granBank(granRef), oscIndex(oscIndexIn), accent(accentCol)
    {
        setOpaque(true);
    }

    void setOnFileDropped(std::function<void(const juce::File&)> cb) { onFileDropped = std::move(cb); }

    bool isInterestedInFileDrag(const juce::StringArray& files) override
    {
        for (const auto& f : files)
        {
            auto low = f.toLowerCase();
            if (low.endsWith(".wav") || low.endsWith(".aiff") || low.endsWith(".mp3") || low.endsWith(".flac") || low.endsWith(".ogg"))
                return true;
        }
        return false;
    }
    void fileDragEnter(const juce::StringArray&, int, int) override { fileHover = true; repaint(); }
    void fileDragExit(const juce::StringArray&) override { fileHover = false; repaint(); }
    void filesDropped(const juce::StringArray& files, int, int) override
    {
        fileHover = false;
        if (!files.isEmpty() && onFileDropped)
            onFileDropped(juce::File(files[0]));
        repaint();
    }

    void setState(int engIdx, int wtIdx, float wtPos01, int warpModeVal, float warpAmtVal)
    {
        if (engine != engIdx || tableIdx != wtIdx || std::abs(pos - wtPos01) > 0.002f ||
            warpMode != warpModeVal || std::abs(warpAmt - warpAmtVal) > 0.002f)
        {
            engine = engIdx;
            tableIdx = wtIdx;
            pos = wtPos01;
            warpMode = warpModeVal;
            warpAmt = warpAmtVal;
            repaint();
        }
    }

    void paint(juce::Graphics& g) override
    {
        g.fillAll(LarusColors::bgCard);
        bool is3D = SynthwaveLookAndFeel::is3DActive(*this);
        auto b = getLocalBounds().toFloat().reduced(1.0f);
        accent = (oscIndex == 0) ? LarusColors::cyan : LarusColors::magenta;

        juce::ColourGradient bg(LarusColors::bgInset.brighter(0.05f), b.getTopLeft(),
                                LarusColors::bgInset.darker(0.35f), b.getBottomLeft(), false);
        g.setGradientFill(bg);
        g.fillRoundedRectangle(b, LarusColors::isMatrixStyle ? 3.0f : 7.0f);
        drawScreenGrid(g, b, accent, is3D);

        const int numPts = 96;

        if (engine == Engine_Granular)
        {
            const auto& sample = granBank.getSample(oscIndex);
            if (sample.isValid())
            {
                float w = b.getWidth() - 10.0f;
                float midY = b.getCentreY();
                float ampH = b.getHeight() * 0.40f;
                const size_t sz = sample.left.size();

                juce::Path upper, lower;
                for (int i = 0; i < numPts; ++i)
                {
                    float frac = static_cast<float>(i) / static_cast<float>(numPts - 1);
                    size_t idx = std::min(sz - 1, static_cast<size_t>(frac * static_cast<float>(sz - 1)));
                    float v = std::abs(sample.left[idx]);
                    float px = b.getX() + 5.0f + frac * w;
                    if (i == 0) { upper.startNewSubPath(px, midY - v * ampH); lower.startNewSubPath(px, midY + v * ampH); }
                    else        { upper.lineTo(px, midY - v * ampH);          lower.lineTo(px, midY + v * ampH); }
                }
                g.setColour(accent.withAlpha(0.55f));
                g.strokePath(upper, juce::PathStrokeType(1.4f));
                g.strokePath(lower, juce::PathStrokeType(1.4f));

                // Glowing active grain scan head
                float gx = b.getX() + 5.0f + pos * w;
                float gw = 8.0f + (1.0f - warpAmt) * 24.0f;
                g.setColour(LarusColors::lime.withAlpha(0.22f));
                g.fillRect(gx - gw * 0.5f, b.getY() + 3.0f, gw, b.getHeight() - 6.0f);
                g.setColour(LarusColors::lime);
                g.drawVerticalLine(static_cast<int>(gx), b.getY() + 3.0f, b.getBottom() - 3.0f);

                g.setColour(LarusColors::textDim);
                g.setFont(juce::FontOptions(9.0f, juce::Font::bold));
                g.drawText(sample.name + " (Drop WAV)", b.reduced(6.0f, 3.0f), juce::Justification::bottomLeft);
            }
        }
        else if (engine == Engine_Wavetable)
        {
            const auto& wt = bank.getTable(tableIdx);
            const int numSlices = 10;
            for (int s = numSlices - 1; s >= 0; --s)
            {
                float sliceFrac = static_cast<float>(s) / static_cast<float>(numSlices - 1);
                float xOffset = sliceFrac * 18.0f;
                float yOffset = -sliceFrac * 16.0f + 9.0f;
                float scaleW = b.getWidth() - 28.0f;
                float baseX = b.getX() + 7.0f + xOffset;
                float midY = b.getCentreY() + yOffset;
                float ampH = b.getHeight() * 0.27f;

                juce::Path p;
                for (int i = 0; i < numPts; ++i)
                {
                    float ph = static_cast<float>(i) / static_cast<float>(numPts - 1);
                    float wph = WavetableOscillator::applyWarp(ph, warpMode, warpAmt, std::sin(6.28318f * ph));
                    float v = wt.sample(wph, sliceFrac);
                    float px = baseX + ph * scaleW;
                    float py = midY - v * ampH;
                    if (i == 0) p.startNewSubPath(px, py);
                    else p.lineTo(px, py);
                }
                float distToActive = std::abs(sliceFrac - pos);
                float alpha = juce::jlimit(0.10f, 0.45f, 0.38f - distToActive * 0.35f);
                g.setColour(accent.withAlpha(alpha));
                g.strokePath(p, juce::PathStrokeType(1.0f));
            }

            float xOffset = pos * 18.0f;
            float yOffset = -pos * 16.0f + 9.0f;
            float scaleW = b.getWidth() - 28.0f;
            float baseX = b.getX() + 7.0f + xOffset;
            float midY = b.getCentreY() + yOffset;
            float ampH = b.getHeight() * 0.30f;

            juce::Path activePath;
            for (int i = 0; i < numPts; ++i)
            {
                float ph = static_cast<float>(i) / static_cast<float>(numPts - 1);
                float wph = WavetableOscillator::applyWarp(ph, warpMode, warpAmt, std::sin(6.28318f * ph));
                float v = wt.sample(wph, pos);
                float px = baseX + ph * scaleW;
                float py = midY - v * ampH;
                if (i == 0) activePath.startNewSubPath(px, py);
                else activePath.lineTo(px, py);
            }
            g.setColour(accent.withAlpha(0.30f));
            g.strokePath(activePath, juce::PathStrokeType(5.0f));
            g.setColour(accent.brighter(0.45f));
            g.strokePath(activePath, juce::PathStrokeType(2.0f));
        }
        else if (engine == Engine_Additive)
        {
            float barAreaW = b.getWidth() - 18.0f;
            float barW = barAreaW / 12.0f;
            for (int h = 1; h <= 12; ++h)
            {
                float tilt = (h == 1) ? 1.0f : std::pow(juce::jlimit(0.08f, 1.0f, pos), 0.35f * static_cast<float>(h - 1));
                float oddBoost = ((h & 1) == 0) ? (1.0f - 0.75f * warpAmt) : 1.0f;
                float amp = juce::jlimit(0.06f, 1.0f, (1.0f / std::pow(static_cast<float>(h), 0.45f)) * tilt * oddBoost);
                float bh = amp * (b.getHeight() - 20.0f);
                float bx = b.getX() + 8.0f + static_cast<float>(h - 1) * barW + 2.0f;
                float by = b.getBottom() - 6.0f - bh;
                float fw = barW - 4.0f;
                g.setColour(accent.withAlpha(0.25f));
                g.fillRoundedRectangle(bx - 1.0f, by - 1.0f, fw + 2.0f, bh + 2.0f, 3.0f);
                g.setColour(accent.brighter(0.2f));
                g.fillRoundedRectangle(bx, by, fw, bh, 2.0f);
            }
        }
        else
        {
            juce::Path activePath;
            float scaleW = b.getWidth() - 14.0f;
            float baseX = b.getX() + 7.0f;
            float midY = b.getCentreY();
            float ampH = b.getHeight() * 0.36f;
            static constexpr float fmRatios[10] = { 1.0f, 2.0f, 3.0f, 3.5f, 1.4142f, 0.5f, 4.0f, 7.0f, 1.5f, 2.5f };

            for (int i = 0; i < numPts; ++i)
            {
                float ph = static_cast<float>(i) / static_cast<float>(numPts - 1);
                float v = 0.0f;
                if (engine == Engine_Analog)
                    v = WavetableOscillator::evalAnalogPolyBLEP(ph, 0.005f, pos, warpMode, warpAmt, std::sin(6.28318f * ph));
                else if (engine == Engine_FM)
                {
                    float r = fmRatios[juce::jlimit(0, 9, tableIdx)];
                    float idx = pos * pos * 4.5f;
                    v = std::sin(6.2831853f * ph + idx * std::sin(6.2831853f * ph * r));
                }
                else
                {
                    float env = std::exp(-ph * (3.5f - 2.2f * pos));
                    v = env * (std::sin(6.2831853f * ph * 3.0f) + 0.45f * pos * std::sin(6.2831853f * ph * 6.0f + warpAmt * 3.0f));
                }
                float px = baseX + ph * scaleW;
                float py = midY - juce::jlimit(-1.0f, 1.0f, v) * ampH;
                if (i == 0) activePath.startNewSubPath(px, py);
                else activePath.lineTo(px, py);
            }
            g.setColour(accent.withAlpha(0.30f));
            g.strokePath(activePath, juce::PathStrokeType(5.0f));
            g.setColour(accent.brighter(0.45f));
            g.strokePath(activePath, juce::PathStrokeType(2.0f));
        }

        static const char* engTags[6] = { "ANALOG VA", "WAVETABLE", "FM 2-OP", "PHYSICAL", "ADDITIVE", "GRANULAR" };
        g.setColour(accent.withAlpha(0.88f));
        g.setFont(juce::FontOptions(9.5f, juce::Font::bold));
        g.drawText(engTags[juce::jlimit(0, 5, engine)], b.reduced(6.0f, 3.0f), juce::Justification::topRight);

        if (fileHover)
        {
            g.setColour(LarusColors::lime.withAlpha(0.35f));
            g.fillRoundedRectangle(b, 7.0f);
            g.setColour(juce::Colours::white);
            g.drawText("DROP AUDIO FOR GRANULAR", b, juce::Justification::centred);
        }

        SynthwaveLookAndFeel::drawScreenBezel(g, b, fileHover ? LarusColors::lime : accent, is3D);
    }

private:
    const WavetableBank& bank;
    const GranularSampleBank& granBank;
    int oscIndex = 0;
    juce::Colour accent;
    int engine = 0;
    int tableIdx = 1;
    float pos = 0.3f;
    int warpMode = 0;
    float warpAmt = 0.0f;
    bool fileHover = false;
    std::function<void(const juce::File&)> onFileDropped;
};

class FilterCurveDisplay : public juce::Component
{
public:
    FilterCurveDisplay() { setOpaque(true); }

    void setState(int modeVal, float cutoffHz, float resVal)
    {
        if (mode != modeVal || std::abs(cutoff - cutoffHz) > 2.0f || std::abs(res - resVal) > 0.005f)
        {
            mode = modeVal;
            cutoff = cutoffHz;
            res = resVal;
            repaint();
        }
    }

    void paint(juce::Graphics& g) override
    {
        g.fillAll(LarusColors::bgCard);
        auto b = getLocalBounds().toFloat().reduced(1.0f);
        g.setColour(LarusColors::bgInset);
        g.fillRoundedRectangle(b, 7.0f);
        drawScreenGrid(g, b, LarusColors::purple, false);

        float cutNorm = juce::jlimit(0.0f, 1.0f, std::log2(std::max(20.0f, cutoff) / 20.0f) / 10.0f);
        juce::Path curve, fill;
        const int N = 80;
        for (int i = 0; i < N; ++i)
        {
            float xNorm = static_cast<float>(i) / static_cast<float>(N - 1);
            float dist = xNorm - cutNorm;
            float mag = 0.5f;
            switch (mode)
            {
                case 0: mag = (dist < 0.0f) ? 0.55f : 0.55f / (1.0f + dist * dist * 45.0f); mag += res * 0.42f * std::exp(-dist * dist * 160.0f); break;
                case 1: mag = (dist < 0.0f) ? 0.55f : 0.55f / (1.0f + dist * dist * dist * dist * 900.0f); mag += res * 0.46f * std::exp(-dist * dist * 200.0f); break;
                case 2: mag = (dist > 0.0f) ? 0.55f : 0.55f / (1.0f + dist * dist * 45.0f); mag += res * 0.42f * std::exp(-dist * dist * 160.0f); break;
                case 3: mag = (dist > 0.0f) ? 0.55f : 0.55f / (1.0f + dist * dist * dist * dist * 900.0f); mag += res * 0.46f * std::exp(-dist * dist * 200.0f); break;
                case 4: mag = (0.55f + res * 0.35f) * std::exp(-dist * dist * (35.0f + res * 120.0f)); break;
                case 5: mag = 0.55f * (1.0f - 0.85f * std::exp(-dist * dist * (60.0f + res * 100.0f))); break;
                case 6: mag = 0.42f + (0.2f + 0.3f * res) * std::cos(xNorm * 28.0f * (0.4f + cutNorm)); break;
                case 7: mag = 0.15f + 0.5f * std::exp(-std::pow(xNorm - (0.2f + 0.3f * cutNorm), 2.0f) * 90.0f)
                                    + 0.42f * std::exp(-std::pow(xNorm - (0.5f + 0.35f * cutNorm), 2.0f) * 90.0f); break;
            }
            mag = juce::jlimit(0.04f, 0.94f, mag);
            float px = b.getX() + 4.0f + xNorm * (b.getWidth() - 8.0f);
            float py = b.getBottom() - 4.0f - mag * (b.getHeight() - 10.0f);
            if (i == 0) { curve.startNewSubPath(px, py); fill.startNewSubPath(px, b.getBottom() - 3.0f); fill.lineTo(px, py); }
            else        { curve.lineTo(px, py);          fill.lineTo(px, py); }
        }
        fill.lineTo(b.getRight() - 4.0f, b.getBottom() - 3.0f);
        fill.closeSubPath();

        juce::ColourGradient fillGrad(LarusColors::purple.withAlpha(0.38f), b.getTopLeft(),
                                      LarusColors::cyan.withAlpha(0.05f), b.getBottomLeft(), false);
        g.setGradientFill(fillGrad);
        g.fillPath(fill);
        g.setColour(LarusColors::purple.withAlpha(0.35f));
        g.strokePath(curve, juce::PathStrokeType(5.0f));
        g.setColour(LarusColors::cyan);
        g.strokePath(curve, juce::PathStrokeType(2.0f));

        g.setColour(LarusColors::textMain.withAlpha(0.88f));
        g.setFont(juce::FontOptions(10.5f, juce::Font::bold));
        juce::String hzStr = (cutoff >= 1000.0f) ? (juce::String(cutoff / 1000.0f, 2) + " kHz") : (juce::String(static_cast<int>(cutoff)) + " Hz");
        g.drawText(hzStr, b.reduced(6.0f, 3.0f), juce::Justification::topRight);
        SynthwaveLookAndFeel::drawScreenBezel(g, b, LarusColors::purple, false);
    }

private:
    int mode = 0;
    float cutoff = 14000.0f;
    float res = 0.05f;
};

class EnvelopeDisplay : public juce::Component
{
public:
    EnvelopeDisplay() { setOpaque(true); }

    void setADSR(float aSec, float dSec, float sLvl, float rSec, juce::Colour col)
    {
        if (std::abs(a - aSec) > 0.001f || std::abs(d - dSec) > 0.001f ||
            std::abs(s - sLvl) > 0.002f || std::abs(r - rSec) > 0.001f || accent != col)
        {
            a = aSec; d = dSec; s = sLvl; r = rSec; accent = col;
            repaint();
        }
    }

    void paint(juce::Graphics& g) override
    {
        g.fillAll(LarusColors::bgCard);
        auto b = getLocalBounds().toFloat().reduced(1.0f);
        g.setColour(LarusColors::bgInset);
        g.fillRoundedRectangle(b, 6.0f);
        drawScreenGrid(g, b, accent, false);

        float pad = 6.0f;
        float w = b.getWidth() - pad * 2.0f;
        float h = b.getHeight() - pad * 2.0f;
        float x0 = b.getX() + pad;
        float yBot = b.getBottom() - pad;

        float aNorm = std::pow(juce::jlimit(0.0f, 1.0f, a / 5.0f), 0.35f);
        float dNorm = std::pow(juce::jlimit(0.0f, 1.0f, d / 6.0f), 0.35f);
        float rNorm = std::pow(juce::jlimit(0.0f, 1.0f, r / 8.0f), 0.35f);

        float xA = x0 + w * (0.04f + 0.26f * aNorm);
        float xD = xA + w * (0.06f + 0.26f * dNorm);
        float xS = xD + w * 0.14f;
        float xR = std::min(x0 + w, xS + w * (0.05f + 0.24f * rNorm));
        float yTop = b.getY() + pad;
        float ySus = yBot - h * juce::jlimit(0.0f, 1.0f, s);

        juce::Path p, fill;
        p.startNewSubPath(x0, yBot);
        p.lineTo(xA, yTop);
        p.quadraticTo(xA + (xD - xA) * 0.35f, ySus, xD, ySus);
        p.lineTo(xS, ySus);
        p.quadraticTo(xS + (xR - xS) * 0.35f, yBot, xR, yBot);

        fill = p; fill.lineTo(x0, yBot); fill.closeSubPath();
        g.setColour(accent.withAlpha(0.20f));
        g.fillPath(fill);
        g.setColour(accent.withAlpha(0.32f));
        g.strokePath(p, juce::PathStrokeType(4.5f));
        g.setColour(accent);
        g.strokePath(p, juce::PathStrokeType(1.9f));

        for (auto pt : { juce::Point<float>(xA, yTop), juce::Point<float>(xD, ySus), juce::Point<float>(xS, ySus) })
        {
            g.setColour(juce::Colours::white);
            g.fillEllipse(pt.x - 3.0f, pt.y - 3.0f, 6.0f, 6.0f);
        }
        SynthwaveLookAndFeel::drawScreenBezel(g, b, accent, false);
    }

private:
    float a = 0.01f, d = 0.45f, s = 0.72f, r = 0.45f;
    juce::Colour accent = LarusColors::cyan;
};

// Interactive Drawable Custom LFO / MSEG Curve Editor!
class LfoDisplay : public juce::Component
{
public:
    LfoDisplay() { setOpaque(true); }

    void setCurveTarget(CustomLfoCurve* curvePtr)
    {
        if (customCurve != curvePtr)
        {
            customCurve = curvePtr;
            repaint();
        }
    }

    void setShape(int shapeVal, juce::Colour col)
    {
        if (shape != shapeVal || accent != col)
        {
            shape = shapeVal;
            accent = col;
            repaint();
        }
    }

    void mouseDown(const juce::MouseEvent& e) override
    {
        if (shape != 8 || customCurve == nullptr) return;
        auto b = getLocalBounds().toFloat().reduced(6.0f);
        float nx = juce::jlimit(0.0f, 1.0f, (e.position.x - b.getX()) / std::max(1.0f, b.getWidth()));
        float ny = juce::jlimit(0.0f, 1.0f, 1.0f - (e.position.y - b.getY()) / std::max(1.0f, b.getHeight()));

        auto pts = customCurve->getPoints();
        int hit = -1;
        for (int i = 0; i < static_cast<int>(pts.size()); ++i)
        {
            float px = b.getX() + pts[static_cast<size_t>(i)].x * b.getWidth();
            float py = b.getBottom() - pts[static_cast<size_t>(i)].y * b.getHeight();
            if (e.position.getDistanceFrom({ px, py }) < 10.0f) { hit = i; break; }
        }

        if (e.mods.isPopupMenu())
        {
            // Right-click deletes interior node
            if (hit > 0 && hit + 1 < static_cast<int>(pts.size()))
            {
                pts.erase(pts.begin() + hit);
                customCurve->setPoints(pts);
                repaint();
            }
            return;
        }

        if (hit >= 0)
        {
            dragNodeIdx = hit;
        }
        else if (pts.size() < 12)
        {
            pts.push_back({ nx, ny });
            std::sort(pts.begin(), pts.end(), [](const auto& a, const auto& c) { return a.x < c.x; });
            customCurve->setPoints(pts);
            for (int i = 0; i < static_cast<int>(pts.size()); ++i)
                if (std::abs(pts[static_cast<size_t>(i)].x - nx) < 0.002f) { dragNodeIdx = i; break; }
            repaint();
        }
    }

    void mouseDrag(const juce::MouseEvent& e) override
    {
        if (shape != 8 || customCurve == nullptr || dragNodeIdx < 0) return;
        auto b = getLocalBounds().toFloat().reduced(6.0f);
        float nx = juce::jlimit(0.0f, 1.0f, (e.position.x - b.getX()) / std::max(1.0f, b.getWidth()));
        float ny = juce::jlimit(0.0f, 1.0f, 1.0f - (e.position.y - b.getY()) / std::max(1.0f, b.getHeight()));

        auto pts = customCurve->getPoints();
        if (dragNodeIdx < static_cast<int>(pts.size()))
        {
            if (dragNodeIdx == 0) nx = 0.0f;
            else if (dragNodeIdx == static_cast<int>(pts.size()) - 1) nx = 1.0f;
            pts[static_cast<size_t>(dragNodeIdx)] = { nx, ny };
            customCurve->setPoints(pts);
            repaint();
        }
    }

    void mouseUp(const juce::MouseEvent&) override { dragNodeIdx = -1; }

    void paint(juce::Graphics& g) override
    {
        g.fillAll(LarusColors::bgCard);
        auto b = getLocalBounds().toFloat().reduced(1.0f);
        g.setColour(LarusColors::bgInset);
        g.fillRoundedRectangle(b, 6.0f);
        drawScreenGrid(g, b, accent, false);

        g.setColour(LarusColors::borderGlow.withAlpha(0.25f));
        g.drawHorizontalLine(static_cast<int>(b.getCentreY()), b.getX() + 4.0f, b.getRight() - 4.0f);

        juce::Path p;
        const int N = 72;
        float pad = 6.0f;
        float w = b.getWidth() - pad * 2.0f;
        float h = (b.getHeight() - pad * 2.0f) * 0.44f;

        for (int i = 0; i < N; ++i)
        {
            float t = static_cast<float>(i) / static_cast<float>(N - 1);
            float v = 0.0f;
            if (shape == 8 && customCurve != nullptr)
                v = customCurve->sample(t);
            else
            {
                float shPseudo = std::sin(std::floor(t * 8.0f) * 2.3f);
                v = LFOGenerator::evaluateShape(t, shape, shPseudo);
            }
            float px = b.getX() + pad + t * w;
            float py = b.getCentreY() - v * h;
            if (i == 0) p.startNewSubPath(px, py);
            else p.lineTo(px, py);
        }

        g.setColour(accent.withAlpha(0.32f));
        g.strokePath(p, juce::PathStrokeType(4.5f));
        g.setColour(accent);
        g.strokePath(p, juce::PathStrokeType(1.9f));

        // Draw interactive editable nodes in Custom Draw (MSEG) mode!
        if (shape == 8 && customCurve != nullptr)
        {
            auto inner = b.reduced(5.0f);
            for (const auto& pt : customCurve->getPoints())
            {
                float px = inner.getX() + pt.x * inner.getWidth();
                float py = inner.getBottom() - pt.y * inner.getHeight();
                g.setColour(accent.withAlpha(0.45f));
                g.fillEllipse(px - 5.5f, py - 5.5f, 11.0f, 11.0f);
                g.setColour(juce::Colours::white);
                g.fillEllipse(px - 3.0f, py - 3.0f, 6.0f, 6.0f);
            }
            g.setColour(LarusColors::lime.withAlpha(0.85f));
            g.setFont(juce::FontOptions(8.5f, juce::Font::bold));
            g.drawText("DRAW MSEG (Click/Drag, R-Click Del)", b.reduced(5.0f, 2.0f), juce::Justification::topRight);
        }

        SynthwaveLookAndFeel::drawScreenBezel(g, b, accent, false);
    }

private:
    CustomLfoCurve* customCurve = nullptr;
    int shape = 0;
    int dragNodeIdx = -1;
    juce::Colour accent = LarusColors::magenta;
};

// Live 3-Mode Click-to-Cycle Analyzer: Oscilloscope -> 32-Band FFT Spectrum -> Stereo Lissajous Vectorscope!
class ScopeDisplay : public juce::Component,
                     public juce::SettableTooltipClient
{
public:
    ScopeDisplay()
    {
        setOpaque(true);
        setMouseCursor(juce::MouseCursor::PointingHandCursor);
        setTooltip("Click to cycle: Oscilloscope -> FFT Spectrum -> Stereo Vectorscope");
        fftBins.fill(0.0f);
    }

    void mouseDown(const juce::MouseEvent&) override
    {
        displayMode = (displayMode + 1) % 3;
        idleSettled = false;
        repaint();
    }

    void updateStereoData(const std::array<float, LarusSynthEngine::kScopeSize>& newL,
                          const std::array<float, LarusSynthEngine::kScopeSize>& newR,
                          float peakLvl, int voices)
    {
        bool silentNow = (voices == 0 && peakLvl < 0.0008f);
        if (silentNow && idleSettled && voices == activeVoices)
            return;

        dataL = newL;
        dataR = newR;
        for (size_t i = 0; i < data.size(); ++i)
            data[i] = 0.5f * (newL[i] + newR[i]);

        peak = peakLvl;
        activeVoices = voices;

        if (displayMode == 1)
        {
            computeSpectrum();
            if (silentNow)
            {
                float maxBin = 0.0f;
                for (float v : fftBins) maxBin = std::max(maxBin, v);
                idleSettled = (maxBin < 0.005f);
            }
            else
            {
                idleSettled = false;
            }
        }
        else
        {
            idleSettled = silentNow;
        }

        repaint();
    }

    void updateData(const std::array<float, LarusSynthEngine::kScopeSize>& newData, float peakLvl, int voices)
    {
        updateStereoData(newData, newData, peakLvl, voices);
    }

    void paint(juce::Graphics& g) override
    {
        g.fillAll(LarusColors::headerBot);
        auto b = getLocalBounds().toFloat().reduced(1.0f);
        g.setColour(LarusColors::bgInset);
        g.fillRoundedRectangle(b, 6.0f);

        if (displayMode == 0)
        {
            g.setColour(LarusColors::borderGlow.withAlpha(0.3f));
            g.drawHorizontalLine(static_cast<int>(b.getCentreY()), b.getX() + 4.0f, b.getRight() - 4.0f);

            juce::Path p;
            const int step = 8;
            float w = b.getWidth() - 16.0f;
            float midY = b.getCentreY();
            float ampH = b.getHeight() * 0.42f;
            bool first = true;
            for (int i = 0; i < LarusSynthEngine::kScopeSize; i += step)
            {
                float t = static_cast<float>(i) / static_cast<float>(LarusSynthEngine::kScopeSize - 1);
                float v = juce::jlimit(-1.0f, 1.0f, data[static_cast<size_t>(i)] * 1.4f);
                float px = b.getX() + 4.0f + t * w;
                float py = midY - v * ampH;
                if (first) { p.startNewSubPath(px, py); first = false; }
                else p.lineTo(px, py);
            }
            g.setColour(LarusColors::cyan);
            g.strokePath(p, juce::PathStrokeType(1.7f));
        }
        else if (displayMode == 1)
        {
            // Real-time 32-Band Neon FFT Spectrum Analyzer!
            float w = b.getWidth() - 18.0f;
            float bw = w / static_cast<float>(kNumBars);
            float maxH = b.getHeight() - 10.0f;
            for (int i = 0; i < kNumBars; ++i)
            {
                float frac = static_cast<float>(i) / static_cast<float>(kNumBars - 1);
                float mag = juce::jlimit(0.0f, 1.0f, fftBins[static_cast<size_t>(i)]);
                float bh = std::max(2.0f, mag * maxH);
                float bx = b.getX() + 5.0f + static_cast<float>(i) * bw;
                float by = b.getBottom() - 4.0f - bh;
                auto col = LarusColors::cyan.interpolatedWith(LarusColors::magenta, frac);
                g.setColour(col.withAlpha(0.85f));
                g.fillRoundedRectangle(bx, by, std::max(1.5f, bw - 1.5f), bh, 1.5f);
            }
        }
        else
        {
            // Mode 2: Stereo Lissajous Vectorscope (Mid/Side phase & stereo width!)
            float cx = b.getX() + (b.getWidth() - 10.0f) * 0.5f;
            float cy = b.getCentreY();
            float r  = std::min((b.getWidth() - 18.0f) * 0.45f, b.getHeight() * 0.44f);
            g.setColour(LarusColors::borderGlow.withAlpha(0.28f));
            g.drawLine(cx - r, cy, cx + r, cy, 0.9f);
            g.drawLine(cx, cy - r, cx, cy + r, 0.9f);

            juce::Path vec;
            bool first = true;
            for (int i = 0; i < LarusSynthEngine::kScopeSize; i += 6)
            {
                float L = dataL[static_cast<size_t>(i)];
                float R = dataR[static_cast<size_t>(i)];
                float side = juce::jlimit(-1.0f, 1.0f, (R - L) * 1.15f);
                float mid  = juce::jlimit(-1.0f, 1.0f, (L + R) * 0.95f);
                float px = cx + side * r;
                float py = cy - mid  * r;
                if (first) { vec.startNewSubPath(px, py); first = false; }
                else vec.lineTo(px, py);
            }
            g.setColour(LarusColors::lime.withAlpha(0.85f));
            g.strokePath(vec, juce::PathStrokeType(1.3f));
        }

        // Right-edge neon peak bar
        float barH = juce::jlimit(0.0f, 1.0f, peak) * (b.getHeight() - 8.0f);
        auto barCol = (peak > 0.92f) ? LarusColors::danger : (peak > 0.7f ? LarusColors::amber : LarusColors::lime);
        g.setColour(barCol);
        g.fillRoundedRectangle(b.getRight() - 7.0f, b.getBottom() - 4.0f - barH, 4.0f, barH, 2.0f);

        static const char* modeTags[3] = { "OSC ", "FFT ", "VEC " };
        g.setColour(LarusColors::textDim);
        g.setFont(juce::FontOptions(9.0f, juce::Font::bold));
        g.drawText(juce::String(modeTags[displayMode]) + "V:" + juce::String(activeVoices),
                   b.reduced(5.0f, 2.0f), juce::Justification::topLeft);

        SynthwaveLookAndFeel::drawScreenBezel(g, b, LarusColors::cyan, false);
    }

private:
    static constexpr int kNumBars = 32;

    // Ultra-fast precomputed-trig 128-point log-spaced DFT (zero sin/cos calls per frame!)
    void computeSpectrum()
    {
        constexpr int N = 128;
        struct DftTables
        {
            float win[N] {};
            float cosT[kNumBars][N] {};
            float sinT[kNumBars][N] {};
            DftTables()
            {
                constexpr float twoPiOverN = 6.2831853f / static_cast<float>(N);
                for (int n = 0; n < N; ++n)
                    win[n] = 0.5f * (1.0f - std::cos(twoPiOverN * static_cast<float>(n)));
                for (int b = 0; b < kNumBars; ++b)
                {
                    float binF = 1.0f + std::pow(static_cast<float>(b) / static_cast<float>(kNumBars - 1), 1.85f) * 58.0f;
                    for (int n = 0; n < N; ++n)
                    {
                        float ang = twoPiOverN * binF * static_cast<float>(n);
                        cosT[b][n] = std::cos(ang) * win[n];
                        sinT[b][n] = std::sin(ang) * win[n];
                    }
                }
            }
        };
        static const DftTables tab;

        for (int b = 0; b < kNumBars; ++b)
        {
            float re = 0.0f, im = 0.0f;
            const float* cRow = tab.cosT[b];
            const float* sRow = tab.sinT[b];
            for (int n = 0; n < N; ++n)
            {
                float s = data[static_cast<size_t>(n * 4)];
                re += s * cRow[n];
                im -= s * sRow[n];
            }
            float mag = std::sqrt(re * re + im * im) / (static_cast<float>(N) * 0.22f);
            float logMag = std::log10(1.0f + mag * 14.0f) / 1.18f;
            float& prev = fftBins[static_cast<size_t>(b)];
            prev = std::max(logMag, prev * 0.78f);
        }
    }

    std::array<float, LarusSynthEngine::kScopeSize> data {};
    std::array<float, LarusSynthEngine::kScopeSize> dataL {};
    std::array<float, LarusSynthEngine::kScopeSize> dataR {};
    std::array<float, kNumBars> fftBins {};
    float peak = 0.0f;
    int activeVoices = 0;
    int displayMode = 0; // 0=OSC, 1=FFT, 2=Vectorscope
    bool idleSettled = false;
};

} // namespace larus
