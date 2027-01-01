#include "WavetableBank.h"

namespace larus
{

static constexpr float kTwoPi = 6.28318530717958647692f;
static constexpr float kPi    = 3.14159265358979323846f;

void Wavetable::synthesizeFrameMipmaps(int frameIdx, const float* sinCoeffs, const float* cosCoeffs, int numHarmonics)
{
    const int clampedH = std::min(numHarmonics, kMaxHarmonics[0]);

    // Precompute unit-circle trig table once (512 samples) for ultra-fast O(H*N) table lookup (no std::sin in inner loop!)
    static const struct UnitTrig
    {
        float s[kFrameSize];
        float c[kFrameSize];
        UnitTrig()
        {
            for (int i = 0; i < kFrameSize; ++i)
            {
                float ang = kTwoPi * static_cast<float>(i) / static_cast<float>(kFrameSize);
                s[i] = std::sin(ang);
                c[i] = std::cos(ang);
            }
        }
    } trig;

    constexpr int mask = kFrameSize - 1;
    float normScale = 1.0f;
    for (int mip = 0; mip < kNumMipmaps; ++mip)
    {
        int maxH = std::min(clampedH, kMaxHarmonics[mip]);
        float* fr = framePtr(mip, frameIdx);
        std::fill(fr, fr + kFrameSize, 0.0f);

        for (int h = 1; h <= maxH; ++h)
        {
            float sA = sinCoeffs ? sinCoeffs[h] : 0.0f;
            float cA = cosCoeffs ? cosCoeffs[h] : 0.0f;
            if (std::abs(sA) < 1e-5f && std::abs(cA) < 1e-5f) continue;

            float sigma = (maxH > 2) ? std::cos(0.5f * kPi * static_cast<float>(h - 1) / static_cast<float>(maxH)) : 1.0f;
            sigma = 0.25f + 0.75f * sigma;
            sA *= sigma;
            cA *= sigma;

            for (int i = 0; i < kFrameSize; ++i)
            {
                int idx = (i * h) & mask;
                fr[i] += sA * trig.s[idx] + cA * trig.c[idx];
            }
        }

        if (mip == 0)
        {
            float peak = 0.001f;
            for (int i = 0; i < kFrameSize; ++i)
                peak = std::max(peak, std::abs(fr[i]));
            normScale = 0.90f / peak;
        }

        for (int i = 0; i < kFrameSize; ++i)
            fr[i] = juce::jlimit(-0.98f, 0.98f, fr[i] * normScale);
    }
}

const std::vector<Wavetable>& WavetableBank::getSharedFactoryTables()
{
    static const std::vector<Wavetable> sharedTables = []()
    {
        std::vector<Wavetable> t(8);
        buildBasicShapes(t[0]);
        buildAnalogSynthwave(t[1]);
        buildHyperSuperSaw(t[2]);
        buildFmMetallic(t[3]);
        buildVocalFormant(t[4]);
        buildReeseNeuro(t[5]);
        buildRetroChiptune(t[6]);
        buildGlassPluck(t[7]);
        return t;
    }();
    return sharedTables;
}

const Wavetable& WavetableBank::getDefaultCustomTable(int slot)
{
    static const Wavetable defA = []()
    {
        Wavetable wt;
        buildFromHarmonics(wt,
                           { 1.0f, 0.45f, 0.25f, 0.14f, 0.08f, 0.05f },
                           { 0.9f, 0.60f, 0.42f, 0.30f, 0.22f, 0.16f, 0.12f, 0.08f });
        wt.name = "AI Custom A";
        return wt;
    }();
    static const Wavetable defB = []()
    {
        Wavetable wt;
        buildFromHarmonics(wt,
                           { 1.0f, 0.0f, 0.35f, 0.0f, 0.18f, 0.0f, 0.10f },
                           { 0.8f, 0.4f, 0.5f, 0.25f, 0.3f, 0.15f, 0.18f, 0.10f });
        wt.name = "AI Custom B";
        return wt;
    }();
    return (slot == 0) ? defA : defB;
}

WavetableBank::WavetableBank()
{
    (void) getSharedFactoryTables();
    (void) getDefaultCustomTable(0);
    (void) getDefaultCustomTable(1);
    savedStartA = { 1.0f, 0.45f, 0.25f, 0.14f, 0.08f, 0.05f };
    savedEndA   = { 0.9f, 0.60f, 0.42f, 0.30f, 0.22f, 0.16f, 0.12f, 0.08f };
    savedStartB = { 1.0f, 0.0f, 0.35f, 0.0f, 0.18f, 0.0f, 0.10f };
    savedEndB   = { 0.8f, 0.4f, 0.5f, 0.25f, 0.3f, 0.15f, 0.18f, 0.10f };
}

void WavetableBank::buildBasicShapes(Wavetable& wt)
{
    wt.name = "Basic Shapes";
    float sinC[65] {}, cosC[65] {};

    for (int f = 0; f < Wavetable::kNumFrames; ++f)
    {
        float t = static_cast<float>(f) / static_cast<float>(Wavetable::kNumFrames - 1);
        std::fill(sinC, sinC + 65, 0.0f);
        std::fill(cosC, cosC + 65, 0.0f);

        for (int h = 1; h <= 64; ++h)
        {
            float hf = static_cast<float>(h);
            float sineH = (h == 1) ? 1.0f : 0.0f;
            float triH  = (h & 1) ? (((h % 4 == 1) ? 1.0f : -1.0f) * 0.81057f / (hf * hf)) : 0.0f;
            float sawH  = 0.63662f / hf;
            float sqH   = (h & 1) ? (1.27324f / hf) : 0.0f;

            if (t < 0.25f)
            {
                float k = t * 4.0f;
                sinC[h] = sineH + k * (triH - sineH);
            }
            else if (t < 0.50f)
            {
                float k = (t - 0.25f) * 4.0f;
                sinC[h] = triH + k * (sawH - triH);
            }
            else if (t < 0.75f)
            {
                float k = (t - 0.50f) * 4.0f;
                sinC[h] = sawH + k * (sqH - sawH);
            }
            else
            {
                float k = (t - 0.75f) * 4.0f;
                float pw = 0.50f - 0.36f * k;
                float pAmp = (2.0f / (kPi * hf)) * std::sin(kPi * hf * pw);
                sinC[h] = pAmp * std::sin(kPi * hf * pw);
                cosC[h] = pAmp * std::cos(kPi * hf * pw);
            }
        }
        wt.synthesizeFrameMipmaps(f, sinC, cosC, 64);
    }
}

void WavetableBank::buildAnalogSynthwave(Wavetable& wt)
{
    wt.name = "Analog Synthwave";
    float sinC[65] {}, cosC[65] {};

    for (int f = 0; f < Wavetable::kNumFrames; ++f)
    {
        float t = static_cast<float>(f) / static_cast<float>(Wavetable::kNumFrames - 1);
        float pw = 0.50f - 0.34f * t;
        std::fill(sinC, sinC + 65, 0.0f);
        std::fill(cosC, cosC + 65, 0.0f);

        for (int h = 1; h <= 48; ++h)
        {
            float hf = static_cast<float>(h);
            float warmRoll = 1.0f / (1.0f + 0.012f * hf * hf * (1.0f - 0.65f * t));
            float sawH = (1.0f / hf) * (1.0f - 0.45f * t);
            float pwmH = (std::sin(kPi * hf * pw) / hf) * (0.65f * t);
            float brass = 0.35f * std::exp(-0.18f * (hf - (2.0f + 8.0f * t)) * (hf - (2.0f + 8.0f * t)));
            sinC[h] = warmRoll * (sawH + brass);
            cosC[h] = warmRoll * pwmH;
        }
        wt.synthesizeFrameMipmaps(f, sinC, cosC, 48);
    }
}

void WavetableBank::buildHyperSuperSaw(Wavetable& wt)
{
    wt.name = "Hyper SuperSaw";
    float sinC[65] {}, cosC[65] {};

    for (int f = 0; f < Wavetable::kNumFrames; ++f)
    {
        float t = static_cast<float>(f) / static_cast<float>(Wavetable::kNumFrames - 1);
        std::fill(sinC, sinC + 65, 0.0f);
        std::fill(cosC, cosC + 65, 0.0f);

        for (int h = 1; h <= 56; ++h)
        {
            float hf = static_cast<float>(h);
            float amp = 1.0f / std::pow(hf, 0.92f - 0.18f * t);
            float phaseSpread = t * 1.8f * std::sin(hf * 0.63f);
            sinC[h] = amp * std::cos(phaseSpread);
            cosC[h] = amp * std::sin(phaseSpread) * 0.7f;
        }
        wt.synthesizeFrameMipmaps(f, sinC, cosC, 56);
    }
}

void WavetableBank::buildFmMetallic(Wavetable& wt)
{
    wt.name = "FM Metallic";
    float sinC[65] {}, cosC[65] {};

    // Pure harmonic FM bell & chime progression (clean, zero aliasing!)
    for (int f = 0; f < Wavetable::kNumFrames; ++f)
    {
        float t = static_cast<float>(f) / static_cast<float>(Wavetable::kNumFrames - 1);
        std::fill(sinC, sinC + 65, 0.0f);
        std::fill(cosC, cosC + 65, 0.0f);

        sinC[1] = 1.0f;
        static constexpr int bellPartials[] = { 2, 3, 4, 5, 7, 9, 11, 13, 16, 19, 23 };
        for (int k = 0; k < 11; ++k)
        {
            int h = bellPartials[k];
            float env = std::pow(t, 0.45f + 0.22f * static_cast<float>(k));
            sinC[h] = (env * 0.75f) / std::pow(static_cast<float>(h), 0.55f);
        }
        wt.synthesizeFrameMipmaps(f, sinC, cosC, 32);
    }
}

void WavetableBank::buildVocalFormant(Wavetable& wt)
{
    wt.name = "Vocal Formant";
    float sinC[65] {}, cosC[65] {};
    static constexpr float f1List[5] = { 5.0f, 3.5f, 2.2f, 4.0f, 2.8f };
    static constexpr float f2List[5] = { 10.0f, 15.0f, 19.0f, 8.0f, 6.0f };

    for (int f = 0; f < Wavetable::kNumFrames; ++f)
    {
        float pos = (static_cast<float>(f) / static_cast<float>(Wavetable::kNumFrames - 1)) * 4.0f;
        int idx0 = std::min(static_cast<int>(pos), 3);
        float frac = pos - static_cast<float>(idx0);
        float peak1 = f1List[idx0] + frac * (f1List[idx0 + 1] - f1List[idx0]);
        float peak2 = f2List[idx0] + frac * (f2List[idx0 + 1] - f2List[idx0]);

        std::fill(sinC, sinC + 65, 0.0f);
        std::fill(cosC, cosC + 65, 0.0f);
        for (int h = 1; h <= 36; ++h)
        {
            float hf = static_cast<float>(h);
            float g1 = std::exp(-0.22f * (hf - peak1) * (hf - peak1));
            float g2 = 0.70f * std::exp(-0.14f * (hf - peak2) * (hf - peak2));
            float base = (h == 1) ? 0.55f : 0.04f / hf;
            sinC[h] = base + g1 + g2;
        }
        wt.synthesizeFrameMipmaps(f, sinC, cosC, 36);
    }
}

void WavetableBank::buildReeseNeuro(Wavetable& wt)
{
    wt.name = "Reese Neuro";
    float sinC[65] {}, cosC[65] {};

    for (int f = 0; f < Wavetable::kNumFrames; ++f)
    {
        float t = static_cast<float>(f) / static_cast<float>(Wavetable::kNumFrames - 1);
        std::fill(sinC, sinC + 65, 0.0f);
        std::fill(cosC, cosC + 65, 0.0f);

        for (int h = 1; h <= 40; ++h)
        {
            float hf = static_cast<float>(h);
            float notch = 0.5f + 0.5f * std::cos(kTwoPi * (hf * 0.13f - t * 1.4f));
            float amp = (1.0f / std::pow(hf, 0.80f)) * (0.28f + 0.72f * notch);
            sinC[h] = amp;
            if ((h & 1) == 0) cosC[h] = amp * 0.35f * std::sin(kPi * t);
        }
        wt.synthesizeFrameMipmaps(f, sinC, cosC, 40);
    }
}

void WavetableBank::buildRetroChiptune(Wavetable& wt)
{
    wt.name = "Retro Chiptune";
    float sinC[65] {}, cosC[65] {};

    for (int f = 0; f < Wavetable::kNumFrames; ++f)
    {
        float t = static_cast<float>(f) / static_cast<float>(Wavetable::kNumFrames - 1);
        float pw = 0.125f + 0.375f * t;
        std::fill(sinC, sinC + 65, 0.0f);
        std::fill(cosC, cosC + 65, 0.0f);

        for (int h = 1; h <= 40; ++h)
        {
            float hf = static_cast<float>(h);
            float triH = (h & 1) ? (((h % 4 == 1) ? 1.0f : -1.0f) * 0.81f / (hf * hf)) : 0.0f;
            float pulseH = (2.0f / (kPi * hf)) * std::sin(kPi * hf * pw);
            sinC[h] = (1.0f - t) * triH + t * pulseH;
        }
        wt.synthesizeFrameMipmaps(f, sinC, cosC, 40);
    }
}

void WavetableBank::buildGlassPluck(Wavetable& wt)
{
    wt.name = "Glass Pluck";
    float sinC[65] {}, cosC[65] {};

    for (int f = 0; f < Wavetable::kNumFrames; ++f)
    {
        float t = static_cast<float>(f) / static_cast<float>(Wavetable::kNumFrames - 1);
        std::fill(sinC, sinC + 65, 0.0f);
        std::fill(cosC, cosC + 65, 0.0f);

        static constexpr int partials[] = { 1, 2, 3, 4, 6, 8, 10, 12, 16, 20 };
        for (int k = 0; k < 10; ++k)
        {
            int h = partials[k];
            float sparkle = (k == 0) ? 1.0f : std::pow(t, 0.3f + 0.25f * static_cast<float>(k));
            sinC[h] = sparkle / std::pow(static_cast<float>(h), 0.70f);
        }
        wt.synthesizeFrameMipmaps(f, sinC, cosC, 24);
    }
}

void WavetableBank::buildFromHarmonics(Wavetable& wt,
                                       const std::vector<float>& hStart,
                                       const std::vector<float>& hEnd)
{
    float sinC[65] {}, cosC[65] {};
    const size_t maxH = std::min<size_t>(32, std::max(hStart.size(), hEnd.size()));

    for (int f = 0; f < Wavetable::kNumFrames; ++f)
    {
        float t = static_cast<float>(f) / static_cast<float>(Wavetable::kNumFrames - 1);
        std::fill(sinC, sinC + 65, 0.0f);
        std::fill(cosC, cosC + 65, 0.0f);

        if (maxH == 0)
        {
            sinC[1] = 1.0f;
        }
        else
        {
            for (size_t h = 0; h < maxH; ++h)
            {
                float a0 = (h < hStart.size()) ? hStart[h] : 0.0f;
                float a1 = (h < hEnd.size())   ? hEnd[h]   : a0;
                sinC[h + 1] = a0 + t * (a1 - a0);
            }
        }
        wt.synthesizeFrameMipmaps(f, sinC, cosC, static_cast<int>(std::max<size_t>(1, maxH)));
    }
}

void WavetableBank::setCustomHarmonics(int slot,
                                       const std::vector<float>& harmonicsStart,
                                       const std::vector<float>& harmonicsEnd,
                                       const juce::String& customName)
{
    if (slot == 0)
    {
        int nextIdx = nextCustomAIdx;
        nextCustomAIdx = 1 - nextIdx;
        auto& slotPtr = customA[static_cast<size_t>(nextIdx)];
        if (!slotPtr) slotPtr = std::make_unique<Wavetable>();
        buildFromHarmonics(*slotPtr, harmonicsStart, harmonicsEnd);
        slotPtr->name = customName.isNotEmpty() ? customName : "AI Custom A";
        activeCustomAPtr.store(slotPtr.get(), std::memory_order_release);

        const juce::SpinLock::ScopedLockType sl(customLock);
        savedStartA = harmonicsStart;
        savedEndA   = harmonicsEnd;
    }
    else
    {
        int nextIdx = nextCustomBIdx;
        nextCustomBIdx = 1 - nextIdx;
        auto& slotPtr = customB[static_cast<size_t>(nextIdx)];
        if (!slotPtr) slotPtr = std::make_unique<Wavetable>();
        buildFromHarmonics(*slotPtr, harmonicsStart, harmonicsEnd);
        slotPtr->name = customName.isNotEmpty() ? customName : "AI Custom B";
        activeCustomBPtr.store(slotPtr.get(), std::memory_order_release);

        const juce::SpinLock::ScopedLockType sl(customLock);
        savedStartB = harmonicsStart;
        savedEndB   = harmonicsEnd;
    }
}

std::vector<float> WavetableBank::getCustomHarmonicsStart(int slot) const
{
    const juce::SpinLock::ScopedLockType sl(customLock);
    return (slot == 0) ? savedStartA : savedStartB;
}

std::vector<float> WavetableBank::getCustomHarmonicsEnd(int slot) const
{
    const juce::SpinLock::ScopedLockType sl(customLock);
    return (slot == 0) ? savedEndA : savedEndB;
}

} // namespace larus
