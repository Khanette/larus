#pragma once
#include <juce_graphics/juce_graphics.h>
#include "LarusHardwareAssets.h"
#include <array>
#include <cmath>

namespace larus
{

// ============================================================================
// ArturiaHardwareSprites: Real Blender 4.3 Cycles OptiX Ray-Traced 3D Hardware
// Controls (31-Frame Rotary Knob Filmstrips, Concave Saddle Fader Caps,
// Chrome-Bezel Glass Jewel LEDs, Phillips Machine Screws & 1/4" Patch Jacks!)
// ============================================================================
class ArturiaHardwareSprites
{
public:
    static constexpr int kKnobFrames = 31;

    enum KnobId
    {
        KnobMoog = 0,
        KnobOberheim,
        KnobKorg,
        KnobProphetBlack,
        KnobProphetWhite,
        KnobTb303,
        KnobTb303Bar,
        KnobSh101,
        KnobPolysix,
        KnobSynclavier,
        KnobLarusDark,
        KnobCount
    };

    enum FaderId
    {
        FaderSaddleDark = 0,
        FaderSaddleWhite,
        FaderSaddleGreen,
        FaderSaddleRed,
        FaderSaddleYellow,
        FaderSaddleNeutral,
        FaderSh101Orange,
        FaderSh101Green,
        FaderHorizIvory,
        FaderCount
    };

    enum LedId
    {
        LedRedOff = 0, LedRedOn,
        LedAmberOff,   LedAmberOn,
        LedGreenOff,   LedGreenOn,
        LedCyanOff,    LedCyanOn,
        LedCount
    };

    enum MiscId
    {
        ScrewPhillips = 0,
        JackHex,
        JackMoog,
        MiscCount
    };

    static const juce::Image& getKnobStrip(KnobId id)
    {
        static const std::array<juce::Image, KnobCount> kStrips = loadKnobStrips();
        return kStrips[static_cast<size_t>(juce::jlimit(0, static_cast<int>(KnobCount) - 1, static_cast<int>(id)))];
    }

    static const juce::Image& getFader(FaderId id)
    {
        static const std::array<juce::Image, FaderCount> kFaders = loadFaders();
        return kFaders[static_cast<size_t>(juce::jlimit(0, static_cast<int>(FaderCount) - 1, static_cast<int>(id)))];
    }

    static const juce::Image& getLed(LedId id)
    {
        static const std::array<juce::Image, LedCount> kLeds = loadLeds();
        return kLeds[static_cast<size_t>(juce::jlimit(0, static_cast<int>(LedCount) - 1, static_cast<int>(id)))];
    }

    static const juce::Image& getMisc(MiscId id)
    {
        static const std::array<juce::Image, MiscCount> kMisc = loadMisc();
        return kMisc[static_cast<size_t>(juce::jlimit(0, static_cast<int>(MiscCount) - 1, static_cast<int>(id)))];
    }

    // Draw one frame from a 31-frame Blender Cycles vertical knob filmstrip.
    // diam is the visual physical diameter of the knob skirt; sprite scales slightly
    // wider (~1.24x) so the ray-traced ShadowCatcher cast shadow lands organically onto the panel!
    static void drawKnob(juce::Graphics& g,
                         float cx, float cy, float diam,
                         KnobId id, float norm01,
                         float shadowPadScale = 1.24f)
    {
        const auto& strip = getKnobStrip(id);
        if (!strip.isValid()) return;

        const int frameW = strip.getWidth();
        const int frameH = frameW; // Square frames stacked vertically
        const int numFrames = std::max(1, strip.getHeight() / std::max(1, frameH));
        const int frameIdx = juce::jlimit(0, numFrames - 1,
            static_cast<int>(std::round(juce::jlimit(0.0f, 1.0f, norm01) * static_cast<float>(numFrames - 1))));

        const float drawSize = diam * shadowPadScale;
        const int dstX = static_cast<int>(std::round(cx - drawSize * 0.5f));
        const int dstY = static_cast<int>(std::round(cy - drawSize * 0.5f));
        const int dstS = std::max(4, static_cast<int>(std::round(drawSize)));

        g.setOpacity(1.0f);
        g.setImageResamplingQuality(juce::Graphics::highResamplingQuality);
        g.drawImage(strip, dstX, dstY, dstS, dstS, 0, frameIdx * frameH, frameW, frameH);
    }

    // Draw one frame from a 31-frame Blender Cycles knob filmstrip with cached chromatic cap tint (e.g. UDO Super Gemini vermilion-orange!)
    static void drawTintedKnob(juce::Graphics& g,
                               float cx, float cy, float diam,
                               KnobId baseId, juce::Colour tintCol, float norm01,
                               float shadowPadScale = 1.24f)
    {
        const auto& baseStrip = getKnobStrip(baseId);
        if (!baseStrip.isValid()) return;

        const int64_t hash = (static_cast<int64_t>(0x5AB0 + static_cast<int>(baseId)) << 32) | static_cast<int64_t>(tintCol.getARGB());
        juce::Image strip = juce::ImageCache::getFromHashCode(hash);
        if (!strip.isValid())
        {
            strip = baseStrip.createCopy();
            juce::Image::BitmapData bd(strip, juce::Image::BitmapData::readWrite);
            const float tr = juce::jlimit(0.08f, 1.15f, tintCol.getFloatRed());
            const float tg = juce::jlimit(0.08f, 1.15f, tintCol.getFloatGreen());
            const float tb = juce::jlimit(0.08f, 1.15f, tintCol.getFloatBlue());
            for (int y = 0; y < bd.height; ++y)
            {
                auto* row = reinterpret_cast<juce::PixelARGB*>(bd.getLinePointer(y));
                for (int x = 0; x < bd.width; ++x)
                {
                    auto p = row[x];
                    const uint8_t a = p.getAlpha();
                    if (a < 220) continue; // Preserve transparent shadow-catcher halo untouched!
                    const float af = static_cast<float>(a);
                    const float lum = static_cast<float>(p.getRed() + p.getGreen() + p.getBlue()) / (3.0f * std::max(1.0f, af));
                    // Tint pearlescent top cap & highlights toward vermilion-orange while preserving dark fluted rim & indicator!
                    if (lum < 0.30f) continue;
                    const float mask = juce::jlimit(0.0f, 1.0f, (lum - 0.30f) * 2.4f);
                    const uint8_t nr = static_cast<uint8_t>(juce::jlimit(0, static_cast<int>(a), static_cast<int>(p.getRed()   * (1.0f + mask * (tr - 1.0f)))));
                    const uint8_t ng = static_cast<uint8_t>(juce::jlimit(0, static_cast<int>(a), static_cast<int>(p.getGreen() * (1.0f + mask * (tg - 1.0f)))));
                    const uint8_t nb = static_cast<uint8_t>(juce::jlimit(0, static_cast<int>(a), static_cast<int>(p.getBlue()  * (1.0f + mask * (tb - 1.0f)))));
                    row[x] = juce::PixelARGB(a, nr, ng, nb);
                }
            }
            juce::ImageCache::addImageToCache(strip, hash);
        }

        const int frameW = strip.getWidth();
        const int frameH = frameW;
        const int numFrames = std::max(1, strip.getHeight() / std::max(1, frameH));
        const int frameIdx = juce::jlimit(0, numFrames - 1,
            static_cast<int>(std::round(juce::jlimit(0.0f, 1.0f, norm01) * static_cast<float>(numFrames - 1))));

        const float drawSize = diam * shadowPadScale;
        const int dstX = static_cast<int>(std::round(cx - drawSize * 0.5f));
        const int dstY = static_cast<int>(std::round(cy - drawSize * 0.5f));
        const int dstS = std::max(4, static_cast<int>(std::round(drawSize)));

        g.setOpacity(1.0f);
        g.setImageResamplingQuality(juce::Graphics::highResamplingQuality);
        g.drawImage(strip, dstX, dstY, dstS, dstS, 0, frameIdx * frameH, frameW, frameH);
    }

    // Draw a sculpted 3D console fader cap (matching exact preset color or auto-tinting neutral white!)
    static void drawSaddleFader(juce::Graphics& g, juce::Rectangle<float> capRect, juce::Colour accentCol)
    {
        const float r = accentCol.getFloatRed(), gr = accentCol.getFloatGreen(), b = accentCol.getFloatBlue();
        const float bri = accentCol.getBrightness(), sat = accentCol.getSaturation();

        // Expand slightly so Blender ShadowCatcher cast shadow falls softly onto deck below cap!
        auto dst = capRect.expanded(capRect.getWidth() * 0.14f, capRect.getHeight() * 0.18f);

        FaderId id = FaderSaddleNeutral;
        bool useTint = false;
        if (bri < 0.34f && sat < 0.35f)                   id = FaderSaddleDark;
        else if (bri > 0.72f && sat < 0.25f)              id = FaderSaddleWhite;
        else if (gr > 0.45f && r < 0.35f && b < 0.50f)    id = FaderSaddleGreen;
        else if (r > 0.58f && gr < 0.32f && b < 0.32f)    id = FaderSaddleRed;
        else if (r > 0.65f && gr > 0.50f && b < 0.35f)    id = FaderSaddleYellow;
        else                                              useTint = true;

        g.setOpacity(1.0f);
        g.setImageResamplingQuality(juce::Graphics::highResamplingQuality);
        if (!useTint)
        {
            const auto& img = getFader(id);
            if (img.isValid()) g.drawImage(img, dst);
        }
        else
        {
            drawTintedFader(g, dst, accentCol);
        }
    }

    static void drawSh101Fader(juce::Graphics& g, juce::Rectangle<float> capRect, juce::Colour accentCol)
    {
        const bool isGreen = (accentCol.getFloatGreen() > accentCol.getFloatRed() * 1.15f);
        const auto& img = getFader(isGreen ? FaderSh101Green : FaderSh101Orange);
        if (!img.isValid()) return;
        auto dst = capRect.expanded(capRect.getWidth() * 0.18f, capRect.getHeight() * 0.12f);
        g.setOpacity(1.0f);
        g.setImageResamplingQuality(juce::Graphics::highResamplingQuality);
        g.drawImage(img, dst);
    }

    static void drawHorizFader(juce::Graphics& g, juce::Rectangle<float> capRect)
    {
        const auto& img = getFader(FaderHorizIvory);
        if (!img.isValid()) return;
        auto dst = capRect.expanded(capRect.getWidth() * 0.18f, capRect.getHeight() * 0.14f);
        g.setOpacity(1.0f);
        g.setImageResamplingQuality(juce::Graphics::highResamplingQuality);
        g.drawImage(img, dst);
    }

    // Draw a 3D Chrome-Bezel Convex Jewel Glass LED (auto-matched to color family!)
    static void drawDomeLed(juce::Graphics& g, float cx, float cy, float r, juce::Colour col, bool lit)
    {
        const float cr = col.getFloatRed(), cg = col.getFloatGreen(), cb = col.getFloatBlue();
        LedId id = lit ? LedRedOn : LedRedOff;
        if (cb > cr * 1.25f && cb > 0.45f)                    id = lit ? LedCyanOn  : LedCyanOff;
        else if (cg > cr * 1.25f && cg > 0.45f)               id = lit ? LedGreenOn : LedGreenOff;
        else if (cr > 0.65f && cg > 0.40f && cb < 0.35f)      id = lit ? LedAmberOn : LedAmberOff;

        if (lit)
        {
            // Tight realistic optical reflection around chrome bezel (never giant overlapping circle!)
            const float gr = r * 2.15f;
            juce::ColourGradient halo(col.withAlpha(0.38f), cx, cy,
                                      col.withAlpha(0.0f), cx + gr, cy + gr, true);
            g.setGradientFill(halo);
            g.fillEllipse(cx - gr, cy - gr, gr * 2.0f, gr * 2.0f);
        }

        const auto& img = getLed(id);
        if (!img.isValid()) return;
        const float drawD = r * 2.65f; // Includes chrome bezel + subtle shadow rim
        g.setOpacity(1.0f);
        g.setImageResamplingQuality(juce::Graphics::highResamplingQuality);
        g.drawImage(img, juce::Rectangle<float>(cx - drawD * 0.5f, cy - drawD * 0.5f, drawD, drawD));
    }

    // Draw a 3D Counterbored Stainless Phillips Pan-Head Machine Screw
    static void drawScrew(juce::Graphics& g, float cx, float cy, float r)
    {
        const auto& img = getMisc(ScrewPhillips);
        if (!img.isValid()) return;
        const float drawD = r * 2.45f;
        g.setOpacity(1.0f);
        g.setImageResamplingQuality(juce::Graphics::highResamplingQuality);
        g.drawImage(img, juce::Rectangle<float>(cx - drawD * 0.5f, cy - drawD * 0.5f, drawD, drawD));
    }

    // Draw a 3D Switchcraft 1/4" Chrome Hex-Nut (or Vintage Moog Nickel-Brass) Patchbay Jack
    static void drawPatchJack(juce::Graphics& g, float cx, float cy, float r, bool moogStyle = false)
    {
        const auto& img = getMisc(moogStyle ? JackMoog : JackHex);
        if (!img.isValid()) return;
        const float drawD = r * 2.35f;
        g.setOpacity(1.0f);
        g.setImageResamplingQuality(juce::Graphics::highResamplingQuality);
        g.drawImage(img, juce::Rectangle<float>(cx - drawD * 0.5f, cy - drawD * 0.5f, drawD, drawD));
    }

private:
    static void drawTintedFader(juce::Graphics& g, juce::Rectangle<float> dst, juce::Colour tintCol)
    {
        const auto& base = getFader(FaderSaddleNeutral);
        if (!base.isValid()) return;
        const int64_t hash = (static_cast<int64_t>(0x5FAD) << 32) | static_cast<int64_t>(tintCol.getARGB());
        juce::Image tinted = juce::ImageCache::getFromHashCode(hash);
        if (!tinted.isValid())
        {
            tinted = base.createCopy();
            juce::Image::BitmapData bd(tinted, juce::Image::BitmapData::readWrite);
            const float tr = juce::jlimit(0.08f, 1.15f, tintCol.getFloatRed());
            const float tg = juce::jlimit(0.08f, 1.15f, tintCol.getFloatGreen());
            const float tb = juce::jlimit(0.08f, 1.15f, tintCol.getFloatBlue());
            for (int y = 0; y < bd.height; ++y)
            {
                auto* row = reinterpret_cast<juce::PixelARGB*>(bd.getLinePointer(y));
                // Keep crisp center horizontal stripe bright white!
                const bool inStripe = (std::abs(y - bd.height / 2) <= bd.height / 14);
                for (int x = 0; x < bd.width; ++x)
                {
                    auto p = row[x];
                    const uint8_t a = p.getAlpha();
                    if (a == 0) continue;
                    const float af = static_cast<float>(a);
                    const float lum = static_cast<float>(p.getRed() + p.getGreen() + p.getBlue()) / (3.0f * std::max(1.0f, af));
                    // Preserve dark shadow & bright center stripe
                    if (inStripe && lum > 0.72f) continue;
                    const float mask = juce::jlimit(0.0f, 1.0f, (lum - 0.10f) * 2.5f);
                    const uint8_t nr = static_cast<uint8_t>(juce::jlimit(0, static_cast<int>(a), static_cast<int>(p.getRed()   * (1.0f + mask * (tr - 1.0f)))));
                    const uint8_t ng = static_cast<uint8_t>(juce::jlimit(0, static_cast<int>(a), static_cast<int>(p.getGreen() * (1.0f + mask * (tg - 1.0f)))));
                    const uint8_t nb = static_cast<uint8_t>(juce::jlimit(0, static_cast<int>(a), static_cast<int>(p.getBlue()  * (1.0f + mask * (tb - 1.0f)))));
                    row[x] = juce::PixelARGB(a, nr, ng, nb);
                }
            }
            juce::ImageCache::addImageToCache(tinted, hash);
        }
        g.setOpacity(1.0f);
        g.setImageResamplingQuality(juce::Graphics::highResamplingQuality);
        g.drawImage(tinted, dst);
    }

    static std::array<juce::Image, KnobCount> loadKnobStrips()
    {
        using namespace LarusHwAssets;
        auto ld = [](const void* d, int s) { return juce::ImageCache::getFromMemory(d, s); };
        return {{
            ld(knob_moog_strip_png,          knob_moog_strip_pngSize),
            ld(knob_oberheim_strip_png,      knob_oberheim_strip_pngSize),
            ld(knob_korg_strip_png,          knob_korg_strip_pngSize),
            ld(knob_prophet_black_strip_png, knob_prophet_black_strip_pngSize),
            ld(knob_prophet_white_strip_png, knob_prophet_white_strip_pngSize),
            ld(knob_tb303_strip_png,         knob_tb303_strip_pngSize),
            ld(knob_tb303_bar_strip_png,     knob_tb303_bar_strip_pngSize),
            ld(knob_sh101_strip_png,         knob_sh101_strip_pngSize),
            ld(knob_polysix_strip_png,       knob_polysix_strip_pngSize),
            ld(knob_synclavier_strip_png,    knob_synclavier_strip_pngSize),
            ld(knob_larus_dark_strip_png,    knob_larus_dark_strip_pngSize)
        }};
    }

    static std::array<juce::Image, FaderCount> loadFaders()
    {
        using namespace LarusHwAssets;
        auto ld = [](const void* d, int s) { return juce::ImageCache::getFromMemory(d, s); };
        return {{
            ld(fader_saddle_dark_png,    fader_saddle_dark_pngSize),
            ld(fader_saddle_white_png,   fader_saddle_white_pngSize),
            ld(fader_saddle_green_png,   fader_saddle_green_pngSize),
            ld(fader_saddle_red_png,     fader_saddle_red_pngSize),
            ld(fader_saddle_yellow_png,  fader_saddle_yellow_pngSize),
            ld(fader_saddle_neutral_png, fader_saddle_neutral_pngSize),
            ld(fader_sh101_orange_png,   fader_sh101_orange_pngSize),
            ld(fader_sh101_green_png,    fader_sh101_green_pngSize),
            ld(fader_horiz_ivory_png,    fader_horiz_ivory_pngSize)
        }};
    }

    static std::array<juce::Image, LedCount> loadLeds()
    {
        using namespace LarusHwAssets;
        auto ld = [](const void* d, int s) { return juce::ImageCache::getFromMemory(d, s); };
        return {{
            ld(led_red_off_png,   led_red_off_pngSize),
            ld(led_red_on_png,    led_red_on_pngSize),
            ld(led_amber_off_png, led_amber_off_pngSize),
            ld(led_amber_on_png,  led_amber_on_pngSize),
            ld(led_green_off_png, led_green_off_pngSize),
            ld(led_green_on_png,  led_green_on_pngSize),
            ld(led_cyan_off_png,  led_cyan_off_pngSize),
            ld(led_cyan_on_png,   led_cyan_on_pngSize)
        }};
    }

    static std::array<juce::Image, MiscCount> loadMisc()
    {
        using namespace LarusHwAssets;
        auto ld = [](const void* d, int s) { return juce::ImageCache::getFromMemory(d, s); };
        return {{
            ld(hw_screw_phillips_png, hw_screw_phillips_pngSize),
            ld(hw_jack_hex_png,       hw_jack_hex_pngSize),
            ld(hw_jack_moog_png,      hw_jack_moog_pngSize)
        }};
    }
};

} // namespace larus
