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

// Pre-warmed 1982 PPG Wave 2.2 9-Wavetable (WT 00..07 + WT 08 = UPPER WAVES [UW]) x Exact 64-Wave x 5-Mipmap Digital ROM (0 bytes extra per track!)
struct Cobalt22StaticRom
{
    enum { kTables = 9, kFrames = 64, kMips = 5, kTbl = 128 };
    std::vector<float> data;
    Cobalt22StaticRom() : data(static_cast<size_t>(kTables * kFrames * kMips * kTbl), 0.0f)
    {
        constexpr float kTwoPi = 6.28318530718f;
        constexpr int kMipMaxH[kMips] = { 16, 12, 8, 5, 2 };
        for (int wt = 0; wt < kTables; ++wt)
        {
            for (int fr = 0; fr < kFrames; ++fr)
            {
                const float pos = (fr < 60)
                    ? (static_cast<float>(fr) / 59.0f) * 0.940f
                    : (0.948f + static_cast<float>(fr - 60) * 0.016f); // Exact Manual p.4 Waves 60=Tri, 61=Pls, 62=Rect, 63=Saw!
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
                            const float phH = kTwoPi * static_cast<float>(h + 1) * ph;
                            const float basis = (wt == 8 && ((h & 1) == 0)) ? std::cos(phH) : std::sin(phH); // Asymmetric PPG Upper Waves phase!
                            acc += h16[static_cast<size_t>(h)] * win * basis;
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
        // Authentic PPG 64-wave discrete stepped wavetable scanning when stepGrit > 0 (zero-libm integer step!)
        const float qFrac = (rawFrac >= 0.5f) ? 1.0f : 0.0f;
        const float frac = rawFrac + stepGrit * (qFrac - rawFrac);
        const float* p0 = framePtr(wt, f0, mip);
        const float* p1 = framePtr(wt, f1, mip);
        const float fi = ph01 * static_cast<float>(kTbl);
        const int iRaw = static_cast<int>(fi);
        const float t = fi - static_cast<float>(iRaw);
        const int i0 = iRaw & (kTbl - 1);
        const int i1 = (i0 + 1) & (kTbl - 1);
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
    uint32_t seed = 0x51A7F321u;
    for (auto& v : voices)
    {
        seed = seed * 1664525u + 1013904223u;
        v.rngState = seed;
        seed = seed * 1664525u + 1013904223u;
        v.vintagePitchSeed  = (static_cast<float>(seed & 0xFFFFu) / 32768.0f) - 1.0f;
        seed = seed * 1664525u + 1013904223u;
        v.vintageFilterSeed = (static_cast<float>(seed & 0xFFFFu) / 32768.0f) - 1.0f;
        seed = seed * 1664525u + 1013904223u;
        v.vintageDriftPhase = static_cast<float>(seed & 0xFFFFu) / 65536.0f;

        v.active = false;
        v.held = false;
        v.sustained = false;
        v.midiChannel = 1;
        v.smoothCtrlA = v.smoothCtrlB = -1.0f;
        v.smoothCtrlC = v.smoothCtrlD = 0.0f;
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
    p5LfoPhase = 0.0f;
    jp8LfoPhase = 0.0f; jp8LfoHold = 0.0f; jp8LfoRng = 0x5A17D391u;
    cs80SubPhase = 0.0f; cs80RingPhase = 0.0f; cs80PwmPhase = 0.0f;
    juno60LfoPhase = 0.0f; juno60Bbd.reset();
    obXaLfoPhase = 0.0f; obXaLfoHold = 0.0f; obXaLfoRng = 0x3C9A7F15u;
    miniLfoPhase = 0.0f; miniA440Phase = 0.0f;
    arpShPhase = 0.0f; arpShHold = 0.0f; arpShSlew = 0.0f; arpShRng = 0x7A41E9B3u;
    ms20MgPhase = 0.0f; ms20ShHold = 0.0f; ms20ShRng = 0x4E81C3A7u;
    ms20MgLed.store(0.0f, std::memory_order_relaxed);
    ms20EspPeak.store(0.0f, std::memory_order_relaxed);
    tb303AccCap = 0.0f;
    sh101LfoPhase = 0.0f; sh101LfoHold = 0.0f; sh101LfoRng = 0x91D4B263u;
    odysseyLfoPhase = 0.0f; odysseyShHold = 0.0f; odysseyShLag = 0.0f; odysseyShRng = 0x51A9F27Du;
    dx7LfoPhase = 0.0f; dx7LfoHold = 0.0f; dx7LfoRng = 0x2D87C419u;
    clavierLfoPhase = 0.0f; clavierPanPhase = 0.0f;
    polysixMgPhase = 0.0f;
    chromaPlane.reset();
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
    lastRenderedModel = -1;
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
            // Organic independent KLM-366 voice-card PWM phase + MG Delay timer & SSM2044 filter reset!
            v.rngState = v.rngState * 1664525u + 1013904223u;
            v.dx7Phase[2] = static_cast<float>(v.rngState & 0xFFFFu) / 65536.0f;
            v.dx7Fb1 = 0.0f;      // SSM2044 feedback AC-coupling cap
            v.laRingDcL = 0.0f;   // Output DC blocker y
            v.laRingPrevL = 0.0f; // Output DC blocker x
            v.clavContactSec = 0.0f; // Per-voice MG DELAY timer (0..3.5s, Service Manual p.1!)
            v.ssm2044 = { 0.0f, 0.0f, 0.0f, 0.0f };
            v.ssmPrevIn = 0.0f;
            v.smoothCtrlA = -1.0f;
            v.smoothCtrlB = -1.0f;
        }
        if (s.synthModel == Model_PageIIx)
        {
            // Reset CMI-01 Channel Card 128-segment counter, ZOH clock, fixed 15.5k LPF & DC blockers!
            v.clavContactSec = 0.0f; // Segment playback timer (for PING-PONG & 1-SHOT End-of-Sound $7F!)
            v.dx7Phase = { 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f };
            v.ssm2044  = { 0.0f, 0.0f, 0.0f, 0.0f };
            v.ssm2044R = { 0.0f, 0.0f, 0.0f, 0.0f };
            v.ssmPrevIn = 0.0f; v.ssmPrevInR = 0.0f;
            v.vlApPrev = 0.0f; v.vlApState = 0.0f;     // Fixed post-filter LPF L/R (Service Manual p.60!)
            v.laRingDcL = 0.0f; v.laRingDcR = 0.0f;    // DC blocker y L/R
            v.laRingPrevL = 0.0f; v.laRingPrevR = 0.0f;// DC blocker x L/R
            v.smoothCtrlA = -1.0f;
        }
        if (s.synthModel == Model_Linear50)
        {
            // Reset D-50 LA-32 2-Band Digital Tone EQ states (Low Shelf + High Presence Bell) & Ring-Mod DC blockers!
            v.vlApPrev = 0.0f; v.vlApState = 0.0f;       // Low Shelf LP L/R
            v.vlJetState = 0.0f; v.vlAirLpHi = 0.0f;     // High Bell SVF ic1 L/R
            v.vlPrevSample = 0.0f; v.vlCurrSample = 0.0f;// High Bell SVF ic2 L/R
            v.laRingDcL = 0.0f; v.laRingDcR = 0.0f;
            v.laRingPrevL = 0.0f; v.laRingPrevR = 0.0f;
            v.ssm2044  = { 0.0f, 0.0f, 0.0f, 0.0f };
            v.ssm2044R = { 0.0f, 0.0f, 0.0f, 0.0f };
            v.ssmPrevIn = 0.0f; v.ssmPrevInR = 0.0f;
            v.smoothCtrlA = -1.0f;
        }
        if (s.synthModel == Model_VirtuosoVL1)
        {
            v.laRingDcL = v.laRingDcR = v.laRingPrevL = v.laRingPrevR = 0.0f;
            v.dx7Fb1 = v.dx7Fb2 = 0.0f;
        }
        if (s.synthModel == Model_MeridianM1)
        {
            // Reset KLM-1266 Dual MB87404 VDF I / VDF II + KLM-1261 32 kHz S/H & NJM5532S 24dB Reconstruction LPF!
            v.ssm2044  = { 0.0f, 0.0f, 0.0f, 0.0f };
            v.ssm2044R = { 0.0f, 0.0f, 0.0f, 0.0f };
            v.ssmPrevIn = 0.0f; v.ssmPrevInR = 0.0f;
            v.vlApPrev = 0.0f; v.vlApState = 0.0f;       // VDF II ic1 L/R
            v.vlJetState = 0.0f; v.vlAirLpHi = 0.0f;     // VDF II ic2 L/R
            v.vlPrevSample = 0.0f; v.vlCurrSample = 0.0f;// NJM5532S 24dB Recon LPF stage 1 L/R
            v.dx7Fb1 = 0.0f; v.dx7Fb2 = 0.0f;            // NJM5532S 24dB Recon LPF stage 2 L/R
            v.vlStepPhase = 0.0f;                        // 32 kHz PCM54HP S/H clock accum
            v.laRingDcR = 0.0f;                          // S/H held L/R (reuses clavContactSec for heldR)
            v.clavContactSec = 0.0f;
            v.smoothCtrlA = -1.0f;
            v.smoothCtrlB = -1.0f;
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
            // Clean Bass Station II v4.14 DCO phase coherence + Osc Error per-keypress seed + Glide Divergence + Dual LFOs!
            v.dx7Phase[0] = 0.0f;   // OSC 1 phase
            v.dx7Phase[1] = 0.13f;  // OSC 2 subtle organic initial phase offset
            v.dx7Phase[2] = 0.0f;   // Phase-locked CMOS Sub Osc divider phase
            v.dx7Phase[3] = 0.0f;   // BSII LFO 1 phase (0..190 Hz)
            v.dx7Phase[4] = 0.0f;   // BSII LFO 2 phase (0..190 Hz)
            v.dx7Phase[5] = 0.0f;   // BSII LFO 1 slewed output
            v.laRingDcL   = 0.0f;   // BSII LFO 2 slewed output
            v.rngState    = v.rngState * 1664525u + 1013904223u;
            v.laRingDcR   = (static_cast<float>(v.rngState >> 16) / 32768.0f) - 1.0f; // Firmware v4.14 per-keypress Osc Error seed!
            v.vlPrevSample = v.laRingDcR; // LFO 1 S&H seed
            v.rngState    = v.rngState * 1664525u + 1013904223u;
            v.vlCurrSample = (static_cast<float>(v.rngState >> 16) / 32768.0f) - 1.0f; // LFO 2 S&H seed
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
            v.smoothCtrlC = (s.glideTime > 0.002f && hasLastMonoNote) ? lastMonoFreq : target; // OSC 2 Glide Divergence freq!
            v.smoothCtrlD = 0.0f;   // Firmware v4.14 Env Retrigger / Fixed Duration timer (sec)
        }
        if (s.synthModel == Model_PutneyVCS3)
        {
            // Clean 1969 EMS VCS 3 ("The Putney") phase & diode-ladder state initialization!
            v.dx7Phase[0] = 0.0f;   // OSC 1 phase
            v.dx7Phase[1] = 0.17f;  // OSC 2 organic phase offset
            v.dx7Phase[2] = 0.0f;   // OSC 3 phase (Audio VCO or Free-Run LFO)
            v.dx7Phase[3] = 0.0f;   // Cyclic Trapezoid generator phase
            v.dx7Fb1      = 0.0f;   // Diode-ladder feedback C-HPF LP state
            v.dx7Fb2      = 0.0f;   // 2x-OS previous mixer sample
            v.vlApPrev    = 0.0f;   // Noise Colour 1-pole LP state
            v.vlApState   = 0.0f;   // Output Filter Ch.1 Tilt LP state
            v.vlAirLpHi   = 0.0f;   // Output Filter Ch.2 Tilt LP state
            v.laRingPrevL = 0.0f;   // DC blocker L x1
            v.laRingPrevR = 0.0f;   // DC blocker R x1
            v.laRingDcL   = 0.0f;   // DC blocker L y1
            v.laRingDcR   = 0.0f;   // DC blocker R y1
            v.ssm2044     = { 0.0f, 0.0f, 0.0f, 0.0f }; // 4-pole EMS Diode Ladder states
            v.ssm2044R    = { 0.0f, 0.0f, 0.0f, 0.0f }; // Extra smoothing / noise filter states
            v.smoothCtrlA = -1.0f;  // Smooth filter cutoff Hz
            v.smoothCtrlB = -1.0f;  // Smooth diode response
        }
        if (s.synthModel == Model_ChromaPlane)
        {
            // Clean Chromaplane Electromagnetic Field Voice Init (zero clicks, organic phase diversity!)
            const float seed = static_cast<float>((note * 37) & 255) * (1.0f / 256.0f);
            v.dx7Phase[0] = 0.0f;                       // Primary square-wave coil phase
            v.dx7Phase[1] = std::fmod(seed + 0.29f, 1.0f); // Neighboring field +5th coil phase
            v.dx7Phase[2] = std::fmod(seed + 0.61f, 1.0f); // Neighboring field -4th/Oct coil phase
            v.vlApPrev    = 0.0f; // Aluminum faceplate eddy-current LPF (~2150 Hz)
            v.vlApState   = 0.0f; // Inductive pickup coil HPF (~270 Hz) state
            v.vlAirLpHi   = 0.0f; // Inductive pickup coil HPF prev input
            v.laRingPrevL = 0.0f; // Stereo pickup B aluminum LPF
            v.laRingPrevR = 0.0f; // Stereo pickup B coil HPF state
            v.laRingDcL   = 0.0f; // Stereo pickup B coil HPF prev input
            v.laRingDcR   = 0.0f; // Polarity/double-note hover LFO phase
        }
        if (s.synthModel == Model_NordicLead)
        {
            // Clean 1996 Clavia Nord Lead v2.x Virtual Analog Voice Init (Manual p.50: Mod Env always restarts from 0!)
            const float seed = static_cast<float>((note * 41) & 255) * (1.0f / 256.0f);
            v.dx7Phase[0] = 0.0f;                         // OSC 1 L phase
            v.dx7Phase[1] = 0.07f;                        // OSC 2 L phase
            v.dx7Phase[2] = std::fmod(seed + 0.31f, 1.0f);// OSC 1 R (Unison stereo pair) phase
            v.dx7Phase[3] = std::fmod(seed + 0.67f, 1.0f);// OSC 2 R (Unison stereo pair) phase
            v.dx7Phase[4] = 0.0f;                         // LFO 1 phase
            v.dx7Phase[5] = 0.0f;                         // LFO 2 phase
            v.rngState    = v.rngState * 1664525u + 1013904223u;
            v.vlPrevSample = (static_cast<float>(v.rngState >> 16) / 32768.0f) - 1.0f; // LFO 1 Random S&H seed
            v.vlApPrev    = 0.0f; // Noise Colour LP state
            v.vlApState   = 0.0f; // 2x-OS prev L sample
            v.vlAirLpHi   = 0.0f; // 2x-OS prev R sample
            v.dx7Fb1      = 0.0f; // Filter Notch/LP stage L aux
            v.dx7Fb2      = 0.0f; // Filter Notch/LP stage R aux
            v.laRingPrevL = 0.0f; v.laRingPrevR = 0.0f;   // DC blocker x1 L/R
            v.laRingDcL   = 0.0f; v.laRingDcR   = 0.0f;   // DC blocker y1 L/R
            v.ssm2044     = { 0.0f, 0.0f, 0.0f, 0.0f };   // 2x-OS ZDF Filter L states
            v.ssm2044R    = { 0.0f, 0.0f, 0.0f, 0.0f };   // 2x-OS ZDF Filter R states
            v.smoothCtrlA = -1.0f; // Smooth filter cutoff Hz
            v.smoothCtrlB = -1.0f; // Smooth filter resonance
            v.smoothCtrlD = 0.0f;  // Bipolar AD Mod Env elapsed time (sec) — always starts from 0!
        }
        if (s.synthModel == Model_Subharmonix)
        {
            // Clean 2020 Moog Subharmonicon 6-Oscillator + Polyrhythm Sequencer + Dual AD EG Voice Init!
            v.dx7Phase    = { 0.0f, 0.0f, 0.0f, 0.05f, 0.0f, 0.0f }; // VCO1, S1, S2, VCO2, S1, S2
            v.vlStepPhase = 0.0f;                         // Master Tempo clock phase (0..1)
            v.vlWriteIdx  = 0;                            // Master Tempo integer tick counter
            v.clavWriteIdx = (1 << 4) | (1 << 6);         // seq1=0, seq2=0, vcaStage=ATTACK(1), vcfStage=ATTACK(1)!
            v.vlPrevSample = 0.0f;                        // VCA EG value (0..1)
            v.vlCurrSample = 0.0f;                        // VCF EG value (0..1)
            v.vlApPrev    = 1.0f;                         // CLOCK->VCA drum gate pulse (1.0 on initial hit!)
            v.vlApState   = 0.0f;                         // 2x-OS Ladder prev L
            v.vlAirLpHi   = 0.0f;                         // 2x-OS Ladder prev R
            v.laRingPrevL = 0.0f; v.laRingPrevR = 0.0f;
            v.laRingDcL   = 0.0f; v.laRingDcR   = 0.0f;
            v.ssm2044     = { 0.0f, 0.0f, 0.0f, 0.0f };   // 4-Pole Moog Transistor Ladder L
            v.ssm2044R    = { 0.0f, 0.0f, 0.0f, 0.0f };   // 4-Pole Moog Transistor Ladder R
            v.smoothCtrlA = -1.0f; v.smoothCtrlB = -1.0f;
            subhSeq1Step.store(0, std::memory_order_relaxed);
            subhSeq2Step.store(0, std::memory_order_relaxed);
            subhTrigLed.store(1.0f, std::memory_order_relaxed);
        }
        if (s.synthModel == Model_MelloMicro)
        {
            // Clean Mellotron M4000D Micro Dual-Bank Master-Tape Voice Init!
            const float seed = static_cast<float>((note * 53) & 255) * (1.0f / 256.0f);
            v.dx7Phase    = { seed, std::fmod(seed + 0.33f, 1.0f), std::fmod(seed + 0.67f, 1.0f),
                              std::fmod(seed + 0.17f, 1.0f), std::fmod(seed + 0.51f, 1.0f), std::fmod(seed + 0.83f, 1.0f) };
            v.laPcmAge    = 0.0f; // Elapsed physical 3/8" tape strip seconds (hits mechanical stop at 8.0s when LOOP=OFF!)
            v.vlStepPhase = seed; // Capstan wow/flutter LFO phase
            v.vlPrevSample = 0.0f; // Bank A formant 1 lp/bp states
            v.vlCurrSample = 0.0f;
            v.vlApPrev    = 0.0f;  // Bank A formant 2 states
            v.vlApState   = 0.0f;
            v.vlAirLpHi   = 0.0f;  // Passive analog Tone LPF state
            v.dx7Fb1      = 0.0f;  // Tape hiss color LP state
            v.dx7Fb2      = 0.0f;  // Tape preamp HPF prev
            v.ssm2044     = { 0.0f, 0.0f, 0.0f, 0.0f }; // Bank B formant 1 & 2 states
            v.ssm2044R    = { 0.0f, 0.0f, 0.0f, 0.0f }; // Mid-presence & stereo chorus/head states
            v.laRingPrevL = 0.0f; v.laRingPrevR = 0.0f;
            v.laRingDcL   = 0.0f; v.laRingDcR   = 0.0f;
            v.smoothCtrlA = -1.0f; v.smoothCtrlB = -1.0f;
        }
        if (s.synthModel == Model_TitanXa)
        {
            // Clean 1981 Oberheim OB-Xa Dual-CEM3340 + Dual-CEM3320 Voice Card Init!
            // Deterministic per-voice analog phase dispersion (free-running voice-card richness, zero comb thump!)
            static constexpr float kSeed1[6] = { 0.07f, 0.31f, 0.59f, 0.83f, 0.19f, 0.67f };
            for (int k = 0; k < 6; ++k)
                v.dx7Phase[static_cast<size_t>(k)] = kSeed1[k];
            v.dx7Fb1      = 0.0f;   // 4-pole CEM3320 feedback AC-HPF state
            v.dx7Fb2      = 0.0f;   // Pink noise state b0
            v.vlApPrev    = 0.0f;   // Pink noise state b1
            v.vlApState   = 0.0f;   // Pink noise state b2
            v.vlAirLpHi   = 0.0f;   // Upper/Double layer phase 1
            v.vlStepPhase = 0.23f;  // Upper/Double layer phase 2
            v.laRingPrevL = 0.0f;   // 2x-OS prev mixer L
            v.laRingPrevR = 0.0f;   // 2x-OS prev mixer R
            v.laRingDcL   = 0.0f;   // DC blocker L
            v.laRingDcR   = 0.0f;   // DC blocker R
            v.ssm2044     = { 0.0f, 0.0f, 0.0f, 0.0f }; // CEM3320 Filter L states
            v.ssm2044R    = { 0.0f, 0.0f, 0.0f, 0.0f }; // CEM3320 Filter R states
            v.ssmPrevIn   = 0.0f;   // DC prev L
            v.ssmPrevInR  = 0.0f;   // DC prev R
            v.smoothCtrlA = -1.0f;  // Smooth filter cutoff Hz
            v.smoothCtrlB = -1.0f;  // Smooth resonance
        }
        if (s.synthModel == Model_MonolithD)
        {
            // Clean Minimoog Model D 3-VCO + External Feedback Overload + 24dB Transistor Ladder Init!
            v.dx7Phase[0] = 0.0f;   // OSC 1 phase
            v.dx7Phase[1] = 0.13f;  // OSC 2 organic phase offset (eliminates mono comb-thump!)
            v.dx7Phase[2] = 0.41f;  // OSC 3 organic phase offset
            v.dx7Fb1      = 0.0f;   // Post-VCA -> External Input Overload feedback tap!
            v.dx7Fb2      = 0.0f;   // Pink noise b0
            v.vlApPrev    = 0.0f;   // Pink noise b1
            v.vlApState   = 0.0f;   // Pink noise b2
            v.vlAirLpHi   = 0.0f;   // Red mod-noise 1-pole LP state
            v.vlStepPhase = 0.0f;   // Ladder feedback 18 Hz AC-HPF state
            v.laRingPrevL = 0.0f;   // 2x-OS previous CP3 mixer sample
            v.laRingPrevR = 0.0f;   // Feedback loop 1-pole LPF (tames Nyquist harshness!)
            v.laRingDcL   = 0.0f;   // Output DC blocker y1
            v.laRingDcR   = 0.0f;   // Output DC blocker x1
            v.ssm2044     = { 0.0f, 0.0f, 0.0f, 0.0f }; // 4-pole Moog 24dB Transistor Ladder states
            v.smoothCtrlA = -1.0f;  // Smooth cutoff Hz
            v.smoothCtrlB = -1.0f;  // Smooth Emphasis
        }
        if (s.synthModel == Model_Patchwerk2600)
        {
            // Clean 1971 ARP 2600 3-VCO + 4014 Ring Mod + 4012/4072 VCF + Continuous Noise Color Init!
            v.dx7Phase[0] = 0.0f;   // VCO-1 phase
            v.dx7Phase[1] = 0.19f;  // VCO-2 phase
            v.dx7Phase[2] = 0.43f;  // VCO-3 phase
            v.dx7Fb1      = 0.0f;   // 4012/4072 feedback AC-HPF state
            v.dx7Fb2      = 0.0f;   // Pink noise b0
            v.vlApPrev    = 0.0f;   // Pink noise b1
            v.vlApState   = 0.0f;   // Pink noise b2
            v.vlAirLpHi   = 0.0f;   // Low-Freq (-6dB/oct) noise state
            v.vlStepPhase = 0.0f;   // 4072 iconic 10.5 kHz gentle HF rolloff LP state
            v.laRingPrevL = 0.0f;   // 2x-OS prev VCF input
            v.laRingDcL   = 0.0f;   // Output DC blocker y1
            v.laRingDcR   = 0.0f;   // Output DC blocker x1
            v.ssm2044     = { 0.0f, 0.0f, 0.0f, 0.0f }; // 4-pole 4012 / 4072 VCF states
            v.smoothCtrlA = -1.0f;  // Smooth cutoff Hz
            v.smoothCtrlB = -1.0f;  // Smooth resonance
        }
        if (s.synthModel == Model_Viper20)
        {
            // Clean 1978 Korg MS-20 / MS-20 FS Dual-VCO + Ring Mod + Serial Korg-35/LM13600 HPF->LPF + EG1(DAR) + EG2(HADSR) + ESP!
            v.dx7Phase[0] = 0.0f;   // VCO-1 phase
            v.dx7Phase[1] = 0.17f;  // VCO-2 phase
            v.dx7Fb1      = 0.0f;   // Post-VCA -> ESP Overdrive feedback tap
            v.dx7Fb2      = 0.0f;   // Patchbay Pink Noise b0
            v.vlApPrev    = 0.0f;   // Patchbay Pink Noise b1
            v.vlApState   = 0.0f;   // Patchbay Pink Noise b2
            v.vlAirLpHi   = 0.0f;   // ESP Bandpass LOW CUT HPF state
            v.vlStepPhase = 0.0f;   // ESP Bandpass HIGH CUT LPF state
            v.laRingPrevL = 0.0f;   // 2x-OS prev audio sample
            v.laRingPrevR = 0.0f;   // ESP AC-coupling DC blocker state
            v.laRingDcL   = 0.0f;   // Output DC blocker y1
            v.laRingDcR   = 0.0f;   // Output DC blocker x1
            v.ssm2044     = { 0.0f, 0.0f, 0.0f, 0.0f }; // [0..1]=VC HPF states, [2..3]=VC LPF states
            v.smoothCtrlA = -1.0f;  // Smooth LPF cutoff
            v.smoothCtrlB = -1.0f;  // Smooth HPF cutoff
            v.smoothCtrlC = -1.0f;  // Smooth LPF peak
            v.smoothCtrlD = -1.0f;  // Smooth HPF peak
            const float h = juce::jlimit(0.0f, 1.0f, s.envS[1]);
            v.clavContactSec = (h > 0.01f) ? (h * h * 1.80f) : 0.0f; // EG-2 HOLD TIME (0..1.8s, Manual p.6!)
            v.clavWasHeld    = false;
            v.clavContactDur = (s.envA[1] > 0.004f) ? juce::jlimit(0.0f, 2.5f, s.envA[1]) : 0.0f; // EG-1 DELAY!
            v.clavContactAmp = 0.0f; // EG-1 current output (0..1)
        }
        if (s.synthModel == Model_Acidline303)
        {
            // Clean 1982 Roland TB-303 Bass Line Init: preserve C13 Accent Capacitor (v.dx7Fb1) across consecutive notes so rapid accents stack!
            v.dx7Phase[0]    = 0.0f;  // Phase-locked acid sawtooth/square attack!
            v.dx7Fb2         = 1.0f;  // Retrigger TB-303 exponential Filter Envelope to 1.0!
            v.vlApState      = 0.0f;  // VCO AC-coupling cap
            v.vlAirLpHi      = 0.0f;  // Stinchcombe ~18 Hz feedback AC-coupling cap
            v.vlStepPhase    = 0.0f;  // Acid Overdrive tone LPF
            v.laRingPrevL    = 0.0f;  // 2x-OS prev sample
            v.laRingDcL      = 0.0f;  // Output DC blocker y1
            v.laRingDcR      = 0.0f;  // Output DC blocker x1
            v.ssm2044        = { 0.0f, 0.0f, 0.0f, 0.0f }; // 4-pole C/2, C, C, C Diode Ladder!
            v.smoothCtrlA    = -1.0f; // Smooth base cutoff
            v.smoothCtrlB    = -1.0f; // Smooth resonance
            v.clavContactAmp = (vel > 0.72f || s.subDirect) ? 1.0f : 0.0f; // Accented note flag!
            v.clavContactSec = target; // Instant pitch snap on non-slide notes!
        }
        if (s.synthModel == Model_Pulse101)
        {
            // Clean 1982 Roland SH-101 CEM3340 + Phase-Locked CMOS Sub-Divider + IR3109 24dB OTA Init!
            v.dx7Phase[0] = 0.0f; // Master CEM3340 VCO phase (0..1)
            v.dx7Phase[1] = 0.0f; // Phase-locked CMOS flip-flop divider counter (0..3 -> -1 oct & -2 oct zero drift!)
            v.dx7Fb1      = 0.0f; // IR3109 feedback AC-HPF state
            v.dx7Fb2      = 0.0f; // Tone tilt shelf LP state
            v.vlApPrev    = 0.0f; // Crusher sample-and-hold sample
            v.vlApState   = 0.0f; // Crusher phase accumulator
            v.laRingPrevL = 0.0f; // 2x-OS prev mixer sample
            v.laRingDcL   = 0.0f; // Output DC blocker y1
            v.laRingDcR   = 0.0f; // Output DC blocker x1
            v.ssm2044     = { 0.0f, 0.0f, 0.0f, 0.0f }; // 4-pole IR3109 24dB OTA states
            v.smoothCtrlA = -1.0f; // Smooth cutoff Hz
            v.smoothCtrlB = -1.0f; // Smooth resonance
        }
        if (s.synthModel == Model_NomadII)
        {
            // Official ARP Odyssey Service Manual (Models 2800-2823) Board B/C Init:
            //   LFO reset on fresh key depression (p.9 §2.2.2) + optional KYBD S&H trigger (p.9 §2.2.1)!
            bool anyOtherHeld = false;
            for (const auto& ov : voices)
                if (&ov != &v && ov.active && ov.held) { anyOtherHeld = true; break; }
            if (!anyOtherHeld)
                odysseyLfoPhase = 0.0f;
            if (s.lfoMode[0] == 1)
            {
                odysseyShRng = odysseyShRng * 1664525u + 1013904223u;
                odysseyShHold = (static_cast<float>(odysseyShRng >> 16) / 32768.0f) - 1.0f;
            }
            v.dx7Phase[0] = 0.0f; // VCO-1 phase (0..1)
            v.dx7Phase[1] = 0.0f; // VCO-2 phase (0..1)
            v.dx7Fb1      = 0.0f; // VCF feedback AC-coupling cap
            v.dx7Fb2      = 0.0f; // Post-VCF 6dB HPF state (C3, R13, P3)
            v.vlApPrev    = 0.0f; // Pink noise filter b1
            v.vlApState   = 0.0f; // Pink noise filter b2
            v.vlAirLpHi   = 0.0f; // Rev 3 4075 vintage ~12.5 kHz RC top-end cap
            v.vlStepPhase = 0.0f; // Post-VCF HPF prev input
            v.laRingPrevL = 0.0f; // 2x-OS prev mixer sample
            v.laRingDcL   = 0.0f; // Output DC blocker y1
            v.laRingDcR   = 0.0f; // Output DC blocker x1
            v.ssm2044     = { 0.0f, 0.0f, 0.0f, 0.0f }; // 4023 2-pole / 4035 & 4075 4-pole ZDF states
            v.smoothCtrlA = -1.0f; // Smooth VCF cutoff Hz
            v.smoothCtrlB = -1.0f; // Smooth VCF resonance
        }
        if (s.synthModel == Model_Vektor7)
        {
            // Model_Vektor7 (Yamaha DX7) DSP intentionally shelved for full ground-up rewrite (UI preserved intact).
            v.dx7Phase.fill(0.0f);
            v.dx7Fb1 = 0.0f;
            v.dx7Fb2 = 0.0f;
        }
        if (s.synthModel == Model_ClavierII)
        {
            // Official 1980-1984 NED Synclavier II 50 kHz FM/Additive Voice Card Init!
            v.dx7Phase.fill(0.0f);
            v.vlApPrev = 0.0f;      // 50 kHz output reconstruction LPF L
            v.vlApState = 0.0f;     // 50 kHz output reconstruction LPF R
            v.laRingDcL = 0.0f;     // DC blocker L
            v.laRingDcR = 0.0f;     // DC blocker R
            v.laRingPrevL = 0.0f;   // DC prev L
            v.laRingPrevR = 0.0f;   // DC prev R
            v.clavContactSec = 0.0f;// Per-voice note-age timer (drives P3-4 Partial Delay, Timbre Frame Splice & Vibrato Attack!)
            v.smoothCtrlA = -1.0f;
            v.smoothCtrlB = -1.0f;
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
        // Authentic 1982 Roland TB-303 SLIDE (Legato): NO envelope retrigger, continuous phase, 60ms RC glide to new pitch!
        if (s.synthModel == Model_Acidline303)
        {
            if (vel > 0.72f || s.subDirect)
                v.clavContactAmp = 1.0f;
        }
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
            if (monoStackSize == 0)
            {
                // Stack is completely empty -> release ALL held voices cleanly (prevents ghost stuck notes after rapid slides or poly->mono switches!)
                for (auto& v : voices)
                {
                    if (v.active && v.held)
                    {
                        v.held = false;
                        if (sustainPedalDown)
                            v.sustained = true;
                        else if (s.synthModel == Model_Viper20 && v.clavContactSec > 1e-4f)
                            v.clavWasHeld = true;
                        else
                            for (auto& e : v.envs) e.noteOff();
                    }
                }
                return;
            }
        }
        bool matchedAny = false;
        for (auto& v : voices)
        {
            bool chMatches = (!s.mpeEnabled) || (v.midiChannel == ch);
            if (v.active && v.held && v.midiNote == note && chMatches)
            {
                matchedAny = true;
                v.held = false;
                if (sustainPedalDown)
                    v.sustained = true;
                else if (s.synthModel == Model_Viper20 && v.clavContactSec > 1e-4f)
                    v.clavWasHeld = true; // MS-20 EG-2 HOLD TIME extends gate until timer expires!
                else
                    for (auto& e : v.envs) e.noteOff();
            }
        }
        // Fallback safety: if MPE channel mismatch or mid-note MPE toggle prevented a match, release any held voice with this MIDI note!
        if (!matchedAny)
        {
            for (auto& v : voices)
            {
                if (v.active && v.held && v.midiNote == note)
                {
                    v.held = false;
                    if (sustainPedalDown)
                        v.sustained = true;
                    else
                        for (auto& e : v.envs) e.noteOff();
                }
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
            v.clavContactSec = 0.0f;
            v.clavWasHeld = false;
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

    ParamSnapshot s;
    readParameters(apvts, s);

    // Lock-free Panic / All-Notes-Off request from UI (runs BEFORE arpEngine & current block's MIDI so fresh downbeat NoteOns are never killed!)
    if (pendingAllNotesOff.exchange(false, std::memory_order_acq_rel))
    {
        arpEngine.reset();
        sustainPedalDown = false;
        monoStackSize = 0;
        if (s.synthModel == Model_ModelV)
            chimeraVocal.reset();
        for (auto& vv : voices)
        {
            vv.held = false;
            vv.sustained = false;
            vv.clavContactSec = 0.0f;
            vv.clavWasHeld = false;
            for (auto& e : vv.envs) e.noteOff();
        }
    }

    // 1. Process Scale Lock, Chord Mode, Strum/Humanize, and 16-Step Arpeggiator BEFORE synthesis!
    arpEngine.processMidi(midiMessages, numSamples, apvts, bpm);

    // Switching Poly <-> Mono <-> Legato while keys are held: flush stale mono stack & release orphaned held notes!
    if (lastPolyMode >= 0 && s.polyMode != lastPolyMode)
    {
        monoStackSize = 0;
        for (auto& vv : voices)
        {
            if (vv.active && vv.held)
            {
                vv.held = false;
                for (auto& e : vv.envs) e.noteOff();
            }
        }
    }
    lastPolyMode = s.polyMode;
    if (lastRenderedModel >= 0 && s.synthModel != lastRenderedModel)
    {
        // Zero-alloc cross-engine voice-scratch sanitizer: wraps any wide-range phase/tape index (e.g. Magne OM-1
        // tapePos up to 49,152) cleanly into [0,1) and bounds filter states without abrupt zeroing clicks!
        auto wrapPh = [](float x) noexcept -> float
        {
            if (!(x > -1e6f && x < 1e6f)) return 0.0f;
            x -= std::floor(x);
            return (x >= 0.0f && x < 1.0f) ? x : 0.0f;
        };
        auto clampSt = [](float x) noexcept -> float { return (x > -2.0f && x < 2.0f) ? x : 0.0f; };
        for (auto& vv : voices)
        {
            for (auto& ph : vv.dx7Phase) ph = wrapPh(ph);
            vv.dx7Fb1 = clampSt(vv.dx7Fb1); vv.dx7Fb2 = clampSt(vv.dx7Fb2);
            for (auto& f : vv.ssm2044)  f = clampSt(f);
            for (auto& f : vv.ssm2044R) f = clampSt(f);
            vv.ssmPrevIn = clampSt(vv.ssmPrevIn); vv.ssmPrevInR = clampSt(vv.ssmPrevInR);
            vv.laPcmAge = (vv.laPcmAge >= 0.0f && vv.laPcmAge < 100.0f) ? vv.laPcmAge : 0.0f;
            vv.laRingPrevL = clampSt(vv.laRingPrevL); vv.laRingPrevR = clampSt(vv.laRingPrevR);
            vv.laRingDcL   = clampSt(vv.laRingDcL);   vv.laRingDcR   = clampSt(vv.laRingDcR);
            vv.vlStepPhase = wrapPh(vv.vlStepPhase);
            vv.vlPrevSample = clampSt(vv.vlPrevSample); vv.vlCurrSample = clampSt(vv.vlCurrSample);
            vv.vlJetState   = clampSt(vv.vlJetState);
            vv.vlApPrev = clampSt(vv.vlApPrev); vv.vlApState = clampSt(vv.vlApState); vv.vlAirLpHi = clampSt(vv.vlAirLpHi);
            vv.smoothCtrlA = vv.smoothCtrlB = -1.0f;
            vv.smoothCtrlC = clampSt(vv.smoothCtrlC); vv.smoothCtrlD = clampSt(vv.smoothCtrlD);
        }
    }
    lastRenderedModel = s.synthModel;
    s.fx.bpm              = bpm;
    s.fx.ppqPosition      = ppqPosition;
    s.fx.hostPlaying      = hostPlaying;
    s.fx.junoBbdMode      = (s.synthModel == Model_Aurelia106);
    s.fx.springReverbMode = (s.synthModel == Model_Patchwerk2600);
    s.fx.highShelfAir     = (s.synthModel <= Model_Pulse101) ? getSynthModelProfile(s.synthModel).highShelfAir : 0.0f;
    if (s.synthModel == Model_MelloMicro)
    {
        melloKeyMask.store(0u, std::memory_order_relaxed);
        melloMeterA.store(melloMeterA.load(std::memory_order_relaxed) * 0.72f, std::memory_order_relaxed);
        melloMeterB.store(melloMeterB.load(std::memory_order_relaxed) * 0.72f, std::memory_order_relaxed);
    }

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
        (s.synthModel == Model_OracleV || s.synthModel == Model_Helios8 || s.synthModel == Model_Solstice80 || s.synthModel == Model_Aurelia106 || s.synthModel == Model_TitanXa || s.synthModel == Model_MonolithD || s.synthModel == Model_Patchwerk2600 || s.synthModel == Model_Pulse101 || s.synthModel == Model_NomadII || s.synthModel == Model_Vektor7 || s.synthModel == Model_ClavierII || s.synthModel == Model_Hexa6 || s.synthModel == Model_PageIIx || s.synthModel == Model_Acidline303 || s.synthModel == Model_Linear50 || s.synthModel == Model_MeridianM1 || s.synthModel == Model_VirtuosoVL1 || s.synthModel == Model_Colossus55 || s.synthModel == Model_Cobalt22 || s.synthModel == Model_PhaseZ1 || s.synthModel == Model_HyperTwin || s.synthModel == Model_TitanX8 || s.synthModel == Model_Brute12 || s.synthModel == Model_NordicLead),
        (s.synthModel == Model_Solstice80 || s.synthModel == Model_Vektor7 || s.synthModel == Model_Linear50 || s.synthModel == Model_Cobalt22 || s.synthModel == Model_PhaseZ1 || s.synthModel == Model_Brute12)
    };
    bool modWheelRoutedInMatrix = false;
    for (int m = 0; m < 8; ++m)
    {
        // Phase Z1 runs its own dedicated 4-Wave CZ Vibrato + Vibrato Delay on mod1_amt (prevent double-vibrato!)
        if (m == 0 && s.synthModel == Model_PhaseZ1 && s.modSrc[0] == ModSrc_Lfo1 && s.modDst[0] == ModDst_OscAPitch)
            continue;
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

        // Global Prophet-5 Rev4 / Roland Jupiter-8 LFO phase snapshot for this sub-block
        const float p5LfoPhStart = p5LfoPhase;
        if (s.synthModel == Model_OracleV)
        {
            const float lfoNorm = juce::jlimit(0.0f, 1.0f, std::log(std::max(0.05f, s.lfoRate[0]) / 0.05f) / std::log(40.0f / 0.05f));
            const float p5LfoHz = 0.022f * std::pow(22727.0f, lfoNorm * 0.85f); // 0.022 Hz .. ~110 Hz musical spread!
            p5LfoPhase += p5LfoHz * (nF / sr);
            p5LfoPhase -= std::floor(p5LfoPhase);
        }
        const float jp8LfoPhStart = jp8LfoPhase;
        const float jp8LfoHoldStart = jp8LfoHold;
        if (s.synthModel == Model_Helios8)
        {
            const float jp8LfoHz = juce::jlimit(0.05f, 32.0f, s.lfoRate[0]);
            jp8LfoPhase += jp8LfoHz * (nF / sr);
            if (jp8LfoPhase >= 1.0f)
            {
                jp8LfoPhase -= std::floor(jp8LfoPhase);
                jp8LfoRng = jp8LfoRng * 1664525u + 1013904223u;
                jp8LfoHold = (static_cast<float>(jp8LfoRng >> 8) * (1.0f / 8388608.0f)) - 1.0f;
            }
        }

        const float cs80SubStart  = cs80SubPhase;
        const float cs80PwmStart  = cs80PwmPhase;
        const float cs80RingStart = cs80RingPhase;
        if (s.synthModel == Model_Solstice80)
        {
            const float subHz = juce::jlimit(0.05f, 25.0f, s.lfoRate[0]);
            cs80SubPhase += subHz * (nF / sr);
            cs80SubPhase -= std::floor(cs80SubPhase);
            const float pwmHz = juce::jlimit(0.15f, 12.0f, s.lfoRate[2]);
            cs80PwmPhase += pwmHz * (nF / sr);
            cs80PwmPhase -= std::floor(cs80PwmPhase);
            const float rmNorm = juce::jlimit(0.0f, 1.0f, std::log(std::max(0.05f, s.lfoRate[1]) / 0.05f) / std::log(25.0f / 0.05f));
            const float rmHz   = 0.8f * std::pow(2250.0f, rmNorm); // 0.8 Hz .. 1800 Hz authentic CS-80 Ring Mod carrier!
            cs80RingPhase += rmHz * (nF / sr);
            cs80RingPhase -= std::floor(cs80RingPhase);
        }

        const float junoLfoStart = juno60LfoPhase;
        bool junoLfoWrapped = false;
        if (s.synthModel == Model_Aurelia106)
        {
            const float jHz = juce::jlimit(0.05f, 25.0f, s.lfoRate[0]);
            juno60LfoPhase += jHz * (nF / sr);
            if (juno60LfoPhase >= 1.0f) { juno60LfoPhase -= std::floor(juno60LfoPhase); junoLfoWrapped = true; }
        }

        const float obXaLfoStart = obXaLfoPhase;
        float obXaLfoVal = 0.0f;
        if (s.synthModel == Model_TitanXa)
        {
            // Official 1981 Oberheim OB-Xa Manual p.9: Master LFO (0.1..20 Hz, Sine / Square / Sample & Hold)
            const float obHz = juce::jlimit(0.10f, 20.0f, s.lfoRate[0]);
            obXaLfoPhase += obHz * (nF / sr);
            if (obXaLfoPhase >= 1.0f)
            {
                obXaLfoPhase -= std::floor(obXaLfoPhase);
                obXaLfoRng = obXaLfoRng * 1664525u + 1013904223u;
                obXaLfoHold = (static_cast<float>(obXaLfoRng >> 16) / 32768.0f) - 1.0f;
            }
            if (s.lfoShape[0] == 4)      obXaLfoVal = (obXaLfoStart < 0.5f) ? 1.0f : -1.0f;
            else if (s.lfoShape[0] == 5) obXaLfoVal = obXaLfoHold;
            else                         obXaLfoVal = FastTrigLUT::get().sin01(obXaLfoStart);
        }

        const float miniLfoStart = miniLfoPhase;
        if (s.synthModel == Model_MonolithD)
        {
            const float mHz = juce::jlimit(0.05f, 30.0f, s.lfoRate[0]);
            miniLfoPhase += mHz * (nF / sr);
            if (miniLfoPhase >= 1.0f) miniLfoPhase -= std::floor(miniLfoPhase);
        }

        float arpShVal = 0.0f;
        if (s.synthModel == Model_Patchwerk2600)
        {
            // Official ARP 2600 Manual p.41 & p.47: Internal Clock (0.2..30 Hz) -> Sample & Hold -> Lag Voltage Processor!
            const float clkHz = juce::jlimit(0.20f, 30.0f, s.lfoRate[0]);
            arpShPhase += clkHz * (nF / sr);
            if (arpShPhase >= 1.0f)
            {
                arpShPhase -= std::floor(arpShPhase);
                arpShRng = arpShRng * 1664525u + 1013904223u;
                arpShHold = (static_cast<float>(arpShRng >> 16) / 32768.0f) - 1.0f;
            }
            const float lagAmt = juce::jlimit(0.0f, 1.0f, s.oscADetune);
            if (lagAmt > 0.01f)
            {
                const float lagTau = 0.004f + lagAmt * lagAmt * 0.24f;
                const float lagA   = 1.0f - std::exp(-(nF / sr) / lagTau);
                arpShSlew += lagA * (arpShHold - arpShSlew);
                arpShVal = arpShSlew;
            }
            else
            {
                arpShSlew = arpShHold;
                arpShVal  = arpShHold;
            }
        }

        float ms20ModBus = 0.0f;
        if (s.synthModel == Model_Viper20)
        {
            // Official 1978 Korg MS-20 Manual p.6: Continuous Morphing MG (Falling Saw <-> Tri <-> Rising Saw) + S&H Clock!
            const float mgHz = juce::jlimit(0.05f, 35.0f, s.lfoRate[0]);
            ms20MgPhase += mgHz * (nF / sr);
            if (ms20MgPhase >= 1.0f)
            {
                ms20MgPhase -= std::floor(ms20MgPhase);
                ms20ShRng = ms20ShRng * 1664525u + 1013904223u;
                const float r1 = (static_cast<float>(ms20ShRng >> 16) / 32768.0f) - 1.0f;
                ms20ShRng = ms20ShRng * 1664525u + 1013904223u;
                const float r2 = (static_cast<float>(ms20ShRng >> 16) / 32768.0f) - 1.0f;
                ms20ShHold = 0.5f * (r1 + r2); // Pink-weighted S&H output (Manual p.7 & p.34!)
            }
            const float w = juce::jlimit(0.03f, 0.97f, s.oscADetune);
            const float mgTri = (ms20MgPhase < w)
                ? (-1.0f + 2.0f * (ms20MgPhase / w))
                : (1.0f - 2.0f * ((ms20MgPhase - w) / (1.0f - w)));
            ms20MgLed.store(ms20MgPhase < 0.32f ? 1.0f : 0.0f, std::memory_order_relaxed);
            ms20ModBus = s.subOn ? ms20ShHold : mgTri; // S&H OUT -> T.EXT replaces MG Triangle when S&H switch is ON!
        }

        float sh101LfoVal = 0.0f;
        bool  sh101LfoWrapped = false;
        if (s.synthModel == Model_Pulse101)
        {
            // Official Roland SH-101 Manual p.4: Modulator 0.1..30 Hz (Sin / Tri / Saw / Sqr / Random S&H / Noise + LFO ENV TRIG!)
            const float lfoHz = juce::jlimit(0.10f, 30.0f, s.lfoRate[0]);
            sh101LfoPhase += lfoHz * (nF / sr);
            if (sh101LfoPhase >= 1.0f)
            {
                sh101LfoPhase -= std::floor(sh101LfoPhase);
                sh101LfoWrapped = true;
                sh101LfoRng = sh101LfoRng * 1664525u + 1013904223u;
                sh101LfoHold = (static_cast<float>(sh101LfoRng >> 16) / 32768.0f) - 1.0f;
            }
            const int lSh = juce::jlimit(0, 5, s.lfoShape[0]);
            if (lSh == 0)      sh101LfoVal = FastTrigLUT::get().sin01(sh101LfoPhase);
            else if (lSh == 1) sh101LfoVal = (sh101LfoPhase < 0.25f) ? (4.0f * sh101LfoPhase) : ((sh101LfoPhase < 0.75f) ? (2.0f - 4.0f * sh101LfoPhase) : (4.0f * sh101LfoPhase - 4.0f));
            else if (lSh == 2) sh101LfoVal = 1.0f - 2.0f * sh101LfoPhase; // Falling Saw
            else if (lSh == 3) sh101LfoVal = (sh101LfoPhase < 0.5f) ? 1.0f : -1.0f;
            else if (lSh == 4) sh101LfoVal = sh101LfoHold; // Stepped Random S&H!
            else
            {
                sh101LfoRng = sh101LfoRng * 1664525u + 1013904223u;
                sh101LfoVal = (static_cast<float>(sh101LfoRng >> 16) / 32768.0f) - 1.0f; // Continuous Noise!
            }
        }

        float odysseyLfoSine = 0.0f;
        float odysseyLfoSqr  = 1.0f;
        bool  odysseyLfoWrapped = false;
        int   odysseyDuoPrimary = -1;
        float odysseyDuoLowFreq = 0.0f;
        float odysseyDuoHighFreq = 0.0f;
        if (s.synthModel == Model_NomadII)
        {
            // Official ARP Odyssey Service Manual (p.9 §2.2.1-2.2.2 & p.12 §2.5.1-2.5.2):
            //   Global LFO (0.1..25 Hz Sine + Square) -> S&H Mixer (VCO1 + Noise/VCO2) -> Output Lag (P16)!
            const float lfoHz = juce::jlimit(0.10f, 25.0f, s.lfoRate[0]);
            odysseyLfoPhase += lfoHz * (nF / sr);
            if (odysseyLfoPhase >= 1.0f)
            {
                odysseyLfoPhase -= std::floor(odysseyLfoPhase);
                odysseyLfoWrapped = true;
                if (s.lfoMode[0] == 0) // LFO Trigger clocks Sample & Hold!
                {
                    odysseyShRng = odysseyShRng * 1664525u + 1013904223u;
                    const float n1 = (static_cast<float>(odysseyShRng >> 16) / 32768.0f) - 1.0f;
                    odysseyShRng = odysseyShRng * 1664525u + 1013904223u;
                    const float n2 = (static_cast<float>(odysseyShRng >> 16) / 32768.0f) - 1.0f;
                    const float sh1Amt = juce::jlimit(0.0f, 1.0f, s.oscADetune);
                    const float sh2Amt = juce::jlimit(0.0f, 1.0f, std::abs(s.modAmt[3]));
                    const float v1Snap = (voices[0].active ? (2.0f * voices[0].dx7Phase[0] - 1.0f) : n1);
                    const float totSh  = sh1Amt + sh2Amt;
                    if (totSh > 0.04f)
                        odysseyShHold = juce::jlimit(-1.0f, 1.0f, (v1Snap * sh1Amt + (0.5f * (n1 + n2)) * sh2Amt) / std::max(0.5f, totSh));
                    else
                        odysseyShHold = 0.5f * (n1 + n2); // Clean random S&H default when mixer faders at 0!
                }
            }
            odysseyLfoSine = FastTrigLUT::get().sin01(odysseyLfoPhase);
            odysseyLfoSqr  = (odysseyLfoPhase < 0.5f) ? 1.0f : -1.0f;

            // Output Lag RC Slew Processor (P16, 1 ms stepped -> 240 ms smooth glide, SR-invariant!)
            const float lagAmt = juce::jlimit(0.0f, 1.0f, s.vintageDrift);
            const float lagTau = 0.0008f + lagAmt * lagAmt * 0.240f;
            const float lagA   = 1.0f - std::exp(-(nF / sr) / lagTau);
            odysseyShLag += lagA * (odysseyShHold - odysseyShLag);

            // True Hardware ARP Odyssey Duophonic Priority (Manual p.4 §1.9 & p.8 §2.1.6):
            //   When polyMode==0 & both voices[0] and voices[1] are active (non-MPE),
            //   VCO-1 plays the LOWEST held key & VCO-2 plays the HIGHEST held key through ONE shared RingMod/Sync/VCF/HPF/VCA!
            if (s.polyMode == 0 && !s.mpeEnabled && !hostMpeZoneActive && voices[0].active && voices[1].active)
            {
                odysseyDuoPrimary = 0;
                const bool h0 = voices[0].held || voices[0].sustained;
                const bool h1 = voices[1].held || voices[1].sustained;
                if (h0 && h1)
                {
                    odysseyDuoLowFreq  = std::min(voices[0].targetFreq, voices[1].targetFreq);
                    odysseyDuoHighFreq = std::max(voices[0].targetFreq, voices[1].targetFreq);
                }
                else if (h1 && !h0)
                {
                    odysseyDuoLowFreq = odysseyDuoHighFreq = voices[1].targetFreq;
                    voices[0].held = true; // Keep primary shared path smoothly open while upper key is held!
                    voices[0].envs[0].noteOn();
                }
                else
                {
                    odysseyDuoLowFreq  = std::min(voices[0].currentFreq, voices[1].currentFreq);
                    odysseyDuoHighFreq = std::max(voices[0].currentFreq, voices[1].currentFreq);
                }
            }
        }

        // Model_Vektor7 (Yamaha DX7) global LFO DSP intentionally shelved for full ground-up rewrite.

        float clavierVibSin = 0.0f;
        float clavierPanSin = 0.0f;
        if (s.synthModel == Model_ClavierII)
        {
            // Official NED Synclavier II Vibrato LFO + Dynamic Stereo Panning Orbit!
            const float vibHz = juce::jlimit(0.15f, 18.0f, s.lfoRate[0]);
            clavierLfoPhase += vibHz * (nF / sr);
            if (clavierLfoPhase >= 1.0f) clavierLfoPhase -= std::floor(clavierLfoPhase);
            clavierVibSin = FastTrigLUT::get().sin01(clavierLfoPhase);

            const float panHz = juce::jlimit(0.12f, 6.0f, 0.28f + s.lfoRate[0] * 0.14f);
            clavierPanPhase += panHz * (nF / sr);
            if (clavierPanPhase >= 1.0f) clavierPanPhase -= std::floor(clavierPanPhase);
            clavierPanSin = FastTrigLUT::get().sin01(clavierPanPhase);
        }

        float polysixMgSin = 0.0f;
        if (s.synthModel == Model_Hexa6)
        {
            // Official 1981 Korg Polysix Service Manual p.1 & p.7 (KLM-367): Global MG (0.1..20 Hz)!
            const float mgHz = juce::jlimit(0.10f, 20.0f, s.lfoRate[0]);
            polysixMgPhase += mgHz * (nF / sr);
            if (polysixMgPhase >= 1.0f) polysixMgPhase -= std::floor(polysixMgPhase);
            polysixMgSin = FastTrigLUT::get().sin01(polysixMgPhase);
        }

        for (size_t vIdx = 0; vIdx < voices.size(); ++vIdx)
        {
            auto& v = voices[vIdx];
            if (!v.active) continue;

            // Authentic Prophet-5 Rev4->Rev1 & Roland Jupiter-8 IR3R01 per-voice ADSR timing tolerance + Key Follow!
            float e0A = s.envA[0], e0D = s.envD[0], e0R = s.envR[0];
            float e1A = s.envA[1], e1D = s.envD[1], e1R = s.envR[1];
            if (s.synthModel == Model_OracleV)
            {
                static constexpr float kP5EnvCap[5] = { -0.22f, +0.18f, -0.09f, +0.26f, -0.14f };
                const float vCap = 1.0f + kP5EnvCap[vIdx % 5u] * juce::jlimit(0.0f, 1.0f, s.vintageDrift);
                e0A *= vCap; e0D *= vCap; e0R = s.flt2Parallel ? 0.016f : (e0R * vCap);
                e1A *= vCap; e1D *= vCap; e1R = s.flt2Parallel ? 0.016f : (e1R * vCap);
            }
            else if (s.synthModel == Model_Helios8)
            {
                // Official JUPITER-08 Manual p.10: ENV KEY FOLLOW shortens ADR on higher notes & lengthens on lower notes!
                // Plus p.37 CONDITION deterministic 8-voice IR3R01 capacitor spread!
                static constexpr float kJp8EnvCap[8] = { -0.12f, +0.10f, -0.06f, +0.14f, -0.09f, +0.08f, -0.13f, +0.11f };
                const float cndi = juce::jlimit(0.0f, 1.0f, s.vintageDrift);
                const float octFromC4 = (static_cast<float>(v.midiNote) - 60.0f) * (1.0f / 12.0f);
                const float kfScale = s.flt2Parallel ? std::pow(2.0f, juce::jlimit(-2.0f, 2.0f, -octFromC4 * 0.45f)) : 1.0f;
                const float vCap = (1.0f + kJp8EnvCap[vIdx & 7u] * cndi) * kfScale;
                e0A = juce::jlimit(0.001f, 5.0f, e0A * vCap); e0D = juce::jlimit(0.005f, 6.0f, e0D * vCap); e0R = juce::jlimit(0.005f, 8.0f, e0R * vCap);
                e1A = juce::jlimit(0.001f, 5.0f, e1A * vCap); e1D = juce::jlimit(0.005f, 6.0f, e1D * vCap); e1R = juce::jlimit(0.005f, 8.0f, e1R * vCap);
            }
            else if (s.synthModel == Model_Aurelia106)
            {
                // Official Roland JUNO-60 Manual p.6: TRIG ENV retriggers envelopes on every LFO cycle while held!
                if (s.subDirect && junoLfoWrapped && v.held)
                {
                    v.envs[0].noteOn();
                    v.envs[1].noteOn();
                }
                // CONDITION + CIRCUIT MOD motherboard trimmer voice-card ADSR spread (Manual p.7!)
                static constexpr float kJ60Cap[6] = { -0.10f, +0.09f, -0.05f, +0.12f, -0.08f, +0.07f };
                const float cMod = juce::jlimit(0.0f, 1.0f, s.vintageDrift * 0.55f + s.oscADetune * 0.85f);
                const float vCap = 1.0f + kJ60Cap[vIdx % 6u] * cMod;
                e0A = juce::jlimit(0.001f, 5.0f, e0A * vCap); e0D = juce::jlimit(0.005f, 6.0f, e0D * vCap); e0R = juce::jlimit(0.005f, 8.0f, e0R * vCap);
                e1A = juce::jlimit(0.001f, 5.0f, e1A * vCap); e1D = juce::jlimit(0.005f, 6.0f, e1D * vCap); e1R = juce::jlimit(0.005f, 8.0f, e1R * vCap);
                // VCA GATE mode (lfo2_shape == 2): instant organ gate (3ms click-free attack/release, full sustain!)
                if (s.lfoShape[1] == 2)
                {
                    e0A = 0.003f; e0D = 0.005f; e0R = 0.008f;
                }
            }
            else if (s.synthModel == Model_TitanXa)
            {
                // Official 1981 Oberheim OB-Xa 8-Voice Card CEM3310 Dual ADSR tolerances (Manual p.5 & p.12!)
                static constexpr float kObEnvCap[8] = { -0.11f, +0.09f, -0.06f, +0.13f, -0.08f, +0.07f, -0.12f, +0.10f };
                const float vCap = 1.0f + kObEnvCap[vIdx & 7u] * juce::jlimit(0.0f, 1.0f, s.vintageDrift);
                e0A = juce::jlimit(0.0015f, 5.0f, e0A * vCap); e0D = juce::jlimit(0.005f, 6.0f, e0D * vCap); e0R = juce::jlimit(0.005f, 8.0f, e0R * vCap);
                e1A = juce::jlimit(0.0015f, 5.0f, e1A * vCap); e1D = juce::jlimit(0.005f, 6.0f, e1D * vCap); e1R = juce::jlimit(0.005f, 8.0f, e1R * vCap);
            }
            else if (s.synthModel == Model_MonolithD)
            {
                // Official Minimoog Model D Manual p.13, 23, 30-31: Dual ADS Contour Generators + White DECAY Switch!
                // When DECAY switch (flt2_parallel) is ON: release time == DECAY TIME knob!
                // When DECAY switch is OFF: instant snappy 6ms gate cut!
                e0A = juce::jlimit(0.001f, 10.0f, e0A);
                e0D = juce::jlimit(0.004f, 10.0f, e0D);
                e0R = s.flt2Parallel ? e0D : 0.006f;
                e1A = juce::jlimit(0.001f, 10.0f, e1A);
                e1D = juce::jlimit(0.004f, 10.0f, e1D);
                e1R = s.flt2Parallel ? e1D : 0.006f;
            }
            else if (s.synthModel == Model_Viper20)
            {
                // Official 1978 Korg MS-20 Manual p.6: EG-2 5-Stage HADSR HOLD TIME extends trigger gate!
                if (v.clavContactSec > 0.0f)
                {
                    v.clavContactSec = std::max(0.0f, v.clavContactSec - (nF / sr));
                    if (v.clavContactSec <= 1e-5f && !v.held && !v.sustained && v.clavWasHeld)
                    {
                        v.clavWasHeld = false;
                        for (auto& e : v.envs) e.noteOff();
                    }
                }
                else if (v.clavWasHeld && !v.held && !v.sustained)
                {
                    v.clavWasHeld = false;
                    for (auto& e : v.envs) e.noteOff();
                }
            }
            else if (s.synthModel == Model_Pulse101)
            {
                // Official Roland SH-101 Manual p.4:
                //   ENV TRIG == 1 (LFO): retriggers ADSR on every Modulator cycle while key is held!
                //   VCA MODE == 1 (GATE, subDirect): fixed organ gate on VCA while ADSR still sweeps VCF/PWM!
                if (s.flt2Mode == 1 && sh101LfoWrapped && v.held)
                {
                    v.envs[0].noteOn();
                    v.envs[1].noteOn();
                }
                // ENV 1 = ADSR for VCF/PWM (and VCA when VCA MODE == ENV); mirror onto ENV 2 so GATE mode keeps VCF ADSR!
                e1A = e0A; e1D = e0D; e1R = e0R;
                if (s.subDirect)
                {
                    // VCA MODE = GATE: instant 3ms click-free attack/release, full sustain!
                    e0A = 0.003f; e0D = 0.005f; e0R = 0.008f;
                }
            }
            else if (s.synthModel == Model_NomadII)
            {
                // Official ARP Odyssey Manual p.5 & p.10 (§2.3.3-2.3.4):
                //   ENV1 = ADSR (5ms..5s A, 10ms..8s D, 0..100% S, 15ms..10s R)
                //   ENV2 = AR Envelope Generator (Attack/Release, sustain pinned to 1.0!)
                //   LFO REPEAT (flt2Parallel): retriggers ADSR & AR on every LFO cycle while held!
                if (s.flt2Parallel && odysseyLfoWrapped && v.held)
                {
                    v.envs[0].noteOn();
                    v.envs[1].noteOn();
                }
                e1D = 0.01f;
            }
            else if (s.synthModel == Model_Vektor7)
            {
                // Model_Vektor7 (Yamaha DX7) DSP intentionally shelved for full ground-up rewrite.
            }
            else if (s.synthModel == Model_ClavierII)
            {
                // Official NED Synclavier II Manual p.48 (Inverted Dynamic Real Time Effects — VELOCITY IN/OUT Blinking!):
                //   Playing harder accelerates Volume & Harmonic Envelope attacks; playing softer blooms slow swells!
                if (s.flt2Parallel)
                {
                    const float invAtkScale = juce::jlimit(0.18f, 2.20f, 2.05f - 1.85f * v.velocity);
                    e0A = juce::jlimit(0.002f, 5.0f, e0A * invAtkScale);
                    e1A = juce::jlimit(0.002f, 5.0f, e1A * invAtkScale);
                }
            }
            else if (s.synthModel == Model_Hexa6)
            {
                // Official 1981 Korg Polysix Service Manual p.1 & p.5 (KLM-366 6x SSM2056 Single Shared EG + VCA MODE EG/GATE!):
                static constexpr float kPs6Cap[6] = { -0.09f, +0.08f, -0.05f, +0.11f, -0.07f, +0.06f };
                const float vCap = 1.0f + kPs6Cap[vIdx % 6u] * juce::jlimit(0.0f, 1.0f, s.vintageDrift);
                e0A = juce::jlimit(0.002f, 8.0f, e0A * vCap); e0D = juce::jlimit(0.005f, 10.0f, e0D * vCap); e0R = juce::jlimit(0.005f, 10.0f, e0R * vCap);
                // Mirror SSM2056 EG onto ENV2 so VCA MODE = GATE (subDirect) still sweeps SSM2044 VCF with full ADSR!
                e1A = e0A; e1D = e0D; e1R = e0R;
                if (s.subDirect)
                {
                    e0A = 0.003f; e0D = 0.005f; e0R = 0.008f; // VCA MODE = GATE (organ gate, Manual p.1!)
                }
            }
            else if (s.synthModel == Model_Subharmonix)
            {
                // Moog Subharmonicon runs its own sample-accurate non-interruptible-attack VCA & VCF AD envelopes
                // driven by the 4 polyrhythm generators! env[0] serves strictly as clean MIDI Note Gate + Note-Off fade!
                e0A = 0.002f; e0D = 0.010f; e0R = juce::jlimit(0.03f, 0.45f, s.envR[0]);
            }

            // 1. Render Amp Envelope (ENV1) across the n-sample sub-block first (early-out if idle!)
            int activeLen = 0;
            for (int i = 0; i < n; ++i)
            {
                const float effS0 = (s.synthModel == Model_Subharmonix || ((s.synthModel == Model_Pulse101 || s.synthModel == Model_Hexa6) && s.subDirect)) ? 1.0f : s.envS[0];
                env0Buf[i] = v.envs[0].process(sr, e0A, e0D, effS0, e0R);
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
            if (needEnv[1]) envVal[1] = v.envs[1].process(ctrlSr, e1A, e1D,
                (s.synthModel == Model_NomadII) ? 1.0f : ((s.synthModel == Model_Hexa6) ? s.envS[0] : s.envS[1]), e1R);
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

            // === MODEL_VEKTOR7 (1983 YAMAHA DX7) — DSP INTENTIONALLY SHELVED FOR FULL GROUND-UP REWRITE (UI PRESERVED INTACT!) ===
            if (s.synthModel == Model_Vektor7)
            {
                std::fill(toFltL, toFltL + activeLen, 0.0f);
                std::fill(toFltR, toFltR + activeLen, 0.0f);
                if (anyBypass)
                {
                    std::fill(bypassL, bypassL + activeLen, 0.0f);
                    std::fill(bypassR, bypassR + activeLen, 0.0f);
                }
            }
            // === DEDICATED 1980-1984 NEW ENGLAND DIGITAL SYNCLAVIER II ENGINE (Model_ClavierII!) ===
            // Official NED Synclavier II Architecture (24-Harmonic Additive + FM 4-Partial Timbre + Timbre Frames + RTE!):
            //   1) 4 Independent Partial Timbres (P1-2 core + P3-4 harmonic/octave layer with authentic Staggered Partial Delay 0..350ms!)
            //   2) 6-Mip Band-Limited 24-Harmonic Additive Waveforms + Carson-Rule Key-Scaled FM (zero aliasing C2..C6!)
            //   3) 4 Timbre Frame Modes (oscb_wt 0..3): Static 24H, 2-Frame Splice Crossfade, 4-Frame LFO Wave & 8-Bit ABLE DAC!
            //   4) Real-Time Effects (Manual p.46-49): Dynamic Stereo Panning Orbit, Vibrato Attack Ramp & Inverted Velocity RTE!
            //   5) Clean 50 kHz Voice-Card Output Reconstruction LPF inside ClavierLoop (zero analog post-filter overhead!)
            else if (s.synthModel == Model_ClavierII)
            {
                using ClavierRom = ClavierStaticRom;

                static constexpr float kNedFmRatios[8] = { 0.50f, 1.00f, 1.4142f, 2.00f, 2.756f, 3.1416f, 5.00f, 7.00f };
                const int bank      = juce::jlimit(0, 7, s.oscAWt);
                const int frameMode = juce::jlimit(0, 3, s.oscBWt); // 0=24H Static, 1=2-Frame Splice, 2=4-Frame Wave, 3=8-Bit ABLE!
                const float morphBase = juce::jlimit(0.0f, 1.0f, s.oscAWtPos + mod[ModDst_OscAWtPos]);
                const float eHarm = envVal[1]; // Synclavier II Harmonic Envelope (HE)!
                const float velSens = juce::jlimit(0.0f, 1.0f, std::abs(s.modAmt[1]));
                const float velScale = (1.0f - velSens) + velSens * (0.32f + 0.88f * v.velocity);
                const float effMorph   = juce::jlimit(0.0f, 1.0f, morphBase * (0.25f + 0.75f * eHarm) * velScale);
                const float effMorphHi = juce::jlimit(0.0f, 1.0f, effMorph + 0.14f);

                // Per-Voice Note Age -> Vibrato Attack Ramp, 2-Frame Splice Crossfade & Staggered Partial 3-4 Delay!
                v.clavContactSec += (nF / sr);
                const float vibRamp  = juce::jlimit(0.0f, 1.0f, v.clavContactSec * 4.0f);
                const float vibAmt   = juce::jlimit(0.0f, 1.0f, std::abs(s.modAmt[0]) + effModWheel * 0.24f + effPres * 0.15f);
                const float vibSt    = clavierVibSin * vibAmt * vibRamp * 0.75f;

                // Timbre Frame Crossfade Weight (0 = Primary Bank, 1 = Secondary Frame Bank!)
                float frameBlend = 0.0f;
                int   bank2      = bank;
                if (bank < 7)
                {
                    if (frameMode == 1) // 2-Frame Splice: crisp transient bank -> smooth crossfade into contrasting harmonic frame!
                    {
                        bank2 = (bank + 3) % 7;
                        frameBlend = juce::jlimit(0.0f, 1.0f, (v.clavContactSec - 0.025f) * 2.8f);
                    }
                    else if (frameMode == 2) // 4-Frame Wave: continuous LFO-scanned harmonic frame crossfade!
                    {
                        bank2 = (bank + 2) % 7;
                        frameBlend = 0.5f + 0.5f * clavierVibSin;
                    }
                }
                const bool useFrameXfade = (bank < 7 && (frameMode == 1 || frameMode == 2) && frameBlend > 0.005f);
                const bool bit8Able      = (frameMode == 3);

                // Authentic Staggered Partial 3-4 Envelope Delay (fltFat: 0..350 ms!)
                const float p34DelaySec = juce::jlimit(0.0f, 1.0f, s.fltFat) * 0.35f;
                const float p34DelayEnv = (p34DelaySec < 0.004f)
                    ? 1.0f
                    : juce::jlimit(0.0f, 1.0f, (v.clavContactSec - p34DelaySec) * (1.0f / 0.045f));

                // Dynamic Stereo Panning Orbit (subDirect: opposite-phase panning of Partials 1-2 vs Partials 3-4!)
                const float pan12 = s.subDirect ? (clavierPanSin * 0.88f) : 0.0f;
                const float p12GainL = 1.0f - std::max(0.0f,  pan12);
                const float p12GainR = 1.0f + std::min(0.0f,  pan12);
                const float p34GainL = 1.0f - std::max(0.0f, -pan12);
                const float p34GainR = 1.0f + std::min(0.0f, -pan12);

                const int fmIdxSlot = juce::jlimit(0, 7, static_cast<int>(std::round(juce::jlimit(0.0f, 1.0f, s.oscBWtPos + mod[ModDst_OscBWtPos]) * 7.0f)));
                const float fmFine = juce::jlimit(0.0f, 1.0f, s.oscBWarpAmt + mod[ModDst_OscBWarp]) * 0.12f;
                const float fmRatio = kNedFmRatios[fmIdxSlot] + fmFine;
                const float rawFm   = juce::jlimit(0.0f, 1.0f, s.oscAWarpAmt + mod[ModDst_OscAWarp] + effModWheel * 0.18f + effPres * 0.20f)
                                    * (0.12f + 0.92f * eHarm) * velScale;

                const float det = juce::jlimit(0.0f, 1.0f, s.oscADetune + mod[ModDst_OscADetune]) * 0.0055f;
                const float p34Mix = juce::jlimit(0.0f, 1.0f, s.oscABlend) * p34DelayEnv;
                const bool useP34 = (p34Mix > 0.005f);
                const float p34Ratio = (s.oscBSemi == 0) ? 1.0f : std::pow(2.0f, static_cast<float>(s.oscBSemi) / 12.0f);
                const float airSheen = juce::jlimit(0.0f, 1.0f, s.fltDrive);
                const float invSr = 1.0f / std::max(8000.0f, sr);
                const float octShift = std::pow(2.0f, static_cast<float>(s.oscAOct) + (s.oscAFine * 0.01f + vibSt) / 12.0f);
                const float f0 = juce::jlimit(16.0f, 0.42f * sr, baseFreq * mpeBendRatio * octShift);
                const float fHi = juce::jlimit(16.0f, 0.42f * sr, f0 * p34Ratio);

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
                const float* wLo  = isCustom ? nullptr : rom.warm[bank][mipLo];
                const float* fLo  = isCustom ? nullptr : rom.full[bank][mipLo];
                const float* wHi  = isCustom ? nullptr : rom.warm[bank][mipHi];
                const float* fHiT = isCustom ? nullptr : rom.full[bank][mipHi];
                const float* wLo2 = (isCustom || !useFrameXfade) ? nullptr : rom.warm[bank2][mipLo];
                const float* fLo2 = (isCustom || !useFrameXfade) ? nullptr : rom.full[bank2][mipLo];

                const auto& customWt = wavetableBank.getTable(8);
                const auto customPfLo = isCustom ? customWt.prepareFrame(effMorph, f0, sr) : Wavetable::PreparedFrame {};
                const auto customPfHi = (isCustom && useP34) ? customWt.prepareFrame(effMorphHi, fHi, sr) : Wavetable::PreparedFrame {};

                const float lvl = s.oscALevel * 0.80f; // Clean studio headroom parity
                float ph0 = v.dx7Phase[0], ph1 = v.dx7Phase[1], ph2 = v.dx7Phase[2];
                float ph3 = v.dx7Phase[3], ph4 = v.dx7Phase[4], ph5 = v.dx7Phase[5];
                const float invLen = 1.0f / static_cast<float>(std::max(1, activeLen));
                float curMorph = (v.smoothCtrlA < 0.0f) ? effMorph : v.smoothCtrlA;
                float curSFmLo = (v.smoothCtrlB < 0.0f) ? sineFmLo : v.smoothCtrlB;
                const float dMorph = (effMorph - curMorph) * invLen;
                const float dSFmLo = (sineFmLo - curSFmLo) * invLen;

                const float airG    = 1.0f + airSheen * 0.42f;
                const float airInvG = 1.0f / (1.0f + airSheen * 0.24f);
                const bool  hasAir  = (airSheen > 0.02f);
                const float outLpHz = juce::jlimit(260.0f, std::min(19400.0f, 0.44f * sr), s.fltCutoff);
                const float outLpA  = 1.0f - std::exp(-6.2831853f * outLpHz * invSr);
                const float dcAlpha = std::exp(-6.2831853f * 14.0f * invSr);

                struct ClavierLoop
                {
#if defined(_MSC_VER)
                    __declspec(noinline)
#else
                    __attribute__((noinline))
#endif
                    static void run(int activeLen, bool isCustom, bool useP34, bool hasAir, bool useFrameXfade, bool bit8Able,
                                    float curMorph, float dMorph, float curSFmLo, float dSFmLo, float frameBlend,
                                    float addFmLo, float addFmHi, float sineFmHi,
                                    float addBodyGain, float fmCoreBlend, float p34Mix,
                                    float p12GainL, float p12GainR, float p34GainL, float p34GainR,
                                    float airG, float airInvG, float lvl, float outLpA, float dcAlpha,
                                    float dP0, float dP1, float dP2, float dP3, float dP4, float dP5,
                                    float& ph0, float& ph1, float& ph2, float& ph3, float& ph4, float& ph5,
                                    float& lpL, float& lpR, float& dcYL, float& dcYR, float& dcXL, float& dcXR,
                                    const float* wLo, const float* fLo, const float* wHi, const float* fHiT,
                                    const float* wLo2, const float* fLo2,
                                    const Wavetable::PreparedFrame& customPfLo, const Wavetable::PreparedFrame& customPfHi,
                                    const FastTrigLUT& trig, float* toFltL, float* toFltR) noexcept
                    {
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
                                const float pa = ph0 + aModLo + 4.0f;
                                const float pb = ph1 + aModLo + 4.0f;
                                p1 = ClavierRom::sampleMip(wLo, fLo, pa, curMorph);
                                p2 = ClavierRom::sampleMip(wLo, fLo, pb, curMorph);
                                if (useFrameXfade)
                                {
                                    const float p1b = ClavierRom::sampleMip(wLo2, fLo2, pa, curMorph);
                                    const float p2b = ClavierRom::sampleMip(wLo2, fLo2, pb, curMorph);
                                    p1 += frameBlend * (p1b - p1);
                                    p2 += frameBlend * (p2b - p2);
                                }
                            }

                            const float fmPa = ph0 + sModLo + 4.0f;
                            const float fmPb = ph1 + sModLo + 4.0f;
                            const float fmL  = trig.sin01(fmPa - static_cast<float>(static_cast<int>(fmPa)));
                            const float fmR  = trig.sin01(fmPb - static_cast<float>(static_cast<int>(fmPb)));

                            float clL = ((p1 * 0.56f + p2 * 0.24f) * addBodyGain + (fmL * 0.56f + fmR * 0.24f) * fmCoreBlend) * p12GainL;
                            float clR = ((p2 * 0.56f + p1 * 0.24f) * addBodyGain + (fmR * 0.56f + fmL * 0.24f) * fmCoreBlend) * p12GainR;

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
                                clL += ((p3 * 0.38f + p4 * 0.16f) * addBodyGain + fmHi * 0.52f) * (p34Mix * p34GainL);
                                clR += ((p4 * 0.38f + p3 * 0.16f) * addBodyGain + fmHi * 0.52f) * (p34Mix * p34GainR);
                            }

                            if (hasAir)
                            {
                                const float xl = juce::jlimit(-2.8f, 2.8f, clL * airG);
                                const float xr = juce::jlimit(-2.8f, 2.8f, clR * airG);
                                clL = (xl * (27.0f + xl * xl) / (27.0f + 9.0f * xl * xl)) * airInvG;
                                clR = (xr * (27.0f + xr * xr) / (27.0f + 9.0f * xr * xr)) * airInvG;
                            }

                            float yL = clL * lvl;
                            float yR = clR * lvl;
                            if (bit8Able)
                            {
                                // Authentic 1980 8-bit Synclavier Timbre Bit-Depth quantization sheen!
                                const float qL = yL * 26.0f;
                                const float qR = yR * 26.0f;
                                yL = static_cast<float>(static_cast<int>(qL + (qL >= 0.0f ? 0.5f : -0.5f))) * (1.0f / 26.0f);
                                yR = static_cast<float>(static_cast<int>(qR + (qR >= 0.0f ? 0.5f : -0.5f))) * (1.0f / 26.0f);
                            }

                            lpL += outLpA * (yL - lpL);
                            lpR += outLpA * (yR - lpR);
                            dcYL = lpL - dcXL + dcAlpha * dcYL; dcXL = lpL;
                            dcYR = lpR - dcXR + dcAlpha * dcYR; dcXR = lpR;
                            toFltL[i] = (dcYL > -3.5f && dcYL < 3.5f) ? dcYL : 0.0f;
                            toFltR[i] = (dcYR > -3.5f && dcYR < 3.5f) ? dcYR : 0.0f;

                            ph0 += dP0; if (ph0 >= 1.0f) ph0 -= static_cast<float>(static_cast<int>(ph0));
                            ph1 += dP1; if (ph1 >= 1.0f) ph1 -= static_cast<float>(static_cast<int>(ph1));
                            ph2 += dP2; if (ph2 >= 1.0f) ph2 -= static_cast<float>(static_cast<int>(ph2));
                            ph3 += dP3; if (ph3 >= 1.0f) ph3 -= static_cast<float>(static_cast<int>(ph3));
                            ph4 += dP4; if (ph4 >= 1.0f) ph4 -= static_cast<float>(static_cast<int>(ph4));
                            ph5 += dP5; if (ph5 >= 1.0f) ph5 -= static_cast<float>(static_cast<int>(ph5));
                        }
                    }
                };
                ClavierLoop::run(activeLen, isCustom, useP34, hasAir, useFrameXfade, bit8Able,
                                 curMorph, dMorph, curSFmLo, dSFmLo, frameBlend,
                                 addFmLo, addFmHi, sineFmHi,
                                 addBodyGain, fmCoreBlend, p34Mix,
                                 p12GainL, p12GainR, p34GainL, p34GainR,
                                 airG, airInvG, lvl, outLpA, dcAlpha,
                                 dP0, dP1, dP2, dP3, dP4, dP5,
                                 ph0, ph1, ph2, ph3, ph4, ph5,
                                 v.vlApPrev, v.vlApState, v.laRingDcL, v.laRingDcR, v.laRingPrevL, v.laRingPrevR,
                                 wLo, fLo, wHi, fHiT, wLo2, fLo2, customPfLo, customPfHi, trig, toFltL, toFltR);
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
            // === DEDICATED 1981 KORG POLYSIX KLM-366 ENGINE (Model_Hexa6!) ===
            // Official Korg Polysix Service Manual (pp. 1, 5, 7, 8 — KLM-366 + KLM-367 + KLM-368):
            //   1) VCO (16'/8'/4', SAW / PW / PWM w/ independent max-20 Hz PWM LFO, Phase-Locked -1/-2 Oct Square Sub, 6-Voice UNISON!)
            //   2) 2x-Oversampled +/-5V SSM2044 4-Pole 24 dB/oct OTA Lowpass Filter:
            //      - 0 ~ 150% Keyboard Tracking (p.1!), Bipolar SSM2056 EG INT (-100%..+100%),
            //      - Pure liquid sine-wave self-oscillation above RESON 0.78!
            //   3) VCA MODE (EG vs GATE) + VCA ATTENUATOR (-10 dB ~ +10 dB pushing KLM-368 NE571 analog saturation!)
            //   4) Global MG (Modulation Generator) w/ REAL DELAY TIME (0..3.5s) & 3-Way Destination (VCO / VCF / VCA)!
            else if (s.synthModel == Model_Hexa6)
            {
                const float invSr    = 1.0f / std::max(8000.0f, sr);
                const float inv2SrPi = 3.14159265f / (2.0f * std::max(8000.0f, sr));
                const float maxCutHz = std::min(19200.0f, 0.42f * sr);
                const auto& trig     = FastTrigLUT::get();

                // 1. Korg Polysix Global MG w/ Authentic DELAY TIME (0..3.5s via glideTime) & 3-Way Dest (VCO / VCF / VCA)!
                v.clavContactSec += (nF / sr);
                const float mgDelaySec = juce::jlimit(0.0f, 1.5f, s.glideTime) * 2.2f; // 0..3.3s MG delay!
                const float mgRamp = (mgDelaySec < 0.008f)
                    ? 1.0f
                    : juce::jlimit(0.0f, 1.0f, (v.clavContactSec - mgDelaySec) * (1.0f / std::max(0.06f, mgDelaySec * 0.45f)));
                const float mgLevel = juce::jlimit(0.0f, 1.0f, std::abs(s.modAmt[1]) + effModWheel * 0.35f) * mgRamp;
                const int   mgDest  = juce::jlimit(0, 2, s.flt2Mode); // 0 = VCO Pitch, 1 = VCF Cutoff, 2 = VCA Tremolo!
                const float mgVcoSt = (mgDest == 0) ? (polysixMgSin * mgLevel * 1.45f) : (effModWheel * polysixMgSin * 0.45f);
                const float mgVcfOct = (mgDest == 1) ? (polysixMgSin * mgLevel * 2.65f) : 0.0f;
                const float mgVcaMul = (mgDest == 2) ? (1.0f - mgLevel * 0.78f * (0.5f - 0.5f * polysixMgSin)) : 1.0f;

                // 2. VCO Frequency (16'/8'/4' + +/-50c Tune + 6-Card Drift + Ch-1 Pitch Bend + MPE + MG VCO!)
                static constexpr float kPs6Pitch[6] = { -1.8f, +1.5f, -0.9f, +2.1f, -1.3f, +1.1f };
                const float drCents = (kPs6Pitch[vIdx % 6u] + trig.sin01(v.vintageDriftPhase) * 1.8f) * juce::jlimit(0.0f, 1.0f, s.vintageDrift);
                const float tuneSt  = s.oscAFine * 0.005f; // +/-50 cents (Service Manual p.1!)
                const float f0      = juce::jlimit(14.0f, 0.43f * sr,
                    baseFreq * mpeBendRatio * std::pow(2.0f, static_cast<float>(s.oscAOct) + (tuneSt + mgVcoSt + drCents * 0.01f) / 12.0f));
                const float dVco    = juce::jlimit(1e-5f, 0.44f, f0 * invSr);
                const float subDiv  = (s.subOct <= -2) ? 0.25f : 0.5f; // Phase-locked -1 Oct or -2 Oct Square Sub!
                const float dSub    = dVco * subDiv;
                const float pwmRateHz = juce::jlimit(0.05f, 20.0f, s.lfoRate[1]); // Independent PWM Speed max 20 Hz (p.7 VR4!)
                const float dPwm    = pwmRateHz * invSr;

                const float wavePos  = juce::jlimit(0.0f, 1.0f, s.oscAWtPos + mod[ModDst_OscAWtPos]);
                const float pwmDepth = juce::jlimit(0.0f, 1.0f, s.oscAWarpAmt + mod[ModDst_OscAWarp]) * 0.40f;
                const float subGain  = s.subOn ? (juce::jlimit(0.0f, 1.0f, s.subLevel + mod[ModDst_SubLevel]) * 0.64f) : 0.0f;
                const float vcoGain  = s.oscAOn ? juce::jlimit(0.0f, 1.2f, s.oscALevel + mod[ModDst_OscALevel]) : 0.0f;
                const bool  isUnison = (s.polyMode == 1);

                // 3. SSM2044 4-Pole OTA Cutoff: 0 ~ 150% KBD TRK (Manual p.1!) + Bipolar SSM2056 EG INT + MG VCF!
                const float ps6Eg     = s.subDirect ? juce::jlimit(0.0f, 1.0f, envVal[1]) : env0Buf[activeLen - 1];
                const float octFromC4 = (static_cast<float>(v.midiNote) - 60.0f) * (1.0f / 12.0f);
                const float kbdMul    = std::pow(2.0f, juce::jlimit(-4.0f, 5.5f, octFromC4 * juce::jlimit(0.0f, 1.0f, s.fltKeytrack) * 1.50f));
                const float egIntOct  = juce::jlimit(-1.0f, 1.0f, s.modAmt[0]) * ps6Eg * 5.2f;
                const float cutTgt    = juce::jlimit(22.0f, maxCutHz,
                    s.fltCutoff * kbdMul * std::pow(2.0f, juce::jlimit(-4.5f, 6.2f, egIntOct + mgVcfOct)));
                const float resTgt    = juce::jlimit(0.0f, 0.96f, s.fltRes + mod[ModDst_FltRes] * 0.45f);

                // VCA ATTENUATOR (-10 dB ~ +10 dB, Manual p.1!): 0.0=-10dB clean, 0.5=0dB nominal, 1.0=+10dB warm KLM-368 drive!
                const float attenNorm = juce::jlimit(0.0f, 1.0f, s.fltDrive + mod[ModDst_FltDrive] * 0.35f);
                const float otaDrive  = 0.72f + attenNorm * 1.95f;
                const float outComp   = (0.78f + attenNorm * 0.58f) * mgVcaMul;

                const float invLen = 1.0f / static_cast<float>(std::max(1, activeLen));
                float cutCur = (v.smoothCtrlA < 0.0f) ? cutTgt : v.smoothCtrlA;
                float resCur = (v.smoothCtrlB < 0.0f) ? resTgt : v.smoothCtrlB;
                const float dCut = (cutTgt - cutCur) * invLen;
                const float dRes = (resTgt - resCur) * invLen;

                const float pulseMix = juce::jlimit(0.0f, 1.0f, (wavePos - 0.25f) * 2.2f);
                const float sawMix   = 1.0f - pulseMix;
                const float basePw   = juce::jlimit(0.10f, 0.90f, 0.50f - (wavePos - 0.5f) * 0.42f);
                const float cHpA     = 1.0f - std::exp(-6.2831853f * 16.0f / (2.0f * std::max(8000.0f, sr)));
                const float dcAlpha  = std::exp(-6.2831853f * 14.0f * invSr);

                struct PolysixLoop
                {
#if defined(_MSC_VER)
                    __declspec(noinline)
#else
                    __attribute__((noinline))
#endif
                    static void run(int activeLen, bool isUnison,
                                    float dVco, float dSub, float dPwm, float sawMix, float pulseMix, float basePw, float pwmDepth,
                                    float vcoGain, float subGain, float otaDrive, float outComp,
                                    float cutCur, float dCut, float resCur, float dRes,
                                    float inv2SrPi, float maxCutHz, float cHpA, float dcAlpha,
                                    float& phVco, float& phSub, float& phPwm, float& phUni1, float& phUni2,
                                    float& fbHp, float& prevIn, float& s0, float& s1, float& s2, float& s3,
                                    float& dcY, float& dcX, uint32_t& rng,
                                    float* toFltL, float* toFltR) noexcept
                    {
                        auto polyBlep = [](float t, float dt) noexcept -> float
                        {
                            if (t < dt) { t /= dt; return t + t - t * t - 1.0f; }
                            if (t > 1.0f - dt) { t = (t - 1.0f) / dt; return t * t + t + t + 1.0f; }
                            return 0.0f;
                        };
                        auto fastTanh = [](float x) noexcept -> float
                        {
                            x = juce::jlimit(-2.90f, 2.90f, x);
                            const float x2 = x * x;
                            return x * (27.0f + x2) / (27.0f + 9.0f * x2);
                        };
                        const auto& trig = FastTrigLUT::get();
                        const float dUni1 = dVco * 1.0068f;
                        const float dUni2 = dVco * 0.9934f;

                        for (int i = 0; i < activeLen; ++i)
                        {
                            cutCur += dCut;
                            resCur += dRes;
                            const float pw = juce::jlimit(0.08f, 0.92f, basePw + trig.sin01(phPwm) * pwmDepth);

                            float saw = (2.0f * phVco - 1.0f) - polyBlep(phVco, dVco);
                            float pls = (phVco < pw ? 1.0f : -1.0f) + polyBlep(phVco, dVco)
                                      - polyBlep(phVco - pw + (phVco < pw ? 1.0f : 0.0f), dVco) + (1.0f - 2.0f * pw);
                            float sig = (saw * sawMix + pls * pulseMix) * vcoGain;

                            if (isUnison)
                            {
                                float u1 = (2.0f * phUni1 - 1.0f) - polyBlep(phUni1, dUni1);
                                float u2 = (2.0f * phUni2 - 1.0f) - polyBlep(phUni2, dUni2);
                                sig = sig * 0.62f + (u1 + u2) * (0.34f * vcoGain);
                                phUni1 += dUni1; if (phUni1 >= 1.0f) phUni1 -= 1.0f;
                                phUni2 += dUni2; if (phUni2 >= 1.0f) phUni2 -= 1.0f;
                            }

                            if (subGain > 0.001f)
                            {
                                float subSq = (phSub < 0.5f ? 1.0f : -1.0f) + polyBlep(phSub, dSub)
                                            - polyBlep(phSub - 0.5f + (phSub < 0.5f ? 1.0f : 0.0f), dSub);
                                sig += subSq * subGain;
                            }

                            rng = rng * 1664525u + 1013904223u;
                            const float selfSeed = (resCur > 0.76f) ? (((static_cast<float>(rng >> 16) * (1.0f / 32768.0f)) - 1.0f) * 0.0020f) : 0.0f;

                            // 2x-Oversampled +/-5V SSM2044 4-Pole Liquid OTA Filter (Pure Sine Self-Oscillation above RES 0.78!)
                            const float gHalf = std::tan(juce::jlimit(22.0f, maxCutHz, cutCur) * inv2SrPi);
                            const float a     = gHalf / (1.0f + gHalf);
                            const float rC    = juce::jlimit(0.0f, 0.96f, resCur);
                            const float kRes  = rC * (0.42f + 0.58f * rC) * 5.88f;
                            const float bassComp = 1.0f + kRes * 0.24f;

                            const float xIn = sig * (0.66f * otaDrive) + selfSeed;
                            const float xOs[2] = { 0.5f * (prevIn + xIn), xIn };
                            prevIn = xIn;
                            float yOut = 0.0f;
                            for (int os = 0; os < 2; ++os)
                            {
                                fbHp += cHpA * (s3 - fbHp);
                                const float fb = fastTanh((s3 - fbHp) * 1.04f);
                                const float u  = fastTanh((xOs[os] * bassComp - kRes * fb) * 0.92f);
                                const float v0 = (u  - s0) * a; const float y0 = v0 + s0; s0 = juce::jlimit(-3.0f, 3.0f, y0 + v0);
                                const float v1 = (y0 - s1) * a; const float y1 = v1 + s1; s1 = juce::jlimit(-3.0f, 3.0f, y1 + v1);
                                const float v2 = (y1 - s2) * a; const float y2 = v2 + s2; s2 = juce::jlimit(-3.0f, 3.0f, y2 + v2);
                                const float v3 = (y2 - s3) * a; const float y3 = v3 + s3; s3 = juce::jlimit(-3.0f, 3.0f, y3 + v3);
                                yOut += 0.5f * y3;
                            }

                            const float yFin = fastTanh(yOut * outComp * 1.24f);
                            dcY = yFin - dcX + dcAlpha * dcY; dcX = yFin;
                            const float outS = (dcY > -3.5f && dcY < 3.5f) ? dcY : 0.0f;
                            toFltL[i] = outS;
                            toFltR[i] = outS;

                            phVco += dVco; if (phVco >= 1.0f) phVco -= 1.0f;
                            phSub += dSub; if (phSub >= 1.0f) phSub -= 1.0f;
                            phPwm += dPwm; if (phPwm >= 1.0f) phPwm -= 1.0f;
                        }
                    }
                };

                PolysixLoop::run(activeLen, isUnison,
                                 dVco, dSub, dPwm, sawMix, pulseMix, basePw, pwmDepth,
                                 vcoGain, subGain, otaDrive, outComp,
                                 cutCur, dCut, resCur, dRes,
                                 inv2SrPi, maxCutHz, cHpA, dcAlpha,
                                 v.dx7Phase[0], v.dx7Phase[1], v.dx7Phase[2], v.dx7Phase[3], v.dx7Phase[4],
                                 v.dx7Fb1, v.ssmPrevIn, v.ssm2044[0], v.ssm2044[1], v.ssm2044[2], v.ssm2044[3],
                                 v.laRingDcL, v.laRingPrevL, v.rngState, toFltL, toFltR);

                auto cleanF = [](float x) noexcept { return (x > -1e3f && x < 1e3f) ? x : 0.0f; };
                for (int k = 0; k < 4; ++k) v.ssm2044[static_cast<size_t>(k)] = cleanF(v.ssm2044[static_cast<size_t>(k)]);
                v.dx7Fb1 = cleanF(v.dx7Fb1); v.ssmPrevIn = cleanF(v.ssmPrevIn);
                v.laRingDcL = cleanF(v.laRingDcL); v.laRingPrevL = cleanF(v.laRingPrevL);
                v.smoothCtrlA = cutTgt; v.smoothCtrlB = resTgt;
                if (anyBypass)
                {
                    std::fill(bypassL, bypassL + activeLen, 0.0f);
                    std::fill(bypassR, bypassR + activeLen, 0.0f);
                }
            }
            // === DEDICATED 1983 FAIRLIGHT CMI SERIES IIx ENGINE (Model_PageIIx!) ===
            // Official Fairlight CMI Mainframe Service Manual (pp. 38-42, 55, 59-63 — CMI-01 Channel Card & CMI-02 Master Card):
            //   1) 16 KB Waveform RAM (128 segments x 128 bytes) w/ 3 Page 7 Segment Modes:
            //      0 = FWD LOOP, 1 = PING-PONG (Back-Forth spectral sweep), 2 = 1-SHOT (End-of-Sound $7F flag!)
            //   2) Authentic CMI-01 Variable Sample Clock (8.5..30.2 kHz, optional Pitch-Tracked CLK TRK via subDirect -> 2.1..30.2 kHz!)
            //   3) Dual 8-Bit Multiplying DAC Architecture (p.59-60): full-scale 8-bit Waveform DAC ($00..$FF) shaped by Vref Envelope DAC!
            //   4) 2x-OS True-Stereo SSM2045 Pitch-Tracking Anti-Aliasing Filter (Page 7 F=1..15) + Fixed 15.5 kHz Card LPF (p.60)!
            else if (s.synthModel == Model_PageIIx)
            {
                using FairlightRom = FairlightStaticRom;

                const int voiceIdx  = juce::jlimit(0, 7, s.oscAWt);
                const bool isCustom = (voiceIdx == 7);
                const int loopMode  = juce::jlimit(0, 2, s.oscBWt); // 0=FWD LOOP, 1=PING-PONG, 2=1-SHOT ($7F)!
                const bool clkTrack = s.subDirect;                  // CMI-01 Pitch-Dependent Variable Sample Clock!
                const float invSr   = 1.0f / std::max(8000.0f, sr);

                v.clavContactSec += (nF * invSr);
                const float eTime     = envVal[1];
                const float baseMorph = juce::jlimit(0.0f, 1.0f, s.oscAWtPos + mod[ModDst_OscAWtPos]);

                // 128-Segment Page 7 / Page D Time-Spectral Playback Engine
                float timePos = 0.0f;
                float oneShotGain = 1.0f;
                if (loopMode == 1) // PING-PONG (Back-Forth continuous sweep across 128 Page D segments!)
                {
                    const float ppRateHz = 1.25f + 2.40f * baseMorph;
                    const float cyc = std::fmod(v.clavContactSec * ppRateHz, 2.0f);
                    timePos = (cyc <= 1.0f) ? cyc : (2.0f - cyc);
                }
                else if (loopMode == 2) // 1-SHOT (plays segments 0..127 once to $7F End-of-Sound flag!)
                {
                    const float shotDur = 0.22f + 0.95f * baseMorph;
                    const float prog = v.clavContactSec / shotDur;
                    timePos = juce::jlimit(0.0f, 1.0f, prog);
                    if (prog > 1.0f)
                        oneShotGain = std::exp(-(prog - 1.0f) * 14.0f);
                }
                else // FWD LOOP (classic Page D attack -> sustain harmonic morph via ENV2!)
                {
                    timePos = juce::jlimit(0.0f, 1.0f, baseMorph * (1.0f - 0.65f * eTime) + (1.0f - eTime) * 0.28f);
                }

                const float f0  = juce::jlimit(16.0f, 0.43f * sr, baseFreq * v.cachedPitchModA);
                const float det = juce::jlimit(0.0f, 1.0f, s.oscADetune + mod[ModDst_OscADetune]) * 0.0052f;
                const float dP0 = juce::jlimit(1e-5f, 0.45f, f0 * (1.0f - det * 0.5f) * invSr);
                const float dP1 = juce::jlimit(1e-5f, 0.45f, f0 * (1.0f + det * 0.5f) * invSr);

                // Authentic CMI-01 Variable Sample Clock (Series IIx max 30.2 kHz; CLK TRK scales proportionally w/ note pitch!)
                const float clkNorm    = juce::jlimit(0.0f, 1.0f, s.oscAWarpAmt + mod[ModDst_OscAWarp]);
                const float baseClkHz  = 8500.0f + clkNorm * clkNorm * 21700.0f; // 8.5 kHz .. 30.2 kHz (CMI IIx exact hardware range!)
                const float targetClkHz = clkTrack
                    ? juce::jlimit(2100.0f, 30200.0f, baseClkHz * (f0 * (1.0f / 261.6256f)))
                    : baseClkHz;
                const float clkStep   = std::min(1.0f, targetClkHz * invSr);
                const float dacGrit   = juce::jlimit(0.0f, 1.0f, s.fltDrive + mod[ModDst_FltDrive] * 0.35f);
                const float breathAmt = juce::jlimit(0.0f, 1.0f, s.oscBWtPos);

                // Authentic SSM2045 4-Pole Tracking Analog Anti-Aliasing Filter (Page 7 F=1..15, Service Manual p.55!)
                const float nyqTrack = std::min(16800.0f, targetClkHz * (clkTrack ? 0.48f : 0.45f));
                const float ppTilt   = (loopMode == 1) ? (0.62f + 0.76f * timePos) : 1.0f;
                const float userCut  = juce::jlimit(80.0f, 18500.0f, s.fltCutoff * v.keytrackRatio * v.cachedCutoffModRatio * ppTilt);
                const float effCut   = std::min(userCut, nyqTrack + (1.0f - dacGrit * 0.45f) * (clkTrack ? 2200.0f : 3400.0f));
                const float ssmRes   = juce::jlimit(0.0f, 0.86f, s.fltRes + mod[ModDst_FltRes] * 0.40f);
                const float gHalf    = std::tan(3.14159265f * std::min(effCut, 0.42f * sr) / (2.0f * sr));
                const float gTarget  = gHalf / (1.0f + gHalf);
                const float gStart   = (v.smoothCtrlA < 0.0f) ? gTarget : v.smoothCtrlA;
                const float dG       = (gTarget - gStart) / static_cast<float>(std::max(1, activeLen));
                const float kRes     = ssmRes * 3.45f;

                // Fixed ~15.5 kHz Card Post-Filter LPF preceding the Volume DAC (Service Manual p.60!) + 14 Hz DC blocker!
                const float fixLpA   = 1.0f - std::exp(-6.2831853f * std::min(15500.0f, 0.42f * sr) * invSr);
                const float dcAlpha  = std::exp(-6.2831853f * 14.0f * invSr);

                const auto& rom = FairlightRom::get();
                const int mip   = isCustom ? 0 : FairlightRom::pickMip(f0, sr);
                const float fScaled = timePos * static_cast<float>(FairlightRom::kFrames - 1);
                const int fr0   = std::min(FairlightRom::kFrames - 1, static_cast<int>(fScaled));
                const int fr1   = std::min(FairlightRom::kFrames - 1, fr0 + 1);
                const float fFrac = fScaled - static_cast<float>(fr0);
                const float* pFr0 = isCustom ? nullptr : rom.framePtr(voiceIdx, fr0, mip);
                const float* pFr1 = isCustom ? nullptr : rom.framePtr(voiceIdx, fr1, mip);

                const auto& customWt = wavetableBank.getTable(8);
                const auto customPf  = isCustom ? customWt.prepareFrame(timePos, f0, sr) : Wavetable::PreparedFrame {};

                // Breath / Chiff / Bow transient generator (SR-invariant!)
                const bool hasAirVoice = (voiceIdx == 0 || voiceIdx == 2 || voiceIdx == 3 || voiceIdx == 4);
                const float airSrGain  = std::sqrt(std::max(0.5f, sr / 48000.0f));
                const float airEnv     = hasAirVoice ? (breathAmt * (0.045f + 0.16f * eTime * eTime) * (voiceIdx == 3 ? 1.5f : 1.0f) * airSrGain) : 0.0f;
                const float airCutHz   = (voiceIdx == 3) ? 2600.0f : 1850.0f;
                const float airLpAlpha = 1.0f - std::exp(-6.2831853f * airCutHz * invSr);
                const float lvl        = s.oscALevel * 0.98f * oneShotGain;

                struct FairlightLoop
                {
#if defined(_MSC_VER)
                    __declspec(noinline)
#else
                    __attribute__((noinline))
#endif
                    static void run(int activeLen, bool isCustom,
                                    const float* pFr0, const float* pFr1, float fFrac,
                                    const Wavetable::PreparedFrame& customPf,
                                    float dP0, float dP1, float clkStep, float dacGrit,
                                    float airEnv, float airLpAlpha, float g, float dG, float kRes,
                                    float fixLpA, float dcAlpha, float lvl,
                                    float& ph0, float& ph1, float& clkAccum, float& heldL, float& heldR, float& breathLp,
                                    float& s0L, float& s1L, float& s2L, float& s3L,
                                    float& s0R, float& s1R, float& s2R, float& s3R,
                                    float& prevInL, float& prevInR, float& fixL, float& fixR,
                                    float& dcYL, float& dcYR, float& dcXL, float& dcXR,
                                    uint32_t& rng, float* toFltL, float* toFltR) noexcept
                    {
                        auto padeTanh = [](float x) noexcept -> float
                        {
                            x = juce::jlimit(-2.85f, 2.85f, x);
                            const float x2 = x * x;
                            return x * (27.0f + x2) / (27.0f + 9.0f * x2);
                        };
                        const float bassC = 1.0f + kRes * 0.22f;
                        // Authentic 8-Bit CMI-01 Linear DAC step count (127 steps at 0.50 -> 42 steps heavy CMI I crunch at 1.0!)
                        const float qHalf = (dacGrit <= 0.50f) ? (127.0f - dacGrit * 40.0f) : (107.0f - (dacGrit - 0.50f) * 130.0f);
                        const float invQ  = 1.0f / std::max(24.0f, qHalf);
                        const float qBlend = juce::jlimit(0.0f, 1.0f, dacGrit * 1.45f);

                        for (int i = 0; i < activeLen; ++i)
                        {
                            const float rawL = isCustom
                                ? Wavetable::samplePreparedLinear(customPf, ph0)
                                : FairlightRom::sampleTwoFrames(pFr0, pFr1, fFrac, ph0);
                            const float rawR = isCustom
                                ? Wavetable::samplePreparedLinear(customPf, ph1)
                                : FairlightRom::sampleTwoFrames(pFr0, pFr1, fFrac, ph1);

                            float sL = rawL * 0.72f + rawR * 0.28f;
                            float sR = rawR * 0.72f + rawL * 0.28f;

                            if (airEnv > 0.002f)
                            {
                                rng = rng * 1664525u + 1013904223u;
                                const float wn = (static_cast<float>(rng >> 9) * (1.0f / 4194304.0f) - 1.0f);
                                breathLp += airLpAlpha * (wn - breathLp);
                                const float bpAir = (wn - breathLp) * 0.35f + breathLp * 0.65f;
                                sL += bpAir * airEnv;
                                sR += bpAir * airEnv;
                            }

                            // Variable Sample-Rate Zero-Order Hold (CMI-01 12-bit Pitch Clock + 8-Bit Linear Waveform DAC!)
                            clkAccum += clkStep;
                            if (clkAccum >= 1.0f)
                            {
                                clkAccum -= 1.0f;
                                if (dacGrit > 0.02f)
                                {
                                    // Branchless 8-bit linear DAC quantization at full-scale (before Vref Envelope DAC!)
                                    const float cL = juce::jlimit(-1.0f, 1.0f, sL);
                                    const float cR = juce::jlimit(-1.0f, 1.0f, sR);
                                    const float qL = static_cast<float>(static_cast<int>(cL * qHalf + 256.5f) - 256) * invQ;
                                    const float qR = static_cast<float>(static_cast<int>(cR * qHalf + 256.5f) - 256) * invQ;
                                    heldL = cL + (qL - cL) * qBlend;
                                    heldR = cR + (qR - cR) * qBlend;
                                }
                                else
                                {
                                    heldL = sL;
                                    heldR = sR;
                                }
                            }

                            // Dedicated TRUE STEREO 2x-OS SSM2045 4-Pole Tracking Anti-Aliasing Filter (Page 7 F=1..15!)
                            g += dG;
                            const float xOsL[2] = { 0.5f * (prevInL + heldL), heldL };
                            const float xOsR[2] = { 0.5f * (prevInR + heldR), heldR };
                            prevInL = heldL;
                            prevInR = heldR;
                            float yOutL = 0.0f, yOutR = 0.0f;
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

                            // Fixed ~15.5 kHz Card Post-Filter LPF (Service Manual p.60) + DC Blocker
                            fixL += fixLpA * (yOutL - fixL);
                            fixR += fixLpA * (yOutR - fixR);
                            const float oL = fixL * lvl;
                            const float oR = fixR * lvl;
                            dcYL = oL - dcXL + dcAlpha * dcYL; dcXL = oL;
                            dcYR = oR - dcXR + dcAlpha * dcYR; dcXR = oR;
                            toFltL[i] = (dcYL > -3.5f && dcYL < 3.5f) ? dcYL : 0.0f;
                            toFltR[i] = (dcYR > -3.5f && dcYR < 3.5f) ? dcYR : 0.0f;

                            ph0 += dP0; if (ph0 >= 1.0f) ph0 -= 1.0f;
                            ph1 += dP1; if (ph1 >= 1.0f) ph1 -= 1.0f;
                        }
                    }
                };

                FairlightLoop::run(activeLen, isCustom, pFr0, pFr1, fFrac, customPf,
                                   dP0, dP1, clkStep, dacGrit, airEnv, airLpAlpha, gStart, dG, kRes,
                                   fixLpA, dcAlpha, lvl,
                                   v.dx7Phase[0], v.dx7Phase[1], v.dx7Phase[2], v.dx7Phase[3], v.dx7Phase[4], v.dx7Phase[5],
                                   v.ssm2044[0], v.ssm2044[1], v.ssm2044[2], v.ssm2044[3],
                                   v.ssm2044R[0], v.ssm2044R[1], v.ssm2044R[2], v.ssm2044R[3],
                                   v.ssmPrevIn, v.ssmPrevInR, v.vlApPrev, v.vlApState,
                                   v.laRingDcL, v.laRingDcR, v.laRingPrevL, v.laRingPrevR,
                                   v.rngState, toFltL, toFltR);

                if (!(v.ssm2044[3] > -1e4f && v.ssm2044[3] < 1e4f)) { v.ssm2044 = { 0.0f, 0.0f, 0.0f, 0.0f }; v.ssmPrevIn = 0.0f; }
                if (!(v.ssm2044R[3] > -1e4f && v.ssm2044R[3] < 1e4f)) { v.ssm2044R = { 0.0f, 0.0f, 0.0f, 0.0f }; v.ssmPrevInR = 0.0f; }
                v.smoothCtrlA = gTarget;
                if (anyBypass)
                {
                    std::fill(bypassL, bypassL + activeLen, 0.0f);
                    std::fill(bypassR, bypassR + activeLen, 0.0f);
                }
            }
            // === DEDICATED 1987 ROLAND D-50 LINEAR ARITHMETIC ENGINE (Model_Linear50!) ===
            // Official Roland D-50 Advance Manual (pp. 4, 7, 22-28, 33-38 — LA-32 Chip):
            //   1) 7 Authentic LA Structures: 1(S+S), 2(S+S+R), 3(P+S), 4(P+S+R), 5(S+P+R), 6(P+P), 7(P+P+R)
            //      In Ring-Mod structures (2,4,5,7), Mixer combines Partial 1 + RingMod(P1, P2) (Manual p.4 & p.22!)
            //   2) True LA-32 Variable-PW Sawtooth Shaper (Manual p.33 & p.35!): PW modulates BOTH Square (50..97%) AND Sawtooth!
            //   3) Common Pitch Envelope P-ENV (ENV3 x mod3_amt, +/-24st = +/-2 octaves, Manual pp.23-25!)
            //   4) True-Stereo 2x-OS 24dB Digital TVF (ONLY filters Synth 'S' partials; PCM 'P' bypasses TVF cleanly!)
            //   5) Built-In 2-Band Digital Tone Equalizer (Low Shelf 180 Hz + Parametric High Bell 4.2 kHz, Manual pp.27-28!)
            else if (s.synthModel == Model_Linear50)
            {
                const int laStruct = juce::jlimit(0, 6, s.oscAWt);
                const int pcmWave  = juce::jlimit(0, 7, s.oscBWt);
                const bool p1IsPcm = (laStruct == 2 || laStruct == 3 || laStruct == 5 || laStruct == 6);
                const bool p2IsPcm = (laStruct == 4 || laStruct == 5 || laStruct == 6);
                const bool hasRing = (laStruct == 1 || laStruct == 3 || laStruct == 4 || laStruct == 6);

                const float invSr   = 1.0f / std::max(8000.0f, sr);
                // Common Pitch Envelope P-ENV (Manual pp.23-25: +/-2 octaves max via ENV3 * mod3_amt!)
                const float pEnvSt  = juce::jlimit(-24.0f, 24.0f, envVal[2] * s.modAmt[2] * 24.0f);
                const float pEnvMul = (std::abs(pEnvSt) > 0.005f) ? std::pow(2.0f, pEnvSt * (1.0f / 12.0f)) : 1.0f;
                const float f0      = juce::jlimit(16.0f, 0.42f * sr, baseFreq * v.cachedPitchModA * pEnvMul);
                const float p2SemiR = (s.oscBSemi == 0) ? 1.0f : std::pow(2.0f, static_cast<float>(s.oscBSemi) / 12.0f);
                const float det     = juce::jlimit(0.0f, 1.0f, s.oscADetune + mod[ModDst_OscADetune]) * 0.0075f;
                const float f1      = f0 * (1.0f - det * 0.45f);
                const float f2      = f0 * p2SemiR * (1.0f + det * 0.55f);

                const float dP1    = juce::jlimit(1e-5f, 0.44f, f1 * invSr);
                const float dP2    = juce::jlimit(1e-5f, 0.44f, f2 * invSr);
                const float dP2Det = juce::jlimit(1e-5f, 0.44f, f2 * (1.0f - det * 0.90f) * invSr);
                const float modalRatioA = (pcmWave == 0) ? 2.756f : (pcmWave == 4 ? 3.98f : (pcmWave == 3 ? 2.008f : 1.50f));
                const float modalRatioB = (pcmWave == 0) ? 5.404f : (pcmWave == 4 ? 9.85f : (pcmWave == 3 ? 4.02f : 3.01f));
                const float dModA   = std::min(0.42f, f1 * modalRatioA * invSr);
                const float dModB   = std::min(0.42f, f1 * modalRatioB * invSr);
                const float nyqModA = (f1 * modalRatioA < 0.40f * sr) ? 1.0f : 0.0f;
                const float nyqModB = (f1 * modalRatioB < 0.40f * sr) ? 1.0f : 0.0f;

                const float bal     = juce::jlimit(0.0f, 1.0f, s.oscABlend);
                const float wP1     = std::cos(bal * 1.5707963f) * 1.15f;
                const float wP2     = std::sin(bal * 1.5707963f) * 1.15f;
                const float pcmPres = juce::jlimit(0.05f, 1.0f, s.oscAWtPos + mod[ModDst_OscAWtPos]);
                const float ringAmt = hasRing ? juce::jlimit(0.0f, 1.0f, s.oscAWarpAmt + mod[ModDst_OscAWarp]) : 0.0f;
                const float wgShape = juce::jlimit(0.0f, 1.0f, s.oscBWtPos + mod[ModDst_OscBWtPos]); // 0=LA-32 PW Saw, 1=50..97% Pulse!
                const float pwmDep  = juce::jlimit(0.0f, 1.0f, s.oscBWarpAmt + mod[ModDst_OscBWarp]);
                const float dacWarm = juce::jlimit(0.0f, 1.0f, s.fltDrive);
                const float lvl     = s.oscALevel * 0.94f;

                // Authentic D-50 24dB Digital TVF (ONLY filters Synth 'S' partials — PCM 'P' bypasses TVF cleanly!)
                const float tvfCut   = juce::jlimit(45.0f, 18500.0f, s.fltCutoff * v.keytrackRatio * v.cachedCutoffModRatio);
                const float tvfRes   = juce::jlimit(0.0f, 0.88f, s.fltRes + mod[ModDst_FltRes] * 0.45f);
                const float gHalf    = std::tan(3.14159265f * std::min(tvfCut, 0.42f * sr) / (2.0f * sr));
                const float gTarget  = gHalf / (1.0f + gHalf);
                const float gStart   = (v.smoothCtrlA < 0.0f) ? gTarget : v.smoothCtrlA;
                const float dTvfG    = (gTarget - gStart) / static_cast<float>(std::max(1, activeLen));
                const float kRes     = tvfRes * 3.72f;
                const float bassComp = 1.0f + kRes * 0.22f;

                // Built-In 2-Band Digital Tone Equalizer (Manual pp.27-28: Low Shelf 260 Hz + Parametric Bell 3.2 kHz!)
                const bool  eqOn     = s.subDirect;
                const float eqAmt    = eqOn ? (0.42f + 0.58f * juce::jlimit(0.0f, 1.0f, s.fltFat)) : 0.0f;
                const float eqLoA    = 1.0f - std::exp(-6.2831853f * 260.0f * invSr);
                const float eqLoGain = eqAmt * 0.72f; // +4.5..+7 dB warm D-50 low shelf (Manual p.27: 63..840Hz, +/-12 dB!)
                const float eqHiG    = std::tan(3.14159265f * std::min(3200.0f, 0.38f * sr) * invSr);
                const float eqHiK    = 0.95f; // HQ ~ 1.05 musical studio presence bell (Manual p.28: 250Hz..9.5kHz!)
                const float eqA1     = 1.0f / (1.0f + eqHiG * (eqHiG + eqHiK));
                const float eqA2     = eqHiG * eqA1;
                const float eqA3     = eqHiG * eqA2;
                const float eqHiGain = eqAmt * 1.32f; // +5.5..+8.5 dB crystalline D-50 presence bell!

                const auto& rom  = Linear50StaticRom::get();
                const float* pcmFr1  = rom.tbl[pcmWave][Linear50StaticRom::pickMip(f1, sr)];
                const float* pcmFr2A = rom.tbl[pcmWave][Linear50StaticRom::pickMip(f2, sr)];
                const float* pcmFr2B = rom.tbl[(pcmWave + 1) & 7][Linear50StaticRom::pickMip(f2, sr)];

                const bool isPercPcm   = (pcmWave == 0 || pcmWave == 2 || pcmWave == 4 || pcmWave == 7);
                const bool hasBreath   = (pcmWave == 1 || pcmWave == 5 || pcmWave == 6);
                const float atkTauSec  = isPercPcm ? (0.045f + pcmPres * 0.52f) : (0.065f + pcmPres * 0.22f);
                const float invAtkTau  = 1.0f / atkTauSec;
                const float susFloor   = isPercPcm ? (0.06f * pcmPres) : (0.58f + 0.35f * pcmPres);
                const float atkMul     = std::exp(-invSr * invAtkTau);
                const float fastMul    = std::exp(-invSr * (invAtkTau * 3.4f));
                const float brAlpha    = 1.0f - std::exp(-6.2831853f * 2100.0f * invSr);
                const float brSrGain   = std::sqrt(std::max(0.5f, sr / 48000.0f));
                const float dcR        = std::exp(-6.2831853f * 20.0f * invSr);
                const float dPwmPh     = 1.15f * invSr;
                const float ageStart   = v.laPcmAge;

                struct Linear50Loop
                {
#if defined(_MSC_VER)
                    __declspec(noinline)
#else
                    __attribute__((noinline))
#endif
                    static void run(int activeLen, bool p1IsPcm, bool p2IsPcm, bool hasRing,
                                    bool isPercPcm, bool hasBreath, int pcmWave, bool eqOn,
                                    const float* pcmFr1, const float* pcmFr2A, const float* pcmFr2B,
                                    float dP1, float dP2, float dP2Det, float dModA, float dModB,
                                    float nyqModA, float nyqModB, float wP1, float wP2,
                                    float pcmPres, float ringAmt, float wgShape, float pwmDep,
                                    float dacWarm, float lvl, float g, float dTvfG, float kRes, float bassComp,
                                    float eqLoA, float eqLoGain, float eqA1, float eqA2, float eqA3, float eqHiGain,
                                    float susFloor, float atkMul, float fastMul, float brAlpha, float brSrGain,
                                    float dcR, float dPwmPh, float invSr,
                                    float& ph1, float& ph2, float& ph2b, float& phModA, float& phModB, float& brLp,
                                    float& atkEnv, float& fastEnv, float& pwmPh, float& age,
                                    float& s0L, float& s1L, float& s2L, float& s3L,
                                    float& s0R, float& s1R, float& s2R, float& s3R,
                                    float& prevTvfInL, float& prevTvfInR,
                                    float& rmPrevL, float& rmPrevR, float& rmDcL, float& rmDcR,
                                    float& eqLoL, float& eqLoR, float& eqIc1L, float& eqIc1R, float& eqIc2L, float& eqIc2R,
                                    uint32_t& rng, float* toFltL, float* toFltR) noexcept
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
                        const auto& trig = FastTrigLUT::get();

                        // Authentic 1987 Roland D-50 LA-32 Wave Generator (Manual p.33 & p.35!):
                        //   PW modulates BOTH Square (50%..97%) AND Sawtooth (morphing toward +1 Oct hollow saw shimmer!)
                        auto evalLa32Wg = [&](float ph, float dt, float pwmLfo) noexcept -> float
                        {
                            const float pw = juce::jlimit(0.10f, 0.94f, 0.50f + pwmLfo * (pwmDep * 0.40f));
                            float sq = (ph < pw ? 1.0f : -1.0f) + polyBlep(ph, dt)
                                     - polyBlep(ph - pw + (ph < pw ? 1.0f : 0.0f), dt) + (1.0f - 2.0f * pw);
                            float saw1 = (2.0f * ph - 1.0f) - polyBlep(ph, dt);
                            // LA-32 Saw-from-PW Shaper: deviating PW from 50% introduces crisp +1 Oct double-saw shimmer!
                            const float sawPwAmt = juce::jlimit(0.0f, 1.0f, std::abs(pw - 0.50f) * 2.35f);
                            float ph2x = ph + ph; if (ph2x >= 1.0f) ph2x -= 1.0f;
                            float saw2 = (dt < 0.22f) ? ((2.0f * ph2x - 1.0f) - polyBlep(ph2x, dt * 2.0f)) : saw1;
                            float laSaw = saw1 + sawPwAmt * (saw2 - saw1) * 0.78f;
                            return laSaw + wgShape * (sq - laSaw);
                        };

                        for (int i = 0; i < activeLen; ++i)
                        {
                            const float pwmLfo = trig.sin01(pwmPh);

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
                                    rng = rng * 1664525u + 1013904223u;
                                    float wn = (static_cast<float>(rng >> 9) * (1.0f / 4194304.0f) - 1.0f);
                                    brLp += brAlpha * (wn - brLp);
                                    air = (wn - brLp) * (0.28f * fastEnv + (pcmWave == 1 ? 0.055f : 0.015f)) * pcmPres * brSrGain;
                                }
                                pcm1 = loopSig * (susFloor + (1.0f - susFloor) * atkEnv) + modalSig + air;
                            }

                            const float p1Raw = p1IsPcm ? pcm1 : evalLa32Wg(ph1, dP1, pwmLfo);
                            float p2RawL = 0.0f, p2RawR = 0.0f;
                            if (p2IsPcm)
                            {
                                float lA = Linear50StaticRom::sample(pcmFr2A, ph2)  * 0.75f + Linear50StaticRom::sample(pcmFr2B, ph2)  * 0.25f;
                                float lB = Linear50StaticRom::sample(pcmFr2A, ph2b) * 0.75f + Linear50StaticRom::sample(pcmFr2B, ph2b) * 0.25f;
                                float env2 = susFloor + (1.0f - susFloor) * atkEnv;
                                p2RawL = (lA * 0.72f + lB * 0.28f) * env2 + modalSig * 0.55f;
                                p2RawR = (lB * 0.72f + lA * 0.28f) * env2 + modalSig * 0.55f;
                            }
                            else
                            {
                                float wA = evalLa32Wg(ph2, dP2, pwmLfo);
                                float wB = evalLa32Wg(ph2b, dP2Det, -pwmLfo);
                                p2RawL = wA * 0.68f + wB * 0.32f;
                                p2RawR = wB * 0.68f + wA * 0.32f;
                            }

                            // Route Synth ('S') partials through TRUE STEREO 2x-OS Digital 24dB TVF (PCM 'P' bypasses TVF!)
                            // In Ring-Mod structures (2,4,5,7), Partial 2 feeds ONLY Ring Mod (Manual p.4 & p.22!), so TVF filters active Synth bus!
                            const float p2MixW = hasRing ? (wP2 * (1.0f - ringAmt * 0.85f)) : wP2;
                            float synthL = (!p1IsPcm ? p1Raw * wP1 : 0.0f) + (!p2IsPcm ? p2RawL * (hasRing ? 1.0f : wP2) : 0.0f);
                            float synthR = (!p1IsPcm ? p1Raw * wP1 : 0.0f) + (!p2IsPcm ? p2RawR * (hasRing ? 1.0f : wP2) : 0.0f);
                            g += dTvfG;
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

                            // Recombine according to exact 7-Structure D-50 Block Diagram (Manual p.22!):
                            float outSmpL = 0.0f, outSmpR = 0.0f;
                            if (!hasRing)
                            {
                                const float pcmBusL = (p1IsPcm ? p1Raw * wP1 : 0.0f) + (p2IsPcm ? p2RawL * wP2 : 0.0f);
                                const float pcmBusR = (p1IsPcm ? p1Raw * wP1 : 0.0f) + (p2IsPcm ? p2RawR * wP2 : 0.0f);
                                outSmpL = tvfOutL + pcmBusL;
                                outSmpR = tvfOutR + pcmBusR;
                            }
                            else
                            {
                                // Structures 2, 4, 5, 7: Mixer receives Partial 1 + RingMod(P1, P2)!
                                const float p1BusL = p1IsPcm ? (p1Raw * wP1) : ((!p2IsPcm) ? (tvfOutL * 0.55f + p1Raw * wP1 * 0.45f) : tvfOutL);
                                const float p1BusR = p1IsPcm ? (p1Raw * wP1) : ((!p2IsPcm) ? (tvfOutR * 0.55f + p1Raw * wP1 * 0.45f) : tvfOutR);
                                const float p2SrcL = p2IsPcm ? p2RawL : (p1IsPcm ? tvfOutL : p2RawL);
                                const float p2SrcR = p2IsPcm ? p2RawR : (p1IsPcm ? tvfOutR : p2RawR);
                                const float rmIn1L = p1IsPcm ? p1Raw : p1BusL;
                                const float rmIn1R = p1IsPcm ? p1Raw : p1BusR;
                                const float rawRmL = rmIn1L * p2SrcL * 2.25f;
                                const float rawRmR = rmIn1R * p2SrcR * 2.25f;
                                rmDcL = rawRmL - rmPrevL + dcR * rmDcL; rmPrevL = rawRmL;
                                rmDcR = rawRmR - rmPrevR + dcR * rmDcR; rmPrevR = rawRmR;
                                outSmpL = p1BusL * (1.0f - 0.25f * ringAmt) + p2SrcL * p2MixW * 0.45f + rmDcL * (ringAmt * wP2);
                                outSmpR = p1BusR * (1.0f - 0.25f * ringAmt) + p2SrcR * p2MixW * 0.45f + rmDcR * (ringAmt * wP2);
                            }

                            // Built-In 2-Band Digital Tone Equalizer (Manual pp.27-28: Low Shelf 180 Hz + Parametric Bell 4.2 kHz!)
                            if (eqOn)
                            {
                                eqLoL += eqLoA * (outSmpL - eqLoL);
                                eqLoR += eqLoA * (outSmpR - eqLoR);
                                const float v3L = outSmpL - eqIc2L;
                                const float v1L = eqA1 * eqIc1L + eqA2 * v3L;
                                const float v2L = eqIc2L + eqA2 * eqIc1L + eqA3 * v3L;
                                eqIc1L = 2.0f * v1L - eqIc1L; eqIc2L = 2.0f * v2L - eqIc2L;

                                const float v3R = outSmpR - eqIc2R;
                                const float v1R = eqA1 * eqIc1R + eqA2 * v3R;
                                const float v2R = eqIc2R + eqA2 * eqIc1R + eqA3 * v3R;
                                eqIc1R = 2.0f * v1R - eqIc1R; eqIc2R = 2.0f * v2R - eqIc2R;

                                outSmpL = (outSmpL + eqLoL * eqLoGain + v1L * eqHiGain) * 0.84f;
                                outSmpR = (outSmpR + eqLoR * eqLoGain + v1R * eqHiGain) * 0.84f;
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
                            phModA += dModA;  if (phModA >= 1.0f) phModA -= 1.0f;
                            phModB += dModB;  if (phModB >= 1.0f) phModB -= 1.0f;
                            pwmPh  += dPwmPh; if (pwmPh  >= 1.0f) pwmPh  -= 1.0f;
                            atkEnv  *= atkMul;
                            fastEnv *= fastMul;
                            age     += invSr;
                        }
                    }
                };

                float atkEnv  = std::exp(-ageStart * invAtkTau);
                float fastEnv = std::exp(-ageStart * (invAtkTau * 3.4f));
                float pwmPh   = std::fmod(ageStart * 1.15f, 1.0f);
                Linear50Loop::run(activeLen, p1IsPcm, p2IsPcm, hasRing, isPercPcm, hasBreath, pcmWave, eqOn,
                                  pcmFr1, pcmFr2A, pcmFr2B,
                                  dP1, dP2, dP2Det, dModA, dModB, nyqModA, nyqModB, wP1, wP2,
                                  pcmPres, ringAmt, wgShape, pwmDep, dacWarm, lvl, gStart, dTvfG, kRes, bassComp,
                                  eqLoA, eqLoGain, eqA1, eqA2, eqA3, eqHiGain,
                                  susFloor, atkMul, fastMul, brAlpha, brSrGain, dcR, dPwmPh, invSr,
                                  v.dx7Phase[0], v.dx7Phase[1], v.dx7Phase[2], v.dx7Phase[3], v.dx7Phase[4], v.dx7Phase[5],
                                  atkEnv, fastEnv, pwmPh, v.laPcmAge,
                                  v.ssm2044[0], v.ssm2044[1], v.ssm2044[2], v.ssm2044[3],
                                  v.ssm2044R[0], v.ssm2044R[1], v.ssm2044R[2], v.ssm2044R[3],
                                  v.ssmPrevIn, v.ssmPrevInR,
                                  v.laRingPrevL, v.laRingPrevR, v.laRingDcL, v.laRingDcR,
                                  v.vlApPrev, v.vlApState, v.vlJetState, v.vlAirLpHi, v.vlPrevSample, v.vlCurrSample,
                                  v.rngState, toFltL, toFltR);

                if (!(v.ssm2044[3]  > -1e4f && v.ssm2044[3]  < 1e4f)) { v.ssm2044  = { 0.0f, 0.0f, 0.0f, 0.0f }; v.ssmPrevIn  = 0.0f; }
                if (!(v.ssm2044R[3] > -1e4f && v.ssm2044R[3] < 1e4f)) { v.ssm2044R = { 0.0f, 0.0f, 0.0f, 0.0f }; v.ssmPrevInR = 0.0f; }
                if (!(v.laRingDcL   > -1e4f && v.laRingDcL   < 1e4f)) { v.laRingDcL = v.laRingPrevL = 0.0f; }
                if (!(v.laRingDcR   > -1e4f && v.laRingDcR   < 1e4f)) { v.laRingDcR = v.laRingPrevR = 0.0f; }
                if (!(v.vlPrevSample > -1e4f && v.vlPrevSample < 1e4f)) { v.vlApPrev = v.vlApState = v.vlJetState = v.vlAirLpHi = v.vlPrevSample = v.vlCurrSample = 0.0f; }
                v.smoothCtrlA = gTarget;
                if (anyBypass)
                {
                    std::fill(bypassL, bypassL + activeLen, 0.0f);
                    std::fill(bypassR, bypassR + activeLen, 0.0f);
                }
            }
            // === DEDICATED 1988 KORG M1 AI SYNTHESIS WORKSTATION ENGINE (Model_MeridianM1!) ===
            // Official Korg M1 Service Manual (KLM-1266 + KLM-1261 Block Diagram p.6, Schematics pp.7-8, I/O Map p.19):
            //   1) TG I (MB87402) + TG II (MB87403) reading 4 MB 16-bit PCM ROM (8x uPD23C4000C) in Single/Double Mode + OSC 2 Delay!
            //   2) DUAL Independent MB87404 12 dB/oct Digital Filters: VDF I (OSC 1, flt_cutoff) + VDF II (OSC 2, flt2_cutoff)!
            //   3) FS-61 NJM4558 Aftertouch Sensor -> M58990P ADC -> VDF Brightness (+1.6 oct) & Pitch MG Vibrato!
            //   4) KLM-1261 Burr-Brown PCM54HP 16-Bit DAC (optional 32 kHz S/H vintage mode via sub_direct) + 24 dB/oct NJM5532S Recon LPF!
            else if (s.synthModel == Model_MeridianM1)
            {
                const int ms1 = juce::jlimit(0, 7, s.oscAWt);
                const int ms2 = juce::jlimit(0, 7, s.oscBWt);
                const float bal = juce::jlimit(0.0f, 1.0f, s.oscABlend);
                const bool isDouble = (s.oscBOn && bal > 0.005f);
                const float w1 = isDouble ? (std::cos(bal * 1.5707963f) * 1.12f) : 1.05f;
                const float w2 = isDouble ? (std::sin(bal * 1.5707963f) * 1.12f * juce::jlimit(0.15f, 1.25f, s.oscBLevel + 0.25f)) : 0.0f;

                const float invSr = 1.0f / std::max(8000.0f, sr);
                // FS-61 NJM4558 Aftertouch Sensor (Service Manual p.6 & p.8): expressive vibrato + VDF brilliance!
                const float atVal   = juce::jlimit(0.0f, 1.0f, std::max(aftertouch, v.mpePressureSmooth));
                const float atVibSt = atVal * lfoVal[0] * 0.42f;
                const float atPitch = (std::abs(atVibSt) > 1e-4f) ? std::pow(2.0f, atVibSt * (1.0f / 12.0f)) : 1.0f;
                const float atCutM  = std::pow(2.0f, atVal * 2.65f);

                const float f0        = juce::jlimit(16.0f, 0.42f * sr, baseFreq * v.cachedPitchModA * atPitch);
                const float osc2SemiR = (s.oscBSemi == 0) ? 1.0f : std::pow(2.0f, static_cast<float>(s.oscBSemi) / 12.0f);
                const float det       = juce::jlimit(0.0f, 1.0f, s.oscADetune + mod[ModDst_OscADetune]) * 0.0068f;

                const float pitchSnapAmt = juce::jlimit(0.0f, 1.0f, s.oscAWarpAmt + mod[ModDst_OscAWarp]);
                const float atkPres      = juce::jlimit(0.05f, 1.0f, s.oscAWtPos + mod[ModDst_OscAWtPos]);
                const float osc2DelaySec = isDouble ? (juce::jlimit(0.0f, 1.0f, s.oscBWarpAmt + mod[ModDst_OscBWarp]) * 0.25f) : 0.0f;
                const float dacPunch     = juce::jlimit(0.0f, 1.0f, s.fltDrive + mod[ModDst_FltDrive] * 0.35f);
                const bool  vint32k      = s.subDirect; // KLM-1261 32 kHz PCM54HP S/H + 24dB NJM5532S Reconstruction Filter!
                const float lvl          = s.oscALevel * 0.94f;

                // Dual Independent MB87404 12 dB/oct Digital Filters: VDF I (OSC 1) & VDF II (OSC 2, I/O Map p.19!)
                const float vdf1Cut = juce::jlimit(45.0f, 15200.0f, s.fltCutoff * v.keytrackRatio * v.cachedCutoffModRatio * atCutM);
                // VDF II tracks flt2Cutoff when explicitly set (>200 Hz), else tracks VDF I with classic +35% shimmer headroom!
                const float vdf2Base = (s.flt2Cutoff > 200.0f) ? s.flt2Cutoff : std::min(15200.0f, s.fltCutoff * 1.35f);
                const float vdf2Cut  = juce::jlimit(45.0f, 15200.0f, vdf2Base * v.keytrackRatio * v.cachedCutoffModRatio * atCutM);
                const float vdfCol   = juce::jlimit(0.0f, 0.85f, s.fltRes + mod[ModDst_FltRes] * 0.35f);
                const float gVdf1Tgt = std::tan(3.14159265f * std::min(vdf1Cut, 0.40f * sr) / (2.0f * sr));
                const float gVdf2Tgt = std::tan(3.14159265f * std::min(vdf2Cut, 0.40f * sr) / (2.0f * sr));
                const float gVdf1S   = (v.smoothCtrlA < 0.0f) ? gVdf1Tgt : v.smoothCtrlA;
                const float gVdf2S   = (v.smoothCtrlB < 0.0f) ? gVdf2Tgt : v.smoothCtrlB;
                const float invLen   = 1.0f / static_cast<float>(std::max(1, activeLen));
                const float dGVdf1   = (gVdf1Tgt - gVdf1S) * invLen;
                const float dGVdf2   = (gVdf2Tgt - gVdf2S) * invLen;
                const float kDamp    = 1.41421356f - vdfCol * 0.96f;

                // KLM-1261 32 kHz S/H Step + 24 dB/oct NJM5532S Analog Reconstruction LPF (Service Manual p.6 & p.8!)
                const float clk32Step = vint32k ? std::min(1.0f, 32000.0f * invSr) : 1.0f;
                const float reconHz   = vint32k ? 11800.0f : 16500.0f;
                const float reconA    = 1.0f - std::exp(-6.2831853f * std::min(reconHz, 0.42f * sr) * invSr);

                const auto& rom  = MeridianM1StaticRom::get();
                const float f1Base = f0 * (1.0f - det * 0.40f);
                const float f2Base = f0 * osc2SemiR * (1.0f + det * 0.52f);
                const float* fr1 = rom.tbl[ms1][MeridianM1StaticRom::pickMip(f1Base, sr)];
                const float* fr2 = rom.tbl[ms2][MeridianM1StaticRom::pickMip(f2Base, sr)];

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
                const float noiseNorm = std::sqrt(sr * (1.0f / 48000.0f));
                const float midBoostA = 1.0f - std::exp(-6.2831853f * 1800.0f * invSr);

                const float transRatioA = isPiano1 ? 3.012f : (isOrgan1 ? 3.000f : (isLore1 ? 2.758f : (isSlap1 ? 2.004f : 2.00f)));
                const float transRatioB = isPiano1 ? 6.038f : (isOrgan1 ? 5.998f : (isLore1 ? 4.042f : (isSlap1 ? 5.012f : 4.01f)));
                const float trans2Ratio = isLore2  ? 2.758f : (isPiano2 ? 3.012f : (isOrgan2 ? 3.000f : 2.004f));
                const float nyqTA = (f1Base * transRatioA < 0.40f * sr) ? 1.0f : 0.0f;
                const float nyqTB = (f1Base * transRatioB < 0.40f * sr) ? 1.0f : 0.0f;
                const float nyqT2 = (f2Base * trans2Ratio < 0.40f * sr) ? 1.0f : 0.0f;

                const float trScale1 = (isPiano1 ? 0.54f : (isOrgan1 ? 0.48f : (isSlap1 ? 0.56f : (isLore1 ? 0.44f : 0.20f))))
                                     * atkPres * (0.45f + 0.55f * v.velocity);
                const float trScale2 = 0.36f * atkPres * (0.45f + 0.55f * v.velocity);

                struct MeridianM1Loop
                {
#if defined(_MSC_VER)
                    __declspec(noinline)
#else
                    __attribute__((noinline))
#endif
                    static void run(int activeLen, bool isDouble, bool isOrgan1, bool hasAir1, bool hasAir2, bool hasTr2,
                                    int ms1, bool vint32k,
                                    const float* fr1, const float* fr2,
                                    float f1Base, float f2Base, float det, float pitchSnapAmt, float atkPres,
                                    float osc2DelaySec, float w1, float w2, float dacPunch, float lvl,
                                    float gVdf1, float dGVdf1, float gVdf2, float dGVdf2, float kDamp,
                                    float clk32Step, float reconA,
                                    float transRatioA, float transRatioB, float trans2Ratio,
                                    float nyqTA, float nyqTB, float nyqT2, float trScale1, float trScale2,
                                    float atkMul, float atk2Mul, float snapMul, float brAlpha, float brHiAlpha,
                                    float noiseNorm, float midBoostA, float invSr,
                                    float& ph1, float& ph1b, float& ph2, float& ph2b,
                                    float& phTrA, float& phTrB, float& phTr2A, float& brLp, float& brLpHi,
                                    float& atkEnv, float& atk2Env, float& snapEnv, float& age,
                                    float& ic1L, float& ic2L, float& ic1R, float& ic2R,
                                    float& v2Ic1L, float& v2Ic1R, float& v2Ic2L, float& v2Ic2R,
                                    float& dacLpL, float& dacLpR, float& prevInL, float& prevInR,
                                    float& rec1L, float& rec1R, float& rec2L, float& rec2R,
                                    float& clkAcc, float& heldL, float& heldR,
                                    uint32_t& rng, float* toFltL, float* toFltR) noexcept
                    {
                        auto padeTanh = [](float x) noexcept -> float
                        {
                            x = juce::jlimit(-2.85f, 2.85f, x);
                            const float x2 = x * x;
                            return x * (27.0f + x2) / (27.0f + 9.0f * x2);
                        };
                        const auto& trig = FastTrigLUT::get();
                        const float dTrA = std::min(0.42f, f1Base * transRatioA * invSr);
                        const float dTrB = std::min(0.42f, f1Base * transRatioB * invSr);
                        const float dTr2 = std::min(0.42f, f2Base * trans2Ratio * invSr);

                        for (int i = 0; i < activeLen; ++i)
                        {
                            const float pSnap = 1.0f + pitchSnapAmt * 0.105f * snapEnv;
                            const float dP1  = juce::jlimit(1e-5f, 0.44f, f1Base * pSnap * invSr);
                            const float dP1b = juce::jlimit(1e-5f, 0.44f, f1Base * pSnap * (1.0f + det * 0.78f) * invSr);
                            const float dP2  = juce::jlimit(1e-5f, 0.44f, f2Base * pSnap * invSr);
                            const float dP2b = juce::jlimit(1e-5f, 0.44f, f2Base * pSnap * (1.0f - det * 0.62f) * invSr);

                            const float s1A = MeridianM1StaticRom::sample(fr1, ph1);
                            const float s1B = MeridianM1StaticRom::sample(fr1, ph1b);
                            float o1L = s1A * 0.70f + s1B * 0.30f;
                            float o1R = s1B * 0.70f + s1A * 0.30f;

                            const float trSig = (trig.sin01(phTrA) * 0.60f * nyqTA + trig.sin01(phTrB) * 0.40f * nyqTB)
                                              * (isOrgan1 ? snapEnv : atkEnv) * trScale1;
                            o1L += trSig;
                            o1R += trSig;

                            float airSig = 0.0f;
                            if (hasAir1 || hasAir2)
                            {
                                rng = rng * 1664525u + 1013904223u;
                                const float wn = (static_cast<float>(rng >> 9) * (1.0f / 4194304.0f) - 1.0f) * noiseNorm;
                                brLp   += brAlpha   * (wn - brLp);
                                const float brHp = wn - brLp;
                                brLpHi += brHiAlpha * (brHp - brLpHi);
                                const float airEnv = (ms1 == 5 ? 0.34f : 0.22f) * atkEnv + (ms1 == 2 ? 0.055f : 0.018f);
                                airSig = brLpHi * airEnv * atkPres;
                                if (hasAir1) { o1L += airSig; o1R += airSig; }
                            }

                            // 1) MB87404 VDF I (2x-OS True Stereo 12 dB/oct Digital Filter on OSC 1!)
                            gVdf1 += dGVdf1;
                            const float a1_1 = 1.0f / (1.0f + gVdf1 * (gVdf1 + kDamp));
                            const float a2_1 = gVdf1 * a1_1;
                            const float a3_1 = gVdf1 * a2_1;
                            const float x1L[2] = { 0.5f * (prevInL + o1L), o1L };
                            const float x1R[2] = { 0.5f * (prevInR + o1R), o1R };
                            prevInL = o1L; prevInR = o1R;
                            float y1L = 0.0f, y1R = 0.0f;
                            for (int os = 0; os < 2; ++os)
                            {
                                const float v3L = x1L[os] - ic2L;
                                const float v1L = a1_1 * ic1L + a2_1 * v3L;
                                const float v2L = ic2L + a2_1 * ic1L + a3_1 * v3L;
                                ic1L = 2.0f * v1L - ic1L; ic2L = 2.0f * v2L - ic2L;
                                y1L += 0.5f * v2L;

                                const float v3R = x1R[os] - ic2R;
                                const float v1R = a1_1 * ic1R + a2_1 * v3R;
                                const float v2R = ic2R + a2_1 * ic1R + a3_1 * v3R;
                                ic1R = 2.0f * v1R - ic1R; ic2R = 2.0f * v2R - ic2R;
                                y1R += 0.5f * v2R;
                            }

                            // 2) MB87404 VDF II (Independent 12 dB/oct Digital Filter on OSC 2 in Double Mode!)
                            float y2L = 0.0f, y2R = 0.0f;
                            gVdf2 += dGVdf2;
                            if (isDouble && age >= osc2DelaySec)
                            {
                                const float fade2 = std::min(1.0f, (age - osc2DelaySec) * (1.0f / 0.015f));
                                const float s2A = MeridianM1StaticRom::sample(fr2, ph2);
                                const float s2B = MeridianM1StaticRom::sample(fr2, ph2b);
                                const float tr2Sig = hasTr2 ? (trig.sin01(phTr2A) * nyqT2 * atk2Env * trScale2) : 0.0f;
                                const float o2L = (s2A * 0.68f + s2B * 0.32f + tr2Sig + (hasAir2 ? airSig * 0.65f : 0.0f)) * fade2;
                                const float o2R = (s2B * 0.68f + s2A * 0.32f + tr2Sig + (hasAir2 ? airSig * 0.65f : 0.0f)) * fade2;
                                atk2Env *= atk2Mul;

                                const float a1_2 = 1.0f / (1.0f + gVdf2 * (gVdf2 + kDamp));
                                const float a2_2 = gVdf2 * a1_2;
                                const float a3_2 = gVdf2 * a2_2;
                                for (int os = 0; os < 2; ++os)
                                {
                                    const float v3L = o2L - v2Ic2L;
                                    const float v1L = a1_2 * v2Ic1L + a2_2 * v3L;
                                    const float v2L = v2Ic2L + a2_2 * v2Ic1L + a3_2 * v3L;
                                    v2Ic1L = 2.0f * v1L - v2Ic1L; v2Ic2L = 2.0f * v2L - v2Ic2L;
                                    y2L += 0.5f * v2L;

                                    const float v3R = o2R - v2Ic2R;
                                    const float v1R = a1_2 * v2Ic1R + a2_2 * v3R;
                                    const float v2R = v2Ic2R + a2_2 * v2Ic1R + a3_2 * v3R;
                                    v2Ic1R = 2.0f * v1R - v2Ic1R; v2Ic2R = 2.0f * v2R - v2Ic2R;
                                    y2R += 0.5f * v2R;
                                }
                            }

                            float yL = y1L * w1 + y2L * w2;
                            float yR = y1R * w1 + y2R * w2;

                            // 3) KLM-1261 32 kHz Burr-Brown PCM54HP DAC S/H + Gain Companding Punch + 24dB NJM5532S Recon LPF!
                            if (vint32k)
                            {
                                clkAcc += clk32Step;
                                if (clkAcc >= 1.0f)
                                {
                                    clkAcc -= 1.0f;
                                    heldL = yL;
                                    heldR = yR;
                                }
                                yL = heldL;
                                yR = heldR;
                            }

                            if (dacPunch > 0.01f)
                            {
                                dacLpL += midBoostA * (yL - dacLpL);
                                dacLpR += midBoostA * (yR - dacLpR);
                                const float pres = dacPunch * (vint32k ? 0.44f : 0.24f);
                                const float dG = 1.0f + dacPunch * 0.52f;
                                const float iG = 1.0f / (1.0f + dacPunch * 0.30f);
                                yL = padeTanh((yL + (yL - dacLpL) * pres) * dG) * iG;
                                yR = padeTanh((yR + (yR - dacLpR) * pres) * dG) * iG;
                            }

                            // 24 dB/oct NJM5532S Analog Reconstruction Filter (Service Manual p.6 & p.8!)
                            rec1L += reconA * (yL - rec1L); rec2L += reconA * (rec1L - rec2L);
                            rec1R += reconA * (yR - rec1R); rec2R += reconA * (rec1R - rec2R);

                            toFltL[i] = rec2L * lvl;
                            toFltR[i] = rec2R * lvl;

                            ph1    += dP1;  if (ph1    >= 1.0f) ph1    -= 1.0f;
                            ph1b   += dP1b; if (ph1b   >= 1.0f) ph1b   -= 1.0f;
                            ph2    += dP2;  if (ph2    >= 1.0f) ph2    -= 1.0f;
                            ph2b   += dP2b; if (ph2b   >= 1.0f) ph2b   -= 1.0f;
                            phTrA  += dTrA; if (phTrA  >= 1.0f) phTrA  -= 1.0f;
                            phTrB  += dTrB; if (phTrB  >= 1.0f) phTrB  -= 1.0f;
                            phTr2A += dTr2; if (phTr2A >= 1.0f) phTr2A -= 1.0f;
                            atkEnv  *= atkMul;
                            snapEnv *= snapMul;
                            age     += invSr;
                        }
                    }
                };

                float atkEnv  = std::exp(-v.laPcmAge / atkTau);
                float atk2Env = (v.laPcmAge >= osc2DelaySec) ? std::exp(-(v.laPcmAge - osc2DelaySec) / atk2Tau) : 1.0f;
                float snapEnv = std::exp(-v.laPcmAge / 0.016f);

                MeridianM1Loop::run(activeLen, isDouble, isOrgan1, hasAir1, hasAir2, hasTr2, ms1, vint32k,
                                    fr1, fr2, f1Base, f2Base, det, pitchSnapAmt, atkPres, osc2DelaySec, w1, w2, dacPunch, lvl,
                                    gVdf1S, dGVdf1, gVdf2S, dGVdf2, kDamp, clk32Step, reconA,
                                    transRatioA, transRatioB, trans2Ratio, nyqTA, nyqTB, nyqT2, trScale1, trScale2,
                                    atkMul, atk2Mul, snapMul, brAlpha, brHiAlpha, noiseNorm, midBoostA, invSr,
                                    v.dx7Phase[0], v.dx7Phase[1], v.dx7Phase[2], v.laRingPrevL,
                                    v.dx7Phase[3], v.dx7Phase[4], v.laRingPrevR, v.dx7Phase[5], v.laRingDcL,
                                    atkEnv, atk2Env, snapEnv, v.laPcmAge,
                                    v.ssm2044[0], v.ssm2044[1], v.ssm2044R[0], v.ssm2044R[1],
                                    v.vlApPrev, v.vlApState, v.vlJetState, v.vlAirLpHi,
                                    v.ssm2044[2], v.ssm2044[3], v.ssmPrevIn, v.ssmPrevInR,
                                    v.vlPrevSample, v.vlCurrSample, v.dx7Fb1, v.dx7Fb2,
                                    v.vlStepPhase, v.laRingDcR, v.clavContactSec,
                                    v.rngState, toFltL, toFltR);

                if (!(v.ssm2044[1]  > -1e4f && v.ssm2044[1]  < 1e4f)) { v.ssm2044[0]  = v.ssm2044[1]  = v.ssm2044[2] = v.ssmPrevIn  = 0.0f; }
                if (!(v.ssm2044R[1] > -1e4f && v.ssm2044R[1] < 1e4f)) { v.ssm2044R[0] = v.ssm2044R[1] = v.ssm2044[3] = v.ssmPrevInR = 0.0f; }
                if (!(v.vlJetState  > -1e4f && v.vlJetState  < 1e4f)) { v.vlApPrev = v.vlApState = v.vlJetState = v.vlAirLpHi = 0.0f; }
                if (!(v.dx7Fb1      > -1e4f && v.dx7Fb1      < 1e4f)) { v.vlPrevSample = v.vlCurrSample = v.dx7Fb1 = v.dx7Fb2 = 0.0f; }
                v.smoothCtrlA = gVdf1Tgt;
                v.smoothCtrlB = gVdf2Tgt;
                if (anyBypass)
                {
                    std::fill(bypassL, bypassL + activeLen, 0.0f);
                    std::fill(bypassR, bypassR + activeLen, 0.0f);
                }
            }
            // === DEDICATED 1994 YAMAHA VL1 VIRTUAL ACOUSTIC PHYSICAL WAVEGUIDE ENGINE (Model_VirtuosoVL1!) ===
            // Official Yamaha VL1 / VL1-m Owner's Manual (pp. 10-15, 48-57):
            //   1) 8 Physical Models (Driver + Pipe/String): Sax, Clarinet, Trumpet, Flute, Shakuhachi, Violin, Horn, Nylon Guitar
            //   2) 3-Point Physical Mixing (pp.48-50): Driver + Pipe/String +/- Variable Bore/String Tap (flt_fat + flt2_parallel sign!)
            //   3) VL1 Modifier #1: Harmonic Enhancer (pp.51-53, sub_direct=1: Carrier x Reed/Flow Saturation overtone sculpture!)
            //   4) VL1 Modifiers #4 & #5 (pp.56-57, flt2_mode): 0=Throat/Body Formant, 1=Metallic Impulse Expander, 2=Woody Box Resonator!
            else if (s.synthModel == Model_VirtuosoVL1)
            {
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
                    const float breathS = (v.smoothCtrlA < 0.0f) ? breathTarget : v.smoothCtrlA;
                    const float dBreath = (breathTarget - breathS) / static_cast<float>(std::max(1, activeLen));
                    const float embouch   = juce::jlimit(0.05f, 0.98f, s.oscAWarpAmt + mod[ModDst_OscAWarp]);
                    const float damping   = juce::jlimit(0.05f, 0.98f, s.oscABlend);
                    const float bodySize  = juce::jlimit(0.0f, 1.0f, s.oscADetune + mod[ModDst_OscADetune]);
                    const float growlAmt  = juce::jlimit(0.0f, 1.0f, s.oscBWtPos + mod[ModDst_OscBWtPos]);
                    const float airAmt    = juce::jlimit(0.0f, 1.0f, s.oscBWarpAmt + mod[ModDst_OscBWarp]);
                    const float screamAmt = juce::jlimit(0.0f, 1.0f, s.fltDrive + mod[ModDst_FltDrive] * 0.4f);
                    const bool  harmEnhOn = s.subDirect;                     // VL1 Modifier #1: Harmonic Enhancer!
                    const int   rsnMode   = juce::jlimit(0, 2, s.flt2Mode);  // 0=BODY, 1=IMPULSE EXPANDER, 2=WOOD RESONATOR!
                    const float tapLoc    = juce::jlimit(0.0f, 1.0f, s.fltFat); // 3-Point Mixing: Variable Bore/String Tap Location!
                    const float tapSign   = s.flt2Parallel ? -1.0f : 1.0f;   // 3-Point Mixing: Tap Sign (+/-, Manual p.50!)
                    const float lvl       = s.oscALevel * 2.55f;

                    const float f0 = juce::jlimit(36.0f, 0.35f * wgSr, baseFreq * v.cachedPitchModA);
                    const float periodSamples = wgSr / f0;
                    const float dampCutHz = juce::jlimit(650.0f, 15500.0f,
                        (isHorn ? 1600.0f : (isClar ? 3400.0f : (isPluck ? 4600.0f : 5800.0f)))
                        * (0.35f + 1.45f * damping) * (0.70f + 0.60f * breathTarget));
                    const float lpA = 1.0f - std::exp(-6.2831853f * dampCutHz * invWgSr);
                    const float lpGroupDelay = std::min(0.30f * periodSamples, ((1.0f - lpA) / std::max(0.18f, lpA)) * 0.95f);

                    const float rawDelay  = isClar ? (0.5f * periodSamples - lpGroupDelay) : (periodSamples - lpGroupDelay);
                    const float boreDelay = juce::jlimit(4.5f, static_cast<float>(WavetableOscillator::kMaxKsDelay - 6), rawDelay);
                    const int   boreInt   = static_cast<int>(std::floor(boreDelay - 0.5f));
                    const float boreFrac  = boreDelay - static_cast<float>(boreInt);
                    const float apC       = (1.0f - boreFrac) / (1.0f + boreFrac);
                    const float jetDelay  = juce::jlimit(4.0f, 1024.0f, periodSamples * (0.24f + 0.30f * embouch));
                    const int   varTapOff = std::max(2, static_cast<int>(boreDelay * (0.14f + 0.70f * tapLoc)));
                    const float varTapMix = (tapLoc > 0.03f || s.flt2Parallel) ? (0.16f + 0.24f * tapLoc) * tapSign : 0.0f;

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
                    const float woodLpA     = 1.0f - std::exp(-6.2831853f * 2600.0f * invSr);
                    const float vlNoiseNorm = std::sqrt(wgSr * (1.0f / 48000.0f));
                    const float growlInc    = (27.5f + 7.5f * embouch) * invWgSr;
                    const float driverInc   = f0 * invWgSr;
                    const float onsetMul    = std::exp(-invWgSr / (isShaku ? 0.075f : 0.038f));
                    const int   woodTap1    = std::max(3, static_cast<int>(19.0f * (wgSr / 48000.0f)));
                    const int   woodTap2    = std::max(5, static_cast<int>(47.0f * (wgSr / 48000.0f)));
                    const int   woodTap3    = std::max(7, static_cast<int>(83.0f * (wgSr / 48000.0f)));

                    struct VirtuosoVL1Loop
                    {
#if defined(_MSC_VER)
                        __declspec(noinline)
#else
                        __attribute__((noinline))
#endif
                        static void run(int activeLen, int inst, bool halfRate, bool harmEnhOn, int rsnMode,
                                        float* boreBuf, float* jetBuf,
                                        float breath, float dBreath, float embouch, float growlAmt, float airAmt, float screamAmt,
                                        float lpA, int boreInt, float apC, float boreDelay, float jetDelay,
                                        int varTapOff, float varTapMix, float nyq2, float nyq3, float pluckDecay,
                                        float a1_1, float a1_2, float a1_3, float a2_1, float a2_2, float a2_3,
                                        float dcR, float bellR, float airLpA, float airHiLpA, float woodLpA,
                                        float vlNoiseNorm, float growlInc, float driverInc, float onsetMul,
                                        int woodTap1, int woodTap2, int woodTap3, float invSr, float lvl,
                                        int& wIdx, float& drvPh, float& growlPh, float& boreLp, float& airLp,
                                        float& dcX, float& dcY, float& bellLp, float& apPrev, float& apState, float& airLpHi,
                                        float& ic1_1, float& ic2_1, float& ic1_2, float& ic2_2,
                                        float& prevWg, float& currWg, float& stepPh, float& age, float& onsetEnv,
                                        float& impAp1, float& impAp2, float& impPrev1, float& impPrev2,
                                        float& woodLpL, float& woodLpR,
                                        uint32_t& rng, float* toFltL, float* toFltR) noexcept
                        {
                            auto padeTanh = [](float x) noexcept -> float
                            {
                                x = juce::jlimit(-2.85f, 2.85f, x);
                                const float x2 = x * x;
                                return x * (27.0f + x2) / (27.0f + 9.0f * x2);
                            };
                            const auto& trig = FastTrigLUT::get();
                            constexpr int kMask = WavetableOscillator::kMaxKsDelay - 1;
                            const bool isSax = (inst == 0), isClar = (inst == 1), isTrumpet = (inst == 2);
                            const bool isFlute = (inst == 3), isShaku = (inst == 4), isViolin = (inst == 5);
                            const bool isHorn = (inst == 6), isPluck = (inst == 7);
                            const float bodyMix = isViolin ? 0.52f : (isPluck ? 0.44f : 0.36f);
                            const int   jetInt  = static_cast<int>(jetDelay);
                            const float jetFrac = jetDelay - static_cast<float>(jetInt);

                            auto stepWaveguide = [&]() noexcept -> float
                            {
                                const float xRaw    = boreBuf[(wIdx - boreInt) & kMask];
                                const float boreRet = apC * xRaw + apPrev - apC * apState;
                                apPrev  = xRaw;
                                apState = boreRet;

                                boreLp += lpA * (boreRet - boreLp);
                                const float refl = isClar ? (-boreLp) : boreLp;

                                rng = rng * 1664525u + 1013904223u;
                                const float wn = (static_cast<float>(rng >> 9) * (1.0f / 4194304.0f) - 1.0f) * vlNoiseNorm;
                                airLp   += airLpA   * (wn - airLp);
                                const float airHp = wn - airLp;
                                airLpHi += airHiLpA * (airHp - airLpHi);
                                const float breathNoise = airLpHi * (airAmt * (0.28f + 0.52f * onsetEnv) + (isShaku ? 0.12f : 0.025f));
                                const float growlMod = 1.0f + growlAmt * 0.42f * trig.sin01(growlPh);
                                const float pDrive   = breath * growlMod;

                                const float seedSin = trig.sin01(drvPh);
                                const float seedSaw = 2.0f * drvPh - 1.0f;

                                float boreIn = 0.0f;
                                float drvSat = 0.0f;
                                if (isPluck)
                                {
                                    boreIn = boreLp * pluckDecay;
                                    drvSat = boreIn;
                                }
                                else if (isSax || isClar)
                                {
                                    const float stiff = 0.55f + 0.95f * embouch;
                                    const float deltaP = pDrive * (1.15f + 0.75f * screamAmt) - refl;
                                    const float reedTable = padeTanh((deltaP * stiff + (isSax ? 0.18f : 0.0f)));
                                    drvSat = reedTable;
                                    const float fbGain = isClar ? 0.76f : 0.74f;
                                    const float seed = (isClar ? (seedSin * 0.24f) : ((seedSaw * 0.55f + seedSin * 0.45f) * 0.26f)) * pDrive;
                                    boreIn = padeTanh(refl * fbGain + reedTable * (0.36f + 0.26f * screamAmt) + seed + breathNoise * 0.38f);
                                }
                                else if (isTrumpet || isHorn)
                                {
                                    const float lipDrive = pDrive * (1.25f + 1.15f * screamAmt + 0.65f * embouch);
                                    float ph2 = drvPh + drvPh; if (ph2 >= 1.0f) ph2 -= 1.0f;
                                    float ph3 = drvPh * 3.0f; if (ph3 >= 2.0f) ph3 -= 2.0f; else if (ph3 >= 1.0f) ph3 -= 1.0f;
                                    const float harmonicFlare = seedSin
                                                              + (0.45f + 0.55f * embouch) * nyq2 * trig.sin01(ph2)
                                                              + (isTrumpet ? (0.32f * breath) : 0.10f) * nyq3 * trig.sin01(ph3);
                                    const float lipValve = padeTanh((harmonicFlare * 0.34f + refl * 0.76f) * (1.0f + 0.55f * lipDrive) + breathNoise * 0.22f);
                                    drvSat = lipValve;
                                    boreIn = lipValve * 0.88f;
                                }
                                else if (isFlute || isShaku)
                                {
                                    const float j0   = jetBuf[(wIdx - jetInt) & kMask];
                                    const float j1   = jetBuf[(wIdx - jetInt - 1) & kMask];
                                    const float jDel = j0 + jetFrac * (j1 - j0);
                                    const float jx   = juce::jlimit(-1.35f, 1.35f, jDel * (1.15f + 0.65f * screamAmt));
                                    const float jetNl = padeTanh(jx * jx * jx - jx);
                                    drvSat = jetNl;
                                    float ph2 = drvPh + drvPh; if (ph2 >= 1.0f) ph2 -= 1.0f;
                                    const float jetInput = pDrive * (0.52f * seedSin + 0.16f * nyq2 * trig.sin01(ph2) * embouch)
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
                                    drvSat = stickSlip;
                                    const float bowSaw = (seedSaw * 0.72f + seedSin * 0.28f) * pDrive * 0.26f;
                                    boreIn = padeTanh(refl * 0.79f + stickSlip * 0.36f + bowSaw + breathNoise * 0.24f);
                                }

                                const float boreDc = boreIn - dcX + dcR * dcY;
                                dcX = boreIn;
                                dcY = boreDc;

                                float radOut = boreDc;
                                if (isPluck)
                                {
                                    const int pickTap = std::max(2, static_cast<int>(boreDelay * (0.14f + 0.34f * embouch)));
                                    radOut = boreDc - 0.38f * embouch * boreBuf[(wIdx - pickTap) & kMask];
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

                                // 3-Point VL1 Physical Mixing: Variable Bore/String Tap +/- Sign (Manual pp.48-50!)
                                if (std::abs(varTapMix) > 0.005f)
                                {
                                    const float tapSig = boreBuf[(wIdx - varTapOff) & kMask];
                                    radOut = radOut * 0.86f + tapSig * varTapMix;
                                }

                                // VL1 Modifier #1: Harmonic Enhancer (Carrier x Reed/Flow Saturation, Manual pp.51-53!)
                                if (harmEnhOn)
                                {
                                    const float modSig = padeTanh(drvSat * 2.4f);
                                    const float enh = padeTanh(radOut * (1.0f + 1.65f * modSig) * 1.45f);
                                    radOut = radOut * 0.52f + enh * 0.56f;
                                }

                                boreBuf[wIdx & kMask] = juce::jlimit(-1.25f, 1.25f, boreDc);
                                wIdx = (wIdx + 1) & kMask;

                                drvPh   += driverInc; if (drvPh   >= 1.0f) drvPh   -= 1.0f;
                                growlPh += growlInc;  if (growlPh >= 1.0f) growlPh -= 1.0f;
                                onsetEnv *= onsetMul;
                                return radOut;
                            };

                            for (int i = 0; i < activeLen; ++i)
                            {
                                breath += dBreath;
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
                                ic1_1 = 2.0f * v1_1 - ic1_1; ic2_1 = 2.0f * v2_1 - ic2_1;

                                const float v3_2 = wgSmp - ic2_2;
                                const float v1_2 = a2_1 * ic1_2 + a2_2 * v3_2;
                                const float v2_2 = ic2_2 + a2_2 * ic1_2 + a2_3 * v3_2;
                                ic1_2 = 2.0f * v1_2 - ic1_2; ic2_2 = 2.0f * v2_2 - ic2_2;

                                float baseTone = wgSmp * (1.0f - 0.30f * bodyMix) + v1_1 * (bodyMix * 0.72f) + v1_2 * (bodyMix * 0.58f);
                                float stOff = (v1_1 - v1_2) * 0.14f;

                                // VL1 Modifier #4 (Impulse Expander: Metallic Cavity Diffusion) & #5 (Woody Box Resonator, pp.56-57!)
                                if (rsnMode == 1) // IMPULSE EXPANDER (Metallic Brass/Sax bell cavity diffusion!)
                                {
                                    const float a1 = 0.66f, a2 = -0.58f;
                                    const float y1 = a1 * baseTone + impPrev1 - a1 * impAp1;
                                    impPrev1 = baseTone; impAp1 = y1;
                                    const float y2 = a2 * y1 + impPrev2 - a2 * impAp2;
                                    impPrev2 = y1; impAp2 = y2;
                                    const float met = (y2 - baseTone) * 0.85f;
                                    baseTone = baseTone * 0.68f + y2 * 0.52f;
                                    stOff += met * 0.38f;
                                }
                                else if (rsnMode == 2) // WOODY MULTI-TAP RESONATOR (3 prime-spaced soundbox reflections!)
                                {
                                    const float r1 = boreBuf[(wIdx - woodTap1) & kMask];
                                    const float r2 = boreBuf[(wIdx - woodTap2) & kMask];
                                    const float r3 = boreBuf[(wIdx - woodTap3) & kMask];
                                    const float wL = (r1 * 0.58f - r2 * 0.42f + r3 * 0.32f);
                                    const float wR = (-r1 * 0.46f + r2 * 0.52f - r3 * 0.32f);
                                    woodLpL += woodLpA * (wL - woodLpL);
                                    woodLpR += woodLpA * (wR - woodLpR);
                                    baseTone = baseTone * 0.78f + 0.5f * (woodLpL + woodLpR) * 0.58f;
                                    stOff   += 0.5f * (woodLpL - woodLpR) * 0.52f;
                                }

                                const float drvGain = (1.0f + screamAmt * 0.35f) * 1.18f;
                                toFltL[i] = padeTanh((baseTone + stOff) * drvGain) * (lvl * 0.86f);
                                toFltR[i] = padeTanh((baseTone - stOff) * drvGain) * (lvl * 0.86f);
                                age += invSr;
                            }
                        }
                    };

                    float onsetEnv = std::exp(-v.laPcmAge / (isShaku ? 0.075f : 0.038f));
                    VirtuosoVL1Loop::run(activeLen, inst, halfRate, harmEnhOn, rsnMode, boreBuf, jetBuf,
                                         breathS, dBreath, embouch, growlAmt, airAmt, screamAmt,
                                         lpA, boreInt, apC, boreDelay, jetDelay, varTapOff, varTapMix, nyq2, nyq3, pluckDecay,
                                         a1_1, a1_2, a1_3, a2_1, a2_2, a2_3,
                                         dcR, bellR, airLpA, airHiLpA, woodLpA, vlNoiseNorm, growlInc, driverInc, onsetMul,
                                         woodTap1, woodTap2, woodTap3, invSr, lvl,
                                         v.vlWriteIdx, v.dx7Phase[0], v.dx7Phase[1], v.dx7Phase[2], v.dx7Phase[3],
                                         v.dx7Phase[4], v.dx7Phase[5], v.vlJetState, v.vlApPrev, v.vlApState, v.vlAirLpHi,
                                         v.ssm2044[0], v.ssm2044[1], v.ssm2044[2], v.ssm2044[3],
                                         v.vlPrevSample, v.vlCurrSample, v.vlStepPhase, v.laPcmAge, onsetEnv,
                                         v.laRingDcL, v.laRingDcR, v.laRingPrevL, v.laRingPrevR, v.dx7Fb1, v.dx7Fb2,
                                         v.rngState, toFltL, toFltR);

                    if (!(v.ssm2044[1] > -1e4f && v.ssm2044[1] < 1e4f)) { v.ssm2044 = { 0.0f, 0.0f, 0.0f, 0.0f }; }
                    if (!(v.dx7Phase[5] > -1e4f && v.dx7Phase[5] < 1e4f)) { v.dx7Phase[4] = v.dx7Phase[5] = v.dx7Phase[2] = v.vlJetState = v.vlApPrev = v.vlApState = 0.0f; }
                    if (!(v.laRingDcL > -1e4f && v.laRingDcL < 1e4f)) { v.laRingDcL = v.laRingDcR = v.laRingPrevL = v.laRingPrevR = v.dx7Fb1 = v.dx7Fb2 = 0.0f; }
                    v.smoothCtrlA = breathTarget;
                }
                if (anyBypass)
                {
                    std::fill(bypassL, bypassL + activeLen, 0.0f);
                    std::fill(bypassR, bypassR + activeLen, 0.0f);
                }
            }
            // === DEDICATED 1973 MOOG SYSTEM 55 MODULAR ENGINE (Model_Colossus55! Service Manual 993-042240-001) ===
            // Signal Chain: 921A Driver + 3x 921B PolyBLEP VCOs (Clamping Sync + VCO3 Audio-Rate FM) + 903A White/Pink Noise
            //            -> CP3/CP3A Discrete 4-Transistor Mixer (Asymmetrical Even-Order Clipping + Zero DC)
            //            -> 2x-OS ZDF 904A (24dB Ladder LPF + Range 1/2/3 [1.2/0.3/0.075uF] + AC-Coupled C8 Self-Oscillation!)
            //               + 904B (24dB HPF + 1N346 Diodes) + 904C Filter Coupler
            //            -> 902 VCA (LIN / EXP SW1 Mode + 911 EG1) -> Master 914 14-Section LC Fixed Filter Bank (LO + 12 BP + HI)!
            else if (s.synthModel == Model_Colossus55)
            {
                const int   wfMode    = juce::jlimit(0, 3, s.oscAWt);
                const float pw        = juce::jlimit(0.08f, 0.92f, 0.12f + 0.76f * juce::jlimit(0.0f, 1.0f, s.oscAWtPos + mod[ModDst_OscAWtPos]));
                const float clampAmt  = juce::jlimit(0.0f, 1.0f, s.oscAWarpAmt + mod[ModDst_OscAWarp]);
                const float det       = juce::jlimit(0.0f, 1.0f, s.oscADetune + mod[ModDst_OscADetune]) * 0.0085f;
                const float fmAmt     = juce::jlimit(0.0f, 1.0f, s.oscBWarpAmt + mod[ModDst_OscBWarp]);
                const float vco1Lvl   = s.oscAOn ? juce::jlimit(0.0f, 1.0f, s.oscALevel) : 0.0f;
                const float vco2Lvl   = s.oscBOn ? juce::jlimit(0.0f, 1.0f, s.oscBLevel) : 0.0f;
                const float vco3Lvl   = s.subOn  ? juce::jlimit(0.0f, 1.0f, s.subLevel)  : 0.0f;
                const float noiseLvl  = s.noiseOn ? juce::jlimit(0.0f, 0.85f, s.noiseLevel) : 0.0f;
                const bool  pinkNoise = (s.noiseType != 0); // 903A/923 Pink (-3dB/oct RC ladder) vs White!
                const float cp3Drive  = juce::jlimit(0.0f, 1.0f, s.fltDrive + mod[ModDst_FltDrive] * 0.4f);
                const float outLvl    = 1.08f; // Calibrated 902 VCA output headroom (allows pure 904A self-osc when VCO1=0!)

                const float invSr     = 1.0f / sr;
                const float f0        = juce::jlimit(20.0f, 0.40f * sr, baseFreq * v.cachedPitchModA);
                const float vco2SemiR = (s.oscBSemi == 0) ? 1.0f : std::pow(2.0f, static_cast<float>(s.oscBSemi) / 12.0f);
                const float vco3OctR  = std::pow(2.0f, static_cast<float>(juce::jlimit(-2, 1, s.subOct)));

                const float f1        = f0 * (1.0f - det * 0.35f);
                const float f2        = f0 * vco2SemiR * (1.0f + det * 0.65f);
                const float f3        = f0 * vco3OctR * (1.0f - det * 0.25f);
                const float syncRatio = 1.0f + clampAmt * 2.35f;
                const float fSync     = f1 * syncRatio;

                // Live 960 Sequential Controller Row-B Filter CV modulation when 960 Sequencer is running!
                const int seq960Step = arpEngine.getCurrentPlayStep();
                static constexpr float kSeq960RowB[8] = { 1.36f, 0.80f, 1.14f, 0.68f, 1.46f, 0.76f, 1.24f, 0.90f };
                const float seq960Cv = (seq960Step >= 0) ? kSeq960RowB[seq960Step & 7] : 1.0f;

                // 904A 24dB Ladder LPF: Schematic Fig. 11 Frequency Range Switch S1 (1=1.2uF -2oct, 0=0.3uF nom, 2=0.075uF +2oct!)
                const int   range904A    = s.oscAWarpMode;
                const float rangeMul904A = (range904A == 1) ? 0.25f : ((range904A == 2) ? 4.0f : 1.0f);
                const int   couplerMode  = s.fltMode & 3; // 0=904A LP, 1=904C Series BP, 2=904C Parallel Notch, 3=904B HP
                const float cut904A      = juce::jlimit(24.0f, 19200.0f, s.fltCutoff * rangeMul904A * v.keytrackRatio * v.cachedCutoffModRatio * seq960Cv);
                const float cut904B      = juce::jlimit(24.0f, 14000.0f, s.flt2Cutoff * v.cachedCutoff2ModRatio);
                const float res904A      = juce::jlimit(0.0f, 0.98f, s.fltRes + mod[ModDst_FltRes] * 0.45f);
                // True 904A Q22/Q23 Regeneration Curve (self-oscillation threshold @ REGEN 7.5..8.0 per Service Manual Step 10!)
                const float kRes         = res904A * (0.38f + 0.62f * res904A) * 6.45f;
                const float bassComp     = 1.0f + std::min(3.8f, kRes) * (0.24f + 0.28f * s.fltFat);

                const float gABaseTarget = std::tan(3.14159265f * std::min(cut904A, 0.42f * sr) / (2.0f * sr));
                float gABase = (v.smoothCtrlA < 0.0f) ? gABaseTarget : v.smoothCtrlA;
                const float dGABase = (gABaseTarget - gABase) / static_cast<float>(std::max(1, activeLen));
                const float gB     = std::tan(3.14159265f * std::min(cut904B, 0.42f * sr) / (2.0f * sr));
                const float gbNorm = gB / (1.0f + gB);

                const float dcR          = std::exp(-6.2831853f * 18.0f * invSr);
                const float cHpA         = 1.0f - std::exp(-6.2831853f * 16.0f * (0.5f * invSr)); // 904A C8 2.5uF AC-coupled regen loop!
                const float fmPitchScale = fmAmt * (0.34f / (1.0f + f1 / (0.18f * sr)));
                const float noiseNorm    = std::sqrt(sr * (1.0f / 48000.0f));
                const float noiseLpA     = 1.0f - std::exp(-6.2831853f * 8200.0f * invSr);
                const float pinkA1       = 1.0f - std::exp(-6.2831853f * 320.0f * invSr);
                const float pinkA2       = 1.0f - std::exp(-6.2831853f * 1650.0f * invSr);

                // Subtle stereo voice-card spread in Polyphonic Modular mode (dead-center punch in Mono!)
                const float panOff = (s.polyMode == 0) ? (v.vintagePitchSeed * 0.24f) : 0.0f;
                const float gPanL  = std::cos((0.5f + panOff) * 1.5707963f) * 1.41421356f;
                const float gPanR  = std::sin((0.5f + panOff) * 1.5707963f) * 1.41421356f;

                struct Colossus55Loop
                {
#if defined(_MSC_VER)
                    __declspec(noinline)
#else
                    __attribute__((noinline))
#endif
                    static void run(int activeLen, int wfMode, int couplerMode, bool pinkNoise,
                                    float pw, float clampAmt, float syncRatio, float fmAmt, float fmPitchScale,
                                    float vco1Lvl, float vco2Lvl, float vco3Lvl, float noiseLvl, float cp3Drive,
                                    float f1, float f2, float f3, float fSync, float invSr,
                                    float gABase, float dGABase, float gbNorm, float res904A, float kRes, float bassComp,
                                    float dcR, float cHpA, float noiseNorm, float noiseLpA, float pinkA1, float pinkA2,
                                    float outLvl, float gPanL, float gPanR,
                                    float& ph1, float& ph2, float& ph3, float& phSync,
                                    float& cp3X, float& cp3Y, float& nLp, float& fbHp, float& pink1, float& pink2,
                                    float& s0, float& s1, float& s2, float& s3,
                                    float& h0, float& h1, float& h2, float& h3,
                                    float& prevIn, uint32_t& rng, float* toFltL, float* toFltR) noexcept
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
                        const auto& trig = FastTrigLUT::get();
                        const float cp3G = 1.0f + cp3Drive * 3.8f;
                        const float cp3InvNorm = 1.0f / (1.0f + cp3Drive * 1.15f);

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
                                o1 = (sq - (2.0f * pw - 1.0f)) * 1.12f; // 921B Rectangle runs hotter than Saw/Tri per Service Manual p.31!
                            }
                            else
                                o1 = 1.0f - 4.0f * std::abs(ph1 - 0.5f);

                            if (clampAmt > 0.01f)
                            {
                                const float dPS = juce::jlimit(1e-5f, 0.44f, fSync * invSr);
                                const float win = trig.sin01(ph1 * 0.5f);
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
                                o2 = (sq - (2.0f * pw - 1.0f)) * 1.10f;
                            }
                            else if (wfMode == 2)
                                o2 = 1.0f - 4.0f * std::abs(ph2 - 0.5f);
                            else
                                o2 = trig.sin01(ph2);

                            // 903A / 923 Random Signal Source (White Noise or -3dB/oct RC-Ladder Pink Noise!)
                            float nSig = 0.0f;
                            if (noiseLvl > 0.002f)
                            {
                                rng = rng * 1664525u + 1013904223u;
                                const float wn = (static_cast<float>(rng >> 9) * (1.0f / 4194304.0f) - 1.0f) * noiseNorm;
                                nLp += noiseLpA * (wn - nLp);
                                if (pinkNoise)
                                {
                                    pink1 += pinkA1 * (wn - pink1);
                                    pink2 += pinkA2 * (wn - pink2);
                                    nSig = (0.58f * pink1 + 0.85f * pink2 + 0.22f * nLp) * (noiseLvl * 0.62f);
                                }
                                else
                                {
                                    nSig = nLp * (noiseLvl * 0.55f);
                                }
                            }

                            // CP3/CP3A Discrete 4-Transistor Mixer (Fig. 2: Asymmetrical 2N3392/2N4058 Clipping + Zero-DC Cap!)
                            const float rawMix = o1 * (vco1Lvl * 0.68f) + o2 * (vco2Lvl * 0.52f) + o3 * (vco3Lvl * 0.50f) + nSig;
                            const float cp3Pre = rawMix * cp3G;
                            const float cp3Sat = ((cp3Pre >= 0.0f)
                                ? padeTanh((cp3Pre + 0.22f * cp3Drive * cp3Pre * cp3Pre) * 1.06f)
                                : padeTanh(cp3Pre * 0.94f)) * cp3InvNorm;
                            const float cp3Dc = cp3Sat - cp3X + dcR * cp3Y;
                            cp3X = cp3Sat;
                            cp3Y = cp3Dc;

                            // 2x-Oversampled ZDF 904A (24dB Ladder LPF + C8 AC-Coupled Self-Osc) + 904B (1N346 Diodes) + 904C Coupler!
                            gABase += dGABase;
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
                                    fbHp += cHpA * (s3 - fbHp);
                                    const float fb = padeTanh((s3 - fbHp) * 1.04f);
                                    float selfSeed = 0.0f;
                                    if (res904A > 0.72f)
                                    {
                                        rng = rng * 1664525u + 1013904223u;
                                        selfSeed = (static_cast<float>(rng >> 9) * (1.0f / 4194304.0f) - 1.0f) * 4.5e-4f;
                                    }
                                    const float u  = padeTanh(((x + selfSeed) * bassComp - kRes * fb) * 0.96f);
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
                                    yHp = padeTanh(p3 * 1.06f); // 904B back-to-back 1N346 diode clippers (Fig. 12 D1/D2)!
                                }

                                if (couplerMode == 0)      yOut += 0.5f * yLp;
                                else if (couplerMode == 1) yOut += 0.5f * (yHp * 1.18f);
                                else if (couplerMode == 2) yOut += 0.5f * (0.82f * (yLp + yHp));
                                else                       yOut += 0.5f * yHp;
                            }

                            const float voiceSmp = padeTanh(yOut * 1.10f) * outLvl;
                            toFltL[i] = voiceSmp * gPanL;
                            toFltR[i] = voiceSmp * gPanR;

                            ph1 += dP1;
                            if (ph1 >= 1.0f)
                            {
                                ph1 -= 1.0f;
                                if (clampAmt > 0.01f)
                                {
                                    phSync = ph1 * syncRatio;
                                    while (phSync >= 1.0f) phSync -= 1.0f;
                                }
                            }
                            ph2 += dP2; if (ph2 >= 1.0f) ph2 -= 1.0f;
                            ph3 += dP3; if (ph3 >= 1.0f) ph3 -= 1.0f;
                        }
                    }
                };

                float ph1    = v.dx7Phase[0], ph2 = v.dx7Phase[1], ph3 = v.dx7Phase[2], phSync = v.dx7Phase[3];
                float cp3X   = v.dx7Phase[4], cp3Y = v.dx7Phase[5];
                float nLp    = v.laRingDcL, fbHp = v.laRingDcR;
                float p1     = v.laRingPrevL, p2 = v.laRingPrevR;
                float s0 = v.ssm2044[0], s1 = v.ssm2044[1], s2 = v.ssm2044[2], s3 = v.ssm2044[3];
                float h0 = v.ssm2044R[0], h1 = v.ssm2044R[1], h2 = v.ssm2044R[2], h3 = v.ssm2044R[3];
                float prevIn = v.ssmPrevIn;

                Colossus55Loop::run(activeLen, wfMode, couplerMode, pinkNoise,
                                    pw, clampAmt, syncRatio, fmAmt, fmPitchScale,
                                    vco1Lvl, vco2Lvl, vco3Lvl, noiseLvl, cp3Drive,
                                    f1, f2, f3, fSync, invSr,
                                    gABase, dGABase, gbNorm, res904A, kRes, bassComp,
                                    dcR, cHpA, noiseNorm, noiseLpA, pinkA1, pinkA2,
                                    outLvl, gPanL, gPanR,
                                    ph1, ph2, ph3, phSync, cp3X, cp3Y, nLp, fbHp, p1, p2,
                                    s0, s1, s2, s3, h0, h1, h2, h3, prevIn, v.rngState, toFltL, toFltR);

                if (!(s3 > -1e4f && s3 < 1e4f)) { s0 = s1 = s2 = s3 = prevIn = fbHp = 0.0f; }
                if (!(h3 > -1e4f && h3 < 1e4f)) { h0 = h1 = h2 = h3 = 0.0f; }
                if (!(cp3Y > -1e4f && cp3Y < 1e4f)) { cp3X = cp3Y = nLp = p1 = p2 = 0.0f; }
                v.dx7Phase[0] = ph1; v.dx7Phase[1] = ph2; v.dx7Phase[2] = ph3;
                v.dx7Phase[3] = phSync; v.dx7Phase[4] = cp3X; v.dx7Phase[5] = cp3Y;
                v.laRingDcL   = nLp; v.laRingDcR = fbHp;
                v.laRingPrevL = p1;  v.laRingPrevR = p2;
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
            // === DEDICATED 1982 PPG WAVE 2.2 HYBRID DIGITAL WAVETABLE + ANALOG SSM2044 ENGINE (Model_Cobalt22! Owner's Manual pp. 2..17) ===
            // Dual 8-Bit 128-Word 64-Wave Oscillators (WT 00..07 + UW Upper Waves + Waves 60..63 Tri/Pls/Sqr/Saw, KW Key-to-Wave,
            // SW 0..3 Sub-Osc / ENV3 Wave & Pitch Bite, TW/TF Aftertouch) -> 8-Bit PPG DAC -> True Stereo 2x-OS SSM2044 Self-Osc LPF!
            else if (s.synthModel == Model_Cobalt22)
            {
                const bool  uwOn        = s.subDirect; // Manual p.14: UW = 1 selects UPPER WAVES super-wavetable!
                const int   wtIdx       = uwOn ? 8 : juce::jlimit(0, 7, s.oscAWt);
                const int   swMode      = s.flt2Mode & 3; // Manual p.14/17: SW 0=Parallel, 1=Fixed, 2=ENV3->SubWave, 3=ENV3->PitchBite!
                const bool  kwOn        = s.flt2Parallel; // Manual p.14: KW Keyboard-to-Wave tracking (1 wave/semitone)!
                const float wavesEnvAmt = juce::jlimit(0.0f, 1.0f, s.oscAWarpAmt + mod[ModDst_OscAWarp]);
                const float lfoWtAmt    = juce::jlimit(0.0f, 1.0f, s.oscABlend);
                const float gritAmt     = juce::jlimit(0.0f, 1.0f, s.oscBWarpAmt + mod[ModDst_OscBWarp]);
                const float det         = juce::jlimit(0.0f, 1.0f, s.oscADetune + mod[ModDst_OscADetune]) * 0.0082f;
                const float oscALvl     = s.oscAOn ? juce::jlimit(0.0f, 1.0f, s.oscALevel) : 0.0f;
                const float oscBLvl     = s.oscBOn ? juce::jlimit(0.0f, 1.0f, s.oscBLevel) : 0.0f;
                const float subLvl      = s.subOn  ? juce::jlimit(0.0f, 0.85f, s.subLevel) : 0.0f;
                const float ssmDrive    = juce::jlimit(0.0f, 1.0f, s.fltDrive + mod[ModDst_FltDrive] * 0.35f);
                const float outLvl      = 1.11f; // Calibrated SSM2044 output stage (decoupled from oscALvl for pure self-osc!)
                const float touch       = std::max(aftertouch, v.mpePressureSmooth); // Manual p.15: TW/TF Touch-Sensor!

                const float invSr       = 1.0f / sr;
                const float f0          = juce::jlimit(22.0f, 0.40f * sr, baseFreq * v.cachedPitchModA);
                const float oscBSemiR   = (s.oscBSemi == 0) ? 1.0f : std::pow(2.0f, static_cast<float>(s.oscBSemi) / 12.0f);
                // Manual p.17: SW=3 engages ENV 3 pitch-attack bite ("out-of-tune" brass/bell transient on Sub-Oscillator B!)
                const float env3PitchR  = (swMode == 3) ? std::pow(2.0f, envVal[2] * 0.16f) : 1.0f;
                const float fA          = f0 * (1.0f - det * 0.42f);
                const float fB          = f0 * oscBSemiR * env3PitchR * (1.0f + det * 0.58f);
                const float fSub        = f0 * 0.5f;

                const auto& rom  = Cobalt22StaticRom::get();
                const auto& trig = FastTrigLUT::get();
                const int mipA = Cobalt22StaticRom::pickMip(fA, sr);
                const int mipB = Cobalt22StaticRom::pickMip(fB, sr);

                // Live PPG Wavetable Position Sweep (Base + Waves Env [ENV2] + LFO1 + KW Key-to-Wave + TW Touch + Velocity + ModWheel!)
                // Manual p.11: When WAVES ENV = 0, WT POS directly indexes exact wave 00..63 without velocity shift!
                const float ppgLfoVal = trig.sin01(v.dx7Phase[4]);
                const float kwShift   = kwOn ? (static_cast<float>(v.midiNote - 60) * -0.015625f) : 0.0f; // 1 wave per key (Manual p.14!)
                const float velWtAmt  = std::min(1.0f, wavesEnvAmt * 3.0f);
                const float wtPosTarget = juce::jlimit(0.0f, 1.0f,
                    s.oscAWtPos + mod[ModDst_OscAWtPos]
                    + kwShift
                    + (envVal[1] - 0.12f) * wavesEnvAmt * 0.82f
                    + ppgLfoVal * lfoWtAmt * 0.34f
                    + touch * 0.34f
                    + (v.velocity - 0.5f) * 0.22f * velWtAmt
                    + modWheelSmooth * 0.28f);

                // Sub-Oscillator B Wave Position per Manual p.14 SW Mode (0=Parallel, 1=Fixed, 2=ENV3 Wave Scan, 3=Parallel+ENV3 Pitch)
                float wtPosB = 0.0f;
                if (swMode == 1)      wtPosB = juce::jlimit(0.0f, 1.0f, s.oscAWtPos + kwShift);
                else if (swMode == 2) wtPosB = juce::jlimit(0.0f, 1.0f, s.oscAWtPos + kwShift + envVal[2] * 0.82f);
                else                  wtPosB = juce::jlimit(0.0f, 1.0f, wtPosTarget * 0.88f + 0.08f);

                // Authentic 1982 PPG Wave 2.2 Analog SSM2044 24dB/oct 4-Pole Lowpass Filter (Manual p.11 Self-Oscillation + TF Touch!)
                const float touchCutR = (touch > 0.005f) ? std::pow(2.0f, touch * 1.45f) : 1.0f;
                const float cutHz     = juce::jlimit(28.0f, 17800.0f, s.fltCutoff * v.keytrackRatio * v.cachedCutoffModRatio * touchCutR);
                const float res       = juce::jlimit(0.0f, 0.98f, s.fltRes + mod[ModDst_FltRes] * 0.45f);
                const float kRes      = res * (0.38f + 0.62f * res) * 6.12f; // Pure SSM2044 sine self-osc at max Emphasis!
                const float bassComp  = 1.0f + std::min(3.8f, kRes) * (0.24f + 0.28f * s.fltFat);
                const float g         = std::tan(3.14159265f * std::min(cutHz, 0.42f * sr) / (2.0f * sr));
                const float gNormTarget = g / (1.0f + g);
                const float invLen    = 1.0f / static_cast<float>(std::max(1, activeLen));
                float gNorm = (v.smoothCtrlA < 0.0f) ? gNormTarget : v.smoothCtrlA;
                float wtPos = (v.smoothCtrlB < 0.0f) ? wtPosTarget : v.smoothCtrlB;
                const float dGNorm = (gNormTarget - gNorm) * invLen;
                const float dWtPos = (wtPosTarget - wtPos) * invLen;

                // Sample-rate invariant 8-bit DAC staircase quantization depth (true 1982 PPG glassy digital sparkle!)
                const float qSteps    = 160.0f - gritAmt * 116.0f;
                const float invQSteps = 1.0f / qSteps;
                const float qBlend    = gritAmt * 0.56f;
                const float dLfo      = juce::jlimit(0.05f, 14.0f, s.lfoRate[0]) * invSr;
                const float ssmG      = 1.0f + ssmDrive * 1.45f;
                const float ssmInvG   = 1.0f / (1.0f + ssmDrive * 0.72f);
                const float cHpSsm    = 1.0f - std::exp(-6.2831853f * 16.0f * (0.5f * invSr)); // AC-coupled SSM2044 regen cap!

                const float dPA   = juce::jlimit(1e-5f, 0.44f, fA * invSr);
                const float dPAb  = juce::jlimit(1e-5f, 0.44f, fA * (1.0f + det * 0.72f) * invSr);
                const float dPB   = juce::jlimit(1e-5f, 0.44f, fB * invSr);
                const float dPSub = juce::jlimit(1e-5f, 0.44f, fSub * invSr);

                struct Cobalt22Loop
                {
#if defined(_MSC_VER)
                    __declspec(noinline)
#else
                    __attribute__((noinline))
#endif
                    static void run(int activeLen, int wtIdx, int mipA, int mipB, bool swFollowsA,
                                    const Cobalt22StaticRom& rom, float wtPos, float dWtPos, float wtPosB, float gritAmt,
                                    float oscAGain, float oscBLvl, float subLvl,
                                    float qSteps, float invQSteps, float qBlend,
                                    float gNorm, float dGNorm, float res, float kRes, float bassComp,
                                    float ssmG, float ssmInvG, float cHpSsm, float outLvl,
                                    float dPA, float dPAb, float dPB, float dPSub, float dLfo,
                                    float& phA, float& phAb, float& phB, float& phSub, float& lfoPh,
                                    float& s0L, float& s1L, float& s2L, float& s3L,
                                    float& s0R, float& s1R, float& s2R, float& s3R,
                                    float& prevInL, float& prevInR, float& fbHpL, float& fbHpR,
                                    uint32_t& rng, float* toFltL, float* toFltR) noexcept
                    {
                        auto padeTanh = [](float x) noexcept -> float
                        {
                            x = juce::jlimit(-2.85f, 2.85f, x);
                            const float x2 = x * x;
                            return x * (27.0f + x2) / (27.0f + 9.0f * x2);
                        };
                        const auto& trig = FastTrigLUT::get();
                        const float outScale = ssmInvG * outLvl;

                        for (int i = 0; i < activeLen; ++i)
                        {
                            gNorm += dGNorm;
                            wtPos += dWtPos;
                            const float wA1 = (oscAGain > 0.002f) ? rom.sampleMorph(wtIdx, mipA, wtPos, phA, gritAmt) : 0.0f;
                            const float wA2 = (oscAGain > 0.002f) ? rom.sampleMorph(wtIdx, mipA, wtPos, phAb, gritAmt) : 0.0f;
                            const float pB  = swFollowsA ? juce::jlimit(0.0f, 1.0f, wtPos * 0.88f + 0.08f) : wtPosB;
                            const float wB  = (oscBLvl > 0.004f)
                                ? rom.sampleMorph(wtIdx, mipB, pB, phB, gritAmt) * oscBLvl
                                : 0.0f;
                            const float subS = (subLvl > 0.004f) ? (trig.sin01(phSub) * subLvl * 0.55f) : 0.0f;

                            float rawL = (wA1 * 0.66f + wA2 * 0.34f) * oscAGain + wB * 0.46f + subS;
                            float rawR = (wA2 * 0.66f + wA1 * 0.34f) * oscAGain + wB * 0.46f + subS;

                            // Authentic PPG 8-Bit Digital Quantization Sparkle (zero-libm symmetric staircase before analog SSM2044!)
                            if (qBlend > 0.005f)
                            {
                                const float sL = rawL * qSteps;
                                const float sR = rawR * qSteps;
                                const float qL = static_cast<float>(static_cast<int>(sL + (sL >= 0.0f ? 0.5f : -0.5f))) * invQSteps;
                                const float qR = static_cast<float>(static_cast<int>(sR + (sR >= 0.0f ? 0.5f : -0.5f))) * invQSteps;
                                rawL += qBlend * (qL - rawL);
                                rawR += qBlend * (qR - rawR);
                            }

                            // 2x-Oversampled True Stereo Analog SSM2044 24dB/oct Lowpass Filter (with pure AC-coupled self-osc!)
                            const float xOsL[2] = { 0.5f * (prevInL + rawL), rawL };
                            const float xOsR[2] = { 0.5f * (prevInR + rawR), rawR };
                            prevInL = rawL;
                            prevInR = rawR;
                            float yL = 0.0f, yR = 0.0f;
                            for (int os = 0; os < 2; ++os)
                            {
                                float seedL = 0.0f, seedR = 0.0f;
                                if (res > 0.72f)
                                {
                                    rng = rng * 1664525u + 1013904223u;
                                    seedL = (static_cast<float>(rng >> 9) * (1.0f / 4194304.0f) - 1.0f) * 3.5e-3f;
                                    rng = rng * 1664525u + 1013904223u;
                                    seedR = (static_cast<float>(rng >> 9) * (1.0f / 4194304.0f) - 1.0f) * 3.5e-3f;
                                }
                                fbHpL += cHpSsm * (s3L - fbHpL);
                                const float fbL = 1.85f * padeTanh((s3L - fbHpL) * 0.56f);
                                const float uL  = 2.15f * padeTanh(((xOsL[os] + seedL) * ssmG * bassComp - kRes * fbL) * 0.47f);
                                const float v0L = (uL  - s0L) * gNorm; const float t0L = v0L + s0L; s0L = t0L + v0L;
                                const float v1L = (t0L - s1L) * gNorm; const float t1L = v1L + s1L; s1L = t1L + v1L;
                                const float v2L = (t1L - s2L) * gNorm; const float t2L = v2L + s2L; s2L = t2L + v2L;
                                const float v3L = (t2L - s3L) * gNorm; const float t3L = v3L + s3L; s3L = t3L + v3L;
                                yL += 0.5f * t3L;

                                fbHpR += cHpSsm * (s3R - fbHpR);
                                const float fbR = 1.85f * padeTanh((s3R - fbHpR) * 0.56f);
                                const float uR  = 2.15f * padeTanh(((xOsR[os] + seedR) * ssmG * bassComp - kRes * fbR) * 0.47f);
                                const float v0R = (uR  - s0R) * gNorm; const float t0R = v0R + s0R; s0R = t0R + v0R;
                                const float v1R = (t0R - s1R) * gNorm; const float t1R = v1R + s1R; s1R = t1R + v1R;
                                const float v2R = (t1R - s2R) * gNorm; const float t2R = v2R + s2R; s2R = t2R + v2R;
                                const float v3R = (t2R - s3R) * gNorm; const float t3R = v3R + s3R; s3R = t3R + v3R;
                                yR += 0.5f * t3R;
                            }

                            toFltL[i] = padeTanh(yL) * outScale;
                            toFltR[i] = padeTanh(yR) * outScale;

                            phA   += dPA;   if (phA   >= 1.0f) phA   -= 1.0f;
                            phAb  += dPAb;  if (phAb  >= 1.0f) phAb  -= 1.0f;
                            phB   += dPB;   if (phB   >= 1.0f) phB   -= 1.0f;
                            phSub += dPSub; if (phSub >= 1.0f) phSub -= 1.0f;
                            lfoPh += dLfo;  if (lfoPh >= 1.0f) lfoPh -= 1.0f;
                        }
                    }
                };

                float phA   = v.dx7Phase[0], phAb = v.dx7Phase[1], phB = v.dx7Phase[2], phSub = v.dx7Phase[3], lfoPh = v.dx7Phase[4];
                float s0L = v.ssm2044[0],  s1L = v.ssm2044[1],  s2L = v.ssm2044[2],  s3L = v.ssm2044[3];
                float s0R = v.ssm2044R[0], s1R = v.ssm2044R[1], s2R = v.ssm2044R[2], s3R = v.ssm2044R[3];
                float prevInL = v.ssmPrevIn, prevInR = v.ssmPrevInR;
                float fbHpL = v.laRingDcL, fbHpR = v.laRingDcR;
                // Authentic SSM2044 analog CV-gate onset impulse so self-oscillation blooms rapidly on keypress (Manual p.11!)
                if (res > 0.76f && std::abs(s0L) < 1e-4f && std::abs(s3L) < 1e-4f) { s0L = 0.045f; s0R = 0.045f; }
                const bool swFollowsA = (swMode == 0 || swMode == 3);
                const float oscAGain  = oscALvl * 0.82f; // At default 0.88: 0.7216 (exact parity with legacy 0.72!)

                Cobalt22Loop::run(activeLen, wtIdx, mipA, mipB, swFollowsA, rom, wtPos, dWtPos, wtPosB, gritAmt,
                                  oscAGain, oscBLvl, subLvl, qSteps, invQSteps, qBlend,
                                  gNorm, dGNorm, res, kRes, bassComp, ssmG, ssmInvG, cHpSsm, outLvl,
                                  dPA, dPAb, dPB, dPSub, dLfo,
                                  phA, phAb, phB, phSub, lfoPh,
                                  s0L, s1L, s2L, s3L, s0R, s1R, s2R, s3R,
                                  prevInL, prevInR, fbHpL, fbHpR, v.rngState, toFltL, toFltR);

                if (!(s3L > -1e4f && s3L < 1e4f)) { s0L = s1L = s2L = s3L = prevInL = fbHpL = 0.0f; }
                if (!(s3R > -1e4f && s3R < 1e4f)) { s0R = s1R = s2R = s3R = prevInR = fbHpR = 0.0f; }
                v.dx7Phase[0] = phA; v.dx7Phase[1] = phAb; v.dx7Phase[2] = phB;
                v.dx7Phase[3] = phSub; v.dx7Phase[4] = lfoPh;
                v.ssm2044[0]  = s0L; v.ssm2044[1]  = s1L; v.ssm2044[2]  = s2L; v.ssm2044[3]  = s3L;
                v.ssm2044R[0] = s0R; v.ssm2044R[1] = s1R; v.ssm2044R[2] = s2R; v.ssm2044R[3] = s3R;
                v.ssmPrevIn   = prevInL; v.ssmPrevInR = prevInR;
                v.laRingDcL   = fbHpL;   v.laRingDcR  = fbHpR;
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
            // True 33-Wave Dual-Wave Cycle Alternation (ALT on ALL Lines), 4-Mode Dual Line (1, 1+1', 1+2', 2), Detune Sign (+/-),
            // Ring Mod, Clocked Digital LFSR Noise Mod, DCW/DCO/DCA Envelopes, Key Follow, 4-Wave Vibrato + Real Vibrato Delay,
            // 2x-OS Zero-Libm Evaluation & 12/14-Bit uPD933 Resistor-Ladder DAC + 4051 Mux Output Smoothing!
            else if (s.synthModel == Model_PhaseZ1)
            {
                const int   wave1     = juce::jlimit(0, 7, s.oscAWt);
                const int   wave2     = juce::jlimit(0, 7, s.oscBWt);
                const int   lineMode  = juce::jlimit(0, 3, s.fltMode); // 0=LINE 1, 1=LINE 1+1', 2=LINE 1+2', 3=LINE 2
                const bool  ringOn    = s.flt2On;
                const bool  noiseOn   = s.noiseOn && (s.noiseLevel > 0.01f);
                const bool  altWaveOn = s.subDirect;    // True CZ-101 33-Wave First+Second Cycle Alternation across ALL Lines!
                const bool  detNeg    = s.flt2Parallel; // True CZ-101 DETUNE Sign (0 = + sharp, 1 = - flat)!
                const float vibDelayS = juce::jlimit(0.0f, 1.0f, s.fltFat) * 1.25f; // True CZ-101 VIBRATO DELAY (0..1.25s)!
                const float noiseAmt  = noiseOn ? juce::jlimit(0.0f, 1.0f, s.noiseLevel) : 0.0f;
                const float dcwEnvAmt = juce::jlimit(0.0f, 1.0f, s.oscAWarpAmt + mod[ModDst_OscAWarp]);
                const float dcoEnvAmt = juce::jlimit(0.0f, 1.0f, s.oscABlend);
                const float detCents  = juce::jlimit(0.0f, 1.0f, s.oscADetune + mod[ModDst_OscADetune]) * 32.0f * (detNeg ? -1.0f : 1.0f);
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
                // Authentic CZ-101 Vibrato Delay Gate & Ramp (0.0 during delaySec, smooth 180ms ramp-in after!)
                const float noteAgeSec = v.vlJetState;
                v.vlJetState = std::min(10.0f, noteAgeSec + static_cast<float>(activeLen) * invSr);
                const float vibDelayGain = (vibDelayS <= 0.005f)
                    ? 1.0f
                    : juce::jlimit(0.0f, 1.0f, (noteAgeSec - vibDelayS) * (1.0f / 0.18f));
                const float vibDepth = juce::jlimit(0.0f, 1.0f, (std::abs(s.modAmt[0]) * vibDelayGain) + modWheelSmooth * 0.22f);
                const float dVib     = juce::jlimit(0.1f, 16.0f, s.lfoRate[0]) * invSr;
                const int   vibShape = juce::jlimit(0, 3, s.lfoShape[0]);
                const float dcoPitchMul = (dcoEnvAmt > 0.005f) ? std::pow(2.0f, (envVal[2] * dcoEnvAmt * 0.85f)) : 1.0f;

                const float fBase    = juce::jlimit(22.0f, 0.40f * sr, baseFreq * v.cachedPitchModA * dcoPitchMul);
                const float detRatio = std::pow(2.0f, detCents / 1200.0f);
                const float l2SemiR  = (s.oscBSemi == 0) ? 1.0f : std::pow(2.0f, static_cast<float>(s.oscBSemi) / 12.0f);
                const float fLine1   = fBase;
                const float fLine2   = juce::jlimit(22.0f, 0.42f * sr,
                    (lineMode == 1) ? (fBase * detRatio) : (fBase * l2SemiR * detRatio));

                const bool useAltWave1 = (altWaveOn && (wave2 != wave1))
                                      || (lineMode == 0 && s.oscBOn && (wave2 != wave1) && line2Lvl > 0.35f);

                const float dcAlpha   = std::exp(-6.2831853f * 20.0f * invSr);
                const float muxLpA    = 1.0f - std::exp(-6.2831853f * (16000.0f - dacSheen * 10400.0f) * invSr); // 4051 Mux analog smoothing!
                const float dNoiseClk = std::min(0.49f, 26000.0f * invSr);
                const float qLevels   = 1200.0f - dacSheen * 1120.0f;
                const float invQ      = 1.0f / qLevels;
                const float qMix      = dacSheen * 0.68f;

                struct PhaseZ1Loop
                {
#if defined(_MSC_VER)
                    __declspec(noinline)
#else
                    __attribute__((noinline))
#endif
                    static void run(int activeLen, int wave1, int wave2, int lineMode, int vibShape,
                                    bool ringOn, bool noiseOn, bool useAltWave1,
                                    float noiseAmt, float line2Lvl, float dacSheen, float qLevels, float invQ, float qMix,
                                    float dcw1, float dDcw1, float dcw2, float dDcw2,
                                    float vibDepth, float dVib, float fLine1, float fLine2, float invSr,
                                    float dcAlpha, float muxLpA, float dNoiseClk, float lvl,
                                    float& ph1, float& ph2, float& vibPh, float& cyc1, float& nClk, float& nHold,
                                    float& prevL, float& prevR, float& dcL, float& dcR, float& lpL, float& lpR,
                                    uint32_t& rng, float* toFltL, float* toFltR) noexcept
                    {
                        const auto& trig = FastTrigLUT::get();
                        auto cos01 = [&](float x) noexcept -> float
                        {
                            x += 0.25f;
                            x -= static_cast<float>(static_cast<int>(x));
                            return trig.sin01(x);
                        };
                        auto evalCzWave = [&](int waveIdx, float phi, float dcw, float freqHz) noexcept -> float
                        {
                            const float wMin = juce::jlimit(0.016f, 0.46f, freqHz / 16800.0f);
                            const float d    = juce::jlimit(0.0f, 0.995f, dcw);

                            switch (waveIdx)
                            {
                                case 0: // 1: SAWTOOTH
                                {
                                    const float w = std::max(wMin, 0.5f - 0.484f * d);
                                    const float p = (phi < w)
                                        ? (0.5f * phi / w)
                                        : (0.5f + 0.5f * (phi - w) / (1.0f - w));
                                    return -cos01(p);
                                }
                                case 1: // 2: SQUARE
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
                                case 2: // 3: PULSE (DC-compensated)
                                {
                                    const float dw = std::max(wMin * 2.0f, 1.0f - 0.94f * d);
                                    const float p  = (phi < dw) ? (phi / dw) : 1.0f;
                                    return cos01(p) - (1.0f - dw);
                                }
                                case 3: // 4: DOUBLE SINE
                                {
                                    if (phi < 0.5f)
                                        return -cos01(phi);
                                    const float ph2 = phi - 0.5f;
                                    const float w2  = std::max(wMin, 0.5f * (1.0f - 0.92f * d));
                                    const float p   = (ph2 < w2)
                                        ? (0.5f + 0.5f * ph2 / w2)
                                        : (1.0f + 1.0f * (ph2 - w2) / std::max(0.005f, 0.5f - w2));
                                    return -cos01(p - static_cast<float>(static_cast<int>(p)));
                                }
                                case 4: // 5: SAW-PULSE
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
                                case 5: // 6: RESONANCE I — SAWTOOTH WINDOWED SYNC
                                {
                                    const float maxM = std::max(1.0f, std::min(12.0f, 15500.0f / std::max(30.0f, freqHz)));
                                    const float mp   = (1.0f + d * (maxM - 1.0f)) * phi;
                                    const float win  = 1.0f - phi;
                                    return (win * (1.0f - cos01(mp - static_cast<float>(static_cast<int>(mp)))) - 0.5f) * 1.18f;
                                }
                                case 6: // 7: RESONANCE II — TRIANGLE WINDOWED SYNC
                                {
                                    const float maxM = std::max(1.0f, std::min(12.0f, 15500.0f / std::max(30.0f, freqHz)));
                                    const float mp   = (1.0f + d * (maxM - 1.0f)) * phi;
                                    const float win  = (phi < 0.5f) ? (2.0f * phi) : (2.0f * (1.0f - phi));
                                    return (win * (1.0f - cos01(mp - static_cast<float>(static_cast<int>(mp)))) - 0.5f) * 1.24f;
                                }
                                case 7: // 8: RESONANCE III — TRAPEZOID WINDOWED SYNC
                                default:
                                {
                                    const float maxM = std::max(1.0f, std::min(12.0f, 15500.0f / std::max(30.0f, freqHz)));
                                    const float mp   = (1.0f + d * (maxM - 1.0f)) * phi;
                                    const float win  = (phi < 0.5f) ? 1.0f : (2.0f * (1.0f - phi));
                                    return (win * (1.0f - cos01(mp - static_cast<float>(static_cast<int>(mp)))) - 0.72f) * 1.12f;
                                }
                            }
                        };

                        for (int i = 0; i < activeLen; ++i)
                        {
                            dcw1 += dDcw1;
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
                                    nClk -= static_cast<float>(static_cast<int>(nClk));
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
                                    l2Sig = (s1 * s2) * 1.95f;
                                    const float l2Gain = (lineMode == 1) ? 0.74f : (0.38f + 0.56f * line2Lvl);
                                    czOutL = s1 * 0.34f + l2Sig * (l2Gain * 0.68f);
                                    czOutR = s1 * 0.28f + l2Sig * (l2Gain * 0.76f);
                                }
                                else if (noiseOn)
                                {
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

                            // uPD933 12/14-Bit Resistor-Ladder DAC + 4051 Analog Mux Reconstruction LPF (zero-libm!)
                            if (qMix > 0.005f)
                            {
                                const float scL = czOutL * qLevels;
                                const float scR = czOutR * qLevels;
                                const float qL = static_cast<float>(static_cast<int>(scL + (scL >= 0.0f ? 0.5f : -0.5f))) * invQ;
                                const float qR = static_cast<float>(static_cast<int>(scR + (scR >= 0.0f ? 0.5f : -0.5f))) * invQ;
                                czOutL += qMix * (qL - czOutL);
                                czOutR += qMix * (qR - czOutR);
                                lpL += muxLpA * (czOutL - lpL);
                                lpR += muxLpA * (czOutR - lpR);
                                czOutL += (dacSheen * 0.65f) * (lpL - czOutL);
                                czOutR += (dacSheen * 0.65f) * (lpR - czOutR);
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
                    }
                };

                float ph1     = v.dx7Phase[0], ph2 = v.dx7Phase[1], vibPh = v.dx7Phase[2];
                float cyc1    = v.dx7Phase[3], nClk = v.dx7Phase[4], nHold = v.dx7Phase[5];
                float prevL   = v.laRingPrevL, prevR = v.laRingPrevR;
                float dcL     = v.laRingDcL,   dcR   = v.laRingDcR;
                float lpL     = v.vlPrevSample, lpR  = v.vlCurrSample;
                uint32_t rng  = static_cast<uint32_t>(v.midiNote * 7919 + 1337) ^ static_cast<uint32_t>(v.ssmPrevIn * 65536.0f + 1.0f);
                if (rng == 0u) rng = 0x5A17C3u;

                PhaseZ1Loop::run(activeLen, wave1, wave2, lineMode, vibShape, ringOn, noiseOn, useAltWave1,
                                 noiseAmt, line2Lvl, dacSheen, qLevels, invQ, qMix,
                                 dcw1, dDcw1, dcw2, dDcw2, vibDepth, dVib, fLine1, fLine2, invSr,
                                 dcAlpha, muxLpA, dNoiseClk, lvl,
                                 ph1, ph2, vibPh, cyc1, nClk, nHold, prevL, prevR, dcL, dcR, lpL, lpR, rng, toFltL, toFltR);

                if (!(dcL > -1e3f && dcL < 1e3f)) { dcL = prevL = lpL = 0.0f; }
                if (!(dcR > -1e3f && dcR < 1e3f)) { dcR = prevR = lpR = 0.0f; }
                v.dx7Phase[0]  = ph1;   v.dx7Phase[1]  = ph2;   v.dx7Phase[2] = vibPh;
                v.dx7Phase[3]  = cyc1;  v.dx7Phase[4]  = nClk;  v.dx7Phase[5] = nHold;
                v.laRingPrevL  = prevL; v.laRingPrevR  = prevR;
                v.laRingDcL    = dcL;   v.laRingDcR    = dcR;
                v.vlPrevSample = lpL;   v.vlCurrSample = lpR;
                v.ssmPrevIn    = static_cast<float>(rng & 0xFFFFu) * (1.0f / 65536.0f);
                v.smoothCtrlA  = dcw1Target;
                v.smoothCtrlB  = dcw2Target;
                if (anyBypass)
                {
                    std::fill(bypassL, bypassL + activeLen, 0.0f);
                    std::fill(bypassR, bypassR + activeLen, 0.0f);
                }
            }
            // === DEDICATED UDO SUPER GEMINI 20-VOICE DUAL-LAYER BINAURAL FPGA + SSI2144 ENGINE (Model_HyperTwin) ===
            // Official 136-Page UDO Super Gemini Owner's Manual (v1.0, March 2024) Architecture:
            //   1) True-Stereo Binaural 7-Core FPGA Super-Wave (1 Centroid + 6 Stereo Sisters) w/ 16 Waveforms (Bank A W1..8 + Bank B W9..16!)
            //   2) DDS 2 High-Rate Algorithmic Core (Phase Reset, Hard Sync, Ring Mod, Exp Cross-Mod, Square/Sine -1 Oct Sub Osc, DDS2->VCF FM!)
            //   3) Bi-Timbral Dual Layer Keyboard Modes: SINGLE / DUAL / SPLIT (<C4 Lower, >=C4 Upper) + Lower Detune (±7st) & Lower Filter Tilt!
            //   4) Binaural LFO 1 (Tri/RevSaw/S&H/Sqr + HF Audio-Rate FM + HF TRK 3rd Osc, LFO Delay Ramp, 0..180 deg L-R Phase Orbit!)
            //   5) True-Stereo 6dB Analog HPF + 2x-OS ZDF Sound Semiconductor (SSI2144) 4-Pole 24dB LPF + 3-Stage Drive (OFF/1/2) + Pure Self-Osc + ENV Loop!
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
                auto wrap01 = [](float p) noexcept -> float
                {
                    p -= static_cast<float>(static_cast<int>(p));
                    return (p < 0.0f) ? (p + 1.0f) : p;
                };
                auto evalFpgaWave = [&](int wIdx16, float ph, float dt, float morph, float freqHz, uint32_t& nzRng) noexcept -> float
                {
                    const float m = juce::jlimit(0.0f, 1.0f, morph);
                    switch (wIdx16)
                    {
                        case 0: // W1: SUPER SAW (Band-limited PolyBLEP Saw + subtle harmonic morph edge)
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
                        case 1: // W2: SUPER SQR / PWM (Band-limited PolyBLEP Variable Pulse, DC-compensated!)
                        {
                            const float pw = 0.50f - 0.36f * m;
                            float sq = (ph < pw) ? 1.0f : -1.0f;
                            sq += polyBlep(ph, dt);
                            float p2 = ph - pw; if (p2 < 0.0f) p2 += 1.0f;
                            sq -= polyBlep(p2, dt);
                            return (sq - (2.0f * pw - 1.0f)) * 0.72f;
                        }
                        case 2: // W3: SUPER TRI (Silky Triangle -> Warm Saw-Triangle morph)
                        {
                            float tri = (ph < 0.25f) ? (4.0f * ph) : ((ph < 0.75f) ? (2.0f - 4.0f * ph) : (4.0f * ph - 4.0f));
                            float saw = 2.0f * ph - 1.0f - polyBlep(ph, dt);
                            return (tri * (1.0f - 0.45f * m) + saw * (0.45f * m)) * 0.90f;
                        }
                        case 3: // W4: PURE SINE (Silky Binaural Sine -> Warm Harmonic Bloom)
                        {
                            float s1 = trig.sin01(ph);
                            float s2 = (freqHz * 2.0f < 0.43f * sr) ? trig.sin01(ph * 2.0f - std::floor(ph * 2.0f)) : 0.0f;
                            float s3 = (freqHz * 3.0f < 0.43f * sr) ? trig.sin01(ph * 3.0f - std::floor(ph * 3.0f)) : 0.0f;
                            return (s1 + m * (0.36f * s2 + 0.22f * s3)) * 0.82f;
                        }
                        case 4: // W5: PPG GLASS (Crystalline Nyquist-safe FPGA digital shimmer wave!)
                        {
                            float acc = trig.sin01(ph);
                            static constexpr float kH[5] = { 2.0f, 3.0f, 5.0f, 7.0f, 9.0f };
                            static constexpr float kA[5] = { 0.46f, 0.38f, 0.32f, 0.24f, 0.16f };
                            for (int h = 0; h < 5; ++h)
                                if (freqHz * kH[h] < 0.43f * sr)
                                    acc += kA[h] * (0.25f + 0.75f * m) * trig.sin01(ph * kH[h] - std::floor(ph * kH[h]));
                            return acc * 0.56f;
                        }
                        case 5: // W6: DRAWBAR ORGAN (Hybrid Additive Drawbars 1,2,3,4,6,8!)
                        {
                            float acc = trig.sin01(ph);
                            static constexpr float kH[5] = { 2.0f, 3.0f, 4.0f, 6.0f, 8.0f };
                            static constexpr float kA[5] = { 0.62f, 0.42f, 0.36f, 0.24f, 0.18f };
                            for (int h = 0; h < 5; ++h)
                                if (freqHz * kH[h] < 0.43f * sr)
                                    acc += kA[h] * (h < 2 ? 1.0f : (0.18f + 0.82f * m)) * trig.sin01(ph * kH[h] - std::floor(ph * kH[h]));
                            return acc * 0.50f;
                        }
                        case 6: // W7: METALLIC BELL (Modern crystalline FPGA bell partials!)
                        {
                            float acc = trig.sin01(ph);
                            static constexpr float kH[5] = { 2.0f, 4.0f, 5.0f, 7.0f, 11.0f };
                            static constexpr float kA[5] = { 0.34f, 0.42f, 0.36f, 0.28f, 0.18f };
                            for (int h = 0; h < 5; ++h)
                                if (freqHz * kH[h] < 0.43f * sr)
                                    acc += kA[h] * (0.20f + 0.80f * m) * trig.sin01(ph * kH[h] - std::floor(ph * kH[h]));
                            return acc * 0.54f;
                        }
                        case 7: // W8: VOCAL FORMANT (Ethereal Ooh -> Aah -> Eeh sweeping choir wave!)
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
                        // === BANK B ALTERNATIVE WAVEFORMS W9..W16 (Official UDO Super Gemini Manual p.35!) ===
                        case 8: // W9: HOLLOW CLARINET (Woody odd-harmonic reed 1,3,5,7,9!)
                        {
                            float acc = trig.sin01(ph);
                            static constexpr float kH[4] = { 3.0f, 5.0f, 7.0f, 9.0f };
                            static constexpr float kA[4] = { 0.58f, 0.34f, 0.22f, 0.14f };
                            for (int h = 0; h < 4; ++h)
                                if (freqHz * kH[h] < 0.43f * sr)
                                    acc += kA[h] * (0.30f + 0.70f * m) * trig.sin01(ph * kH[h] - std::floor(ph * kH[h]));
                            return acc * 0.58f;
                        }
                        case 9: // W10: SYNC BRASS (Formant-swept harmonic brass edge!)
                        {
                            const float syncR = 1.5f + 3.5f * m;
                            const float sp = wrap01(ph * syncR);
                            const float win = 1.0f - ph;
                            return (2.0f * sp - 1.0f) * (0.38f + 0.62f * win) * 0.80f;
                        }
                        case 10: // W11: HARP PLUCK (Golden silky acoustic partials 1..8!)
                        {
                            float acc = trig.sin01(ph);
                            for (int h = 2; h <= 8; ++h)
                            {
                                const float hf = static_cast<float>(h);
                                if (freqHz * hf >= 0.43f * sr) break;
                                acc += (1.0f / (hf * (1.25f - 0.55f * m))) * trig.sin01(ph * hf - std::floor(ph * hf));
                            }
                            return acc * 0.52f;
                        }
                        case 11: // W12: CHIME FM (Crystalline harmonic-metallic chime 1,3,6,10,13!)
                        {
                            float acc = trig.sin01(ph);
                            static constexpr float kH[4] = { 3.0f, 6.0f, 10.0f, 13.0f };
                            static constexpr float kA[4] = { 0.44f, 0.36f, 0.28f, 0.20f };
                            for (int h = 0; h < 4; ++h)
                                if (freqHz * kH[h] < 0.43f * sr)
                                    acc += kA[h] * (0.25f + 0.75f * m) * trig.sin01(ph * kH[h] - std::floor(ph * kH[h]));
                            return acc * 0.52f;
                        }
                        case 12: // W13: DIGITAL CHOIR (Soprano Aah -> Angelic Eeh!)
                        {
                            const float f1 = 3.0f + 2.0f * m;
                            const float f2 = 6.5f + 3.5f * m;
                            float acc = 0.75f * trig.sin01(ph);
                            for (int h = 2; h <= 11; ++h)
                            {
                                const float hf = static_cast<float>(h);
                                if (freqHz * hf >= 0.43f * sr) break;
                                acc += (0.85f * std::exp(-0.45f * (hf - f1) * (hf - f1))
                                      + 0.65f * std::exp(-0.22f * (hf - f2) * (hf - f2)))
                                       * trig.sin01(ph * hf - std::floor(ph * hf));
                            }
                            return acc * 0.48f;
                        }
                        case 13: // W14: RESONANT ACID (Peaked harmonic formant sweep!)
                        {
                            const float peakH = 2.0f + 8.0f * m;
                            float acc = 0.70f * trig.sin01(ph);
                            for (int h = 2; h <= 11; ++h)
                            {
                                const float hf = static_cast<float>(h);
                                if (freqHz * hf >= 0.43f * sr) break;
                                acc += (0.95f * std::exp(-0.35f * (hf - peakH) * (hf - peakH)) + 0.14f / hf)
                                       * trig.sin01(ph * hf - std::floor(ph * hf));
                            }
                            return acc * 0.48f;
                        }
                        case 14: // W15: FM TINE EP (Warm fundamental + sparkling upper tine!)
                        {
                            float acc = 0.92f * trig.sin01(ph);
                            if (freqHz * 2.0f < 0.43f * sr) acc += 0.22f * trig.sin01(wrap01(ph * 2.0f));
                            if (freqHz * 7.0f < 0.43f * sr) acc += (0.12f + 0.34f * m) * trig.sin01(wrap01(ph * 7.0f));
                            if (freqHz * 11.0f < 0.43f * sr) acc += (0.08f + 0.26f * m) * trig.sin01(wrap01(ph * 11.0f));
                            return acc * 0.62f;
                        }
                        case 15: // W16: FPGA WHITE/COLOR NOISE (Official Manual p.34 DDS 1 Noise Source!)
                        default:
                        {
                            nzRng = nzRng * 1664525u + 1013904223u;
                            const float wn = (static_cast<float>(nzRng & 0xFFFFu) / 32768.0f) - 1.0f;
                            const float tone = trig.sin01(ph) * (0.28f * (1.0f - m));
                            return (wn * (0.55f + 0.30f * m) + tone) * 0.72f;
                        }
                    }
                };

                const bool  bankBOn    = s.noiseOn; // Bank B (W9..W16) vs Bank A (W1..W8, default!)
                const int   wave1      = juce::jlimit(0, 7, s.oscAWt) + (bankBOn ? 8 : 0);
                const int   wave2      = juce::jlimit(0, 3, s.oscBWt);
                const int   kbdMode    = juce::jlimit(0, 2, s.oscBWarpMode); // 0=DUAL (default!), 1=SINGLE, 2=SPLIT (<C4 Lower, >=C4 Upper!)
                const bool  binauralOn = s.subDirect; // True-Stereo Binaural Mode (default ON!)
                const bool  syncOn     = (s.oscAWarpMode == 1);
                const bool  ringOn     = s.flt2On;
                const bool  subIsSine  = (s.subShape == 0); // Manual p.39: Square OR Sine -1 oct Sub Osc!
                const bool  envLoopOn  = s.flt2Parallel;    // Manual p.59: ENV 2 Cycling Loop while key held!
                const float superDet   = juce::jlimit(0.0f, 1.0f, s.oscADetune + mod[ModDst_OscADetune]);
                const float xModAmt    = juce::jlimit(0.0f, 1.0f, s.oscAWarpAmt + mod[ModDst_OscAWarp]);
                const float rawLyrMix  = juce::jlimit(0.0f, 1.0f, s.oscABlend);
                const bool  splitLower = (kbdMode == 2 && v.midiNote < 60);
                const bool  splitUpper = (kbdMode == 2 && v.midiNote >= 60);
                const float upperGain  = (splitLower || !s.oscAOn) ? 0.0f : 1.0f;
                const float layerMix   = (kbdMode == 1 || splitUpper) ? 0.0f : (splitLower ? 1.0f : rawLyrMix);
                const float dds2Lvl    = s.oscBOn ? juce::jlimit(0.0f, 1.0f, s.oscBLevel + mod[ModDst_OscBLevel]) : 0.0f;
                const float subLvl     = (s.subOn && s.subLevel > 0.005f) ? juce::jlimit(0.0f, 1.0f, s.subLevel) : 0.0f;
                const float lowerTmb   = juce::jlimit(0.0f, 1.0f, s.oscBWtPos);
                const float lrSpread   = binauralOn ? juce::jlimit(0.0f, 0.50f, s.oscBDetune) : 0.0f; // 0..0.50 = 0..180 deg!
                const float lfoDelayS  = juce::jlimit(0.0f, 1.0f, s.oscBWarpAmt) * 4.0f; // Manual p.64: 0..4s LFO 1 Delay!
                const float lfoAmt     = juce::jlimit(-1.0f, 1.0f, s.modAmt[0]) + modWheelSmooth * 0.30f;
                const float env2VcfAmt = juce::jlimit(-1.0f, 1.0f, s.modAmt[1]); // Bipolar: supports Inverted Filter Env!
                const float velVcfAmt  = juce::jlimit(0.0f, 1.0f, std::abs(s.modAmt[2]));
                const float dds2VcfFm  = juce::jlimit(-1.0f, 1.0f, s.modAmt[3]); // Manual p.52: Audio-rate DDS 2 -> VCF FM!
                const float lfoPitchM  = juce::jlimit(-1.0f, 1.0f, s.modAmt[4]); // Manual p.44: LFO 1 -> Pitch!
                const float envPitchM  = juce::jlimit(-1.0f, 1.0f, s.modAmt[5]); // Manual p.44: ENV 1 -> Pitch!
                const int   lfoShape   = juce::jlimit(0, 5, s.lfoShape[0]); // 0=Tri, 1=RevSaw, 2=S&H, 3=Sqr, 4=HF, 5=HF TRK!
                const bool  lfoIsHf    = (lfoShape >= 4);
                const float lfoRateHz  = juce::jlimit(0.05f, 24.0f, s.lfoRate[0]);
                const float masterLvl  = juce::jlimit(0.15f, 1.0f, s.oscALevel) * 2.15f; // Calibrated to clean studio parity!

                const float invSr      = 1.0f / sr;
                const float blockSec   = static_cast<float>(activeLen) * invSr;
                // LFO 1 Delay fade-in ramp (uses v.smoothCtrlC, cleanly reset to 0.0f on note-on!)
                float lfoDelayGain = 1.0f;
                if (lfoDelayS > 0.01f)
                {
                    v.smoothCtrlC = std::min(1.0f, v.smoothCtrlC + blockSec / lfoDelayS);
                    lfoDelayGain = v.smoothCtrlC * v.smoothCtrlC;
                }
                // ENV 2 Cycling Loop mode (Manual p.59: cycles A+D while key is held!)
                float effEnv2 = envVal[1];
                if (envLoopOn && (v.held || v.sustained))
                {
                    const float cycPeriod = std::max(0.04f, s.envA[1] + s.envD[1]);
                    const float cycInc    = blockSec / cycPeriod;
                    v.laPcmAge = wrap01(v.laPcmAge + cycInc);
                    const float atkFrac = juce::jlimit(0.05f, 0.95f, s.envA[1] / cycPeriod);
                    effEnv2 = (v.laPcmAge < atkFrac)
                        ? (v.laPcmAge / atkFrac)
                        : std::max(s.envS[1], 1.0f - (v.laPcmAge - atkFrac) / std::max(0.05f, 1.0f - atkFrac));
                }

                // Eval Binaural LFO 1 once per sub-block (Tri, RevSaw, S&H, Sqr)
                auto evalUdoLfo = [&](float p, uint32_t seedShift) noexcept -> float
                {
                    p -= std::floor(p);
                    if (lfoShape == 0)      return (p < 0.25f) ? (4.0f * p) : ((p < 0.75f) ? (2.0f - 4.0f * p) : (4.0f * p - 4.0f));
                    else if (lfoShape == 1) return 1.0f - 2.0f * p;
                    else if (lfoShape == 2)
                    {
                        // True stepped Sample & Hold quantized cleanly per cycle (deterministic, zero alloc!)
                        const uint32_t cyc = static_cast<uint32_t>(std::max(0.0f, v.laRingDcL)) + seedShift;
                        uint32_t h = (cyc * 747796405u + 2891336453u) ^ (static_cast<uint32_t>(v.midiNote) * 2654435761u);
                        h = ((h >> ((h >> 28u) + 4u)) ^ h) * 277803737u;
                        return (static_cast<float>(h & 0xFFFFu) / 32768.0f) - 1.0f;
                    }
                    else                    return (p < 0.5f) ? 1.0f : -1.0f;
                };
                const float dLfo    = lfoRateHz * invSr;
                float lfoPh         = v.laRingDcL;
                const float lfoMid  = lfoPh + 0.5f * dLfo * static_cast<float>(activeLen);
                const float lfoL    = lfoIsHf ? 0.0f : (evalUdoLfo(lfoMid, 0u) * lfoDelayGain);
                const float lfoR    = lfoIsHf ? 0.0f : (evalUdoLfo(lfoMid + lrSpread, binauralOn ? 17u : 0u) * lfoDelayGain);

                // Pitch Modulators (LFO 1 -> Pitch + ENV 1 -> Pitch + Lower Layer ±7st Detune!)
                const float pitchModMul = std::pow(2.0f, (lfoL * lfoPitchM * 0.25f + effEnv2 * envPitchM * 1.0f));
                const float fBase       = juce::jlimit(22.0f, 0.42f * sr, baseFreq * v.cachedPitchModA * pitchModMul);
                const float dds2Ratio   = (s.oscBSemi == 0) ? 1.0f : std::pow(2.0f, static_cast<float>(s.oscBSemi) / 12.0f);
                const float fDds2       = juce::jlimit(22.0f, 0.42f * sr, fBase * dds2Ratio);
                // Manual p.28: LOWER DETUNE (±7 semitones via oscBFine -100..+100!)
                const float lowerDetMul = (std::abs(s.oscBFine) > 0.1f) ? std::pow(2.0f, (s.oscBFine * 0.07f) / 12.0f) : 1.0f;
                const float lowerOctM   = std::pow(2.0f, static_cast<float>(juce::jlimit(-2, 2, s.oscBOct))) * lowerDetMul;
                const float fLowerL     = juce::jlimit(22.0f, 0.42f * sr, fBase * lowerOctM * (binauralOn ? 0.9968f : 1.0f));
                const float fLowerR     = juce::jlimit(22.0f, 0.42f * sr, fBase * lowerOctM * (binauralOn ? 1.0032f : 1.0f));

                // LFO 1 HF / HF TRK Audio-Rate Oscillator (Manual pp. 62-67: 20 Hz..2.4 kHz OR key-tracked 3rd osc!)
                const float hfFreqHz = (lfoShape == 5)
                    ? juce::jlimit(22.0f, 0.40f * sr, fBase * (0.5f + 3.5f * (lfoRateHz / 24.0f)))
                    : juce::jlimit(20.0f, 2400.0f, 20.0f * std::pow(120.0f, juce::jlimit(0.0f, 1.0f, lfoRateHz / 24.0f)));
                const float dHfLfo   = hfFreqHz * invSr;
                const float hfAmt    = lfoIsHf ? (std::abs(lfoAmt) * lfoDelayGain) : 0.0f;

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
                const bool  useSuper = (superDet > 0.015f && upperGain > 0.01f);
                const float sisGain  = useSuper ? (0.20f * std::min(1.0f, superDet * 1.35f)) : 0.0f;
                if (useSuper)
                {
                    const float cScale = maxDetCents * (1.0f / 1200.0f);
                    for (int k = 0; k < 6; ++k)
                    {
                        const float x = kSisCents[k] * cScale;
                        const float mul = 1.0f + x * (0.6931472f + 0.2402265f * x);
                        sisDp[k] = juce::jlimit(1e-5f, 0.44f, fBase * mul * invSr);
                    }
                }

                // True-Stereo Pre-VCF 6 dB/oct Analog HPF + Dual 2x-OS Sound Semiconductor (SSI2144) 4-Pole 24dB Analog VCF!
                const float hpfHz   = juce::jlimit(20.0f, 3600.0f, s.flt2Cutoff);
                const bool  hpfOn   = (hpfHz > 24.0f);
                const float hpAlpha = hpfOn ? std::exp(-6.2831853f * hpfHz * invSr) : 0.0f;
                const float dcAlpha = std::exp(-6.2831853f * 18.0f * invSr);

                const float ktOct   = (static_cast<float>(v.midiNote) - 60.0f) / 12.0f;
                const float ktMul   = std::pow(2.0f, ktOct * juce::jlimit(0.0f, 1.0f, s.fltKeytrack));
                const float envMul  = std::pow(2.0f, effEnv2 * env2VcfAmt * 4.4f);
                const float velMul  = std::pow(2.0f, (v.velocity - 0.65f) * velVcfAmt * 2.2f);
                const float atMul   = std::pow(2.0f, (effPres + v.mpeSlideSmooth * 0.65f) * 2.50f);
                const float splitCutTilt = splitLower ? (0.45f + 1.35f * lowerTmb) : 1.0f;
                const float cutCore = juce::jlimit(28.0f, 19500.0f, s.fltCutoff * splitCutTilt * ktMul * envMul * velMul * atMul);

                // Pure singing SSI2144 self-oscillation at max RES (0.90 -> kRes ~ 5.17, identical SSM2044/SSI2144 curve, Manual p.50!)
                // + 3-Stage Analog Drive (OFF / 1 / 2, Manual p.51!)
                const float resVal  = juce::jlimit(0.0f, 0.96f, s.fltRes + mod[ModDst_FltRes] * 0.45f);
                const float selfEx  = juce::jlimit(0.0f, 1.3f, (resVal - 0.72f) * (1.0f / 0.18f));
                const float kRes    = resVal * (0.38f + 0.62f * resVal) * 6.12f; // Pure clean SSI2144 sine self-osc at max RES!
                const float drvAmt  = juce::jlimit(0.0f, 1.0f, s.fltDrive);
                // 3-Stage UDO Analog Drive: OFF (<0.12 clean), DRIVE 1 (warm saturation + res comp), DRIVE 2 (heavy overdrive!)
                const float preDrv  = (drvAmt < 0.12f) ? (1.0f + drvAmt * 0.5f)
                                    : (drvAmt < 0.60f) ? (1.06f + (drvAmt - 0.12f) * 2.15f)
                                                       : (2.09f + (drvAmt - 0.60f) * 3.40f);
                const float drvBias = (drvAmt > 0.15f) ? ((drvAmt - 0.15f) * 0.085f) : 0.0f; // Asymmetric warm 2nd harmonic!
                const float resComp = 1.0f + (0.48f + (drvAmt > 0.15f ? 0.18f : 0.0f)) * resVal * (0.45f + 0.55f * s.fltFat);
                const float postCmp = resComp / (1.0f + drvAmt * 0.58f);

                const float baseMorph = juce::jlimit(0.0f, 1.0f, s.oscAWtPos + mod[ModDst_OscAWtPos] + effEnv2 * 0.22f + modWheelSmooth * 0.25f);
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
                float phHf    = v.smoothCtrlD;
                uint32_t nzRng = v.rngState;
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
                const bool hasAudioFltFm = (std::abs(dds2VcfFm) > 0.015f) || (lfoIsHf && hfAmt > 0.015f);
                auto fastTanh = [](float x) noexcept -> float
                {
                    x = juce::jlimit(-2.95f, 2.95f, x);
                    const float x2 = x * x;
                    return x * (27.0f + x2) / (27.0f + 9.0f * x2);
                };

                for (int i = 0; i < activeLen; ++i)
                {
                    aL += dAL;
                    aR += dAR;

                    // Optional LFO 1 HF / HF TRK Audio-Rate Signal (Manual pp. 62-67!)
                    float hfSig = 0.0f;
                    if (lfoIsHf)
                    {
                        hfSig = trig.sin01(phHf);
                        phHf += dHfLfo;
                        if (phHf >= 1.0f) phHf -= 1.0f;
                    }

                    // 1. DDS 2 Algorithmic Core (100% PolyBLEP anti-aliased across all 4 waves!)
                    float s2 = 0.0f;
                    if (wave2 == 0)      s2 = 2.0f * ph2 - 1.0f - polyBlep(ph2, dP2Base);
                    else if (wave2 == 1) { const float d2pw = 0.50f - 0.34f * morphL; float q = (ph2 < d2pw ? 1.0f : -1.0f) + polyBlep(ph2, dP2Base); float p2 = ph2 - d2pw; if (p2 < 0.0f) p2 += 1.0f; s2 = (q - polyBlep(p2, dP2Base) - (2.0f * d2pw - 1.0f)) * 0.78f; }
                    else if (wave2 == 2) s2 = (ph2 < 0.25f) ? (4.0f * ph2) : ((ph2 < 0.75f) ? (2.0f - 4.0f * ph2) : (4.0f * ph2 - 4.0f));
                    else                 { float q = (ph2 < 0.5f ? 1.0f : -1.0f) + polyBlep(ph2, dP2Base); float p2 = ph2 - 0.5f; if (p2 < 0.0f) p2 += 1.0f; s2 = (q - polyBlep(p2, dP2Base)) * 0.85f; }

                    // 2. DDS 1 Centroid (16 Waveforms Bank A/B + Binaural L/R Wave Morph + Exp Cross-Mod + HF FM!)
                    float cL = 0.0f, cR = 0.0f;
                    if (upperGain > 0.01f)
                    {
                        const float xModPm = ((!syncOn && xModAmt > 0.005f) ? (s2 * xModAmt * (0.28f + 0.44f * xModAmt)) : 0.0f)
                                           + (lfoIsHf ? (hfSig * hfAmt * 0.22f) : 0.0f);
                        const float ph1L = wrap01(ph1 + xModPm);
                        const float ph1R = wrap01(ph1 + xModPm + (binauralOn ? (0.015f * lrSpread) : 0.0f));
                        cL = evalFpgaWave(wave1, ph1L, dP1Base, morphL, fBase, nzRng);
                        cR = binauralOn ? evalFpgaWave(wave1, ph1R, dP1Base, morphR, fBase, nzRng) : cL;

                        // 3. DDS 1 6-Sister FPGA Super-Wave Stereo Stack (wave-pure across all 16 waveforms!)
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
                                    switch (wave1 & 7)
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
                    }

                    // 4. Mixer: Upper DDS 1 + DDS 2 / Ring Mod + Sub Osc (Square/Sine) + HF TRK 3rd Osc + Lower Bi-Timbral Layer!
                    float inL = cL * (0.68f * upperGain);
                    float inR = cR * (0.68f * upperGain);
                    if (upperGain > 0.01f)
                    {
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
                        if (lfoShape == 5 && hfAmt > 0.02f) // HF TRK key-tracked 3rd osc summed cleanly into mixer!
                        {
                            inL += hfSig * (hfAmt * 0.36f);
                            inR += hfSig * (hfAmt * 0.36f);
                        }
                    }
                    if (subLvl > 0.005f)
                    {
                        float subS = 0.0f;
                        if (subIsSine)
                            subS = trig.sin01(phSub) * (0.85f * subLvl * 0.48f);
                        else
                        {
                            float qSub = (phSub < 0.5f ? 1.0f : -1.0f) + polyBlep(phSub, dPSub);
                            float pSub2 = phSub - 0.5f; if (pSub2 < 0.0f) pSub2 += 1.0f;
                            subS = (qSub - polyBlep(pSub2, dPSub)) * (0.72f * subLvl * 0.45f);
                        }
                        inL += subS; inR += subS;
                    }
                    if (layerMix > 0.01f)
                    {
                        // Independent Lower Layer Bi-Timbral Oscillator (warm analog saw-pulse-sine stereo pair!)
                        const float lwL = (2.0f * phLowL - 1.0f - polyBlep(phLowL, dPLowL)) * (0.35f + 0.65f * lowerTmb)
                                        + trig.sin01(phLowL) * (0.65f * (1.0f - lowerTmb));
                        const float lwR = (2.0f * phLowR - 1.0f - polyBlep(phLowR, dPLowR)) * (0.35f + 0.65f * lowerTmb)
                                        + trig.sin01(phLowR) * (0.65f * (1.0f - lowerTmb));
                        if (splitLower)
                        {
                            inL += lwL * 0.72f;
                            inR += lwR * 0.72f;
                        }
                        else
                        {
                            inL = inL * (1.0f - 0.28f * layerMix) + lwL * (layerMix * 0.46f);
                            inR = inR * (1.0f - 0.28f * layerMix) + lwR * (layerMix * 0.46f);
                        }
                    }

                    // 5. True-Stereo Pre-VCF 6 dB/oct Analog High-Pass Filter!
                    if (hpfOn)
                    {
                        hpStateL = hpAlpha * (hpStateL + inL - hpPrevL); hpPrevL = inL; inL = hpStateL;
                        hpStateR = hpAlpha * (hpStateR + inR - hpPrevR); hpPrevR = inR; inR = hpStateR;
                    }

                    // 6. True-Stereo 2x-Oversampled Zero-Delay Feedback (ZDF) SSI2144 4-Pole 24dB Analog Ladder!
                    //    + Audio-Rate DDS 2 -> VCF Filter FM (Manual p.52!) + 3-Stage Asymmetric Analog Drive + Pure Self-Oscillation!
                    float effAL = aL, effAR = aR;
                    if (hasAudioFltFm)
                    {
                        // Exponential audio-rate cutoff FM (±2.2 octaves via fast 2nd-order exp, Manual p.52!)
                        const float fmX = juce::jlimit(-1.4f, 1.4f, s2 * dds2VcfFm * 1.45f + hfSig * hfAmt * 0.85f);
                        const float fmScale = juce::jlimit(0.18f, 3.80f, 1.0f + fmX * (1.0f + 0.50f * fmX));
                        effAL = juce::jlimit(0.002f, 0.88f, aL * fmScale);
                        effAR = juce::jlimit(0.002f, 0.88f, aR * fmScale);
                    }
                    // Tiny thermal self-osc excitation seed so SSI2144 self-oscillates purely even with oscillators muted!
                    const float selfSeed = (selfEx > 0.05f) ? (((i & 1) ? 4.5e-4f : -4.5e-4f) * selfEx) : 0.0f;
                    const float xL = fastTanh(inL * preDrv + drvBias) - fastTanh(drvBias) + selfSeed;
                    const float xR = fastTanh(inR * preDrv + drvBias) - fastTanh(drvBias) - selfSeed;
                    const float aL2 = effAL * effAL, aL3 = aL2 * effAL, invDenL = 1.0f / (1.0f + kRes * aL2 * aL2);
                    const float aR2 = effAR * effAR, aR3 = aR2 * effAR, invDenR = 1.0f / (1.0f + kRes * aR2 * aR2);
                    float yL = 0.0f, yR = 0.0f;
                    for (int os = 0; os < 2; ++os)
                    {
                        const float SL = aL3 * sL0 + aL2 * sL1 + effAL * sL2 + sL3;
                        const float uL = fastTanh((xL - kRes * SL) * invDenL);
                        const float v0L = (uL  - sL0) * effAL; const float t0L = v0L + sL0; sL0 = t0L + v0L;
                        const float v1L = (t0L - sL1) * effAL; const float t1L = v1L + sL1; sL1 = t1L + v1L;
                        const float v2L = (t1L - sL2) * effAL; const float t2L = v2L + sL2; sL2 = t2L + v2L;
                        const float v3L = (t2L - sL3) * effAL; const float t3L = v3L + sL3; sL3 = t3L + v3L;
                        yL = t3L;

                        const float SR = aR3 * sR0 + aR2 * sR1 + effAR * sR2 + sR3;
                        const float uR = fastTanh((xR - kRes * SR) * invDenR);
                        const float v0R = (uR  - sR0) * effAR; const float t0R = v0R + sR0; sR0 = t0R + v0R;
                        const float v1R = (t0R - sR1) * effAR; const float t1R = v1R + sR1; sR1 = t1R + v1R;
                        const float v2R = (t1R - sR2) * effAR; const float t2R = v2R + sR2; sR2 = t2R + v2R;
                        const float v3R = (t2R - sR3) * effAR; const float t3R = v3R + sR3; sR3 = t3R + v3R;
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
                if (lfoPh >= 1e5f) lfoPh -= std::floor(lfoPh);

                auto cleanF = [](float x) noexcept { return (x > -1e3f && x < 1e3f) ? x : 0.0f; };
                v.dx7Fb1        = ph1;    v.dx7Fb2        = ph2;
                v.laRingPrevL   = phLowL; v.laRingPrevR   = phLowR;
                v.vlStepPhase   = phSub;  v.laRingDcL     = lfoPh;
                v.smoothCtrlD   = phHf;   v.rngState      = nzRng;
                v.ssm2044[0]    = cleanF(sL0); v.ssm2044[1]  = cleanF(sL1); v.ssm2044[2]  = cleanF(sL2); v.ssm2044[3]  = cleanF(sL3);
                v.ssm2044R[0]   = cleanF(sR0); v.ssm2044R[1] = cleanF(sR1); v.ssm2044R[2] = cleanF(sR2); v.ssm2044R[3] = cleanF(sR3);
                v.ssmPrevIn     = cleanF(hpPrevL);  v.ssmPrevInR   = cleanF(hpPrevR);
                v.vlApPrev      = cleanF(hpStateL); v.vlApState    = cleanF(hpStateR);
                v.vlPrevSample  = cleanF(dcPrevL);  v.vlCurrSample = cleanF(dcPrevR);
                v.vlJetState    = cleanF(dcOutL);   v.vlAirLpHi    = cleanF(dcOutR);
                v.smoothCtrlA   = aLTarget;         v.smoothCtrlB  = aRTarget;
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
            // === DEDICATED 2022–2024 OBERHEIM OB-X8 (OS v2.0) FLAGSHIP ANALOG ENGINE (Model_TitanX8!) ===
            // Official OB-X8 User's Guide V2_2 + OS 2.0 Addendum Circuit Implementation:
            //   1) Dual Discrete OB-X/SEM PolyBLEP VCOs w/ ALL 7 OS v2.0 Waveform Combos (Saw, Pulse, Saw+Pls, Tri, Tri+Saw, Tri+Pls, Tri+Saw+Pls) + OB-X/Xa vs OB-8 Square Level
            //   2) Sub-Sample Hard Sync + OB-X Saw/Tri Cross-Mod (X-Mod) + F-Env (Filter Env -> Osc 2 Pitch) + OSC 2 Detune + 8-Voice Unison
            //   3) ALL 7 Official OB-X8 Analog Filters (2x-OS Zero-Delay Feedback, Non-Self-Oscillating per Manual p.24!):
            //        0: OB-X SEM 12dB LP | 1: CEM3320 24dB LP (Xa4) | 2: CEM3320 12dB LP (Xa2)
            //        3: SEM 12dB HP      | 4: SEM 12dB BP           | 5: SEM 12dB Notch
            //        6: OS v2.0 Modified 4-Pole LP (Xa4+ w/ Automatic Resonance Bass Gain Compensation!)
            //   4) Page 2 OB-X/Xa vs OB-8 Era (CEM3310 Envelope Contour, Analog Sine/Neg-Sq vs Digital Tri/Pos-Sq LFO, Dual Voice-Bank 1-4/5-8 LFO Phase Shift!)
            //   5) 5 Front-Panel LFO Waves (0.0667..50 Hz: Sine/Tri, Square, S&H, Saw Up, Saw Down) + OS v2.0 LFO Volume Dest (Voice / Osc 1 / Osc 2)
            //   6) Official Pan Modes (Spread / 4L-4R / PingPong / Splayed) + OS v2.0 Instant Binaural Mode + Full 3-Axis MPE (X Bend, Y CC#74 -> Osc2/Flt, Z Pressure -> Flt/Mod/Vol)!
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

                // Page 2 Vintage Era Switch (flt2_on): 0 = OB-X/Xa (exponential env, analog sine, neg square, inv VCF LFO, full pulse)
                //                                      1 = OB-8    (punchier linear CEM3310 env, digital tri, pos square, non-inv VCF LFO, softer OB-8 pulse!)
                const bool isOb8Era = s.flt2On;

                // 1. Authentic OB-X8 VINTAGE Component Tolerance Spread (per-voice VCO pitch, filter cutoff, env & gain!)
                const float vintage = juce::jlimit(0.0f, 1.0f, s.vintageDrift);
                const float driftOsc = trig.sin01(v.vintageDriftPhase);
                const float cardPitch1 = std::pow(2.0f, (v.vintagePitchSeed * 9.5f * vintage + driftOsc * 2.8f * vintage) / 1200.0f);
                const float cardPitch2 = std::pow(2.0f, (-v.vintagePitchSeed * 11.0f * vintage - driftOsc * 2.4f * vintage) / 1200.0f);
                const float cardFltMul = 1.0f + v.vintageFilterSeed * 0.16f * vintage;
                const float cardGain   = 1.0f + v.vintageFilterSeed * 0.055f * vintage;

                // 2. Dual-Bank OB-X8 Modulation LFO (0.0667..50 Hz; 5 Front-Panel Waves: Sine/Tri, Square, S&H, Saw Up, Saw Down!)
                const float lfoHz = juce::jlimit(0.0667f, 50.0f, s.lfoRate[0]);
                const float dLfo  = lfoHz * invSr;
                const int lfoShp  = juce::jlimit(0, 4, s.lfoShape[0]); // 0=Sine(Tri OB-8), 1=Square, 2=S&H, 3=SawUp, 4=SawDown
                float lfoPh = v.vlStepPhase;
                float shVal = v.vlApPrev;
                float shPrevClk = v.laRingDcL;
                const float lfoNextPh = lfoPh + dLfo * static_cast<float>(activeLen);
                // Authentic OB-8/OB-X8 Page 2 Voice 5-8 LFO Phase Shift (90 deg stereo motion when Pan Spread/Double active!)
                const float bankShift = ((vIdx & 7u) >= 4u && (s.oscAWidth > 0.25f || s.flt2Parallel)) ? 0.25f : 0.0f;
                float evalPh = lfoPh + bankShift;
                if (evalPh >= 1.0f) evalPh -= 1.0f;
                const float curClk = (evalPh < 0.5f) ? 1.0f : -1.0f;
                if (lfoShp == 2 && curClk > 0.0f && shPrevClk <= 0.0f)
                {
                    v.rngState = v.rngState * 1664525u + 1013904223u;
                    shVal = (static_cast<float>(v.rngState >> 16) / 32768.0f) - 1.0f;
                }
                shPrevClk = curClk;
                float obLfoVal = 0.0f;
                if (lfoShp == 0)
                {
                    // Manual p.32 & p.53: OB-X/Xa = Analog Sine; OB-8 = Digital Triangle!
                    if (isOb8Era)
                        obLfoVal = (evalPh < 0.25f) ? (4.0f * evalPh) : ((evalPh < 0.75f) ? (2.0f - 4.0f * evalPh) : (4.0f * evalPh - 4.0f));
                    else
                        obLfoVal = trig.sin01(evalPh);
                }
                else if (lfoShp == 1)
                {
                    // Manual p.32 & p.53: OB-X/Xa Square is negative-going [-1, 0]; OB-8 Square is positive-going [0, +1]!
                    obLfoVal = isOb8Era ? ((evalPh < 0.5f) ? 1.0f : 0.0f) : ((evalPh < 0.5f) ? 0.0f : -1.0f);
                }
                else if (lfoShp == 2) obLfoVal = shVal;
                else if (lfoShp == 3) obLfoVal = 2.0f * evalPh - 1.0f;        // Saw Up (SINE + SQUARE)
                else                  obLfoVal = 1.0f - 2.0f * evalPh;        // Saw Down (SQUARE + S/H)
                v.vlStepPhase = lfoNextPh - std::floor(lfoNextPh);
                v.vlApPrev    = shVal;
                v.laRingDcL   = shPrevClk;

                // Route OB-X8 LFO DEPTH 1 (OSC 1 / OSC 2 / FILTER) & DEPTH 2 (PWM 1 / PWM 2 / OS v2.0 VOLUME DEST!)
                const float depth1 = juce::jlimit(-1.0f, 1.0f, s.modAmt[2]);
                const float depth2 = juce::jlimit(-1.0f, 1.0f, s.modAmt[3]);
                const int dst1 = s.modDst[2];
                const int dst2 = s.modDst[3];
                const float vcfLfoPol   = isOb8Era ? 1.0f : -1.0f; // Manual p.53: OB-X/Xa VCF LFO path is inverted relative to pitch!
                const float lfoToOsc1St = (dst1 == ModDst_OscAPitch) ? (obLfoVal * depth1 * 3.5f) : 0.0f;
                const float lfoToOsc2St = (dst1 == ModDst_OscBPitch) ? (obLfoVal * depth1 * 3.5f) : 0.0f;
                const float lfoToFltOct = (dst1 == ModDst_FltCutoff) ? (obLfoVal * vcfLfoPol * depth1 * 2.4f) : 0.0f;
                const float lfoToPwm1   = (dst2 == ModDst_OscAWtPos) ? (obLfoVal * depth2 * 0.42f) : 0.0f;
                const float lfoToPwm2   = (dst2 == ModDst_OscBWtPos) ? (obLfoVal * depth2 * 0.42f) : 0.0f;
                // OS v2.0 Addendum p.7-8: Page 2 #23 LFO Volume Dest (flt2_mode: 0=Voice Vol, 1=Osc 1 Level, 2=Osc 2 Level!)
                const int lfoVolDest = juce::jlimit(0, 2, s.flt2Mode);
                const float lfoAmFactor = (dst2 == ModDst_OscALevel)
                    ? (1.0f - std::max(0.0f, depth2) * 0.62f * (0.5f - 0.5f * obLfoVal)) : 1.0f;
                const float lfoToVol  = (lfoVolDest == 0) ? lfoAmFactor : 1.0f;
                const float lfoToO1Lv = (lfoVolDest == 1) ? lfoAmFactor : 1.0f;
                const float lfoToO2Lv = (lfoVolDest == 2) ? lfoAmFactor : 1.0f;

                // OS v2.0 Full 3-Axis MPE (Addendum pp.3-4):
                //   X-Axis: +/-48st Pitch Bend (mpeBendRatio)
                //   Y-Axis: MIDI CC #74 (v.mpeSlideSmooth) -> Filter Cutoff (+2.4 oct) & Osc 2 Pitch (+12st on Sync/X-Mod!)
                //   Z-Axis: Channel Pressure / TOUCH (effTouch) -> Filter Cutoff, Vibrato Mod & Aftertouch-to-Volume!
                const float effTouch   = juce::jlimit(0.0f, 1.0f, std::max(aftertouch, v.mpePressureSmooth));
                const float touchAmt   = juce::jlimit(0.0f, 1.0f, s.fltFat);
                const float touchVibSt = trig.sin01(v.vlStepPhase) * effTouch * touchAmt * 0.45f;
                const float touchCutOct= effTouch * touchAmt * 2.6f;
                const float touchVolMul= 1.0f + effTouch * touchAmt * 0.24f; // OS v2.0 Aftertouch-to-Volume boost!
                const float mpeYSlide  = juce::jlimit(0.0f, 1.0f, std::max(mpeMasterSlide, v.mpeSlideSmooth));
                const bool  syncOn     = (s.oscAWarpMode == Warp_Sync);
                const float xModAmt    = juce::jlimit(0.0f, 1.0f, s.oscAWarpAmt);
                const float mpeYToFltOct = mpeYSlide * 2.4f;
                const float mpeYToO2St   = (syncOn || xModAmt > 0.04f) ? (mpeYSlide * 12.0f) : 0.0f;

                // 3. Page 2 CEM3310 Envelope Contour (Manual p.27 & p.52): OB-X/Xa Exponential vs OB-8 More Linear Attack!
                const float rawFltEnv = juce::jlimit(0.0f, 1.0f, envVal[1]);
                const float shapedFltEnv = isOb8Era
                    ? (0.34f * std::sqrt(rawFltEnv) + 0.66f * rawFltEnv)         // OB-8 punchier linear rise
                    : (rawFltEnv * (0.68f + 0.32f * rawFltEnv));                 // OB-X/Xa smooth exponential curve

                // Authentic OB-Xa / OB-8 / OB-X8 F-Env (sub_direct): Filter Envelope -> OSC 2 Pitch (shared Filter MOD knob, Manual p.22!)
                const float fltEnvAmt = juce::jlimit(-1.0f, 1.0f, s.modAmt[0]);
                const float fEnvToOsc2St = s.subDirect ? (shapedFltEnv * fltEnvAmt * 36.0f) : 0.0f;

                // 4. Oscillator Frequencies: OSC 1, OSC 2 (+ Iconic CONTROL OSC 2 DETUNE!), Double Layer & Unison!
                // Note: Titan X8 applies its own authentic per-card VINTAGE tolerance directly (zero double-drift when VINTAGE=0!)
                const float obSharedPitch = mpeBendRatio * defaultVibRatio;
                const float oct1Mul  = std::pow(2.0f, static_cast<float>(s.oscAOct) + (s.oscASemi + s.oscAFine * 0.01f + lfoToOsc1St + touchVibSt) / 12.0f);
                const float det2Cent = s.oscADetune * 34.0f; // Iconic OB-X8 OSC 2 DETUNE!
                const float oct2Mul  = std::pow(2.0f, static_cast<float>(s.oscBOct) + (s.oscBSemi + (s.oscBFine + det2Cent) * 0.01f + lfoToOsc2St + fEnvToOsc2St + mpeYToO2St + touchVibSt) / 12.0f);
                const float f1 = juce::jlimit(18.0f, 0.44f * sr, baseFreq * obSharedPitch * oct1Mul * cardPitch1);
                const float f2 = juce::jlimit(18.0f, 0.44f * sr, baseFreq * obSharedPitch * oct2Mul * cardPitch2);
                const float dP1Base = f1 * invSr;
                const float dP2Base = f2 * invSr;

                // OS v2.0 7 Waveform Combos: 0=Saw, 1=Pulse, 2=Saw+Pls, 3=Tri, 4=Tri+Saw, 5=Tri+Pls, 6=Tri+Saw+Pls!
                const int wave1 = juce::jlimit(0, 6, s.oscAWt);
                const int wave2 = juce::jlimit(0, 6, s.oscBWt);
                const float basePw = juce::jlimit(0.06f, 0.94f, s.oscAWtPos);
                const float pw1 = juce::jlimit(0.06f, 0.94f, basePw + lfoToPwm1);
                const float pw2 = juce::jlimit(0.06f, 0.94f, basePw + lfoToPwm2);
                const float pwDc1 = 2.0f * pw1 - 1.0f;
                const float pwDc2 = 2.0f * pw2 - 1.0f;
                const float pulseEraScale = isOb8Era ? 0.62f : 0.78f; // Manual p.22: OB-8 square wave is softer than OB-X/Xa!
                const bool osc1On = s.oscAOn;
                const bool osc2On = s.oscBOn;
                const float gOsc1 = osc1On ? (juce::jlimit(0.0f, 1.0f, s.oscALevel) * lfoToO1Lv) : 0.0f;
                const float gOsc2 = osc2On ? (juce::jlimit(0.0f, 1.0f, s.oscBLevel) * lfoToO2Lv) : 0.0f;
                const float gNoise = s.noiseOn ? juce::jlimit(0.0f, 1.0f, s.noiseLevel) * 0.34f : 0.0f;

                // Bi-Timbral DOUBLE / OS v2.0 INSTANT BINAURAL (4L-4R) / SPLIT Mode + Oberheim 8-Voice UNISON Stack!
                const int panMode = juce::jlimit(0, 3, s.subShape); // 0=Spread, 1=4L-4R (Binaural!), 2=PingPong, 3=Splayed
                const bool doubleOn = s.flt2Parallel;
                const bool binauralOn = doubleOn && (panMode == 1); // OS v2.0 Instant Binaural Mode (Double + 4L/4R!)
                const bool splitBass = (s.subOn && v.midiNote < 60);
                const float dblMix = doubleOn ? juce::jlimit(0.0f, 0.85f, s.oscABlend) : (splitBass ? 0.45f : 0.0f);
                const float dblOctMul = binauralOn ? 1.0f : std::pow(2.0f, static_cast<float>(s.subOct));
                const float dPLow1 = juce::jlimit(1e-5f, 0.44f, f1 * dblOctMul * (binauralOn ? 0.9960f : 0.9968f) * invSr);
                const float dPLow2 = juce::jlimit(1e-5f, 0.44f, f1 * dblOctMul * (binauralOn ? 1.0042f : 1.0034f) * invSr);
                const bool uniOn = (s.oscAUnison >= 2);
                static constexpr float kUniCents[4] = { -13.5f, +13.5f, -5.8f, +5.8f };
                float uniDp[4] {};
                if (uniOn)
                {
                    const float uSpread = 0.55f + 0.65f * s.oscADetune + 0.35f * vintage;
                    for (int k = 0; k < 4; ++k)
                        uniDp[k] = juce::jlimit(1e-5f, 0.44f, f1 * std::pow(2.0f, (kUniCents[k] * uSpread) / 1200.0f) * invSr);
                }

                // 5. Filter Modulation (ENV 2 -> Cutoff + Velocity + KBD Keytrack + LFO + MPE Y + Aftertouch + Vintage Card Spread!)
                const float veloAmt   = juce::jlimit(0.0f, 1.0f, s.modAmt[1]);
                const float ktOct     = (static_cast<float>(v.midiNote) - 60.0f) / 12.0f;
                const float ktMul     = std::pow(2.0f, ktOct * juce::jlimit(0.0f, 1.0f, s.fltKeytrack));
                const float velFltMul = std::pow(2.0f, (v.velocity - 0.62f) * veloAmt * 2.5f);
                const float envCutMul = std::pow(2.0f, shapedFltEnv * fltEnvAmt * 4.8f);
                const float cutHz = juce::jlimit(24.0f, std::min(19800.0f, 0.42f * sr),
                                                 s.fltCutoff * ktMul * velFltMul * envCutMul * cardFltMul
                                                 * std::pow(2.0f, lfoToFltOct + touchCutOct + mpeYToFltOct));

                // ALL 7 Official OB-X8 Filter Types: 0=SEM LP, 1=CEM 24 LP (Xa4), 2=CEM 12 LP (Xa2),
                //                                    3=SEM HP, 4=SEM BP, 5=SEM NOTCH, 6=OS v2.0 Modified 4-Pole LP (Xa4+ Bass Comp!)
                const int fltType = juce::jlimit(0, 6, s.fltMode);
                const float resVal = juce::jlimit(0.0f, 0.92f, s.fltRes * (1.0f + v.vintageFilterSeed * 0.04f * vintage));
                const float drvAmt = juce::jlimit(0.0f, 1.0f, s.fltDrive);
                const float preDrv = 1.0f + drvAmt * 1.65f;

                // 2x-Oversampled Filter Coefficients (100% SR-invariant + Non-Self-Oscillating per Manual p.24!)
                const float g2xTarget = std::tan(3.14159265f * cutHz / (2.0f * sr));
                float g2x = (v.smoothCtrlA < 0.0f) ? g2xTarget : v.smoothCtrlA;
                const float dG2x = (g2xTarget - g2x) / static_cast<float>(std::max(1, activeLen));
                const float semDamp = juce::jlimit(0.13f, 1.90f, 1.72f - 1.59f * std::pow(resVal, 0.72f));
                const float kRes4 = resVal * 3.58f; // Authentic CEM3320 4-pole rich peak without self-oscillation (Manual p.24!)
                const float kRes2 = resVal * 1.76f; // CEM3320 2-pole smooth OB-Xa resonance
                // OS v2.0 Addendum p.7: Mode 6 (Modified 4-Pole LP) adds automatic resonance gain compensation for fuller bass!
                const float cemComp = (fltType == 6) ? (1.0f + 0.94f * resVal * (0.50f + 0.50f * resVal))
                                    : ((fltType == 1) ? (1.0f + 0.18f * resVal) : (1.0f + 0.22f * resVal));
                const float dcAlpha = std::exp(-6.2831853f * 18.0f * invSr);
                // Nyquist-aware X-Mod KLS + authentic OB-X per-voice X-Mod variation (Manual p.22!)
                const float xModKls = 1.0f / (1.0f + (f1 + f2) / (0.24f * sr));
                const float effXMod = xModAmt * xModKls * (1.0f + v.vintageFilterSeed * 0.14f * vintage);
                const float obNoiseNorm = std::sqrt(sr * (1.0f / 48000.0f));

                // 6. Official OB-X8 Page 2 Programmable Per-Voice Panning (4 Modes: Spread, 4L-4R, PingPong, Splayed!)
                static constexpr float kObPanModes[4][8] = {
                    { -0.84f, +0.84f, -0.56f, +0.56f, -0.28f, +0.28f, -0.70f, +0.70f }, // 0: Spread
                    { -1.00f, -1.00f, -1.00f, -1.00f, +1.00f, +1.00f, +1.00f, +1.00f }, // 1: 4L-4R (OS v2.0 Binaural!)
                    { -1.00f, +1.00f, -1.00f, +1.00f, -1.00f, +1.00f, -1.00f, +1.00f }, // 2: PingPong
                    { -1.00f, -0.71f, -0.43f, -0.14f, +0.14f, +0.43f, +0.71f, +1.00f }  // 3: Splayed
                };
                const float panSpread = binauralOn ? 1.0f : juce::jlimit(0.0f, 1.0f, s.oscAWidth);
                const float vPan = kObPanModes[panMode][vIdx & 7u] * panSpread * 0.80f;
                const float panL = 1.0f - std::max(0.0f, vPan);
                const float panR = 1.0f + std::min(0.0f, vPan);
                const float velAmp = (1.0f - 0.68f * veloAmt) + 0.68f * veloAmt * v.velocity;
                const float masterScale = std::min(1.18f, 0.86f * cardGain * velAmp * lfoToVol * touchVolMul / (1.0f + drvAmt * 0.35f));

                auto evalObWave = [&](int w, float ph, float dt, float pw, float pwDc) noexcept -> float
                {
                    if (w == 0) // Discrete OB-X Sawtooth
                        return (2.0f * ph - 1.0f - polyBlep(ph, dt)) * 0.86f;
                    if (w == 1) // Discrete OB-X/Xa or softer OB-8 Pulse / PWM
                    {
                        float q = (ph < pw ? 1.0f : -1.0f) + polyBlep(ph, dt);
                        float p2 = ph - pw; if (p2 < 0.0f) p2 += 1.0f;
                        return (q - polyBlep(p2, dt) - pwDc) * pulseEraScale;
                    }
                    if (w == 2) // Saw + Pulse combined
                    {
                        float saw = (2.0f * ph - 1.0f - polyBlep(ph, dt));
                        float q = (ph < pw ? 1.0f : -1.0f) + polyBlep(ph, dt);
                        float p2 = ph - pw; if (p2 < 0.0f) p2 += 1.0f;
                        float pls = (q - polyBlep(p2, dt) - pwDc) * (pulseEraScale * 1.28f);
                        return (saw * 0.56f + pls * 0.44f) * 0.82f;
                    }
                    const float tri = (ph < 0.25f) ? (4.0f * ph) : ((ph < 0.75f) ? (2.0f - 4.0f * ph) : (4.0f * ph - 4.0f));
                    if (w == 3) // Pure Triangle
                        return tri * 0.92f;
                    if (w == 4) // OS v2.0 Triangle + Saw
                    {
                        float saw = (2.0f * ph - 1.0f - polyBlep(ph, dt));
                        return (tri * 0.52f + saw * 0.56f) * 0.84f;
                    }
                    if (w == 5) // OS v2.0 Triangle + Pulse
                    {
                        float q = (ph < pw ? 1.0f : -1.0f) + polyBlep(ph, dt);
                        float p2 = ph - pw; if (p2 < 0.0f) p2 += 1.0f;
                        float pls = (q - polyBlep(p2, dt) - pwDc) * (pulseEraScale * 1.28f);
                        return (tri * 0.54f + pls * 0.48f) * 0.84f;
                    }
                    // w == 6: OS v2.0 Triangle + Saw + Pulse (all 3 stacked!)
                    float saw = (2.0f * ph - 1.0f - polyBlep(ph, dt));
                    float q = (ph < pw ? 1.0f : -1.0f) + polyBlep(ph, dt);
                    float p2 = ph - pw; if (p2 < 0.0f) p2 += 1.0f;
                    float pls = (q - polyBlep(p2, dt) - pwDc) * (pulseEraScale * 1.28f);
                    return (tri * 0.36f + saw * 0.42f + pls * 0.34f) * 0.82f;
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

                    // Authentic OB-X Sawtooth + Page 2 Osc 2 Triangle Cross-Mod carrier (Manual pp.22 & 51!)
                    const float o2Tri = (ph2 < 0.25f) ? (4.0f * ph2) : ((ph2 < 0.75f) ? (2.0f - 4.0f * ph2) : (4.0f * ph2 - 4.0f));
                    const float o2Saw = 2.0f * ph2 - 1.0f;
                    const float o2XModSig = 0.55f * o2Saw + 0.45f * o2Tri;
                    const float xModPh = (effXMod > 0.004f) ? (ph1 + o2XModSig * effXMod * 0.34f) : ph1;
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

                    // Optional Bi-Timbral DOUBLE / OS v2.0 INSTANT BINAURAL / SPLIT Layer!
                    if (dblMix > 0.005f)
                    {
                        const float lA = (2.0f * phL1 - 1.0f - polyBlep(phL1, dPLow1)) * 0.76f;
                        const float lB = (2.0f * phL2 - 1.0f - polyBlep(phL2, dPLow2)) * 0.76f;
                        if (binauralOn)
                        {
                            // True hard-panned 4L/4R Binaural stereo voice pair (OS v2.0 Addendum p.5-6!)
                            mixL = mixL * 0.72f + lA * (0.48f * std::max(0.45f, dblMix));
                            mixR = mixR * 0.72f + lB * (0.48f * std::max(0.45f, dblMix));
                        }
                        else
                        {
                            mixL = mixL * (1.0f - 0.24f * dblMix) + (lA * 0.72f + lB * 0.28f) * (dblMix * 0.52f);
                            mixR = mixR * (1.0f - 0.24f * dblMix) + (lB * 0.72f + lA * 0.28f) * (dblMix * 0.52f);
                        }
                    }

                    // 2x-Oversampled Dual-Architecture OB-X8 Filter (ALL 7 Official Modes incl. OS v2.0 Modified 4-Pole LP!)
                    float yL = 0.0f, yR = 0.0f;
                    const float xL = fastTanh(mixL * preDrv);
                    const float xR = fastTanh(mixR * preDrv);
                    const float xOsL[2] = { 0.5f * (prevXL + xL), xL }; prevXL = xL;
                    const float xOsR[2] = { 0.5f * (prevXR + xR), xR }; prevXR = xR;
                    if (fltType == 1 || fltType == 6) // OB-Xa / OB-8 Curtis CEM3320 24dB 4-Pole (1=Stock Xa4, 6=OS v2.0 Modified 4-Pole Bass-Comp!)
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

                    // Advance OSC 1 (with Nyquist-safe OB-X 1V/Oct Expo Cross-Mod!) & OSC 2 (Sub-Sample Hard Sync!)
                    const float xModMul = (effXMod > 0.004f) ? std::exp2(o2XModSig * effXMod * 2.2f) : 1.0f;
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

                // 2. Official Manual Semi-Modular Patchbay Modes (flt_mode 0..7) + Bipolar Utilities Attenuator (osca_blend 0..1 -> -1..+1!)
                //    0=NORMALLED | 1=AUDIO-RATE MOD->OSC2 LIN FM | 2=CP3 FEEDBACK LOOP | 3=S&H->CUTOFF
                //    4=+ENV->OSC2 PITCH | 5=REVERB PRE-FLT | 6=KB VEL OUT->CUTOFF IN | 7=MOD WAVE->VCA AMT IN (Tremolo/Audio-Rate AM!)
                const int patchMode = juce::jlimit(0, 7, s.fltMode);
                const float rawAtten = (juce::jlimit(0.0f, 1.0f, s.oscABlend) - 0.5f) * 2.0f; // -1..+1 bipolar!
                // When knob is left at neutral center (0.50) in a quick-patch, use +0.75 musical depth; turning CCW (<0.42) inverts cleanly!
                const float effAtten = (std::abs(rawAtten) > 0.08f) ? rawAtten : 0.75f;

                // 3. True Audio-Rate Modulation Oscillator (0.07 Hz LFO .. 1.3 kHz Audio-Rate FM + 1 V/Oct KB->RATE IN via sub_direct!)
                const float rawRate = juce::jlimit(0.05f, 25.0f, s.lfoRate[0]);
                float modHz = (rawRate <= 12.0f) ? rawRate : (12.0f * std::pow(2.0f, (rawRate - 12.0f) * 0.48f));
                if (s.subDirect) // Official Manual p.23 TIP: KB OUT -> RATE IN (1 V/Oct tracked 3rd Oscillator / harmonic FM!)
                {
                    const float kTrackRatio = std::pow(2.0f, (rawRate - 8.0f) * 0.16f);
                    modHz = baseFreq * gmSharedPitch * kTrackRatio;
                }
                else if (patchMode == 1)
                {
                    modHz = std::max(modHz, baseFreq * (0.5f + 1.5f * std::abs(effAtten)));
                }
                modHz = juce::jlimit(0.07f, std::min(1300.0f, 0.30f * sr), modHz);
                const float dMod = modHz * invSr;
                const int modShp = juce::jlimit(0, 8, s.lfoShape[0]); // 0=Sine, 1=Tri, 2=SawUp, 3=Ramp/SawDn, 4=Square, 5=S&H...

                const float mwScale = 1.0f + effModWheel * 1.15f;
                const float pitchModAmt = juce::jlimit(0.0f, 1.0f, std::abs(s.modAmt[0])) * mwScale;
                const float cutModAmt   = juce::jlimit(0.0f, 1.0f, std::abs(s.modAmt[1])) * mwScale;
                const float pwModAmt    = juce::jlimit(0.0f, 1.0f, std::abs(s.modAmt[2])) * mwScale;
                const float envFltAmt   = juce::jlimit(-1.0f, 1.0f, s.modAmt[3]); // Bipolar 911 ENV AMT (-1..+1!)

                // 4. Dual Minimoog / 921B Oscillator Setup + Sub-Sample Hard Sync (Manual p.12: SYNC extends OSC 2 FREQ range!)
                const bool syncOn = (s.oscAWarpMode == Warp_Sync);
                const float o1OctMul = std::pow(2.0f, static_cast<float>(juce::jlimit(-3, 3, s.oscAOct)) + (s.oscASemi + s.oscAFine * 0.01f) / 12.0f);
                const float envToO2St = (patchMode == 4) ? (env0Buf[0] * (18.0f * effAtten)) : 0.0f;
                const float syncSemi = syncOn ? juce::jlimit(-24.0f, 24.0f, s.oscBSemi * 1.45f) : s.oscBSemi;
                const float o2OctMul = std::pow(2.0f, static_cast<float>(juce::jlimit(-3, 3, s.oscBOct)) + (syncSemi + s.oscBFine * 0.01f + envToO2St) / 12.0f);
                const float f1Base = juce::jlimit(18.0f, 0.44f * sr, baseFreq * gmSharedPitch * o1OctMul * gmDrift1);
                const float f2Base = juce::jlimit(18.0f, 0.44f * sr, baseFreq * gmSharedPitch * o2OctMul * gmDrift2);
                const float dP1Base = f1Base * invSr;
                const float dP2Base = f2Base * invSr;
                const int w1 = juce::jlimit(0, 9, s.oscAWt); // 0=TRI, 1=SAW, 2=SQR (50%), 3=NARROW PULSE (25%), 4..9=Moog Hybrids
                const int w2 = juce::jlimit(0, 9, s.oscBWt);
                const float basePw = juce::jlimit(0.08f, 0.92f, s.oscAWtPos);

                // 5. Authentic Moog CP3 Discrete-Transistor Mixer Gains (Manual pp.14-15: >1 o'clock drives warm asymmetric CP3 crunch!)
                const float gO1 = s.oscAOn ? juce::jlimit(0.0f, 1.0f, s.oscALevel) : 0.0f;
                const float gO2 = s.oscBOn ? juce::jlimit(0.0f, 1.0f, s.oscBLevel) : 0.0f;
                const float gNz = (s.noiseOn || s.noiseLevel > 0.01f) ? juce::jlimit(0.0f, 1.0f, s.noiseLevel) * 0.52f : 0.0f;
                const float cp3Drive = 0.85f + juce::jlimit(0.0f, 1.0f, s.fltDrive) * 4.80f
                                     + std::max(0.0f, (gO1 + gO2 + gNz) - 0.50f) * 2.80f;
                const float cp3FbAmt = (patchMode == 2) ? (0.48f + 0.36f * std::abs(effAtten)) : 0.0f;
                const float fmAudioAmt = (patchMode == 1) ? (0.44f + 0.45f * std::abs(effAtten)) : 0.0f;
                // Patch 6: Official Manual pp.29-30 KB VEL OUT -> ATTEN -> CUTOFF IN (bipolar velocity-to-filter!)
                const float velCutOct = (patchMode == 6) ? ((v.velocity - 0.45f) * 4.6f * effAtten) : 0.0f;
                // Patch 7: Official Manual p.22 MOD WAVE OUT -> ATTEN -> VCA AMT IN (Tremolo / Audio-Rate AM!)
                const float vcaAmDepth = (patchMode == 7) ? juce::jlimit(0.0f, 1.0f, std::abs(effAtten)) : 0.0f;
                const float vcaAmSign  = (effAtten < 0.0f) ? -1.0f : 1.0f;

                // 6. Utilities -6 dB/oct Static High-Pass Filter + 904A 24 dB/oct Transistor Ladder Filter!
                const float hpHz = juce::jlimit(18.0f, 2400.0f, s.flt2Cutoff);
                const float hpAlpha = std::exp(-6.2831853f * hpHz * invSr);
                const float ktOct = (static_cast<float>(v.midiNote) - 60.0f) / 12.0f;
                const float ktMul = std::pow(2.0f, ktOct * juce::jlimit(0.0f, 1.0f, s.fltKeytrack));
                // Map APVTS flt_res (0.0..0.90) to normalized 0..1: Manual p.17 self-oscillating 1V/Oct sine + natural Moog ladder bass dip!
                const float resNorm = juce::jlimit(0.0f, 1.0f, s.fltRes * (1.0f / 0.90f));
                const float ladComp = 1.0f + 0.42f * resNorm;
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
                    const float shCutOct = (patchMode == 3) ? (shVal * (2.4f * effAtten)) : 0.0f;
                    const float cutOct = env0Buf[i] * envFltAmt * 5.2f + modSig * cutModAmt * 3.2f + shCutOct + velCutOct;
                    const float effCut = juce::jlimit(16.0f, std::min(19800.0f, 0.42f * sr), s.fltCutoff * ktMul * std::exp2(cutOct));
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
                        env0Buf[i] = std::max(env0Buf[i], kbGate * 0.90f);
                    }

                    // Patch 7 (Manual p.22): MOD WAVE OUT -> VCA AMT IN (Tremolo at LFO rates, Ring-AM at audio rates!)
                    float vcaAmMul = 1.0f;
                    if (vcaAmDepth > 0.01f)
                    {
                        const float mPol = modSig * vcaAmSign;
                        // In DRONE mode, behaves as true bipolar/AM VCA; in ENV/KB RLS, multiplies VCA cleanly!
                        vcaAmMul = (vcaMode == 2) ? (1.0f - vcaAmDepth + vcaAmDepth * mPol)
                                                  : (1.0f - vcaAmDepth * 0.72f * (0.5f - 0.5f * mPol));
                    }

                    const float outS = dcY * outScale * vcaAmMul;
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
            // === DEDICATED 2024–2025 ARTURIA POLYBRUTE 12 (MANUAL v3.1.0) — 12-VOICE ANALOG MORPHING ENGINE (Model_Brute12!) ===
            // Official Arturia PolyBrute 12 User Manual v3.1.0 Circuit Architecture:
            //   1) Dual Brute VCOs (Continuous Saw <-> Tri <-> Square/PWM) + ADAA METALIZER (Legacy Tri OR Level All-Waves, p.93!)
            //      + VCO2->VCO1 FM (p.26) + Continuous Soft->Hard Sync 2 > 1 (VCO2 master -> VCO1 slave, p.25!) + -1 Oct Sine Sub + Colored Noise
            //   2) Dual 2x-Oversampled Analog Filters + Hardwired Filter FM (p.33!):
            //        - Filter 1 (Brown): 12 dB/oct Continuous-Morph STEINER-PARKER (LP <-> Notch <-> HP <-> BP) + BRUTE FACTOR + VCO2->VCF1 FM!
            //        - Filter 2 (Teal):  24 dB/oct Gain-Compensated Self-Oscillating LADDER + DISTO + Noise->VCF2 FM!
            //        - Continuous SERIES <-> PARALLEL routing + 4 Official Stereo Spread Modes (Ladder-L / Steiner-R in Parallel, p.36!)
            //   3) All 7 LFO 1/2 Waveforms up to 100 Hz (p.27-28) + MORPH (A <-> B) + 3D MORPHEE XYZ + FULLTOUCH MPE (Poly / FullTouch / FT+Z + CC#74!)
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

                // 1. Live A <-> B MORPH Macro + 3D MORPHEE XYZ Pad + FULLTOUCH MPE (Poly / FullTouch / FT+Z + CC#74!)
                const float morphY   = (juce::jlimit(0.0f, 1.0f, s.macros[1]) - 0.5f) * 2.0f; // Morphee Y (-1..+1)
                const float morphZ   = juce::jlimit(0.0f, 1.0f, s.macros[2]);                 // Morphee Z Pressure (0..1)
                const int ftMode     = juce::jlimit(0, 2, s.flt2Mode);                        // 0=Poly AT, 1=FullTouch, 2=FullTouch+Z
                const float rawPress = std::max(aftertouch, v.mpePressureSmooth);
                // FullTouch (Mode 1/2, Manual p.43) uses extended key-travel sensitivity curve!
                const float ftCurve  = (ftMode >= 1) ? std::pow(juce::jlimit(0.0f, 1.0f, rawPress), 0.72f) : rawPress;
                const float effTouch = juce::jlimit(0.0f, 1.0f, ftCurve + morphZ * (ftMode == 2 ? 0.85f : 0.65f));
                const float ftAmt    = juce::jlimit(0.0f, 1.0f, s.fltFat);
                const float mpeYSlide= juce::jlimit(0.0f, 1.0f, std::max(mpeMasterSlide, v.mpeSlideSmooth));

                // LFO 1 & LFO 2 — All 7 Official PolyBrute 12 Waveforms (Manual p.27-28: 0.02..100 Hz!)
                // 0=Sine, 1=Tri, 2=Square, 3=Rev Saw, 4=Saw Up, 5=S&H, 6=Slewed Random
                auto mapPbLfoHz = [](float r) noexcept -> float
                {
                    return (r <= 16.0f) ? juce::jlimit(0.02f, 16.0f, r) : juce::jlimit(16.0f, 100.0f, 16.0f * std::pow(2.0f, (r - 16.0f) * 0.295f));
                };
                const float lfo1Hz = mapPbLfoHz(s.lfoRate[0]);
                const float lfo2Hz = mapPbLfoHz(s.lfoRate[1]);
                const int lfo1Shp = juce::jlimit(0, 6, s.lfoShape[0]);
                const int lfo2Shp = juce::jlimit(0, 6, s.lfoShape[1]);
                float lfo1Ph = v.dx7Phase[0];
                float lfo2Ph = v.dx7Phase[1];
                float lfo1Sh = v.vlApPrev;
                float lfo2Sh = v.vlApState;
                const float lfo1Next = lfo1Ph + lfo1Hz * invSr * static_cast<float>(activeLen);
                const float lfo2Next = lfo2Ph + lfo2Hz * invSr * static_cast<float>(activeLen);
                if (lfo1Next >= 1.0f)
                {
                    v.rngState = v.rngState * 1664525u + 1013904223u;
                    lfo1Sh = (static_cast<float>(v.rngState >> 16) / 32768.0f) - 1.0f;
                }
                if (lfo2Next >= 1.0f)
                {
                    v.rngState = v.rngState * 1664525u + 1013904223u;
                    lfo2Sh = (static_cast<float>(v.rngState >> 16) / 32768.0f) - 1.0f;
                }
                auto evalPbLfo = [&](int shp, float ph, float sh) noexcept -> float
                {
                    if (shp == 0) return trig.sin01(ph);
                    if (shp == 1) return (ph < 0.25f) ? (4.0f * ph) : ((ph < 0.75f) ? (2.0f - 4.0f * ph) : (4.0f * ph - 4.0f));
                    if (shp == 2) return (ph < 0.5f) ? 1.0f : -1.0f;
                    if (shp == 3) return 1.0f - 2.0f * ph; // Reverse Saw
                    if (shp == 4) return 2.0f * ph - 1.0f; // Saw Up
                    if (shp == 5) return sh;               // Sample & Hold
                    return sh * (0.35f + 0.65f * trig.sin01(ph * 0.5f)); // Slewed Random
                };
                const float lfo1Val = evalPbLfo(lfo1Shp, lfo1Ph, lfo1Sh);
                const float lfo2Val = evalPbLfo(lfo2Shp, lfo2Ph, lfo2Sh);
                v.dx7Phase[0] = lfo1Next - std::floor(lfo1Next);
                v.dx7Phase[1] = lfo2Next - std::floor(lfo2Next);
                v.vlApPrev    = lfo1Sh;
                v.vlApState   = lfo2Sh;

                const float morph = juce::jlimit(0.0f, 1.0f, s.oscABlend + lfo2Val * 0.06f * std::abs(s.modAmt[1]));
                const float modEnv = envVal[2] * juce::jlimit(-1.0f, 1.0f, s.modAmt[2]);

                // 2. Subtle 12-Voice "Analog Accuracy" Tolerance (0 when DRIFT=0 for exact concert pitch!)
                const float vnt = juce::jlimit(0.0f, 1.0f, s.vintageDrift);
                const float driftOsc = trig.sin01(v.vintageDriftPhase);
                const float pbDrift1 = std::pow(2.0f, (v.vintagePitchSeed * 6.0f * vnt + driftOsc * 2.0f * vnt) / 1200.0f);
                const float pbDrift2 = std::pow(2.0f, (-v.vintagePitchSeed * 6.5f * vnt - driftOsc * 1.8f * vnt) / 1200.0f);
                const float pbSharedPitch = mpeBendRatio * defaultVibRatio;

                // FullTouch expressive vibrato + morph B harmonic shift on VCO 2!
                const float ftVibSt = lfo1Val * effTouch * ftAmt * 0.34f;
                const float o1Mul = std::pow(2.0f, static_cast<float>(s.oscAOct) + (s.oscASemi + s.oscAFine * 0.01f + ftVibSt) / 12.0f);
                const float morphDetCent = morph * 16.0f;
                const float o2Mul = std::pow(2.0f, static_cast<float>(s.oscBOct) + (s.oscBSemi + (s.oscBFine + morphDetCent) * 0.01f + ftVibSt) / 12.0f);
                const float f1 = juce::jlimit(18.0f, 0.44f * sr, baseFreq * pbSharedPitch * o1Mul * pbDrift1);
                const float f2 = juce::jlimit(18.0f, 0.44f * sr, baseFreq * pbSharedPitch * o2Mul * pbDrift2);
                const float dP1Base = f1 * invSr;
                const float dP2Base = f2 * invSr;
                const float dPSub   = juce::jlimit(1e-5f, 0.44f, f2 * 0.5f * invSr);

                // 3. Continuous VCO 1 & VCO 2 Wave Blend + METALIZER (Legacy Tri OR Level All-Waves, Manual p.93!) + FM 2>1 + Sync 2>1!
                const float w1Pos = juce::jlimit(0.0f, 1.0f, s.oscAWtPos + morph * 0.22f);
                const float w2Pos = juce::jlimit(0.0f, 1.0f, s.oscBWtPos + morph * 0.18f);
                const float metalAmt = juce::jlimit(0.0f, 1.0f, s.oscAWarpAmt + morph * 0.32f + modEnv * 0.45f + effTouch * ftAmt * 0.35f);
                const bool  metalAllWaves = s.subDirect; // Manual p.93: 0=Legacy (Triangle only), 1=Level (All VCO 1 waves folded!)
                const float fmAmt    = juce::jlimit(0.0f, 1.0f, s.oscBWarpAmt + morph * 0.18f);
                const float syncAmt  = juce::jlimit(0.0f, 1.0f, s.oscADetune); // Continuous 0..1 Soft->Hard Sync 2 > 1 (VCO2 master -> VCO1 slave!)

                const float gO1  = s.oscAOn ? juce::jlimit(0.0f, 1.0f, s.oscALevel) : 0.0f;
                const float gO2  = s.oscBOn ? juce::jlimit(0.0f, 1.0f, s.oscBLevel) : 0.0f;
                const float gSub = (s.subOn || s.subLevel > 0.01f) ? juce::jlimit(0.0f, 1.0f, s.subLevel) * 0.55f : 0.0f;
                const float gNz  = (s.noiseOn || s.noiseLevel > 0.01f) ? juce::jlimit(0.0f, 1.0f, s.noiseLevel) * 0.40f : 0.0f;
                const float nzColor = juce::jlimit(0.0f, 1.0f, s.noisePitch); // 0=Red, 0.5=White, 1.0=Blue!
                const float nzLpA = 1.0f - std::exp(-6.2831853f * (320.0f + nzColor * 14000.0f) * invSr);

                // Hardwired Filter FM (Manual p.33): mod4_amt = VCO 2 > VCF 1 (Steiner), mod5_amt = Noise > VCF 2 (Ladder)!
                const float fltFmVco2Amt = juce::jlimit(0.0f, 1.0f, std::abs(s.modAmt[3]));
                const float fltFmNzAmt   = juce::jlimit(0.0f, 1.0f, std::abs(s.modAmt[4]));

                // 4. Dual 2x-Oversampled Analog Filters (Keytrack centered at Middle E = MIDI 64 per Manual p.31!):
                //    Filter 1 (Brown): 12 dB/oct Continuous-Morph STEINER-PARKER (LP <-> Notch <-> HP <-> BP)
                //    Filter 2 (Teal):  24 dB/oct Gain-Compensated Self-Oscillating LADDER + DISTO!
                const float ktOct = (static_cast<float>(v.midiNote) - 64.0f) / 12.0f;
                const float ktMul = std::pow(2.0f, ktOct * juce::jlimit(0.0f, 1.0f, s.fltKeytrack));
                const float vcfEnvAmt = juce::jlimit(-1.0f, 1.0f, s.modAmt[0]);
                const float lfoCutAmt = juce::jlimit(-1.0f, 1.0f, s.modAmt[1]);
                const float sharedCutOct = envVal[1] * vcfEnvAmt * 4.5f + lfo1Val * lfoCutAmt * 1.8f
                                         + morphY * 2.2f + effTouch * ftAmt * 2.8f + mpeYSlide * 2.2f;

                const float stCutHz = juce::jlimit(24.0f, std::min(19600.0f, 0.42f * sr),
                                                   s.fltCutoff * ktMul * std::exp2(sharedCutOct + morph * 1.55f));
                const float ldCutHz = juce::jlimit(24.0f, std::min(19600.0f, 0.42f * sr),
                                                   s.flt2Cutoff * ktMul * std::exp2(sharedCutOct - morph * 0.35f));

                // Steiner-Parker continuous mode morph: 0.0..0.08=Pure LP, 0.33=Notch, 0.67=HP, 1.0=BP (+ MPE Y-axis expression!)
                const float stMode = juce::jlimit(0.0f, 1.0f, s.oscBBlend + morph * 0.42f + modEnv * 0.20f + mpeYSlide * 0.25f);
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
                const float stDamp = juce::jlimit(0.08f, 1.85f, 1.68f - 1.58f * std::pow(stRes, 0.72f));

                const float gLd = std::tan(3.14159265f * ldCutHz / (2.0f * sr));
                const float ldATarget = gLd / (1.0f + gLd);
                const float invLen = 1.0f / static_cast<float>(std::max(1, activeLen));
                float gSt = (v.smoothCtrlA < 0.0f) ? gStTarget : v.smoothCtrlA;
                float ldA = (v.smoothCtrlB < 0.0f) ? ldATarget : v.smoothCtrlB;
                const float dGSt = (gStTarget - gSt) * invLen;
                const float dLdA = (ldATarget - ldA) * invLen;
                // Manual p.33: VCF 2 Ladder is GAIN-COMPENSATED (zero low-end loss!) & cleanly self-oscillates when Res >= 0.84!
                const float ldResNorm = juce::jlimit(0.0f, 1.0f, s.flt2Res * (1.0f / 0.90f));
                const float ldK = ldResNorm * 4.55f;
                const float ldComp = 1.0f + 0.68f * ldResNorm * (0.50f + 0.50f * ldResNorm);
                const float ldDrv = 1.0f + juce::jlimit(0.0f, 1.0f, s.flt2Drive) * 2.2f;
                const float pbFmKls = fmAmt / (1.0f + (f1 + f2) / (0.24f * sr));
                const float pbNoiseNorm = std::sqrt(sr * (1.0f / 48000.0f));

                // BRUTE FACTOR internal feedback (warm growl to roaring analog self-saturation!)
                const float bruteFb = juce::jlimit(0.0f, 1.0f, s.fltDrive + morph * 0.16f + morphZ * 0.25f) * 0.72f;
                const float parMix  = juce::jlimit(0.0f, 1.0f, s.fltMix); // 0=Series (Steiner->Ladder), 1=Parallel!
                const float spread  = juce::jlimit(0.0f, 1.0f, s.oscAWidth + morph * 0.15f);

                // Official Manual p.36 Stereo Spread Modes (flt_mode 0..3):
                //   0=Voice+Filter Pan (Ladder-Left / Steiner-Right in Parallel!), 1=Voice Pan Only,
                //   2=Distrib Centered (0,+1,-1,0,+0.5,-0.5...), 3=Distrib Gradual (-1,-0.6,-0.2,+0.2,+0.6,+1...)!
                const int stereoMode = juce::jlimit(0, 3, s.fltMode);
                static constexpr float kPb12Pan[12]   = {  0.00f, -0.76f, +0.76f, -0.50f, +0.50f, -0.26f, +0.26f, -0.64f, +0.64f, -0.38f, +0.38f, +0.84f };
                static constexpr float kPb12Ctr[12]   = {  0.00f, +1.00f, -1.00f,  0.00f, +0.50f, -0.50f,  0.00f, +1.00f, -1.00f,  0.00f, +0.50f, -0.50f };
                static constexpr float kPb12Grad[12]  = { -1.00f, -0.60f, -0.20f, +0.20f, +0.60f, +1.00f, -1.00f, -0.60f, -0.20f, +0.20f, +0.60f, +1.00f };
                const float rawVPan = (stereoMode == 2) ? kPb12Ctr[vIdx % 12u]
                                    : ((stereoMode == 3) ? kPb12Grad[vIdx % 12u] : kPb12Pan[vIdx % 12u]);
                const float vPan = rawVPan * spread * 0.56f;
                const float panL = 1.0f - std::max(0.0f, vPan);
                const float panR = 1.0f + std::min(0.0f, vPan);
                const float dcAlpha = std::exp(-6.2831853f * 18.0f * invSr);
                const float ftAmp = 1.0f + effTouch * ftAmt * (ftMode == 2 ? 0.34f : 0.25f);
                const float outScale = 1.40f * ftAmp / (1.0f + bruteFb * 0.35f + (ldDrv - 1.0f) * 0.18f);

                // Signature Arturia Multi-Fold Wavefolder ("METALIZER") with Exact Analytical First-Order ADAA!
                auto foldTri = [](float x) noexcept -> float
                {
                    x = x - 4.0f * std::floor((x + 1.0f) * 0.25f);
                    if (x > 1.0f) return 2.0f - x;
                    if (x < -1.0f) return -2.0f - x;
                    return x;
                };
                auto foldTriAd = [](float x) noexcept -> float
                {
                    float u = x - 4.0f * std::floor((x + 2.0f) * 0.25f);
                    float a = std::abs(u);
                    return (a <= 1.0f) ? (0.5f * a * a) : (1.0f - 0.5f * (2.0f - a) * (2.0f - a));
                };
                float metalPrevX = v.smoothCtrlC;
                float prevRawIn  = v.smoothCtrlD;
                float prevLadIn  = v.ssmPrevIn;
                auto applyAdaaFold = [&](float sig, float metal) noexcept -> float
                {
                    if (metal < 0.008f) { metalPrevX = sig; return sig; }
                    const float x = sig * (1.0f + metal * 4.8f);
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

                    // VCO 2 Continuous Saw <-> Tri <-> Square (+ -1 Oct Sine Sub per Manual p.26!)
                    const float saw2 = 2.0f * ph2 - 1.0f - polyBlep(ph2, dP2Base);
                    const float tri2 = (ph2 < 0.25f) ? (4.0f * ph2) : ((ph2 < 0.75f) ? (2.0f - 4.0f * ph2) : (4.0f * ph2 - 4.0f));
                    float sq2 = (ph2 < 0.5f ? 1.0f : -1.0f) + polyBlep(ph2, dP2Base);
                    float p2h = ph2 - 0.5f; if (p2h < 0.0f) p2h += 1.0f;
                    sq2 -= polyBlep(p2h, dP2Base);
                    const float o2Raw = (w2Pos < 0.5f)
                        ? (saw2 * (1.0f - w2Pos * 2.0f) + tri2 * (w2Pos * 2.0f))
                        : (tri2 * (1.0f - (w2Pos - 0.5f) * 2.0f) + sq2 * ((w2Pos - 0.5f) * 2.0f) * 0.85f);
                    const float subS = (gSub > 0.001f) ? (trig.sin01(phSub) * gSub) : 0.0f;
                    // Manual p.26: VCO 2 output + Sub can modulate VCO 1 (FM 2>1) & VCF 1 (VCO 2 > VCF 1)!
                    const float o2ModBus = o2Raw + subS * 0.65f;

                    // VCO 1 Continuous Saw <-> Triangle <-> Square/PWM (+ FM 2>1 + ADAA Metalizer Legacy or Level All-Waves!)
                    const float fmPh = (pbFmKls > 0.004f) ? (ph1 + o2ModBus * pbFmKls * 0.34f) : ph1;
                    const float ph1E = fmPh - std::floor(fmPh);
                    const float saw1 = 2.0f * ph1E - 1.0f - polyBlep(ph1E, dP1Base);
                    const float tri1Base = (ph1E < 0.25f) ? (4.0f * ph1E) : ((ph1E < 0.75f) ? (2.0f - 4.0f * ph1E) : (4.0f * ph1E - 4.0f));
                    const float tri1 = metalAllWaves ? tri1Base : applyAdaaFold(tri1Base, metalAmt);
                    const float pw1  = juce::jlimit(0.12f, 0.88f, 0.50f - morph * 0.22f + lfo2Val * 0.14f);
                    float sq1 = (ph1E < pw1 ? 1.0f : -1.0f) + polyBlep(ph1E, dP1Base);
                    float p1h = ph1E - pw1; if (p1h < 0.0f) p1h += 1.0f;
                    sq1 = (sq1 - polyBlep(p1h, dP1Base) - (2.0f * pw1 - 1.0f)) * 0.85f;
                    const float o1Wave = (w1Pos < 0.5f)
                        ? (saw1 * (1.0f - w1Pos * 2.0f) + tri1 * (w1Pos * 2.0f))
                        : (tri1 * (1.0f - (w1Pos - 0.5f) * 2.0f) + sq1 * ((w1Pos - 0.5f) * 2.0f));
                    // Manual p.93: Legacy folds Triangle only; Level (All-Waves) folds the entire VCO 1 waveform mix!
                    const float o1Raw = metalAllWaves ? applyAdaaFold(o1Wave, metalAmt) : o1Wave;

                    float nzUnit = 0.0f;
                    if (gNz > 0.001f || fltFmNzAmt > 0.004f || ldResNorm > 0.84f)
                    {
                        rng = rng * 1664525u + 1013904223u;
                        const float wn = ((static_cast<float>(rng >> 8) * (1.0f / 8388608.0f)) - 1.0f) * pbNoiseNorm;
                        nzLp += nzLpA * (wn - nzLp);
                        const float blue = (wn - nzPrev) * 0.65f; nzPrev = wn;
                        nzUnit = (nzColor < 0.5f) ? (nzLp * (1.0f - nzColor * 2.0f) + wn * (nzColor * 2.0f))
                                                  : (wn * (1.0f - (nzColor - 0.5f) * 2.0f) + blue * ((nzColor - 0.5f) * 2.0f));
                    }
                    const float nz = nzUnit * gNz;

                    // Hardwired Audio-Rate Filter FM (Manual p.33: VCO 2 > VCF 1 & Noise > VCF 2 — fast exponential cutoff sweep!)
                    float gStEff = gSt;
                    if (fltFmVco2Amt > 0.004f)
                    {
                        const float xSt = o2ModBus * fltFmVco2Amt * 4.25f;
                        gStEff = juce::jlimit(0.0005f, 1.45f, gSt * std::max(0.10f, 1.0f + xSt + 0.58f * xSt * xSt));
                    }
                    const float stA1 = 1.0f / (1.0f + gStEff * (gStEff + stDamp));
                    const float stA2 = gStEff * stA1;
                    const float stA3 = gStEff * stA2;
                    float ldAEff = ldA;
                    if (fltFmNzAmt > 0.004f)
                    {
                        const float xLd = nzUnit * fltFmNzAmt * 2.85f;
                        ldAEff = juce::jlimit(0.001f, 0.88f, ldA * std::max(0.12f, 1.0f + xLd + 0.52f * xLd * xLd));
                    }

                    // Mixer + Internal BRUTE FACTOR Feedback!
                    const float rawIn = fastTanh(((o1Raw * gO1 + o2Raw * gO2 + subS + nz) * 0.52f) + fbTap * bruteFb);

                    // 2x-Oversampled Filter 1: STEINER-PARKER 12dB Continuous Morph
                    const float stOs[2] = { 0.5f * (prevRawIn + rawIn), rawIn }; prevRawIn = rawIn;
                    float ySteiner = 0.0f;
                    for (int os = 0; os < 2; ++os)
                    {
                        const float xi = stOs[os];
                        const float v3 = xi - st2;
                        const float v1 = stA1 * st1 + stA2 * v3;
                        const float v2 = st2 + stA2 * st1 + stA3 * v3;
                        const float nlS = std::min(0.32f, gStEff * 0.12f * (v1 * v1 / (1.0f + 0.5f * v1 * v1)));
                        st1 = (2.0f * v1 - st1) * (1.0f - nlS); st2 = 2.0f * v2 - st2;
                        const float hp = xi - stDamp * v1 - v2;
                        ySteiner += 0.5f * (wLp * v2 + wHp * hp + wBp * v1);
                    }

                    // 2x-Oversampled Filter 2: Gain-Compensated Self-Oscillating 24dB Transistor LADDER (lean 12-voice CPU!)
                    const float thermalSeed = (ldResNorm > 0.84f) ? (nzUnit * 4.5e-3f) : 0.0f;
                    const float ladIn = fastTanh((ySteiner * (1.0f - parMix) + rawIn * parMix + thermalSeed) * ldDrv);
                    const float ldOs[2] = { 0.5f * (prevLadIn + ladIn), ladIn }; prevLadIn = ladIn;
                    float yLadder = 0.0f;
                    for (int os = 0; os < 2; ++os)
                    {
                        const float u = fastTanh(ldOs[os] - ldK * fastTanh(l3 * 1.04f));
                        const float v0 = (u  - l0) * ldAEff; const float t0 = v0 + l0; l0 = t0 + v0;
                        const float v1 = (t0 - l1) * ldAEff; const float t1 = v1 + l1; l1 = t1 + v1;
                        const float v2 = (t1 - l2) * ldAEff; const float t2 = v2 + l2; l2 = t2 + v2;
                        const float v3 = (t2 - l3) * ldAEff; const float t3 = v3 + l3; l3 = t3 + v3;
                        yLadder += 0.5f * t3;
                    }
                    yLadder *= ldComp;

                    // Stereo Filter Spread (Manual p.36: Mode 0 Parallel pans LADDER LEFT & STEINER RIGHT!)
                    const float fltSep = (stereoMode == 0) ? (parMix * spread * 0.55f) : 0.0f;
                    const float sigL = (yLadder * (1.0f - parMix) + (yLadder * (0.50f + fltSep) + ySteiner * (0.50f - fltSep)) * parMix) * panL;
                    const float sigR = (yLadder * (1.0f - parMix) + (yLadder * (0.50f - fltSep) + ySteiner * (0.50f + fltSep)) * parMix) * panR;
                    fbTap = fastTanh(0.5f * (sigL + sigR) * 1.25f);

                    dcYL = sigL - dcXL + dcAlpha * dcYL; dcXL = sigL;
                    dcYR = sigR - dcXR + dcAlpha * dcYR; dcXR = sigR;
                    toFltL[i] = dcYL * outScale;
                    toFltR[i] = dcYR * outScale;

                    // Advance VCO 2 (master) & VCO 1 (slave with Authentic PolyBrute 12 Continuous Sync 2 > 1 per Manual p.25!)
                    ph2 += dP2Base;
                    bool wrap2 = false;
                    if (ph2 >= 1.0f) { ph2 -= 1.0f; wrap2 = true; }
                    if (syncAmt > 0.02f && wrap2)
                    {
                        const float targetPh1 = std::min(0.99f, ph2 * (dP1Base / std::max(1e-5f, dP2Base)));
                        ph1 = ph1 * (1.0f - syncAmt) + targetPh1 * syncAmt;
                    }
                    else
                    {
                        ph1 += dP1Base;
                        if (ph1 >= 1.0f) ph1 -= 1.0f;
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

                // Firmware v2.5/v4.14 Built-In Micro-Tuning Tables (Manual p.28: lfo3_shape 0..8, defaults to 0=12-TET!)
                // 0=12-TET, 1=Prime(5), 2=Harmonic(6, 432Hz), 3=Indian Shruti, 4=Ptolemy Just(7),
                // 5=Chinese Bianzhong(12), 6=Turkish 5-Limit(7), 7=Slendro/Pelog, 8=Carlos Super Just(12)!
                float bsBaseFreq = baseFreq;
                const int tuneTbl = juce::jlimit(0, 8, s.lfoShape[2]);
                if (tuneTbl > 0)
                {
                    const int relNote = v.midiNote - 60;
                    const int octShift = (relNote >= 0) ? (relNote / 12) : ((relNote - 11) / 12);
                    const int pc = ((relNote % 12) + 12) % 12;
                    float ratio = 1.0f;
                    if (tuneTbl == 1) // Prime pentatonic (9/8, 5/4, 3/2, 5/3, 2/1)
                    {
                        static constexpr float kR[12] = { 1.0f, 1.0625f, 1.125f, 1.1875f, 1.25f, 1.3333f, 1.4063f, 1.5f, 1.5833f, 1.6667f, 1.7778f, 1.875f };
                        ratio = kR[pc];
                    }
                    else if (tuneTbl == 2) // Harmonic Series 432Hz (6..12)
                    {
                        static constexpr float kR[12] = { 1.0f, 1.0625f, 1.125f, 1.1875f, 1.25f, 1.3125f, 1.375f, 1.5f, 1.625f, 1.75f, 1.875f, 1.9375f };
                        ratio = kR[pc] * (432.0f / 440.0f);
                    }
                    else if (tuneTbl == 3) // Indian Shruti 22-step subset
                    {
                        static constexpr float kR[12] = { 1.0f, 1.0535f, 1.125f, 1.1852f, 1.25f, 1.3333f, 1.4063f, 1.5f, 1.5802f, 1.6667f, 1.7778f, 1.875f };
                        ratio = kR[pc];
                    }
                    else if (tuneTbl == 4) // Ptolemy Intense Diatonic (Zarlino)
                    {
                        static constexpr float kR[12] = { 1.0f, 1.0667f, 1.125f, 1.2f, 1.25f, 1.3333f, 1.4063f, 1.5f, 1.6f, 1.6667f, 1.8f, 1.875f };
                        ratio = kR[pc];
                    }
                    else if (tuneTbl == 5) // Chinese Bianzhong bells (cents from Manual p.28)
                    {
                        static constexpr float kC[12] = { 0.0f, 104.0f, 204.0f, 308.0f, 408.0f, 520.0f, 624.0f, 720.0f, 820.0f, 916.0f, 1012.0f, 1144.0f };
                        ratio = std::pow(2.0f, kC[pc] / 1200.0f);
                    }
                    else if (tuneTbl == 6) // Turkish 5-Limit Harmonic Minor Inverse (16/15, 5/4, 4/3, 3/2, 5/3, 16/9, 2/1)
                    {
                        static constexpr float kR[12] = { 1.0f, 1.0667f, 1.125f, 1.2f, 1.25f, 1.3333f, 1.4222f, 1.5f, 1.6f, 1.6667f, 1.7778f, 1.8963f };
                        ratio = kR[pc];
                    }
                    else if (tuneTbl == 7) // Dan Schmidt Slendro/Pelog
                    {
                        static constexpr float kC[12] = { 0.0f, 130.0f, 240.0f, 370.0f, 505.0f, 670.0f, 760.0f, 890.0f, 985.0f, 1085.0f, 1140.0f, 1180.0f };
                        ratio = std::pow(2.0f, kC[pc] / 1200.0f);
                    }
                    else // 8: Wendy Carlos Super Just (17/16, 9/8, 6/5, 5/4, 4/3, 11/8, 3/2, 13/8, 5/3, 7/4, 15/8, 2/1)
                    {
                        static constexpr float kR[12] = { 1.0f, 1.0625f, 1.125f, 1.2f, 1.25f, 1.3333f, 1.375f, 1.5f, 1.625f, 1.6667f, 1.75f, 1.875f };
                        ratio = kR[pc];
                    }
                    bsBaseFreq = 261.625565f * std::pow(2.0f, static_cast<float>(octShift)) * ratio;
                }

                // Firmware v4.14 Glide Divergence (Manual p.18: OSC 2 glides 1x..6x slower than OSC 1 when osca_detune > 0!)
                const float glideDiv = juce::jlimit(0.0f, 1.0f, s.oscADetune);
                float osc2BaseFreq = bsBaseFreq;
                if (glideDiv > 0.01f && s.glideTime > 0.002f)
                {
                    if (v.smoothCtrlC < 10.0f) v.smoothCtrlC = bsBaseFreq;
                    const float divTau = std::max(0.005f, s.glideTime * (1.0f + glideDiv * 5.0f));
                    const float gAlpha = 1.0f - std::exp(-static_cast<float>(activeLen) / (divTau * sr));
                    v.smoothCtrlC += gAlpha * (bsBaseFreq - v.smoothCtrlC);
                    osc2BaseFreq = v.smoothCtrlC;
                }
                else
                {
                    v.smoothCtrlC = bsBaseFreq;
                }

                // Firmware v4.14 Envelope Retriggering Loop (lfo3_mode==1, r-1) & Fixed Duration Sustain (lfo3_mode==2, d-1, Manual p.18!)
                const int envExtMode = juce::jlimit(0, 2, s.lfoMode[2]);
                const float blkSec = static_cast<float>(activeLen) * invSr;
                v.smoothCtrlD += blkSec;
                float bsModEnv = envVal[1];
                if (envExtMode == 1 && v.held) // r-1: Mod Env retriggers/loops at Attack+Decay rate while held!
                {
                    const float loopPeriod = std::max(0.045f, s.envA[1] + s.envD[1]);
                    const float ph = std::fmod(v.smoothCtrlD, loopPeriod) / loopPeriod;
                    const float aFrac = juce::jlimit(0.04f, 0.85f, s.envA[1] / loopPeriod);
                    bsModEnv = (ph < aFrac) ? (ph / aFrac) : (1.0f - (ph - aFrac) / std::max(0.05f, 1.0f - aFrac));
                }
                else if (envExtMode == 2) // d-1: Fixed-Duration Sustain moves automatically to Release after Decay duration!
                {
                    const float fixedDur = juce::jlimit(0.035f, 1.20f, s.envD[0]);
                    if (v.smoothCtrlD > fixedDur)
                    {
                        const float relT = std::max(0.015f, s.envR[0]);
                        const float fade = std::exp(-(v.smoothCtrlD - fixedDur) / relT);
                        for (int i = 0; i < activeLen; ++i) env0Buf[i] *= fade;
                        bsModEnv *= fade;
                    }
                }

                // Dedicated Bass Station II Dual LFOs (Manual p.19: 0.05..190 Hz + 4 Waveforms + LFO Slew via oscb_detune!)
                auto mapBsLfoHz = [](float r) noexcept -> float
                {
                    return (r <= 12.0f) ? juce::jlimit(0.05f, 12.0f, r) : juce::jlimit(12.0f, 190.0f, 12.0f * std::pow(2.0f, (r - 12.0f) * 0.305f));
                };
                const float lfo1Hz = mapBsLfoHz(s.lfoRate[0]);
                const float lfo2Hz = mapBsLfoHz(s.lfoRate[1]);
                const int l1Shp = juce::jlimit(0, 3, s.lfoShape[0]); // 0=Tri, 1=Falling Saw, 2=Square, 3=S&H
                const int l2Shp = juce::jlimit(0, 3, s.lfoShape[1]);
                float l1Ph = v.dx7Phase[3], l2Ph = v.dx7Phase[4];
                const float l1Next = l1Ph + lfo1Hz * blkSec;
                const float l2Next = l2Ph + lfo2Hz * blkSec;
                if (l1Next >= 1.0f)
                {
                    v.rngState = v.rngState * 1664525u + 1013904223u;
                    v.vlPrevSample = (static_cast<float>(v.rngState >> 16) / 32768.0f) - 1.0f;
                }
                if (l2Next >= 1.0f)
                {
                    v.rngState = v.rngState * 1664525u + 1013904223u;
                    v.vlCurrSample = (static_cast<float>(v.rngState >> 16) / 32768.0f) - 1.0f;
                }
                auto evalBsLfo = [](int shp, float ph, float sh) noexcept -> float
                {
                    if (shp == 0) return (ph < 0.25f) ? (4.0f * ph) : ((ph < 0.75f) ? (2.0f - 4.0f * ph) : (4.0f * ph - 4.0f));
                    if (shp == 1) return 1.0f - 2.0f * ph; // Falling Sawtooth (Manual p.19!)
                    if (shp == 2) return (ph < 0.5f) ? 1.0f : -1.0f;
                    return sh;
                };
                const float rawL1 = evalBsLfo(l1Shp, l1Ph, v.vlPrevSample);
                const float rawL2 = evalBsLfo(l2Shp, l2Ph, v.vlCurrSample);
                const float lfoSlew = juce::jlimit(0.0f, 1.0f, s.oscBDetune); // Manual p.19 LFO Slew (0..1)!
                const float slewA = (lfoSlew > 0.01f) ? (1.0f - std::exp(-blkSec / (0.004f + lfoSlew * 0.22f))) : 1.0f;
                v.dx7Phase[5] += slewA * (rawL1 - v.dx7Phase[5]);
                v.laRingDcL   += slewA * (rawL2 - v.laRingDcL);
                const float bsLfo1 = v.dx7Phase[5];
                const float bsLfo2 = v.laRingDcL;
                v.dx7Phase[3] = l1Next - std::floor(l1Next);
                v.dx7Phase[4] = l2Next - std::floor(l2Next);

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
                const float pwBase   = juce::jlimit(0.06f, 0.94f, s.oscAWtPos + mod[ModDst_OscAWtPos] * 0.45f + bsLfo2 * 0.10f);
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
                const float vcaLim   = juce::jlimit(0.0f, 1.0f, s.flt2Drive); // Manual p.23 VCA: Limiter (0..127)!
                const float oscFltMod= juce::jlimit(0.0f, 1.0f, s.oscBWarpAmt + mod[ModDst_OscBWarp]);
                const float vnt      = juce::jlimit(0.0f, 1.0f, s.vintageDrift);

                // Dedicated BSII Front-Panel Modulation Depths (MOD ENV -> FLT, LFO2 -> FLT, LFO1 -> PITCH, MOD ENV -> PITCH!)
                const float env2FltAmt  = s.modAmt[0]; // Mod1 = MOD ENV -> Filter Cutoff!
                const float lfo2FltAmt  = s.modAmt[1]; // Mod2 = LFO 2   -> Filter Cutoff!
                const float lfo1PitAmt  = s.modAmt[2]; // Mod3 = LFO 1   -> Pitch!
                const float env2PitAmt  = s.modAmt[3]; // Mod4 = MOD ENV -> Pitch!

                // Firmware v4.14 Oscillator Error (Manual p.15: E-0=0c .. E-7=±90c per-keypress random detune!)
                const float errSpan = (vnt <= 0.40f) ? (vnt * 22.0f) : (8.8f + (vnt - 0.40f) * 135.0f);
                const float driftC1 = errSpan * v.laRingDcR + vnt * trig.sin01(v.vintageDriftPhase) * 2.5f;
                const float driftC2 = -errSpan * 0.85f * v.laRingDcR + vnt * trig.sin01(v.vintageDriftPhase + 0.37f) * 2.8f;
                const float modPitSt = lfo1PitAmt * bsLfo1 * 12.0f + env2PitAmt * bsModEnv * 24.0f;
                const float freq1 = juce::jlimit(16.0f, 0.42f * sr,
                    bsBaseFreq * mpeBendRatio * defaultVibRatio
                    * std::pow(2.0f, static_cast<float>(s.oscAOct) + (static_cast<float>(s.oscASemi) + modPitSt + (s.oscAFine + driftC1) * 0.01f) / 12.0f));
                const float freq2 = juce::jlimit(16.0f, 0.42f * sr,
                    osc2BaseFreq * mpeBendRatio * defaultVibRatio
                    * std::pow(2.0f, static_cast<float>(s.oscBOct) + (static_cast<float>(s.oscBSemi) + modPitSt + (s.oscBFine + driftC2) * 0.01f) / 12.0f));
                const float dt1 = freq1 * invSr;
                const float dt2 = freq2 * invSr;

                // Target Filter Cutoff (Hz) & Resonance (with per-sample linear smoothing -> zero zipper!)
                const float keyTrk   = std::pow(std::max(0.125f, bsBaseFreq / 261.6256f), juce::jlimit(0.0f, 1.0f, s.fltKeytrack));
                const float velFlt   = 1.0f + (v.velocity - 0.5f) * 0.35f;
                const float atFlt    = 1.0f + std::max(aftertouch, v.mpePressureSmooth) * 1.65f;
                const float envOct   = env2FltAmt * bsModEnv * 5.2f + lfo2FltAmt * bsLfo2 * 2.8f;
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
                            ? juce::jlimit(24.0f, maxCutHz, cutCur * std::max(0.12f, 1.0f + oscFltMod * 1.85f * fmOs[os]))
                            : cutCur;
                        const float g = std::tan(fmCut * inv2SrPi);

                        if (isAcid)
                        {
                            // Authentic Novation ACID 24dB Diode Ladder Filter (C20 bass-preserving HPF + pure sine self-osc at Res>=0.88!)
                            const float resN = juce::jlimit(0.0f, 1.0f, resCur * (1.0f / 0.90f));
                            const float k = resN * 4.65f;
                            rng = rng * 1664525u + 1013904223u;
                            const float tSeed = (resN > 0.85f) ? (((static_cast<float>(rng >> 16) / 32768.0f) - 1.0f) * 3.8e-3f) : 0.0f;
                            c20Lp += c20Alpha * (s3 - c20Lp);
                            const float fb = fastTanh((s3 - c20Lp) * 1.15f + 0.05f) - 0.05f;
                            const float u  = fastTanh(((xOs[os] + tSeed) * (1.0f + 0.42f * resCur) - k * fb) * 0.95f);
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
                            const float damp = juce::jlimit(0.05f, 1.85f, 1.82f - resCur * (is24dB ? 1.65f : 1.74f));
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

                    // 3. Post-Filter Analog DISTORTION (Manual p.18: pre-VCA 2x-OS asymmetric clip!) + VCA Limiter (Manual p.23!)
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
                    if (vcaLim > 0.01f)
                    {
                        const float limG = 1.0f + vcaLim * 2.8f;
                        yOut = fastTanh(yOut * limG) / (1.0f + vcaLim * 0.85f);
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
            // === DEDICATED 1969 EMS VCS 3 ("THE PUTNEY") MATRIX MODULAR ENGINE (Model_PutneyVCS3 — Official 1970 EMS Users Manual!) ===
            // Authentic British Circuit Architecture (Manual Sections I, III, IV & VII):
            //   1) 3 Classic EMS VCOs: OSC 1 (Shape-only-Sine 3V + Clean Saw 4V), OSC 2 (Var-PW Sqr 4V + Tri-to-Saw 3V..6V),
            //      OSC 3 (Audio 3rd VCO OR 0.025..500 Hz Free-Run Modulator + Manual p.10 Osc2+Osc3 Staircase CV!)
            //   2) 4-Quadrant Diode-Bridge Ring Modulator (Clean <1.5V p-p / Overtone Breakthrough >1.5V + Manual p.13 AC-Coupled Bowing!)
            //   3) Authentic 4-Stage EMS Trapezoid Envelope Shaper w/ Voltage-Controlled DECAY TIME (Column L, 0.4 V/oct -> Patch 5 "Bounce"!)
            //   4) 2x-OS ZDF EMS Diode-Ladder Filter/Oscillator (18dB/oct Mk1 3-Pole OR 24dB/oct Mk2 4-Pole w/ Pure Sine Self-Oscillation!)
            //   5) Inverted-Trapezoid Stereo Output Amp Cross-Fade (Columns O/P, Manual p.18 / Patch 3) + Dual-Mode mA Meter (CTRL vs SIG)!
            else if (s.synthModel == Model_PutneyVCS3)
            {
                const float invSr = 1.0f / std::max(8000.0f, sr);
                const float inv2SrPi = 3.14159265f / (2.0f * std::max(8000.0f, sr));
                const auto& trig = FastTrigLUT::get();

                // 2-Axis Joystick X/Y (-1..+1) scaled by RANGE X/Y knobs!
                const float joyX = (juce::jlimit(0.0f, 1.0f, s.macros[0]) * 2.0f - 1.0f) * juce::jlimit(0.0f, 1.0f, s.macros[2]);
                const float joyY = (juce::jlimit(0.0f, 1.0f, s.macros[1]) * 2.0f - 1.0f) * juce::jlimit(0.0f, 1.0f, s.macros[3]);

                // 16x16 Pin Matrix live patch amounts (mod1..mod8!)
                const float pinTrapToFlt  = s.modAmt[0]; // Trap -> Filter Freq
                const float pinOsc3ToFlt  = s.modAmt[1]; // Osc 3 -> Filter Freq
                const float pinOsc3ToPit  = s.modAmt[2]; // Osc 3 -> Osc 1/2 Pitch
                const float pinOsc2Fm1    = s.modAmt[3]; // Osc 2 -> Osc 1 Audio-Rate FM
                const float pinNoiseToFlt = s.modAmt[4]; // Noise -> Filter Cutoff FM
                const float pinJoyXToPit  = s.modAmt[5]; // Stick X -> Pitch / Osc 2 Freq
                const float pinJoyYToFlt  = s.modAmt[6]; // Stick Y -> Filter Freq / Res
                const float pinTrapToRvRm = s.modAmt[7]; // Trap -> Ring Mod / Spring CV

                const bool  osc3IsLfo  = s.subDirect;    // false = Audio 3rd VCO, true = Free-Run LFO/Mod (0.025..500 Hz)!
                const bool  is24dBMk2  = s.flt2On;       // false = 18dB/oct 3-Pole Mk1, true = 24dB/oct 4-Pole Mk2!
                const int   specMode   = juce::jlimit(0, 4, s.fltMode); // 0=STD, 1=X-FADE(Inv Trap), 2=BOUNCE(VC Decay), 3=BOW RM, 4=STAIRS!
                const bool  trapCycle  = s.flt2Parallel || (specMode == 2); // Auto-Repeating Cyclic Trapezoid (also active in BOUNCE!)
                const bool  meterSigMd = (s.flt2Mode >= 1); // 0 = CONTROL VOLTAGES (center-zero DC), 1 = SIGNAL LEVELS (left-zero AC)!
                const float vnt        = juce::jlimit(0.0f, 1.0f, s.vintageDrift);

                // Oscillator parameters
                const float shp1   = juce::jlimit(0.0f, 1.0f, s.oscAWtPos + mod[ModDst_OscAWtPos] * 0.4f);
                const float mix1   = juce::jlimit(0.0f, 1.0f, s.oscABlend);
                const float lvl1   = s.oscAOn ? juce::jlimit(0.0f, 1.0f, s.oscALevel + mod[ModDst_OscALevel]) : 0.0f;

                const float shp2   = juce::jlimit(0.06f, 0.94f, s.oscBWtPos + mod[ModDst_OscBWtPos] * 0.4f);
                const float mix2   = juce::jlimit(0.0f, 1.0f, s.oscBBlend);
                const float lvl2   = s.oscBOn ? juce::jlimit(0.0f, 1.0f, s.oscBLevel + mod[ModDst_OscBLevel]) : 0.0f;

                const float shp3   = juce::jlimit(0.06f, 0.94f, s.oscADetune);
                const float lvl3   = s.subOn  ? juce::jlimit(0.0f, 1.0f, s.subLevel + mod[ModDst_SubLevel]) : 0.0f;

                const float ringBase = juce::jlimit(0.0f, 1.0f, s.oscAWarpAmt + mod[ModDst_OscAWarp]);
                const float nzLvl    = s.noiseOn ? juce::jlimit(0.0f, 1.0f, s.noiseLevel + mod[ModDst_NoiseLevel]) : 0.0f;
                const float nzColour = juce::jlimit(0.0f, 1.0f, s.noisePitch); // 0=Dark Low .. 0.5=White .. 1.0=Bright High!
                const float sigDrone = juce::jlimit(0.0f, 1.0f, s.oscAWidth);  // Envelope Shaper SIGNAL throughput!

                // Board-C Vintage Thermal Drift + Joystick X Pitch + Pitch Bend + Mod Wheel vibrato!
                const float driftC1 = vnt * (v.vintagePitchSeed * 9.5f + trig.sin01(v.vintageDriftPhase) * 3.8f);
                const float driftC2 = vnt * (-v.vintagePitchSeed * 8.5f + trig.sin01(v.vintageDriftPhase + 0.31f) * 4.2f);
                const float driftC3 = vnt * (v.vintagePitchSeed * 7.0f - trig.sin01(v.vintageDriftPhase + 0.67f) * 3.4f);

                const float joyPitSt = joyX * pinJoyXToPit * 12.0f;
                const float freq1Base = juce::jlimit(16.0f, 0.42f * sr,
                    baseFreq * mpeBendRatio * defaultVibRatio
                    * std::pow(2.0f, static_cast<float>(s.oscAOct) + (static_cast<float>(s.oscASemi) + joyPitSt + (s.oscAFine + driftC1) * 0.01f) / 12.0f));
                const float freq2Base = juce::jlimit(16.0f, 0.42f * sr,
                    baseFreq * mpeBendRatio * defaultVibRatio
                    * std::pow(2.0f, static_cast<float>(s.oscBOct) + (static_cast<float>(s.oscBSemi) + joyPitSt * 1.15f + (s.oscBFine + driftC2) * 0.01f) / 12.0f));

                // OSC 3 Frequency: Keyboard-tracked 3rd VCO when !osc3IsLfo; Manual exact 0.025..500 Hz Free-Run Modulator when osc3IsLfo!
                float freq3Base = 4.0f;
                if (osc3IsLfo || specMode == 2 || specMode == 4)
                {
                    const float lr = juce::jlimit(0.05f, 25.0f, s.lfoRate[0]);
                    if (lr < 0.5f)
                        freq3Base = 0.025f * std::pow(20.0f, (lr - 0.05f) / 0.45f); // 0.025 Hz .. 0.50 Hz (Manual ultra-slow!)
                    else if (lr <= 12.0f)
                        freq3Base = lr;                                             // 0.50 Hz .. 12.0 Hz (1:1 musical LFO Hz!)
                    else
                        freq3Base = 12.0f * std::pow(500.0f / 12.0f, (lr - 12.0f) / 13.0f); // 12 Hz .. 500 Hz (Manual audio-rate!)
                }
                else
                {
                    const float fine3 = (s.lfoRate[0] - 4.2f) * 1.5f;
                    freq3Base = juce::jlimit(14.0f, 0.42f * sr,
                        baseFreq * mpeBendRatio * defaultVibRatio
                        * std::pow(2.0f, static_cast<float>(s.subOct) + (fine3 + driftC3) * 0.01f / 12.0f));
                }

                // Cyclic Trapezoid segment times (Attack / On / VC Decay / Off — Manual p.2 & p.15!)
                const float tAtk = juce::jlimit(0.002f, 2.5f, s.envA[0]);
                const float tOn  = 0.015f + juce::jlimit(0.0f, 1.0f, s.envS[0]) * 0.42f;
                const float tDec = juce::jlimit(0.008f, 3.0f, s.envD[0]);
                const float tOff = juce::jlimit(0.008f, 2.2f, s.envR[0] * 0.35f);

                // Filter Cutoff & Response Targets (smoothed per sample!)
                const float keyTrk = std::pow(std::max(0.125f, baseFreq / 261.6256f), juce::jlimit(0.0f, 1.0f, s.fltKeytrack));
                const float velFlt = 1.0f + (v.velocity - 0.5f) * 0.30f;
                const float atFlt  = 1.0f + std::max(aftertouch, v.mpePressureSmooth) * 1.55f;
                const float joyCutMul = std::pow(2.0f, joyY * pinJoyYToFlt * 3.2f);
                const float baseCutHz = juce::jlimit(24.0f, std::min(18000.0f, 0.40f * sr), s.fltCutoff * keyTrk * velFlt * atFlt * joyCutMul);
                const float resTarget = juce::jlimit(0.0f, 0.94f, s.fltRes + mod[ModDst_FltRes] * 0.45f + std::max(0.0f, joyY) * pinJoyYToFlt * 0.14f);
                const float fltDrv    = juce::jlimit(0.0f, 1.0f, s.fltDrive + mod[ModDst_FltDrive] * 0.35f);
                const float fltInGain = 0.72f + fltDrv * 1.95f;
                const float fltOutComp = 1.0f / (1.0f + fltDrv * 0.42f);

                float cutCur = (v.smoothCtrlA < 0.0f) ? baseCutHz : v.smoothCtrlA;
                float resCur = (v.smoothCtrlB < 0.0f) ? resTarget : v.smoothCtrlB;
                const float dCut = (baseCutHz - cutCur) / static_cast<float>(std::max(1, activeLen));
                const float dRes = (resTarget - resCur) / static_cast<float>(std::max(1, activeLen));

                // Noise colour filter + Dual Output Filter Tilt + AC-Coupled Ring Mod Bowing HPF (15 Hz)!
                const float nzLpA    = 1.0f - std::exp(-6.2831853f * (320.0f + nzColour * 6200.0f) * invSr);
                const float ch1Tilt  = juce::jlimit(-1.0f, 1.0f, (std::log2(std::max(80.0f, s.flt2Cutoff) / 1600.0f)) * 0.38f);
                const float ch2Tilt  = juce::jlimit(-1.0f, 1.0f, (s.flt2Res - 0.45f) * 2.15f);
                const float tiltLpA  = 1.0f - std::exp(-6.2831853f * 1100.0f * invSr);
                const float cHpAlpha = 1.0f - std::exp(-6.2831853f * 42.0f * invSr);
                const float bowHpA   = 1.0f - std::exp(-6.2831853f * 14.0f * invSr);
                const float dcAlpha  = std::exp(-6.2831853f * 18.0f * invSr);
                const float maxCutHz = std::min(18200.0f, 0.40f * sr);

                // Stereo Output Panning (Ch.1 & Ch.2 pan + subtle Joystick X stereo drift!)
                const float pan1 = juce::jlimit(-1.0f, 1.0f, s.oscAPan + joyX * 0.18f);
                const float pan2 = juce::jlimit(-1.0f, 1.0f, s.oscBPan - joyX * 0.18f);
                const float ch1L = std::sqrt(0.5f * (1.0f - pan1));
                const float ch1R = std::sqrt(0.5f * (1.0f + pan1));
                const float ch2L = std::sqrt(0.5f * (1.0f - pan2));
                const float ch2R = std::sqrt(0.5f * (1.0f + pan2));

                auto wrapUnit = [](float x) noexcept -> float
                {
                    if (!(x > -1e6f && x < 1e6f)) return 0.0f;
                    x -= std::floor(x);
                    return (x >= 0.0f && x < 1.0f) ? x : 0.0f;
                };
                auto safeSt = [](float x) noexcept -> float { return (x > -4.0f && x < 4.0f) ? x : 0.0f; };

                float ph1 = wrapUnit(v.dx7Phase[0]);
                float ph2 = wrapUnit(v.dx7Phase[1]);
                float ph3 = wrapUnit(v.dx7Phase[2]);
                float phTr = wrapUnit(v.dx7Phase[3]);
                float cHpLp = safeSt(v.dx7Fb1);
                float prevMix = safeSt(v.dx7Fb2);
                float nzLp = safeSt(v.vlApPrev);
                float tiltLpL = safeSt(v.vlApState);
                float tiltLpR = safeSt(v.vlAirLpHi);
                float dcXL = safeSt(v.laRingPrevL), dcXR = safeSt(v.laRingPrevR);
                float dcYL = safeSt(v.laRingDcL),   dcYR = safeSt(v.laRingDcR);
                float s0 = safeSt(v.ssm2044[0]), s1 = safeSt(v.ssm2044[1]), s2 = safeSt(v.ssm2044[2]), s3 = safeSt(v.ssm2044[3]);
                float bowLp  = safeSt(v.ssm2044R[0]);
                float phStair = wrapUnit(v.ssm2044R[1]);
                uint32_t rng = v.rngState;
                float lastTrap = 0.0f;
                float lastOsc3 = 0.0f;
                float blockPeak = 0.0f;

                struct PutneyVcs3Loop
                {
#if defined(_MSC_VER)
                    __declspec(noinline)
#else
                    __attribute__((noinline))
#endif
                    static void run(int activeLen, bool osc3IsLfo, bool is24dBMk2, bool trapCycle, int specMode, int oscAWt,
                                    float invSr, float inv2SrPi, float maxCutHz,
                                    float joyX, float joyY,
                                    float pinTrapToFlt, float pinOsc3ToFlt, float pinOsc3ToPit, float pinOsc2Fm1,
                                    float pinNoiseToFlt, float pinTrapToRvRm,
                                    float shp1, float mix1, float lvl1,
                                    float shp2, float mix2, float lvl2,
                                    float shp3, float lvl3,
                                    float ringBase, float nzLvl, float nzColour, float sigDrone,
                                    float freq1Base, float freq2Base, float freq3Base,
                                    float tAtk, float tOn, float tDec, float tOff,
                                    float cutCur, float dCut, float resCur, float dRes,
                                    float fltInGain, float fltOutComp,
                                    float nzLpA, float ch1Tilt, float ch2Tilt, float tiltLpA,
                                    float cHpAlpha, float bowHpA, float dcAlpha,
                                    float ch1L, float ch1R, float ch2L, float ch2R,
                                    const float* env0Buf,
                                    float& ph1, float& ph2, float& ph3, float& phTr, float& phStair,
                                    float& cHpLp, float& prevMix, float& nzLp, float& tiltLpL, float& tiltLpR,
                                    float& dcXL, float& dcXR, float& dcYL, float& dcYR,
                                    float& s0, float& s1, float& s2, float& s3, float& bowLp,
                                    uint32_t& rng, float& lastTrap, float& lastOsc3, float& blockPeak,
                                    float* outL, float* outR) noexcept
                    {
                        const auto& trigLUT = FastTrigLUT::get();
                        auto fastTanh = [](float x) noexcept -> float
                        {
                            x = juce::jlimit(-2.95f, 2.95f, x);
                            const float x2 = x * x;
                            return x * (27.0f + x2) / (27.0f + 9.0f * x2);
                        };
                        auto fastPow2 = [](float x) noexcept -> float
                        {
                            // Exact-to-0.04% octave multiplier via exp2 decomposition (zero per-sample std::pow!)
                            x = juce::jlimit(-6.0f, 6.0f, x);
                            const int xi = (x >= 0.0f) ? static_cast<int>(x) : (static_cast<int>(x) - 1);
                            const float f = x - static_cast<float>(xi);
                            const float p = 1.0f + f * (0.6931472f + f * (0.2402265f + f * (0.0555041f + f * 0.0111222f)));
                            // ldexpf by small integer shift
                            const float scale = (xi >= 0) ? static_cast<float>(1 << xi) : (1.0f / static_cast<float>(1 << (-xi)));
                            return p * scale;
                        };
                        auto polyBlep = [](float t, float dt) noexcept -> float
                        {
                            if (t < dt) { const float x = t / dt; return x + x - x * x - 1.0f; }
                            if (t > 1.0f - dt) { const float x = (t - 1.0f) / dt; return x * x + x + x + 1.0f; }
                            return 0.0f;
                        };

                        const float invAtkQ = 0.25f * invSr / tAtk;
                        const float invOnQ  = 0.25f * invSr / tOn;
                        const float invOffQ = 0.25f * invSr / tOff;
                        const float dt3     = freq3Base * invSr;
                        const float dtStair = std::min(0.15f, freq3Base * 5.0f * invSr);
                        const float tri2Amp = 0.88f + 0.42f * std::abs(shp2 - 0.5f) * 2.0f; // Manual p.9: Tri 3V -> Saw 6V!
                        const float shp1Skew = (shp1 - 0.5f) * 2.0f;
                        const float shp1Abs  = std::abs(shp1Skew);

                        for (int i = 0; i < activeLen; ++i)
                        {
                            cutCur += dCut;
                            resCur += dRes;

                            // 1. Noise Generator (Baxandall Colour Low <-> White <-> High!)
                            rng = rng * 1664525u + 1013904223u;
                            const float wNoise = (static_cast<float>(rng >> 8) * (1.0f / 8388608.0f)) - 1.0f;
                            nzLp += nzLpA * (wNoise - nzLp);
                            const float nzHi = wNoise - nzLp;
                            const float nzCol = (nzColour < 0.5f)
                                ? (nzLp * (1.0f - nzColour * 2.0f) + wNoise * (nzColour * 2.0f))
                                : (wNoise * (2.0f - nzColour * 2.0f) + nzHi * (nzColour * 2.0f - 1.0f) * 1.45f);
                            const float nzSig = nzCol * nzLvl * 0.52f;

                            // 2. OSC 3 (Audio 3rd VCO OR 0.025..500 Hz Free-Run Modulator + Manual p.10 Staircase CV!)
                            ph3 += dt3;
                            if (ph3 >= 1.0f) ph3 -= 1.0f;
                            float sq3 = (ph3 < shp3 ? 1.0f : -1.0f);
                            if (!osc3IsLfo && specMode != 2 && specMode != 4)
                            {
                                sq3 += polyBlep(ph3, dt3);
                                float ph3b = ph3 - shp3; if (ph3b < 0.0f) ph3b += 1.0f;
                                sq3 -= polyBlep(ph3b, dt3);
                            }
                            const float tr3 = (ph3 < shp3)
                                ? (2.0f * (ph3 / std::max(0.05f, shp3)) - 1.0f)
                                : (1.0f - 2.0f * ((ph3 - shp3) / std::max(0.05f, 1.0f - shp3)));
                            float osc3Mod = 0.55f * tr3 + 0.45f * sq3;
                            if (specMode == 4)
                            {
                                // Manual p.10: Combined Osc 2 + Osc 3 Ramp Staircase Control Voltage!
                                phStair += dtStair;
                                if (phStair >= 1.0f) phStair -= 1.0f;
                                const float rampSlow = 2.0f * ph3 - 1.0f;
                                const float rampFast = 2.0f * phStair - 1.0f;
                                osc3Mod = juce::jlimit(-1.0f, 1.0f, rampSlow - 0.24f * rampFast);
                            }
                            const float osc3Aud = (osc3IsLfo || specMode == 2 || specMode == 4) ? 0.0f : (0.52f * sq3 + 0.48f * tr3);
                            lastOsc3 = osc3Mod;

                            // 3. EMS Trapezoid Envelope Generator w/ Live Voltage-Controlled DECAY TIME (Column L, 0.4 V/oct — Specimen Patch 5 "Bounce"!)
                            float trapVal = env0Buf[i];
                            if (trapCycle)
                            {
                                float dTr = invOnQ;
                                float cyc = 1.0f;
                                if (phTr < 0.25f)
                                {
                                    dTr = invAtkQ;
                                    cyc = phTr * 4.0f;
                                }
                                else if (phTr < 0.50f)
                                {
                                    dTr = invOnQ;
                                    cyc = 1.0f;
                                }
                                else if (phTr < 0.75f)
                                {
                                    // Live VC Decay Time modulation (Manual p.2, p.15 & Specimen Patch 5: Row 6 OSC 3 Ramp -> Column L Decay, 0.4 V/oct!)
                                    float tDecInst = tDec;
                                    if (specMode == 2 || specMode == 3)
                                    {
                                        const float ramp3 = 2.0f * ph3 - 1.0f; // Authentic Patch 5 bouncing-ball ramp!
                                        const float decOct = juce::jlimit(-2.6f, 2.4f, ramp3 * 2.15f + joyX * 1.35f);
                                        tDecInst = juce::jlimit(0.006f, 4.2f, tDec * fastPow2(decOct));
                                    }
                                    dTr = 0.25f * invSr / tDecInst;
                                    cyc = 1.0f - (phTr - 0.50f) * 4.0f;
                                }
                                else
                                {
                                    dTr = invOffQ;
                                    cyc = 0.0f;
                                }
                                phTr += dTr;
                                if (phTr >= 1.0f) phTr -= 1.0f;
                                // Full-strength Cyclic Trapezoid while held (ON knob sets ON-duration, not sustain attenuation!), smooth fade on release!
                                trapVal = cyc;
                            }
                            lastTrap = trapVal;

                            // Pitch Modulation from Matrix Pin (OSC 3 / Staircase -> OSC 1/2 FREQ!)
                            const float effPitMod = (specMode == 4) ? std::max(std::abs(pinOsc3ToPit), 0.35f) * (pinOsc3ToPit < 0.0f ? -1.0f : 1.0f) : pinOsc3ToPit;
                            const float pitModRatio = (std::abs(effPitMod) > 0.002f)
                                ? fastPow2(effPitMod * osc3Mod * 0.95f) : 1.0f;

                            // 4. OSC 2 (PolyBLEP Square/Pulse 4V + Morphing Triangle/Saw 3V..6V — Manual p.9!)
                            const float dt2 = std::min(0.45f, freq2Base * pitModRatio * invSr);
                            ph2 += dt2;
                            if (ph2 >= 1.0f) ph2 -= 1.0f;
                            float sq2 = (ph2 < shp2 ? 1.0f : -1.0f) + polyBlep(ph2, dt2);
                            float ph2b = ph2 - shp2; if (ph2b < 0.0f) ph2b += 1.0f;
                            sq2 -= polyBlep(ph2b, dt2);
                            const float tri2 = (ph2 < shp2)
                                ? (2.0f * (ph2 / std::max(0.05f, shp2)) - 1.0f)
                                : (1.0f - 2.0f * ((ph2 - shp2) / std::max(0.05f, 1.0f - shp2)));
                            const float o2 = sq2 * (1.0f - mix2) * 0.88f + tri2 * mix2 * tri2Amp;

                            // 5. OSC 1 (Manual p.9: Shape alters ONLY Sine 3V; Saw 4V remains clean PolyBLEP ramp + Audio-Rate FM from OSC 2!)
                            const float fmInc = (std::abs(pinOsc2Fm1) > 0.002f) ? juce::jlimit(-0.42f, 0.42f, pinOsc2Fm1 * o2 * dt2 * 2.8f) : 0.0f;
                            const float dt1 = std::min(0.45f, freq1Base * pitModRatio * invSr);
                            ph1 += dt1 + fmInc;
                            if (ph1 >= 1.0f) ph1 -= 1.0f;
                            else if (ph1 < 0.0f) ph1 += 1.0f;
                            const float sin1 = trigLUT.sin01(ph1);
                            const float saw1 = (2.0f * ph1 - 1.0f) - polyBlep(ph1, dt1);
                            // Shape control authentically waveshapes Sine output from pure sine (0.5) to asymmetric pinched wave at extremes!
                            const float sin1Shaped = (shp1Abs > 0.01f)
                                ? fastTanh(sin1 * (1.0f + shp1Abs * 2.15f) + shp1Skew * 0.38f * (sin1 * sin1 - 0.5f))
                                : sin1;
                            const float o1 = sin1Shaped * (1.0f - mix1) * 0.94f + saw1 * mix1 * 1.04f;

                            // 6. 4-Quadrant Diode-Bridge RING MODULATOR (Manual p.2 & pp.12-13!)
                            //    - Clean <1.5V p-p (-60dB breakthrough), Overtone breakthrough >1.5V p-p (ringCv > 0.55)!
                            //    - AC-Coupled "Bowing" Mode (specMode == 3, Patch 4): 14Hz HPF differentiates Joystick Y + Trap slope!
                            float ringCv = juce::jlimit(0.0f, 1.35f, ringBase + std::max(0.0f, pinTrapToRvRm) * trapVal * 0.55f);
                            if (specMode == 3)
                            {
                                const float bowTarget = joyY + 0.72f * trapVal;
                                bowLp += bowHpA * (bowTarget - bowLp);
                                const float bowSlope = std::abs(bowTarget - bowLp);
                                const float bowGain  = juce::jlimit(0.06f, 1.35f, 0.10f + bowSlope * 4.4f);
                                ringCv = std::max(ringCv, 0.55f) * bowGain;
                            }
                            const float ringCarrier = (osc3IsLfo && oscAWt == 2) ? osc3Mod : o2;
                            const float overBreak = juce::jlimit(0.0f, 1.0f, (ringCv - 0.55f) * 1.85f); // >1.5V p-p diode-bridge breakthrough!
                            const float ringRaw = o1 * ringCarrier
                                                + (0.001f + overBreak * 0.07f) * (o1 + ringCarrier)
                                                + overBreak * 0.14f * (o1 * o1 * ringCarrier);
                            const float ringSig = fastTanh(ringRaw * (1.65f + overBreak * 0.45f)) * std::min(1.15f, ringCv) * 1.15f;

                            // Mixer bus into EMS Diode-Ladder Filter (+ thermal seed when RESPONSE > 0.70 so Filter/Oscillator blooms cleanly!)
                            const float selfOscSeed = (resCur > 0.70f) ? (wNoise * 0.0028f) : 0.0f;
                            const float mixRaw = (o1 * lvl1 * 0.58f + o2 * lvl2 * 0.54f + osc3Aud * lvl3 * 0.50f + ringSig + nzSig) * fltInGain
                                               + selfOscSeed;

                            // 7. 2x-Oversampled ZDF EMS Diode-Ladder Filter / Oscillator (18dB Mk1 OR 24dB Mk2!)
                            const float trapOct = pinTrapToFlt * trapVal * 4.8f;
                            const float o3Oct   = pinOsc3ToFlt * osc3Mod * 2.8f;
                            const float nzOct   = pinNoiseToFlt * nzCol * 1.8f;
                            const float instCut = juce::jlimit(24.0f, maxCutHz, cutCur * fastPow2(juce::jlimit(-5.0f, 6.0f, trapOct + o3Oct + nzOct)));
                            const float g = std::tan(instCut * inv2SrPi);
                            const float a = g / (1.0f + g);

                            const float xOs[2] = { 0.5f * (prevMix + mixRaw), mixRaw };
                            prevMix = mixRaw;
                            float fltY = 0.0f;

                            const float resCurve = resCur * (0.45f + 0.55f * resCur);
                            for (int os = 0; os < 2; ++os)
                            {
                                if (!is24dBMk2)
                                {
                                    // Authentic 1969 Mk1 18 dB/oct 3-Pole EMS Diode Ladder w/ Log Response Taper & Self-Oscillation!
                                    const float k3    = resCurve * 11.4f;
                                    const float comp3 = 1.0f + k3 * 0.44f;
                                    cHpLp += cHpAlpha * (s2 - cHpLp);
                                    const float fb3 = fastTanh((s2 - cHpLp) * 1.08f + 0.05f) - 0.0499f;
                                    const float u   = fastTanh((xOs[os] * comp3 - k3 * fb3) * 0.85f);
                                    const float v0 = (u  - s0 + 0.10f * s1) * a; const float y0 = v0 + s0; s0 = juce::jlimit(-3.2f, 3.2f, y0 + v0);
                                    const float v1 = (y0 - s1 + 0.08f * s2) * a; const float y1 = v1 + s1; s1 = juce::jlimit(-3.2f, 3.2f, y1 + v1);
                                    const float v2 = (y1 - s2) * a;              const float y2 = v2 + s2; s2 = juce::jlimit(-3.2f, 3.2f, y2 + v2);
                                    s3 = 0.0f;
                                    fltY += 0.5f * y2 * 1.48f;
                                }
                                else
                                {
                                    // Authentic Mk2 24 dB/oct 4-Pole EMS Diode Ladder w/ Log Response Taper & Self-Oscillation!
                                    const float k4    = resCurve * 5.85f;
                                    const float comp4 = 1.0f + k4 * 0.46f;
                                    cHpLp += cHpAlpha * (s3 - cHpLp);
                                    const float fb4 = fastTanh((s3 - cHpLp) * 1.08f + 0.05f) - 0.0499f;
                                    const float u   = fastTanh((xOs[os] * comp4 - k4 * fb4) * 0.85f);
                                    const float v0 = (u  - s0 + 0.10f * s1) * a; const float y0 = v0 + s0; s0 = juce::jlimit(-3.2f, 3.2f, y0 + v0);
                                    const float v1 = (y0 - s1 + 0.08f * s2) * a; const float y1 = v1 + s1; s1 = juce::jlimit(-3.2f, 3.2f, y1 + v1);
                                    const float v2 = (y1 - s2 + 0.06f * s3) * a; const float y2 = v2 + s2; s2 = juce::jlimit(-3.2f, 3.2f, y2 + v2);
                                    const float v3 = (y2 - s3) * a;              const float y3 = v3 + s3; s3 = juce::jlimit(-3.2f, 3.2f, y3 + v3);
                                    fltY += 0.5f * y3 * 1.56f;
                                }
                            }

                            // 8. Envelope Shaper VCA + Manual p.17-18 Inverted-Trapezoid Stereo Cross-Fade (specMode == 1, Patch 3!)
                            float ch1Sig = 0.0f;
                            float ch2Sig = 0.0f;
                            if (specMode == 1)
                            {
                                // Ch.1 = Envelope-Shaped filtered path; Ch.2 = Inverted-Trapezoid (1 - trapVal) unshaped/Ring-enriched path!
                                const float voiceGate = std::min(1.0f, env0Buf[i] * 2.5f);
                                const float ch1Gain   = trapCycle ? trapVal : std::min(1.0f, trapVal * 1.15f);
                                const float invTrap   = (1.0f - 0.88f * trapVal) * voiceGate;
                                ch1Sig = fastTanh(fltY * fltOutComp * (sigDrone * 0.35f + (1.0f - sigDrone * 0.35f) * ch1Gain) * 1.24f);
                                const float unmodBus = (fltY * 0.65f + (ringSig + o1 * lvl1 * 0.32f + o2 * lvl2 * 0.28f) * 0.55f);
                                ch2Sig = fastTanh(unmodBus * fltOutComp * invTrap * 1.22f);
                            }
                            else
                            {
                                const float shaperGain = trapCycle
                                    ? (sigDrone * 0.50f + (1.0f - sigDrone * 0.50f) * trapVal)
                                    : (1.0f + sigDrone * 0.18f);
                                const float shaped = fastTanh(fltY * fltOutComp * shaperGain * 1.22f);
                                ch1Sig = shaped;
                                ch2Sig = shaped;
                            }

                            // 9. Dual-Channel OUTPUT FILTER (Ch.1 & Ch.2 Baxandall Low<->High Tilt!) + Stereo Panning!
                            tiltLpL += tiltLpA * (ch1Sig - tiltLpL);
                            tiltLpR += tiltLpA * (ch2Sig - tiltLpR);
                            const float out1 = ch1Sig + ch1Tilt * (ch1Sig - 2.0f * tiltLpL) * 0.52f;
                            const float out2 = ch2Sig + ch2Tilt * (ch2Sig - 2.0f * tiltLpR) * 0.52f;

                            // Stereo Output Bus (Ch.1 + Ch.2 panned independently!) + 18 Hz DC Blocker
                            const float rawL = fastTanh((out1 * ch1L + out2 * ch2L) * 1.18f);
                            const float rawR = fastTanh((out1 * ch1R + out2 * ch2R) * 1.18f);
                            dcYL = rawL - dcXL + dcAlpha * dcYL; dcXL = rawL;
                            dcYR = rawR - dcXR + dcAlpha * dcYR; dcXR = rawR;
                            outL[i] = dcYL;
                            outR[i] = dcYR;
                            blockPeak = std::max(blockPeak, std::max(std::abs(dcYL), std::abs(dcYR)));
                        }
                    }
                };

                PutneyVcs3Loop::run(activeLen, osc3IsLfo, is24dBMk2, trapCycle, specMode, s.oscAWt,
                                    invSr, inv2SrPi, maxCutHz,
                                    joyX, joyY,
                                    pinTrapToFlt, pinOsc3ToFlt, pinOsc3ToPit, pinOsc2Fm1,
                                    pinNoiseToFlt, pinTrapToRvRm,
                                    shp1, mix1, lvl1,
                                    shp2, mix2, lvl2,
                                    shp3, lvl3,
                                    ringBase, nzLvl, nzColour, sigDrone,
                                    freq1Base, freq2Base, freq3Base,
                                    tAtk, tOn, tDec, tOff,
                                    cutCur, dCut, resCur, dRes,
                                    fltInGain, fltOutComp,
                                    nzLpA, ch1Tilt, ch2Tilt, tiltLpA,
                                    cHpAlpha, bowHpA, dcAlpha,
                                    ch1L, ch1R, ch2L, ch2R,
                                    env0Buf,
                                    ph1, ph2, ph3, phTr, phStair,
                                    cHpLp, prevMix, nzLp, tiltLpL, tiltLpR,
                                    dcXL, dcXR, dcYL, dcYR,
                                    s0, s1, s2, s3, bowLp,
                                    rng, lastTrap, lastOsc3, blockPeak,
                                    toFltL, toFltR);

                auto cleanF = [](float x) noexcept { return (x > -1e3f && x < 1e3f) ? x : 0.0f; };
                v.dx7Phase[0] = ph1; v.dx7Phase[1] = ph2; v.dx7Phase[2] = ph3; v.dx7Phase[3] = phTr;
                v.dx7Fb1      = cleanF(cHpLp); v.dx7Fb2 = cleanF(prevMix);
                v.vlApPrev    = cleanF(nzLp);  v.vlApState = cleanF(tiltLpL); v.vlAirLpHi = cleanF(tiltLpR);
                v.laRingPrevL = cleanF(dcXL);  v.laRingPrevR = cleanF(dcXR);
                v.laRingDcL   = cleanF(dcYL);  v.laRingDcR = cleanF(dcYR);
                v.ssm2044[0]  = cleanF(s0); v.ssm2044[1] = cleanF(s1);
                v.ssm2044[2]  = cleanF(s2); v.ssm2044[3] = cleanF(s3);
                v.ssm2044R[0] = cleanF(bowLp);
                v.ssm2044R[1] = wrapUnit(phStair);
                v.smoothCtrlA = baseCutHz;
                v.smoothCtrlB = resTarget;
                v.rngState    = rng;

                // Publish live telemetry for Red Jewel Attack LED, Dual-Mode Analog mA Meter (CTRL center-zero DC vs SIG left-zero AC) & VC Spring Reverb!
                vcs3TrapEnv.store(lastTrap, std::memory_order_relaxed);
                const float meterCtrl = juce::jlimit(-1.0f, 1.0f, (lastTrap * 2.0f - 1.0f) * 0.58f + lastOsc3 * 0.34f + joyY * 0.32f);
                const float meterSig  = juce::jlimit(-1.0f, 1.0f, -0.92f + blockPeak * 1.92f);
                vcs3MeterLevel.store(meterSigMd ? meterSig : meterCtrl, std::memory_order_relaxed);
                vcs3SpringCvMod = juce::jlimit(0.0f, 0.55f, std::max(0.0f, pinTrapToRvRm) * lastTrap * 0.55f + std::max(0.0f, joyY) * pinJoyYToFlt * 0.16f);

                if (anyBypass)
                {
                    std::fill(bypassL, bypassL + activeLen, 0.0f);
                    std::fill(bypassR, bypassR + activeLen, 0.0f);
                }
            }
            // === DEDICATED KOMA ELEKTRONIK x PASSEPARTOUT DUO CHROMAPLANE ELECTROMAGNETIC VOICE ENGINE (Model_ChromaPlane!) ===
            // Exact Official User Manual (p.23) Physics:
            //   1) Band-Limited Analog Square-Wave Oscillator + Row 1/2/3 Octave Switches + Page 29 Thermal Warm-Up Drift!
            //   2) Optional Adjacent Electromagnetic Coil Spill ("Cloud" = hovering between neighboring fields on the surface!)
            //   3) Fixed Aluminum Faceplate Eddy-Current LPF (~2150 Hz) + Inductive Pickup Coil HPF (~270 Hz)
            //      -> Produces the EXACT spiky low-note, peaked mid-note & rounded high-note oscilloscope waveforms!
            //   4) Pickup Polarity / Parallel Tilt ("Double-Note" phase shimmer between Pickup A & Pickup B!)
            //   5) Summed 10-voice electromagnetic bus feeds ChromaPlaneMasterUnit (+25dB Preamp -> 250ms ENV -> 4-Pole Self-Mod VCF -> PT2399 Delay!)
            else if (s.synthModel == Model_ChromaPlane)
            {
                const auto& trig = FastTrigLUT::get();
                const float invSr = 1.0f / std::max(8000.0f, sr);
                auto polyBlep = [](float t, float dt) noexcept -> float
                {
                    if (t < dt) { const float x = t / dt; return x + x - x * x - 1.0f; }
                    if (t > 1.0f - dt) { const float x = (t - 1.0f) / dt; return x * x + x + x + 1.0f; }
                    return 0.0f;
                };

                // Apply the 3 Front-Edge Row Octave Switches (-1 Oct left / Normal right) by note register!
                // Row 1 (Bass: < C3 / MIDI 48), Row 2 (Mid: C3..B4 / 48..71), Row 3 (High: >= C5 / 72)!
                const int rowOctShift = (v.midiNote < 48) ? ((s.oscAOct < 0) ? -1 : 0)
                                      : ((v.midiNote < 72) ? ((s.oscBOct < 0) ? -1 : 0)
                                                           : ((s.subOct  < 0) ? -1 : 0));

                const float vnt     = juce::jlimit(0.0f, 1.0f, s.vintageDrift);
                const float driftC  = vnt * (v.vintagePitchSeed * 10.5f + trig.sin01(v.vintageDriftPhase) * 4.2f);
                const float freq0   = juce::jlimit(14.0f, 0.42f * sr,
                    baseFreq * mpeBendRatio * defaultVibRatio
                    * std::pow(2.0f, static_cast<float>(rowOctShift) + driftC * (1.0f / 1200.0f)));
                const float dt0     = freq0 * invSr;

                // Adjacent Electromagnetic Field Cloud / Spill (neighboring fifth / octave field bleed when osca_detune > 0!)
                const float cloudAmt = juce::jlimit(0.0f, 1.0f, s.oscADetune + mod[ModDst_OscADetune] * 0.45f);
                const float polTilt  = juce::jlimit(0.0f, 1.0f, s.oscABlend);
                const float dt1      = std::min(0.44f, freq0 * 1.498307f * invSr); // +7 st neighboring coil
                const float dt2      = std::min(0.44f, freq0 * 0.500f * invSr);    // -1 oct neighboring bass coil

                // Exact Manual p.23 Electromagnetic Transfer Function:
                //   Aluminum Top-Plate Eddy-Current LPF (~2150 Hz) + Inductive Pickup Coil HPF (~270 Hz)!
                //   Subtle brightness boost when note velocity / aftertouch brings pickup closer to the aluminum surface!
                const float proxZ   = juce::jlimit(0.25f, 1.0f, 0.45f + 0.40f * v.velocity + 0.25f * std::max(aftertouch, v.mpePressureSmooth));
                const float aluCut  = 1850.0f + proxZ * 950.0f;
                const float aluLpA  = 1.0f - std::exp(-6.2831853f * aluCut * invSr);
                const float coilHpA = std::exp(-6.2831853f * 270.0f * invSr);
                const float dTiltPh = (0.45f + polTilt * 2.4f) * invSr;

                auto wrapUnit = [](float x) noexcept -> float
                {
                    if (!(x > -1e6f && x < 1e6f)) return 0.0f;
                    x -= std::floor(x);
                    return (x >= 0.0f && x < 1.0f) ? x : 0.0f;
                };
                auto safeSt = [](float x) noexcept -> float { return (x > -4.0f && x < 4.0f) ? x : 0.0f; };

                float ph0 = wrapUnit(v.dx7Phase[0]), ph1 = wrapUnit(v.dx7Phase[1]), ph2 = wrapUnit(v.dx7Phase[2]);
                float aluA = safeSt(v.vlApPrev), hpA = safeSt(v.vlApState), hpPrevA = safeSt(v.vlAirLpHi);
                float aluB = safeSt(v.laRingPrevL), hpB = safeSt(v.laRingPrevR), hpPrevB = safeSt(v.laRingDcL);
                float tiltPh = wrapUnit(v.laRingDcR);

                // Slight frequency-dependent electromagnetic coupling compensation so bass notes stay rich & warm!
                const float bassBody = juce::jlimit(0.0f, 0.42f, (260.0f - freq0) / 360.0f);

                for (int i = 0; i < activeLen; ++i)
                {
                    ph0 += dt0; if (ph0 >= 1.0f) ph0 -= 1.0f;
                    float sq0 = (ph0 < 0.5f ? 1.0f : -1.0f) + polyBlep(ph0, dt0);
                    float ph0b = ph0 - 0.5f; if (ph0b < 0.0f) ph0b += 1.0f;
                    sq0 -= polyBlep(ph0b, dt0);

                    float fieldA = sq0;
                    float fieldB = sq0;
                    if (cloudAmt > 0.008f)
                    {
                        ph1 += dt1; if (ph1 >= 1.0f) ph1 -= 1.0f;
                        ph2 += dt2; if (ph2 >= 1.0f) ph2 -= 1.0f;
                        float sq1 = (ph1 < 0.5f ? 1.0f : -1.0f) + polyBlep(ph1, dt1);
                        float ph1b = ph1 - 0.5f; if (ph1b < 0.0f) ph1b += 1.0f;
                        sq1 -= polyBlep(ph1b, dt1);
                        float sq2 = (ph2 < 0.5f ? 1.0f : -1.0f) + polyBlep(ph2, dt2);
                        float ph2b = ph2 - 0.5f; if (ph2b < 0.0f) ph2b += 1.0f;
                        sq2 -= polyBlep(ph2b, dt2);
                        fieldA += (sq1 * 0.24f + sq2 * 0.18f) * cloudAmt;
                        fieldB += (sq1 * 0.16f - sq2 * 0.24f) * cloudAmt;
                    }

                    // Pickup A & B pass through Aluminum Eddy-Current LPF + Inductive Pickup HPF!
                    aluA += aluLpA * (fieldA - aluA);
                    hpA = coilHpA * (hpA + aluA - hpPrevA); hpPrevA = aluA;
                    const float sigA = hpA + aluA * bassBody;

                    aluB += aluLpA * (fieldB - aluB);
                    hpB = coilHpA * (hpB + aluB - hpPrevB); hpPrevB = aluB;
                    float sigB = hpB + aluB * bassBody;

                    // Pickup Orientation / Polarity Tilt ("Double-Note" phase shimmer between Pickup A & B!)
                    if (polTilt > 0.02f)
                    {
                        tiltPh += dTiltPh; if (tiltPh >= 1.0f) tiltPh -= 1.0f;
                        const float dip = 1.0f - polTilt * 0.58f * (0.5f + 0.5f * trig.sin01(tiltPh));
                        sigB *= dip * ((polTilt > 0.65f) ? -0.82f : 0.92f);
                    }

                    toFltL[i] = (sigA * 0.68f + sigB * 0.32f) * 0.92f;
                    toFltR[i] = (sigA * 0.32f + sigB * 0.68f) * 0.92f;
                }

                auto cleanF = [](float x) noexcept { return (x > -1e3f && x < 1e3f) ? x : 0.0f; };
                v.dx7Phase[0] = ph0; v.dx7Phase[1] = ph1; v.dx7Phase[2] = ph2;
                v.vlApPrev    = cleanF(aluA); v.vlApState = cleanF(hpA); v.vlAirLpHi = cleanF(hpPrevA);
                v.laRingPrevL = cleanF(aluB); v.laRingPrevR = cleanF(hpB); v.laRingDcL = cleanF(hpPrevB);
                v.laRingDcR   = tiltPh;

                if (anyBypass)
                {
                    std::fill(bypassL, bypassL + activeLen, 0.0f);
                    std::fill(bypassR, bypassR + activeLen, 0.0f);
                }
            }
            // === DEDICATED 1995/1996 CLAVIA NORD LEAD (SOFTWARE v2.x) VIRTUAL ANALOG ENGINE (Model_NordicLead!) ===
            // Official 1996 Clavia Nord Lead Owner's Manual (v2.x, pp. 15-87):
            //   1) Dual Band-Limited VA Oscillators (OSC 1: Tri/Saw/Var-PW Pulse; OSC 2: Tri/Saw/Pulse/Noise w/ Colour + KBD TRACK)
            //   2) Classic Deep Linear FM (OSC 2 -> OSC 1 carrier!) + Exact Sub-Sample Hard Sync (OSC 1 -> OSC 2!)
            //   3) Auto-Stereo UNISON (2v/key Poly, 4v/key Mono/Legato — Manual p.15 & 53!) + Wooden Pitch Stick Log Curve
            //   4) 5-Mode 2x-OS ZDF Filter: LP 12dB, LP 24dB, HP 24dB, BP 12+12dB & Signature NOTCH+LP 12dB (Manual pp.42-44!)
            //   5) Bipolar AD Mod Env (always resets to 0), LFO 1 (Tri/Saw/Rnd), LFO 2 (Vib/Trem/Echo), Velocity & Wheel MORPH!
            else if (s.synthModel == Model_NordicLead)
            {
                const auto& trig = FastTrigLUT::get();
                const float invSr    = 1.0f / std::max(8000.0f, sr);
                const float inv2SrPi = 3.14159265f / (2.0f * std::max(8000.0f, sr));
                const float blkSec   = static_cast<float>(activeLen) * invSr;
                auto fastTanh = [](float x) noexcept -> float
                {
                    x = juce::jlimit(-2.95f, 2.95f, x);
                    const float x2 = x * x;
                    return x * (27.0f + x2) / (27.0f + 9.0f * x2);
                };
                auto polyBlep = [](float t, float dt) noexcept -> float
                {
                    const float adt = std::abs(dt);
                    if (adt <= 1e-6f) return 0.0f;
                    if (t < adt) { const float x = t / adt; return x + x - x * x - 1.0f; }
                    if (t > 1.0f - adt) { const float x = (t - 1.0f) / adt; return x * x + x + x + 1.0f; }
                    return 0.0f;
                };
                auto evalNlOsc = [&](int wave, float ph, float dt, float pw) noexcept -> float
                {
                    if (wave == 0) // Band-limited VA Triangle (PolyBLAMP smoothed corners, Manual p.37 & 76)
                    {
                        float tri = (ph < 0.5f) ? (4.0f * ph - 1.0f) : (3.0f - 4.0f * ph);
                        const float adt = std::abs(dt);
                        if (adt > 1e-6f)
                        {
                            const float d0 = (ph < adt) ? (1.0f - ph / adt) : ((ph > 1.0f - adt) ? (1.0f - (1.0f - ph) / adt) : 0.0f);
                            const float phHalf = ph - 0.5f;
                            const float d1 = (std::abs(phHalf) < adt) ? (1.0f - std::abs(phHalf) / adt) : 0.0f;
                            tri += (4.0f * adt * (1.0f / 3.0f)) * (d0 * d0 * d0 - d1 * d1 * d1);
                        }
                        return tri * 1.02f;
                    }
                    if (wave == 1) // Razor-sharp Clavia Swedish VA Sawtooth (PolyBLEP, Manual p.37 & 76)
                        return (2.0f * ph - 1.0f) - polyBlep(ph, dt);
                    // Variable-PW Pulse (Manual p.40 & 77: pw=0.50 square -> 0.05 thin needle pulse!)
                    float sq = (ph < pw ? 1.0f : -1.0f) + polyBlep(ph, dt);
                    float ph2 = ph - pw; if (ph2 < 0.0f) ph2 += 1.0f;
                    sq -= polyBlep(ph2, dt);
                    return sq * 0.92f;
                };

                // 1. Bipolar AD Modulation Envelope (Manual p.50: always starts from 0 on each keypress!)
                v.smoothCtrlD += blkSec;
                const float mAtk = std::max(0.001f, s.envA[2]);
                const float mDec = std::max(0.008f, s.envD[2]);
                float modEnvVal = 0.0f;
                if (v.smoothCtrlD < mAtk)
                    modEnvVal = v.smoothCtrlD / mAtk;
                else
                    modEnvVal = std::exp(-(v.smoothCtrlD - mAtk) / mDec);
                const int   modEnvDest = juce::jlimit(0, 2, s.lfoMode[2]); // 0=OFF, 1=FM AMT, 2=OSC 2 PITCH
                const float modEnvSig  = (modEnvDest > 0) ? (modEnvVal * juce::jlimit(-1.0f, 1.0f, s.modAmt[3])) : 0.0f;

                // 2. Dual LFOs (Manual pp.47-49: LFO 1 Tri/Saw/Rnd -> Osc1+2/Osc2/Flt/PW; LFO 2 Tri -> Osc1+2/Amp/Echo!)
                const float l1Hz  = juce::jlimit(0.05f, 25.0f, s.lfoRate[0]);
                const float l2Hz  = juce::jlimit(0.05f, 25.0f, s.lfoRate[1]);
                const int   l1Shp = juce::jlimit(0, 2, s.lfoShape[0]); // 0=Tri, 1=Saw, 2=Random S&H
                const int   l1Dst = juce::jlimit(0, 3, s.lfoShape[1]); // 0=OSC1+2, 1=OSC2, 2=FILTER, 3=P WIDTH
                const int   l2Dst = juce::jlimit(0, 2, s.lfoMode[1]);  // 0=OSC1+2, 1=AMP, 2=ECHO
                float l1Ph = v.dx7Phase[4], l2Ph = v.dx7Phase[5];
                const float l1Next = l1Ph + l1Hz * blkSec;
                if (l1Next >= 1.0f)
                {
                    v.rngState = v.rngState * 1664525u + 1013904223u;
                    v.vlPrevSample = (static_cast<float>(v.rngState >> 16) / 32768.0f) - 1.0f;
                }
                const float l1Val = (l1Shp == 0)
                    ? ((l1Ph < 0.25f) ? (4.0f * l1Ph) : ((l1Ph < 0.75f) ? (2.0f - 4.0f * l1Ph) : (4.0f * l1Ph - 4.0f)))
                    : ((l1Shp == 1) ? (1.0f - 2.0f * l1Ph) : v.vlPrevSample);
                const float l2Val = (l2Ph < 0.25f) ? (4.0f * l2Ph) : ((l2Ph < 0.75f) ? (2.0f - 4.0f * l2Ph) : (4.0f * l2Ph - 4.0f));
                v.dx7Phase[4] = l1Next - std::floor(l1Next);
                const float l2Next = l2Ph + l2Hz * blkSec;
                v.dx7Phase[5] = l2Next - std::floor(l2Next);

                // 3. Mod Wheel Destination & Velocity/Wheel MORPH (Manual pp.25-28 & 52!)
                const int   mwDest  = juce::jlimit(0, 4, s.lfoShape[2]); // 0=LFO1, 1=OSC2, 2=FM AMT, 3=FILTER, 4=MORPH
                const float mw      = juce::jlimit(0.0f, 1.0f, effModWheel);
                const float atVal   = juce::jlimit(0.0f, 1.0f, std::max(aftertouch, v.mpePressureSmooth));
                const float velMorph = juce::jlimit(0.0f, 1.0f, s.fltDrive) * v.velocity;
                const float morphAmt = juce::jlimit(0.0f, 1.0f, ((mwDest == 4) ? mw : 0.0f) + velMorph);

                const float l1Amt = juce::jlimit(0.0f, 1.0f, std::abs(s.modAmt[1]) + ((mwDest == 0) ? mw * 0.75f : 0.0f) + atVal * 0.25f);
                const float l2Amt = juce::jlimit(0.0f, 1.0f, std::abs(s.modAmt[2]));
                const float l1Out = l1Val * l1Amt;

                // 4. Pitch, OSC 2 KBD TRACK, Deep Linear FM & Hard Sync parameters
                const int   w1      = juce::jlimit(0, 2, s.oscAWt);
                const int   w2      = juce::jlimit(0, 3, s.oscBWt); // 3 = Noise with Noise Colour (Manual p.38!)
                const bool  syncOn  = (s.oscAWarpMode == Warp_Sync);
                const bool  o2Kbd   = !s.flt2Parallel; // 0 = KBD TRACK ON (default), 1 = Fixed pitch (Manual p.39!)
                const float mixBal  = juce::jlimit(0.0f, 1.0f, s.oscABlend); // 0=OSC1 .. 0.5=50/50 .. 1=OSC2
                const float g1      = (mixBal <= 0.5f) ? 1.0f : (1.0f - (mixBal - 0.5f) * 2.0f);
                const float g2      = (mixBal >= 0.5f) ? 1.0f : (mixBal * 2.0f);
                const float fmBase  = juce::jlimit(0.0f, 1.0f, s.oscAWarpAmt + mod[ModDst_OscAWarp]);
                const float fmAmt   = juce::jlimit(0.0f, 1.0f, fmBase
                                        + ((modEnvDest == 1) ? modEnvSig * 0.72f : 0.0f)
                                        + ((mwDest == 2) ? mw * 0.65f : 0.0f)
                                        + morphAmt * 0.32f);

                // Manual p.40: Pulse Width knob 0.0 -> 50% Square, 1.0 -> 5% thin needle pulse!
                const float pwNorm  = juce::jlimit(0.0f, 1.0f, s.oscAWtPos + ((l1Dst == 3) ? l1Out * 0.42f : 0.0f) + morphAmt * 0.24f);
                const float pwDuty  = juce::jlimit(0.05f, 0.50f, 0.50f - pwNorm * 0.45f);

                const float vibSt   = ((l1Dst == 0) ? l1Out * 1.8f : 0.0f) + ((l2Dst == 0) ? l2Val * l2Amt * 1.4f : 0.0f);
                const float o2ModSt = ((l1Dst == 1) ? l1Out * 12.0f : 0.0f)
                                    + ((modEnvDest == 2) ? modEnvSig * 24.0f : 0.0f)
                                    + ((mwDest == 1) ? mw * 12.0f : 0.0f)
                                    + ((syncOn || fmAmt > 0.05f) ? morphAmt * 7.0f : 0.0f);
                const float vntC1   = s.vintageDrift * trig.sin01(v.vintageDriftPhase) * 3.5f;
                const float vntC2   = s.vintageDrift * trig.sin01(v.vintageDriftPhase + 0.41f) * 3.8f;

                const float f1 = juce::jlimit(16.0f, 0.42f * sr,
                    baseFreq * mpeBendRatio * std::pow(2.0f, static_cast<float>(s.oscAOct) + (static_cast<float>(s.oscASemi) + vibSt + (s.oscAFine + vntC1) * 0.01f) / 12.0f));
                const float o2RootHz = o2Kbd ? baseFreq : 261.625565f;
                const float f2 = juce::jlimit(16.0f, 0.42f * sr,
                    o2RootHz * (o2Kbd ? mpeBendRatio : 1.0f)
                    * std::pow(2.0f, static_cast<float>(s.oscAOct + s.oscBOct) + (static_cast<float>(s.oscBSemi) + vibSt + o2ModSt + (s.oscBFine + vntC2) * 0.01f) / 12.0f));

                // Unison Auto-Stereo (Manual p.15 & 53: Unison switches instrument to wide stereo!)
                const bool  uniOn   = (s.oscAUnison > 1);
                const float uniDet  = uniOn ? (0.0022f + juce::jlimit(0.0f, 1.0f, s.oscADetune) * 0.0165f) : 0.0f;
                const float dt1L    = f1 * (1.0f - uniDet) * invSr;
                const float dt2L    = f2 * (1.0f - uniDet * 1.08f) * invSr;
                const float dt1R    = f1 * (1.0f + uniDet) * invSr;
                const float dt2R    = f2 * (1.0f + uniDet * 1.08f) * invSr;

                // Noise Colour 1-pole LPF (Manual p.38: OSC 2 Semitones knob -12..+12 controls Noise Colour!)
                const float nzColNorm = juce::jlimit(0.0f, 1.0f, (static_cast<float>(s.oscBSemi) + 12.0f) / 24.0f);
                const float nzCutHz   = 180.0f * std::pow(88.0f, nzColNorm);
                const float nzAlpha   = 1.0f - std::exp(-6.2831853f * nzCutHz * invSr);
                const float noiseNorm = std::sqrt(sr * (1.0f / 48000.0f));

                // 5. 5-Mode 2x-OS ZDF Filter Cutoff, Resonance, Velocity & KBD Track (Manual pp.42-46!)
                const int   fltType   = juce::jlimit(0, 4, s.fltMode); // 0=LP12, 1=LP24, 2=HP24, 3=BP24, 4=NOTCH+LP12
                const float kbdRatio  = std::pow(std::max(0.125f, baseFreq / 261.6256f), juce::jlimit(0.0f, 1.0f, s.fltKeytrack));
                const float velEnvMul = s.subDirect ? (0.22f + 0.78f * v.velocity) : 1.0f;
                const float fltEnvOct = juce::jlimit(-1.0f, 1.0f, s.modAmt[0]) * envVal[1] * velEnvMul * 5.6f;
                const float fltLfoOct = ((l1Dst == 2) ? l1Out * 2.8f : 0.0f)
                                      + ((mwDest == 3) ? mw * 3.2f : 0.0f)
                                      + morphAmt * 2.6f + atVal * 1.1f;
                const float cutTarget = juce::jlimit(24.0f, std::min(18800.0f, 0.41f * sr),
                    s.fltCutoff * kbdRatio * std::pow(2.0f, fltEnvOct + fltLfoOct));
                const float resTarget = juce::jlimit(0.0f, 0.94f, s.fltRes + mod[ModDst_FltRes] * 0.45f + morphAmt * 0.22f);

                float cutCur = (v.smoothCtrlA < 0.0f) ? cutTarget : v.smoothCtrlA;
                float resCur = (v.smoothCtrlB < 0.0f) ? resTarget : v.smoothCtrlB;
                const float dCut = (cutTarget - cutCur) / static_cast<float>(std::max(1, activeLen));
                const float dRes = (resTarget - resCur) / static_cast<float>(std::max(1, activeLen));

                // LFO 2 Amp Tremolo or Echo Rhythmic Pulse (Manual pp.48-49!)
                const float ampMod = (l2Dst == 1)
                    ? (1.0f - l2Amt * 0.55f * (0.5f - 0.5f * l2Val))
                    : ((l2Dst == 2 && l2Amt > 0.05f) ? (0.45f + 0.55f * std::pow(std::max(0.0f, 1.0f - l2Ph), 1.5f + l2Amt * 2.0f)) : 1.0f);

                // Stereo Out Mode (Manual p.57: Mono by default, Auto-Stereo when Unison ON, or Stereo voice spread via flt_fat!)
                const float panSpread = uniOn ? 0.0f : ((((vIdx & 1u) == 0u) ? -1.0f : 1.0f) * juce::jlimit(0.0f, 1.0f, s.fltFat) * 0.55f);
                const float panGainL  = 1.0f - std::max(0.0f, panSpread);
                const float panGainR  = 1.0f + std::min(0.0f, panSpread);
                const float progGain  = juce::jlimit(0.05f, 1.15f, s.oscALevel) * ampMod * 0.86f;
                const float dcAlpha   = std::exp(-6.2831853f * 18.0f * invSr);

                float ph1L = v.dx7Phase[0], ph2L = v.dx7Phase[1];
                float ph1R = v.dx7Phase[2], ph2R = v.dx7Phase[3];
                float nzLp = v.vlApPrev;
                float prevInL = v.vlApState, prevInR = v.vlAirLpHi;
                float dcXL = v.laRingPrevL, dcYL = v.laRingDcL;
                float dcXR = v.laRingPrevR, dcYR = v.laRingDcR;
                float sL0 = v.ssm2044[0],  sL1 = v.ssm2044[1],  sL2 = v.ssm2044[2],  sL3 = v.ssm2044[3];
                float sR0 = v.ssm2044R[0], sR1 = v.ssm2044R[1], sR2 = v.ssm2044R[2], sR3 = v.ssm2044R[3];
                uint32_t rng = v.rngState;

                auto stepZdfFilter = [&](float x, float g, float res, float& z0, float& z1, float& z2, float& z3) noexcept -> float
                {
                    if (fltType == 0) // LP 12 dB (2-pole bright/buzzy Oberheim/TB-303 style, Manual p.42 & 81!)
                    {
                        const float damp = juce::jlimit(0.08f, 1.65f, 1.58f - res * 1.48f);
                        const float a1 = 1.0f / (1.0f + g * (g + damp));
                        const float a2 = g * a1;
                        const float a3 = g * a2;
                        const float u = x * (1.0f + 0.24f * res) - 0.14f * fastTanh(z0 * 1.3f);
                        const float v3 = u - z1;
                        const float v1 = a1 * z0 + a2 * v3;
                        const float v2 = z1 + a2 * z0 + a3 * v3;
                        z0 = 2.0f * v1 - z0; z1 = 2.0f * v2 - z1;
                        return v2;
                    }
                    if (fltType == 1 || fltType == 2 || fltType == 3) // 24 dB LP / 24 dB HP / 12+12 dB BP Dual-Cascade ZDF SVF!
                    {
                        const float damp1 = juce::jlimit(0.10f, 1.90f, 1.85f - res * 1.62f);
                        const float a1 = 1.0f / (1.0f + g * (g + damp1));
                        const float a2 = g * a1; const float a3 = g * a2;
                        const float u1 = x * (1.0f + 0.28f * res) - 0.12f * fastTanh(z0 * 1.35f);
                        const float v3a = u1 - z1;
                        const float v1a = a1 * z0 + a2 * v3a;
                        const float v2a = z1 + a2 * z0 + a3 * v3a;
                        z0 = 2.0f * v1a - z0; z1 = 2.0f * v2a - z1;
                        const float hp1 = u1 - damp1 * v1a - v2a;
                        const float st1 = (fltType == 1) ? v2a : ((fltType == 2) ? hp1 : v1a);

                        const float damp2 = juce::jlimit(0.14f, 1.75f, 1.70f - res * 1.40f);
                        const float b1 = 1.0f / (1.0f + g * (g + damp2));
                        const float b2 = g * b1; const float b3 = g * b2;
                        const float u2 = fastTanh(st1 * 1.08f);
                        const float v3b = u2 - z3;
                        const float v1b = b1 * z2 + b2 * v3b;
                        const float v2b = z3 + b2 * z2 + b3 * v3b;
                        z2 = 2.0f * v1b - z2; z3 = 2.0f * v2b - z3;
                        const float hp2 = u2 - damp2 * v1b - v2b;
                        return (fltType == 1) ? v2b : ((fltType == 2) ? hp2 : (v1b * 1.35f));
                    }
                    // fltType == 4: Iconic Nord Lead NOTCH + LP 12 dB (Manual p.44 & 81: Notch cascaded into brighter 12dB Lowpass!)
                    const float dampN = juce::jlimit(0.18f, 1.35f, 1.18f - res * 0.88f);
                    const float a1 = 1.0f / (1.0f + g * (g + dampN));
                    const float a2 = g * a1; const float a3 = g * a2;
                    const float v3a = x - z1;
                    const float v1a = a1 * z0 + a2 * v3a;
                    const float v2a = z1 + a2 * z0 + a3 * v3a;
                    z0 = 2.0f * v1a - z0; z1 = 2.0f * v2a - z1;
                    const float notchOut = x - dampN * v1a; // Pure 2-pole Notch!

                    const float gLp = g * 2.15f; // Bright 12dB LP above notch for silky phaser-like vocal shimmer (Manual p.44!)
                    const float dampL = juce::jlimit(0.18f, 1.55f, 1.50f - res * 1.24f);
                    const float b1 = 1.0f / (1.0f + gLp * (gLp + dampL));
                    const float b2 = gLp * b1; const float b3 = gLp * b2;
                    const float v3b = notchOut - z3;
                    const float v1b = b1 * z2 + b2 * v3b;
                    const float v2b = z3 + b2 * z2 + b3 * v3b;
                    z2 = 2.0f * v1b - z2; z3 = 2.0f * v2b - z3;
                    return v2b * 1.08f;
                };

                for (int i = 0; i < activeLen; ++i)
                {
                    cutCur += dCut;
                    resCur += dRes;

                    // Noise generator (when OSC 2 == Noise, Manual p.38)
                    float nzS = 0.0f;
                    if (w2 == 3)
                    {
                        rng = rng * 1664525u + 1013904223u;
                        const float rawN = ((static_cast<float>(rng >> 8) * (1.0f / 8388608.0f)) - 1.0f) * noiseNorm;
                        nzLp += nzAlpha * (rawN - nzLp);
                        nzS = nzLp * 0.92f;
                    }

                    // Channel L Oscillator Pair (OSC 1 + OSC 2 w/ Deep Linear FM & Hard Sync!)
                    const float o2L = (w2 == 3) ? nzS : evalNlOsc(w2, ph2L, dt2L, pwDuty);
                    const float fmDt1L = (fmAmt > 0.002f) ? juce::jlimit(-0.42f, 0.42f, dt1L * (1.0f + fmAmt * 4.2f * o2L)) : dt1L;
                    const float o1L = evalNlOsc(w1, ph1L, fmDt1L, pwDuty);

                    ph1L += fmDt1L;
                    bool wrap1L = false; float frac1L = 0.0f;
                    if (ph1L >= 1.0f) { ph1L -= std::floor(ph1L); wrap1L = true; frac1L = ph1L / std::max(1e-6f, std::abs(fmDt1L)); }
                    else if (ph1L < 0.0f) { ph1L -= std::floor(ph1L); }
                    if (syncOn && wrap1L) ph2L = frac1L * dt2L;
                    else { ph2L += dt2L; if (ph2L >= 1.0f) ph2L -= 1.0f; }

                    const float mixL = (o1L * g1 + o2L * g2) * 0.56f;
                    float mixR = mixL;

                    if (uniOn)
                    {
                        // Channel R Detuned Unison Pair (true Nord Lead Auto-Stereo Unison!)
                        const float o2R = (w2 == 3) ? nzS : evalNlOsc(w2, ph2R, dt2R, pwDuty);
                        const float fmDt1R = (fmAmt > 0.002f) ? juce::jlimit(-0.42f, 0.42f, dt1R * (1.0f + fmAmt * 4.2f * o2R)) : dt1R;
                        const float o1R = evalNlOsc(w1, ph1R, fmDt1R, pwDuty);
                        ph1R += fmDt1R;
                        bool wrap1R = false; float frac1R = 0.0f;
                        if (ph1R >= 1.0f) { ph1R -= std::floor(ph1R); wrap1R = true; frac1R = ph1R / std::max(1e-6f, std::abs(fmDt1R)); }
                        else if (ph1R < 0.0f) { ph1R -= std::floor(ph1R); }
                        if (syncOn && wrap1R) ph2R = frac1R * dt2R;
                        else { ph2R += dt2R; if (ph2R >= 1.0f) ph2R -= 1.0f; }
                        mixR = (o1R * g1 + o2R * g2) * 0.56f;
                    }

                    // 2x-Oversampled 5-Mode ZDF Filter (Mono when Unison OFF -> ultra-low CPU; Dual-Stereo when Unison ON!)
                    const float gFlt = std::tan(cutCur * inv2SrPi);
                    const float xL0 = 0.5f * (prevInL + mixL); prevInL = mixL;
                    const float yL = 0.5f * (stepZdfFilter(xL0, gFlt, resCur, sL0, sL1, sL2, sL3)
                                           + stepZdfFilter(mixL, gFlt, resCur, sL0, sL1, sL2, sL3));
                    float yR = yL;
                    if (uniOn)
                    {
                        const float xR0 = 0.5f * (prevInR + mixR); prevInR = mixR;
                        yR = 0.5f * (stepZdfFilter(xR0, gFlt, resCur, sR0, sR1, sR2, sR3)
                                   + stepZdfFilter(mixR, gFlt, resCur, sR0, sR1, sR2, sR3));
                    }

                    dcYL = yL - dcXL + dcAlpha * dcYL; dcXL = yL;
                    dcYR = yR - dcXR + dcAlpha * dcYR; dcXR = yR;
                    toFltL[i] = dcYL * progGain * panGainL;
                    toFltR[i] = dcYR * progGain * panGainR;
                }

                auto cleanF = [](float x) noexcept { return (x > -1e3f && x < 1e3f) ? x : 0.0f; };
                v.dx7Phase[0] = ph1L; v.dx7Phase[1] = ph2L; v.dx7Phase[2] = ph1R; v.dx7Phase[3] = ph2R;
                v.vlApPrev    = cleanF(nzLp); v.vlApState = cleanF(prevInL); v.vlAirLpHi = cleanF(prevInR);
                v.laRingPrevL = cleanF(dcXL); v.laRingDcL = cleanF(dcYL);
                v.laRingPrevR = cleanF(dcXR); v.laRingDcR = cleanF(dcYR);
                v.ssm2044[0]  = cleanF(sL0); v.ssm2044[1] = cleanF(sL1); v.ssm2044[2] = cleanF(sL2); v.ssm2044[3] = cleanF(sL3);
                v.ssm2044R[0] = cleanF(sR0); v.ssm2044R[1]= cleanF(sR1); v.ssm2044R[2]= cleanF(sR2); v.ssm2044R[3]= cleanF(sR3);
                v.smoothCtrlA = cutTarget;
                v.smoothCtrlB = resTarget;
                v.rngState    = rng;

                if (anyBypass)
                {
                    std::fill(bypassL, bypassL + activeLen, 0.0f);
                    std::fill(bypassR, bypassR + activeLen, 0.0f);
                }
            }
            // === DEDICATED 2020 MOOG SUBHARMONICON SEMI-MODULAR POLYRHYTHMIC SYNTHESIZER (Model_Subharmonix) ===
            // Official Moog Subharmonicon Owner's Manual (pp.1-58 & Signal Flow p.55) + 2022 Patch Book:
            //   1) 2 Analog VCOs (VCO 1, VCO 2) + 4 Mixtur-Trautonium Subharmonic Oscillators (f / N, N = 1..16!)
            //   2) Authentic 3-Position VCO WAVE Switch (Manual pp.19-20):
            //        0 = UP (Square for VCO + SUB 1 + SUB 2)
            //        1 = MID (VCO = Pulse w/ AUDIO-RATE SUB 1 Sawtooth PWM! SUB 1 & SUB 2 = Sawtooth!)
            //        2 = DOWN (Sawtooth for VCO + SUB 1 + SUB 2)
            //   3) Dual 4-Step Analog Sequencers (SEQ 1, SEQ 2) w/ SEQ OCT (+/-1, +/-2, +/-5 Oct) & 5 QUANTIZE Modes:
            //        0=OFF, 1=12-ET, 2=8-ET (Diatonic), 3=12-JI (Pure Ratios), 4=8-JI (Pure Diatonic Ratios, p.17!)
            //   4) 4 Independent Schillinger/Rhythmicon Polyrhythm Generators (Divisors /1..16 -> SEQ 1 / SEQ 2, OR/XOR Logic!)
            //   5) 6-Channel Warm CP3 Analog Mixer -> 2x-OS 4-Pole (-24 dB/Oct) Self-Oscillating Moog Transistor Ladder Filter!
            //   6) Dual Sample-Accurate Moog Non-Interruptible-Attack AD Envelopes (VCA EG & Bipolar VCF EG, pp.24-25!)
            //   7) 8 Curated 32-Point Patchbay Routings (Normalled, CLOCK->VCA Drums, VCF->PWM, VCA->VCO2 FM, SUB2->Cutoff FM, Unison, Bateria Self-Osc Kick, SEQ2->VCO1 Subs!)
            else if (s.synthModel == Model_Subharmonix)
            {
                const auto& trig     = FastTrigLUT::get();
                const float invSr    = 1.0f / std::max(8000.0f, sr);
                const float inv2SrPi = 3.14159265f / (2.0f * std::max(8000.0f, sr));
                const float atVal    = juce::jlimit(0.0f, 1.0f, std::max(aftertouch, v.mpePressureSmooth));

                auto fastTanh = [](float x) noexcept -> float
                {
                    x = juce::jlimit(-2.95f, 2.95f, x);
                    const float x2 = x * x;
                    return x * (27.0f + x2) / (27.0f + 9.0f * x2);
                };

                auto polyBlep = [](float t, float dt) noexcept -> float
                {
                    if (dt <= 0.0f) return 0.0f;
                    if (t < dt) { const float x = t / dt; return x + x - x * x - 1.0f; }
                    if (t > 1.0f - dt) { const float x = (t - 1.0f) / dt; return x * x + x + x + 1.0f; }
                    return 0.0f;
                };
                auto renderSaw = [&](float ph, float dt) noexcept -> float
                {
                    return (2.0f * ph - 1.0f) - polyBlep(ph, dt);
                };
                auto renderPulse = [&](float ph, float dt, float duty) noexcept -> float
                {
                    float y = (ph < duty) ? 1.0f : -1.0f;
                    y += polyBlep(ph, dt);
                    float ph2 = ph - duty; if (ph2 < 0.0f) ph2 += 1.0f;
                    y -= polyBlep(ph2, dt);
                    return y;
                };

                // Exact Quantizer (Manual pp.17 & 21: 0=OFF, 1=12-ET, 2=8-ET, 3=12-JI, 4=8-JI)
                const int quantMode = juce::jlimit(0, 4, s.fltMode);
                auto quantizeOctToRatio = [&](float octOffset) noexcept -> float
                {
                    if (quantMode == 0)
                        return std::pow(2.0f, octOffset);
                    if (quantMode == 1) // 12-ET Chromatic
                        return std::pow(2.0f, std::round(octOffset * 12.0f) / 12.0f);
                    if (quantMode == 2) // 8-ET Diatonic Major Scale (7 degrees/oct + octave)
                    {
                        static constexpr float kDiaSt[7] = { 0.0f, 2.0f, 4.0f, 5.0f, 7.0f, 9.0f, 11.0f };
                        const int idx = static_cast<int>(std::round(octOffset * 7.0f));
                        int oct = idx / 7; int deg = idx % 7;
                        if (deg < 0) { deg += 7; oct -= 1; }
                        return std::pow(2.0f, static_cast<float>(oct) + kDiaSt[deg] / 12.0f);
                    }
                    if (quantMode == 3) // 12-JI Pure Just Intonation Chromatic
                    {
                        static constexpr float kJi12[12] = {
                            1.0f, 16.0f/15.0f, 9.0f/8.0f, 6.0f/5.0f, 5.0f/4.0f, 4.0f/3.0f,
                            45.0f/32.0f, 3.0f/2.0f, 8.0f/5.0f, 5.0f/3.0f, 9.0f/5.0f, 15.0f/8.0f
                        };
                        const int idx = static_cast<int>(std::round(octOffset * 12.0f));
                        int oct = idx / 12; int deg = idx % 12;
                        if (deg < 0) { deg += 12; oct -= 1; }
                        return std::pow(2.0f, static_cast<float>(oct)) * kJi12[deg];
                    }
                    // 4 = 8-JI Pure Diatonic Just Intonation (exact ratios from Manual p.17!)
                    static constexpr float kJi8[7] = { 1.0f, 9.0f/8.0f, 5.0f/4.0f, 4.0f/3.0f, 3.0f/2.0f, 5.0f/3.0f, 15.0f/8.0f };
                    const int idx = static_cast<int>(std::round(octOffset * 7.0f));
                    int oct = idx / 7; int deg = idx % 7;
                    if (deg < 0) { deg += 7; oct -= 1; }
                    return std::pow(2.0f, static_cast<float>(oct)) * kJi8[deg];
                };

                // Front-panel transport & patchbay controls
                const bool  playRun    = s.subDirect;         // PLAY: 1=Polyrhythm Sequencer running, 0=Direct Single Percussive Hit
                const bool  egTrigger  = s.flt2On;            // EG: 1=ON (percussive AD per step), 0=HELD (smooth pitch steps)
                const bool  xorLogic   = s.flt2Parallel;      // Rhythm Logic: 0=OR, 1=XOR (Manual MIDI CC 113!)
                const int   patchMode  = juce::jlimit(0, 7, s.flt2Mode); // 32-Point Patchbay Curated Routing (0..7)
                const float seqOctSpan = (s.oscAOct < 0) ? 1.0f : ((s.oscAOct == 0) ? 2.0f : 5.0f); // SEQ OCT: +/-1, +/-2, +/-5 (p.28!)

                // Unpack per-voice sequencer & dual AD envelope state
                int seq1Step = v.clavWriteIdx & 3;
                int seq2Step = (v.clavWriteIdx >> 2) & 3;
                int vcaStage = (v.clavWriteIdx >> 4) & 3; // 0=IDLE, 1=ATTACK, 2=DECAY
                int vcfStage = (v.clavWriteIdx >> 6) & 3;
                float vcaEg  = v.vlPrevSample;
                float vcfEg  = v.vlCurrSample;
                float clkPh  = v.vlStepPhase;
                int   clkTk  = v.vlWriteIdx;
                float clkGate = v.vlApPrev;

                // Consume live UI RESET / NEXT / TRIGGER button requests (atomic lock-free!)
                if (subhPendingReset.exchange(false, std::memory_order_acq_rel))
                {
                    seq1Step = 0; seq2Step = 0; clkPh = 0.0f; clkTk = 0;
                    if (vcaStage != 1) vcaStage = 1;
                    if (vcfStage != 1) vcfStage = 1;
                    clkGate = 1.0f;
                }
                if (subhPendingNext.exchange(false, std::memory_order_acq_rel))
                {
                    seq1Step = (seq1Step + 1) & 3;
                    seq2Step = (seq2Step + 1) & 3;
                }
                if (subhPendingTrig.exchange(false, std::memory_order_acq_rel))
                {
                    if (vcaStage != 1) vcaStage = 1;
                    if (vcfStage != 1) vcfStage = 1;
                    clkGate = 1.0f;
                }

                // 4 Polyrhythm Generators: integer divisors /16..1 CW (Manual p.30!)
                const int rDiv[4] = {
                    juce::jlimit(1, 16, 16 - static_cast<int>(std::round(juce::jlimit(0.0f, 1.0f, s.oscAWidth) * 15.0f))),
                    juce::jlimit(1, 16, 16 - static_cast<int>(std::round(juce::jlimit(0.0f, 1.0f, s.oscBWidth) * 15.0f))),
                    juce::jlimit(1, 16, 16 - static_cast<int>(std::round(juce::jlimit(0.0f, 1.0f, s.fltFat)    * 15.0f))),
                    juce::jlimit(1, 16, 16 - static_cast<int>(std::round(juce::jlimit(0.0f, 1.0f, s.fltDrive)  * 15.0f)))
                };
                const int rRoute[4] = {
                    juce::jlimit(0, 3, s.lfoShape[0]), // 0=OFF, 1=SEQ1, 2=SEQ2, 3=SEQ1+2
                    juce::jlimit(0, 3, s.lfoShape[1]),
                    juce::jlimit(0, 3, s.lfoShape[2]),
                    juce::jlimit(0, 3, s.subShape)
                };
                const float clkHz  = juce::jlimit(0.333f, 32.0f, s.lfoRate[0]);
                const float clkDt  = clkHz * invSr;

                // Dual 4-Step Sequencer Bipolar Pitch Values (-1..+1, Manual pp.26-27!)
                const float seq1Vals[4] = { s.modAmt[1], s.modAmt[2], s.modAmt[3], s.modAmt[4] };
                const float seq2Vals[4] = { s.modAmt[5], s.modAmt[6], s.modAmt[7], s.oscAPan };

                // SEQ 1 / SEQ 2 Assign bitmasks (bit0=OSC, bit1=SUB1, bit2=SUB2)
                const int seq1Mask = juce::jlimit(0, 7, s.oscAWarpMode);
                const int seq2Mask = juce::jlimit(0, 7, s.oscBWarpMode);

                // Base Subharmonic Integer Divisors (CW = /1 unison .. CCW = /16 lowest undertone, Manual pp.18-20!)
                const int baseSub1A = juce::jlimit(1, 16, 16 - static_cast<int>(std::round(juce::jlimit(0.0f, 1.0f, s.oscAWarpAmt) * 15.0f)));
                const int baseSub2A = juce::jlimit(1, 16, 16 - static_cast<int>(std::round(juce::jlimit(0.0f, 1.0f, s.oscAWtPos)   * 15.0f)));
                const int baseSub1B = juce::jlimit(1, 16, 16 - static_cast<int>(std::round(juce::jlimit(0.0f, 1.0f, s.oscBWarpAmt) * 15.0f)));
                const int baseSub2B = juce::jlimit(1, 16, 16 - static_cast<int>(std::round(juce::jlimit(0.0f, 1.0f, s.oscBWtPos)   * 15.0f)));

                const int wave1 = juce::jlimit(0, 2, s.oscAWt); // 0=SQ, 1=SQ+Sub1SawPWM, 2=SAW
                const int wave2 = juce::jlimit(0, 2, s.oscBWt);

                // 6-Channel Mixer Levels (Manual pp.21-22)
                const float lv1   = juce::jlimit(0.0f, 1.0f, s.oscALevel);
                const float lv1s1 = juce::jlimit(0.0f, 1.0f, s.oscABlend);
                const float lv1s2 = juce::jlimit(0.0f, 1.0f, s.oscADetune);
                const float lv2   = juce::jlimit(0.0f, 1.0f, s.oscBLevel);
                const float lv2s1 = juce::jlimit(0.0f, 1.0f, s.oscBBlend);
                const float lv2s2 = juce::jlimit(0.0f, 1.0f, s.oscBDetune);
                const float outVol = juce::jlimit(0.05f, 1.25f, s.subLevel) * 1.38f;

                // Dual AD Envelope rates (1 ms..5 s Attack, 5 ms..6 s Decay, Manual pp.24-25!)
                const float vcaAtkInc = 1.0f / std::max(1.0f, juce::jlimit(0.001f, 5.0f, s.envA[0]) * sr);
                const float vcaDecMul = std::exp(-5.2f / std::max(1.0f, juce::jlimit(0.005f, 6.0f, s.envD[0]) * sr));
                const float vcfAtkInc = 1.0f / std::max(1.0f, juce::jlimit(0.001f, 5.0f, s.envA[1]) * sr);
                const float vcfDecMul = std::exp(-5.2f / std::max(1.0f, juce::jlimit(0.005f, 6.0f, s.envD[1]) * sr));
                const float clkGateDec = std::exp(-1.0f / std::max(1.0f, 0.048f * sr));
                const float vcfEgAmt  = juce::jlimit(-1.0f, 1.0f, s.modAmt[0]);

                // Base VCO Frequencies (quantized + vintage thermal drift + pitch bend + mod wheel cutoff macro!)
                const float vntC1   = s.vintageDrift * trig.sin01(v.vintageDriftPhase) * 4.5f;
                const float vntC2   = s.vintageDrift * trig.sin01(v.vintageDriftPhase + 0.37f) * 5.0f;
                const float vco1KnobOct = (static_cast<float>(s.oscASemi) + s.oscAFine * 0.01f) / 12.0f;
                const float vco2KnobOct = (static_cast<float>(s.oscBSemi) + s.oscBFine * 0.01f) / 12.0f;
                const float mwCutOct    = effModWheel * 2.2f + atVal * 1.0f;

                const float baseCutTarget = juce::jlimit(22.0f, std::min(19200.0f, 0.42f * sr),
                    s.fltCutoff * std::pow(2.0f, mwCutOct));
                const float baseResTarget = (patchMode == 6)
                    ? juce::jlimit(0.86f, 0.985f, 0.88f + s.fltRes * 0.11f) // Patch 6: BATERIA Self-Oscillating Kick!
                    : juce::jlimit(0.0f, 0.985f, s.fltRes * 1.08f);

                float cutCur = (v.smoothCtrlA < 0.0f) ? baseCutTarget : v.smoothCtrlA;
                float resCur = (v.smoothCtrlB < 0.0f) ? baseResTarget : v.smoothCtrlB;
                const float dCut = (baseCutTarget - cutCur) / static_cast<float>(std::max(1, activeLen));
                const float dRes = (baseResTarget - resCur) / static_cast<float>(std::max(1, activeLen));

                // Helper to recompute 6 oscillator increments whenever SEQ 1 or SEQ 2 steps!
                float dt1 = 0.0f, dt1s1 = 0.0f, dt1s2 = 0.0f;
                float dt2 = 0.0f, dt2s1 = 0.0f, dt2s2 = 0.0f;
                auto updateOscFreqs = [&](float vcaFmOct) noexcept
                {
                    const float s1Cv = seq1Vals[seq1Step];
                    const float s2Cv = seq2Vals[seq2Step];
                    const float s1Oct = ((seq1Mask & 1) != 0) ? (s1Cv * seqOctSpan) : 0.0f;
                    const float s2Oct = (patchMode == 5)
                        ? (s1Cv * seqOctSpan) // Patch 5: SEQ 1 -> VCO 1 + VCO 2 Unison!
                        : (((seq2Mask & 1) != 0) ? (s2Cv * seqOctSpan) : 0.0f);

                    const float f1 = juce::jlimit(16.0f, std::min(10000.0f, 0.42f * sr),
                        baseFreq * mpeBendRatio * quantizeOctToRatio(vco1KnobOct + s1Oct) * std::pow(2.0f, vntC1 / 1200.0f));
                    const float f2 = juce::jlimit(16.0f, std::min(10000.0f, 0.42f * sr),
                        baseFreq * mpeBendRatio * quantizeOctToRatio(vco2KnobOct + s2Oct) * std::pow(2.0f, vcaFmOct + vntC2 / 1200.0f));

                    // Subharmonic integer divisors (/1..16) with optional SEQ ASSIGN modulation!
                    const int s1SubShift = static_cast<int>(std::round(-s1Cv * 5.0f));
                    const int s2SubShift = static_cast<int>(std::round(-s2Cv * 5.0f));
                    const int div1A = juce::jlimit(1, 16, baseSub1A + (((seq1Mask & 2) != 0) ? s1SubShift : 0) + ((patchMode == 7) ? s2SubShift : 0));
                    const int div2A = juce::jlimit(1, 16, baseSub2A + (((seq1Mask & 4) != 0) ? s1SubShift : 0) + ((patchMode == 7) ? s2SubShift : 0));
                    const int div1B = juce::jlimit(1, 16, baseSub1B + (((seq2Mask & 2) != 0) ? s2SubShift : 0));
                    const int div2B = juce::jlimit(1, 16, baseSub2B + (((seq2Mask & 4) != 0) ? s2SubShift : 0));

                    dt1   = f1 * invSr;
                    dt1s1 = (f1 / static_cast<float>(div1A)) * invSr;
                    dt1s2 = (f1 / static_cast<float>(div2A)) * invSr;
                    dt2   = f2 * invSr;
                    dt2s1 = (f2 / static_cast<float>(div1B)) * invSr;
                    dt2s2 = (f2 / static_cast<float>(div2B)) * invSr;
                };
                updateOscFreqs(0.0f);

                float p1 = v.dx7Phase[0], p1s1 = v.dx7Phase[1], p1s2 = v.dx7Phase[2];
                float p2 = v.dx7Phase[3], p2s1 = v.dx7Phase[4], p2s2 = v.dx7Phase[5];
                float prevInL = v.vlApState, prevInR = v.vlAirLpHi;
                float l0 = v.ssm2044[0],  l1 = v.ssm2044[1],  l2 = v.ssm2044[2],  l3 = v.ssm2044[3];
                float r0 = v.ssm2044R[0], r1 = v.ssm2044R[1], r2 = v.ssm2044R[2], r3 = v.ssm2044R[3];
                float dcXL = v.laRingPrevL, dcYL = v.laRingDcL;
                float dcXR = v.laRingPrevR, dcYR = v.laRingDcR;
                const float dcAlpha = std::exp(-6.2831853f * 16.0f * invSr);
                uint32_t rng = v.rngState;
                float trigFlash = subhTrigLed.load(std::memory_order_relaxed) * 0.88f;

                // 2x-Oversampled Zero-Delay Feedback (ZDF) 4-Pole (-24 dB/Oct) Self-Oscillating Moog Transistor Ladder Filter!
                // Feedback-path saturation (fastTanh(S * 1.25f)) gives instant full-headroom sine self-oscillation >= 85% RES (Manual p.23 & 47)!
                auto stepMoogLadder = [&](float x, float g, float kRes, float& s0, float& s1, float& s2, float& s3) noexcept -> float
                {
                    const float g2 = g * g;
                    const float g3 = g2 * g;
                    const float G4 = g2 * g2;
                    const float S  = g3 * s0 + g2 * s1 + g * s2 + s3;
                    const float fb = kRes * (fastTanh((S - 0.10f * x) * 0.72f) * 1.3889f);
                    const float u  = fastTanh(((x - fb) / (1.0f + kRes * G4)) * 0.45f) * 2.22f;
                    const float v0 = (u  - s0) * g; const float y0 = v0 + s0; s0 = y0 + v0;
                    const float v1 = (y0 - s1) * g; const float y1 = v1 + s1; s1 = y1 + v1;
                    const float v2 = (y1 - s2) * g; const float y2 = v2 + s2; s2 = y2 + v2;
                    const float v3 = (y2 - s3) * g; const float y3 = v3 + s3; s3 = y3 + v3;
                    return fastTanh(y3 * 1.28f);
                };

                for (int i = 0; i < activeLen; ++i)
                {
                    cutCur += dCut;
                    resCur += dRes;

                    // 1. Sample-accurate Master Tempo Clock & 4 Polyrhythm Generators (only advance while key held & PLAY=ON!)
                    if (playRun && v.held)
                    {
                        clkPh += clkDt;
                        if (clkPh >= 1.0f)
                        {
                            clkPh -= 1.0f;
                            ++clkTk;
                            clkGate = 1.0f;
                            int hits1 = 0, hits2 = 0;
                            for (int r = 0; r < 4; ++r)
                            {
                                if (rRoute[r] != 0 && (clkTk % rDiv[r]) == 0)
                                {
                                    if ((rRoute[r] & 1) != 0) ++hits1;
                                    if ((rRoute[r] & 2) != 0) ++hits2;
                                }
                            }
                            const bool adv1 = xorLogic ? ((hits1 & 1) == 1) : (hits1 > 0);
                            const bool adv2 = xorLogic ? ((hits2 & 1) == 1) : (hits2 > 0);
                            if (adv1) seq1Step = (seq1Step + 1) & 3;
                            if (adv2) seq2Step = (seq2Step + 1) & 3;
                            if (adv1 || adv2)
                            {
                                updateOscFreqs(patchMode == 3 ? (vcaEg * 1.5f) : 0.0f);
                                trigFlash = 1.0f;
                                // Official Manual pp.24-25: Non-Interruptible Attack AD EGs!
                                if (egTrigger)
                                {
                                    if (vcaStage != 1) vcaStage = 1;
                                    if (vcfStage != 1) vcfStage = 1;
                                }
                            }
                        }
                    }

                    // 2. Sample-accurate Dual Moog AD Envelopes (VCA EG & VCF EG)
                    if (vcaStage == 1)
                    {
                        vcaEg += vcaAtkInc;
                        if (vcaEg >= 1.0f) { vcaEg = 1.0f; vcaStage = egTrigger ? 2 : 0; }
                    }
                    else if (vcaStage == 2)
                    {
                        vcaEg *= vcaDecMul;
                        if (vcaEg < 1e-4f) { vcaEg = 0.0f; vcaStage = 0; }
                    }
                    else if (!egTrigger && v.held)
                    {
                        vcaEg = 1.0f; // EG = HELD (Manual p.29!)
                    }

                    if (vcfStage == 1)
                    {
                        vcfEg += vcfAtkInc;
                        if (vcfEg >= 1.0f) { vcfEg = 1.0f; vcfStage = egTrigger ? 2 : 0; }
                    }
                    else if (vcfStage == 2)
                    {
                        vcfEg *= vcfDecMul;
                        if (vcfEg < 1e-4f) { vcfEg = 0.0f; vcfStage = 0; }
                    }
                    else if (!egTrigger && v.held)
                    {
                        vcfEg = 1.0f;
                    }
                    clkGate *= clkGateDec;

                    // Patch #3 (VCA EG -> VCO 2 Pitch FM): percussive pitch-drop on VCO 2!
                    const float effDt2   = (patchMode == 3) ? (dt2   * (1.0f + vcaEg * 1.45f)) : dt2;
                    const float effDt2s1 = (patchMode == 3) ? (dt2s1 * (1.0f + vcaEg * 1.45f)) : dt2s1;
                    const float effDt2s2 = (patchMode == 3) ? (dt2s2 * (1.0f + vcaEg * 1.45f)) : dt2s2;

                    // 3. Render 6 Analog Oscillators (2 VCOs + 4 Mixtur-Trautonium Subharmonics!)
                    p1 += dt1;     if (p1 >= 1.0f)   p1 -= 1.0f;
                    p1s1 += dt1s1; if (p1s1 >= 1.0f) p1s1 -= 1.0f;
                    p1s2 += dt1s2; if (p1s2 >= 1.0f) p1s2 -= 1.0f;
                    p2 += effDt2;     if (p2 >= 1.0f)   p2 -= 1.0f;
                    p2s1 += effDt2s1; if (p2s1 >= 1.0f) p2s1 -= 1.0f;
                    p2s2 += effDt2s2; if (p2s2 >= 1.0f) p2s2 -= 1.0f;

                    float o1s1, o1s2, o1;
                    if (wave1 == 0) // UP: Square + Square Subs
                    {
                        const float pw = (patchMode == 2) ? juce::jlimit(0.08f, 0.92f, 0.50f + (vcfEg - 0.5f) * 0.78f) : 0.50f;
                        o1s1 = renderPulse(p1s1, dt1s1, pw);
                        o1s2 = renderPulse(p1s2, dt1s2, pw);
                        o1   = renderPulse(p1,   dt1,   pw);
                    }
                    else if (wave1 == 1) // MIDDLE: SUB1/2 = Sawtooth, VCO1 = Pulse w/ AUDIO-RATE SUB1 Saw PWM (Manual p.19!)
                    {
                        o1s1 = renderSaw(p1s1, dt1s1);
                        o1s2 = renderSaw(p1s2, dt1s2);
                        const float pw = (patchMode == 2)
                            ? juce::jlimit(0.08f, 0.92f, 0.50f + (vcfEg - 0.5f) * 0.78f)
                            : juce::jlimit(0.07f, 0.93f, 0.50f + o1s1 * 0.43f);
                        o1 = renderPulse(p1, dt1, pw);
                    }
                    else // DOWN: Sawtooth + Sawtooth Subs
                    {
                        o1s1 = renderSaw(p1s1, dt1s1);
                        o1s2 = renderSaw(p1s2, dt1s2);
                        o1   = renderSaw(p1,   dt1);
                    }

                    float o2s1, o2s2, o2;
                    if (wave2 == 0)
                    {
                        const float pw = (patchMode == 2) ? juce::jlimit(0.08f, 0.92f, 0.50f + (vcfEg - 0.5f) * 0.78f) : 0.50f;
                        o2s1 = renderPulse(p2s1, effDt2s1, pw);
                        o2s2 = renderPulse(p2s2, effDt2s2, pw);
                        o2   = renderPulse(p2,   effDt2,   pw);
                    }
                    else if (wave2 == 1)
                    {
                        o2s1 = renderSaw(p2s1, effDt2s1);
                        o2s2 = renderSaw(p2s2, effDt2s2);
                        const float pw = (patchMode == 2)
                            ? juce::jlimit(0.08f, 0.92f, 0.50f + (vcfEg - 0.5f) * 0.78f)
                            : juce::jlimit(0.07f, 0.93f, 0.50f + o2s1 * 0.43f);
                        o2 = renderPulse(p2, effDt2, pw);
                    }
                    else
                    {
                        o2s1 = renderSaw(p2s1, effDt2s1);
                        o2s2 = renderSaw(p2s2, effDt2s2);
                        o2   = renderSaw(p2,   effDt2);
                    }

                    // 4. 6-Channel CP3 Warm Analog Mixer -> Authentic Single 2x-OS 4-Pole Moog Ladder Filter (Signal Flow p.55!)
                    const float bank1 = o1 * lv1 + o1s1 * lv1s1 + o1s2 * lv1s2;
                    const float bank2 = o2 * lv2 + o2s1 * lv2s1 + o2s2 * lv2s2;
                    rng = rng * 1664525u + 1013904223u;
                    const float thermal = ((static_cast<float>(rng >> 8) * (1.0f / 8388608.0f)) - 1.0f) * 0.00055f;
                    const float kickPing = (patchMode == 6) ? (clkGate * 0.55f) : 0.0f;
                    const float mixMono = fastTanh((bank1 * 0.42f + bank2 * 0.42f + kickPing) * 0.94f) + thermal;

                    // 5. 2x-Oversampled 4-Pole (-24 dB/Oct) Self-Oscillating Moog Transistor Ladder Filter!
                    const float sub2FmOct = (patchMode == 4) ? (o1s2 * 2.65f) : 0.0f;
                    const float kickOct   = (patchMode == 6) ? (vcfEg * 2.40f) : 0.0f;
                    const float instCut   = juce::jlimit(22.0f, std::min(19000.0f, 0.41f * sr),
                        cutCur * std::pow(2.0f, vcfEg * vcfEgAmt * 6.2f + sub2FmOct + kickOct));
                    const float gLad  = std::tan(instCut * inv2SrPi);
                    const float gNorm = gLad / (1.0f + gLad);
                    const float kRes  = resCur * 4.52f; // Pure full-headroom sine self-osc >= 88% RES (Manual p.23 & 47!)

                    const float x0 = 0.5f * (prevInL + mixMono); prevInL = mixMono;
                    const float yFlt = 0.5f * (stepMoogLadder(x0, gNorm, kRes, l0, l1, l2, l3)
                                             + stepMoogLadder(mixMono, gNorm, kRes, l0, l1, l2, l3));

                    // 6. Analog VCA (w/ Patch #1 CLOCK->VCA DRUMS chopping!) + Subtle Voice-Card Stereo Width + DC Blocker
                    const float effVca = (patchMode == 1) ? (vcaEg * (0.20f + 0.80f * clkGate)) : vcaEg;
                    const float vPan   = (s.polyMode == 0) ? ((((vIdx & 1u) == 0u) ? -0.14f : 0.14f)) : 0.0f;
                    const float sigL   = yFlt * effVca * outVol * (1.0f - std::max(0.0f, vPan));
                    const float sigR   = yFlt * effVca * outVol * (1.0f + std::min(0.0f, vPan));

                    dcYL = sigL - dcXL + dcAlpha * dcYL; dcXL = sigL;
                    dcYR = sigR - dcXR + dcAlpha * dcYR; dcXR = sigR;
                    toFltL[i] = dcYL;
                    toFltR[i] = dcYR;
                }

                auto cleanF = [](float x) noexcept { return (x > -1e3f && x < 1e3f) ? x : 0.0f; };
                v.dx7Phase[0] = p1; v.dx7Phase[1] = p1s1; v.dx7Phase[2] = p1s2;
                v.dx7Phase[3] = p2; v.dx7Phase[4] = p2s1; v.dx7Phase[5] = p2s2;
                v.vlStepPhase = clkPh;
                v.vlWriteIdx  = clkTk;
                v.clavWriteIdx = (seq1Step & 3) | ((seq2Step & 3) << 2) | ((vcaStage & 3) << 4) | ((vcfStage & 3) << 6);
                v.vlPrevSample = cleanF(vcaEg);
                v.vlCurrSample = cleanF(vcfEg);
                v.vlApPrev     = cleanF(clkGate);
                v.vlApState    = cleanF(prevInL);
                v.vlAirLpHi    = cleanF(prevInR);
                v.laRingPrevL  = cleanF(dcXL); v.laRingDcL = cleanF(dcYL);
                v.laRingPrevR  = cleanF(dcXR); v.laRingDcR = cleanF(dcYR);
                v.ssm2044[0]   = cleanF(l0); v.ssm2044[1]  = cleanF(l1); v.ssm2044[2]  = cleanF(l2); v.ssm2044[3]  = cleanF(l3);
                v.ssm2044R[0]  = cleanF(r0); v.ssm2044R[1] = cleanF(r1); v.ssm2044R[2] = cleanF(r2); v.ssm2044R[3] = cleanF(r3);
                v.smoothCtrlA  = baseCutTarget;
                v.smoothCtrlB  = baseResTarget;
                v.rngState     = rng;

                subhSeq1Step.store(seq1Step, std::memory_order_relaxed);
                subhSeq2Step.store(seq2Step, std::memory_order_relaxed);
                subhTrigLed.store(juce::jlimit(0.0f, 1.0f, trigFlash), std::memory_order_relaxed);

                if (anyBypass)
                {
                    std::fill(bypassL, bypassL + activeLen, 0.0f);
                    std::fill(bypassR, bypassR + activeLen, 0.0f);
                }
            }
            // === DEDICATED MELLOTRON M4000D MICRO DUAL-BANK MASTER-TAPE ENGINE (Model_MelloMicro) ===
            // Official Mellotron M4000D Micro Specs & Sound Card 01 (16 Iconic Mellotron MkI/MkII/M300/M400 & Chamberlin Tapes):
            //   1) Dual Simultaneous Master-Tape Banks (Bank A + Bank B) with seamless A / MIX / B crossfade!
            //   2) True Varispeed PITCH (+/-700 cents) & SPEED (1x / 1/2x / 1/4x): slows pitch, formants, vibrato & bandwidth together!
            //   3) Authentic 8-Second Non-Looping Tape Strip (LOOP=OFF hits tape end at 8s/16s/32s; LOOP=ON sustains infinitely)!
            //   4) Pinch-Roller Engagement Scoop, Dual-Sine Capstan Wow/Flutter, Felt Key Clack & 3/8" Magnetic Oxide Tape Hiss!
            //   5) 3 Hardware Character Preamps (0=M400 Solid-State CMC-10, 1=MkII 1963 British Tube, 2=1950s Chamberlin Lo-Fi Head)!
            //   6) Authentic Passive Analog TONE Knob (650 Hz .. 11 kHz) + Mono Aftertouch +6 dB Analog Volume Swell!
            else if (s.synthModel == Model_MelloMicro)
            {
                const auto& trig  = FastTrigLUT::get();
                const float invSr = 1.0f / std::max(8000.0f, sr);
                const float atVal = juce::jlimit(0.0f, 1.0f, std::max(aftertouch, v.mpePressureSmooth));

                auto fastTanh = [](float x) noexcept -> float
                {
                    x = juce::jlimit(-2.95f, 2.95f, x);
                    const float x2 = x * x;
                    return x * (27.0f + x2) / (27.0f + 9.0f * x2);
                };

                // Front-panel controls
                const int   tapeA     = juce::jlimit(0, 15, static_cast<int>(std::round(juce::jlimit(0.0f, 1.0f, s.oscAWtPos) * 15.0f)));
                const int   tapeB     = juce::jlimit(0, 15, static_cast<int>(std::round(juce::jlimit(0.0f, 1.0f, s.oscBWtPos) * 15.0f)));
                const float mixAB     = juce::jlimit(0.0f, 1.0f, s.oscABlend); // 0=A, 0.5=MIX, 1=B
                const float gainA     = std::cos(mixAB * 1.5707963f);
                const float gainB     = std::sin(mixAB * 1.5707963f);
                const int   speedMode = juce::jlimit(0, 2, s.fltMode);         // 0=1x, 1=1/2x (-1 oct), 2=1/4x (-2 oct)
                const float speedRat  = (speedMode == 0) ? 1.0f : ((speedMode == 1) ? 0.5f : 0.25f);
                const int   charMode  = juce::jlimit(0, 2, s.oscAWarpMode);    // 0=M400, 1=MkII, 2=CHMB
                const float flutter   = juce::jlimit(0.0f, 1.0f, s.fltDrive);
                const float tapeAge   = juce::jlimit(0.0f, 1.0f, s.fltFat);
                const bool  loopMode  = s.subDirect;                           // 0=8s physical tape stop, 1=looped sustain
                const float octMul    = std::pow(2.0f, static_cast<float>(juce::jlimit(-1, 1, s.oscAOct))); // LOW/MID/HIGH switch
                const float pitchSemi = juce::jlimit(-1.0f, 1.0f, s.modAmt[0]) * 7.0f; // +/-700 cents varispeed PITCH!
                const float varispeed = speedRat * std::pow(2.0f, pitchSemi / 12.0f);
                const float atSwell   = 1.0f + atVal * 0.85f; // Official M4000D Micro Mono Aftertouch +6 dB volume swell!
                const float outVol    = juce::jlimit(0.05f, 1.25f, s.subLevel) * atSwell * 1.12f;

                // Acoustic voice recipe for all 16 authentic Sound Card 01 Mellotron & Chamberlin Master Tapes!
                struct TapeVoiceSpec
                {
                    float f1Hz, q1, g1;       // Primary acoustic body / vocal formant
                    float f2Hz, q2, g2;       // Secondary brilliance / vocal formant
                    float detCents;           // Natural multi-player tape ensemble detune
                    float vibHz, vibDepth;    // Baked-on-tape player vibrato (slowed by varispeed!)
                    float breathAmt;          // Chiff / bow-rosin / wind-chest air noise
                    float chiffDur;           // Attack transient breath/mallet burst duration (sec)
                    float waveType;           // 0=Flute/Hollow, 1=Bowed Strings, 2=Choir, 3=Brass, 4=Organ, 5=Celeste/Vibes
                    float decaySec;           // 0=sustained tape, >0=struck bar decay (Celeste/Vibes)
                    float tremHz, tremDepth;  // Motor tremolo (Vibes w/ Vib!)
                };
                static constexpr TapeVoiceSpec kSpec[16] = {
                    // 0: MkII Flute ("Strawberry Fields")
                    {  520.0f, 1.4f, 0.72f, 1750.0f, 2.0f, 0.45f,  2.5f, 5.3f, 0.14f, 0.34f, 0.065f, 0.0f, 0.0f, 0.0f, 0.0f },
                    // 1: M400 3 Violins
                    {  440.0f, 1.5f, 0.68f, 2350.0f, 2.4f, 0.58f,  7.2f, 5.1f, 0.16f, 0.16f, 0.090f, 1.0f, 0.0f, 0.0f, 0.0f },
                    // 2: M400 8 Voice Choir
                    {  620.0f, 2.8f, 0.88f, 1180.0f, 3.2f, 0.76f, 10.5f, 4.7f, 0.12f, 0.22f, 0.110f, 2.0f, 0.0f, 0.0f, 0.0f },
                    // 3: M400 Cello
                    {  210.0f, 1.6f, 0.78f, 1150.0f, 2.1f, 0.52f,  4.8f, 4.5f, 0.13f, 0.18f, 0.100f, 1.0f, 0.0f, 0.0f, 0.0f },
                    // 4: M300 Strings B Low
                    {  260.0f, 1.5f, 0.74f,  980.0f, 1.9f, 0.48f,  8.5f, 4.6f, 0.14f, 0.14f, 0.095f, 1.0f, 0.0f, 0.0f, 0.0f },
                    // 5: M400 16 Violins
                    {  500.0f, 1.4f, 0.65f, 2800.0f, 2.2f, 0.64f, 12.5f, 5.4f, 0.18f, 0.15f, 0.110f, 1.0f, 0.0f, 0.0f, 0.0f },
                    // 6: M400 4V Female Choir
                    {  780.0f, 3.0f, 0.85f, 1520.0f, 3.4f, 0.78f,  9.0f, 5.0f, 0.14f, 0.24f, 0.100f, 2.0f, 0.0f, 0.0f, 0.0f },
                    // 7: M400 Boys Choir
                    {  680.0f, 2.9f, 0.84f, 2150.0f, 3.6f, 0.74f,  6.5f, 4.2f, 0.07f, 0.26f, 0.085f, 2.0f, 0.0f, 0.0f, 0.0f },
                    // 8: MkII Brass
                    {  540.0f, 1.8f, 0.70f, 1850.0f, 2.5f, 0.72f,  6.0f, 5.6f, 0.09f, 0.12f, 0.045f, 3.0f, 0.0f, 0.0f, 0.0f },
                    // 9: M400 2 Brass
                    {  380.0f, 1.6f, 0.74f, 1220.0f, 2.0f, 0.56f,  5.2f, 4.9f, 0.08f, 0.10f, 0.055f, 3.0f, 0.0f, 0.0f, 0.0f },
                    // 10: MkI Rev Organ Loop
                    {  420.0f, 1.3f, 0.62f, 1650.0f, 1.8f, 0.54f,  3.2f, 6.0f, 0.06f, 0.06f, 0.025f, 4.0f, 0.0f, 0.0f, 0.0f },
                    // 11: M400 Pipe Organ
                    {  340.0f, 1.4f, 0.68f, 2200.0f, 1.9f, 0.60f,  4.0f, 0.0f, 0.00f, 0.14f, 0.040f, 4.0f, 0.0f, 0.0f, 0.0f },
                    // 12: M400 '66 Celeste
                    {  920.0f, 1.5f, 0.58f, 3100.0f, 2.2f, 0.66f,  1.8f, 0.0f, 0.00f, 0.16f, 0.020f, 5.0f, 2.1f, 0.0f, 0.0f },
                    // 13: M400 Vibes w/ Vib
                    {  580.0f, 1.4f, 0.64f, 1950.0f, 1.8f, 0.42f,  1.5f, 0.0f, 0.00f, 0.10f, 0.018f, 5.0f, 2.8f, 5.7f, 0.48f },
                    // 14: Chmb 500 Flute
                    {  460.0f, 1.5f, 0.76f, 1480.0f, 2.1f, 0.42f,  3.8f, 5.1f, 0.16f, 0.40f, 0.075f, 0.0f, 0.0f, 0.0f, 0.0f },
                    // 15: Chmb M-Series Cello
                    {  195.0f, 1.7f, 0.80f, 1040.0f, 2.2f, 0.48f,  5.5f, 4.3f, 0.15f, 0.24f, 0.110f, 1.0f, 0.0f, 0.0f, 0.0f }
                };
                const auto& spA = kSpec[tapeA];
                const auto& spB = kSpec[tapeB];

                // Passive Analog Tone (2-Pole -12 dB/oct RC/LC Mellotron roll-off) + Character Preamp Bandwidth!
                const float charBwHz  = (charMode == 0) ? 9800.0f : ((charMode == 1) ? 7200.0f : 5200.0f);
                const float charDrive = (charMode == 0) ? 1.08f   : ((charMode == 1) ? 1.38f   : 1.62f);
                const float toneHz    = juce::jlimit(340.0f, charBwHz, s.fltCutoff * (0.45f + 0.55f * speedRat));
                const float toneAlpha = 1.0f - std::exp(-6.2831853f * toneHz * invSr);
                const float hissAlpha = 1.0f - std::exp(-6.2831853f * (2600.0f * (0.5f + 0.5f * speedRat)) * invSr);
                const float dcAlpha   = std::exp(-6.2831853f * (charMode == 2 ? 95.0f : (charMode == 1 ? 68.0f : 48.0f)) * invSr);

                // Precompute 2-formant SVF coefficients for Bank A & Bank B (scaled by varispeed!)
                const float gA1 = std::min(0.82f, std::tan(3.14159265f * juce::jlimit(80.0f, 0.38f * sr, spA.f1Hz * varispeed) * invSr));
                const float gA2 = std::min(0.82f, std::tan(3.14159265f * juce::jlimit(120.0f, 0.38f * sr, spA.f2Hz * varispeed) * invSr));
                const float rA1 = 1.0f / spA.q1, rA2 = 1.0f / spA.q2;
                const float gB1 = std::min(0.82f, std::tan(3.14159265f * juce::jlimit(80.0f, 0.38f * sr, spB.f1Hz * varispeed) * invSr));
                const float gB2 = std::min(0.82f, std::tan(3.14159265f * juce::jlimit(120.0f, 0.38f * sr, spB.f2Hz * varispeed) * invSr));
                const float rB1 = 1.0f / spB.q1, rB2 = 1.0f / spB.q2;

                // Tape speed & pitch-bend base Hz
                const float rootHz = juce::jlimit(18.0f, 0.38f * sr, baseFreq * octMul * varispeed * mpeBendRatio);

                auto synthBankRaw = [&](const TapeVoiceSpec& sp, float p0, float p1, float p2, float wn, float ageSec) noexcept -> float
                {
                    const float s0 = trig.sin01(p0);
                    const float s1 = trig.sin01(p1);
                    const float s2 = trig.sin01(p2);
                    float y = 0.0f;
                    if (sp.waveType < 0.5f) // Flute: hollow odd-heavy fundamental + 2nd/3rd harmonics + woody chiff
                    {
                        const float h2 = trig.sin01(p0 * 2.0f) * 0.24f;
                        const float h3 = trig.sin01(p0 * 3.0f) * 0.14f;
                        y = (s0 * 0.78f + s1 * 0.22f + h2 + h3);
                    }
                    else if (sp.waveType < 1.5f) // Bowed Strings: 3-player slightly detuned warm saw/tri rosin ensemble
                    {
                        const float saw0 = (2.0f * p0 - 1.0f) * 0.65f + s0 * 0.35f;
                        const float saw1 = (2.0f * p1 - 1.0f) * 0.65f + s1 * 0.35f;
                        const float saw2 = (2.0f * p2 - 1.0f) * 0.65f + s2 * 0.35f;
                        y = (saw0 + saw1 * 0.88f + saw2 * 0.82f) * 0.42f;
                    }
                    else if (sp.waveType < 2.5f) // Choir: multi-voice rich glottal pulse/saw choir cluster
                    {
                        const float gl0 = ((p0 < 0.38f) ? 1.0f : -0.62f) * 0.55f + (2.0f * p0 - 1.0f) * 0.45f;
                        const float gl1 = ((p1 < 0.42f) ? 1.0f : -0.68f) * 0.55f + (2.0f * p1 - 1.0f) * 0.45f;
                        const float gl2 = s2 * 0.65f + (2.0f * p2 - 1.0f) * 0.35f;
                        y = (gl0 + gl1 * 0.90f + gl2 * 0.78f) * 0.40f;
                    }
                    else if (sp.waveType < 3.5f) // Brass: bold bright saw + 2nd/3rd brass harmonics + lip bite
                    {
                        const float br0 = (2.0f * p0 - 1.0f);
                        const float br1 = (2.0f * p1 - 1.0f);
                        const float br2 = trig.sin01(p0 * 2.0f) * 0.35f + trig.sin01(p0 * 3.0f) * 0.22f;
                        y = (br0 * 0.55f + br1 * 0.45f + br2) * 0.65f;
                    }
                    else if (sp.waveType < 4.5f) // Organ: vintage drawbar 16'+8'+4'+2-2/3'+2' pipes
                    {
                        y = s0 * 0.52f + trig.sin01(p0 * 2.0f) * 0.36f + trig.sin01(p1 * 3.0f) * 0.22f
                          + trig.sin01(p2 * 4.0f) * 0.18f + trig.sin01(p0 * 0.5f) * 0.28f;
                        y *= 0.68f;
                    }
                    else // Celeste / Vibes: pure resonant bar + inharmonic metallic shimmer + natural bar decay!
                    {
                        const float barEnv = std::exp(-ageSec / std::max(0.25f, sp.decaySec));
                        const float bellEnv = std::exp(-ageSec * 4.2f);
                        const float trem = (sp.tremDepth > 0.01f) ? (1.0f - sp.tremDepth * (0.5f - 0.5f * trig.sin01(ageSec * sp.tremHz))) : 1.0f;
                        y = (s0 * 0.82f + trig.sin01(p1 * 2.756f) * 0.30f * bellEnv + trig.sin01(p2 * 5.404f) * 0.14f * bellEnv) * barEnv * trem;
                    }
                    // Authentic tape-recorded chiff / bow rosin / mallet attack transient!
                    const float chiffEnv = std::exp(-ageSec / std::max(0.012f, sp.chiffDur));
                    const float air = wn * sp.breathAmt * (0.16f + 0.84f * chiffEnv);
                    return y + air;
                };

                float pA0 = v.dx7Phase[0], pA1 = v.dx7Phase[1], pA2 = v.dx7Phase[2];
                float pB0 = v.dx7Phase[3], pB1 = v.dx7Phase[4], pB2 = v.dx7Phase[5];
                float ageSec = v.laPcmAge;
                float wowPh  = v.vlStepPhase;
                float fA1_lp = v.vlPrevSample, fA1_bp = v.vlCurrSample;
                float fA2_lp = v.vlApPrev,     fA2_bp = v.vlApState;
                float fB1_lp = v.ssm2044[0],   fB1_bp = v.ssm2044[1];
                float fB2_lp = v.ssm2044[2],   fB2_bp = v.ssm2044[3];
                float toneLp1 = v.vlAirLpHi,   toneLp2 = v.dx7Fb2;
                float hissLp = v.dx7Fb1;
                float dcXL   = v.laRingPrevL, dcYL = v.laRingDcL;
                float dcXR   = v.laRingPrevR, dcYR = v.laRingDcR;
                uint32_t rng = v.rngState;
                float pkA = 0.0f, pkB = 0.0f;

                const float detRatA1 = std::pow(2.0f,  spA.detCents / 1200.0f);
                const float detRatA2 = std::pow(2.0f, -spA.detCents * 0.85f / 1200.0f);
                const float detRatB1 = std::pow(2.0f,  spB.detCents / 1200.0f);
                const float detRatB2 = std::pow(2.0f, -spB.detCents * 0.85f / 1200.0f);
                const float charScoop = (charMode == 0) ? 14.0f : ((charMode == 1) ? 28.0f : 38.0f);

                for (int i = 0; i < activeLen; ++i)
                {
                    ageSec += varispeed * invSr; // Real physical tape strip position in seconds!

                    // 1. Authentic 8-Second Non-Looping Physical Tape Stop (when LOOP == OFF!)
                    float tapeStripEnv = 1.0f;
                    if (!loopMode && ageSec > 7.85f)
                        tapeStripEnv = juce::jlimit(0.0f, 1.0f, 1.0f - (ageSec - 7.85f) / 0.18f);

                    // 2. Capstan Flywheel Wow/Flutter + Pinch-Roller Attack Pitch Scoop
                    wowPh += (0.42f * varispeed) * invSr;
                    if (wowPh >= 1.0f) wowPh -= 1.0f;
                    const float wowCents = (trig.sin01(wowPh) * 14.0f + trig.sin01(wowPh * 13.7f) * 6.5f) * (0.14f + 0.86f * flutter);
                    const float scoopCents = -charScoop * (0.25f + 0.75f * flutter) * std::exp(-ageSec * 28.0f);

                    // Baked-on-tape instrument vibrato (slowed down naturally by varispeed!)
                    const float vibA = (spA.vibDepth > 0.0f) ? (trig.sin01(ageSec * spA.vibHz) * spA.vibDepth * 100.0f * std::min(1.0f, ageSec * 3.0f)) : 0.0f;
                    const float vibB = (spB.vibDepth > 0.0f) ? (trig.sin01(ageSec * spB.vibHz + 0.25f) * spB.vibDepth * 100.0f * std::min(1.0f, ageSec * 3.0f)) : 0.0f;

                    const float dtA0 = juce::jlimit(1e-5f, 0.44f, rootHz * std::pow(2.0f, (wowCents + scoopCents + vibA) / 1200.0f) * invSr);
                    const float dtB0 = juce::jlimit(1e-5f, 0.44f, rootHz * std::pow(2.0f, (wowCents + scoopCents + vibB) / 1200.0f) * invSr);

                    pA0 += dtA0;            if (pA0 >= 1.0f) pA0 -= 1.0f;
                    pA1 += dtA0 * detRatA1; if (pA1 >= 1.0f) pA1 -= 1.0f;
                    pA2 += dtA0 * detRatA2; if (pA2 >= 1.0f) pA2 -= 1.0f;
                    pB0 += dtB0;            if (pB0 >= 1.0f) pB0 -= 1.0f;
                    pB1 += dtB0 * detRatB1; if (pB1 >= 1.0f) pB1 -= 1.0f;
                    pB2 += dtB0 * detRatB2; if (pB2 >= 1.0f) pB2 -= 1.0f;

                    rng = rng * 1664525u + 1013904223u;
                    const float wn = (static_cast<float>(rng >> 8) * (1.0f / 8388608.0f)) - 1.0f;
                    hissLp += hissAlpha * (wn - hissLp);

                    // 3. Bank A & Bank B Acoustic Tape Synthesis + Dual Formant Body Resonators!
                    float sigA = 0.0f;
                    if (gainA > 0.002f)
                    {
                        const float rawA = synthBankRaw(spA, pA0, pA1, pA2, hissLp, ageSec);
                        const float hpA1 = rawA - fA1_lp - rA1 * fA1_bp; fA1_bp += gA1 * hpA1; fA1_lp += gA1 * fA1_bp;
                        const float hpA2 = rawA - fA2_lp - rA2 * fA2_bp; fA2_bp += gA2 * hpA2; fA2_lp += gA2 * fA2_bp;
                        sigA = (rawA * 0.28f + fA1_bp * spA.g1 + fA2_bp * spA.g2) * gainA;
                        pkA  = std::max(pkA, std::abs(sigA));
                    }
                    float sigB = 0.0f;
                    if (gainB > 0.002f)
                    {
                        const float rawB = synthBankRaw(spB, pB0, pB1, pB2, hissLp, ageSec);
                        const float hpB1 = rawB - fB1_lp - rB1 * fB1_bp; fB1_bp += gB1 * hpB1; fB1_lp += gB1 * fB1_bp;
                        const float hpB2 = rawB - fB2_lp - rB2 * fB2_bp; fB2_bp += gB2 * hpB2; fB2_lp += gB2 * fB2_bp;
                        sigB = (rawB * 0.28f + fB1_bp * spB.g1 + fB2_bp * spB.g2) * gainB;
                        pkB  = std::max(pkB, std::abs(sigB));
                    }

                    // 4. Mechanical Felt Key-Click + 3/8" Magnetic Tape Oxide Hiss + Preamp Character Saturation + Passive Tone!
                    const float keyClick = wn * tapeAge * 0.14f * std::exp(-ageSec * 220.0f);
                    const float tapeHiss = hissLp * (0.004f + 0.022f * tapeAge) * (charMode == 2 ? 1.65f : 1.0f);
                    const float preTape  = ((sigA + sigB) * tapeStripEnv + keyClick + tapeHiss);
                    const float satTape  = fastTanh(preTape * (charDrive + tapeAge * 0.45f)) / (0.88f + 0.25f * charDrive);
                    toneLp1 += toneAlpha * (satTape - toneLp1);
                    toneLp2 += toneAlpha * (toneLp1 - toneLp2);

                    // Subtle organic stereo image (Bank A slightly left, Bank B slightly right when blended!)
                    const float bankDiff = (sigA - sigB) * 0.14f * tapeStripEnv;
                    const float sigL = (toneLp2 + bankDiff) * outVol;
                    const float sigR = (toneLp2 - bankDiff) * outVol;

                    dcYL = sigL - dcXL + dcAlpha * dcYL; dcXL = sigL;
                    dcYR = sigR - dcXR + dcAlpha * dcYR; dcXR = sigR;
                    toFltL[i] = dcYL;
                    toFltR[i] = dcYR;
                }

                auto cleanF = [](float x) noexcept { return (x > -1e3f && x < 1e3f) ? x : 0.0f; };
                v.dx7Phase[0] = pA0; v.dx7Phase[1] = pA1; v.dx7Phase[2] = pA2;
                v.dx7Phase[3] = pB0; v.dx7Phase[4] = pB1; v.dx7Phase[5] = pB2;
                v.laPcmAge     = ageSec;
                v.vlStepPhase  = wowPh;
                v.vlPrevSample = cleanF(fA1_lp); v.vlCurrSample = cleanF(fA1_bp);
                v.vlApPrev     = cleanF(fA2_lp); v.vlApState    = cleanF(fA2_bp);
                v.ssm2044[0]   = cleanF(fB1_lp); v.ssm2044[1]   = cleanF(fB1_bp);
                v.ssm2044[2]   = cleanF(fB2_lp); v.ssm2044[3]   = cleanF(fB2_bp);
                v.vlAirLpHi    = cleanF(toneLp1);
                v.dx7Fb2       = cleanF(toneLp2);
                v.dx7Fb1       = cleanF(hissLp);
                v.laRingPrevL  = cleanF(dcXL); v.laRingDcL = cleanF(dcYL);
                v.laRingPrevR  = cleanF(dcXR); v.laRingDcR = cleanF(dcYR);
                v.rngState     = rng;

                // Update live Dual-TFT green bar meters & 25-key Fatar C3-C5 keybed LED mask!
                melloMeterA.store(juce::jlimit(0.0f, 1.0f, pkA * 1.45f), std::memory_order_relaxed);
                melloMeterB.store(juce::jlimit(0.0f, 1.0f, pkB * 1.45f), std::memory_order_relaxed);
                if (v.held)
                {
                    const int rel25 = v.midiNote - 48; // C3..C5 on 25-key Fatar keybed
                    if (rel25 >= 0 && rel25 < 25)
                        melloKeyMask.fetch_or(1u << static_cast<uint32_t>(rel25), std::memory_order_relaxed);
                }

                if (anyBypass)
                {
                    std::fill(bypassL, bypassL + activeLen, 0.0f);
                    std::fill(bypassR, bypassR + activeLen, 0.0f);
                }
            }
            // Official Sequential Prophet-5 User's Guide (v1.3) + SSM2040/SSI2140 & CEM3320 Schematic Physics:
            //   1) Dual CEM 3340 Analog VCOs w/ Simultaneous Additive Waveshapes (Osc A: Saw+Pulse; Osc B: Saw+Tri+Pulse)
            //   2) True Sub-Sample Hard Sync (Osc A synced to Osc B!) + Osc B LO FREQ (5x Per-Voice Poly LFO!) & KBD OFF (9-Oct Drone!)
            //   3) Authentic Per-Voice Audio-Rate & Envelope POLY-MOD (Filt Env & Osc B -> Freq A / PW A / Filter Cutoff!)
            //   4) Global LFO (0.022..110 Hz, Additive Unipolar Saw + Bipolar Tri + Unipolar Square Trill) + Noise Source Mix WHEEL-MOD!
            //   5) Switchable 2x-OS 4-Pole 24 dB/oct Filter + Matched Envelope Curve (Manual pp.22, 25):
            //        - REV 1/2 (flt2On=0): Dave Rossum SSI 2140 / SSM 2040 (4 inverting asymmetric OTA stages + flatter SSM Env + CA3280 VCA!)
            //        - REV 3   (flt2On=1): Doug Curtis CEM 3320 (linearized punchy 4-pole OTA + curvier Curtis Env + CEM3360 VCA!)
            //   6) Authentic Rev 4 -> Rev 1 VINTAGE Per-Voice Calibration Snapshots (pitch, key-scale, cutoff, ADSR & VCA!)
            //   7) Authentic 5-Voice UNISON Stacking (up to 10 detuned CEM3340 oscillators on one note!)
            else if (s.synthModel == Model_OracleV)
            {
                const float invSr    = 1.0f / std::max(8000.0f, sr);
                const float inv2SrPi = 3.14159265f / (2.0f * std::max(8000.0f, sr));
                auto polyBlep = [](float t, float dt) noexcept -> float
                {
                    if (dt <= 1e-6f) return 0.0f;
                    if (t < dt) { const float x = t / dt; return x + x - x * x - 1.0f; }
                    if (t > 1.0f - dt) { const float x = (t - 1.0f) / dt; return x * x + x + x + 1.0f; }
                    return 0.0f;
                };
                auto fastTanh = [](float x) noexcept -> float
                {
                    x = juce::jlimit(-2.95f, 2.95f, x);
                    const float x2 = x * x;
                    return x * (27.0f + x2) / (27.0f + 9.0f * x2);
                };
                auto wrapUnit = [](float x) noexcept -> float
                {
                    if (!(x > -1e6f && x < 1e6f)) return 0.0f;
                    x -= std::floor(x);
                    return (x >= 0.0f && x < 1.0f) ? x : 0.0f;
                };
                auto safeSt = [](float x) noexcept -> float { return (x > -4.0f && x < 4.0f) ? x : 0.0f; };

                // 1. Per-Voice Deterministic Rev 4 -> Rev 1 VINTAGE Calibration Snapshot (Manual p.36: zero random jitter on retrigger!)
                static constexpr float kP5PitchC[5] = { -11.5f, +8.5f, -4.2f, +13.0f, -6.8f };
                static constexpr float kP5ScaleC[5] = {  +3.2f, -2.8f, +1.5f,  -4.0f, +2.1f };
                static constexpr float kP5CutOct[5] = { -0.26f, +0.21f, -0.10f, +0.30f, -0.15f };
                static constexpr float kP5VcaG[5]   = {  0.96f,  1.04f,  0.99f,  1.05f,  0.97f };
                static constexpr float kP5Pan[5]    = { -0.62f, +0.58f, -0.24f, +0.70f, -0.44f };

                const size_t slot = vIdx % 5u;
                const float vnt   = juce::jlimit(0.0f, 1.0f, s.vintageDrift);
                const float octFromC4 = (static_cast<float>(v.midiNote) - 60.0f) * (1.0f / 12.0f);
                const float vPitchMulA = std::pow(2.0f, (kP5PitchC[slot] * vnt + kP5ScaleC[slot] * vnt * octFromC4) * (1.0f / 1200.0f));
                const float vPitchMulB = std::pow(2.0f, (-kP5PitchC[slot] * 0.65f * vnt + kP5ScaleC[slot] * 0.8f * vnt * octFromC4) * (1.0f / 1200.0f));
                const float vCutMul    = std::pow(2.0f, kP5CutOct[slot] * vnt);
                const float vVcaMul    = 1.0f + (kP5VcaG[slot] - 1.0f) * vnt;

                // 2. Simultaneous Additive CEM 3340 Waveshape Masks (with backward-compat fallback for older patches!)
                int maskA = s.oscAWt & 3;
                if (maskA == 0) maskA = (s.oscAWtPos > 0.82f) ? 2 : 1; // 1=Saw, 2=Pulse, 3=Saw+Pulse
                int maskB = s.oscBWt & 7;
                if (maskB == 0) maskB = (s.oscBWtPos < 0.50f) ? 2 : ((s.oscBWtPos > 0.82f) ? 4 : 1); // 1=Saw, 2=Tri, 4=Pulse
                const bool aSaw = (maskA & 1) != 0, aPls = (maskA & 2) != 0;
                const bool bSaw = (maskB & 1) != 0, bTri = (maskB & 2) != 0, bPls = (maskB & 4) != 0;
                const float aWaveNorm = 1.0f / std::sqrt(static_cast<float>(std::max(1, (aSaw ? 1 : 0) + (aPls ? 1 : 0))));
                const float bWaveNorm = 1.0f / std::sqrt(static_cast<float>(std::max(1, (bSaw ? 1 : 0) + (bTri ? 1 : 0) + (bPls ? 1 : 0))));
                const float basePwA   = juce::jlimit(0.05f, 0.95f, s.oscAWtPos);
                const float basePwB   = juce::jlimit(0.05f, 0.95f, s.oscBWtPos);

                // 3. Frequencies: Osc A (4-oct + Master Tune), Osc B (4-oct / 9-oct KBD OFF / LO FREQ Per-Voice LFO!)
                const bool syncOn   = (s.oscAWarpMode == Warp_Sync);
                const bool oscBLo   = s.subOn;       // OSC B LO FREQ switch -> Per-Voice Polyphonic LFO!
                const bool oscBKbd  = !s.subDirect;  // OSC B KEYBOARD switch (default ON; OFF -> 9-oct free-run drone!)
                const float p5PitchBend = mpeBendRatio; // Exact Pitch Wheel / MPE bend!
                const float fABase = juce::jlimit(16.0f, 0.42f * sr,
                    baseFreq * p5PitchBend * vPitchMulA
                    * std::pow(2.0f, static_cast<float>(s.oscAOct) + (static_cast<float>(s.oscASemi) + s.oscAFine * 0.01f) * (1.0f / 12.0f)));

                float fBBase = 0.0f;
                if (oscBLo)
                {
                    // Per-voice Polyphonic LFO mode (0.05 Hz .. 28 Hz, keyboard-tracked if KBD ON!)
                    const float semiNorm = juce::jlimit(0.0f, 1.0f, (static_cast<float>(s.oscBSemi) + 12.0f) * (1.0f / 24.0f));
                    const float octMul   = std::pow(2.0f, static_cast<float>(s.oscBOct));
                    const float kbdScale = oscBKbd ? std::pow(2.0f, octFromC4 * 0.65f) : 1.0f;
                    fBBase = juce::jlimit(0.04f, 36.0f, (0.18f * std::pow(96.0f, semiNorm)) * octMul * kbdScale);
                }
                else if (oscBKbd)
                {
                    fBBase = juce::jlimit(16.0f, 0.42f * sr,
                        baseFreq * p5PitchBend * vPitchMulB
                        * std::pow(2.0f, static_cast<float>(s.oscBOct) + (static_cast<float>(s.oscBSemi) + (s.oscAFine + s.oscBFine) * 0.01f) * (1.0f / 12.0f)));
                }
                else
                {
                    // KBD OFF: 9-octave free-run drone/modulator centered on C4 (261.63 Hz)!
                    const float freeSemi = static_cast<float>(s.oscBOct) * 24.0f + static_cast<float>(s.oscBSemi) * 2.0f + s.oscBFine * 0.01f;
                    fBBase = juce::jlimit(12.0f, 0.42f * sr, 261.6256f * std::pow(2.0f, freeSemi * (1.0f / 12.0f)));
                }

                // 4. Switchable REV 1/2 (Rossum SSI 2140 / SSM 2040 + flatter SSM Env) vs REV 3 (Curtis CEM 3320 + curvier Curtis Env)!
                const bool isRev3 = s.flt2On;
                const float rawFltEnv = juce::jlimit(0.0f, 1.0f, envVal[1]);
                const float fltEnv = isRev3
                    ? (rawFltEnv * (0.36f + 0.64f * rawFltEnv))               // Snappy curved CEM 3310 exponential envelope!
                    : (0.56f * rawFltEnv + 0.44f * std::sqrt(rawFltEnv));     // Flatter, organic SSM 2050 Rev 1/2 envelope!

                // 5. Poly-Mod Matrix (Manual pp.34-35: Filter Env & Osc B -> simultaneous FREQ A / PW A / FILTER!)
                // Stored in zero-clamp lfo1_shape (0..8): bit0=FREQ A, bit1=PW A, bit2=FILTER
                const float pmEnvAmt  = juce::jlimit(-1.0f, 1.0f, s.modAmt[2]);
                const float pmOscBAmt = juce::jlimit(0.0f, 1.0f, s.oscAWarpAmt);
                const int   pmMask    = s.lfoShape[0] & 7;
                const bool  pmToFrqA  = (pmMask & 1) != 0;
                const bool  pmToPwA   = (pmMask & 2) != 0;
                const bool  pmToFlt   = (pmMask & 4) != 0;

                // 6. Global LFO (Additive Unipolar Saw + Bipolar Tri + Unipolar Sqr Trill) & Wheel-Mod (LFO <-> Noise Source Mix!)
                // LFO Wave bitmask in zero-clamp flt2_mode (0..7): bit0=SAW, bit1=TRI, bit2=SQR
                int lfoMask = s.flt2Mode & 7;
                if (lfoMask == 0) lfoMask = 2; // Default Bipolar Triangle
                const float lfoNorm   = juce::jlimit(0.0f, 1.0f, std::log(std::max(0.05f, s.lfoRate[0]) / 0.05f) / std::log(40.0f / 0.05f));
                const float p5LfoHz   = 0.022f * std::pow(22727.0f, lfoNorm * 0.85f);
                const float dLfoPh    = p5LfoHz * invSr;
                const float wmSrcMix  = juce::jlimit(0.0f, 1.0f, s.oscADetune); // 0=100% LFO, 1=100% White Noise!
                const float effTouch  = juce::jlimit(0.0f, 1.0f, std::max(aftertouch, v.mpePressureSmooth));
                const float atDepth   = juce::jlimit(0.0f, 1.0f, std::abs(s.modAmt[4]));
                const float wmDepth   = juce::jlimit(0.0f, 1.4f, std::abs(s.modAmt[1]) + effModWheel * 0.95f + effTouch * atDepth * 0.65f);
                // Wheel-Mod Dest split across zero-clamp lfo2_shape (bit0=FRQ A, bit1=FRQ B, bit2=FILT) & lfo3_shape (bit0=PW A, bit1=PW B)
                const int   wmMaskA   = s.lfoShape[1] & 7;
                const int   wmMaskB   = s.lfoShape[2] & 3;
                const bool  wmAnySel  = (wmMaskA != 0) || (wmMaskB != 0);
                const bool  wmFrqA    = wmAnySel ? ((wmMaskA & 1) != 0) : (effModWheel > 0.01f);
                const bool  wmFrqB    = wmAnySel ? ((wmMaskA & 2) != 0) : (effModWheel > 0.01f);
                const bool  wmFlt     = (wmMaskA & 4) != 0;
                const bool  wmPwA     = (wmMaskB & 1) != 0;
                const bool  wmPwB     = (wmMaskB & 2) != 0;

                // 7. Velocity (Filt & Amp) + Aftertouch (Filt) + 3-State Filter Keyboard Tracking (OFF / HALF / FULL)!
                const float velAmt    = juce::jlimit(0.0f, 1.0f, std::abs(s.modAmt[3]));
                const float velFltMul = (1.0f - velAmt) + velAmt * (0.28f + 0.95f * v.velocity);
                const float velAmpMul = (1.0f - velAmt * 0.55f) + (velAmt * 0.55f) * (0.45f + 0.75f * v.velocity);
                const float ktAmt     = (s.fltKeytrack < 0.25f) ? 0.0f : ((s.fltKeytrack < 0.75f) ? 0.5f : 1.0f);
                const float ktMul     = std::pow(2.0f, octFromC4 * ktAmt);
                const float envFltOct = s.modAmt[0] * fltEnv * 5.2f * velFltMul
                                      + (pmToFlt ? (pmEnvAmt * fltEnv * 3.8f) : 0.0f)
                                      + effTouch * atDepth * 2.4f;
                const float maxCutHz  = std::min(19200.0f, 0.42f * sr);
                const float cutTarget = juce::jlimit(20.0f, maxCutHz, s.fltCutoff * ktMul * vCutMul * std::pow(2.0f, juce::jlimit(-4.5f, 6.5f, envFltOct)));
                const float resTarget = juce::jlimit(0.0f, 0.96f, s.fltRes);

                float cutCur = (v.smoothCtrlA < 0.0f) ? cutTarget : v.smoothCtrlA;
                float resCur = (v.smoothCtrlB < 0.0f) ? resTarget : v.smoothCtrlB;
                const float invLen = 1.0f / static_cast<float>(std::max(1, activeLen));
                const float dCut   = (cutTarget - cutCur) * invLen;
                const float dRes   = (resTarget - resCur) * invLen;

                // 8. Mixer Levels & Authentic Unison Voice Stack (1..5 voices = up to 10 CEM3340 VCOs!)
                const float lvlA   = s.oscAOn ? juce::jlimit(0.0f, 1.0f, s.oscALevel) : 0.0f;
                const float lvlB   = (s.oscBOn && !oscBLo) ? juce::jlimit(0.0f, 1.0f, s.oscBLevel) : 0.0f;
                const float lvlNz  = juce::jlimit(0.0f, 1.0f, s.noiseLevel) * 0.48f;
                const int   uniCnt = juce::jlimit(1, 5, s.oscAUnison);
                const float uniDet = 0.0032f + juce::jlimit(0.0f, 1.0f, s.oscABlend) * 0.0155f; // Hardware Unison detune 0..8!
                const float mixDrive = 1.0f + juce::jlimit(0.0f, 1.0f, s.fltDrive) * 1.65f;
                const float satComp  = 1.0f / (1.0f + juce::jlimit(0.0f, 1.0f, s.fltDrive) * 0.48f);
                const float nzSrNorm = std::sqrt(std::max(0.5f, sr * (1.0f / 48000.0f)));
                const float dcAlpha  = std::exp(-6.2831853f * 18.0f * invSr);
                const float cHpA     = 1.0f - std::exp(-6.2831853f * 28.0f * invSr);
                const float fmKls    = 1.0f / (1.0f + (fABase + fBBase) / (0.23f * sr));

                // Subtle voice-card stereo spread (authentic studio depth while keeping solid center!)
                const float vPan = (uniCnt > 1) ? 0.0f : (kP5Pan[slot] * (0.12f + 0.30f * vnt));
                const float panL = std::sqrt(0.5f * (1.0f - vPan)) * 1.4142f;
                const float panR = std::sqrt(0.5f * (1.0f + vPan)) * 1.4142f;

                float phA   = wrapUnit(v.dx7Phase[0]);
                float phB   = wrapUnit(v.dx7Phase[1]);
                float phU1  = wrapUnit(v.dx7Phase[2]);
                float phU2  = wrapUnit(v.dx7Phase[3]);
                float phU3  = wrapUnit(v.dx7Phase[4]);
                float phU4  = wrapUnit(v.dx7Phase[5]);
                float lfoPh = p5LfoPhStart;
                float s0 = safeSt(v.ssm2044[0]), s1 = safeSt(v.ssm2044[1]), s2 = safeSt(v.ssm2044[2]), s3 = safeSt(v.ssm2044[3]);
                float prevIn = safeSt(v.ssmPrevIn);
                float fbHp   = safeSt(v.dx7Fb1);
                float dcX    = safeSt(v.laRingPrevL), dcY = safeSt(v.laRingDcL);
                uint32_t rng = v.rngState;

                const float pmEnvFrqOct = pmToFrqA ? (pmEnvAmt * fltEnv * 3.5f) : 0.0f;
                const float pmEnvPwOff  = pmToPwA  ? (pmEnvAmt * fltEnv * 0.42f) : 0.0f;

                for (int i = 0; i < activeLen; ++i)
                {
                    cutCur += dCut;
                    resCur += dRes;

                    // White Noise (SR-invariant power density)
                    rng = rng * 1664525u + 1013904223u;
                    const float wNoise = ((static_cast<float>(rng >> 8) * (1.0f / 8388608.0f)) - 1.0f);

                    // Global LFO (Exact Manual p.31: Unipolar Saw, Bipolar Tri, Unipolar Square Trill — additive!)
                    lfoPh += dLfoPh; if (lfoPh >= 1.0f) lfoPh -= 1.0f;
                    float lfoOut = 0.0f;
                    if (lfoMask & 1) lfoOut += lfoPh;                                                      // Unipolar Saw (0..+1)
                    if (lfoMask & 2) lfoOut += (lfoPh < 0.25f ? (4.0f * lfoPh) : (lfoPh < 0.75f ? (2.0f - 4.0f * lfoPh) : (4.0f * lfoPh - 4.0f))); // Bipolar Tri
                    if (lfoMask & 4) lfoOut += (lfoPh < 0.5f ? 1.0f : 0.0f);                               // Unipolar Square Trill (0 / +1)
                    const float wmSig = (lfoOut * (1.0f - wmSrcMix) + wNoise * wmSrcMix * 0.65f) * wmDepth;

                    // --- CEM 3340 OSCILLATOR B ---
                    const float fBMod = wmFrqB ? std::pow(2.0f, juce::jlimit(-2.0f, 2.0f, wmSig * 0.22f)) : 1.0f;
                    const float dtB   = juce::jlimit(1e-6f, 0.44f, fBBase * fBMod * invSr);
                    phB += dtB;
                    bool bWrapped = false;
                    float bWrapFrac = 0.0f;
                    if (phB >= 1.0f) { phB -= 1.0f; bWrapped = true; bWrapFrac = phB / std::max(1e-6f, dtB); }

                    const float pwB = juce::jlimit(0.04f, 0.96f, basePwB + (wmPwB ? (wmSig * 0.38f) : 0.0f));
                    float sigB = 0.0f;
                    if (bSaw) sigB += (2.0f * phB - 1.0f) - (oscBLo ? 0.0f : polyBlep(phB, dtB));
                    if (bTri) sigB += (phB < 0.25f) ? (4.0f * phB) : ((phB < 0.75f) ? (2.0f - 4.0f * phB) : (4.0f * phB - 4.0f));
                    if (bPls)
                    {
                        float pB = (phB < pwB ? 1.0f : -1.0f);
                        if (!oscBLo)
                        {
                            pB += polyBlep(phB, dtB);
                            float phBb = phB - pwB; if (phBb < 0.0f) phBb += 1.0f;
                            pB -= polyBlep(phBb, dtB);
                        }
                        sigB += (pB - (2.0f * pwB - 1.0f)) * 0.92f;
                    }
                    sigB *= bWaveNorm;

                    // --- CEM 3340 OSCILLATOR A (with Audio-Rate Poly-Mod FM/PWM + True Sub-Sample Hard Sync to Osc B!) ---
                    const float pmOscBFrqOct = (pmToFrqA && pmOscBAmt > 0.002f) ? (sigB * pmOscBAmt * 2.45f * fmKls) : 0.0f;
                    const float wmFrqAOct    = wmFrqA ? (wmSig * 0.22f) : 0.0f;
                    const float dtA          = juce::jlimit(1e-6f, 0.44f, fABase * std::pow(2.0f, juce::jlimit(-3.5f, 4.5f, pmEnvFrqOct + pmOscBFrqOct + wmFrqAOct)) * invSr);
                    if (syncOn && bWrapped && !oscBLo)
                        phA = juce::jlimit(0.0f, 0.999f, bWrapFrac * dtA); // Exact sub-sample Hard Sync reset!
                    else
                    {
                        phA += dtA;
                        if (phA >= 1.0f) phA -= 1.0f;
                    }

                    const float pwA = juce::jlimit(0.04f, 0.96f, basePwA + pmEnvPwOff
                                                   + (pmToPwA ? (sigB * pmOscBAmt * 0.42f) : 0.0f)
                                                   + (wmPwA   ? (wmSig * 0.38f) : 0.0f));
                    float sigA = 0.0f;
                    if (aSaw) sigA += (2.0f * phA - 1.0f) - polyBlep(phA, dtA);
                    if (aPls)
                    {
                        float pA = (phA < pwA ? 1.0f : -1.0f) + polyBlep(phA, dtA);
                        float phAb = phA - pwA; if (phAb < 0.0f) phAb += 1.0f;
                        pA -= polyBlep(phAb, dtA);
                        sigA += (pA - (2.0f * pwA - 1.0f)) * 0.92f;
                    }
                    sigA *= aWaveNorm;

                    // Authentic 5-Voice UNISON Stacking (adds 4 detuned CEM3340 voices when UNISON is engaged!)
                    float uniSig = 0.0f;
                    if (uniCnt > 1)
                    {
                        const float dU1 = std::min(0.44f, dtA * (1.0f - uniDet));
                        const float dU2 = std::min(0.44f, dtA * (1.0f + uniDet));
                        const float dU3 = std::min(0.44f, dtA * (1.0f - uniDet * 1.75f));
                        const float dU4 = std::min(0.44f, dtA * (1.0f + uniDet * 1.75f));
                        phU1 += dU1; if (phU1 >= 1.0f) phU1 -= 1.0f;
                        phU2 += dU2; if (phU2 >= 1.0f) phU2 -= 1.0f;
                        uniSig += ((2.0f * phU1 - 1.0f - polyBlep(phU1, dU1)) + (2.0f * phU2 - 1.0f - polyBlep(phU2, dU2))) * 0.36f;
                        if (uniCnt >= 4)
                        {
                            phU3 += dU3; if (phU3 >= 1.0f) phU3 -= 1.0f;
                            phU4 += dU4; if (phU4 >= 1.0f) phU4 -= 1.0f;
                            uniSig += ((2.0f * phU3 - 1.0f - polyBlep(phU3, dU3)) + (2.0f * phU4 - 1.0f - polyBlep(phU4, dU4))) * 0.30f;
                        }
                    }

                    // --- PROPHET-5 MIXER (Manual p.21: hot levels organically overdrive the filter!) ---
                    const float selfOscSeed = (resCur > 0.80f) ? (wNoise * 0.0022f) : 0.0f;
                    const float mixRaw = (sigA * lvlA + sigB * lvlB + uniSig * (lvlA * 0.85f) + wNoise * lvlNz * nzSrNorm) * (0.62f * mixDrive)
                                       + selfOscSeed;

                    // --- 2x-OVERSAMPLED SWITCHABLE 4-POLE 24 dB/oct FILTER: REV 1/2 (SSI 2140 / SSM 2040) vs REV 3 (CEM 3320)! ---
                    const float pmFltAudioOct = (pmToFlt && pmOscBAmt > 0.002f) ? (sigB * pmOscBAmt * 3.1f) : 0.0f;
                    const float wmFltOct      = wmFlt ? (wmSig * 2.2f) : 0.0f;
                    const float instCut = juce::jlimit(20.0f, maxCutHz, cutCur * std::pow(2.0f, juce::jlimit(-4.0f, 5.0f, pmFltAudioOct + wmFltOct)));
                    const float g = std::tan(instCut * inv2SrPi);
                    const float a = g / (1.0f + g);

                    const float xOs[2] = { 0.5f * (prevIn + mixRaw), mixRaw };
                    prevIn = mixRaw;
                    float fltY = 0.0f;

                    const float resCurve = resCur * (0.46f + 0.54f * resCur);
                    if (!isRev3)
                    {
                        // REV 1/2: Dave Rossum SSM 2040 / SSI 2140 — strictly passive 4-pole ZDF w/ inter-stage asymmetric OTA saturation (|slope| <= 1.0 -> zero parasitic self-growth!)
                        const float k2040    = resCurve * 6.25f;
                        const float bassComp = 1.0f + k2040 * 0.36f; // Iconic thick SSM2040 low-end body!
                        for (int os = 0; os < 2; ++os)
                        {
                            fbHp += cHpA * (s3 - fbHp);
                            const float fb = fastTanh((s3 - fbHp) * 1.12f + 0.05f) - 0.0499f;
                            const float u  = fastTanh((xOs[os] * bassComp - k2040 * fb) * 0.94f + 0.06f) - 0.0599f;
                            const float v0 = (u  - s0) * a; const float y0 = v0 + s0; s0 = juce::jlimit(-3.0f, 3.0f, y0 + v0);
                            const float t0 = fastTanh(y0 * 0.985f - 0.040f) + 0.0400f;
                            const float v1 = (t0 - s1) * a; const float y1 = v1 + s1; s1 = juce::jlimit(-3.0f, 3.0f, y1 + v1);
                            const float t1 = fastTanh(y1 * 0.985f + 0.040f) - 0.0400f;
                            const float v2 = (t1 - s2) * a; const float y2 = v2 + s2; s2 = juce::jlimit(-3.0f, 3.0f, y2 + v2);
                            const float t2 = fastTanh(y2 * 0.985f - 0.032f) + 0.0320f;
                            const float v3 = (t2 - s3) * a; const float y3 = v3 + s3; s3 = juce::jlimit(-3.0f, 3.0f, y3 + v3);
                            fltY += 0.5f * y3 * 1.32f;
                        }
                        // CA3280 OTA VCA warm subtle asymmetric saturation
                        fltY = (fastTanh(fltY * 1.14f + 0.040f) - 0.0400f) * satComp;
                    }
                    else
                    {
                        // REV 3: Doug Curtis CEM 3320 — linearized, brighter, punchy 80s clarity & clean clinical sine self-oscillation!
                        const float k3320    = resCurve * 5.60f;
                        const float bassComp = 1.0f + k3320 * 0.24f;
                        for (int os = 0; os < 2; ++os)
                        {
                            fbHp += cHpA * (s3 - fbHp);
                            const float fb = fastTanh((s3 - fbHp) * 1.03f);
                            const float u  = fastTanh((xOs[os] * bassComp - k3320 * fb) * 0.90f);
                            const float v0 = (u  - s0) * a; const float y0 = v0 + s0; s0 = juce::jlimit(-3.0f, 3.0f, y0 + v0);
                            const float v1 = (y0 - s1) * a; const float y1 = v1 + s1; s1 = juce::jlimit(-3.0f, 3.0f, y1 + v1);
                            const float v2 = (y1 - s2) * a; const float y2 = v2 + s2; s2 = juce::jlimit(-3.0f, 3.0f, y2 + v2);
                            const float v3 = (y2 - s3) * a; const float y3 = v3 + s3; s3 = juce::jlimit(-3.0f, 3.0f, y3 + v3);
                            fltY += 0.5f * y3 * 1.40f;
                        }
                        // CEM3360 VCA clean punchy high-headroom stage
                        fltY = fastTanh(fltY * 1.02f) * satComp;
                    }

                    // 18 Hz DC Blocker + Vintage per-voice VCA trim + Velocity Amp scaling + Voice-card stereo image!
                    dcY = fltY - dcX + dcAlpha * dcY; dcX = fltY;
                    const float voiceOut = dcY * (vVcaMul * velAmpMul * 1.18f);
                    toFltL[i] = voiceOut * panL;
                    toFltR[i] = voiceOut * panR;
                }

                auto cleanF = [](float x) noexcept { return (x > -1e3f && x < 1e3f) ? x : 0.0f; };
                v.dx7Phase[0] = phA;  v.dx7Phase[1] = phB;
                v.dx7Phase[2] = phU1; v.dx7Phase[3] = phU2; v.dx7Phase[4] = phU3; v.dx7Phase[5] = phU4;
                v.ssm2044[0]  = cleanF(s0); v.ssm2044[1] = cleanF(s1); v.ssm2044[2] = cleanF(s2); v.ssm2044[3] = cleanF(s3);
                v.ssmPrevIn   = cleanF(prevIn);
                v.dx7Fb1      = cleanF(fbHp);
                v.laRingPrevL = cleanF(dcX); v.laRingDcL = cleanF(dcY);
                v.smoothCtrlA = cutTarget;   v.smoothCtrlB = resTarget;
                v.rngState    = rng;

                if (anyBypass)
                {
                    std::fill(bypassL, bypassL + activeLen, 0.0f);
                    std::fill(bypassR, bypassR + activeLen, 0.0f);
                }
            }
            // === DEDICATED ROLAND JUPITER-8 / JUPITER-08 CIRCUIT MODEL (Model_Helios8!) ===
            // Official Roland JUPITER-08 Reference Manual (Rev.02, pp.4-10, 36-37) + 1981 Jupiter-8 Schematic Physics:
            //   1) Dual Discrete VCO-1 & VCO-2 (6 waveforms each: SINE, TRI, SAW, PW, SQR, NOISE) w/ VCO-2 LO FREQ (per-voice sub-LFO!)
            //   2) Authentic Audio-Rate CROSS MOD (VCO-2 -> VCO-1 FM, disabled when SYNC=ON per Manual p.7!) & Sub-Sample Hard SYNC (VCO-1 -> VCO-2!)
            //   3) Full VCO Modulator (LFO MOD, ENV-1 MOD w/ POLARITY INVERT, FREQ MOD Dest: VCO-1/BOTH/VCO-2, PW MOD + PW MODE: LFO/MAN/ENV-1!)
            //   4) Global LFO (SINE/TRI/SAW-DW/SQR/RANDOM/CHAOS) + Per-Voice Smooth DELAY TIME Fade-In (0..3.6s, Manual p.5!)
            //   5) Pre-VCF Non-Resonant 6 dB/oct HPF (20..3200 Hz, Manual p.8!)
            //   6) 2x-OS Strictly Passive Roland IR3109 Quad-OTA VCF (Switchable -12dB Stage-2 Tap vs -24dB 4-Pole Cascade,
            //      3 Vintage Filter Types JP8-1 / JP8-2 / MKS-80, ENV-1/ENV-2 Select, LFO MOD, 0..120% KEY FOLLOW & Pure Sine Self-Osc!)
            //   7) Glossy Roland BA662 OTA VCA w/ 4-Step LFO Tremolo (0..3, Manual p.9!) + DUAL Stereo Layer & UNISON Stack + CONDITION Calibration!
            else if (s.synthModel == Model_Helios8)
            {
                const float invSr    = 1.0f / std::max(8000.0f, sr);
                const float inv2SrPi = 3.14159265f / (2.0f * std::max(8000.0f, sr));
                auto polyBlep = [](float t, float dt) noexcept -> float
                {
                    if (dt <= 1e-6f) return 0.0f;
                    if (t < dt) { const float x = t / dt; return x + x - x * x - 1.0f; }
                    if (t > 1.0f - dt) { const float x = (t - 1.0f) / dt; return x * x + x + x + 1.0f; }
                    return 0.0f;
                };
                auto fastTanh = [](float x) noexcept -> float
                {
                    x = juce::jlimit(-2.95f, 2.95f, x);
                    const float x2 = x * x;
                    return x * (27.0f + x2) / (27.0f + 9.0f * x2);
                };
                auto wrapUnit = [](float x) noexcept -> float
                {
                    if (!(x > -1e6f && x < 1e6f)) return 0.0f;
                    x -= std::floor(x);
                    return (x >= 0.0f && x < 1.0f) ? x : 0.0f;
                };
                auto safeSt = [](float x) noexcept -> float { return (x > -4.0f && x < 4.0f) ? x : 0.0f; };

                // 1. Deterministic 8-Voice Roland JP-8 CONDITION Calibration (Manual p.37 Cndi + PCH!)
                static constexpr float kJp8PitchC[8] = { -6.5f, +5.2f, -3.1f, +7.8f, -4.8f, +3.6f, -7.2f, +5.9f };
                static constexpr float kJp8CutOct[8] = { -0.15f, +0.12f, -0.07f, +0.17f, -0.10f, +0.09f, -0.16f, +0.13f };
                static constexpr float kJp8Pan[8]    = { -0.68f, +0.64f, -0.34f, +0.72f, -0.52f, +0.40f, -0.76f, +0.58f };

                const size_t slot = vIdx & 7u;
                const float cndi  = juce::jlimit(0.0f, 1.0f, s.vintageDrift);
                const float octFromC4 = (static_cast<float>(v.midiNote) - 60.0f) * (1.0f / 12.0f);
                const float vPitch1 = std::pow(2.0f, kJp8PitchC[slot] * cndi * (1.0f / 1200.0f));
                const float vPitch2 = std::pow(2.0f, -kJp8PitchC[slot] * 0.70f * cndi * (1.0f / 1200.0f));
                const float vCutMul = std::pow(2.0f, kJp8CutOct[slot] * cndi);

                // 2. Waveforms (0=SINE, 1=TRI, 2=SAW, 3=PW, 4=SQR, 5=NOISE; backward-compat fallback via oscAWtPos if oscAWt==0 & pos>=0.55)
                const int w1 = juce::jlimit(0, 5, s.oscAWt);
                const int w2 = juce::jlimit(0, 5, s.oscBWt);

                // 3. Frequencies: VCO-1 (32'..1'), VCO-2 (Normal -12..+24st + Fine +-50c, OR LO FREQ sub-audio LFO!)
                const bool syncOn   = (s.oscAWarpMode == Warp_Sync); // Manual p.7: Sync disables Cross-Mod!
                const bool vco2Lo   = s.subOn;
                const float f1Base  = juce::jlimit(16.0f, 0.42f * sr,
                    baseFreq * mpeBendRatio * vPitch1
                    * std::pow(2.0f, static_cast<float>(s.oscAOct) + (static_cast<float>(s.oscASemi) + s.oscAFine * 0.01f) * (1.0f / 12.0f)));

                float f2Base = 0.0f;
                if (vco2Lo)
                {
                    const float semiNorm = juce::jlimit(0.0f, 1.0f, (static_cast<float>(s.oscBSemi) + 12.0f) * (1.0f / 24.0f));
                    const float octMul   = std::pow(2.0f, static_cast<float>(s.oscBOct));
                    f2Base = juce::jlimit(0.05f, 34.0f, (0.14f * std::pow(120.0f, semiNorm)) * octMul);
                }
                else
                {
                    f2Base = juce::jlimit(16.0f, 0.42f * sr,
                        baseFreq * mpeBendRatio * vPitch2
                        * std::pow(2.0f, static_cast<float>(s.oscBOct) + (static_cast<float>(s.oscBSemi) + (s.oscAFine + s.oscBFine) * 0.01f) * (1.0f / 12.0f)));
                }

                // 4. Dual IR3R01 Envelopes (ENV-1 = envVal[1] w/ POLARITY INVERT, ENV-2 = env0Buf[0]!)
                const bool env1Inv  = s.subDirect; // Manual p.10: ENV-1 POLARITY NORMAL / INVERT!
                const float rawE1   = juce::jlimit(0.0f, 1.0f, envVal[1]);
                const float rawE2   = juce::jlimit(0.0f, 1.0f, env0Buf[0]);
                const float shapedE1 = rawE1 * (0.42f + 0.58f * rawE1); // Snappy IR3R01 curve!
                const float shapedE2 = rawE2 * (0.42f + 0.58f * rawE2);
                const float env1Pol  = env1Inv ? (-shapedE1) : shapedE1;
                const float vcfEnvV  = s.flt2On ? shapedE2 : env1Pol; // Manual p.9: VCF ENV-1 vs ENV-2!

                // 5. Global LFO (6 Waveforms: SINE, TRI, SAW-DW, SQR, RANDOM, CHAOS) + Per-Voice DELAY TIME Fade-In (0..3.6s)!
                const int   lfoWave  = juce::jlimit(0, 5, s.lfoShape[0]);
                const float jp8LfoHz = juce::jlimit(0.05f, 32.0f, s.lfoRate[0]);
                const float dLfoPh   = jp8LfoHz * invSr;
                const float lfoDlySec = juce::jlimit(0.0f, 1.0f, s.oscABlend) * 3.6f; // 0..3.6 s authentic JP-8 LFO Delay!
                const float effTouch  = juce::jlimit(0.0f, 1.0f, std::max(aftertouch, v.mpePressureSmooth));

                // 6. VCO Modulator (Manual p.6): LFO MOD, ENV MOD, FREQ MOD Dest (0=VCO-1, 1=BOTH, 2=VCO-2), PW MOD + PW MODE (0=LFO, 1=MANUAL, 2=ENV-1)
                const int   freqModDst = juce::jlimit(0, 2, s.lfoShape[1]); // 0=VCO-1, 1=BOTH, 2=VCO-2
                const int   pwMode     = juce::jlimit(0, 2, s.lfoShape[2]); // 0=LFO, 1=MANUAL, 2=ENV-1
                const float vcoLfoAmt  = juce::jlimit(0.0f, 1.2f, std::abs(s.modAmt[1]) + effModWheel * 0.65f + effTouch * 0.35f);
                const float vcoEnvAmt  = juce::jlimit(-1.0f, 1.0f, s.modAmt[2]);
                const float pwAmt      = juce::jlimit(0.0f, 1.0f, s.oscAWarpAmt);
                const float xModAmt    = syncOn ? 0.0f : juce::jlimit(0.0f, 1.0f, s.oscBWarpAmt); // Manual p.7: Sync disables Cross-Mod!
                const float vcfLfoAmt  = juce::jlimit(0.0f, 1.0f, std::abs(s.modAmt[3]));
                const int   vcaLfoStep = juce::jlimit(0, 3, s.subShape); // Manual p.9: VCA LFO MOD 0..3!
                static constexpr float kVcaTremDepth[4] = { 0.0f, 0.18f, 0.38f, 0.62f };
                const float vcaTrem    = kVcaTremDepth[vcaLfoStep];

                // 7. Pre-VCF 6dB/oct HPF (20..3200 Hz) & Switchable 12dB/24dB IR3109 VCF + 3 Vintage Filter Types (Manual pp.8-9, 37!)
                const float hpfHz   = juce::jlimit(18.0f, 3200.0f, s.flt2Cutoff);
                const float hpfAlpha = std::exp(-6.2831853f * hpfHz * invSr);
                const bool  is12dB  = (s.fltMode == 0);
                const int   fltType = juce::jlimit(0, 2, s.flt2Mode); // 0=JP8-1 Crisp, 1=JP8-2 Warm Aged, 2=MKS-80 Gloss!
                const float ktAmt   = juce::jlimit(0.0f, 1.0f, s.fltKeytrack) * 1.20f; // Authentic Jupiter-8 0%..120% Key Follow!
                const float ktMul   = std::pow(2.0f, octFromC4 * ktAmt);
                const float vcfEnvOct = s.modAmt[0] * vcfEnvV * 5.6f + effTouch * 1.8f;
                const float maxCutHz  = std::min(19400.0f, 0.42f * sr);
                const float cutTarget = juce::jlimit(20.0f, maxCutHz, s.fltCutoff * ktMul * vCutMul * std::pow(2.0f, juce::jlimit(-5.0f, 6.5f, vcfEnvOct)));
                const float resTarget = juce::jlimit(0.0f, 0.96f, s.fltRes);

                float cutCur = (v.smoothCtrlA < 0.0f) ? cutTarget : v.smoothCtrlA;
                float resCur = (v.smoothCtrlB < 0.0f) ? resTarget : v.smoothCtrlB;
                const float invLen = 1.0f / static_cast<float>(std::max(1, activeLen));
                const float dCut   = (cutTarget - cutCur) * invLen;
                const float dRes   = (resTarget - resCur) * invLen;

                // 8. Mixer, DUAL Layer (oscb_unison >= 2 -> wide detuned Upper+Lower stereo layer!) & UNISON Stack (osca_unison >= 2!)
                const float lvl1   = s.oscAOn ? juce::jlimit(0.0f, 1.0f, s.oscALevel) : 0.0f;
                const float lvl2   = (s.oscBOn && !vco2Lo) ? juce::jlimit(0.0f, 1.0f, s.oscBLevel) : 0.0f;
                const bool  dualOn = (s.oscBUnison >= 2);
                const int   uniCnt = juce::jlimit(1, 4, s.oscAUnison);
                const float detVal = 0.0028f + juce::jlimit(0.0f, 1.0f, s.oscADetune) * 0.014f;
                const float baTone = juce::jlimit(0.0f, 1.0f, s.fltDrive);
                const float driveIn = 1.0f + baTone * 1.15f + (fltType == 1 ? 0.22f : 0.0f);
                const float satComp = 1.0f / (1.0f + baTone * 0.38f);
                const float nzSrNorm = std::sqrt(std::max(0.5f, sr * (1.0f / 48000.0f)));
                const float dcAlpha  = std::exp(-6.2831853f * 16.0f * invSr);
                const float cHpA     = 1.0f - std::exp(-6.2831853f * 26.0f * invSr);
                const float fmKls    = 1.0f / (1.0f + (f1Base + f2Base) / (0.24f * sr));

                // Glossy wide Japanese voice-card stereo spread (widens dramatically in DUAL mode!)
                const float vPan = (uniCnt > 1 && !dualOn) ? 0.0f : (kJp8Pan[slot] * (0.18f + 0.28f * cndi));
                const float panL = std::sqrt(0.5f * (1.0f - vPan)) * 1.4142f;
                const float panR = std::sqrt(0.5f * (1.0f + vPan)) * 1.4142f;

                float ph1   = wrapUnit(v.dx7Phase[0]);
                float ph2   = wrapUnit(v.dx7Phase[1]);
                float phD1  = wrapUnit(v.dx7Phase[2]);
                float phD2  = wrapUnit(v.dx7Phase[3]);
                float phU3  = wrapUnit(v.dx7Phase[4]);
                float phU4  = wrapUnit(v.dx7Phase[5]);
                float lfoPh = jp8LfoPhStart;
                float lfoH  = jp8LfoHoldStart;
                float ageS  = (v.laPcmAge >= 0.0f && v.laPcmAge < 1e4f) ? v.laPcmAge : 0.0f;
                float s0 = safeSt(v.ssm2044[0]),  s1 = safeSt(v.ssm2044[1]),  s2 = safeSt(v.ssm2044[2]),  s3 = safeSt(v.ssm2044[3]);
                float r0 = safeSt(v.ssm2044R[0]), r1 = safeSt(v.ssm2044R[1]), r2 = safeSt(v.ssm2044R[2]), r3 = safeSt(v.ssm2044R[3]);
                float prevIn  = safeSt(v.ssmPrevIn);
                float prevInR = safeSt(v.ssmPrevInR);
                float hpfX = safeSt(v.laRingPrevL), hpfY = safeSt(v.laRingDcL);
                float hpfXR = safeSt(v.laRingPrevR), hpfYR = safeSt(v.laRingDcR);
                float fbHp = safeSt(v.dx7Fb1), fbHpR = safeSt(v.dx7Fb2);
                uint32_t rng = v.rngState;

                const float envPitchOct1 = (freqModDst != 2) ? (vcoEnvAmt * env1Pol * 2.5f) : 0.0f;
                const float envPitchOct2 = (freqModDst != 0) ? (vcoEnvAmt * env1Pol * 2.5f) : 0.0f;

                auto renderJpWave = [&](int waveIdx, float ph, float dt, float pw, float nz, bool lowFreq) noexcept -> float
                {
                    switch (waveIdx)
                    {
                        case 0: return FastTrigLUT::get().sin01(ph); // Pure Sine
                        case 1: return (ph < 0.25f) ? (4.0f * ph) : ((ph < 0.75f) ? (2.0f - 4.0f * ph) : (4.0f * ph - 4.0f)); // Triangle
                        case 2: return (2.0f * ph - 1.0f) - (lowFreq ? 0.0f : polyBlep(ph, dt)); // Sawtooth
                        case 3: // Variable Pulse Width (PW)
                        {
                            float p = (ph < pw ? 1.0f : -1.0f);
                            if (!lowFreq)
                            {
                                p += polyBlep(ph, dt);
                                float phB = ph - pw; if (phB < 0.0f) phB += 1.0f;
                                p -= polyBlep(phB, dt);
                            }
                            return (p - (2.0f * pw - 1.0f)) * 0.92f;
                        }
                        case 4: // 50% Square
                        {
                            float p = (ph < 0.5f ? 1.0f : -1.0f);
                            if (!lowFreq)
                            {
                                p += polyBlep(ph, dt);
                                float phB = ph - 0.5f; if (phB < 0.0f) phB += 1.0f;
                                p -= polyBlep(phB, dt);
                            }
                            return p * 0.88f;
                        }
                        default: return nz * nzSrNorm * 0.65f; // Crisp Roland White Noise!
                    }
                };

                for (int i = 0; i < activeLen; ++i)
                {
                    cutCur += dCut;
                    resCur += dRes;
                    ageS   += invSr;

                    rng = rng * 1664525u + 1013904223u;
                    const float wNoise = ((static_cast<float>(rng >> 8) * (1.0f / 8388608.0f)) - 1.0f);

                    // Global LFO (6 Waveforms) + Per-Voice Smooth DELAY TIME Fade-In (Manual p.5!)
                    lfoPh += dLfoPh;
                    if (lfoPh >= 1.0f)
                    {
                        lfoPh -= 1.0f;
                        lfoH = wNoise;
                    }
                    float lfoRaw = 0.0f;
                    switch (lfoWave)
                    {
                        case 0: lfoRaw = FastTrigLUT::get().sin01(lfoPh); break;                                                     // SINE
                        case 1: lfoRaw = (lfoPh < 0.25f) ? (4.0f * lfoPh) : ((lfoPh < 0.75f) ? (2.0f - 4.0f * lfoPh) : (4.0f * lfoPh - 4.0f)); break; // TRI
                        case 2: lfoRaw = 1.0f - 2.0f * lfoPh; break;                                                                 // SAW-DW
                        case 3: lfoRaw = (lfoPh < 0.5f) ? 1.0f : -1.0f; break;                                                       // SQR
                        case 4: lfoRaw = lfoH; break;                                                                                // RANDOM (S&H)
                        default: // CHAOS (multi-harmonic organic quasi-chaotic wave!)
                            lfoRaw = 0.52f * FastTrigLUT::get().sin01(lfoPh)
                                   + 0.31f * FastTrigLUT::get().sin01(wrapUnit(lfoPh * 2.71828f + 0.19f))
                                   + 0.17f * FastTrigLUT::get().sin01(wrapUnit(lfoPh * 4.23606f + 0.61f));
                            break;
                    }
                    float lfoGate = 1.0f;
                    if (lfoDlySec > 0.005f)
                    {
                        const float tD = juce::jlimit(0.0f, 1.0f, (ageS - lfoDlySec * 0.45f) / std::max(0.01f, lfoDlySec * 0.55f));
                        lfoGate = tD * tD * (3.0f - 2.0f * tD); // Smooth S-curve Jupiter vibrato bloom!
                    }
                    const float lfoSig = lfoRaw * lfoGate;

                    // Pulse Width Computation (Manual p.6: 0=LFO, 1=MANUAL, 2=ENV-1)
                    float curPw = 0.50f;
                    if (pwMode == 1)      curPw = juce::jlimit(0.05f, 0.50f, 0.50f - pwAmt * 0.44f); // Manual 50%..6%
                    else if (pwMode == 0) curPw = juce::jlimit(0.06f, 0.94f, 0.50f + lfoSig * pwAmt * 0.42f); // LFO PWM
                    else                  curPw = juce::jlimit(0.06f, 0.94f, 0.50f + env1Pol * pwAmt * 0.42f); // ENV-1 PWM

                    // --- DISCRETE VCO-2 ---
                    const float lfoOct2 = (freqModDst != 0) ? (lfoSig * vcoLfoAmt * 0.38f) : 0.0f;
                    const float dt2 = juce::jlimit(1e-6f, 0.44f, f2Base * std::pow(2.0f, juce::jlimit(-3.0f, 3.0f, envPitchOct2 + lfoOct2)) * invSr);
                    ph2 += dt2;
                    bool v2Wrap = false; float v2Frac = 0.0f;
                    if (ph2 >= 1.0f) { ph2 -= 1.0f; v2Wrap = true; v2Frac = ph2 / std::max(1e-6f, dt2); }
                    const float sig2 = renderJpWave(w2, ph2, dt2, curPw, wNoise, vco2Lo);

                    // --- DISCRETE VCO-1 (with Audio-Rate CROSS MOD from VCO-2 OR True Sub-Sample Hard SYNC to VCO-2!) ---
                    const float lfoOct1  = (freqModDst != 2) ? (lfoSig * vcoLfoAmt * 0.38f) : 0.0f;
                    const float xModOct  = (xModAmt > 0.002f) ? (sig2 * xModAmt * 3.15f * fmKls) : 0.0f;
                    const float dt1      = juce::jlimit(1e-6f, 0.44f, f1Base * std::pow(2.0f, juce::jlimit(-3.5f, 4.5f, envPitchOct1 + lfoOct1 + xModOct)) * invSr);
                    if (syncOn && v2Wrap && !vco2Lo)
                        ph1 = juce::jlimit(0.0f, 0.999f, v2Frac * dt1); // Exact sub-sample Jupiter Hard Sync!
                    else
                    {
                        ph1 += dt1;
                        if (ph1 >= 1.0f) ph1 -= 1.0f;
                    }
                    const float sig1 = renderJpWave(w1, ph1, dt1, curPw, wNoise, false);

                    // Optional UNISON Stack (up to 4 detuned discrete voices)
                    float uniSig = 0.0f;
                    if (uniCnt > 1)
                    {
                        const float dU1 = std::min(0.44f, dt1 * (1.0f - detVal));
                        const float dU2 = std::min(0.44f, dt1 * (1.0f + detVal));
                        const float dU3 = std::min(0.44f, dt1 * (1.0f - detVal * 1.8f));
                        const float dU4 = std::min(0.44f, dt1 * (1.0f + detVal * 1.8f));
                        phD1 += dU1; if (phD1 >= 1.0f) phD1 -= 1.0f;
                        phD2 += dU2; if (phD2 >= 1.0f) phD2 -= 1.0f;
                        uniSig += (renderJpWave(w1, phD1, dU1, curPw, wNoise, false) + renderJpWave(w1, phD2, dU2, curPw, wNoise, false)) * 0.34f;
                        if (uniCnt >= 4)
                        {
                            phU3 += dU3; if (phU3 >= 1.0f) phU3 -= 1.0f;
                            phU4 += dU4; if (phU4 >= 1.0f) phU4 -= 1.0f;
                            uniSig += (renderJpWave(w1, phU3, dU3, curPw, wNoise, false) + renderJpWave(w1, phU4, dU4, curPw, wNoise, false)) * 0.28f;
                        }
                    }

                    // --- SOURCE MIXER + PRE-VCF NON-RESONANT 6 dB/oct HPF (Manual p.8!) ---
                    const float selfOscSeed = (resCur > 0.80f) ? (wNoise * 0.0024f) : 0.0f;
                    const float mixRaw = (sig1 * lvl1 + sig2 * lvl2 + uniSig * (lvl1 * 0.82f)) * (0.58f * driveIn) + selfOscSeed;
                    hpfY = (hpfHz > 24.0f) ? (hpfAlpha * (hpfY + mixRaw - hpfX)) : mixRaw;
                    hpfX = mixRaw;

                    // --- 2x-OVERSAMPLED STRICTLY PASSIVE ROLAND IR3109 QUAD-OTA VCF (-12dB Stage-2 vs -24dB Stage-4!) ---
                    const float instCut = juce::jlimit(20.0f, maxCutHz, cutCur * std::pow(2.0f, juce::jlimit(-3.5f, 3.5f, lfoSig * vcfLfoAmt * 2.6f)));
                    const float g = std::tan(instCut * inv2SrPi);
                    const float a = g / (1.0f + g);

                    const float resCurve = resCur * (0.48f + 0.52f * resCur);
                    const float xOs[2] = { 0.5f * (prevIn + hpfY), hpfY };
                    prevIn = hpfY;
                    float fltL = 0.0f;

                    // Filter Type character (0=JP8-1 Crisp, 1=JP8-2 Warm Aged, 2=MKS-80 Glossy)
                    const float otaScale = (fltType == 1) ? 0.985f : 0.996f;
                    const float asymBias = (fltType == 1) ? 0.032f : ((fltType == 2) ? 0.0f : 0.012f);

                    if (is12dB)
                    {
                        // Authentic Jupiter-8 -12 dB/oct Stage-2 Tap (airy, luminous 2-pole Roland resonance!)
                        const float k12 = resCurve * 2.05f;
                        const float bassComp = 1.0f + k12 * 0.22f;
                        for (int os = 0; os < 2; ++os)
                        {
                            // Bandpass-phase feedback around 2-pole tap (classic Roland IR3109 12dB architecture!)
                            const float bpTap = s0 - s1;
                            const float fb = fastTanh(bpTap * 1.15f);
                            const float u  = fastTanh((xOs[os] * bassComp + k12 * fb) * 0.92f + asymBias) - asymBias;
                            const float v0 = (u  - s0) * a; const float y0 = v0 + s0; s0 = juce::jlimit(-3.0f, 3.0f, y0 + v0);
                            const float v1 = (y0 - s1) * a; const float y1 = v1 + s1; s1 = juce::jlimit(-3.0f, 3.0f, y1 + v1);
                            fltL += 0.5f * y1 * 1.24f;
                        }
                    }
                    else
                    {
                        // Authentic Jupiter-8 -24 dB/oct 4-Pole IR3109 Cascade (creamy, liquid resonance & pure sine self-osc!)
                        const float k24 = resCurve * 6.05f;
                        const float bassComp = 1.0f + k24 * 0.26f;
                        for (int os = 0; os < 2; ++os)
                        {
                            fbHp += cHpA * (s3 - fbHp);
                            const float fb = fastTanh((s3 - fbHp) * 1.06f);
                            const float u  = fastTanh((xOs[os] * bassComp - k24 * fb) * 0.92f + asymBias) - asymBias;
                            const float v0 = (u  - s0) * a; const float y0 = v0 + s0; s0 = juce::jlimit(-3.0f, 3.0f, y0 + v0);
                            const float t0 = (fltType == 1) ? fastTanh(y0 * otaScale) : y0;
                            const float v1 = (t0 - s1) * a; const float y1 = v1 + s1; s1 = juce::jlimit(-3.0f, 3.0f, y1 + v1);
                            const float t1 = (fltType == 1) ? fastTanh(y1 * otaScale) : y1;
                            const float v2 = (t1 - s2) * a; const float y2 = v2 + s2; s2 = juce::jlimit(-3.0f, 3.0f, y2 + v2);
                            const float v3 = (y2 - s3) * a; const float y3 = v3 + s3; s3 = juce::jlimit(-3.0f, 3.0f, y3 + v3);
                            fltL += 0.5f * y3 * 1.32f;
                        }
                    }

                    // --- OPTIONAL TRUE DUAL STEREO LAYER (Manual p.17 DUAL Mode: Detuned Upper Part panned opposite!) ---
                    float fltR = fltL;
                    if (dualOn && uniCnt <= 1)
                    {
                        const float dDual1 = std::min(0.44f, dt1 * (1.0f + detVal * 0.85f));
                        const float dDual2 = std::min(0.44f, dt2 * (1.0f - detVal * 0.75f));
                        phD1 += dDual1; if (phD1 >= 1.0f) phD1 -= 1.0f;
                        phD2 += dDual2; if (phD2 >= 1.0f) phD2 -= 1.0f;
                        const float sigD1 = renderJpWave(w1, phD1, dDual1, curPw, wNoise, false);
                        const float sigD2 = renderJpWave(w2, phD2, dDual2, curPw, wNoise, vco2Lo);
                        const float mixR  = (sigD1 * lvl1 + sigD2 * lvl2) * (0.58f * driveIn) + selfOscSeed;
                        hpfYR = (hpfHz > 24.0f) ? (hpfAlpha * (hpfYR + mixR - hpfXR)) : mixR;
                        hpfXR = mixR;

                        const float xOsR[2] = { 0.5f * (prevInR + hpfYR), hpfYR };
                        prevInR = hpfYR;
                        fltR = 0.0f;
                        if (is12dB)
                        {
                            const float k12 = resCurve * 2.05f;
                            const float bassComp = 1.0f + k12 * 0.22f;
                            for (int os = 0; os < 2; ++os)
                            {
                                const float fb = fastTanh((r0 - r1) * 1.15f);
                                const float u  = fastTanh((xOsR[os] * bassComp + k12 * fb) * 0.92f + asymBias) - asymBias;
                                const float v0 = (u  - r0) * a; const float y0 = v0 + r0; r0 = juce::jlimit(-3.0f, 3.0f, y0 + v0);
                                const float v1 = (y0 - r1) * a; const float y1 = v1 + r1; r1 = juce::jlimit(-3.0f, 3.0f, y1 + v1);
                                fltR += 0.5f * y1 * 1.24f;
                            }
                        }
                        else
                        {
                            const float k24 = resCurve * 6.05f;
                            const float bassComp = 1.0f + k24 * 0.26f;
                            for (int os = 0; os < 2; ++os)
                            {
                                fbHpR += cHpA * (r3 - fbHpR);
                                const float fb = fastTanh((r3 - fbHpR) * 1.06f);
                                const float u  = fastTanh((xOsR[os] * bassComp - k24 * fb) * 0.92f + asymBias) - asymBias;
                                const float v0 = (u  - r0) * a; const float y0 = v0 + r0; r0 = juce::jlimit(-3.0f, 3.0f, y0 + v0);
                                const float v1 = (y0 - r1) * a; const float y1 = v1 + r1; r1 = juce::jlimit(-3.0f, 3.0f, y1 + v1);
                                const float v2 = (y1 - r2) * a; const float y2 = v2 + r2; r2 = juce::jlimit(-3.0f, 3.0f, y2 + v2);
                                const float v3 = (y2 - r3) * a; const float y3 = v3 + r3; r3 = juce::jlimit(-3.0f, 3.0f, y3 + v3);
                                fltR += 0.5f * y3 * 1.32f;
                            }
                        }
                    }

                    // --- GLOSSY ROLAND BA662 OTA VCA + 4-STEP LFO TREMOLO (Manual p.9!) ---
                    const float tremMul = 1.0f - vcaTrem * (0.5f - 0.5f * lfoSig);
                    const float outScale = tremMul * satComp * (fltType == 2 ? 1.26f : 1.20f);
                    const float vcaL = fastTanh(fltL * 1.04f) * outScale;
                    const float vcaR = fastTanh(fltR * 1.04f) * outScale;

                    if (dualOn && uniCnt <= 1)
                    {
                        toFltL[i] = vcaL * 0.92f + vcaR * 0.24f;
                        toFltR[i] = vcaR * 0.92f + vcaL * 0.24f;
                    }
                    else
                    {
                        toFltL[i] = vcaL * panL;
                        toFltR[i] = vcaR * panR;
                    }
                }

                auto cleanF = [](float x) noexcept { return (x > -1e3f && x < 1e3f) ? x : 0.0f; };
                v.dx7Phase[0] = ph1;  v.dx7Phase[1] = ph2;
                v.dx7Phase[2] = phD1; v.dx7Phase[3] = phD2;
                v.dx7Phase[4] = phU3; v.dx7Phase[5] = phU4;
                v.ssm2044[0]  = cleanF(s0); v.ssm2044[1] = cleanF(s1); v.ssm2044[2] = cleanF(s2); v.ssm2044[3] = cleanF(s3);
                v.ssm2044R[0] = cleanF(r0); v.ssm2044R[1]= cleanF(r1); v.ssm2044R[2]= cleanF(r2); v.ssm2044R[3]= cleanF(r3);
                v.ssmPrevIn   = cleanF(prevIn); v.ssmPrevInR = cleanF(prevInR);
                v.laRingPrevL = cleanF(hpfX);   v.laRingDcL  = cleanF(hpfY);
                v.laRingPrevR = cleanF(hpfXR);  v.laRingDcR  = cleanF(hpfYR);
                v.dx7Fb1      = cleanF(fbHp);   v.dx7Fb2     = cleanF(fbHpR);
                v.laPcmAge    = ageS;
                v.smoothCtrlA = cutTarget; v.smoothCtrlB = resTarget;
                v.rngState    = rng;
                (void)dcAlpha;

                if (anyBypass)
                {
                    std::fill(bypassL, bypassL + activeLen, 0.0f);
                    std::fill(bypassR, bypassR + activeLen, 0.0f);
                }
            }
            // === DEDICATED 1977 YAMAHA CS-80 DUAL-CHANNEL EXPRESSIVE CIRCUIT MODEL (Model_Solstice80!) ===
            // Official 1977 Yamaha CS-80 Owner's Manual (56 pp., Section IV pp.31-39) + IG00153/IG00156/IG00151 Schematics:
            //   1) True Dual-Channel Voice Architecture (CH I + CH II = 16 VCOs / 8-voice poly, I-MIX-II Balance + CH II Detune + Feet I/II!)
            //   2) Authentic IG00153 VCO: Simultaneous Sawtooth + Variable Pulse (50%..90%!) + Dedicated PWM LFO + White Noise!
            //   3) Post-VCF Pure SINE WAVE Direct Injection into VCA (Manual pp.20, 35: bypasses HPF+LPF for massive singing fundamental!)
            //   4) Dual Cascaded 2x-OS Strictly Passive 12 dB/oct IG00156 State-Variable Resonant HPF (RES_H) -> Resonant LPF (RES_L) per channel!
            //   5) Authentic Yamaha IL-AL-A-D-R Bipolar VCF Envelope (Manual pp.20-21, 33-34: starts at -IL below steady, rises to +AL,
            //      decays to steady, and sweeps BACK DOWN to -IL on release — moves BOTH HPF & LPF together for Vangelis Blade Runner brass!)
            //   6) Enveloped Ring Modulator (MOD Depth, 0.8..1800 Hz Carrier Speed, Dedicated AD Frequency Sweep Envelope -> BOTH channels!)
            //   7) Multi-Destination Sub-Oscillator (5 waves -> VCO / VCF / VCA) + Full Initial Velocity & Poly-Aftertouch Touch Response!
            //   8) Chromatic GLISSANDO vs Smooth PORTAMENTO (Manual p.39) + 8-Voice IG00153 Analog Drift!
            else if (s.synthModel == Model_Solstice80)
            {
                const float invSr    = 1.0f / std::max(8000.0f, sr);
                const float inv2SrPi = 3.14159265f / (2.0f * std::max(8000.0f, sr));
                auto polyBlep = [](float t, float dt) noexcept -> float
                {
                    if (dt <= 1e-6f) return 0.0f;
                    if (t < dt) { const float x = t / dt; return x + x - x * x - 1.0f; }
                    if (t > 1.0f - dt) { const float x = (t - 1.0f) / dt; return x * x + x + x + 1.0f; }
                    return 0.0f;
                };
                auto fastTanh = [](float x) noexcept -> float
                {
                    x = juce::jlimit(-2.95f, 2.95f, x);
                    const float x2 = x * x;
                    return x * (27.0f + x2) / (27.0f + 9.0f * x2);
                };
                auto wrapUnit = [](float x) noexcept -> float
                {
                    if (!(x > -1e6f && x < 1e6f)) return 0.0f;
                    x -= std::floor(x);
                    return (x >= 0.0f && x < 1.0f) ? x : 0.0f;
                };
                auto safeSt = [](float x) noexcept -> float { return (x > -4.0f && x < 4.0f) ? x : 0.0f; };

                // 1. Deterministic 8-Voice IG00153 Warm Analog Drift & Stereo Placement (CS-80 organic shimmer!)
                static constexpr float kCsPitchC[8] = { -8.2f, +6.4f, -4.5f, +9.1f, -5.8f, +4.9f, -7.6f, +6.8f };
                static constexpr float kCsCutOct[8] = { -0.18f, +0.15f, -0.09f, +0.20f, -0.12f, +0.11f, -0.17f, +0.14f };
                static constexpr float kCsPan[8]    = { -0.56f, +0.52f, -0.28f, +0.60f, -0.44f, +0.34f, -0.64f, +0.46f };

                const size_t slot = vIdx & 7u;
                const float drift = juce::jlimit(0.0f, 1.0f, s.vintageDrift);
                const float octFromC4 = (static_cast<float>(v.midiNote) - 60.0f) * (1.0f / 12.0f);
                const float vPitch1 = std::pow(2.0f, kCsPitchC[slot] * drift * (1.0f / 1200.0f));
                const float vPitch2 = std::pow(2.0f, -kCsPitchC[slot] * 0.72f * drift * (1.0f / 1200.0f));
                const float vCutMul = std::pow(2.0f, kCsCutOct[slot] * drift);

                // 2. Chromatic GLISSANDO (sub_on=1) vs Smooth PORTAMENTO (Manual p.39!)
                float csBaseFreq = baseFreq;
                if (s.subOn && hasGlide)
                {
                    const float semi = std::round(69.0f + 12.0f * std::log2(std::max(16.0f, baseFreq) / 440.0f));
                    csBaseFreq = 440.0f * std::pow(2.0f, (semi - 69.0f) * (1.0f / 12.0f));
                }

                // 3. Frequencies for CH I & CH II (Feet I/II + Master Pitch + DETUNE CH II!)
                const float f1Base = juce::jlimit(16.0f, 0.42f * sr,
                    csBaseFreq * mpeBendRatio * vPitch1
                    * std::pow(2.0f, static_cast<float>(s.oscAOct) + (static_cast<float>(s.oscASemi) + s.oscAFine * 0.01f) * (1.0f / 12.0f)));
                const float f2Base = juce::jlimit(16.0f, 0.42f * sr,
                    csBaseFreq * mpeBendRatio * vPitch2
                    * std::pow(2.0f, static_cast<float>(s.oscBOct) + (static_cast<float>(s.oscBSemi) + (s.oscAFine + s.oscBFine) * 0.01f) * (1.0f / 12.0f)));

                // 4. Simultaneous Sawtooth + Variable Pulse (50%..90%) Masks for CH I & CH II!
                int mask1 = s.oscAWt & 3;
                if (mask1 == 0) mask1 = (s.oscAWtPos > 0.85f) ? 2 : 3; // Default Saw+Pulse richness!
                int mask2 = s.oscBWt & 3;
                if (mask2 == 0) mask2 = (s.oscBWtPos > 0.85f) ? 2 : 1;
                const bool c1Saw = (mask1 & 1) != 0, c1Pls = (mask1 & 2) != 0;
                const bool c2Saw = (mask2 & 1) != 0, c2Pls = (mask2 & 2) != 0;
                const float norm1 = 1.0f / std::sqrt(static_cast<float>(std::max(1, (c1Saw ? 1 : 0) + (c1Pls ? 1 : 0))));
                const float norm2 = 1.0f / std::sqrt(static_cast<float>(std::max(1, (c2Saw ? 1 : 0) + (c2Pls ? 1 : 0))));
                // Authentic CS-80 50%..90% pulse width (Manual p.32!)
                const float pw1Base = juce::jlimit(0.10f, 0.50f, 0.50f - juce::jlimit(0.0f, 1.0f, s.oscAWtPos) * 0.40f);
                const float pw2Base = juce::jlimit(0.10f, 0.50f, 0.50f - juce::jlimit(0.0f, 1.0f, s.oscBWtPos) * 0.40f);
                const float pwmDepth = juce::jlimit(0.0f, 1.0f, s.oscAWarpAmt) * 0.36f;

                // 5. Authentic Yamaha IL-AL-A-D-R Bipolar Filter Envelope (Manual pp.20-21, 33-34!)
                // v.envs[1] runs with attack=env2_attack, decay=env2_decay, sustain=0.50 (steady!), release=env2_release
                // We reconstruct exact IL (-octaves below steady on onset & release) and AL (+octaves above steady at peak)!
                const float ilOct   = juce::jlimit(0.0f, 1.0f, s.envS[1]) * 4.0f;            // IL: 0 to -4.0 octaves!
                const float alOct   = juce::jlimit(0.0f, 1.0f, std::abs(s.modAmt[0])) * 4.2f; // AL: 0 to +4.2 octaves!
                const float rawE2   = juce::jlimit(0.0f, 1.0f, envVal[1]);
                const float envAge  = (v.laPcmAge >= 0.0f && v.laPcmAge < 1e4f) ? v.laPcmAge : 0.0f;
                float ilAlOct = 0.0f;
                if (!v.held && !v.sustained)
                {
                    // Key released: smoothly sweeps from steady (0) DOWN toward -IL as env2 decays toward 0!
                    const float relFrac = juce::jlimit(0.0f, 1.0f, rawE2 / std::max(0.08f, s.envS[1] > 0.08f ? s.envS[1] : 0.50f));
                    ilAlOct = -ilOct * (1.0f - relFrac);
                }
                else
                {
                    // Attack/Decay/Steady: starts at -IL at t=0, rises over env2_attack to +AL, decays over env2_decay to 0 (steady)!
                    const float atkSec = std::max(0.003f, s.envA[1]);
                    const float decSec = std::max(0.010f, s.envD[1]);
                    if (envAge < atkSec)
                    {
                        const float u = envAge / atkSec;
                        const float curved = 1.0f - (1.0f - u) * (1.0f - u);
                        ilAlOct = -ilOct + (ilOct + alOct) * curved;
                    }
                    else
                    {
                        const float d = std::exp(-3.8f * (envAge - atkSec) / decSec);
                        ilAlOct = alOct * d;
                    }
                }

                // 6. Touch Response (Manual pp.36, 38): Initial Velocity + Poly-Aftertouch -> Brilliance, Level & Sub-Osc Vibrato!
                const float effAt    = juce::jlimit(0.0f, 1.0f, std::max(aftertouch, v.mpePressureSmooth) + effModWheel * 0.72f);
                const float initSens = juce::jlimit(0.0f, 1.0f, s.oscABlend);
                const float atSens   = juce::jlimit(0.0f, 1.0f, std::abs(s.modAmt[4]) > 0.02f ? std::abs(s.modAmt[4]) : 0.55f);
                const float velBril  = (v.velocity - 0.55f) * initSens * 2.2f;
                const float atBril   = effAt * atSens * 3.0f;
                const float atLevel  = 1.0f + effAt * atSens * 0.42f;
                const float globBril = (juce::jlimit(0.0f, 1.0f, s.fltFat) - 0.30f) * 3.2f; // Global BRILLIANCE slider!
                const float ktOct    = octFromC4 * juce::jlimit(0.0f, 1.0f, s.fltKeytrack);
                const float totFltOct = juce::jlimit(-5.0f, 6.2f, ilAlOct + velBril + atBril + globBril + ktOct);
                const float fltMul   = std::pow(2.0f, totFltOct) * vCutMul;

                const float maxCutHz = std::min(19000.0f, 0.41f * sr);
                const float lpfTgt   = juce::jlimit(28.0f, maxCutHz, s.fltCutoff  * fltMul);
                const float hpfTgt   = juce::jlimit(18.0f, std::min(lpfTgt * 1.4f, 11000.0f), s.flt2Cutoff * fltMul);
                const float resLTgt  = juce::jlimit(0.0f, 0.92f, s.fltRes);
                const float resHTgt  = juce::jlimit(0.0f, 0.90f, s.flt2Res);

                float lpfCur = (v.smoothCtrlA < 0.0f) ? lpfTgt : v.smoothCtrlA;
                float hpfCur = (v.smoothCtrlB < 0.0f) ? hpfTgt : v.smoothCtrlB;
                const float invLen = 1.0f / static_cast<float>(std::max(1, activeLen));
                const float dLpf = (lpfTgt - lpfCur) * invLen;
                const float dHpf = (hpfTgt - hpfCur) * invLen;

                // 7. Sub-Oscillator (Manual p.37: 5 waves -> VCO / VCF / VCA simultaneously + Aftertouch Speed/Vibrato swell!)
                const int   subWave   = juce::jlimit(0, 4, s.lfoShape[0]);
                const float subHz     = juce::jlimit(0.05f, 25.0f, s.lfoRate[0] * (1.0f + effAt * atSens * 0.55f));
                const float dSubPh    = subHz * invSr;
                const float subToVco  = juce::jlimit(0.0f, 1.0f, std::abs(s.modAmt[1]) + effAt * atSens * 0.28f);
                const float subToVcf  = juce::jlimit(0.0f, 1.0f, std::abs(s.modAmt[2]));
                const float subToVca  = juce::jlimit(0.0f, 1.0f, std::abs(s.modAmt[3]));
                const float dPwmPh    = juce::jlimit(0.15f, 12.0f, s.lfoRate[2]) * invSr;

                // 8. Enveloped Ring Modulator (Manual p.37: MOD Depth + 0.8..1800 Hz Carrier + Env3 Frequency Sweep!)
                const float ringMix   = juce::jlimit(0.0f, 1.0f, s.oscBWarpAmt);
                const float ringDepth = juce::jlimit(0.0f, 1.0f, s.oscADetune);
                const float rmNorm    = juce::jlimit(0.0f, 1.0f, std::log(std::max(0.05f, s.lfoRate[1]) / 0.05f) / std::log(25.0f / 0.05f));
                const float rmBaseHz  = 0.8f * std::pow(2250.0f, rmNorm);
                const float rmFreqHz  = juce::jlimit(0.5f, 3600.0f, rmBaseHz * std::pow(2.0f, juce::jlimit(0.0f, 5.0f, envVal[2] * ringDepth * 4.5f)));
                const float dRmPh     = rmFreqHz * invSr;

                // 9. Channel Mix, Noise, Post-VCF Pure Sine Injection & IG00156 Warmth!
                const float lvl1   = s.oscAOn ? juce::jlimit(0.0f, 1.0f, s.oscALevel) : 0.0f;
                const float lvl2   = s.oscBOn ? juce::jlimit(0.0f, 1.0f, s.oscBLevel) : 0.0f;
                const float lvlNz  = juce::jlimit(0.0f, 1.0f, s.noiseLevel) * 0.45f;
                const float sineLv = juce::jlimit(0.0f, 1.0f, s.subLevel) * 0.72f; // Post-VCF Pure Sine direct to VCA!
                const float igWarm = 1.0f + juce::jlimit(0.0f, 1.0f, s.fltDrive) * 1.15f;
                const float satComp = 1.0f / (1.0f + juce::jlimit(0.0f, 1.0f, s.fltDrive) * 0.38f);
                const float nzSrNorm = std::sqrt(std::max(0.5f, sr * (1.0f / 48000.0f)));

                // Strictly passive 2-pole SVF damping q = 2 - 1.90*res (zero self-growth!)
                const float qL = juce::jlimit(0.09f, 2.0f, 2.0f - resLTgt * 1.90f);
                const float qH = juce::jlimit(0.12f, 2.0f, 2.0f - resHTgt * 1.84f);

                // Subtle dual-channel cinematic stereo image (CH I slightly left, CH II slightly right + voice card spread!)
                const float vPan = kCsPan[slot] * (0.16f + 0.28f * drift);
                const float panL = std::sqrt(0.5f * (1.0f - vPan)) * 1.4142f;
                const float panR = std::sqrt(0.5f * (1.0f + vPan)) * 1.4142f;

                float ph1   = wrapUnit(v.dx7Phase[0]);
                float ph2   = wrapUnit(v.dx7Phase[1]);
                float subPh = cs80SubStart;
                float pwmPh = cs80PwmStart;
                float rmPh  = (ringDepth > 0.01f) ? wrapUnit(v.dx7Phase[2]) : cs80RingStart;
                float ageS  = envAge;

                // Dual-channel cascaded SVF states (CH I: ssm2044[0..1]=HPF, [2..3]=LPF; CH II: ssm2044R[0..1]=HPF, [2..3]=LPF!)
                float h1Ic1 = safeSt(v.ssm2044[0]),  h1Ic2 = safeSt(v.ssm2044[1]);
                float l1Ic1 = safeSt(v.ssm2044[2]),  l1Ic2 = safeSt(v.ssm2044[3]);
                float h2Ic1 = safeSt(v.ssm2044R[0]), h2Ic2 = safeSt(v.ssm2044R[1]);
                float l2Ic1 = safeSt(v.ssm2044R[2]), l2Ic2 = safeSt(v.ssm2044R[3]);
                float prev1 = safeSt(v.ssmPrevIn),   prev2 = safeSt(v.ssmPrevInR);
                uint32_t rng = v.rngState;

                for (int i = 0; i < activeLen; ++i)
                {
                    lpfCur += dLpf;
                    hpfCur += dHpf;
                    ageS   += invSr;

                    rng = rng * 1664525u + 1013904223u;
                    const float wNoise = ((static_cast<float>(rng >> 8) * (1.0f / 8388608.0f)) - 1.0f);

                    // Dedicated PWM LFO & Multi-Destination Sub-Oscillator (5 waveforms!)
                    pwmPh += dPwmPh; if (pwmPh >= 1.0f) pwmPh -= 1.0f;
                    const float pwmLfo = FastTrigLUT::get().sin01(pwmPh);

                    subPh += dSubPh; if (subPh >= 1.0f) subPh -= 1.0f;
                    float subSig = 0.0f;
                    switch (subWave)
                    {
                        case 0: subSig = FastTrigLUT::get().sin01(subPh); break; // Sine
                        case 1: subSig = 1.0f - 2.0f * subPh; break;             // Saw Down
                        case 2: subSig = 2.0f * subPh - 1.0f; break;             // Ramp Up
                        case 3: subSig = (subPh < 0.5f) ? 1.0f : -1.0f; break;   // Square
                        default: subSig = wNoise * 0.65f; break;                 // Noise
                    }

                    // --- IG00153 VCO CH I & CH II (Sawtooth + 50..90% PWM + Pure Sine!) ---
                    const float vibMul = (subToVco > 0.002f) ? std::pow(2.0f, juce::jlimit(-1.5f, 1.5f, subSig * subToVco * 0.16f)) : 1.0f;
                    const float dt1 = juce::jlimit(1e-6f, 0.44f, f1Base * vibMul * invSr);
                    const float dt2 = juce::jlimit(1e-6f, 0.44f, f2Base * vibMul * invSr);
                    ph1 += dt1; if (ph1 >= 1.0f) ph1 -= 1.0f;
                    ph2 += dt2; if (ph2 >= 1.0f) ph2 -= 1.0f;

                    const float pw1 = juce::jlimit(0.06f, 0.94f, pw1Base + pwmLfo * pwmDepth);
                    const float pw2 = juce::jlimit(0.06f, 0.94f, pw2Base - pwmLfo * pwmDepth * 0.85f);

                    float raw1 = 0.0f;
                    if (c1Saw) raw1 += (2.0f * ph1 - 1.0f) - polyBlep(ph1, dt1);
                    if (c1Pls)
                    {
                        float p = (ph1 < pw1 ? 1.0f : -1.0f) + polyBlep(ph1, dt1);
                        float pb = ph1 - pw1; if (pb < 0.0f) pb += 1.0f;
                        p -= polyBlep(pb, dt1);
                        raw1 += (p - (2.0f * pw1 - 1.0f)) * 0.92f;
                    }
                    raw1 = (raw1 * norm1 + wNoise * lvlNz * nzSrNorm) * (0.58f * igWarm);

                    float raw2 = 0.0f;
                    if (c2Saw) raw2 += (2.0f * ph2 - 1.0f) - polyBlep(ph2, dt2);
                    if (c2Pls)
                    {
                        float p = (ph2 < pw2 ? 1.0f : -1.0f) + polyBlep(ph2, dt2);
                        float pb = ph2 - pw2; if (pb < 0.0f) pb += 1.0f;
                        p -= polyBlep(pb, dt2);
                        raw2 += (p - (2.0f * pw2 - 1.0f)) * 0.92f;
                    }
                    raw2 = (raw2 * norm2 + wNoise * lvlNz * 0.5f * nzSrNorm) * (0.58f * igWarm);

                    // --- 2x-OVERSAMPLED DUAL CASCADED 12 dB/oct IG00156 SVF (HPF -> LPF) ON BOTH CHANNELS! ---
                    const float subCutMul = (subToVcf > 0.002f) ? std::pow(2.0f, juce::jlimit(-2.5f, 2.5f, subSig * subToVcf * 1.8f)) : 1.0f;
                    const float gH = std::tan(juce::jlimit(18.0f, 12000.0f, hpfCur * subCutMul) * inv2SrPi);
                    const float a1H = 1.0f / (1.0f + gH * (gH + qH));
                    const float a2H = gH * a1H;
                    const float a3H = gH * a2H;

                    const float gL = std::tan(juce::jlimit(26.0f, maxCutHz, lpfCur * subCutMul) * inv2SrPi);
                    const float a1L = 1.0f / (1.0f + gL * (gL + qL));
                    const float a2L = gL * a1L;
                    const float a3L = gL * a2L;

                    const float x1Os[2] = { 0.5f * (prev1 + raw1), raw1 }; prev1 = raw1;
                    const float x2Os[2] = { 0.5f * (prev2 + raw2), raw2 }; prev2 = raw2;
                    float yCh1 = 0.0f, yCh2 = 0.0f;

                    for (int os = 0; os < 2; ++os)
                    {
                        // Channel I: 12dB Resonant HPF -> 12dB Resonant LPF (strictly passive TPT SVF!)
                        const float v3H1 = x1Os[os] - h1Ic2;
                        const float v1H1 = a1H * h1Ic1 + a2H * v3H1;
                        const float v2H1 = h1Ic2 + a2H * h1Ic1 + a3H * v3H1;
                        h1Ic1 = juce::jlimit(-3.5f, 3.5f, 2.0f * v1H1 - h1Ic1);
                        h1Ic2 = juce::jlimit(-3.5f, 3.5f, 2.0f * v2H1 - h1Ic2);
                        const float hp1 = fastTanh((x1Os[os] - qH * v1H1 - v2H1) * 0.96f);

                        const float v3L1 = hp1 - l1Ic2;
                        const float v1L1 = a1L * l1Ic1 + a2L * v3L1;
                        const float v2L1 = l1Ic2 + a2L * l1Ic1 + a3L * v3L1;
                        l1Ic1 = juce::jlimit(-3.5f, 3.5f, 2.0f * v1L1 - l1Ic1);
                        l1Ic2 = juce::jlimit(-3.5f, 3.5f, 2.0f * v2L1 - l1Ic2);
                        yCh1 += 0.5f * fastTanh(v2L1 * 1.12f);

                        // Channel II: Independent 12dB Resonant HPF -> 12dB Resonant LPF!
                        const float v3H2 = x2Os[os] - h2Ic2;
                        const float v1H2 = a1H * h2Ic1 + a2H * v3H2;
                        const float v2H2 = h2Ic2 + a2H * h2Ic1 + a3H * v3H2;
                        h2Ic1 = juce::jlimit(-3.5f, 3.5f, 2.0f * v1H2 - h2Ic1);
                        h2Ic2 = juce::jlimit(-3.5f, 3.5f, 2.0f * v2H2 - h2Ic2);
                        const float hp2 = fastTanh((x2Os[os] - qH * v1H2 - v2H2) * 0.96f);

                        const float v3L2 = hp2 - l2Ic2;
                        const float v1L2 = a1L * l2Ic1 + a2L * v3L2;
                        const float v2L2 = l2Ic2 + a2L * l2Ic1 + a3L * v3L2;
                        l2Ic1 = juce::jlimit(-3.5f, 3.5f, 2.0f * v1L2 - l2Ic1);
                        l2Ic2 = juce::jlimit(-3.5f, 3.5f, 2.0f * v2L2 - l2Ic2);
                        yCh2 += 0.5f * fastTanh(v2L2 * 1.12f);
                    }

                    // --- POST-VCF PURE SINE WAVE DIRECT INJECTION INTO VCA (Manual pp.20, 35!) ---
                    const float sine1 = (sineLv > 0.002f) ? (FastTrigLUT::get().sin01(ph1) * sineLv) : 0.0f;
                    const float sine2 = (sineLv > 0.002f) ? (FastTrigLUT::get().sin01(ph2) * sineLv) : 0.0f;

                    float out1 = (yCh1 + sine1) * lvl1;
                    float out2 = (yCh2 + sine2) * lvl2;

                    // --- ENVELOPED RING MODULATOR (Manual p.37: processes BOTH Channel I & Channel II!) ---
                    if (ringMix > 0.002f)
                    {
                        rmPh += dRmPh; if (rmPh >= 1.0f) rmPh -= 1.0f;
                        const float rmCar = FastTrigLUT::get().sin01(rmPh);
                        out1 = out1 * (1.0f - ringMix) + (out1 * rmCar * 1.48f) * ringMix;
                        out2 = out2 * (1.0f - ringMix) + (out2 * rmCar * 1.48f) * ringMix;
                    }

                    // --- IG00151 VCA + Sub-Osc VCA Tremolo + Aftertouch Level Swell + Lush Dual-Channel Stereo! ---
                    const float tremMul = (subToVca > 0.002f) ? (1.0f - subToVca * 0.55f * (0.5f - 0.5f * subSig)) : 1.0f;
                    const float vScale  = tremMul * atLevel * satComp * 1.22f;
                    const float chL = (out1 * 0.84f + out2 * 0.42f) * vScale;
                    const float chR = (out2 * 0.84f + out1 * 0.42f) * vScale;
                    toFltL[i] = chL * panL;
                    toFltR[i] = chR * panR;
                }

                auto cleanF = [](float x) noexcept { return (x > -1e3f && x < 1e3f) ? x : 0.0f; };
                v.dx7Phase[0] = ph1; v.dx7Phase[1] = ph2; v.dx7Phase[2] = rmPh;
                v.ssm2044[0]  = cleanF(h1Ic1); v.ssm2044[1]  = cleanF(h1Ic2);
                v.ssm2044[2]  = cleanF(l1Ic1); v.ssm2044[3]  = cleanF(l1Ic2);
                v.ssm2044R[0] = cleanF(h2Ic1); v.ssm2044R[1] = cleanF(h2Ic2);
                v.ssm2044R[2] = cleanF(l2Ic1); v.ssm2044R[3] = cleanF(l2Ic2);
                v.ssmPrevIn   = cleanF(prev1); v.ssmPrevInR  = cleanF(prev2);
                v.laPcmAge    = ageS;
                v.smoothCtrlA = lpfTgt; v.smoothCtrlB = hpfTgt;
                v.rngState    = rng;

                if (anyBypass)
                {
                    std::fill(bypassL, bypassL + activeLen, 0.0f);
                    std::fill(bypassR, bypassR + activeLen, 0.0f);
                }
            }
            // === DEDICATED 1982 ROLAND JUNO-60 / JUNO-106 CIRCUIT MODEL (Model_Aurelia106!) ===
            // Official Roland JUNO-60 PLUG-OUT Owner's Manual (PG-JU60_Manual_eng_05_W.pdf pp.5-7) + 8253/IR3109/MN3009 Schematics:
            //   1) Rock-Solid Intel 8253 DCO Core w/ Simultaneous Additive Mix: Variable Pulse + Sawtooth + Phase-Locked -1 Oct Square Sub + Noise!
            //   2) Full 6-Mode PWM Switch (MAN, LFO, E1+, E1-, E2+, E2-) + LFO DELAY TIME (0..3.0s) + KEY TRIG + TRIG ENV!
            //   3) Switchable HPF TYPE "60" (flat -> 6dB HPF) vs "106" (iconic +4.5 dB 100 Hz bass boost at bottom -> 6dB HPF, Manual p.6!)
            //   4) 2x-OS Strictly Passive Roland IR3109 24 dB/oct Quad-OTA VCF w/ Bipolar ENV, LFO, KYBD, Velocity & Pure Sine Self-Oscillation!
            //   5) VCA GATE / ENV-1 / ENV-2 Mode Switch + VCA TONE + CONDITION & CIRCUIT MOD Motherboard Calibration Trimmers!
            //   6) Master Bus Dedicated Panasonic MN3009 256-Stage Dual-Phase Stereo BBD Chorus (OFF / I / II / I+II Rotary, Manual p.6!)
            else if (s.synthModel == Model_Aurelia106)
            {
                const float invSr    = 1.0f / std::max(8000.0f, sr);
                const float inv2SrPi = 3.14159265f / (2.0f * std::max(8000.0f, sr));
                auto polyBlep = [](float t, float dt) noexcept -> float
                {
                    if (dt <= 1e-6f) return 0.0f;
                    if (t < dt) { const float x = t / dt; return x + x - x * x - 1.0f; }
                    if (t > 1.0f - dt) { const float x = (t - 1.0f) / dt; return x * x + x + x + 1.0f; }
                    return 0.0f;
                };
                auto fastTanh = [](float x) noexcept -> float
                {
                    x = juce::jlimit(-2.95f, 2.95f, x);
                    const float x2 = x * x;
                    return x * (27.0f + x2) / (27.0f + 9.0f * x2);
                };
                auto wrapUnit = [](float x) noexcept -> float
                {
                    if (!(x > -1e6f && x < 1e6f)) return 0.0f;
                    x -= std::floor(x);
                    return (x >= 0.0f && x < 1.0f) ? x : 0.0f;
                };
                auto safeSt = [](float x) noexcept -> float { return (x > -4.0f && x < 4.0f) ? x : 0.0f; };

                // 1. CONDITION + CIRCUIT MOD 6-Voice Motherboard Trimmer Spread (Manual p.7!)
                static constexpr float kJ60PitchC[6] = { -4.2f, +3.6f, -2.1f, +5.4f, -3.5f, +2.8f };
                static constexpr float kJ60CutOct[6] = { -0.14f, +0.12f, -0.06f, +0.17f, -0.10f, +0.09f };
                const size_t slot = vIdx % 6u;
                const float cndi  = juce::jlimit(0.0f, 1.0f, s.vintageDrift);
                const float cMod  = juce::jlimit(0.0f, 1.0f, s.oscADetune);
                const float trim  = juce::jlimit(0.0f, 1.2f, cndi * 0.45f + cMod * 0.95f);
                const float octFromC4 = (static_cast<float>(v.midiNote) - 60.0f) * (1.0f / 12.0f);
                const float vPitchMul = std::pow(2.0f, kJ60PitchC[slot] * trim * (1.0f / 1200.0f));
                const float vCutMul   = std::pow(2.0f, kJ60CutOct[slot] * trim);

                // 2. Simultaneous Additive DCO Waveform Bitmask (osca_wt: 1=PLS, 2=SAW, 3=PLS+SAW!)
                int dcoMask = s.oscAWt & 3;
                if (dcoMask == 0) dcoMask = (s.oscAWtPos > 0.80f) ? 3 : 2;
                const bool plsOn = (dcoMask & 1) != 0;
                const bool sawOn = (dcoMask & 2) != 0;
                const float dcoBaseHz = juce::jlimit(16.0f, 0.42f * sr,
                    baseFreq * mpeBendRatio * vPitchMul
                    * std::pow(2.0f, static_cast<float>(s.oscAOct) + (static_cast<float>(s.oscASemi) + s.oscAFine * 0.01f) * (1.0f / 12.0f)));

                // 3. Envelopes & VCA Mode (lfo2_shape: 0=Classic Single ENV-1->VCF&VCA, 1=Dual ENV-1/2, 2=VCA GATE + ENV-1->VCF!)
                const int vcaMode = juce::jlimit(0, 2, s.lfoShape[1]);
                const float eMain = juce::jlimit(0.0f, 1.0f, env0Buf[0]); // Panel ENV sliders (env1)
                const float eAlt  = juce::jlimit(0.0f, 1.0f, envVal[1]);  // Independent Filter EG (env2)
                const float eVcf  = (vcaMode == 1) ? eAlt : eMain;
                const float vcfEnvShaped = eVcf * (0.45f + 0.55f * eVcf); // Snappy Roland analog RC curve!
                if (vcaMode == 2)
                {
                    // VCA GATE mode: override VCA sustain to full 1.0 while held (click-free 3ms attack/8ms release already in e0A/e0R!)
                    for (int i = 0; i < activeLen; ++i)
                        env0Buf[i] = v.held ? std::min(1.0f, env0Buf[i] / std::max(0.05f, s.envS[0])) : env0Buf[i];
                }

                // 4. LFO (Sine/Tri) + Per-Voice DELAY TIME (0..3.0s) + KEY TRIG (lfo1_mode == 1)!
                const float jHz     = juce::jlimit(0.05f, 25.0f, s.lfoRate[0]);
                const float dLfoPh  = jHz * invSr;
                const float dlySec  = juce::jlimit(0.0f, 1.0f, s.oscABlend) * 3.0f;
                const bool  keyTrig = (s.lfoMode[0] == 1);
                const float dcoLfo  = juce::jlimit(0.0f, 1.0f, std::abs(s.modAmt[1]) + effModWheel * 0.45f);
                const float vcfLfo  = juce::jlimit(0.0f, 1.0f, std::abs(s.modAmt[2]));
                const int   pwmMode = juce::jlimit(0, 5, s.lfoShape[2]); // 0=MAN, 1=LFO, 2=E1+, 3=E1-, 4=E2+, 5=E2-!
                const float pwmAmt  = juce::jlimit(0.0f, 1.0f, s.oscAWarpAmt);

                // 5. Switchable HPF TYPE "60" vs "106" (+4.5 dB 100 Hz Low-Shelf Boost at bottom position, Manual p.6!)
                const bool  isHpf106   = (s.flt2Mode == 1);
                const float hpfFreq    = juce::jlimit(20.0f, 1600.0f, s.flt2Cutoff);
                const bool  boost106   = isHpf106 && (hpfFreq <= 34.0f);
                const float hpfAlpha   = std::exp(-6.2831853f * hpfFreq * invSr);
                const float boostAlpha = 1.0f - std::exp(-6.2831853f * 105.0f * invSr);

                // 6. 2x-OS Strictly Passive Roland IR3109 24 dB/oct VCF (Bipolar ENV, Velocity Sens, KYBD, Pure Sine Self-Osc!)
                const float velSens   = juce::jlimit(0.0f, 1.0f, std::abs(s.modAmt[3]));
                const float velOct    = (v.velocity - 0.55f) * velSens * 2.2f;
                const float ktOct     = octFromC4 * juce::jlimit(0.0f, 1.0f, s.fltKeytrack);
                const float envOct    = s.modAmt[0] * vcfEnvShaped * 5.6f; // Bipolar ENV-1!
                const float maxCutHz  = std::min(19400.0f, 0.42f * sr);
                const float cutTarget = juce::jlimit(20.0f, maxCutHz, s.fltCutoff * vCutMul * std::pow(2.0f, juce::jlimit(-5.0f, 6.5f, envOct + ktOct + velOct)));
                const float resTarget = juce::jlimit(0.0f, 0.96f, s.fltRes);

                float cutCur = (v.smoothCtrlA < 0.0f) ? cutTarget : v.smoothCtrlA;
                float resCur = (v.smoothCtrlB < 0.0f) ? resTarget : v.smoothCtrlB;
                const float invLen = 1.0f / static_cast<float>(std::max(1, activeLen));
                const float dCut   = (cutTarget - cutCur) * invLen;
                const float dRes   = (resTarget - resCur) * invLen;

                // 7. Mixer Levels (Phase-Locked Sub + White Noise + Optional Unison Stack!)
                const float lvlMain = s.oscAOn ? juce::jlimit(0.0f, 1.0f, s.oscALevel) : 0.0f;
                const float lvlSub  = s.subOn  ? juce::jlimit(0.0f, 1.0f, s.subLevel)  : 0.0f;
                const float lvlNz   = juce::jlimit(0.0f, 1.0f, s.noiseLevel) * 0.45f;
                const int   uniCnt  = juce::jlimit(1, 4, s.oscAUnison);
                const float uniDet  = 0.0032f + cMod * 0.012f;
                const float vcaTone = juce::jlimit(0.0f, 1.0f, s.fltDrive);
                const float driveIn = 1.0f + vcaTone * 1.10f + cndi * 0.25f;
                const float satComp = 1.0f / (1.0f + vcaTone * 0.36f);
                const float nzSrNorm = std::sqrt(std::max(0.5f, sr * (1.0f / 48000.0f)));
                const float cHpA     = 1.0f - std::exp(-6.2831853f * 26.0f * invSr);

                float phMain = wrapUnit(v.dx7Phase[0]);
                float subTog = (v.dx7Phase[1] >= 0.5f) ? 1.0f : -1.0f; // Exact 2:1 8253 flip-flop phase-locked sub-octave!
                float phU1   = wrapUnit(v.dx7Phase[2]);
                float phU2   = wrapUnit(v.dx7Phase[3]);
                float lfoPh  = keyTrig ? wrapUnit(v.dx7Phase[4]) : junoLfoStart;
                float ageS   = (v.laPcmAge >= 0.0f && v.laPcmAge < 1e4f) ? v.laPcmAge : 0.0f;
                float s0 = safeSt(v.ssm2044[0]), s1 = safeSt(v.ssm2044[1]), s2 = safeSt(v.ssm2044[2]), s3 = safeSt(v.ssm2044[3]);
                float prevIn = safeSt(v.ssmPrevIn);
                float fbHp   = safeSt(v.dx7Fb1);
                float hpfX   = safeSt(v.laRingPrevL), hpfY = safeSt(v.laRingDcL);
                float bstLp  = safeSt(v.dx7Fb2);
                uint32_t rng = v.rngState;

                for (int i = 0; i < activeLen; ++i)
                {
                    cutCur += dCut;
                    resCur += dRes;
                    ageS   += invSr;

                    rng = rng * 1664525u + 1013904223u;
                    const float wNoise = ((static_cast<float>(rng >> 8) * (1.0f / 8388608.0f)) - 1.0f);

                    // Smooth Juno-60 LFO + Delay Time Ramp
                    lfoPh += dLfoPh; if (lfoPh >= 1.0f) lfoPh -= 1.0f;
                    float lfoGate = 1.0f;
                    if (dlySec > 0.005f)
                    {
                        const float tD = juce::jlimit(0.0f, 1.0f, (ageS - dlySec * 0.40f) / std::max(0.01f, dlySec * 0.60f));
                        lfoGate = tD * tD * (3.0f - 2.0f * tD);
                    }
                    const float lfoSig = FastTrigLUT::get().sin01(lfoPh) * lfoGate;

                    // 6-Mode PWM (0=MAN, 1=LFO, 2=E1+, 3=E1-, 4=E2+, 5=E2-)
                    float pw = 0.50f;
                    if (pwmMode == 0)      pw = juce::jlimit(0.05f, 0.50f, 0.50f - pwmAmt * 0.44f);
                    else if (pwmMode == 1) pw = juce::jlimit(0.06f, 0.94f, 0.50f + lfoSig * pwmAmt * 0.43f);
                    else if (pwmMode == 2) pw = juce::jlimit(0.06f, 0.94f, 0.50f + eMain  * pwmAmt * 0.43f);
                    else if (pwmMode == 3) pw = juce::jlimit(0.06f, 0.94f, 0.50f - eMain  * pwmAmt * 0.43f);
                    else if (pwmMode == 4) pw = juce::jlimit(0.06f, 0.94f, 0.50f + eAlt   * pwmAmt * 0.43f);
                    else                   pw = juce::jlimit(0.06f, 0.94f, 0.50f - eAlt   * pwmAmt * 0.43f);

                    // --- INTEL 8253 DCO: SIMULTANEOUS PULSE + SAW + PHASE-LOCKED -1 OCT SQUARE SUB + NOISE ---
                    const float vibMul = (dcoLfo > 0.002f) ? std::pow(2.0f, juce::jlimit(-1.5f, 1.5f, lfoSig * dcoLfo * 0.28f)) : 1.0f;
                    const float dt = juce::jlimit(1e-6f, 0.44f, dcoBaseHz * vibMul * invSr);
                    phMain += dt;
                    if (phMain >= 1.0f)
                    {
                        phMain -= 1.0f;
                        subTog = -subTog; // Exact hardware 2:1 flip-flop sub-octave divider!
                    }

                    float dcoSig = 0.0f;
                    if (sawOn) dcoSig += ((2.0f * phMain - 1.0f) - polyBlep(phMain, dt)) * 0.72f;
                    if (plsOn)
                    {
                        float p = (phMain < pw ? 1.0f : -1.0f) + polyBlep(phMain, dt);
                        float pb = phMain - pw; if (pb < 0.0f) pb += 1.0f;
                        p -= polyBlep(pb, dt);
                        dcoSig += (p - (2.0f * pw - 1.0f)) * 0.68f;
                    }
                    // Band-limited phase-locked sub-octave square
                    const float subPh = (subTog > 0.0f) ? (0.5f * phMain) : (0.5f + 0.5f * phMain);
                    const float dtSub = 0.5f * dt;
                    float subSq = (subPh < 0.5f ? 1.0f : -1.0f) + polyBlep(subPh, dtSub);
                    float subPb = subPh - 0.5f; if (subPb < 0.0f) subPb += 1.0f;
                    subSq -= polyBlep(subPb, dtSub);

                    float uniSig = 0.0f;
                    if (uniCnt > 1)
                    {
                        const float dU1 = std::min(0.44f, dt * (1.0f - uniDet));
                        const float dU2 = std::min(0.44f, dt * (1.0f + uniDet));
                        phU1 += dU1; if (phU1 >= 1.0f) phU1 -= 1.0f;
                        phU2 += dU2; if (phU2 >= 1.0f) phU2 -= 1.0f;
                        uniSig = ((2.0f * phU1 - 1.0f - polyBlep(phU1, dU1)) + (2.0f * phU2 - 1.0f - polyBlep(phU2, dU2))) * 0.34f;
                    }

                    const float selfOscSeed = (resCur > 0.80f) ? (wNoise * 0.0024f) : 0.0f;
                    const float mixRaw = (dcoSig * lvlMain + subSq * (lvlSub * 0.64f) + uniSig * lvlMain + wNoise * lvlNz * nzSrNorm)
                                       * (0.56f * driveIn) + selfOscSeed;

                    // --- SWITCHABLE JUNO-60 / JUNO-106 HPF (60=Flat->HPF | 106=+4.5dB 105Hz Sub Boost -> HPF!) ---
                    float postHpf = mixRaw;
                    if (boost106)
                    {
                        bstLp += boostAlpha * (mixRaw - bstLp);
                        postHpf = mixRaw + bstLp * 0.68f; // Iconic Juno-106 HPF Position 0 warm bass boost (+4.5 dB @ 105 Hz!)
                        hpfX = mixRaw; hpfY = mixRaw;
                    }
                    else if (hpfFreq > 26.0f)
                    {
                        hpfY = hpfAlpha * (hpfY + mixRaw - hpfX);
                        hpfX = mixRaw;
                        postHpf = hpfY;
                    }
                    else
                    {
                        hpfX = mixRaw; hpfY = mixRaw;
                    }

                    // --- 2x-OVERSAMPLED STRICTLY PASSIVE ROLAND IR3109 24 dB/oct QUAD-OTA VCF ---
                    const float instCut = juce::jlimit(20.0f, maxCutHz, cutCur * std::pow(2.0f, juce::jlimit(-3.5f, 3.5f, lfoSig * vcfLfo * 2.8f)));
                    const float g = std::tan(instCut * inv2SrPi);
                    const float a = g / (1.0f + g);

                    const float resCurve = resCur * (0.48f + 0.52f * resCur);
                    const float k3109    = resCurve * 6.08f;
                    const float bassComp = 1.0f + k3109 * 0.28f;
                    const float xOs[2]   = { 0.5f * (prevIn + postHpf), postHpf };
                    prevIn = postHpf;
                    float fltOut = 0.0f;
                    const float ageBias = 0.014f + cndi * 0.024f;
                    for (int os = 0; os < 2; ++os)
                    {
                        fbHp += cHpA * (s3 - fbHp);
                        const float fb = fastTanh((s3 - fbHp) * 1.06f);
                        const float u  = fastTanh((xOs[os] * bassComp - k3109 * fb) * 0.92f + ageBias) - ageBias;
                        const float v0 = (u  - s0) * a; const float y0 = v0 + s0; s0 = juce::jlimit(-3.0f, 3.0f, y0 + v0);
                        const float v1 = (y0 - s1) * a; const float y1 = v1 + s1; s1 = juce::jlimit(-3.0f, 3.0f, y1 + v1);
                        const float v2 = (y1 - s2) * a; const float y2 = v2 + s2; s2 = juce::jlimit(-3.0f, 3.0f, y2 + v2);
                        const float v3 = (y2 - s3) * a; const float y3 = v3 + s3; s3 = juce::jlimit(-3.0f, 3.0f, y3 + v3);
                        fltOut += 0.5f * y3 * 1.32f;
                    }

                    // BA662 VCA warm gloss (mono voice feeds master twin-MN3009 BBD Stereo Chorus!)
                    const float vOut = fastTanh(fltOut * 1.05f) * (satComp * 1.24f);
                    toFltL[i] = vOut;
                    toFltR[i] = vOut;
                }

                auto cleanF = [](float x) noexcept { return (x > -1e3f && x < 1e3f) ? x : 0.0f; };
                v.dx7Phase[0] = phMain;
                v.dx7Phase[1] = (subTog > 0.0f) ? 0.75f : 0.25f;
                v.dx7Phase[2] = phU1; v.dx7Phase[3] = phU2; v.dx7Phase[4] = lfoPh;
                v.ssm2044[0]  = cleanF(s0); v.ssm2044[1] = cleanF(s1); v.ssm2044[2] = cleanF(s2); v.ssm2044[3] = cleanF(s3);
                v.ssmPrevIn   = cleanF(prevIn);
                v.dx7Fb1      = cleanF(fbHp); v.dx7Fb2 = cleanF(bstLp);
                v.laRingPrevL = cleanF(hpfX); v.laRingDcL = cleanF(hpfY);
                v.laPcmAge    = ageS;
                v.smoothCtrlA = cutTarget; v.smoothCtrlB = resTarget;
                v.rngState    = rng;

                if (anyBypass)
                {
                    std::fill(bypassL, bypassL + activeLen, 0.0f);
                    std::fill(bypassR, bypassR + activeLen, 0.0f);
                }
            }
            // === DEDICATED 1981 OBERHEIM OB-Xa 8-VOICE DUAL-MOTHERBOARD ANALOG ENGINE (Model_TitanXa!) ===
            // Official 1982 Oberheim OB-Xa Owner's Manual (3rd Edition) & Curtis CEM3340/CEM3320/CEM3310 Architecture:
            //   1) Dual Curtis CEM3340 VCOs per voice with Simultaneous Additive SAW + PULSE (osca_wt / oscb_wt bitmask 0..3)
            //      + Shared PULSE WIDTH (0=50% Square -> 1=thin nasal) + Sub-Sample Hard SYNC (OSC 2 -> OSC 1)
            //      + Authentic F-ENV (Filter Envelope -> OSC 2 Pitch up to +1 octave scaled by MODULATION!)
            //   2) Authentic 4-Switch Filter Input Selector: OSC 1, OSC 2 HALF (-5 dB) / FULL (0 dB), PINK NOISE (Manual p.11 & p.27!)
            //   3) Dual-Topology 2x-Oversampled Curtis CEM3320 VCF (Manual p.11):
            //        * 2-POLE (12 dB/oct): Brighter Oberheim slope — overall volume INCREASES with Resonance!
            //        * 4-POLE (24 dB/oct): Steeper ladder slope — negative-feedback bass dip (volume DECREASES w/ Res) + pure sine self-osc!
            //   4) Multi-Destination Master LFO (Sine/Square/S&H) -> Simultaneous FREQ (OSC1|OSC2|FILT) & PW (PW1|PW2) bitmasks!
            //   5) Authentic 8-Voice Pan Pots (osca_width), Polyphonic Portamento Offset, UNISON Stack, DOUBLE & SPLIT + BALANCE,
            //      and Mod Panel OSC 2 ONLY Pitch Bend!
            else if (s.synthModel == Model_TitanXa)
            {
                const float invSr    = 1.0f / std::max(8000.0f, sr);
                const float inv2SrPi = 3.14159265f / (2.0f * std::max(8000.0f, sr));
                const float maxCutHz = std::min(19600.0f, 0.42f * sr);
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

                // 1. 8-Voice Dual-Motherboard Calibration Tolerances + Internal Voice Pan Pots (Manual p.5 & p.26!)
                const float cndi = juce::jlimit(0.0f, 1.0f, s.vintageDrift);
                static constexpr float kCardPitch1[8] = { -5.2f, +4.4f, -2.6f, +6.1f, -3.9f, +2.8f, -5.8f, +4.9f };
                static constexpr float kCardPitch2[8] = { +4.8f, -5.1f, +3.4f, -4.6f, +5.5f, -3.2f, +4.1f, -5.7f };
                static constexpr float kCardCut[8]    = { -0.07f, +0.06f, -0.04f, +0.08f, -0.05f, +0.05f, -0.08f, +0.07f };
                static constexpr float kObPanPots[8]  = { -0.86f, +0.82f, -0.52f, +0.58f, -0.72f, +0.36f, -0.28f, +0.90f };
                static constexpr float kPortaOff[8]   = { 0.86f, 1.14f, 0.93f, 1.08f, 0.89f, 1.16f, 0.96f, 1.05f };

                // Authentic Polyphonic Portamento Offset clustering (Manual p.8!)
                float effVoiceFreq = baseFreq;
                if (hasGlide && std::abs(v.currentFreq - v.targetFreq) > 0.05f)
                {
                    const float offTau = invGlideTau * kPortaOff[vIdx & 7u];
                    v.currentFreq = v.targetFreq + (v.currentFreq - v.targetFreq) * std::exp(offTau * static_cast<float>(activeLen) * 0.25f);
                    effVoiceFreq = v.currentFreq;
                }

                // 2. Multi-Destination OB-Xa Master LFO (Manual p.9-10: independent bitmasks!)
                const int   freqDstMask = juce::jlimit(0, 7, s.lfoShape[1]); // bit0=OSC1, bit1=OSC2, bit2=FILTER
                const int   pwDstMask   = juce::jlimit(0, 3, s.subShape);    // bit0=PW1,  bit1=PW2
                const float freqDepth   = juce::jlimit(-1.0f, 1.0f, s.modAmt[1]);
                const float pwDepth     = juce::jlimit(-1.0f, 1.0f, s.modAmt[2]);
                const float lfoOsc1St   = ((freqDstMask & 1) != 0) ? (obXaLfoVal * freqDepth * 3.6f) : 0.0f;
                const float lfoOsc2St   = ((freqDstMask & 2) != 0) ? (obXaLfoVal * freqDepth * 3.6f) : 0.0f;
                const float lfoFltOct   = ((freqDstMask & 4) != 0) ? (obXaLfoVal * freqDepth * 3.0f) : 0.0f;
                const float lfoPw1      = ((pwDstMask   & 1) != 0) ? (obXaLfoVal * pwDepth   * 0.42f) : 0.0f;
                const float lfoPw2      = ((pwDstMask   & 2) != 0) ? (obXaLfoVal * pwDepth   * 0.42f) : 0.0f;

                // 3. Pitch Bend (All VCOs vs Manual p.17 "OSC 2 ONLY" Bend!) + Mod Panel Vibrato!
                const bool  bendOsc2Only = s.subDirect;
                const float bendRatioAll = bendOsc2Only ? 1.0f : mpeBendRatio;
                const float bendRatio2   = mpeBendRatio; // OSC 2 always receives pitch bend!
                const float modVibSt     = modWheelSmooth * FastTrigLUT::get().sin01(modVibPhase) * 0.45f;

                // 4. Dual CEM3340 Frequencies + Authentic F-ENV (Filter Envelope -> OSC 2 Pitch, +1 octave at max MODULATION!)
                const bool  fEnvOn      = s.subOn;
                const float fltEnvAmt   = juce::jlimit(-1.0f, 1.0f, s.modAmt[0]);
                const float fEnvSemi    = fEnvOn ? (envVal[1] * fltEnvAmt * 12.0f) : 0.0f; // Manual p.10: +1 octave!
                const float drift1C     = kCardPitch1[vIdx & 7u] * cndi;
                const float drift2C     = kCardPitch2[vIdx & 7u] * cndi;
                const float oct1St      = static_cast<float>(s.oscAOct) * 12.0f + s.oscAFine * 0.01f + lfoOsc1St + modVibSt + drift1C * 0.01f;
                const float osc2St      = static_cast<float>(s.oscAOct) * 12.0f + static_cast<float>(s.oscBSemi)
                                        + (s.oscAFine + s.oscBFine + drift2C) * 0.01f + lfoOsc2St + modVibSt + fEnvSemi;

                // SPLIT / DOUBLE Keyboard Architecture (Manual p.13-14!)
                const int   kbMode      = juce::jlimit(0, 2, s.flt2Mode); // 0=SINGLE, 1=DOUBLE, 2=SPLIT (@ Middle C = 60)
                const bool  isSplitLow  = (kbMode == 2 && v.midiNote < 60);
                const bool  isDouble    = (kbMode == 1);
                const float splitOctMul = isSplitLow ? 0.5f : 1.0f;

                const float f1  = juce::jlimit(18.0f, 0.44f * sr, effVoiceFreq * bendRatioAll * splitOctMul * std::pow(2.0f, oct1St / 12.0f));
                const float f2  = juce::jlimit(18.0f, 0.44f * sr, effVoiceFreq * bendRatio2   * splitOctMul * std::pow(2.0f, osc2St / 12.0f));
                const float dP1 = f1 * invSr;
                const float dP2 = f2 * invSr;

                // Additive CEM3340 SAW + PULSE bitmasks (0=OFF, 1=SAW, 2=PULSE, 3=SAW+PULSE)
                const int   w1Mask   = (s.oscAWt >= 0 && s.oscAWt <= 3) ? s.oscAWt : 1;
                const int   w2Mask   = (s.oscBWt >= 0 && s.oscBWt <= 3) ? s.oscBWt : 1;
                const bool  syncOn   = (s.oscAWarpMode == 1);
                // Manual p.10: PULSE WIDTH fully CCW (0.0) = 50% Square, turning CW narrows toward thin nasal (~6%)!
                const float basePw   = 0.50f - 0.44f * juce::jlimit(0.0f, 1.0f, s.oscAWtPos);
                const float pw1      = juce::jlimit(0.05f, 0.95f, basePw + lfoPw1);
                const float pw2      = juce::jlimit(0.05f, 0.95f, basePw + lfoPw2);
                const float pwDc1    = 2.0f * pw1 - 1.0f;
                const float pwDc2    = 2.0f * pw2 - 1.0f;

                // Authentic OB-Xa Filter Input Switch Matrix (Manual p.11: OSC 1, OSC 2 HALF [-5dB] / FULL [0dB], PINK NOISE!)
                const float gOsc1    = s.oscAOn ? 0.54f : 0.0f;
                const float gOsc2    = s.oscBOn ? ((s.oscBLevel <= 0.65f) ? (0.54f * 0.5623f) : 0.54f) : 0.0f; // Exact -5.0 dB HALF vs 0 dB FULL!
                const float gNoise   = s.noiseOn ? (juce::jlimit(0.0f, 1.0f, s.noiseLevel) * 0.48f) : 0.0f;

                // Authentic UNISON Stack (Manual p.8: stacks extra detuned voice cards fanned across stereo pan pots!)
                const bool  uniOn    = (s.oscAUnison >= 2);
                static constexpr float kUniCents[4] = { -14.2f, +14.6f, -6.1f, +6.4f };
                float uniDp[4] {};
                if (uniOn)
                {
                    const float uSp = 0.55f + 0.75f * s.oscADetune + 0.35f * cndi;
                    for (int k = 0; k < 4; ++k)
                        uniDp[k] = juce::jlimit(1e-5f, 0.44f, f1 * std::pow(2.0f, (kUniCents[k] * uSp) / 1200.0f) * invSr);
                }

                // DOUBLE Mode Upper Layer & BALANCE knob (Manual p.6 & p.13!)
                const float bal      = juce::jlimit(0.0f, 1.0f, s.oscABlend);
                const float lowBalG  = isDouble ? (1.28f * (1.0f - 0.55f * bal)) : (isSplitLow ? (1.30f * (1.0f - 0.45f * bal)) : 1.0f);
                const float upBalG   = isDouble ? (0.72f * (0.25f + 0.95f * bal)) : ((kbMode == 2 && !isSplitLow) ? (0.65f + 0.70f * bal) : 0.0f);
                const float dPUp1    = juce::jlimit(1e-5f, 0.44f, f1 * 2.0f * 0.9965f * invSr); // Upper octave lush detuned saw pair!
                const float dPUp2    = juce::jlimit(1e-5f, 0.44f, f1 * 2.0f * 1.0038f * invSr);

                // 5. Dual Curtis CEM3320 Filter Setup (Manual p.11: 2-POLE 12dB vs 4-POLE 24dB!)
                const bool  is4Pole  = (s.fltMode == 1) || isSplitLow;
                const float ktOct    = (static_cast<float>(v.midiNote) - 60.0f) * (1.0f / 12.0f);
                const float ktMul    = std::pow(2.0f, ktOct * juce::jlimit(0.0f, 1.0f, s.fltKeytrack));
                const float envCutM  = std::pow(2.0f, juce::jlimit(-4.0f, 5.5f, envVal[1] * fltEnvAmt * 4.8f));
                const float cardCutM = 1.0f + kCardCut[vIdx & 7u] * cndi;
                const float splitCM  = isSplitLow ? 0.55f : 1.0f;
                const float cutTgt   = juce::jlimit(24.0f, maxCutHz,
                                                    s.fltCutoff * ktMul * envCutM * cardCutM * splitCM
                                                    * std::pow(2.0f, juce::jlimit(-3.5f, 3.5f, lfoFltOct)));
                const float resTgt   = juce::jlimit(0.0f, 0.96f, s.fltRes);
                const float invLen   = 1.0f / static_cast<float>(std::max(1, activeLen));
                float cutCur = (v.smoothCtrlA < 0.0f) ? cutTgt : v.smoothCtrlA;
                float resCur = (v.smoothCtrlB < 0.0f) ? resTgt : v.smoothCtrlB;
                const float dCut = (cutTgt - cutCur) * invLen;
                const float dRes = (resTgt - resCur) * invLen;

                const float drvAmt   = juce::jlimit(0.0f, 1.0f, s.fltDrive);
                const float preDrv   = 1.0f + drvAmt * 1.45f;
                const float drvComp  = 1.0f / (1.0f + drvAmt * 0.42f);
                const float cHpA     = 1.0f - std::exp(-6.2831853f * 20.0f / (2.0f * std::max(8000.0f, sr)));
                const float dcAlpha  = std::exp(-6.2831853f * 18.0f * invSr);
                // SR-invariant 3-pole Pink Noise filter coefficients (Manual p.27: Pink Noise Source!)
                const float pkA0     = std::exp(-6.2831853f *   95.0f * invSr);
                const float pkA1     = std::exp(-6.2831853f *  680.0f * invSr);
                const float pkA2     = std::exp(-6.2831853f * 3600.0f * invSr);
                const float pkNorm   = std::sqrt(sr * (1.0f / 48000.0f));

                // Internal 8-Voice Pan Pots (Manual p.26!)
                const float panWidth = juce::jlimit(0.0f, 1.0f, s.oscAWidth);
                const float vPan     = kObPanPots[vIdx & 7u] * panWidth * 0.78f;
                const float panL     = 1.0f - std::max(0.0f, vPan);
                const float panR     = 1.0f + std::min(0.0f, vPan);
                const float splitGain = (kbMode == 2 && !isSplitLow) ? upBalG : lowBalG;

                float ph1    = v.dx7Phase[0];
                float ph2    = v.dx7Phase[1];
                float phUp1  = v.vlAirLpHi;
                float phUp2  = v.vlStepPhase;
                float fbHp   = v.dx7Fb1;
                float pk0    = v.dx7Fb2, pk1 = v.vlApPrev, pk2 = v.vlApState;
                float prevXL = v.laRingPrevL, prevXR = v.laRingPrevR;
                float sL0 = v.ssm2044[0],  sL1 = v.ssm2044[1],  sL2 = v.ssm2044[2],  sL3 = v.ssm2044[3];
                float sR0 = v.ssm2044R[0], sR1 = v.ssm2044R[1], sR2 = v.ssm2044R[2], sR3 = v.ssm2044R[3];
                float dcXL = v.ssmPrevIn,  dcXR = v.ssmPrevInR;
                float dcYL = v.laRingDcL,  dcYR = v.laRingDcR;
                uint32_t rng = v.rngState;

                auto evalCem3340 = [&](int mask, float ph, float dt, float pw, float pwDc) noexcept -> float
                {
                    if (mask == 0) return 0.0f;
                    float out = 0.0f;
                    if (mask & 1) // CEM3340 Sawtooth
                        out += (2.0f * ph - 1.0f - polyBlep(ph, dt)) * 0.90f;
                    if (mask & 2) // CEM3340 Variable Pulse
                    {
                        float q = (ph < pw ? 1.0f : -1.0f) + polyBlep(ph, dt);
                        float p2 = ph - pw; if (p2 < 0.0f) p2 += 1.0f;
                        out += (q - polyBlep(p2, dt) - pwDc) * 0.80f;
                    }
                    return (mask == 3) ? (out * 0.66f) : out;
                };

                for (int i = 0; i < activeLen; ++i)
                {
                    cutCur += dCut;
                    resCur += dRes;

                    const float o1 = (gOsc1 > 0.001f) ? (evalCem3340(w1Mask, ph1, dP1, pw1, pwDc1) * gOsc1) : 0.0f;
                    const float o2 = (gOsc2 > 0.001f) ? (evalCem3340(w2Mask, ph2, dP2, pw2, pwDc2) * gOsc2) : 0.0f;

                    // Authentic OB-Xa Pink Noise Source (3-pole SR-invariant -3 dB/oct spectral slope!)
                    rng = rng * 1664525u + 1013904223u;
                    const float wRnd = (static_cast<float>(rng >> 8) * (1.0f / 8388608.0f)) - 1.0f;
                    float pinkNz = 0.0f;
                    if (gNoise > 0.001f)
                    {
                        const float wn = wRnd * pkNorm;
                        pk0 = pkA0 * pk0 + (1.0f - pkA0) * wn * 0.95f;
                        pk1 = pkA1 * pk1 + (1.0f - pkA1) * wn * 0.58f;
                        pk2 = pkA2 * pk2 + (1.0f - pkA2) * wn * 0.34f;
                        pinkNz = (pk0 + pk1 + pk2 + wn * 0.10f) * gNoise;
                    }

                    const float selfOscSeed = (is4Pole && resCur > 0.78f) ? (wRnd * 0.0022f) : 0.0f;
                    const float monoCore = (o1 + o2 + pinkNz) * splitGain + selfOscSeed;
                    float mixL = monoCore * panL;
                    float mixR = monoCore * panR;

                    // Optional 8-Voice UNISON Stack (Manual p.8: wide stereo detuned voice cards!)
                    if (uniOn)
                    {
                        float uL = 0.0f, uR = 0.0f;
                        for (int k = 0; k < 4; ++k)
                        {
                            float sp = v.dx7Phase[static_cast<size_t>(k + 2)];
                            const float sw = (2.0f * sp - 1.0f - polyBlep(sp, uniDp[k])) * 0.76f;
                            if ((k & 1) == 0) { uL += sw * 0.86f; uR += sw * 0.14f; }
                            else              { uL += sw * 0.14f; uR += sw * 0.86f; }
                            sp += uniDp[k]; if (sp >= 1.0f) sp -= 1.0f;
                            v.dx7Phase[static_cast<size_t>(k + 2)] = sp;
                        }
                        mixL = mixL * 0.64f + uL * 0.24f;
                        mixR = mixR * 0.64f + uR * 0.24f;
                    }

                    // Optional DOUBLE Mode Upper Layer (Manual p.13: counter-panned Upper octave brass/strings balanced by BALANCE!)
                    if (isDouble && upBalG > 0.005f)
                    {
                        const float upA = (2.0f * phUp1 - 1.0f - polyBlep(phUp1, dPUp1)) * 0.62f;
                        const float upB = (2.0f * phUp2 - 1.0f - polyBlep(phUp2, dPUp2)) * 0.62f;
                        mixL += (upA * 0.78f + upB * 0.22f) * (upBalG * 0.42f);
                        mixR += (upB * 0.78f + upA * 0.22f) * (upBalG * 0.42f);
                        phUp1 += dPUp1; if (phUp1 >= 1.0f) phUp1 -= 1.0f;
                        phUp2 += dPUp2; if (phUp2 >= 1.0f) phUp2 -= 1.0f;
                    }

                    // --- 2x-OVERSAMPLED DUAL CURTIS CEM3320 VCF (Manual p.11: 2-POLE vs 4-POLE!) ---
                    const float xL = fastTanh(mixL * preDrv);
                    const float xR = fastTanh(mixR * preDrv);
                    const float xOsL[2] = { 0.5f * (prevXL + xL), xL }; prevXL = xL;
                    const float xOsR[2] = { 0.5f * (prevXR + xR), xR }; prevXR = xR;
                    const float g = std::tan(cutCur * inv2SrPi);
                    float yL = 0.0f, yR = 0.0f;

                    if (is4Pole)
                    {
                        // Authentic 4-POLE CEM3320 (24 dB/oct): inverting negative feedback naturally lowers overall passband
                        // volume as Resonance rises (exact Manual p.11!) and sings into pure sine self-oscillation above 0.80!
                        const float a = g / (1.0f + g);
                        const float resCurve = resCur * (0.48f + 0.52f * resCur);
                        const float k4 = resCurve * 5.88f;
                        // Authentic CEM3320 negative-feedback volume dip (zero artificial full-bass boost!)
                        const float fbDip = 1.0f / (1.0f + resCur * 0.42f);
                        for (int os = 0; os < 2; ++os)
                        {
                            fbHp += cHpA * (0.5f * (sL3 + sR3) - fbHp);
                            const float uL = fastTanh((xOsL[os] * fbDip - k4 * fastTanh((sL3 - fbHp) * 1.04f)) * 0.94f);
                            const float v0L = (uL  - sL0) * a; const float t0L = v0L + sL0; sL0 = juce::jlimit(-3.0f, 3.0f, t0L + v0L);
                            const float v1L = (t0L - sL1) * a; const float t1L = v1L + sL1; sL1 = juce::jlimit(-3.0f, 3.0f, t1L + v1L);
                            const float v2L = (t1L - sL2) * a; const float t2L = v2L + sL2; sL2 = juce::jlimit(-3.0f, 3.0f, t2L + v2L);
                            const float v3L = (t2L - sL3) * a; const float t3L = v3L + sL3; sL3 = juce::jlimit(-3.0f, 3.0f, t3L + v3L);
                            yL += 0.5f * t3L * 1.48f;

                            const float uR = fastTanh((xOsR[os] * fbDip - k4 * fastTanh((sR3 - fbHp) * 1.04f)) * 0.94f);
                            const float v0R = (uR  - sR0) * a; const float t0R = v0R + sR0; sR0 = juce::jlimit(-3.0f, 3.0f, t0R + v0R);
                            const float v1R = (t0R - sR1) * a; const float t1R = v1R + sR1; sR1 = juce::jlimit(-3.0f, 3.0f, t1R + v1R);
                            const float v2R = (t1R - sR2) * a; const float t2R = v2R + sR2; sR2 = juce::jlimit(-3.0f, 3.0f, t2R + v2R);
                            const float v3R = (t2R - sR3) * a; const float t3R = v3R + sR3; sR3 = juce::jlimit(-3.0f, 3.0f, t3R + v3R);
                            yR += 0.5f * t3R * 1.48f;
                        }
                    }
                    else
                    {
                        // Authentic 2-POLE CEM3320 (12 dB/oct): bright Oberheim brass/string slope where overall volume
                        // INCREASES as Resonance rises (exact Manual p.11!), with warm Curtis OTA peak limiting!
                        const float damp2  = juce::jlimit(0.11f, 1.55f, 1.55f - 1.44f * std::pow(resCur, 0.74f));
                        const float svfA1  = 1.0f / (1.0f + g * (g + damp2));
                        const float svfA2  = g * svfA1;
                        const float svfA3  = g * svfA2;
                        const float lift2p = 1.0f + resCur * 0.34f; // Manual p.11: 2-pole overall loudness increases w/ Q!
                        for (int os = 0; os < 2; ++os)
                        {
                            const float v3L = xOsL[os] - sL1;
                            const float v1L = svfA1 * sL0 + svfA2 * v3L;
                            const float v2L = sL1 + svfA2 * sL0 + svfA3 * v3L;
                            const float nlL = std::min(0.28f, g * 0.09f * (v1L * v1L / (1.0f + 0.5f * v1L * v1L)));
                            sL0 = juce::jlimit(-3.2f, 3.2f, (2.0f * v1L - sL0) * (1.0f - nlL));
                            sL1 = juce::jlimit(-3.2f, 3.2f, 2.0f * v2L - sL1);
                            yL += 0.5f * fastTanh(v2L * lift2p) * 1.38f;

                            const float v3R = xOsR[os] - sR1;
                            const float v1R = svfA1 * sR0 + svfA2 * v3R;
                            const float v2R = sR1 + svfA2 * sR0 + svfA3 * v3R;
                            const float nlR = std::min(0.28f, g * 0.09f * (v1R * v1R / (1.0f + 0.5f * v1R * v1R)));
                            sR0 = juce::jlimit(-3.2f, 3.2f, (2.0f * v1R - sR0) * (1.0f - nlR));
                            sR1 = juce::jlimit(-3.2f, 3.2f, 2.0f * v2R - sR1);
                            yR += 0.5f * fastTanh(v2R * lift2p) * 1.38f;
                        }
                    }

                    // 18 Hz DC Blocker + Warm OB-Xa VCA Output Stage
                    dcYL = yL - dcXL + dcAlpha * dcYL; dcXL = yL;
                    dcYR = yR - dcXR + dcAlpha * dcYR; dcXR = yR;
                    toFltL[i] = dcYL * (drvComp * 1.18f);
                    toFltR[i] = dcYR * (drvComp * 1.18f);

                    // Advance Dual CEM3340 VCOs with Exact Sub-Sample Hard Sync (OSC 2 locks to OSC 1!)
                    ph1 += dP1;
                    bool wrapped1 = false;
                    if (ph1 >= 1.0f) { ph1 -= std::floor(ph1); wrapped1 = true; }
                    if (syncOn && wrapped1)
                        ph2 = std::min(0.99f, ph1 * (dP2 / std::max(1e-5f, dP1)));
                    else
                    {
                        ph2 += dP2;
                        if (ph2 >= 1.0f) ph2 -= std::floor(ph2);
                    }
                }

                auto cleanF = [](float x) noexcept { return (x > -1e3f && x < 1e3f) ? x : 0.0f; };
                v.dx7Phase[0] = ph1; v.dx7Phase[1] = ph2;
                v.vlAirLpHi   = phUp1; v.vlStepPhase = phUp2;
                v.dx7Fb1      = cleanF(fbHp);
                v.dx7Fb2      = cleanF(pk0); v.vlApPrev = cleanF(pk1); v.vlApState = cleanF(pk2);
                v.laRingPrevL = cleanF(prevXL); v.laRingPrevR = cleanF(prevXR);
                v.ssm2044[0]  = cleanF(sL0); v.ssm2044[1] = cleanF(sL1); v.ssm2044[2] = cleanF(sL2); v.ssm2044[3] = cleanF(sL3);
                v.ssm2044R[0] = cleanF(sR0); v.ssm2044R[1] = cleanF(sR1); v.ssm2044R[2] = cleanF(sR2); v.ssm2044R[3] = cleanF(sR3);
                v.ssmPrevIn   = cleanF(dcXL); v.ssmPrevInR = cleanF(dcXR);
                v.laRingDcL   = cleanF(dcYL); v.laRingDcR  = cleanF(dcYR);
                v.smoothCtrlA = cutTgt; v.smoothCtrlB = resTgt;
                v.rngState    = rng;

                if (anyBypass)
                {
                    std::fill(bypassL, bypassL + activeLen, 0.0f);
                    std::fill(bypassR, bypassR + activeLen, 0.0f);
                }
            }
            // === DEDICATED 1970 / 2022 REISSUE MINIMOOG MODEL D MONOSYNTH ENGINE (Model_MonolithD!) ===
            // Official 84-Page Moog Music Minimoog Model D Manual (Signal Flow p.52-53 & Specs p.80):
            //   1) 3 Analog VCOs (OSC 1/2: Tri, Sharktooth Tri-Saw, Saw, 50% Sqr, 30% Wide, 15% Narrow;
            //      OSC 3: Tri, Reverse Saw, Saw, 50% Sqr, 30% Wide, 15% Narrow + LO Range + OSC.3 CONTROL Free-Run!)
            //   2) Authentic 2022 Modulation Bus: [OSC 3 / FILTER EG] <-> MODULATION MIX <-> [PINK/RED NOISE / 2022 LFO (Tri/Sqr)]
            //      routed through OSCILLATOR MODULATION (audio-rate OSC 3 FM or vibrato!) & FILTER MODULATION!
            //   3) Authentic CP3 Asymmetric Discrete Mixer + Normalled Post-VCA -> EXTERNAL INPUT OVERLOAD Feedback Loop (Manual p.27, 36!)
            //      + Dual WHITE / PINK Noise Generator!
            //   4) 2x-Oversampled Moog 24 dB/oct Nonlinear Transistor Ladder Filter (inter-stage tanh pairs, Emphasis self-oscillation,
            //      exact 1/3 + 2/3 = 1V/oct Keyboard Control 1 & 2, 0..4 octave Filter Contour, 2022 Aftertouch -> Filter!)
            //   5) Dual ADS Contour Generators (DECAY switch sets Release = Decay vs instant 6ms cut) + A-440 Reference Tuner!
            else if (s.synthModel == Model_MonolithD)
            {
                const float invSr    = 1.0f / std::max(8000.0f, sr);
                const float inv2SrPi = 3.14159265f / (2.0f * std::max(8000.0f, sr));
                const float maxCutHz = std::min(19800.0f, 0.42f * sr);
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
                // Authentic Minimoog 6-position VCO wave generator (Manual p.17-19 & p.80!)
                auto evalMoogWave = [&](int shape, bool isOsc3, float ph, float dt) noexcept -> float
                {
                    switch (juce::jlimit(0, 5, shape))
                    {
                        case 0: // Triangle (strong pure odd fundamental!)
                            return (ph < 0.25f) ? (4.0f * ph) : ((ph < 0.75f) ? (2.0f - 4.0f * ph) : (4.0f * ph - 4.0f));
                        case 1:
                            if (isOsc3) // OSC 3: Reverse Sawtooth (downward ramp!)
                                return (1.0f - 2.0f * ph + polyBlep(ph, dt)) * 0.92f;
                            else        // OSC 1 & 2: Iconic Moog Triangle-Sawtooth ("Sharktooth"!)
                            {
                                const float tri = (ph < 0.25f) ? (4.0f * ph) : ((ph < 0.75f) ? (2.0f - 4.0f * ph) : (4.0f * ph - 4.0f));
                                const float saw = 2.0f * ph - 1.0f - polyBlep(ph, dt);
                                return tri * 0.56f + saw * 0.48f;
                            }
                        case 2: // Sawtooth (upward ramp!)
                            return (2.0f * ph - 1.0f - polyBlep(ph, dt)) * 0.92f;
                        case 3: // Square (50% Pulse 1)
                        {
                            float q = (ph < 0.5f ? 1.0f : -1.0f) + polyBlep(ph, dt);
                            float p2 = ph - 0.5f; if (p2 < 0.0f) p2 += 1.0f;
                            return (q - polyBlep(p2, dt)) * 0.82f;
                        }
                        case 4: // Wide Rectangle (~30% Pulse 2)
                        {
                            constexpr float pw = 0.30f;
                            float q = (ph < pw ? 1.0f : -1.0f) + polyBlep(ph, dt);
                            float p2 = ph - pw; if (p2 < 0.0f) p2 += 1.0f;
                            return (q - polyBlep(p2, dt) - (2.0f * pw - 1.0f)) * 0.82f;
                        }
                        default: // Narrow Pulse (~15% Pulse 3)
                        {
                            constexpr float pw = 0.15f;
                            float q = (ph < pw ? 1.0f : -1.0f) + polyBlep(ph, dt);
                            float p2 = ph - pw; if (p2 < 0.0f) p2 += 1.0f;
                            return (q - polyBlep(p2, dt) - (2.0f * pw - 1.0f)) * 0.82f;
                        }
                    }
                };

                // 1. 3-VCO Frequencies + Analog Thermal Drift + OSC 3 Free-Run & LO Mode (Manual p.16-19!)
                const float driftAmt = juce::jlimit(0.0f, 1.0f, s.vintageDrift);
                const float driftPh  = v.vintageDriftPhase;
                const float dr1 = FastTrigLUT::get().sin01(driftPh) * 2.2f * driftAmt;
                const float dr2 = FastTrigLUT::get().sin01(driftPh + 0.33f - (driftPh >= 0.67f ? 1.0f : 0.0f)) * 2.8f * driftAmt;
                const float dr3 = FastTrigLUT::get().sin01(driftPh + 0.67f - (driftPh >= 0.33f ? 1.0f : 0.0f)) * 2.5f * driftAmt;

                const float f1Base = juce::jlimit(16.0f, 0.43f * sr,
                    baseFreq * mpeBendRatio * std::pow(2.0f, static_cast<float>(s.oscAOct) + (s.oscAFine + dr1) / 1200.0f));
                const float f2Base = juce::jlimit(16.0f, 0.43f * sr,
                    baseFreq * mpeBendRatio * std::pow(2.0f, static_cast<float>(s.oscBOct) + (static_cast<float>(s.oscBSemi) * 100.0f + s.oscAFine + s.oscBFine + dr2) / 1200.0f));

                // OSC 3: OSC.3 CONTROL (sub_direct == 1 -> tracks KB & pitch bend; == 0 -> free-running fixed C3 ref!)
                //        LO mode (osca_warp_mode == 1 -> sub-audio 0.1..20 Hz LFO range!)
                const bool  o3KbCtrl = s.subDirect;
                const bool  o3LoMode = (s.oscAWarpMode == 1);
                float f3Hz = 0.0f;
                if (o3LoMode)
                {
                    // Sub-audio LO range: 0.15 Hz .. 18 Hz controlled by OSC 3 Frequency (osca_semi -24..+24)
                    const float loNorm = juce::jlimit(0.0f, 1.0f, (static_cast<float>(s.oscASemi) + 24.0f) * (1.0f / 48.0f));
                    f3Hz = 0.15f * std::pow(120.0f, loNorm);
                }
                else
                {
                    const float o3Ref = o3KbCtrl ? (baseFreq * mpeBendRatio) : 130.8128f; // Free-run centers around C3!
                    f3Hz = juce::jlimit(12.0f, 0.43f * sr,
                        o3Ref * std::pow(2.0f, static_cast<float>(s.subOct) + (static_cast<float>(s.oscASemi) * 100.0f + s.oscAFine - s.oscBFine * 0.6f + dr3) / 1200.0f));
                }
                const float dP3 = f3Hz * invSr;

                const int w1 = juce::jlimit(0, 5, s.oscAWt);
                const int w2 = juce::jlimit(0, 5, s.oscBWt);
                const int w3 = juce::jlimit(0, 5, s.lfoShape[2]); // All 6 OSC 3 waveforms incl. Reverse Sawtooth!

                // 2. Authentic 2022 Reissue Modulation Matrix (Manual p.20-24 & Signal Flow p.52!)
                const int   modSrcMask = juce::jlimit(0, 3, s.lfoShape[1]); // bit0: 0=OSC3, 1=FLT_EG | bit1: 0=NOISE, 1=LFO
                const bool  srcLIsEg   = (modSrcMask & 1) != 0;
                const bool  srcRIsLfo  = (modSrcMask & 2) != 0;
                const float modMix     = juce::jlimit(0.0f, 1.0f, s.oscABlend);
                const float oscModBase = juce::jlimit(0.0f, 1.0f, std::abs(s.modAmt[1]));
                const float fltModBase = juce::jlimit(0.0f, 1.0f, std::abs(s.modAmt[2]));
                const bool  oscModOn   = (oscModBase > 0.01f);
                const bool  fltModOn   = (fltModBase > 0.01f);
                // Mod Wheel scales modulation live up to 100%, while rocker depth lets saved presets sound at full strength!
                const float oscModAmt  = oscModOn ? juce::jlimit(0.0f, 1.25f, oscModBase + modWheelSmooth * (1.0f - oscModBase * 0.45f)) : 0.0f;
                const float fltModAmt  = fltModOn ? juce::jlimit(0.0f, 1.25f, fltModBase + modWheelSmooth * (1.0f - fltModBase * 0.45f)) : 0.0f;
                const float lfoRateHz  = juce::jlimit(0.05f, 30.0f, s.lfoRate[0]);
                const float dLfo       = lfoRateHz * invSr;
                const bool  lfoIsSqr   = (s.lfoShape[0] == 4);

                // 3. CP3 Asymmetric Discrete Mixer Levels + External Input Feedback Overload (Manual p.26-27, 36!)
                const float g1   = s.oscAOn ? (juce::jlimit(0.0f, 1.0f, s.oscALevel) * 1.12f) : 0.0f;
                const float g2   = s.oscBOn ? (juce::jlimit(0.0f, 1.0f, s.oscBLevel) * 1.12f) : 0.0f;
                const float g3   = (s.subOn && !o3LoMode) ? (juce::jlimit(0.0f, 1.0f, s.subLevel) * 1.12f) : 0.0f;
                const float gNz  = s.noiseOn ? (juce::jlimit(0.0f, 1.0f, s.noiseLevel) * 0.68f) : 0.0f;
                const bool  isPinkNz = (s.noiseType == 1);
                const float extOvld  = juce::jlimit(0.0f, 1.0f, s.fltDrive); // Normalled Post-VCA -> Ext Input Overload!
                const float extFbG   = extOvld * 1.65f; // Musical bounded feedback loop into CP3 mixer!
                const float cp3Fat   = juce::jlimit(0.0f, 1.0f, s.fltFat);

                // 4. Moog 24 dB/oct Transistor Ladder Setup (Exact Manual p.29-31 & p.80!)
                //    Keyboard Control 1 (1/3) + Keyboard Control 2 (2/3) = { 0, 1/3, 2/3, 1.0 }!
                const int   kbBits   = juce::jlimit(0, 3, s.flt2Mode);
                const float kbFrac   = (kbBits > 0)
                    ? (((kbBits & 1) ? (1.0f / 3.0f) : 0.0f) + ((kbBits & 2) ? (2.0f / 3.0f) : 0.0f))
                    : juce::jlimit(0.0f, 1.0f, s.fltKeytrack);
                const float ktOct    = (static_cast<float>(v.midiNote) - 60.0f) * (1.0f / 12.0f);
                const float ktMul    = std::pow(2.0f, ktOct * kbFrac);
                const float contAmt  = juce::jlimit(-1.0f, 1.0f, s.modAmt[0]);
                const float envMul   = std::pow(2.0f, juce::jlimit(-4.0f, 4.5f, envVal[1] * contAmt * 4.0f)); // Exact Manual p.80: 0..4 octaves!
                const float exprAmt  = juce::jlimit(0.0f, 1.0f, s.oscADetune);
                const float effAt    = juce::jlimit(0.0f, 1.0f, std::max(aftertouch, v.mpePressureSmooth));
                const float atMul    = std::pow(2.0f, effAt * exprAmt * 2.6f); // 2022 Reissue Aftertouch -> Filter!
                const float velFltM  = std::pow(2.0f, (v.velocity - 0.70f) * exprAmt * 1.4f);

                const float cutTgt   = juce::jlimit(16.0f, maxCutHz, s.fltCutoff * ktMul * envMul * atMul * velFltM);
                const float resTgt   = juce::jlimit(0.0f, 0.96f, s.fltRes);
                const float invLen   = 1.0f / static_cast<float>(std::max(1, activeLen));
                float cutCur = (v.smoothCtrlA < 0.0f) ? cutTgt : v.smoothCtrlA;
                float resCur = (v.smoothCtrlB < 0.0f) ? resTgt : v.smoothCtrlB;
                const float dCut = (cutTgt - cutCur) * invLen;
                const float dRes = (resTgt - resCur) * invLen;

                // SR-invariant Noise & Filter coefficients
                const float pkA0    = std::exp(-6.2831853f *   95.0f * invSr);
                const float pkA1    = std::exp(-6.2831853f *  680.0f * invSr);
                const float pkA2    = std::exp(-6.2831853f * 3600.0f * invSr);
                const float redA    = 1.0f - std::exp(-6.2831853f * 160.0f * invSr); // Red mod-noise when Pink selected!
                const float nzNorm  = std::sqrt(sr * (1.0f / 48000.0f));
                const float fbHpA   = 1.0f - std::exp(-6.2831853f * 95.0f * invSr); // AC-couple Ext-In feedback (zero DC latch!)
                const float cHpA    = 1.0f - std::exp(-6.2831853f * 18.0f / (2.0f * std::max(8000.0f, sr)));
                const float dcAlpha = std::exp(-6.2831853f * 16.0f * invSr);
                const bool  a440On  = s.flt2On; // Authentic Output Section A-440 Hz Reference Tuner!
                const float dA440   = 440.0f * invSr;
                float a440Ph        = miniA440Phase;

                float ph1 = v.dx7Phase[0], ph2 = v.dx7Phase[1], ph3 = v.dx7Phase[2];
                float lfoPh = miniLfoStart;
                float fbTap = v.dx7Fb1, fbLp = v.laRingPrevR;
                float pk0 = v.dx7Fb2, pk1 = v.vlApPrev, pk2 = v.vlApState, redSt = v.vlAirLpHi;
                float fbHp = v.vlStepPhase, prevMix = v.laRingPrevL;
                float s0 = v.ssm2044[0], s1 = v.ssm2044[1], s2 = v.ssm2044[2], s3 = v.ssm2044[3];
                float dcY = v.laRingDcL, dcX = v.laRingDcR;
                uint32_t rng = v.rngState;
                const float outComp = 1.0f / (1.0f + extOvld * 0.48f);

                for (int i = 0; i < activeLen; ++i)
                {
                    cutCur += dCut;
                    resCur += dRes;

                    // Noise Generator (White / Pink + Manual p.21 Pink/Red Mod-Noise!)
                    rng = rng * 1664525u + 1013904223u;
                    const float wRnd = (static_cast<float>(rng >> 8) * (1.0f / 8388608.0f)) - 1.0f;
                    const float wn   = wRnd * nzNorm;
                    pk0 = pkA0 * pk0 + (1.0f - pkA0) * wn * 0.95f;
                    pk1 = pkA1 * pk1 + (1.0f - pkA1) * wn * 0.58f;
                    pk2 = pkA2 * pk2 + (1.0f - pkA2) * wn * 0.34f;
                    const float pinkS = pk0 + pk1 + pk2 + wn * 0.10f;
                    redSt += redA * (pinkS - redSt);
                    const float modNoiseS = isPinkNz ? (redSt * 2.2f) : (pinkS * 0.85f);

                    // Evaluate OSC 3 first (doubles as audio oscillator AND audio-rate/LO modulation source!)
                    const float o3Raw = evalMoogWave(w3, true, ph3, dP3);
                    ph3 += dP3; if (ph3 >= 1.0f) ph3 -= std::floor(ph3);

                    // 2022 Reissue Dedicated Analog LFO (Triangle / Square)
                    const float lfoS = lfoIsSqr
                        ? ((lfoPh < 0.5f) ? 1.0f : -1.0f)
                        : ((lfoPh < 0.25f) ? (4.0f * lfoPh) : ((lfoPh < 0.75f) ? (2.0f - 4.0f * lfoPh) : (4.0f * lfoPh - 4.0f)));
                    lfoPh += dLfo; if (lfoPh >= 1.0f) lfoPh -= 1.0f;

                    // Modulation Bus Mix: [OSC 3 / FILTER EG] <-> MODULATION MIX <-> [NOISE / LFO]
                    const float modLeft  = srcLIsEg  ? envVal[1] : o3Raw;
                    const float modRight = srcRIsLfo ? lfoS      : modNoiseS;
                    const float modBus   = modLeft * (1.0f - modMix) + modRight * modMix;

                    // Apply Oscillator Modulation (Full +/-2.5 oct Audio-Rate OSC 3 FM [Manual p.41] vs silky LFO vibrato!)
                    const bool isAudioFm = (!o3LoMode && !srcLIsEg && modMix < 0.5f);
                    const float fmOctSpan = isAudioFm ? 2.85f : 0.38f;
                    const float pitchModMul = (oscModAmt > 0.002f)
                        ? std::pow(2.0f, juce::jlimit(-2.8f, 2.8f, modBus * oscModAmt * fmOctSpan))
                        : 1.0f;
                    const float dP1 = juce::jlimit(1e-5f, 0.44f, f1Base * pitchModMul * invSr);
                    const float dP2 = juce::jlimit(1e-5f, 0.44f, f2Base * pitchModMul * invSr);

                    const float o1 = (g1 > 0.001f) ? (evalMoogWave(w1, false, ph1, dP1) * g1) : 0.0f;
                    const float o2 = (g2 > 0.001f) ? (evalMoogWave(w2, false, ph2, dP2) * g2) : 0.0f;
                    const float o3 = (g3 > 0.001f) ? (o3Raw * g3) : 0.0f;
                    const float nz = (gNz > 0.001f) ? ((isPinkNz ? pinkS : wn * 0.48f) * gNz) : 0.0f;
                    ph1 += dP1; if (ph1 >= 1.0f) ph1 -= std::floor(ph1);
                    ph2 += dP2; if (ph2 >= 1.0f) ph2 -= std::floor(ph2);

                    // --- CP3 ASYMMETRIC DISCRETE MIXER + INVERTING AC-COUPLED EXTERNAL INPUT OVERLOAD FEEDBACK LOOP! ---
                    fbLp += fbHpA * (fbTap - fbLp);
                    const float fbAc    = fastTanh((fbTap - fbLp) * 2.1f); // AC-coupled inverting post-VCA feedback!
                    const float rawMix  = (o1 + o2 + o3 + nz) * 0.44f - fbAc * (extFbG * 0.42f);
                    // Authentic Bob Moog CP3 asymmetric transistor overdrive (heavily saturates 2nd/3rd harmonics as EXT IN rises!)
                    const float cp3Bias = 0.045f + extOvld * 0.36f + cp3Fat * 0.05f;
                    const float cp3Gain = 1.05f + extOvld * 4.60f + cp3Fat * 0.45f;
                    const float cp3Out  = (fastTanh(rawMix * cp3Gain + cp3Bias) - fastTanh(cp3Bias)) * (1.0f / (1.0f + extOvld * 0.52f));
                    const float selfOscSeed = (resCur > 0.78f) ? (wRnd * 0.0020f) : 0.0f;
                    const float fltIn   = cp3Out + selfOscSeed;

                    // --- 2x-OVERSAMPLED STRICTLY PASSIVE MOOG 24 dB/oct TRANSISTOR LADDER FILTER ---
                    const float instCut = juce::jlimit(16.0f, maxCutHz,
                        (fltModAmt > 0.002f) ? (cutCur * std::pow(2.0f, juce::jlimit(-3.2f, 3.2f, modBus * fltModAmt * 2.4f))) : cutCur);
                    const float g = std::tan(instCut * inv2SrPi);
                    const float a = g / (1.0f + g);

                    const float resCurve = resCur * (0.48f + 0.52f * resCur);
                    const float kMoog    = resCurve * 5.92f; // Pure singing sine self-oscillation above 0.80!
                    // Natural Moog ladder passband dip with optional CP3 warmth trim
                    const float bassComp = 1.0f + kMoog * (0.12f + 0.24f * cp3Fat);
                    const float xOs[2]   = { 0.5f * (prevMix + fltIn), fltIn };
                    prevMix = fltIn;
                    float y = 0.0f;
                    for (int os = 0; os < 2; ++os)
                    {
                        fbHp += cHpA * (s3 - fbHp);
                        const float fb = fastTanh((s3 - fbHp) * 1.05f);
                        const float u  = fastTanh((xOs[os] * bassComp - kMoog * fb) * 0.90f);
                        const float v0 = (u  - s0) * a; const float y0 = v0 + s0; s0 = juce::jlimit(-3.0f, 3.0f, y0 + v0);
                        const float v1 = (y0 - s1) * a; const float y1 = v1 + s1; s1 = juce::jlimit(-3.0f, 3.0f, y1 + v1);
                        const float v2 = (y1 - s2) * a; const float y2 = v2 + s2; s2 = juce::jlimit(-3.0f, 3.0f, y2 + v2);
                        const float v3 = (y2 - s3) * a; const float y3 = v3 + s3; s3 = juce::jlimit(-3.0f, 3.0f, y3 + v3);
                        y += 0.5f * y3 * 1.38f;
                    }

                    // Post-VCA feedback tap feeds back to normalled External Input (Manual p.27: post-VCA!)
                    const float postVca = fastTanh(y * outComp * 1.16f);
                    fbTap = postVca * env0Buf[i];

                    // Optional Output Section A-440 Hz Reference Tuner Tone (Manual p.33 & p.53!)
                    float outS = postVca;
                    if (a440On)
                    {
                        outS = fastTanh(outS + FastTrigLUT::get().sin01(a440Ph) * 0.30f);
                        a440Ph += dA440; if (a440Ph >= 1.0f) a440Ph -= 1.0f;
                    }

                    dcY = outS - dcX + dcAlpha * dcY; dcX = outS;
                    toFltL[i] = dcY;
                    toFltR[i] = dcY;
                }

                auto cleanF = [](float x) noexcept { return (x > -1e3f && x < 1e3f) ? x : 0.0f; };
                v.dx7Phase[0] = ph1; v.dx7Phase[1] = ph2; v.dx7Phase[2] = ph3;
                v.dx7Fb1      = cleanF(fbTap);
                v.dx7Fb2      = cleanF(pk0); v.vlApPrev = cleanF(pk1); v.vlApState = cleanF(pk2);
                v.vlAirLpHi   = cleanF(redSt);
                v.vlStepPhase = cleanF(fbHp);
                v.laRingPrevL = cleanF(prevMix); v.laRingPrevR = cleanF(fbLp);
                v.ssm2044[0]  = cleanF(s0); v.ssm2044[1] = cleanF(s1); v.ssm2044[2] = cleanF(s2); v.ssm2044[3] = cleanF(s3);
                v.laRingDcL   = cleanF(dcY); v.laRingDcR = cleanF(dcX);
                v.smoothCtrlA = cutTgt; v.smoothCtrlB = resTgt;
                v.rngState    = rng;
                if (a440On) miniA440Phase = a440Ph;

                if (anyBypass)
                {
                    std::fill(bypassL, bypassL + activeLen, 0.0f);
                    std::fill(bypassR, bypassR + activeLen, 0.0f);
                }
            }
            // === DEDICATED 1971 ARP 2600 / KORG ARP 2600 FS SEMI-MODULAR ENGINE (Model_Patchwerk2600!) ===
            // Official 112-Page ARP 2600 Owner's Manual (Sections 4.1-4.6):
            //   1) 3 Stable VCOs: VCO-1 (Square/Saw + FM1 from VCO-2 Sine), VCO-2 (10..90% Variable Pulse/Saw/Tri/Sine + PWM
            //      + FM2 from VCO-1 Square + Hard Sync + AUDIO/LF switch!), VCO-3 (Saw/Pulse/Square/Tri)
            //   2) Authentic 4014 Ring Modulator (VCO-1 Saw x VCO-2 Sine) with AUDIO (AC carrier-suppressed) vs DC coupling!
            //   3) Continuous 3-Stage Noise Color: WHITE (1.0) <-> PINK (-3dB/oct, 0.5) <-> LOW-FREQ (-6dB/oct, 0.0)!
            //   4) Sample & Hold + Internal Clock + Lag Voltage Processor -> VCF Cutoff & optional VCO1/2 Pitch (R2-D2!)
            //   5) Dual-Topology 2x-OS ARP VCF: 4012 (Early 24dB Ladder, aggressive chirp & pure sine self-osc!)
            //      vs 4072 (Late 24dB ARP OTA Filter, silky 10.5kHz vintage analog rolloff & vocal resonance!)
            //   6) Dual-Response VCA (AR Linear <-> ADSR Exponential) -> Built-in Physical Phase-Inverted Stereo Spring Tank!
            else if (s.synthModel == Model_Patchwerk2600)
            {
                const float invSr    = 1.0f / std::max(8000.0f, sr);
                const float inv2SrPi = 3.14159265f / (2.0f * std::max(8000.0f, sr));
                const float maxCutHz = std::min(19800.0f, 0.42f * sr);
                const auto& trig     = FastTrigLUT::get();

                // 1. VCO-1, VCO-2 (AUDIO/LF + Sync), VCO-3 Frequencies + S&H Pitch & ModWheel Vibrato!
                const float driftAmt = juce::jlimit(0.0f, 1.0f, s.vintageDrift);
                const float dPh      = v.vintageDriftPhase;
                const float dr1 = trig.sin01(dPh) * 2.0f * driftAmt;
                const float dr2 = trig.sin01(dPh + 0.37f - (dPh >= 0.63f ? 1.0f : 0.0f)) * 2.5f * driftAmt;
                const float shLvl    = juce::jlimit(0.0f, 1.0f, std::abs(s.modAmt[3]));
                const bool  shToVco  = (s.flt2Mode == 1);
                const float shPitchSt = shToVco ? (arpShVal * shLvl * 14.0f) : 0.0f;
                const float vibSt     = modWheelSmooth * trig.sin01(modVibPhase) * 0.45f;

                const float f1Base = juce::jlimit(14.0f, 0.43f * sr,
                    baseFreq * mpeBendRatio * std::pow(2.0f, static_cast<float>(s.oscAOct) + (shPitchSt + vibSt + (s.oscAFine + dr1) * 0.01f) / 12.0f));

                const bool  o2LfMode = (s.lfoShape[2] == 1);
                float f2Base = 0.0f;
                if (o2LfMode)
                {
                    // Manual p.34: LF range 0.05..28 Hz (disconnects KBD CV automatically!)
                    const float lfNorm = juce::jlimit(0.0f, 1.0f, (static_cast<float>(s.oscBSemi) + 24.0f) * (1.0f / 48.0f));
                    f2Base = 0.10f * std::pow(280.0f, lfNorm);
                }
                else
                {
                    f2Base = juce::jlimit(14.0f, 0.43f * sr,
                        baseFreq * mpeBendRatio * std::pow(2.0f, static_cast<float>(s.oscBOct) + (static_cast<float>(s.oscBSemi) + shPitchSt + vibSt + (s.oscBFine + dr2) * 0.01f) / 12.0f));
                }
                const float f3Base = juce::jlimit(14.0f, 0.43f * sr,
                    baseFreq * mpeBendRatio * std::pow(2.0f, static_cast<float>(s.subOct) + (vibSt + (s.oscAFine - dr1) * 0.01f) / 12.0f));

                // 2. VCF Cutoff, Resonance & Dual 4012 / 4072 Setup!
                const bool  is4072  = (s.fltMode == 1);
                const float ktOct   = (static_cast<float>(v.midiNote) - 60.0f) * (1.0f / 12.0f);
                const float ktMul   = std::pow(2.0f, ktOct * juce::jlimit(0.0f, 1.0f, s.fltKeytrack));
                const float adsrEnv = env0Buf[activeLen - 1];
                const float arEnv   = envVal[1];
                const float envOct  = juce::jlimit(-4.0f, 5.0f, adsrEnv * juce::jlimit(-1.0f, 1.0f, s.modAmt[0]) * 4.5f);
                const float shOct   = arpShVal * shLvl * 3.2f;
                const float cutTgt  = juce::jlimit(18.0f, maxCutHz, s.fltCutoff * ktMul * std::pow(2.0f, envOct + shOct));
                const float resTgt  = juce::jlimit(0.0f, 0.96f, s.fltRes);

                const float invLen  = 1.0f / static_cast<float>(std::max(1, activeLen));
                float cutCur = (v.smoothCtrlA < 0.0f) ? cutTgt : v.smoothCtrlA;
                float resCur = (v.smoothCtrlB < 0.0f) ? resTgt : v.smoothCtrlB;
                const float dCut = (cutTgt - cutCur) * invLen;
                const float dRes = (resTgt - resCur) * invLen;

                // Dual-Response VCA (AR Linear vs ADSR Exponential, Manual p.38!):
                // Shape env0Buf cleanly when arMix > 0 so AR Linear vs ADSR Exponential is audibly felt!
                const float vcaExpBlend = juce::jlimit(0.0f, 1.0f, s.oscABlend);
                for (int i = 0; i < activeLen; ++i)
                {
                    const float eLin = env0Buf[i];
                    const float eExp = eLin * std::sqrt(std::max(0.0f, eLin)); // Smooth exponential punch!
                    env0Buf[i] = eLin * (1.0f - vcaExpBlend) + eExp * vcaExpBlend;
                }

                // Audio Mixer Weights & Modulators
                const float gVco1  = s.oscAOn ? juce::jlimit(0.0f, 1.0f, s.oscALevel) : 0.0f;
                const float gVco2  = (s.oscBOn && !o2LfMode) ? juce::jlimit(0.0f, 1.0f, s.oscBLevel) : 0.0f;
                const float gVco3  = s.subOn ? juce::jlimit(0.0f, 1.0f, s.subLevel) : 0.0f;
                const float gRing  = juce::jlimit(0.0f, 1.0f, s.oscAWarpAmt);
                const float gNoise = s.noiseOn ? juce::jlimit(0.0f, 1.0f, s.noiseLevel) : 0.0f;
                const float nzCol  = juce::jlimit(0.0f, 1.0f, s.noisePitch); // 0=LF (-6dB), 0.5=Pink (-3dB), 1=White!
                const bool  rmDc   = s.subDirect;
                const bool  syncOn = (s.oscAWarpMode == 1);
                const float fm1Amt = juce::jlimit(0.0f, 1.0f, std::abs(s.modAmt[1]));
                const float fm2Amt = juce::jlimit(0.0f, 1.0f, std::abs(s.modAmt[2]));
                const float pwmAmt = juce::jlimit(0.0f, 1.0f, s.oscBWarpAmt);
                const float vcfFm2 = juce::jlimit(0.0f, 1.0f, s.fltFat);
                const float drvAmt = juce::jlimit(0.0f, 1.0f, s.fltDrive);
                const float pwBase = juce::jlimit(0.10f, 0.90f, s.oscBWtPos);

                const int w1 = juce::jlimit(0, 2, s.oscAWt);
                const int w2 = juce::jlimit(0, 3, s.oscBWt);
                const int w3 = juce::jlimit(0, 3, s.subShape);

                const float pkA0    = std::exp(-6.2831853f *   95.0f * invSr);
                const float pkA1    = std::exp(-6.2831853f *  680.0f * invSr);
                const float pkA2    = std::exp(-6.2831853f * 3600.0f * invSr);
                const float lfNzA   = 1.0f - std::exp(-6.2831853f * 180.0f * invSr);
                const float nzNorm  = std::sqrt(sr * (1.0f / 48000.0f));
                const float cHpA    = 1.0f - std::exp(-6.2831853f * 18.0f / (2.0f * std::max(8000.0f, sr)));
                const float lp4072A = 1.0f - std::exp(-6.2831853f * 8200.0f * invSr); // Iconic warm 4072 HF rolloff!
                const float dcAlpha = std::exp(-6.2831853f * 16.0f * invSr);
                const float preDrv  = 1.0f + drvAmt * 2.40f;
                const float postCmp = 1.0f / (1.0f + drvAmt * 0.50f);

                struct Arp2600Loop
                {
#if defined(_MSC_VER)
                    __declspec(noinline)
#else
                    __attribute__((noinline))
#endif
                    static void run(int activeLen, bool is4072, bool rmDc, bool syncOn,
                                    int w1, int w2, int w3,
                                    float f1Base, float f2Base, float f3Base, float invSr, float inv2SrPi, float maxCutHz,
                                    float cutCur, float dCut, float resCur, float dRes,
                                    float gVco1, float gVco2, float gVco3, float gRing, float gNoise, float nzCol,
                                    float fm1Amt, float fm2Amt, float pwmAmt, float vcfFm2, float pwBase, float arpShVal,
                                    float preDrv, float postCmp,
                                    float pkA0, float pkA1, float pkA2, float lfNzA, float nzNorm,
                                    float cHpA, float lp4072A, float dcAlpha,
                                    float& ph1, float& ph2, float& ph3,
                                    float& fbHp, float& pk0, float& pk1, float& pk2, float& lfNz,
                                    float& lp4072, float& prevIn, float& s0, float& s1, float& s2, float& s3,
                                    float& dcY, float& dcX, uint32_t& rng,
                                    const FastTrigLUT& trig, float* toFltL, float* toFltR) noexcept
                    {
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
                        const float dP3 = f3Base * invSr;
                        const float wWhite = juce::jlimit(0.0f, 1.0f, (nzCol - 0.5f) * 2.0f);
                        const float wLow   = juce::jlimit(0.0f, 1.0f, (0.5f - nzCol) * 2.0f);
                        const float wPink  = 1.0f - wWhite - wLow;

                        for (int i = 0; i < activeLen; ++i)
                        {
                            cutCur += dCut;
                            resCur += dRes;

                            // Continuous 3-Stage Noise Generator (WHITE <-> PINK <-> LOW-FREQ -6 dB/oct!)
                            rng = rng * 1664525u + 1013904223u;
                            const float wRnd = (static_cast<float>(rng >> 8) * (1.0f / 8388608.0f)) - 1.0f;
                            const float wn   = wRnd * nzNorm;
                            pk0 = pkA0 * pk0 + (1.0f - pkA0) * wn * 0.95f;
                            pk1 = pkA1 * pk1 + (1.0f - pkA1) * wn * 0.58f;
                            pk2 = pkA2 * pk2 + (1.0f - pkA2) * wn * 0.34f;
                            const float pinkS = pk0 + pk1 + pk2 + wn * 0.10f;
                            lfNz += lfNzA * (pinkS - lfNz);
                            const float nzSig = wn * 0.45f * wWhite + pinkS * 0.72f * wPink + lfNz * 1.95f * wLow;

                            // Prewired VCO-2 Sine (feeds FM1, Ring Modulator, and VCF FM!) & VCO-1 Square (feeds FM2!)
                            const float o2Sin = trig.sin01(ph2);
                            const float dP1   = juce::jlimit(1e-5f, 0.44f, f1Base * ((fm1Amt > 0.002f) ? std::pow(2.0f, o2Sin * fm1Amt * 1.8f) : 1.0f) * invSr);
                            const float o1Sqr = ((ph1 < 0.5f ? 1.0f : -1.0f) + polyBlep(ph1, dP1) - polyBlep(ph1 >= 0.5f ? ph1 - 0.5f : ph1 + 0.5f, dP1)) * 0.85f;
                            const float o1Saw = (2.0f * ph1 - 1.0f - polyBlep(ph1, dP1)) * 0.90f;
                            const float dP2   = juce::jlimit(1e-5f, 0.44f, f2Base * ((fm2Amt > 0.002f) ? std::pow(2.0f, o1Sqr * fm2Amt * 1.5f) : 1.0f) * invSr);

                            // VCO-1 Audio (0=Prewired Square, 1=Saw, 2=Saw+Sqr)
                            const float o1 = (w1 == 0) ? o1Sqr : ((w1 == 1) ? o1Saw : (o1Sqr * 0.55f + o1Saw * 0.55f));

                            // VCO-2 Audio (0=Prewired Variable Pulse 10..90% w/ PWM, 1=Saw, 2=Tri, 3=Sine)
                            float o2 = 0.0f;
                            if (w2 == 0)
                            {
                                const float pw = juce::jlimit(0.08f, 0.92f, pwBase + (arpShVal * 0.25f + lfNz * 0.45f) * pwmAmt);
                                float q = (ph2 < pw ? 1.0f : -1.0f) + polyBlep(ph2, dP2);
                                float p2 = ph2 - pw; if (p2 < 0.0f) p2 += 1.0f;
                                o2 = (q - polyBlep(p2, dP2) - (2.0f * pw - 1.0f)) * 0.82f;
                            }
                            else if (w2 == 1) o2 = (2.0f * ph2 - 1.0f - polyBlep(ph2, dP2)) * 0.90f;
                            else if (w2 == 2) o2 = (ph2 < 0.25f) ? (4.0f * ph2) : ((ph2 < 0.75f) ? (2.0f - 4.0f * ph2) : (4.0f * ph2 - 4.0f));
                            else              o2 = o2Sin;

                            // VCO-3 Audio (0=Prewired Saw, 1=Narrow Pulse, 2=Square, 3=Tri)
                            float o3 = 0.0f;
                            if (w3 == 0)      o3 = (2.0f * ph3 - 1.0f - polyBlep(ph3, dP3)) * 0.90f;
                            else if (w3 == 1) { float q = (ph3 < 0.25f ? 1.0f : -1.0f) + polyBlep(ph3, dP3); float p2 = ph3 - 0.25f; if (p2 < 0.0f) p2 += 1.0f; o3 = (q - polyBlep(p2, dP3) + 0.5f) * 0.82f; }
                            else if (w3 == 2) { float q = (ph3 < 0.5f ? 1.0f : -1.0f) + polyBlep(ph3, dP3); float p2 = ph3 >= 0.5f ? ph3 - 0.5f : ph3 + 0.5f; o3 = (q - polyBlep(p2, dP3)) * 0.82f; }
                            else              o3 = (ph3 < 0.25f) ? (4.0f * ph3) : ((ph3 < 0.75f) ? (2.0f - 4.0f * ph3) : (4.0f * ph3 - 4.0f));

                            // Authentic ARP 4014 Ring Modulator (Manual p.45-46: VCO-1 Saw x VCO-2 Sine, AC vs DC Coupling!)
                            const float rmInA = rmDc ? (0.5f + 0.5f * o1Saw) : o1Saw; // DC keeps +0..+10V sawtooth offset -> carrier bleed!
                            const float rmOut = rmInA * o2Sin * 1.35f;

                            // 5-Input Prewired VCF Mixer + Preamp Saturation!
                            const float mixRaw = (o1 * gVco1 + o2 * gVco2 + o3 * gVco3 + rmOut * gRing + nzSig * gNoise) * 0.44f;
                            const float selfSeed = (resCur > 0.76f) ? (wRnd * 0.0022f) : 0.0f;
                            const float vcfIn = fastTanh(mixRaw * preDrv + 0.025f) - 0.025f + selfSeed;

                            // --- 2x-OVERSAMPLED DUAL-TOPOLOGY ARP 4012 (Early Ladder) vs 4072 (Late OTA) 24 dB VCF ---
                            const float instCut = juce::jlimit(18.0f, maxCutHz,
                                (vcfFm2 > 0.002f) ? (cutCur * std::pow(2.0f, juce::jlimit(-2.8f, 2.8f, o2Sin * vcfFm2 * 2.2f))) : cutCur);
                            const float g = std::tan(instCut * inv2SrPi);
                            const float a = g / (1.0f + g);

                            const float resCurve = resCur * (0.48f + 0.52f * resCur);
                            const float kArp     = resCurve * (is4072 ? 5.65f : 6.08f); // 4012 chirps aggressively; 4072 is silkier!
                            const float bassCmp  = 1.0f + kArp * (is4072 ? 0.24f : 0.30f);
                            const float xOs[2]   = { 0.5f * (prevIn + vcfIn), vcfIn };
                            prevIn = vcfIn;
                            float y = 0.0f;
                            for (int os = 0; os < 2; ++os)
                            {
                                fbHp += cHpA * (s3 - fbHp);
                                const float fb = fastTanh((s3 - fbHp) * (is4072 ? 1.02f : 1.08f));
                                const float u  = fastTanh((xOs[os] * bassCmp - kArp * fb) * 0.90f);
                                const float v0 = (u  - s0) * a; const float y0 = v0 + s0; s0 = juce::jlimit(-3.0f, 3.0f, y0 + v0);
                                const float v1 = (y0 - s1) * a; const float y1 = v1 + s1; s1 = juce::jlimit(-3.0f, 3.0f, y1 + v1);
                                const float v2 = (y1 - s2) * a; const float y2 = v2 + s2; s2 = juce::jlimit(-3.0f, 3.0f, y2 + v2);
                                const float v3 = (y2 - s3) * a; const float y3 = v3 + s3; s3 = juce::jlimit(-3.0f, 3.0f, y3 + v3);
                                y += 0.5f * y3 * 1.40f;
                            }

                            // Authentic 4072 Submodule Warm Analog HF Rolloff (~8.2 kHz 1-pole)!
                            if (is4072)
                            {
                                lp4072 += lp4072A * (y - lp4072);
                                y = lp4072 * 1.06f;
                            }
                            else
                            {
                                lp4072 = y;
                            }

                            const float outS = fastTanh(y * postCmp * 1.12f);
                            dcY = outS - dcX + dcAlpha * dcY; dcX = outS;
                            toFltL[i] = dcY;
                            toFltR[i] = dcY;

                            // Advance 3 VCOs with Exact Sub-Sample Hard Sync (VCO-2 locks to VCO-1!)
                            ph1 += dP1;
                            bool wrapped1 = false;
                            if (ph1 >= 1.0f) { ph1 -= std::floor(ph1); wrapped1 = true; }
                            if (syncOn && wrapped1)
                                ph2 = std::min(0.99f, ph1 * (dP2 / std::max(1e-5f, dP1)));
                            else
                            {
                                ph2 += dP2;
                                if (ph2 >= 1.0f) ph2 -= std::floor(ph2);
                            }
                            ph3 += dP3; if (ph3 >= 1.0f) ph3 -= std::floor(ph3);
                        }
                    }
                };
                Arp2600Loop::run(activeLen, is4072, rmDc, syncOn, w1, w2, w3,
                                 f1Base, f2Base, f3Base, invSr, inv2SrPi, maxCutHz,
                                 cutCur, dCut, resCur, dRes,
                                 gVco1, gVco2, gVco3, gRing, gNoise, nzCol,
                                 fm1Amt, fm2Amt, pwmAmt, vcfFm2, pwBase, arpShVal,
                                 preDrv, postCmp,
                                 pkA0, pkA1, pkA2, lfNzA, nzNorm, cHpA, lp4072A, dcAlpha,
                                 v.dx7Phase[0], v.dx7Phase[1], v.dx7Phase[2],
                                 v.dx7Fb1, v.dx7Fb2, v.vlApPrev, v.vlApState, v.vlAirLpHi,
                                 v.vlStepPhase, v.laRingPrevL,
                                 v.ssm2044[0], v.ssm2044[1], v.ssm2044[2], v.ssm2044[3],
                                 v.laRingDcL, v.laRingDcR, v.rngState, trig, toFltL, toFltR);

                auto cleanF = [](float x) noexcept { return (x > -1e3f && x < 1e3f) ? x : 0.0f; };
                v.dx7Fb1      = cleanF(v.dx7Fb1); v.dx7Fb2 = cleanF(v.dx7Fb2);
                v.vlApPrev    = cleanF(v.vlApPrev); v.vlApState = cleanF(v.vlApState);
                v.vlAirLpHi   = cleanF(v.vlAirLpHi); v.vlStepPhase = cleanF(v.vlStepPhase);
                v.laRingPrevL = cleanF(v.laRingPrevL);
                for (int k = 0; k < 4; ++k) v.ssm2044[static_cast<size_t>(k)] = cleanF(v.ssm2044[static_cast<size_t>(k)]);
                v.laRingDcL   = cleanF(v.laRingDcL); v.laRingDcR = cleanF(v.laRingDcR);
                v.smoothCtrlA = cutTgt; v.smoothCtrlB = resTgt;

                if (anyBypass)
                {
                    std::fill(bypassL, bypassL + activeLen, 0.0f);
                    std::fill(bypassR, bypassR + activeLen, 0.0f);
                }
            }
            // === DEDICATED 1978 KORG MS-20 / MS-20 FS CIRCUIT-FAITHFUL SEMI-MODULAR ENGINE (Model_Viper20!) ===
            // Official 1978 Korg MS-20 Owner's Manual (pp.2-8 & Setting Charts pp.25-36):
            //   1) VCO-1 (Tri / Saw / Variable PW 50%..4% / White Noise, 32'..4') &
            //      VCO-2 (Saw / Square / Narrow Pulse / RING MOD [VCO-1 PW x VCO-2 Sqr], +/-1 Oct Pitch, 16'..2')
            //   2) True Serial Dual Filters: VC HPF FIRST -> VC LPF SECOND (exact Block Diagram p.2!)
            //      - REV 1 (Korg-35, flt_mode=0): 6 dB/oct HPF + 12 dB/oct LPF Sallen-Key w/ anti-parallel silicon diode feedback scream!
            //      - REV 2 (LM13600, flt_mode=1): 12 dB/oct HPF + 12 dB/oct LPF dual-OTA tighter/cleaner resonance & pure sine self-osc!
            //   3) Authentic EG-1 (3-Stage DELAY -> ATTACK -> RELEASE -> VCO Pitch) & EG-2 (5-Stage HOLD-ADSR -> VCA + HPF + LPF!)
            //   4) Continuous Morphing MG (Falling Saw <-> Triangle <-> Rising Saw) + Patchbay S&H (Pink Noise -> S&H -> T.EXT!)
            //   5) External Signal Processor (ESP) Post-VCA Feedback Overdrive (+24dB Preamp + LOW CUT / HIGH CUT Bandpass -> EXT IN!)
            else if (s.synthModel == Model_Viper20)
            {
                const float invSr    = 1.0f / std::max(8000.0f, sr);
                const float inv2SrPi = 3.14159265f / (2.0f * std::max(8000.0f, sr));
                const float maxCutHz = std::min(19600.0f, 0.42f * sr);
                const auto& trig     = FastTrigLUT::get();

                // 1. VCO-1 (32'..4') & VCO-2 (16'..2' + +/-12st Pitch) + Master Tune (+/-2st) + Vintage Drift!
                const float driftAmt = juce::jlimit(0.0f, 1.0f, s.vintageDrift);
                const float dPh      = v.vintageDriftPhase;
                const float dr1      = trig.sin01(dPh) * 2.2f * driftAmt;
                const float dr2      = trig.sin01(dPh + 0.41f - (dPh >= 0.59f ? 1.0f : 0.0f)) * 2.8f * driftAmt;
                const float mTuneSt  = s.oscAFine * 0.02f; // -100..+100 -> +/-2 semitones Master Tune (Manual p.5!)
                const float mgVcoAmt = juce::jlimit(0.0f, 1.0f, std::abs(s.modAmt[1]));
                const float mgPitchSt = (ms20ModBus * mgVcoAmt * (s.subOn ? 14.0f : 5.5f))
                                      + (modWheelSmooth * trig.sin01(modVibPhase) * 0.55f);

                const float f1Base = juce::jlimit(14.0f, 0.43f * sr,
                    baseFreq * mpeBendRatio * std::pow(2.0f, static_cast<float>(s.oscAOct) + (mTuneSt + mgPitchSt + dr1 * 0.01f) / 12.0f));
                const float f2Base = juce::jlimit(14.0f, 0.43f * sr,
                    baseFreq * mpeBendRatio * std::pow(2.0f, static_cast<float>(s.oscBOct) + (static_cast<float>(s.oscBSemi) + mTuneSt + mgPitchSt + (s.oscBFine + dr2) * 0.01f) / 12.0f));

                // 4-Position Stepped Waveforms (Manual p.5!)
                const int w1 = (s.oscAWtPos < 0.25f) ? 0 : ((s.oscAWtPos < 0.55f) ? 1 : ((s.oscAWtPos < 0.83f) ? 2 : 3)); // 0=Tri, 1=Saw, 2=PW, 3=WhiteNoise
                const int w2 = (s.oscBWtPos < 0.25f) ? 0 : ((s.oscBWtPos < 0.55f) ? 1 : ((s.oscBWtPos < 0.83f) ? 2 : 3)); // 0=Saw, 1=Sqr, 2=NarrowPls, 3=RING!
                const float pw1 = juce::jlimit(0.04f, 0.50f, 0.50f - juce::jlimit(0.0f, 1.0f, s.oscAWarpAmt) * 0.46f); // 0=50% Sqr -> 10=4% vanishing pulse!

                // 2. Dual Filter Base Cutoffs, Peaks & Modulation Depths (HPF FIRST -> LPF SECOND!)
                const bool  isRev2   = (s.fltMode == 1); // 0=REV 1 Korg-35 (6dB HPF + 12dB LPF Diode), 1=REV 2 LM13600 (12dB HPF + 12dB LPF OTA)!
                const float hpMgAmt  = juce::jlimit(0.0f, 1.0f, s.fltFat);
                const float hpEg2Amt = juce::jlimit(0.0f, 1.0f, s.fltKeytrack);
                const float lpMgAmt  = juce::jlimit(0.0f, 1.0f, std::abs(s.modAmt[3]));
                const float lpEg2Amt = juce::jlimit(-1.0f, 1.0f, s.modAmt[0]);
                const float eg1PitchAmt = juce::jlimit(-1.0f, 1.0f, s.modAmt[2]);

                // Map HPF cutoff knob (20..20000 APVTS) gently onto authentic MS-20 VC HPF musical range (16 Hz .. 6500 Hz)
                const float hpBaseHz = juce::jlimit(16.0f, 6500.0f, s.flt2Cutoff);
                const float hpTgt    = juce::jlimit(16.0f, std::min(9500.0f, maxCutHz),
                    hpBaseHz * std::pow(2.0f, juce::jlimit(-3.5f, 4.5f, ms20ModBus * hpMgAmt * 3.0f)));
                const float lpTgt    = juce::jlimit(20.0f, maxCutHz,
                    s.fltCutoff * std::pow(2.0f, juce::jlimit(-3.5f, 4.5f, ms20ModBus * lpMgAmt * 3.2f)));
                const float lpResTgt = juce::jlimit(0.0f, 0.96f, s.fltRes);
                const float hpResTgt = juce::jlimit(0.0f, 0.96f, s.flt2Res);

                const float invLen = 1.0f / static_cast<float>(std::max(1, activeLen));
                float lpCur    = (v.smoothCtrlA < 0.0f) ? lpTgt    : v.smoothCtrlA;
                float hpCur    = (v.smoothCtrlB < 0.0f) ? hpTgt    : v.smoothCtrlB;
                float lpResCur = (v.smoothCtrlC < 0.0f) ? lpResTgt : v.smoothCtrlC;
                float hpResCur = (v.smoothCtrlD < 0.0f) ? hpResTgt : v.smoothCtrlD;
                const float dLp    = (lpTgt    - lpCur)    * invLen;
                const float dHp    = (hpTgt    - hpCur)    * invLen;
                const float dLpRes = (lpResTgt - lpResCur) * invLen;
                const float dHpRes = (hpResTgt - hpResCur) * invLen;

                // 3. Mixer Levels, Patchbay Pink Noise -> EXT IN & ESP Overdrive Bandpass Loop!
                const float g1       = s.oscAOn ? juce::jlimit(0.0f, 1.0f, s.oscALevel) : 0.0f;
                const float g2       = s.oscBOn ? juce::jlimit(0.0f, 1.0f, s.oscBLevel) : 0.0f;
                const float gExtNz   = juce::jlimit(0.0f, 1.0f, s.noiseLevel) * 0.62f; // Patchbay Pink Noise -> EXT IN!
                const bool  espOn    = s.subDirect;
                const float sigLvl   = juce::jlimit(0.0f, 1.0f, s.fltDrive);
                const float espLoHz  = 30.0f  * std::pow(92.0f, juce::jlimit(0.0f, 1.0f, s.subLevel));
                const float espHiHz  = 240.0f * std::pow(58.0f, juce::jlimit(0.0f, 1.0f, s.fx.distDrive));
                const float espHpA   = 1.0f - std::exp(-6.2831853f * espLoHz * invSr);
                const float espLpA   = 1.0f - std::exp(-6.2831853f * espHiHz * invSr);
                const float espDcA   = 1.0f - std::exp(-6.2831853f * 26.0f * invSr);

                // EG-1 (3-stage DELAY -> ATTACK -> RELEASE) coefficients
                const bool  gateOn      = v.held || v.sustained || v.clavWasHeld;
                const float eg1AtkSec   = std::max(0.002f, s.envD[1]);
                const float eg1RelSec   = std::max(0.004f, s.envR[1]);
                const float eg1AtkAlpha = 1.0f - std::exp(-4.6f * invSr / eg1AtkSec);
                const float eg1RelMul   = std::exp(-4.6f * invSr / eg1RelSec);

                const float pkA0    = std::exp(-6.2831853f *   95.0f * invSr);
                const float pkA1    = std::exp(-6.2831853f *  680.0f * invSr);
                const float pkA2    = std::exp(-6.2831853f * 3600.0f * invSr);
                const float nzNorm  = std::sqrt(sr * (1.0f / 48000.0f));
                const float dcAlpha = std::exp(-6.2831853f * 16.0f * invSr);
                const float mixPre  = 1.0f + sigLvl * (espOn ? 2.40f : 1.15f);
                const float outCmp  = 1.0f / (1.0f + sigLvl * (espOn ? 0.45f : 0.25f));

                float espPeakAcc = 0.0f;
                struct Ms20Loop
                {
#if defined(_MSC_VER)
                    __declspec(noinline)
#else
                    __attribute__((noinline))
#endif
                    static void run(int activeLen, bool isRev2, bool espOn, bool gateOn,
                                    int w1, int w2, float pw1,
                                    float f1Base, float f2Base, float invSr, float inv2SrPi, float maxCutHz,
                                    float lpCur, float dLp, float hpCur, float dHp,
                                    float lpResCur, float dLpRes, float hpResCur, float dHpRes,
                                    float lpEg2Amt, float hpEg2Amt, float eg1PitchAmt,
                                    float eg1AtkAlpha, float eg1RelMul,
                                    float g1, float g2, float gExtNz, float sigLvl,
                                    float espHpA, float espLpA, float espDcA, float mixPre, float outCmp,
                                    float pkA0, float pkA1, float pkA2, float nzNorm, float dcAlpha,
                                    float& ph1, float& ph2, float& espFbTap,
                                    float& pk0, float& pk1, float& pk2,
                                    float& espHpSt, float& espLpSt, float& espDcSt,
                                    float& prevIn, float& hpS1, float& hpS2, float& lpS1, float& lpS2,
                                    float& dcY, float& dcX, float& eg1DelayRem, float& eg1Val,
                                    float& espPeakAcc, uint32_t& rng,
                                    const float* env0Buf, float* toFltL, float* toFltR) noexcept
                    {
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
                        for (int i = 0; i < activeLen; ++i)
                        {
                            lpCur    += dLp;
                            hpCur    += dHp;
                            lpResCur += dLpRes;
                            hpResCur += dHpRes;

                            // 1. EG-1 (3-Stage DELAY -> ATTACK -> RELEASE, Manual p.6!)
                            if (gateOn)
                            {
                                if (eg1DelayRem > 0.0f)
                                    eg1DelayRem = std::max(0.0f, eg1DelayRem - invSr);
                                else
                                    eg1Val += eg1AtkAlpha * (1.0f - eg1Val);
                            }
                            else
                            {
                                eg1Val *= eg1RelMul;
                            }
                            const float eg1Ratio = (std::abs(eg1PitchAmt) > 0.002f && eg1Val > 1e-5f)
                                ? std::pow(2.0f, juce::jlimit(-3.0f, 3.0f, eg1Val * eg1PitchAmt * 2.6f)) : 1.0f;

                            // 2. Patchbay White & Pink Noise Generator!
                            rng = rng * 1664525u + 1013904223u;
                            const float wRnd = (static_cast<float>(rng >> 8) * (1.0f / 8388608.0f)) - 1.0f;
                            const float wn   = wRnd * nzNorm;
                            pk0 = pkA0 * pk0 + (1.0f - pkA0) * wn * 0.95f;
                            pk1 = pkA1 * pk1 + (1.0f - pkA1) * wn * 0.58f;
                            pk2 = pkA2 * pk2 + (1.0f - pkA2) * wn * 0.34f;
                            const float pinkS = pk0 + pk1 + pk2 + wn * 0.10f;

                            // 3. VCO-1 & VCO-2 (incl. Authentic MS-20 Variable-PW Ring Modulator on VCO-2 pos 4!)
                            const float dP1 = juce::jlimit(1e-5f, 0.44f, f1Base * eg1Ratio * invSr);
                            const float dP2 = juce::jlimit(1e-5f, 0.44f, f2Base * eg1Ratio * invSr);

                            // VCO-1 Variable PW wave (always computed for w1==2 OR VCO-2 Ring Mod!)
                            float o1Pw = 0.0f;
                            if (w1 == 2 || w2 == 3)
                            {
                                float q = (ph1 < pw1 ? 1.0f : -1.0f) + polyBlep(ph1, dP1);
                                float p2 = ph1 - pw1; if (p2 < 0.0f) p2 += 1.0f;
                                o1Pw = (q - polyBlep(p2, dP1) - (2.0f * pw1 - 1.0f)) * 0.86f;
                            }
                            float o1 = 0.0f;
                            if (w1 == 0)      o1 = (ph1 < 0.25f) ? (4.0f * ph1) : ((ph1 < 0.75f) ? (2.0f - 4.0f * ph1) : (4.0f * ph1 - 4.0f));
                            else if (w1 == 1) o1 = (2.0f * ph1 - 1.0f - polyBlep(ph1, dP1)) * 0.90f;
                            else if (w1 == 2) o1 = o1Pw;
                            else              o1 = wn * 0.56f; // Manual p.5: White Noise directly on VCO-1 pos 4!

                            float o2 = 0.0f;
                            if (w2 == 0)
                                o2 = (2.0f * ph2 - 1.0f - polyBlep(ph2, dP2)) * 0.90f;
                            else if (w2 == 1)
                            {
                                float q = (ph2 < 0.5f ? 1.0f : -1.0f) + polyBlep(ph2, dP2);
                                float p2 = ph2 >= 0.5f ? ph2 - 0.5f : ph2 + 0.5f;
                                o2 = (q - polyBlep(p2, dP2)) * 0.85f;
                            }
                            else if (w2 == 2)
                            {
                                constexpr float npw = 0.16f;
                                float q = (ph2 < npw ? 1.0f : -1.0f) + polyBlep(ph2, dP2);
                                float p2 = ph2 - npw; if (p2 < 0.0f) p2 += 1.0f;
                                o2 = (q - polyBlep(p2, dP2) - (2.0f * npw - 1.0f)) * 0.88f;
                            }
                            else
                            {
                                // Manual p.5: MS-20 RING MODULATOR (VCO-1 PW x VCO-2 Square — affected by Scale, Pitch & PW!)
                                float q2 = (ph2 < 0.5f ? 1.0f : -1.0f) + polyBlep(ph2, dP2);
                                float p2 = ph2 >= 0.5f ? ph2 - 0.5f : ph2 + 0.5f;
                                const float o2Sqr = (q2 - polyBlep(p2, dP2)) * 0.92f;
                                o2 = o1Pw * o2Sqr * 1.18f;
                            }

                            // 4. VCO Mixer + Patchbay Pink Noise -> EXT IN + ESP Overdrive Bandpass Feedback Loop!
                            float espSig = 0.0f;
                            if (espOn)
                            {
                                espDcSt += espDcA * (espFbTap - espDcSt);
                                const float acFb   = espFbTap - espDcSt;
                                // ESP +24 dB Asymmetric Preamp Overdrive (SIG LVL)
                                const float espDrv = 1.6f + sigLvl * 6.8f;
                                const float espSat = fastTanh(acFb * espDrv + 0.18f * sigLvl) - fastTanh(0.18f * sigLvl);
                                // ESP Variable Bandpass Filter (LOW CUT HPF -> HIGH CUT LPF)
                                espHpSt += espHpA * (espSat - espHpSt);
                                const float espHpOut = espSat - espHpSt;
                                espLpSt += espLpA * (espHpOut - espLpSt);
                                espSig = espLpSt * (0.25f + 0.65f * sigLvl);
                                espPeakAcc = std::max(espPeakAcc, std::abs(espSat));
                            }
                            const float rawMix = (o1 * g1 + o2 * g2) * 0.48f + pinkS * gExtNz + espSig;
                            const float mixSat = (fastTanh(rawMix * mixPre + 0.035f) - 0.035f);
                            const float selfSeed = (hpResCur > 0.74f || lpResCur > 0.74f) ? (wRnd * 0.0024f) : 0.0f;
                            const float fltIn = mixSat + selfSeed;

                            // 5. SERIAL 2x-OVERSAMPLED ZDF SALLEN-KEY VC HPF (FIRST!) -> VC LPF (SECOND!)
                            // Manual p.6: EG-2 modulates BOTH HPF & LPF cutoffs simultaneously!
                            const float eg2 = env0Buf[i];
                            const float instHp = juce::jlimit(16.0f, std::min(9500.0f, maxCutHz),
                                (hpEg2Amt > 0.002f) ? (hpCur * std::pow(2.0f, juce::jlimit(-3.0f, 5.2f, eg2 * hpEg2Amt * 4.2f))) : hpCur);
                            const float instLp = juce::jlimit(20.0f, maxCutHz,
                                (std::abs(lpEg2Amt) > 0.002f) ? (lpCur * std::pow(2.0f, juce::jlimit(-4.0f, 5.8f, eg2 * lpEg2Amt * 5.0f))) : lpCur);

                            const float gH = std::tan(instHp * inv2SrPi);
                            const float GH = gH / (1.0f + gH);
                            const float oH = 1.0f / (1.0f + gH);
                            const float hpResCurve = isRev2
                                ? (hpResCur * (0.46f + 0.54f * hpResCur))
                                : (hpResCur * (0.64f + 0.36f * hpResCur));
                            const float kH    = hpResCurve * (isRev2 ? 2.34f : 2.54f); // Rev 1 Korg-35 bites earlier & harder!
                            const float kHLin = std::min(kH, 1.94f);
                            const float denH  = 1.0f / (1.0f - kHLin * GH * oH);
                            const bool  hpOpen = (instHp <= 22.0f && hpResCur <= 0.02f);

                            const float gL = std::tan(instLp * inv2SrPi);
                            const float GL = gL / (1.0f + gL);
                            const float lpResCurve = isRev2
                                ? (lpResCur * (0.40f + 0.60f * lpResCur))
                                : (lpResCur * (0.72f + 0.28f * lpResCur));
                            const float kLEff = lpResCurve * (isRev2 ? 2.34f : 2.66f); // Rev 1 Korg-35 screams fiercely right past PEAK 5!
                            const float kLLin = std::min(kLEff, 1.94f);
                            const float denL  = 1.0f / (1.0f - kLLin * GL * (1.0f - GL));

                            const float xOs[2] = { 0.5f * (prevIn + fltIn), fltIn };
                            prevIn = fltIn;
                            float yOut = 0.0f;

                            for (int os = 0; os < 2; ++os)
                            {
                                // --- STAGE A: VC HPF (Rev 1 Korg-35 6dB Diode Sallen-Key vs Rev 2 LM13600 12dB OTA!) ---
                                float afterHp = xOs[os];
                                if (!hpOpen)
                                {
                                    const float hp1Est = ((xOs[os] - hpS1) * oH + kHLin * oH * hpS2) * denH;
                                    const float hp2Est = (hp1Est - hpS2) * oH;
                                    const float bpHEst = hp1Est - hp2Est;
                                    // Anti-parallel silicon diode clipper (Rev 1 Korg-35) vs clean symmetric OTA (Rev 2 LM13600)!
                                    const float fbH = isRev2
                                        ? (fastTanh(bpHEst * 0.92f) * (1.0f / 0.92f))
                                        : ((fastTanh(bpHEst * 1.65f + 0.11f) - 0.1095f) * (1.0f / 1.65f));
                                    const float uH  = xOs[os] + kH * fbH;
                                    const float h1  = (uH - hpS1) * oH;
                                    const float lpH1 = uH - h1;
                                    hpS1 = juce::jlimit(-3.2f, 3.2f, lpH1 + (uH - hpS1) * GH);
                                    const float h2  = (h1 - hpS2) * oH;
                                    const float lpH2 = h1 - h2;
                                    hpS2 = juce::jlimit(-3.2f, 3.2f, lpH2 + (h1 - hpS2) * GH);
                                    // Rev 1 Korg-35 uses classic 6 dB/oct HPF slope w/ huge diode peak; Rev 2 uses steep 12 dB/oct!
                                    afterHp = isRev2 ? h2 : h1;
                                }
                                else
                                {
                                    hpS1 *= 0.995f;
                                    hpS2 *= 0.995f;
                                }

                                // --- STAGE B: VC LPF (Rev 1 Korg-35 12dB Diode Sallen-Key vs Rev 2 LM13600 12dB OTA!) ---
                                // Authentic 1978 Rev 1 Korg-35 input transistor asymmetry & hot silicon-diode feedback scream
                                // vs 1981 Rev 2 LM13600 clean linear OTA!
                                const float lpfIn = isRev2
                                    ? afterHp
                                    : ((fastTanh(afterHp * 1.90f + 0.14f) - 0.1391f) * (1.0f / 1.48f));
                                const float y1Est = (GL * lpfIn + lpS1 - kLLin * GL * lpS2) * denL;
                                const float y2Est = GL * y1Est + lpS2;
                                const float bpLEst = y1Est - y2Est;
                                const float fbL = isRev2
                                    ? (fastTanh(bpLEst * 0.85f) * (1.0f / 0.85f))
                                    : ((fastTanh(bpLEst * 1.55f + 0.14f) - 0.1391f) * (1.0f / 1.52f));
                                const float uL = lpfIn + kLEff * fbL;
                                const float v1 = (uL - lpS1) * GL; const float y1 = v1 + lpS1; lpS1 = juce::jlimit(-3.2f, 3.2f, y1 + v1);
                                const float v2 = (y1 - lpS2) * GL; const float y2 = v2 + lpS2; lpS2 = juce::jlimit(-3.2f, 3.2f, y2 + v2);
                                // Authentic Korg-35 asymmetric diode/transistor output bite on Rev 1 vs clean Rev 2 OTA!
                                const float yStage = isRev2 ? y2 : ((fastTanh(y2 * 1.58f + 0.10f) - 0.0997f) * 0.84f);
                                yOut += 0.5f * yStage;
                            }

                            const float outS = fastTanh(yOut * outCmp * 1.14f);
                            espFbTap = outS * eg2; // Post-VCA feedback tap naturally decays cleanly with VCA!

                            dcY = outS - dcX + dcAlpha * dcY; dcX = outS;
                            toFltL[i] = dcY;
                            toFltR[i] = dcY;

                            ph1 += dP1; if (ph1 >= 1.0f) ph1 -= std::floor(ph1);
                            ph2 += dP2; if (ph2 >= 1.0f) ph2 -= std::floor(ph2);
                        }
                    }
                };
                Ms20Loop::run(activeLen, isRev2, espOn, gateOn, w1, w2, pw1,
                              f1Base, f2Base, invSr, inv2SrPi, maxCutHz,
                              lpCur, dLp, hpCur, dHp, lpResCur, dLpRes, hpResCur, dHpRes,
                              lpEg2Amt, hpEg2Amt, eg1PitchAmt, eg1AtkAlpha, eg1RelMul,
                              g1, g2, gExtNz, sigLvl, espHpA, espLpA, espDcA, mixPre, outCmp,
                              pkA0, pkA1, pkA2, nzNorm, dcAlpha,
                              v.dx7Phase[0], v.dx7Phase[1], v.dx7Fb1,
                              v.dx7Fb2, v.vlApPrev, v.vlApState,
                              v.vlAirLpHi, v.vlStepPhase, v.laRingPrevR,
                              v.laRingPrevL, v.ssm2044[0], v.ssm2044[1], v.ssm2044[2], v.ssm2044[3],
                              v.laRingDcL, v.laRingDcR, v.clavContactDur, v.clavContactAmp,
                              espPeakAcc, v.rngState, env0Buf, toFltL, toFltR);

                auto cleanF = [](float x) noexcept { return (x > -1e3f && x < 1e3f) ? x : 0.0f; };
                v.dx7Fb1      = cleanF(v.dx7Fb1); v.dx7Fb2 = cleanF(v.dx7Fb2);
                v.vlApPrev    = cleanF(v.vlApPrev); v.vlApState = cleanF(v.vlApState);
                v.vlAirLpHi   = cleanF(v.vlAirLpHi); v.vlStepPhase = cleanF(v.vlStepPhase);
                v.laRingPrevL = cleanF(v.laRingPrevL); v.laRingPrevR = cleanF(v.laRingPrevR);
                for (int k = 0; k < 4; ++k) v.ssm2044[static_cast<size_t>(k)] = cleanF(v.ssm2044[static_cast<size_t>(k)]);
                v.laRingDcL   = cleanF(v.laRingDcL); v.laRingDcR = cleanF(v.laRingDcR);
                v.smoothCtrlA = lpTgt; v.smoothCtrlB = hpTgt;
                v.smoothCtrlC = lpResTgt; v.smoothCtrlD = hpResTgt;
                ms20EspPeak.store(espPeakAcc, std::memory_order_relaxed);

                if (anyBypass)
                {
                    std::fill(bypassL, bypassL + activeLen, 0.0f);
                    std::fill(bypassR, bypassR + activeLen, 0.0f);
                }
            }
            // === DEDICATED 1982 ROLAND TB-303 BASS LINE / ACB CIRCUIT ENGINE (Model_Acidline303!) ===
            // Official Roland TB-303 Software Bass Line Owner's Manual & Tim Stinchcombe Circuit Analysis:
            //   1) Discrete Sawtooth & Q26 Transistor-Shaped Hollow ~46.5% Square Waveshaper (WAVEFORM switch!)
            //   2) Exact 2x-OS ZDF 4-Pole Passive Bidirectional Diode Ladder (C/2, C, C, C -> 18 dB/oct transition slope!)
            //      with Stinchcombe ~18 Hz feedback AC-coupling cap (rubbery sub-bass thump & screaming squelch!)
            //   3) Authentic C13 Accent ("Wow") Capacitor Circuit: accented notes FORCE fast ~160ms filter decay,
            //      stack C13 voltage on rapid consecutive accents, and bloom both VCF Cutoff & VCA Gain!
            //   4) Constant-Time ~60ms RC Slide Circuit on overlapping Legato notes + Roland Secret Panel VCF TRIM & CONDITION!
            //   5) Built-In Acid Overdrive (Boss DS-1 / ProCo RAT diode clip w/ Drive Depth & Tone!)
            else if (s.synthModel == Model_Acidline303)
            {
                const float invSr    = 1.0f / std::max(8000.0f, sr);
                const float inv2SrPi = 3.14159265f / (2.0f * std::max(8000.0f, sr));
                const float maxCutHz = std::min(18800.0f, 0.42f * sr);
                const auto& trig     = FastTrigLUT::get();

                // 1. Pitch + 60ms Constant-Time RC Slide + TUNING (+/-1 st) + CONDITION (vintage drift/octave spread!)
                // Extract exact Channel-1 Pitch Wheel ratio from baseFreq / v.currentFreq so BOTH Ch-1 PB and MPE bend instantaneously!
                const float ch1PbRatio = (v.currentFreq > 1.0f) ? (baseFreq / v.currentFreq) : 1.0f;
                const float condAmt  = juce::jlimit(0.0f, 1.0f, s.vintageDrift);
                const float condTune = (trig.sin01(v.vintageDriftPhase) * 3.5f + ((static_cast<float>(v.midiNote) - 48.0f) * 0.45f)) * condAmt;
                const float pitchMul = ch1PbRatio * mpeBendRatio * std::pow(2.0f, static_cast<float>(s.oscAOct) + (s.oscAFine + condTune) * (0.01f / 12.0f));
                const float tgtNoteHz = v.targetFreq;
                if (v.clavContactSec <= 1.0f) v.clavContactSec = tgtNoteHz;
                // Default glide_time = 0.14 -> exact 60ms TB-303 constant-time RC slide!
                const float slideTau   = 0.010f + juce::jlimit(0.0f, 1.0f, s.glideTime) * 0.36f;
                const float slideAlpha = (s.glideTime > 0.002f) ? (1.0f - std::exp(-invSr / slideTau)) : 1.0f;

                // 2. Waveform (Sawtooth vs Q26 Transistor-Shaped Hollow Square!)
                const bool  isSqr   = (s.oscAWtPos >= 0.72f);
                const float sqrDuty = juce::jlimit(0.41f, 0.49f, 0.472f - (static_cast<float>(v.midiNote) - 36.0f) * 0.0012f);

                // 3. VCF Cutoff, VCF TRIM (+/-1.5 oct!), Resonance, ENV MOD (w/ authentic Roland negative pedestal!), DECAY & ACCENT!
                const float vcfTrimOct = (juce::jlimit(0.0f, 1.0f, s.fltFat) - 0.50f) * 3.0f; // Center 0.5 = neutral 0 oct!
                const float envModAmt  = juce::jlimit(0.0f, 1.0f, std::abs(s.modAmt[0]));
                const float accAmt     = juce::jlimit(0.0f, 1.0f, std::abs(s.modAmt[1]));
                const bool  isAccented = (v.clavContactAmp >= 0.5f) || s.subDirect;
                // Authentic TB-303 ENV MOD negative pedestal (raising ENV MOD deepens base cutoff for tighter plucks!)
                const float pedestalMul = std::pow(2.0f, -envModAmt * 0.65f + vcfTrimOct - condAmt * 0.15f);
                const float cutTgt      = juce::jlimit(28.0f, maxCutHz, s.fltCutoff * pedestalMul);
                const float resTgt      = juce::jlimit(0.0f, 0.94f, s.fltRes);

                const float invLen = 1.0f / static_cast<float>(std::max(1, activeLen));
                float cutCur = (v.smoothCtrlA < 0.0f) ? cutTgt : v.smoothCtrlA;
                float resCur = (v.smoothCtrlB < 0.0f) ? resTgt : v.smoothCtrlB;
                const float dCut = (cutTgt - cutCur) * invLen;
                const float dRes = (resTgt - resCur) * invLen;

                // Filter Envelope Decay: Accented notes FORCE fast fixed ~160ms decay (hardware TB-303 quirk!), non-accented follow DECAY knob!
                const float decSec    = isAccented ? 0.155f : juce::jlimit(0.075f, 2.40f, s.envD[1]);
                const float fltEnvMul = std::exp(-4.2f * invSr / decSec);
                // C13 Accent ("Wow") Capacitor on TB-303 mainboard: fast ~36ms attack bloom + 260ms slow discharge so rapid 16th accents stack!
                const float c13ChgA   = 1.0f - std::exp(-invSr / 0.036f);
                const float c13DisMul = std::exp(-invSr / 0.260f);

                // AC-coupling & Stinchcombe feedback HPF coefficients
                const float inHpA   = 1.0f - std::exp(-6.2831853f * (16.0f + condAmt * 18.0f) * invSr);
                const float fbHpA   = 1.0f - std::exp(-6.2831853f * 45.0f / (2.0f * std::max(8000.0f, sr)));
                const float dcAlpha = std::exp(-6.2831853f * 16.0f * invSr);

                // Built-in Roland Acid Overdrive (Boss DS-1 / ProCo RAT pre-emphasized asymmetric diode clipper!)
                const bool  odOn     = s.fx.distOn;
                const float odDepth  = juce::jlimit(0.0f, 1.0f, s.fx.distDrive);
                const float odPreHpA = 1.0f - std::exp(-6.2831853f * (320.0f + s.fltDrive * 680.0f) * invSr);
                const float preDrive = 1.0f + juce::jlimit(0.0f, 1.0f, s.fltDrive) * 1.45f;

                struct Tb303Loop
                {
#if defined(_MSC_VER)
                    __declspec(noinline)
#else
                    __attribute__((noinline))
#endif
                    static void run(int activeLen, bool isSqr, bool isAccented, bool odOn,
                                    float tgtNoteHz, float pitchMul, float slideAlpha, float sqrDuty,
                                    float invSr, float inv2SrPi, float maxCutHz,
                                    float cutCur, float dCut, float resCur, float dRes,
                                    float envModAmt, float accAmt, float fltEnvMul,
                                    float c13ChgA, float c13DisMul,
                                    float inHpA, float fbHpA, float dcAlpha,
                                    float preDrive, float odDepth, float odPreHpA,
                                    float& ph, float& slideFreqHz, float& accCap, float& fltEnv,
                                    float& inHpSt, float& fbHpSt, float& distLpSt, float& prevIn,
                                    float& s0, float& s1, float& s2, float& s3,
                                    float& dcY, float& dcX,
                                    float* toFltL, float* toFltR) noexcept
                    {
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
                        for (int i = 0; i < activeLen; ++i)
                        {
                            cutCur += dCut;
                            resCur += dRes;

                            // 1. Constant-Time 60ms RC Slide Pitch CV + Instant Pitch Wheel Bend!
                            slideFreqHz += slideAlpha * (tgtNoteHz - slideFreqHz);
                            const float dPh = juce::jlimit(1e-5f, 0.44f, slideFreqHz * pitchMul * invSr);

                            // 2. TB-303 Discrete Sawtooth & Q26 Transistor-Shaped Hollow Square!
                            float oscS = 0.0f;
                            if (!isSqr)
                            {
                                const float saw = 2.0f * ph - 1.0f - polyBlep(ph, dPh);
                                // Subtle analog capacitor-bowed sawtooth warmth
                                oscS = (saw + 0.07f * saw * saw - 0.023f) * 0.88f;
                            }
                            else
                            {
                                // Q26 NPN transistor-shaped hollow ~46.5% pulse with asymmetric diode tilt!
                                float q = (ph < sqrDuty ? 1.0f : -1.0f) + polyBlep(ph, dPh);
                                float p2 = ph - sqrDuty; if (p2 < 0.0f) p2 += 1.0f;
                                q -= polyBlep(p2, dPh);
                                q -= (2.0f * sqrDuty - 1.0f);
                                // Characteristic hollow woody TB-303 square edge asymmetry
                                oscS = (fastTanh(q * 1.32f + 0.14f) - 0.139f) * 0.78f;
                            }
                            ph += dPh; if (ph >= 1.0f) ph -= std::floor(ph);

                            // VCO input AC coupling cap
                            inHpSt += inHpA * (oscS - inHpSt);
                            const float oscAc = (oscS - inHpSt) * preDrive;

                            // 3. TB-303 Exponential Filter Envelope & C13 Accent ("Wow") Capacitor!
                            fltEnv *= fltEnvMul;
                            if (isAccented && fltEnv > 0.22f)
                                accCap = std::min(1.55f, accCap + c13ChgA * (1.75f - accCap)); // Charges fast & stacks across rapid accented steps!
                            else
                                accCap *= c13DisMul;

                            // 4. 2x-OVERSAMPLED EXACT ZDF 4-POLE PASSIVE BIDIRECTIONAL DIODE LADDER (C/2, C, C, C -> 18 dB/oct!)
                            const float envOct = fltEnv * (0.25f + envModAmt * 4.75f)
                                               + accCap * accAmt * (2.85f + 1.45f * resCur); // Iconic Accent "WOW!" sweep!
                            const float instCut = juce::jlimit(24.0f, maxCutHz, cutCur * std::pow(2.0f, juce::jlimit(-2.0f, 6.2f, envOct)));
                            const float g = std::min(1.65f, std::tan(instCut * inv2SrPi));

                            // Exact algebraic backward coupling gains (Stage 1 = C/2 -> 2*g; Stages 2,3,4 = C -> g; unity DC = 1.000!)
                            const float inv1pG = 1.0f / (1.0f + g);
                            const float G4 = g * inv1pG;
                            const float d3 = 1.0f / (1.0f + 1.5f * g - 0.5f * g * G4);
                            const float G3 = g * d3;
                            const float d2 = 1.0f / (1.0f + 1.5f * g - 0.5f * g * G3);
                            const float G2 = g * d2;
                            const float d1 = 1.0f / (1.0f + 3.0f * g - g * G2);
                            const float G1 = 2.0f * g * d1;
                            const float gamma = G1 * G2 * G3 * G4;

                            // Passive diode ladder requires k up to ~16.2 for screaming 303 acid squelch (non-self-oscillating stock limit!)
                            const float resSq = resCur * (0.38f + 0.62f * resCur);
                            const float k303  = resSq * (15.6f + accCap * accAmt * 1.45f);
                            const float bassComp = 1.0f + k303 * 0.45f; // Authentic TB-303 passband restoration so fundamental punches cleanly!

                            const float xOs[2] = { 0.5f * (prevIn + oscAc), oscAc };
                            prevIn = oscAc;
                            float y = 0.0f;
                            for (int os = 0; os < 2; ++os)
                            {
                                const float S4 = s3 * inv1pG;
                                const float S3 = (s2 + 0.5f * g * S4) * d3;
                                const float S2 = (s1 + 0.5f * g * S3) * d2;
                                const float S1 = (s0 + g * S2) * d1;
                                const float sTot = G4 * (G3 * (G2 * S1 + S2) + S3) + S4;

                                // Stinchcombe feedback AC-coupling cap creates iconic rubbery sub-bass thump & prevents DC latch!
                                fbHpSt += fbHpA * (sTot - fbHpSt);
                                const float fbSig = sTot - fbHpSt;
                                const float uLin  = (xOs[os] * bassComp - k303 * fbSig) / (1.0f + k303 * gamma);
                                // Asymmetric diode pair saturation at ladder entry
                                const float uSat  = (fastTanh(uLin * 1.30f + 0.06f) - 0.0599f) * (1.0f / 1.24f);

                                const float y1 = G1 * uSat + S1;
                                const float y2 = G2 * y1   + S2;
                                const float y3 = G3 * y2   + S3;
                                const float y4 = G4 * y3   + S4;

                                // Exact trapezoidal integrator state updates (bounded strictly passive!)
                                s0 = juce::jlimit(-3.2f, 3.2f, 2.0f * y1 - s0);
                                s1 = juce::jlimit(-3.2f, 3.2f, 2.0f * y2 - s1);
                                s2 = juce::jlimit(-3.2f, 3.2f, 2.0f * y3 - s2);
                                s3 = juce::jlimit(-3.2f, 3.2f, 2.0f * y4 - s3);
                                y += 0.5f * y4;
                            }

                            // 5. Accent VCA Punch + Optional Built-In Boss DS-1 / ProCo RAT Acid Overdrive!
                            const float accPunch = 1.0f + accCap * accAmt * 0.65f;
                            float outS = y * accPunch * 0.96f;
                            if (odOn)
                            {
                                // Boss DS-1 / RAT style pre-emphasis HPF pushes sharp resonant harmonics into asymmetric hard diode clip!
                                distLpSt += odPreHpA * (outS - distLpSt);
                                const float brightPre = outS * 0.45f + (outS - distLpSt) * (2.2f + odDepth * 4.5f);
                                const float driven    = brightPre * (2.2f + odDepth * 9.5f);
                                const float hardDiode = driven / (1.0f + std::abs(driven));
                                const float asymGrit  = fastTanh(driven * 0.85f + 0.28f * odDepth) - fastTanh(0.28f * odDepth);
                                outS = (0.58f * hardDiode + 0.42f * asymGrit) * 0.92f;
                            }
                            else
                            {
                                outS = fastTanh(outS);
                            }

                            dcY = outS - dcX + dcAlpha * dcY; dcX = outS;
                            toFltL[i] = dcY;
                            toFltR[i] = dcY;
                        }
                    }
                };
                Tb303Loop::run(activeLen, isSqr, isAccented, odOn,
                               tgtNoteHz, pitchMul, slideAlpha, sqrDuty,
                               invSr, inv2SrPi, maxCutHz,
                               cutCur, dCut, resCur, dRes,
                               envModAmt, accAmt, fltEnvMul,
                               c13ChgA, c13DisMul,
                               inHpA, fbHpA, dcAlpha,
                               preDrive, odDepth, odPreHpA,
                               v.dx7Phase[0], v.clavContactSec, tb303AccCap, v.dx7Fb2,
                               v.vlApState, v.vlAirLpHi, v.vlStepPhase, v.laRingPrevL,
                               v.ssm2044[0], v.ssm2044[1], v.ssm2044[2], v.ssm2044[3],
                               v.laRingDcL, v.laRingDcR, toFltL, toFltR);

                auto cleanF = [](float x) noexcept { return (x > -1e3f && x < 1e3f) ? x : 0.0f; };
                tb303AccCap   = juce::jlimit(0.0f, 1.55f, cleanF(tb303AccCap));
                v.dx7Fb2      = juce::jlimit(0.0f, 1.5f, cleanF(v.dx7Fb2));
                v.vlApState   = cleanF(v.vlApState);
                v.vlAirLpHi   = cleanF(v.vlAirLpHi);
                v.vlStepPhase = cleanF(v.vlStepPhase);
                v.laRingPrevL = cleanF(v.laRingPrevL);
                for (int k = 0; k < 4; ++k) v.ssm2044[static_cast<size_t>(k)] = cleanF(v.ssm2044[static_cast<size_t>(k)]);
                v.laRingDcL   = cleanF(v.laRingDcL); v.laRingDcR = cleanF(v.laRingDcR);
                v.smoothCtrlA = cutTgt; v.smoothCtrlB = resTgt;

                if (anyBypass)
                {
                    std::fill(bypassL, bypassL + activeLen, 0.0f);
                    std::fill(bypassR, bypassR + activeLen, 0.0f);
                }
            }
            // === DEDICATED 1982 ROLAND SH-101 / ACB MONOSYNTH ENGINE (Model_Pulse101!) ===
            // Official Roland SH-101 Software Synthesizer Owner's Manual (PG-SH101 p.4):
            //   1) Single CEM3340 VCO (64'..2') with simultaneous additive SOURCE MIXER:
            //      - PULSE (Variable PW 50%..4% w/ 3-Way PW MOD: MAN / LFO / ENV!)
            //      - SAW (Rich CEM3340 Sawtooth)
            //      - SUB OSC (Phase-Locked CMOS Flip-Flop Divider: -1 Oct Square / -2 Oct Square / -2 Oct 25% Narrow Pulse!)
            //      - NOISE (Crisp Analog White Noise)
            //   2) Authentic 2x-OS Roland IR3109 24 dB/oct 4-Pole OTA Lowpass Filter:
            //      - Bipolar ENV (-100%..+100%), LFO MOD, 1 V/oct KYBD tracking (0..100%)
            //      - Pure, clean, singing 1 V/oct sine-wave self-oscillation above RES 0.78!
            //   3) VCA MODE (ENV vs GATE) + ENV TRIG (GATE+TRIG / LFO auto-retrigger / GATE)
            //   4) Roland SH-101 Software VCA TONE tilt EQ & CRUSHER bit/sample-rate distortion!
            else if (s.synthModel == Model_Pulse101)
            {
                const float invSr    = 1.0f / std::max(8000.0f, sr);
                const float inv2SrPi = 3.14159265f / (2.0f * std::max(8000.0f, sr));
                const float maxCutHz = std::min(19600.0f, 0.42f * sr);
                const auto& trig     = FastTrigLUT::get();

                // 1. CEM3340 VCO Frequency (64'..2' Range + +/-50c Tune + LFO Pitch MOD + ModWheel Vibrato!)
                const float driftAmt  = juce::jlimit(0.0f, 1.0f, s.vintageDrift);
                const float drCents   = trig.sin01(v.vintageDriftPhase) * 2.4f * driftAmt;
                const float vcoModAmt = juce::jlimit(0.0f, 1.0f, std::abs(s.modAmt[1]));
                const float lfoPitchSt = sh101LfoVal * vcoModAmt * 6.0f + modWheelSmooth * trig.sin01(modVibPhase) * 0.55f;
                const float tuneSt    = s.oscAFine * 0.005f; // -100..+100 -> +/-50 cents (Manual p.4!)
                const float fVco      = juce::jlimit(12.0f, 0.43f * sr,
                    baseFreq * mpeBendRatio * std::pow(2.0f, static_cast<float>(s.oscAOct) + (tuneSt + lfoPitchSt + drCents * 0.01f) / 12.0f));

                // 2. Authentic Additive Source Mixer (4 Independent Simultaneous Levels!)
                const float gPulse = s.oscAOn ? juce::jlimit(0.0f, 1.0f, s.oscABlend)  : 0.0f;
                const float gSaw   = s.oscAOn ? juce::jlimit(0.0f, 1.0f, s.oscALevel)  : 0.0f;
                const float gSub   = s.subOn  ? juce::jlimit(0.0f, 1.0f, s.subLevel)   : 0.0f;
                const float gNoise = juce::jlimit(0.0f, 1.0f, s.noiseLevel) * 0.46f;
                const int   subType = juce::jlimit(0, 2, s.subShape); // 0=-1 Oct Sqr, 1=-2 Oct Sqr, 2=-2 Oct 25% Narrow Pulse!

                // 3-Way PW MOD Source (0=MAN, 1=LFO, 2=ENV)
                const float shEnv = s.subDirect ? juce::jlimit(0.0f, 1.0f, envVal[1]) : env0Buf[activeLen - 1];
                const float pwCtrl = juce::jlimit(0.0f, 1.0f, s.oscAWarpAmt);
                float effPw = 0.50f;
                if (s.oscAWarpMode == 0)      effPw = 0.50f - pwCtrl * 0.45f; // MAN: 50%..5%
                else if (s.oscAWarpMode == 1) effPw = 0.50f - (0.5f + 0.5f * sh101LfoVal) * pwCtrl * 0.44f; // LFO PWM!
                else                          effPw = 0.50f - shEnv * pwCtrl * 0.44f; // ENV PWM!
                effPw = juce::jlimit(0.05f, 0.50f, effPw);

                // 3. Roland IR3109 24 dB/oct 4-Pole OTA Filter Cutoff (Bipolar ENV + LFO MOD + 1 V/oct KYBD!)
                const float octFromC4 = (static_cast<float>(v.midiNote) - 60.0f) * (1.0f / 12.0f);
                const float ktMul     = std::pow(2.0f, octFromC4 * juce::jlimit(0.0f, 1.0f, s.fltKeytrack));
                const float envFltOct = juce::jlimit(-1.0f, 1.0f, s.modAmt[0]) * shEnv * 5.4f; // Bipolar -100..+100%!
                const float modFltOct = sh101LfoVal * juce::jlimit(0.0f, 1.0f, std::abs(s.modAmt[2])) * 3.2f;
                const float cutTgt    = juce::jlimit(18.0f, maxCutHz, s.fltCutoff * ktMul * std::pow(2.0f, juce::jlimit(-4.5f, 6.0f, envFltOct + modFltOct)));
                const float resTgt    = juce::jlimit(0.0f, 0.96f, s.fltRes);

                const float invLen = 1.0f / static_cast<float>(std::max(1, activeLen));
                float cutCur = (v.smoothCtrlA < 0.0f) ? cutTgt : v.smoothCtrlA;
                float resCur = (v.smoothCtrlB < 0.0f) ? resTgt : v.smoothCtrlB;
                const float dCut = (cutTgt - cutCur) * invLen;
                const float dRes = (resTgt - resCur) * invLen;

                // 4. Roland SH-101 Software VCA TONE Tilt EQ & CRUSHER Bit/Sample Crusher (Manual p.4!)
                const float toneTilt = (juce::jlimit(0.0f, 1.0f, s.fltDrive) - 0.50f) * 2.0f; // -1 dark .. 0 flat .. +1 bright!
                const float crushAmt = juce::jlimit(0.0f, 1.0f, s.fltFat);
                const float toneLpA  = 1.0f - std::exp(-6.2831853f * 1400.0f * invSr);
                const float cHpA     = 1.0f - std::exp(-6.2831853f * 16.0f / (2.0f * std::max(8000.0f, sr)));
                const float nzNorm   = std::sqrt(sr * (1.0f / 48000.0f));
                const float dcAlpha  = std::exp(-6.2831853f * 16.0f * invSr);

                struct Sh101Loop
                {
#if defined(_MSC_VER)
                    __declspec(noinline)
#else
                    __attribute__((noinline))
#endif
                    static void run(int activeLen, int subType,
                                    float fVco, float effPw, float invSr, float inv2SrPi, float maxCutHz,
                                    float cutCur, float dCut, float resCur, float dRes,
                                    float gPulse, float gSaw, float gSub, float gNoise,
                                    float toneTilt, float crushAmt, float toneLpA, float cHpA, float nzNorm, float dcAlpha,
                                    float& phVco, float& subStep, float& fbHp, float& toneLp,
                                    float& crHold, float& crPh, float& prevIn,
                                    float& s0, float& s1, float& s2, float& s3,
                                    float& dcY, float& dcX, uint32_t& rng,
                                    float* toFltL, float* toFltR) noexcept
                    {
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
                        const float dPh = juce::jlimit(1e-5f, 0.44f, fVco * invSr);
                        const float crStep = (crushAmt > 0.01f) ? (1.0f / (1.0f + crushAmt * crushAmt * 22.0f * (1.0f / (48000.0f * invSr)))) : 1.0f;
                        const float crLevels = (crushAmt > 0.01f) ? (64.0f * std::pow(0.06f, crushAmt)) : 0.0f;

                        for (int i = 0; i < activeLen; ++i)
                        {
                            cutCur += dCut;
                            resCur += dRes;

                            // 1. CEM3340 Simultaneous Band-Limited PULSE + SAW + Phase-Locked CMOS Flip-Flop SUB + WHITE NOISE!
                            float q = (phVco < effPw ? 1.0f : -1.0f) + polyBlep(phVco, dPh);
                            float p2 = phVco - effPw; if (p2 < 0.0f) p2 += 1.0f;
                            const float pulseS = (q - polyBlep(p2, dPh) - (2.0f * effPw - 1.0f)) * 0.86f;
                            const float sawS   = (2.0f * phVco - 1.0f - polyBlep(phVco, dPh)) * 0.90f;

                            // Exact Phase-Locked CMOS Flip-Flop Sub-Divider (zero phase drift across all 3 modes!)
                            const int subIdx = static_cast<int>(subStep) & 3;
                            float subS = 0.0f;
                            if (subType == 0)
                            {
                                // -1 OCT DOWN Square (50% duty, exact /2 flip-flop!)
                                const float phSub1 = 0.5f * (phVco + static_cast<float>(subIdx & 1));
                                subS = ((phSub1 < 0.5f ? 1.0f : -1.0f) + polyBlep(phSub1, 0.5f * dPh)
                                        - polyBlep(phSub1 >= 0.5f ? phSub1 - 0.5f : phSub1 + 0.5f, 0.5f * dPh)) * 0.88f;
                            }
                            else if (subType == 1)
                            {
                                // -2 OCT DOWN Square (50% duty, exact /4 flip-flop!)
                                const float phSub2 = 0.25f * (phVco + static_cast<float>(subIdx));
                                subS = ((phSub2 < 0.5f ? 1.0f : -1.0f) + polyBlep(phSub2, 0.25f * dPh)
                                        - polyBlep(phSub2 >= 0.5f ? phSub2 - 0.5f : phSub2 + 0.5f, 0.25f * dPh)) * 0.88f;
                            }
                            else
                            {
                                // -2 OCT DOWN Narrow 25% Pulse (iconic hollow SH-101 electro sub-pulse!)
                                const float phSub2 = 0.25f * (phVco + static_cast<float>(subIdx));
                                float ps = (phSub2 < 0.25f ? 1.0f : -1.0f) + polyBlep(phSub2, 0.25f * dPh);
                                float pb = phSub2 - 0.25f; if (pb < 0.0f) pb += 1.0f;
                                subS = (ps - polyBlep(pb, 0.25f * dPh) + 0.50f) * 0.96f;
                            }

                            rng = rng * 1664525u + 1013904223u;
                            const float wRnd = (static_cast<float>(rng >> 8) * (1.0f / 8388608.0f)) - 1.0f;
                            const float nzS  = wRnd * nzNorm;

                            const float rawMix = (pulseS * gPulse + sawS * gSaw + subS * gSub + nzS * gNoise) * 0.44f;
                            const float selfSeed = (resCur > 0.76f) ? (wRnd * 0.0020f) : 0.0f;
                            const float fltIn = fastTanh(rawMix * 1.08f) + selfSeed;

                            // 2. 2x-OVERSAMPLED ROLAND IR3109 24 dB/oct 4-POLE OTA LOWPASS FILTER (Pure 1V/oct Self-Osc!)
                            const float g = std::tan(juce::jlimit(18.0f, maxCutHz, cutCur) * inv2SrPi);
                            const float a = g / (1.0f + g);
                            const float resCurve = resCur * (0.45f + 0.55f * resCur);
                            const float k3109    = resCurve * 5.88f; // Silky singing pure sine self-oscillation above 0.78!
                            const float bassComp = 1.0f + k3109 * 0.22f;

                            const float xOs[2] = { 0.5f * (prevIn + fltIn), fltIn };
                            prevIn = fltIn;
                            float y = 0.0f;
                            for (int os = 0; os < 2; ++os)
                            {
                                fbHp += cHpA * (s3 - fbHp);
                                const float fb = fastTanh((s3 - fbHp) * 1.04f);
                                const float u  = fastTanh((xOs[os] * bassComp - k3109 * fb) * 0.92f);
                                const float v0 = (u  - s0) * a; const float y0 = v0 + s0; s0 = juce::jlimit(-3.0f, 3.0f, y0 + v0);
                                const float v1 = (y0 - s1) * a; const float y1 = v1 + s1; s1 = juce::jlimit(-3.0f, 3.0f, y1 + v1);
                                const float v2 = (y1 - s2) * a; const float y2 = v2 + s2; s2 = juce::jlimit(-3.0f, 3.0f, y2 + v2);
                                const float v3 = (y2 - s3) * a; const float y3 = v3 + s3; s3 = juce::jlimit(-3.0f, 3.0f, y3 + v3);
                                y += 0.5f * y3 * 1.38f;
                            }

                            // 3. Roland SH-101 Software VCA TONE Tilt EQ & CRUSHER Bit/Sample-Rate Distortion!
                            toneLp += toneLpA * (y - toneLp);
                            const float toneHi = y - toneLp;
                            float outS = y + toneTilt * (toneHi * 0.65f - toneLp * 0.30f);

                            if (crushAmt > 0.01f)
                            {
                                crPh += crStep;
                                if (crPh >= 1.0f)
                                {
                                    crPh -= std::floor(crPh);
                                    const float qS = (crLevels > 1.5f) ? (std::round(outS * crLevels) / crLevels) : outS;
                                    crHold = fastTanh(qS * (1.0f + crushAmt * 1.85f));
                                }
                                outS = outS * (1.0f - crushAmt * 0.85f) + crHold * (crushAmt * 0.85f);
                            }

                            outS = fastTanh(outS * 1.12f);
                            dcY = outS - dcX + dcAlpha * dcY; dcX = outS;
                            toFltL[i] = dcY;
                            toFltR[i] = dcY;

                            phVco += dPh;
                            if (phVco >= 1.0f)
                            {
                                phVco -= std::floor(phVco);
                                subStep = static_cast<float>((static_cast<int>(subStep) + 1) & 3);
                            }
                        }
                    }
                };
                Sh101Loop::run(activeLen, subType,
                               fVco, effPw, invSr, inv2SrPi, maxCutHz,
                               cutCur, dCut, resCur, dRes,
                               gPulse, gSaw, gSub, gNoise,
                               toneTilt, crushAmt, toneLpA, cHpA, nzNorm, dcAlpha,
                               v.dx7Phase[0], v.dx7Phase[1], v.dx7Fb1, v.dx7Fb2,
                               v.vlApPrev, v.vlApState, v.laRingPrevL,
                               v.ssm2044[0], v.ssm2044[1], v.ssm2044[2], v.ssm2044[3],
                               v.laRingDcL, v.laRingDcR, v.rngState, toFltL, toFltR);

                auto cleanF = [](float x) noexcept { return (x > -1e3f && x < 1e3f) ? x : 0.0f; };
                v.dx7Fb1      = cleanF(v.dx7Fb1); v.dx7Fb2 = cleanF(v.dx7Fb2);
                v.vlApPrev    = cleanF(v.vlApPrev); v.vlApState = cleanF(v.vlApState);
                v.laRingPrevL = cleanF(v.laRingPrevL);
                for (int k = 0; k < 4; ++k) v.ssm2044[static_cast<size_t>(k)] = cleanF(v.ssm2044[static_cast<size_t>(k)]);
                v.laRingDcL   = cleanF(v.laRingDcL); v.laRingDcR = cleanF(v.laRingDcR);
                v.smoothCtrlA = cutTgt; v.smoothCtrlB = resTgt;

                if (anyBypass)
                {
                    std::fill(bypassL, bypassL + activeLen, 0.0f);
                    std::fill(bypassR, bypassR + activeLen, 0.0f);
                }
            }
            // === DEDICATED 1972-1978 ARP ODYSSEY (REV I / II / III) CIRCUIT ENGINE (Model_NomadII!) ===
            // Official ARP Odyssey Service Manual (Models 2800-2823, Boards A/B/C):
            //   1) True Duophonic Priority (p.4 §1.9 & p.8 §2.1.6): VCO-1 = Low Note, VCO-2 = High Note
            //      feeding ONE shared CMOS XOR Ring Modulator, Hard Sync, VCF, HPF, Drive & VCA!
            //   2) VCO-1 (Audio / LF 0.2..20Hz mode!) & VCO-2 (Phase Hard Sync, FM 1/2, Dynamic Pulse 50%..5% PWM!)
            //   3) Authentic Digital CMOS NAND-Gate Exclusive-OR (XOR) Ring Modulator (p.9 §2.2.4: VCO-1 Pulse XOR VCO-2 Pulse!)
            //   4) Sample & Hold Mixer -> Output Lag RC Slew (P16) -> VCO FM & VCF Cutoff!
            //   5) All 3 Authentic 2x-OS ZDF VCF Revisions (p.3 §1.4.3 + KORG Reissue):
            //      - fltMode=0: Rev 1 4023 (12 dB/oct 2-Pole Aggressive Sallen-Key/SVF)
            //      - fltMode=1: Rev 3 4075 (24 dB/oct 4-Pole Clean OTA Cascade + Vintage ~12.5 kHz RC Sheen)
            //      - fltMode=2: Rev 2 4035 (24 dB/oct 4-Pole Moog-Style Transistor Ladder w/ Inter-Stage Saturation)
            //   6) Post-VCF Non-Resonant 6 dB/oct HPF (C3, R13, P3, p.10 §2.3.2) + KORG Analog DRIVE Stage!
            else if (s.synthModel == Model_NomadII)
            {
                if (odysseyDuoPrimary >= 0 && static_cast<int>(vIdx) != odysseyDuoPrimary)
                {
                    // Secondary duophonic voice's pitch is already routed to VCO-2 on voices[0]!
                    std::fill(toFltL, toFltL + activeLen, 0.0f);
                    std::fill(toFltR, toFltR + activeLen, 0.0f);
                    if (anyBypass)
                    {
                        std::fill(bypassL, bypassL + activeLen, 0.0f);
                        std::fill(bypassR, bypassR + activeLen, 0.0f);
                    }
                    continue;
                }

                const float invSr    = 1.0f / std::max(8000.0f, sr);
                const float inv2SrPi = 3.14159265f / (2.0f * std::max(8000.0f, sr));
                const float maxCutHz = std::min(18800.0f, 0.42f * sr);
                const auto& trig     = FastTrigLUT::get();

                // Exact Channel-1 Pitch Wheel / PPC Pad Bend Ratio (never drops bend in Mono or Duophonic!)
                const float ch1PbRatio = (v.currentFreq > 1.0f) ? (baseFreq / v.currentFreq) : 1.0f;
                const float rawF1 = (odysseyDuoPrimary == static_cast<int>(vIdx) && odysseyDuoLowFreq > 10.0f)
                                        ? (odysseyDuoLowFreq * ch1PbRatio) : baseFreq;
                const float rawF2 = (odysseyDuoPrimary == static_cast<int>(vIdx) && odysseyDuoHighFreq > 10.0f)
                                        ? (odysseyDuoHighFreq * ch1PbRatio) : baseFreq;

                // Envelopes: ADSR (env0Buf) & AR (envVal[1])
                const float adsrVal = env0Buf[activeLen - 1];
                const float arVal   = juce::jlimit(0.0f, 1.0f, envVal[1]);

                // 1. VCO-1 & VCO-2 Pitch + Audio/LF Mode + FM 1 (LFO/S&H Lag) + FM 2 (ADSR/S&H Lag for screaming Sync!)
                const float driftAmt = juce::jlimit(0.0f, 1.0f, s.vintageDrift);
                const float drCents  = trig.sin01(v.vintageDriftPhase) * 2.2f * (0.25f + 0.75f * driftAmt);
                const float vibSt    = modWheelSmooth * odysseyLfoSine * 0.65f; // PPC [~] & ModWheel vibrato!
                const float fm1Amt   = juce::jlimit(-1.0f, 1.0f, s.modAmt[1]);
                const float fm2Amt   = juce::jlimit(-1.0f, 1.0f, s.modAmt[2]);
                const float fm1St    = (s.modDst[1] == ModDst_FltCutoff) ? 0.0f
                                       : (fm1Amt * (odysseyLfoSine * 6.0f + odysseyShLag * 12.0f));
                const float fm2St    = fm2Amt * (adsrVal * 28.0f + odysseyShLag * 14.0f); // Classic Odyssey ADSR -> Sync sweep!

                const bool  vco1LfMode = s.subDirect; // Manual p.4 & p.5: VCO-1 AUDIO / LF (0.2..20 Hz)!
                const float vco1Scale  = vco1LfMode ? (1.0f / 128.0f) : 1.0f;
                const float f1 = juce::jlimit(0.20f, 0.43f * sr,
                    rawF1 * mpeBendRatio * vco1Scale
                    * std::pow(2.0f, static_cast<float>(s.oscAOct) + (s.oscAFine * 0.01f + fm1St + vibSt + drCents * 0.01f) / 12.0f));
                const float f2 = juce::jlimit(10.0f, 0.43f * sr,
                    rawF2 * mpeBendRatio
                    * std::pow(2.0f, (static_cast<float>(s.oscBSemi) + s.oscBFine * 0.01f + fm2St + vibSt - drCents * 0.008f) / 12.0f));

                // 2. Dynamic Pulse Width (50%..5%, Manual p.4 §1.9) + PWM 1 / PWM 2 (LFO +15% & ADSR +45%!)
                const bool syncOn    = (s.oscAWarpMode == 1);
                const bool ringModOn = (s.oscAWarpMode == 5);
                const float pwm1Amt  = (syncOn || ringModOn) ? 0.12f : juce::jlimit(0.0f, 1.0f, s.oscAWarpAmt);
                const float pwm2Amt  = juce::jlimit(0.0f, 1.0f, s.oscBWarpAmt);
                const float pw1Base  = 0.50f - juce::jlimit(0.0f, 1.0f, s.oscAWtPos) * 0.44f;
                const float pw2Base  = 0.50f - juce::jlimit(0.0f, 1.0f, s.oscBWtPos) * 0.44f;
                const float pw1      = juce::jlimit(0.05f, 0.50f, pw1Base - (0.15f * (0.5f + 0.5f * odysseyLfoSine) + 0.30f * adsrVal) * pwm1Amt);
                const float pw2      = juce::jlimit(0.05f, 0.50f, pw2Base - (0.15f * (0.5f + 0.5f * odysseyLfoSine) + 0.30f * arVal)   * pwm2Amt);

                // Audio Mixer Wave Switches (Manual p.5): fltRouteA (1=SAW, 0=PULSE), fltRouteB (1=PULSE, 0=SAW)
                const bool vco1Pulse = !s.fltRouteA;
                const bool vco2Pulse =  s.fltRouteB;

                // 3. Audio Mixer Levels (VCO1, VCO2, Noise / CMOS XOR Ring Modulator!)
                const float gVco1  = s.oscAOn ? juce::jlimit(0.0f, 1.0f, s.oscALevel) : 0.0f;
                const float gVco2  = s.oscBOn ? juce::jlimit(0.0f, 1.0f, s.oscBLevel) : 0.0f;
                const float gNoise = (!ringModOn) ? (juce::jlimit(0.0f, 1.0f, s.noiseLevel) * 0.44f) : 0.0f;
                const float gRing  = ringModOn ? std::max(juce::jlimit(0.0f, 1.0f, s.noiseLevel), juce::jlimit(0.0f, 1.0f, s.oscAWarpAmt)) * 0.62f : 0.0f;
                const bool  pinkNz = (s.noiseType == 1);

                // 4. VCF Cutoff Modulation: KYBD CV (1 V/oct) + LFO/S&H Lag (fltFat + legacy mod2->VCF!) + ADSR (modAmt[0]) + AR!
                const float octFromC4 = (static_cast<float>(v.midiNote) - 60.0f) * (1.0f / 12.0f);
                const float ktMul     = std::pow(2.0f, octFromC4 * juce::jlimit(0.0f, 1.0f, s.fltKeytrack));
                const float envFltOct = juce::jlimit(-1.0f, 1.0f, s.modAmt[0]) * (adsrVal * 4.8f + arVal * 0.8f);
                const float legacySh  = (s.modDst[1] == ModDst_FltCutoff) ? juce::jlimit(-1.0f, 1.0f, s.modAmt[1]) : 0.0f;
                const float shFltAmt  = juce::jlimit(0.0f, 1.0f, s.fltFat);
                // S&H Lag sweeps VCF cleanly via BOTH LFO/S&H fader (fltFat) & legacy mod2->VCF routing!
                const float shFltOct  = odysseyShLag * (shFltAmt * 3.4f + legacySh * 4.6f) + odysseyLfoSine * (shFltAmt * 0.55f);
                const float cutTgt    = juce::jlimit(16.0f, maxCutHz,
                    s.fltCutoff * ktMul * std::pow(2.0f, juce::jlimit(-4.5f, 6.2f, envFltOct + shFltOct)));
                const float resTgt    = juce::jlimit(0.0f, 0.96f, s.fltRes);

                const float invLen = 1.0f / static_cast<float>(std::max(1, activeLen));
                float cutCur = (v.smoothCtrlA < 0.0f) ? cutTgt : v.smoothCtrlA;
                float resCur = (v.smoothCtrlB < 0.0f) ? resTgt : v.smoothCtrlB;
                const float dCut = (cutTgt - cutCur) * invLen;
                const float dRes = (resTgt - resCur) * invLen;

                // 5. All 3 Filter Revisions (0=Rev1 4023 12dB, 1=Rev3 4075 24dB, 2=Rev2 4035 24dB Ladder) + Post-VCF HPF + KORG DRIVE!
                const int   fltRev  = juce::jlimit(0, 2, s.fltMode);
                const float hpfHz   = s.flt2On ? juce::jlimit(18.0f, 5200.0f, s.flt2Cutoff) : 18.0f;
                const float hpA     = (hpfHz > 24.0f) ? std::exp(-6.2831853f * hpfHz * invSr) : 1.0f;
                const float drvAmt  = juce::jlimit(0.0f, 1.0f, s.fltDrive);
                const float airA    = 1.0f - std::exp(-6.2831853f * 12400.0f / (2.0f * std::max(8000.0f, sr))); // Vintage 4075 ~12.4 kHz RC cap!
                const float cHpA    = 1.0f - std::exp(-6.2831853f * 16.0f / (2.0f * std::max(8000.0f, sr)));
                const float nzNorm  = std::sqrt(sr * (1.0f / 48000.0f));
                const float dcAlpha = std::exp(-6.2831853f * 16.0f * invSr);
                const float pkA1    = std::exp(-6.2831853f * 260.0f * invSr);
                const float pkA2    = std::exp(-6.2831853f * 2200.0f * invSr);

                struct OdysseyLoop
                {
#if defined(_MSC_VER)
                    __declspec(noinline)
#else
                    __attribute__((noinline))
#endif
                    static void run(int activeLen, int fltRev, bool syncOn, bool vco1Pulse, bool vco2Pulse, bool pinkNz,
                                    float f1, float f2, float pw1, float pw2, float invSr, float inv2SrPi, float maxCutHz,
                                    float cutCur, float dCut, float resCur, float dRes,
                                    float gVco1, float gVco2, float gNoise, float gRing,
                                    float hpfHz, float hpA, float drvAmt, float airA, float cHpA, float nzNorm, float dcAlpha,
                                    float pkA1, float pkA2,
                                    float& ph1, float& ph2, float& fbHp, float& hpOut, float& hpPrev,
                                    float& pk1, float& pk2, float& airLp, float& prevIn,
                                    float& s0, float& s1, float& s2, float& s3,
                                    float& dcY, float& dcX, uint32_t& rng,
                                    float* outL, float* outR) noexcept
                    {
                        auto fastTanh = [](float x) noexcept -> float
                        {
                            x = juce::jlimit(-3.1f, 3.1f, x);
                            const float x2 = x * x;
                            return x * (27.0f + x2) / (27.0f + 9.0f * x2);
                        };
                        auto polyBlep = [](float t, float dt) noexcept -> float
                        {
                            if (dt <= 1e-6f) return 0.0f;
                            if (t < dt) { const float x = t / dt; return x + x - x * x - 1.0f; }
                            if (t > 1.0f - dt) { const float x = (t - 1.0f) / dt; return x * x + x + x + 1.0f; }
                            return 0.0f;
                        };

                        const float dP1 = juce::jlimit(1e-6f, 0.45f, f1 * invSr);
                        const float dP2 = juce::jlimit(1e-6f, 0.45f, f2 * invSr);
                        const float dP1Half = dP1 * 0.5f;
                        const float dP2Half = dP2 * 0.5f;
                        const float preDrv  = 1.0f + drvAmt * drvAmt * 5.8f;
                        const float drvComp = 1.0f / (1.0f + drvAmt * 0.72f);

                        for (int i = 0; i < activeLen; ++i)
                        {
                            cutCur += dCut;
                            resCur += dRes;

                            // Avalanche / Zener White or Pink Noise
                            rng = rng * 1664525u + 1013904223u;
                            const float wNz = ((static_cast<float>(rng >> 16) * (1.0f / 32768.0f)) - 1.0f) * nzNorm;
                            float nzSig = wNz;
                            if (pinkNz)
                            {
                                pk1 = pkA1 * pk1 + (1.0f - pkA1) * wNz;
                                pk2 = pkA2 * pk2 + (1.0f - pkA2) * wNz;
                                nzSig = (pk1 * 0.65f + pk2 * 0.35f) * 2.15f;
                            }

                            // 2x-Oversampled VCO-1 + VCO-2 (Hard Sync) + CMOS XOR Ring Mod + ARP 4023/4035/4075 VCF!
                            const float g  = std::tan(juce::jlimit(0.001f, 1.24f, juce::jlimit(16.0f, maxCutHz, cutCur) * inv2SrPi));
                            const float a  = g / (1.0f + g);
                            const float a2 = a * a;
                            const float rC = juce::jlimit(0.0f, 0.96f, resCur);

                            float ySum = 0.0f;
                            for (int os = 0; os < 2; ++os)
                            {
                                ph1 += dP1Half;
                                bool wrap1 = false;
                                if (ph1 >= 1.0f) { ph1 -= 1.0f; wrap1 = true; }
                                if (syncOn && wrap1)
                                {
                                    const float frac = ph1 / std::max(1e-6f, dP1Half);
                                    ph2 = frac * dP2Half;
                                    if (ph2 >= 1.0f) ph2 -= std::floor(ph2);
                                }
                                else
                                {
                                    ph2 += dP2Half;
                                    if (ph2 >= 1.0f) ph2 -= 1.0f;
                                }

                                // Band-limited VCO-1 & VCO-2 Sawtooth and Dynamic Pulse (50%..5%)
                                float p1m = ph1 - pw1; if (p1m < 0.0f) p1m += 1.0f;
                                const float sq1Raw = (ph1 < pw1 ? 1.0f : -1.0f) + polyBlep(ph1, dP1Half) - polyBlep(p1m, dP1Half);
                                const float sq1    = sq1Raw + (1.0f - 2.0f * pw1);
                                const float saw1   = 2.0f * ph1 - 1.0f - polyBlep(ph1, dP1Half);

                                float p2m = ph2 - pw2; if (p2m < 0.0f) p2m += 1.0f;
                                const float sq2Raw = (ph2 < pw2 ? 1.0f : -1.0f) + polyBlep(ph2, dP2Half) - polyBlep(p2m, dP2Half);
                                const float sq2    = sq2Raw + (1.0f - 2.0f * pw2);
                                const float saw2   = 2.0f * ph2 - 1.0f - polyBlep(ph2, dP2Half);

                                const float v1Out  = vco1Pulse ? sq1 : saw1;
                                const float v2Out  = vco2Pulse ? sq2 : saw2;

                                // Authentic Digital CMOS NAND Exclusive-OR (XOR) Ring Modulator (Manual p.9 §2.2.4)!
                                const float xorRm  = -(sq1Raw * sq2Raw);

                                const float seed   = (rC > 0.72f) ? (wNz * 0.0020f) : 0.0f;
                                const float xMix   = v1Out * gVco1 * 0.56f + v2Out * gVco2 * 0.56f + nzSig * gNoise + xorRm * gRing + seed;
                                const float xIn    = 0.5f * (prevIn + xMix);
                                prevIn = xMix;

                                float y = 0.0f;
                                if (fltRev == 0)
                                {
                                    // REV I — ARP 4023 12 dB/oct (2-Pole) Aggressive Sallen-Key / SVF!
                                    const float k4023 = 0.06f + 1.94f * std::pow(rC, 1.12f); // Self-oscillates cleanly above rC~0.72!
                                    const float invD  = 1.0f / (1.0f + g * (2.0f - k4023 + g));
                                    const float bp    = (g * (xIn - s1) + s0) * invD;
                                    const float lp    = s1 + g * bp;
                                    const float satBp = fastTanh(bp * 1.14f + 0.06f * bp * bp) * 0.90f;
                                    s0 = juce::jlimit(-3.0f, 3.0f, 2.0f * satBp - s0);
                                    s1 = juce::jlimit(-3.0f, 3.0f, 2.0f * lp    - s1);
                                    y  = lp * (1.28f + 0.16f * rC);
                                }
                                else if (fltRev == 2)
                                {
                                    // REV II — ARP 4035 24 dB/oct (4-Pole) Moog-Style Transistor Ladder w/ Heavy Bass & Inter-Stage Tanh!
                                    const float resCurve = rC * (0.42f + 0.58f * rC);
                                    const float k4035 = resCurve * 5.75f;
                                    const float bassComp = 1.0f + k4035 * 0.28f;
                                    fbHp += cHpA * (s3 - fbHp);
                                    const float fb = fastTanh((s3 - fbHp) * 1.10f);
                                    const float u  = fastTanh((xIn * bassComp - k4035 * fb) * 0.94f);
                                    const float v0 = (u  - s0) * a; const float y0 = fastTanh((v0 + s0) * 1.14f) * 0.90f; s0 = juce::jlimit(-3.0f, 3.0f, y0 + v0);
                                    const float v1 = (y0 - s1) * a; const float y1 = fastTanh((v1 + s1) * 1.08f) * 0.94f; s1 = juce::jlimit(-3.0f, 3.0f, y1 + v1);
                                    const float v2 = (y1 - s2) * a; const float y2 = v2 + s2; s2 = juce::jlimit(-3.0f, 3.0f, y2 + v2);
                                    const float v3 = (y2 - s3) * a; const float y3 = v3 + s3; s3 = juce::jlimit(-3.0f, 3.0f, y3 + v3);
                                    y = y3 * 1.56f;
                                }
                                else
                                {
                                    // REV III — ARP 4075 24 dB/oct (4-Pole) Ultra-Stable OTA Cascade + Iconic ~12.4 kHz Vintage RC Sheen!
                                    const float resCurve = rC * (0.42f + 0.58f * rC);
                                    const float k4075 = resCurve * 5.92f; // Pure singing self-oscillation above RES 0.76!
                                    const float bassComp = 1.0f + k4075 * 0.20f;
                                    fbHp += cHpA * (s3 - fbHp);
                                    const float fb = fastTanh((s3 - fbHp) * 1.04f);
                                    const float u  = fastTanh((xIn * bassComp - k4075 * fb) * 0.92f);
                                    const float v0 = (u  - s0) * a; const float y0 = v0 + s0; s0 = juce::jlimit(-3.0f, 3.0f, y0 + v0);
                                    const float v1 = (y0 - s1) * a; const float y1 = v1 + s1; s1 = juce::jlimit(-3.0f, 3.0f, y1 + v1);
                                    const float v2 = (y1 - s2) * a; const float y2 = v2 + s2; s2 = juce::jlimit(-3.0f, 3.0f, y2 + v2);
                                    const float v3 = (y2 - s3) * a; const float y3 = v3 + s3; s3 = juce::jlimit(-3.0f, 3.0f, y3 + v3);
                                    airLp += airA * (y3 - airLp);
                                    y = airLp * 1.42f;
                                }
                                ySum += y;
                            }

                            float yOut = ySum * 0.5f;

                            // Post-VCF Non-Resonant 6 dB/oct High-Pass Filter (C3, R13, P3, Manual p.10 §2.3.2)!
                            if (hpfHz > 24.0f)
                            {
                                hpOut = hpA * (hpOut + yOut - hpPrev);
                                hpPrev = yOut;
                                yOut = hpOut;
                            }

                            // KORG ARP Odyssey DRIVE Circuit (Asymmetric Analog Overdrive between HPF & VCA)!
                            if (drvAmt > 0.02f)
                            {
                                const float xd = yOut * preDrv;
                                yOut = fastTanh(xd + 0.14f * xd * xd * drvAmt) * drvComp;
                            }

                            // Output DC blocker
                            dcY = yOut - dcX + dcAlpha * dcY;
                            dcX = yOut;
                            const float fin = (dcY > -3.5f && dcY < 3.5f) ? dcY : 0.0f;
                            outL[i] = fin;
                            outR[i] = fin;
                        }
                    }
                };

                OdysseyLoop::run(activeLen, fltRev, syncOn, vco1Pulse, vco2Pulse, pinkNz,
                                 f1, f2, pw1, pw2, invSr, inv2SrPi, maxCutHz,
                                 cutCur, dCut, resCur, dRes,
                                 gVco1, gVco2, gNoise, gRing,
                                 hpfHz, hpA, drvAmt, airA, cHpA, nzNorm, dcAlpha,
                                 pkA1, pkA2,
                                 v.dx7Phase[0], v.dx7Phase[1], v.dx7Fb1, v.dx7Fb2, v.vlStepPhase,
                                 v.vlApPrev, v.vlApState, v.vlAirLpHi, v.laRingPrevL,
                                 v.ssm2044[0], v.ssm2044[1], v.ssm2044[2], v.ssm2044[3],
                                 v.laRingDcL, v.laRingDcR, v.rngState, toFltL, toFltR);

                auto cleanF = [](float x) noexcept { return (x > -1e3f && x < 1e3f) ? x : 0.0f; };
                v.dx7Fb1      = cleanF(v.dx7Fb1); v.dx7Fb2 = cleanF(v.dx7Fb2);
                v.vlStepPhase = cleanF(v.vlStepPhase);
                v.vlApPrev    = cleanF(v.vlApPrev); v.vlApState = cleanF(v.vlApState);
                v.vlAirLpHi   = cleanF(v.vlAirLpHi); v.laRingPrevL = cleanF(v.laRingPrevL);
                for (int k = 0; k < 4; ++k) v.ssm2044[static_cast<size_t>(k)] = cleanF(v.ssm2044[static_cast<size_t>(k)]);
                v.laRingDcL   = cleanF(v.laRingDcL); v.laRingDcR = cleanF(v.laRingDcR);
                v.smoothCtrlA = cutTgt; v.smoothCtrlB = resTgt;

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
            if (s.fltOn && s.synthModel != Model_OracleV && s.synthModel != Model_Helios8 && s.synthModel != Model_Solstice80 && s.synthModel != Model_Aurelia106 && s.synthModel != Model_TitanXa && s.synthModel != Model_MonolithD && s.synthModel != Model_Patchwerk2600 && s.synthModel != Model_Viper20 && s.synthModel != Model_Acidline303 && s.synthModel != Model_Pulse101 && s.synthModel != Model_NomadII && s.synthModel != Model_Vektor7 && s.synthModel != Model_ClavierII && s.synthModel != Model_Hexa6 && s.synthModel != Model_PageIIx && s.synthModel != Model_Linear50 && s.synthModel != Model_MeridianM1 && s.synthModel != Model_VirtuosoVL1 && s.synthModel != Model_Colossus55 && s.synthModel != Model_Cobalt22 && s.synthModel != Model_PhaseZ1 && s.synthModel != Model_HyperTwin && s.synthModel != Model_Clav && s.synthModel != Model_TitanX8 && s.synthModel != Model_GrandM && s.synthModel != Model_Brute12 && s.synthModel != Model_MagneOM1 && s.synthModel != Model_SubStationII && s.synthModel != Model_PutneyVCS3 && s.synthModel != Model_ChromaPlane && s.synthModel != Model_NordicLead && s.synthModel != Model_Subharmonix && s.synthModel != Model_MelloMicro)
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

            if (s.flt2On && s.synthModel != Model_OracleV && s.synthModel != Model_Helios8 && s.synthModel != Model_Solstice80 && s.synthModel != Model_Aurelia106 && s.synthModel != Model_TitanXa && s.synthModel != Model_MonolithD && s.synthModel != Model_Patchwerk2600 && s.synthModel != Model_Viper20 && s.synthModel != Model_Acidline303 && s.synthModel != Model_Pulse101 && s.synthModel != Model_NomadII && s.synthModel != Model_Vektor7 && s.synthModel != Model_ClavierII && s.synthModel != Model_Hexa6 && s.synthModel != Model_PageIIx && s.synthModel != Model_Linear50 && s.synthModel != Model_MeridianM1 && s.synthModel != Model_VirtuosoVL1 && s.synthModel != Model_Colossus55 && s.synthModel != Model_Cobalt22 && s.synthModel != Model_PhaseZ1 && s.synthModel != Model_HyperTwin && s.synthModel != Model_Clav && s.synthModel != Model_TitanX8 && s.synthModel != Model_GrandM && s.synthModel != Model_Brute12 && s.synthModel != Model_MagneOM1 && s.synthModel != Model_SubStationII && s.synthModel != Model_PutneyVCS3 && s.synthModel != Model_ChromaPlane && s.synthModel != Model_NordicLead && s.synthModel != Model_Subharmonix && s.synthModel != Model_MelloMicro)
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
            float voiceCardPan = 0.0f;
            if (s.synthModel != Model_OracleV && s.synthModel != Model_Helios8 && s.synthModel != Model_Solstice80 && s.synthModel != Model_Aurelia106 && s.synthModel != Model_TitanXa && s.synthModel != Model_MonolithD && s.synthModel != Model_Patchwerk2600 && s.synthModel != Model_Viper20 && s.synthModel != Model_Acidline303 && s.synthModel != Model_Pulse101 && s.synthModel != Model_NomadII && s.synthModel != Model_Hexa6 && s.synthModel != Model_Colossus55 && s.synthModel != Model_HyperTwin && s.synthModel != Model_Clav && s.synthModel != Model_TitanX8 && s.synthModel != Model_GrandM && s.synthModel != Model_Brute12 && s.synthModel != Model_MagneOM1 && s.synthModel != Model_SubStationII && s.synthModel != Model_PutneyVCS3 && s.synthModel != Model_ChromaPlane && s.synthModel != Model_NordicLead && s.synthModel != Model_Subharmonix && s.synthModel != Model_MelloMicro && modelProf.voicePanSpread > 0.01f)
                voiceCardPan = ((((vIdx & 1u) == 0u) ? -1.0f : 1.0f) * modelProf.voicePanSpread * 0.42f);
            float panM = juce::jlimit(-1.0f, 1.0f, mod[ModDst_MasterPan] + voiceCardPan);
            const float velScale = (0.28f + 0.72f * v.velocity) * 0.45f;
            const float gainL = velScale * (1.0f - std::max(0.0f, panM));
            const float gainR = velScale * (1.0f + std::min(0.0f, panM));
            const bool  expVca902   = (s.synthModel == Model_Colossus55 && s.subDirect); // Moog 902 VCA SW1: EXP vs LIN!
            const bool  vcs3CycGate = (s.synthModel == Model_PutneyVCS3 && (s.flt2Parallel || s.fltMode == 2)); // VCS 3 Cyclic Trapezoid handles VCA; ON knob sets ON-duration!
            const float vcs3GateInv = 1.0f / std::max(0.08f, s.envS[0]);

            if (anyBypass)
            {
                for (int i = 0; i < activeLen; ++i)
                {
                    const float eRaw = env0Buf[i];
                    const float e = expVca902 ? (eRaw * eRaw * (0.28f + 0.72f * eRaw))
                                  : (vcs3CycGate ? std::min(1.0f, eRaw * vcs3GateInv) : eRaw);
                    chunkOutL[i] += (voiceSigL[i] + bypassL[i]) * (e * gainL);
                    chunkOutR[i] += (voiceSigR[i] + bypassR[i]) * (e * gainR);
                }
                const float eRawL = env0Buf[activeLen - 1];
                const float eLast = expVca902 ? (eRawL * eRawL * (0.28f + 0.72f * eRawL))
                                  : (vcs3CycGate ? std::min(1.0f, eRawL * vcs3GateInv) : eRawL);
                v.lastOutL = (voiceSigL[activeLen - 1] + bypassL[activeLen - 1]) * (eLast * gainL);
                v.lastOutR = (voiceSigR[activeLen - 1] + bypassR[activeLen - 1]) * (eLast * gainR);
            }
            else
            {
                for (int i = 0; i < activeLen; ++i)
                {
                    const float eRaw = env0Buf[i];
                    const float e = expVca902 ? (eRaw * eRaw * (0.28f + 0.72f * eRaw))
                                  : (vcs3CycGate ? std::min(1.0f, eRaw * vcs3GateInv) : eRaw);
                    chunkOutL[i] += voiceSigL[i] * (e * gainL);
                    chunkOutR[i] += voiceSigR[i] * (e * gainR);
                }
                const float eRawL = env0Buf[activeLen - 1];
                const float eLast = expVca902 ? (eRawL * eRawL * (0.28f + 0.72f * eRawL))
                                  : (vcs3CycGate ? std::min(1.0f, eRawL * vcs3GateInv) : eRawL);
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
    if (s.synthModel == Model_PutneyVCS3 && activeCnt == 0)
    {
        vcs3TrapEnv.store(vcs3TrapEnv.load(std::memory_order_relaxed) * 0.82f, std::memory_order_relaxed);
        vcs3MeterLevel.store(vcs3MeterLevel.load(std::memory_order_relaxed) * 0.84f, std::memory_order_relaxed);
        vcs3SpringCvMod *= 0.85f;
    }

    // Auto-sleep FX Rack once voices are off and reverb/delay/shimmer tails have fully decayed (0% idle CPU, zero wake pops!)
    const bool chromaSurfActive = (s.synthModel == Model_ChromaPlane)
                               && (chromaPlane.isSurfaceActive() || s.fltRes > 0.80f);
    if (activeCnt > 0 || chromaSurfActive)
    {
        fxSilentSamples = 0;
        fxIsSleeping = false;
    }

    const bool hasTailFx = s.fx.delayOn || s.fx.reverbOn || s.fx.shimmerOn
                        || (s.synthModel == Model_GrandM && s.oscAWidth > 0.01f)
                        || (s.synthModel == Model_PutneyVCS3 && (s.fltFat > 0.01f || vcs3SpringCvMod > 0.01f))
                        || (s.synthModel == Model_ChromaPlane && (s.fltFat > 0.01f || s.fltRes > 0.78f));
    const int sleepThresh = static_cast<int>(sr * (hasTailFx ? 3.5f : 0.65f));
    const bool fxAwake = (activeCnt > 0) || chromaSurfActive || (fxSilentSamples < sleepThresh);
    float peak = 0.0f;

    if (fxAwake)
    {
        // Authentic 1982 Roland JUNO-60 Panasonic MN3009 256-Stage Dual-Phase Stereo BBD Chorus (OFF / I / II / I+II!)
        if (s.synthModel == Model_Aurelia106)
            juno60Bbd.process(outL, outR, numSamples, sr, s.subShape, s.vintageDrift);
        // Authentic Korg Polysix MN3004 3-Phase BBD Ensemble / Chorus / 6-Stage Analog Phaser (master post-voice stage!)
        if (s.synthModel == Model_Hexa6)
            polysixBbd.process(outL, outR, numSamples, sr, s.oscBWt, s.oscBWtPos, s.oscBBlend);
        // Authentic 1973 Moog 914 12-Band Fixed Filter Bank (125 Hz .. 5.6 kHz master modular resonance sculpture!)
        if (s.synthModel == Model_Colossus55)
            moog914Ffb.process(outL, outR, numSamples, sr, s.oscBWt, s.oscABlend, s.oscBWtPos);
        // Authentic 2018 Moog Grandmother Built-In 905 Accutronics 3-Spring Metallic Dispersive Reverb Tank!
        if (s.synthModel == Model_GrandM)
            moog905Spring.process(outL, outR, numSamples, sr, s.oscAWidth, s.fltMode == 5, true);
        // Authentic 1971 ARP 2600 Built-In Dual-Spring Phase-Inverted Stereo Reverberation Tank (Manual p.49!)
        if (s.synthModel == Model_Patchwerk2600 && s.fx.reverbOn && s.fx.reverbMix > 0.002f)
        {
            moog905Spring.process(outL, outR, numSamples, sr, s.fx.reverbMix, false);
            s.fx.reverbOn = false; // Physical ARP spring tank handles reverb directly!
        }
        // Authentic 1969 EMS VCS 3 ("The Putney") Built-In Voltage-Controlled Dual-Spring Reverberation Unit (Manual p.2 & p.16)!
        if (s.synthModel == Model_PutneyVCS3)
        {
            const float springLv = 0.45f + 0.55f * juce::jlimit(0.0f, 1.0f, s.oscBWarpAmt);
            const float vcs3SprMix = juce::jlimit(0.0f, 0.95f, (s.fltFat + vcs3SpringCvMod) * springLv);
            moog905Spring.process(outL, outR, numSamples, sr, vcs3SprMix, false);
            // Manual p.16: "When overloaded, distortion will occur" (spring driver saturation when LEVEL > 0.72 & MIX > 0.15!)
            if (s.oscBWarpAmt > 0.72f && vcs3SprMix > 0.15f)
            {
                const float ov = (s.oscBWarpAmt - 0.72f) * 2.8f * vcs3SprMix;
                const float drv = 1.0f + ov * 1.45f;
                const float cmp = 1.0f / (1.0f + ov * 0.65f);
                for (int i = 0; i < numSamples; ++i)
                {
                    outL[i] = std::tanh(outL[i] * drv) * cmp;
                    outR[i] = std::tanh(outR[i] * drv) * cmp;
                }
            }
        }
        // Authentic KOMA Elektronik x Passepartout Duo Chromaplane Master Electromagnetic Chain
        // (Live 10-Coil Surface Pickups A/B + +25dB Preamp + 250ms ENV Follower + 2x-OS ZDF 4-Pole Self-Mod VCF + PT2399 Delay!)
        if (s.synthModel == Model_ChromaPlane)
        {
            float activeHz = 0.0f;
            for (const auto& vv : voices)
                if (vv.active) { activeHz = vv.currentFreq; break; }
            chromaPlane.process(outL, outR, numSamples, sr,
                                s.oscAWt, s.oscAOct, s.oscBOct, s.subOct,
                                s.oscALevel, s.oscABlend, s.vintageDrift,
                                s.fltMode, s.flt2Mode, s.flt2Parallel,
                                s.fltCutoff, s.fltRes, s.fltDrive,
                                s.fx.delayTimeL, s.fx.delayFb, s.fltFat,
                                activeHz);
        }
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

        // Authentic 1982 Roland TB-303 Onboard Acid Overdrive runs inside Tb303Loop directly (never double-distort in fxRack!)
        if (s.synthModel == Model_Acidline303)
            s.fx.distOn = false;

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
        chromaPlane.reset();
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
