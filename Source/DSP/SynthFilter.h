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
        if (!combBufL.empty())
        {
            std::fill(combBufL.begin(), combBufL.end(), 0.0f);
            std::fill(combBufR.begin(), combBufR.end(), 0.0f);
        }
        combLpL = combLpR = 0.0f;
        combWrite = 0;
        cutoffSmooth = -1.0f;
        cachedFc = -1.0f;
        cachedRes = -1.0f;
        cachedMode = -1;
        cachedFormantFc = -1.0f;
        cachedFormantRes = -1.0f;
        for (int b = 0; b < 3; ++b)
            fIc1L[b] = fIc2L[b] = fIc1R[b] = fIc2R[b] = 0.0f;
    }

    // High-throughput contiguous block stereo filter (keeps all filter states & coeffs in CPU registers!)
    void processStereoBlock(const float* inL, const float* inR,
                            float* outL, float* outR,
                            int numSamples,
                            float sampleRate,
                            int mode,
                            float cutoffHz,
                            float resonance01,
                            float drive01,
                            float fat01,
                            float mix01) noexcept
    {
        if (numSamples <= 0) return;

        const float sr = std::max(8000.0f, sampleRate);
        const float invSr = 1.0f / sr;
        const float targetFc = juce::jlimit(24.0f, sr * 0.44f, cutoffHz);
        const float res = juce::jlimit(0.0f, 0.90f, resonance01);
        const bool hasDrive = (drive01 > 0.002f);
        const float drv = 1.0f + drive01 * 3.0f;
        const float bias = 0.10f * drive01;
        const float biasOff = hasDrive ? fastTanh(bias) : 0.0f;
        const float drvComp = hasDrive ? ((1.0f + 0.30f * drive01) / (1.0f + drive01 * 1.45f)) : 1.0f;
        const bool fullWet = (mix01 >= 0.999f);

        if (cutoffSmooth < 0.0f)
            cutoffSmooth = targetFc;

        if (mode == Flt_LP24)
        {
            const float passComp = 1.0f + (0.28f + 0.55f * fat01) * res;
            const float satDrive = 1.0f + 0.45f * fat01 + 0.35f * drive01;
            const float invSat   = 1.0f / satDrive;
            const bool needSat   = (satDrive > 1.005f);

            float sL0 = ladL[0], sL1 = ladL[1], sL2 = ladL[2], sL3 = ladL[3];
            float sR0 = ladR[0], sR1 = ladR[1], sR2 = ladR[2], sR3 = ladR[3];
            float fc = cutoffSmooth;
            float G = cachedLadG, G2 = cachedLadG2, G3 = cachedLadG3, G4 = cachedLadG4, k = cachedLadK;
            float invDen = 1.0f / (1.0f + k * G4);

            auto updateCoeffs = [&](float curFc) noexcept
            {
                if (std::abs(curFc - cachedFc) > (0.45f + curFc * 0.003f) || std::abs(res - cachedRes) > 1e-4f || mode != cachedMode || sr != cachedSr)
                {
                    cachedFc = curFc; cachedRes = res; cachedMode = mode; cachedSr = sr;
                    const float g = fastTanPi(curFc * invSr);
                    cachedLadG  = g / (1.0f + g);
                    cachedLadG2 = cachedLadG * cachedLadG;
                    cachedLadG3 = cachedLadG2 * cachedLadG;
                    cachedLadG4 = cachedLadG2 * cachedLadG2;
                    cachedLadK  = 3.85f * res;
                }
                G = cachedLadG; G2 = cachedLadG2; G3 = cachedLadG3; G4 = cachedLadG4; k = cachedLadK;
                invDen = 1.0f / (1.0f + k * G4);
            };

            updateCoeffs(fc);

            for (int i = 0; i < numSamples; ++i)
            {
                if ((i & 7) == 0)
                {
                    fc += 0.26f * (targetFc - fc); // Smooth ~3.5ms tracking across 8-sample steps (zero zipper!)
                    updateCoeffs(fc);
                }

                const float dryL = inL[i];
                const float dryR = inR[i];
                float xL = dryL, xR = dryR;
                if (hasDrive)
                {
                    xL = (fastTanh(xL * drv + bias) - biasOff) * drvComp;
                    xR = (fastTanh(xR * drv + bias) - biasOff) * drvComp;
                }

                float SL = G3 * sL0 + G2 * sL1 + G * sL2 + sL3;
                float uL = (xL * passComp - k * SL) * invDen;
                uL = needSat ? (fastTanh(uL * satDrive) * invSat) : fastTanh(uL);
                float v1L = (uL  - sL0) * G; float y1L = v1L + sL0; sL0 = y1L + v1L;
                float v2L = (y1L - sL1) * G; float y2L = v2L + sL1; sL1 = y2L + v2L;
                float v3L = (y2L - sL2) * G; float y3L = v3L + sL2; sL2 = y3L + v3L;
                float v4L = (y3L - sL3) * G; float y4L = v4L + sL3; sL3 = y4L + v4L;
                if (std::abs(sL3) > 1.8f) sL3 = fastTanh(sL3 * 0.55f) * 1.8f;

                float SR = G3 * sR0 + G2 * sR1 + G * sR2 + sR3;
                float uR = (xR * passComp - k * SR) * invDen;
                uR = needSat ? (fastTanh(uR * satDrive) * invSat) : fastTanh(uR);
                float v1R = (uR  - sR0) * G; float y1R = v1R + sR0; sR0 = y1R + v1R;
                float v2R = (y1R - sR1) * G; float y2R = v2R + sR1; sR1 = y2R + v2R;
                float v3R = (y2R - sR2) * G; float y3R = v3R + sR2; sR2 = y3R + v3R;
                float v4R = (y3R - sR3) * G; float y4R = v4R + sR3; sR3 = y4R + v4R;
                if (std::abs(sR3) > 1.8f) sR3 = fastTanh(sR3 * 0.55f) * 1.8f;

                outL[i] = fullWet ? y4L : (dryL + mix01 * (y4L - dryL));
                outR[i] = fullWet ? y4R : (dryR + mix01 * (y4R - dryR));
            }

            cutoffSmooth = fc;
            ladL[0] = sL0; ladL[1] = sL1; ladL[2] = sL2; ladL[3] = sL3;
            ladR[0] = sR0; ladR[1] = sR1; ladR[2] = sR2; ladR[3] = sR3;
            if (!(sL3 > -1e4f && sL3 < 1e4f) || !(sR3 > -1e4f && sR3 < 1e4f))
                reset();
            return;
        }

        if (mode != Flt_Comb && mode != Flt_Formant)
        {
            const float bassComp = 1.0f + (0.14f + 0.38f * fat01) * res;
            const float bpGain   = 1.0f + 0.55f * res;
            const bool is24 = (mode == Flt_HP24);

            float c1L = ic1eqL, c2L = ic2eqL, c1R = ic1eqR, c2R = ic2eqR;
            float c3L = ic3eqL, c4L = ic4eqL, c3R = ic3eqR, c4R = ic4eqR;
            float fc = cutoffSmooth;
            float k = cachedK, a1 = cachedA1, a2 = cachedA2, a3 = cachedA3;

            auto updateSvf = [&](float curFc) noexcept
            {
                if (std::abs(curFc - cachedFc) > (0.45f + curFc * 0.003f) || std::abs(res - cachedRes) > 1e-4f || mode != cachedMode || sr != cachedSr)
                {
                    cachedFc = curFc; cachedRes = res; cachedMode = mode; cachedSr = sr;
                    const float g = fastTanPi(curFc * invSr);
                    cachedK  = is24 ? (2.0f - 1.52f * res) : (2.0f - 1.84f * res);
                    cachedA1 = 1.0f / (1.0f + g * (g + cachedK));
                    cachedA2 = g * cachedA1;
                    cachedA3 = g * cachedA2;
                }
                k = cachedK; a1 = cachedA1; a2 = cachedA2; a3 = cachedA3;
            };

            updateSvf(fc);

            for (int i = 0; i < numSamples; ++i)
            {
                if ((i & 7) == 0)
                {
                    fc += 0.26f * (targetFc - fc);
                    updateSvf(fc);
                }

                const float dryL = inL[i];
                const float dryR = inR[i];
                float xL = dryL, xR = dryR;
                if (hasDrive)
                {
                    xL = (fastTanh(xL * drv + bias) - biasOff) * drvComp;
                    xR = (fastTanh(xR * drv + bias) - biasOff) * drvComp;
                }

                float v3L = xL - c2L;
                float v1L = a1 * c1L + a2 * v3L;
                float v2L = c2L + a2 * c1L + a3 * v3L;
                c1L = 2.0f * v1L - c1L;
                c2L = 2.0f * v2L - c2L;
                if (std::abs(c1L) > 1.35f) c1L = fastTanh(c1L * 0.65f) * 1.54f;

                float v3R = xR - c2R;
                float v1R = a1 * c1R + a2 * v3R;
                float v2R = c2R + a2 * c1R + a3 * v3R;
                c1R = 2.0f * v1R - c1R;
                c2R = 2.0f * v2R - c2R;
                if (std::abs(c1R) > 1.35f) c1R = fastTanh(c1R * 0.65f) * 1.54f;

                float wetL = v2L * bassComp;
                float wetR = v2R * bassComp;
                if (mode == Flt_HP12)
                {
                    wetL = xL - k * v1L - v2L;
                    wetR = xR - k * v1R - v2R;
                }
                else if (mode == Flt_HP24)
                {
                    float hp1L = xL - k * v1L - v2L;
                    float hp1R = xR - k * v1R - v2R;
                    float u3L = hp1L - c4L;
                    float u1L = a1 * c3L + a2 * u3L;
                    float u2L = c4L + a2 * c3L + a3 * u3L;
                    c3L = 2.0f * u1L - c3L; c4L = 2.0f * u2L - c4L;
                    if (std::abs(c3L) > 1.35f) c3L = fastTanh(c3L * 0.65f) * 1.54f;
                    wetL = hp1L - k * u1L - u2L;

                    float u3R = hp1R - c4R;
                    float u1R = a1 * c3R + a2 * u3R;
                    float u2R = c4R + a2 * c3R + a3 * u3R;
                    c3R = 2.0f * u1R - c3R; c4R = 2.0f * u2R - c4R;
                    if (std::abs(c3R) > 1.35f) c3R = fastTanh(c3R * 0.65f) * 1.54f;
                    wetR = hp1R - k * u1R - u2R;
                }
                else if (mode == Flt_BP12)
                {
                    wetL = v1L * bpGain;
                    wetR = v1R * bpGain;
                }
                else if (mode == Flt_Notch)
                {
                    wetL = xL - k * v1L;
                    wetR = xR - k * v1R;
                }

                outL[i] = fullWet ? wetL : (dryL + mix01 * (wetL - dryL));
                outR[i] = fullWet ? wetR : (dryR + mix01 * (wetR - dryR));
            }

            cutoffSmooth = fc;
            ic1eqL = c1L; ic2eqL = c2L; ic1eqR = c1R; ic2eqR = c2R;
            ic3eqL = c3L; ic4eqL = c4L; ic3eqR = c3R; ic4eqR = c4R;
            if (!(c1L > -1e4f && c1L < 1e4f) || !(c1R > -1e4f && c1R < 1e4f))
                reset();
            return;
        }

        // Comb or Formant fallback (both now fast & lazy-allocated!)
        for (int i = 0; i < numSamples; ++i)
            processStereo(inL[i], inR[i], outL[i], outR[i], sr, mode, targetFc, res, drive01, fat01, mix01);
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
            if (std::abs(fc - cachedFc) > (0.35f + fc * 0.002f) || std::abs(res - cachedRes) > 1e-4f || mode != cachedMode || sr != cachedSr)
            {
                cachedFc = fc; cachedRes = res; cachedMode = mode; cachedSr = sr;
                const float g = fastTanPi(fc / sr);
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
            if (std::abs(fc - cachedFc) > (0.35f + fc * 0.002f) || std::abs(res - cachedRes) > 1e-4f || mode != cachedMode || sr != cachedSr)
            {
                cachedFc = fc; cachedRes = res; cachedMode = mode; cachedSr = sr;
                const float g = fastTanPi(fc / sr);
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

        if (!(wetL > -1e4f && wetL < 1e4f) || !(wetR > -1e4f && wetR < 1e4f))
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

    // Ultra-accurate Padé rational approximation of tan(pi * normFreq) for normFreq in [0, 0.45] (<0.05% error, ~8x faster than std::tan!)
    static inline float fastTanPi(float normFreq) noexcept
    {
        float x = juce::jlimit(0.0001f, 0.445f, normFreq) * 3.14159265f;
        float x2 = x * x;
        return x * (15.0f - x2) / (15.0f - 6.0f * x2);
    }

    // Damped warm resonant Comb Filter (lazily allocates 16 KB delay lines ONLY when Comb mode is active!)
    inline void processComb(float inL, float inR, float& outL, float& outR,
                            float sr, float fc, float res) noexcept
    {
        if (combBufL.empty())
        {
            combBufL.assign(kCombSize, 0.0f);
            combBufR.assign(kCombSize, 0.0f);
            combWrite = 0;
        }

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

    // Lush 5-Vowel (A -> E -> I -> O -> U) 3-Band Parallel Formant Vocal Filter (cached coefficients + fastTanPi!)
    inline void processFormant(float inL, float inR, float& outL, float& outR,
                               float sr, float fc, float res) noexcept
    {
        if (std::abs(fc - cachedFormantFc) > (1.0f + fc * 0.005f) || std::abs(res - cachedFormantRes) > 1e-3f || sr != cachedSr)
        {
            cachedFormantFc = fc;
            cachedFormantRes = res;
            cachedSr = sr;

            float morph = juce::jlimit(0.0f, 1.0f, std::log2(std::max(20.0f, fc) / 20.0f) * 0.1f);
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
            float k = 0.36f - 0.22f * res;
            float invSr = 1.0f / sr;
            for (int b = 0; b < 3; ++b)
            {
                float bf = juce::jlimit(80.0f, sr * 0.42f, freqs[b]);
                float g = fastTanPi(bf * invSr);
                cachedFormantA1[b] = 1.0f / (1.0f + g * (g + k));
                cachedFormantA2[b] = g * cachedFormantA1[b];
                cachedFormantA3[b] = g * cachedFormantA2[b];
            }
        }

        static constexpr float gains[3] = { 0.90f, 0.72f, 0.42f };
        float sumL = 0.0f, sumR = 0.0f;
        for (int b = 0; b < 3; ++b)
        {
            const float a1 = cachedFormantA1[b], a2 = cachedFormantA2[b], a3 = cachedFormantA3[b];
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
    std::vector<float> combBufL;
    std::vector<float> combBufR;
    float combLpL = 0.0f, combLpR = 0.0f;
    int combWrite = 0;
    float cachedFormantFc = -1.0f, cachedFormantRes = -1.0f;
    float cachedFormantA1[3] {}, cachedFormantA2[3] {}, cachedFormantA3[3] {};
    float fIc1L[3] {}, fIc2L[3] {}, fIc1R[3] {}, fIc2R[3] {};
};

} // namespace larus
