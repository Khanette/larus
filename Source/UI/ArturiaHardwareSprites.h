#pragma once
#include <juce_graphics/juce_graphics.h>
#include "LarusHardwareAssets.h"
#include "LarusTextureAssets.h"
#include <array>
#include <vector>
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

    public:
    // =========================================================================
    // QUIXEL-MEGASCANS-GRADE PHOTOGRAMMETRY PBR WOOD & METAL SURFACE ENGINE
    // Shared statically across all instances (0 extra RAM per additional track!)
    // =========================================================================
    enum PbrSurfaceId
    {
        SurfWoodWalnut = 0,
        SurfWoodBeech,
        SurfMetalBrushed,
        SurfMetalPowder,
        SurfMetalTolex,
        SurfCount
    };

    struct PbrSurfaceMap
    {
        int w = 0, h = 0;
        std::vector<uint8_t> r, g, b, lum;
        float meanLum = 0.5f;
        float invStdLum = 1.0f;

        bool valid() const noexcept { return w > 16 && h > 16 && lum.size() == static_cast<size_t>(w * h); }
    };

    static const PbrSurfaceMap& getPbrSurface(PbrSurfaceId id)
    {
        static const std::array<PbrSurfaceMap, SurfCount> kMaps = loadPbrSurfaces();
        return kMaps[static_cast<size_t>(juce::jlimit(0, static_cast<int>(SurfCount) - 1, static_cast<int>(id)))];
    }

    // Photogrammetry-Scanned Hardwood Shader (American Black Walnut & European Beech + Micro-Normal Pore Relighting + Satin Oil Crown!)
    static void renderPbrWood(juce::Image& img, juce::Rectangle<int> rect,
                              juce::Colour lightWood, juce::Colour midWood, juce::Colour darkWood,
                              bool vertical, uint32_t seed)
    {
        auto r = rect.getIntersection(img.getBounds());
        if (r.isEmpty()) return;

        // Auto-select authentic wood species: light blonde woods -> European Beech, warm/dark hardwoods -> American Black Walnut!
        const bool isBlonde = (midWood.getBrightness() > 0.55f);
        const auto& surf = getPbrSurface(isBlonde ? SurfWoodBeech : SurfWoodWalnut);
        if (!surf.valid()) return;

        juce::Image::BitmapData bd(img, juce::Image::BitmapData::readWrite);
        const float rL = lightWood.getFloatRed(), gL = lightWood.getFloatGreen(), bL = lightWood.getFloatBlue();
        const float rM = midWood.getFloatRed(),   gM = midWood.getFloatGreen(),   bM = midWood.getFloatBlue();
        const float rD = darkWood.getFloatRed(),  gD = darkWood.getFloatGreen(),  bD = darkWood.getFloatBlue();
        const float rw = std::max(1.0f, static_cast<float>(r.getWidth()));
        const float rh = std::max(1.0f, static_cast<float>(r.getHeight()));

        const int tw = surf.w;
        const int th = surf.h;
        const int ox = static_cast<int>((seed * 197u + 31u) % static_cast<uint32_t>(tw));
        const int oy = static_cast<int>((seed * 389u + 73u) % static_cast<uint32_t>(th));
        const bool flipU = (seed & 1u) != 0u;
        const bool flipV = (seed & 2u) != 0u;
        const float inv255 = 1.0f / 255.0f;

        for (int y = r.getY(); y < r.getBottom(); ++y)
        {
            const float ny = static_cast<float>(y - r.getY()) / rh;
            uint8_t* rowPtr = bd.getLinePointer(y);
            for (int x = r.getX(); x < r.getRight(); ++x)
            {
                const float nx = static_cast<float>(x - r.getX()) / rw;

                // Seamless toroidal sample coordinate with fine 1.25x furniture-grade macro scale & per-board seed offset!
                int rawU = ((vertical ? (y - r.getY()) : (x - r.getX())) * 5) >> 2;
                int rawV = ((vertical ? (x - r.getX()) : (y - r.getY())) * 5) >> 2;
                int u = (flipU ? (tw - 1 - (rawU % tw)) : (rawU % tw));
                int v = (flipV ? (th - 1 - (rawV % th)) : (rawV % th));
                u = (u + ox) % tw;
                v = (v + oy) % th;

                const size_t idx  = static_cast<size_t>(v * tw + u);
                const size_t idxU1 = static_cast<size_t>(v * tw + ((u + 1) % tw));
                const size_t idxU0 = static_cast<size_t>(v * tw + ((u + tw - 1) % tw));
                const size_t idxV1 = static_cast<size_t>(((v + 1) % th) * tw + u);
                const size_t idxV0 = static_cast<size_t>(((v + th - 1) % th) * tw + u);

                const float sr = static_cast<float>(surf.r[idx]) * inv255;
                const float sg = static_cast<float>(surf.g[idx]) * inv255;
                const float sb = static_cast<float>(surf.b[idx]) * inv255;
                const float sl = static_cast<float>(surf.lum[idx]) * inv255;

                // Real 2D micro-normal height gradient from photogrammetry scan -> subtle directional studio catchlights on open pores!
                const float du = (static_cast<float>(surf.lum[idxU1]) - static_cast<float>(surf.lum[idxU0])) * inv255;
                const float dv = (static_cast<float>(surf.lum[idxV1]) - static_cast<float>(surf.lum[idxV0])) * inv255;
                const float dScreenX = vertical ? dv : du;
                const float dScreenY = vertical ? du : dv;
                const float poreLight = juce::jlimit(0.89f, 1.12f, 1.0f + (-dScreenX * 0.42f - dScreenY * 0.56f) * 0.92f);

                // Luminance-normalized species color grading (hand-rubbed satin oiled hardwood contrast, zero cartoon stripes!)
                const float z = (sl - surf.meanLum) * surf.invStdLum;
                const float t = juce::jlimit(0.0f, 1.0f, 0.50f + z * 0.195f);
                float cr, cg, cb;
                if (t < 0.5f)
                {
                    const float k = t * 2.0f;
                    cr = rD + (rM - rD) * k; cg = gD + (gM - gD) * k; cb = bD + (bM - bD) * k;
                }
                else
                {
                    const float k = (t - 0.5f) * 2.0f;
                    cr = rM + (rL - rM) * k; cg = gM + (gL - gM) * k; cb = bM + (bL - bM) * k;
                }
                // Preserve natural organic photogrammetry micro-hue richness from the scan!
                cr += (sr - sl) * 0.24f;
                cg += (sg - sl) * 0.24f;
                cb += (sb - sl) * 0.24f;

                // 3D Sculpted Rounded-Bevel Hardwood Profile + Warm Satin Oil Specular Crown!
                const float edgeCoord = vertical ? nx : ny;
                float bevelShade = 1.0f;
                float specCrown = 0.0f;
                if (edgeCoord < 0.17f)
                {
                    const float k = edgeCoord / 0.17f;
                    bevelShade = 0.66f + k * 0.40f;
                    specCrown = 0.088f * std::exp(-std::pow((k - 0.72f) * 4.4f, 2.0f));
                }
                else if (edgeCoord > 0.81f)
                {
                    const float k = (edgeCoord - 0.81f) / 0.19f;
                    bevelShade = 1.0f - k * 0.44f;
                }

                // Overhead warm studio softbox keylight
                const float studioSpot = 0.88f + 0.19f * std::exp(-std::pow((nx - 0.38f) * 1.70f, 2.0f) - std::pow((ny - 0.22f) * 1.50f, 2.0f));
                const float totalShade = bevelShade * studioSpot * poreLight;

                auto* px = rowPtr + x * bd.pixelStride;
                auto outCol = juce::Colour::fromFloatRGBA(
                    juce::jlimit(0.0f, 1.0f, cr * totalShade + specCrown * 1.05f),
                    juce::jlimit(0.0f, 1.0f, cg * totalShade + specCrown * 0.86f),
                    juce::jlimit(0.0f, 1.0f, cb * totalShade + specCrown * 0.62f), 1.0f);
                reinterpret_cast<juce::PixelRGB*>(px)->set(outCol.getPixelARGB());
            }
        }
    }

    // Photogrammetry-Scanned Metal / Powder-Coat Steel / Pebbled Tolex PBR Shader (Micro-Normal Relit + Anisotropic Studio Sheen!)
    static void renderPbrMetal(juce::Image& img, juce::Rectangle<int> rect,
                               juce::Colour topCol, juce::Colour botCol,
                               bool brushedAlum, float grainStrength, uint32_t seed)
    {
        auto r = rect.getIntersection(img.getBounds());
        if (r.isEmpty()) return;

        const bool isTolex = (!brushedAlum && grainStrength >= 0.048f);
        const auto& surf = getPbrSurface(brushedAlum ? SurfMetalBrushed : (isTolex ? SurfMetalTolex : SurfMetalPowder));
        if (!surf.valid()) return;

        juce::Image::BitmapData bd(img, juce::Image::BitmapData::readWrite);
        const float rT = topCol.getFloatRed(), gT = topCol.getFloatGreen(), bT = topCol.getFloatBlue();
        const float rB = botCol.getFloatRed(), gB = botCol.getFloatGreen(), bB = botCol.getFloatBlue();
        const float rw = std::max(1.0f, static_cast<float>(r.getWidth()));
        const float rh = std::max(1.0f, static_cast<float>(r.getHeight()));

        const int tw = surf.w;
        const int th = surf.h;
        const int ox = static_cast<int>((seed * 173u + 19u) % static_cast<uint32_t>(tw));
        const int oy = static_cast<int>((seed * 311u + 53u) % static_cast<uint32_t>(th));
        const float inv255 = 1.0f / 255.0f;

        // Normalize caller grainStrength to physical PBR relief intensity so every synth (black, cobalt, cream, silver) looks rich & tactile!
        const float relScale = brushedAlum
            ? juce::jlimit(0.55f, 1.35f, grainStrength * 34.0f)
            : (isTolex ? juce::jlimit(0.85f, 1.45f, grainStrength * 18.0f)
                       : juce::jlimit(0.65f, 1.45f, grainStrength * 32.0f));

        for (int y = r.getY(); y < r.getBottom(); ++y)
        {
            const float ny = static_cast<float>(y - r.getY()) / rh;
            const float baseR = rT + (rB - rT) * ny;
            const float baseG = gT + (gB - gT) * ny;
            const float baseB = bT + (bB - bT) * ny;
            const float baseLum = 0.299f * baseR + 0.587f * baseG + 0.114f * baseB;

            const int v = ((y - r.getY()) + oy) % th;
            const int vM1 = (v + th - 1) % th;
            const int vP1 = (v + 1) % th;
            uint8_t* rowPtr = bd.getLinePointer(y);

            for (int x = r.getX(); x < r.getRight(); ++x)
            {
                const float nx = static_cast<float>(x - r.getX()) / rw;
                const int u = ((x - r.getX()) + ox) % tw;
                const int uM1 = (u + tw - 1) % tw;
                const int uP1 = (u + 1) % tw;

                // Dual-Softbox Arturia Studio Lighting: Overhead-left key + subtle right fill + gentle corner vignette
                const float dxK = (nx - 0.34f) * 1.46f;
                const float dyK = (ny - 0.16f) * 1.36f;
                const float keyLight  = 0.17f * std::exp(-(dxK * dxK + dyK * dyK));
                const float dxF = (nx - 0.78f) * 1.85f;
                const float dyF = (ny - 0.32f) * 1.65f;
                const float fillLight = 0.055f * std::exp(-(dxF * dxF + dyF * dyF));
                const float vigDist   = std::pow((nx - 0.5f) * 1.25f, 2.0f) + std::pow((ny - 0.45f) * 1.20f, 2.0f);
                const float vignette  = juce::jlimit(0.85f, 1.0f, 1.0f - vigDist * 0.13f);
                const float studioLight = (0.90f + keyLight + fillLight) * vignette;

                // Sample photogrammetry height & exact 2D finite-difference surface micro-normal!
                const float h0  = (static_cast<float>(surf.lum[static_cast<size_t>(v * tw + u)]) * inv255) - 0.50f;
                const float hx1 = static_cast<float>(surf.lum[static_cast<size_t>(v * tw + uP1)]) * inv255;
                const float hx0 = static_cast<float>(surf.lum[static_cast<size_t>(v * tw + uM1)]) * inv255;
                const float hy1 = static_cast<float>(surf.lum[static_cast<size_t>(vP1 * tw + u)]) * inv255;
                const float hy0 = static_cast<float>(surf.lum[static_cast<size_t>(vM1 * tw + u)]) * inv255;
                const float dx  = hx1 - hx0;
                const float dy  = hy1 - hy0;

                float albeMul = 1.0f;
                float specAdd = 0.0f;

                if (brushedAlum)
                {
                    // Silky aerospace anodized CNC brushed aluminum: refined anisotropic horizontal micro-grooves + soft specular ribbon!
                    const float anisoBump = (-dx * 0.16f - dy * 0.88f) * 0.21f * relScale;
                    const float diagSheen = 0.036f * std::exp(-std::pow((nx * 0.85f + ny * 0.35f - 0.44f) * 3.5f, 2.0f));
                    albeMul = 1.0f + h0 * (0.25f * relScale);
                    specAdd = anisoBump * (0.40f + 0.60f * baseLum) + diagSheen * (0.65f + 0.35f * (1.0f + h0 * 1.8f));
                }
                else if (isTolex)
                {
                    // Authentic vintage Levant pebbled Tolex: deep matte valleys + soft satin vinyl crest highlights!
                    const float nDotL = (-dx * 0.58f - dy * 0.74f) * 0.32f * relScale;
                    const float crest = std::max(0.0f, h0 + 0.05f);
                    albeMul = 1.0f + h0 * (1.18f * relScale);
                    specAdd = nDotL * (0.26f + 0.74f * (keyLight * 3.0f)) + crest * crest * (0.42f + 1.65f * keyLight);
                }
                else
                {
                    // Ultra-fine satin factory-baked powder-coated / bead-blasted steel (zero stucco, true Arturia V-Collection finish!)
                    const float nDotL = (-dx * 0.54f - dy * 0.66f) * 0.16f * relScale;
                    const float crest = std::max(0.0f, h0 + 0.02f);
                    albeMul = 1.0f + h0 * (0.38f * relScale);
                    specAdd = nDotL * (0.24f + 0.40f * baseLum + 0.48f * keyLight) + crest * keyLight * (0.16f * relScale);
                }

                const float lightF = studioLight * albeMul;
                auto outCol = juce::Colour::fromFloatRGBA(
                    juce::jlimit(0.0f, 1.0f, baseR * lightF + specAdd),
                    juce::jlimit(0.0f, 1.0f, baseG * lightF + specAdd),
                    juce::jlimit(0.0f, 1.0f, baseB * lightF + specAdd), 1.0f);
                reinterpret_cast<juce::PixelRGB*>(rowPtr + x * bd.pixelStride)->set(outCol.getPixelARGB());
            }
        }
    }

    private:
    static std::array<PbrSurfaceMap, SurfCount> loadPbrSurfaces()
    {
        using namespace LarusTexAssets;
        auto decode = [](const void* data, int size) -> PbrSurfaceMap
        {
            PbrSurfaceMap m;
            auto img = juce::ImageFileFormat::loadFrom(data, static_cast<size_t>(size));
            if (!img.isValid()) return m;
            m.w = img.getWidth();
            m.h = img.getHeight();
            const size_t n = static_cast<size_t>(m.w * m.h);
            m.r.resize(n); m.g.resize(n); m.b.resize(n); m.lum.resize(n);
            juce::Image::BitmapData bd(img, juce::Image::BitmapData::readOnly);
            double sum = 0.0, sumSq = 0.0;
            for (int y = 0; y < m.h; ++y)
            {
                for (int x = 0; x < m.w; ++x)
                {
                    const auto c = bd.getPixelColour(x, y);
                    const size_t idx = static_cast<size_t>(y * m.w + x);
                    const uint8_t cr = c.getRed(), cg = c.getGreen(), cb = c.getBlue();
                    const uint8_t cl = static_cast<uint8_t>(juce::jlimit(0, 255, static_cast<int>(0.299f * cr + 0.587f * cg + 0.114f * cb + 0.5f)));
                    m.r[idx] = cr; m.g[idx] = cg; m.b[idx] = cb; m.lum[idx] = cl;
                    const double lf = static_cast<double>(cl) / 255.0;
                    sum += lf; sumSq += lf * lf;
                }
            }
            const double mean = sum / std::max(1.0, static_cast<double>(n));
            const double var  = std::max(1e-4, sumSq / std::max(1.0, static_cast<double>(n)) - mean * mean);
            m.meanLum = static_cast<float>(mean);
            m.invStdLum = 1.0f / static_cast<float>(std::sqrt(var));
            return m;
        };

        return {{
            decode(tex_wood_walnut_jpg,   tex_wood_walnut_jpgSize),
            decode(tex_wood_beech_jpg,    tex_wood_beech_jpgSize),
            decode(tex_metal_brushed_jpg, tex_metal_brushed_jpgSize),
            decode(tex_metal_powder_jpg,  tex_metal_powder_jpgSize),
            decode(tex_metal_tolex_jpg,   tex_metal_tolex_jpgSize)
        }};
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
