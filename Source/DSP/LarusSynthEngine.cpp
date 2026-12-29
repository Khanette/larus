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

// Pre-warmed process-wide Authentic Varispeed Cassette Tape ROM for Magne OM-1 (Onde Magnetique OM-1 Aluminum!)
// 8 Iconic Sound Tapes (01 Flute, 01 Male Vox, 02 Mello Strings, 03 Worn Tape, 04 Granular Piano,
// Shared Process-Wide Static Pre-Recorded Stereo Acoustic Sound Tape Bank for Magne OM-1!
// 8 authentic Onde Magnetique Sound Tapes (01 Flute, 01 Male Vox, 02 Mello Strings, 03 Worn Tape,
// 04 Granular Piano, 05 String 5ths, 08 Cristal Baschet, 09 Cello/Reed)
// True Stereo 65,536-sample (~2.75s @ C4 / ~5.5s @ C3) seamless integer-cycle loops (719 cycles):
// - Real multi-band acoustic body & vocal tract biquad formants (Flute pipe, 5-singer Choir F1/F2/F3,
//   4-violin Cremona wood body, Felt Piano stretched strings + granular cloud, Cristal Baschet glass rods!)
// - Baked stereo ribbon-mic wooden-studio early reflections (100% mono-compatible, zero comb artifacts!)
// - Half-rate band-limited Nyquist mipmaps + 4-pt Cubic Hermite varispeed readout (0 extra RAM per track!)
struct MagneOM1TapeRom
{
    enum { kTapes = 8, kLen = 65536, kMask = kLen - 1, kHalfLen = kLen / 2, kHalfMask = kHalfLen - 1, kCycles = 719 };
    std::vector<float> fullL, fullR;
    std::vector<float> warmL, warmR;

    MagneOM1TapeRom()
        : fullL(static_cast<size_t>(kTapes * kLen), 0.0f),
          fullR(static_cast<size_t>(kTapes * kLen), 0.0f),
          warmL(static_cast<size_t>(kTapes * kHalfLen), 0.0f),
          warmR(static_cast<size_t>(kTapes * kHalfLen), 0.0f)
    {
        const auto& trig = FastTrigLUT::get();
        constexpr float kTwoPi = 6.28318530718f;
        const float invLen = 1.0f / static_cast<float>(kLen);
        // Nominal sample rate of the 65,536-sample / 719-cycle loop at C4 (261.6256 Hz):
        constexpr float kRomSr = static_cast<float>(kLen) * 261.6256f / static_cast<float>(kCycles); // 23846.9 Hz

        struct PeakBiquad
        {
            float b0 = 1.0f, b1 = 0.0f, b2 = 0.0f, a1 = 0.0f, a2 = 0.0f;
            float z1 = 0.0f, z2 = 0.0f;
            void setPeak(float fc, float q, float gainDb)
            {
                const float A = std::pow(10.0f, gainDb / 40.0f);
                const float w0 = kTwoPi * juce::jlimit(40.0f, kRomSr * 0.44f, fc) / kRomSr;
                const float cw = std::cos(w0), sw = std::sin(w0);
                const float alpha = sw / (2.0f * std::max(0.3f, q));
                const float a0 = 1.0f + alpha / A;
                b0 = (1.0f + alpha * A) / a0;
                b1 = (-2.0f * cw) / a0;
                b2 = (1.0f - alpha * A) / a0;
                a1 = (-2.0f * cw) / a0;
                a2 = (1.0f - alpha / A) / a0;
                z1 = z2 = 0.0f;
            }
            void setBandpass(float fc, float q)
            {
                const float w0 = kTwoPi * juce::jlimit(40.0f, kRomSr * 0.44f, fc) / kRomSr;
                const float cw = std::cos(w0), sw = std::sin(w0);
                const float alpha = sw / (2.0f * std::max(0.3f, q));
                const float a0 = 1.0f + alpha;
                b0 = alpha / a0;
                b1 = 0.0f;
                b2 = -alpha / a0;
                a1 = (-2.0f * cw) / a0;
                a2 = (1.0f - alpha) / a0;
                z1 = z2 = 0.0f;
            }
            void setLowpass(float fc, float q)
            {
                const float w0 = kTwoPi * juce::jlimit(80.0f, kRomSr * 0.45f, fc) / kRomSr;
                const float cw = std::cos(w0), sw = std::sin(w0);
                const float alpha = sw / (2.0f * std::max(0.4f, q));
                const float a0 = 1.0f + alpha;
                b0 = (0.5f * (1.0f - cw)) / a0;
                b1 = (1.0f - cw) / a0;
                b2 = b0;
                a1 = (-2.0f * cw) / a0;
                a2 = (1.0f - alpha) / a0;
                z1 = z2 = 0.0f;
            }
            inline float tick(float x) noexcept
            {
                const float y = b0 * x + z1;
                z1 = b1 * x - a1 * y + z2;
                z2 = b2 * x - a2 * y;
                return y;
            }
        };

        std::vector<float> tmpL(static_cast<size_t>(kLen), 0.0f);
        std::vector<float> tmpR(static_cast<size_t>(kLen), 0.0f);

        // Exact integer cycle offsets across 65,536 samples (719 cycles = 2.75s):
        // +-1 cycle = +-2.4 cents, +-2 = +-4.8c, +-3 = +-7.2c, +-5 = +-12.0c -> 100% seamless zero-click loops!
        static constexpr float kEnsOff[5] = { 0.0f, -3.0f, +3.0f, -5.0f, +5.0f };
        static constexpr float kEnsPanL[5] = { 0.72f, 0.92f, 0.44f, 0.85f, 0.52f };
        static constexpr float kEnsPanR[5] = { 0.72f, 0.44f, 0.92f, 0.52f, 0.85f };

        for (int t = 0; t < kTapes; ++t)
        {
            float* dstFL = fullL.data() + static_cast<size_t>(t * kLen);
            float* dstFR = fullR.data() + static_cast<size_t>(t * kLen);
            float* dstWL = warmL.data() + static_cast<size_t>(t * kHalfLen);
            float* dstWR = warmR.data() + static_cast<size_t>(t * kHalfLen);
            uint32_t rng = 0x1979A1B3u + static_cast<uint32_t>(t) * 2654435761u;

            // Bandpass filters for focused acoustic air/breath/rosin/glass texture (NOT muddy broadband noise!)
            PeakBiquad airFlt1, airFlt2;
            if (t == 0)      { airFlt1.setBandpass(2350.0f, 3.2f); airFlt2.setBandpass(3850.0f, 2.8f); } // Wooden flute embouchure jet!
            else if (t == 1) { airFlt1.setBandpass(1100.0f, 2.4f); airFlt2.setBandpass(2550.0f, 3.5f); } // Choir glottal breath!
            else if (t == 2 || t == 5 || t == 7) { airFlt1.setBandpass(2100.0f, 2.2f); airFlt2.setBandpass(4200.0f, 2.6f); } // Bow rosin!
            else if (t == 6) { airFlt1.setBandpass(4400.0f, 3.8f); airFlt2.setBandpass(6800.0f, 3.2f); } // Wet-finger glass friction!
            else             { airFlt1.setBandpass(1800.0f, 1.8f); airFlt2.setBandpass(3400.0f, 2.2f); } // Tape oxide patina!

            // 1. Synthesize Rich Multi-Voice Acoustic Source Signal (20-24 harmonics + natural ensemble & breathing!)
            for (int i = 0; i < kLen; ++i)
            {
                const float u = static_cast<float>(i) * invLen; // 0..1 seamless loop coordinate
                rng = rng * 1664525u + 1013904223u;
                const float wn = (static_cast<float>(rng >> 8) * (1.0f / 8388608.0f)) - 1.0f;
                const float airTex = airFlt1.tick(wn) * 0.65f + airFlt2.tick(wn) * 0.35f;

                float sL = 0.0f, sR = 0.0f;

                if (t == 0) // 01 FLUTE: Warm wooden/silver concert flute with singing 2nd/3rd harmonics & embouchure air!
                {
                    // Gentle organic player vibrato (~4.7 Hz = 13 cycles/loop, subtle so A3 tuning stays < 3 cents!)
                    const float vibEnv = 0.65f + 0.35f * trig.sin01(2.0f * u + 0.15f);
                    const float vib = 0.014f * vibEnv * trig.sin01(13.0f * u) + 0.005f * trig.sin01(7.0f * u + 0.4f);
                    const float ph = static_cast<float>(kCycles) * u + vib;
                    static constexpr float kFluteH[14] = {
                        1.00f, 0.46f, 0.24f, 0.11f, 0.075f, 0.038f, 0.026f, 0.016f, 0.011f, 0.007f, 0.005f, 0.003f, 0.002f, 0.0015f
                    };
                    float tone = 0.0f;
                    for (int h = 0; h < 14; ++h)
                    {
                        const float hm = static_cast<float>(h + 1);
                        const float hMod = 1.0f + 0.10f * trig.sin01(static_cast<float>(2 + (h % 3)) * u + 0.23f * hm);
                        tone += kFluteH[h] * hMod * trig.sin01(hm * ph + 0.11f * hm);
                    }
                    // Organic player breath pressure envelope + realistic focused flute air-jet chiff!
                    const float breathSwell = 0.88f + 0.12f * trig.sin01(3.0f * u + 0.2f);
                    const float jetNoise = airTex * (0.145f + 0.055f * trig.sin01(13.0f * u + 0.25f));
                    sL = (tone * breathSwell + jetNoise);
                    sR = (tone * breathSwell + airTex * 0.125f);
                }
                else if (t == 1) // 01 MALE VOX: 5-Singer Haunting Mellotron Baritone/Tenor Choir!
                {
                    for (int v = 0; v < 5; ++v)
                    {
                        const float vibC = static_cast<float>(11 + v * 2);
                        const float vib = 0.026f * trig.sin01(vibC * u + 0.19f * static_cast<float>(v));
                        const float ph = (static_cast<float>(kCycles) + kEnsOff[v]) * u + vib + 0.17f * static_cast<float>(v);
                        // Warm glottal pulse train (rich odd+even harmonics rolloff ~1/h^0.75) -> vocal formants sculpt below!
                        float vSig = 0.0f;
                        for (int h = 1; h <= 22; ++h)
                        {
                            const float hf = static_cast<float>(h);
                            vSig += (1.0f / std::pow(hf, 0.72f)) * trig.sin01(hf * ph + 0.08f * hf * static_cast<float>(v + 1));
                        }
                        const float swell = 0.84f + 0.16f * trig.sin01(static_cast<float>(1 + (v % 3)) * u + 0.31f * static_cast<float>(v));
                        sL += vSig * swell * kEnsPanL[v] * 0.26f;
                        sR += vSig * swell * kEnsPanR[v] * 0.26f;
                    }
                    sL += airTex * 0.065f;
                    sR -= airTex * 0.055f;
                }
                else if (t == 2) // 02 MELLO STRINGS: 4-Violin Mellotron MkII Bowed Tape Strings!
                {
                    for (int v = 0; v < 4; ++v)
                    {
                        const float vibC = static_cast<float>(12 + v * 2);
                        const float vib = 0.022f * trig.sin01(vibC * u + 0.27f * static_cast<float>(v));
                        const float ph = (static_cast<float>(kCycles) + kEnsOff[v]) * u + vib + 0.23f * static_cast<float>(v);
                        // Authentic bowed-string Helmholtz sawtooth harmonics (24 partials)
                        float vSig = 0.0f;
                        for (int h = 1; h <= 24; ++h)
                        {
                            const float hf = static_cast<float>(h);
                            const float bowNode = 0.75f + 0.25f * std::cos(hf * 0.52f); // Real bow contact point comb!
                            vSig += (bowNode / std::pow(hf, 0.82f)) * trig.sin01(hf * ph + 0.13f * hf);
                        }
                        const float bowSw = 0.86f + 0.14f * trig.sin01(static_cast<float>(1 + v) * u + 0.41f * static_cast<float>(v));
                        sL += vSig * bowSw * kEnsPanL[v] * 0.30f;
                        sR += vSig * bowSw * kEnsPanR[v] * 0.30f;
                    }
                    sL += airTex * 0.075f;
                    sR += airTex * 0.065f;
                }
                else if (t == 3) // 03 WORN TAPE: Boards-of-Canada Aged Transistor Organ + Singing E-Bow Feedback!
                {
                    const float drift = 0.055f * trig.sin01(4.0f * u) + 0.022f * trig.sin01(9.0f * u + 0.3f);
                    const float ph1 = static_cast<float>(kCycles) * u + drift;
                    const float ph2 = static_cast<float>(kCycles + 2) * u - drift * 0.65f + 0.31f;
                    // Vintage transistor organ drawbars + singing harmonic e-bow feedback bloom!
                    static constexpr float kWornH[16] = {
                        1.00f, 0.74f, 0.58f, 0.44f, 0.22f, 0.34f, 0.14f, 0.24f, 0.10f, 0.14f, 0.07f, 0.09f, 0.05f, 0.06f, 0.03f, 0.04f
                    };
                    float wL = 0.0f, wR = 0.0f;
                    for (int h = 0; h < 16; ++h)
                    {
                        const float hm = static_cast<float>(h + 1);
                        const float fbBloom = (h == 1 || h == 2 || h == 4)
                            ? (0.72f + 0.48f * trig.sin01(static_cast<float>(1 + (h % 3)) * u + 0.33f * hm)) : 1.0f;
                        wL += kWornH[h] * fbBloom * (0.68f * trig.sin01(hm * ph1 + 0.17f * hm) + 0.32f * trig.sin01(hm * ph2));
                        wR += kWornH[h] * fbBloom * (0.36f * trig.sin01(hm * ph1 + 0.29f * hm) + 0.64f * trig.sin01(hm * ph2 + 0.09f * hm));
                    }
                    sL = std::tanh(wL * 0.78f + 0.09f * wL * wL) + airTex * 0.07f;
                    sR = std::tanh(wR * 0.78f + 0.09f * wR * wR) - airTex * 0.06f;
                }
                else if (t == 4) // 04 GRANULAR PIANO: Dreamy Felt Upright Piano Tape Cloud (4 overlapping micro-grains!)
                {
                    // Real felt upright piano stretched harmonics + 4 overlapping Hann-windowed granular clouds (root + soft octave/5th halo!)
                    float pL = 0.0f, pR = 0.0f;
                    for (int gIdx = 0; gIdx < 4; ++gIdx)
                    {
                        const float gu = std::fmod(u + 0.25f * static_cast<float>(gIdx), 1.0f);
                        const float win = 0.5f - 0.5f * std::cos(kTwoPi * gu); // Smooth seamless Hann cloud window!
                        const float detCyc = (gIdx == 1 ? 1.0f : (gIdx == 3 ? -1.0f : 0.0f));
                        float gSig = 0.0f;
                        for (int h = 1; h <= 14; ++h)
                        {
                            const float hf = static_cast<float>(h);
                            // Gentle piano string stiffness rolloff (warm felt hammers soften harmonics > 5)
                            const float felt = std::exp(-0.24f * (hf - 1.0f));
                            const float stretch = 1.0f + 0.00028f * hf * hf; // Authentic piano string inharmonicity!
                            // Use integer-cycle near-harmonic lock on base so loop wrap is seamless
                            const float cyc = std::round((static_cast<float>(kCycles) + detCyc) * hf * stretch);
                            gSig += felt * trig.sin01(cyc * u + 0.17f * hf + 0.31f * static_cast<float>(gIdx));
                        }
                        // Subtle dreaming +12st octave shimmer grain on alternating clouds
                        const float octShimmer = 0.18f * trig.sin01(static_cast<float>(kCycles * 2) * u + 0.42f * static_cast<float>(gIdx))
                                               + 0.09f * trig.sin01(1079.0f * u + 0.11f * static_cast<float>(gIdx));
                        const float panL = (gIdx & 1) ? 0.38f : 0.86f;
                        const float panR = (gIdx & 1) ? 0.86f : 0.38f;
                        const float layer = (gSig + octShimmer) * win * 0.55f;
                        pL += layer * panL;
                        pR += layer * panR;
                    }
                    sL = pL + airTex * 0.032f;
                    sR = pR + airTex * 0.032f;
                }
                else if (t == 5) // 05 STRING 5THS: Lush Cinematic Orchestral Cello Root + Viola Pure 3:2 Fifth!
                {
                    for (int v = 0; v < 3; ++v)
                    {
                        const float vib = 0.020f * trig.sin01(static_cast<float>(10 + v * 3) * u + 0.21f * static_cast<float>(v));
                        const float phRoot  = (static_cast<float>(kCycles) + kEnsOff[v]) * u + vib;
                        const float phFifth = (1079.0f + kEnsOff[v + 1]) * u - vib * 1.1f + 0.17f; // 1079/719 = 1.5007 (+0.8c warm fifth!)
                        float rSig = 0.0f, fSig = 0.0f;
                        for (int h = 1; h <= 16; ++h)
                        {
                            const float hf = static_cast<float>(h);
                            const float a = 1.0f / std::pow(hf, 0.88f);
                            rSig += a * trig.sin01(hf * phRoot + 0.09f * hf);
                            if (h <= 12)
                                fSig += (a * 0.72f) * trig.sin01(hf * phFifth + 0.13f * hf);
                        }
                        sL += (rSig * kEnsPanL[v] + fSig * kEnsPanR[v + 1]) * 0.28f;
                        sR += (rSig * kEnsPanR[v] + fSig * kEnsPanL[v + 1]) * 0.28f;
                    }
                    sL += airTex * 0.055f;
                    sR += airTex * 0.055f;
                }
                else if (t == 6) // 08 CRISTAL BASCHET: Bowed Wet-Finger Glass Rods & Tibetan Singing Bowl!
                {
                    // Spinning stereo beating between fiberglass diffuser cone & resonant steel whiskers!
                    const float spinL = 0.72f + 0.28f * trig.sin01(3.0f * u);
                    const float spinR = 0.72f + 0.28f * trig.sin01(3.0f * u + 0.33f);
                    const float ph1 = static_cast<float>(kCycles) * u;
                    const float ph2 = static_cast<float>(kCycles + 1) * u + 0.27f;
                    // Pure glass fundamental + octave + iconic bowed-rod/bowl shimmer partials (exact integer cycles near 2.756x & 5.404x!)
                    const float fund  = 0.82f * trig.sin01(ph1) + 0.24f * trig.sin01(ph2);
                    const float p2    = 0.44f * trig.sin01(2.0f * ph1 + 0.15f) * (0.75f + 0.25f * trig.sin01(4.0f * u));
                    const float p276  = 0.34f * trig.sin01(1982.0f * u + 0.31f) * (0.65f + 0.35f * trig.sin01(5.0f * u + 0.2f)); // 2.756x glass mode!
                    const float p3    = 0.26f * trig.sin01(3.0f * ph1 + 0.42f);
                    const float p540  = 0.20f * trig.sin01(3885.0f * u + 0.19f) * (0.55f + 0.45f * trig.sin01(7.0f * u + 0.5f)); // 5.403x glass shimmer!
                    const float p7    = 0.11f * trig.sin01(7.0f * ph1 + 0.11f);
                    sL = fund * spinL + p2 + p276 * spinR + p3 * 0.85f + p540 * spinL + p7 + airTex * 0.095f;
                    sR = fund * spinR + p2 * 0.92f + p276 * spinL + p3 + p540 * spinR - p7 + airTex * 0.085f;
                }
                else // 09 CELLO / REED: Expressive Solo Wooden Bowed Cello & Warm Chalumeau Clarinet!
                {
                    const float vib = 0.024f * (0.6f + 0.4f * trig.sin01(2.0f * u)) * trig.sin01(14.0f * u);
                    const float ph  = static_cast<float>(kCycles) * u + vib;
                    const float phS = static_cast<float>(kCycles + 1) * u - vib * 0.5f + 0.19f;
                    float cL = 0.0f, cR = 0.0f;
                    for (int h = 1; h <= 20; ++h)
                    {
                        const float hf = static_cast<float>(h);
                        // Woody odd-rich cello + clarinet hollow warmth
                        const float oddBoost = (h & 1) ? 1.18f : 0.68f;
                        const float a = oddBoost / std::pow(hf, 0.82f);
                        cL += a * (0.76f * trig.sin01(hf * ph + 0.14f * hf) + 0.24f * trig.sin01(hf * phS));
                        cR += a * (0.52f * trig.sin01(hf * ph + 0.24f * hf) + 0.48f * trig.sin01(hf * phS + 0.07f * hf));
                    }
                    sL = cL + airTex * 0.075f;
                    sR = cR + airTex * 0.065f;
                }

                tmpL[static_cast<size_t>(i)] = sL;
                tmpR[static_cast<size_t>(i)] = sR;
            }

            // 2. Sculpt Through Authentic Per-Instrument Acoustic Body / Vocal Tract Formant Filter Banks!
            // Run 4096-sample seamless pre-roll before writing dstFL/dstFR so IIR filter tail wraps with ZERO seam click!
            PeakBiquad f1L, f2L, f3L, f4L, lpL;
            PeakBiquad f1R, f2R, f3R, f4R, lpR;
            auto cfgBody = [&](PeakBiquad& b1, PeakBiquad& b2, PeakBiquad& b3, PeakBiquad& b4, PeakBiquad& blp)
            {
                if (t == 0) // Wooden Flute Pipe Resonance
                {
                    b1.setPeak(340.0f, 1.4f, +3.0f);  b2.setPeak(680.0f, 2.2f, +4.5f);
                    b3.setPeak(1650.0f, 2.4f, +3.5f); b4.setPeak(2800.0f, 2.0f, +2.0f);
                    blp.setLowpass(6400.0f, 0.72f);
                }
                else if (t == 1) // 3-Formant Parallel-Style Male Baritone Choir Vocal Tract (Oooh-Aaah!)
                {
                    b1.setPeak(480.0f, 4.2f, +10.5f); b2.setPeak(960.0f, 5.2f, +8.5f);
                    b3.setPeak(1580.0f, 2.6f, -6.5f); b4.setPeak(2480.0f, 6.0f, +7.5f);
                    blp.setLowpass(4600.0f, 0.75f);
                }
                else if (t == 2) // Cremona 3-Violin Wooden Body Formants!
                {
                    b1.setPeak(275.0f, 2.8f, +5.5f);  b2.setPeak(495.0f, 3.2f, +6.0f);
                    b3.setPeak(1050.0f, 2.6f, +4.5f); b4.setPeak(2550.0f, 3.6f, +5.0f);
                    blp.setLowpass(5800.0f, 0.72f);
                }
                else if (t == 3) // Warm Vintage Cassette Organ / Tube Feedback Mid-Presence
                {
                    b1.setPeak(190.0f, 1.5f, +4.0f);  b2.setPeak(620.0f, 2.0f, +3.5f);
                    b3.setPeak(1450.0f, 2.2f, +2.5f); b4.setPeak(3200.0f, 2.0f, -3.5f);
                    blp.setLowpass(4400.0f, 0.70f);
                }
                else if (t == 4) // Spruce Upright Felt Piano Soundboard Resonance!
                {
                    b1.setPeak(220.0f, 2.0f, +5.5f);  b2.setPeak(540.0f, 2.4f, +4.0f);
                    b3.setPeak(1250.0f, 2.2f, +2.5f); b4.setPeak(3400.0f, 1.8f, -2.5f);
                    blp.setLowpass(5600.0f, 0.70f);
                }
                else if (t == 5) // Deep Orchestral Cello + Viola Body Resonance
                {
                    b1.setPeak(185.0f, 2.4f, +5.5f);  b2.setPeak(420.0f, 2.8f, +5.0f);
                    b3.setPeak(980.0f, 2.6f, +3.5f);  b4.setPeak(2200.0f, 3.2f, +4.0f);
                    blp.setLowpass(5400.0f, 0.72f);
                }
                else if (t == 6) // Cristal Baschet Glass & Fiberglass Conical Diffuser Resonance!
                {
                    b1.setPeak(420.0f, 1.8f, +2.0f);  b2.setPeak(1280.0f, 2.6f, +4.5f);
                    b3.setPeak(2950.0f, 3.2f, +5.5f); b4.setPeak(5200.0f, 2.5f, +3.5f);
                    blp.setLowpass(9200.0f, 0.74f);
                }
                else // Solo Wooden Cello Belly & Clarinet Bore Resonance
                {
                    b1.setPeak(165.0f, 2.6f, +6.0f);  b2.setPeak(360.0f, 3.0f, +5.5f);
                    b3.setPeak(820.0f, 2.8f, +4.0f);  b4.setPeak(1950.0f, 3.4f, +4.5f);
                    blp.setLowpass(5200.0f, 0.72f);
                }
            };
            cfgBody(f1L, f2L, f3L, f4L, lpL);
            cfgBody(f1R, f2R, f3R, f4R, lpR);

            // 4096-sample seamless pre-roll through body formant filter bank
            for (int p = kLen - 4096; p < kLen; ++p)
            {
                const float xL = tmpL[static_cast<size_t>(p)];
                const float xR = tmpR[static_cast<size_t>(p)];
                (void) lpL.tick(f4L.tick(f3L.tick(f2L.tick(f1L.tick(xL)))));
                (void) lpR.tick(f4R.tick(f3R.tick(f2R.tick(f1R.tick(xR)))));
            }
            for (int i = 0; i < kLen; ++i)
            {
                dstFL[i] = lpL.tick(f4L.tick(f3L.tick(f2L.tick(f1L.tick(tmpL[static_cast<size_t>(i)])))));
                dstFR[i] = lpR.tick(f4R.tick(f3R.tick(f2R.tick(f1R.tick(tmpR[static_cast<size_t>(i)])))));
            }

            // 3. Bake Authentic Vintage Ribbon-Mic Wooden Room Early Reflections (+ Magnetic Print-Through on Tape 03!)
            // Modulo-wrapped across kLen -> 100% seamless loop, lush stereo air, ZERO comb-filter hollowing!
            std::copy(dstFL, dstFL + kLen, tmpL.begin());
            std::copy(dstFR, dstFR + kLen, tmpR.begin());
            const float roomAmt = (t == 4 || t == 6) ? 0.24f : ((t == 1 || t == 2 || t == 5) ? 0.20f : 0.16f);
            const float printAmt = (t == 3) ? 0.11f : 0.0f; // Real cassette magnetic print-through pre/post ghost!
            float pk = 0.001f;
            double sumL = 0.0, sumR = 0.0;
            for (int i = 0; i < kLen; ++i)
            {
                // Prime-spaced wooden studio room early reflections (~13ms, 21ms, 34ms, 53ms @ 23.8 kHz)
                const float erL = tmpR[(i - 317) & kMask] * 0.42f - tmpL[(i - 521) & kMask] * 0.30f
                                + tmpR[(i - 829) & kMask] * 0.22f + tmpL[(i - 1277) & kMask] * 0.16f;
                const float erR = tmpL[(i - 353) & kMask] * 0.42f - tmpR[(i - 569) & kMask] * 0.30f
                                + tmpL[(i - 877) & kMask] * 0.22f + tmpR[(i - 1321) & kMask] * 0.16f;
                float outL = tmpL[static_cast<size_t>(i)] + erL * roomAmt;
                float outR = tmpR[static_cast<size_t>(i)] + erR * roomAmt;
                if (printAmt > 0.0f)
                {
                    outL += (tmpL[(i + 2600) & kMask] * 0.45f + tmpR[(i - 2600) & kMask] * 0.55f) * printAmt;
                    outR += (tmpR[(i + 2600) & kMask] * 0.45f + tmpL[(i - 2600) & kMask] * 0.55f) * printAmt;
                }
                dstFL[i] = outL;
                dstFR[i] = outR;
                sumL += outL; sumR += outR;
                pk = std::max(pk, std::max(std::abs(outL), std::abs(outR)));
            }
            const float meanL = static_cast<float>(sumL * invLen);
            const float meanR = static_cast<float>(sumR * invLen);
            const float normScale = 0.88f / pk;
            for (int i = 0; i < kLen; ++i)
            {
                dstFL[i] = (dstFL[i] - meanL) * normScale;
                dstFR[i] = (dstFR[i] - meanR) * normScale;
            }

            // 4. Build Band-Limited Half-Rate Stereo Nyquist Mipmap (warmL/warmR) via 2-pass zero-phase binomial filter!
            for (int i = 0; i < kHalfLen; ++i)
            {
                const int j = i * 2;
                dstWL[i] = 0.125f * dstFL[(j - 2) & kMask] + 0.25f * dstFL[(j - 1) & kMask] + 0.25f * dstFL[j]
                         + 0.25f  * dstFL[(j + 1) & kMask] + 0.125f * dstFL[(j + 2) & kMask];
                dstWR[i] = 0.125f * dstFR[(j - 2) & kMask] + 0.25f * dstFR[(j - 1) & kMask] + 0.25f * dstFR[j]
                         + 0.25f  * dstFR[(j + 1) & kMask] + 0.125f * dstFR[(j + 2) & kMask];
            }
        }
    }

    static const MagneOM1TapeRom& get() { static const MagneOM1TapeRom rom; return rom; }

    // True-Stereo 4-point Cubic Hermite varispeed tape head readout with smooth Nyquist mipmap crossfade!
    inline void sampleVarispeedStereo(int tapeIdx, float posSamples, float hiMipBlend,
                                      float& outL, float& outR) const noexcept
    {
        const int t = juce::jlimit(0, kTapes - 1, tapeIdx);
        auto readHermite = [](const float* buf, float pos, int mask) noexcept -> float
        {
            const int i0 = static_cast<int>(pos) & mask;
            const float fr = pos - std::floor(pos);
            const float ym1 = buf[(i0 - 1) & mask];
            const float y0  = buf[i0];
            const float y1  = buf[(i0 + 1) & mask];
            const float y2  = buf[(i0 + 2) & mask];
            const float c0 = y0;
            const float c1 = 0.5f * (y1 - ym1);
            const float c2 = ym1 - 2.5f * y0 + 2.0f * y1 - 0.5f * y2;
            const float c3 = 0.5f * (y2 - ym1) + 1.5f * (y0 - y1);
            return ((c3 * fr + c2) * fr + c1) * fr + c0;
        };

        const float* pFL = fullL.data() + static_cast<size_t>(t * kLen);
        const float* pFR = fullR.data() + static_cast<size_t>(t * kLen);
        if (hiMipBlend <= 0.002f)
        {
            outL = readHermite(pFL, posSamples, kMask);
            outR = readHermite(pFR, posSamples, kMask);
            return;
        }
        const float* pWL = warmL.data() + static_cast<size_t>(t * kHalfLen);
        const float* pWR = warmR.data() + static_cast<size_t>(t * kHalfLen);
        const float halfPos = posSamples * 0.5f;
        if (hiMipBlend >= 0.998f)
        {
            outL = readHermite(pWL, halfPos, kHalfMask);
            outR = readHermite(pWR, halfPos, kHalfMask);
            return;
        }
        const float fL = readHermite(pFL, posSamples, kMask);
        const float fR = readHermite(pFR, posSamples, kMask);
        const float wL = readHermite(pWL, halfPos, kHalfMask);
        const float wR = readHermite(pWR, halfPos, kHalfMask);
        outL = fL + hiMipBlend * (wL - fL);
        outR = fR + hiMipBlend * (wR - fR);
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
    (void) MagneOM1TapeRom::get();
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
        v.clavWriteIdx = 0;
        v.clavStepPhase = v.clavPrevSample = v.clavCurrSample = 0.0f;
        v.clavLpV = v.clavLpH = v.clavLpV2 = v.clavLpH2 = 0.0f;
        v.clavApVx1 = v.clavApVy1 = v.clavApVx2 = v.clavApVy2 = 0.0f;
        v.clavApHx1 = v.clavApHy1 = v.clavApHx2 = v.clavApHy2 = 0.0f;
        v.clavPrevFlux1 = v.clavPrevFlux2 = 0.0f;
        v.clavContactSec = 0.0f; v.clavContactDur = 0.0016f; v.clavContactAmp = 0.0f;
        v.clavDcPrev = v.clavDcOut = v.clavCoilIc1 = v.clavCoilIc2 = 0.0f;
        v.clavAnvil1 = v.clavAnvil2 = v.clavThump1 = v.clavThump2 = 0.0f;
        v.clavTensionEnv = v.clavReleaseGlide = 0.0f;
        v.clavKeyOffEnv = v.clavKeyOffAmp = v.clavKeyOffWgPulse = v.clavStringEnergy = v.clavStrikeVar = 0.0f;
        v.clavWasHeld = false;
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
    aftertouch = 0.0f;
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
    clavD6Preamp.reset();
    moog905Spring.reset();
    chimeraVocal.reset();
    scopeBufferL.fill(0.0f);
    scopeBufferR.fill(0.0f);
    masterPeak.store(0.0f, std::memory_order_relaxed);
    activeVoiceCount.store(0, std::memory_order_relaxed);
    om1MotorSpeed.store(0.0f, std::memory_order_relaxed);
    om1AudioEnv.store(0.0f, std::memory_order_relaxed);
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
        v.clavWriteIdx = 0;
        v.clavStepPhase = v.clavPrevSample = v.clavCurrSample = 0.0f;
        v.clavLpV = v.clavLpH = v.clavLpV2 = v.clavLpH2 = 0.0f;
        v.clavApVx1 = v.clavApVy1 = v.clavApVx2 = v.clavApVy2 = 0.0f;
        v.clavApHx1 = v.clavApHy1 = v.clavApHx2 = v.clavApHy2 = 0.0f;
        v.clavPrevFlux1 = v.clavPrevFlux2 = 0.0f;
        v.clavContactSec = 0.0f; v.clavContactDur = 0.0016f; v.clavContactAmp = 0.0f;
        v.clavDcPrev = v.clavDcOut = v.clavCoilIc1 = v.clavCoilIc2 = 0.0f;
        v.clavAnvil1 = v.clavAnvil2 = v.clavThump1 = v.clavThump2 = 0.0f;
        v.clavTensionEnv = v.clavReleaseGlide = 0.0f;
        v.clavKeyOffEnv = v.clavKeyOffAmp = v.clavKeyOffWgPulse = v.clavStringEnergy = v.clavStrikeVar = 0.0f;
        v.clavWasHeld = true;
        v.smoothCtrlA = v.smoothCtrlB = -1.0f;
        v.smoothCtrlC = v.smoothCtrlD = 0.0f;
        if (s.synthModel == Model_Clav)
        {
            // 1971 Hohner Clavinet D6 Gabrielli/Valimaki Rubber-Tangent-on-Anvil Velocity-Pulse + Hertzian Contact Excitation!
            v.oscA.clearDelayLine();
            v.oscB.clearDelayLine();
            v.rngState = v.rngState * 1664525u + 1013904223u;
            const float rrA = (static_cast<float>(v.rngState & 0xFFFFu) / 32768.0f) - 1.0f;
            v.clavStrikeVar = rrA;

            // Internal SR-invariant waveguide rate (<= 84 kHz so F1=43.65 Hz + Key-Off pitch-drop fits inside ksBuffer[2048]!)
            const float wgSr = (sampleRate > 84000.0) ? static_cast<float>(sampleRate * 0.5) : static_cast<float>(sampleRate);
            const float fInit = juce::jlimit(36.0f, 3200.0f, freqA);
            const int dInt = juce::jlimit(14, WavetableOscillator::kMaxKsDelay - 8, static_cast<int>(std::round(wgSr / fInit)));
            const float tangentHard = juce::jlimit(0.0f, 1.0f, s.oscAWtPos);
            const float vLin = juce::jlimit(0.08f, 1.0f, vel);
            const float vBright = std::pow(vLin, 1.32f) * (0.48f + 0.52f * tangentHard);
            const float woundMix = juce::jlimit(0.0f, 1.0f, (54.0f - static_cast<float>(v.midiNote)) / 14.0f);
            const float velDyn = 0.10f + 0.90f * std::pow(vLin, 1.25f);

            // Geometric Tension Modulation initial transient (Tolonen-Valimaki: hard funk slaps pull string sharp!)
            v.clavTensionEnv = vLin * vLin * (0.55f + 0.45f * tangentHard);

            // Arm real time-domain Hertzian rubber-tangent contact + micro-bounce ("chatter") force injector!
            // Shorter contact time on hard funk slaps & hard rubber tips -> snappier woody bark!
            v.clavContactSec = 0.0f;
            v.clavContactDur = juce::jlimit(0.00075f, 0.00240f, 0.00215f - 0.00105f * vBright - 0.00025f * (1.0f - woundMix));
            v.clavContactAmp = velDyn * (0.38f + 0.34f * tangentHard);

            // Pre-seed 58% of the initial struck-string velocity pulse for zero-latency funk punch,
            // while the live Hertzian contact + micro-bounce delivers the remaining 42% colliding with bridge reflections!
            const float sCenter = static_cast<float>(dInt) * (0.132f + 0.014f * rrA);
            const float pWidth  = std::max(2.2f, static_cast<float>(dInt) * (0.145f - 0.082f * vBright));
            const int   sIdx    = std::max(2, static_cast<int>(sCenter));
            float meanV = 0.0f, meanH = 0.0f;
            float smoothV = 0.0f, smoothH = 0.0f;
            const float excLpA = juce::jlimit(0.22f, 0.96f, 0.28f + 0.68f * vBright);
            float* __restrict bufVInit = v.oscA.getDelayLinePtr();
            float* __restrict bufHInit = v.oscB.getDelayLinePtr();
            if (bufVInit != nullptr && bufHInit != nullptr)
            {
                for (int k = 0; k < dInt; ++k)
                {
                    const float dist = std::abs(static_cast<float>(k) - sCenter);
                    const float rcPulse = (dist < pWidth)
                        ? (0.5f * (1.0f + std::cos(3.14159265f * dist / pWidth)))
                        : 0.0f;
                    const float tri = (k < sIdx)
                        ? (static_cast<float>(k) / static_cast<float>(sIdx))
                        : (static_cast<float>(dInt - k) / static_cast<float>(std::max(1, dInt - sIdx)));
                    const float baseShape = (rcPulse * 1.45f - 0.28f) * 0.68f + (tri * 2.0f - 1.0f) * 0.32f;
                    const float ampScale  = velDyn * 0.64f * (1.0f + 0.08f * woundMix);
                    v.rngState = v.rngState * 1664525u + 1013904223u;
                    const float wn = (static_cast<float>(v.rngState >> 8) * (1.0f / 8388608.0f)) - 1.0f;
                    float rawV = baseShape * ampScale + wn * (0.14f + 0.05f * woundMix) * vBright;
                    smoothV += excLpA * (rawV - smoothV);

                    float rawH = baseShape * (velDyn * 0.54f) - wn * 0.09f * vBright;
                    smoothH += (excLpA * 0.80f) * (rawH - smoothH);

                    bufVInit[k] = smoothV;
                    bufHInit[k] = smoothH;
                    meanV += smoothV;
                    meanH += smoothH;
                }
                meanV /= static_cast<float>(dInt);
                meanH /= static_cast<float>(dInt);
                for (int k = 0; k < dInt; ++k)
                {
                    bufVInit[k] -= meanV;
                    bufHInit[k] -= meanH;
                }
            }
            v.clavWriteIdx = dInt;
            v.clavStringEnergy = vLin;
        }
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
        if (s.synthModel == Model_TitanX8)
        {
            // Organic free-running Oberheim OB-X8 discrete VCO phases & per-voice S&H seed!
            for (int k = 0; k < 6; ++k)
            {
                v.rngState = v.rngState * 1664525u + 1013904223u;
                v.dx7Phase[static_cast<size_t>(k)] = static_cast<float>(v.rngState & 0xFFFFu) / 65536.0f;
            }
            v.rngState = v.rngState * 1664525u + 1013904223u;
            v.dx7Fb1 = static_cast<float>(v.rngState & 0xFFFFu) / 65536.0f;
            v.rngState = v.rngState * 1664525u + 1013904223u;
            v.dx7Fb2 = static_cast<float>(v.rngState & 0xFFFFu) / 65536.0f;
            v.rngState = v.rngState * 1664525u + 1013904223u;
            v.laRingPrevL = static_cast<float>(v.rngState & 0xFFFFu) / 65536.0f;
            v.rngState = v.rngState * 1664525u + 1013904223u;
            v.laRingPrevR = static_cast<float>(v.rngState & 0xFFFFu) / 65536.0f;
            v.vlStepPhase = 0.0f;
            v.vlApPrev = (static_cast<float>(v.rngState >> 16) / 32768.0f) - 1.0f;
            v.laRingDcL = 0.0f;
        }
        if (s.synthModel == Model_GrandM)
        {
            // Organic free-running 921B/Minimoog VCO phases, Mod Osc S&H seed & CP3 feedback state!
            v.rngState = v.rngState * 1664525u + 1013904223u;
            v.dx7Fb1 = static_cast<float>(v.rngState & 0xFFFFu) / 65536.0f; // VCO 1 phase
            v.rngState = v.rngState * 1664525u + 1013904223u;
            v.dx7Fb2 = static_cast<float>(v.rngState & 0xFFFFu) / 65536.0f; // VCO 2 phase
            v.vlStepPhase = 0.0f; // Audio-rate Mod Osc phase
            v.rngState = v.rngState * 1664525u + 1013904223u;
            v.vlApPrev = (static_cast<float>(v.rngState >> 16) / 32768.0f) - 1.0f; // S&H sample
            v.laRingDcL = 0.0f;   // S&H prev clock
            v.laRingPrevL = 0.0f; // Utilities -6dB/oct HPF state
            v.laRingPrevR = 0.0f; // Utilities -6dB/oct HPF prev in
            v.dx7Phase[0] = 0.0f; // CP3 external feedback tap
            v.dx7Phase[1] = 0.0f; // KB RLS smooth gate
        }
        if (s.synthModel == Model_Brute12)
        {
            // Organic free-running PolyBrute 12 dual-VCO & sub phases + Brute Factor feedback reset!
            v.rngState = v.rngState * 1664525u + 1013904223u;
            v.dx7Fb1 = static_cast<float>(v.rngState & 0xFFFFu) / 65536.0f; // VCO 1 phase
            v.rngState = v.rngState * 1664525u + 1013904223u;
            v.dx7Fb2 = static_cast<float>(v.rngState & 0xFFFFu) / 65536.0f; // VCO 2 phase
            v.rngState = v.rngState * 1664525u + 1013904223u;
            v.vlStepPhase = static_cast<float>(v.rngState & 0xFFFFu) / 65536.0f; // Sub Osc phase
            v.dx7Phase[0] = 0.0f; // LFO 1 phase
            v.dx7Phase[1] = 0.0f; // LFO 2 phase
            v.dx7Phase[2] = 0.0f; // Brute Factor feedback tap
            v.dx7Phase[3] = 0.0f; // Colored noise LP state
            v.dx7Phase[4] = 0.0f; // Colored noise HP prev
            v.dx7Phase[5] = 0.0f; // Steiner SVF ic1
            v.laRingPrevL = 0.0f; // Steiner SVF ic2
            v.laRingPrevR = 0.0f; // DC prev L
            v.vlPrevSample = 0.0f; // DC out L
            v.vlCurrSample = 0.0f; // DC prev R
            v.laRingDcL   = 0.0f; // DC out R
        }
        if (s.synthModel == Model_Hexa6)
        {
            // Organic independent voice-card PWM & VCO phase per Polysix voice!
            v.rngState = v.rngState * 1664525u + 1013904223u;
            v.dx7Phase[2] = static_cast<float>(v.rngState & 0xFFFFu) / 65536.0f;
        }
        if (s.synthModel == Model_MagneOM1)
        {
            // Organic cassette playback head position, DC capstan motor starting speed & acoustic onset envelope!
            v.rngState = v.rngState * 1664525u + 1013904223u;
            v.dx7Phase[0] = static_cast<float>(v.rngState & 0xFFFFu); // Random start position across 65,536-sample stereo tape!
            v.rngState = v.rngState * 1664525u + 1013904223u;
            v.dx7Phase[1] = static_cast<float>(v.rngState & 0xFFFFu) / 65536.0f; // Capstan wow LFO phase
            v.rngState = v.rngState * 1664525u + 1013904223u;
            v.dx7Phase[2] = static_cast<float>(v.rngState & 0xFFFFu) / 65536.0f; // Pinch-roller flutter phase
            v.dx7Phase[3] = 0.0f; // Radio heterodyne phase
            v.dx7Phase[4] = 0.0f; // Radio broadcast pad phase A
            v.dx7Phase[5] = 0.0f; // Radio broadcast pad phase B
            v.dx7Fb1      = target; // DC capstan motor live frequency (Hz)
            v.dx7Fb2      = 0.0f;   // FSVC logarithmic swell envelope state
            v.vlStepPhase = 0.0f;   // Dropout LFO phase
            v.vlJetState= 1.0f;   // Acoustic instrument onset transient envelope (flute chiff / bow bite / felt hammer!)
            v.vlApPrev    = 0.0f;   // Radio static LP state
            v.vlApState   = 0.0f;   // Radio static HP state
            v.laRingPrevL = 0.0f;   // Head bump LP L
            v.laRingPrevR = 0.0f;   // Head bump LP R
            v.laRingDcL   = 0.0f;   // Tape hiss LP
            v.laRingDcR   = 0.0f;   // Onset transient BP state
            v.ssm2044[2]  = 0.0f;   // IEC 120us pre-emphasis LP L
            v.ssm2044R[2] = 0.0f;   // IEC 120us pre-emphasis LP R
            v.ssm2044[3]  = 0.0f;   // IEC 120us de-emphasis LP L
            v.ssm2044R[3] = 0.0f;   // IEC 120us de-emphasis LP R
        }
        if (s.synthModel == Model_SubStationII)
        {
            // Clean Bass Station II DCO phase coherence (phase-locked Sub Osc + clean analog ZDF filter reset!)
            v.dx7Phase[0] = 0.0f;   // OSC 1 phase
            v.dx7Phase[1] = 0.13f;  // OSC 2 subtle organic initial phase offset
            v.dx7Phase[2] = 0.0f;   // Phase-locked CMOS Sub Osc divider phase
            v.dx7Fb1      = 0.0f;   // Acid C20 feedback HPF LP state
            v.dx7Fb2      = 0.0f;   // 2x-OS previous mixer input
            v.vlApPrev    = 0.0f;   // 2x-OS previous OSC 2 audio-rate filter mod sample
            v.vlApState   = 0.0f;   // Post-filter distortion prev sample
            v.laRingPrevL = 0.0f;   // DC blocker x1
            v.laRingPrevR = 0.0f;   // DC blocker y1
            v.ssm2044     = { 0.0f, 0.0f, 0.0f, 0.0f };
            v.ssm2044R    = { 0.0f, 0.0f, 0.0f, 0.0f };
            v.smoothCtrlA = -1.0f;  // Smooth filter cutoff
            v.smoothCtrlB = -1.0f;  // Smooth resonance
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
    bool needEnv[3] = {
        true,
        (s.synthModel == Model_Vektor7 || s.synthModel == Model_ClavierII || s.synthModel == Model_PageIIx || s.synthModel == Model_Acidline303 || s.synthModel == Model_Linear50 || s.synthModel == Model_MeridianM1 || s.synthModel == Model_VirtuosoVL1 || s.synthModel == Model_Colossus55 || s.synthModel == Model_Cobalt22 || s.synthModel == Model_PhaseZ1 || s.synthModel == Model_HyperTwin || s.synthModel == Model_TitanX8 || s.synthModel == Model_Brute12),
        (s.synthModel == Model_PhaseZ1 || s.synthModel == Model_Brute12)
    };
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

        const float vGain = juce::jlimit(0.0f, 1.8f, s.oscALevel * 1.42f); // Calibrated to studio -22 dB parity!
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
                const float idx1Target = fmBase * (0.18f + 1.05f * eMod) * klsMod;
                const float idx2Target = fmBase * (0.12f + 1.35f * eMod * eMod) * (0.35f + 0.95f * tineMix) * klsTine;
                // Per-sample linear FM index interpolation eliminates 32-sample zipper sidebands on snappy percussive attacks!
                float idx1 = (v.smoothCtrlA < 0.0f) ? idx1Target : v.smoothCtrlA;
                float idx2 = (v.smoothCtrlB < 0.0f) ? idx2Target : v.smoothCtrlB;
                const float invLen = 1.0f / static_cast<float>(std::max(1, activeLen));
                const float dIdx1 = (idx1Target - idx1) * invLen;
                const float dIdx2 = (idx2Target - idx2) * invLen;
                const float dxLvl = s.oscALevel * 0.78f; // Studio headroom parity (~ -17 dB -> clean polyphonic chords!)

                for (int i = 0; i < activeLen; ++i)
                {
                    idx1 += dIdx1;
                    idx2 += dIdx2;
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

                    toFltL[i] = dxL * dxLvl;
                    toFltR[i] = dxR * dxLvl;
                    for (int op = 0; op < 6; ++op)
                    {
                        v.dx7Phase[static_cast<size_t>(op)] += dP[op];
                        if (v.dx7Phase[static_cast<size_t>(op)] >= 1.0f)
                            v.dx7Phase[static_cast<size_t>(op)] -= std::floor(v.dx7Phase[static_cast<size_t>(op)]);
                    }
                }
                v.smoothCtrlA = idx1Target;
                v.smoothCtrlB = idx2Target;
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

                const float lvl = s.oscALevel * 0.84f; // Studio headroom parity
                float ph0 = v.dx7Phase[0], ph1 = v.dx7Phase[1], ph2 = v.dx7Phase[2];
                float ph3 = v.dx7Phase[3], ph4 = v.dx7Phase[4], ph5 = v.dx7Phase[5];
                // Per-sample linear ramp on harmonic morph & FM index eliminates 32-sample zipper on plucked attacks!
                const float invLen = 1.0f / static_cast<float>(std::max(1, activeLen));
                float curMorph = (v.smoothCtrlA < 0.0f) ? effMorph : v.smoothCtrlA;
                float curSFmLo = (v.smoothCtrlB < 0.0f) ? sineFmLo : v.smoothCtrlB;
                const float dMorph = (effMorph - curMorph) * invLen;
                const float dSFmLo = (sineFmLo - curSFmLo) * invLen;

                for (int i = 0; i < activeLen; ++i)
                {
                    curMorph += dMorph;
                    curSFmLo += dSFmLo;
                    const float curMorphHi = std::min(1.0f, curMorph + 0.14f);
                    const float mSinLo = trig.sin01(ph4);
                    const float aModLo = mSinLo * addFmLo;
                    const float sModLo = mSinLo * curSFmLo;

                    float p1, p2;
                    if (isCustom)
                    {
                        const float pa = ph0 + aModLo + 4.0f; p1 = Wavetable::samplePreparedLinear(customPfLo, pa - static_cast<float>(static_cast<int>(pa)));
                        const float pb = ph1 + aModLo + 4.0f; p2 = Wavetable::samplePreparedLinear(customPfLo, pb - static_cast<float>(static_cast<int>(pb)));
                    }
                    else
                    {
                        p1 = ClavierRom::sampleMip(wLo, fLo, ph0 + aModLo + 4.0f, curMorph);
                        p2 = ClavierRom::sampleMip(wLo, fLo, ph1 + aModLo + 4.0f, curMorph);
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
                            p3 = ClavierRom::sampleMip(wHi, fHiT, ph2 + aModHi + 4.0f, curMorphHi);
                            p4 = ClavierRom::sampleMip(wHi, fHiT, ph3 + aModHi + 4.0f, curMorphHi);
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
                v.smoothCtrlA = effMorph;
                v.smoothCtrlB = sineFmLo;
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
                const float gTarget = gHalf / (1.0f + gHalf);
                float g = (v.smoothCtrlA < 0.0f) ? gTarget : v.smoothCtrlA;
                const float dG = (gTarget - g) / static_cast<float>(std::max(1, activeLen));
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
                    g += dG; // Click-free per-sample SSM2044 filter cutoff smoothing!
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
                v.smoothCtrlA = gTarget;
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
                const float gTarget = gHalf / (1.0f + gHalf);
                float g = (v.smoothCtrlA < 0.0f) ? gTarget : v.smoothCtrlA;
                const float dG = (gTarget - g) / static_cast<float>(std::max(1, activeLen));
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
                float s0L = v.ssm2044[0],  s1L = v.ssm2044[1],  s2L = v.ssm2044[2],  s3L = v.ssm2044[3];
                float s0R = v.ssm2044R[0], s1R = v.ssm2044R[1], s2R = v.ssm2044R[2], s3R = v.ssm2044R[3];
                float prevInL = v.ssmPrevIn, prevInR = v.ssmPrevInR;
                const float lvl = s.oscALevel * 0.98f;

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

                    // Dedicated TRUE STEREO 2x-Oversampled SSM2045 4-Pole Analog Tracking Low-Pass Filter (zero unfiltered side-channel 8-bit bleed!)
                    g += dG;
                    const float xOsL[2] = { 0.5f * (prevInL + heldL), heldL };
                    const float xOsR[2] = { 0.5f * (prevInR + heldR), heldR };
                    prevInL = heldL;
                    prevInR = heldR;
                    float yOutL = 0.0f, yOutR = 0.0f;
                    const float bassC = 1.0f + kRes * 0.22f;
                    for (int os = 0; os < 2; ++os)
                    {
                        const float fbL = padeTanh(s3L);
                        const float uL  = padeTanh(xOsL[os] * bassC - kRes * fbL);
                        const float v0L = (uL  - s0L) * g; const float y0L = v0L + s0L; s0L = y0L + v0L;
                        const float v1L = (y0L - s1L) * g; const float y1L = v1L + s1L; s1L = y1L + v1L;
                        const float v2L = (y1L - s2L) * g; const float y2L = v2L + s2L; s2L = y2L + v2L;
                        const float v3L = (y2L - s3L) * g; const float y3L = v3L + s3L; s3L = y3L + v3L;
                        yOutL += 0.5f * y3L;

                        const float fbR = padeTanh(s3R);
                        const float uR  = padeTanh(xOsR[os] * bassC - kRes * fbR);
                        const float v0R = (uR  - s0R) * g; const float y0R = v0R + s0R; s0R = y0R + v0R;
                        const float v1R = (y0R - s1R) * g; const float y1R = v1R + s1R; s1R = y1R + v1R;
                        const float v2R = (y1R - s2R) * g; const float y2R = v2R + s2R; s2R = y2R + v2R;
                        const float v3R = (y2R - s3R) * g; const float y3R = v3R + s3R; s3R = y3R + v3R;
                        yOutR += 0.5f * y3R;
                    }

                    toFltL[i] = yOutL * lvl;
                    toFltR[i] = yOutR * lvl;

                    ph0 += dP0; if (ph0 >= 1.0f) ph0 -= 1.0f;
                    ph1 += dP1; if (ph1 >= 1.0f) ph1 -= 1.0f;
                }

                if (!(s3L > -1e4f && s3L < 1e4f)) { s0L = s1L = s2L = s3L = prevInL = 0.0f; }
                if (!(s3R > -1e4f && s3R < 1e4f)) { s0R = s1R = s2R = s3R = prevInR = 0.0f; }
                v.dx7Phase[0] = ph0; v.dx7Phase[1] = ph1; v.dx7Phase[2] = clkAccum;
                v.dx7Phase[3] = heldL; v.dx7Phase[4] = heldR; v.dx7Phase[5] = breathLp;
                v.ssm2044[0]  = s0L; v.ssm2044[1]  = s1L; v.ssm2044[2]  = s2L; v.ssm2044[3]  = s3L;
                v.ssm2044R[0] = s0R; v.ssm2044R[1] = s1R; v.ssm2044R[2] = s2R; v.ssm2044R[3] = s3R;
                v.ssmPrevIn   = prevInL; v.ssmPrevInR = prevInR;
                v.smoothCtrlA = gTarget;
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
                const float gTarget = gHalf / (1.0f + gHalf);
                float g = (v.smoothCtrlA < 0.0f) ? gTarget : v.smoothCtrlA;
                const float dTvfG = (gTarget - g) / static_cast<float>(std::max(1, activeLen));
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
                    g += dTvfG; // Click-free per-sample Digital TVF cutoff glide!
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
                v.smoothCtrlA = gTarget;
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
                const float gVdfTarget = std::tan(3.14159265f * std::min(vdfCut, 0.40f * sr) / (2.0f * sr));
                float gVdf = (v.smoothCtrlA < 0.0f) ? gVdfTarget : v.smoothCtrlA;
                const float dGVdf = (gVdfTarget - gVdf) / static_cast<float>(std::max(1, activeLen));
                const float kDamp  = 1.41421356f - vdfCol * 0.96f;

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

                    // 2x-Oversampled True Stereo 12dB/oct Korg M1 Digital VDF (per-sample smoothed gVdf -> zero zipper!)
                    gVdf += dGVdf;
                    const float a1 = 1.0f / (1.0f + gVdf * (gVdf + kDamp));
                    const float a2 = gVdf * a1;
                    const float a3 = gVdf * a2;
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
                v.smoothCtrlA = gVdfTarget;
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
                    const float breathTarget = breathRaw * (0.35f + 0.65f * v.velocity) * (0.55f + 0.45f * eBreath);
                    float breath = (v.smoothCtrlA < 0.0f) ? breathTarget : v.smoothCtrlA;
                    const float dBreath = (breathTarget - breath) / static_cast<float>(std::max(1, activeLen));
                    const float embouch   = juce::jlimit(0.05f, 0.98f, s.oscAWarpAmt + mod[ModDst_OscAWarp]);
                    const float damping   = juce::jlimit(0.05f, 0.98f, s.oscABlend);
                    const float bodySize  = juce::jlimit(0.0f, 1.0f, s.oscADetune + mod[ModDst_OscADetune]);
                    const float growlAmt  = juce::jlimit(0.0f, 1.0f, s.oscBWtPos + mod[ModDst_OscBWtPos]);
                    const float airAmt    = juce::jlimit(0.0f, 1.0f, s.oscBWarpAmt + mod[ModDst_OscBWarp]);
                    const float screamAmt = juce::jlimit(0.0f, 1.0f, s.fltDrive + mod[ModDst_FltDrive] * 0.4f);
                    const float lvl       = s.oscALevel * 2.55f; // Calibrated to studio -23 dB parity!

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
                        breath += dBreath; // Silky per-sample breath-pressure crescendo smoothing!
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
                    v.smoothCtrlA  = breathTarget;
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
                const float lvl      = s.oscALevel * 1.24f; // Calibrated to studio -22 dB parity!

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

                const float gABaseTarget = std::tan(3.14159265f * std::min(cut904A, 0.42f * sr) / (2.0f * sr));
                float gABase = (v.smoothCtrlA < 0.0f) ? gABaseTarget : v.smoothCtrlA;
                const float dGABase = (gABaseTarget - gABase) / static_cast<float>(std::max(1, activeLen));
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
                        const float win = trig.sin01(ph1 * 0.5f); // Zero-libm Hann window!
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

                    // 2x-Oversampled ZDF 904A (Per-Stage Nonlinear 24dB Transistor Ladder LPF!) + 904B + 904C Filter Coupler!
                    gABase += dGABase; // Click-free per-sample 904A cutoff smoothing!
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
                            const float fb = padeTanh(s3 * 1.04f);
                            const float u  = padeTanh((x * bassComp - kRes * fb) * 0.96f);
                            const float v0 = (u - padeTanh(s0)) * gaNorm; const float y0 = v0 + s0; s0 = y0 + v0;
                            const float v1 = (padeTanh(y0) - padeTanh(s1)) * gaNorm; const float y1 = v1 + s1; s1 = y1 + v1;
                            const float v2 = (padeTanh(y1) - padeTanh(s2)) * gaNorm; const float y2 = v2 + s2; s2 = y2 + v2;
                            const float v3 = (padeTanh(y2) - padeTanh(s3)) * gaNorm; const float y3 = v3 + s3; s3 = y3 + v3;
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
                v.smoothCtrlA = gABaseTarget;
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
                const float lvl         = s.oscALevel * 1.26f; // Calibrated to studio -23 dB parity!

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
                const float wtPosTarget = juce::jlimit(0.0f, 1.0f,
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
                const float gNormTarget = g / (1.0f + g);
                const float invLen = 1.0f / static_cast<float>(std::max(1, activeLen));
                float gNorm = (v.smoothCtrlA < 0.0f) ? gNormTarget : v.smoothCtrlA;
                float wtPos = (v.smoothCtrlB < 0.0f) ? wtPosTarget : v.smoothCtrlB;
                const float dGNorm = (gNormTarget - gNorm) * invLen;
                const float dWtPos = (wtPosTarget - wtPos) * invLen;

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
                    gNorm += dGNorm;
                    wtPos += dWtPos;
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
                v.smoothCtrlA = gNormTarget;
                v.smoothCtrlB = wtPosTarget;
                if (anyBypass)
                {
                    std::fill(bypassL, bypassL + activeLen, 0.0f);
                    std::fill(bypassR, bypassR + activeLen, 0.0f);
                }
            }
            // === DEDICATED 1984 CASIO CZ-101 PHASE DISTORTION DIGITAL SYNTH ENGINE (Model_PhaseZ1 — NEC uPD933G!) ===
            // Authentic 8 Phase Distortion Waveforms (Saw, Square, Pulse, DoubleSine, SawPulse, ResI-Saw, ResII-Tri, ResIII-Trap),
            // Dual-Wave Alternating Cycles, 4-Mode Dual Line (1, 1+1', 1+2', 2), Ring Mod, Clocked Digital LFSR Noise Mod,
            // DCW/DCO/DCA Envelopes, Key Follow, 4-Wave Vibrato, 2x-OS Alias-Free Evaluation & SR-Invariant 14-Bit DAC!
            else if (s.synthModel == Model_PhaseZ1)
            {
                const auto& trig = FastTrigLUT::get();
                auto cos01 = [&](float x) noexcept -> float
                {
                    x += 0.25f;
                    x -= std::floor(x);
                    return trig.sin01(x);
                };
                // Exact NEC uPD933 Phase Distortion Waveform Evaluator (Provenance: DERIVED from Casio CZ-101 documentation!)
                auto evalCzWave = [&](int waveIdx, float phi, float dcw, float freqHz) noexcept -> float
                {
                    const float wMin = juce::jlimit(0.016f, 0.46f, freqHz / 16800.0f);
                    const float d    = juce::jlimit(0.0f, 0.995f, dcw);

                    switch (waveIdx)
                    {
                        case 0: // 1: SAWTOOTH (Single breakpoint phase bend into -cos)
                        {
                            const float w = std::max(wMin, 0.5f - 0.484f * d);
                            const float p = (phi < w)
                                ? (0.5f * phi / w)
                                : (0.5f + 0.5f * (phi - w) / (1.0f - w));
                            return -cos01(p);
                        }
                        case 1: // 2: SQUARE (Symmetric dual-half plateau phase compression)
                        {
                            const float w2 = std::max(wMin, 0.5f * (1.0f - 0.96f * d));
                            float p;
                            if (phi < 0.5f)
                                p = (phi < w2) ? (0.5f * phi / w2) : 0.5f;
                            else
                            {
                                const float ph2 = phi - 0.5f;
                                p = (ph2 < w2) ? (0.5f + 0.5f * ph2 / w2) : 1.0f;
                            }
                            return -cos01(p);
                        }
                        case 2: // 3: PULSE (Asymmetric narrow pulse compressed into first fraction dw, DC-compensated!)
                        {
                            const float dw = std::max(wMin * 2.0f, 1.0f - 0.94f * d);
                            const float p  = (phi < dw) ? (phi / dw) : 1.0f;
                            return cos01(p) - (1.0f - dw);
                        }
                        case 3: // 4: DOUBLE SINE (Fundamental half + DCW-compressed 1.5-cycle formant half!)
                        {
                            if (phi < 0.5f)
                                return -cos01(phi);
                            const float ph2 = phi - 0.5f;
                            const float w2  = std::max(wMin, 0.5f * (1.0f - 0.92f * d));
                            const float p   = (ph2 < w2)
                                ? (0.5f + 0.5f * ph2 / w2)
                                : (1.0f + 1.0f * (ph2 - w2) / std::max(0.005f, 0.5f - w2));
                            return -cos01(p - std::floor(p));
                        }
                        case 4: // 5: SAW-PULSE (Linear ramp first half + DCW-compressed flat second half!)
                        {
                            float p;
                            if (phi < 0.5f)
                                p = phi;
                            else
                            {
                                const float w2 = std::max(wMin, 0.5f * (1.0f - 0.94f * d));
                                const float ph2 = phi - 0.5f;
                                p = (ph2 < w2) ? (0.5f + 0.5f * ph2 / w2) : 1.0f;
                            }
                            return -cos01(p);
                        }
                        case 5: // 6: RESONANCE I — SAWTOOTH WINDOWED SYNC (Analog VCF resonant sweep without a filter!)
                        {
                            const float maxM = std::max(1.0f, std::min(12.0f, 15500.0f / std::max(30.0f, freqHz)));
                            const float M    = 1.0f + d * (maxM - 1.0f);
                            const float mp   = M * phi;
                            const float win  = 1.0f - phi;
                            return (win * (1.0f - cos01(mp - std::floor(mp))) - 0.5f) * 1.18f;
                        }
                        case 6: // 7: RESONANCE II — TRIANGLE WINDOWED SYNC (Smooth symmetric bell/formant peak!)
                        {
                            const float maxM = std::max(1.0f, std::min(12.0f, 15500.0f / std::max(30.0f, freqHz)));
                            const float M    = 1.0f + d * (maxM - 1.0f);
                            const float mp   = M * phi;
                            const float win  = (phi < 0.5f) ? (2.0f * phi) : (2.0f * (1.0f - phi));
                            return (win * (1.0f - cos01(mp - std::floor(mp))) - 0.5f) * 1.24f;
                        }
                        case 7: // 8: RESONANCE III — TRAPEZOID WINDOWED SYNC (Fat punchy resonant brass/acid sweep!)
                        default:
                        {
                            const float maxM = std::max(1.0f, std::min(12.0f, 15500.0f / std::max(30.0f, freqHz)));
                            const float M    = 1.0f + d * (maxM - 1.0f);
                            const float mp   = M * phi;
                            const float win  = (phi < 0.5f) ? 1.0f : (2.0f * (1.0f - phi));
                            return (win * (1.0f - cos01(mp - std::floor(mp))) - 0.72f) * 1.12f;
                        }
                    }
                };

                const int   wave1     = juce::jlimit(0, 7, s.oscAWt);
                const int   wave2     = juce::jlimit(0, 7, s.oscBWt);
                const int   lineMode  = juce::jlimit(0, 3, s.fltMode); // 0=LINE 1, 1=LINE 1+1', 2=LINE 1+2', 3=LINE 2
                const bool  ringOn    = s.flt2On;
                const bool  noiseOn   = s.noiseOn && (s.noiseLevel > 0.01f);
                const float noiseAmt  = noiseOn ? juce::jlimit(0.0f, 1.0f, s.noiseLevel) : 0.0f;
                const float dcwEnvAmt = juce::jlimit(0.0f, 1.0f, s.oscAWarpAmt + mod[ModDst_OscAWarp]);
                const float dcoEnvAmt = juce::jlimit(0.0f, 1.0f, s.oscABlend);
                const float detCents  = juce::jlimit(0.0f, 1.0f, s.oscADetune + mod[ModDst_OscADetune]) * 32.0f;
                const float line2Lvl  = juce::jlimit(0.0f, 1.0f, s.oscBLevel);
                const float dacSheen  = juce::jlimit(0.0f, 1.0f, s.fltDrive);
                const float keyFollow = juce::jlimit(0.0f, 1.0f, s.fltKeytrack);
                const float lvl       = s.oscALevel * 0.72f; // Clean studio headroom parity (~ -18 dB!)

                const float octAboveC3 = std::max(0.0f, (static_cast<float>(v.midiNote) - 48.0f) / 12.0f);
                const float kfAtten    = 1.0f / (1.0f + keyFollow * 0.22f * octAboveC3);
                const float velSens    = juce::jlimit(0.0f, 1.0f, std::abs(s.modAmt[1]));
                const float velScale   = (1.0f - velSens) + velSens * (0.40f + 0.72f * v.velocity);

                const float dcwExpr = effPres * 0.54f + v.mpeSlideSmooth * 0.42f;
                const float dcw1Target = juce::jlimit(0.0f, 0.99f,
                    (s.oscAWtPos + mod[ModDst_OscAWtPos] + envVal[1] * dcwEnvAmt * 0.88f + modWheelSmooth * 0.34f + dcwExpr)
                    * kfAtten * velScale);
                const float dcw2Target = juce::jlimit(0.0f, 0.99f,
                    (s.oscBWtPos + mod[ModDst_OscBWtPos] + envVal[1] * dcwEnvAmt * 0.82f + modWheelSmooth * 0.34f + dcwExpr)
                    * kfAtten * velScale);
                const float invLen = 1.0f / static_cast<float>(std::max(1, activeLen));
                float dcw1 = (v.smoothCtrlA < 0.0f) ? dcw1Target : v.smoothCtrlA;
                float dcw2 = (v.smoothCtrlB < 0.0f) ? dcw2Target : v.smoothCtrlB;
                const float dDcw1 = (dcw1Target - dcw1) * invLen;
                const float dDcw2 = (dcw2Target - dcw2) * invLen;

                const float invSr = 1.0f / sr;
                const float vibDepth = juce::jlimit(0.0f, 1.0f, std::abs(s.modAmt[0]) + modWheelSmooth * 0.22f);
                const float dVib = juce::jlimit(0.1f, 16.0f, s.lfoRate[0]) * invSr;
                const int   vibShape = juce::jlimit(0, 3, s.lfoShape[0]);
                const float dcoPitchMul = (dcoEnvAmt > 0.005f) ? std::pow(2.0f, (envVal[2] * dcoEnvAmt * 0.85f)) : 1.0f;

                const float fBase = juce::jlimit(22.0f, 0.40f * sr, baseFreq * v.cachedPitchModA * dcoPitchMul);
                const float detRatio = std::pow(2.0f, detCents / 1200.0f);
                const float l2SemiR  = (s.oscBSemi == 0) ? 1.0f : std::pow(2.0f, static_cast<float>(s.oscBSemi) / 12.0f);
                const float fLine1   = fBase;
                const float fLine2   = juce::jlimit(22.0f, 0.42f * sr,
                    (lineMode == 1) ? (fBase * detRatio) : (fBase * l2SemiR * detRatio));

                const bool useAltWave1 = (lineMode == 0 && s.oscBOn && (wave2 != wave1) && line2Lvl > 0.35f);

                const float dcAlpha   = std::exp(-6.2831853f * 20.0f * invSr);
                const float dNoiseClk = std::min(0.49f, 26000.0f * invSr);
                const float qLevels   = 2048.0f - dacSheen * 1760.0f;
                const float invQ      = 1.0f / qLevels;
                const float qMix      = dacSheen * 0.42f;

                float ph1     = v.dx7Phase[0];
                float ph2     = v.dx7Phase[1];
                float vibPh   = v.dx7Phase[2];
                float cyc1    = v.dx7Phase[3];
                float nClk    = v.dx7Phase[4];
                float nHold   = v.dx7Phase[5];
                float prevL   = v.laRingPrevL, prevR = v.laRingPrevR;
                float dcL     = v.laRingDcL,   dcR   = v.laRingDcR;
                uint32_t rng  = static_cast<uint32_t>(v.midiNote * 7919 + 1337) ^ static_cast<uint32_t>(v.ssmPrevIn * 65536.0f + 1.0f);
                if (rng == 0u) rng = 0x5A17C3u;

                for (int i = 0; i < activeLen; ++i)
                {
                    dcw1 += dDcw1; // Zero-zipper per-sample CZ Phase Distortion DCW envelope smoothing!
                    dcw2 += dDcw2;
                    float vibS = 0.0f;
                    if (vibDepth > 0.002f)
                    {
                        if (vibShape == 0)      vibS = (vibPh < 0.25f) ? (4.0f * vibPh) : ((vibPh < 0.75f) ? (2.0f - 4.0f * vibPh) : (4.0f * vibPh - 4.0f));
                        else if (vibShape == 1) vibS = 2.0f * vibPh - 1.0f;
                        else if (vibShape == 2) vibS = 1.0f - 2.0f * vibPh;
                        else                    vibS = (vibPh < 0.5f) ? 1.0f : -1.0f;
                    }
                    const float vibMul = 1.0f + vibS * vibDepth * 0.022f;
                    const float dP1 = juce::jlimit(1e-5f, 0.44f, fLine1 * vibMul * invSr);
                    const float dP2 = juce::jlimit(1e-5f, 0.44f, fLine2 * vibMul * invSr);

                    if (noiseOn)
                    {
                        nClk += dNoiseClk;
                        if (nClk >= 1.0f)
                        {
                            nClk -= std::floor(nClk);
                            rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5;
                            nHold = (static_cast<float>(rng & 0xFFFFu) * (1.0f / 32768.0f)) - 1.0f;
                        }
                    }

                    const float ph1Half = ph1 + 0.5f * dP1;
                    const float ph1H = (ph1Half >= 1.0f) ? (ph1Half - 1.0f) : ph1Half;
                    const float ph2Half = ph2 + 0.5f * dP2;
                    const float ph2H = (ph2Half >= 1.0f) ? (ph2Half - 1.0f) : ph2Half;

                    const int effW1 = (useAltWave1 && cyc1 > 0.5f) ? wave2 : wave1;
                    const int effW2 = (lineMode == 1) ? effW1 : wave2;

                    const float s1 = 0.5f * (evalCzWave(effW1, ph1, dcw1, fLine1) + evalCzWave(effW1, ph1H, dcw1, fLine1));
                    float s2 = 0.0f;
                    if (lineMode != 0)
                    {
                        const float l2Dcw = (lineMode == 1) ? dcw1 : dcw2;
                        s2 = 0.5f * (evalCzWave(effW2, ph2, l2Dcw, fLine2) + evalCzWave(effW2, ph2H, l2Dcw, fLine2));
                    }

                    float czOutL = 0.0f, czOutR = 0.0f;
                    if (lineMode == 0)
                    {
                        czOutL = czOutR = s1 * 0.78f;
                    }
                    else if (lineMode == 3)
                    {
                        czOutL = czOutR = s2 * 0.78f;
                    }
                    else
                    {
                        float l2Sig = s2;
                        if (ringOn)
                        {
                            // Authentic Casio CZ-101 Ring Modulator: Line 1 x Line 2 metallic sidebands!
                            l2Sig = (s1 * s2) * 1.95f;
                            const float l2Gain = (lineMode == 1) ? 0.74f : (0.38f + 0.56f * line2Lvl);
                            czOutL = s1 * 0.34f + l2Sig * (l2Gain * 0.68f);
                            czOutR = s1 * 0.28f + l2Sig * (l2Gain * 0.76f);
                        }
                        else if (noiseOn)
                        {
                            // Authentic Casio CZ-101 Clocked Digital LFSR Noise Modulation on Line 2!
                            l2Sig = s2 * (1.0f - 0.75f * noiseAmt) + (s2 * nHold * 1.45f + nHold * 0.52f) * noiseAmt;
                            const float l2Gain = (lineMode == 1) ? 0.72f : (0.35f + 0.58f * line2Lvl);
                            czOutL = s1 * 0.44f + l2Sig * (l2Gain * 0.64f);
                            czOutR = s1 * 0.36f + l2Sig * (l2Gain * 0.72f);
                        }
                        else
                        {
                            const float l2Gain = (lineMode == 1) ? 0.68f : (0.30f + 0.58f * line2Lvl);
                            czOutL = s1 * 0.56f + l2Sig * (l2Gain * 0.58f);
                            czOutR = s1 * 0.46f + l2Sig * (l2Gain * 0.68f);
                        }
                    }

                    if (noiseOn && (lineMode == 0 || lineMode == 3))
                    {
                        const float nMod = czOutL * nHold * 0.75f + nHold * 0.28f;
                        czOutL = czOutL * (1.0f - 0.55f * noiseAmt) + nMod * noiseAmt;
                        czOutR = czOutL;
                    }

                    if (qMix > 0.005f)
                    {
                        czOutL += qMix * (std::round(czOutL * qLevels) * invQ - czOutL);
                        czOutR += qMix * (std::round(czOutR * qLevels) * invQ - czOutR);
                    }

                    dcL = czOutL - prevL + dcAlpha * dcL; prevL = czOutL;
                    dcR = czOutR - prevR + dcAlpha * dcR; prevR = czOutR;

                    toFltL[i] = dcL * lvl;
                    toFltR[i] = dcR * lvl;

                    ph1 += dP1;
                    if (ph1 >= 1.0f) { ph1 -= 1.0f; cyc1 = (cyc1 > 0.5f) ? 0.0f : 1.0f; }
                    ph2 += dP2;
                    if (ph2 >= 1.0f) ph2 -= 1.0f;
                    vibPh += dVib;
                    if (vibPh >= 1.0f) vibPh -= 1.0f;
                }

                if (!(dcL > -1e3f && dcL < 1e3f)) { dcL = prevL = 0.0f; }
                if (!(dcR > -1e3f && dcR < 1e3f)) { dcR = prevR = 0.0f; }
                v.dx7Phase[0] = ph1;   v.dx7Phase[1] = ph2;   v.dx7Phase[2] = vibPh;
                v.dx7Phase[3] = cyc1;  v.dx7Phase[4] = nClk;  v.dx7Phase[5] = nHold;
                v.laRingPrevL = prevL; v.laRingPrevR = prevR;
                v.laRingDcL   = dcL;   v.laRingDcR   = dcR;
                v.ssmPrevIn   = static_cast<float>(rng & 0xFFFFu) * (1.0f / 65536.0f);
                v.smoothCtrlA = dcw1Target;
                v.smoothCtrlB = dcw2Target;
                if (anyBypass)
                {
                    std::fill(bypassL, bypassL + activeLen, 0.0f);
                    std::fill(bypassR, bypassR + activeLen, 0.0f);
                }
            }
            // === DEDICATED UDO SUPER GEMINI 20-VOICE DUAL-LAYER BINAURAL FPGA + SSI2144 ENGINE (Model_HyperTwin) ===
            // True-Stereo Binaural Signal Path: 7-Core FPGA Super-Wave (1 Centroid + 6 Stereo Sisters), 8 Waveforms +
            // Wave Morph, DDS 2 + Hard Sync + Exponential Cross-Mod + Ring Mod + Sub Osc, Dual Upper/Lower Layer,
            // Binaural L/R Phase-Offset LFO 1, Pre-VCF Stereo HPF & Dual 2x-OS SSI2144 4-Pole 24dB Analog VCF + Drive!
            else if (s.synthModel == Model_HyperTwin)
            {
                const auto& trig = FastTrigLUT::get();
                auto polyBlep = [](float t, float dt) noexcept -> float
                {
                    if (dt <= 1e-6f) return 0.0f;
                    if (t < dt) { const float x = t / dt; return x + x - x * x - 1.0f; }
                    if (t > 1.0f - dt) { const float x = (t - 1.0f) / dt; return x * x + x + x + 1.0f; }
                    return 0.0f;
                };
                auto evalFpgaWave = [&](int wIdx, float ph, float dt, float morph, float freqHz) noexcept -> float
                {
                    const float m = juce::jlimit(0.0f, 1.0f, morph);
                    switch (wIdx)
                    {
                        case 0: // 1: SUPER SAW (Band-limited PolyBLEP Saw + subtle harmonic morph edge)
                        {
                            float saw = 2.0f * ph - 1.0f - polyBlep(ph, dt);
                            if (m > 0.02f)
                            {
                                float ph2 = ph * 2.0f; ph2 -= std::floor(ph2);
                                float saw2 = 2.0f * ph2 - 1.0f - polyBlep(ph2, std::min(0.45f, dt * 2.0f));
                                saw = saw * (1.0f - 0.34f * m) + saw2 * (0.34f * m);
                            }
                            return saw * 0.85f;
                        }
                        case 1: // 2: SUPER SQR / PWM (Band-limited PolyBLEP Variable Pulse, DC-compensated!)
                        {
                            const float pw = 0.50f - 0.36f * m;
                            float sq = (ph < pw) ? 1.0f : -1.0f;
                            sq += polyBlep(ph, dt);
                            float p2 = ph - pw; if (p2 < 0.0f) p2 += 1.0f;
                            sq -= polyBlep(p2, dt);
                            return (sq - (2.0f * pw - 1.0f)) * 0.72f;
                        }
                        case 2: // 3: SUPER TRI (Silky Triangle -> Warm Saw-Triangle morph)
                        {
                            float tri = (ph < 0.25f) ? (4.0f * ph) : ((ph < 0.75f) ? (2.0f - 4.0f * ph) : (4.0f * ph - 4.0f));
                            float saw = 2.0f * ph - 1.0f - polyBlep(ph, dt);
                            return (tri * (1.0f - 0.45f * m) + saw * (0.45f * m)) * 0.90f;
                        }
                        case 3: // 4: PURE SINE (Silky Binaural Sine -> Warm Harmonic Bloom)
                        {
                            float s1 = trig.sin01(ph);
                            float s2 = (freqHz * 2.0f < 0.43f * sr) ? trig.sin01(ph * 2.0f - std::floor(ph * 2.0f)) : 0.0f;
                            float s3 = (freqHz * 3.0f < 0.43f * sr) ? trig.sin01(ph * 3.0f - std::floor(ph * 3.0f)) : 0.0f;
                            return (s1 + m * (0.36f * s2 + 0.22f * s3)) * 0.82f;
                        }
                        case 4: // 5: PPG GLASS (Crystalline Nyquist-safe FPGA digital shimmer wave!)
                        {
                            float acc = trig.sin01(ph);
                            static constexpr float kH[5] = { 2.0f, 3.0f, 5.0f, 7.0f, 9.0f };
                            static constexpr float kA[5] = { 0.46f, 0.38f, 0.32f, 0.24f, 0.16f };
                            for (int h = 0; h < 5; ++h)
                                if (freqHz * kH[h] < 0.43f * sr)
                                    acc += kA[h] * (0.25f + 0.75f * m) * trig.sin01(ph * kH[h] - std::floor(ph * kH[h]));
                            return acc * 0.56f;
                        }
                        case 5: // 6: DRAWBAR ORGAN (Hybrid Additive Drawbars 1,2,3,4,6,8!)
                        {
                            float acc = trig.sin01(ph);
                            static constexpr float kH[5] = { 2.0f, 3.0f, 4.0f, 6.0f, 8.0f };
                            static constexpr float kA[5] = { 0.62f, 0.42f, 0.36f, 0.24f, 0.18f };
                            for (int h = 0; h < 5; ++h)
                                if (freqHz * kH[h] < 0.43f * sr)
                                    acc += kA[h] * (h < 2 ? 1.0f : (0.18f + 0.82f * m)) * trig.sin01(ph * kH[h] - std::floor(ph * kH[h]));
                            return acc * 0.50f;
                        }
                        case 6: // 7: METALLIC BELL (Modern crystalline FPGA bell partials!)
                        {
                            float acc = trig.sin01(ph);
                            static constexpr float kH[5] = { 2.0f, 4.0f, 5.0f, 7.0f, 11.0f };
                            static constexpr float kA[5] = { 0.34f, 0.42f, 0.36f, 0.28f, 0.18f };
                            for (int h = 0; h < 5; ++h)
                                if (freqHz * kH[h] < 0.43f * sr)
                                    acc += kA[h] * (0.20f + 0.80f * m) * trig.sin01(ph * kH[h] - std::floor(ph * kH[h]));
                            return acc * 0.54f;
                        }
                        case 7: // 8: VOCAL FORMANT (Ethereal Ooh -> Aah -> Eeh sweeping choir wave!)
                        default:
                        {
                            const float f1 = 2.0f + 2.4f * m;
                            const float f2 = 4.5f + 4.5f * m;
                            float acc = 0.85f * trig.sin01(ph);
                            for (int h = 2; h <= 9; ++h)
                            {
                                const float hf = static_cast<float>(h);
                                if (freqHz * hf >= 0.43f * sr) break;
                                const float g1 = std::exp(-0.55f * (hf - f1) * (hf - f1));
                                const float g2 = 0.72f * std::exp(-0.28f * (hf - f2) * (hf - f2));
                                acc += (g1 + g2) * trig.sin01(ph * hf - std::floor(ph * hf));
                            }
                            return acc * 0.50f;
                        }
                    }
                };

                const int   wave1      = juce::jlimit(0, 7, s.oscAWt);
                const int   wave2      = juce::jlimit(0, 3, s.oscBWt);
                const bool  binauralOn = s.subDirect; // True-Stereo Binaural Mode (default ON!)
                const bool  syncOn     = (s.oscAWarpMode == 1);
                const bool  ringOn     = s.flt2On;
                const float superDet   = juce::jlimit(0.0f, 1.0f, s.oscADetune + mod[ModDst_OscADetune]);
                const float xModAmt    = juce::jlimit(0.0f, 1.0f, s.oscAWarpAmt + mod[ModDst_OscAWarp]);
                const float layerMix   = juce::jlimit(0.0f, 1.0f, s.oscABlend);
                const float dds2Lvl    = s.oscBOn ? juce::jlimit(0.0f, 1.0f, s.oscBLevel + mod[ModDst_OscBLevel]) : 0.0f;
                const float subLvl     = (s.subOn && s.subLevel > 0.005f) ? juce::jlimit(0.0f, 1.0f, s.subLevel) : 0.0f;
                const float lowerTmb   = juce::jlimit(0.0f, 1.0f, s.oscBWtPos);
                const float lrSpread   = binauralOn ? juce::jlimit(0.0f, 0.50f, s.oscBDetune) : 0.0f; // 0..0.50 = 0..180 deg!
                const float lfoAmt     = juce::jlimit(-1.0f, 1.0f, s.modAmt[0]) + modWheelSmooth * 0.30f;
                const float env2VcfAmt = juce::jlimit(-1.0f, 1.0f, s.modAmt[1]);
                const float velVcfAmt  = juce::jlimit(0.0f, 1.0f, std::abs(s.modAmt[2]));
                const int   lfoShape   = juce::jlimit(0, 3, s.lfoShape[0]);
                const float lfoRateHz  = juce::jlimit(0.05f, 24.0f, s.lfoRate[0]);
                const float baseMorph  = juce::jlimit(0.0f, 1.0f, s.oscAWtPos + mod[ModDst_OscAWtPos] + envVal[1] * 0.22f + modWheelSmooth * 0.25f);
                const float masterLvl  = juce::jlimit(0.15f, 1.0f, s.oscALevel) * 2.15f; // Calibrated to clean studio parity!

                const float invSr      = 1.0f / sr;
                const float fBase      = juce::jlimit(22.0f, 0.42f * sr, baseFreq * v.cachedPitchModA);
                const float dds2Ratio  = (s.oscBSemi == 0) ? 1.0f : std::pow(2.0f, static_cast<float>(s.oscBSemi) / 12.0f);
                const float fDds2      = juce::jlimit(22.0f, 0.42f * sr, fBase * dds2Ratio);
                const float lowerOctM  = std::pow(2.0f, static_cast<float>(juce::jlimit(-2, 2, s.oscBOct)));
                const float fLowerL    = juce::jlimit(22.0f, 0.42f * sr, fBase * lowerOctM * (binauralOn ? 0.9968f : 1.0f));
                const float fLowerR    = juce::jlimit(22.0f, 0.42f * sr, fBase * lowerOctM * (binauralOn ? 1.0032f : 1.0f));

                // Deterministic phase-dispersed Super-Wave sister seeding on fresh voice (zero comb thump!)
                if (v.dx7Phase[0] == 0.0f && v.dx7Phase[1] == 0.0f && v.dx7Phase[2] == 0.0f)
                {
                    static constexpr float kSeed[6] = { 0.137f, 0.381f, 0.593f, 0.742f, 0.889f, 0.271f };
                    for (int k = 0; k < 6; ++k)
                        v.dx7Phase[static_cast<size_t>(k)] = kSeed[k];
                }

                // 6 Asymmetric Musical Super-Wave Sister Detune Multipliers (spread L/R binaurally!)
                static constexpr float kSisCents[6] = { -1.00f, +1.04f, -0.58f, +0.61f, -0.24f, +0.26f };
                const float maxDetCents = superDet * 26.0f;
                float sisDp[6];
                const float dP1Base = juce::jlimit(1e-5f, 0.44f, fBase * invSr);
                const float dP2Base = juce::jlimit(1e-5f, 0.44f, fDds2 * invSr);
                const float dPLowL  = juce::jlimit(1e-5f, 0.44f, fLowerL * invSr);
                const float dPLowR  = juce::jlimit(1e-5f, 0.44f, fLowerR * invSr);
                const float dPSub   = juce::jlimit(1e-5f, 0.44f, (fBase * 0.5f) * invSr);
                const float dLfo    = lfoRateHz * invSr;
                const bool  useSuper = (superDet > 0.015f);
                const float sisGain  = useSuper ? (0.20f * std::min(1.0f, superDet * 1.35f)) : 0.0f;
                if (useSuper)
                {
                    const float cScale = maxDetCents * (1.0f / 1200.0f);
                    for (int k = 0; k < 6; ++k)
                    {
                        const float x = kSisCents[k] * cScale;
                        const float mul = 1.0f + x * (0.6931472f + 0.2402265f * x); // Exact <0.001c for |x|<0.03!
                        sisDp[k] = juce::jlimit(1e-5f, 0.44f, fBase * mul * invSr);
                    }
                }

                // True-Stereo Pre-VCF HPF + Dual 2x-OS SSI2144 4-Pole 24dB Analog VCF setup!
                const float hpfHz   = juce::jlimit(20.0f, 3600.0f, s.flt2Cutoff);
                const bool  hpfOn   = (hpfHz > 24.0f);
                const float hpAlpha = hpfOn ? std::exp(-6.2831853f * hpfHz * invSr) : 0.0f;
                const float dcAlpha = std::exp(-6.2831853f * 18.0f * invSr);

                const float ktOct   = (static_cast<float>(v.midiNote) - 60.0f) / 12.0f;
                const float ktMul   = std::pow(2.0f, ktOct * juce::jlimit(0.0f, 1.0f, s.fltKeytrack));
                const float envMul  = std::pow(2.0f, envVal[1] * env2VcfAmt * 4.4f);
                const float velMul  = std::pow(2.0f, (v.velocity - 0.65f) * velVcfAmt * 2.2f);
                const float atMul   = std::pow(2.0f, (effPres + v.mpeSlideSmooth * 0.65f) * 2.50f);
                const float cutCore = juce::jlimit(28.0f, 19500.0f, s.fltCutoff * ktMul * envMul * velMul * atMul);

                const float resVal  = juce::jlimit(0.0f, 0.90f, s.fltRes + mod[ModDst_FltRes] * 0.45f);
                const float kRes    = resVal * 3.72f;
                const float drvAmt  = juce::jlimit(0.0f, 1.0f, s.fltDrive);
                const float preDrv  = 1.0f + drvAmt * 1.90f;
                const float postCmp = (1.0f + 0.36f * resVal * (0.4f + 0.6f * s.fltFat)) / (1.0f + drvAmt * 0.52f);

                // Eval Binaural LFO 1 once per sub-block (L and R offset by lrSpread = 0..180 deg!)
                auto evalUdoLfo = [&](float p) noexcept -> float
                {
                    p -= std::floor(p);
                    if (lfoShape == 0)      return (p < 0.25f) ? (4.0f * p) : ((p < 0.75f) ? (2.0f - 4.0f * p) : (4.0f * p - 4.0f));
                    else if (lfoShape == 1) return 1.0f - 2.0f * p;
                    else if (lfoShape == 2) return trig.sin01(p);
                    else                    return (p < 0.5f) ? 1.0f : -1.0f;
                };
                float lfoPh = v.laRingDcL;
                const float lfoMid = lfoPh + 0.5f * dLfo * static_cast<float>(activeLen);
                const float lfoL   = evalUdoLfo(lfoMid);
                const float lfoR   = evalUdoLfo(lfoMid + lrSpread);

                const float morphL = juce::jlimit(0.0f, 1.0f, baseMorph + lfoL * lfoAmt * 0.28f);
                const float morphR = juce::jlimit(0.0f, 1.0f, baseMorph + lfoR * lfoAmt * 0.28f);
                const float cutL   = juce::jlimit(28.0f, 0.42f * sr, cutCore * std::pow(2.0f, lfoL * lfoAmt * 1.75f) * (binauralOn ? 0.972f : 1.0f));
                const float cutR   = juce::jlimit(28.0f, 0.42f * sr, cutCore * std::pow(2.0f, lfoR * lfoAmt * 1.75f) * (binauralOn ? 1.028f : 1.0f));

                // 2x-Oversampled True-ZDF SSI2144 4-Pole Ladder coefficients (exact bilinear prewarp @ 2*sr + per-sample smoothing!)
                const float gL = std::tan(3.14159265f * (cutL * 0.80f) / (2.0f * sr));
                const float gR = std::tan(3.14159265f * (cutR * 0.80f) / (2.0f * sr));
                const float aLTarget = gL / (1.0f + gL);
                const float aRTarget = gR / (1.0f + gR);
                const float invLen = 1.0f / static_cast<float>(std::max(1, activeLen));
                float aL = (v.smoothCtrlA < 0.0f) ? aLTarget : v.smoothCtrlA;
                float aR = (v.smoothCtrlB < 0.0f) ? aRTarget : v.smoothCtrlB;
                const float dAL = (aLTarget - aL) * invLen;
                const float dAR = (aRTarget - aR) * invLen;

                float ph1     = v.dx7Fb1;
                float ph2     = v.dx7Fb2;
                float phLowL  = v.laRingPrevL;
                float phLowR  = v.laRingPrevR;
                float phSub   = v.vlStepPhase;
                float sL0 = v.ssm2044[0],  sL1 = v.ssm2044[1],  sL2 = v.ssm2044[2],  sL3 = v.ssm2044[3];
                float sR0 = v.ssm2044R[0], sR1 = v.ssm2044R[1], sR2 = v.ssm2044R[2], sR3 = v.ssm2044R[3];
                float hpPrevL = v.ssmPrevIn,   hpPrevR = v.ssmPrevInR;
                float hpStateL = v.vlApPrev,   hpStateR = v.vlApState;
                float dcPrevL = v.vlPrevSample, dcPrevR = v.vlCurrSample;
                float dcOutL  = v.vlJetState,   dcOutR  = v.vlAirLpHi;

                const bool h2Safe = (fBase * 2.0f < 0.43f * sr);
                const bool h3Safe = (fBase * 3.0f < 0.43f * sr);
                const bool h4Safe = (fBase * 4.0f < 0.43f * sr);
                const bool h5Safe = (fBase * 5.0f < 0.43f * sr);
                const bool h7Safe = (fBase * 7.0f < 0.43f * sr);
                const float sisPw = 0.50f - 0.32f * morphL;
                const float sisPwDc = 2.0f * sisPw - 1.0f;
                const float cWeight = 1.0f - 0.25f * superDet;
                auto fastTanh = [](float x) noexcept -> float
                {
                    x = juce::jlimit(-2.95f, 2.95f, x);
                    const float x2 = x * x;
                    return x * (27.0f + x2) / (27.0f + 9.0f * x2);
                };
                auto wrap01 = [](float p) noexcept -> float
                {
                    p -= static_cast<float>(static_cast<int>(p));
                    return (p < 0.0f) ? (p + 1.0f) : p;
                };

                for (int i = 0; i < activeLen; ++i)
                {
                    aL += dAL; // Click-free per-sample binaural SSI2144 cutoff glide!
                    aR += dAR;
                    // 1. DDS 2 Algorithmic Core (100% PolyBLEP anti-aliased across all 4 waves!)
                    float s2 = 0.0f;
                    if (wave2 == 0)      s2 = 2.0f * ph2 - 1.0f - polyBlep(ph2, dP2Base);
                    else if (wave2 == 1) { float q = (ph2 < 0.36f ? 1.0f : -1.0f) + polyBlep(ph2, dP2Base); float p2 = ph2 - 0.36f; if (p2 < 0.0f) p2 += 1.0f; s2 = (q - polyBlep(p2, dP2Base) + 0.28f) * 0.78f; }
                    else if (wave2 == 2) s2 = (ph2 < 0.25f) ? (4.0f * ph2) : ((ph2 < 0.75f) ? (2.0f - 4.0f * ph2) : (4.0f * ph2 - 4.0f));
                    else                 { float q = (ph2 < 0.5f ? 1.0f : -1.0f) + polyBlep(ph2, dP2Base); float p2 = ph2 - 0.5f; if (p2 < 0.0f) p2 += 1.0f; s2 = (q - polyBlep(p2, dP2Base)) * 0.85f; }

                    // 2. DDS 1 Centroid (with Binaural L/R Wave Morph + True Exponential/Phase Cross-Mod from DDS 2!)
                    const float xModPm = (!syncOn && xModAmt > 0.005f) ? (s2 * xModAmt * (0.28f + 0.44f * xModAmt)) : 0.0f;
                    const float ph1L = wrap01(ph1 + xModPm);
                    const float ph1R = wrap01(ph1 + xModPm + (binauralOn ? (0.015f * lrSpread) : 0.0f));
                    float cL = evalFpgaWave(wave1, ph1L, dP1Base, morphL, fBase);
                    float cR = binauralOn ? evalFpgaWave(wave1, ph1R, dP1Base, morphR, fBase) : cL;

                    // 3. DDS 1 6-Sister FPGA Super-Wave Stereo Stack (register-hoisted unrolled stereo pairs!)
                    if (useSuper)
                    {
                        float supL = 0.0f, supR = 0.0f;
                        if (wave1 == 0)
                        {
                            float p0 = v.dx7Phase[0], p1 = v.dx7Phase[1], p2 = v.dx7Phase[2];
                            float p3 = v.dx7Phase[3], p4 = v.dx7Phase[4], p5 = v.dx7Phase[5];
                            const float wL = ((2.0f * p0 - 1.0f - polyBlep(p0, sisDp[0]))
                                            + (2.0f * p2 - 1.0f - polyBlep(p2, sisDp[2]))
                                            + (2.0f * p4 - 1.0f - polyBlep(p4, sisDp[4]))) * 0.78f;
                            const float wR = ((2.0f * p1 - 1.0f - polyBlep(p1, sisDp[1]))
                                            + (2.0f * p3 - 1.0f - polyBlep(p3, sisDp[3]))
                                            + (2.0f * p5 - 1.0f - polyBlep(p5, sisDp[5]))) * 0.78f;
                            if (binauralOn) { supL = wL * 0.86f + wR * 0.14f; supR = wL * 0.14f + wR * 0.86f; }
                            else            { supL = (wL + wR) * 0.50f;       supR = supL; }
                            p0 += sisDp[0]; if (p0 >= 1.0f) p0 -= 1.0f;
                            p1 += sisDp[1]; if (p1 >= 1.0f) p1 -= 1.0f;
                            p2 += sisDp[2]; if (p2 >= 1.0f) p2 -= 1.0f;
                            p3 += sisDp[3]; if (p3 >= 1.0f) p3 -= 1.0f;
                            p4 += sisDp[4]; if (p4 >= 1.0f) p4 -= 1.0f;
                            p5 += sisDp[5]; if (p5 >= 1.0f) p5 -= 1.0f;
                            v.dx7Phase[0] = p0; v.dx7Phase[1] = p1; v.dx7Phase[2] = p2;
                            v.dx7Phase[3] = p3; v.dx7Phase[4] = p4; v.dx7Phase[5] = p5;
                        }
                        else
                        {
                            for (int k = 0; k < 6; ++k)
                            {
                                float sp = v.dx7Phase[static_cast<size_t>(k)];
                                float sw = 0.0f;
                                switch (wave1)
                                {
                                    case 1:
                                    {
                                        float q = (sp < sisPw ? 1.0f : -1.0f) + polyBlep(sp, sisDp[k]);
                                        float p2 = sp - sisPw; if (p2 < 0.0f) p2 += 1.0f;
                                        sw = (q - polyBlep(p2, sisDp[k]) - sisPwDc) * 0.68f;
                                        break;
                                    }
                                    case 2:
                                        sw = ((sp < 0.25f) ? (4.0f * sp) : ((sp < 0.75f) ? (2.0f - 4.0f * sp) : (4.0f * sp - 4.0f))) * 0.88f;
                                        break;
                                    case 3:
                                        sw = trig.sin01(sp) * 0.85f;
                                        break;
                                    case 4:
                                        sw = (trig.sin01(sp)
                                            + (h3Safe ? 0.42f * trig.sin01(wrap01(sp * 3.0f)) : 0.0f)
                                            + (h5Safe ? 0.28f * morphL * trig.sin01(wrap01(sp * 5.0f)) : 0.0f)) * 0.62f;
                                        break;
                                    case 5:
                                        sw = (trig.sin01(sp)
                                            + (h2Safe ? 0.55f * trig.sin01(wrap01(sp * 2.0f)) : 0.0f)
                                            + (h4Safe ? 0.34f * trig.sin01(wrap01(sp * 4.0f)) : 0.0f)) * 0.54f;
                                        break;
                                    case 6:
                                        sw = (trig.sin01(sp)
                                            + (h4Safe ? 0.42f * trig.sin01(wrap01(sp * 4.0f)) : 0.0f)
                                            + (h7Safe ? 0.28f * morphL * trig.sin01(wrap01(sp * 7.0f)) : 0.0f)) * 0.58f;
                                        break;
                                    default:
                                        sw = (trig.sin01(sp)
                                            + (h2Safe ? 0.62f * trig.sin01(wrap01(sp * 2.0f)) : 0.0f)
                                            + (h4Safe ? 0.46f * (0.35f + 0.65f * morphL) * trig.sin01(wrap01(sp * 4.0f)) : 0.0f)) * 0.52f;
                                        break;
                                }
                                if (binauralOn)
                                {
                                    if ((k & 1) == 0) { supL += sw * 0.86f; supR += sw * 0.14f; }
                                    else              { supL += sw * 0.14f; supR += sw * 0.86f; }
                                }
                                else { supL += sw * 0.50f; supR += sw * 0.50f; }
                                sp += sisDp[k];
                                if (sp >= 1.0f) sp -= 1.0f;
                                v.dx7Phase[static_cast<size_t>(k)] = sp;
                            }
                        }
                        cL = cL * cWeight + supL * sisGain;
                        cR = cR * cWeight + supR * sisGain;
                    }

                    // 4. Mixer: DDS 1 + DDS 2 / Ring Mod + Sub Osc + Lower Layer Dual-Timbre!
                    float inL = cL * 0.68f;
                    float inR = cR * 0.68f;
                    if (ringOn)
                    {
                        inL = inL * 0.45f + (cL * s2) * (0.68f + 0.45f * dds2Lvl);
                        inR = inR * 0.45f + (cR * s2) * (0.68f + 0.45f * dds2Lvl);
                    }
                    else if (dds2Lvl > 0.005f)
                    {
                        inL += s2 * (dds2Lvl * 0.48f);
                        inR += s2 * (dds2Lvl * 0.48f);
                    }
                    if (subLvl > 0.005f)
                    {
                        float qSub = (phSub < 0.5f ? 1.0f : -1.0f) + polyBlep(phSub, dPSub);
                        float pSub2 = phSub - 0.5f; if (pSub2 < 0.0f) pSub2 += 1.0f;
                        const float subS = (qSub - polyBlep(pSub2, dPSub)) * (0.72f * subLvl * 0.45f);
                        inL += subS; inR += subS;
                    }
                    if (layerMix > 0.01f)
                    {
                        // Independent Lower Layer Bi-Timbral Oscillator (warm analog saw-tri stereo pair!)
                        const float lwL = (2.0f * phLowL - 1.0f - polyBlep(phLowL, dPLowL)) * (0.35f + 0.65f * lowerTmb)
                                        + trig.sin01(phLowL) * (0.65f * (1.0f - lowerTmb));
                        const float lwR = (2.0f * phLowR - 1.0f - polyBlep(phLowR, dPLowR)) * (0.35f + 0.65f * lowerTmb)
                                        + trig.sin01(phLowR) * (0.65f * (1.0f - lowerTmb));
                        inL = inL * (1.0f - 0.28f * layerMix) + lwL * (layerMix * 0.46f);
                        inR = inR * (1.0f - 0.28f * layerMix) + lwR * (layerMix * 0.46f);
                    }

                    // 5. True-Stereo Pre-VCF Analog High-Pass Filter!
                    if (hpfOn)
                    {
                        hpStateL = hpAlpha * (hpStateL + inL - hpPrevL); hpPrevL = inL; inL = hpStateL;
                        hpStateR = hpAlpha * (hpStateR + inR - hpPrevR); hpPrevR = inR; inR = hpStateR;
                    }

                    // 6. True-Stereo 2x-Oversampled Zero-Delay Feedback (ZDF) SSI2144 4-Pole 24dB Analog Ladder!
                    const float xL = fastTanh(inL * preDrv);
                    const float xR = fastTanh(inR * preDrv);
                    const float aL2 = aL * aL, aL3 = aL2 * aL, invDenL = 1.0f / (1.0f + kRes * aL2 * aL2);
                    const float aR2 = aR * aR, aR3 = aR2 * aR, invDenR = 1.0f / (1.0f + kRes * aR2 * aR2);
                    float yL = 0.0f, yR = 0.0f;
                    for (int os = 0; os < 2; ++os)
                    {
                        const float SL = aL3 * sL0 + aL2 * sL1 + aL * sL2 + sL3;
                        const float uL = fastTanh((xL - kRes * SL) * invDenL);
                        const float v0L = (uL  - sL0) * aL; const float t0L = v0L + sL0; sL0 = t0L + v0L;
                        const float v1L = (t0L - sL1) * aL; const float t1L = v1L + sL1; sL1 = t1L + v1L;
                        const float v2L = (t1L - sL2) * aL; const float t2L = v2L + sL2; sL2 = t2L + v2L;
                        const float v3L = (t2L - sL3) * aL; const float t3L = v3L + sL3; sL3 = t3L + v3L;
                        yL = t3L;

                        const float SR = aR3 * sR0 + aR2 * sR1 + aR * sR2 + sR3;
                        const float uR = fastTanh((xR - kRes * SR) * invDenR);
                        const float v0R = (uR  - sR0) * aR; const float t0R = v0R + sR0; sR0 = t0R + v0R;
                        const float v1R = (t0R - sR1) * aR; const float t1R = v1R + sR1; sR1 = t1R + v1R;
                        const float v2R = (t1R - sR2) * aR; const float t2R = v2R + sR2; sR2 = t2R + v2R;
                        const float v3R = (t2R - sR3) * aR; const float t3R = v3R + sR3; sR3 = t3R + v3R;
                        yR = t3R;
                    }

                    const float fOutL = yL * postCmp;
                    const float fOutR = yR * postCmp;
                    dcOutL = fOutL - dcPrevL + dcAlpha * dcOutL; dcPrevL = fOutL;
                    dcOutR = fOutR - dcPrevR + dcAlpha * dcOutR; dcPrevR = fOutR;

                    toFltL[i] = dcOutL * masterLvl;
                    toFltR[i] = dcOutR * masterLvl;

                    // Advance DDS 1 (with Exponential Cross-Mod when !syncOn), DDS 2 (with Hard Sync when syncOn), Lower & Sub!
                    const float fmMul = (!syncOn && xModAmt > 0.005f) ? (1.0f + s2 * xModAmt * 0.45f) : 1.0f;
                    const float effDp1 = juce::jlimit(1e-5f, 0.46f, dP1Base * fmMul);
                    ph1 += effDp1;
                    bool wrapped1 = false;
                    if (ph1 >= 1.0f) { ph1 -= std::floor(ph1); wrapped1 = true; }
                    if (syncOn && wrapped1)
                        ph2 = std::min(0.99f, ph1 * (dP2Base / std::max(1e-5f, effDp1)));
                    else
                    {
                        const float fm2 = (syncOn && xModAmt > 0.005f) ? (1.0f + cL * xModAmt * 0.42f) : 1.0f;
                        ph2 += juce::jlimit(1e-5f, 0.46f, dP2Base * fm2);
                        if (ph2 >= 1.0f) ph2 -= std::floor(ph2);
                    }
                    phLowL += dPLowL; if (phLowL >= 1.0f) phLowL -= 1.0f;
                    phLowR += dPLowR; if (phLowR >= 1.0f) phLowR -= 1.0f;
                    phSub  += dPSub;  if (phSub  >= 1.0f) phSub  -= 1.0f;
                }

                lfoPh += dLfo * static_cast<float>(activeLen);
                lfoPh -= std::floor(lfoPh);

                auto cleanF = [](float x) noexcept { return (x > -1e3f && x < 1e3f) ? x : 0.0f; };
                v.dx7Fb1      = ph1;    v.dx7Fb2      = ph2;
                v.laRingPrevL = phLowL; v.laRingPrevR = phLowR;
                v.vlStepPhase = phSub;  v.laRingDcL   = lfoPh;
                v.ssm2044[0]  = cleanF(sL0); v.ssm2044[1]  = cleanF(sL1); v.ssm2044[2]  = cleanF(sL2); v.ssm2044[3]  = cleanF(sL3);
                v.ssm2044R[0] = cleanF(sR0); v.ssm2044R[1] = cleanF(sR1); v.ssm2044R[2] = cleanF(sR2); v.ssm2044R[3] = cleanF(sR3);
                v.ssmPrevIn   = cleanF(hpPrevL);  v.ssmPrevInR   = cleanF(hpPrevR);
                v.vlApPrev    = cleanF(hpStateL); v.vlApState    = cleanF(hpStateR);
                v.vlPrevSample= cleanF(dcPrevL);  v.vlCurrSample = cleanF(dcPrevR);
                v.vlJetState  = cleanF(dcOutL);   v.vlAirLpHi    = cleanF(dcOutR);
                v.smoothCtrlA = aLTarget;         v.smoothCtrlB  = aRTarget;
                if (anyBypass)
                {
                    std::fill(bypassL, bypassL + activeLen, 0.0f);
                    std::fill(bypassR, bypassR + activeLen, 0.0f);
                }
            }
            // === DEDICATED 1971 HOHNER CLAVINET D6 PHYSICAL-MODELING WAVEGUIDE ENGINE (Model_Clav!) ===
            //   1) Dual-Polarization Coupled Bidirectional Steel String Waveguide (Vertical + Horizontal ksDelay[2048]!)
            //   2) Exact Group-Delay-Compensated Fractional Tuning (< 2 cents across F1..E6!) + Stiff-String Allpass Dispersion
            //   3) Authentic Mechanical Yarn Mute Bar (0=Open Harpsichord -> 0.4=Funk Pocket -> 1.0=Dead Staccato!)
            //   4) True Spatial Dual Magnetic Pickups (P1 @ 0.295L Lower/Center & P2 @ 0.135L Upper/Bridge)
            //      with Exact Hohner C/D x A/B Switch Matrix (C+A, C+B, D+A In-Phase, D+B Out-Of-Phase Superstition!)
            //   5) Authentic Rubber-on-Anvil Attack Snap + Iconic Key-Off String Un-Fretting Release Twang!
            else if (s.synthModel == Model_Clav)
            {
                const float invSr = 1.0f / std::max(8000.0f, sr);
                const float wgSr = (sr > 84000.0f) ? (sr * 0.5f) : sr;
                const float wgStepRate = wgSr * invSr; // 1.0 at 44.1/48k, 0.5 at 96/192k -> 100% SR-invariant!
                const float note01 = juce::jlimit(0.0f, 1.0f, (static_cast<float>(v.midiNote) - 29.0f) / 60.0f); // F1..E6!

                // Deterministic per-key 1971 vintage rubber-tip wear & pickup alignment + Wound Bass (F1..E3) vs Plain Steel Treble (F3..E6)
                const uint32_t kHash = (static_cast<uint32_t>(v.midiNote + 23) * 2654435761u) ^ 0xA5A5F00Du;
                const float keyRandA = (static_cast<float>(kHash & 0xFFFFu) / 32768.0f) - 1.0f;
                const float keyRandB = (static_cast<float>((kHash >> 16) & 0xFFFFu) / 32768.0f) - 1.0f;
                const float ageAmt   = juce::jlimit(0.0f, 1.0f, s.vintageDrift);
                const float keyTuneMul = std::pow(2.0f, (keyRandA * 4.2f * ageAmt) / 1200.0f);
                const float keyPoleGain = 1.0f + 0.09f * keyRandB * ageAmt; // +/-0.8 dB organic 60-pole pickup variation
                const float woundMix = juce::jlimit(0.0f, 1.0f, (54.0f - static_cast<float>(v.midiNote)) / 14.0f);

                const int   pickupMode  = juce::jlimit(0, 3, s.oscAWt); // 0=C+A, 1=C+B, 2=D+A, 3=D+B
                const float tangentHard = juce::jlimit(0.0f, 1.0f, s.oscAWtPos + 0.06f * keyRandB * ageAmt);
                const float stiffness   = juce::jlimit(0.0f, 1.0f, s.oscBWtPos);
                const float muteBar     = juce::jlimit(0.0f, 1.0f, s.oscADetune + mod[ModDst_OscADetune]);
                const float clickLvl    = s.noiseOn ? juce::jlimit(0.0f, 1.0f, s.noiseLevel) : 0.0f;

                const bool damperDown = (!v.held && !v.sustained);
                if (damperDown && v.clavWasHeld)
                {
                    v.clavWasHeld = false;
                    v.clavKeyOffEnv = 1.0f;
                    v.clavKeyOffAmp = 0.28f + 0.72f * juce::jlimit(0.0f, 1.0f, v.clavStringEnergy * 1.45f);
                    // Inject crisp yarn-capture impulse directly into the un-fretting waveguide -> authentic pitch-dropping "bwip"!
                    v.clavKeyOffWgPulse = v.clavKeyOffAmp * (0.20f + 0.55f * clickLvl);
                }

                // 1) Tolonen-Valimaki Geometric Tension Modulation + Clavichord Aftertouch "Bebung" + Key-Off Open-String Pitch Drop!
                const float blockSec = static_cast<float>(activeLen) * invSr;
                const float tensStart = v.clavTensionEnv;
                v.clavTensionEnv *= std::exp(-blockSec / 0.011f); // Fast 11ms elastic funk pitch-snap!
                if (damperDown)
                    v.clavReleaseGlide = 1.0f - (1.0f - v.clavReleaseGlide) * std::exp(-blockSec / 0.007f);
                else
                    v.clavReleaseGlide = 0.0f;

                const float effAt = juce::jlimit(0.0f, 1.0f, std::max(aftertouch, v.mpePressureSmooth));
                const float tensionMul = 1.0f + (0.0115f * tensStart * (1.0f - 0.35f * note01)) + (0.0185f * effAt);
                // When key is released, tangent un-frets string -> speaking length momentarily stretches ~+17% (~-2.7 st open-string drop!)
                const float unFretMul = 1.0f / (1.0f + 0.17f * v.clavReleaseGlide);

                const float f0 = juce::jlimit(34.0f, std::min(3200.0f, 0.36f * wgSr),
                                              baseFreq * v.cachedPitchModA * keyTuneMul * tensionMul * unFretMul);

                // 2) Continuous-Time 2-Pole Frequency-Dependent Steel String Loss (100% SR-Invariant across 44.1..192 kHz!)
                //    Pole 1: Bridge + Yarn Mute Bar damping (controls woody mid/high sustain evolution!)
                //    Pole 2: Internal thermoelastic steel + rubber-tangent HF absorption (melts attack zing smoothly into singing body!)
                const float fcBridgeHz = juce::jlimit(480.0f, 15500.0f,
                                                      (12500.0f * std::pow(0.085f, muteBar) * (1.0f - 0.28f * note01 + 0.12f * woundMix))
                                                      * (damperDown ? 0.34f : 1.0f) * (1.0f + 0.06f * keyRandA * ageAmt));
                const float fcAirHz    = juce::jlimit(2800.0f, 17500.0f,
                                                      (6400.0f + 5800.0f * tangentHard) * (1.08f - 0.22f * note01)
                                                      * (damperDown ? 0.48f : 1.0f));
                const float lpAV1 = juce::jlimit(0.03f, 0.91f, std::exp(-6.2831853f * fcBridgeHz / wgSr));
                const float lpAH1 = juce::jlimit(0.02f, 0.88f, std::exp(-6.2831853f * (fcBridgeHz * 1.24f) / wgSr));
                const float lpAV2 = juce::jlimit(0.02f, 0.78f, std::exp(-6.2831853f * fcAirHz / wgSr));
                const float lpAH2 = juce::jlimit(0.02f, 0.74f, std::exp(-6.2831853f * (fcAirHz * 1.18f) / wgSr));

                // 2-Stage Cascaded Stiff-String Allpass Dispersion (quadratic piano/clavinet partial stretching, stronger on short wound bass!)
                const float apC = juce::jlimit(-0.56f, -0.04f,
                                               -(0.08f + 0.28f * stiffness) * (1.05f + 0.22f * woundMix - 0.38f * note01));

                // Exact analytical phase-delay compensation at f0 for 2-pole loop LP + 2x cascaded dispersion allpasses -> < 1.0c F1..E6!
                const float w0 = 6.2831853f * f0 / wgSr;
                const float sinW0 = std::sin(w0);
                const float cosW0 = std::cos(w0);
                auto calcGd = [&](float a1, float a2) noexcept -> float
                {
                    const float gdLp1 = std::atan2(a1 * sinW0, 1.0f - a1 * cosW0) / std::max(1e-5f, w0);
                    const float gdLp2 = std::atan2(a2 * sinW0, 1.0f - a2 * cosW0) / std::max(1e-5f, w0);
                    const float numRe = apC + cosW0, numIm = -sinW0;
                    const float denRe = 1.0f + apC * cosW0, denIm = -apC * sinW0;
                    float phiAp = -(std::atan2(numIm, numRe) - std::atan2(denIm, denRe));
                    if (phiAp < 0.0f) phiAp += 6.2831853f;
                    const float gdAp = phiAp / std::max(1e-5f, w0);
                    return gdLp1 + gdLp2 + 2.0f * gdAp;
                };
                const float exactPeriod = wgSr / f0;
                const float dLenV = juce::jlimit(6.0f, static_cast<float>(WavetableOscillator::kMaxKsDelay - 6), exactPeriod - calcGd(lpAV1, lpAV2));
                // Horizontal polarization detuned by ~0.8..1.6 cents for natural living string beating & 2-stage bloom!
                const float hDetMul = 1.0f + (0.00048f + 0.00038f * ageAmt + 0.00022f * std::abs(keyRandB));
                const float dLenH = juce::jlimit(6.0f, static_cast<float>(WavetableOscillator::kMaxKsDelay - 6), (wgSr / (f0 * hDetMul)) - calcGd(lpAH1, lpAH2));

                const int dIntV = static_cast<int>(dLenV); const float fracV = dLenV - static_cast<float>(dIntV);
                const int dIntH = static_cast<int>(dLenH); const float fracH = dLenH - static_cast<float>(dIntH);

                // Authentic Hohner Yarn Mute Bar decay curve + 2-stage vertical/horizontal contrast + Key-Off fast yarn damping!
                const float regScale = std::pow(146.83f / std::max(34.0f, f0), 0.42f);
                const float openTau  = (3.35f + 0.45f * woundMix) * regScale;
                const float muteTau  = std::max(0.026f, openTau * (1.0f - 0.972f * std::pow(muteBar, 0.58f)));
                const float effTauV  = damperDown ? std::min(muteTau, 0.044f) : muteTau;
                const float effTauH  = damperDown ? std::min(muteTau * 1.12f, 0.050f) : (muteTau * (1.28f + 0.14f * woundMix));
                const float gLoopV   = std::exp(-1.0f / std::max(1.5f, effTauV * f0));
                const float gLoopH   = std::exp(-1.0f / std::max(1.5f, effTauH * f0));

                // Register-Accurate Physical Dual Magnetic Pickup Geometry on the 60-Key Harp!
                //   P1 (Lower/Rhythm Pickup A): 24.5% (F1 bass) -> 38.0% (E6 treble)
                //   P2 (Upper/Bridge Pickup B, tilted 30 deg): 11.2% (F1 bass) -> 19.0% (E6 treble)
                const float beta1 = 0.245f + 0.135f * note01;
                const float beta2 = 0.112f + 0.078f * note01;
                const int tap1  = juce::jlimit(3, std::max(3, dIntV - 3), static_cast<int>(std::round(static_cast<float>(dIntV) * beta1)));
                const int tap2  = juce::jlimit(3, std::max(3, dIntV - 3), static_cast<int>(std::round(static_cast<float>(dIntV) * beta2)));
                const int tap1b = juce::jlimit(3, std::max(3, dIntV - 3), dIntV - tap1);
                const int tap2b = juce::jlimit(3, std::max(3, dIntV - 3), dIntV - tap2);

                // Authentic Single-Coil Pickup Inductance Peak (5.1..7.8 kHz resonant clarity, rolls off Faraday tilt smoothly!)
                const float coilHz = juce::jlimit(2600.0f, std::min(8800.0f, 0.39f * sr), 4950.0f + 2150.0f * tangentHard + 1350.0f * v.velocity);
                const float coilG  = std::tan(3.14159265f * coilHz * invSr);
                const float cA1 = 1.0f / (1.0f + coilG * (coilG + 0.86f));
                const float cA2 = coilG * cA1;
                const float cA3 = coilG * cA2;

                // Crisp Mechanical Rubber-on-Anvil Snap & Key-Off String Un-Fretting Clack (~1.7-3.4 kHz)
                const float anvHz = juce::jlimit(850.0f, std::min(4800.0f, 0.38f * sr), 1700.0f + 1350.0f * tangentHard + 650.0f * note01);
                const float anvG  = std::tan(3.14159265f * anvHz * invSr);
                const float aA1 = 1.0f / (1.0f + anvG * (anvG + 1.02f));
                const float aA2 = anvG * aA1;
                const float aA3 = anvG * aA2;

                // Authentic Hollow-Cabinet Mechanical Key-Off / Strike Chassis Thump (~195 Hz!)
                const float thmHz = juce::jlimit(120.0f, 320.0f, 175.0f + 75.0f * note01);
                const float thmG  = std::tan(3.14159265f * thmHz * invSr);
                const float tA1 = 1.0f / (1.0f + thmG * (thmG + 0.72f));
                const float tA2 = thmG * tA1;
                const float tA3 = thmG * tA2;

                const float dcAlpha = std::exp(-6.2831853f * 20.0f * invSr);
                const float keyOffDec = std::exp(-invSr / 0.024f);
                const float keyPan = -0.22f + 0.44f * note01;
                const float panL = 1.0f - std::max(0.0f, keyPan);
                const float panR = 1.0f + std::min(0.0f, keyPan);
                const float outScale = 1.44f * keyPoleGain * (0.45f + 0.55f * s.oscALevel);
                const float magProx = 0.25f + 0.17f * v.velocity; // Electromagnetic reluctance proximity factor!
                const float invWgSr = 1.0f / std::max(8000.0f, wgSr);
                const float emfSrScale = wgSr * (1.0f / 48000.0f);       // SR-invariant Faraday dPhi/dt scale!
                const float contactSrScale = 48000.0f * invWgSr;         // SR-invariant Hertzian impulse area!
                const float clavNoiseNorm  = std::sqrt(sr * (1.0f / 48000.0f)); // SR-invariant anvil/key-off noise PSD!

                float* __restrict bufV = v.oscA.getDelayLinePtr();
                float* __restrict bufH = v.oscB.getDelayLinePtr();
                if (bufV == nullptr || bufH == nullptr) continue;
                constexpr int kMask = WavetableOscillator::kMaxKsDelay - 1;
                constexpr int kBridgeMask = ClavD6PreampUnit::kBridgeLen - 1;
                int wp = v.clavWriteIdx & kMask;
                float stepPh = v.clavStepPhase;
                float prevS = v.clavPrevSample, currS = v.clavCurrSample;
                float lpV = v.clavLpV, lpH = v.clavLpH, lpV2 = v.clavLpV2, lpH2 = v.clavLpH2;
                float apVx1 = v.clavApVx1, apVy1 = v.clavApVy1, apVx2 = v.clavApVx2, apVy2 = v.clavApVy2;
                float apHx1 = v.clavApHx1, apHy1 = v.clavApHy1, apHx2 = v.clavApHx2, apHy2 = v.clavApHy2;
                float prevFlux1 = v.clavPrevFlux1, prevFlux2 = v.clavPrevFlux2;
                float cSec = v.clavContactSec;
                const float cDur = v.clavContactDur;
                const float cAmp = v.clavContactAmp;
                float koWgPulse = v.clavKeyOffWgPulse;
                float dcP = v.clavDcPrev, dcO = v.clavDcOut;
                float ic1 = v.clavCoilIc1, ic2 = v.clavCoilIc2;
                float an1 = v.clavAnvil1, an2 = v.clavAnvil2;
                float th1 = v.clavThump1, th2 = v.clavThump2;
                float koEnv = v.clavKeyOffEnv;
                const float koAmp = v.clavKeyOffAmp;
                float ageSec = v.laPcmAge;
                float strEng = v.clavStringEnergy;
                uint32_t rng = v.rngState;
                float bridgeDrive = 0.0f;

                auto stepWaveguide = [&]() noexcept -> float
                {
                    // Vertical polarization loop: 2-Pole Continuous-Time Loss + 2-Stage Cascaded Dispersion Allpass!
                    const int r0V = (wp - dIntV) & kMask;
                    const int r1V = (r0V - 1) & kMask;
                    const float rawV = bufV[r0V] * (1.0f - fracV) + bufV[r1V] * fracV;
                    lpV  = (1.0f - lpAV1) * rawV + lpAV1 * lpV;
                    lpV2 = (1.0f - lpAV2) * lpV  + lpAV2 * lpV2;
                    const float apV1 = apC * lpV2 + apVx1 - apC * apVy1;
                    apVx1 = lpV2; apVy1 = apV1;
                    const float apV2 = apC * apV1 + apVx2 - apC * apVy2;
                    apVx2 = apV1; apVy2 = apV2;

                    // Horizontal polarization loop (bridge-coupled 2-stage decay & stereo bloom!)
                    const int r0H = (wp - dIntH) & kMask;
                    const int r1H = (r0H - 1) & kMask;
                    const float rawH = bufH[r0H] * (1.0f - fracH) + bufH[r1H] * fracH;
                    lpH  = (1.0f - lpAH1) * rawH + lpAH1 * lpH;
                    lpH2 = (1.0f - lpAH2) * lpH  + lpAH2 * lpH2;
                    const float apH1 = apC * lpH2 + apHx1 - apC * apHy1;
                    apHx1 = lpH2; apHy1 = apH1;
                    const float apH2 = apC * apH1 + apHx2 - apC * apHy2;
                    apHx2 = apH1; apHy2 = apH2;

                    // Real Time-Domain Hertzian Rubber-Tangent Compression + Micro-Bounce ("Chatter")!
                    float contactForce = 0.0f;
                    float contactDamp  = 1.0f;
                    if (cSec < cDur * 2.15f && cAmp > 1e-4f)
                    {
                        if (cSec < cDur)
                        {
                            // Primary Hertzian rubber-on-steel impact (sin^2 bell -> woody fleshy punch!)
                            const float u = cSec / std::max(1e-4f, cDur);
                            const float s = std::sin(3.14159265f * u);
                            contactForce = s * s * cAmp * 0.24f * contactSrScale;
                            contactDamp  = 0.94f; // Brief soft rubber absorption during compression
                        }
                        else if (cSec > cDur * 1.32f && cSec < cDur * 2.08f)
                        {
                            // Authentic Hohner rubber-tip micro-bounce ("chatter") colliding with first bridge reflection!
                            const float u = (cSec - cDur * 1.32f) / std::max(1e-4f, cDur * 0.76f);
                            const float s = std::sin(3.14159265f * u);
                            contactForce = -s * s * cAmp * 0.075f * contactSrScale;
                        }
                        cSec += invWgSr;
                    }
                    // Authentic Key-Off Yarn-Capture Impulse inside the pitch-dropping waveguide!
                    if (koWgPulse > 1e-4f)
                    {
                        contactForce += koWgPulse * 0.32f * contactSrScale;
                        koWgPulse *= 0.72f;
                        if (koWgPulse < 1e-4f) koWgPulse = 0.0f;
                    }

                    // Live Polyphonic Sympathetic Bridge Coupling (shared aluminum harp across held voices!)
                    const float symIn = bridgeDrive * 0.0038f;
                    bufV[wp] = (apV2 + 0.015f * apH2) * (gLoopV * contactDamp) + contactForce + symIn;
                    bufH[wp] = (apH2 + 0.015f * apV2) * gLoopH + contactForce * 0.55f + symIn * 0.5f;

                    // 6 mm Magnetic Pole-Piece Spatial Aperture [0.22, 0.56, 0.22] + Dual Pickup Taps!
                    auto tapAp = [&](const float* b, int t) noexcept -> float
                    {
                        const int c = (wp - t) & kMask;
                        return 0.56f * b[c] + 0.22f * (b[(c - 1) & kMask] + b[(c + 1) & kMask]);
                    };
                    const float p1V = tapAp(bufV, tap1) - tapAp(bufV, tap1b);
                    const float p2V = tapAp(bufV, tap2) - tapAp(bufV, tap2b);
                    const float p1H = tapAp(bufH, tap1) - tapAp(bufH, tap1b);
                    const float p2H = tapAp(bufH, tap2) - tapAp(bufH, tap2b);

                    // True Faraday Electromagnetic Induction (V_EMF = -dPhi/dt) + Reluctance Law (1 / (1 - alpha*y)^2)!
                    auto magPickup = [&](float yV, float yH, float& prevFlux) noexcept -> float
                    {
                        const float y = yV * 0.80f + yH * 0.26f;
                        const float prox = juce::jlimit(0.56f, 1.44f, 1.0f - magProx * y);
                        const float lat  = 1.0f + 0.26f * yH * yH;
                        const float flux = (1.0f / (prox * prox * lat)) - 1.0f;
                        const float dFluxDt = (flux - prevFlux) * emfSrScale;
                        prevFlux = flux;
                        // Blend true Faraday induction derivative (metallic single-coil snarl!) + direct flux (warm body!)
                        const float sig = dFluxDt * 0.78f + (y / (prox * prox * lat)) * 0.58f;
                        return std::tanh(sig * 0.88f) * 1.10f;
                    };
                    const float p1 = magPickup(p1V, p1H, prevFlux1);
                    const float p2 = magPickup(p2V, p2H, prevFlux2);

                    wp = (wp + 1) & kMask;

                    if (pickupMode == 0)      return p1 * 0.86f;          // C+A: Lower/Rhythm Pickup Only (warm woody)
                    else if (pickupMode == 1) return p2 * 0.98f;          // C+B: Upper/Bridge Pickup Only (sharp bite)
                    else if (pickupMode == 2) return (p1 + p2) * 0.62f;   // D+A: Both Pickups IN-PHASE (fat balanced)
                    else                      return (p1 - p2) * 1.00f;   // D+B: Both OUT-OF-PHASE (Superstition funk!)
                };

                for (int i = 0; i < activeLen; ++i)
                {
                    const int bIdx = (samplePos + i) & kBridgeMask;
                    bridgeDrive = clavD6Preamp.bridgePrev[static_cast<size_t>(bIdx)];

                    stepPh += wgStepRate;
                    while (stepPh >= 1.0f)
                    {
                        prevS = currS;
                        currS = stepWaveguide();
                        stepPh -= 1.0f;
                    }
                    const float wgOut = prevS + stepPh * (currS - prevS);
                    strEng = std::max(strEng * 0.9992f, std::abs(wgOut));
                    clavD6Preamp.bridgeAccum[static_cast<size_t>(bIdx)] += wgOut;

                    // Authentic Rubber-on-Anvil Attack Snap + Iconic Key-Off Yarn Clack & Chassis Thump!
                    float mechSig = 0.0f;
                    if (ageSec < 0.016f || koEnv > 1e-4f)
                    {
                        float exc = 0.0f;
                        float thumpExc = 0.0f;
                        if (ageSec < 0.0038f)
                        {
                            rng = rng * 1664525u + 1013904223u;
                            const float wn = ((static_cast<float>(rng >> 8) * (1.0f / 8388608.0f)) - 1.0f) * clavNoiseNorm;
                            const float envA = 1.0f - (ageSec / 0.0038f);
                            const float velW = 0.16f + 0.94f * v.velocity;
                            exc      += (0.55f + 0.45f * wn) * envA * envA * velW * (0.55f + 0.45f * tangentHard);
                            thumpExc += envA * envA * velW * (0.28f + 0.16f * woundMix);
                        }
                        if (koEnv > 1e-4f)
                        {
                            // Signature Hohner D6 key-release un-fretting yarn "chik" + mechanical key-return thump!
                            rng = rng * 1664525u + 1013904223u;
                            const float wn = ((static_cast<float>(rng >> 8) * (1.0f / 8388608.0f)) - 1.0f) * clavNoiseNorm;
                            const float pulse = (koEnv > 0.62f) ? ((koEnv - 0.62f) * 2.63f) : 0.0f;
                            exc      += (pulse * 0.65f + wn * koEnv * 0.35f) * koAmp * 0.78f;
                            thumpExc -= pulse * koAmp * 0.48f; // Inverted-phase wooden key-return cabinet thump!
                            koEnv *= keyOffDec;
                        }
                        else
                        {
                            koEnv = 0.0f;
                        }
                        const float v3a = exc - an2;
                        const float v1a = aA1 * an1 + aA2 * v3a;
                        const float v2a = an2 + aA2 * an1 + aA3 * v3a;
                        an1 = 2.0f * v1a - an1;
                        an2 = 2.0f * v2a - an2;

                        const float v3t = thumpExc - th2;
                        const float v1t = tA1 * th1 + tA2 * v3t;
                        const float v2t = th2 + tA2 * th1 + tA3 * v3t;
                        th1 = 2.0f * v1t - th1;
                        th2 = 2.0f * v2t - th2;

                        mechSig = ((v1a * 0.72f + v2a * 0.28f) + v1t * 0.45f) * (0.15f + 0.75f * clickLvl);
                    }

                    // 20 Hz DC blocker + Single-Coil Inductance Resonant Filter
                    const float sigIn = wgOut + mechSig;
                    const float clean = sigIn - dcP + dcAlpha * dcO;
                    dcP = sigIn;
                    dcO = clean;

                    const float v3c = clean - ic2;
                    const float v1c = cA1 * ic1 + cA2 * v3c;
                    const float v2c = ic2 + cA2 * ic1 + cA3 * v3c;
                    ic1 = 2.0f * v1c - ic1;
                    ic2 = 2.0f * v2c - ic2;
                    const float y = (v2c + v1c * 0.20f) * outScale;

                    toFltL[i] = y * panL;
                    toFltR[i] = y * panR;
                    ageSec += invSr;
                }

                auto cleanF = [](float x) noexcept { return (x > -1e3f && x < 1e3f) ? x : 0.0f; };
                v.clavWriteIdx      = wp;
                v.clavStepPhase     = stepPh;
                v.clavPrevSample    = cleanF(prevS);
                v.clavCurrSample    = cleanF(currS);
                v.clavLpV           = cleanF(lpV);   v.clavLpH  = cleanF(lpH);
                v.clavLpV2          = cleanF(lpV2);  v.clavLpH2 = cleanF(lpH2);
                v.clavApVx1         = cleanF(apVx1); v.clavApVy1 = cleanF(apVy1);
                v.clavApVx2         = cleanF(apVx2); v.clavApVy2 = cleanF(apVy2);
                v.clavApHx1         = cleanF(apHx1); v.clavApHy1 = cleanF(apHy1);
                v.clavApHx2         = cleanF(apHx2); v.clavApHy2 = cleanF(apHy2);
                v.clavPrevFlux1     = cleanF(prevFlux1);
                v.clavPrevFlux2     = cleanF(prevFlux2);
                v.clavContactSec    = cSec;
                v.clavKeyOffWgPulse = koWgPulse;
                v.clavDcPrev        = cleanF(dcP);   v.clavDcOut = cleanF(dcO);
                v.clavCoilIc1       = cleanF(ic1);   v.clavCoilIc2 = cleanF(ic2);
                v.clavAnvil1        = cleanF(an1);   v.clavAnvil2 = cleanF(an2);
                v.clavThump1        = cleanF(th1);   v.clavThump2 = cleanF(th2);
                v.clavKeyOffEnv     = (koEnv > 1e-6f) ? koEnv : 0.0f;
                v.clavStringEnergy  = cleanF(strEng);
                v.laPcmAge          = ageSec;
                v.rngState          = rng;

                if (anyBypass)
                {
                    std::fill(bypassL, bypassL + activeLen, 0.0f);
                    std::fill(bypassR, bypassR + activeLen, 0.0f);
                }
            }
            // === DEDICATED 2022 OBERHEIM OB-X8 MODERN FLAGSHIP ANALOG ENGINE (Model_TitanX8!) ===
            //   1) Dual Discrete OB-X / SEM PolyBLEP VCOs (Saw, Pulse/PWM, Saw+Pulse, Pure Triangle)
            //   2) Sub-Sample Hard Sync + Variable OB-X Cross-Mod (X-Mod) + Iconic OSC 2 Detune + 8-Voice Unison
            //   3) ALL 6 Authentic OB-X8 Analog Filters (2x-OS Zero-Delay Feedback!):
            //        0: OB-X Discrete SEM 12dB LP  |  1: OB-Xa/8 CEM3320 24dB LP  |  2: OB-Xa/8 CEM3320 12dB LP
            //        3: OB-X Discrete SEM 12dB HP  |  4: OB-X Discrete SEM 12dB BP|  5: OB-X Discrete SEM 12dB NOTCH
            //   4) Bi-Timbral DOUBLE/SPLIT Layer + Per-Voice Programmable Stereo Panning + VINTAGE Component Spread
            //   5) Dual-Destination LFO (DEPTH 1 -> OSC1/OSC2/FLT, DEPTH 2 -> PWM1/PWM2/VOL) + Velocity & Aftertouch!
            else if (s.synthModel == Model_TitanX8)
            {
                const auto& trig = FastTrigLUT::get();
                const float invSr = 1.0f / std::max(8000.0f, sr);
                auto polyBlep = [](float t, float dt) noexcept -> float
                {
                    if (t < dt) { float x = t / std::max(1e-6f, dt); return x + x - x * x - 1.0f; }
                    if (t > 1.0f - dt) { float x = (t - 1.0f) / std::max(1e-6f, dt); return x * x + x + x + 1.0f; }
                    return 0.0f;
                };
                auto fastTanh = [](float x) noexcept -> float
                {
                    x = juce::jlimit(-2.95f, 2.95f, x);
                    const float x2 = x * x;
                    return x * (27.0f + x2) / (27.0f + 9.0f * x2);
                };

                // 1. Authentic OB-X8 VINTAGE Component Tolerance Spread (per-voice VCO pitch, filter cutoff & gain!)
                const float vintage = juce::jlimit(0.0f, 1.0f, s.vintageDrift);
                const float driftOsc = trig.sin01(v.vintageDriftPhase);
                const float cardPitch1 = std::pow(2.0f, (v.vintagePitchSeed * 9.5f * vintage + driftOsc * 2.8f * vintage) / 1200.0f);
                const float cardPitch2 = std::pow(2.0f, (-v.vintagePitchSeed * 11.0f * vintage - driftOsc * 2.4f * vintage) / 1200.0f);
                const float cardFltMul = 1.0f + v.vintageFilterSeed * 0.16f * vintage;
                const float cardGain   = 1.0f + v.vintageFilterSeed * 0.055f * vintage;

                // 2. Dual-Destination OB-X8 LFO (Sine / Square / S&H)
                const float lfoHz = juce::jlimit(0.08f, 32.0f, s.lfoRate[0]);
                const float dLfo  = lfoHz * invSr;
                const int lfoShp  = juce::jlimit(0, 2, s.lfoShape[0]); // 0=Sine, 1=Square, 2=S&H
                float lfoPh = v.vlStepPhase;
                float shVal = v.vlApPrev;
                float shPrevClk = v.laRingDcL;
                const float lfoNextPh = lfoPh + dLfo * static_cast<float>(activeLen);
                const float curClk = (lfoPh < 0.5f) ? 1.0f : -1.0f;
                if (lfoShp == 2 && curClk > 0.0f && shPrevClk <= 0.0f)
                {
                    v.rngState = v.rngState * 1664525u + 1013904223u;
                    shVal = (static_cast<float>(v.rngState >> 16) / 32768.0f) - 1.0f;
                }
                shPrevClk = curClk;
                float obLfoVal = 0.0f;
                if (lfoShp == 0)      obLfoVal = trig.sin01(lfoPh);
                else if (lfoShp == 1) obLfoVal = (lfoPh < 0.5f) ? 1.0f : -1.0f;
                else                  obLfoVal = shVal;
                v.vlStepPhase = lfoNextPh - std::floor(lfoNextPh);
                v.vlApPrev    = shVal;
                v.laRingDcL   = shPrevClk;

                // Route OB-X8 LFO DEPTH 1 (OSC 1 / OSC 2 / FILTER) & DEPTH 2 (PWM 1 / PWM 2 / VOLUME)
                const float depth1 = juce::jlimit(-1.0f, 1.0f, s.modAmt[2]);
                const float depth2 = juce::jlimit(-1.0f, 1.0f, s.modAmt[3]);
                const int dst1 = s.modDst[2];
                const int dst2 = s.modDst[3];
                const float lfoToOsc1St = (dst1 == ModDst_OscAPitch) ? (obLfoVal * depth1 * 3.5f) : 0.0f;
                const float lfoToOsc2St = (dst1 == ModDst_OscBPitch) ? (obLfoVal * depth1 * 3.5f) : 0.0f;
                const float lfoToFltOct = (dst1 == ModDst_FltCutoff) ? (obLfoVal * depth1 * 2.4f) : 0.0f;
                const float lfoToPwm1   = (dst2 == ModDst_OscAWtPos) ? (obLfoVal * depth2 * 0.42f) : 0.0f;
                const float lfoToPwm2   = (dst2 == ModDst_OscBWtPos) ? (obLfoVal * depth2 * 0.42f) : 0.0f;
                const float lfoToVol    = (dst2 == ModDst_OscALevel) ? (1.0f - std::max(0.0f, depth2) * 0.45f * (0.5f - 0.5f * obLfoVal)) : 1.0f;

                // Aftertouch ("TOUCH") + ModWheel Vibrato & Filter Expression!
                const float effTouch = juce::jlimit(0.0f, 1.0f, std::max(aftertouch, v.mpePressureSmooth));
                const float touchAmt = juce::jlimit(0.0f, 1.0f, s.fltFat);
                const float touchVibSt = trig.sin01(v.vlStepPhase) * effTouch * touchAmt * 0.45f;
                const float touchCutOct = effTouch * touchAmt * 2.6f;

                // 3. Oscillator Frequencies: OSC 1, OSC 2 (+ Iconic CONTROL OSC 2 DETUNE!), Double Layer & Unison!
                // Note: Titan X8 applies its own authentic per-card VINTAGE tolerance directly (zero double-drift when VINTAGE=0!)
                const float obSharedPitch = mpeBendRatio * defaultVibRatio;
                const float oct1Mul  = std::pow(2.0f, static_cast<float>(s.oscAOct) + (s.oscASemi + s.oscAFine * 0.01f + lfoToOsc1St + touchVibSt) / 12.0f);
                const float det2Cent = s.oscADetune * 34.0f; // Iconic OB-X8 OSC 2 DETUNE!
                const float oct2Mul  = std::pow(2.0f, static_cast<float>(s.oscBOct) + (s.oscBSemi + (s.oscBFine + det2Cent) * 0.01f + lfoToOsc2St + touchVibSt) / 12.0f);
                const float f1 = juce::jlimit(18.0f, 0.44f * sr, baseFreq * obSharedPitch * oct1Mul * cardPitch1);
                const float f2 = juce::jlimit(18.0f, 0.44f * sr, baseFreq * obSharedPitch * oct2Mul * cardPitch2);
                const float dP1Base = f1 * invSr;
                const float dP2Base = f2 * invSr;

                const int wave1 = juce::jlimit(0, 3, s.oscAWt); // 0=SAW, 1=PULSE, 2=SAW+PLS, 3=TRIANGLE
                const int wave2 = juce::jlimit(0, 3, s.oscBWt);
                const float basePw = juce::jlimit(0.06f, 0.94f, s.oscAWtPos);
                const float pw1 = juce::jlimit(0.06f, 0.94f, basePw + lfoToPwm1);
                const float pw2 = juce::jlimit(0.06f, 0.94f, basePw + lfoToPwm2);
                const float pwDc1 = 2.0f * pw1 - 1.0f;
                const float pwDc2 = 2.0f * pw2 - 1.0f;
                const bool syncOn = (s.oscAWarpMode == Warp_Sync);
                const float xModAmt = juce::jlimit(0.0f, 1.0f, s.oscAWarpAmt); // OB-X Variable Cross-Mod!
                const bool osc1On = s.oscAOn;
                const bool osc2On = s.oscBOn;
                const float gOsc1 = osc1On ? juce::jlimit(0.0f, 1.0f, s.oscALevel) : 0.0f;
                const float gOsc2 = osc2On ? juce::jlimit(0.0f, 1.0f, s.oscBLevel) : 0.0f;
                const float gNoise = s.noiseOn ? juce::jlimit(0.0f, 1.0f, s.noiseLevel) * 0.34f : 0.0f;

                // Bi-Timbral DOUBLE Layer & SPLIT Mode + Oberheim 8-Voice UNISON Stack!
                const bool doubleOn = s.flt2Parallel;
                const bool splitBass = (s.subOn && v.midiNote < 60);
                const float dblMix = doubleOn ? juce::jlimit(0.0f, 0.85f, s.oscABlend) : (splitBass ? 0.45f : 0.0f);
                const float dblOctMul = std::pow(2.0f, static_cast<float>(s.subOct));
                const float dPLow1 = juce::jlimit(1e-5f, 0.44f, f1 * dblOctMul * 0.9968f * invSr);
                const float dPLow2 = juce::jlimit(1e-5f, 0.44f, f1 * dblOctMul * 1.0034f * invSr);
                const bool uniOn = (s.oscAUnison >= 2);
                static constexpr float kUniCents[4] = { -13.5f, +13.5f, -5.8f, +5.8f };
                float uniDp[4] {};
                if (uniOn)
                {
                    const float uSpread = 0.55f + 0.65f * s.oscADetune + 0.35f * vintage;
                    for (int k = 0; k < 4; ++k)
                        uniDp[k] = juce::jlimit(1e-5f, 0.44f, f1 * std::pow(2.0f, (kUniCents[k] * uSpread) / 1200.0f) * invSr);
                }

                // 4. Filter Modulation (ENV 2 -> Cutoff + Velocity + KBD Keytrack + LFO + Aftertouch + Vintage Card Spread!)
                const float fltEnvAmt = juce::jlimit(-1.0f, 1.0f, s.modAmt[0]);
                const float veloAmt   = juce::jlimit(0.0f, 1.0f, s.modAmt[1]);
                const float ktOct     = (static_cast<float>(v.midiNote) - 60.0f) / 12.0f;
                const float ktMul     = std::pow(2.0f, ktOct * juce::jlimit(0.0f, 1.0f, s.fltKeytrack));
                const float velFltMul = std::pow(2.0f, (v.velocity - 0.62f) * veloAmt * 2.5f);
                const float envCutMul = std::pow(2.0f, envVal[1] * fltEnvAmt * 4.8f);
                const float cutHz = juce::jlimit(24.0f, std::min(19800.0f, 0.42f * sr),
                                                 s.fltCutoff * ktMul * velFltMul * envCutMul * cardFltMul
                                                 * std::pow(2.0f, lfoToFltOct + touchCutOct));

                const int fltType = juce::jlimit(0, 5, s.fltMode); // 0=SEM LP, 1=CEM 24 LP, 2=CEM 12 LP, 3=SEM HP, 4=SEM BP, 5=SEM NOTCH
                const float resVal = juce::jlimit(0.0f, 0.92f, s.fltRes * (1.0f + v.vintageFilterSeed * 0.04f * vintage));
                const float drvAmt = juce::jlimit(0.0f, 1.0f, s.fltDrive);
                const float preDrv = 1.0f + drvAmt * 1.65f;

                // 2x-Oversampled Filter Coefficients (100% SR-invariant across 44.1 / 96 / 192 kHz + per-sample smoothing!)
                const float g2xTarget = std::tan(3.14159265f * cutHz / (2.0f * sr));
                float g2x = (v.smoothCtrlA < 0.0f) ? g2xTarget : v.smoothCtrlA;
                const float dG2x = (g2xTarget - g2x) / static_cast<float>(std::max(1, activeLen));
                const float semDamp = juce::jlimit(0.09f, 1.90f, 1.72f - 1.63f * std::pow(resVal, 0.72f));
                const float kRes4 = resVal * 3.82f; // CEM3320 4-pole self-oscillation edge
                const float kRes2 = resVal * 1.78f; // CEM3320 2-pole smooth OB-Xa resonance
                const float cemComp = (fltType == 1) ? (1.0f + 0.42f * resVal) : (1.0f + 0.20f * resVal);
                const float dcAlpha = std::exp(-6.2831853f * 18.0f * invSr);
                // Nyquist-aware X-Mod KLS prevents upper-octave OB-X cross-mod sideband foldover!
                const float xModKls = 1.0f / (1.0f + (f1 + f2) / (0.24f * sr));
                const float effXMod = xModAmt * xModKls;
                const float obNoiseNorm = std::sqrt(sr * (1.0f / 48000.0f));

                // 5. Programmable Per-Voice Oberheim Stereo Panning (8 voice cards spread wide!)
                static constexpr float kObX8Pan[8] = { -0.84f, +0.84f, -0.56f, +0.56f, -0.28f, +0.28f, -0.70f, +0.70f };
                const float panSpread = juce::jlimit(0.0f, 1.0f, s.oscAWidth);
                const float vPan = kObX8Pan[vIdx & 7u] * panSpread * 0.78f;
                const float panL = 1.0f - std::max(0.0f, vPan);
                const float panR = 1.0f + std::min(0.0f, vPan);
                const float velAmp = (1.0f - 0.68f * veloAmt) + 0.68f * veloAmt * v.velocity;
                const float masterScale = 0.86f * cardGain * velAmp * lfoToVol / (1.0f + drvAmt * 0.35f);

                auto evalObWave = [&](int w, float ph, float dt, float pw, float pwDc) noexcept -> float
                {
                    if (w == 0) // Discrete OB-X Sawtooth
                        return (2.0f * ph - 1.0f - polyBlep(ph, dt)) * 0.86f;
                    if (w == 1) // Discrete OB-X Pulse / PWM
                    {
                        float q = (ph < pw ? 1.0f : -1.0f) + polyBlep(ph, dt);
                        float p2 = ph - pw; if (p2 < 0.0f) p2 += 1.0f;
                        return (q - polyBlep(p2, dt) - pwDc) * 0.76f;
                    }
                    if (w == 2) // Saw + Pulse combined (fat Oberheim brass!)
                    {
                        float saw = (2.0f * ph - 1.0f - polyBlep(ph, dt));
                        float q = (ph < pw ? 1.0f : -1.0f) + polyBlep(ph, dt);
                        float p2 = ph - pw; if (p2 < 0.0f) p2 += 1.0f;
                        float pls = q - polyBlep(p2, dt) - pwDc;
                        return (saw * 0.56f + pls * 0.48f) * 0.82f;
                    }
                    // Pure Triangle (OB-X8 Saw+Pulse Triangle mode!)
                    return ((ph < 0.25f) ? (4.0f * ph) : ((ph < 0.75f) ? (2.0f - 4.0f * ph) : (4.0f * ph - 4.0f))) * 0.92f;
                };

                float ph1 = v.dx7Fb1, ph2 = v.dx7Fb2;
                float phL1 = v.laRingPrevL, phL2 = v.laRingPrevR;
                float sL0 = v.ssm2044[0],  sL1 = v.ssm2044[1],  sL2 = v.ssm2044[2],  sL3 = v.ssm2044[3];
                float sR0 = v.ssm2044R[0], sR1 = v.ssm2044R[1], sR2 = v.ssm2044R[2], sR3 = v.ssm2044R[3];
                float dcXL = v.ssmPrevIn,  dcXR = v.ssmPrevInR;
                float dcYL = v.vlPrevSample, dcYR = v.vlCurrSample;
                float prevXL = v.smoothCtrlC, prevXR = v.smoothCtrlD;
                uint32_t rng = v.rngState;

                for (int i = 0; i < activeLen; ++i)
                {
                    g2x += dG2x; // Click-free per-sample OB-X8 SEM / CEM3320 cutoff sweep!
                    const float svfA1 = 1.0f / (1.0f + g2x * (g2x + semDamp));
                    const float svfA2 = g2x * svfA1;
                    const float svfA3 = g2x * svfA2;
                    const float ladA  = g2x / (1.0f + g2x);

                    // Pure triangle carrier from OSC 2 for authentic OB-X variable Cross-Mod (X-Mod)!
                    const float o2Tri = (ph2 < 0.25f) ? (4.0f * ph2) : ((ph2 < 0.75f) ? (2.0f - 4.0f * ph2) : (4.0f * ph2 - 4.0f));
                    const float xModPh = (effXMod > 0.004f) ? (ph1 + o2Tri * effXMod * 0.34f) : ph1;
                    const float ph1Eval = xModPh - std::floor(xModPh);
                    const float o1 = (gOsc1 > 0.001f) ? (evalObWave(wave1, ph1Eval, dP1Base, pw1, pwDc1) * gOsc1) : 0.0f;
                    const float o2 = (gOsc2 > 0.001f) ? (evalObWave(wave2, ph2, dP2Base, pw2, pwDc2) * gOsc2) : 0.0f;

                    float nz = 0.0f;
                    if (gNoise > 0.001f)
                    {
                        rng = rng * 1664525u + 1013904223u;
                        nz = ((static_cast<float>(rng >> 8) * (1.0f / 8388608.0f)) - 1.0f) * gNoise * obNoiseNorm;
                    }

                    float mixL = (o1 + o2 * 0.92f + nz) * 0.54f * panL;
                    float mixR = (o1 + o2 * 0.92f + nz) * 0.54f * panR;

                    // Optional 8-Voice Oberheim UNISON stereo stack!
                    if (uniOn)
                    {
                        float uL = 0.0f, uR = 0.0f;
                        for (int k = 0; k < 4; ++k)
                        {
                            float sp = v.dx7Phase[static_cast<size_t>(k)];
                            const float sw = (2.0f * sp - 1.0f - polyBlep(sp, uniDp[k])) * 0.78f;
                            if ((k & 1) == 0) { uL += sw * 0.85f; uR += sw * 0.15f; }
                            else              { uL += sw * 0.15f; uR += sw * 0.85f; }
                            sp += uniDp[k]; if (sp >= 1.0f) sp -= 1.0f;
                            v.dx7Phase[static_cast<size_t>(k)] = sp;
                        }
                        mixL = mixL * 0.62f + uL * 0.26f;
                        mixR = mixR * 0.62f + uR * 0.26f;
                    }

                    // Optional Bi-Timbral DOUBLE / SPLIT Layer (counter-panned warm octave stereo pair!)
                    if (dblMix > 0.005f)
                    {
                        const float lA = (2.0f * phL1 - 1.0f - polyBlep(phL1, dPLow1)) * 0.76f;
                        const float lB = (2.0f * phL2 - 1.0f - polyBlep(phL2, dPLow2)) * 0.76f;
                        mixL = mixL * (1.0f - 0.24f * dblMix) + (lA * 0.72f + lB * 0.28f) * (dblMix * 0.52f);
                        mixR = mixR * (1.0f - 0.24f * dblMix) + (lB * 0.72f + lA * 0.28f) * (dblMix * 0.52f);
                    }

                    // 2x-Oversampled Dual-Architecture OB-X8 Filter (True 2x upsample/decimate + SR-invariant continuous-time SEM/CEM!)
                    float yL = 0.0f, yR = 0.0f;
                    const float xL = fastTanh(mixL * preDrv);
                    const float xR = fastTanh(mixR * preDrv);
                    const float xOsL[2] = { 0.5f * (prevXL + xL), xL }; prevXL = xL;
                    const float xOsR[2] = { 0.5f * (prevXR + xR), xR }; prevXR = xR;
                    if (fltType == 1) // OB-Xa / OB-8 Curtis CEM3320 24dB 4-Pole TPT Ladder!
                    {
                        for (int os = 0; os < 2; ++os)
                        {
                            const float uL = fastTanh(xOsL[os] - kRes4 * fastTanh(sL3 * 1.02f));
                            const float v0L = (uL  - sL0) * ladA; const float t0L = v0L + sL0; sL0 = t0L + v0L;
                            const float v1L = (t0L - sL1) * ladA; const float t1L = v1L + sL1; sL1 = t1L + v1L;
                            const float v2L = (t1L - sL2) * ladA; const float t2L = v2L + sL2; sL2 = t2L + v2L;
                            const float v3L = (t2L - sL3) * ladA; const float t3L = v3L + sL3; sL3 = t3L + v3L;
                            yL += 0.5f * t3L;

                            const float uR = fastTanh(xOsR[os] - kRes4 * fastTanh(sR3 * 1.02f));
                            const float v0R = (uR  - sR0) * ladA; const float t0R = v0R + sR0; sR0 = t0R + v0R;
                            const float v1R = (t0R - sR1) * ladA; const float t1R = v1R + sR1; sR1 = t1R + v1R;
                            const float v2R = (t1R - sR2) * ladA; const float t2R = v2R + sR2; sR2 = t2R + v2R;
                            const float v3R = (t2R - sR3) * ladA; const float t3R = v3R + sR3; sR3 = t3R + v3R;
                            yR += 0.5f * t3R;
                        }
                        yL *= cemComp;
                        yR *= cemComp;
                    }
                    else if (fltType == 2) // OB-Xa / OB-8 Curtis CEM3320 12dB 2-Pole TPT Lowpass!
                    {
                        for (int os = 0; os < 2; ++os)
                        {
                            const float uL = fastTanh(xOsL[os] - kRes2 * fastTanh(sL1 * 1.02f));
                            const float v0L = (uL  - sL0) * ladA; const float t0L = v0L + sL0; sL0 = t0L + v0L;
                            const float v1L = (t0L - sL1) * ladA; const float t1L = v1L + sL1; sL1 = t1L + v1L;
                            yL += 0.5f * t1L;

                            const float uR = fastTanh(xOsR[os] - kRes2 * fastTanh(sR1 * 1.02f));
                            const float v0R = (uR  - sR0) * ladA; const float t0R = v0R + sR0; sR0 = t0R + v0R;
                            const float v1R = (t0R - sR1) * ladA; const float t1R = v1R + sR1; sR1 = t1R + v1R;
                            yR += 0.5f * t1R;
                        }
                        yL *= cemComp;
                        yR *= cemComp;
                    }
                    else // Discrete OB-X SEM 12dB State-Variable Filter (0=LP, 3=HP, 4=BP, 5=NOTCH) — 100% SR-invariant continuous-time OTA saturation!
                    {
                        for (int os = 0; os < 2; ++os)
                        {
                            const float xiL = xOsL[os];
                            const float v3L = xiL - sL1;
                            const float v1L = svfA1 * sL0 + svfA2 * v3L;
                            const float v2L = sL1 + svfA2 * sL0 + svfA3 * v3L;
                            const float nlL = std::min(0.32f, g2x * 0.11f * (v1L * v1L / (1.0f + 0.5f * v1L * v1L)));
                            sL0 = (2.0f * v1L - sL0) * (1.0f - nlL); sL1 = 2.0f * v2L - sL1;
                            const float hpL = xiL - semDamp * v1L - v2L;

                            const float xiR = xOsR[os];
                            const float v3R = xiR - sR1;
                            const float v1R = svfA1 * sR0 + svfA2 * v3R;
                            const float v2R = sR1 + svfA2 * sR0 + svfA3 * v3R;
                            const float nlR = std::min(0.32f, g2x * 0.11f * (v1R * v1R / (1.0f + 0.5f * v1R * v1R)));
                            sR0 = (2.0f * v1R - sR0) * (1.0f - nlR); sR1 = 2.0f * v2R - sR1;
                            const float hpR = xiR - semDamp * v1R - v2R;

                            if (fltType == 0)      { yL += 0.5f * v2L;          yR += 0.5f * v2R; }
                            else if (fltType == 3) { yL += 0.5f * hpL;          yR += 0.5f * hpR; }
                            else if (fltType == 4) { yL += 0.5f * v1L * 1.28f;  yR += 0.5f * v1R * 1.28f; }
                            else                   { yL += 0.5f * (v2L + hpL);  yR += 0.5f * (v2R + hpR); }
                        }
                    }

                    // 18 Hz DC Blocker
                    dcYL = yL - dcXL + dcAlpha * dcYL; dcXL = yL;
                    dcYR = yR - dcXR + dcAlpha * dcYR; dcXR = yR;
                    toFltL[i] = dcYL * masterScale;
                    toFltR[i] = dcYR * masterScale;

                    // Advance OSC 1 (with Nyquist-safe OB-X 1V/Oct Expo Cross-Mod from OSC 2 Triangle!) & OSC 2 (Sub-Sample Hard Sync!)
                    const float xModMul = (effXMod > 0.004f) ? std::exp2(o2Tri * effXMod * 2.2f) : 1.0f;
                    const float effDp1  = juce::jlimit(1e-5f, 0.45f, dP1Base * xModMul);
                    ph1 += effDp1;
                    bool wrapped1 = false;
                    if (ph1 >= 1.0f) { ph1 -= std::floor(ph1); wrapped1 = true; }
                    if (syncOn && wrapped1)
                        ph2 = std::min(0.99f, ph1 * (dP2Base / std::max(1e-5f, effDp1)));
                    else
                    {
                        ph2 += dP2Base;
                        if (ph2 >= 1.0f) ph2 -= 1.0f;
                    }
                    phL1 += dPLow1; if (phL1 >= 1.0f) phL1 -= 1.0f;
                    phL2 += dPLow2; if (phL2 >= 1.0f) phL2 -= 1.0f;
                }

                auto cleanF = [](float x) noexcept { return (x > -1e3f && x < 1e3f) ? x : 0.0f; };
                v.dx7Fb1 = ph1; v.dx7Fb2 = ph2;
                v.laRingPrevL = phL1; v.laRingPrevR = phL2;
                v.ssm2044[0]  = cleanF(sL0); v.ssm2044[1]  = cleanF(sL1); v.ssm2044[2]  = cleanF(sL2); v.ssm2044[3]  = cleanF(sL3);
                v.ssm2044R[0] = cleanF(sR0); v.ssm2044R[1] = cleanF(sR1); v.ssm2044R[2] = cleanF(sR2); v.ssm2044R[3] = cleanF(sR3);
                v.ssmPrevIn   = cleanF(dcXL); v.ssmPrevInR   = cleanF(dcXR);
                v.vlPrevSample= cleanF(dcYL); v.vlCurrSample = cleanF(dcYR);
                v.smoothCtrlA = g2xTarget; v.smoothCtrlC = cleanF(prevXL); v.smoothCtrlD = cleanF(prevXR);
                v.rngState    = rng;

                if (anyBypass)
                {
                    std::fill(bypassL, bypassL + activeLen, 0.0f);
                    std::fill(bypassR, bypassR + activeLen, 0.0f);
                }
            }
            // === DEDICATED 2018 MOOG GRANDMOTHER SEMI-MODULAR ANALOG ENGINE (Model_GrandM!) ===
            // Authentic Moog Heritage Circuit Stack:
            //   1) Dual Minimoog / 921B Discrete VCOs (Tri / Saw / Square / Narrow Pulse) + Sub-Sample Hard Sync (OSC 2 -> OSC 1!)
            //   2) True Audio-Rate Modulation Oscillator (0.07 Hz LFO .. 850 Hz Audio-Rate Linear/Expo FM + Filter FM + PWM + S&H!)
            //   3) Authentic Moog CP3 Asymmetric Discrete-Transistor Mixer Overdrive (warm 2nd-harmonic crunch & bus compression!)
            //   4) Utilities -6 dB/oct Static High-Pass Filter + Bipolar Attenuverter + 6 Semi-Modular Quick-Patches!
            //   5) 2x-Oversampled Moog 904A 24 dB/oct Nonlinear Transistor Ladder Filter (self-oscillation + bipolar 911 ENV AMT + KB TRACK!)
            //   6) Moog 911 ADSR Envelope + VCA Modes (ENV / KB RLS / DRONE) -> Master Built-In Moog 905 3-Spring Reverb Tank!
            else if (s.synthModel == Model_GrandM)
            {
                const auto& trig = FastTrigLUT::get();
                const float invSr = 1.0f / std::max(8000.0f, sr);
                auto polyBlep = [](float t, float dt) noexcept -> float
                {
                    if (t < dt) { float x = t / std::max(1e-6f, dt); return x + x - x * x - 1.0f; }
                    if (t > 1.0f - dt) { float x = (t - 1.0f) / std::max(1e-6f, dt); return x * x + x + x + 1.0f; }
                    return 0.0f;
                };
                auto fastTanh = [](float x) noexcept -> float
                {
                    x = juce::jlimit(-2.95f, 2.95f, x);
                    const float x2 = x * x;
                    return x * (27.0f + x2) / (27.0f + 9.0f * x2);
                };

                // 1. Subtle 921B Analog Drift (0 when VINTAGE=0 for exact concert calibration!)
                const float vnt = juce::jlimit(0.0f, 1.0f, s.vintageDrift);
                const float driftOsc = trig.sin01(v.vintageDriftPhase);
                const float gmDrift1 = std::pow(2.0f, (v.vintagePitchSeed * 5.0f * vnt + driftOsc * 1.8f * vnt) / 1200.0f);
                const float gmDrift2 = std::pow(2.0f, (-v.vintagePitchSeed * 5.5f * vnt - driftOsc * 1.6f * vnt) / 1200.0f);
                const float gmSharedPitch = mpeBendRatio * defaultVibRatio;

                // 2. Semi-Modular Patch Bay Mode (flt_mode 0..5) + Bipolar Utilities Attenuverter (osca_blend 0..1 -> -1..+1!)
                //    0=NORMALLED | 1=AUDIO-RATE MOD->OSC2 FM | 2=CP3 FEEDBACK LOOP | 3=S&H->CUTOFF | 4=911 ENV->OSC2 PITCH | 5=REVERB PRE-FLT
                const int patchMode = juce::jlimit(0, 5, s.fltMode);
                const float atten = (juce::jlimit(0.0f, 1.0f, s.oscABlend) - 0.5f) * 2.0f;

                // 3. True Audio-Rate Modulation Oscillator (0.07 Hz LFO up to 1.3 kHz Audio-Rate FM!)
                const float rawRate = juce::jlimit(0.05f, 25.0f, s.lfoRate[0]);
                float modHz = (rawRate <= 12.0f) ? rawRate : (12.0f * std::pow(2.0f, (rawRate - 12.0f) * 0.48f));
                if (patchMode == 1)
                    modHz = std::max(modHz, baseFreq * (0.5f + 1.5f * std::abs(atten)));
                modHz = juce::jlimit(0.07f, std::min(1300.0f, 0.30f * sr), modHz);
                const float dMod = modHz * invSr;
                const int modShp = juce::jlimit(0, 8, s.lfoShape[0]); // Matches Parameters.h 0..8: Sine, Tri, SawUp, SawDn, Sqr, S&H, Pluck, Pump, Stepped!

                const float mwScale = 1.0f + effModWheel * 0.95f;
                const float pitchModAmt = juce::jlimit(0.0f, 1.0f, std::abs(s.modAmt[0])) * mwScale;
                const float cutModAmt   = juce::jlimit(0.0f, 1.0f, std::abs(s.modAmt[1])) * mwScale;
                const float pwModAmt    = juce::jlimit(0.0f, 1.0f, std::abs(s.modAmt[2])) * mwScale;
                const float envFltAmt   = juce::jlimit(-1.0f, 1.0f, s.modAmt[3]); // Bipolar 911 ENV AMT (-1..+1!)

                // 4. Dual Minimoog / 921B Oscillator Setup + Sub-Sample Hard Sync (FULL -3..+3 Octave & 0..9 Waveforms!)
                const float o1OctMul = std::pow(2.0f, static_cast<float>(juce::jlimit(-3, 3, s.oscAOct)) + (s.oscASemi + s.oscAFine * 0.01f) / 12.0f);
                const float envToO2St = (patchMode == 4) ? (env0Buf[0] * (18.0f * (std::abs(atten) > 0.1f ? atten : 0.75f))) : 0.0f;
                const float o2OctMul = std::pow(2.0f, static_cast<float>(juce::jlimit(-3, 3, s.oscBOct)) + (s.oscBSemi + s.oscBFine * 0.01f + envToO2St) / 12.0f);
                const float f1Base = juce::jlimit(18.0f, 0.44f * sr, baseFreq * gmSharedPitch * o1OctMul * gmDrift1);
                const float f2Base = juce::jlimit(18.0f, 0.44f * sr, baseFreq * gmSharedPitch * o2OctMul * gmDrift2);
                const float dP1Base = f1Base * invSr;
                const float dP2Base = f2Base * invSr;
                const int w1 = juce::jlimit(0, 9, s.oscAWt); // 0=TRI, 1=SAW, 2=SQR, 3=PULSE, 4..9=Moog Hybrids (zero dead knob travel!)
                const int w2 = juce::jlimit(0, 9, s.oscBWt);
                const float basePw = juce::jlimit(0.08f, 0.92f, s.oscAWtPos);
                const bool syncOn = (s.oscAWarpMode == Warp_Sync);

                // 5. Authentic Moog CP3 Discrete-Transistor Mixer Gains (above 0.55 drives hot asymmetric CP3 crunch!)
                const float gO1 = s.oscAOn ? juce::jlimit(0.0f, 1.0f, s.oscALevel) : 0.0f;
                const float gO2 = s.oscBOn ? juce::jlimit(0.0f, 1.0f, s.oscBLevel) : 0.0f;
                const float gNz = (s.noiseOn || s.noiseLevel > 0.01f) ? juce::jlimit(0.0f, 1.0f, s.noiseLevel) * 0.52f : 0.0f;
                const float cp3Drive = 0.85f + juce::jlimit(0.0f, 1.0f, s.fltDrive) * 4.80f
                                     + std::max(0.0f, (gO1 + gO2 + gNz) - 0.50f) * 2.80f;
                const float cp3FbAmt = (patchMode == 2) ? (0.48f + 0.36f * std::abs(atten)) : 0.0f;
                const float fmAudioAmt = (patchMode == 1) ? (0.42f + 0.45f * std::abs(atten)) : 0.0f;

                // 6. Utilities -6 dB/oct Static High-Pass Filter + 904A 24 dB/oct Transistor Ladder Filter!
                const float hpHz = juce::jlimit(18.0f, 2400.0f, s.flt2Cutoff);
                const float hpAlpha = std::exp(-6.2831853f * hpHz * invSr);
                const float ktOct = (static_cast<float>(v.midiNote) - 60.0f) / 12.0f;
                const float ktMul = std::pow(2.0f, ktOct * juce::jlimit(0.0f, 1.0f, s.fltKeytrack));
                // Map APVTS flt_res (0.0..0.90) to normalized 0..1 so 904A ladder sings cleanly at self-oscillation (>0.82)!
                const float resNorm = juce::jlimit(0.0f, 1.0f, s.fltRes * (1.0f / 0.90f));
                const float kLad = resNorm * 4.85f;
                const float ladComp = 1.0f + 0.62f * resNorm;
                const float dcAlpha = std::exp(-6.2831853f * 18.0f * invSr);

                // 7. VCA Mode: 0=ENV (911 ADSR), 1=KB RLS (instant gate + release tail), 2=DRONE (open drone while held!)
                const int vcaMode = juce::jlimit(0, 2, s.flt2Mode);
                const float kbRelCoeff = std::exp(-1.0f / std::max(1.0f, std::max(0.015f, s.envR[0]) * sr));
                const float kbAtkCoeff = 1.0f - std::exp(-1.0f / std::max(1.0f, 0.0025f * sr));

                auto evalMoogWave = [&](int w, float ph, float dt, float pw, float pwDc) noexcept -> float
                {
                    if (w == 0) // Pure Moog Triangle
                        return ((ph < 0.25f) ? (4.0f * ph) : ((ph < 0.75f) ? (2.0f - 4.0f * ph) : (4.0f * ph - 4.0f))) * 0.94f;
                    if (w == 1) // Warm Moog 921B Sawtooth
                        return (2.0f * ph - 1.0f - polyBlep(ph, dt)) * 0.88f;
                    if (w == 2) // Fat Moog Square
                    {
                        const float d = juce::jlimit(0.10f, 0.90f, 0.50f + (pw - basePw));
                        float q = (ph < d ? 1.0f : -1.0f) + polyBlep(ph, dt);
                        float p2 = ph - d; if (p2 < 0.0f) p2 += 1.0f;
                        return (q - polyBlep(p2, dt) - (2.0f * d - 1.0f)) * 0.80f;
                    }
                    if (w == 3) // Narrow Pulse / PWM
                    {
                        const float npw = juce::jlimit(0.07f, 0.88f, pw * 0.72f);
                        float q = (ph < npw ? 1.0f : -1.0f) + polyBlep(ph, dt);
                        float p2 = ph - npw; if (p2 < 0.0f) p2 += 1.0f;
                        return (q - polyBlep(p2, dt) - (2.0f * npw - 1.0f) + 0.0f * pwDc) * 0.82f;
                    }
                    if (w == 4) // Classic Minimoog Sharkfin (Triangle + Sawtooth hybrid!)
                    {
                        const float tri = (ph < 0.25f) ? (4.0f * ph) : ((ph < 0.75f) ? (2.0f - 4.0f * ph) : (4.0f * ph - 4.0f));
                        const float saw = 2.0f * ph - 1.0f - polyBlep(ph, dt);
                        return (tri * 0.55f + saw * 0.45f) * 0.90f;
                    }
                    if (w == 5) // Saw + Square (Fat dual-wave brass!)
                    {
                        const float saw = 2.0f * ph - 1.0f - polyBlep(ph, dt);
                        float q = (ph < 0.5f ? 1.0f : -1.0f) + polyBlep(ph, dt);
                        float p2 = ph - 0.5f; if (p2 < 0.0f) p2 += 1.0f;
                        return (saw * 0.54f + (q - polyBlep(p2, dt)) * 0.46f) * 0.84f;
                    }
                    if (w == 6) // Ultra-Narrow 14% Nasal Pulse (funky clav/reed edge!)
                    {
                        const float npw = juce::jlimit(0.07f, 0.26f, 0.14f + (pw - basePw) * 0.35f);
                        float q = (ph < npw ? 1.0f : -1.0f) + polyBlep(ph, dt);
                        float p2 = ph - npw; if (p2 < 0.0f) p2 += 1.0f;
                        return (q - polyBlep(p2, dt) - (2.0f * npw - 1.0f)) * 0.86f;
                    }
                    if (w == 7) // Double-Speed Octave Saw + Fundamental Tri
                    {
                        float ph2x = ph + ph; if (ph2x >= 1.0f) ph2x -= 1.0f;
                        const float saw2 = 2.0f * ph2x - 1.0f - polyBlep(ph2x, std::min(0.45f, dt * 2.0f));
                        return (trig.sin01(ph) * 0.58f + saw2 * 0.42f) * 0.88f;
                    }
                    if (w == 8) // Hollow Double-Notch Pulse (PolyBLEP anti-aliased on all 4 edges!)
                    {
                        float pA = (ph < 0.22f || (ph > 0.50f && ph < 0.72f)) ? 1.0f : -1.0f;
                        pA += polyBlep(ph, dt);
                        float t1 = ph - 0.22f; if (t1 < 0.0f) t1 += 1.0f; pA -= polyBlep(t1, dt);
                        float t2 = ph - 0.50f; if (t2 < 0.0f) t2 += 1.0f; pA += polyBlep(t2, dt);
                        float t3 = ph - 0.72f; if (t3 < 0.0f) t3 += 1.0f; pA -= polyBlep(t3, dt);
                        return pA * 0.72f;
                    }
                    // 9: West-Coast Wavefolded Triangle!
                    const float tri = (ph < 0.25f) ? (4.0f * ph) : ((ph < 0.75f) ? (2.0f - 4.0f * ph) : (4.0f * ph - 4.0f));
                    return trig.sin01(0.25f + tri * 0.38f) * 0.90f;
                };

                float ph1 = v.dx7Fb1, ph2 = v.dx7Fb2;
                float modPh = v.vlStepPhase;
                float shVal = v.vlApPrev, shPrevClk = v.laRingDcL;
                float hpY = v.laRingPrevL, hpPrevX = v.laRingPrevR;
                float fbTap = v.dx7Phase[0];
                float kbGate = v.dx7Phase[1];
                float s0 = v.ssm2044[0], s1 = v.ssm2044[1], s2 = v.ssm2044[2], s3 = v.ssm2044[3];
                float dcX = v.ssmPrevIn, dcY = v.vlPrevSample;
                float prevRawMix = v.smoothCtrlC, prevFltIn = v.smoothCtrlD;
                uint32_t rng = v.rngState;
                const float outScale = 1.34f / (1.0f + 0.14f * std::max(0.0f, cp3Drive - 0.85f));
                const float gmNoiseNorm = std::sqrt(sr * (1.0f / 48000.0f));
                const float fmAudioKls  = fmAudioAmt / (1.0f + (f2Base + modHz) / (0.24f * sr));
                const float kLadZdf = resNorm * 4.35f; // TPT/ZDF nonlinear transistor ladder self-oscillates cleanly above 0.82!

                for (int i = 0; i < activeLen; ++i)
                {
                    const float curClk = (modPh < 0.5f) ? 1.0f : -1.0f;
                    if (curClk > 0.0f && shPrevClk <= 0.0f)
                    {
                        rng = rng * 1664525u + 1013904223u;
                        shVal = (static_cast<float>(rng >> 16) / 32768.0f) - 1.0f;
                    }
                    shPrevClk = curClk;

                    float modSig = 0.0f;
                    if (modShp == 0)      modSig = trig.sin01(modPh);
                    else if (modShp == 1) modSig = (modPh < 0.25f) ? (4.0f * modPh) : ((modPh < 0.75f) ? (2.0f - 4.0f * modPh) : (4.0f * modPh - 4.0f));
                    else if (modShp == 2) modSig = 2.0f * modPh - 1.0f;
                    else if (modShp == 3) modSig = 1.0f - 2.0f * modPh;
                    else if (modShp == 4) modSig = (modPh < 0.5f) ? 1.0f : -1.0f;
                    else if (modShp == 5) modSig = shVal;
                    else if (modShp == 6) { float t = 1.0f - modPh; modSig = t * t * 2.0f - 1.0f; }
                    else if (modShp == 7) { float t = modPh * modPh; modSig = t * 2.0f - 1.0f; }
                    else                  modSig = shVal;
                    modPh += dMod;
                    if (modPh >= 1.0f) modPh -= std::floor(modPh);

                    const float effPw = juce::jlimit(0.07f, 0.93f, basePw + modSig * pwModAmt * 0.40f);
                    const float effPwDc = 2.0f * effPw - 1.0f;

                    const float pitchFmMul = (pitchModAmt > 0.002f) ? std::exp2(modSig * pitchModAmt * 1.15f) : 1.0f;
                    const float o2LinFmPh = (fmAudioKls > 0.002f) ? (ph2 + modSig * fmAudioKls * 0.36f) : ph2;
                    const float ph2Eval = o2LinFmPh - std::floor(o2LinFmPh);

                    const float dp1 = juce::jlimit(1e-5f, 0.45f, dP1Base * pitchFmMul);
                    const float dp2 = juce::jlimit(1e-5f, 0.45f, dP2Base * pitchFmMul * (1.0f + modSig * fmAudioKls * 0.85f));

                    const float o1 = (gO1 > 0.001f) ? (evalMoogWave(w1, ph1, dp1, effPw, effPwDc) * gO1) : 0.0f;
                    const float o2 = (gO2 > 0.001f) ? (evalMoogWave(w2, ph2Eval, dp2, effPw, effPwDc) * gO2) : 0.0f;
                    float nz = 0.0f;
                    if (gNz > 0.001f)
                    {
                        rng = rng * 1664525u + 1013904223u;
                        nz = ((static_cast<float>(rng >> 8) * (1.0f / 8388608.0f)) - 1.0f) * gNz * gmNoiseNorm;
                    }

                    // 2x-Oversampled Authentic Moog CP3 Asymmetric Discrete-Transistor Mixer Stage (eliminates clipping foldover!)
                    const float rawMix = (o1 + o2 + nz + fbTap * cp3FbAmt) * 0.62f;
                    const float hotAmt = std::max(0.0f, cp3Drive - 1.15f);
                    auto evalCp3 = [&](float rm) noexcept -> float
                    {
                        const float asymPush = rm * cp3Drive;
                        const float asymShaped = (asymPush >= 0.0f)
                            ? fastTanh(asymPush * (1.0f + 0.45f * std::min(2.5f, hotAmt)))
                            : (fastTanh(asymPush * 0.72f) * 0.88f);
                        float cOut = fastTanh(asymPush);
                        if (hotAmt > 0.01f)
                        {
                            float foldPh = juce::jlimit(-0.48f, 0.48f, asymPush * 0.295f);
                            if (foldPh < 0.0f) foldPh += 1.0f;
                            cOut = asymShaped + 0.16f * std::min(1.0f, hotAmt * 0.25f) * trig.sin01(foldPh);
                        }
                        return cOut;
                    };
                    const float cp3Out = 0.5f * (evalCp3(0.5f * (prevRawMix + rawMix)) + evalCp3(rawMix));
                    prevRawMix = rawMix;

                    // Utilities -6 dB/oct Static High-Pass Filter
                    float fltIn = cp3Out;
                    if (hpHz > 24.0f)
                    {
                        hpY = hpAlpha * (hpY + cp3Out - hpPrevX);
                        hpPrevX = cp3Out;
                        fltIn = hpY;
                    }

                    // True 2x-Oversampled TPT/ZDF Moog 904A 24 dB/oct Nonlinear Transistor Ladder Filter (<0.15dB SR parity!)
                    const float shCutOct = (patchMode == 3) ? (shVal * (2.4f * (std::abs(atten) > 0.1f ? atten : 0.75f))) : 0.0f;
                    const float cutOct = env0Buf[i] * envFltAmt * 5.2f + modSig * cutModAmt * 3.2f + shCutOct;
                    const float effCut = juce::jlimit(22.0f, std::min(19600.0f, 0.42f * sr), s.fltCutoff * ktMul * std::exp2(cutOct));
                    const float g2x = std::tan(3.14159265f * effCut / (2.0f * sr));
                    const float aL  = g2x / (1.0f + g2x);

                    rng = rng * 1664525u + 1013904223u;
                    const float thermalSeed = (resNorm > 0.84f) ? (((static_cast<float>(rng >> 16) / 32768.0f) - 1.0f) * 4.0e-3f) : 0.0f;
                    const float fOs[2] = { 0.5f * (prevFltIn + fltIn), fltIn }; prevFltIn = fltIn;
                    float y = 0.0f;
                    for (int os = 0; os < 2; ++os)
                    {
                        const float fb = fastTanh(s3 * 1.04f);
                        const float u  = fastTanh((fOs[os] + thermalSeed) * ladComp - kLadZdf * fb);
                        const float v0 = (u - fastTanh(s0)) * aL;           const float p0 = v0 + s0; s0 = p0 + v0;
                        const float v1 = (fastTanh(p0) - fastTanh(s1)) * aL; const float p1 = v1 + s1; s1 = p1 + v1;
                        const float v2 = (fastTanh(p1) - fastTanh(s2)) * aL; const float p2 = v2 + s2; s2 = p2 + v2;
                        const float v3 = (fastTanh(p2) - fastTanh(s3)) * aL; const float p3 = v3 + s3; s3 = p3 + v3;
                        y += 0.5f * p3;
                    }
                    fbTap = fastTanh(y * 1.15f);

                    dcY = y - dcX + dcAlpha * dcY;
                    dcX = y;

                    if (vcaMode == 1)
                    {
                        if (v.held) kbGate += kbAtkCoeff * (1.0f - kbGate);
                        else        kbGate *= kbRelCoeff;
                        env0Buf[i] = kbGate;
                    }
                    else if (vcaMode == 2)
                    {
                        if (v.held) kbGate += kbAtkCoeff * (1.0f - kbGate);
                        else        kbGate *= kbRelCoeff;
                        env0Buf[i] = std::max(env0Buf[i], kbGate * 0.88f);
                    }

                    const float outS = dcY * outScale;
                    toFltL[i] = outS;
                    toFltR[i] = outS;

                    ph1 += dp1;
                    bool wrapped1 = false;
                    if (ph1 >= 1.0f) { ph1 -= std::floor(ph1); wrapped1 = true; }
                    if (syncOn && wrapped1)
                        ph2 = std::min(0.99f, ph1 * (dp2 / std::max(1e-5f, dp1)));
                    else
                    {
                        ph2 += dp2;
                        if (ph2 >= 1.0f) ph2 -= std::floor(ph2);
                    }
                }

                auto cleanF = [](float x) noexcept { return (x > -1e3f && x < 1e3f) ? x : 0.0f; };
                v.dx7Fb1 = ph1; v.dx7Fb2 = ph2;
                v.vlStepPhase = modPh; v.vlApPrev = shVal; v.laRingDcL = shPrevClk;
                v.laRingPrevL = cleanF(hpY); v.laRingPrevR = cleanF(hpPrevX);
                v.dx7Phase[0] = cleanF(fbTap); v.dx7Phase[1] = cleanF(kbGate);
                v.ssm2044[0] = cleanF(s0); v.ssm2044[1] = cleanF(s1); v.ssm2044[2] = cleanF(s2); v.ssm2044[3] = cleanF(s3);
                v.ssmPrevIn = cleanF(dcX); v.vlPrevSample = cleanF(dcY);
                v.smoothCtrlC = cleanF(prevRawMix); v.smoothCtrlD = cleanF(prevFltIn);
                v.rngState = rng;

                if (anyBypass)
                {
                    std::fill(bypassL, bypassL + activeLen, 0.0f);
                    std::fill(bypassR, bypassR + activeLen, 0.0f);
                }
            }
            // === DEDICATED 2024 ARTURIA POLYBRUTE 12 — 12-VOICE ANALOG MORPHING ENGINE (Model_Brute12!) ===
            // Authentic French Flagship Analog Architecture:
            //   1) Dual Brute VCOs (Continuous Saw <-> Tri <-> Square/PWM blend) + Signature METALIZER Triangle Wavefolder + VCO2->VCO1 FM + Variable Hard Sync + Sub Osc + Colored Noise!
            //   2) Dual 2x-Oversampled Analog Filters:
            //        - Filter 1 (Brown): 12 dB/oct Continuous-Morph STEINER-PARKER (LP <-> Notch <-> HP <-> BP!)
            //        - Filter 2 (Teal):  24 dB/oct Nonlinear Transistor LADDER + Distortion + Internal BRUTE FACTOR Feedback!
            //        - Continuous SERIES <-> PARALLEL routing + Opposite-Channel Stereo Filter Spread!
            //   3) Iconic MORPH (A <-> B) Macro + Interactive 3D MORPHEE XYZ Pad + FULLTOUCH MPE / Poly-Aftertouch Expression!
            else if (s.synthModel == Model_Brute12)
            {
                const auto& trig = FastTrigLUT::get();
                const float invSr = 1.0f / std::max(8000.0f, sr);
                auto polyBlep = [](float t, float dt) noexcept -> float
                {
                    if (t < dt) { float x = t / std::max(1e-6f, dt); return x + x - x * x - 1.0f; }
                    if (t > 1.0f - dt) { float x = (t - 1.0f) / std::max(1e-6f, dt); return x * x + x + x + 1.0f; }
                    return 0.0f;
                };
                auto fastTanh = [](float x) noexcept -> float
                {
                    x = juce::jlimit(-2.95f, 2.95f, x);
                    const float x2 = x * x;
                    return x * (27.0f + x2) / (27.0f + 9.0f * x2);
                };

                // 1. Live A <-> B MORPH Macro + 3D MORPHEE XYZ Pad + FULLTOUCH MPE/Aftertouch!
                const float morphY  = (juce::jlimit(0.0f, 1.0f, s.macros[1]) - 0.5f) * 2.0f; // Morphee Y (-1..+1)
                const float morphZ  = juce::jlimit(0.0f, 1.0f, s.macros[2]);                 // Morphee Z Pressure (0..1)
                const float effTouch = juce::jlimit(0.0f, 1.0f, std::max(aftertouch, v.mpePressureSmooth) + morphZ * 0.65f);
                const float ftAmt    = juce::jlimit(0.0f, 1.0f, s.fltFat);                   // FullTouch depth!

                // LFO 1 (vibrato / filter) & LFO 2 (slow morph animation / stereo drift)
                const float lfo1Hz = juce::jlimit(0.06f, 24.0f, s.lfoRate[0]);
                const float lfo2Hz = juce::jlimit(0.04f, 16.0f, s.lfoRate[1]);
                float lfo1Ph = v.dx7Phase[0];
                float lfo2Ph = v.dx7Phase[1];
                const float lfo1Val = trig.sin01(lfo1Ph);
                const float lfo2Val = trig.sin01(lfo2Ph);
                lfo1Ph += lfo1Hz * invSr * static_cast<float>(activeLen); lfo1Ph -= std::floor(lfo1Ph);
                lfo2Ph += lfo2Hz * invSr * static_cast<float>(activeLen); lfo2Ph -= std::floor(lfo2Ph);
                v.dx7Phase[0] = lfo1Ph;
                v.dx7Phase[1] = lfo2Ph;

                const float morph = juce::jlimit(0.0f, 1.0f, s.oscABlend + lfo2Val * 0.06f * std::abs(s.modAmt[1]));
                const float modEnv = envVal[2] * juce::jlimit(-1.0f, 1.0f, s.modAmt[2]);

                // 2. Subtle 12-Voice Analog Tolerance (0 when DRIFT=0 for exact concert pitch!)
                const float vnt = juce::jlimit(0.0f, 1.0f, s.vintageDrift);
                const float driftOsc = trig.sin01(v.vintageDriftPhase);
                const float pbDrift1 = std::pow(2.0f, (v.vintagePitchSeed * 6.0f * vnt + driftOsc * 2.0f * vnt) / 1200.0f);
                const float pbDrift2 = std::pow(2.0f, (-v.vintagePitchSeed * 6.5f * vnt - driftOsc * 1.8f * vnt) / 1200.0f);
                const float pbSharedPitch = mpeBendRatio * defaultVibRatio;

                // FullTouch expressive vibrato + morph B harmonic shift on VCO 2!
                const float ftVibSt = lfo1Val * effTouch * ftAmt * 0.32f;
                const float o1Mul = std::pow(2.0f, static_cast<float>(s.oscAOct) + (s.oscASemi + s.oscAFine * 0.01f + ftVibSt) / 12.0f);
                const float morphDetCent = morph * 16.0f;
                const float o2Mul = std::pow(2.0f, static_cast<float>(s.oscBOct) + (s.oscBSemi + (s.oscBFine + morphDetCent) * 0.01f + ftVibSt) / 12.0f);
                const float f1 = juce::jlimit(18.0f, 0.44f * sr, baseFreq * pbSharedPitch * o1Mul * pbDrift1);
                const float f2 = juce::jlimit(18.0f, 0.44f * sr, baseFreq * pbSharedPitch * o2Mul * pbDrift2);
                const float dP1Base = f1 * invSr;
                const float dP2Base = f2 * invSr;
                const float dPSub   = juce::jlimit(1e-5f, 0.44f, f2 * 0.5f * invSr);

                // 3. Continuous VCO 1 & VCO 2 Wave Blend + METALIZER Wavefolder + VCO2->VCO1 FM + Variable Sync!
                const float w1Pos = juce::jlimit(0.0f, 1.0f, s.oscAWtPos + morph * 0.22f);
                const float w2Pos = juce::jlimit(0.0f, 1.0f, s.oscBWtPos + morph * 0.18f);
                const float metalAmt = juce::jlimit(0.0f, 1.0f, s.oscAWarpAmt + morph * 0.32f + modEnv * 0.45f + effTouch * ftAmt * 0.35f);
                const float fmAmt    = juce::jlimit(0.0f, 1.0f, s.oscBWarpAmt + morph * 0.18f);
                const float syncAmt  = juce::jlimit(0.0f, 1.0f, s.oscADetune); // Continuous 0..1 Hard Sync!

                const float gO1  = s.oscAOn ? juce::jlimit(0.0f, 1.0f, s.oscALevel) : 0.0f;
                const float gO2  = s.oscBOn ? juce::jlimit(0.0f, 1.0f, s.oscBLevel) : 0.0f;
                const float gSub = (s.subOn || s.subLevel > 0.01f) ? juce::jlimit(0.0f, 1.0f, s.subLevel) * 0.55f : 0.0f;
                const float gNz  = (s.noiseOn || s.noiseLevel > 0.01f) ? juce::jlimit(0.0f, 1.0f, s.noiseLevel) * 0.40f : 0.0f;
                const float nzColor = juce::jlimit(0.0f, 1.0f, s.noisePitch); // 0=Red, 0.5=White, 1.0=Blue!
                const float nzLpA = 1.0f - std::exp(-6.2831853f * (320.0f + nzColor * 14000.0f) * invSr);

                // 4. Dual 2x-Oversampled Analog Filters:
                //    Filter 1 (Steiner-Parker 12dB Continuous LP <-> Notch <-> HP <-> BP)
                //    Filter 2 (24dB Transistor Ladder + Distortion + Internal BRUTE FACTOR Feedback!)
                const float ktOct = (static_cast<float>(v.midiNote) - 60.0f) / 12.0f;
                const float ktMul = std::pow(2.0f, ktOct * juce::jlimit(0.0f, 1.0f, s.fltKeytrack));
                const float vcfEnvAmt = juce::jlimit(-1.0f, 1.0f, s.modAmt[0]);
                const float lfoCutAmt = juce::jlimit(-1.0f, 1.0f, s.modAmt[1]);
                const float sharedCutOct = envVal[1] * vcfEnvAmt * 4.5f + lfo1Val * lfoCutAmt * 1.8f
                                         + morphY * 2.2f + effTouch * ftAmt * 2.8f;

                const float stCutHz = juce::jlimit(24.0f, std::min(19600.0f, 0.42f * sr),
                                                   s.fltCutoff * ktMul * std::exp2(sharedCutOct + morph * 1.15f));
                const float ldCutHz = juce::jlimit(24.0f, std::min(19600.0f, 0.42f * sr),
                                                   s.flt2Cutoff * ktMul * std::exp2(sharedCutOct - morph * 0.45f));

                // Steiner-Parker continuous mode morph: 0.0..0.08=Pure LP, 0.33=Notch, 0.67=HP, 1.0=BP!
                const float stMode = juce::jlimit(0.0f, 1.0f, s.oscBBlend + morph * 0.42f + modEnv * 0.20f);
                float wLp = 0.0f, wHp = 0.0f, wBp = 0.0f;
                if (stMode < 0.08f)
                {
                    wLp = 1.0f; wHp = 0.0f; wBp = 0.0f;
                }
                else if (stMode < 0.333f) // LP -> Notch (LP + HP)
                {
                    const float t = (stMode - 0.08f) / (0.333f - 0.08f);
                    wLp = 1.0f; wHp = t; wBp = 0.0f;
                }
                else if (stMode < 0.667f) // Notch -> HP
                {
                    const float t = (stMode - 0.333f) * 3.0f;
                    wLp = 1.0f - t; wHp = 1.0f; wBp = 0.0f;
                }
                else // HP -> BP
                {
                    const float t = (stMode - 0.667f) * 3.0f;
                    wLp = 0.0f; wHp = 1.0f - t; wBp = t * 1.35f;
                }

                const float gStTarget = std::tan(3.14159265f * stCutHz / (2.0f * sr));
                const float stRes = juce::jlimit(0.0f, 0.90f, s.fltRes);
                const float stDamp = juce::jlimit(0.10f, 1.85f, 1.68f - 1.56f * std::pow(stRes, 0.72f));

                const float gLd = std::tan(3.14159265f * ldCutHz / (2.0f * sr));
                const float ldATarget = gLd / (1.0f + gLd);
                const float invLen = 1.0f / static_cast<float>(std::max(1, activeLen));
                float gSt = (v.smoothCtrlA < 0.0f) ? gStTarget : v.smoothCtrlA;
                float ldA = (v.smoothCtrlB < 0.0f) ? ldATarget : v.smoothCtrlB;
                const float dGSt = (gStTarget - gSt) * invLen;
                const float dLdA = (ldATarget - ldA) * invLen;
                const float ldRes = juce::jlimit(0.0f, 0.90f, s.flt2Res);
                const float ldK = ldRes * 3.85f;
                const float ldComp = 1.0f + 0.48f * ldRes;
                const float ldDrv = 1.0f + juce::jlimit(0.0f, 1.0f, s.flt2Drive) * 2.2f;
                const float pbFmKls = fmAmt / (1.0f + (f1 + f2) / (0.24f * sr));
                const float pbNoiseNorm = std::sqrt(sr * (1.0f / 48000.0f));

                // BRUTE FACTOR internal feedback (warm growl to roaring analog self-saturation!)
                const float bruteFb = juce::jlimit(0.0f, 1.0f, s.fltDrive + morph * 0.16f + morphZ * 0.25f) * 0.72f;
                const float parMix  = juce::jlimit(0.0f, 1.0f, s.fltMix); // 0=Series (Steiner->Ladder), 1=Parallel!
                const float spread  = juce::jlimit(0.0f, 1.0f, s.oscAWidth + morph * 0.15f);

                // 12-Voice Analog Stereo Pan Spread + Opposite-Channel Filter Imaging!
                static constexpr float kPb12Pan[12] = { -0.78f, +0.78f, -0.52f, +0.52f, -0.26f, +0.26f, -0.66f, +0.66f, -0.40f, +0.40f, -0.84f, +0.84f };
                const float vPan = kPb12Pan[vIdx % 12u] * spread * 0.52f;
                const float panL = 1.0f - std::max(0.0f, vPan);
                const float panR = 1.0f + std::min(0.0f, vPan);
                const float dcAlpha = std::exp(-6.2831853f * 18.0f * invSr);
                const float ftAmp = 1.0f + effTouch * ftAmt * 0.25f;
                const float outScale = 1.42f * ftAmp / (1.0f + bruteFb * 0.35f + (ldDrv - 1.0f) * 0.18f);

                // Signature Arturia Multi-Fold Triangle Wavefolder ("METALIZER") with Exact Analytical First-Order ADAA!
                // Zero metallic aliasing foldover across the entire keyboard!
                auto foldTri = [](float x) noexcept -> float
                {
                    x = x - 4.0f * std::floor((x + 1.0f) * 0.25f);
                    if (x > 1.0f) return 2.0f - x;
                    if (x < -1.0f) return -2.0f - x;
                    return x;
                };
                auto foldTriAd = [](float x) noexcept -> float
                {
                    // Exact periodic antiderivative F(x) = integral_0^x foldTri(t) dt (period 4, C1-continuous, zero drift!)
                    float u = x - 4.0f * std::floor((x + 2.0f) * 0.25f);
                    float a = std::abs(u);
                    return (a <= 1.0f) ? (0.5f * a * a) : (1.0f - 0.5f * (2.0f - a) * (2.0f - a));
                };
                float metalPrevX = v.smoothCtrlC;
                float prevRawIn  = v.smoothCtrlD;
                float prevLadIn  = v.ssmPrevIn;
                auto evalMetalTri = [&](float ph, float metal) noexcept -> float
                {
                    float tri = (ph < 0.25f) ? (4.0f * ph) : ((ph < 0.75f) ? (2.0f - 4.0f * ph) : (4.0f * ph - 4.0f));
                    if (metal < 0.008f) { metalPrevX = tri; return tri; }
                    const float x = tri * (1.0f + metal * 4.8f);
                    const float dx = x - metalPrevX;
                    const float folded = (std::abs(dx) > 1.0e-4f)
                        ? ((foldTriAd(x) - foldTriAd(metalPrevX)) / dx)
                        : foldTri(0.5f * (x + metalPrevX));
                    metalPrevX = x;
                    return folded * 0.90f;
                };

                float ph1 = v.dx7Fb1, ph2 = v.dx7Fb2, phSub = v.vlStepPhase;
                float fbTap = v.dx7Phase[2];
                float nzLp  = v.dx7Phase[3], nzPrev = v.dx7Phase[4];
                float st1   = v.dx7Phase[5], st2 = v.laRingPrevL;
                float l0 = v.ssm2044[0], l1 = v.ssm2044[1], l2 = v.ssm2044[2], l3 = v.ssm2044[3];
                float dcXL = v.laRingPrevR, dcYL = v.vlPrevSample;
                float dcXR = v.vlCurrSample, dcYR = v.laRingDcL;
                uint32_t rng = v.rngState;

                for (int i = 0; i < activeLen; ++i)
                {
                    gSt += dGSt; // Click-free per-sample Steiner-Parker + 24dB Ladder cutoff sweeps!
                    ldA += dLdA;
                    const float stA1 = 1.0f / (1.0f + gSt * (gSt + stDamp));
                    const float stA2 = gSt * stA1;
                    const float stA3 = gSt * stA2;

                    // VCO 2 Continuous Saw <-> Tri <-> Square
                    const float saw2 = 2.0f * ph2 - 1.0f - polyBlep(ph2, dP2Base);
                    const float tri2 = (ph2 < 0.25f) ? (4.0f * ph2) : ((ph2 < 0.75f) ? (2.0f - 4.0f * ph2) : (4.0f * ph2 - 4.0f));
                    float sq2 = (ph2 < 0.5f ? 1.0f : -1.0f) + polyBlep(ph2, dP2Base);
                    float p2h = ph2 - 0.5f; if (p2h < 0.0f) p2h += 1.0f;
                    sq2 -= polyBlep(p2h, dP2Base);
                    const float o2Raw = (w2Pos < 0.5f)
                        ? (saw2 * (1.0f - w2Pos * 2.0f) + tri2 * (w2Pos * 2.0f))
                        : (tri2 * (1.0f - (w2Pos - 0.5f) * 2.0f) + sq2 * ((w2Pos - 0.5f) * 2.0f) * 0.85f);

                    // VCO 1 Continuous Saw <-> ADAA Metalized Triangle <-> Square/PWM (+ Nyquist-safe VCO2->VCO1 FM!)
                    const float fmPh = (pbFmKls > 0.004f) ? (ph1 + o2Raw * pbFmKls * 0.34f) : ph1;
                    const float ph1E = fmPh - std::floor(fmPh);
                    const float saw1 = 2.0f * ph1E - 1.0f - polyBlep(ph1E, dP1Base);
                    const float tri1 = evalMetalTri(ph1E, metalAmt);
                    const float pw1  = juce::jlimit(0.12f, 0.88f, 0.50f - morph * 0.22f + lfo2Val * 0.14f);
                    float sq1 = (ph1E < pw1 ? 1.0f : -1.0f) + polyBlep(ph1E, dP1Base);
                    float p1h = ph1E - pw1; if (p1h < 0.0f) p1h += 1.0f;
                    sq1 = (sq1 - polyBlep(p1h, dP1Base) - (2.0f * pw1 - 1.0f)) * 0.85f;
                    const float o1Wave = (w1Pos < 0.5f)
                        ? (saw1 * (1.0f - w1Pos * 2.0f) + tri1 * (w1Pos * 2.0f))
                        : (tri1 * (1.0f - (w1Pos - 0.5f) * 2.0f) + sq1 * ((w1Pos - 0.5f) * 2.0f));
                    // Always inject subtle Metalizer harmonic bite even on Saw/Square when knob > 0!
                    const float o1Raw = (metalAmt > 0.01f && w1Pos < 0.25f)
                        ? (o1Wave * (1.0f - 0.55f * metalAmt) + tri1 * (0.68f * metalAmt)) : o1Wave;

                    const float subS = (gSub > 0.001f) ? (trig.sin01(phSub) * gSub) : 0.0f;
                    float nz = 0.0f;
                    if (gNz > 0.001f)
                    {
                        rng = rng * 1664525u + 1013904223u;
                        const float wn = ((static_cast<float>(rng >> 8) * (1.0f / 8388608.0f)) - 1.0f) * pbNoiseNorm;
                        nzLp += nzLpA * (wn - nzLp);
                        const float blue = (wn - nzPrev) * 0.65f; nzPrev = wn;
                        nz = ((nzColor < 0.5f) ? (nzLp * (1.0f - nzColor * 2.0f) + wn * (nzColor * 2.0f))
                                               : (wn * (1.0f - (nzColor - 0.5f) * 2.0f) + blue * ((nzColor - 0.5f) * 2.0f))) * gNz;
                    }

                    // Mixer + Internal BRUTE FACTOR Feedback!
                    const float rawIn = fastTanh(((o1Raw * gO1 + o2Raw * gO2 + subS + nz) * 0.52f) + fbTap * bruteFb);

                    // 2x-Oversampled Filter 1: STEINER-PARKER 12dB Continuous Morph (True 2x upsample/decimate + SR-invariant continuous-time saturation!)
                    const float stOs[2] = { 0.5f * (prevRawIn + rawIn), rawIn }; prevRawIn = rawIn;
                    float ySteiner = 0.0f;
                    for (int os = 0; os < 2; ++os)
                    {
                        const float xi = stOs[os];
                        const float v3 = xi - st2;
                        const float v1 = stA1 * st1 + stA2 * v3;
                        const float v2 = st2 + stA2 * st1 + stA3 * v3;
                        const float nlS = std::min(0.32f, gSt * 0.12f * (v1 * v1 / (1.0f + 0.5f * v1 * v1)));
                        st1 = (2.0f * v1 - st1) * (1.0f - nlS); st2 = 2.0f * v2 - st2;
                        const float hp = xi - stDamp * v1 - v2;
                        ySteiner += 0.5f * (wLp * v2 + wHp * hp + wBp * v1);
                    }

                    // 2x-Oversampled Filter 2: TPT/ZDF 24dB Transistor LADDER (Series from Steiner <-> Parallel from Mixer!)
                    const float ladIn = fastTanh((ySteiner * (1.0f - parMix) + rawIn * parMix) * ldDrv);
                    const float ldOs[2] = { 0.5f * (prevLadIn + ladIn), ladIn }; prevLadIn = ladIn;
                    float yLadder = 0.0f;
                    for (int os = 0; os < 2; ++os)
                    {
                        const float u = fastTanh(ldOs[os] - ldK * fastTanh(l3 * 1.02f));
                        const float v0 = (u  - l0) * ldA; const float t0 = v0 + l0; l0 = t0 + v0;
                        const float v1 = (t0 - l1) * ldA; const float t1 = v1 + l1; l1 = t1 + v1;
                        const float v2 = (t1 - l2) * ldA; const float t2 = v2 + l2; l2 = t2 + v2;
                        const float v3 = (t2 - l3) * ldA; const float t3 = v3 + l3; l3 = t3 + v3;
                        yLadder += 0.5f * t3;
                    }
                    yLadder *= ldComp;

                    // Stereo Filter Spread (in Parallel, Steiner pans Left-biased & Ladder pans Right-biased!)
                    const float fltSep = parMix * spread * 0.55f;
                    const float sigL = (yLadder * (1.0f - parMix) + (ySteiner * (0.50f + fltSep) + yLadder * (0.50f - fltSep)) * parMix) * panL;
                    const float sigR = (yLadder * (1.0f - parMix) + (ySteiner * (0.50f - fltSep) + yLadder * (0.50f + fltSep)) * parMix) * panR;
                    fbTap = fastTanh(0.5f * (sigL + sigR) * 1.25f);

                    dcYL = sigL - dcXL + dcAlpha * dcYL; dcXL = sigL;
                    dcYR = sigR - dcXR + dcAlpha * dcYR; dcXR = sigR;
                    toFltL[i] = dcYL * outScale;
                    toFltR[i] = dcYR * outScale;

                    // Advance VCO 1, VCO 2 (with continuous Variable Hard Sync!), & Sub
                    ph1 += dP1Base;
                    bool wrap1 = false;
                    if (ph1 >= 1.0f) { ph1 -= 1.0f; wrap1 = true; }
                    if (syncAmt > 0.02f && wrap1)
                    {
                        const float targetPh2 = std::min(0.99f, ph1 * (dP2Base / std::max(1e-5f, dP1Base)));
                        ph2 = ph2 * (1.0f - syncAmt) + targetPh2 * syncAmt;
                    }
                    else
                    {
                        ph2 += dP2Base;
                        if (ph2 >= 1.0f) ph2 -= 1.0f;
                    }
                    phSub += dPSub; if (phSub >= 1.0f) phSub -= 1.0f;
                }

                auto cleanF = [](float x) noexcept { return (x > -1e3f && x < 1e3f) ? x : 0.0f; };
                v.dx7Fb1 = ph1; v.dx7Fb2 = ph2; v.vlStepPhase = phSub;
                v.dx7Phase[2] = cleanF(fbTap); v.dx7Phase[3] = cleanF(nzLp); v.dx7Phase[4] = cleanF(nzPrev);
                v.dx7Phase[5] = cleanF(st1); v.laRingPrevL = cleanF(st2);
                v.ssm2044[0] = cleanF(l0); v.ssm2044[1] = cleanF(l1); v.ssm2044[2] = cleanF(l2); v.ssm2044[3] = cleanF(l3);
                v.laRingPrevR = cleanF(dcXL); v.vlPrevSample = cleanF(dcYL);
                v.vlCurrSample = cleanF(dcXR); v.laRingDcL = cleanF(dcYR);
                v.smoothCtrlA = gStTarget; v.smoothCtrlB = ldATarget;
                v.smoothCtrlC = cleanF(metalPrevX); v.smoothCtrlD = cleanF(prevRawIn);
                v.ssmPrevIn = cleanF(prevLadIn);
                v.rngState = rng;

                if (anyBypass)
                {
                    std::fill(bypassL, bypassL + activeLen, 0.0f);
                    std::fill(bypassR, bypassR + activeLen, 0.0f);
                }
            }
            // === DEDICATED 2023 ONDE MAGNETIQUE OM-1 ALUMINUM CASSETTE SYNTHESIZER ENGINE (Model_MagneOM1!) ===
            // Authentic Physical Cassette & Built-In AM/FM Radio Architecture:
            //   1) 8 Pre-Recorded Continuous Varispeed Sound Tapes (MagneOM1TapeRom: 4-pt Cubic Hermite readout -> formants/breath/hiss shift with motor!)
            //   2) Physical DC Capstan Motor Inertia + Capstan Eccentricity Wow + Pinch-Roller Flutter + Ferric Oxide Micro-Dropouts!
            //   3) Built-In AM/FM Superheterodyne Radio Receiver (#13 Tape/Radio, #14 Radio Tuning Dial, #15 AM/FM Switch -> 5 phantom stations + carrier whistles!)
            //   4) 2x-OS Type-I Ferric Oxide Magnetic Head Saturation + 115 Hz Head Bump + Speed-Tracking Azimuth/Gap-Loss 12dB ZDF Head Tone Filter!
            //   5) Authentic FSVC Force-Sensitive Volume Control (#3 FSR Pad + Aftertouch/MPE) + FSVC Response Switch (#4 Staccato <-> Slow Swell) + 8" Pitch Ribbon (#5)!
            else if (s.synthModel == Model_MagneOM1)
            {
                const auto& trig = FastTrigLUT::get();
                const auto& tapeRom = MagneOM1TapeRom::get();
                const float invSr = 1.0f / std::max(8000.0f, sr);
                auto fastTanh = [](float x) noexcept -> float
                {
                    x = juce::jlimit(-2.95f, 2.95f, x);
                    const float x2 = x * x;
                    return x * (27.0f + x2) / (27.0f + 9.0f * x2);
                };

                const int   tapeIdx    = juce::jlimit(0, MagneOM1TapeRom::kTapes - 1, s.oscAWt);
                const float wowDepth   = juce::jlimit(0.0f, 1.0f, s.oscADetune + mod[ModDst_OscADetune]);
                const float radioBlend = juce::jlimit(0.0f, 1.0f, s.oscABlend); // #13 Tape <-> Built-In AM/FM Radio!
                const float radioDial  = juce::jlimit(0.0f, 1.0f, s.oscBWtPos + mod[ModDst_OscBWtPos]); // #14 Radio Tuning Dial!
                const bool  isFmBand   = s.flt2On; // #15 AM (0=gritty 3.4kHz) vs FM (1=wide 11.5kHz stereo!)
                const float oxideAge   = juce::jlimit(0.0f, 1.0f, s.fltDrive + mod[ModDst_FltDrive] * 0.35f);
                const float hissAmt    = s.noiseOn ? juce::jlimit(0.0f, 1.0f, s.noiseLevel) : 0.0f;
                const bool  fsvcSwell  = (s.fltMode >= 1); // #4 FSVC Response Switch: 0=STACCATO, 1=SENSITIVE SWELL!
                const float fsvcPad    = juce::jlimit(0.0f, 1.0f, s.macros[0]); // #3 Live FSVC FSR Pressure Pad!
                const float ribbonSt   = (juce::jlimit(0.0f, 1.0f, s.macros[1]) - 0.5f) * 24.0f; // #5 Optional 8" Pitch Ribbon (+/-12 st!)
                const float deckVol    = juce::jlimit(0.0f, 1.0f, s.oscALevel); // #12 Cassette Deck Volume Wheel!
                const float width01    = juce::jlimit(0.0f, 1.0f, s.oscAWidth);
                const float vnt        = juce::jlimit(0.0f, 1.0f, s.vintageDrift);

                // Target DC Capstan Motor Frequency (includes #16 Speed Fine Trim, 8" Pitch Ribbon, MPE/Bend & Vintage Tape Drift!)
                const float driftCents = vnt * (v.vintagePitchSeed * 7.5f + trig.sin01(v.vintageDriftPhase) * 3.8f);
                const float pitchMul   = mpeBendRatio * defaultVibRatio
                                       * std::pow(2.0f, static_cast<float>(s.oscAOct)
                                                        + (static_cast<float>(s.oscASemi) + ribbonSt + (s.oscAFine + driftCents) * 0.01f) / 12.0f);
                const float targetMotorHz = juce::jlimit(24.0f, 0.36f * sr, baseFreq * pitchMul);

                // Physical DC Capstan Motor Inertia (even at 0 glide, real cassette motor has ~7ms mechanical belt-slip slew!)
                const float motorTauSec = 0.007f + s.glideTime * 0.38f;
                const float motorAlpha  = 1.0f - std::exp(-invSr / std::max(0.003f, motorTauSec));

                // Capstan Eccentricity Wow (~0.68 Hz) + Pinch-Roller Flutter (~6.1 Hz) + Oxide Micro-Dropout LFO (~1.35 Hz)
                const float dWow  = (0.64f + 0.14f * std::abs(v.vintagePitchSeed)) * invSr;
                const float dFlut = (5.85f + 0.85f * std::abs(v.vintageFilterSeed)) * invSr;
                const float dDrop = (1.28f + 0.42f * oxideAge) * invSr;

                // Built-In AM/FM Superheterodyne Radio Receiver Geometry (5 Phantom Broadcast Stations across 0..1 dial!)
                static constexpr float kStations[5] = { 0.14f, 0.31f, 0.52f, 0.73f, 0.89f };
                static constexpr float kStationBaseHz[5] = { 196.0f, 246.94f, 293.66f, 349.23f, 440.0f };
                float minDist = 1.0f;
                int nearSt = 0;
                for (int st = 0; st < 5; ++st)
                {
                    const float d = std::abs(radioDial - kStations[st]);
                    if (d < minDist) { minDist = d; nearSt = st; }
                }
                // Station carrier lock (1.0 dead-on station) + authentic superheterodyne beat whistle (sweeps down to 0 Hz on lock!)
                const float stLock   = (minDist < 0.085f) ? std::pow(1.0f - minDist / 0.085f, 1.8f) : 0.0f;
                const float hetGain  = (minDist > 0.004f && minDist < 0.105f)
                                     ? (std::sin(3.14159265f * ((minDist - 0.004f) / 0.101f)) * (isFmBand ? 0.14f : 0.34f)) : 0.0f;
                const float hetHz    = juce::jlimit(85.0f, 4200.0f, 110.0f + minDist * 26000.0f);
                const float dHet     = hetHz * invSr;
                const float stFreqA  = kStationBaseHz[nearSt] * std::pow(2.0f, (targetMotorHz / 261.6256f - 1.0f) * 0.25f);
                const float stFreqB  = stFreqA * ((nearSt & 1) ? 1.4983f : 1.2599f); // Fifth or Major 3rd ghostly radio chord!
                const float dStA     = juce::jlimit(1e-5f, 0.42f, stFreqA * invSr);
                const float dStB     = juce::jlimit(1e-5f, 0.42f, stFreqB * invSr);
                const float radLpHz  = isFmBand ? 11200.0f : 3350.0f;
                const float radHpHz  = isFmBand ? 110.0f : 320.0f;
                const float radLpA   = 1.0f - std::exp(-6.2831853f * radLpHz * invSr);
                const float radHpA   = 1.0f - std::exp(-6.2831853f * radHpHz * invSr);

                // Magnetic Playback Head Tone Filter (12dB ZDF SVF: tracks speed-dependent gap loss + Oxide Age wear + user Cutoff!)
                const float initSpeed = juce::jlimit(0.18f, 4.5f, (v.dx7Fb1 > 10.0f ? v.dx7Fb1 : targetMotorHz) / 261.6256f);
                const float headGapHz = juce::jlimit(1800.0f, 16500.0f, (12400.0f - oxideAge * 2400.0f) * std::pow(initSpeed, 0.48f));
                const float effHeadCut = juce::jlimit(180.0f, std::min(headGapHz, std::min(16500.0f, 0.42f * sr)),
                                                      s.fltCutoff * (1.0f - 0.10f * oxideAge));
                const float gHeadTarget = std::tan(3.14159265f * effHeadCut / (2.0f * sr));
                float gHead = (v.smoothCtrlA < 0.0f) ? gHeadTarget : v.smoothCtrlA;
                const float dGHead = (gHeadTarget - gHead) / static_cast<float>(std::max(1, activeLen));
                const float headDamp = juce::jlimit(0.32f, 1.52f, 1.48f - juce::jlimit(0.0f, 0.90f, s.fltRes) * 1.12f);

                const float bumpAlpha  = 1.0f - std::exp(-6.2831853f * 96.0f * invSr);
                const float iecAlpha   = 1.0f - std::exp(-6.2831853f * 1550.0f * invSr); // IEC 120us Ferric Type-I Pre/De-Emphasis!
                const float hissLpA    = 1.0f - std::exp(-6.2831853f * (4200.0f + 2600.0f * initSpeed) * invSr);
                const float onsetDecA  = std::exp(-invSr / ((tapeIdx == 4) ? 0.032f : ((tapeIdx == 0) ? 0.052f : 0.068f)));
                const float onsetBpHz  = (tapeIdx == 0) ? 2450.0f : ((tapeIdx == 4) ? 420.0f : ((tapeIdx == 6) ? 4200.0f : 1850.0f));
                const float onsetBpA   = 1.0f - std::exp(-6.2831853f * std::min(onsetBpHz * std::sqrt(initSpeed), 0.35f * sr) * invSr);
                const float dcAlpha    = std::exp(-6.2831853f * 18.0f * invSr);
                const float noiseNorm  = std::sqrt(sr * (1.0f / 48000.0f));

                // FSVC Pressure / Expression + Staccato vs Slow Swell Response Switch (#4)!
                const float effTouch   = juce::jlimit(0.0f, 1.0f, std::max(aftertouch, v.mpePressureSmooth));
                const float fsvcCurve  = 0.08f + 0.92f * std::pow(fsvcPad, 1.45f);
                const float fsvcGain   = juce::jlimit(0.05f, 1.35f, fsvcCurve * (1.0f + effTouch * (fsvcSwell ? 0.55f : 0.25f)));
                const float swellAtkA  = 1.0f - std::exp(-invSr / (fsvcSwell ? 0.055f : 0.003f));
                const float swellRelA  = 1.0f - std::exp(-invSr / (fsvcSwell ? 0.145f : 0.012f));

                // IEC 120us Pre-Emphasized 2x-OS Ferric Type-I Oxide Hysteresis Saturation (silky fixed playback EQ + rich record-head flux bloom!)
                const float preEmpAmt  = 0.24f + 0.68f * oxideAge; // +2..+6 dB record-head HF pre-emphasis into oxide!
                const float deEmpAmt   = 0.24f;                    // Fixed IEC 120us playback head de-emphasis!
                const float oxDrive    = 1.05f + oxideAge * 4.25f;
                const float oxBias     = 0.12f * oxideAge;
                const float oxBiasOff  = fastTanh(oxBias);
                const float oxPostComp = 1.0f / (1.0f + oxideAge * 0.78f);

                // Subtle stereo voice-card spread (combined cleanly with true stereo ROM imaging!)
                static constexpr float kOm1Pan[6] = { -0.35f, +0.35f, -0.18f, +0.18f, -0.48f, +0.48f };
                const float vPan = (s.polyMode == 0) ? (kOm1Pan[vIdx % 6u] * width01 * 0.45f) : 0.0f;
                const float panL = 1.0f - std::max(0.0f, vPan);
                const float panR = 1.0f + std::min(0.0f, vPan);
                const float masterScale = 1.56f * deckVol * fsvcGain * oxPostComp;
                constexpr float kCyclesPerLoopInv = static_cast<float>(MagneOM1TapeRom::kLen) / static_cast<float>(MagneOM1TapeRom::kCycles);

                float tapePos = v.dx7Phase[0];
                float wowPh   = v.dx7Phase[1];
                float flutPh  = v.dx7Phase[2];
                float hetPh   = v.dx7Phase[3];
                float stPhA   = v.dx7Phase[4];
                float stPhB   = v.dx7Phase[5];
                float motorHz = (v.dx7Fb1 > 10.0f) ? v.dx7Fb1 : targetMotorHz;
                float fsvcEnv = v.dx7Fb2;
                float dropPh  = v.vlStepPhase;
                float onsetEnv= v.vlJetState;
                float radLp   = v.vlApPrev;
                float radHp   = v.vlApState;
                float bumpL   = v.laRingPrevL, bumpR = v.laRingPrevR;
                float hissLp  = v.laRingDcL;
                float onsetLp = v.laRingDcR;
                float preLpL  = v.ssm2044[2],  preLpR = v.ssm2044R[2];
                float deLpL   = v.ssm2044[3],  deLpR  = v.ssm2044R[3];
                float ic1L = v.ssm2044[0],  ic2L = v.ssm2044[1];
                float ic1R = v.ssm2044R[0], ic2R = v.ssm2044R[1];
                float dcXL = v.ssmPrevIn,   dcXR = v.ssmPrevInR;
                float dcYL = v.vlPrevSample, dcYR = v.vlCurrSample;
                float prevOxL = v.smoothCtrlC, prevOxR = v.smoothCtrlD;
                uint32_t rng = v.rngState;
                float lastSpeedRatio = initSpeed;
                float voicePk = 0.0f;

                for (int i = 0; i < activeLen; ++i)
                {
                    gHead += dGHead;
                    const float hA1 = 1.0f / (1.0f + gHead * (gHead + headDamp));
                    const float hA2 = gHead * hA1;
                    const float hA3 = gHead * hA2;

                    // 1. Physical DC Capstan Motor Slew + Wow & Flutter!
                    motorHz += motorAlpha * (targetMotorHz - motorHz);
                    const float wowS  = trig.sin01(wowPh);
                    const float flutS = trig.sin01(flutPh);
                    // Asymmetric capstan eccentricity + pinch-roller flutter (scales authentically in cents!)
                    const float wfRatio = 1.0f + wowDepth * (0.0175f * wowS + 0.0045f * (wowS * wowS - 0.5f) + 0.0052f * flutS);
                    const float effHz   = juce::jlimit(20.0f, 0.40f * sr, motorHz * wfRatio);
                    const float speedRatio = effHz * (1.0f / 261.6256f);
                    lastSpeedRatio = speedRatio;

                    // 2. True-Stereo Varispeed Pre-Recorded Acoustic Sound Tape Readout (ZERO comb filtering!)
                    const float hiMipBlend = juce::jlimit(0.0f, 1.0f, (speedRatio - 1.45f) * 0.65f);
                    float rawL = 0.0f, rawR = 0.0f;
                    tapeRom.sampleVarispeedStereo(tapeIdx, tapePos, hiMipBlend, rawL, rawR);
                    const float midT = 0.5f * (rawL + rawR);
                    const float sidT = 0.5f * (rawL - rawR) * (0.25f + 1.05f * width01);
                    float tapeSig  = midT + sidT;
                    float tapeSigR = midT - sidT;

                    // Subtle ferric tape micro-dropout patina when OXIDE/AGE is pushed high!
                    const float dropWave = trig.sin01(dropPh) * trig.sin01(dropPh * 2.718f - std::floor(dropPh * 2.718f));
                    const float dropDip  = (oxideAge > 0.30f && dropWave > 0.74f)
                                         ? (1.0f - (oxideAge - 0.30f) * 0.32f * ((dropWave - 0.74f) / 0.26f)) : 1.0f;
                    tapeSig  *= dropDip;
                    tapeSigR *= dropDip;

                    // Shared audio-rate PRNG for subtle acoustic onset chiff/bow-bite, silky tape hiss & AM/FM radio
                    float wn = 0.0f;
                    if (onsetEnv > 0.004f || hissAmt > 0.002f || radioBlend > 0.005f)
                    {
                        rng = rng * 1664525u + 1013904223u;
                        wn = ((static_cast<float>(rng >> 8) * (1.0f / 8388608.0f)) - 1.0f) * noiseNorm;
                    }

                    // Organic Acoustic Onset Transient (Flute lip-chiff, Violin/Cello bow-bite, Felt-Piano hammer thump!)
                    if (onsetEnv > 0.004f)
                    {
                        onsetLp += onsetBpA * (wn - onsetLp);
                        const float onsetShaped = (tapeIdx == 4) ? onsetLp : (wn - onsetLp) * 0.45f + onsetLp * 0.55f;
                        const float onsetGain = (tapeIdx == 0) ? 0.085f : ((tapeIdx == 4) ? 0.110f : ((tapeIdx == 6) ? 0.060f : 0.055f));
                        const float trans = onsetShaped * onsetEnv * onsetGain * (0.45f + 0.55f * v.velocity);
                        tapeSig  += trans;
                        tapeSigR += trans * 0.90f;
                        onsetEnv *= onsetDecA;
                    }

                    // Authentic Silky Varispeed Ferric Cassette Tape Floor Hiss!
                    if (hissAmt > 0.002f)
                    {
                        hissLp += hissLpA * (wn - hissLp);
                        const float hissS = hissLp * hissAmt * (0.024f + 0.036f * oxideAge);
                        tapeSig  += hissS;
                        tapeSigR += hissS * 0.86f;
                    }

                    // 3. Cinematic Built-In AM/FM Superheterodyne Radio Receiver (#13, #14, #15)!
                    float srcL = tapeSig;
                    float srcR = tapeSigR;
                    if (radioBlend > 0.004f)
                    {
                        radLp += radLpA * (wn - radLp);
                        radHp += radHpA * (radLp - radHp);
                        float radStatic = (radLp - radHp) * (isFmBand ? 0.18f : 0.26f);
                        if (!isFmBand && std::abs(wn) > 0.991f * noiseNorm)
                            radStatic += wn * 0.25f; // Authentic AM atmospheric impulse crackle!

                        const float hetTone = (hetGain > 0.001f) ? (trig.sin01(hetPh) * hetGain * 0.34f) : 0.0f;
                        // Moody phantom late-night broadcast texture (detuned warm organ/jazz triad + ionospheric sway!)
                        float stBroadcast = 0.0f;
                        if (stLock > 0.002f)
                        {
                            const float sway = 0.72f + 0.28f * trig.sin01(wowPh * 2.0f - std::floor(wowPh * 2.0f));
                            const float phA2 = stPhA * 2.0f - std::floor(stPhA * 2.0f);
                            const float phB2 = stPhB * 1.4983f - std::floor(stPhB * 1.4983f); // Warm major 7th/9th shimmer!
                            stBroadcast = (trig.sin01(stPhA) * 0.44f + trig.sin01(stPhB) * 0.34f
                                         + trig.sin01(phA2) * 0.16f + trig.sin01(phB2) * 0.14f) * sway * stLock * 0.62f;
                        }
                        const float radL = fastTanh((radStatic * (1.0f - 0.58f * stLock) + hetTone + stBroadcast) * (isFmBand ? 1.10f : 1.45f));
                        const float radR = isFmBand
                            ? fastTanh((radStatic * (0.82f - 0.45f * stLock) + hetTone * 0.80f + stBroadcast * 1.08f) * 1.10f)
                            : radL;

                        srcL = srcL * (1.0f - radioBlend) + radL * radioBlend;
                        srcR = srcR * (1.0f - radioBlend) + radR * radioBlend;
                    }

                    // 4. 96 Hz Magnetic Tape Head-Bump + IEC 120us Pre-Emphasis -> 2x-OS Ferric Hysteresis -> De-Emphasis + 12dB ZDF Head Tone!
                    bumpL += bumpAlpha * (srcL - bumpL);
                    bumpR += bumpAlpha * (srcR - bumpR);
                    const float bumpedL = srcL + bumpL * (0.16f + 0.18f * oxideAge);
                    const float bumpedR = srcR + bumpR * (0.16f + 0.18f * oxideAge);

                    // IEC 120us Pre-Emphasis HF shelf before magnetic tape saturation (creamy tape compression!)
                    preLpL += iecAlpha * (bumpedL - preLpL);
                    preLpR += iecAlpha * (bumpedR - preLpR);
                    const float preL = bumpedL + (bumpedL - preLpL) * preEmpAmt;
                    const float preR = bumpedR + (bumpedR - preLpR) * preEmpAmt;

                    const float xOsL[2] = { 0.5f * (prevOxL + preL), preL }; prevOxL = preL;
                    const float xOsR[2] = { 0.5f * (prevOxR + preR), preR }; prevOxR = preR;
                    float yL = 0.0f, yR = 0.0f;
                    for (int os = 0; os < 2; ++os)
                    {
                        const float sInL = fastTanh(xOsL[os] * oxDrive + oxBias) - oxBiasOff;
                        const float v3L  = sInL - ic2L;
                        const float v1L  = hA1 * ic1L + hA2 * v3L;
                        const float v2L  = ic2L + hA2 * ic1L + hA3 * v3L;
                        ic1L = 2.0f * v1L - ic1L; ic2L = 2.0f * v2L - ic2L;
                        yL += 0.5f * v2L;

                        const float sInR = fastTanh(xOsR[os] * oxDrive + oxBias) - oxBiasOff;
                        const float v3R  = sInR - ic2R;
                        const float v1R  = hA1 * ic1R + hA2 * v3R;
                        const float v2R  = ic2R + hA2 * ic1R + hA3 * v3R;
                        ic1R = 2.0f * v1R - ic1R; ic2R = 2.0f * v2R - ic2R;
                        yR += 0.5f * v2R;
                    }

                    // Complementary IEC 120us De-Emphasis (smooths upper tape saturation into silky analog warmth!)
                    deLpL += iecAlpha * (yL - deLpL);
                    deLpR += iecAlpha * (yR - deLpR);
                    yL -= (yL - deLpL) * deEmpAmt;
                    yR -= (yR - deLpR) * deEmpAmt;

                    // 5. FSVC Response Switch (#4): Smooth Ondes Martenot Swell envelope shaping!
                    if (fsvcSwell)
                    {
                        const float tgtE = env0Buf[i];
                        fsvcEnv += ((tgtE > fsvcEnv) ? swellAtkA : swellRelA) * (tgtE - fsvcEnv);
                        env0Buf[i] = fsvcEnv;
                    }
                    else
                    {
                        fsvcEnv = env0Buf[i];
                    }

                    // 18 Hz DC Blocker
                    dcYL = yL - dcXL + dcAlpha * dcYL; dcXL = yL;
                    dcYR = yR - dcXR + dcAlpha * dcYR; dcXR = yR;

                    const float oL = dcYL * masterScale * panL;
                    const float oR = dcYR * masterScale * panR;
                    toFltL[i] = oL;
                    toFltR[i] = oR;
                    voicePk = std::max(voicePk, std::max(std::abs(oL), std::abs(oR)) * env0Buf[i]);

                    // Advance varispeed cassette tape position & mechanical LFOs
                    tapePos += (effHz * invSr) * kCyclesPerLoopInv;
                    if (tapePos >= static_cast<float>(MagneOM1TapeRom::kLen))
                        tapePos -= static_cast<float>(MagneOM1TapeRom::kLen) * std::floor(tapePos * (1.0f / static_cast<float>(MagneOM1TapeRom::kLen)));
                    wowPh  += dWow;  if (wowPh  >= 1.0f) wowPh  -= 1.0f;
                    flutPh += dFlut; if (flutPh >= 1.0f) flutPh -= 1.0f;
                    dropPh += dDrop; if (dropPh >= 1.0f) dropPh -= 1.0f;
                    if (radioBlend > 0.004f)
                    {
                        hetPh += dHet; if (hetPh >= 1.0f) hetPh -= std::floor(hetPh);
                        stPhA += dStA; if (stPhA >= 1.0f) stPhA -= 1.0f;
                        stPhB += dStB; if (stPhB >= 1.0f) stPhB -= 1.0f;
                    }
                }

                auto cleanF = [](float x) noexcept { return (x > -1e3f && x < 1e3f) ? x : 0.0f; };
                v.dx7Phase[0] = tapePos; v.dx7Phase[1] = wowPh; v.dx7Phase[2] = flutPh;
                v.dx7Phase[3] = hetPh;   v.dx7Phase[4] = stPhA; v.dx7Phase[5] = stPhB;
                v.dx7Fb1      = motorHz; v.dx7Fb2      = cleanF(fsvcEnv);
                v.vlStepPhase = dropPh;  v.vlJetState= cleanF(onsetEnv);
                v.vlApPrev    = cleanF(radLp); v.vlApState    = cleanF(radHp);
                v.laRingPrevL = cleanF(bumpL); v.laRingPrevR  = cleanF(bumpR);
                v.laRingDcL   = cleanF(hissLp); v.laRingDcR   = cleanF(onsetLp);
                v.ssm2044[0]  = cleanF(ic1L);  v.ssm2044[1]   = cleanF(ic2L);
                v.ssm2044R[0] = cleanF(ic1R);  v.ssm2044R[1]  = cleanF(ic2R);
                v.ssm2044[2]  = cleanF(preLpL); v.ssm2044R[2] = cleanF(preLpR);
                v.ssm2044[3]  = cleanF(deLpL);  v.ssm2044R[3] = cleanF(deLpR);
                v.ssmPrevIn   = cleanF(dcXL);  v.ssmPrevInR   = cleanF(dcXR);
                v.vlPrevSample= cleanF(dcYL);  v.vlCurrSample = cleanF(dcYR);
                v.smoothCtrlA = gHeadTarget;
                v.smoothCtrlC = cleanF(prevOxL); v.smoothCtrlD = cleanF(prevOxR);
                v.rngState    = rng;

                // Publish live cassette reel motor speed & audio glow telemetry to the 3D OM-1 UI!
                om1MotorSpeed.store(lastSpeedRatio, std::memory_order_relaxed);
                const float prevEnv = om1AudioEnv.load(std::memory_order_relaxed);
                om1AudioEnv.store(std::max(juce::jlimit(0.0f, 1.0f, voicePk * 1.4f), prevEnv * 0.88f), std::memory_order_relaxed);

                if (anyBypass)
                {
                    std::fill(bypassL, bypassL + activeLen, 0.0f);
                    std::fill(bypassR, bypassR + activeLen, 0.0f);
                }
            }
            // === DEDICATED NOVATION BASS STATION II (SWIFTY EDITION) ANALOG MONO / PARAPHONIC ENGINE (Model_SubStationII!) ===
            // Authentic Hardware Signal Flow (v4.14 Firmware):
            //   1) Dual Analog DCOs (Sine / PolyBLAMP Tri / PolyBLEP Saw / Variable-PW Pulse) + Hard Sync (SYNC 1-2) + OSC ERROR Drift!
            //   2) Phase-Locked CMOS Sub-Oscillator (-1/-2 Oct: Sine / Narrow 25% Pulse / Square) + 4-Quadrant Analog Ring Mod + White Noise!
            //   3) Firmware v4.14 Aphex Twin AFX MODE (deterministic per-key musical timbral overlay across all 12 pitch classes!)
            //   4) Pre-Filter Asymmetric Analog OVERDRIVE -> 2x-OS ZDF Dual Analog Filter (Classic 12/24dB LP/BP/HP OR Acid 24dB Diode Ladder!)
            //   5) Audio-Rate OSC FILTER MOD (OSC 2 -> Filter Cutoff FM!) + Post-Filter Analog DISTORTION!
            else if (s.synthModel == Model_SubStationII)
            {
                const auto& trig = FastTrigLUT::get();
                const float invSr = 1.0f / std::max(8000.0f, sr);
                auto fastTanh = [](float x) noexcept -> float
                {
                    x = juce::jlimit(-2.95f, 2.95f, x);
                    const float x2 = x * x;
                    return x * (27.0f + x2) / (27.0f + 9.0f * x2);
                };
                auto polyBlep = [](float t, float dt) noexcept -> float
                {
                    if (t < dt) { const float x = t / dt; return x + x - x * x - 1.0f; }
                    if (t > 1.0f - dt) { const float x = (t - 1.0f) / dt; return x * x + x + x + 1.0f; }
                    return 0.0f;
                };
                auto evalDco = [&](int wave, float ph, float dt, float pw) noexcept -> float
                {
                    if (wave == 0) // Pure Analog DCO Sine (+ subtle 0.4% warm analog 2nd harmonic)
                        return trig.sin01(ph) + 0.004f * trig.sin01(ph * 2.0f - std::floor(ph * 2.0f));
                    if (wave == 1) // Band-Limited Triangle (PolyBLAMP-smoothed corners!)
                    {
                        float tri = (ph < 0.5f) ? (4.0f * ph - 1.0f) : (3.0f - 4.0f * ph);
                        const float d0 = (ph < dt) ? (1.0f - ph / dt) : ((ph > 1.0f - dt) ? (1.0f - (1.0f - ph) / dt) : 0.0f);
                        const float phHalf = ph - 0.5f;
                        const float d1 = (std::abs(phHalf) < dt) ? (1.0f - std::abs(phHalf) / dt) : 0.0f;
                        tri += (4.0f * dt * (1.0f / 3.0f)) * (d0 * d0 * d0 - d1 * d1 * d1);
                        return tri * 1.06f;
                    }
                    if (wave == 2) // Band-Limited Analog Sawtooth (PolyBLEP)
                        return (2.0f * ph - 1.0f) - polyBlep(ph, dt);
                    // Variable-PW Analog Pulse / Square (PolyBLEP)
                    float sq = (ph < pw ? 1.0f : -1.0f) + polyBlep(ph, dt);
                    float ph2 = ph - pw; if (ph2 < 0.0f) ph2 += 1.0f;
                    sq -= polyBlep(ph2, dt);
                    return sq * 0.90f;
                };

                // Firmware v4.14 Aphex Twin AFX Mode per-key timbral overlays (12 pitch classes!)
                const bool afxMode = s.subDirect;
                static constexpr float kAfxCutMul[12] = { 1.00f, 1.55f, 0.72f, 1.85f, 0.60f, 1.35f, 2.15f, 0.85f, 1.45f, 0.65f, 1.75f, 2.35f };
                static constexpr float kAfxResAdd[12] = { 0.00f, 0.18f, 0.08f, 0.28f, -0.05f, 0.14f, 0.34f, 0.04f, 0.22f, 0.10f, 0.26f, 0.32f };
                static constexpr float kAfxRmAdd[12]  = { 0.00f, 0.00f, 0.18f, 0.00f, 0.26f, 0.00f, 0.35f, 0.00f, 0.14f, 0.22f, 0.00f, 0.42f };
                static constexpr float kAfxSubMul[12] = { 1.00f, 0.65f, 1.15f, 0.50f, 1.25f, 0.80f, 0.40f, 1.10f, 0.75f, 1.20f, 0.55f, 0.35f };
                const int afxIdx = ((v.midiNote % 12) + 12) % 12;
                const float afxCut = afxMode ? kAfxCutMul[afxIdx] : 1.0f;
                const float afxRes = afxMode ? kAfxResAdd[afxIdx] : 0.0f;
                const float afxRm  = afxMode ? kAfxRmAdd[afxIdx]  : 0.0f;
                const float afxSub = afxMode ? kAfxSubMul[afxIdx] : 1.0f;

                const int   w1       = juce::jlimit(0, 3, s.oscAWt);
                const int   w2       = juce::jlimit(0, 3, s.oscBWt);
                const bool  sync12   = (s.oscAWarpMode == Warp_Sync);
                const float pwBase   = juce::jlimit(0.06f, 0.94f, s.oscAWtPos + mod[ModDst_OscAWtPos] * 0.45f + lfoVal[1] * 0.10f);
                const float lvl1     = s.oscAOn ? juce::jlimit(0.0f, 1.0f, s.oscALevel + mod[ModDst_OscALevel]) : 0.0f;
                const float lvl2     = s.oscBOn ? juce::jlimit(0.0f, 1.0f, s.oscBLevel + mod[ModDst_OscBLevel]) : 0.0f;
                const float subLvl   = s.subOn  ? juce::jlimit(0.0f, 1.25f, (s.subLevel + mod[ModDst_SubLevel]) * afxSub) : 0.0f;
                const int   subShp   = juce::jlimit(0, 2, s.subShape);
                const float subDiv   = (s.subOct <= -2) ? 0.25f : 0.5f; // -2 Oct or -1 Oct locked to OSC 1!
                const float ringLvl  = juce::jlimit(0.0f, 1.0f, s.oscAWarpAmt + mod[ModDst_OscAWarp] + afxRm);
                const float nzLvl    = s.noiseOn ? juce::jlimit(0.0f, 1.0f, s.noiseLevel + mod[ModDst_NoiseLevel]) : 0.0f;

                // Dual Analog Filter Controls: 0=LP12, 1=LP24, 2=BP12, 3=BP24, 4=HP12, 5=HP24, 6=ACID 24dB Diode!
                const int   fltMode  = juce::jlimit(0, 6, s.fltMode);
                const bool  isAcid   = (fltMode == 6);
                const bool  is24dB   = (fltMode == 1 || fltMode == 3 || fltMode == 5 || isAcid);
                const int   clShape  = isAcid ? 0 : (fltMode / 2); // 0=LP, 1=BP, 2=HP
                const float preOvd   = juce::jlimit(0.0f, 1.0f, s.fltDrive + mod[ModDst_FltDrive] * 0.4f);
                const float postDist = juce::jlimit(0.0f, 1.0f, s.fltFat);
                const float oscFltMod= juce::jlimit(0.0f, 1.0f, s.oscBWarpAmt + mod[ModDst_OscBWarp]);
                const float vnt      = juce::jlimit(0.0f, 1.0f, s.vintageDrift);

                // Dedicated BSII Front-Panel Modulation Depths (MOD ENV -> FLT, LFO2 -> FLT, LFO1 -> PITCH, MOD ENV -> PITCH!)
                const float env2FltAmt  = s.modAmt[0]; // Mod1 = MOD ENV -> Filter Cutoff!
                const float lfo2FltAmt  = s.modAmt[1]; // Mod2 = LFO 2   -> Filter Cutoff!
                const float lfo1PitAmt  = s.modAmt[2]; // Mod3 = LFO 1   -> Pitch!
                const float env2PitAmt  = s.modAmt[3]; // Mod4 = MOD ENV -> Pitch!

                // Pitch with OSC ERROR Drift + LFO 1 + MOD ENV + MPE/PitchBend + Aftertouch!
                const float driftC1 = vnt * (v.vintagePitchSeed * 7.5f + trig.sin01(v.vintageDriftPhase) * 2.8f);
                const float driftC2 = vnt * (-v.vintagePitchSeed * 6.0f + trig.sin01(v.vintageDriftPhase + 0.37f) * 3.2f);
                const float modPitSt = lfo1PitAmt * lfoVal[0] * 12.0f + env2PitAmt * envVal[1] * 24.0f;
                const float freq1 = juce::jlimit(16.0f, 0.42f * sr,
                    baseFreq * mpeBendRatio * defaultVibRatio
                    * std::pow(2.0f, static_cast<float>(s.oscAOct) + (static_cast<float>(s.oscASemi) + modPitSt + (s.oscAFine + driftC1) * 0.01f) / 12.0f));
                const float freq2 = juce::jlimit(16.0f, 0.42f * sr,
                    baseFreq * mpeBendRatio * defaultVibRatio
                    * std::pow(2.0f, static_cast<float>(s.oscBOct) + (static_cast<float>(s.oscBSemi) + modPitSt + (s.oscBFine + driftC2) * 0.01f) / 12.0f));
                const float dt1 = freq1 * invSr;
                const float dt2 = freq2 * invSr;

                // Target Filter Cutoff (Hz) & Resonance (with per-sample linear smoothing -> zero zipper!)
                const float keyTrk   = std::pow(std::max(0.125f, baseFreq / 261.6256f), juce::jlimit(0.0f, 1.0f, s.fltKeytrack));
                const float velFlt   = 1.0f + (v.velocity - 0.5f) * 0.35f;
                const float atFlt    = 1.0f + std::max(aftertouch, v.mpePressureSmooth) * 1.65f;
                const float envOct   = env2FltAmt * envVal[1] * 5.2f + lfo2FltAmt * lfoVal[1] * 2.8f;
                const float cutTargetHz = juce::jlimit(24.0f, std::min(18500.0f, 0.41f * sr),
                    s.fltCutoff * keyTrk * velFlt * atFlt * afxCut * std::pow(2.0f, envOct));
                const float resTarget = juce::jlimit(0.0f, 0.95f, s.fltRes + mod[ModDst_FltRes] * 0.45f + afxRes);

                float cutCur = (v.smoothCtrlA < 0.0f) ? cutTargetHz : v.smoothCtrlA;
                float resCur = (v.smoothCtrlB < 0.0f) ? resTarget   : v.smoothCtrlB;
                const float dCut = (cutTargetHz - cutCur) / static_cast<float>(std::max(1, activeLen));
                const float dRes = (resTarget   - resCur) / static_cast<float>(std::max(1, activeLen));

                const float preGain     = 1.0f + preOvd * 3.8f;
                const float preBias     = 0.08f * preOvd;
                const float preBiasOff  = fastTanh(preBias);
                const float preComp     = 1.0f / (1.0f + preOvd * 0.58f);

                const float postGain    = 1.0f + postDist * 5.5f;
                const float postBias    = 0.14f * postDist;
                const float postBiasOff = fastTanh(postBias);
                const float postComp    = 1.0f / (1.0f + postDist * 0.65f);

                const float c20Alpha    = 1.0f - std::exp(-6.2831853f * 78.0f / (2.0f * sr)); // Acid Diode Ladder C20 HPF!
                const float dcAlpha     = std::exp(-6.2831853f * 18.0f * invSr);
                const float noiseNorm   = std::sqrt(sr * (1.0f / 48000.0f));
                const float inv2SrPi    = 3.14159265f / (2.0f * sr);
                const float maxCutHz    = std::min(18500.0f, 0.42f * sr);
                const float outScale    = 0.78f * preComp * postComp;

                float ph1   = v.dx7Phase[0];
                float ph2   = v.dx7Phase[1];
                float phSub = v.dx7Phase[2];
                float c20Lp = v.dx7Fb1;
                float prevMix  = v.dx7Fb2;
                float prevOsc2 = v.vlApPrev;
                float prevPost = v.vlApState;
                float dcX = v.laRingPrevL, dcY = v.laRingPrevR;
                float s0 = v.ssm2044[0], s1 = v.ssm2044[1], s2 = v.ssm2044[2], s3 = v.ssm2044[3];
                uint32_t rng = v.rngState;

                for (int i = 0; i < activeLen; ++i)
                {
                    cutCur += dCut;
                    resCur += dRes;

                    // 1. Dual Analog DCOs + Hard Sync (SYNC 1-2) + Phase-Locked Sub Osc + Ring Mod + Noise!
                    const float o1 = evalDco(w1, ph1, dt1, pwBase);
                    const float o2 = evalDco(w2, ph2, dt2, pwBase);

                    // Phase-locked CMOS Sub Oscillator (-1 or -2 octaves locked to OSC 1!)
                    float subS = 0.0f;
                    if (subLvl > 0.002f)
                    {
                        if (subShp == 0)      subS = trig.sin01(phSub);
                        else if (subShp == 1) subS = (phSub < 0.25f ? 1.12f : -0.37f); // Iconic BSII narrow woody pulse sub!
                        else                  subS = (phSub < 0.50f ? 0.92f : -0.92f); // Pure square sub!
                    }

                    // Four-Quadrant Balanced Ring Modulator (OSC 1 x OSC 2!)
                    const float ringS = (ringLvl > 0.002f) ? (o1 * o2 * ringLvl * 2.75f) : 0.0f;

                    float nzS = 0.0f;
                    if (nzLvl > 0.002f)
                    {
                        rng = rng * 1664525u + 1013904223u;
                        nzS = ((static_cast<float>(rng >> 8) * (1.0f / 8388608.0f)) - 1.0f) * noiseNorm * nzLvl * 0.42f;
                    }

                    // Advance OSC 1, Sub Osc (phase-locked!), and OSC 2 (with exact sub-sample Hard Sync!)
                    ph1 += dt1;
                    bool wrapped1 = false;
                    float fracWrap = 0.0f;
                    if (ph1 >= 1.0f)
                    {
                        ph1 -= 1.0f;
                        wrapped1 = true;
                        fracWrap = ph1 / std::max(1e-6f, dt1);
                    }
                    phSub += dt1 * subDiv;
                    if (phSub >= 1.0f) phSub -= 1.0f;
                    if (sync12 && wrapped1)
                        ph2 = fracWrap * dt2;
                    else
                    {
                        ph2 += dt2;
                        if (ph2 >= 1.0f) ph2 -= 1.0f;
                    }

                    // Mixer sum -> Pre-Filter Asymmetric Analog OVERDRIVE!
                    const float mixRaw = o1 * lvl1 * 0.54f + o2 * lvl2 * 0.54f + subS * subLvl * 0.56f + ringS * 0.62f + nzS;
                    const float mixIn  = (preOvd > 0.005f) ? (fastTanh(mixRaw * preGain + preBias) - preBiasOff) : mixRaw;

                    // 2. 2x-Oversampled Dual Analog Filter (Classic 12/24dB SVF OR Acid 24dB Diode Ladder) + Audio-Rate OSC FILTER MOD!
                    const float xOs[2]  = { 0.5f * (prevMix + mixIn), mixIn }; prevMix = mixIn;
                    const float fmOs[2] = { 0.5f * (prevOsc2 + o2), o2 };      prevOsc2 = o2;
                    float fltY = 0.0f;

                    for (int os = 0; os < 2; ++os)
                    {
                        const float fmCut = (oscFltMod > 0.004f)
                            ? juce::jlimit(24.0f, maxCutHz, cutCur * (1.0f + oscFltMod * 1.15f * fmOs[os]))
                            : cutCur;
                        const float g = std::tan(fmCut * inv2SrPi);

                        if (isAcid)
                        {
                            // Authentic Novation ACID 24dB Diode Ladder Filter (C20 bass-preserving HPF + nonlinear diode loop!)
                            const float k = resCur * 3.85f;
                            c20Lp += c20Alpha * (s3 - c20Lp);
                            const float fb = fastTanh((s3 - c20Lp) * 1.18f + 0.06f) - 0.06f;
                            const float u  = fastTanh((xOs[os] * (1.0f + 0.42f * resCur) - k * fb) * 0.95f);
                            const float a  = g / (1.0f + g);
                            const float v0 = (u  - s0) * a; const float y0 = v0 + s0; s0 = y0 + v0;
                            const float v1 = (y0 - s1 + 0.10f * s2) * a; const float y1 = v1 + s1; s1 = y1 + v1;
                            const float v2 = (y1 - s2 + 0.08f * s3) * a; const float y2 = v2 + s2; s2 = y2 + v2;
                            const float v3 = (y2 - s3) * a; const float y3 = v3 + s3; s3 = y3 + v3;
                            fltY += 0.5f * y3 * 1.25f;
                        }
                        else
                        {
                            // Authentic Novation CLASSIC Dual-Cascade ZDF SVF (12dB or 24dB LP / BP / HP!)
                            const float damp = juce::jlimit(0.06f, 1.85f, 1.82f - resCur * (is24dB ? 1.62f : 1.72f));
                            const float a1 = 1.0f / (1.0f + g * (g + damp));
                            const float a2 = g * a1;
                            const float a3 = g * a2;
                            // Stage 1 (12 dB/oct) with warm OTA saturation inside feedback loop
                            const float u1 = xOs[os] * (1.0f + 0.25f * resCur) - 0.18f * fastTanh(s0 * 1.4f);
                            const float v3a = u1 - s1;
                            const float v1a = a1 * s0 + a2 * v3a;
                            const float v2a = s1 + a2 * s0 + a3 * v3a;
                            s0 = 2.0f * v1a - s0; s1 = 2.0f * v2a - s1;
                            const float st1 = (clShape == 0) ? v2a : ((clShape == 1) ? v1a : (u1 - damp * v1a - v2a));

                            if (!is24dB)
                            {
                                fltY += 0.5f * st1;
                            }
                            else
                            {
                                // Stage 2 (24 dB/oct cascade with silky bass-preserving resonance!)
                                const float damp2 = juce::jlimit(0.18f, 1.50f, 1.45f - resCur * 1.15f);
                                const float b1 = 1.0f / (1.0f + g * (g + damp2));
                                const float b2 = g * b1;
                                const float b3 = g * b2;
                                const float u2 = fastTanh(st1 * 1.12f);
                                const float v3b = u2 - s3;
                                const float v1b = b1 * s2 + b2 * v3b;
                                const float v2b = s3 + b2 * s2 + b3 * v3b;
                                s2 = 2.0f * v1b - s2; s3 = 2.0f * v2b - s3;
                                const float st2 = (clShape == 0) ? v2b : ((clShape == 1) ? v1b : (u2 - damp2 * v1b - v2b));
                                fltY += 0.5f * st2;
                            }
                        }
                    }

                    // 3. Post-Filter Analog DISTORTION (EFFECTS section: 2x-OS asymmetric diode/op-amp clip!)
                    float yOut = fltY;
                    if (postDist > 0.005f)
                    {
                        const float p0 = 0.5f * (prevPost + fltY);
                        prevPost = fltY;
                        const float d0 = fastTanh(p0   * postGain + postBias) - postBiasOff;
                        const float d1 = fastTanh(fltY * postGain + postBias) - postBiasOff;
                        yOut = 0.5f * (d0 + d1);
                    }
                    else
                    {
                        prevPost = fltY;
                    }

                    // 18 Hz DC Blocker -> clean punchy studio mono output!
                    dcY = yOut - dcX + dcAlpha * dcY; dcX = yOut;
                    const float monoS = dcY * outScale;
                    toFltL[i] = monoS;
                    toFltR[i] = monoS;
                }

                auto cleanF = [](float x) noexcept { return (x > -1e3f && x < 1e3f) ? x : 0.0f; };
                v.dx7Phase[0] = ph1; v.dx7Phase[1] = ph2; v.dx7Phase[2] = phSub;
                v.dx7Fb1      = cleanF(c20Lp); v.dx7Fb2 = cleanF(prevMix);
                v.vlApPrev    = cleanF(prevOsc2); v.vlApState = cleanF(prevPost);
                v.laRingPrevL = cleanF(dcX); v.laRingPrevR = cleanF(dcY);
                v.ssm2044[0]  = cleanF(s0); v.ssm2044[1] = cleanF(s1);
                v.ssm2044[2]  = cleanF(s2); v.ssm2044[3] = cleanF(s3);
                v.smoothCtrlA = cutTargetHz;
                v.smoothCtrlB = resTarget;
                v.rngState    = rng;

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

            // 5. Filter 1 & Optional Dual Filter 2 (Hexa 6, Page IIx, Linear 50, Meridian M1, Virtuoso VL1, Colossus 55, Cobalt 2.2 & Phase Z1 run their own dedicated engines!)
            float* voiceSigL = toFltL;
            float* voiceSigR = toFltR;
            if (s.fltOn && s.synthModel != Model_Hexa6 && s.synthModel != Model_PageIIx && s.synthModel != Model_Linear50 && s.synthModel != Model_MeridianM1 && s.synthModel != Model_VirtuosoVL1 && s.synthModel != Model_Colossus55 && s.synthModel != Model_Cobalt22 && s.synthModel != Model_PhaseZ1 && s.synthModel != Model_HyperTwin && s.synthModel != Model_Clav && s.synthModel != Model_TitanX8 && s.synthModel != Model_GrandM && s.synthModel != Model_Brute12 && s.synthModel != Model_MagneOM1 && s.synthModel != Model_SubStationII)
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

            if (s.flt2On && s.synthModel != Model_Colossus55 && s.synthModel != Model_PhaseZ1 && s.synthModel != Model_HyperTwin && s.synthModel != Model_Clav && s.synthModel != Model_TitanX8 && s.synthModel != Model_GrandM && s.synthModel != Model_Brute12 && s.synthModel != Model_MagneOM1 && s.synthModel != Model_SubStationII)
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
            else if (s.synthModel != Model_HyperTwin && s.synthModel != Model_Clav && s.synthModel != Model_TitanX8 && s.synthModel != Model_GrandM && s.synthModel != Model_Brute12 && s.synthModel != Model_MagneOM1 && s.synthModel != Model_SubStationII && modelProf.voicePanSpread > 0.01f)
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
    if (s.synthModel == Model_MagneOM1 && activeCnt == 0)
    {
        om1MotorSpeed.store(om1MotorSpeed.load(std::memory_order_relaxed) * 0.86f, std::memory_order_relaxed);
        om1AudioEnv.store(om1AudioEnv.load(std::memory_order_relaxed) * 0.82f, std::memory_order_relaxed);
    }

    // Auto-sleep FX Rack once voices are off and reverb/delay/shimmer tails have fully decayed (0% idle CPU, zero wake pops!)
    if (activeCnt > 0)
    {
        fxSilentSamples = 0;
        fxIsSleeping = false;
    }

    const bool hasTailFx = s.fx.delayOn || s.fx.reverbOn || s.fx.shimmerOn
                        || (s.synthModel == Model_GrandM && s.oscAWidth > 0.01f);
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
        // Authentic 2018 Moog Grandmother Built-In 905 Accutronics 3-Spring Metallic Dispersive Reverb Tank!
        if (s.synthModel == Model_GrandM)
            moog905Spring.process(outL, outR, numSamples, sr, s.oscAWidth, s.fltMode == 5);
        // Authentic 1971 Hohner Clavinet D6 4-Branch Parallel Rocker EQ, 1972 Mu-Tron III Auto-Wah & Fender Twin Tube Amp!
        if (s.synthModel == Model_Clav)
        {
            float koHint = 0.0f;
            for (const auto& vv : voices)
                if (vv.active && vv.clavKeyOffEnv > koHint) koHint = vv.clavKeyOffEnv;
            clavD6Preamp.process(outL, outR, numSamples, sr,
                                 s.subOn, s.oscBOn, s.flt2On, s.flt2Parallel,
                                 s.fltOn, s.subDirect, s.fltCutoff, s.fltRes, s.fltDrive, modWheelSmooth,
                                 s.subLevel, s.oscBLevel, s.fltFat, koHint);
        }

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
