#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_audio_processors/juce_audio_processors.h>
#include "SynthwaveLookAndFeel.h"
#include "../DSP/WavetableBank.h"
#include "../DSP/Parameters.h"
#include <array>
#include <vector>
#include <cmath>
#include <functional>

namespace larus
{

// Serum / Vital Style Interactive Wavetable & 32-Harmonic Spectral Editor Overlay!
class WavetableEditorModal : public juce::Component
{
public:
    static constexpr int kNumHarmonics = 32;
    static constexpr int kDrawSamples  = 128;

    WavetableEditorModal(WavetableBank& bankRef,
                         juce::AudioProcessorValueTreeState& apvtsRef,
                         std::function<void()> onCloseCb)
        : bank(bankRef), apvts(apvtsRef), onClose(std::move(onCloseCb))
    {
        setInterceptsMouseClicks(true, true);

        frameStartBtn.setButtonText("FRAME A (START)");
        frameStartBtn.setToggleState(true, juce::dontSendNotification);
        frameStartBtn.onClick = [this]() { selectFrame(0); };
        addAndMakeVisible(frameStartBtn);

        frameEndBtn.setButtonText("FRAME B (END)");
        frameEndBtn.onClick = [this]() { selectFrame(1); };
        addAndMakeVisible(frameEndBtn);

        auto addShapeBtn = [&](juce::TextButton& b, const char* txt, std::function<void()> fn)
        {
            b.setButtonText(txt);
            b.onClick = std::move(fn);
            addAndMakeVisible(b);
        };
        addShapeBtn(sawBtn,     "SAW",     [this]() { loadHarmonicPreset(0); });
        addShapeBtn(sqBtn,      "SQUARE",  [this]() { loadHarmonicPreset(1); });
        addShapeBtn(organBtn,   "ORGAN",   [this]() { loadHarmonicPreset(2); });
        addShapeBtn(bellBtn,    "BELL",    [this]() { loadHarmonicPreset(3); });
        addShapeBtn(formantBtn, "FORMANT", [this]() { loadHarmonicPreset(4); });
        addShapeBtn(sineBtn,    "SINE",    [this]() { loadHarmonicPreset(5); });

        closeBtn.setButtonText("DONE / CLOSE");
        closeBtn.getProperties().set("larusActionRole", static_cast<int>(AccentRole::Secondary));
        closeBtn.onClick = [this]() { if (onClose) onClose(); };
        addAndMakeVisible(closeBtn);

        harmonicsStart.fill(0.0f); harmonicsStart[0] = 1.0f;
        harmonicsEnd.fill(0.0f);   harmonicsEnd[0]   = 1.0f;
        rebuildWaveFromHarmonics();
    }

    void openForOsc(int oscIdx)
    {
        targetOsc = (oscIdx == 0) ? 0 : 1;
        auto loadVec = [](const std::vector<float>& src, std::array<float, kNumHarmonics>& dst)
        {
            dst.fill(0.0f);
            for (size_t i = 0; i < std::min(dst.size(), src.size()); ++i)
                dst[i] = juce::jlimit(-1.0f, 1.0f, src[i]);
            bool any = false;
            for (float v : dst) if (std::abs(v) > 0.01f) { any = true; break; }
            if (!any) dst[0] = 1.0f;
        };
        loadVec(bank.getCustomHarmonicsStart(targetOsc), harmonicsStart);
        loadVec(bank.getCustomHarmonicsEnd(targetOsc),   harmonicsEnd);

        // Ensure Osc is set to Wavetable + AI Custom A/B so edits are heard immediately!
        const char* engId = (targetOsc == 0) ? ParamID::oscAEngine : ParamID::oscBEngine;
        const char* wtId  = (targetOsc == 0) ? ParamID::oscAWt     : ParamID::oscBWt;
        if (auto* ep = apvts.getParameter(engId))
            ep->setValueNotifyingHost(ep->convertTo0to1(static_cast<float>(Engine_Wavetable)));
        if (auto* wp = apvts.getParameter(wtId))
            wp->setValueNotifyingHost(wp->convertTo0to1(static_cast<float>(targetOsc == 0 ? 8 : 9)));

        selectFrame(0);
        setVisible(true);
        toFront(true);
        repaint();
    }

    void paint(juce::Graphics& g) override
    {
        // Dark translucent studio dimmer backdrop
        g.fillAll(juce::Colours::black.withAlpha(0.72f));

        auto accent = (targetOsc == 0) ? LarusColors::cyan : LarusColors::magenta;
        juce::String title = juce::String(targetOsc == 0 ? "OSC A" : "OSC B")
                           + "  WAVETABLE & 32-HARMONIC SPECTRAL EDITOR  (Draw Wave OR Paint Harmonics)";
        SynthwaveLookAndFeel::drawModuleCard(g, modalRect.toFloat(), accent, false, title);

        // 1. Freehand Waveform Canvas
        {
            auto b = waveRect.toFloat();
            g.setColour(LarusColors::bgInset);
            g.fillRoundedRectangle(b, 6.0f);
            g.setColour(LarusColors::borderGlow.withAlpha(0.28f));
            g.drawHorizontalLine(static_cast<int>(b.getCentreY()), b.getX() + 4.0f, b.getRight() - 4.0f);

            juce::Path p;
            float w = b.getWidth() - 12.0f;
            float midY = b.getCentreY();
            float ampH = b.getHeight() * 0.42f;
            for (int i = 0; i < kDrawSamples; ++i)
            {
                float t = static_cast<float>(i) / static_cast<float>(kDrawSamples - 1);
                float px = b.getX() + 6.0f + t * w;
                float py = midY - juce::jlimit(-1.0f, 1.0f, wavePreview[static_cast<size_t>(i)]) * ampH;
                if (i == 0) p.startNewSubPath(px, py);
                else p.lineTo(px, py);
            }
            g.setColour(accent.withAlpha(0.28f));
            g.strokePath(p, juce::PathStrokeType(5.0f));
            g.setColour(accent.brighter(0.25f));
            g.strokePath(p, juce::PathStrokeType(2.0f));

            g.setColour(LarusColors::textDim);
            g.setFont(juce::FontOptions(10.0f, juce::Font::bold));
            g.drawText("FREEHAND WAVEFORM (Click & Drag to Draw -> Band-Limited DFT)", b.reduced(8.0f, 4.0f), juce::Justification::topLeft);
            SynthwaveLookAndFeel::drawScreenBezel(g, b, accent, false);
        }

        // 2. 32-Harmonic Spectral Bar Editor
        {
            auto b = harmRect.toFloat();
            g.setColour(LarusColors::bgInset);
            g.fillRoundedRectangle(b, 6.0f);

            const auto& hArr = (activeFrame == 0) ? harmonicsStart : harmonicsEnd;
            float innerW = b.getWidth() - 14.0f;
            float barW   = innerW / static_cast<float>(kNumHarmonics);
            float maxH   = b.getHeight() - 26.0f;

            for (int i = 0; i < kNumHarmonics; ++i)
            {
                float val = juce::jlimit(0.0f, 1.0f, std::abs(hArr[static_cast<size_t>(i)]));
                float bx  = b.getX() + 7.0f + static_cast<float>(i) * barW;
                float bh  = std::max(2.0f, val * maxH);
                float by  = b.getBottom() - 14.0f - bh;

                auto col = (i % 4 == 0) ? accent : LarusColors::purple.interpolatedWith(accent, 0.5f);
                g.setColour(col.withAlpha(0.18f));
                g.fillRect(bx + 1.0f, b.getY() + 14.0f, std::max(2.0f, barW - 2.5f), maxH);
                g.setColour(col.withAlpha(0.88f));
                g.fillRoundedRectangle(bx + 1.0f, by, std::max(2.0f, barW - 2.5f), bh, 1.5f);

                if ((i % 4 == 0) || i == 31)
                {
                    g.setColour(LarusColors::textDim);
                    g.setFont(juce::FontOptions(8.5f, juce::Font::bold));
                    g.drawText(juce::String(i + 1), static_cast<int>(bx), static_cast<int>(b.getBottom() - 13.0f),
                               static_cast<int>(barW * 2.0f), 11, juce::Justification::centredLeft);
                }
            }
            g.setColour(LarusColors::textDim);
            g.setFont(juce::FontOptions(10.0f, juce::Font::bold));
            g.drawText("32 HARMONICS SPECTRUM (Drag Bars to Sculpt Partials  |  Right-Click Bar: Zero)", b.reduced(8.0f, 3.0f), juce::Justification::topLeft);
            SynthwaveLookAndFeel::drawScreenBezel(g, b, LarusColors::purple, false);
        }
    }

    void mouseDown(const juce::MouseEvent& e) override
    {
        if (!modalRect.contains(e.getPosition()))
        {
            if (onClose) onClose();
            return;
        }
        handlePointer(e);
    }

    void mouseDrag(const juce::MouseEvent& e) override { handlePointer(e); }

    void resized() override
    {
        modalRect = getLocalBounds().reduced(70, 56);
        auto r = modalRect.reduced(16);
        r.removeFromTop(24);

        auto topBar = r.removeFromTop(28);
        frameStartBtn.setBounds(topBar.removeFromLeft(138));
        topBar.removeFromLeft(6);
        frameEndBtn.setBounds(topBar.removeFromLeft(138));
        topBar.removeFromLeft(16);

        closeBtn.setBounds(topBar.removeFromRight(120));
        topBar.removeFromRight(10);

        juce::TextButton* shapeBtns[] = { &sawBtn, &sqBtn, &organBtn, &bellBtn, &formantBtn, &sineBtn };
        int sw = std::min(78, topBar.getWidth() / 6);
        for (auto* b : shapeBtns)
            b->setBounds(topBar.removeFromLeft(sw).reduced(2, 0));

        r.removeFromTop(10);
        waveRect = r.removeFromTop(static_cast<int>(r.getHeight() * 0.48f));
        r.removeFromTop(10);
        harmRect = r;
    }

private:
    void selectFrame(int f)
    {
        activeFrame = f;
        frameStartBtn.setToggleState(f == 0, juce::dontSendNotification);
        frameEndBtn.setToggleState(f == 1, juce::dontSendNotification);
        rebuildWaveFromHarmonics();
        repaint();
    }

    void handlePointer(const juce::MouseEvent& e)
    {
        auto pos = e.position;
        auto& hArr = (activeFrame == 0) ? harmonicsStart : harmonicsEnd;

        if (harmRect.toFloat().contains(pos))
        {
            auto b = harmRect.toFloat();
            float innerW = b.getWidth() - 14.0f;
            float barW   = innerW / static_cast<float>(kNumHarmonics);
            int idx = juce::jlimit(0, kNumHarmonics - 1, static_cast<int>((pos.x - (b.getX() + 7.0f)) / barW));
            float val = e.mods.isRightButtonDown()
                ? 0.0f
                : juce::jlimit(0.0f, 1.0f, (b.getBottom() - 14.0f - pos.y) / std::max(10.0f, b.getHeight() - 26.0f));
            hArr[static_cast<size_t>(idx)] = val;
            rebuildWaveFromHarmonics();
            commitToBank();
            repaint();
        }
        else if (waveRect.toFloat().contains(pos))
        {
            auto b = waveRect.toFloat();
            float t = juce::jlimit(0.0f, 1.0f, (pos.x - (b.getX() + 6.0f)) / std::max(10.0f, b.getWidth() - 12.0f));
            float y = juce::jlimit(-1.0f, 1.0f, (b.getCentreY() - pos.y) / std::max(10.0f, b.getHeight() * 0.42f));
            int idx = juce::jlimit(0, kDrawSamples - 1, static_cast<int>(std::round(t * static_cast<float>(kDrawSamples - 1))));
            // Smooth 5-sample brush stroke for clean musical waveforms
            for (int d = -2; d <= 2; ++d)
            {
                int k = (idx + d + kDrawSamples) % kDrawSamples;
                float w = 1.0f - std::abs(static_cast<float>(d)) * 0.25f;
                wavePreview[static_cast<size_t>(k)] = wavePreview[static_cast<size_t>(k)] * (1.0f - w) + y * w;
            }
            // Extract 32-harmonic band-limited spectrum via DFT so wavetable stays 100% alias-free!
            constexpr float twoPi = 6.2831853f;
            float maxH = 0.001f;
            for (int h = 1; h <= kNumHarmonics; ++h)
            {
                float sSum = 0.0f;
                for (int n = 0; n < kDrawSamples; ++n)
                {
                    float ph = static_cast<float>(n) / static_cast<float>(kDrawSamples);
                    sSum += wavePreview[static_cast<size_t>(n)] * std::sin(twoPi * static_cast<float>(h) * ph);
                }
                float amp = (2.0f / static_cast<float>(kDrawSamples)) * sSum;
                hArr[static_cast<size_t>(h - 1)] = amp;
                maxH = std::max(maxH, std::abs(amp));
            }
            if (maxH > 0.01f)
                for (float& v : hArr) v = juce::jlimit(-1.0f, 1.0f, v / maxH);
            commitToBank();
            repaint();
        }
    }

    void loadHarmonicPreset(int idx)
    {
        auto& h = (activeFrame == 0) ? harmonicsStart : harmonicsEnd;
        h.fill(0.0f);
        switch (idx)
        {
            case 0: // Saw
                for (int i = 0; i < kNumHarmonics; ++i) h[static_cast<size_t>(i)] = 1.0f / static_cast<float>(i + 1);
                break;
            case 1: // Square (odd harmonics)
                for (int i = 0; i < kNumHarmonics; i += 2) h[static_cast<size_t>(i)] = 1.0f / static_cast<float>(i + 1);
                break;
            case 2: // Organ
                h[0] = 1.0f; h[1] = 0.85f; h[2] = 0.72f; h[3] = 0.58f; h[5] = 0.45f; h[7] = 0.36f; h[11] = 0.22f;
                break;
            case 3: // Bell
                h[0] = 1.0f; h[2] = 0.55f; h[4] = 0.42f; h[6] = 0.35f; h[9] = 0.28f; h[13] = 0.22f; h[18] = 0.16f;
                break;
            case 4: // Formant
                for (int i = 0; i < kNumHarmonics; ++i)
                {
                    float f = static_cast<float>(i + 1);
                    h[static_cast<size_t>(i)] = 0.9f * std::exp(-std::pow((f - 3.0f) * 0.45f, 2.0f))
                                              + 0.7f * std::exp(-std::pow((f - 10.0f) * 0.30f, 2.0f));
                }
                break;
            default: // Pure Sine
                h[0] = 1.0f;
                break;
        }
        rebuildWaveFromHarmonics();
        commitToBank();
        repaint();
    }

    void rebuildWaveFromHarmonics()
    {
        const auto& h = (activeFrame == 0) ? harmonicsStart : harmonicsEnd;
        float peak = 0.001f;
        for (int n = 0; n < kDrawSamples; ++n)
        {
            float ph = static_cast<float>(n) / static_cast<float>(kDrawSamples);
            float v = 0.0f;
            for (int k = 0; k < kNumHarmonics; ++k)
                if (std::abs(h[static_cast<size_t>(k)]) > 0.002f)
                    v += h[static_cast<size_t>(k)] * std::sin(6.2831853f * static_cast<float>(k + 1) * ph);
            wavePreview[static_cast<size_t>(n)] = v;
            peak = std::max(peak, std::abs(v));
        }
        for (float& s : wavePreview) s /= peak;
    }

    void commitToBank()
    {
        std::vector<float> a(harmonicsStart.begin(), harmonicsStart.end());
        std::vector<float> b(harmonicsEnd.begin(), harmonicsEnd.end());
        bank.setCustomHarmonics(targetOsc, a, b, targetOsc == 0 ? "Custom Drawn A" : "Custom Drawn B");
    }

    WavetableBank& bank;
    juce::AudioProcessorValueTreeState& apvts;
    std::function<void()> onClose;

    int targetOsc = 0;
    int activeFrame = 0;
    std::array<float, kNumHarmonics> harmonicsStart {};
    std::array<float, kNumHarmonics> harmonicsEnd {};
    std::array<float, kDrawSamples>  wavePreview {};

    juce::Rectangle<int> modalRect, waveRect, harmRect;
    juce::TextButton frameStartBtn, frameEndBtn;
    juce::TextButton sawBtn, sqBtn, organBtn, bellBtn, formantBtn, sineBtn, closeBtn;
};

} // namespace larus
