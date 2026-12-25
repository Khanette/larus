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

// Universal 5-Engine Clean Anti-Aliased Synthesizer Oscillator:
// 0: Analog VA (PolyBLEP)  1: Band-Limited Wavetable  2: 2-Op Clean FM
// 3: Physical Pluck (Karplus-Strong Waveguide)        4: Additive / Organ / Choir
class WavetableOscillator
{
public:
    static constexpr int kMaxUnison = 8;
    static constexpr int kMaxKsDelay = 2048;

    WavetableOscillator() : ksBuffer(kMaxKsDelay, 0.0f) {}

    void reset(float randPhaseAmount, uint32_t& rngState, float freqHz = 261.63f, float sampleRate = 44100.0f, float velocity = 0.8f) noexcept
    {
        for (int u = 0; u < kMaxUnison; ++u)
        {
            float r = nextRand01(rngState);
            phases[static_cast<size_t>(u)] = r * randPhaseAmount;
            modPhases[static_cast<size_t>(u)] = 0.0f;
            mod2Phases[static_cast<size_t>(u)] = 0.0f;
            fmPrev[static_cast<size_t>(u)] = 0.0f;
        }
        excitePhysical(freqHz, sampleRate, velocity, rngState);
        granular.reset(0.25f, rngState);
    }

    void excitePhysical(float freqHz, float sampleRate, float velocity, uint32_t& rngState) noexcept
    {
        std::fill(ksBuffer.begin(), ksBuffer.end(), 0.0f);
        float sr = std::max(8000.0f, sampleRate);
        int period = juce::jlimit(16, kMaxKsDelay - 4, static_cast<int>(sr / std::max(28.0f, freqHz)));
        ksWrite = period & (kMaxKsDelay - 1);
        ksLpState = 0.0f;
        ksApState = 0.0f;
        ksDcX = 0.0f;
        ksDcY = 0.0f;
        bodyZ1 = bodyZ2 = body2Z1 = body2Z2 = 0.0f;

        // Smooth filtered pluck impulse with subtle plectrum brightness (zero harsh DC or broadband click!)
        float lp = 0.0f;
        float lp2 = 0.0f;
        float velBright = 0.22f + 0.58f * juce::jlimit(0.0f, 1.0f, velocity);
        for (int i = 0; i < period; ++i)
        {
            float t = static_cast<float>(i) / static_cast<float>(period);
            float noise = nextRandSigned(rngState);
            lp  += velBright * (noise - lp);
            lp2 += (0.12f + 0.25f * velBright) * (lp - lp2);
            // Blend warm fundamental + 2nd harmonic + finger-pluck exciter for authentic acoustic richness
            float body = 0.42f * std::sin(6.2831853f * t) + 0.16f * std::sin(12.5663706f * t);
            float win = std::sin(3.14159265f * t);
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
                    // Studio 3-Operator Band-Limited DX7/Opsix FM Engine:
                    // Op3 (harmonic sparkle / sub-harmonic modulator driven by warpAmt) -> Op2 (main modulator) -> Op1 (carrier)!
                    float& mph  = modPhases[static_cast<size_t>(u)];
                    float& m2ph = mod2Phases[static_cast<size_t>(u)];
                    float& prevM = fmPrev[static_cast<size_t>(u)];

                    const float op3Ratio = (fmRatio >= 2.5f) ? (fmRatio * 0.5f) : (fmRatio * 2.0f + 1.0f);
                    float nyqAtten  = juce::jlimit(0.0f, 1.0f, (sr * 0.38f - freq * fmRatio)  / (sr * 0.25f));
                    float nyqAtten3 = juce::jlimit(0.0f, 1.0f, (sr * 0.38f - freq * op3Ratio) / (sr * 0.25f));

                    float op3Mod = (prm.warpAmt > 0.01f)
                        ? (std::sin(6.2831853f * m2ph) * prm.warpAmt * prm.warpAmt * 1.65f * nyqAtten3)
                        : 0.0f;
                    float fb = prm.warpAmt * 0.42f * nyqAtten;
                    float mod = std::sin(6.2831853f * mph + fb * prevM + op3Mod);
                    prevM = 0.5f * (prevM + mod); // 1-pole feedback stabilizer prevents FM chaos/aliasing!

                    float modIndex = prm.wtPos * prm.wtPos * 4.8f * nyqAtten;
                    s = std::sin(6.2831853f * ph + modIndex * mod);

                    mph  += inc * fmRatio;  if (mph  >= 1.0f) mph  -= std::floor(mph);
                    m2ph += inc * op3Ratio; if (m2ph >= 1.0f) m2ph -= std::floor(m2ph);
                    break;
                }

                case Engine_Additive:
                    s = evalAdditive(ph, freq, sr, prm.wtIndex, prm.wtPos, prm.warpAmt);
                    break;

                default:
                    s = std::sin(6.2831853f * ph);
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

    // Authentic Analog VA VCO (PolyBLEP + warm capacitor curvature + full Warp support!)
    // Continuous morph: Sine (0.0) -> Warm Triangle (0.33) -> Vintage Analog Saw (0.66) -> Variable Pulse (1.0)
    static inline float evalAnalogPolyBLEP(float p, float dt, float shapePos, int warpMode, float warpAmt, float fmSample) noexcept
    {
        float effDt = dt;
        if (warpMode == Warp_FM && warpAmt > 1e-4f)
        {
            p += fmSample * warpAmt * 0.28f;
            p -= std::floor(p);
        }
        else if (warpMode == Warp_Sync && warpAmt > 1e-4f)
        {
            float ratio = 1.0f + warpAmt * 3.5f;
            p *= ratio;
            p -= std::floor(p);
            effDt = std::min(0.45f, dt * ratio);
        }
        else if (warpMode == Warp_BendPlus && warpAmt > 1e-4f)
        {
            p = std::pow(p, 1.0f + warpAmt * 2.2f);
        }
        else if (warpMode == Warp_BendMinus && warpAmt > 1e-4f)
        {
            p = std::pow(p, 1.0f / (1.0f + warpAmt * 2.2f));
        }

        float sine = std::sin(6.2831853f * p);
        float tri  = 1.0f - 4.0f * std::abs(std::round(p - 0.25f) - (p - 0.25f));
        // Subtle vintage core-triangle warmth (gentle 2nd/3rd rounding like Prophet/Juno)
        tri = tri * 0.90f + sine * 0.12f;

        float saw = 2.0f * p - 1.0f;
        saw -= polyBLEP(p, effDt);
        // Authentic analog VCO saw capacitor curvature (gives creamy low-mid weight & slight even-harmonic richness!)
        saw = saw - 0.11f * (saw * saw - 0.3333f);

        float pw = (warpMode == Warp_PWM) ? (0.5f - 0.40f * warpAmt) : 0.5f;
        float sq = (p < pw) ? 1.0f : -1.0f;
        sq += polyBLEP(p, effDt);
        float pShift = p - pw;
        if (pShift < 0.0f) pShift += 1.0f;
        sq -= polyBLEP(pShift, effDt);
        // Subtle vintage pulse slope warmth
        sq = sq * 0.92f + 0.08f * sine;

        float s = 0.0f;
        if (shapePos < 0.3333f)
        {
            float k = shapePos * 3.0f;
            s = sine + k * (tri - sine);
        }
        else if (shapePos < 0.6666f)
        {
            float k = (shapePos - 0.3333f) * 3.0f;
            s = tri + k * (saw - tri);
        }
        else
        {
            float k = (shapePos - 0.6666f) * 3.0f;
            s = saw + k * (sq - saw);
        }

        if (warpMode == Warp_SoftFold && warpAmt > 1e-4f)
            s = std::sin(s * (1.0f + warpAmt * 2.1f));
        else if (warpMode == Warp_Mirror && warpAmt > 1e-4f)
            s = s + warpAmt * (std::abs(s) * 1.8f - 0.9f - s);

        return s * 0.86f;
    }

    // Rich Band-Limited 16-Harmonic Additive Organ / Choir / Ensemble / Brass Engine
    static inline float evalAdditive(float p, float freqHz, float sr, int profileIdx, float brightness, float oddEvenWarp) noexcept
    {
        // Profiles: 0=Hammond Organ, 1=Warm Choir, 2=Glass Bell, 3=Symp Brass, 4=Pure Flute, 5=Lush Strings, 6=Clarinet, 7=Octave Shimmer
        static constexpr float profiles[8][16] = {
            { 1.00f, 0.86f, 0.72f, 0.58f, 0.22f, 0.48f, 0.06f, 0.38f, 0.02f, 0.16f, 0.01f, 0.14f, 0.00f, 0.08f, 0.00f, 0.07f }, // Organ
            { 0.92f, 0.62f, 0.80f, 0.50f, 0.28f, 0.18f, 0.34f, 0.22f, 0.12f, 0.08f, 0.06f, 0.04f, 0.03f, 0.02f, 0.01f, 0.01f }, // Choir
            { 1.00f, 0.36f, 0.62f, 0.22f, 0.44f, 0.14f, 0.34f, 0.12f, 0.24f, 0.10f, 0.16f, 0.08f, 0.11f, 0.06f, 0.08f, 0.04f }, // Glass Bell
            { 1.00f, 0.84f, 0.70f, 0.58f, 0.48f, 0.38f, 0.30f, 0.23f, 0.17f, 0.12f, 0.09f, 0.06f, 0.04f, 0.03f, 0.02f, 0.01f }, // Brass
            { 1.00f, 0.30f, 0.09f, 0.04f, 0.015f, 0.005f, 0.00f, 0.00f, 0.00f, 0.00f, 0.00f, 0.00f, 0.00f, 0.00f, 0.00f, 0.00f }, // Flute
            { 1.00f, 0.56f, 0.42f, 0.32f, 0.25f, 0.20f, 0.16f, 0.13f, 0.10f, 0.08f, 0.065f, 0.05f, 0.04f, 0.03f, 0.022f, 0.016f }, // Strings
            { 1.00f, 0.04f, 0.72f, 0.03f, 0.46f, 0.02f, 0.30f, 0.02f, 0.19f, 0.01f, 0.12f, 0.01f, 0.08f, 0.01f, 0.05f, 0.00f }, // Clarinet (odd)
            { 0.95f, 0.78f, 0.12f, 0.64f, 0.10f, 0.48f, 0.08f, 0.38f, 0.06f, 0.26f, 0.04f, 0.20f, 0.03f, 0.14f, 0.02f, 0.10f }  // Shimmer (octaves)
        };

        const float* prof = profiles[juce::jlimit(0, 7, profileIdx % 8)];
        float nyq = sr * 0.44f;
        float sum = 0.0f;
        float ampNorm = 0.0f;

        for (int h = 1; h <= 16; ++h)
        {
            if (freqHz * static_cast<float>(h) >= nyq) break;
            float baseA = prof[h - 1];
            if (baseA < 0.002f) continue;

            float tilt = (h == 1) ? 1.0f : std::pow(juce::jlimit(0.05f, 1.0f, brightness), 0.32f * static_cast<float>(h - 1));
            float oddBoost = ((h & 1) == 0) ? (1.0f - 0.75f * oddEvenWarp) : 1.0f;
            float a = baseA * tilt * oddBoost;
            sum += a * std::sin(6.2831853f * static_cast<float>(h) * p);
            ampNorm += a;
        }
        return (ampNorm > 0.001f) ? (sum / std::max(1.0f, ampNorm * 0.70f)) : std::sin(6.2831853f * p);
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
                return std::pow(p, 1.0f + warpAmt * 2.5f);
            case Warp_BendMinus:
                return std::pow(p, 1.0f / (1.0f + warpAmt * 2.5f));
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
                return 0.5f + 0.5f * std::sin(3.14159265f * (2.0f * p - 1.0f) * (1.0f + warpAmt * 1.2f));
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
    // Studio Karplus-Strong waveguide with Thiran allpass pitch accuracy + 2-band acoustic wooden soundboard body!
    inline void processPhysicalStereo(float freqHz, float sr, float brightness01, float bodyWarp01, int styleIdx, float width01,
                                      float& outL, float& outR) noexcept
    {
        float lpCoeff = 0.14f + 0.80f * juce::jlimit(0.0f, 1.0f, brightness01);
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

        float decay = 0.9935f + 0.0058f * juce::jlimit(0.0f, 1.0f, brightness01);
        if (styleIdx == 3 || styleIdx == 7) decay = 0.986f + 0.011f * brightness01; // Marimba/Kalimba shorter decay

        float fb = ksLpState * decay;
        float dcOut = fb - ksDcX + 0.995f * ksDcY;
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
        pinkB0 = pinkB1 = pinkB2 = 0.0f;
        lpState = 0.0f;
        hpState = 0.0f;
    }

    // Anti-aliased PolyBLEP Sub Oscillator
    inline float processSub(float freqHz, float sampleRate, int shape, int octShift) noexcept
    {
        float f = juce::jlimit(18.0f, sampleRate * 0.42f, freqHz * std::pow(2.0f, static_cast<float>(octShift)));
        float dt = f / std::max(8000.0f, sampleRate);
        float p = subPhase;
        subPhase += dt;
        if (subPhase >= 1.0f) subPhase -= std::floor(subPhase);

        switch (shape)
        {
            case 0: return std::sin(6.2831853f * p);
            case 1: return 1.0f - 4.0f * std::abs(std::round(p - 0.25f) - (p - 0.25f));
            case 2: return (2.0f * p - 1.0f) - WavetableOscillator::polyBLEP(p, dt);
            case 3:
            {
                float sq = (p < 0.5f) ? 1.0f : -1.0f;
                sq += WavetableOscillator::polyBLEP(p, dt);
                float p2 = (p >= 0.5f) ? (p - 0.5f) : (p + 0.5f);
                sq -= WavetableOscillator::polyBLEP(p2, dt);
                return sq * 0.85f;
            }
            default: return std::sin(6.2831853f * p);
        }
    }

    // Clean, studio-balanced Noise generator (no harsh clipping spikes!)
    inline float processNoise(int type, float pitch01, float /*sampleRate*/, uint32_t& rngState) noexcept
    {
        rngState = rngState * 1664525u + 1013904223u;
        float white = (static_cast<float>(static_cast<int32_t>(rngState)) / 2147483648.0f);

        float raw = white * 0.5f;
        switch (type)
        {
            case 0: // White
                raw = white * 0.45f;
                break;
            case 1: // Pink
                pinkB0 = 0.99765f * pinkB0 + white * 0.0990460f;
                pinkB1 = 0.96300f * pinkB1 + white * 0.2965164f;
                pinkB2 = 0.57000f * pinkB2 + white * 1.0526913f;
                raw = (pinkB0 + pinkB1 + pinkB2 + white * 0.1848f) * 0.14f;
                break;
            case 2: // Tape Hiss (soft airy high-passed noise)
                hpState = 0.90f * hpState + 0.10f * white;
                raw = (white - hpState) * 0.32f;
                break;
            case 3: // Gentle Vinyl Crackle (no loud bursts)
            {
                float pop = (std::abs(white) > 0.9985f) ? (white * 0.45f) : 0.0f;
                pinkB1 = 0.96f * pinkB1 + 0.04f * white;
                raw = pinkB1 * 0.18f + pop;
                break;
            }
            case 4: // Airy Shimmer (soft breath/wind for flutes & pads)
                pinkB0 = 0.94f * pinkB0 + 0.06f * white;
                hpState = 0.72f * hpState + 0.28f * pinkB0;
                raw = (pinkB0 - hpState) * 0.65f;
                break;
            default: break;
        }

        float alpha = 0.04f + 0.85f * pitch01 * pitch01;
        lpState += alpha * (raw - lpState);
        return lpState;
    }

private:
    float subPhase = 0.0f;
    float pinkB0 = 0.0f, pinkB1 = 0.0f, pinkB2 = 0.0f;
    float lpState = 0.0f;
    float hpState = 0.0f;
};

} // namespace larus
