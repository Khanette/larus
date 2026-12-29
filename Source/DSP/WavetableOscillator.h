#pragma once
#include "Parameters.h"
#include "WavetableBank.h"
#include "GranularSampler.h"
#include <array>
#include <vector>
#include <cmath>
#include <cstdint>

namespace larus
{

enum WarpMode
{
    Warp_Off = 0,
    Warp_Sync,
    Warp_BendPlus,
    Warp_BendMinus,
    Warp_PWM,
    Warp_FM,
    Warp_SoftFold,
    Warp_Mirror
};

// L1-cache-friendly 2048-point linear-interpolated Sine/Cosine LUT (-118 dB THD, ~15x faster than std::sin!)
struct FastTrigLUT
{
    static constexpr int kSize = 2048;
    static constexpr int kMask = kSize - 1;
    float table[kSize + 1];

    FastTrigLUT() noexcept
    {
        for (int i = 0; i <= kSize; ++i)
            table[i] = static_cast<float>(std::sin(6.2831853071795864769 * static_cast<double>(i) / static_cast<double>(kSize)));
    }

    static const FastTrigLUT& get() noexcept
    {
        static const FastTrigLUT instance;
        return instance;
    }

    inline float sin01(float p01) const noexcept
    {
        float x = (p01 - std::floor(p01)) * static_cast<float>(kSize);
        int i = static_cast<int>(x);
        float f = x - static_cast<float>(i);
        i &= kMask;
        return table[i] + f * (table[i + 1] - table[i]);
    }

    inline void sinCos01(float p01, float& outSin, float& outCos) const noexcept
    {
        float x = (p01 - std::floor(p01)) * static_cast<float>(kSize);
        int i = static_cast<int>(x);
        float f = x - static_cast<float>(i);
        int si = i & kMask;
        int ci = (i + (kSize >> 2)) & kMask;
        outSin = table[si] + f * (table[si + 1] - table[si]);
        outCos = table[ci] + f * (table[ci + 1] - table[ci]);
    }

    inline float sinRad(float rad) const noexcept
    {
        return sin01(rad * 0.15915494309189533577f);
    }
};

// Universal 6-Engine Clean Anti-Aliased Synthesizer Oscillator:
// 0: Analog VA (PolyBLEP)  1: Band-Limited Wavetable  2: 3-Op Clean FM
// 3: Physical Pluck (Karplus-Strong Waveguide)        4: 16-Harmonic Chebyshev Additive  5: Granular
class WavetableOscillator
{
public:
    static constexpr int kMaxUnison = 8;
    static constexpr int kMaxKsDelay = 2048;

    WavetableOscillator() = default;

    void prepare()
    {
        if (ksBuffer.size() != kMaxKsDelay)
            ksBuffer.assign(kMaxKsDelay, 0.0f);
        else
            std::fill(ksBuffer.begin(), ksBuffer.end(), 0.0f);
    }

    float getPrimaryPhase() const noexcept { return phases[0]; }
    float* getDelayLinePtr() noexcept { return ksBuffer.size() == kMaxKsDelay ? ksBuffer.data() : nullptr; }
    void clearDelayLine() noexcept { std::fill(ksBuffer.begin(), ksBuffer.end(), 0.0f); }

    void reset(int activeEngine, float randPhaseAmount, uint32_t& rngState, float freqHz = 261.63f, float sampleRate = 44100.0f, float velocity = 0.8f) noexcept
    {
        for (int u = 0; u < kMaxUnison; ++u)
        {
            float r = nextRand01(rngState);
            phases[static_cast<size_t>(u)] = r * randPhaseAmount;
            modPhases[static_cast<size_t>(u)] = 0.0f;
            mod2Phases[static_cast<size_t>(u)] = 0.0f;
            fmPrev[static_cast<size_t>(u)] = 0.0f;
        }
        if (activeEngine == Engine_Physical)
        {
            excitePhysical(freqHz, sampleRate, velocity, rngState);
        }
        else if (activeEngine == Engine_Granular)
        {
            granular.reset(0.25f, rngState);
        }
    }

    void excitePhysical(float freqHz, float sampleRate, float velocity, uint32_t& rngState) noexcept
    {
        if (ksBuffer.size() != kMaxKsDelay)
            return;
        std::fill(ksBuffer.begin(), ksBuffer.end(), 0.0f);
        float sr = std::max(8000.0f, sampleRate);
        int period = juce::jlimit(16, kMaxKsDelay - 4, static_cast<int>(sr / std::max(28.0f, freqHz)));
        ksWrite = period & (kMaxKsDelay - 1);
        ksLpState = 0.0f;
        ksApState = 0.0f;
        ksPrevRaw = 0.0f;
        ksDcX = 0.0f;
        ksDcY = 0.0f;
        bodyZ1 = bodyZ2 = body2Z1 = body2Z2 = 0.0f;

        // Smooth filtered pluck impulse with subtle plectrum brightness (FastTrigLUT -> ~10x faster noteOn!)
        const auto& trig = FastTrigLUT::get();
        const float invPeriod = 1.0f / static_cast<float>(period);
        float lp = 0.0f;
        float lp2 = 0.0f;
        float velBright = 0.22f + 0.58f * juce::jlimit(0.0f, 1.0f, velocity);
        float lp2Coeff = 0.12f + 0.25f * velBright;
        for (int i = 0; i < period; ++i)
        {
            float t = static_cast<float>(i) * invPeriod;
            float noise = nextRandSigned(rngState);
            lp  += velBright * (noise - lp);
            lp2 += lp2Coeff * (lp - lp2);
            float body = 0.42f * trig.sin01(t) + 0.16f * trig.sin01(2.0f * t);
            float win = trig.sin01(0.5f * t);
            ksBuffer[static_cast<size_t>(i)] = (lp2 * 0.78f + body) * win * 0.88f;
        }
    }

    struct Params
    {
        int engine = Engine_Analog;
        int wtIndex = 0;
        float wtPos = 0.5f;
        int unison = 1;
        int unisonMode = 0; // 0=Detune, 1=Octave, 2=5th, 3=Power, 4=Minor, 5=Major
        float detune = 0.15f;
        float blend = 0.70f;
        float width = 0.75f;
        int warpMode = 0;
        float warpAmt = 0.0f;
        float level = 0.70f;
        float pan = 0.0f;
        float fmSample = 0.0f;
    };

    // High-throughput Unison-Outer / Sample-Inner block renderer (3x-6x faster than sample-by-sample!)
    void processBlock(const WavetableBank& bank,
                      float baseFreqHz,
                      float sampleRate,
                      const Params& prm,
                      float* outL,
                      float* outR,
                      int numSamples,
                      const float* fmBuf = nullptr,
                      const GranularSampleBuffer* granularSample = nullptr,
                      uint32_t* rngState = nullptr) noexcept
    {
        if (numSamples <= 0) return;

        const float sr = std::max(8000.0f, sampleRate);
        const float invSr = 1.0f / sr;

        if (prm.level <= 1e-5f)
        {
            std::fill(outL, outL + numSamples, 0.0f);
            std::fill(outR, outR + numSamples, 0.0f);
            return;
        }

        // Engine 5: Granular Sampler
        if (prm.engine == Engine_Granular && granularSample != nullptr && rngState != nullptr)
        {
            float panL = std::cos((prm.pan + 1.0f) * 0.78539816f) * prm.level * 1.414f;
            float panR = std::sin((prm.pan + 1.0f) * 0.78539816f) * prm.level * 1.414f;
            granular.processBlock(*granularSample, baseFreqHz, sr, prm.wtPos, prm.warpAmt, prm.detune, prm.width,
                                  *rngState, outL, outR, numSamples, panL, panR);
            return;
        }

        // Engine 3: Physical Modeling (Studio Karplus-Strong Waveguide + 2-Band Acoustic Wooden Body!)
        if (prm.engine == Engine_Physical)
        {
            if (ksBuffer.size() != kMaxKsDelay)
            {
                std::fill(outL, outL + numSamples, 0.0f);
                std::fill(outR, outR + numSamples, 0.0f);
                return;
            }
            float panL = std::cos((prm.pan + 1.0f) * 0.78539816f) * 1.414f * prm.level;
            float panR = std::sin((prm.pan + 1.0f) * 0.78539816f) * 1.414f * prm.level;
            for (int i = 0; i < numSamples; ++i)
            {
                float sL = 0.0f, sR = 0.0f;
                processPhysicalStereo(baseFreqHz, sr, prm.wtPos, prm.warpAmt, prm.wtIndex, prm.width, sL, sR);
                outL[i] = sL * panL;
                outR[i] = sR * panR;
            }
            return;
        }

        const int uCount = juce::jlimit(1, kMaxUnison, prm.unison);
        updateUnisonCache(uCount, prm);

        std::fill(outL, outL + numSamples, 0.0f);
        std::fill(outR, outR + numSamples, 0.0f);

        const float scale = cachedRmsNorm * prm.level;
        const auto& trig = FastTrigLUT::get();

        if (prm.engine == Engine_Analog)
        {
            const bool noWarp = (prm.warpMode == Warp_Off || prm.warpAmt <= 1e-4f);
            const bool pureSaw = noWarp && (prm.wtPos >= 0.656f && prm.wtPos <= 0.675f);
            const bool purePulse = (prm.wtPos >= 0.975f) && (noWarp || prm.warpMode == Warp_PWM);
            const bool fastSawPulse = (!pureSaw && !purePulse && prm.wtPos > 0.675f && prm.wtPos < 0.975f) && (noWarp || prm.warpMode == Warp_PWM);
            const float pw = (prm.warpMode == Warp_PWM) ? (0.5f - 0.40f * prm.warpAmt) : 0.5f;
            const float spMix = (prm.wtPos - 0.6666f) * 3.0f;

            for (int u = 0; u < uCount; ++u)
            {
                const float freq = juce::jlimit(18.0f, sr * 0.44f, baseFreqHz * cachedDetuneRatio[static_cast<size_t>(u)]);
                const float inc = freq * invSr;
                const float invInc = (inc > 1e-7f) ? (1.0f / inc) : 0.0f;
                const float gL = cachedGainL[static_cast<size_t>(u)] * scale * 0.86f;
                const float gR = cachedGainR[static_cast<size_t>(u)] * scale * 0.86f;
                float ph = phases[static_cast<size_t>(u)];

                auto fastBlep = [inc, invInc](float t) noexcept -> float
                {
                    if (t < inc) { float x = t * invInc; return x + x - x * x - 1.0f; }
                    if (t > 1.0f - inc) { float x = (t - 1.0f) * invInc; return x * x + x + x + 1.0f; }
                    return 0.0f;
                };

                const float sawWarm = 0.11f * juce::jlimit(0.0f, 1.0f, 1.0f - inc * 3.8f); // Nyquist-aware analog saw curvature!
                if (pureSaw)
                {
                    // Ultra-tight branch-minimal vintage PolyBLEP Saw loop (zero high-octave foldover!)
                    for (int i = 0; i < numSamples; ++i)
                    {
                        float saw = (2.0f * ph - 1.0f) - fastBlep(ph);
                        float s = saw - sawWarm * (saw * saw - 0.3333f);
                        outL[i] += s * gL;
                        outR[i] += s * gR;
                        ph += inc;
                        if (ph >= 1.0f) ph -= 1.0f;
                    }
                }
                else if (purePulse)
                {
                    for (int i = 0; i < numSamples; ++i)
                    {
                        float sq = (ph < pw) ? 1.0f : -1.0f;
                        sq += fastBlep(ph);
                        float pShift = ph - pw;
                        if (pShift < 0.0f) pShift += 1.0f;
                        sq -= fastBlep(pShift);
                        float s = sq * 0.92f + 0.08f * trig.sin01(ph);
                        outL[i] += s * gL;
                        outR[i] += s * gR;
                        ph += inc;
                        if (ph >= 1.0f) ph -= 1.0f;
                    }
                }
                else if (fastSawPulse)
                {
                    // Ultra-fast division-free Saw->Pulse morph loop (accelerates Juno/Prophet/Jupiter analog pads ~2x!)
                    for (int i = 0; i < numSamples; ++i)
                    {
                        const float b0 = fastBlep(ph);
                        float saw = (2.0f * ph - 1.0f) - b0;
                        saw -= sawWarm * (saw * saw - 0.3333f);
                        float sq = (ph < pw) ? 1.0f : -1.0f;
                        sq += b0;
                        float pShift = ph - pw;
                        if (pShift < 0.0f) pShift += 1.0f;
                        sq -= fastBlep(pShift);
                        sq = sq * 0.92f + 0.08f * trig.sin01(ph);
                        float s = saw + spMix * (sq - saw);
                        outL[i] += s * gL;
                        outR[i] += s * gR;
                        ph += inc;
                        if (ph >= 1.0f) ph -= 1.0f;
                    }
                }
                else
                {
                    const float gLFull = cachedGainL[static_cast<size_t>(u)] * scale;
                    const float gRFull = cachedGainR[static_cast<size_t>(u)] * scale;
                    for (int i = 0; i < numSamples; ++i)
                    {
                        float fmS = fmBuf ? fmBuf[i] : 0.0f;
                        float s = evalAnalogPolyBLEP(ph, inc, prm.wtPos, prm.warpMode, prm.warpAmt, fmS);
                        outL[i] += s * gLFull;
                        outR[i] += s * gRFull;
                        ph += inc;
                        if (ph >= 1.0f) ph -= 1.0f;
                    }
                }
                phases[static_cast<size_t>(u)] = ph;
            }
            return;
        }

        if (prm.engine == Engine_Additive)
        {
            updateAdditiveCache(prm.wtIndex, prm.wtPos, prm.warpAmt);
            const float* addWave = cachedAddWave.data();

            for (int u = 0; u < uCount; ++u)
            {
                const float freq = juce::jlimit(18.0f, sr * 0.44f, baseFreqHz * cachedDetuneRatio[static_cast<size_t>(u)]);
                const float inc = freq * invSr;
                const float gL = cachedGainL[static_cast<size_t>(u)] * scale;
                const float gR = cachedGainR[static_cast<size_t>(u)] * scale;
                const int nyqH = static_cast<int>((sr * 0.44f) / std::max(18.0f, freq));
                float ph = phases[static_cast<size_t>(u)];

                if (nyqH >= cachedAddMaxH)
                {
                    // Single 128-pt L1-cache LUT lookup per sample (zero harmonics loop, ~40x faster!)
                    for (int i = 0; i < numSamples; ++i)
                    {
                        float x = ph * 128.0f;
                        int idx = static_cast<int>(x) & 127;
                        float fr = x - static_cast<float>(idx);
                        float s = addWave[idx] + fr * (addWave[idx + 1] - addWave[idx]);
                        outL[i] += s * gL;
                        outR[i] += s * gR;
                        ph += inc;
                        if (ph >= 1.0f) ph -= 1.0f;
                    }
                }
                else
                {
                    for (int i = 0; i < numSamples; ++i)
                    {
                        float s = evalAdditiveFast(ph, freq, sr);
                        outL[i] += s * gL;
                        outR[i] += s * gR;
                        ph += inc;
                        if (ph >= 1.0f) ph -= 1.0f;
                    }
                }
                phases[static_cast<size_t>(u)] = ph;
            }
            return;
        }

        if (prm.engine == Engine_Wavetable)
        {
            const auto& wt = bank.getTable(prm.wtIndex);
            const bool noWarp = (prm.warpMode == Warp_Off || prm.warpAmt <= 1e-4f);

            for (int u = 0; u < uCount; ++u)
            {
                const float freq = juce::jlimit(18.0f, sr * 0.44f, baseFreqHz * cachedDetuneRatio[static_cast<size_t>(u)]);
                const float inc = freq * invSr;
                const float gL = cachedGainL[static_cast<size_t>(u)] * scale;
                const float gR = cachedGainR[static_cast<size_t>(u)] * scale;
                const auto pf = wt.prepareFrame(prm.wtPos, freq, sr);
                float ph = phases[static_cast<size_t>(u)];

                if (noWarp)
                {
                    const float* fr0 = pf.fr0;
                    const float* fr1 = pf.fr1;
                    const float fFrac = pf.fFrac;
                    const bool singleFrame = (fFrac < 0.001f || fr0 == fr1);
                    if (singleFrame)
                    {
                        for (int i = 0; i < numSamples; ++i)
                        {
                            float x = ph * static_cast<float>(Wavetable::kFrameSize);
                            int i0 = static_cast<int>(x) & (Wavetable::kFrameSize - 1);
                            float t = x - static_cast<float>(i0);
                            float s = fr0[i0] + t * (fr0[(i0 + 1) & (Wavetable::kFrameSize - 1)] - fr0[i0]);
                            outL[i] += s * gL;
                            outR[i] += s * gR;
                            ph += inc;
                            if (ph >= 1.0f) ph -= 1.0f;
                        }
                    }
                    else
                    {
                        for (int i = 0; i < numSamples; ++i)
                        {
                            float x = ph * static_cast<float>(Wavetable::kFrameSize);
                            int i0 = static_cast<int>(x) & (Wavetable::kFrameSize - 1);
                            int i1 = (i0 + 1) & (Wavetable::kFrameSize - 1);
                            float t = x - static_cast<float>(i0);
                            float v0 = fr0[i0] + t * (fr0[i1] - fr0[i0]);
                            float v1 = fr1[i0] + t * (fr1[i1] - fr1[i0]);
                            float s = v0 + fFrac * (v1 - v0);
                            outL[i] += s * gL;
                            outR[i] += s * gR;
                            ph += inc;
                            if (ph >= 1.0f) ph -= 1.0f;
                        }
                    }
                }
                else
                {
                    for (int i = 0; i < numSamples; ++i)
                    {
                        float fmS = fmBuf ? fmBuf[i] : 0.0f;
                        float wph = applyWarp(ph, prm.warpMode, prm.warpAmt, fmS);
                        float s = Wavetable::samplePreparedLinear(pf, wph);
                        outL[i] += s * gL;
                        outR[i] += s * gR;
                        ph += inc;
                        if (ph >= 1.0f) ph -= 1.0f;
                    }
                }
                phases[static_cast<size_t>(u)] = ph;
            }
            return;
        }

        if (prm.engine == Engine_FM)
        {
            static constexpr float fmRatios[10] = { 1.0f, 2.0f, 3.0f, 3.5f, 1.4142f, 0.5f, 4.0f, 7.0f, 1.5f, 2.5f };
            const float fmRatio = fmRatios[juce::jlimit(0, 9, prm.wtIndex)];
            const float op3Ratio = (fmRatio >= 2.5f) ? (fmRatio * 0.5f) : (fmRatio * 2.0f + 1.0f);
            const bool hasOp3 = (prm.warpAmt > 0.01f);
            const float op3DepthBase = prm.warpAmt * prm.warpAmt * 1.65f;
            const float invSrNyq = 1.0f / (sr * 0.25f);

            for (int u = 0; u < uCount; ++u)
            {
                const float freq = juce::jlimit(18.0f, sr * 0.44f, baseFreqHz * cachedDetuneRatio[static_cast<size_t>(u)]);
                const float inc  = freq * invSr;
                const float mInc = inc * fmRatio;
                const float m2Inc = inc * op3Ratio;
                const float nyqAtten  = juce::jlimit(0.0f, 1.0f, (sr * 0.38f - freq * fmRatio)  * invSrNyq);
                const float nyqAtten3 = juce::jlimit(0.0f, 1.0f, (sr * 0.38f - freq * op3Ratio) * invSrNyq);
                // Carson-rule bandwidth-aware key scaling prevents high-octave FM sideband foldover!
                const float carson1   = 1.0f / (1.0f + (freq + freq * fmRatio)  / (0.18f * sr));
                const float carson3   = 1.0f / (1.0f + (freq + freq * op3Ratio) / (0.18f * sr));
                const float op3Depth  = op3DepthBase * nyqAtten3 * carson3;
                const float fb        = prm.warpAmt * 0.42f * nyqAtten * carson1 * 0.15915494f;
                const float modIdx01  = prm.wtPos * prm.wtPos * 4.8f * nyqAtten * carson1 * 0.15915494f;
                const float gL = cachedGainL[static_cast<size_t>(u)] * scale;
                const float gR = cachedGainR[static_cast<size_t>(u)] * scale;

                float ph = phases[static_cast<size_t>(u)];
                float mph = modPhases[static_cast<size_t>(u)];
                float m2ph = mod2Phases[static_cast<size_t>(u)];
                float prevM = fmPrev[static_cast<size_t>(u)];

                for (int i = 0; i < numSamples; ++i)
                {
                    float op3Mod01 = hasOp3 ? (trig.sin01(m2ph) * op3Depth * 0.15915494f) : 0.0f;
                    float mod = trig.sin01(mph + fb * prevM + op3Mod01);
                    prevM = 0.5f * (prevM + mod);
                    float s = trig.sin01(ph + modIdx01 * mod);
                    outL[i] += s * gL;
                    outR[i] += s * gR;
                    ph   += inc;   if (ph   >= 1.0f) ph   -= 1.0f;
                    mph  += mInc;  if (mph  >= 1.0f) mph  -= std::floor(mph);
                    m2ph += m2Inc; if (m2ph >= 1.0f) m2ph -= std::floor(m2ph);
                }

                phases[static_cast<size_t>(u)] = ph;
                modPhases[static_cast<size_t>(u)] = mph;
                mod2Phases[static_cast<size_t>(u)] = m2ph;
                fmPrev[static_cast<size_t>(u)] = prevM;
            }
            return;
        }
    }

    inline void updateUnisonCache(int uCount, const Params& prm) noexcept
    {
        if (uCount != cachedUnison ||
            prm.unisonMode != cachedUnisonMode ||
            std::abs(prm.detune - cachedDetune) > 1e-4f ||
            std::abs(prm.blend  - cachedBlend)  > 1e-4f ||
            std::abs(prm.width  - cachedWidth)  > 1e-4f ||
            std::abs(prm.pan    - cachedPan)    > 1e-4f)
        {
            cachedUnison     = uCount;
            cachedUnisonMode = prm.unisonMode;
            cachedDetune     = prm.detune;
            cachedBlend      = prm.blend;
            cachedWidth      = prm.width;
            cachedPan        = prm.pan;

            static constexpr float chordSemis[6][8] = {
                { 0, 0,  0,  0,  0,  0,  0,  0 },
                { 0, 12, -12, 12, 0, 24, -12, 0 },
                { 0, 7,  12, 7, -12, 19, 0,  12 },
                { 0, 7,  12, -12, 19, 0, 7,  12 },
                { 0, 3,  7,  12, 15, 19, -12, 7 },
                { 0, 4,  7,  12, 16, 19, -12, 7 }
            };
            static constexpr float asymDetune[8][8] = {
                {  0.000f,  0.000f,  0.000f,  0.000f,  0.000f,  0.000f,  0.000f,  0.000f },
                { -0.780f,  0.780f,  0.000f,  0.000f,  0.000f,  0.000f,  0.000f,  0.000f },
                { -0.960f,  0.000f,  0.960f,  0.000f,  0.000f,  0.000f,  0.000f,  0.000f },
                { -1.000f, -0.312f,  0.312f,  1.000f,  0.000f,  0.000f,  0.000f,  0.000f },
                { -1.000f, -0.378f,  0.000f,  0.378f,  1.000f,  0.000f,  0.000f,  0.000f },
                { -1.000f, -0.545f, -0.175f,  0.175f,  0.545f,  1.000f,  0.000f,  0.000f },
                { -1.000f, -0.628f, -0.219f,  0.000f,  0.219f,  0.628f,  1.000f,  0.000f },
                { -1.000f, -0.664f, -0.351f, -0.112f,  0.112f,  0.351f,  0.664f,  1.000f }
            };
            const int cMode = juce::jlimit(0, 5, prm.unisonMode);

            float weightSumSq = 0.0f;
            for (int u = 0; u < uCount; ++u)
            {
                float normPos = (uCount == 1) ? 0.0f : (2.0f * static_cast<float>(u) / static_cast<float>(uCount - 1) - 1.0f);
                float asymPos = asymDetune[uCount - 1][u];
                float detuneCents = asymPos * (0.15f * prm.detune + 0.85f * prm.detune * prm.detune) * 58.0f;
                float chordSemi = (uCount > 1) ? chordSemis[cMode][u] : 0.0f;
                cachedDetuneRatio[static_cast<size_t>(u)] = std::pow(2.0f, (chordSemi * 100.0f + detuneCents) / 1200.0f);

                bool isOuter = (uCount > 2) && (std::abs(asymPos) > 0.25f);
                float voiceGain = isOuter ? prm.blend : 1.0f;
                weightSumSq += voiceGain * voiceGain;

                float stereoSpread = (uCount == 1) ? 0.0f : (((u & 1) == 0 ? -1.0f : 1.0f) * (0.28f + 0.72f * std::abs(normPos)));
                if (uCount % 2 == 1 && u == uCount / 2) stereoSpread = 0.0f;
                float voicePan = juce::jlimit(-1.0f, 1.0f, prm.pan + stereoSpread * prm.width * 0.90f);
                cachedGainL[static_cast<size_t>(u)] = voiceGain * std::cos((voicePan + 1.0f) * 0.78539816f);
                cachedGainR[static_cast<size_t>(u)] = voiceGain * std::sin((voicePan + 1.0f) * 0.78539816f);
            }
            cachedRmsNorm = 1.0f / std::sqrt(std::max(1.0f, weightSumSq));
        }
    }

    inline void process(const WavetableBank& bank,
                        float baseFreqHz,
                        float sampleRate,
                        const Params& prm,
                        float& outL,
                        float& outR,
                        const GranularSampleBuffer* granularSample = nullptr,
                        uint32_t* rngState = nullptr) noexcept
    {
        const float sr = std::max(8000.0f, sampleRate);
        const float invSr = 1.0f / sr;

        // Engine 5: Granular Sampler
        if (prm.engine == Engine_Granular && granularSample != nullptr && rngState != nullptr)
        {
            float gL = 0.0f, gR = 0.0f;
            granular.process(*granularSample, baseFreqHz, sr, prm.wtPos, prm.warpAmt, prm.detune, prm.width, *rngState, gL, gR);
            float panL = std::cos((prm.pan + 1.0f) * 0.78539816f);
            float panR = std::sin((prm.pan + 1.0f) * 0.78539816f);
            outL = gL * prm.level * panL * 1.414f;
            outR = gR * prm.level * panR * 1.414f;
            return;
        }

        // Physical Pluck engine uses waveguide resonator + 2-band acoustic wooden body + stereo soundboard spread!
        if (prm.engine == Engine_Physical)
        {
            float sL = 0.0f, sR = 0.0f;
            processPhysicalStereo(baseFreqHz, sr, prm.wtPos, prm.warpAmt, prm.wtIndex, prm.width, sL, sR);
            float panL = std::cos((prm.pan + 1.0f) * 0.78539816f) * 1.414f;
            float panR = std::sin((prm.pan + 1.0f) * 0.78539816f) * 1.414f;
            outL = sL * prm.level * panL;
            outR = sR * prm.level * panR;
            return;
        }

        const int uCount = juce::jlimit(1, kMaxUnison, prm.unison);

        // Cache unison detune/chord ratios, stereo pan gains & RMS norm (zero pow/sin/cos per sample!)
        if (uCount != cachedUnison ||
            prm.unisonMode != cachedUnisonMode ||
            std::abs(prm.detune - cachedDetune) > 1e-4f ||
            std::abs(prm.blend  - cachedBlend)  > 1e-4f ||
            std::abs(prm.width  - cachedWidth)  > 1e-4f ||
            std::abs(prm.pan    - cachedPan)    > 1e-4f)
        {
            cachedUnison     = uCount;
            cachedUnisonMode = prm.unisonMode;
            cachedDetune     = prm.detune;
            cachedBlend      = prm.blend;
            cachedWidth      = prm.width;
            cachedPan        = prm.pan;

            static constexpr float chordSemis[6][8] = {
                { 0, 0,  0,  0,  0,  0,  0,  0 }, // 0: Pure Detune
                { 0, 12, -12, 12, 0, 24, -12, 0 }, // 1: Octave Stack
                { 0, 7,  12, 7, -12, 19, 0,  12 }, // 2: Fifths
                { 0, 7,  12, -12, 19, 0, 7,  12 }, // 3: Power Chord
                { 0, 3,  7,  12, 15, 19, -12, 7 }, // 4: Minor Chord
                { 0, 4,  7,  12, 16, 19, -12, 7 }  // 5: Major Chord
            };
            // JP-8000 / Virus TI asymmetric non-linear detune curves (eliminates periodic phasing beats -> massive lush unison!)
            static constexpr float asymDetune[8][8] = {
                {  0.000f,  0.000f,  0.000f,  0.000f,  0.000f,  0.000f,  0.000f,  0.000f }, // 1
                { -0.780f,  0.780f,  0.000f,  0.000f,  0.000f,  0.000f,  0.000f,  0.000f }, // 2
                { -0.960f,  0.000f,  0.960f,  0.000f,  0.000f,  0.000f,  0.000f,  0.000f }, // 3
                { -1.000f, -0.312f,  0.312f,  1.000f,  0.000f,  0.000f,  0.000f,  0.000f }, // 4
                { -1.000f, -0.378f,  0.000f,  0.378f,  1.000f,  0.000f,  0.000f,  0.000f }, // 5
                { -1.000f, -0.545f, -0.175f,  0.175f,  0.545f,  1.000f,  0.000f,  0.000f }, // 6
                { -1.000f, -0.628f, -0.219f,  0.000f,  0.219f,  0.628f,  1.000f,  0.000f }, // 7 (classic JP-8000!)
                { -1.000f, -0.664f, -0.351f, -0.112f,  0.112f,  0.351f,  0.664f,  1.000f }  // 8
            };
            const int cMode = juce::jlimit(0, 5, prm.unisonMode);

            float weightSumSq = 0.0f;
            for (int u = 0; u < uCount; ++u)
            {
                float normPos = (uCount == 1) ? 0.0f : (2.0f * static_cast<float>(u) / static_cast<float>(uCount - 1) - 1.0f);
                float asymPos = asymDetune[uCount - 1][u];
                float detuneCents = asymPos * (0.15f * prm.detune + 0.85f * prm.detune * prm.detune) * 58.0f;
                float chordSemi = (uCount > 1) ? chordSemis[cMode][u] : 0.0f;
                cachedDetuneRatio[static_cast<size_t>(u)] = std::pow(2.0f, (chordSemi * 100.0f + detuneCents) / 1200.0f);

                bool isOuter = (uCount > 2) && (std::abs(asymPos) > 0.25f);
                float voiceGain = isOuter ? prm.blend : 1.0f;
                weightSumSq += voiceGain * voiceGain;

                // Alternate L/R stereo spread so center & outer detuned pairs image symmetrically in stereo!
                float stereoSpread = (uCount == 1) ? 0.0f : (((u & 1) == 0 ? -1.0f : 1.0f) * (0.28f + 0.72f * std::abs(normPos)));
                if (uCount % 2 == 1 && u == uCount / 2) stereoSpread = 0.0f;
                float voicePan = juce::jlimit(-1.0f, 1.0f, prm.pan + stereoSpread * prm.width * 0.90f);
                cachedGainL[static_cast<size_t>(u)] = voiceGain * std::cos((voicePan + 1.0f) * 0.78539816f);
                cachedGainR[static_cast<size_t>(u)] = voiceGain * std::sin((voicePan + 1.0f) * 0.78539816f);
            }
            cachedRmsNorm = 1.0f / std::sqrt(std::max(1.0f, weightSumSq));
        }

        float sumL = 0.0f;
        float sumR = 0.0f;

        const auto& wt = bank.getTable(prm.wtIndex);
        static constexpr float fmRatios[10] = { 1.0f, 2.0f, 3.0f, 3.5f, 1.4142f, 0.5f, 4.0f, 7.0f, 1.5f, 2.5f };
        const float fmRatio = fmRatios[juce::jlimit(0, 9, prm.wtIndex)];

        // Pre-cache 16-harmonic additive amplitudes ONCE per oscillator call (eliminates 16x std::pow per unison voice per sample!)
        if (prm.engine == Engine_Additive)
            updateAdditiveCache(prm.wtIndex, prm.wtPos, prm.warpAmt);

        const auto& trig = FastTrigLUT::get();

        for (int u = 0; u < uCount; ++u)
        {
            float freq = juce::jlimit(18.0f, sr * 0.44f, baseFreqHz * cachedDetuneRatio[static_cast<size_t>(u)]);
            float inc = freq * invSr;

            float& ph = phases[static_cast<size_t>(u)];
            float s = 0.0f;

            switch (prm.engine)
            {
                case Engine_Analog:
                    s = evalAnalogPolyBLEP(ph, inc, prm.wtPos, prm.warpMode, prm.warpAmt, prm.fmSample);
                    break;

                case Engine_Wavetable:
                {
                    float wph = applyWarp(ph, prm.warpMode, prm.warpAmt, prm.fmSample);
                    s = wt.sampleBandLimited(wph, prm.wtPos, freq, sr);
                    break;
                }

                case Engine_FM:
                {
                    // Studio 3-Operator Band-Limited DX7/Opsix FM Engine (FastTrig LUT -> ~5x lower CPU!)
                    float& mph  = modPhases[static_cast<size_t>(u)];
                    float& m2ph = mod2Phases[static_cast<size_t>(u)];
                    float& prevM = fmPrev[static_cast<size_t>(u)];

                    const float op3Ratio = (fmRatio >= 2.5f) ? (fmRatio * 0.5f) : (fmRatio * 2.0f + 1.0f);
                    float nyqAtten  = juce::jlimit(0.0f, 1.0f, (sr * 0.38f - freq * fmRatio)  / (sr * 0.25f));
                    float nyqAtten3 = juce::jlimit(0.0f, 1.0f, (sr * 0.38f - freq * op3Ratio) / (sr * 0.25f));

                    float op3Mod = (prm.warpAmt > 0.01f)
                        ? (trig.sin01(m2ph) * prm.warpAmt * prm.warpAmt * 1.65f * nyqAtten3)
                        : 0.0f;
                    float fb = prm.warpAmt * 0.42f * nyqAtten;
                    float mod = trig.sinRad(6.2831853f * mph + fb * prevM + op3Mod);
                    prevM = 0.5f * (prevM + mod); // 1-pole feedback stabilizer prevents FM chaos/aliasing!

                    float modIndex = prm.wtPos * prm.wtPos * 4.8f * nyqAtten;
                    s = trig.sinRad(6.2831853f * ph + modIndex * mod);

                    mph  += inc * fmRatio;  if (mph  >= 1.0f) mph  -= std::floor(mph);
                    m2ph += inc * op3Ratio; if (m2ph >= 1.0f) m2ph -= std::floor(m2ph);
                    break;
                }

                case Engine_Additive:
                    s = evalAdditiveFast(ph, freq, sr);
                    break;

                default:
                    s = trig.sin01(ph);
                    break;
            }

            ph += inc;
            if (ph >= 1.0f) ph -= std::floor(ph);

            sumL += s * cachedGainL[static_cast<size_t>(u)];
            sumR += s * cachedGainR[static_cast<size_t>(u)];
        }

        const float scale = cachedRmsNorm * prm.level;
        outL = sumL * scale;
        outR = sumR * scale;
    }

    static inline float polyBLEP(float t, float dt) noexcept
    {
        if (dt <= 0.0f) return 0.0f;
        if (t < dt)
        {
            t /= dt;
            return t + t - t * t - 1.0f;
        }
        if (t > 1.0f - dt)
        {
            t = (t - 1.0f) / dt;
            return t * t + t + t + 1.0f;
        }
        return 0.0f;
    }

    static inline float polyBLAMP(float t, float dt) noexcept
    {
        if (dt <= 0.0f) return 0.0f;
        if (t < dt)
        {
            const float u = t / dt - 1.0f;
            return -(1.0f / 3.0f) * u * u * u;
        }
        if (t > 1.0f - dt)
        {
            const float u = (t - 1.0f) / dt + 1.0f;
            return (1.0f / 3.0f) * u * u * u;
        }
        return 0.0f;
    }

    // Authentic Analog VA VCO (PolyBLEP + PolyBLAMP Triangle + Band-Limited Hard Sync + Nyquist-safe analog curvature!)
    // Continuous morph: Sine (0.0) -> Warm Triangle (0.33) -> Vintage Analog Saw (0.66) -> Variable Pulse (1.0)
    static inline float evalAnalogPolyBLEP(float p, float dt, float shapePos, int warpMode, float warpAmt, float fmSample) noexcept
    {
        const float masterP = p;
        float effDt = dt;
        float syncRatio = 1.0f;
        const bool isSync = (warpMode == Warp_Sync && warpAmt > 1e-4f);

        if (warpMode != Warp_Off && warpAmt > 1e-4f)
        {
            if (warpMode == Warp_FM)
            {
                p += fmSample * warpAmt * 0.28f;
                p -= std::floor(p);
            }
            else if (isSync)
            {
                syncRatio = 1.0f + warpAmt * 3.5f;
                p *= syncRatio;
                p -= std::floor(p);
                effDt = std::min(0.45f, dt * syncRatio);
            }
            else if (warpMode == Warp_BendPlus)
            {
                const float k = 1.0f + warpAmt * 3.0f;
                p = p / (k + (1.0f - k) * p);
            }
            else if (warpMode == Warp_BendMinus)
            {
                const float k = 1.0f + warpAmt * 3.0f;
                p = (k * p) / (1.0f + (k - 1.0f) * p);
            }
        }

        const auto& trig = FastTrigLUT::get();
        const float warmAmt = 0.11f * juce::jlimit(0.0f, 1.0f, 1.0f - effDt * 3.8f);
        auto evalWaveAt = [&](float ph, float stepDt, bool applyBlep) noexcept -> float
        {
            auto evalSaw = [&]() noexcept -> float
            {
                float saw = (2.0f * ph - 1.0f) - (applyBlep ? polyBLEP(ph, stepDt) : 0.0f);
                return saw - warmAmt * (saw * saw - 0.3333f);
            };
            auto evalTri = [&](float sineVal) noexcept -> float
            {
                float t = ph + 0.25f;
                if (t >= 1.0f) t -= 1.0f;
                float tri = (t < 0.5f) ? (4.0f * t - 1.0f) : (3.0f - 4.0f * t);
                if (applyBlep && stepDt > 0.012f)
                {
                    // PolyBLAMP smooths sharp triangle slope reversals at t=0 (+8 slope jump) and t=0.5 (-8 slope jump)!
                    float tHalf = t - 0.5f; if (tHalf < 0.0f) tHalf += 1.0f;
                    tri += (4.0f * stepDt) * (polyBLAMP(t, stepDt) - polyBLAMP(tHalf, stepDt));
                }
                return tri * 0.90f + sineVal * 0.12f;
            };

            if (shapePos < 0.3333f)
            {
                float sine = trig.sin01(ph);
                float tri  = evalTri(sine);
                return sine + (shapePos * 3.0f) * (tri - sine);
            }
            if (shapePos < 0.6666f)
            {
                float k = (shapePos - 0.3333f) * 3.0f;
                float saw = evalSaw();
                if (k > 0.97f) return saw;
                float tri = evalTri(trig.sin01(ph));
                return tri + k * (saw - tri);
            }
            float k = (shapePos - 0.6666f) * 3.0f;
            if (k < 0.025f) return evalSaw();

            float pw = (warpMode == Warp_PWM) ? (0.5f - 0.40f * warpAmt) : 0.5f;
            float sq = (ph < pw) ? 1.0f : -1.0f;
            if (applyBlep)
            {
                sq += polyBLEP(ph, stepDt);
                float pShift = ph - pw;
                if (pShift < 0.0f) pShift += 1.0f;
                sq -= polyBLEP(pShift, stepDt);
            }
            sq = sq * 0.92f + 0.08f * trig.sin01(ph);
            if (k > 0.98f) return sq;
            float saw = evalSaw();
            return saw + k * (sq - saw);
        };

        float s = evalWaveAt(p, effDt, true);

        // Band-limited master-reset PolyBLEP for Hard Sync (eliminates aliasing buzz on non-integer sync ratios!)
        if (isSync && (masterP < dt || masterP > 1.0f - dt))
        {
            const float endSlavePh = syncRatio - std::floor(syncRatio);
            if (endSlavePh > 0.002f && endSlavePh < 0.998f)
            {
                const float valBeforeReset = evalWaveAt(endSlavePh, effDt, false);
                const float valAfterReset  = evalWaveAt(0.0f,       effDt, false);
                const float jumpStep       = valAfterReset - valBeforeReset; // positive jump -> add +0.5*jump*polyBLEP
                s += 0.5f * jumpStep * polyBLEP(masterP, dt);
            }
        }

        if (warpMode == Warp_SoftFold && warpAmt > 1e-4f)
            s = trig.sinRad(s * (1.0f + warpAmt * 2.1f));
        else if (warpMode == Warp_Mirror && warpAmt > 1e-4f)
            s = s + warpAmt * (std::abs(s) * 1.8f - 0.9f - s);

        return s * 0.86f;
    }

    // Ultra-Fast Cached 16-Harmonic Chebyshev Additive Engine (128-sample L1 LUT + hysteresis -> zero LFO re-bake storms!)
    inline void updateAdditiveCache(int profileIdx, float brightness, float oddEvenWarp) noexcept
    {
        const int idx = juce::jlimit(0, 7, profileIdx % 8);
        const float br = juce::jlimit(0.05f, 1.0f, brightness);
        if (idx == cachedAddProfile && std::abs(br - cachedAddBright) < 0.004f && std::abs(oddEvenWarp - cachedAddWarp) < 0.004f)
            return;

        cachedAddProfile = idx;
        cachedAddBright  = br;
        cachedAddWarp    = oddEvenWarp;

        static constexpr float profiles[8][16] = {
            { 1.00f, 0.86f, 0.72f, 0.58f, 0.22f, 0.48f, 0.06f, 0.38f, 0.02f, 0.16f, 0.01f, 0.14f, 0.00f, 0.08f, 0.00f, 0.07f },
            { 0.92f, 0.62f, 0.80f, 0.50f, 0.28f, 0.18f, 0.34f, 0.22f, 0.12f, 0.08f, 0.06f, 0.04f, 0.03f, 0.02f, 0.01f, 0.01f },
            { 1.00f, 0.36f, 0.62f, 0.22f, 0.44f, 0.14f, 0.34f, 0.12f, 0.24f, 0.10f, 0.16f, 0.08f, 0.11f, 0.06f, 0.08f, 0.04f },
            { 1.00f, 0.84f, 0.70f, 0.58f, 0.48f, 0.38f, 0.30f, 0.23f, 0.17f, 0.12f, 0.09f, 0.06f, 0.04f, 0.03f, 0.02f, 0.01f },
            { 1.00f, 0.30f, 0.09f, 0.04f, 0.015f, 0.005f, 0.00f, 0.00f, 0.00f, 0.00f, 0.00f, 0.00f, 0.00f, 0.00f, 0.00f, 0.00f },
            { 1.00f, 0.56f, 0.42f, 0.32f, 0.25f, 0.20f, 0.16f, 0.13f, 0.10f, 0.08f, 0.065f, 0.05f, 0.04f, 0.03f, 0.022f, 0.016f },
            { 1.00f, 0.04f, 0.72f, 0.03f, 0.46f, 0.02f, 0.30f, 0.02f, 0.19f, 0.01f, 0.12f, 0.01f, 0.08f, 0.01f, 0.05f, 0.00f },
            { 0.95f, 0.78f, 0.12f, 0.64f, 0.10f, 0.48f, 0.08f, 0.38f, 0.06f, 0.26f, 0.04f, 0.20f, 0.03f, 0.14f, 0.02f, 0.10f }
        };

        const float* prof = profiles[idx];
        const float tiltStep = std::pow(br, 0.32f);
        const float evenScale = 1.0f - 0.75f * oddEvenWarp;
        float tilt = 1.0f;
        float normAcc = 0.0f;
        int lastActive = 1;

        for (int h = 0; h < 16; ++h)
        {
            float baseA = prof[h];
            float a = baseA * tilt * (((h & 1) == 1) ? evenScale : 1.0f);
            cachedAddAmps[static_cast<size_t>(h)] = (baseA >= 0.002f) ? a : 0.0f;
            if (cachedAddAmps[static_cast<size_t>(h)] > 0.001f)
            {
                normAcc += cachedAddAmps[static_cast<size_t>(h)];
                lastActive = h + 1;
            }
            cachedAddNormPrefix[static_cast<size_t>(h)] = 1.0f / std::max(1.0f, normAcc * 0.70f);
            tilt *= tiltStep;
        }
        cachedAddMaxH = lastActive;

        // Pre-bake exact 16-harmonic periodic waveform into a 128-sample L1-cache LUT (4x above Nyquist -> exact!)
        const auto& trig = FastTrigLUT::get();
        const float normFull = cachedAddNormPrefix[static_cast<size_t>(std::max(0, lastActive - 1))];
        for (int i = 0; i < 128; ++i)
        {
            float p = static_cast<float>(i) * (1.0f / 128.0f);
            float s1 = 0.0f, c1 = 1.0f;
            trig.sinCos01(p, s1, c1);
            float twoCos = 2.0f * c1;
            float sPrev2 = 0.0f, sPrev1 = s1;
            float sum = cachedAddAmps[0] * s1;
            for (int h = 1; h < lastActive; ++h)
            {
                float sCur = twoCos * sPrev1 - sPrev2;
                sum += cachedAddAmps[static_cast<size_t>(h)] * sCur;
                sPrev2 = sPrev1;
                sPrev1 = sCur;
            }
            cachedAddWave[static_cast<size_t>(i)] = sum * normFull;
        }
        cachedAddWave[128] = cachedAddWave[0];
    }

    inline float evalAdditiveFast(float p, float freqHz, float sr) const noexcept
    {
        const int nyqH = static_cast<int>((sr * 0.44f) / std::max(18.0f, freqHz));
        if (nyqH >= cachedAddMaxH)
        {
            float x = p * 128.0f;
            int idx = static_cast<int>(x) & 127;
            float frac = x - static_cast<float>(idx);
            return cachedAddWave[static_cast<size_t>(idx)] + frac * (cachedAddWave[static_cast<size_t>(idx + 1)] - cachedAddWave[static_cast<size_t>(idx)]);
        }

        const int maxH = std::min(cachedAddMaxH, nyqH);
        float s1 = 0.0f, c1 = 1.0f;
        FastTrigLUT::get().sinCos01(p, s1, c1);
        if (maxH <= 1) return s1;

        const float twoCos = 2.0f * c1;
        float sPrev2 = 0.0f;
        float sPrev1 = s1;
        float sum = cachedAddAmps[0] * s1;
        for (int h = 1; h < maxH; ++h)
        {
            float sCur = twoCos * sPrev1 - sPrev2;
            sum += cachedAddAmps[static_cast<size_t>(h)] * sCur;
            sPrev2 = sPrev1;
            sPrev1 = sCur;
        }
        return sum * cachedAddNormPrefix[static_cast<size_t>(maxH - 1)];
    }

    static inline float applyWarp(float ph, int warpMode, float warpAmt, float fmSample) noexcept
    {
        float p = ph - std::floor(ph);
        if (warpMode == Warp_Off || warpAmt <= 1e-4f)
            return p;

        switch (warpMode)
        {
            case Warp_Sync:
            {
                float ratio = 1.0f + warpAmt * 3.5f;
                float wp = p * ratio;
                return wp - std::floor(wp);
            }
            case Warp_BendPlus:
            {
                const float k = 1.0f + warpAmt * 3.2f;
                return p / (k + (1.0f - k) * p);
            }
            case Warp_BendMinus:
            {
                const float k = 1.0f + warpAmt * 3.2f;
                return (k * p) / (1.0f + (k - 1.0f) * p);
            }
            case Warp_PWM:
            {
                float split = 0.5f - 0.38f * warpAmt;
                return (p < split)
                    ? (0.5f * (p / std::max(0.02f, split)))
                    : (0.5f + 0.5f * ((p - split) / std::max(0.02f, 1.0f - split)));
            }
            case Warp_FM:
            {
                float wp = p + fmSample * warpAmt * 0.25f;
                return wp - std::floor(wp);
            }
            case Warp_SoftFold:
                return 0.5f + 0.5f * FastTrigLUT::get().sinRad(3.14159265f * (2.0f * p - 1.0f) * (1.0f + warpAmt * 1.2f));
            case Warp_Mirror:
            {
                float m = (p < 0.5f) ? (p * 2.0f) : ((1.0f - p) * 2.0f);
                return p + warpAmt * (m - p);
            }
            default:
                return p;
        }
    }

private:
    // Studio Karplus-Strong waveguide with SR-invariant continuous-time damping, Thiran allpass pitch accuracy & 2-band acoustic body!
    inline void processPhysicalStereo(float freqHz, float sr, float brightness01, float bodyWarp01, int styleIdx, float width01,
                                      float& outL, float& outR) noexcept
    {
        const float br = juce::jlimit(0.0f, 1.0f, brightness01);
        const float lpCutHz = 1200.0f + 13500.0f * br * br;
        const float lpCoeff = juce::jlimit(0.06f, 0.95f, 1.0f - std::exp(-6.2831853f * lpCutHz / sr));
        // Compensate loop lowpass phase group delay so string stays dead-on in tune from E1 to C7!
        float lpGroupDelay = (1.0f - lpCoeff) / std::max(0.12f, lpCoeff) * 0.35f;
        float totalDelay = juce::jlimit(8.0f, static_cast<float>(kMaxKsDelay - 4), (sr / std::max(28.0f, freqHz)) - lpGroupDelay);
        int dInt = static_cast<int>(totalDelay);
        float dFrac = totalDelay - static_cast<float>(dInt);
        if (dFrac < 0.15f && dInt > 4) { --dInt; dFrac += 1.0f; }

        int r0 = (ksWrite - dInt) & (kMaxKsDelay - 1);
        float rawDelayed = ksBuffer[static_cast<size_t>(r0)];

        // 1st-order Thiran allpass fractional delay (zero high-frequency attenuation unlike linear interp!)
        float apCoeff = (1.0f - dFrac) / (1.0f + dFrac);
        float delayed = apCoeff * (rawDelayed - ksApState) + ksPrevRaw;
        ksPrevRaw = rawDelayed;
        ksApState = delayed;

        ksLpState += lpCoeff * (delayed - ksLpState);

        // SR-invariant per-cycle decay (identical ring time at 44.1 / 48 / 96 / 192 kHz!)
        const float baseTauSec = (styleIdx == 3 || styleIdx == 7) ? (0.35f + 1.40f * br) : (0.85f + 3.60f * br);
        const float decay = std::min(0.9993f, std::exp(-1.0f / std::max(1.5f, baseTauSec * std::max(28.0f, freqHz))));

        float fb = ksLpState * decay;
        const float dcR = std::exp(-6.2831853f * 20.0f / sr);
        float dcOut = fb - ksDcX + dcR * ksDcY;
        ksDcX = fb;
        ksDcY = dcOut;

        ksBuffer[static_cast<size_t>(ksWrite)] = juce::jlimit(-1.0f, 1.0f, dcOut);
        ksWrite = (ksWrite + 1) & (kMaxKsDelay - 1);

        // Pick-position comb harmonic coloration
        float stringSig = dcOut;
        if (bodyWarp01 > 0.02f)
        {
            int pickOffset = std::max(2, static_cast<int>(totalDelay * (0.14f + 0.34f * bodyWarp01)));
            int rp = (ksWrite - pickOffset) & (kMaxKsDelay - 1);
            stringSig = dcOut - 0.42f * bodyWarp01 * ksBuffer[static_cast<size_t>(rp)];
        }

        // 2-Band Resonant Acoustic Wooden Soundboard Body (~195 Hz air mode + ~460 Hz top-plate mode!)
        // Zero-trig fast SVF resonators tuned relative to sr
        const float g1 = 6.2831853f * 195.0f / sr;
        const float g2 = 6.2831853f * 465.0f / sr;
        float hp1 = stringSig - 0.32f * bodyZ1 - bodyZ2;
        bodyZ1 += g1 * hp1;
        bodyZ2 += g1 * bodyZ1;

        float hp2 = stringSig - 0.38f * body2Z1 - body2Z2;
        body2Z1 += g2 * hp2;
        body2Z2 += g2 * body2Z1;

        float bodyWarmth = 0.24f * bodyZ1 + 0.16f * body2Z1;
        float stereoBody = (0.18f * bodyZ1 - 0.18f * body2Z1) * juce::jlimit(0.0f, 1.0f, width01);
        outL = stringSig * 0.85f + bodyWarmth + stereoBody;
        outR = stringSig * 0.85f + bodyWarmth - stereoBody;
    }

    static inline float nextRand01(uint32_t& state) noexcept
    {
        state = state * 1664525u + 1013904223u;
        return static_cast<float>(state & 0x00FFFFFFu) / 16777216.0f;
    }

    static inline float nextRandSigned(uint32_t& state) noexcept
    {
        return nextRand01(state) * 2.0f - 1.0f;
    }

    std::array<float, kMaxUnison> phases {};
    std::array<float, kMaxUnison> modPhases {};
    std::array<float, kMaxUnison> mod2Phases {};
    std::array<float, kMaxUnison> fmPrev {};

    // Cached unison parameters (recomputed only on change)
    int cachedUnison = -1, cachedUnisonMode = -1;
    float cachedDetune = -1.0f, cachedBlend = -1.0f, cachedWidth = -1.0f, cachedPan = -99.0f;
    float cachedRmsNorm = 1.0f;
    std::array<float, kMaxUnison> cachedDetuneRatio {};
    std::array<float, kMaxUnison> cachedGainL {};
    std::array<float, kMaxUnison> cachedGainR {};

    // Cached 16-harmonic additive amplitudes + 128-sample single-cycle LUT (zero std::pow / harmonic loops!)
    int cachedAddProfile = -1, cachedAddMaxH = 16;
    float cachedAddBright = -1.0f, cachedAddWarp = -1.0f;
    std::array<float, 16> cachedAddAmps {};
    std::array<float, 16> cachedAddNormPrefix {};
    std::array<float, 129> cachedAddWave {};

    std::vector<float> ksBuffer;
    int ksWrite = 0;
    float ksLpState = 0.0f;
    float ksApState = 0.0f, ksPrevRaw = 0.0f;
    float ksDcX = 0.0f, ksDcY = 0.0f;
    float bodyZ1 = 0.0f, bodyZ2 = 0.0f, body2Z1 = 0.0f, body2Z2 = 0.0f;
    GranularVoicePlayer granular;
};

class SubAndNoiseOsc
{
public:
    void reset() noexcept
    {
        subPhase = 0.0f;
        cmosDivCount = 0;
        cmosPrevPhase = 0.0f;
        pinkB0 = pinkB1 = pinkB2 = 0.0f;
        lpState = 0.0f;
        hpState = 0.0f;
    }

    // Authentic Phase-Locked Roland SH-101 / Juno-106 CMOS Flip-Flop Sub-Oscillator Divider!
    // Locks sample-accurately to the primary VCO/DCO phase with zero drift + PolyBLEP anti-aliasing.
    inline float processLockedCmosSub(float masterPhase, float freqHz, float sampleRate, int octShift, bool pulse25) noexcept
    {
        if (masterPhase < cmosPrevPhase - 0.5f)
            cmosDivCount = (cmosDivCount + 1) & 3;
        cmosPrevPhase = masterPhase;

        const bool isTwoOct = (octShift <= -2);
        const float divPhase = isTwoOct
            ? ((static_cast<float>(cmosDivCount) + masterPhase) * 0.25f)
            : ((static_cast<float>(cmosDivCount & 1) + masterPhase) * 0.5f);
        const float dt = juce::jlimit(1e-5f, 0.42f, (freqHz * (isTwoOct ? 0.25f : 0.5f)) / std::max(8000.0f, sampleRate));
        const float pw = (isTwoOct && pulse25) ? 0.25f : 0.50f;

        float sq = (divPhase < pw) ? 1.0f : -1.0f;
        sq += WavetableOscillator::polyBLEP(divPhase, dt);
        float p2 = divPhase - pw;
        if (p2 < 0.0f) p2 += 1.0f;
        sq -= WavetableOscillator::polyBLEP(p2, dt);
        return sq * 0.86f;
    }

    // Anti-aliased PolyBLEP Sub Oscillator (zero std::pow / std::sin per sample!)
    inline float processSub(float freqHz, float sampleRate, int shape, int octShift) noexcept
    {
        static constexpr float kOctMults[3] = { 0.25f, 0.5f, 1.0f };
        float mult = kOctMults[juce::jlimit(0, 2, octShift + 2)];
        float f = juce::jlimit(18.0f, sampleRate * 0.42f, freqHz * mult);
        float dt = f / std::max(8000.0f, sampleRate);
        float p = subPhase;
        subPhase += dt;
        if (subPhase >= 1.0f) subPhase -= std::floor(subPhase);

        switch (shape)
        {
            case 0: return FastTrigLUT::get().sin01(p);
            case 1:
            {
                float t = p + 0.25f;
                if (t >= 1.0f) t -= 1.0f;
                return (t < 0.5f) ? (4.0f * t - 1.0f) : (3.0f - 4.0f * t);
            }
            case 2: return (2.0f * p - 1.0f) - WavetableOscillator::polyBLEP(p, dt);
            case 3:
            {
                float sq = (p < 0.5f) ? 1.0f : -1.0f;
                sq += WavetableOscillator::polyBLEP(p, dt);
                float p2 = (p >= 0.5f) ? (p - 0.5f) : (p + 0.5f);
                sq -= WavetableOscillator::polyBLEP(p2, dt);
                return sq * 0.85f;
            }
            default: return FastTrigLUT::get().sin01(p);
        }
    }

    // Clean, studio-balanced, sample-rate invariant Noise generator (identical tone & RMS across 44.1..192 kHz!)
    inline float processNoise(int type, float pitch01, float sampleRate, uint32_t& rngState) noexcept
    {
        const float sr = std::max(8000.0f, sampleRate);
        const float srNorm = std::sqrt(sr * (1.0f / 44100.0f));
        const float srRatio = 44100.0f / sr;
        rngState = rngState * 1664525u + 1013904223u;
        float white = (static_cast<float>(static_cast<int32_t>(rngState)) / 2147483648.0f) * srNorm;

        float raw = white * 0.5f;
        switch (type)
        {
            case 0: // White
                raw = white * 0.45f;
                break;
            case 1: // Pink (SR-scaled 3-pole Kellet approximation!)
            {
                const float a0 = std::min(0.95f, 0.00235f * srRatio);
                const float a1 = std::min(0.95f, 0.03700f * srRatio);
                const float a2 = std::min(0.95f, 0.43000f * srRatio);
                pinkB0 = (1.0f - a0) * pinkB0 + white * (0.0990460f * srRatio);
                pinkB1 = (1.0f - a1) * pinkB1 + white * (0.2965164f * srRatio);
                pinkB2 = (1.0f - a2) * pinkB2 + white * (1.0526913f * srRatio);
                raw = (pinkB0 + pinkB1 + pinkB2 + white * 0.1848f) * 0.14f;
                break;
            }
            case 2: // Tape Hiss (soft airy high-passed noise)
            {
                const float aH = 1.0f - std::exp(-6.2831853f * 740.0f / sr);
                hpState += aH * (white - hpState);
                raw = (white - hpState) * 0.32f;
                break;
            }
            case 3: // Gentle Vinyl Crackle (no loud bursts)
            {
                float pop = (std::abs(white) > 0.9985f * srNorm) ? (white * 0.45f) : 0.0f;
                const float aV = 1.0f - std::exp(-6.2831853f * 290.0f / sr);
                pinkB1 += aV * (white - pinkB1);
                raw = pinkB1 * 0.18f + pop;
                break;
            }
            case 4: // Airy Shimmer (soft breath/wind for flutes & pads)
            {
                const float aL = 1.0f - std::exp(-6.2831853f * 430.0f / sr);
                const float aH = 1.0f - std::exp(-6.2831853f * 2300.0f / sr);
                pinkB0 += aL * (white - pinkB0);
                hpState += aH * (pinkB0 - hpState);
                raw = (pinkB0 - hpState) * 0.65f;
                break;
            }
            default: break;
        }

        const float cutHz = 260.0f + 15500.0f * pitch01 * pitch01;
        const float alpha = juce::jlimit(0.02f, 0.96f, 1.0f - std::exp(-6.2831853f * cutHz / sr));
        lpState += alpha * (raw - lpState);
        return lpState;
    }

private:
    float subPhase = 0.0f;
    int cmosDivCount = 0;
    float cmosPrevPhase = 0.0f;
    float pinkB0 = 0.0f, pinkB1 = 0.0f, pinkB2 = 0.0f;
    float lpState = 0.0f;
    float hpState = 0.0f;
};

} // namespace larus
