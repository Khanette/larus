#pragma once
#include <juce_graphics/juce_graphics.h>
#include "LarusButtonAssets.h"
#include <array>
#include <cmath>

namespace larus
{

// ============================================================================
// ArturiaButtonSprites: Real Blender 4.3 Cycles OptiX Ray-Traced 3D Hardware
// Button Sprite Bank (Embedded via BinaryData, Zero-Latency ImageCache!)
// ============================================================================
class ArturiaButtonSprites
{
public:
    enum SpriteId
    {
        ProphetDarkOff = 0, ProphetDarkOn,
        ProphetWhiteOff,    ProphetWhiteOn,
        ProphetRedOff,      ProphetRedOn,

        JupOrangeOff, JupOrangeOn,
        JupYellowOff, JupYellowOn,
        JupWhiteOff,  JupWhiteOn,
        JupGreenOff,  JupGreenOn,
        JupBlueOff,   JupBlueOn,
        JupCyanOff,   JupCyanOn,

        Cs80YellowOff, Cs80YellowOn,
        Cs80RedOff,    Cs80RedOn,
        Cs80WhiteOff,  Cs80WhiteOn,
        Cs80TealOff,   Cs80TealOn,

        RockerRedOff,   RockerRedOn,
        RockerBlueOff,  RockerBlueOn,
        RockerWhiteOff, RockerWhiteOn,

        ToggleUp, ToggleDown,

        Tb303Off, Tb303On,
        Sh101Off, Sh101On,
        SlideUp,  SlideDown,

        Dx7Off, Dx7On,
        OrkRedOff, OrkRedOn,

        M1RoundOff, M1RoundRed, M1RoundBlue, M1RoundLime,
        PillOff, PillOn,

        PpgIvoryOff, PpgCyanOn,

        WideDarkOff,  WideDarkOn,
        WideCreamOff, WideCreamOn,

        SpriteCount
    };

    static const juce::Image& get(SpriteId id)
    {
        static const std::array<juce::Image, SpriteCount> kImgs = loadAll();
        return kImgs[static_cast<size_t>(juce::jlimit(0, static_cast<int>(SpriteCount) - 1, static_cast<int>(id)))];
    }

    // Draw a real Blender Cycles 3D hardware button sprite with high-quality resampling,
    // optional subtle hover lift, and tight bezel-hugging optical light spill (never overlapping neighbors!)
    static void draw(juce::Graphics& g,
                     juce::Rectangle<float> bounds,
                     SpriteId id,
                     bool hovered = false,
                     bool opticalBloom = false,
                     juce::Colour bloomCol = juce::Colours::transparentBlack)
    {
        if (opticalBloom && !bloomCol.isTransparent())
        {
            const bool isRound = (id == M1RoundRed || id == M1RoundBlue || id == M1RoundLime);
            if (isRound)
            {
                const float cx = bounds.getCentreX();
                const float cy = bounds.getCentreY();
                const float rad = std::min(bounds.getWidth(), bounds.getHeight()) * 0.58f;
                juce::ColourGradient halo(bloomCol.withAlpha(0.28f), cx, cy,
                                          bloomCol.withAlpha(0.0f), cx + rad, cy + rad, true);
                g.setGradientFill(halo);
                g.fillEllipse(cx - rad, cy - rad, rad * 2.0f, rad * 2.0f);
            }
            else
            {
                g.setColour(bloomCol.withAlpha(0.08f));
                g.fillRoundedRectangle(bounds.expanded(2.5f), 4.5f);
                g.setColour(bloomCol.withAlpha(0.16f));
                g.fillRoundedRectangle(bounds.expanded(1.0f), 3.5f);
            }
        }

        const auto& img = get(id);
        if (!img.isValid()) return;
        g.setOpacity(1.0f);
        g.setImageResamplingQuality(juce::Graphics::highResamplingQuality);
        g.drawImage(img, bounds);

        if (hovered)
        {
            g.setColour(juce::Colours::white.withAlpha(0.08f));
            g.fillRoundedRectangle(bounds.reduced(bounds.getWidth() * 0.12f, bounds.getHeight() * 0.12f), 2.5f);
        }
    }

    // 3-Slice horizontal stretch for wide console buttons (keeps left/right 3D chamfers crisp at ANY aspect ratio!)
    static void drawWide3Slice(juce::Graphics& g,
                               juce::Rectangle<float> bounds,
                               SpriteId id,
                               bool hovered = false)
    {
        const auto& img = get(id);
        if (!img.isValid()) return;
        g.setOpacity(1.0f);
        g.setImageResamplingQuality(juce::Graphics::highResamplingQuality);

        const float srcW = static_cast<float>(img.getWidth());
        const float srcH = static_cast<float>(img.getHeight());
        const float dstW = bounds.getWidth();
        const float dstH = bounds.getHeight();
        if (dstH <= 1.0f || dstW <= 1.0f) return;

        // If aspect ratio is close to native sprite (<= 2.15:1), draw directly without slicing
        if (dstW / dstH <= (srcW / srcH) * 1.12f)
        {
            g.drawImage(img, bounds);
        }
        else
        {
            const int srcCapPx = static_cast<int>(srcW * 0.24f);
            const int srcMidPx = std::max(1, img.getWidth() - srcCapPx * 2);
            const float dstCapW = std::min(dstW * 0.36f, dstH * (static_cast<float>(srcCapPx) / srcH));
            const float dstMidW = std::max(0.0f, dstW - dstCapW * 2.0f);

            const float x0 = bounds.getX();
            const float y0 = bounds.getY();
            // Left chamfer cap
            g.drawImage(img, static_cast<int>(std::round(x0)), static_cast<int>(std::round(y0)),
                        static_cast<int>(std::round(dstCapW)), static_cast<int>(std::round(dstH)),
                        0, 0, srcCapPx, img.getHeight());
            // Center seamless stretchable body
            if (dstMidW > 0.5f)
            {
                const int midX = static_cast<int>(std::round(x0 + dstCapW));
                const int rightX = static_cast<int>(std::round(x0 + dstW - dstCapW));
                g.drawImage(img, midX, static_cast<int>(std::round(y0)),
                            std::max(1, rightX - midX), static_cast<int>(std::round(dstH)),
                            srcCapPx, 0, srcMidPx, img.getHeight());
            }
            // Right chamfer cap
            const int rightX = static_cast<int>(std::round(x0 + dstW - dstCapW));
            const int endX   = static_cast<int>(std::round(x0 + dstW));
            g.drawImage(img, rightX, static_cast<int>(std::round(y0)),
                        std::max(1, endX - rightX), static_cast<int>(std::round(dstH)),
                        img.getWidth() - srcCapPx, 0, srcCapPx, img.getHeight());
        }

        if (hovered)
        {
            g.setColour(juce::Colours::white.withAlpha(0.08f));
            g.fillRoundedRectangle(bounds.reduced(3.0f, 2.0f), 2.5f);
        }
    }

    // Multiply-tinted Blender Cycles neutral sprite (used for DX7 color-coded embossed membranes & accented action pads!)
    static void drawTinted(juce::Graphics& g,
                           juce::Rectangle<float> bounds,
                           SpriteId id,
                           juce::Colour tintCol,
                           bool hovered = false)
    {
        const auto& base = get(id);
        if (!base.isValid()) return;

        // Tiny per-color cached tinted sprite via JUCE ImageCache key hash (0% idle CPU!)
        const int64_t hash = (static_cast<int64_t>(id) << 33) | static_cast<int64_t>(tintCol.getARGB()) | (hovered ? (1ll << 32) : 0ll);
        juce::Image tinted = juce::ImageCache::getFromHashCode(hash);
        if (!tinted.isValid())
        {
            tinted = base.createCopy();
            juce::Image::BitmapData bd(tinted, juce::Image::BitmapData::readWrite);
            const float tr = juce::jlimit(0.0f, 1.25f, tintCol.getFloatRed()   * (hovered ? 1.09f : 1.0f));
            const float tg = juce::jlimit(0.0f, 1.25f, tintCol.getFloatGreen() * (hovered ? 1.09f : 1.0f));
            const float tb = juce::jlimit(0.0f, 1.25f, tintCol.getFloatBlue()  * (hovered ? 1.09f : 1.0f));
            for (int y = 0; y < bd.height; ++y)
            {
                auto* row = reinterpret_cast<juce::PixelARGB*>(bd.getLinePointer(y));
                for (int x = 0; x < bd.width; ++x)
                {
                    auto p = row[x];
                    const uint8_t a = p.getAlpha();
                    if (a == 0) continue;
                    // Preserve dark shadows & bright specular highlights while tinting midtones cleanly!
                    const int r = static_cast<int>(p.getRed());
                    const int gC = static_cast<int>(p.getGreen());
                    const int b = static_cast<int>(p.getBlue());
                    // Only tint the bright polyester body (leave pitch-black rim crease neutral!)
                    const float lum = static_cast<float>(r + gC + b) / (3.0f * std::max(1.0f, static_cast<float>(a)));
                    const float mask = juce::jlimit(0.0f, 1.0f, (lum - 0.14f) * 3.0f);
                    const float mr = 1.0f + mask * (tr - 1.0f);
                    const float mg = 1.0f + mask * (tg - 1.0f);
                    const float mb = 1.0f + mask * (tb - 1.0f);
                    const uint8_t nr = static_cast<uint8_t>(juce::jlimit(0, static_cast<int>(a), static_cast<int>(r * mr)));
                    const uint8_t ng = static_cast<uint8_t>(juce::jlimit(0, static_cast<int>(a), static_cast<int>(gC * mg)));
                    const uint8_t nb = static_cast<uint8_t>(juce::jlimit(0, static_cast<int>(a), static_cast<int>(b * mb)));
                    row[x] = juce::PixelARGB(a, nr, ng, nb);
                }
            }
            juce::ImageCache::addImageToCache(tinted, hash);
        }
        g.setOpacity(1.0f);
        g.setImageResamplingQuality(juce::Graphics::highResamplingQuality);
        g.drawImage(tinted, bounds);
    }

    static SpriteId matchProphet(juce::Colour c, bool on) noexcept
    {
        if (c.getBrightness() > 0.56f && c.getSaturation() < 0.35f)
            return on ? ProphetWhiteOn : ProphetWhiteOff;
        if (c.getFloatRed() > 0.42f && c.getFloatRed() > c.getFloatBlue() * 1.8f && c.getFloatRed() > c.getFloatGreen() * 1.6f)
            return on ? ProphetRedOn : ProphetRedOff;
        return on ? ProphetDarkOn : ProphetDarkOff;
    }

    static SpriteId matchJupiter(juce::Colour c, bool on) noexcept
    {
        const float r = c.getFloatRed(), g = c.getFloatGreen(), b = c.getFloatBlue();
        if (c.getSaturation() < 0.22f) return on ? JupWhiteOn  : JupWhiteOff;
        if (r > 0.65f && g > 0.60f && b < 0.45f) return on ? JupYellowOn : JupYellowOff;
        if (r > 0.55f && g < 0.60f && b < 0.45f) return on ? JupOrangeOn : JupOrangeOff;
        if (g > 0.45f && r < 0.45f && b < 0.55f) return on ? JupGreenOn  : JupGreenOff;
        if (b > 0.55f && g > 0.45f)              return on ? JupCyanOn   : JupCyanOff;
        return on ? JupBlueOn : JupBlueOff;
    }

    static SpriteId matchCs80(juce::Colour c, bool on) noexcept
    {
        const float r = c.getFloatRed(), g = c.getFloatGreen(), b = c.getFloatBlue();
        if (c.getSaturation() < 0.22f)           return on ? Cs80WhiteOn  : Cs80WhiteOff;
        if (r > 0.55f && g > 0.45f && b < 0.45f) return on ? Cs80YellowOn : Cs80YellowOff;
        if (r > 0.45f && g < 0.40f)              return on ? Cs80RedOn    : Cs80RedOff;
        return on ? Cs80TealOn : Cs80TealOff;
    }

    static SpriteId matchRocker(juce::Colour c, bool on) noexcept
    {
        if (c.getSaturation() < 0.22f && c.getBrightness() > 0.45f) return on ? RockerWhiteOn : RockerWhiteOff;
        if (c.getFloatBlue() > c.getFloatRed() * 1.25f)             return on ? RockerBlueOn  : RockerBlueOff;
        return on ? RockerRedOn : RockerRedOff;
    }

    static SpriteId matchM1Round(juce::Colour ledCol, bool on) noexcept
    {
        if (!on) return M1RoundOff;
        if (ledCol.getFloatGreen() > 0.65f && ledCol.getFloatBlue() < 0.55f) return M1RoundLime;
        if (ledCol.getFloatBlue()  > ledCol.getFloatRed() * 1.25f)           return M1RoundBlue;
        return M1RoundRed;
    }

private:
    static std::array<juce::Image, SpriteCount> loadAll()
    {
        using namespace LarusBtnAssets;
        auto ld = [](const void* data, int size) { return juce::ImageCache::getFromMemory(data, size); };
        return {{
            ld(btn_prophet_dark_off_png,   btn_prophet_dark_off_pngSize),
            ld(btn_prophet_dark_on_png,    btn_prophet_dark_on_pngSize),
            ld(btn_prophet_white_off_png,  btn_prophet_white_off_pngSize),
            ld(btn_prophet_white_on_png,   btn_prophet_white_on_pngSize),
            ld(btn_prophet_red_off_png,    btn_prophet_red_off_pngSize),
            ld(btn_prophet_red_on_png,     btn_prophet_red_on_pngSize),

            ld(btn_jupiter_orange_off_png, btn_jupiter_orange_off_pngSize),
            ld(btn_jupiter_orange_on_png,  btn_jupiter_orange_on_pngSize),
            ld(btn_jupiter_yellow_off_png, btn_jupiter_yellow_off_pngSize),
            ld(btn_jupiter_yellow_on_png,  btn_jupiter_yellow_on_pngSize),
            ld(btn_jupiter_white_off_png,  btn_jupiter_white_off_pngSize),
            ld(btn_jupiter_white_on_png,   btn_jupiter_white_on_pngSize),
            ld(btn_jupiter_green_off_png,  btn_jupiter_green_off_pngSize),
            ld(btn_jupiter_green_on_png,   btn_jupiter_green_on_pngSize),
            ld(btn_jupiter_blue_off_png,   btn_jupiter_blue_off_pngSize),
            ld(btn_jupiter_blue_on_png,    btn_jupiter_blue_on_pngSize),
            ld(btn_jupiter_cyan_off_png,   btn_jupiter_cyan_off_pngSize),
            ld(btn_jupiter_cyan_on_png,    btn_jupiter_cyan_on_pngSize),

            ld(btn_cs80_yellow_off_png,    btn_cs80_yellow_off_pngSize),
            ld(btn_cs80_yellow_on_png,     btn_cs80_yellow_on_pngSize),
            ld(btn_cs80_red_off_png,       btn_cs80_red_off_pngSize),
            ld(btn_cs80_red_on_png,        btn_cs80_red_on_pngSize),
            ld(btn_cs80_white_off_png,     btn_cs80_white_off_pngSize),
            ld(btn_cs80_white_on_png,      btn_cs80_white_on_pngSize),
            ld(btn_cs80_teal_off_png,      btn_cs80_teal_off_pngSize),
            ld(btn_cs80_teal_on_png,       btn_cs80_teal_on_pngSize),

            ld(btn_rocker_red_off_png,     btn_rocker_red_off_pngSize),
            ld(btn_rocker_red_on_png,      btn_rocker_red_on_pngSize),
            ld(btn_rocker_blue_off_png,    btn_rocker_blue_off_pngSize),
            ld(btn_rocker_blue_on_png,     btn_rocker_blue_on_pngSize),
            ld(btn_rocker_white_off_png,   btn_rocker_white_off_pngSize),
            ld(btn_rocker_white_on_png,    btn_rocker_white_on_pngSize),

            ld(btn_toggle_up_png,          btn_toggle_up_pngSize),
            ld(btn_toggle_down_png,        btn_toggle_down_pngSize),

            ld(btn_tb303_off_png,          btn_tb303_off_pngSize),
            ld(btn_tb303_on_png,           btn_tb303_on_pngSize),
            ld(btn_sh101_off_png,          btn_sh101_off_pngSize),
            ld(btn_sh101_on_png,           btn_sh101_on_pngSize),
            ld(btn_slide_up_png,           btn_slide_up_pngSize),
            ld(btn_slide_down_png,         btn_slide_down_pngSize),

            ld(btn_dx7_off_png,            btn_dx7_off_pngSize),
            ld(btn_dx7_on_png,             btn_dx7_on_pngSize),
            ld(btn_ork_red_off_png,        btn_ork_red_off_pngSize),
            ld(btn_ork_red_on_png,         btn_ork_red_on_pngSize),

            ld(btn_m1_round_off_png,       btn_m1_round_off_pngSize),
            ld(btn_m1_round_red_png,       btn_m1_round_red_pngSize),
            ld(btn_m1_round_blue_png,      btn_m1_round_blue_pngSize),
            ld(btn_m1_round_lime_png,      btn_m1_round_lime_pngSize),
            ld(btn_pill_off_png,           btn_pill_off_pngSize),
            ld(btn_pill_on_png,            btn_pill_on_pngSize),

            ld(btn_ppg_ivory_off_png,      btn_ppg_ivory_off_pngSize),
            ld(btn_ppg_cyan_on_png,        btn_ppg_cyan_on_pngSize),

            ld(btn_wide_dark_off_png,      btn_wide_dark_off_pngSize),
            ld(btn_wide_dark_on_png,       btn_wide_dark_on_pngSize),
            ld(btn_wide_cream_off_png,     btn_wide_cream_off_pngSize),
            ld(btn_wide_cream_on_png,      btn_wide_cream_on_pngSize)
        }};
    }
};

} // namespace larus
