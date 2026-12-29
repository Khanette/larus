#include "LarusSynthEngine.h"
#include <cmath>

namespace larus
{

static inline float midiNoteToHz(float midiNote) noexcept
{
    return 440.0f * std::pow(2.0f, (midiNote - 69.0f) / 12.0f);
}

// Pre-warmed process-wide band-limited ROMs for Clavier II (Synclavier II) & Page IIx (Fairlight CMI)
// Initialized off-audio-thread in prepare() -> ZERO first-note audio-thread dropout spike & 0 extra RAM per track!
struct ClavierStaticRom
{
    enum { kTbl = 512, kMips = 6 };
    float warm[7][kMips][kTbl];
    float full[7][kMips][kTbl];
    ClavierStaticRom()
    {
        constexpr float kTwoPi = 6.28318530718f;
        constexpr int kMipMaxH[kMips] = { 24, 16, 12, 8, 5, 2 };
        for (int b = 0; b < 7; ++b)
        {
            std::array<float, 24> hWarm {}, hFull {};
            getClavier24Harmonics(b, 0.08f, hWarm);
            getClavier24Harmonics(b, 1.00f, hFull);
            for (int mip = 0; mip < kMips; ++mip)
            {
                const int maxH = kMipMaxH[mip];
                float pkW = 0.001f, pkF = 0.001f;
                for (int i = 0; i < kTbl; ++i)
                {
                    const float ph = static_cast<float>(i) / static_cast<float>(kTbl);
                    float sw = 0.0f, sf = 0.0f;
                    for (int h = 0; h < maxH; ++h)
                    {
                        const float fracH = static_cast<float>(h) / static_cast<float>(maxH);
                        const float win = (fracH > 0.72f)
                            ? 0.5f * (1.0f + std::cos(3.14159265f * (fracH - 0.72f) / 0.28f))
                            : 1.0f;
                        const float sVal = std::sin(kTwoPi * static_cast<float>(h + 1) * ph) * win;
                        sw += hWarm[static_cast<size_t>(h)] * sVal;
                        sf += hFull[static_cast<size_t>(h)] * sVal;
                    }
                    warm[b][mip][i] = sw; full[b][mip][i] = sf;
                    pkW = std::max(pkW, std::abs(sw));
                    pkF = std::max(pkF, std::abs(sf));
                }
                const float invW = 0.88f / pkW, invF = 0.88f / pkF;
                for (int i = 0; i < kTbl; ++i) { warm[b][mip][i] *= invW; full[b][mip][i] *= invF; }
            }
        }
    }
    static const ClavierStaticRom& get() { static const ClavierStaticRom rom; return rom; }
    static inline int pickMip(float freqHz, float sampleRate) noexcept
    {
        const float maxSafeH = (0.36f * sampleRate) / std::max(25.0f, freqHz);
        if (maxSafeH >= 24.0f) return 0;
        if (maxSafeH >= 16.0f) return 1;
        if (maxSafeH >= 12.0f) return 2;
        if (maxSafeH >=  8.0f) return 3;
        if (maxSafeH >=  5.0f) return 4;
        return 5;
    }
    static inline float sampleMip(const float* wt, const float* ft, float phPlus4, float morph) noexcept
    {
        const float fi = phPlus4 * static_cast<float>(kTbl);
        const int i0 = static_cast<int>(fi);
        const float frac = fi - static_cast<float>(i0);
        const int m0 = i0 & (kTbl - 1);
        const int m1 = (m0 + 1) & (kTbl - 1);
        const float w = wt[m0] + frac * (wt[m1] - wt[m0]);
        const float f = ft[m0] + frac * (ft[m1] - ft[m0]);
        return w + morph * (f - w);
    }
};

struct FairlightStaticRom
{
    enum { kVoices = 7, kFrames = 8, kMips = 6, kTbl = 256 };
    std::vector<float> data;
    FairlightStaticRom() : data(static_cast<size_t>(kVoices * kFrames * kMips * kTbl), 0.0f)
    {
        constexpr float kTwoPi = 6.28318530718f;
        constexpr int kMipMaxH[kMips] = { 32, 22, 14, 9, 5, 2 };
        for (int vc = 0; vc < kVoices; ++vc)
        {
            for (int fr = 0; fr < kFrames; ++fr)
            {
                const float t01 = static_cast<float>(fr) / static_cast<float>(kFrames - 1);
                std::array<float, 32> h32 {};
                getFairlight32Harmonics(vc, t01, h32);
                for (int mip = 0; mip < kMips; ++mip)
                {
                    const int maxH = kMipMaxH[mip];
                    float* dst = framePtr(vc, fr, mip);
                    float pk = 0.001f;
                    for (int i = 0; i < kTbl; ++i)
                    {
                        const float ph = static_cast<float>(i) / static_cast<float>(kTbl);
                        float acc = 0.0f;
                        for (int h = 0; h < maxH; ++h)
                        {
                            const float fracH = static_cast<float>(h) / static_cast<float>(maxH);
                            const float win = (fracH > 0.72f)
                                ? 0.5f * (1.0f + std::cos(3.14159265f * (fracH - 0.72f) / 0.28f))
                                : 1.0f;
                            acc += h32[static_cast<size_t>(h)] * win * std::sin(kTwoPi * static_cast<float>(h + 1) * ph);
                        }
                        dst[i] = acc;
                        pk = std::max(pk, std::abs(acc));
                    }
                    const float invPk = 0.88f / pk;
                    for (int i = 0; i < kTbl; ++i) dst[i] *= invPk;
                }
            }
        }
    }
    inline float* framePtr(int vc, int fr, int mip) noexcept
    {
        return data.data() + (static_cast<size_t>((vc * kFrames + fr) * kMips + mip) * kTbl);
    }
    inline const float* framePtr(int vc, int fr, int mip) const noexcept
    {
        return data.data() + (static_cast<size_t>((vc * kFrames + fr) * kMips + mip) * kTbl);
    }
    static const FairlightStaticRom& get() { static const FairlightStaticRom rom; return rom; }
    static inline int pickMip(float freqHz, float sampleRate) noexcept
    {
        const float maxSafeH = (0.40f * sampleRate) / std::max(25.0f, freqHz);
        if (maxSafeH >= 32.0f) return 0;
        if (maxSafeH >= 22.0f) return 1;
        if (maxSafeH >= 14.0f) return 2;
        if (maxSafeH >=  9.0f) return 3;
        if (maxSafeH >=  5.0f) return 4;
        return 5;
    }
    static inline float sampleTwoFrames(const float* f0, const float* f1, float fFrac, float ph01) noexcept
    {
        const float fi = ph01 * static_cast<float>(kTbl);
        const int i0 = static_cast<int>(fi) & (kTbl - 1);
        const int i1 = (i0 + 1) & (kTbl - 1);
        const float t = fi - std::floor(fi);
        const float v0 = f0[i0] + t * (f0[i1] - f0[i0]);
        const float v1 = f1[i0] + t * (f1[i1] - f1[i0]);
        return v0 + fFrac * (v1 - v0);
    }
};

// Pre-warmed band-limited 8-Waveform Roland D-50 Linear Arithmetic (LA) PCM Sustaining Loop ROM (0 bytes extra per track!)
struct Linear50StaticRom
{
    enum { kWaves = 8, kMips = 5, kTbl = 256 };
    float tbl[kWaves][kMips][kTbl];
    Linear50StaticRom()
    {
        constexpr float kTwoPi = 6.28318530718f;
        constexpr int kMipMaxH[kMips] = { 24, 16, 10, 6, 2 };
        static constexpr float kHarm[kWaves][16] = {
            // 0: FANTASIA BELL (pure glassy crystal chime sustain)
            { 1.00f, 0.28f, 0.14f, 0.22f, 0.06f, 0.12f, 0.18f, 0.04f, 0.09f, 0.03f, 0.07f, 0.02f, 0.05f, 0.02f, 0.03f, 0.01f },
            // 1: BREATH VOX (velvety D-50 "Ooh/Aah" choir formant loop)
            { 1.00f, 0.68f, 0.56f, 0.42f, 0.18f, 0.24f, 0.32f, 0.20f, 0.10f, 0.06f, 0.04f, 0.03f, 0.02f, 0.01f, 0.01f, 0.00f },
            // 2: PIZZAGOGO (warm woody plucked string body)
            { 1.00f, 0.55f, 0.34f, 0.18f, 0.12f, 0.08f, 0.05f, 0.03f, 0.02f, 0.01f, 0.01f, 0.00f, 0.00f, 0.00f, 0.00f, 0.00f },
            // 3: BOWED GLASS (shimmering glass harp harmonic tail)
            { 1.00f, 0.46f, 0.32f, 0.26f, 0.16f, 0.20f, 0.14f, 0.11f, 0.09f, 0.07f, 0.05f, 0.04f, 0.03f, 0.02f, 0.02f, 0.01f },
            // 4: MARIMBA ATK (hollow wooden rosewood fundamental + 4th harmonic)
            { 1.00f, 0.06f, 0.10f, 0.36f, 0.04f, 0.04f, 0.02f, 0.06f, 0.02f, 0.04f, 0.01f, 0.01f, 0.00f, 0.00f, 0.00f, 0.00f },
            // 5: BRASS BITE (bright warm 80s brass core)
            { 0.92f, 0.85f, 0.72f, 0.58f, 0.46f, 0.36f, 0.28f, 0.22f, 0.16f, 0.12f, 0.09f, 0.07f, 0.05f, 0.04f, 0.03f, 0.02f },
            // 6: PIPE ORGAN (cathedral drawbar 1,2,3,4,6,8,12 partials)
            { 0.95f, 0.72f, 0.44f, 0.54f, 0.06f, 0.30f, 0.04f, 0.26f, 0.03f, 0.08f, 0.02f, 0.14f, 0.02f, 0.03f, 0.01f, 0.08f },
            // 7: STEEL PLUCK (sparkling 12-string / harpsichord sustain)
            { 0.88f, 0.74f, 0.56f, 0.48f, 0.36f, 0.30f, 0.24f, 0.19f, 0.15f, 0.12f, 0.09f, 0.07f, 0.05f, 0.04f, 0.03f, 0.02f }
        };
        for (int w = 0; w < kWaves; ++w)
        {
            for (int m = 0; m < kMips; ++m)
            {
                const int maxH = std::min(16, kMipMaxH[m]);
                float pk = 0.001f;
                for (int i = 0; i < kTbl; ++i)
                {
                    const float ph = static_cast<float>(i) / static_cast<float>(kTbl);
                    float acc = 0.0f;
                    for (int h = 0; h < maxH; ++h)
                    {
                        const float fracH = static_cast<float>(h) / static_cast<float>(maxH);
                        const float win = (fracH > 0.72f)
                            ? 0.5f * (1.0f + std::cos(3.14159265f * (fracH - 0.72f) / 0.28f))
                            : 1.0f;
                        acc += kHarm[w][h] * win * std::sin(kTwoPi * static_cast<float>(h + 1) * ph);
                    }
                    tbl[w][m][i] = acc;
                    pk = std::max(pk, std::abs(acc));
                }
                const float invPk = 0.88f / pk;
                for (int i = 0; i < kTbl; ++i) tbl[w][m][i] *= invPk;
            }
        }
    }
    static const Linear50StaticRom& get() { static const Linear50StaticRom rom; return rom; }
    static inline int pickMip(float freqHz, float sampleRate) noexcept
    {
        const float maxSafeH = (0.40f * sampleRate) / std::max(25.0f, freqHz);
        if (maxSafeH >= 20.0f) return 0;
        if (maxSafeH >= 14.0f) return 1;
        if (maxSafeH >=  9.0f) return 2;
        if (maxSafeH >=  5.0f) return 3;
        return 4;
    }
    static inline float sample(const float* fr, float ph01) noexcept
    {
        const float fi = ph01 * static_cast<float>(kTbl);
        const int i0 = static_cast<int>(fi) & (kTbl - 1);
        const int i1 = (i0 + 1) & (kTbl - 1);
        const float t = fi - std::floor(fi);
        return fr[i0] + t * (fr[i1] - fr[i0]);
    }
};

// Pre-warmed band-limited 8-Multisound Korg M1 (1988) 16-Bit 32kHz AI Synthesis PCM ROM (0 bytes extra per track!)
// Multisounds: 0=Piano 16', 1=Organ 2, 2=Universe Choir, 3=Lore Bell, 4=Slap Bass, 5=Pan Flute, 6=M1 Strings, 7=M1 Brass
struct MeridianM1StaticRom
{
    enum { kWaves = 8, kMips = 5, kTbl = 256 };
    float tbl[kWaves][kMips][kTbl];
    MeridianM1StaticRom()
    {
        constexpr float kTwoPi = 6.28318530718f;
        constexpr int kMipMaxH[kMips] = { 24, 16, 10, 6, 2 };
        static constexpr float kHarm[kWaves][20] = {
            // 0: PIANO 16' (Iconic compressed bright 90s House piano — strong 1st..5th + singing metallic 7th/9th upper sheen!)
            { 1.00f, 0.74f, 0.62f, 0.44f, 0.36f, 0.24f, 0.28f, 0.16f, 0.19f, 0.12f, 0.11f, 0.08f, 0.07f, 0.05f, 0.04f, 0.03f, 0.025f, 0.02f, 0.015f, 0.01f },
            // 1: ORGAN 2 (Legendary Robin S "Show Me Love" house organ — punchy 8'+4'+2-2/3'+2'+1-3/5' percussive drawbars!)
            { 1.00f, 0.88f, 0.68f, 0.56f, 0.28f, 0.36f, 0.06f, 0.34f, 0.05f, 0.12f, 0.04f, 0.18f, 0.03f, 0.05f, 0.02f, 0.10f, 0.02f, 0.03f, 0.01f, 0.02f },
            // 2: UNIVERSE (Lush M1 Program 00 ethereal vocal choir + shimmering digital overtone halo!)
            { 1.00f, 0.66f, 0.54f, 0.46f, 0.22f, 0.30f, 0.38f, 0.24f, 0.14f, 0.10f, 0.08f, 0.06f, 0.05f, 0.04f, 0.03f, 0.02f, 0.015f, 0.01f, 0.01f, 0.00f },
            // 3: LORE / BELL (Mysterious M1 Program 08 glassy bamboo/bottle/chime harmonic shimmer!)
            { 1.00f, 0.24f, 0.42f, 0.18f, 0.30f, 0.12f, 0.26f, 0.14f, 0.18f, 0.08f, 0.12f, 0.06f, 0.08f, 0.04f, 0.05f, 0.03f, 0.02f, 0.015f, 0.01f, 0.00f },
            // 4: SLAP BASS (Tight 1988 funky slap/pop electric bass — huge fundamental + crisp slap midrange bark!)
            { 1.00f, 0.78f, 0.58f, 0.46f, 0.42f, 0.34f, 0.28f, 0.24f, 0.18f, 0.15f, 0.12f, 0.09f, 0.07f, 0.05f, 0.04f, 0.03f, 0.02f, 0.015f, 0.01f, 0.00f },
            // 5: PAN FLUTE (Classic hollow Andean pan-pipe — pure warm fundamental + airy odd woodwind overtones!)
            { 1.00f, 0.14f, 0.34f, 0.07f, 0.16f, 0.04f, 0.08f, 0.03f, 0.04f, 0.02f, 0.02f, 0.01f, 0.01f, 0.00f, 0.00f, 0.00f, 0.00f, 0.00f, 0.00f, 0.00f },
            // 6: M1 STRINGS (Warm 1988 workstation orchestral string section — rich smooth harmonic ramp!)
            { 0.96f, 0.76f, 0.58f, 0.45f, 0.36f, 0.29f, 0.23f, 0.19f, 0.15f, 0.12f, 0.10f, 0.08f, 0.065f, 0.05f, 0.04f, 0.032f, 0.025f, 0.02f, 0.015f, 0.01f },
            // 7: M1 BRASS (Punchy late-80s pop/synth brass — bold 2nd/3rd/4th horn formant!)
            { 0.88f, 0.92f, 0.78f, 0.64f, 0.50f, 0.40f, 0.32f, 0.25f, 0.19f, 0.15f, 0.11f, 0.09f, 0.07f, 0.055f, 0.04f, 0.03f, 0.022f, 0.016f, 0.012f, 0.008f }
        };
        for (int w = 0; w < kWaves; ++w)
        {
            for (int m = 0; m < kMips; ++m)
            {
                const int maxH = std::min(20, kMipMaxH[m]);
                float pk = 0.001f;
                for (int i = 0; i < kTbl; ++i)
                {
                    const float ph = static_cast<float>(i) / static_cast<float>(kTbl);
                    float acc = 0.0f;
                    for (int h = 0; h < maxH; ++h)
                    {
                        const float fracH = static_cast<float>(h) / static_cast<float>(maxH);
                        const float win = (fracH > 0.72f)
                            ? 0.5f * (1.0f + std::cos(3.14159265f * (fracH - 0.72f) / 0.28f))
                            : 1.0f;
                        const float phOff = (w == 0 || w == 2 || w == 6) ? (0.17f * static_cast<float>(h)) : 0.0f;
                        acc += kHarm[w][h] * win * std::sin(kTwoPi * static_cast<float>(h + 1) * ph + phOff);
                    }
                    tbl[w][m][i] = acc;
                    pk = std::max(pk, std::abs(acc));
                }
                const float invPk = 0.88f / pk;
                for (int i = 0; i < kTbl; ++i) tbl[w][m][i] *= invPk;
            }
        }
    }
    static const MeridianM1StaticRom& get() { static const MeridianM1StaticRom rom; return rom; }
    static inline int pickMip(float freqHz, float sampleRate) noexcept
    {
        const float maxSafeH = (0.38f * sampleRate) / std::max(25.0f, freqHz);
        if (maxSafeH >= 20.0f) return 0;
        if (maxSafeH >= 14.0f) return 1;
        if (maxSafeH >=  9.0f) return 2;
        if (maxSafeH >=  5.0f) return 3;
        return 4;
    }
    static inline float sample(const float* fr, float ph01) noexcept
    {
        const float fi = ph01 * static_cast<float>(kTbl);
        const int i0 = static_cast<int>(fi) & (kTbl - 1);
        const int i1 = (i0 + 1) & (kTbl - 1);
        const float t = fi - std::floor(fi);
        return fr[i0] + t * (fr[i1] - fr[i0]);
    }
};

// Pre-warmed 1982 PPG Wave 2.2 8-Wavetable x 16-Keyframe x 5-Mipmap Band-Limited Digital ROM (0 bytes extra per track!)
struct Cobalt22StaticRom
{
    enum { kTables = 8, kFrames = 16, kMips = 5, kTbl = 128 };
    std::vector<float> data;
    Cobalt22StaticRom() : data(static_cast<size_t>(kTables * kFrames * kMips * kTbl), 0.0f)
    {
        constexpr float kTwoPi = 6.28318530718f;
        constexpr int kMipMaxH[kMips] = { 16, 12, 8, 5, 2 };
        for (int wt = 0; wt < kTables; ++wt)
        {
            for (int fr = 0; fr < kFrames; ++fr)
            {
                const float pos = static_cast<float>(fr) / static_cast<float>(kFrames - 1);
                std::array<float, 16> h16 {};
                getCobalt22WaveHarmonics(wt, pos, h16);
                for (int m = 0; m < kMips; ++m)
                {
                    const int maxH = kMipMaxH[m];
                    float* dst = framePtr(wt, fr, m);
                    float pk = 0.001f;
                    for (int i = 0; i < kTbl; ++i)
                    {
                        const float ph = static_cast<float>(i) / static_cast<float>(kTbl);
                        float acc = 0.0f;
                        for (int h = 0; h < maxH; ++h)
                        {
                            const float fH = static_cast<float>(h) / static_cast<float>(maxH);
                            const float win = (fH > 0.72f) ? 0.5f * (1.0f + std::cos(3.14159265f * (fH - 0.72f) / 0.28f)) : 1.0f;
                            acc += h16[static_cast<size_t>(h)] * win * std::sin(kTwoPi * static_cast<float>(h + 1) * ph);
                        }
                        dst[i] = acc;
                        pk = std::max(pk, std::abs(acc));
                    }
                    const float invPk = 0.86f / pk;
                    for (int i = 0; i < kTbl; ++i) dst[i] *= invPk;
                }
            }
        }
    }
    inline float* framePtr(int wt, int fr, int mip) noexcept
    {
        return data.data() + (((wt * kFrames + fr) * kMips + mip) * kTbl);
    }
    inline const float* framePtr(int wt, int fr, int mip) const noexcept
    {
        return data.data() + (((wt * kFrames + fr) * kMips + mip) * kTbl);
    }
    static const Cobalt22StaticRom& get() { static const Cobalt22StaticRom rom; return rom; }
    static inline int pickMip(float freqHz, float sampleRate) noexcept
    {
        const float maxSafeH = (0.38f * sampleRate) / std::max(25.0f, freqHz);
        if (maxSafeH >= 16.0f) return 0;
        if (maxSafeH >= 12.0f) return 1;
        if (maxSafeH >=  8.0f) return 2;
        if (maxSafeH >=  5.0f) return 3;
        return 4;
    }
    inline float sampleMorph(int wt, int mip, float pos01, float ph01, float stepGrit) const noexcept
    {
        const float fPos = juce::jlimit(0.0f, 1.0f, pos01) * static_cast<float>(kFrames - 1);
        const int f0 = juce::jlimit(0, kFrames - 2, static_cast<int>(fPos));
        const int f1 = f0 + 1;
        const float rawFrac = fPos - static_cast<float>(f0);
        // Authentic PPG 64-wave stepped wavetable scanning when stepGrit > 0!
        const float qFrac = std::round(rawFrac * 4.0f) * 0.25f;
        const float frac = rawFrac + stepGrit * (qFrac - rawFrac);
        const float* p0 = framePtr(wt, f0, mip);
        const float* p1 = framePtr(wt, f1, mip);
        const float fi = ph01 * static_cast<float>(kTbl);
        const int i0 = static_cast<int>(fi) & (kTbl - 1);
        const int i1 = (i0 + 1) & (kTbl - 1);
        const float t = fi - std::floor(fi);
        const float s0 = p0[i0] + t * (p0[i1] - p0[i0]);
        const float s1 = p1[i0] + t * (p1[i1] - p1[i0]);
        return s0 + frac * (s1 - s0);
    }
};

LarusSynthEngine::LarusSynthEngine()
{
    uint32_t seed = 0x51A7F321u;
    for (auto& v : voices)
    {
        seed = seed * 1664525u + 1013904223u;
        v.rngState = seed;
        // Distinct per-voice vintage analog hardware tolerances (-1..+1)
        seed = seed * 1664525u + 1013904223u;
        v.vintagePitchSeed  = (static_cast<float>(seed & 0xFFFFu) / 32768.0f) - 1.0f;
        seed = seed * 1664525u + 1013904223u;
        v.vintageFilterSeed = (static_cast<float>(seed & 0xFFFFu) / 32768.0f) - 1.0f;
        seed = seed * 1664525u + 1013904223u;
        v.vintageDriftPhase = static_cast<float>(seed & 0xFFFFu) / 65536.0f;
    }
    for (auto& m : liveModTelemetry)
        m.store(0.0f, std::memory_order_relaxed);
}

void LarusSynthEngine::prepare(double sr, int maxBlockSize)
{
    sampleRate = std::max(8000.0, sr);
    for (auto& v : voices)
    {
        v.oscA.prepare();
        v.oscB.prepare();
        v.filter.prepare(true);
        v.filter2.prepare(true);
    }
    chimeraVocal.prepare(sampleRate);
    arpEngine.prepare(sampleRate);
    fxRack.prepare(sampleRate, maxBlockSize);
    polysixBbd.prepare();
    (void) ClavierStaticRom::get();
    (void) FairlightStaticRom::get();
    (void) Linear50StaticRom::get();
    (void) MeridianM1StaticRom::get();
    (void) Cobalt22StaticRom::get();
    reset();
}

void LarusSynthEngine::reset()
{
    for (auto& v : voices)
    {
        v.active = false;
        v.held = false;
        v.sustained = false;
        v.midiChannel = 1;
        v.mpePitchBend = v.mpePitchSmooth = 0.0f;
        v.mpePressure = v.mpePressureSmooth = 0.0f;
        v.mpeSlide = v.mpeSlideSmooth = 0.0f;
        v.lastOutL = 0.0f;
        v.lastOutR = 0.0f;
        v.dx7Phase.fill(0.0f);
        v.dx7Fb1 = v.dx7Fb2 = 0.0f;
        v.ssm2044.fill(0.0f);
        v.ssm2044R.fill(0.0f);
        v.ssmPrevIn = 0.0f;
        v.ssmPrevInR = 0.0f;
        v.laPcmAge = 0.0f;
        v.laRingPrevL = v.laRingPrevR = 0.0f;
        v.laRingDcL = v.laRingDcR = 0.0f;
        v.vlWriteIdx = 0;
        v.vlStepPhase = 0.0f;
        v.vlPrevSample = v.vlCurrSample = v.vlJetState = 0.0f;
        v.vlApPrev = v.vlApState = v.vlAirLpHi = 0.0f;
        v.oscA.clearDelayLine();
        v.oscB.clearDelayLine();
        v.filter.reset();
        v.filter2.reset();
        v.subNoise.reset();
        for (auto& e : v.envs) e.reset();
        for (auto& l : v.lfos) l.reset();
    }
    mpeChanBend.fill(0.0f);
    mpeChanPressure.fill(0.0f);
    mpeChanSlide.fill(0.0f);
    rpnMsb.fill(127);
    rpnLsb.fill(127);
    hostMpeZoneActive = false;
    hostMpeMemberRangeSemis = 48.0f;
    lastChimeraChannel = 1;
    mpeMasterSlide = 0.0f;
    sustainPedalDown = false;
    monoStackSize = 0;
    livePitchBend.store(0.0f, std::memory_order_relaxed);
    liveModWheel.store(0.0f, std::memory_order_relaxed);
    modWheelSmooth = 0.0f;
    modVibPhase = 0.0f;
    arpEngine.reset();
    fxRack.reset();
    polysixBbd.reset();
    moog914Ffb.reset();
    chimeraVocal.reset();
    scopeBufferL.fill(0.0f);
    scopeBufferR.fill(0.0f);
    masterPeak.store(0.0f, std::memory_order_relaxed);
    activeVoiceCount.store(0, std::memory_order_relaxed);
    for (auto& m : liveModTelemetry) m.store(0.0f, std::memory_order_relaxed);
    fxSilentSamples = static_cast<int>(sampleRate * 4.0);
    fxIsSleeping = true;
    clickTailL = clickTailR = 0.0f;
}

void LarusSynthEngine::bindParamPointers(juce::AudioProcessorValueTreeState& apvts)
{
    auto p = [&](const juce::String& id) { return apvts.getRawParameterValue(id); };
    ptrs.boundApvts   = &apvts;
    ptrs.masterGain   = p(ParamID::masterGain);
    ptrs.polyMode     = p(ParamID::polyMode);
    ptrs.glideTime    = p(ParamID::glideTime);
    ptrs.vintageDrift = p(ParamID::vintageDrift);
    ptrs.pbRange      = p(ParamID::pbRange);
    ptrs.mpeEnabled   = p(ParamID::mpeEnabled);
    ptrs.synthModel   = p(ParamID::synthModel);
    ptrs.oscAOn       = p(ParamID::oscAOn);       ptrs.oscAEngine = p(ParamID::oscAEngine); ptrs.oscAWt = p(ParamID::oscAWt); ptrs.oscAWtPos = p(ParamID::oscAWtPos);
    ptrs.oscAUnison   = p(ParamID::oscAUnison);   ptrs.oscAUnisonMode = p(ParamID::oscAUnisonMode); ptrs.oscADetune = p(ParamID::oscADetune); ptrs.oscABlend = p(ParamID::oscABlend); ptrs.oscAWidth = p(ParamID::oscAWidth);
    ptrs.oscAWarpMode = p(ParamID::oscAWarpMode); ptrs.oscAWarpAmt = p(ParamID::oscAWarpAmt); ptrs.oscAOct = p(ParamID::oscAOct); ptrs.oscASemi = p(ParamID::oscASemi);
    ptrs.oscAFine     = p(ParamID::oscAFine);     ptrs.oscALevel = p(ParamID::oscALevel); ptrs.oscAPan = p(ParamID::oscAPan); ptrs.oscARandPhase = p(ParamID::oscARandPhase);
    ptrs.oscBOn       = p(ParamID::oscBOn);       ptrs.oscBEngine = p(ParamID::oscBEngine); ptrs.oscBWt = p(ParamID::oscBWt); ptrs.oscBWtPos = p(ParamID::oscBWtPos);
    ptrs.oscBUnison   = p(ParamID::oscBUnison);   ptrs.oscBUnisonMode = p(ParamID::oscBUnisonMode); ptrs.oscBDetune = p(ParamID::oscBDetune); ptrs.oscBBlend = p(ParamID::oscBBlend); ptrs.oscBWidth = p(ParamID::oscBWidth);
    ptrs.oscBWarpMode = p(ParamID::oscBWarpMode); ptrs.oscBWarpAmt = p(ParamID::oscBWarpAmt); ptrs.oscBOct = p(ParamID::oscBOct); ptrs.oscBSemi = p(ParamID::oscBSemi);
    ptrs.oscBFine     = p(ParamID::oscBFine);     ptrs.oscBLevel = p(ParamID::oscBLevel); ptrs.oscBPan = p(ParamID::oscBPan); ptrs.oscBRandPhase = p(ParamID::oscBRandPhase);
    ptrs.subOn = p(ParamID::subOn); ptrs.subShape = p(ParamID::subShape); ptrs.subOct = p(ParamID::subOct); ptrs.subLevel = p(ParamID::subLevel); ptrs.subDirect = p(ParamID::subDirect);
    ptrs.noiseOn = p(ParamID::noiseOn); ptrs.noiseType = p(ParamID::noiseType); ptrs.noiseLevel = p(ParamID::noiseLevel); ptrs.noisePitch = p(ParamID::noisePitch);
    ptrs.fltOn = p(ParamID::fltOn); ptrs.fltMode = p(ParamID::fltMode); ptrs.fltCutoff = p(ParamID::fltCutoff); ptrs.fltRes = p(ParamID::fltRes);
    ptrs.fltDrive = p(ParamID::fltDrive); ptrs.fltFat = p(ParamID::fltFat); ptrs.fltKeytrack = p(ParamID::fltKeytrack); ptrs.fltMix = p(ParamID::fltMix);
    ptrs.fltRouteA = p(ParamID::fltRouteA); ptrs.fltRouteB = p(ParamID::fltRouteB); ptrs.fltRouteSub = p(ParamID::fltRouteSub); ptrs.fltRouteNoise = p(ParamID::fltRouteNoise);
    ptrs.flt2On = p(ParamID::flt2On); ptrs.flt2Parallel = p(ParamID::flt2Parallel); ptrs.flt2Mode = p(ParamID::flt2Mode);
    ptrs.flt2Cutoff = p(ParamID::flt2Cutoff); ptrs.flt2Res = p(ParamID::flt2Res); ptrs.flt2Drive = p(ParamID::flt2Drive); ptrs.flt2Mix = p(ParamID::flt2Mix);
    for (int i = 0; i < 3; ++i)
    {
        ptrs.envA[i] = p(ParamID::envAttack(i + 1)); ptrs.envD[i] = p(ParamID::envDecay(i + 1)); ptrs.envS[i] = p(ParamID::envSustain(i + 1)); ptrs.envR[i] = p(ParamID::envRelease(i + 1));
        ptrs.lfoShape[i] = p(ParamID::lfoShape(i + 1)); ptrs.lfoRate[i] = p(ParamID::lfoRate(i + 1)); ptrs.lfoSync[i] = p(ParamID::lfoSync(i + 1)); ptrs.lfoSyncDiv[i] = p(ParamID::lfoSyncDiv(i + 1)); ptrs.lfoMode[i] = p(ParamID::lfoMode(i + 1));
    }
    for (int i = 0; i < 4; ++i) ptrs.macros[i] = p(ParamID::macro(i + 1));
    for (int i = 0; i < 8; ++i) { ptrs.modSrc[i] = p(ParamID::modSrc(i + 1)); ptrs.modDst[i] = p(ParamID::modDst(i + 1)); ptrs.modAmt[i] = p(ParamID::modAmt(i + 1)); }
    ptrs.fxChorusOn = p(ParamID::fxChorusOn); ptrs.fxChorusRate = p(ParamID::fxChorusRate); ptrs.fxChorusDepth = p(ParamID::fxChorusDepth); ptrs.fxChorusMix = p(ParamID::fxChorusMix);
    ptrs.fxDistOn = p(ParamID::fxDistOn); ptrs.fxDistType = p(ParamID::fxDistType); ptrs.fxDistDrive = p(ParamID::fxDistDrive); ptrs.fxDistMix = p(ParamID::fxDistMix);
    ptrs.fxPhaserOn = p(ParamID::fxPhaserOn); ptrs.fxPhaserRate = p(ParamID::fxPhaserRate); ptrs.fxPhaserDepth = p(ParamID::fxPhaserDepth); ptrs.fxPhaserFb = p(ParamID::fxPhaserFb); ptrs.fxPhaserMix = p(ParamID::fxPhaserMix);
    ptrs.fxDelayOn = p(ParamID::fxDelayOn); ptrs.fxDelayTimeL = p(ParamID::fxDelayTimeL); ptrs.fxDelayTimeR = p(ParamID::fxDelayTimeR); ptrs.fxDelayFb = p(ParamID::fxDelayFb); ptrs.fxDelayTone = p(ParamID::fxDelayTone); ptrs.fxDelayMix = p(ParamID::fxDelayMix);
    ptrs.fxReverbOn = p(ParamID::fxReverbOn); ptrs.fxReverbSize = p(ParamID::fxReverbSize); ptrs.fxReverbDamp = p(ParamID::fxReverbDamp); ptrs.fxReverbWidth = p(ParamID::fxReverbWidth); ptrs.fxReverbMix = p(ParamID::fxReverbMix);
    ptrs.fxEqOn = p(ParamID::fxEqOn); ptrs.fxEqLow = p(ParamID::fxEqLow); ptrs.fxEqMid = p(ParamID::fxEqMid); ptrs.fxEqHigh = p(ParamID::fxEqHigh);
    ptrs.fxVhsOn = p(ParamID::fxVhsOn); ptrs.fxVhsWow = p(ParamID::fxVhsWow); ptrs.fxVhsFlutter = p(ParamID::fxVhsFlutter); ptrs.fxVhsAge = p(ParamID::fxVhsAge); ptrs.fxVhsMix = p(ParamID::fxVhsMix);
    ptrs.fxOttOn = p(ParamID::fxOttOn); ptrs.fxOttDepth = p(ParamID::fxOttDepth); ptrs.fxOttTime = p(ParamID::fxOttTime); ptrs.fxOttMix = p(ParamID::fxOttMix);
    ptrs.fxShimmerOn = p(ParamID::fxShimmerOn); ptrs.fxShimmerAmt = p(ParamID::fxShimmerAmt); ptrs.fxShimmerTone = p(ParamID::fxShimmerTone); ptrs.fxShimmerMix = p(ParamID::fxShimmerMix);
    ptrs.fxPumpOn = p(ParamID::fxPumpOn); ptrs.fxPumpDepth = p(ParamID::fxPumpDepth); ptrs.fxPumpRate = p(ParamID::fxPumpRate); ptrs.fxPumpShape = p(ParamID::fxPumpShape);
}

void LarusSynthEngine::readParameters(juce::AudioProcessorValueTreeState& apvts, ParamSnapshot& s)
{
    if (ptrs.boundApvts != &apvts)
        bindParamPointers(apvts);

    auto getF = [](std::atomic<float>* a) noexcept -> float { return a ? a->load(std::memory_order_relaxed) : 0.0f; };
    auto getI = [](std::atomic<float>* a) noexcept -> int   { return a ? static_cast<int>(std::round(a->load(std::memory_order_relaxed))) : 0; };
    auto getB = [](std::atomic<float>* a) noexcept -> bool  { return a && (a->load(std::memory_order_relaxed) >= 0.5f); };

    s.masterGain   = getF(ptrs.masterGain);
    s.polyMode     = getI(ptrs.polyMode);
    s.glideTime    = getF(ptrs.glideTime);
    s.vintageDrift = getF(ptrs.vintageDrift);
    s.pbRange      = getI(ptrs.pbRange);
    s.mpeEnabled   = getB(ptrs.mpeEnabled);
    s.synthModel   = getI(ptrs.synthModel);

    s.oscAOn         = getB(ptrs.oscAOn);
    s.oscAEngine     = getI(ptrs.oscAEngine);
    s.oscAWt         = getI(ptrs.oscAWt);
    s.oscAWtPos      = getF(ptrs.oscAWtPos);
    s.oscAUnison     = getI(ptrs.oscAUnison);
    s.oscAUnisonMode = getI(ptrs.oscAUnisonMode);
    s.oscADetune    = getF(ptrs.oscADetune);
    s.oscABlend     = getF(ptrs.oscABlend);
    s.oscAWidth     = getF(ptrs.oscAWidth);
    s.oscAWarpMode  = getI(ptrs.oscAWarpMode);
    s.oscAWarpAmt   = getF(ptrs.oscAWarpAmt);
    s.oscAOct       = getI(ptrs.oscAOct);
    s.oscASemi      = getI(ptrs.oscASemi);
    s.oscAFine      = getF(ptrs.oscAFine);
    s.oscALevel     = getF(ptrs.oscALevel);
    s.oscAPan       = getF(ptrs.oscAPan);
    s.oscARandPhase = getF(ptrs.oscARandPhase);

    s.oscBOn        = getB(ptrs.oscBOn);
    s.oscBEngine    = getI(ptrs.oscBEngine);
    s.oscBWt        = getI(ptrs.oscBWt);
    s.oscBWtPos     = getF(ptrs.oscBWtPos);
    s.oscBUnison     = getI(ptrs.oscBUnison);
    s.oscBUnisonMode = getI(ptrs.oscBUnisonMode);
    s.oscBDetune    = getF(ptrs.oscBDetune);
    s.oscBBlend     = getF(ptrs.oscBBlend);
    s.oscBWidth     = getF(ptrs.oscBWidth);
    s.oscBWarpMode  = getI(ptrs.oscBWarpMode);
    s.oscBWarpAmt   = getF(ptrs.oscBWarpAmt);
    s.oscBOct       = getI(ptrs.oscBOct);
    s.oscBSemi      = getI(ptrs.oscBSemi);
    s.oscBFine      = getF(ptrs.oscBFine);
    s.oscBLevel     = getF(ptrs.oscBLevel);
    s.oscBPan       = getF(ptrs.oscBPan);
    s.oscBRandPhase = getF(ptrs.oscBRandPhase);

    s.subOn     = getB(ptrs.subOn);
    s.subShape  = getI(ptrs.subShape);
    s.subOct    = getI(ptrs.subOct);
    s.subLevel  = getF(ptrs.subLevel);
    s.subDirect = getB(ptrs.subDirect);

    s.noiseOn    = getB(ptrs.noiseOn);
    s.noiseType  = getI(ptrs.noiseType);
    s.noiseLevel = getF(ptrs.noiseLevel);
    s.noisePitch = getF(ptrs.noisePitch);

    s.fltOn         = getB(ptrs.fltOn);
    s.fltMode       = getI(ptrs.fltMode);
    s.fltCutoff     = getF(ptrs.fltCutoff);
    s.fltRes        = getF(ptrs.fltRes);
    s.fltDrive      = getF(ptrs.fltDrive);
    s.fltFat        = getF(ptrs.fltFat);
    s.fltKeytrack   = getF(ptrs.fltKeytrack);
    s.fltMix        = getF(ptrs.fltMix);
    s.fltRouteA     = getB(ptrs.fltRouteA);
    s.fltRouteB     = getB(ptrs.fltRouteB);
    s.fltRouteSub   = getB(ptrs.fltRouteSub);
    s.fltRouteNoise = getB(ptrs.fltRouteNoise);

    s.flt2On        = getB(ptrs.flt2On);
    s.flt2Parallel  = getB(ptrs.flt2Parallel);
    s.flt2Mode      = getI(ptrs.flt2Mode);
    s.flt2Cutoff    = getF(ptrs.flt2Cutoff);
    s.flt2Res       = getF(ptrs.flt2Res);
    s.flt2Drive     = getF(ptrs.flt2Drive);
    s.flt2Mix       = getF(ptrs.flt2Mix);

    for (int i = 0; i < 3; ++i)
    {
        s.envA[i] = getF(ptrs.envA[i]);
        s.envD[i] = getF(ptrs.envD[i]);
        s.envS[i] = getF(ptrs.envS[i]);
        s.envR[i] = getF(ptrs.envR[i]);

        s.lfoShape[i]   = getI(ptrs.lfoShape[i]);
        s.lfoRate[i]    = getF(ptrs.lfoRate[i]);
        s.lfoSync[i]    = getB(ptrs.lfoSync[i]);
        s.lfoSyncDiv[i] = getI(ptrs.lfoSyncDiv[i]);
        s.lfoMode[i]    = getI(ptrs.lfoMode[i]);
    }

    for (int i = 0; i < 4; ++i)
        s.macros[i] = getF(ptrs.macros[i]);

    for (int i = 0; i < 8; ++i)
    {
        s.modSrc[i] = getI(ptrs.modSrc[i]);
        s.modDst[i] = getI(ptrs.modDst[i]);
        s.modAmt[i] = getF(ptrs.modAmt[i]);
    }

    s.fx.chorusOn    = getB(ptrs.fxChorusOn);
    s.fx.chorusRate  = getF(ptrs.fxChorusRate);
    s.fx.chorusDepth = getF(ptrs.fxChorusDepth);
    s.fx.chorusMix   = getF(ptrs.fxChorusMix);

    s.fx.distOn      = getB(ptrs.fxDistOn);
    s.fx.distType    = getI(ptrs.fxDistType);
    s.fx.distDrive   = getF(ptrs.fxDistDrive);
    s.fx.distMix     = getF(ptrs.fxDistMix);

    s.fx.phaserOn    = getB(ptrs.fxPhaserOn);
    s.fx.phaserRate  = getF(ptrs.fxPhaserRate);
    s.fx.phaserDepth = getF(ptrs.fxPhaserDepth);
    s.fx.phaserFb    = getF(ptrs.fxPhaserFb);
    s.fx.phaserMix   = getF(ptrs.fxPhaserMix);

    s.fx.delayOn     = getB(ptrs.fxDelayOn);
    s.fx.delayTimeL  = getF(ptrs.fxDelayTimeL);
    s.fx.delayTimeR  = getF(ptrs.fxDelayTimeR);
    s.fx.delayFb     = getF(ptrs.fxDelayFb);
    s.fx.delayTone   = getF(ptrs.fxDelayTone);
    s.fx.delayMix    = getF(ptrs.fxDelayMix);

    s.fx.reverbOn    = getB(ptrs.fxReverbOn);
    s.fx.reverbSize  = getF(ptrs.fxReverbSize);
    s.fx.reverbDamp  = getF(ptrs.fxReverbDamp);
    s.fx.reverbWidth = getF(ptrs.fxReverbWidth);
    s.fx.reverbMix   = getF(ptrs.fxReverbMix);

    s.fx.eqOn        = getB(ptrs.fxEqOn);
    s.fx.eqLow       = getF(ptrs.fxEqLow);
    s.fx.eqMid       = getF(ptrs.fxEqMid);
    s.fx.eqHigh      = getF(ptrs.fxEqHigh);

    s.fx.vhsOn       = getB(ptrs.fxVhsOn);
    s.fx.vhsWow      = getF(ptrs.fxVhsWow);
    s.fx.vhsFlutter  = getF(ptrs.fxVhsFlutter);
    s.fx.vhsAge      = getF(ptrs.fxVhsAge);
    s.fx.vhsMix      = getF(ptrs.fxVhsMix);

    s.fx.ottOn       = getB(ptrs.fxOttOn);
    s.fx.ottDepth    = getF(ptrs.fxOttDepth);
    s.fx.ottTime     = getF(ptrs.fxOttTime);
    s.fx.ottMix      = getF(ptrs.fxOttMix);

    s.fx.shimmerOn   = getB(ptrs.fxShimmerOn);
    s.fx.shimmerAmt  = getF(ptrs.fxShimmerAmt);
    s.fx.shimmerTone = getF(ptrs.fxShimmerTone);
    s.fx.shimmerMix  = getF(ptrs.fxShimmerMix);

    s.fx.pumpOn      = getB(ptrs.fxPumpOn);
    s.fx.pumpDepth   = getF(ptrs.fxPumpDepth);
    s.fx.pumpRate    = getI(ptrs.fxPumpRate);
    s.fx.pumpShape   = getF(ptrs.fxPumpShape);
}

void LarusSynthEngine::triggerVoice(SynthVoice& v, int note, int channel, float vel, const ParamSnapshot& s, bool isLegato)
{
    bool wasActive = v.active;
    int chIdx = juce::jlimit(0, 15, channel - 1);
    float target = midiNoteToHz(static_cast<float>(note));
    v.midiNote = note;
    v.midiChannel = channel;
    v.velocity = vel;
    v.targetFreq = target;
    v.noteOnAge = ++ageCounter;
    v.held = true;
    v.sustained = false;
    v.needsCtrlUpdate = true;

    // Initialize per-note MPE pitch/pressure/slide from pre-NoteOn channel values (per MPE spec!)
    const bool effectiveMpe = s.mpeEnabled || hostMpeZoneActive;
    if (effectiveMpe && channel >= 2)
    {
        v.mpePitchBend = v.mpePitchSmooth = mpeChanBend[static_cast<size_t>(chIdx)];
        v.mpePressure  = v.mpePressureSmooth = mpeChanPressure[static_cast<size_t>(chIdx)];
        v.mpeSlide     = v.mpeSlideSmooth = mpeChanSlide[static_cast<size_t>(chIdx)];
    }
    else
    {
        v.mpePitchBend = v.mpePitchSmooth = 0.0f;
        v.mpePressure  = v.mpePressureSmooth = 0.0f;
        v.mpeSlide     = v.mpeSlideSmooth = 0.0f;
    }

    if (!isLegato)
    {
        // Capture current audio output into click-free 4 ms micro-fade tail if stealing/retriggering an active voice!
        if (wasActive)
        {
            clickTailL += v.lastOutL;
            clickTailR += v.lastOutR;
            v.lastOutL = 0.0f;
            v.lastOutR = 0.0f;
        }

        v.currentFreq = (s.glideTime > 0.002f && hasLastMonoNote) ? lastMonoFreq : target;
        v.active = true;

        static constexpr float kPbRangeSemis[5] = { 2.0f, 7.0f, 12.0f, 24.0f, 48.0f };
        const float mpeRange = (s.pbRange == 3) ? 24.0f : hostMpeMemberRangeSemis;
        float initPbSemi = livePitchBend.load(std::memory_order_relaxed) * kPbRangeSemis[juce::jlimit(0, 4, s.pbRange)];
        if (effectiveMpe && channel >= 2)
            initPbSemi += v.mpePitchBend * mpeRange;
        const float initBendRatio = (std::abs(initPbSemi) < 1e-4f) ? 1.0f : std::pow(2.0f, initPbSemi / 12.0f);
        float freqA = target * initBendRatio * std::pow(2.0f, (static_cast<float>(s.oscAOct) * 12.0f + static_cast<float>(s.oscASemi)) / 12.0f);
        float freqB = target * initBendRatio * std::pow(2.0f, (static_cast<float>(s.oscBOct) * 12.0f + static_cast<float>(s.oscBSemi)) / 12.0f);

        v.oscA.reset(s.oscAEngine, s.oscARandPhase, v.rngState, freqA, static_cast<float>(sampleRate), vel);
        v.oscB.reset(s.oscBEngine, s.oscBRandPhase, v.rngState, freqB, static_cast<float>(sampleRate), vel);
        v.dx7Phase.fill(0.0f);
        v.dx7Fb1 = v.dx7Fb2 = 0.0f;
        v.ssm2044.fill(0.0f);
        v.ssm2044R.fill(0.0f);
        v.ssmPrevIn = 0.0f;
        v.ssmPrevInR = 0.0f;
        v.laPcmAge = 0.0f;
        v.laRingPrevL = v.laRingPrevR = 0.0f;
        v.laRingDcL = v.laRingDcR = 0.0f;
        v.vlWriteIdx = 0;
        v.vlStepPhase = 0.0f;
        v.vlPrevSample = v.vlCurrSample = v.vlJetState = 0.0f;
        v.vlApPrev = v.vlApState = v.vlAirLpHi = 0.0f;
        if (s.synthModel == Model_VirtuosoVL1)
        {
            v.oscA.clearDelayLine();
            v.oscB.clearDelayLine();
            if (s.oscAWt == 7)
            {
                const float wgSr = (sampleRate > 110000.0) ? static_cast<float>(sampleRate * 0.5) : static_cast<float>(sampleRate);
                v.oscA.excitePhysical(freqA, wgSr, vel, v.rngState);
                v.vlWriteIdx = juce::jlimit(16, WavetableOscillator::kMaxKsDelay - 4, static_cast<int>(wgSr / std::max(28.0f, freqA)));
            }
        }
        if (s.synthModel == Model_Hexa6)
        {
            // Organic independent voice-card PWM & VCO phase per Polysix voice!
            v.rngState = v.rngState * 1664525u + 1013904223u;
            v.dx7Phase[2] = static_cast<float>(v.rngState & 0xFFFFu) / 65536.0f;
        }
        v.subNoise.reset();
        v.filter.reset();
        if (s.flt2On) v.filter2.reset();
        // Start amp envelope smoothly from 0 (never jumps from old high level on retrigger!)
        for (int e = 0; e < 3; ++e)
        {
            v.envs[static_cast<size_t>(e)].reset();
            v.envs[static_cast<size_t>(e)].noteOn();
        }
        for (int l = 0; l < 3; ++l) v.lfos[static_cast<size_t>(l)].trigger(s.lfoMode[l]);
    }
    else
    {
        v.active = true;
        // Authentic hammer-on pluck in Legato mode when Virtuoso VL1 is on Nylon Acoustic (inst == 7)
        if (s.synthModel == Model_VirtuosoVL1 && s.oscAWt == 7)
        {
            const float wgSr = (sampleRate > 110000.0) ? static_cast<float>(sampleRate * 0.5) : static_cast<float>(sampleRate);
            const float freqLeg = target * std::pow(2.0f, (static_cast<float>(s.oscAOct) * 12.0f + static_cast<float>(s.oscASemi)) / 12.0f);
            v.oscA.excitePhysical(freqLeg, wgSr, vel * 0.72f, v.rngState);
            v.vlWriteIdx = juce::jlimit(16, WavetableOscillator::kMaxKsDelay - 4, static_cast<int>(wgSr / std::max(28.0f, freqLeg)));
            v.vlApPrev = v.vlApState = 0.0f;
        }
    }
    lastMonoFreq = target;
    hasLastMonoNote = true;
}

void LarusSynthEngine::handleMidiMessage(const juce::MidiMessage& msg, const ParamSnapshot& s)
{
    const int ch = juce::jlimit(1, 16, msg.getChannel());
    const size_t chIdx = static_cast<size_t>(ch - 1);

    if (msg.isNoteOn())
    {
        int note = msg.getNoteNumber();
        float vel = msg.getFloatVelocity();

        // Auto-detect DAW MPE channel rotation (e.g. Ableton Live sending simultaneous notes on Ch 2 + Ch 3)
        // so MPE Note Expression pitch curves (+/-48 st) work seamlessly on ALL 18 synths!
        if (!hostMpeZoneActive && ch >= 2)
        {
            for (const auto& v : voices)
            {
                if (v.active && v.midiChannel >= 2 && v.midiChannel != ch)
                {
                    hostMpeZoneActive = true;
                    break;
                }
            }
        }

        if (s.synthModel == Model_ModelV)
        {
            if (lastChimeraChannel >= 2 && ch >= 2 && ch != lastChimeraChannel)
                hostMpeZoneActive = true;
            lastChimeraChannel = ch;
            chimeraVocal.noteOnRT(note, vel, ch);
            return;
        }

        // In MPE mode, ALWAYS allow polyphonic per-channel voices (never collapse MPE chords into Mono!)
        if (!s.mpeEnabled && (s.polyMode == 1 || s.polyMode == 2))
        {
            // Push/move note onto zero-alloc Mono Held-Note Stack (last-note priority for authentic trills & 303 slides!)
            for (int i = 0; i < monoStackSize; ++i)
            {
                if (monoNoteStack[static_cast<size_t>(i)].note == note)
                {
                    for (int j = i; j < monoStackSize - 1; ++j)
                        monoNoteStack[static_cast<size_t>(j)] = monoNoteStack[static_cast<size_t>(j + 1)];
                    --monoStackSize;
                    break;
                }
            }
            if (monoStackSize >= static_cast<int>(monoNoteStack.size()))
            {
                for (int j = 0; j < monoStackSize - 1; ++j)
                    monoNoteStack[static_cast<size_t>(j)] = monoNoteStack[static_cast<size_t>(j + 1)];
                --monoStackSize;
            }
            monoNoteStack[static_cast<size_t>(monoStackSize++)] = { note, ch, vel };

            bool anyHeld = voices[0].active && voices[0].held;
            bool legato = (s.polyMode == 2 && anyHeld);
            for (int i = 1; i < kMaxVoices; ++i)
            {
                auto& ov = voices[static_cast<size_t>(i)];
                if (ov.active)
                {
                    clickTailL += ov.lastOutL;
                    clickTailR += ov.lastOutR;
                    ov.lastOutL = ov.lastOutR = 0.0f;
                }
                ov.active = false;
                ov.held = false;
                ov.sustained = false;
            }
            triggerVoice(voices[0], note, ch, vel, s, legato);
        }
        else
        {
            // Enforce authentic hardware polyphony cap (Oracle V=5, Aurelia/Hexa=6, Helios/Solstice/Titan/Page/Linear/Cobalt=8,
            // ARP 2600/Odyssey=2-voice authentic Duophonic! Mono legends still allow 8 voices if user toggles Poly mode!)
            const auto& prof = getSynthModelProfile(s.synthModel);
            int voiceCap = kMaxVoices;
            if (prof.voiceCap >= 2)
            {
                voiceCap = prof.voiceCap;
            }
            else if (prof.voiceCap == 1)
            {
                voiceCap = 8;
            }
            if (s.synthModel == Model_LarusDefault)
            {
                const int totUni = (s.oscAOn ? s.oscAUnison : 0) + (s.oscBOn ? s.oscBUnison : 0);
                const bool dualGran = (s.oscAOn && s.oscAEngine == Engine_Granular && s.oscBOn && s.oscBEngine == Engine_Granular);
                if (dualGran || totUni >= 8)      voiceCap = 8;
                else if (totUni >= 5)             voiceCap = 10;
                else                              voiceCap = 12;
            }
            if (s.mpeEnabled && voiceCap < 8)
                voiceCap = 8;
            voiceCap = juce::jlimit(1, kMaxVoices, voiceCap);

            for (int i = voiceCap; i < kMaxVoices; ++i)
            {
                auto& ov = voices[static_cast<size_t>(i)];
                if (ov.active)
                {
                    clickTailL += ov.lastOutL;
                    clickTailR += ov.lastOutR;
                    ov.lastOutL = ov.lastOutR = 0.0f;
                    ov.active = ov.held = ov.sustained = false;
                }
            }

            SynthVoice* chosen = nullptr;
            if (s.mpeEnabled && ch >= 2)
            {
                for (int i = 0; i < voiceCap; ++i)
                {
                    auto& v = voices[static_cast<size_t>(i)];
                    if (v.active && v.midiChannel == ch && v.midiNote == note) { chosen = &v; break; }
                }
            }
            if (!chosen)
            {
                for (int i = 0; i < voiceCap; ++i)
                {
                    auto& v = voices[static_cast<size_t>(i)];
                    if (v.active && !v.held && v.midiNote == note) { chosen = &v; break; }
                }
            }
            if (!chosen)
            {
                for (int i = 0; i < voiceCap; ++i)
                {
                    auto& v = voices[static_cast<size_t>(i)];
                    if (!v.active) { chosen = &v; break; }
                }
            }
            if (!chosen)
            {
                float lowestAmp = 999.0f;
                for (int i = 0; i < voiceCap; ++i)
                {
                    auto& v = voices[static_cast<size_t>(i)];
                    if (!v.held)
                    {
                        float a = v.envs[0].getCurrentValue();
                        if (a < lowestAmp) { lowestAmp = a; chosen = &v; }
                    }
                }
            }
            if (!chosen)
            {
                chosen = &voices[0];
                for (int i = 1; i < voiceCap; ++i)
                {
                    auto& v = voices[static_cast<size_t>(i)];
                    if (v.noteOnAge < chosen->noteOnAge) chosen = &v;
                }
            }
            triggerVoice(*chosen, note, ch, vel, s, false);
        }
    }
    else if (msg.isNoteOff())
    {
        int note = msg.getNoteNumber();
        if (s.synthModel == Model_ModelV)
        {
            chimeraVocal.noteOffRT(note, ch);
            return;
        }
        // Mono / Legato Last-Note-Priority return (holding C2 + hammering G2 + releasing G2 smoothly returns to C2!)
        if (!s.mpeEnabled && (s.polyMode == 1 || s.polyMode == 2))
        {
            for (int i = 0; i < monoStackSize; ++i)
            {
                if (monoNoteStack[static_cast<size_t>(i)].note == note)
                {
                    for (int j = i; j < monoStackSize - 1; ++j)
                        monoNoteStack[static_cast<size_t>(j)] = monoNoteStack[static_cast<size_t>(j + 1)];
                    --monoStackSize;
                    break;
                }
            }
            if (monoStackSize > 0 && voices[0].active)
            {
                const auto& prev = monoNoteStack[static_cast<size_t>(monoStackSize - 1)];
                if (voices[0].midiNote != prev.note)
                    triggerVoice(voices[0], prev.note, prev.channel, prev.velocity, s, s.polyMode == 2);
                return;
            }
        }
        for (auto& v : voices)
        {
            bool chMatches = (!s.mpeEnabled) || (v.midiChannel == ch);
            if (v.active && v.held && v.midiNote == note && chMatches)
            {
                v.held = false;
                if (sustainPedalDown)
                    v.sustained = true;
                else
                    for (auto& e : v.envs) e.noteOff();
            }
        }
    }
    else if (msg.isAllNotesOff() || msg.isAllSoundOff())
    {
        if (s.synthModel == Model_ModelV)
            chimeraVocal.reset();
        sustainPedalDown = false;
        monoStackSize = 0;
        for (auto& v : voices)
        {
            v.held = false;
            v.sustained = false;
            for (auto& e : v.envs) e.noteOff();
            if (msg.isAllSoundOff()) v.active = false;
        }
    }
    else if (msg.isPitchWheel())
    {
        const float bendVal = juce::jlimit(-1.0f, 1.0f, (static_cast<float>(msg.getPitchWheelValue()) - 8192.0f) / 8192.0f);
        mpeChanBend[chIdx] = bendVal;
        const bool effectiveMpe = s.mpeEnabled || hostMpeZoneActive;

        if (s.synthModel == Model_ModelV)
        {
            // Model V (CHIMERA) is monophonic: honor Ch 1 global wheel, non-MPE wheel, AND active MPE member channel!
            if (!effectiveMpe || ch == 1)
                livePitchBend.store(bendVal, std::memory_order_relaxed);
            else if (ch == lastChimeraChannel)
                mpeChanBend[chIdx] = bendVal;
            else if (std::abs(bendVal) > 1e-4f)
                livePitchBend.store(bendVal, std::memory_order_relaxed);
            return;
        }

        if (ch == 1)
        {
            // Master Channel 1 Pitch Wheel ALWAYS bends all voices cleanly!
            livePitchBend.store(bendVal, std::memory_order_relaxed);
        }
        else if (effectiveMpe)
        {
            // MPE Member Channel 2..16: bend voices on this member channel; if no voice lives on `ch`
            // (e.g., notes on Ch 1 via keyboard/DAW while hardware controller bends on Ch 2), fall back to global bend!
            bool matchedAny = false;
            for (auto& v : voices)
            {
                if (v.active && v.midiChannel == ch)
                {
                    v.mpePitchBend = bendVal;
                    matchedAny = true;
                }
            }
            if (!matchedAny)
                livePitchBend.store(bendVal, std::memory_order_relaxed);
        }
        else
        {
            // Non-MPE mode: accept pitch bend from ANY MIDI channel, while protecting against Ableton Live MPE
            // pre-NoteOn neutral (0.0) resets on an idle channel wiping out an active pitch bend on another channel!
            bool matchedOnCh = false;
            bool otherChanHasActiveBend = false;
            for (const auto& v : voices)
            {
                if (!v.active) continue;
                if (v.midiChannel == ch) matchedOnCh = true;
                else if (v.midiChannel >= 2 && std::abs(mpeChanBend[static_cast<size_t>(juce::jlimit(0, 15, v.midiChannel - 1))]) > 1e-4f)
                    otherChanHasActiveBend = true;
            }
            if (std::abs(bendVal) > 1e-4f || matchedOnCh || !otherChanHasActiveBend)
                livePitchBend.store(bendVal, std::memory_order_relaxed);
        }
    }
    else if (msg.isController())
    {
        int cc = msg.getControllerNumber();
        int rawVal = msg.getControllerValue();
        float val = static_cast<float>(rawVal) / 127.0f;
        if (cc == 101)
        {
            rpnMsb[chIdx] = rawVal;
        }
        else if (cc == 100)
        {
            rpnLsb[chIdx] = rawVal;
        }
        else if (cc == 6) // RPN Data Entry MSB (MPE Configuration Message RPN 0,6 & Pitch Bend Sensitivity RPN 0,0!)
        {
            if (rpnMsb[chIdx] == 0 && rpnLsb[chIdx] == 6 && ch == 1)
            {
                hostMpeZoneActive = (rawVal > 0);
                if (hostMpeZoneActive)
                    hostMpeMemberRangeSemis = 48.0f; // MPE Spec default member pitch bend range!
            }
            else if (rpnMsb[chIdx] == 0 && rpnLsb[chIdx] == 0 && ch >= 2 && rawVal > 0)
            {
                hostMpeMemberRangeSemis = juce::jlimit(1.0f, 96.0f, static_cast<float>(rawVal));
            }
        }
        else if (cc == 1)
        {
            liveModWheel.store(juce::jlimit(0.0f, 1.0f, val), std::memory_order_relaxed);
        }
        else if (cc == 64 && (!s.mpeEnabled || ch == 1))
        {
            bool down = (rawVal >= 64);
            if (sustainPedalDown && !down)
            {
                for (auto& v : voices)
                {
                    if (v.active && v.sustained && !v.held)
                    {
                        v.sustained = false;
                        for (auto& e : v.envs) e.noteOff();
                    }
                }
            }
            sustainPedalDown = down;
        }
        else if (cc == 74) // MPE Slide / Timbre (Y-Axis)
        {
            if (!(s.mpeEnabled || hostMpeZoneActive) || ch == 1)
            {
                mpeMasterSlide = val;
            }
            else
            {
                mpeChanSlide[chIdx] = val;
                for (auto& v : voices)
                    if (v.active && v.midiChannel == ch)
                        v.mpeSlide = val;
            }
        }
    }
    else if (msg.isChannelPressure())
    {
        float pr = static_cast<float>(msg.getChannelPressureValue()) / 127.0f;
        if (!s.mpeEnabled || ch == 1)
        {
            aftertouch = pr;
        }
        else
        {
            mpeChanPressure[chIdx] = pr;
            for (auto& v : voices)
                if (v.active && v.midiChannel == ch)
                    v.mpePressure = pr;
        }
    }
    else if (msg.isAftertouch()) // Polyphonic Key Pressure (per-note!)
    {
        int note = msg.getNoteNumber();
        float pr = static_cast<float>(msg.getAfterTouchValue()) / 127.0f;
        for (auto& v : voices)
            if (v.active && v.midiNote == note)
                v.mpePressure = pr;
    }
}

void LarusSynthEngine::renderBlock(juce::AudioBuffer<float>& buffer,
                                   juce::MidiBuffer& midiMessages,
                                   juce::AudioProcessorValueTreeState& apvts,
                                   double bpm,
                                   double ppqPosition,
                                   bool hostPlaying)
{
    juce::ScopedNoDenormals noDenormals;

    const int numSamples = buffer.getNumSamples();
    buffer.clear();
    if (numSamples <= 0 || buffer.getNumChannels() < 2)
        return;

    // 1. Process Scale Lock, Chord Mode, Strum/Humanize, and 16-Step Arpeggiator BEFORE synthesis!
    arpEngine.processMidi(midiMessages, numSamples, apvts, bpm);

    ParamSnapshot s;
    readParameters(apvts, s);
    s.fx.bpm              = bpm;
    s.fx.ppqPosition      = ppqPosition;
    s.fx.hostPlaying      = hostPlaying;
    s.fx.junoBbdMode      = (s.synthModel == Model_Aurelia106);
    s.fx.springReverbMode = (s.synthModel == Model_Patchwerk2600);
    s.fx.highShelfAir     = (s.synthModel <= Model_Pulse101) ? getSynthModelProfile(s.synthModel).highShelfAir : 0.0f;

    float* outL = buffer.getWritePointer(0);
    float* outR = buffer.getWritePointer(1);
    const float sr = static_cast<float>(sampleRate);

    const auto& granA = granularBank.getSample(0);
    const auto& granB = granularBank.getSample(1);

    float lfoRates[3];
    for (int i = 0; i < 3; ++i)
        lfoRates[i] = s.lfoSync[i] ? LFOGenerator::syncDivToHz(s.lfoSyncDiv[i], static_cast<float>(bpm)) : s.lfoRate[i];

    const bool hasGlide = (s.glideTime > 0.001f);
    const float invGlideTau = hasGlide ? (-1.0f / std::max(1.0f, s.glideTime * sr * 0.25f)) : 0.0f;

    float totalSrcWeight = (s.oscAOn ? s.oscALevel : 0.0f)
                         + (s.oscBOn ? s.oscBLevel : 0.0f)
                         + (s.subOn  ? s.subLevel * 0.65f : 0.0f);
    float srcHeadroom = (totalSrcWeight > 1.0f) ? (1.0f / std::sqrt(totalSrcWeight)) : 1.0f;

    auto midiIt = midiMessages.cbegin();
    const auto midiEnd = midiMessages.cend();

    float fxReverbModAccum = 0.0f;
    float fxDelayModAccum = 0.0f;
    int fxModSamples = 0;
    std::array<float, ModDst_Count> lastVoiceMod {};
    bool capturedMod = false;

    static constexpr float kPbRangeSemis[5] = { 2.0f, 7.0f, 12.0f, 24.0f, 48.0f };
    const float pbSemisRange = kPbRangeSemis[juce::jlimit(0, 4, s.pbRange)];
    // Standard MPE Member Channel pitch bend range is +/-48 semitones (or host RPN 0,0 / user +/-24 selection!)
    const float mpeMemberBendSemis = (s.pbRange == 3) ? 24.0f : hostMpeMemberRangeSemis;
    const auto& modelProf = getSynthModelProfile(s.synthModel);
    const float effVintageDrift = std::max(s.vintageDrift, modelProf.baseDrift);

    // Map each earlier classic hardware model (0..10) to its circuit-accurate filter topology (12..16 untouched!)
    int filterCircuit = Circuit_Standard;
    switch (s.synthModel)
    {
        case Model_OracleV:       filterCircuit = Circuit_ProphetOTA;    break;
        case Model_Helios8:       filterCircuit = Circuit_RolandIR3109;  break;
        case Model_Solstice80:    filterCircuit = Circuit_YamahaIG00156; break;
        case Model_Aurelia106:    filterCircuit = Circuit_RolandIR3109;  break;
        case Model_TitanXa:       filterCircuit = Circuit_OberheimCEM;   break;
        case Model_MonolithD:     filterCircuit = Circuit_MoogLadder2x;  break;
        case Model_Patchwerk2600: filterCircuit = Circuit_Arp4012;       break;
        case Model_Viper20:       filterCircuit = Circuit_Korg35_2x;     break;
        case Model_Acidline303:   filterCircuit = Circuit_Diode303_2x;   break;
        case Model_Pulse101:      filterCircuit = Circuit_RolandIR3109;  break;
        case Model_NomadII:       filterCircuit = Circuit_Arp4012;       break; // Authentic ARP 4075 24dB filter bite!
        default:                  filterCircuit = Circuit_Standard;      break;
    }

    // Precompute block-constant oscillator pitch ratios & active modulation slot list ONCE per block!
    const float basePitchA = (s.oscAOct == 0 && s.oscASemi == 0 && std::abs(s.oscAFine) < 1e-3f)
        ? 1.0f
        : std::pow(2.0f, (static_cast<float>(s.oscAOct) * 12.0f + static_cast<float>(s.oscASemi) + s.oscAFine * 0.01f) / 12.0f);
    const float basePitchB = (s.oscBOct == 0 && s.oscBSemi == 0 && std::abs(s.oscBFine) < 1e-3f)
        ? 1.0f
        : std::pow(2.0f, (static_cast<float>(s.oscBOct) * 12.0f + static_cast<float>(s.oscBSemi) + s.oscBFine * 0.01f) / 12.0f);

    struct ActiveModSlot { int src; int dst; float amt; };
    ActiveModSlot activeMods[8];
    int numActiveMods = 0;
    bool needLfo[3] = { false, false, false };
    bool needEnv[3] = { true, (s.synthModel == Model_Vektor7 || s.synthModel == Model_ClavierII || s.synthModel == Model_PageIIx || s.synthModel == Model_Acidline303 || s.synthModel == Model_Linear50 || s.synthModel == Model_MeridianM1 || s.synthModel == Model_VirtuosoVL1 || s.synthModel == Model_Colossus55 || s.synthModel == Model_Cobalt22), false };
    bool modWheelRoutedInMatrix = false;
    for (int m = 0; m < 8; ++m)
    {
        if (s.modSrc[m] != ModSrc_Off && s.modDst[m] != ModDst_None && std::abs(s.modAmt[m]) >= 1e-4f)
        {
            int dst = juce::jlimit(0, static_cast<int>(ModDst_Count) - 1, s.modDst[m]);
            activeMods[numActiveMods++] = { s.modSrc[m], dst, s.modAmt[m] };
            if (s.modSrc[m] >= ModSrc_Lfo1 && s.modSrc[m] <= ModSrc_Lfo3)
                needLfo[s.modSrc[m] - ModSrc_Lfo1] = true;
            if (s.modSrc[m] >= ModSrc_Env1 && s.modSrc[m] <= ModSrc_Env3)
                needEnv[s.modSrc[m] - ModSrc_Env1] = true;
            if (s.modSrc[m] == ModSrc_ModWheel)
                modWheelRoutedInMatrix = true;
        }
    }

    float lastBendTotal = -999.0f;
    float bendRatio = 1.0f;

    // Voice-Outer, MIDI-Sliced 32-Sample Sub-Block Renderer (Arturia / Diva / Vital architecture!)
    // Eliminates L1/L2 cache thrashing across voices & allows full CPU register hoisting + SIMD pipelining!
    static constexpr int kSubBlock = 32;
    float env0Buf[kSubBlock];
    float bBufL[kSubBlock], bBufR[kSubBlock];
    float aBufL[kSubBlock], aBufR[kSubBlock];
    float fmMono[kSubBlock];
    float toFltL[kSubBlock], toFltR[kSubBlock];
    float fltOutL[kSubBlock], fltOutR[kSubBlock];
    float f2BufL[kSubBlock], f2BufR[kSubBlock];
    float bypassL[kSubBlock], bypassR[kSubBlock];

    const bool needFmBuf = (s.oscAOn && s.oscBOn && s.oscAWarpMode == Warp_FM && s.oscAWarpAmt > 1e-4f);
    const bool routeA = s.fltOn && s.fltRouteA;
    const bool routeB = s.fltOn && s.fltRouteB;
    const bool routeSub = s.fltOn && s.fltRouteSub && !s.subDirect;
    const bool routeNoise = s.fltOn && s.fltRouteNoise;
    const bool anyBypass = (s.oscAOn && !routeA) || (s.oscBOn && !routeB) || (s.subOn && !routeSub) || (s.noiseOn && !routeNoise);

    int samplePos = 0;
    int chimeraActiveVoices = 0;
    if (s.synthModel == Model_ModelV)
    {
        chimeraVocal.ensureInitialized();
        const float targetMw = liveModWheel.load(std::memory_order_relaxed);
        modWheelSmooth += (1.0f - std::exp(-0.019f * static_cast<float>(numSamples))) * (targetMw - modWheelSmooth);

        ChimeraParamsC cp {};
        cp.mode          = juce::jlimit(0, 4, s.oscAWt);
        cp.body          = juce::jlimit(0, 2, s.oscBWt);
        cp.creature_idx  = chimeraVocal.getCreatureIndex();
        cp.lang          = chimeraVocal.getLang();
        cp.tongue_x      = juce::jlimit(0.0f, 1.0f, s.oscAWtPos);
        cp.tongue_y      = juce::jlimit(0.0f, 1.0f, s.oscAWarpAmt);
        cp.jaw_open      = juce::jlimit(0.0f, 1.0f, s.oscADetune);
        cp.lip_round     = juce::jlimit(0.0f, 1.0f, s.oscABlend);
        cp.tension       = juce::jlimit(0.0f, 1.0f, s.oscBWtPos);
        cp.breathiness   = juce::jlimit(0.0f, 1.0f, s.oscBWarpAmt);
        cp.brightness    = juce::jlimit(0.0f, 1.0f, s.oscBDetune);
        cp.nasality      = juce::jlimit(0.0f, 1.0f, s.oscBBlend);
        cp.roughness     = juce::jlimit(0.0f, 1.0f, s.fltDrive);
        cp.larynx        = juce::jlimit(0.0f, 1.0f, s.fltRes);
        cp.vibrato_rate  = juce::jlimit(0.5f, 10.0f, s.lfoRate[0]);
        cp.vibrato_depth = juce::jlimit(0.0f, 80.0f, std::abs(s.modAmt[0]) * 75.0f + modWheelSmooth * 35.0f);
        cp.glide         = juce::jlimit(0.01f, 0.50f, 0.015f + s.glideTime * 0.45f);
        cp.voiced        = s.oscBOn ? 1 : 0;
        chimeraVocal.setParamsRT(cp);

        auto syncChimeraPitchBend = [&]() noexcept
        {
            float pbSemi = livePitchBend.load(std::memory_order_relaxed) * pbSemisRange;
            const bool effMpe = s.mpeEnabled || hostMpeZoneActive;
            const float effMpeRange = (s.pbRange == 3) ? 24.0f : hostMpeMemberRangeSemis;
            if (effMpe && lastChimeraChannel >= 2 && lastChimeraChannel <= 16)
                pbSemi += mpeChanBend[static_cast<size_t>(lastChimeraChannel - 1)] * effMpeRange;
            chimeraVocal.setPitchBendRT(std::pow(2.0, static_cast<double>(pbSemi) / 12.0));
        };
        syncChimeraPitchBend();

        const float vGain = juce::jlimit(0.0f, 1.5f, s.oscALevel * 1.15f);
        while (samplePos < numSamples)
        {
            while (midiIt != midiEnd && (*midiIt).samplePosition <= samplePos)
            {
                handleMidiMessage((*midiIt).getMessage(), s);
                ++midiIt;
            }
            // Re-sync pitch bend sample-accurately right after draining MIDI events up to samplePos!
            syncChimeraPitchBend();

            int chunkEnd = numSamples;
            if (midiIt != midiEnd && (*midiIt).samplePosition < chunkEnd)
                chunkEnd = (*midiIt).samplePosition;
            const int n = chunkEnd - samplePos;
            if (n > 0)
            {
                int vc = chimeraVocal.renderRT(outL + samplePos, outR + samplePos, n);
                if (vc > chimeraActiveVoices) chimeraActiveVoices = vc;
                for (int i = 0; i < n; ++i)
                {
                    float sL = outL[samplePos + i] * vGain;
                    float sR = outR[samplePos + i] * vGain;
                    // Finite/NaN numeric safety guard across FFI boundary (audio-numerics-review!)
                    outL[samplePos + i] = std::isfinite(sL) ? juce::jlimit(-2.0f, 2.0f, sL) : 0.0f;
                    outR[samplePos + i] = std::isfinite(sR) ? juce::jlimit(-2.0f, 2.0f, sR) : 0.0f;
                }
            }
            samplePos = chunkEnd;
        }
    }
    while (samplePos < numSamples)
    {
        while (midiIt != midiEnd && (*midiIt).samplePosition <= samplePos)
        {
            handleMidiMessage((*midiIt).getMessage(), s);
            ++midiIt;
        }

        int chunkEnd = std::min(numSamples, samplePos + kSubBlock);
        if (midiIt != midiEnd && (*midiIt).samplePosition < chunkEnd)
            chunkEnd = (*midiIt).samplePosition;
        const int n = chunkEnd - samplePos;
        if (n <= 0) continue;

        const float nF = static_cast<float>(n);
        const float ctrlSr = sr / nF;

        const float bendTotal = livePitchBend.load(std::memory_order_relaxed) * pbSemisRange;
        if (std::abs(bendTotal - lastBendTotal) > 1e-4f)
        {
            lastBendTotal = bendTotal;
            bendRatio = (std::abs(bendTotal) < 1e-4f) ? 1.0f : std::pow(2.0f, bendTotal / 12.0f);
        }

        const float targetMw = liveModWheel.load(std::memory_order_relaxed);
        modWheelSmooth += (1.0f - std::exp(-0.019f * nF)) * (targetMw - modWheelSmooth);
        if (modWheelSmooth > 0.001f)
        {
            modVibPhase += 5.6f * (nF / sr);
            if (modVibPhase >= 1.0f) modVibPhase -= std::floor(modVibPhase);
        }
        const float effModWheel = modWheelSmooth;
        const float defaultVibRatio = (!modWheelRoutedInMatrix && effModWheel > 0.002f)
            ? std::pow(2.0f, (FastTrigLUT::get().sin01(modVibPhase) * effModWheel * 0.55f) / 12.0f)
            : 1.0f;

        const float chunkGlideCoeff = hasGlide ? std::exp(invGlideTau * nF) : 0.0f;
        float* chunkOutL = outL + samplePos;
        float* chunkOutR = outR + samplePos;

        for (size_t vIdx = 0; vIdx < voices.size(); ++vIdx)
        {
            auto& v = voices[vIdx];
            if (!v.active) continue;

            // 1. Render Amp Envelope (ENV1) across the n-sample sub-block first (early-out if idle!)
            int activeLen = 0;
            for (int i = 0; i < n; ++i)
            {
                env0Buf[i] = v.envs[0].process(sr, s.envA[0], s.envD[0], s.envS[0], s.envR[0]);
                if (!v.envs[0].isActive())
                {
                    v.active = false;
                    break;
                }
                activeLen = i + 1;
            }
            if (activeLen == 0)
            {
                v.lastOutL = v.lastOutR = 0.0f;
                continue;
            }

            // 2. Glide & Control-Rate Mod Matrix / LFOs / ENV2-3 / MPE / Vintage Drift ONCE per sub-block!
            if (hasGlide)
                v.currentFreq = v.targetFreq + (v.currentFreq - v.targetFreq) * chunkGlideCoeff;
            else
                v.currentFreq = v.targetFreq;

            v.needsCtrlUpdate = false;
            float envVal[3] = { env0Buf[0], 0.0f, 0.0f };
            if (needEnv[1]) envVal[1] = v.envs[1].process(ctrlSr, s.envA[1], s.envD[1], s.envS[1], s.envR[1]);
            if (needEnv[2]) envVal[2] = v.envs[2].process(ctrlSr, s.envA[2], s.envD[2], s.envS[2], s.envR[2]);

            float lfoVal[3] = { 0.0f, 0.0f, 0.0f };
            for (int l = 0; l < 3; ++l)
            {
                if (needLfo[l])
                    lfoVal[l] = v.lfos[static_cast<size_t>(l)].process(ctrlSr, lfoRates[l], s.lfoShape[l], s.lfoMode[l], v.rngState,
                                                                       &customLfoCurves[static_cast<size_t>(l)]);
            }

            if (s.mpeEnabled)
            {
                const float mpeAlpha = std::min(1.0f, 0.016f * nF);
                v.mpePressureSmooth += mpeAlpha * (v.mpePressure - v.mpePressureSmooth);
                v.mpeSlideSmooth    += mpeAlpha * (v.mpeSlide    - v.mpeSlideSmooth);
            }

            v.cachedMod.fill(0.0f);
            for (int m = 0; m < numActiveMods; ++m)
            {
                const auto& am = activeMods[m];
                float srcV = 0.0f;
                switch (am.src)
                {
                    case ModSrc_Env1:     srcV = envVal[0]; break;
                    case ModSrc_Env2:     srcV = envVal[1]; break;
                    case ModSrc_Env3:     srcV = envVal[2]; break;
                    case ModSrc_Lfo1:     srcV = lfoVal[0]; break;
                    case ModSrc_Lfo2:     srcV = lfoVal[1]; break;
                    case ModSrc_Lfo3:     srcV = lfoVal[2]; break;
                    case ModSrc_Velocity: srcV = v.velocity; break;
                    case ModSrc_ModWheel: srcV = effModWheel; break;
                    case ModSrc_Macro1:   srcV = s.macros[0]; break;
                    case ModSrc_Macro2:   srcV = s.macros[1]; break;
                    case ModSrc_Macro3:   srcV = s.macros[2]; break;
                    case ModSrc_Macro4:   srcV = s.macros[3]; break;
                    case ModSrc_Aftertouch: srcV = std::max(aftertouch, v.mpePressureSmooth); break;
                    case ModSrc_Slide:      srcV = std::max(mpeMasterSlide, v.mpeSlideSmooth); break;
                    default: break;
                }
                v.cachedMod[static_cast<size_t>(am.dst)] += srcV * am.amt;
            }

            if (!modWheelRoutedInMatrix && effModWheel > 0.002f)
            {
                v.cachedMod[ModDst_FltCutoff] += effModWheel * 0.38f;
                v.cachedMod[ModDst_OscAWtPos] += effModWheel * 0.20f;
                v.cachedMod[ModDst_FltRes]    += effModWheel * 0.08f;
            }

            const float effPres = std::max(aftertouch, v.mpePressureSmooth);
            float cs80AftertouchVibRatio = 1.0f;
            if (effPres > 0.005f && (s.mpeEnabled || modelProf.aftertouchBoost > 0.01f))
            {
                v.cachedMod[ModDst_FltCutoff] += effPres * ((s.mpeEnabled ? 0.22f : 0.0f) + modelProf.aftertouchBoost * 0.45f);
                // Authentic Yamaha CS-80 Poly-Aftertouch -> Expressive Sub-Vibrato (classic Vangelis brass bloom!)
                if (s.synthModel == Model_Solstice80)
                {
                    const float vibPhase = v.vintageDriftPhase * 28.0f;
                    const float vibCents = FastTrigLUT::get().sin01(vibPhase - std::floor(vibPhase)) * effPres * 32.0f;
                    cs80AftertouchVibRatio = std::pow(2.0f, vibCents * (1.0f / 1200.0f));
                }
            }

            float driftPitchRatio = 1.0f;
            if (effVintageDrift > 0.002f)
            {
                v.vintageDriftPhase += (0.18f + 0.07f * std::abs(v.vintagePitchSeed)) * (nF / sr);
                if (v.vintageDriftPhase >= 1.0f) v.vintageDriftPhase -= std::floor(v.vintageDriftPhase);
                float slowLfo = FastTrigLUT::get().sin01(v.vintageDriftPhase);
                float cents = effVintageDrift * (v.vintagePitchSeed * 10.0f + slowLfo * 4.5f);
                driftPitchRatio = std::pow(2.0f, cents * (1.0f / 1200.0f));
            }

            float mpeBendRatio = 1.0f;
            if (s.mpeEnabled || hostMpeZoneActive)
            {
                const float effMpeRange = (s.pbRange == 3) ? 24.0f : hostMpeMemberRangeSemis;
                v.mpePitchSmooth += std::min(1.0f, 0.022f * nF) * (v.mpePitchBend - v.mpePitchSmooth);
                if (std::abs(v.mpePitchSmooth) > 1e-4f)
                    mpeBendRatio = std::pow(2.0f, (v.mpePitchSmooth * effMpeRange) / 12.0f);
            }

            const auto& mod = v.cachedMod;
            const float sharedPitchMul = mpeBendRatio * driftPitchRatio * defaultVibRatio * cs80AftertouchVibRatio;
            v.cachedPitchModA = sharedPitchMul * ((std::abs(mod[ModDst_OscAPitch]) < 1e-4f)
                ? basePitchA : (basePitchA * std::pow(2.0f, mod[ModDst_OscAPitch])));
            v.cachedPitchModB = sharedPitchMul * ((std::abs(mod[ModDst_OscBPitch]) < 1e-4f)
                ? basePitchB : (basePitchB * std::pow(2.0f, mod[ModDst_OscBPitch])));

            if (s.fltOn)
            {
                if (v.cachedKeytrackNote != v.midiNote || std::abs(v.cachedKeytrackAmt - s.fltKeytrack) > 1e-4f)
                {
                    v.cachedKeytrackNote = v.midiNote;
                    v.cachedKeytrackAmt  = s.fltKeytrack;
                    v.keytrackRatio = (std::abs(s.fltKeytrack) < 1e-4f)
                        ? 1.0f : std::pow(2.0f, s.fltKeytrack * (static_cast<float>(v.midiNote) - 60.0f) / 12.0f);
                }
                float driftFltMul = 1.0f + effVintageDrift * v.vintageFilterSeed * 0.10f;
                v.cachedCutoffModRatio = driftFltMul * ((std::abs(mod[ModDst_FltCutoff]) < 1e-4f)
                    ? 1.0f : std::pow(2.0f, mod[ModDst_FltCutoff] * 4.5f));
            }
            if (s.flt2On)
            {
                v.cachedCutoff2ModRatio = (std::abs(mod[ModDst_Flt2Cutoff]) < 1e-4f)
                    ? 1.0f : std::pow(2.0f, mod[ModDst_Flt2Cutoff] * 4.5f);
            }

            if (chunkEnd == numSamples)
            {
                lastVoiceMod = mod;
                capturedMod = true;
            }
            fxReverbModAccum += mod[ModDst_ReverbMix] * static_cast<float>(activeLen);
            fxDelayModAccum  += mod[ModDst_DelayMix]  * static_cast<float>(activeLen);
            fxModSamples     += activeLen;

            const float baseFreq = v.currentFreq * bendRatio;

            // === DEDICATED 6-OPERATOR YAMAHA DX7 FM ENGINE (Model_Vektor7!) ===
            if (s.synthModel == Model_Vektor7)
            {
                // Authentic 8 DX7 Algorithms with 2-sample YM21280 averaged Op6 feedback,
                // harmonic + inharmonic bell ratios, Env2 modulator envelope & velocity-to-FM index!
                static constexpr float kDx7Ratios[8] = { 0.5f, 1.0f, 2.0f, 3.0f, 4.0f, 5.0f, 7.0f, 14.0f };
                const int alg = juce::jlimit(0, 7, s.oscAWt);
                const int rModIdx  = juce::jlimit(0, 7, static_cast<int>(std::round(juce::jlimit(0.0f, 1.0f, s.oscAWtPos + mod[ModDst_OscAWtPos]) * 7.0f)));
                const int rTineIdx = juce::jlimit(0, 7, static_cast<int>(std::round(juce::jlimit(0.0f, 1.0f, s.oscBWtPos + mod[ModDst_OscBWtPos]) * 7.0f)));
                const float inharm = juce::jlimit(0.0f, 1.0f, s.oscBWarpAmt + mod[ModDst_OscBWarp]);
                const float modRatio  = kDx7Ratios[rModIdx]  + inharm * 0.4142135f;
                const float tineRatio = kDx7Ratios[rTineIdx] + inharm * 0.756f;
                const float detCents  = juce::jlimit(0.0f, 1.0f, s.oscADetune + mod[ModDst_OscADetune]) * 0.0085f;
                const float tineMix   = juce::jlimit(0.0f, 1.0f, s.oscABlend);
                const float velSens   = juce::jlimit(0.0f, 1.0f, std::abs(s.modAmt[1]));
                const float velScale  = (1.0f - velSens) + velSens * (0.28f + 0.92f * v.velocity);
                const float fmBase    = juce::jlimit(0.0f, 1.0f, s.oscAWarpAmt + mod[ModDst_OscAWarp] + effModWheel * 0.25f) * velScale;
                const float fbAmt     = juce::jlimit(0.0f, 1.0f, s.fltDrive) * 0.42f;
                const float invSr     = 1.0f / sr;
                const float f0        = baseFreq * v.cachedPitchModA;

                // 6 Operator phase increments (Op1/Op3/Op5 = carriers/warm layers, Op2/Op4/Op6 = modulators/tines)
                const float dP[6] = {
                    f0 * invSr,
                    f0 * modRatio * invSr,
                    f0 * (1.0f + detCents) * invSr,
                    f0 * (modRatio * (1.0f - detCents * 0.6f)) * invSr,
                    f0 * (1.0f - detCents * 0.8f) * invSr,
                    f0 * tineRatio * invSr
                };

                const auto& trig = FastTrigLUT::get();
                auto wrap01 = [](float x) noexcept -> float {
                    x -= std::floor(x);
                    return x;
                };

                const float eMod = envVal[1];
                // Authentic Yamaha DX7 Keyboard Level Scaling (KLS) prevents high-octave 14:1 tine FM sideband foldover!
                const float klsMod  = 1.0f / (1.0f + (f0 * (1.0f + modRatio))  / (0.24f * sr));
                const float klsTine = 1.0f / (1.0f + (f0 * (1.0f + tineRatio)) / (0.22f * sr));
                const float idx1 = fmBase * (0.18f + 1.05f * eMod) * klsMod;
                const float idx2 = fmBase * (0.12f + 1.35f * eMod * eMod) * (0.35f + 0.95f * tineMix) * klsTine;

                for (int i = 0; i < activeLen; ++i)
                {
                    // Op 6 with authentic 2-sample averaged YM21280 self-feedback (prevents FM hunting!)
                    const float fbSig = 0.5f * (v.dx7Fb1 + v.dx7Fb2) * fbAmt;
                    const float op6 = trig.sin01(wrap01(v.dx7Phase[5] + fbSig));
                    v.dx7Fb2 = v.dx7Fb1;
                    v.dx7Fb1 = op6;

                    float dxL = 0.0f, dxR = 0.0f;
                    switch (alg)
                    {
                        case 0: // DX7 #1: 4-Op Stack (Op6->5->4->3) + 2-Op Stack (Op2->1) — Brass / Clav / Lead
                        {
                            const float op5 = trig.sin01(wrap01(v.dx7Phase[4] + op6 * idx2 * 0.70f));
                            const float op4 = trig.sin01(wrap01(v.dx7Phase[3] + op5 * idx1 * 0.65f));
                            const float op3 = trig.sin01(wrap01(v.dx7Phase[2] + op4 * idx1 * 0.58f));
                            const float op2 = trig.sin01(wrap01(v.dx7Phase[1]));
                            const float op1 = trig.sin01(wrap01(v.dx7Phase[0] + op2 * idx1 * 0.75f));
                            dxL = op1 * 0.62f + op3 * (0.48f * (0.4f + 0.6f * tineMix));
                            dxR = op1 * 0.54f + op3 * (0.56f * (0.4f + 0.6f * tineMix));
                            break;
                        }
                        case 1: // DX7 #5: 3x2 Parallel Stacks (Op6->5 + Op4->3 + Op2->1) — Iconic E.Piano 1!
                        {
                            const float op5 = trig.sin01(wrap01(v.dx7Phase[4] + op6 * idx2 * 0.95f)); // Crystalline 14:1 Tine!
                            const float op4 = trig.sin01(wrap01(v.dx7Phase[3]));
                            const float op3 = trig.sin01(wrap01(v.dx7Phase[2] + op4 * idx1 * 0.55f)); // Detuned Rhodes body R
                            const float op2 = trig.sin01(wrap01(v.dx7Phase[1]));
                            const float op1 = trig.sin01(wrap01(v.dx7Phase[0] + op2 * idx1 * 0.62f)); // Warm Rhodes body L
                            const float tine = op5 * (0.35f + 0.65f * tineMix) * (0.20f + 0.80f * eMod);
                            dxL = op1 * 0.50f + op3 * 0.36f + tine * 0.42f;
                            dxR = op1 * 0.36f + op3 * 0.50f + tine * 0.42f;
                            break;
                        }
                        case 2: // DX7 #16: Y-Branch (Op6->5 + Op4->3 + Op2) -> Op1 — Slap / Lately Bass & Marimba!
                        {
                            const float op5 = trig.sin01(wrap01(v.dx7Phase[4] + op6 * idx2 * 0.80f));
                            const float op4 = trig.sin01(wrap01(v.dx7Phase[3]));
                            const float op3 = trig.sin01(wrap01(v.dx7Phase[2] + op4 * idx1 * 0.60f));
                            const float op2 = trig.sin01(wrap01(v.dx7Phase[1]));
                            const float modSum = op2 * idx1 * 0.72f + op3 * idx1 * 0.45f + op5 * idx2 * 0.55f;
                            const float op1 = trig.sin01(wrap01(v.dx7Phase[0] + modSum));
                            dxL = op1 * 0.92f;
                            dxR = op1 * 0.92f;
                            break;
                        }
                        case 3: // DX7 #7: (Op6->5 + Op4)->3 + Op2->1 — Tubular Bells & Metallic Chimes!
                        {
                            const float op5 = trig.sin01(wrap01(v.dx7Phase[4] + op6 * idx2 * 1.15f));
                            const float op4 = trig.sin01(wrap01(v.dx7Phase[3]));
                            const float op3 = trig.sin01(wrap01(v.dx7Phase[2] + (op5 * 0.75f + op4 * 0.55f) * idx2));
                            const float op2 = trig.sin01(wrap01(v.dx7Phase[1]));
                            const float op1 = trig.sin01(wrap01(v.dx7Phase[0] + op2 * idx1 * 0.85f));
                            dxL = op1 * 0.52f + op3 * (0.58f * (0.35f + 0.65f * tineMix));
                            dxR = op1 * 0.44f + op3 * (0.64f * (0.35f + 0.65f * tineMix));
                            break;
                        }
                        case 4: // DX7 #19: Op6 -> (Op5 + Op4) + Op3->2->1 — 80s FM Synth Brass & Strings!
                        {
                            const float op5 = trig.sin01(wrap01(v.dx7Phase[4] + op6 * idx1 * 0.75f));
                            const float op4 = trig.sin01(wrap01(v.dx7Phase[3] + op6 * idx1 * 0.68f));
                            const float op3 = trig.sin01(wrap01(v.dx7Phase[2]));
                            const float op2 = trig.sin01(wrap01(v.dx7Phase[1] + op3 * idx1 * 0.55f));
                            const float op1 = trig.sin01(wrap01(v.dx7Phase[0] + op2 * idx1 * 0.78f));
                            dxL = op1 * 0.48f + op4 * 0.42f + op5 * 0.28f;
                            dxR = op1 * 0.48f + op4 * 0.28f + op5 * 0.42f;
                            break;
                        }
                        case 5: // DX7 #22: 1-to-3 Fan Op6 -> (Op5 + Op4 + Op3) + Op2->1 — Shimmering Digital Pad!
                        {
                            const float op5 = trig.sin01(wrap01(v.dx7Phase[4] + op6 * idx2 * 0.85f));
                            const float op4 = trig.sin01(wrap01(v.dx7Phase[3] + op6 * idx1 * 0.60f));
                            const float op3 = trig.sin01(wrap01(v.dx7Phase[2] + op6 * idx1 * 0.45f));
                            const float op2 = trig.sin01(wrap01(v.dx7Phase[1]));
                            const float op1 = trig.sin01(wrap01(v.dx7Phase[0] + op2 * idx1 * 0.55f));
                            dxL = (op1 + op3 + op5 * tineMix) * 0.42f;
                            dxR = (op1 + op4 + op5 * tineMix) * 0.42f;
                            break;
                        }
                        case 6: // DX7 #3: Dual 3-Op Stacks (Op6->5->4 + Op3->2->1) — Deep FM Organ & Acoustic Pluck!
                        {
                            const float op5 = trig.sin01(wrap01(v.dx7Phase[4] + op6 * idx2 * 0.85f));
                            const float op4 = trig.sin01(wrap01(v.dx7Phase[3] + op5 * idx1 * 0.65f));
                            const float op3 = trig.sin01(wrap01(v.dx7Phase[2]));
                            const float op2 = trig.sin01(wrap01(v.dx7Phase[1] + op3 * idx1 * 0.58f));
                            const float op1 = trig.sin01(wrap01(v.dx7Phase[0] + op2 * idx1 * 0.62f));
                            dxL = op1 * 0.56f + op4 * 0.46f;
                            dxR = op1 * 0.46f + op4 * 0.56f;
                            break;
                        }
                        case 7: // DX7 #32: 6-Op Pure Additive Organ / Crystalline Choir Pad!
                        default:
                        {
                            const float op1 = trig.sin01(v.dx7Phase[0]);
                            const float op2 = trig.sin01(v.dx7Phase[1]);
                            const float op3 = trig.sin01(v.dx7Phase[2]);
                            const float op4 = trig.sin01(v.dx7Phase[3]);
                            const float op5 = trig.sin01(v.dx7Phase[4]);
                            dxL = (op1 * 0.34f + op2 * 0.24f * fmBase + op3 * 0.26f + op4 * 0.20f * tineMix + op6 * 0.16f * tineMix);
                            dxR = (op1 * 0.34f + op2 * 0.24f * fmBase + op5 * 0.26f + op4 * 0.20f * tineMix + op6 * 0.16f * tineMix);
                            break;
                        }
                    }

                    toFltL[i] = dxL * s.oscALevel;
                    toFltR[i] = dxR * s.oscALevel;
                    for (int op = 0; op < 6; ++op)
                    {
                        v.dx7Phase[static_cast<size_t>(op)] += dP[op];
                        if (v.dx7Phase[static_cast<size_t>(op)] >= 1.0f)
                            v.dx7Phase[static_cast<size_t>(op)] -= std::floor(v.dx7Phase[static_cast<size_t>(op)]);
                    }
                }
                if (anyBypass)
                {
                    std::fill(bypassL, bypassL + activeLen, 0.0f);
                    std::fill(bypassR, bypassR + activeLen, 0.0f);
                }
            }
            // === DEDICATED ULTRA-CLEAN BAND-LIMITED 24-HARMONIC ADDITIVE + KEY-SCALED FM 4-PARTIAL ENGINE (Model_ClavierII / Synclavier II!) ===
            else if (s.synthModel == Model_ClavierII)
            {
                using ClavierRom = ClavierStaticRom;

                static constexpr float kNedFmRatios[8] = { 0.50f, 1.00f, 1.4142f, 2.00f, 2.756f, 3.1416f, 5.00f, 7.00f };
                const int bank = juce::jlimit(0, 7, s.oscAWt);
                const float morphBase = juce::jlimit(0.0f, 1.0f, s.oscAWtPos + mod[ModDst_OscAWtPos]);
                const float eHarm = envVal[1]; // Synclavier II Harmonic Envelope (HE)!
                const float velSens = juce::jlimit(0.0f, 1.0f, std::abs(s.modAmt[1]));
                const float velScale = (1.0f - velSens) + velSens * (0.32f + 0.88f * v.velocity);
                const float effMorph   = juce::jlimit(0.0f, 1.0f, morphBase * (0.25f + 0.75f * eHarm) * velScale);
                const float effMorphHi = juce::jlimit(0.0f, 1.0f, effMorph + 0.14f);

                const int fmIdxSlot = juce::jlimit(0, 7, static_cast<int>(std::round(juce::jlimit(0.0f, 1.0f, s.oscBWtPos + mod[ModDst_OscBWtPos]) * 7.0f)));
                const float fmFine = juce::jlimit(0.0f, 1.0f, s.oscBWarpAmt + mod[ModDst_OscBWarp]) * 0.12f;
                const float fmRatio = kNedFmRatios[fmIdxSlot] + fmFine;
                const float rawFm   = juce::jlimit(0.0f, 1.0f, s.oscAWarpAmt + mod[ModDst_OscAWarp] + effModWheel * 0.18f)
                                    * (0.12f + 0.92f * eHarm) * velScale;

                const float det = juce::jlimit(0.0f, 1.0f, s.oscADetune + mod[ModDst_OscADetune]) * 0.0055f;
                const float p34Mix = juce::jlimit(0.0f, 1.0f, s.oscABlend);
                const bool useP34 = (p34Mix > 0.005f);
                const float p34Ratio = (s.oscBSemi == 0) ? 1.0f : std::pow(2.0f, static_cast<float>(s.oscBSemi) / 12.0f);
                const float airSheen = juce::jlimit(0.0f, 1.0f, s.fltDrive);
                const float invSr = 1.0f / sr;
                const float f0 = baseFreq * v.cachedPitchModA;
                const float fHi = f0 * p34Ratio;

                // Carson-rule key-scaled anti-aliasing FM limits:
                // 1) Pure-sine FM bell/brass core gets full lush musical FM index (strictly bounded below Nyquist!)
                // 2) 24-harmonic additive carrier gets delicate crystal micro-FM so upper partials NEVER alias!
                const float modHzLo   = f0 * fmRatio;
                const float keySafeLo = 1.0f / (1.0f + (f0 + modHzLo) / (0.19f * sr));
                const float sineFmLo  = rawFm * keySafeLo * 0.52f;
                const float addFmLo   = rawFm * keySafeLo * (0.055f / (1.0f + f0 / 320.0f));

                const float modHzHi   = fHi * fmRatio;
                const float keySafeHi = 1.0f / (1.0f + (fHi + modHzHi) / (0.19f * sr));
                const float sineFmHi  = rawFm * keySafeHi * 0.44f;
                const float addFmHi   = rawFm * keySafeHi * (0.042f / (1.0f + fHi / 320.0f));

                // Smooth harmonic-blend balance between the band-limited 24-harmonic additive body & the pure-sine FM bell/brass core
                const float fmCoreBlend = juce::jlimit(0.0f, 0.58f, rawFm * 0.52f + airSheen * 0.16f);
                const float addBodyGain = 1.0f - 0.38f * fmCoreBlend;

                // 4 Partial Timbre carrier increments + 2 FM modulator increments (zero extra memory — reuses dx7Phase[6]!)
                const float dP0 = f0 * (1.0f - det * 0.55f) * invSr;
                const float dP1 = f0 * (1.0f + det * 0.55f) * invSr;
                const float dP2 = fHi * (1.0f + det * 0.85f) * invSr;
                const float dP3 = fHi * (1.0f - det * 0.85f) * invSr;
                const float dP4 = modHzLo * invSr;
                const float dP5 = modHzHi * 1.0025f * invSr;

                const auto& rom = ClavierRom::get();
                const auto& trig = FastTrigLUT::get();
                const bool isCustom = (bank == 7);
                const int mipLo = isCustom ? 0 : ClavierRom::pickMip(f0, sr);
                const int mipHi = isCustom ? 0 : ClavierRom::pickMip(fHi, sr);
                const float* wLo = isCustom ? nullptr : rom.warm[bank][mipLo];
                const float* fLo = isCustom ? nullptr : rom.full[bank][mipLo];
                const float* wHi = isCustom ? nullptr : rom.warm[bank][mipHi];
                const float* fHiT= isCustom ? nullptr : rom.full[bank][mipHi];

                const auto& customWt = wavetableBank.getTable(8);
                const auto customPfLo = isCustom ? customWt.prepareFrame(effMorph, f0, sr) : Wavetable::PreparedFrame {};
                const auto customPfHi = (isCustom && useP34) ? customWt.prepareFrame(effMorphHi, fHi, sr) : Wavetable::PreparedFrame {};

                const float lvl = s.oscALevel * 0.92f;
                float ph0 = v.dx7Phase[0], ph1 = v.dx7Phase[1], ph2 = v.dx7Phase[2];
                float ph3 = v.dx7Phase[3], ph4 = v.dx7Phase[4], ph5 = v.dx7Phase[5];

                for (int i = 0; i < activeLen; ++i)
                {
                    const float mSinLo = trig.sin01(ph4);
                    const float aModLo = mSinLo * addFmLo;
                    const float sModLo = mSinLo * sineFmLo;

                    float p1, p2;
                    if (isCustom)
                    {
                        const float pa = ph0 + aModLo + 4.0f; p1 = Wavetable::samplePreparedLinear(customPfLo, pa - static_cast<float>(static_cast<int>(pa)));
                        const float pb = ph1 + aModLo + 4.0f; p2 = Wavetable::samplePreparedLinear(customPfLo, pb - static_cast<float>(static_cast<int>(pb)));
                    }
                    else
                    {
                        p1 = ClavierRom::sampleMip(wLo, fLo, ph0 + aModLo + 4.0f, effMorph);
                        p2 = ClavierRom::sampleMip(wLo, fLo, ph1 + aModLo + 4.0f, effMorph);
                    }

                    // Pure-sine stereo FM bell/brass core (k=1 -> zero aliasing, glassy crystalline Synclavier II sparkle!)
                    const float fmPa = ph0 + sModLo + 4.0f;
                    const float fmPb = ph1 + sModLo + 4.0f;
                    const float fmL  = trig.sin01(fmPa - static_cast<float>(static_cast<int>(fmPa)));
                    const float fmR  = trig.sin01(fmPb - static_cast<float>(static_cast<int>(fmPb)));

                    float clL = (p1 * 0.56f + p2 * 0.24f) * addBodyGain + (fmL * 0.56f + fmR * 0.24f) * fmCoreBlend;
                    float clR = (p2 * 0.56f + p1 * 0.24f) * addBodyGain + (fmR * 0.56f + fmL * 0.24f) * fmCoreBlend;

                    if (useP34)
                    {
                        const float mSinHi = trig.sin01(ph5);
                        const float aModHi = mSinHi * addFmHi;
                        float p3, p4;
                        if (isCustom)
                        {
                            const float pc = ph2 + aModHi + 4.0f; p3 = Wavetable::samplePreparedLinear(customPfHi, pc - static_cast<float>(static_cast<int>(pc)));
                            const float pd = ph3 + aModHi + 4.0f; p4 = Wavetable::samplePreparedLinear(customPfHi, pd - static_cast<float>(static_cast<int>(pd)));
                        }
                        else
                        {
                            p3 = ClavierRom::sampleMip(wHi, fHiT, ph2 + aModHi + 4.0f, effMorphHi);
                            p4 = ClavierRom::sampleMip(wHi, fHiT, ph3 + aModHi + 4.0f, effMorphHi);
                        }
                        const float fmPc = ph2 + mSinHi * sineFmHi + 4.0f;
                        const float fmHi = trig.sin01(fmPc - static_cast<float>(static_cast<int>(fmPc))) * fmCoreBlend;
                        clL += ((p3 * 0.38f + p4 * 0.16f) * addBodyGain + fmHi * 0.52f) * p34Mix;
                        clR += ((p4 * 0.38f + p3 * 0.16f) * addBodyGain + fmHi * 0.52f) * p34Mix;
                    }

                    // Silky zero-noise console air sheen (smooth Padé soft saturation, NEVER bitcrushed!)
                    if (airSheen > 0.02f)
                    {
                        const float g = 1.0f + airSheen * 0.42f;
                        const float invG = 1.0f / (1.0f + airSheen * 0.24f);
                        const float xl = juce::jlimit(-2.8f, 2.8f, clL * g);
                        const float xr = juce::jlimit(-2.8f, 2.8f, clR * g);
                        clL = (xl * (27.0f + xl * xl) / (27.0f + 9.0f * xl * xl)) * invG;
                        clR = (xr * (27.0f + xr * xr) / (27.0f + 9.0f * xr * xr)) * invG;
                    }

                    toFltL[i] = clL * lvl;
                    toFltR[i] = clR * lvl;

                    ph0 += dP0; if (ph0 >= 1.0f) ph0 -= static_cast<float>(static_cast<int>(ph0));
                    ph1 += dP1; if (ph1 >= 1.0f) ph1 -= static_cast<float>(static_cast<int>(ph1));
                    ph2 += dP2; if (ph2 >= 1.0f) ph2 -= static_cast<float>(static_cast<int>(ph2));
                    ph3 += dP3; if (ph3 >= 1.0f) ph3 -= static_cast<float>(static_cast<int>(ph3));
                    ph4 += dP4; if (ph4 >= 1.0f) ph4 -= static_cast<float>(static_cast<int>(ph4));
                    ph5 += dP5; if (ph5 >= 1.0f) ph5 -= static_cast<float>(static_cast<int>(ph5));
                }
                v.dx7Phase[0] = ph0; v.dx7Phase[1] = ph1; v.dx7Phase[2] = ph2;
                v.dx7Phase[3] = ph3; v.dx7Phase[4] = ph4; v.dx7Phase[5] = ph5;
                if (anyBypass)
                {
                    std::fill(bypassL, bypassL + activeLen, 0.0f);
                    std::fill(bypassR, bypassR + activeLen, 0.0f);
                }
            }
            // === DEDICATED KORG POLYSIX ENGINE (Model_Hexa6: PolyBLEP VCO+PWM+Sub + 2x OS +/-5V SSM2044 4-Pole Filter!) ===
            else if (s.synthModel == Model_Hexa6)
            {
                auto polyBlep = [](float t, float dt) noexcept -> float
                {
                    if (t < dt) { t /= dt; return t + t - t * t - 1.0f; }
                    if (t > 1.0f - dt) { t = (t - 1.0f) / dt; return t * t + t + t + 1.0f; }
                    return 0.0f;
                };
                auto padeTanh = [](float x) noexcept -> float
                {
                    x = juce::jlimit(-2.85f, 2.85f, x);
                    const float x2 = x * x;
                    return x * (27.0f + x2) / (27.0f + 9.0f * x2);
                };

                const float invSr = 1.0f / sr;
                const float f0 = baseFreq * v.cachedPitchModA;
                const float dVco = juce::jlimit(1e-5f, 0.45f, f0 * invSr);
                const float subDiv = (s.subOct <= -2) ? 0.25f : 0.5f; // Authentic Polysix -1 Oct or -2 Oct Square Sub!
                const float dSub = dVco * subDiv;
                const float pwmRateHz = juce::jlimit(0.05f, 12.0f, s.lfoRate[1]);
                const float dPwm = pwmRateHz * invSr;
                const float wavePos = juce::jlimit(0.0f, 1.0f, s.oscAWtPos + mod[ModDst_OscAWtPos]);
                const float pwmDepth = juce::jlimit(0.0f, 1.0f, s.oscAWarpAmt + mod[ModDst_OscAWarp]) * 0.38f;
                const float subGain = s.subOn ? (juce::jlimit(0.0f, 1.0f, s.subLevel + mod[ModDst_SubLevel]) * 0.62f) : 0.0f;
                const float vcoGain = juce::jlimit(0.0f, 1.2f, s.oscALevel + mod[ModDst_OscALevel]);
                const bool isUnisonMono = (s.polyMode == 1);

                // Dedicated 2x-Oversampled +/-5V SSM2044 4-Pole Creamy Liquid Lowpass Filter!
                const float rawCut = juce::jlimit(28.0f, 18500.0f, s.fltCutoff * v.keytrackRatio * v.cachedCutoffModRatio);
                const float res = juce::jlimit(0.0f, 0.92f, s.fltRes + mod[ModDst_FltRes] * 0.45f);
                const float otaDrive = 1.05f + juce::jlimit(0.0f, 1.0f, s.fltDrive + mod[ModDst_FltDrive] * 0.35f) * 1.65f;
                const float gHalf = std::tan(3.14159265f * std::min(rawCut, 0.42f * sr) / (2.0f * sr));
                const float g = gHalf / (1.0f + gHalf);
                const float kRes = res * 3.88f; // Pure singing sine self-oscillation at high resonance!
                const float bassComp = 1.0f + kRes * 0.26f; // Iconic Polysix SSM2044 fat low-end retention!

                const auto& trig = FastTrigLUT::get();
                float phVco = v.dx7Phase[0];
                float phSub = v.dx7Phase[1];
                float phPwm = v.dx7Phase[2];
                float phUni1 = v.dx7Phase[3];
                float phUni2 = v.dx7Phase[4];
                const float dUni1 = dVco * 1.0068f;
                const float dUni2 = dVco * 0.9934f;
                float s0 = v.ssm2044[0], s1 = v.ssm2044[1], s2 = v.ssm2044[2], s3 = v.ssm2044[3];

                // Wave crossfade: 0.0..0.45 = Rich Saw -> Saw+Pulse -> 0.55..1.0 = Variable Pulse/PWM!
                const float pulseMix = juce::jlimit(0.0f, 1.0f, (wavePos - 0.25f) * 2.2f);
                const float sawMix   = 1.0f - pulseMix;
                const float basePw   = juce::jlimit(0.10f, 0.90f, 0.50f - (wavePos - 0.5f) * 0.42f);

                for (int i = 0; i < activeLen; ++i)
                {
                    const float pw = juce::jlimit(0.08f, 0.92f, basePw + trig.sin01(phPwm) * pwmDepth);

                    // Main VCO (PolyBLEP Saw + Variable PWM Pulse)
                    float saw = (2.0f * phVco - 1.0f) - polyBlep(phVco, dVco);
                    float pls = (phVco < pw ? 1.0f : -1.0f) + polyBlep(phVco, dVco)
                              - polyBlep(phVco - pw + (phVco < pw ? 1.0f : 0.0f), dVco);
                    float sig = (saw * sawMix + pls * pulseMix) * vcoGain;

                    // Authentic Polysix UNISON mode (thick fat detuned analog stack when UNISON is engaged!)
                    if (isUnisonMono)
                    {
                        float u1 = (2.0f * phUni1 - 1.0f) - polyBlep(phUni1, dUni1);
                        float u2 = (2.0f * phUni2 - 1.0f) - polyBlep(phUni2, dUni2);
                        sig = sig * 0.62f + (u1 + u2) * (0.34f * vcoGain);
                        phUni1 += dUni1; if (phUni1 >= 1.0f) phUni1 -= 1.0f;
                        phUni2 += dUni2; if (phUni2 >= 1.0f) phUni2 -= 1.0f;
                    }

                    // Phase-locked Square Sub-Oscillator (-1 or -2 Oct)
                    if (subGain > 0.001f)
                    {
                        float subSq = (phSub < 0.5f ? 1.0f : -1.0f) + polyBlep(phSub, dSub)
                                    - polyBlep(phSub - 0.5f + (phSub < 0.5f ? 1.0f : 0.0f), dSub);
                        sig += subSq * subGain;
                    }

                    // 2x-Oversampled +/-5V SSM2044 4-Pole OTA Lowpass Filter (Linear 2x upsample + Nyquist-null decimation!)
                    const float xIn = sig * (0.72f * otaDrive);
                    const float xOs[2] = { 0.5f * (v.ssmPrevIn + xIn), xIn };
                    v.ssmPrevIn = xIn;
                    float yOut = 0.0f;
                    for (int os = 0; os < 2; ++os)
                    {
                        const float fb = padeTanh(s3 * 1.05f);
                        const float u = padeTanh(xOs[os] * bassComp - kRes * fb);
                        const float v0 = (u - s0) * g;  const float y0 = v0 + s0; s0 = y0 + v0;
                        const float v1 = (y0 - s1) * g; const float y1 = v1 + s1; s1 = y1 + v1;
                        const float v2 = (y1 - s2) * g; const float y2 = v2 + s2; s2 = y2 + v2;
                        const float v3 = (y2 - s3) * g; const float y3 = v3 + s3; s3 = y3 + v3;
                        yOut += 0.5f * y3;
                    }
                    const float outSample = yOut * (1.18f / (1.0f + 0.35f * (otaDrive - 1.0f)));

                    toFltL[i] = outSample;
                    toFltR[i] = outSample;

                    phVco += dVco; if (phVco >= 1.0f) phVco -= 1.0f;
                    phSub += dSub; if (phSub >= 1.0f) phSub -= 1.0f;
                    phPwm += dPwm; if (phPwm >= 1.0f) phPwm -= 1.0f;
                }

                v.dx7Phase[0] = phVco; v.dx7Phase[1] = phSub; v.dx7Phase[2] = phPwm;
                v.dx7Phase[3] = phUni1; v.dx7Phase[4] = phUni2;
                if (!(s3 > -1e4f && s3 < 1e4f)) { s0 = s1 = s2 = s3 = 0.0f; v.ssmPrevIn = 0.0f; }
                v.ssm2044[0] = s0; v.ssm2044[1] = s1; v.ssm2044[2] = s2; v.ssm2044[3] = s3;
                if (anyBypass)
                {
                    std::fill(bypassL, bypassL + activeLen, 0.0f);
                    std::fill(bypassR, bypassR + activeLen, 0.0f);
                }
            }
            // === DEDICATED FAIRLIGHT CMI SERIES IIx ENGINE (Model_PageIIx: 32H Time-Spectral + Breath/Chiff + Var-Rate 8-Bit + SSM2045!) ===
            else if (s.synthModel == Model_PageIIx)
            {
                using FairlightRom = FairlightStaticRom;

                auto padeTanh = [](float x) noexcept -> float
                {
                    x = juce::jlimit(-2.85f, 2.85f, x);
                    const float x2 = x * x;
                    return x * (27.0f + x2) / (27.0f + 9.0f * x2);
                };

                const int voiceIdx = juce::jlimit(0, 7, s.oscAWt);
                const bool isCustom = (voiceIdx == 7);
                const float eTime = envVal[1]; // Time-Spectral Envelope sweeps across Page D waterfall frames!
                const float baseMorph = juce::jlimit(0.0f, 1.0f, s.oscAWtPos + mod[ModDst_OscAWtPos]);
                // High ENV2 at attack starts at frame 0 (bright/breathy onset) and glides smoothly toward baseMorph sustain!
                const float timePos = juce::jlimit(0.0f, 1.0f, baseMorph * (1.0f - 0.65f * eTime) + (1.0f - eTime) * 0.28f);
                const float f0 = baseFreq * v.cachedPitchModA;
                const float invSr = 1.0f / sr;
                const float det = juce::jlimit(0.0f, 1.0f, s.oscADetune + mod[ModDst_OscADetune]) * 0.0052f;
                const float dP0 = juce::jlimit(1e-5f, 0.45f, f0 * (1.0f - det * 0.5f) * invSr);
                const float dP1 = juce::jlimit(1e-5f, 0.45f, f0 * (1.0f + det * 0.5f) * invSr);

                // Authentic Fairlight CMI IIx Variable Sample Clock (10 kHz .. 32 kHz -> osca_warp_amt) + Companded 8-Bit DAC (flt_drive)!
                const float clkNorm = juce::jlimit(0.0f, 1.0f, s.oscAWarpAmt + mod[ModDst_OscAWarp]);
                const float targetClkHz = 9500.0f + clkNorm * clkNorm * 26500.0f; // 9.5 kHz vintage crunch -> 36 kHz clean hi-fi!
                const float clkStep = std::min(1.0f, targetClkHz * invSr);
                const float dacGrit = juce::jlimit(0.0f, 1.0f, s.fltDrive + mod[ModDst_FltDrive] * 0.35f);
                const float breathAmt = juce::jlimit(0.0f, 1.0f, s.oscBWtPos);

                // Authentic SSM2045 4-Pole Tracking Analog Anti-Alias Filter (always smooths 8-bit / variable clock into warm glassy silk!)
                const float nyqTrack = std::min(17500.0f, targetClkHz * 0.44f);
                const float userCut = juce::jlimit(80.0f, 18500.0f, s.fltCutoff * v.keytrackRatio * v.cachedCutoffModRatio);
                const float effCut = std::min(userCut, nyqTrack + (1.0f - dacGrit * 0.5f) * 3500.0f);
                const float ssmRes = juce::jlimit(0.0f, 0.86f, s.fltRes + mod[ModDst_FltRes] * 0.4f);
                const float gHalf = std::tan(3.14159265f * std::min(effCut, 0.42f * sr) / (2.0f * sr));
                const float g = gHalf / (1.0f + gHalf);
                const float kRes = ssmRes * 3.45f;

                const auto& rom = FairlightRom::get();
                const int mip = isCustom ? 0 : FairlightRom::pickMip(f0, sr);
                const float fScaled = timePos * static_cast<float>(FairlightRom::kFrames - 1);
                const int fr0 = std::min(FairlightRom::kFrames - 1, static_cast<int>(fScaled));
                const int fr1 = std::min(FairlightRom::kFrames - 1, fr0 + 1);
                const float fFrac = fScaled - static_cast<float>(fr0);
                const float* pFr0 = isCustom ? nullptr : rom.framePtr(voiceIdx, fr0, mip);
                const float* pFr1 = isCustom ? nullptr : rom.framePtr(voiceIdx, fr1, mip);

                const auto& customWt = wavetableBank.getTable(8);
                const auto customPf = isCustom ? customWt.prepareFrame(timePos, f0, sr) : Wavetable::PreparedFrame {};

                // Breath / Chiff / Bow transient generator (SR-invariant cutoff & sqrt(sr/48000) spectral density!)
                const bool hasAirVoice = (voiceIdx == 0 || voiceIdx == 2 || voiceIdx == 3 || voiceIdx == 4);
                const float airSrGain = std::sqrt(std::max(0.5f, sr / 48000.0f));
                const float airEnv = hasAirVoice ? (breathAmt * (0.045f + 0.16f * eTime * eTime) * (voiceIdx == 3 ? 1.5f : 1.0f) * airSrGain) : 0.0f;
                const float airCutHz = (voiceIdx == 3) ? 2600.0f : 1850.0f;
                const float airLpAlpha = 1.0f - std::exp(-6.2831853f * airCutHz * invSr);

                float ph0 = v.dx7Phase[0];
                float ph1 = v.dx7Phase[1];
                float clkAccum = v.dx7Phase[2];
                float heldL = v.dx7Phase[3];
                float heldR = v.dx7Phase[4];
                float breathLp = v.dx7Phase[5];
                float s0 = v.ssm2044[0], s1 = v.ssm2044[1], s2 = v.ssm2044[2], s3 = v.ssm2044[3];
                const float lvl = s.oscALevel * 0.96f;

                for (int i = 0; i < activeLen; ++i)
                {
                    float rawL, rawR;
                    if (isCustom)
                    {
                        rawL = Wavetable::samplePreparedLinear(customPf, ph0);
                        rawR = Wavetable::samplePreparedLinear(customPf, ph1);
                    }
                    else
                    {
                        rawL = FairlightRom::sampleTwoFrames(pFr0, pFr1, fFrac, ph0);
                        rawR = FairlightRom::sampleTwoFrames(pFr0, pFr1, fFrac, ph1);
                    }

                    // Mix stereo subtle spread
                    float sL = rawL * 0.72f + rawR * 0.28f;
                    float sR = rawR * 0.72f + rawL * 0.28f;

                    // Expressive Fairlight breath / flute chiff / bow onset (filtered pink-like silk, zero harsh static!)
                    if (airEnv > 0.002f)
                    {
                        v.rngState = v.rngState * 1664525u + 1013904223u;
                        const float wn = (static_cast<float>(v.rngState >> 9) * (1.0f / 4194304.0f) - 1.0f);
                        breathLp += airLpAlpha * (wn - breathLp);
                        const float bpAir = (wn - breathLp) * 0.35f + breathLp * 0.65f;
                        sL += bpAir * airEnv;
                        sR += bpAir * airEnv;
                    }

                    // Variable Sample-Rate Hold (CMI IIx clock) with smooth zero-crackle update
                    clkAccum += clkStep;
                    if (clkAccum >= 1.0f)
                    {
                        clkAccum -= 1.0f;
                        // Musical companded 8-bit Fairlight DAC (μ-law style soft curve -> quiet tails stay velvety!)
                        if (dacGrit > 0.04f)
                        {
                            const float levels = 256.0f - dacGrit * 168.0f; // 256 -> 88 companded steps (classic 8-bit Fairlight character!)
                            const float invLvl = 1.0f / levels;
                            auto compandQuant = [&](float x) noexcept -> float
                            {
                                const float sgn = (x < 0.0f) ? -1.0f : 1.0f;
                                const float ax = std::min(1.0f, std::abs(x));
                                // Mild square-root companding preserves fine quiet detail while adding authentic 8-bit punch on transients!
                                const float c = std::sqrt(ax);
                                const float q = std::floor(c * levels + 0.5f) * invLvl;
                                return sgn * (q * q);
                            };
                            heldL = compandQuant(sL);
                            heldR = compandQuant(sR);
                        }
                        else
                        {
                            heldL = sL;
                            heldR = sR;
                        }
                    }

                    // Dedicated 2x-Oversampled SSM2045 4-Pole Analog Tracking Low-Pass Filter (Linear 2x upsample + Nyquist-null decimation!)
                    const float monoF = 0.5f * (heldL + heldR);
                    const float sideF = 0.5f * (heldL - heldR);
                    const float mOs[2] = { 0.5f * (v.ssmPrevIn + monoF), monoF };
                    v.ssmPrevIn = monoF;
                    float yOut = 0.0f;
                    for (int os = 0; os < 2; ++os)
                    {
                        const float fb = padeTanh(s3);
                        const float u = padeTanh(mOs[os] * (1.0f + kRes * 0.22f) - kRes * fb);
                        const float v0 = (u - s0) * g;  const float y0 = v0 + s0; s0 = y0 + v0;
                        const float v1 = (y0 - s1) * g; const float y1 = v1 + s1; s1 = y1 + v1;
                        const float v2 = (y1 - s2) * g; const float y2 = v2 + s2; s2 = y2 + v2;
                        const float v3 = (y2 - s3) * g; const float y3 = v3 + s3; s3 = y3 + v3;
                        yOut += 0.5f * y3;
                    }

                    toFltL[i] = (yOut + sideF * 0.65f) * lvl;
                    toFltR[i] = (yOut - sideF * 0.65f) * lvl;

                    ph0 += dP0; if (ph0 >= 1.0f) ph0 -= 1.0f;
                    ph1 += dP1; if (ph1 >= 1.0f) ph1 -= 1.0f;
                }

                if (!(s3 > -1e4f && s3 < 1e4f)) { s0 = s1 = s2 = s3 = 0.0f; v.ssmPrevIn = 0.0f; }
                v.dx7Phase[0] = ph0; v.dx7Phase[1] = ph1; v.dx7Phase[2] = clkAccum;
                v.dx7Phase[3] = heldL; v.dx7Phase[4] = heldR; v.dx7Phase[5] = breathLp;
                v.ssm2044[0] = s0; v.ssm2044[1] = s1; v.ssm2044[2] = s2; v.ssm2044[3] = s3;
                if (anyBypass)
                {
                    std::fill(bypassL, bypassL + activeLen, 0.0f);
                    std::fill(bypassR, bypassR + activeLen, 0.0f);
                }
            }
            // === DEDICATED ROLAND D-50 LINEAR ARITHMETIC ENGINE (Model_Linear50: 7 Structures, 8 PCM Attacks/Loops, Synth WG+PWM, 24dB Digital TVF & Ring Mod!) ===
            else if (s.synthModel == Model_Linear50)
            {
                auto polyBlep = [](float t, float dt) noexcept -> float
                {
                    if (t < dt) { t /= dt; return t + t - t * t - 1.0f; }
                    if (t > 1.0f - dt) { t = (t - 1.0f) / dt; return t * t + t + t + 1.0f; }
                    return 0.0f;
                };
                auto padeTanh = [](float x) noexcept -> float
                {
                    x = juce::jlimit(-2.85f, 2.85f, x);
                    const float x2 = x * x;
                    return x * (27.0f + x2) / (27.0f + 9.0f * x2);
                };

                // 7 Authentic D-50 LA Structures: 0=S+S, 1=S+S+R, 2=P+S, 3=P+S+R, 4=S+P+R, 5=P+P, 6=P+P+R
                const int laStruct = juce::jlimit(0, 6, s.oscAWt);
                const int pcmWave  = juce::jlimit(0, 7, s.oscBWt);
                const bool p1IsPcm = (laStruct == 2 || laStruct == 3 || laStruct == 5 || laStruct == 6);
                const bool p2IsPcm = (laStruct == 4 || laStruct == 5 || laStruct == 6);
                const bool hasRing = (laStruct == 1 || laStruct == 3 || laStruct == 4 || laStruct == 6);

                const float invSr   = 1.0f / sr;
                const float f0      = baseFreq * v.cachedPitchModA;
                const float p2SemiR = (s.oscBSemi == 0) ? 1.0f : std::pow(2.0f, static_cast<float>(s.oscBSemi) / 12.0f);
                const float det     = juce::jlimit(0.0f, 1.0f, s.oscADetune + mod[ModDst_OscADetune]) * 0.0075f;
                const float f1      = f0 * (1.0f - det * 0.45f);
                const float f2      = f0 * p2SemiR * (1.0f + det * 0.55f);

                const float dP1 = juce::jlimit(1e-5f, 0.44f, f1 * invSr);
                const float dP2 = juce::jlimit(1e-5f, 0.44f, f2 * invSr);
                const float dP2Det = juce::jlimit(1e-5f, 0.44f, f2 * (1.0f - det * 0.90f) * invSr);
                // Modal bell/mallet high-partial ratios (strictly Nyquist-clamped so zero aliasing!)
                const float modalRatioA = (pcmWave == 0) ? 2.756f : (pcmWave == 4 ? 3.98f : (pcmWave == 3 ? 2.008f : 1.50f));
                const float modalRatioB = (pcmWave == 0) ? 5.404f : (pcmWave == 4 ? 9.85f : (pcmWave == 3 ? 4.02f : 3.01f));
                const float dModA = std::min(0.42f, f1 * modalRatioA * invSr);
                const float dModB = std::min(0.42f, f1 * modalRatioB * invSr);
                const float nyqModA = (f1 * modalRatioA < 0.40f * sr) ? 1.0f : 0.0f;
                const float nyqModB = (f1 * modalRatioB < 0.40f * sr) ? 1.0f : 0.0f;

                // XY Joystick X = Partial 1 <-> Partial 2 equal-power balance; Y = Digital 24dB TVF Cutoff!
                const float bal = juce::jlimit(0.0f, 1.0f, s.oscABlend);
                const float wP1 = std::cos(bal * 1.5707963f) * 1.15f;
                const float wP2 = std::sin(bal * 1.5707963f) * 1.15f;
                const float pcmPres = juce::jlimit(0.05f, 1.0f, s.oscAWtPos + mod[ModDst_OscAWtPos]);
                const float ringAmt = hasRing ? juce::jlimit(0.0f, 1.0f, s.oscAWarpAmt + mod[ModDst_OscAWarp]) : 0.0f;
                const float wgShape = juce::jlimit(0.0f, 1.0f, s.oscBWtPos + mod[ModDst_OscBWtPos]); // 0=Saw, 1=PWM Square
                const float pwmDep  = juce::jlimit(0.0f, 1.0f, s.oscBWarpAmt + mod[ModDst_OscBWarp]) * 0.36f;
                const float dacWarm = juce::jlimit(0.0f, 1.0f, s.fltDrive);
                const float lvl     = s.oscALevel * 0.94f;

                // Authentic D-50 24dB Digital TVF (ONLY filters Synth 'S' partials — PCM 'P' bypasses TVF cleanly!)
                const float tvfCut = juce::jlimit(45.0f, 18500.0f, s.fltCutoff * v.keytrackRatio * v.cachedCutoffModRatio);
                const float tvfRes = juce::jlimit(0.0f, 0.88f, s.fltRes + mod[ModDst_FltRes] * 0.45f);
                const float gHalf  = std::tan(3.14159265f * std::min(tvfCut, 0.42f * sr) / (2.0f * sr));
                const float g      = gHalf / (1.0f + gHalf);
                const float kRes   = tvfRes * 3.72f;
                const float bassComp = 1.0f + kRes * 0.22f;

                const auto& rom  = Linear50StaticRom::get();
                const auto& trig = FastTrigLUT::get();
                const float* pcmFr1  = rom.tbl[pcmWave][Linear50StaticRom::pickMip(f1, sr)];
                const float* pcmFr2A = rom.tbl[pcmWave][Linear50StaticRom::pickMip(f2, sr)];
                const float* pcmFr2B = rom.tbl[(pcmWave + 1) & 7][Linear50StaticRom::pickMip(f2, sr)];

                // Attack-only vs Sustaining-Loop PCM character per wave archetype (SR-invariant recursive envelopes!)
                const bool isPercPcm   = (pcmWave == 0 || pcmWave == 2 || pcmWave == 4 || pcmWave == 7);
                const bool hasBreath   = (pcmWave == 1 || pcmWave == 5 || pcmWave == 6);
                const float atkTauSec  = isPercPcm ? (0.045f + pcmPres * 0.52f) : (0.065f + pcmPres * 0.22f);
                const float invAtkTau  = 1.0f / atkTauSec;
                const float susFloor   = isPercPcm ? (0.06f * pcmPres) : (0.58f + 0.35f * pcmPres);
                const float atkMul     = std::exp(-invSr * invAtkTau);
                const float fastMul    = std::exp(-invSr * (invAtkTau * 3.4f));
                const float brAlpha    = 1.0f - std::exp(-6.2831853f * 2100.0f * invSr); // Exact SR-invariant 2.1 kHz breath LP!
                const float brSrGain   = std::sqrt(std::max(0.5f, sr / 48000.0f));       // Exact SR-invariant white-noise spectral density!
                const float dcR        = std::exp(-6.2831853f * 20.0f * invSr);          // Exact SR-invariant 20 Hz Ring-Mod DC blocker!

                float ph1    = v.dx7Phase[0];
                float ph2    = v.dx7Phase[1];
                float ph2b   = v.dx7Phase[2];
                float phModA = v.dx7Phase[3];
                float phModB = v.dx7Phase[4];
                float brLp   = v.dx7Phase[5];
                float age    = v.laPcmAge;
                float atkEnv  = std::exp(-age * invAtkTau);
                float fastEnv = std::exp(-age * (invAtkTau * 3.4f));
                float pwmPh   = std::fmod(age * 1.15f, 1.0f);
                const float dPwmPh = 1.15f * invSr;
                float s0L = v.ssm2044[0],  s1L = v.ssm2044[1],  s2L = v.ssm2044[2],  s3L = v.ssm2044[3];
                float s0R = v.ssm2044R[0], s1R = v.ssm2044R[1], s2R = v.ssm2044R[2], s3R = v.ssm2044R[3];
                float prevTvfInL = v.ssmPrevIn;
                float prevTvfInR = v.ssmPrevInR;
                float rmPrevL = v.laRingPrevL, rmPrevR = v.laRingPrevR;
                float rmDcL   = v.laRingDcL,   rmDcR   = v.laRingDcR;

                auto evalSynthWg = [&](float ph, float dt, float pwmLfo) noexcept -> float
                {
                    float saw = (2.0f * ph - 1.0f) - polyBlep(ph, dt);
                    float pw  = juce::jlimit(0.10f, 0.90f, 0.50f + pwmLfo * pwmDep);
                    float sq  = (ph < pw ? 1.0f : -1.0f) + polyBlep(ph, dt)
                              - polyBlep(ph - pw + (ph < pw ? 1.0f : 0.0f), dt);
                    return saw + wgShape * (sq - saw);
                };

                for (int i = 0; i < activeLen; ++i)
                {
                    const float pwmLfo = trig.sin01(pwmPh);

                    // Synthesize LA PCM Partial 1 (modal crystal/mallet/breath attack + band-limited loop)
                    float pcm1 = 0.0f;
                    float modalSig = 0.0f;
                    if (p1IsPcm || p2IsPcm)
                    {
                        modalSig = (trig.sin01(phModA) * 0.42f * nyqModA + trig.sin01(phModB) * 0.28f * nyqModB)
                                 * (isPercPcm ? (atkEnv * (0.45f + 0.65f * pcmPres)) : (fastEnv * 0.35f));
                    }
                    if (p1IsPcm)
                    {
                        float loopSig = Linear50StaticRom::sample(pcmFr1, ph1);
                        float air = 0.0f;
                        if (hasBreath)
                        {
                            v.rngState = v.rngState * 1664525u + 1013904223u;
                            float wn = (static_cast<float>(v.rngState >> 9) * (1.0f / 4194304.0f) - 1.0f);
                            brLp += brAlpha * (wn - brLp);
                            air = (wn - brLp) * (0.28f * fastEnv + (pcmWave == 1 ? 0.055f : 0.015f)) * pcmPres * brSrGain;
                        }
                        pcm1 = loopSig * (susFloor + (1.0f - susFloor) * atkEnv) + modalSig + air;
                    }

                    // Synthesize Partial 1 & Partial 2 signals
                    const float p1Raw = p1IsPcm ? pcm1 : evalSynthWg(ph1, dP1, pwmLfo);
                    float p2RawL = 0.0f, p2RawR = 0.0f;
                    if (p2IsPcm)
                    {
                        // Authentic stereo Dual-PCM (75% selected PCM bank + 25% harmonic companion + crisp mallet transient!)
                        float lA = Linear50StaticRom::sample(pcmFr2A, ph2)  * 0.75f + Linear50StaticRom::sample(pcmFr2B, ph2)  * 0.25f;
                        float lB = Linear50StaticRom::sample(pcmFr2A, ph2b) * 0.75f + Linear50StaticRom::sample(pcmFr2B, ph2b) * 0.25f;
                        float env2 = susFloor + (1.0f - susFloor) * atkEnv;
                        p2RawL = (lA * 0.72f + lB * 0.28f) * env2 + modalSig * 0.55f;
                        p2RawR = (lB * 0.72f + lA * 0.28f) * env2 + modalSig * 0.55f;
                    }
                    else
                    {
                        float wA = evalSynthWg(ph2, dP2, pwmLfo);
                        float wB = evalSynthWg(ph2b, dP2Det, -pwmLfo);
                        p2RawL = wA * 0.68f + wB * 0.32f;
                        p2RawR = wB * 0.68f + wA * 0.32f;
                    }

                    // Route Synth ('S') partials through TRUE STEREO 2x-OS Digital 24dB TVF (zero unfiltered side-channel bleed!)
                    // PCM ('P') partials bypass TVF completely (exact 1987 Roland D-50 LA architecture!)
                    float synthL = (!p1IsPcm ? p1Raw * wP1 : 0.0f) + (!p2IsPcm ? p2RawL * wP2 : 0.0f);
                    float synthR = (!p1IsPcm ? p1Raw * wP1 : 0.0f) + (!p2IsPcm ? p2RawR * wP2 : 0.0f);
                    float tvfOutL = 0.0f, tvfOutR = 0.0f;
                    if (!p1IsPcm || !p2IsPcm)
                    {
                        const float xOsL[2] = { 0.5f * (prevTvfInL + synthL), synthL };
                        const float xOsR[2] = { 0.5f * (prevTvfInR + synthR), synthR };
                        prevTvfInL = synthL;
                        prevTvfInR = synthR;
                        for (int os = 0; os < 2; ++os)
                        {
                            const float fbL = padeTanh(s3L);
                            const float uL  = padeTanh(xOsL[os] * bassComp - kRes * fbL);
                            const float v0L = (uL  - s0L) * g; const float y0L = v0L + s0L; s0L = y0L + v0L;
                            const float v1L = (y0L - s1L) * g; const float y1L = v1L + s1L; s1L = y1L + v1L;
                            const float v2L = (y1L - s2L) * g; const float y2L = v2L + s2L; s2L = y2L + v2L;
                            const float v3L = (y2L - s3L) * g; const float y3L = v3L + s3L; s3L = y3L + v3L;
                            tvfOutL += 0.5f * y3L;

                            const float fbR = padeTanh(s3R);
                            const float uR  = padeTanh(xOsR[os] * bassComp - kRes * fbR);
                            const float v0R = (uR  - s0R) * g; const float y0R = v0R + s0R; s0R = y0R + v0R;
                            const float v1R = (y0R - s1R) * g; const float y1R = v1R + s1R; s1R = y1R + v1R;
                            const float v2R = (y1R - s2R) * g; const float y2R = v2R + s2R; s2R = y2R + v2R;
                            const float v3R = (y2R - s3R) * g; const float y3R = v3R + s3R; s3R = y3R + v3R;
                            tvfOutR += 0.5f * y3R;
                        }
                    }

                    // Recombine TVF-filtered Stereo Synth bus + crystal-clear bypassed PCM partials + DC-blocked LA Ring Modulator!
                    float pcmBusL = (p1IsPcm ? p1Raw * wP1 : 0.0f) + (p2IsPcm ? p2RawL * wP2 : 0.0f);
                    float pcmBusR = (p1IsPcm ? p1Raw * wP1 : 0.0f) + (p2IsPcm ? p2RawR * wP2 : 0.0f);

                    float outSmpL = tvfOutL + pcmBusL;
                    float outSmpR = tvfOutR + pcmBusR;

                    if (hasRing && ringAmt > 0.004f)
                    {
                        // Use TVF-filtered Synth signal for Synth partials (band-limited sidebands!) & DC-block product (zero unison DC!)
                        const float rmIn1L = p1IsPcm ? p1Raw  : ((!p2IsPcm) ? p1Raw  * 0.55f + tvfOutL * 0.45f : tvfOutL);
                        const float rmIn1R = p1IsPcm ? p1Raw  : ((!p2IsPcm) ? p1Raw  * 0.55f + tvfOutR * 0.45f : tvfOutR);
                        const float rmIn2L = p2IsPcm ? p2RawL : ((!p1IsPcm) ? p2RawL * 0.55f + tvfOutL * 0.45f : tvfOutL);
                        const float rmIn2R = p2IsPcm ? p2RawR : ((!p1IsPcm) ? p2RawR * 0.55f + tvfOutR * 0.45f : tvfOutR);
                        const float rawRmL = rmIn1L * rmIn2L * 2.15f;
                        const float rawRmR = rmIn1R * rmIn2R * 2.15f;
                        rmDcL = rawRmL - rmPrevL + dcR * rmDcL; rmPrevL = rawRmL;
                        rmDcR = rawRmR - rmPrevR + dcR * rmDcR; rmPrevR = rawRmR;
                        outSmpL = outSmpL * (1.0f - 0.45f * ringAmt) + rmDcL * ringAmt;
                        outSmpR = outSmpR * (1.0f - 0.45f * ringAmt) + rmDcR * ringAmt;
                    }

                    if (dacWarm > 0.02f)
                    {
                        const float dG = 1.0f + dacWarm * 0.45f;
                        const float iG = 1.0f / (1.0f + dacWarm * 0.26f);
                        outSmpL = padeTanh(outSmpL * dG) * iG;
                        outSmpR = padeTanh(outSmpR * dG) * iG;
                    }

                    toFltL[i] = outSmpL * lvl;
                    toFltR[i] = outSmpR * lvl;

                    ph1    += dP1;    if (ph1    >= 1.0f) ph1    -= 1.0f;
                    ph2    += dP2;    if (ph2    >= 1.0f) ph2    -= 1.0f;
                    ph2b   += dP2Det; if (ph2b   >= 1.0f) ph2b   -= 1.0f;
                    phModA += dModA;  if (phModA >= 1.0f) phModA -= std::floor(phModA);
                    phModB += dModB;  if (phModB >= 1.0f) phModB -= std::floor(phModB);
                    pwmPh  += dPwmPh; if (pwmPh  >= 1.0f) pwmPh  -= 1.0f;
                    atkEnv  *= atkMul;
                    fastEnv *= fastMul;
                    age     += invSr;
                }

                if (!(s3L > -1e4f && s3L < 1e4f)) { s0L = s1L = s2L = s3L = 0.0f; prevTvfInL = 0.0f; }
                if (!(s3R > -1e4f && s3R < 1e4f)) { s0R = s1R = s2R = s3R = 0.0f; prevTvfInR = 0.0f; }
                if (!(rmDcL > -1e4f && rmDcL < 1e4f)) { rmDcL = rmPrevL = 0.0f; }
                if (!(rmDcR > -1e4f && rmDcR < 1e4f)) { rmDcR = rmPrevR = 0.0f; }
                v.dx7Phase[0] = ph1; v.dx7Phase[1] = ph2; v.dx7Phase[2] = ph2b;
                v.dx7Phase[3] = phModA; v.dx7Phase[4] = phModB; v.dx7Phase[5] = brLp;
                v.laPcmAge = age;
                v.ssm2044[0]  = s0L; v.ssm2044[1]  = s1L; v.ssm2044[2]  = s2L; v.ssm2044[3]  = s3L;
                v.ssm2044R[0] = s0R; v.ssm2044R[1] = s1R; v.ssm2044R[2] = s2R; v.ssm2044R[3] = s3R;
                v.ssmPrevIn  = prevTvfInL;
                v.ssmPrevInR = prevTvfInR;
                v.laRingPrevL = rmPrevL; v.laRingPrevR = rmPrevR;
                v.laRingDcL   = rmDcL;   v.laRingDcR   = rmDcR;
                if (anyBypass)
                {
                    std::fill(bypassL, bypassL + activeLen, 0.0f);
                    std::fill(bypassR, bypassR + activeLen, 0.0f);
                }
            }
            // === DEDICATED KORG M1 AI SYNTHESIS WORKSTATION ENGINE (Model_MeridianM1: 8 16-Bit 32kHz Multisounds, Single/Double, OSC2 Delay, 12dB Digital VDF & PCM54HP DAC!) ===
            else if (s.synthModel == Model_MeridianM1)
            {
                auto padeTanh = [](float x) noexcept -> float
                {
                    x = juce::jlimit(-2.85f, 2.85f, x);
                    const float x2 = x * x;
                    return x * (27.0f + x2) / (27.0f + 9.0f * x2);
                };

                const int ms1 = juce::jlimit(0, 7, s.oscAWt);
                const int ms2 = juce::jlimit(0, 7, s.oscBWt);
                const float bal = juce::jlimit(0.0f, 1.0f, s.oscABlend);
                const bool isDouble = (s.oscBOn && bal > 0.005f);
                const float w1 = isDouble ? (std::cos(bal * 1.5707963f) * 1.12f) : 1.05f;
                const float w2 = isDouble ? (std::sin(bal * 1.5707963f) * 1.12f * juce::jlimit(0.15f, 1.25f, s.oscBLevel + 0.25f)) : 0.0f;

                const float invSr = 1.0f / sr;
                const float f0 = baseFreq * v.cachedPitchModA;
                const float osc2SemiR = (s.oscBSemi == 0) ? 1.0f : std::pow(2.0f, static_cast<float>(s.oscBSemi) / 12.0f);
                const float det = juce::jlimit(0.0f, 1.0f, s.oscADetune + mod[ModDst_OscADetune]) * 0.0068f;

                // Snappy Pitch Attack EG (classic M1 Piano 16' hammer bite, Organ 2 click & Slap Bass thumb pop!)
                const float pitchSnapAmt = juce::jlimit(0.0f, 1.0f, s.oscAWarpAmt + mod[ModDst_OscAWarp]);
                const float atkPres      = juce::jlimit(0.05f, 1.0f, s.oscAWtPos + mod[ModDst_OscAWtPos]);
                const float osc2DelaySec = isDouble ? (juce::jlimit(0.0f, 1.0f, s.oscBWarpAmt + mod[ModDst_OscBWarp]) * 0.25f) : 0.0f;
                const float dacPunch     = juce::jlimit(0.0f, 1.0f, s.fltDrive + mod[ModDst_FltDrive] * 0.35f);
                const float lvl          = s.oscALevel * 0.94f;

                // Authentic Korg M1 12dB/oct Non-Resonant Variable Digital Filter (2x-OS True Stereo ZDF SVF!)
                // Strictly bounded below 15.2 kHz (authentic 32 kHz M1 PCM bandwidth sheen) & sample-rate invariant!
                const float vdfCut = juce::jlimit(45.0f, 15200.0f, s.fltCutoff * v.keytrackRatio * v.cachedCutoffModRatio);
                // 0.0 = 100% authentic flat 1988 Korg M1 non-resonant VDF (Butterworth Q=0.707); >0 = gentle presence color!
                const float vdfCol = juce::jlimit(0.0f, 0.85f, s.fltRes + mod[ModDst_FltRes] * 0.35f);
                const float gVdf   = std::tan(3.14159265f * std::min(vdfCut, 0.40f * sr) / (2.0f * sr));
                const float kDamp  = 1.41421356f - vdfCol * 0.96f;
                const float a1     = 1.0f / (1.0f + gVdf * (gVdf + kDamp));
                const float a2     = gVdf * a1;
                const float a3     = gVdf * a2;

                const auto& rom  = MeridianM1StaticRom::get();
                const auto& trig = FastTrigLUT::get();
                const float f1Base = f0 * (1.0f - det * 0.40f);
                const float f2Base = f0 * osc2SemiR * (1.0f + det * 0.52f);
                const float* fr1 = rom.tbl[ms1][MeridianM1StaticRom::pickMip(f1Base, sr)];
                const float* fr2 = rom.tbl[ms2][MeridianM1StaticRom::pickMip(f2Base, sr)];

                // Multisound-specific authentic PCM attack transients (SR-invariant exponential envelopes!)
                const bool isPiano1   = (ms1 == 0), isOrgan1 = (ms1 == 1), isLore1 = (ms1 == 3), isSlap1 = (ms1 == 4);
                const bool isPiano2   = (ms2 == 0), isOrgan2 = (ms2 == 1), isLore2 = (ms2 == 3), isSlap2 = (ms2 == 4);
                const bool hasAir1    = (ms1 == 2 || ms1 == 3 || ms1 == 5 || ms1 == 6);
                const bool hasAir2    = isDouble && (ms2 == 2 || ms2 == 3 || ms2 == 5 || ms2 == 6);
                const bool hasTr2     = isDouble && (isPiano2 || isOrgan2 || isLore2 || isSlap2);
                const float atkTau    = isPiano1 ? 0.055f : (isOrgan1 ? 0.016f : (isSlap1 ? 0.028f : (isLore1 ? 0.14f : 0.085f)));
                const float atk2Tau   = isLore2 ? 0.14f : (isOrgan2 ? 0.018f : 0.050f);
                const float atkMul    = std::exp(-invSr / atkTau);
                const float atk2Mul   = std::exp(-invSr / atk2Tau);
                const float snapMul   = std::exp(-invSr / 0.016f);
                const float brAlpha   = 1.0f - std::exp(-6.2831853f * 2200.0f * invSr);
                const float brHiAlpha = 1.0f - std::exp(-6.2831853f * 7800.0f * invSr);
                // Fixed-BW [2.2..7.8 kHz] noise variance scales as 1/sr -> multiply by sqrt(sr / 48000) for exact SR invariance!
                const float noiseNorm = std::sqrt(sr * (1.0f / 48000.0f));
                const float midBoostA = 1.0f - std::exp(-6.2831853f * 1800.0f * invSr);

                // Transient modal harmonic ratios (strictly Nyquist-guarded -> zero aliasing!)
                const float transRatioA = isPiano1 ? 3.012f : (isOrgan1 ? 3.000f : (isLore1 ? 2.758f : (isSlap1 ? 2.004f : 2.00f)));
                const float transRatioB = isPiano1 ? 6.038f : (isOrgan1 ? 5.998f : (isLore1 ? 4.042f : (isSlap1 ? 5.012f : 4.01f)));
                const float trans2Ratio = isLore2  ? 2.758f : (isPiano2 ? 3.012f : (isOrgan2 ? 3.000f : 2.004f));
                const float nyqTA = (f1Base * transRatioA < 0.40f * sr) ? 1.0f : 0.0f;
                const float nyqTB = (f1Base * transRatioB < 0.40f * sr) ? 1.0f : 0.0f;
                const float nyqT2 = (f2Base * trans2Ratio < 0.40f * sr) ? 1.0f : 0.0f;

                float ph1    = v.dx7Phase[0];
                float ph1b   = v.dx7Phase[1];
                float ph2    = v.dx7Phase[2];
                float phTrA  = v.dx7Phase[3];
                float phTrB  = v.dx7Phase[4];
                float brLp   = v.dx7Phase[5];
                float ph2b   = v.laRingPrevL;
                float phTr2A = v.laRingPrevR;
                float brLpHi = v.laRingDcL;
                float age    = v.laPcmAge;
                float atkEnv  = std::exp(-age / atkTau);
                float atk2Env = (age >= osc2DelaySec) ? std::exp(-(age - osc2DelaySec) / atk2Tau) : 1.0f;
                float snapEnv = std::exp(-age / 0.016f);
                float ic1L = v.ssm2044[0],  ic2L = v.ssm2044[1];
                float ic1R = v.ssm2044R[0], ic2R = v.ssm2044R[1];
                float dacLpL = v.ssm2044[2], dacLpR = v.ssm2044[3];
                float prevInL = v.ssmPrevIn, prevInR = v.ssmPrevInR;

                for (int i = 0; i < activeLen; ++i)
                {
                    const float pSnap = 1.0f + pitchSnapAmt * 0.105f * snapEnv;
                    const float dP1  = juce::jlimit(1e-5f, 0.44f, f1Base * pSnap * invSr);
                    const float dP1b = juce::jlimit(1e-5f, 0.44f, f1Base * pSnap * (1.0f + det * 0.78f) * invSr);
                    const float dP2  = juce::jlimit(1e-5f, 0.44f, f2Base * pSnap * invSr);
                    const float dP2b = juce::jlimit(1e-5f, 0.44f, f2Base * pSnap * (1.0f - det * 0.62f) * invSr);
                    const float dTrA = std::min(0.42f, f1Base * transRatioA * invSr);
                    const float dTrB = std::min(0.42f, f1Base * transRatioB * invSr);
                    const float dTr2 = std::min(0.42f, f2Base * trans2Ratio * invSr);

                    const float s1A = MeridianM1StaticRom::sample(fr1, ph1);
                    const float s1B = MeridianM1StaticRom::sample(fr1, ph1b);
                    float o1L = s1A * 0.70f + s1B * 0.30f;
                    float o1R = s1B * 0.70f + s1A * 0.30f;

                    const float trScale = (isPiano1 ? 0.54f : (isOrgan1 ? 0.48f : (isSlap1 ? 0.56f : (isLore1 ? 0.44f : 0.20f))))
                                        * atkPres * (0.45f + 0.55f * v.velocity);
                    const float trSig = (trig.sin01(phTrA) * 0.60f * nyqTA + trig.sin01(phTrB) * 0.40f * nyqTB)
                                      * (isOrgan1 ? snapEnv : atkEnv) * trScale;
                    o1L += trSig;
                    o1R += trSig;

                    float airSig = 0.0f;
                    if (hasAir1 || hasAir2)
                    {
                        v.rngState = v.rngState * 1664525u + 1013904223u;
                        const float wn = (static_cast<float>(v.rngState >> 9) * (1.0f / 4194304.0f) - 1.0f) * noiseNorm;
                        brLp   += brAlpha   * (wn - brLp);
                        const float brHp = wn - brLp;
                        brLpHi += brHiAlpha * (brHp - brLpHi);
                        const float airEnv = (ms1 == 5 ? 0.34f : 0.22f) * atkEnv + (ms1 == 2 ? 0.055f : 0.018f);
                        airSig = brLpHi * airEnv * atkPres;
                        if (hasAir1) { o1L += airSig; o1R += airSig; }
                    }

                    float o2L = 0.0f, o2R = 0.0f;
                    if (isDouble && age >= osc2DelaySec)
                    {
                        const float fade2 = std::min(1.0f, (age - osc2DelaySec) * (1.0f / 0.015f));
                        const float s2A = MeridianM1StaticRom::sample(fr2, ph2);
                        const float s2B = MeridianM1StaticRom::sample(fr2, ph2b);
                        const float tr2Sig = hasTr2
                            ? (trig.sin01(phTr2A) * nyqT2 * atk2Env * 0.36f * atkPres * (0.45f + 0.55f * v.velocity))
                            : 0.0f;
                        o2L = (s2A * 0.68f + s2B * 0.32f + tr2Sig + (hasAir2 ? airSig * 0.65f : 0.0f)) * fade2;
                        o2R = (s2B * 0.68f + s2A * 0.32f + tr2Sig + (hasAir2 ? airSig * 0.65f : 0.0f)) * fade2;
                        atk2Env *= atk2Mul;
                    }

                    const float mixL = o1L * w1 + o2L * w2;
                    const float mixR = o1R * w1 + o2R * w2;

                    // 2x-Oversampled True Stereo 12dB/oct Korg M1 Digital VDF (2-Pole ZDF SVF Lowpass!)
                    const float xOsL[2] = { 0.5f * (prevInL + mixL), mixL };
                    const float xOsR[2] = { 0.5f * (prevInR + mixR), mixR };
                    prevInL = mixL;
                    prevInR = mixR;
                    float yL = 0.0f, yR = 0.0f;
                    for (int os = 0; os < 2; ++os)
                    {
                        const float v3L = xOsL[os] - ic2L;
                        const float v1L = a1 * ic1L + a2 * v3L;
                        const float v2L = ic2L + a2 * ic1L + a3 * v3L;
                        ic1L = 2.0f * v1L - ic1L;
                        ic2L = 2.0f * v2L - ic2L;
                        yL += 0.5f * v2L;

                        const float v3R = xOsR[os] - ic2R;
                        const float v1R = a1 * ic1R + a2 * v3R;
                        const float v2R = ic2R + a2 * ic1R + a3 * v3R;
                        ic1R = 2.0f * v1R - ic1R;
                        ic2R = 2.0f * v2R - ic2R;
                        yR += 0.5f * v2R;
                    }

                    // 1988 Burr-Brown PCM54HP 16-Bit Workstation Output Punch (subtle mid-presence + warm console saturation!)
                    if (dacPunch > 0.01f)
                    {
                        dacLpL += midBoostA * (yL - dacLpL);
                        dacLpR += midBoostA * (yR - dacLpR);
                        const float pres = dacPunch * 0.28f;
                        const float dG = 1.0f + dacPunch * 0.52f;
                        const float iG = 1.0f / (1.0f + dacPunch * 0.30f);
                        yL = padeTanh((yL + (yL - dacLpL) * pres) * dG) * iG;
                        yR = padeTanh((yR + (yR - dacLpR) * pres) * dG) * iG;
                    }

                    toFltL[i] = yL * lvl;
                    toFltR[i] = yR * lvl;

                    ph1    += dP1;  if (ph1    >= 1.0f) ph1    -= 1.0f;
                    ph1b   += dP1b; if (ph1b   >= 1.0f) ph1b   -= 1.0f;
                    ph2    += dP2;  if (ph2    >= 1.0f) ph2    -= 1.0f;
                    ph2b   += dP2b; if (ph2b   >= 1.0f) ph2b   -= 1.0f;
                    phTrA  += dTrA; if (phTrA  >= 1.0f) phTrA  -= std::floor(phTrA);
                    phTrB  += dTrB; if (phTrB  >= 1.0f) phTrB  -= std::floor(phTrB);
                    phTr2A += dTr2; if (phTr2A >= 1.0f) phTr2A -= std::floor(phTr2A);
                    atkEnv  *= atkMul;
                    snapEnv *= snapMul;
                    age     += invSr;
                }

                if (!(ic2L > -1e4f && ic2L < 1e4f)) { ic1L = ic2L = dacLpL = prevInL = 0.0f; }
                if (!(ic2R > -1e4f && ic2R < 1e4f)) { ic1R = ic2R = dacLpR = prevInR = 0.0f; }
                v.dx7Phase[0] = ph1; v.dx7Phase[1] = ph1b; v.dx7Phase[2] = ph2;
                v.dx7Phase[3] = phTrA; v.dx7Phase[4] = phTrB; v.dx7Phase[5] = brLp;
                v.laRingPrevL = ph2b; v.laRingPrevR = phTr2A; v.laRingDcL = brLpHi;
                v.laPcmAge = age;
                v.ssm2044[0] = ic1L; v.ssm2044[1] = ic2L; v.ssm2044[2] = dacLpL; v.ssm2044[3] = dacLpR;
                v.ssm2044R[0] = ic1R; v.ssm2044R[1] = ic2R;
                v.ssmPrevIn = prevInL; v.ssmPrevInR = prevInR;
                if (anyBypass)
                {
                    std::fill(bypassL, bypassL + activeLen, 0.0f);
                    std::fill(bypassR, bypassR + activeLen, 0.0f);
                }
            }
            // === DEDICATED YAMAHA VL1 VIRTUAL ACOUSTIC PHYSICAL WAVEGUIDE ENGINE (Model_VirtuosoVL1!) ===
            // 8 Authentic CCRMA / VL1 Physical Models:
            //   0=Breathy Tenor Sax (Conical Single-Reed)   1=Concert Clarinet (Cylindrical Half-Period Reed)
            //   2=Solo Jazz Trumpet (Brass Lip-Reed)        3=Concert Flute (Air-Jet Delay + Edge-Tone)
            //   4=Shakuhachi (Wide Bamboo Edge-Tone)        5=Solo Violin (Stick-Slip Bow + Cremona Body)
            //   6=French Horn (Deep Conical Lip-Reed)       7=Nylon Acoustic Guitar / Harp (Plucked Waveguide)
            else if (s.synthModel == Model_VirtuosoVL1)
            {
                auto padeTanh = [](float x) noexcept -> float
                {
                    x = juce::jlimit(-2.85f, 2.85f, x);
                    const float x2 = x * x;
                    return x * (27.0f + x2) / (27.0f + 9.0f * x2);
                };

                float* boreBuf = v.oscA.getDelayLinePtr();
                float* jetBuf  = v.oscB.getDelayLinePtr();
                if (boreBuf == nullptr || jetBuf == nullptr)
                {
                    std::fill(toFltL, toFltL + activeLen, 0.0f);
                    std::fill(toFltR, toFltR + activeLen, 0.0f);
                }
                else
                {
                    const int inst = juce::jlimit(0, 7, s.oscAWt);
                    const bool isSax     = (inst == 0);
                    const bool isClar    = (inst == 1);
                    const bool isTrumpet = (inst == 2);
                    const bool isFlute   = (inst == 3);
                    const bool isShaku   = (inst == 4);
                    const bool isViolin  = (inst == 5);
                    const bool isHorn    = (inst == 6);
                    const bool isPluck   = (inst == 7);

                    const bool halfRate = (sr > 110000.0f);
                    const float wgSr    = halfRate ? (0.5f * sr) : sr;
                    const float invWgSr = 1.0f / wgSr;
                    const float invSr   = 1.0f / sr;

                    const float eBreath   = envVal[1];
                    const float presBoost = std::max(aftertouch, v.mpePressureSmooth) * 0.42f;
                    const float breathRaw = juce::jlimit(0.08f, 1.0f, s.oscAWtPos + mod[ModDst_OscAWtPos] + presBoost);
                    const float breath    = breathRaw * (0.35f + 0.65f * v.velocity) * (0.55f + 0.45f * eBreath);
                    const float embouch   = juce::jlimit(0.05f, 0.98f, s.oscAWarpAmt + mod[ModDst_OscAWarp]);
                    const float damping   = juce::jlimit(0.05f, 0.98f, s.oscABlend);
                    const float bodySize  = juce::jlimit(0.0f, 1.0f, s.oscADetune + mod[ModDst_OscADetune]);
                    const float growlAmt  = juce::jlimit(0.0f, 1.0f, s.oscBWtPos + mod[ModDst_OscBWtPos]);
                    const float airAmt    = juce::jlimit(0.0f, 1.0f, s.oscBWarpAmt + mod[ModDst_OscBWarp]);
                    const float screamAmt = juce::jlimit(0.0f, 1.0f, s.fltDrive + mod[ModDst_FltDrive] * 0.4f);
                    const float lvl       = s.oscALevel * 2.05f;

                    const float f0 = juce::jlimit(36.0f, 0.35f * wgSr, baseFreq * v.cachedPitchModA);
                    const float periodSamples = wgSr / f0;
                    const float dampCutHz = juce::jlimit(650.0f, 15500.0f,
                        (isHorn ? 1600.0f : (isClar ? 3400.0f : (isPluck ? 4600.0f : 5800.0f)))
                        * (0.35f + 1.45f * damping) * (0.70f + 0.60f * breath));
                    const float lpA = 1.0f - std::exp(-6.2831853f * dampCutHz * invWgSr);
                    const float lpGroupDelay = std::min(0.30f * periodSamples, ((1.0f - lpA) / std::max(0.18f, lpA)) * 0.95f);

                    const float rawDelay = isClar ? (0.5f * periodSamples - lpGroupDelay) : (periodSamples - lpGroupDelay);
                    const float boreDelay = juce::jlimit(4.5f, static_cast<float>(WavetableOscillator::kMaxKsDelay - 6), rawDelay);
                    // 1st-Order Thiran Allpass fractional bore delay (flat |H|=1 -> zero pitch-dependent HF loss, dead-on F0!)
                    const int   boreInt  = static_cast<int>(std::floor(boreDelay - 0.5f));
                    const float boreFrac = boreDelay - static_cast<float>(boreInt); // strictly in [0.5, 1.5)
                    const float apC      = (1.0f - boreFrac) / (1.0f + boreFrac);   // strictly in (-0.2, +0.333]
                    const float jetDelay = juce::jlimit(4.0f, 1024.0f, periodSamples * (0.24f + 0.30f * embouch));

                    const float nyq2 = (2.0f * f0 < 0.42f * wgSr) ? 1.0f : 0.0f;
                    const float nyq3 = (3.0f * f0 < 0.42f * wgSr) ? 1.0f : 0.0f;
                    const float pluckDecaySec = 0.45f + 2.15f * damping;
                    const float pluckDecay = std::min(0.9985f, std::exp(-1.0f / (std::max(30.0f, f0) * pluckDecaySec)));

                    const float sizeScale = std::pow(2.0f, (0.5f - bodySize) * 0.9f);
                    const float userThroatRatio = juce::jlimit(0.35f, 2.8f, (s.fltCutoff * v.cachedCutoffModRatio) / 2600.0f);
                    float fBody1 = 520.0f, fBody2 = 1550.0f, qBody1 = 0.55f, qBody2 = 0.60f, bellHpHz = 120.0f;
                    if (isSax)         { fBody1 = 520.0f;  fBody2 = 1620.0f; qBody1 = 0.58f; qBody2 = 0.52f; bellHpHz = 160.0f; }
                    else if (isClar)   { fBody1 = 440.0f;  fBody2 = 1480.0f; qBody1 = 0.68f; qBody2 = 0.56f; bellHpHz = 120.0f; }
                    else if (isTrumpet){ fBody1 = 780.0f;  fBody2 = 2450.0f; qBody1 = 0.52f; qBody2 = 0.45f; bellHpHz = 340.0f; }
                    else if (isFlute)  { fBody1 = 620.0f;  fBody2 = 2150.0f; qBody1 = 0.72f; qBody2 = 0.65f; bellHpHz = 180.0f; }
                    else if (isShaku)  { fBody1 = 480.0f;  fBody2 = 1750.0f; qBody1 = 0.50f; qBody2 = 0.48f; bellHpHz = 140.0f; }
                    else if (isViolin) { fBody1 = 460.0f;  fBody2 = 2380.0f; qBody1 = 0.42f; qBody2 = 0.38f; bellHpHz = 190.0f; }
                    else if (isHorn)   { fBody1 = 340.0f;  fBody2 = 960.0f;  qBody1 = 0.62f; qBody2 = 0.58f; bellHpHz = 95.0f;  }
                    else               { fBody1 = 230.0f;  fBody2 = 520.0f;  qBody1 = 0.52f; qBody2 = 0.55f; bellHpHz = 75.0f;  }

                    const float formQMul = 1.0f - juce::jlimit(0.0f, 0.75f, s.fltRes) * 0.55f;
                    const float c1 = juce::jlimit(85.0f,  0.38f * sr, fBody1 * sizeScale * std::sqrt(userThroatRatio));
                    const float c2 = juce::jlimit(260.0f, 0.40f * sr, fBody2 * sizeScale * userThroatRatio);
                    const float g1 = std::tan(3.14159265f * c1 * invSr);
                    const float k1 = std::max(0.28f, qBody1 * formQMul);
                    const float a1_1 = 1.0f / (1.0f + g1 * (g1 + k1));
                    const float a1_2 = g1 * a1_1, a1_3 = g1 * a1_2;

                    const float g2 = std::tan(3.14159265f * c2 * invSr);
                    const float k2 = std::max(0.26f, qBody2 * formQMul);
                    const float a2_1 = 1.0f / (1.0f + g2 * (g2 + k2));
                    const float a2_2 = g2 * a2_1, a2_3 = g2 * a2_2;

                    const float dcR         = std::exp(-6.2831853f * 20.0f * invWgSr);
                    const float bellR       = std::exp(-6.2831853f * bellHpHz * invWgSr);
                    const float airLpA      = 1.0f - std::exp(-6.2831853f * (isShaku ? 1650.0f : 2300.0f) * invWgSr);
                    const float airHiLpA    = 1.0f - std::exp(-6.2831853f * 7800.0f * invWgSr);
                    // Fixed-BW breath/rosin noise PSD scales as 1/wgSr -> multiply by sqrt(wgSr / 48000) for exact SR invariance!
                    const float vlNoiseNorm = std::sqrt(wgSr * (1.0f / 48000.0f));
                    const float growlInc    = (27.5f + 7.5f * embouch) * invWgSr;
                    const float driverInc   = f0 * invWgSr;

                    const auto& trig = FastTrigLUT::get();
                    constexpr int kMask = WavetableOscillator::kMaxKsDelay - 1;

                    int   wIdx     = v.vlWriteIdx;
                    float drvPh    = v.dx7Phase[0];
                    float growlPh  = v.dx7Phase[1];
                    float boreLp   = v.dx7Phase[2];
                    float airLp    = v.dx7Phase[3];
                    float dcX      = v.dx7Phase[4];
                    float dcY      = v.dx7Phase[5];
                    float bellLp   = v.vlJetState;
                    float apPrev   = v.vlApPrev;
                    float apState  = v.vlApState;
                    float airLpHi  = v.vlAirLpHi;
                    float ic1_1 = v.ssm2044[0],  ic2_1 = v.ssm2044[1];
                    float ic1_2 = v.ssm2044[2],  ic2_2 = v.ssm2044[3];
                    float prevWg = v.vlPrevSample;
                    float currWg = v.vlCurrSample;
                    float stepPh = v.vlStepPhase;
                    float age    = v.laPcmAge;
                    const float onsetMul = std::exp(-invWgSr / (isShaku ? 0.075f : 0.038f));
                    float onsetEnv = std::exp(-age / (isShaku ? 0.075f : 0.038f));

                    auto stepWaveguide = [&]() noexcept -> float
                    {
                        const float xRaw    = boreBuf[(wIdx - boreInt) & kMask];
                        const float boreRet = apC * xRaw + apPrev - apC * apState;
                        apPrev  = xRaw;
                        apState = boreRet;

                        boreLp += lpA * (boreRet - boreLp);
                        const float refl = isClar ? (-boreLp) : boreLp;

                        v.rngState = v.rngState * 1664525u + 1013904223u;
                        const float wn = (static_cast<float>(v.rngState >> 9) * (1.0f / 4194304.0f) - 1.0f) * vlNoiseNorm;
                        airLp   += airLpA   * (wn - airLp);
                        const float airHp = wn - airLp;
                        airLpHi += airHiLpA * (airHp - airLpHi);
                        const float breathNoise = airLpHi * (airAmt * (0.28f + 0.52f * onsetEnv) + (isShaku ? 0.12f : 0.025f));
                        const float growlMod = 1.0f + growlAmt * 0.42f * trig.sin01(growlPh);
                        const float pDrive   = breath * growlMod;

                        const float seedSin = trig.sin01(drvPh);
                        const float seedSaw = 2.0f * drvPh - 1.0f;

                        float boreIn = 0.0f;
                        if (isPluck)
                        {
                            boreIn = boreLp * pluckDecay;
                        }
                        else if (isSax || isClar)
                        {
                            const float stiff = 0.55f + 0.95f * embouch;
                            const float deltaP = pDrive * (1.15f + 0.75f * screamAmt) - refl;
                            const float reedTable = padeTanh((deltaP * stiff + (isSax ? 0.18f : 0.0f)));
                            const float fbGain = isClar ? 0.76f : 0.74f;
                            const float seed = (isClar ? (seedSin * 0.24f) : ((seedSaw * 0.55f + seedSin * 0.45f) * 0.26f)) * pDrive;
                            boreIn = padeTanh(refl * fbGain + reedTable * (0.36f + 0.26f * screamAmt) + seed + breathNoise * 0.38f);
                        }
                        else if (isTrumpet || isHorn)
                        {
                            const float lipDrive = pDrive * (1.25f + 1.15f * screamAmt + 0.65f * embouch);
                            const float harmonicFlare = seedSin
                                                      + (0.45f + 0.55f * embouch) * nyq2 * trig.sin01(drvPh * 2.0f)
                                                      + (isTrumpet ? (0.32f * breath) : 0.10f) * nyq3 * trig.sin01(drvPh * 3.0f);
                            const float lipValve = padeTanh((harmonicFlare * 0.34f + refl * 0.76f) * (1.0f + 0.55f * lipDrive) + breathNoise * 0.22f);
                            boreIn = lipValve * 0.88f;
                        }
                        else if (isFlute || isShaku)
                        {
                            const float jrPos = static_cast<float>(wIdx) - jetDelay;
                            const int   ji0   = static_cast<int>(std::floor(jrPos));
                            const float jFrac = jrPos - static_cast<float>(ji0);
                            const float jDel  = jetBuf[ji0 & kMask] + jFrac * (jetBuf[(ji0 + 1) & kMask] - jetBuf[ji0 & kMask]);
                            const float jx    = juce::jlimit(-1.35f, 1.35f, jDel * (1.15f + 0.65f * screamAmt));
                            const float jetNl = padeTanh(jx * jx * jx - jx);
                            const float jetInput = pDrive * (0.52f * seedSin + 0.16f * nyq2 * trig.sin01(drvPh * 2.0f) * embouch)
                                                 + breathNoise * (isShaku ? 0.75f : 0.48f) - 0.42f * refl;
                            jetBuf[wIdx & kMask] = padeTanh(jetInput);
                            boreIn = padeTanh(refl * 0.78f + jetNl * 0.34f + pDrive * seedSin * 0.22f + breathNoise * 0.30f);
                        }
                        else
                        {
                            const float bowVel = pDrive * (0.65f + 0.70f * embouch);
                            const float deltaV = bowVel - refl;
                            const float slope = 2.2f + 1.8f * embouch + 1.4f * screamAmt;
                            const float stickSlip = (deltaV * slope) / (1.0f + deltaV * deltaV * slope * slope * 0.35f);
                            const float bowSaw = (seedSaw * 0.72f + seedSin * 0.28f) * pDrive * 0.26f;
                            boreIn = padeTanh(refl * 0.79f + stickSlip * 0.36f + bowSaw + breathNoise * 0.24f);
                        }

                        // Acoustic DC-blocking BEFORE bell radiation & bore feedback (zero static reed/lip DC!)
                        const float boreDc = boreIn - dcX + dcR * dcY;
                        dcX = boreIn;
                        dcY = boreDc;

                        float radOut = boreDc;
                        if (isPluck)
                        {
                            const int pickTap = std::max(2, static_cast<int>(boreDelay * (0.14f + 0.34f * embouch)));
                            const float comb = boreBuf[(wIdx - pickTap) & kMask];
                            radOut = boreDc - 0.38f * embouch * comb;
                        }
                        else if (isSax || isClar)
                        {
                            bellLp += (1.0f - bellR) * (boreDc - bellLp);
                            radOut = (boreDc - bellLp * (isSax ? 0.48f : 0.35f)) + breathNoise * (isSax ? 0.40f : 0.20f);
                        }
                        else if (isTrumpet || isHorn)
                        {
                            bellLp += (1.0f - bellR) * (boreDc - bellLp);
                            const float bellBright = isTrumpet ? (0.55f + 0.45f * embouch) : 0.28f;
                            radOut = boreDc * (1.0f - 0.40f * bellBright) + (boreDc - bellLp) * (0.95f * bellBright);
                        }
                        else if (isFlute || isShaku)
                        {
                            radOut = boreDc * 0.88f + breathNoise * (isShaku ? 0.72f : 0.46f);
                        }
                        else
                        {
                            radOut = boreDc + breathNoise * 0.22f;
                        }

                        boreBuf[wIdx & kMask] = juce::jlimit(-1.25f, 1.25f, boreDc);
                        wIdx = (wIdx + 1) & kMask;

                        drvPh   += driverInc; if (drvPh   >= 1.0f) drvPh   -= std::floor(drvPh);
                        growlPh += growlInc;  if (growlPh >= 1.0f) growlPh -= std::floor(growlPh);
                        onsetEnv *= onsetMul;
                        return radOut;
                    };

                    for (int i = 0; i < activeLen; ++i)
                    {
                        float wgSmp = 0.0f;
                        if (halfRate)
                        {
                            if (stepPh < 0.5f)
                            {
                                prevWg = currWg;
                                currWg = stepWaveguide();
                                wgSmp = 0.5f * (prevWg + currWg);
                                stepPh = 1.0f;
                            }
                            else
                            {
                                wgSmp = currWg;
                                stepPh = 0.0f;
                            }
                        }
                        else
                        {
                            wgSmp = stepWaveguide();
                        }

                        const float v3_1 = wgSmp - ic2_1;
                        const float v1_1 = a1_1 * ic1_1 + a1_2 * v3_1;
                        const float v2_1 = ic2_1 + a1_2 * ic1_1 + a1_3 * v3_1;
                        ic1_1 = 2.0f * v1_1 - ic1_1;
                        ic2_1 = 2.0f * v2_1 - ic2_1;

                        const float v3_2 = wgSmp - ic2_2;
                        const float v1_2 = a2_1 * ic1_2 + a2_2 * v3_2;
                        const float v2_2 = ic2_2 + a2_2 * ic1_2 + a2_3 * v3_2;
                        ic1_2 = 2.0f * v1_2 - ic1_2;
                        ic2_2 = 2.0f * v2_2 - ic2_2;

                        const float bodyMix = isViolin ? 0.52f : (isPluck ? 0.44f : 0.36f);
                        const float baseTone = wgSmp * (1.0f - 0.30f * bodyMix) + v1_1 * (bodyMix * 0.72f) + v1_2 * (bodyMix * 0.58f);
                        const float stOff = (v1_1 - v1_2) * 0.14f;
                        const float outL_s = padeTanh((baseTone + stOff) * (1.0f + screamAmt * 0.35f) * 1.18f) * (lvl * 0.86f);
                        const float outR_s = padeTanh((baseTone - stOff) * (1.0f + screamAmt * 0.35f) * 1.18f) * (lvl * 0.86f);

                        toFltL[i] = outL_s;
                        toFltR[i] = outR_s;
                        age += invSr;
                    }

                    if (!(ic2_1 > -1e4f && ic2_1 < 1e4f)) { ic1_1 = ic2_1 = ic1_2 = ic2_2 = 0.0f; }
                    if (!(dcY   > -1e4f && dcY   < 1e4f)) { dcX = dcY = boreLp = bellLp = apPrev = apState = 0.0f; }
                    v.vlWriteIdx   = wIdx;
                    v.dx7Phase[0]  = drvPh;  v.dx7Phase[1] = growlPh; v.dx7Phase[2] = boreLp;
                    v.dx7Phase[3]  = airLp;  v.dx7Phase[4] = dcX;     v.dx7Phase[5] = dcY;
                    v.vlJetState   = bellLp;
                    v.vlApPrev     = apPrev; v.vlApState = apState;   v.vlAirLpHi = airLpHi;
                    v.vlPrevSample = prevWg; v.vlCurrSample = currWg; v.vlStepPhase = stepPh;
                    v.laPcmAge     = age;
                    v.ssm2044[0] = ic1_1; v.ssm2044[1] = ic2_1; v.ssm2044[2] = ic1_2; v.ssm2044[3] = ic2_2;
                }
                if (anyBypass)
                {
                    std::fill(bypassL, bypassL + activeLen, 0.0f);
                    std::fill(bypassR, bypassR + activeLen, 0.0f);
                }
            }
            // === DEDICATED 1973 MOOG SYSTEM 55 MODULAR ENGINE (Model_Colossus55!) ===
            // Signal Chain: 921A Driver + 3x 921B PolyBLEP VCOs (Clamping Sync + VCO3 Audio-Rate FM)
            //            -> CP3A Discrete Transistor Mixer (Asymmetrical Even-Order Clipping + Zero DC)
            //            -> 2x-OS ZDF 904A (24dB Transistor Ladder LPF) + 904B (24dB HPF) + 904C Filter Coupler
            //            -> 902 VCA (911 EG1) -> Post-Voice Master 914 12-Band Fixed Filter Bank (125Hz..5.6kHz)!
            else if (s.synthModel == Model_Colossus55)
            {
                auto padeTanh = [](float x) noexcept -> float
                {
                    x = juce::jlimit(-2.85f, 2.85f, x);
                    const float x2 = x * x;
                    return x * (27.0f + x2) / (27.0f + 9.0f * x2);
                };
                auto polyBlep = [](float t, float dt) noexcept -> float
                {
                    if (t < dt) { float u = t / std::max(1e-6f, dt); return u + u - u * u - 1.0f; }
                    if (t > 1.0f - dt) { float u = (t - 1.0f) / std::max(1e-6f, dt); return u * u + u + u + 1.0f; }
                    return 0.0f;
                };

                const int   wfMode   = juce::jlimit(0, 3, s.oscAWt);
                const float pw       = juce::jlimit(0.08f, 0.92f, 0.12f + 0.76f * juce::jlimit(0.0f, 1.0f, s.oscAWtPos + mod[ModDst_OscAWtPos]));
                const float clampAmt = juce::jlimit(0.0f, 1.0f, s.oscAWarpAmt + mod[ModDst_OscAWarp]);
                const float det      = juce::jlimit(0.0f, 1.0f, s.oscADetune + mod[ModDst_OscADetune]) * 0.0085f;
                const float fmAmt    = juce::jlimit(0.0f, 1.0f, s.oscBWarpAmt + mod[ModDst_OscBWarp]);
                const float vco2Lvl  = s.oscBOn ? juce::jlimit(0.0f, 1.0f, s.oscBLevel) : 0.0f;
                const float vco3Lvl  = s.subOn  ? juce::jlimit(0.0f, 1.0f, s.subLevel)  : 0.0f;
                const float noiseLvl = s.noiseOn ? juce::jlimit(0.0f, 0.85f, s.noiseLevel) : 0.0f;
                const float cp3Drive = juce::jlimit(0.0f, 1.0f, s.fltDrive + mod[ModDst_FltDrive] * 0.4f);
                const float lvl      = s.oscALevel * 0.92f;

                const float invSr = 1.0f / sr;
                const float f0    = juce::jlimit(20.0f, 0.40f * sr, baseFreq * v.cachedPitchModA);
                const float vco2SemiR = (s.oscBSemi == 0) ? 1.0f : std::pow(2.0f, static_cast<float>(s.oscBSemi) / 12.0f);
                const float vco3OctR  = std::pow(2.0f, static_cast<float>(juce::jlimit(-2, 1, s.subOct)));

                const float f1 = f0 * (1.0f - det * 0.35f);
                const float f2 = f0 * vco2SemiR * (1.0f + det * 0.65f);
                const float f3 = f0 * vco3OctR * (1.0f - det * 0.25f);
                const float fSync = f1 * (1.0f + clampAmt * 2.35f);

                // Live 960 Sequential Controller Row-B Filter CV modulation when 960 Sequencer is running!
                const int seq960Step = arpEngine.getCurrentPlayStep();
                static constexpr float kSeq960RowB[8] = { 1.36f, 0.80f, 1.14f, 0.68f, 1.46f, 0.76f, 1.24f, 0.90f };
                const float seq960Cv = (seq960Step >= 0) ? kSeq960RowB[seq960Step & 7] : 1.0f;

                // 904A 24dB Ladder LPF & 904B 24dB HPF + 904C Coupler (0=904A LP, 1=Series BP, 2=Parallel Notch, 3=904B HP)
                const int   couplerMode = s.fltMode & 3;
                const float cut904A = juce::jlimit(28.0f, 18500.0f, s.fltCutoff * v.keytrackRatio * v.cachedCutoffModRatio * seq960Cv);
                const float cut904B = juce::jlimit(24.0f, 14000.0f, s.flt2Cutoff * v.cachedCutoff2ModRatio);
                const float res904A = juce::jlimit(0.0f, 0.94f, s.fltRes + mod[ModDst_FltRes] * 0.45f);
                const float kRes    = res904A * 3.86f;
                const float bassComp = 1.0f + kRes * (0.28f + 0.30f * s.fltFat);

                const float gABase = std::tan(3.14159265f * std::min(cut904A, 0.42f * sr) / (2.0f * sr));
                const float gB     = std::tan(3.14159265f * std::min(cut904B, 0.42f * sr) / (2.0f * sr));
                const float gbNorm = gB / (1.0f + gB);

                const float dcR = std::exp(-6.2831853f * 18.0f * invSr);
                const float fmPitchScale = fmAmt * (0.34f / (1.0f + f1 / (0.18f * sr)));
                const float noiseNorm = std::sqrt(sr * (1.0f / 48000.0f));
                const float noiseLpA = 1.0f - std::exp(-6.2831853f * 7500.0f * invSr);

                const auto& trig = FastTrigLUT::get();
                float ph1    = v.dx7Phase[0];
                float ph2    = v.dx7Phase[1];
                float ph3    = v.dx7Phase[2];
                float phSync = v.dx7Phase[3];
                float cp3X   = v.dx7Phase[4];
                float cp3Y   = v.dx7Phase[5];
                float nLp    = v.laRingDcL;
                float s0 = v.ssm2044[0], s1 = v.ssm2044[1], s2 = v.ssm2044[2], s3 = v.ssm2044[3];
                float h0 = v.ssm2044R[0], h1 = v.ssm2044R[1], h2 = v.ssm2044R[2], h3 = v.ssm2044R[3];
                float prevIn = v.ssmPrevIn;

                // Subtle stereo voice-card spread in Polyphonic Modular mode (dead-center punch in Mono!)
                const float panOff = (s.polyMode == 0) ? (v.vintagePitchSeed * 0.24f) : 0.0f;
                const float gPanL  = std::cos((0.5f + panOff) * 1.5707963f) * 1.41421356f;
                const float gPanR  = std::sin((0.5f + panOff) * 1.5707963f) * 1.41421356f;

                for (int i = 0; i < activeLen; ++i)
                {
                    // VCO 3 (921B #3) — Sub / Bass & Audio-Rate Modular FM Source!
                    const float dP3 = juce::jlimit(1e-5f, 0.44f, f3 * invSr);
                    float o3 = 0.0f;
                    if (wfMode == 0 || wfMode == 2)
                        o3 = (2.0f * ph3 - 1.0f) - polyBlep(ph3, dP3);
                    else if (wfMode == 1)
                    {
                        const float tri3 = 1.0f - 4.0f * std::abs(ph3 - 0.5f);
                        const float saw3 = (2.0f * ph3 - 1.0f) - polyBlep(ph3, dP3);
                        o3 = saw3 * 0.55f + tri3 * 0.45f;
                    }
                    else
                        o3 = trig.sin01(ph3);

                    // VCO 1 (921B #1) with VCO 3 Audio-Rate FM + 921A Clamping Sync!
                    const float dP1 = juce::jlimit(1e-5f, 0.44f, f1 * (1.0f + o3 * fmPitchScale) * invSr);
                    float o1 = 0.0f;
                    if (wfMode == 0 || wfMode == 1)
                        o1 = (2.0f * ph1 - 1.0f) - polyBlep(ph1, dP1);
                    else if (wfMode == 2)
                    {
                        float sq = (ph1 < pw) ? 1.0f : -1.0f;
                        sq += polyBlep(ph1, dP1);
                        float t2 = ph1 - pw; if (t2 < 0.0f) t2 += 1.0f;
                        sq -= polyBlep(t2, dP1);
                        o1 = sq - (2.0f * pw - 1.0f);
                    }
                    else
                        o1 = 1.0f - 4.0f * std::abs(ph1 - 0.5f);

                    if (clampAmt > 0.01f)
                    {
                        const float dPS = juce::jlimit(1e-5f, 0.44f, fSync * invSr);
                        const float win = std::sin(3.14159265f * ph1);
                        const float syncSaw = ((2.0f * phSync - 1.0f) - polyBlep(phSync, dPS)) * win;
                        o1 = o1 * (1.0f - 0.35f * clampAmt) + syncSaw * (0.58f * clampAmt);
                        phSync += dPS;
                        if (phSync >= 1.0f) phSync -= 1.0f;
                    }

                    // VCO 2 (921B #2) — Harmonic Companion / Detuned Stack!
                    const float dP2 = juce::jlimit(1e-5f, 0.44f, f2 * invSr);
                    float o2 = 0.0f;
                    if (wfMode == 0)
                        o2 = (2.0f * ph2 - 1.0f) - polyBlep(ph2, dP2);
                    else if (wfMode == 1)
                    {
                        float sq = (ph2 < pw) ? 1.0f : -1.0f;
                        sq += polyBlep(ph2, dP2);
                        float t2 = ph2 - pw; if (t2 < 0.0f) t2 += 1.0f;
                        sq -= polyBlep(t2, dP2);
                        o2 = sq - (2.0f * pw - 1.0f);
                    }
                    else if (wfMode == 2)
                        o2 = 1.0f - 4.0f * std::abs(ph2 - 0.5f);
                    else
                        o2 = trig.sin01(ph2);

                    float nSig = 0.0f;
                    if (noiseLvl > 0.002f)
                    {
                        v.rngState = v.rngState * 1664525u + 1013904223u;
                        const float wn = (static_cast<float>(v.rngState >> 9) * (1.0f / 4194304.0f) - 1.0f) * noiseNorm;
                        nLp += noiseLpA * (wn - nLp);
                        nSig = nLp * noiseLvl * 0.55f;
                    }

                    // CP3A Discrete 4-Transistor Mixer (iconic asymmetrical warm Moog clipping + DC blocker!)
                    const float rawMix = (o1 * 0.60f + o2 * (vco2Lvl * 0.52f) + o3 * (vco3Lvl * 0.50f) + nSig);
                    const float cp3G   = 1.0f + cp3Drive * 3.6f;
                    const float cp3In  = rawMix * cp3G + 0.14f * cp3Drive * (rawMix * rawMix * cp3G);
                    const float cp3Sat = padeTanh(cp3In) / (1.0f + cp3Drive * 1.12f);
                    const float cp3Dc  = cp3Sat - cp3X + dcR * cp3Y;
                    cp3X = cp3Sat;
                    cp3Y = cp3Dc;

                    // 2x-Oversampled ZDF 904A (24dB Ladder LPF) + 904B (24dB HPF) + 904C Filter Coupler!
                    const float gA = (fmAmt > 0.01f)
                        ? juce::jlimit(0.001f, 0.85f, gABase * (1.0f + fmAmt * 0.28f * o3))
                        : gABase;
                    const float gaNorm = gA / (1.0f + gA);

                    const float xOs[2] = { 0.5f * (prevIn + cp3Dc), cp3Dc };
                    prevIn = cp3Dc;
                    float yOut = 0.0f;
                    for (int os = 0; os < 2; ++os)
                    {
                        const float x = xOs[os];
                        float yLp = 0.0f;
                        if (couplerMode != 3)
                        {
                            const float fb = padeTanh(s3);
                            const float u  = padeTanh(x * bassComp - kRes * fb);
                            const float v0 = (u  - s0) * gaNorm; const float y0 = v0 + s0; s0 = y0 + v0;
                            const float v1 = (y0 - s1) * gaNorm; const float y1 = v1 + s1; s1 = y1 + v1;
                            const float v2 = (y1 - s2) * gaNorm; const float y2 = v2 + s2; s2 = y2 + v2;
                            const float v3 = (y2 - s3) * gaNorm; const float y3 = v3 + s3; s3 = y3 + v3;
                            yLp = y3;
                        }

                        float yHp = 0.0f;
                        if (couplerMode != 0)
                        {
                            const float hpIn = (couplerMode == 1) ? yLp : x; // Mode 1 = 904C Series BP (904A -> 904B)!
                            const float u0 = (hpIn - h0) * gbNorm; const float l0 = u0 + h0; h0 = l0 + u0; const float p0 = hpIn - l0;
                            const float u1 = (p0   - h1) * gbNorm; const float l1 = u1 + h1; h1 = l1 + u1; const float p1 = p0   - l1;
                            const float u2 = (p1   - h2) * gbNorm; const float l2 = u2 + h2; h2 = l2 + u2; const float p2 = p1   - l2;
                            const float u3 = (p2   - h3) * gbNorm; const float l3 = u3 + h3; h3 = l3 + u3; const float p3 = p2   - l3;
                            yHp = p3;
                        }

                        if (couplerMode == 0)      yOut += 0.5f * yLp;
                        else if (couplerMode == 1) yOut += 0.5f * (yHp * 1.18f);
                        else if (couplerMode == 2) yOut += 0.5f * (0.82f * (yLp + yHp));
                        else                       yOut += 0.5f * yHp;
                    }

                    const float voiceSmp = padeTanh(yOut * 1.10f) * lvl;
                    toFltL[i] = voiceSmp * gPanL;
                    toFltR[i] = voiceSmp * gPanR;

                    ph1 += dP1;
                    if (ph1 >= 1.0f) { ph1 -= 1.0f; if (clampAmt > 0.01f) phSync = ph1 * (1.0f + clampAmt * 2.35f) - std::floor(ph1 * (1.0f + clampAmt * 2.35f)); }
                    ph2 += dP2; if (ph2 >= 1.0f) ph2 -= 1.0f;
                    ph3 += dP3; if (ph3 >= 1.0f) ph3 -= 1.0f;
                }

                if (!(s3 > -1e4f && s3 < 1e4f)) { s0 = s1 = s2 = s3 = prevIn = 0.0f; }
                if (!(h3 > -1e4f && h3 < 1e4f)) { h0 = h1 = h2 = h3 = 0.0f; }
                if (!(cp3Y > -1e4f && cp3Y < 1e4f)) { cp3X = cp3Y = nLp = 0.0f; }
                v.dx7Phase[0] = ph1; v.dx7Phase[1] = ph2; v.dx7Phase[2] = ph3;
                v.dx7Phase[3] = phSync; v.dx7Phase[4] = cp3X; v.dx7Phase[5] = cp3Y;
                v.laRingDcL   = nLp;
                v.ssm2044[0]  = s0; v.ssm2044[1]  = s1; v.ssm2044[2]  = s2; v.ssm2044[3]  = s3;
                v.ssm2044R[0] = h0; v.ssm2044R[1] = h1; v.ssm2044R[2] = h2; v.ssm2044R[3] = h3;
                v.ssmPrevIn   = prevIn;
                if (anyBypass)
                {
                    std::fill(bypassL, bypassL + activeLen, 0.0f);
                    std::fill(bypassR, bypassR + activeLen, 0.0f);
                }
            }
            // === DEDICATED 1982 PPG WAVE 2.2 HYBRID DIGITAL WAVETABLE + ANALOG SSM2044 ENGINE (Model_Cobalt22!) ===
            // Dual 8-Bit 64-Wave Stepped/Smooth Wavetable Oscillators -> 8-Bit PPG Quantizer -> True Stereo 2x-OS SSM2044 24dB Analog LPF!
            else if (s.synthModel == Model_Cobalt22)
            {
                auto padeTanh = [](float x) noexcept -> float
                {
                    x = juce::jlimit(-2.85f, 2.85f, x);
                    const float x2 = x * x;
                    return x * (27.0f + x2) / (27.0f + 9.0f * x2);
                };

                const int   wtIdx       = juce::jlimit(0, 7, s.oscAWt);
                const float wavesEnvAmt = juce::jlimit(0.0f, 1.0f, s.oscAWarpAmt + mod[ModDst_OscAWarp]);
                const float lfoWtAmt    = juce::jlimit(0.0f, 1.0f, s.oscABlend);
                const float gritAmt     = juce::jlimit(0.0f, 1.0f, s.oscBWarpAmt + mod[ModDst_OscBWarp]);
                const float det         = juce::jlimit(0.0f, 1.0f, s.oscADetune + mod[ModDst_OscADetune]) * 0.0082f;
                const float oscBLvl     = s.oscBOn ? juce::jlimit(0.0f, 1.0f, s.oscBLevel) : 0.0f;
                const float subLvl      = s.subOn  ? juce::jlimit(0.0f, 0.85f, s.subLevel) : 0.0f;
                const float ssmDrive    = juce::jlimit(0.0f, 1.0f, s.fltDrive + mod[ModDst_FltDrive] * 0.35f);
                const float lvl         = s.oscALevel * 0.94f;

                const float invSr = 1.0f / sr;
                const float f0    = juce::jlimit(22.0f, 0.40f * sr, baseFreq * v.cachedPitchModA);
                const float oscBSemiR = (s.oscBSemi == 0) ? 1.0f : std::pow(2.0f, static_cast<float>(s.oscBSemi) / 12.0f);
                const float fA = f0 * (1.0f - det * 0.42f);
                const float fB = f0 * oscBSemiR * (1.0f + det * 0.58f);
                const float fSub = f0 * 0.5f;

                const auto& rom  = Cobalt22StaticRom::get();
                const auto& trig = FastTrigLUT::get();
                const int mipA = Cobalt22StaticRom::pickMip(fA, sr);
                const int mipB = Cobalt22StaticRom::pickMip(fB, sr);

                // Live PPG Wavetable Position Sweep (Base Pos + Waves Env [ENV2] + LFO1 + Velocity + ModWheel!)
                const float ppgLfoVal = trig.sin01(v.dx7Phase[4]);
                const float wtPos  = juce::jlimit(0.0f, 1.0f,
                    s.oscAWtPos + mod[ModDst_OscAWtPos]
                    + (envVal[1] - 0.12f) * wavesEnvAmt * 0.82f
                    + ppgLfoVal * lfoWtAmt * 0.34f
                    + (v.velocity - 0.5f) * 0.22f
                    + modWheelSmooth * 0.28f);

                // Authentic 1982 PPG Wave 2.2 Analog SSM2044 24dB/oct 4-Pole Lowpass Filter (2x-OS True Stereo ZDF!)
                const float cutHz = juce::jlimit(28.0f, 17800.0f, s.fltCutoff * v.keytrackRatio * v.cachedCutoffModRatio);
                const float res   = juce::jlimit(0.0f, 0.92f, s.fltRes + mod[ModDst_FltRes] * 0.45f);
                const float kRes  = res * 3.84f;
                const float bassComp = 1.0f + kRes * (0.26f + 0.32f * s.fltFat);
                const float g     = std::tan(3.14159265f * std::min(cutHz, 0.42f * sr) / (2.0f * sr));
                const float gNorm = g / (1.0f + g);

                // Sample-rate invariant 8-bit DAC staircase quantization depth (true 1982 PPG glassy digital sparkle!)
                const float qSteps = 160.0f - gritAmt * 116.0f; // 160 -> 44 levels (~5.5..7.5 effective bits)
                const float invQSteps = 1.0f / qSteps;
                const float qBlend = gritAmt * 0.56f;
                const float dLfo = juce::jlimit(0.05f, 14.0f, s.lfoRate[0]) * invSr;
                const float ssmG = 1.0f + ssmDrive * 1.45f;
                const float ssmInvG = 1.0f / (1.0f + ssmDrive * 0.72f);

                float phA  = v.dx7Phase[0];
                float phAb = v.dx7Phase[1];
                float phB  = v.dx7Phase[2];
                float phSub = v.dx7Phase[3];
                float lfoPh = v.dx7Phase[4];
                float s0L = v.ssm2044[0],  s1L = v.ssm2044[1],  s2L = v.ssm2044[2],  s3L = v.ssm2044[3];
                float s0R = v.ssm2044R[0], s1R = v.ssm2044R[1], s2R = v.ssm2044R[2], s3R = v.ssm2044R[3];
                float prevInL = v.ssmPrevIn, prevInR = v.ssmPrevInR;

                const float dPA  = juce::jlimit(1e-5f, 0.44f, fA * invSr);
                const float dPAb = juce::jlimit(1e-5f, 0.44f, fA * (1.0f + det * 0.72f) * invSr);
                const float dPB  = juce::jlimit(1e-5f, 0.44f, fB * invSr);
                const float dPSub = juce::jlimit(1e-5f, 0.44f, fSub * invSr);

                for (int i = 0; i < activeLen; ++i)
                {
                    const float wA1 = rom.sampleMorph(wtIdx, mipA, wtPos, phA, gritAmt);
                    const float wA2 = rom.sampleMorph(wtIdx, mipA, wtPos, phAb, gritAmt);
                    const float wB  = (oscBLvl > 0.004f)
                        ? rom.sampleMorph(wtIdx, mipB, juce::jlimit(0.0f, 1.0f, wtPos * 0.88f + 0.08f), phB, gritAmt) * oscBLvl
                        : 0.0f;
                    const float subS = (subLvl > 0.004f) ? (trig.sin01(phSub) * subLvl * 0.55f) : 0.0f;

                    float rawL = (wA1 * 0.66f + wA2 * 0.34f) * 0.72f + wB * 0.46f + subS;
                    float rawR = (wA2 * 0.66f + wA1 * 0.34f) * 0.72f + wB * 0.46f + subS;

                    // Authentic PPG 8-Bit Digital Quantization Sparkle (SR-invariant amplitude steps smoothed by analog SSM2044!)
                    if (qBlend > 0.005f)
                    {
                        const float qL = std::round(rawL * qSteps) * invQSteps;
                        const float qR = std::round(rawR * qSteps) * invQSteps;
                        rawL += qBlend * (qL - rawL);
                        rawR += qBlend * (qR - rawR);
                    }

                    // 2x-Oversampled True Stereo Analog SSM2044 24dB/oct Lowpass Filter!
                    const float xOsL[2] = { 0.5f * (prevInL + rawL), rawL };
                    const float xOsR[2] = { 0.5f * (prevInR + rawR), rawR };
                    prevInL = rawL;
                    prevInR = rawR;
                    float yL = 0.0f, yR = 0.0f;
                    for (int os = 0; os < 2; ++os)
                    {
                        const float fbL = padeTanh(s3L);
                        const float uL  = padeTanh(xOsL[os] * ssmG * bassComp - kRes * fbL);
                        const float v0L = (uL  - s0L) * gNorm; const float t0L = v0L + s0L; s0L = t0L + v0L;
                        const float v1L = (t0L - s1L) * gNorm; const float t1L = v1L + s1L; s1L = t1L + v1L;
                        const float v2L = (t1L - s2L) * gNorm; const float t2L = v2L + s2L; s2L = t2L + v2L;
                        const float v3L = (t2L - s3L) * gNorm; const float t3L = v3L + s3L; s3L = t3L + v3L;
                        yL += 0.5f * t3L;

                        const float fbR = padeTanh(s3R);
                        const float uR  = padeTanh(xOsR[os] * ssmG * bassComp - kRes * fbR);
                        const float v0R = (uR  - s0R) * gNorm; const float t0R = v0R + s0R; s0R = t0R + v0R;
                        const float v1R = (t0R - s1R) * gNorm; const float t1R = v1R + s1R; s1R = t1R + v1R;
                        const float v2R = (t1R - s2R) * gNorm; const float t2R = v2R + s2R; s2R = t2R + v2R;
                        const float v3R = (t2R - s3R) * gNorm; const float t3R = v3R + s3R; s3R = t3R + v3R;
                        yR += 0.5f * t3R;
                    }

                    toFltL[i] = yL * ssmInvG * lvl;
                    toFltR[i] = yR * ssmInvG * lvl;

                    phA   += dPA;   if (phA   >= 1.0f) phA   -= 1.0f;
                    phAb  += dPAb;  if (phAb  >= 1.0f) phAb  -= 1.0f;
                    phB   += dPB;   if (phB   >= 1.0f) phB   -= 1.0f;
                    phSub += dPSub; if (phSub >= 1.0f) phSub -= 1.0f;
                    lfoPh += dLfo;  if (lfoPh >= 1.0f) lfoPh -= 1.0f;
                }

                if (!(s3L > -1e4f && s3L < 1e4f)) { s0L = s1L = s2L = s3L = prevInL = 0.0f; }
                if (!(s3R > -1e4f && s3R < 1e4f)) { s0R = s1R = s2R = s3R = prevInR = 0.0f; }
                v.dx7Phase[0] = phA; v.dx7Phase[1] = phAb; v.dx7Phase[2] = phB;
                v.dx7Phase[3] = phSub; v.dx7Phase[4] = lfoPh;
                v.ssm2044[0]  = s0L; v.ssm2044[1]  = s1L; v.ssm2044[2]  = s2L; v.ssm2044[3]  = s3L;
                v.ssm2044R[0] = s0R; v.ssm2044R[1] = s1R; v.ssm2044R[2] = s2R; v.ssm2044R[3] = s3R;
                v.ssmPrevIn   = prevInL; v.ssmPrevInR = prevInR;
                if (anyBypass)
                {
                    std::fill(bypassL, bypassL + activeLen, 0.0f);
                    std::fill(bypassR, bypassR + activeLen, 0.0f);
                }
            }
            else
            {
            // 3. Render Oscillators B & A over the contiguous activeLen sub-block!
            if (s.oscBOn)
            {
                WavetableOscillator::Params pb;
                pb.engine     = s.oscBEngine;
                pb.wtIndex    = s.oscBWt;
                pb.wtPos      = juce::jlimit(0.0f, 1.0f, s.oscBWtPos + mod[ModDst_OscBWtPos]);
                pb.unison     = s.oscBUnison;
                pb.unisonMode = s.oscBUnisonMode;
                pb.detune     = juce::jlimit(0.0f, 1.0f, s.oscBDetune + mod[ModDst_OscBDetune]);
                pb.blend      = s.oscBBlend;
                pb.width      = s.oscBWidth;
                pb.warpMode   = s.oscBWarpMode;
                pb.warpAmt    = juce::jlimit(0.0f, 1.0f, s.oscBWarpAmt + mod[ModDst_OscBWarp]);
                pb.level      = juce::jlimit(0.0f, 1.0f, s.oscBLevel + mod[ModDst_OscBLevel]);
                pb.pan        = s.oscBPan;
                v.oscB.processBlock(wavetableBank, baseFreq * v.cachedPitchModB, sr, pb, bBufL, bBufR, activeLen, nullptr, &granB, &v.rngState);
                if (needFmBuf)
                    for (int i = 0; i < activeLen; ++i) fmMono[i] = 0.5f * (bBufL[i] + bBufR[i]);
            }

            // Authentic Balanced Ring Modulator on ARP 2600 (4014), ARP Odyssey Mk3 & Yamaha CS-80!
            const bool arp2600RingMod = ((s.synthModel == Model_Patchwerk2600 || s.synthModel == Model_NomadII || s.synthModel == Model_Solstice80)
                                         && s.oscAOn && s.oscBOn
                                         && s.oscAWarpMode == Warp_FM && s.oscAWarpAmt > 0.005f);
            const float oscAPhaseStart = v.oscA.getPrimaryPhase();
            if (s.oscAOn)
            {
                WavetableOscillator::Params pa;
                pa.engine     = s.oscAEngine;
                pa.wtIndex    = s.oscAWt;
                pa.wtPos      = juce::jlimit(0.0f, 1.0f, s.oscAWtPos + mod[ModDst_OscAWtPos]);
                pa.unison     = s.oscAUnison;
                pa.unisonMode = s.oscAUnisonMode;
                pa.detune     = juce::jlimit(0.0f, 1.0f, s.oscADetune + mod[ModDst_OscADetune]);
                pa.blend      = s.oscABlend;
                pa.width      = s.oscAWidth;
                pa.warpMode   = arp2600RingMod ? Warp_Off : s.oscAWarpMode;
                pa.warpAmt    = arp2600RingMod ? 0.0f : juce::jlimit(0.0f, 1.0f, s.oscAWarpAmt + mod[ModDst_OscAWarp]);
                pa.level      = juce::jlimit(0.0f, 1.0f, s.oscALevel + mod[ModDst_OscALevel]);
                pa.pan        = s.oscAPan;
                v.oscA.processBlock(wavetableBank, baseFreq * v.cachedPitchModA, sr, pa, aBufL, aBufR, activeLen,
                                    (needFmBuf && !arp2600RingMod) ? fmMono : nullptr, &granA, &v.rngState);
            }

            // 4. Route & Mix Sources (Osc A, Osc B, ARP 2600 Balanced Ring Modulator, Sub, Noise) into Filter & Bypass Buffers
            std::fill(toFltL, toFltL + activeLen, 0.0f);
            std::fill(toFltR, toFltR + activeLen, 0.0f);
            if (anyBypass)
            {
                std::fill(bypassL, bypassL + activeLen, 0.0f);
                std::fill(bypassR, bypassR + activeLen, 0.0f);
            }

            if (s.oscAOn)
            {
                float* dstL = routeA ? toFltL : bypassL;
                float* dstR = routeA ? toFltR : bypassR;
                for (int i = 0; i < activeLen; ++i) { dstL[i] += aBufL[i]; dstR[i] += aBufR[i]; }
            }
            if (s.oscBOn)
            {
                float* dstL = routeB ? toFltL : bypassL;
                float* dstR = routeB ? toFltR : bypassR;
                for (int i = 0; i < activeLen; ++i) { dstL[i] += bBufL[i]; dstR[i] += bBufR[i]; }
            }
            if (arp2600RingMod)
            {
                // Authentic ARP 2600 4014 Balanced Ring Modulator (VCO1 x VCO2) controlled by the faceplate RING MOD fader!
                // Compensate product level (RMS(A*B) ~ RMS(A)*RMS(B)) and duck dry carriers smoothly at high Ring Mod depth
                // so sweeping RING MOD 0->100% transforms the voice into iconic metallic ARP 2600 sidebands!
                const float rmRaw = juce::jlimit(0.0f, 1.0f, s.oscAWarpAmt + mod[ModDst_OscAWarp]);
                const float dryAtten = 1.0f - 0.52f * rmRaw;
                const float rmGain   = rmRaw * 3.4f / std::max(0.25f, std::sqrt(std::max(0.05f, s.oscALevel * s.oscBLevel)));
                float* dstL = routeA ? toFltL : bypassL;
                float* dstR = routeA ? toFltR : bypassR;
                for (int i = 0; i < activeLen; ++i)
                {
                    dstL[i] = dstL[i] * dryAtten + (aBufL[i] * bBufL[i]) * rmGain;
                    dstR[i] = dstR[i] * dryAtten + (aBufR[i] * bBufR[i]) * rmGain;
                }
            }
            if (s.subOn)
            {
                const float subGain = juce::jlimit(0.0f, 1.0f, s.subLevel + mod[ModDst_SubLevel]) * 0.55f;
                float* dstL = routeSub ? toFltL : bypassL;
                float* dstR = routeSub ? toFltR : bypassR;
                const bool useCmosDivider = ((s.synthModel == Model_Pulse101 || s.synthModel == Model_Aurelia106)
                                             && s.subShape == 3 && s.oscAOn && s.oscAEngine == Engine_Analog && s.oscAUnison == 1);
                if (useCmosDivider)
                {
                    // Authentic Roland SH-101 / Juno-106 Phase-Locked CMOS Flip-Flop Sub-Divider (zero phase drift!)
                    const float masterHz = juce::jlimit(18.0f, sr * 0.44f, baseFreq * v.cachedPitchModA);
                    const float dMaster  = masterHz / sr;
                    const bool pulse25   = (s.synthModel == Model_Pulse101 && s.subOct <= -2);
                    float mPh = oscAPhaseStart;
                    for (int i = 0; i < activeLen; ++i)
                    {
                        float subS = v.subNoise.processLockedCmosSub(mPh, masterHz, sr, s.subOct, pulse25) * subGain;
                        dstL[i] += subS;
                        dstR[i] += subS;
                        mPh += dMaster;
                        if (mPh >= 1.0f) mPh -= 1.0f;
                    }
                }
                else
                {
                    // Apply full sharedPitchMul (MPE bend, Mod Wheel vibrato, Vintage Drift & CS-80 aftertouch!) so Sub NEVER drifts out of tune!
                    const float subFreq = baseFreq * sharedPitchMul;
                    for (int i = 0; i < activeLen; ++i)
                    {
                        float subS = v.subNoise.processSub(subFreq, sr, s.subShape, s.subOct) * subGain;
                        dstL[i] += subS;
                        dstR[i] += subS;
                    }
                }
            }
            if (s.noiseOn)
            {
                const float nzGain = juce::jlimit(0.0f, 1.0f, s.noiseLevel + mod[ModDst_NoiseLevel]) * 0.22f;
                float* dstL = routeNoise ? toFltL : bypassL;
                float* dstR = routeNoise ? toFltR : bypassR;
                for (int i = 0; i < activeLen; ++i)
                {
                    float nzS = v.subNoise.processNoise(s.noiseType, s.noisePitch, sr, v.rngState) * nzGain;
                    dstL[i] += nzS;
                    dstR[i] += nzS;
                }
            }

            if (srcHeadroom < 0.9999f)
            {
                for (int i = 0; i < activeLen; ++i) { toFltL[i] *= srcHeadroom; toFltR[i] *= srcHeadroom; }
                if (anyBypass)
                    for (int i = 0; i < activeLen; ++i) { bypassL[i] *= srcHeadroom; bypassR[i] *= srcHeadroom; }
            }
            } // end else (!Model_Vektor7)

            // 5. Filter 1 & Optional Dual Filter 2 (Hexa 6, Page IIx, Linear 50, Meridian M1, Virtuoso VL1, Colossus 55 & Cobalt 2.2 run their own dedicated filters!)
            float* voiceSigL = toFltL;
            float* voiceSigR = toFltR;
            if (s.fltOn && s.synthModel != Model_Hexa6 && s.synthModel != Model_PageIIx && s.synthModel != Model_Linear50 && s.synthModel != Model_MeridianM1 && s.synthModel != Model_VirtuosoVL1 && s.synthModel != Model_Colossus55 && s.synthModel != Model_Cobalt22)
            {
                // Iconic TB-303 Velocity + ACCENT Knob Capacitor Bite on accented notes!
                const float accentKnob = juce::jlimit(0.0f, 1.0f, std::abs(s.modAmt[1]) * 1.4f);
                const float accent303 = (s.synthModel == Model_Acidline303 && v.velocity > 0.72f)
                    ? (((v.velocity - 0.72f) / 0.28f) * (0.35f + 0.65f * accentKnob)) : 0.0f;
                const float accentCutMul = 1.0f + accent303 * 0.55f * envVal[1];
                float cutoff = juce::jlimit(24.0f, 20000.0f, s.fltCutoff * v.keytrackRatio * v.cachedCutoffModRatio * accentCutMul);
                float res = juce::jlimit(0.0f, 0.90f, s.fltRes + mod[ModDst_FltRes] * 0.5f + modelProf.acidDiodeSquelch * 0.14f * s.fltRes + accent303 * 0.08f);
                // DX7 (flt_drive=Op6 Feedback) & Synclavier II (flt_drive=Console Air Sheen) handle drive internally — never double-distort in output filter!
                const bool digitalDriveInternal = (s.synthModel == Model_Vektor7 || s.synthModel == Model_ClavierII);
                float drv = digitalDriveInternal ? 0.0f : juce::jlimit(0.0f, 1.0f, s.fltDrive + modelProf.filterDriveBoost + mod[ModDst_FltDrive] * 0.4f + accent303 * 0.14f);
                float fat = juce::jlimit(0.0f, 1.0f, s.fltFat + modelProf.filterFatBoost);
                v.filter.processStereoBlock(toFltL, toFltR, fltOutL, fltOutR, activeLen, sr, s.fltMode, cutoff, res, drv, fat, s.fltMix, filterCircuit);
                voiceSigL = fltOutL;
                voiceSigR = fltOutR;
            }

            if (s.flt2On && s.synthModel != Model_Colossus55)
            {
                float cutoff2 = juce::jlimit(24.0f, 20000.0f, s.flt2Cutoff * v.cachedCutoff2ModRatio);
                // Viper 20 (Korg MS-20) runs BOTH HPF Peak & LPF Peak through true Korg-35 Sallen-Key diode-clipped loops!
                // Solstice 80 (CS-80) runs BOTH 12dB HPF & LPF through IG00156 silky OTA circuits!
                const int flt2Circuit = (s.synthModel == Model_Viper20 || s.synthModel == Model_Solstice80)
                    ? filterCircuit : Circuit_Standard;
                if (s.flt2Parallel)
                {
                    v.filter2.processStereoBlock(toFltL, toFltR, f2BufL, f2BufR, activeLen, sr, s.flt2Mode, cutoff2, s.flt2Res, s.flt2Drive, 0.0f, s.flt2Mix, flt2Circuit);
                    for (int i = 0; i < activeLen; ++i)
                    {
                        voiceSigL[i] = 0.5f * (voiceSigL[i] + f2BufL[i]);
                        voiceSigR[i] = 0.5f * (voiceSigR[i] + f2BufR[i]);
                    }
                }
                else
                {
                    v.filter2.processStereoBlock(voiceSigL, voiceSigR, f2BufL, f2BufR, activeLen, sr, s.flt2Mode, cutoff2, s.flt2Res, s.flt2Drive, 0.0f, s.flt2Mix, flt2Circuit);
                    voiceSigL = f2BufL;
                    voiceSigR = f2BufR;
                }
            }

            // 6. Voice-Card Pan, Velocity, Amp Envelope & Sum into Stereo Bus!
            // Authentic 8-Voice Oberheim OB-Xa deterministic voice-card pan trim map (vs simple L/R alternation!)
            static constexpr float kObXaVoiceCardPan[8] = { -0.75f, +0.62f, -0.35f, +0.80f, -0.58f, +0.28f, -0.82f, +0.48f };
            float voiceCardPan = 0.0f;
            if (s.synthModel == Model_TitanXa)
                voiceCardPan = kObXaVoiceCardPan[vIdx & 7u] * modelProf.voicePanSpread * 0.58f;
            else if (modelProf.voicePanSpread > 0.01f)
                voiceCardPan = ((((vIdx & 1u) == 0u) ? -1.0f : 1.0f) * modelProf.voicePanSpread * 0.42f);
            float panM = juce::jlimit(-1.0f, 1.0f, mod[ModDst_MasterPan] + voiceCardPan);
            const float velScale = (0.28f + 0.72f * v.velocity) * 0.45f;
            const float gainL = velScale * (1.0f - std::max(0.0f, panM));
            const float gainR = velScale * (1.0f + std::min(0.0f, panM));

            if (anyBypass)
            {
                for (int i = 0; i < activeLen; ++i)
                {
                    const float e = env0Buf[i];
                    chunkOutL[i] += (voiceSigL[i] + bypassL[i]) * (e * gainL);
                    chunkOutR[i] += (voiceSigR[i] + bypassR[i]) * (e * gainR);
                }
                const float eLast = env0Buf[activeLen - 1];
                v.lastOutL = (voiceSigL[activeLen - 1] + bypassL[activeLen - 1]) * (eLast * gainL);
                v.lastOutR = (voiceSigR[activeLen - 1] + bypassR[activeLen - 1]) * (eLast * gainR);
            }
            else
            {
                for (int i = 0; i < activeLen; ++i)
                {
                    const float e = env0Buf[i];
                    chunkOutL[i] += voiceSigL[i] * (e * gainL);
                    chunkOutR[i] += voiceSigR[i] * (e * gainR);
                }
                const float eLast = env0Buf[activeLen - 1];
                v.lastOutL = voiceSigL[activeLen - 1] * (eLast * gainL);
                v.lastOutR = voiceSigR[activeLen - 1] * (eLast * gainR);
            }
        }

        // Smooth SR-invariant 3 ms exponential decay of any stolen/retriggered voice tail (eliminates 100% of retrigger clicks!)
        if (std::abs(clickTailL) > 1e-6f || std::abs(clickTailR) > 1e-6f)
        {
            const float tailDecay = std::exp(-1.0f / std::max(1.0f, 0.003f * sr));
            for (int i = 0; i < n; ++i)
            {
                chunkOutL[i] += clickTailL;
                chunkOutR[i] += clickTailR;
                clickTailL *= tailDecay;
                clickTailR *= tailDecay;
            }
        }
        else
        {
            clickTailL = clickTailR = 0.0f;
        }

        samplePos = chunkEnd;
    }

    // Publish real-time modulation telemetry for animated UI knob rings!
    for (int d = 1; d < ModDst_Count; ++d)
        liveModTelemetry[static_cast<size_t>(d)].store(capturedMod ? lastVoiceMod[static_cast<size_t>(d)] : 0.0f, std::memory_order_relaxed);

    if (fxModSamples > 0)
    {
        float invN = 1.0f / static_cast<float>(fxModSamples);
        s.fx.reverbMix = juce::jlimit(0.0f, 1.0f, s.fx.reverbMix + fxReverbModAccum * invN);
        s.fx.delayMix  = juce::jlimit(0.0f, 1.0f, s.fx.delayMix  + fxDelayModAccum  * invN);
    }

    int activeCnt = chimeraActiveVoices;
    for (const auto& v : voices) if (v.active) ++activeCnt;

    // Auto-sleep FX Rack once voices are off and reverb/delay/shimmer tails have fully decayed (0% idle CPU, zero wake pops!)
    if (activeCnt > 0)
    {
        fxSilentSamples = 0;
        fxIsSleeping = false;
    }

    const bool hasTailFx = s.fx.delayOn || s.fx.reverbOn || s.fx.shimmerOn;
    const int sleepThresh = static_cast<int>(sr * (hasTailFx ? 3.5f : 0.65f));
    const bool fxAwake = (activeCnt > 0) || (fxSilentSamples < sleepThresh);
    float peak = 0.0f;

    if (fxAwake)
    {
        // Authentic Korg Polysix MN3004 3-Phase BBD Ensemble / Chorus / 6-Stage Analog Phaser (master post-voice stage!)
        if (s.synthModel == Model_Hexa6)
            polysixBbd.process(outL, outR, numSamples, sr, s.oscBWt, s.oscBWtPos, s.oscBBlend);
        // Authentic 1973 Moog 914 12-Band Fixed Filter Bank (125 Hz .. 5.6 kHz master modular resonance sculpture!)
        if (s.synthModel == Model_Colossus55)
            moog914Ffb.process(outL, outR, numSamples, sr, s.oscBWt, s.oscABlend, s.oscBWtPos);

        fxRack.process(buffer, s.fx);

        int wp = scopeWritePos.load(std::memory_order_relaxed);
        const bool recOn = recordingActive.load(std::memory_order_relaxed);
        int recPos = recWritePos.load(std::memory_order_relaxed);
        const float masterSmoothA = 1.0f - std::exp(-1.0f / std::max(1.0f, 0.004f * sr));
        for (int i = 0; i < numSamples; ++i)
        {
            masterGainSmooth += masterSmoothA * (s.masterGain - masterGainSmooth);
            outL[i] *= masterGainSmooth;
            outR[i] *= masterGainSmooth;
            scopeBufferL[static_cast<size_t>(wp)] = outL[i];
            scopeBufferR[static_cast<size_t>(wp)] = outR[i];
            wp = (wp + 1) & (kScopeSize - 1);
            peak = std::max(peak, std::max(std::abs(outL[i]), std::abs(outR[i])));
        }
        scopeWritePos.store(wp, std::memory_order_relaxed);

        if (recOn)
        {
            const juce::SpinLock::ScopedTryLockType recSl(recAudioLock);
            if (recSl.isLocked() && recordingActive.load(std::memory_order_acquire))
            {
                const int cap = static_cast<int>(std::min(recBufL.size(), recBufR.size()));
                for (int i = 0; i < numSamples && recPos < cap; ++i)
                {
                    recBufL[static_cast<size_t>(recPos)] = outL[i];
                    recBufR[static_cast<size_t>(recPos)] = outR[i];
                    ++recPos;
                }
                recWritePos.store(recPos, std::memory_order_relaxed);
                if (recPos >= cap)
                    recordingActive.store(false, std::memory_order_release);
            }
        }

        if (activeCnt == 0 && peak < 1e-5f)
            fxSilentSamples += numSamples;
        else
            fxSilentSamples = 0;
    }
    else if (!fxIsSleeping)
    {
        // Flush any residual sub-audible reverb/delay tails on sleep so next note NEVER wakes with a pop!
        fxRack.reset();
        fxIsSleeping = true;
    }

    float prevPeak = masterPeak.load(std::memory_order_relaxed);
    float newPeak = std::max(peak, prevPeak * 0.85f);
    if (newPeak < 1e-5f) newPeak = 0.0f;
    masterPeak.store(newPeak, std::memory_order_relaxed);
    activeVoiceCount.store(activeCnt, std::memory_order_relaxed);
}

void LarusSynthEngine::copyScopeData(std::array<float, kScopeSize>& dest) const noexcept
{
    int wp = scopeWritePos.load(std::memory_order_relaxed);
    for (int i = 0; i < kScopeSize; ++i)
    {
        size_t idx = static_cast<size_t>((wp + i) & (kScopeSize - 1));
        dest[static_cast<size_t>(i)] = 0.5f * (scopeBufferL[idx] + scopeBufferR[idx]);
    }
}

void LarusSynthEngine::copyScopeStereo(std::array<float, kScopeSize>& destL,
                                       std::array<float, kScopeSize>& destR) const noexcept
{
    int wp = scopeWritePos.load(std::memory_order_relaxed);
    for (int i = 0; i < kScopeSize; ++i)
    {
        size_t idx = static_cast<size_t>((wp + i) & (kScopeSize - 1));
        destL[static_cast<size_t>(i)] = scopeBufferL[idx];
        destR[static_cast<size_t>(i)] = scopeBufferR[idx];
    }
}

void LarusSynthEngine::startRecording()
{
    recordingActive.store(false, std::memory_order_release);
    const juce::SpinLock::ScopedLockType recSl(recAudioLock);
    recBufL.assign(static_cast<size_t>(kMaxRecSamples), 0.0f);
    recBufR.assign(static_cast<size_t>(kMaxRecSamples), 0.0f);
    recWritePos.store(0, std::memory_order_relaxed);
    recordingActive.store(true, std::memory_order_release);
}

juce::File LarusSynthEngine::stopRecordingAndExportWav()
{
    recordingActive.store(false, std::memory_order_release);

    std::vector<float> localL, localR;
    int n = 0;
    {
        const juce::SpinLock::ScopedLockType recSl(recAudioLock);
        n = juce::jlimit(0, static_cast<int>(std::min(recBufL.size(), recBufR.size())),
                         recWritePos.load(std::memory_order_acquire));
        if (n >= 64)
        {
            localL.assign(recBufL.begin(), recBufL.begin() + n);
            localR.assign(recBufR.begin(), recBufR.begin() + n);
        }
        // Release 3.07 MB recording buffer immediately back to the OS!
        std::vector<float>().swap(recBufL);
        std::vector<float>().swap(recBufR);
        recWritePos.store(0, std::memory_order_relaxed);
    }

    if (n < 64) return {};

    // Trim leading silence so dragged one-shots hit tight on the Ableton grid!
    int startIdx = 0;
    while (startIdx < n - 64 && std::abs(localL[static_cast<size_t>(startIdx)]) < 0.002f
                             && std::abs(localR[static_cast<size_t>(startIdx)]) < 0.002f)
        ++startIdx;

    int outLen = n - startIdx;
    if (outLen < 64) return {};

    auto outDir = juce::File::getSpecialLocation(juce::File::tempDirectory).getChildFile("LarusCaptures");
    outDir.createDirectory();
    auto wavFile = outDir.getChildFile("Larus_Bounce_" + juce::String(juce::Time::currentTimeMillis() % 100000) + ".wav");

    juce::WavAudioFormat wavFmt;
    if (auto stream = std::unique_ptr<juce::FileOutputStream>(wavFile.createOutputStream()))
    {
        stream->setPosition(0);
        stream->truncate();
        if (auto writer = std::unique_ptr<juce::AudioFormatWriter>(
                wavFmt.createWriterFor(stream.get(), sampleRate, 2, 24, {}, 0)))
        {
            stream.release(); // writer now owns stream
            juce::AudioBuffer<float> tmp(2, outLen);
            std::copy(localL.begin() + startIdx, localL.begin() + n, tmp.getWritePointer(0));
            std::copy(localR.begin() + startIdx, localR.begin() + n, tmp.getWritePointer(1));
            writer->writeFromAudioSampleBuffer(tmp, 0, outLen);
            writer->flush();

            const juce::SpinLock::ScopedLockType sl(recFileLock);
            lastRecordedWav = wavFile;
            return wavFile;
        }
    }
    return {};
}

} // namespace larus
