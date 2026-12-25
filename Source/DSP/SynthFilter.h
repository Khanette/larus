#pragma once
#include <array>
#include <cmath>
#include <algorithm>
#include <juce_core/juce_core.h>

namespace larus
{

enum FilterMode
{
    Flt_LP12 = 0,
    Flt_LP24,
    Flt_HP12,
    Flt_HP24,
    Flt_BP12,
    Flt_Notch,
    Flt_Comb,
    Flt_Formant
};

// Studio-Grade Analog Hybrid Filter Engine:
// - LP 24dB: True 4-Pole Zero-Delay Feedback (ZDF) Nonlinear Transistor Ladder (Moog/Prophet liquid warmth & bass compensation!)
// - LP12/HP12/HP24/BP12/Notch: Smooth ZDF Oberheim SEM-style State Variable Filter with musical soft saturation
// - Comb: Damped resonant Karplus-style comb filter
// - Formant: 5-Vowel (A-E-I-O-U) 3-band parallel vocal resonator
class SynthFilter
{
public:
    void reset() noexcept
    {
        ic1eqL = ic2eqL = ic1eqR = ic2eqR = 0.0f;
        ic3eqL = ic4eqL = ic3eqR = ic4eqR = 0.0f;
        for (int i = 0; i < 4; ++i) { ladL[i] = ladR[i] = 0.0f; }
        combBufL.fill(0.0f);
        combBufR.fill(0.0f);
        combLpL = combLpR = 0.0f;
        combWrite = 0;
        cutoffSmooth = -1.0f;
        cachedFc = -1.0f;
        cachedRes = -1.0f;
        cachedMode = -1;
        for (int b = 0; b < 3; ++b)
            fIc1L[b] = fIc2L[b] = fIc1R[b] = fIc2R[b] = 0.0f;
    }

    inline void processStereo(float inL, float inR,
                              float& outL, float& outR,
                              float sampleRate,
                              int mode,
                              float cutoffHz,
                              float resonance01,
                              float drive01,
                              float fat01,
                              float mix01) noexcept
    {
        const float dryL = inL;
        const float dryR = inR;

        // Analog pre-filter drive (transparent at 0; warm asymmetric tube/transistor drive when > 0)
        float xL = inL;
        float xR = inR;
        if (drive01 > 0.002f)
        {
            float drv = 1.0f + drive01 * 3.0f;
            float bias = 0.10f * drive01;
            float biasOff = fastTanh(bias);
            float comp = (1.0f + 0.30f * drive01) / (1.0f + drive01 * 1.45f);
            xL = (fastTanh(xL * drv + bias) - biasOff) * comp;
            xR = (fastTanh(xR * drv + bias) - biasOff) * comp;
        }

        const float sr = std::max(8000.0f, sampleRate);
        const float targetFc = juce::jlimit(24.0f, sr * 0.44f, cutoffHz);
        if (cutoffSmooth < 0.0f)
            cutoffSmooth = targetFc;
        else
            cutoffSmooth += 0.038f * (targetFc - cutoffSmooth); // Click-free parameter smoothing

        const float fc  = cutoffSmooth;
        const float res = juce::jlimit(0.0f, 0.90f, resonance01);

        float wetL = xL;
        float wetR = xR;

        if (mode == Flt_Comb)
        {
            processComb(xL, xR, wetL, wetR, sr, fc, res);
        }
        else if (mode == Flt_Formant)
        {
            processFormant(xL, xR, wetL, wetR, sr, fc, res);
        }
        else if (mode == Flt_LP24)
        {
            // True 4-Pole ZDF Nonlinear Analog Ladder Filter (Moog / Prophet / Diva character!)
            if (std::abs(fc - cachedFc) > 0.35f || std::abs(res - cachedRes) > 1e-4f || mode != cachedMode || sr != cachedSr)
            {
                cachedFc = fc; cachedRes = res; cachedMode = mode; cachedSr = sr;
                const float g = std::tan(3.14159265f * fc / sr);
                cachedLadG  = g / (1.0f + g);
                cachedLadG2 = cachedLadG * cachedLadG;
                cachedLadG3 = cachedLadG2 * cachedLadG;
                cachedLadG4 = cachedLadG2 * cachedLadG2;
                cachedLadK  = 3.85f * res; // Smooth musical self-oscillation ceiling without harshness!
            }

            const float G  = cachedLadG;
            const float G2 = cachedLadG2;
            const float G3 = cachedLadG3;
            const float G4 = cachedLadG4;
            const float k  = cachedLadK;

            // Classic Moog bass-preserving resonance compensation (boosted further by FAT knob!)
            const float passComp = 1.0f + (0.28f + 0.55f * fat01) * res;
            const float satDrive = 1.0f + 0.45f * fat01 + 0.35f * drive01;
            const float invSat   = 1.0f / satDrive;

            auto ladderChan = [&](float in, float s[4]) noexcept -> float
            {
                float S = G3 * s[0] + G2 * s[1] + G * s[2] + s[3];
                float u = (in * passComp - k * S) / (1.0f + k * G4);
                // Gentle transistor-pair nonlinearity keeps resonance velvety, creamy, and analog!
                u = fastTanh(u * satDrive) * invSat;

                float v1 = (u  - s[0]) * G; float y1 = v1 + s[0]; s[0] = y1 + v1;
                float v2 = (y1 - s[1]) * G; float y2 = v2 + s[1]; s[1] = y2 + v2;
                float v3 = (y2 - s[2]) * G; float y3 = v3 + s[2]; s[2] = y3 + v3;
                float v4 = (y3 - s[3]) * G; float y4 = v4 + s[3]; s[3] = y4 + v4;

                // Subtle internal stage soft limit prevents extreme resonance overload
                if (std::abs(s[3]) > 1.8f) s[3] = fastTanh(s[3] * 0.55f) * 1.8f;
                return y4;
            };

            wetL = ladderChan(xL, ladL);
            wetR = ladderChan(xR, ladR);
        }
        else
        {
            // Smooth ZDF Oberheim SEM-style State Variable Filter (LP12 / HP12 / HP24 / BP12 / Notch)
            if (std::abs(fc - cachedFc) > 0.35f || std::abs(res - cachedRes) > 1e-4f || mode != cachedMode || sr != cachedSr)
            {
                cachedFc = fc; cachedRes = res; cachedMode = mode; cachedSr = sr;
                const float g = std::tan(3.14159265f * fc / sr);
                const bool is24 = (mode == Flt_HP24);
                cachedK  = is24 ? (2.0f - 1.52f * res) : (2.0f - 1.84f * res);
                cachedA1 = 1.0f / (1.0f + g * (g + cachedK));
                cachedA2 = g * cachedA1;
                cachedA3 = g * cachedA2;
            }
            const float k  = cachedK;
            const float a1 = cachedA1;
            const float a2 = cachedA2;
            const float a3 = cachedA3;

            const float bassComp = 1.0f + (0.14f + 0.38f * fat01) * res;

            auto svfStage = [&](float v0, float& ic1, float& ic2,
                                float& lp, float& bp, float& hp) noexcept
            {
                float v3 = v0 - ic2;
                float v1 = a1 * ic1 + a2 * v3;
                float v2 = ic2 + a2 * ic1 + a3 * v3;
                ic1 = 2.0f * v1 - ic1;
                ic2 = 2.0f * v2 - ic2;
                // Smooth analog resonator compression on high resonance peaks (creamy instead of brittle!)
                if (std::abs(ic1) > 1.35f)
                    ic1 = fastTanh(ic1 * 0.65f) * 1.54f;
                lp = v2;
                bp = v1;
                hp = v0 - k * v1 - v2;
            };

            float lpL, bpL, hpL, lpR, bpR, hpR;
            svfStage(xL, ic1eqL, ic2eqL, lpL, bpL, hpL);
            svfStage(xR, ic1eqR, ic2eqR, lpR, bpR, hpR);

            switch (mode)
            {
                case Flt_LP12:
                    wetL = lpL * bassComp;
                    wetR = lpR * bassComp;
                    break;
                case Flt_HP12:
                    wetL = hpL; wetR = hpR;
                    break;
                case Flt_HP24:
                {
                    float lp2L, bp2L, hp2L, lp2R, bp2R, hp2R;
                    svfStage(hpL, ic3eqL, ic4eqL, lp2L, bp2L, hp2L);
                    svfStage(hpR, ic3eqR, ic4eqR, lp2R, bp2R, hp2R);
                    wetL = hp2L; wetR = hp2R;
                    break;
                }
                case Flt_BP12:
                    wetL = bpL * (1.0f + 0.55f * res);
                    wetR = bpR * (1.0f + 0.55f * res);
                    break;
                case Flt_Notch:
                    wetL = lpL + hpL; wetR = lpR + hpR;
                    break;
                default:
                    wetL = lpL; wetR = lpR;
                    break;
            }
        }

        if (!std::isfinite(wetL) || !std::isfinite(wetR))
        {
            reset();
            wetL = dryL;
            wetR = dryR;
        }

        outL = dryL + mix01 * (wetL - dryL);
        outR = dryR + mix01 * (wetR - dryR);
    }

private:
    static constexpr int kCombSize = 2048;

    static inline float fastTanh(float x) noexcept
    {
        if (x < -3.0f) return -1.0f;
        if (x >  3.0f) return  1.0f;
        float x2 = x * x;
        return x * (27.0f + x2) / (27.0f + 9.0f * x2);
    }

    // Damped warm resonant Comb Filter (analog physical/metallic resonator without harsh digital fizz!)
    inline void processComb(float inL, float inR, float& outL, float& outR,
                            float sr, float fc, float res) noexcept
    {
        float delaySamples = juce::jlimit(2.0f, static_cast<float>(kCombSize - 4), sr / std::max(30.0f, fc));
        int dInt = static_cast<int>(delaySamples);
        float dFrac = delaySamples - static_cast<float>(dInt);

        int r0 = (combWrite - dInt) & (kCombSize - 1);
        int r1 = (r0 - 1) & (kCombSize - 1);

        float delL = combBufL[static_cast<size_t>(r0)] + dFrac * (combBufL[static_cast<size_t>(r1)] - combBufL[static_cast<size_t>(r0)]);
        float delR = combBufR[static_cast<size_t>(r0)] + dFrac * (combBufR[static_cast<size_t>(r1)] - combBufR[static_cast<size_t>(r0)]);

        // Warm 1-pole loop damping eliminates harsh high-frequency ringing
        combLpL += 0.52f * (delL - combLpL);
        combLpR += 0.52f * (delR - combLpR);

        float fb = 0.14f + 0.72f * res;
        float yL = fastTanh((inL + fb * combLpL) * (1.0f - 0.30f * fb));
        float yR = fastTanh((inR + fb * combLpR) * (1.0f - 0.30f * fb));

        combBufL[static_cast<size_t>(combWrite)] = yL;
        combBufR[static_cast<size_t>(combWrite)] = yR;
        combWrite = (combWrite + 1) & (kCombSize - 1);

        outL = yL;
        outR = yR;
    }

    // Lush 5-Vowel (A -> E -> I -> O -> U) 3-Band Parallel Formant Vocal Filter
    inline void processFormant(float inL, float inR, float& outL, float& outR,
                               float sr, float fc, float res) noexcept
    {
        float morph = juce::jlimit(0.0f, 1.0f, std::log2(std::max(20.0f, fc) / 20.0f) / 10.0f);
        // Classic human vocal tract formant centers: Ah, Eh, Ee, Oh, Oo
        static constexpr float f1s[5] = { 730.0f, 530.0f, 270.0f, 570.0f, 300.0f };
        static constexpr float f2s[5] = { 1090.0f, 1840.0f, 2290.0f, 840.0f, 870.0f };
        static constexpr float f3s[5] = { 2440.0f, 2480.0f, 3010.0f, 2410.0f, 2240.0f };

        float pos = morph * 4.0f;
        int i0 = std::min(static_cast<int>(pos), 3);
        float fr = pos - static_cast<float>(i0);

        float freqs[3] = {
            f1s[i0] + fr * (f1s[i0 + 1] - f1s[i0]),
            f2s[i0] + fr * (f2s[i0 + 1] - f2s[i0]),
            f3s[i0] + fr * (f3s[i0 + 1] - f3s[i0])
        };
        float gains[3] = { 0.90f, 0.72f, 0.42f };

        float sumL = 0.0f, sumR = 0.0f;
        float k = 0.36f - 0.22f * res;
        for (int b = 0; b < 3; ++b)
        {
            float bf = juce::jlimit(80.0f, sr * 0.42f, freqs[b]);
            float g = std::tan(3.14159265f * bf / sr);
            float a1 = 1.0f / (1.0f + g * (g + k));
            float a2 = g * a1;
            float a3 = g * a2;

            float v3L = inL - fIc2L[b];
            float v1L = a1 * fIc1L[b] + a2 * v3L;
            float v2L = fIc2L[b] + a2 * fIc1L[b] + a3 * v3L;
            fIc1L[b] = 2.0f * v1L - fIc1L[b];
            fIc2L[b] = 2.0f * v2L - fIc2L[b];
            sumL += v1L * gains[b];

            float v3R = inR - fIc2R[b];
            float v1R = a1 * fIc1R[b] + a2 * v3R;
            float v2R = fIc2R[b] + a2 * fIc1R[b] + a3 * v3R;
            fIc1R[b] = 2.0f * v1R - fIc1R[b];
            fIc2R[b] = 2.0f * v2R - fIc2R[b];
            sumR += v1R * gains[b];
        }
        outL = fastTanh(sumL * 0.68f);
        outR = fastTanh(sumR * 0.68f);
    }

    float ic1eqL = 0.0f, ic2eqL = 0.0f, ic1eqR = 0.0f, ic2eqR = 0.0f;
    float ic3eqL = 0.0f, ic4eqL = 0.0f, ic3eqR = 0.0f, ic4eqR = 0.0f;
    float ladL[4] {}, ladR[4] {};
    float cutoffSmooth = -1.0f;
    float cachedFc = -1.0f, cachedRes = -1.0f, cachedSr = -1.0f;
    int cachedMode = -1;
    float cachedK = 2.0f, cachedA1 = 0.5f, cachedA2 = 0.25f, cachedA3 = 0.125f;
    float cachedLadG = 0.2f, cachedLadG2 = 0.04f, cachedLadG3 = 0.008f, cachedLadG4 = 0.0016f, cachedLadK = 0.0f;
    std::array<float, kCombSize> combBufL {};
    std::array<float, kCombSize> combBufR {};
    float combLpL = 0.0f, combLpR = 0.0f;
    int combWrite = 0;
    float fIc1L[3] {}, fIc2L[3] {}, fIc1R[3] {}, fIc2R[3] {};
};

} // namespace larus
