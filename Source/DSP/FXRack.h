#pragma once
#include <juce_dsp/juce_dsp.h>
#include "ProDSPModules.h"
#include <array>
#include <vector>
#include <cmath>
#include <algorithm>

namespace larus
{

// Valhalla / Lexicon-Inspired 8-Channel Modulated Hadamard FDN Concert Hall Reverb
// Zero metallic Freeverb ringing! Features 18ms pre-delay, 4-stage input diffusion,
// 8 mutually-prime modulated delay lines, unitary 8x8 Hadamard matrix, HF damping & 115Hz mud cleaner.
class StudioHallReverb
{
public:
    void prepare(double sampleRate)
    {
        sr = static_cast<float>(std::max(8000.0, sampleRate));
        const float srScale = juce::jlimit(0.5f, 5.0f, sr / 44100.0f);

        auto nextPow2 = [](int v) -> int
        {
            int p = 64;
            while (p < v) p <<= 1;
            return p;
        };

        // 18 ms Pre-Delay
        preDelaySamples = std::max(16, static_cast<int>(sr * 0.018f));
        preBufSize = nextPow2(preDelaySamples + 32);
        preMask = preBufSize - 1;
        preBufL.assign(static_cast<size_t>(preBufSize), 0.0f);
        preBufR.assign(static_cast<size_t>(preBufSize), 0.0f);
        preWrite = 0;

        // 4 Cascaded Stereo Input Allpass Diffusers
        static constexpr int kDiffBaseL[4] = { 142, 211, 317, 449 };
        static constexpr int kDiffBaseR[4] = { 157, 229, 347, 479 };
        for (int i = 0; i < 4; ++i)
        {
            diffLenL[i] = std::max(16, static_cast<int>(kDiffBaseL[i] * srScale));
            diffLenR[i] = std::max(16, static_cast<int>(kDiffBaseR[i] * srScale));
            diffBufL[i].assign(static_cast<size_t>(diffLenL[i]), 0.0f);
            diffBufR[i].assign(static_cast<size_t>(diffLenR[i]), 0.0f);
            diffIdxL[i] = diffIdxR[i] = 0;
        }

        // 8 Mutually Prime FDN Tank Lines (30 ms .. 72 ms at 44.1 kHz -> ultra-dense lush hall!)
        static constexpr int kFdnBase[8] = { 1321, 1559, 1787, 2029, 2281, 2543, 2819, 3109 };
        for (int c = 0; c < 8; ++c)
        {
            fdnBaseDelay[c] = std::max(64.0f, static_cast<float>(kFdnBase[c]) * srScale);
            int sz = nextPow2(static_cast<int>(fdnBaseDelay[c]) + 96);
            fdnMask[c] = sz - 1;
            fdnBuf[c].assign(static_cast<size_t>(sz), 0.0f);
            fdnWrite[c] = 0;
            fdnLp[c] = 0.0f;
            fdnHp[c] = 0.0f;
            fdnLfoPh[c] = static_cast<float>(c) * 0.125f;
        }
    }

    void reset() noexcept
    {
        std::fill(preBufL.begin(), preBufL.end(), 0.0f);
        std::fill(preBufR.begin(), preBufR.end(), 0.0f);
        for (int i = 0; i < 4; ++i)
        {
            std::fill(diffBufL[i].begin(), diffBufL[i].end(), 0.0f);
            std::fill(diffBufR[i].begin(), diffBufR[i].end(), 0.0f);
        }
        for (int c = 0; c < 8; ++c)
        {
            std::fill(fdnBuf[c].begin(), fdnBuf[c].end(), 0.0f);
            fdnLp[c] = fdnHp[c] = 0.0f;
        }
    }

    void processStereo(float* chL, float* chR, int numSamples,
                       float size01, float damp01, float width01, float mix01,
                       bool springMode = false) noexcept
    {
        if (preBufSize <= 0 || numSamples <= 0) return;

        // Unitary FDN feedback gain (0.42 tight room -> 0.89 huge cathedral hall, always strictly < 1.0!)
        const float sz = juce::jlimit(0.05f, 0.98f, size01);
        const float fb = springMode
            ? (0.46f + 0.36f * std::pow(sz, 0.72f))
            : (0.40f + 0.49f * std::pow(sz, 0.72f));

        // High-frequency damping inside tank (spring mode focuses warm metallic midrange ~4.5 kHz + 240 Hz low-cut!)
        const float dampHz = springMode
            ? (1800.0f + (1.0f - juce::jlimit(0.0f, 1.0f, damp01)) * 3400.0f)
            : (1200.0f + (1.0f - juce::jlimit(0.0f, 1.0f, damp01)) * 10500.0f);
        const float lpAlpha = juce::jlimit(0.08f, 0.92f, 1.0f - std::exp(-6.2831853f * dampHz / sr));
        // 115 Hz gentle high-pass (or 240 Hz authentic dual-spring tank low-cut on ARP 2600!)
        const float hpAlpha = 1.0f - std::exp(-6.2831853f * (springMode ? 240.0f : 115.0f) / sr);

        // Subtle quadrature tank pitch modulation (~0.45..0.75 Hz, +/-10 samples -> Valhalla silk!)
        const float modDepthSamp = (sr / 44100.0f) * (4.0f + 7.0f * sz);
        static constexpr float kLfoHz[8] = { 0.41f, 0.49f, 0.57f, 0.63f, 0.71f, 0.53f, 0.67f, 0.45f };
        float lfoInc[8];
        for (int c = 0; c < 8; ++c) lfoInc[c] = kLfoHz[c] / sr;

        const float dryG = 1.0f - mix01 * 0.38f;
        const float wetG = mix01 * 0.78f;
        const float w    = juce::jlimit(0.0f, 1.0f, width01);
        static constexpr float kDiffG[4] = { 0.62f, 0.58f, 0.54f, 0.50f };
        constexpr float invSqrt8 = 0.35355339f;

        // Update slow 0.41..0.71 Hz quadrature tank LFOs every 16 samples with linear ramp (16x fewer sin/floor ops!)
        float curMod[8];
        float modStep[8];
        auto computeModBlock = [&]() noexcept
        {
            for (int c = 0; c < 8; ++c)
            {
                float m0 = fastSin01(fdnLfoPh[c]) * modDepthSamp;
                fdnLfoPh[c] += lfoInc[c] * 16.0f;
                if (fdnLfoPh[c] >= 1.0f) fdnLfoPh[c] -= 1.0f;
                float m1 = fastSin01(fdnLfoPh[c]) * modDepthSamp;
                curMod[c]  = m0;
                modStep[c] = (m1 - m0) * 0.0625f;
            }
        };

        for (int i = 0; i < numSamples; ++i)
        {
            if ((i & 15) == 0)
                computeModBlock();

            const float inL = chL[i];
            const float inR = chR[i];

            // 1. 18ms Pre-Delay
            preBufL[static_cast<size_t>(preWrite)] = inL;
            preBufR[static_cast<size_t>(preWrite)] = inR;
            int pr = (preWrite - preDelaySamples) & preMask;
            float dL = preBufL[static_cast<size_t>(pr)];
            float dR = preBufR[static_cast<size_t>(pr)];
            preWrite = (preWrite + 1) & preMask;

            // 2. 4-Stage Cascaded Stereo Allpass Diffusers
            for (int s = 0; s < 4; ++s)
            {
                float g = kDiffG[s];
                float bufOutL = diffBufL[s][static_cast<size_t>(diffIdxL[s])];
                float vL = dL - g * bufOutL;
                diffBufL[s][static_cast<size_t>(diffIdxL[s])] = vL;
                dL = bufOutL + g * vL;
                if (++diffIdxL[s] >= diffLenL[s]) diffIdxL[s] = 0;

                float bufOutR = diffBufR[s][static_cast<size_t>(diffIdxR[s])];
                float vR = dR - g * bufOutR;
                diffBufR[s][static_cast<size_t>(diffIdxR[s])] = vR;
                dR = bufOutR + g * vR;
                if (++diffIdxR[s] >= diffLenR[s]) diffIdxR[s] = 0;
            }

            // 3. Read 8 Modulated FDN Delay Lines + Damping & Mud Cleaner
            float t[8];
            const float szScale = springMode ? (0.34f + 0.22f * sz) : (0.65f + 0.35f * sz);
            for (int c = 0; c < 8; ++c)
            {
                float del = fdnBaseDelay[c] * szScale + curMod[c];
                curMod[c] += modStep[c];
                int di = static_cast<int>(del);
                float fr = del - static_cast<float>(di);
                int mask = fdnMask[c];
                int r0 = (fdnWrite[c] - di) & mask;
                int r1 = (r0 - 1) & mask;
                const float* fBuf = fdnBuf[c].data();
                float raw = fBuf[r0] + fr * (fBuf[r1] - fBuf[r0]);

                // HF damping + 115 Hz HP mud cut
                fdnLp[c] += lpAlpha * (raw - fdnLp[c]);
                fdnHp[c] += hpAlpha * (fdnLp[c] - fdnHp[c]);
                t[c] = (fdnLp[c] - fdnHp[c]) * fb;
            }

            // 4. Fast Unitary 8x8 Walsh-Hadamard Mixing Matrix (3 butterfly stages -> 24 adds, zero coloration!)
            float a0 = t[0] + t[1], a1 = t[0] - t[1];
            float a2 = t[2] + t[3], a3 = t[2] - t[3];
            float a4 = t[4] + t[5], a5 = t[4] - t[5];
            float a6 = t[6] + t[7], a7 = t[6] - t[7];

            float b0 = a0 + a2, b1 = a1 + a3, b2 = a0 - a2, b3 = a1 - a3;
            float b4 = a4 + a6, b5 = a5 + a7, b6 = a4 - a6, b7 = a5 - a7;

            float m[8] = {
                (b0 + b4) * invSqrt8, (b1 + b5) * invSqrt8, (b2 + b6) * invSqrt8, (b3 + b7) * invSqrt8,
                (b0 - b4) * invSqrt8, (b1 - b5) * invSqrt8, (b2 - b6) * invSqrt8, (b3 - b7) * invSqrt8
            };

            // Inject diffused stereo input across alternating tank channels
            const float inInjL = dL * 0.36f;
            const float inInjR = dR * 0.36f;
            for (int c = 0; c < 8; ++c)
            {
                float inj = ((c & 1) == 0) ? inInjL : inInjR;
                fdnBuf[c][static_cast<size_t>(fdnWrite[c])] = m[c] + inj;
                fdnWrite[c] = (fdnWrite[c] + 1) & fdnMask[c];
            }

            // Decorrelated lush stereo output tap combination + M/S width control
            float rawL = (t[0] - t[2] + t[4] - t[6]) * 0.45f;
            float rawR = (t[1] - t[3] + t[5] - t[7]) * 0.45f;
            float mid  = 0.5f * (rawL + rawR);
            float side = 0.5f * (rawL - rawR) * w;
            float wetL = mid + side;
            float wetR = mid - side;

            chL[i] = inL * dryG + wetL * wetG;
            chR[i] = inR * dryG + wetR * wetG;
        }
    }

private:
    static inline float fastSin01(float p) noexcept
    {
        p -= std::floor(p);
        float x = p * 2.0f - 1.0f;
        float y = 4.0f * (x - x * std::abs(x));
        return y * (0.225f * std::abs(y) + 0.775f);
    }

    float sr = 44100.0f;
    std::vector<float> preBufL, preBufR;
    int preBufSize = 0, preMask = 0, preWrite = 0, preDelaySamples = 512;

    std::vector<float> diffBufL[4], diffBufR[4];
    int diffLenL[4] {}, diffLenR[4] {}, diffIdxL[4] {}, diffIdxR[4] {};

    std::vector<float> fdnBuf[8];
    int fdnMask[8] {}, fdnWrite[8] {};
    float fdnBaseDelay[8] {}, fdnLp[8] {}, fdnHp[8] {}, fdnLfoPh[8] {};
};

class FXRack
{
public:
    struct Params
    {
        bool chorusOn = false;
        float chorusRate = 0.50f, chorusDepth = 0.35f, chorusMix = 0.25f;

        bool distOn = false;
        int distType = 1;
        float distDrive = 0.20f, distMix = 0.30f;

        bool phaserOn = false;
        float phaserRate = 0.35f, phaserDepth = 0.45f, phaserFb = 0.25f, phaserMix = 0.30f;

        bool delayOn = false;
        float delayTimeL = 0.375f, delayTimeR = 0.25f, delayFb = 0.32f, delayTone = 0.60f, delayMix = 0.22f;

        bool reverbOn = false;
        float reverbSize = 0.60f, reverbDamp = 0.40f, reverbWidth = 0.85f, reverbMix = 0.25f;

        bool eqOn = false;
        float eqLow = 0.0f, eqMid = 0.0f, eqHigh = 0.0f;

        bool vhsOn = false;
        float vhsWow = 0.35f, vhsFlutter = 0.25f, vhsAge = 0.35f, vhsMix = 0.55f;

        bool ottOn = false;
        float ottDepth = 0.45f, ottTime = 0.40f, ottMix = 0.50f;

        bool shimmerOn = false;
        float shimmerAmt = 0.55f, shimmerTone = 0.65f, shimmerMix = 0.35f;

        bool pumpOn = false;
        float pumpDepth = 0.65f, pumpShape = 0.45f;
        int pumpRate = 0; // 0=1/4, 1=1/8, 2=1/16, 3=1/2

        double bpm = 120.0;
        double ppqPosition = 0.0;
        bool hostPlaying = false;

        // Classic Hardware Analog Character Hooks (bbd-modeling MN3009, ARP 2600 Dual-Spring, Analog Output Air Shelf)
        bool  junoBbdMode      = false; // Aurelia 106: Authentic MN3009 Triangle-LFO Pre/De-Emphasis Dual-BBD Chorus I/II
        bool  springReverbMode = false; // Patchwerk 2600: Authentic Dual-Spring Tank Voicing
        float highShelfAir     = 0.0f;  // Hardware output air/walnut voicing (-0.12..+0.15)
    };

    void prepare(double sampleRate, int maxBlockSize)
    {
        sr = static_cast<float>(std::max(8000.0, sampleRate));
        const float srScale = juce::jlimit(0.5f, 5.0f, sr / 44100.0f);

        // 2x OS Distortion state
        distPrevL = distPrevR = distToneL = distToneR = 0.0f;
        crushHoldL = crushHoldR = 0.0f;
        crushCounter = 0.0f;

        // Dual-BBD Juno Ensemble Chorus (incl. MN3009 pre/de-emphasis & 2-pole AA/recon filter states)
        chorusBufSize = 4096;
        chorusBufL.assign(static_cast<size_t>(chorusBufSize), 0.0f);
        chorusBufR.assign(static_cast<size_t>(chorusBufSize), 0.0f);
        chorusWrite = 0;
        chorusPhase = 0.0f;
        chorusHpL = chorusHpR = chorusLpL = chorusLpR = 0.0f;
        bbdPreL = bbdPreR = bbdDeL = bbdDeR = 0.0f;
        bbdAa1L = bbdAa2L = bbdAa1R = bbdAa2R = 0.0f;
        bbdRec1L = bbdRec2L = bbdRec1R = bbdRec2R = 0.0f;
        airShelfLpL = airShelfLpR = 0.0f;

        // 6-Stage Analog Optical Phaser
        for (int i = 0; i < 6; ++i) { apL[i] = apR[i] = 0.0f; }
        phaserFbL = phaserFbR = phaserPhase = 0.0f;

        // Analog Tape Stereo Ping-Pong Delay
        delayBufSize = static_cast<int>(sr * 1.25f) + 64;
        delayBufL.assign(static_cast<size_t>(delayBufSize), 0.0f);
        delayBufR.assign(static_cast<size_t>(delayBufSize), 0.0f);
        delayWrite = 0;
        delayToneL = delayToneR = delayHpL = delayHpR = 0.0f;
        delaySmoothL = delaySmoothR = -1.0f;
        delayModPh = 0.0f;

        // Valhalla-Style 8-Channel Modulated FDN Hall Reverb
        hallReverb.prepare(sampleRate);

        juce::ignoreUnused(maxBlockSize);
        resetEqState();
        lastEqLow = lastEqMid = lastEqHigh = -999.0f;

        // Master DC blocker + Limiter
        dcX1L = dcY1L = dcX1R = dcY1R = 0.0f;
        limEnv = 0.0f;

        // VHS Tape Machine
        vhsBufSize = 4096;
        vhsBufL.assign(static_cast<size_t>(vhsBufSize), 0.0f);
        vhsBufR.assign(static_cast<size_t>(vhsBufSize), 0.0f);
        vhsWrite = 0;
        vhsWowPh = vhsFlutPh = vhsLpL = vhsLpR = vhsBumpL = vhsBumpR = 0.0f;

        // OTT 3-band crossover & smooth gain envelopes
        ottLowL = ottLowR = ottHighL = ottHighR = 0.0f;
        for (int b = 0; b < 3; ++b) { ottEnv[b] = 0.02f; ottTargetGain[b] = 1.0f; ottGainSmooth[b] = 1.0f; }

        // Pro Open-Source DSP Modules (Airwindows PurestDrive + ToTape6, RTNeural Triode Tube, Signalsmith Stretch Shimmer!)
        airwindowsPurest.reset();
        airwindowsTape.prepare(sr);
        neuralTube.reset();
        signalsmithShimmer.prepare(sampleRate, std::max(256, maxBlockSize));
        shimmerWetL.assign(static_cast<size_t>(std::max(256, maxBlockSize)), 0.0f);
        shimmerWetR.assign(static_cast<size_t>(std::max(256, maxBlockSize)), 0.0f);
        shimmerInL.assign(static_cast<size_t>(std::max(256, maxBlockSize)), 0.0f);
        shimmerInR.assign(static_cast<size_t>(std::max(256, maxBlockSize)), 0.0f);

        // Diffused Celestial Shimmer Reverb (+1 Oct Signalsmith Stretch + 3-Stage Allpass Halo — scales cleanly up to 192 kHz!)
        shimmerBufSize = 16384;
        const int minShimSamples = static_cast<int>(sr * 0.28f) + 256;
        while (shimmerBufSize < minShimSamples) shimmerBufSize <<= 1;
        shimmerBufL.assign(static_cast<size_t>(shimmerBufSize), 0.0f);
        shimmerBufR.assign(static_cast<size_t>(shimmerBufSize), 0.0f);
        shimmerWrite = 0;
        shimmerPhase = 0.0f;
        shimmerLpL = shimmerLpR = shimmerHpL = shimmerHpR = 0.0f;

        static constexpr int kShimDiffL[3] = { 211, 353, 521 };
        static constexpr int kShimDiffR[3] = { 233, 389, 557 };
        for (int s = 0; s < 3; ++s)
        {
            shimDiffLenL[s] = std::max(16, static_cast<int>(kShimDiffL[s] * srScale));
            shimDiffLenR[s] = std::max(16, static_cast<int>(kShimDiffR[s] * srScale));
            shimDiffBufL[s].assign(static_cast<size_t>(shimDiffLenL[s]), 0.0f);
            shimDiffBufR[s].assign(static_cast<size_t>(shimDiffLenR[s]), 0.0f);
            shimDiffIdxL[s] = shimDiffIdxR[s] = 0;
        }

        pumpPhase = 0.0;
        pumpGainSmooth = 1.0f;
    }

    void reset()
    {
        distPrevL = distPrevR = distToneL = distToneR = 0.0f;
        crushHoldL = crushHoldR = 0.0f;
        crushCounter = 0.0f;

        std::fill(chorusBufL.begin(), chorusBufL.end(), 0.0f);
        std::fill(chorusBufR.begin(), chorusBufR.end(), 0.0f);
        chorusHpL = chorusHpR = chorusLpL = chorusLpR = 0.0f;
        bbdPreL = bbdPreR = bbdDeL = bbdDeR = 0.0f;
        bbdAa1L = bbdAa2L = bbdAa1R = bbdAa2R = 0.0f;
        bbdRec1L = bbdRec2L = bbdRec1R = bbdRec2R = 0.0f;
        airShelfLpL = airShelfLpR = 0.0f;

        for (int i = 0; i < 6; ++i) { apL[i] = apR[i] = 0.0f; }
        phaserFbL = phaserFbR = 0.0f;

        std::fill(delayBufL.begin(), delayBufL.end(), 0.0f);
        std::fill(delayBufR.begin(), delayBufR.end(), 0.0f);
        delayToneL = delayToneR = delayHpL = delayHpR = 0.0f;
        delaySmoothL = delaySmoothR = -1.0f;

        hallReverb.reset();
        resetEqState();
        dcX1L = dcY1L = dcX1R = dcY1R = 0.0f;
        limEnv = 0.0f;

        std::fill(vhsBufL.begin(), vhsBufL.end(), 0.0f);
        std::fill(vhsBufR.begin(), vhsBufR.end(), 0.0f);
        vhsLpL = vhsLpR = vhsBumpL = vhsBumpR = 0.0f;

        ottLowL = ottLowR = ottHighL = ottHighR = 0.0f;
        for (int b = 0; b < 3; ++b) { ottEnv[b] = 0.02f; ottTargetGain[b] = 1.0f; ottGainSmooth[b] = 1.0f; }

        airwindowsPurest.reset();
        airwindowsTape.reset();
        neuralTube.reset();
        signalsmithShimmer.reset();

        std::fill(shimmerBufL.begin(), shimmerBufL.end(), 0.0f);
        std::fill(shimmerBufR.begin(), shimmerBufR.end(), 0.0f);
        shimmerLpL = shimmerLpR = shimmerHpL = shimmerHpR = 0.0f;
        for (int s = 0; s < 3; ++s)
        {
            std::fill(shimDiffBufL[s].begin(), shimDiffBufL[s].end(), 0.0f);
            std::fill(shimDiffBufR[s].begin(), shimDiffBufR[s].end(), 0.0f);
        }
        pumpGainSmooth = 1.0f;
    }

    void process(juce::AudioBuffer<float>& buffer, const Params& p)
    {
        const int numSamples = buffer.getNumSamples();
        if (buffer.getNumChannels() < 2) return;

        float* chL = buffer.getWritePointer(0);
        float* chR = buffer.getWritePointer(1);

        // 1. 2x Oversampled Studio Saturation (RTNeural Asymmetric Triode Tube, Airwindows ToTape6, Cab Overdrive, SP-1200 Crush!)
        if (p.distOn && p.distMix > 0.001f && p.distDrive > 0.001f)
        {
            const float drive = 1.0f + p.distDrive * 5.8f;
            const float comp  = 1.0f / std::sqrt(drive);
            const float cabAlpha = (p.distType == 2) ? (1.0f - std::exp(-6.2831853f * 6200.0f / sr))
                                                     : (1.0f - std::exp(-6.2831853f * 9200.0f / sr));
            const float crushSteps = 32.0f - p.distDrive * 25.0f;
            const float srDiv = std::max(1.0f, (sr / 44100.0f) * (1.0f + p.distDrive * p.distDrive * 11.0f));

            for (int i = 0; i < numSamples; ++i)
            {
                const float dryL = chL[i], dryR = chR[i];
                float wL = dryL, wR = dryR;

                if (p.distType == 3)
                {
                    crushCounter += 1.0f;
                    if (crushCounter >= srDiv)
                    {
                        crushCounter -= srDiv;
                        crushHoldL = std::round(dryL * crushSteps) / crushSteps;
                        crushHoldR = std::round(dryR * crushSteps) / crushSteps;
                    }
                    wL = crushHoldL;
                    wR = crushHoldR;
                }
                else if (p.distType == 1)
                {
                    // Genuine Airwindows ToTape6 Magnetic Tape Head-Bump & Soft Sinusoidal Saturation!
                    float tL = dryL, tR = dryR;
                    airwindowsTape.processSample(tL, tR, p.distDrive, 0.35f + 0.45f * p.distDrive);
                    distToneL += cabAlpha * (tL - distToneL);
                    distToneR += cabAlpha * (tR - distToneR);
                    wL = distToneL;
                    wR = distToneR;
                }
                else
                {
                    float midL = 0.5f * (distPrevL + dryL);
                    float midR = 0.5f * (distPrevR + dryR);
                    distPrevL = dryL;
                    distPrevR = dryR;

                    float osL = 0.0f, osR = 0.0f;
                    if (p.distType == 0)
                    {
                        // Real-Time RTNeural 12AX7 Triode Tube Neural Model (2x Oversampled, Zero-Alloc!)
                        osL = 0.5f * (neuralTube.processL(midL * drive) + neuralTube.processL(dryL * drive)) * comp * 1.10f;
                        osR = 0.5f * (neuralTube.processR(midR * drive) + neuralTube.processR(dryR * drive)) * comp * 1.10f;
                    }
                    else
                    {
                        osL = 0.5f * (fastTanh(midL * drive * 1.45f) + fastTanh(dryL * drive * 1.45f)) * comp * 0.96f;
                        osR = 0.5f * (fastTanh(midR * drive * 1.45f) + fastTanh(dryR * drive * 1.45f)) * comp * 0.96f;
                    }

                    distToneL += cabAlpha * (osL - distToneL);
                    distToneR += cabAlpha * (osR - distToneR);
                    wL = distToneL;
                    wR = distToneR;
                }

                chL[i] = dryL + p.distMix * (wL - dryL);
                chR[i] = dryR + p.distMix * (wR - dryR);
            }
        }

        // 2. Lush 6-Stage Analog Optical/JFET Stereo Phaser (Control-rate 8-sample coeff update + fastTanPi -> 16x faster!)
        if (p.phaserOn && p.phaserMix > 0.001f)
        {
            const float inc8 = (p.phaserRate * 8.0f) / sr;
            const float invSr = 1.0f / sr;
            const float fbAmt = juce::jlimit(0.0f, 0.78f, p.phaserFb);
            const float sweepOcts = 4.2f * p.phaserDepth;
            const float dryMix = 1.0f - 0.5f * p.phaserMix;
            const float wetMix = 0.5f * p.phaserMix;
            float aL = 0.0f, aR = 0.0f;

            for (int i = 0; i < numSamples; ++i)
            {
                if ((i & 7) == 0)
                {
                    float lfoL = 0.5f + 0.5f * fastSin01(phaserPhase);
                    float lfoR = 0.5f + 0.5f * fastSin01(phaserPhase + 0.25f);
                    phaserPhase += inc8;
                    if (phaserPhase >= 1.0f) phaserPhase -= 1.0f;

                    float fL = std::min(sr * 0.40f, 140.0f * std::pow(2.0f, sweepOcts * lfoL));
                    float fR = std::min(sr * 0.40f, 140.0f * std::pow(2.0f, sweepOcts * lfoR));
                    float tL = fastTanPi(fL * invSr);
                    float tR = fastTanPi(fR * invSr);
                    aL = (1.0f - tL) / (1.0f + tL);
                    aR = (1.0f - tR) / (1.0f + tR);
                }

                float xL = chL[i] + phaserFbL * fbAmt;
                float xR = chR[i] + phaserFbR * fbAmt;
                for (int s = 0; s < 6; ++s)
                {
                    float yL = -aL * xL + apL[s];
                    apL[s] = xL + aL * yL;
                    xL = yL;

                    float yR = -aR * xR + apR[s];
                    apR[s] = xR + aR * yR;
                    xR = yR;
                }
                phaserFbL = fastTanh(xL);
                phaserFbR = fastTanh(xR);
                chL[i] = chL[i] * dryMix + xL * wetMix;
                chR[i] = chR[i] * dryMix + xR * wetMix;
            }
        }

        // 3. Authentic BBD Stereo Chorus (Aurelia 106 = True bbd-modeling MN3009 Triangle-LFO Pre/De-Emphasis Dual-BBD I/II!)
        if (p.chorusOn && p.chorusMix > 0.001f && chorusBufSize > 0)
        {
            const int mask = chorusBufSize - 1;
            const float dryGain = std::cos(p.chorusMix * 0.785398f);
            const float wetGain = std::sin(p.chorusMix * 0.785398f) * 0.84f;
            const float msToSamp = 0.001f * sr;

            if (p.junoBbdMode)
            {
                // === TRUE BBD-MODELING MN3009 DUAL-BBD JUNO-60 / JUNO-106 CHORUS I / II ===
                // Clock convention: 256-stage MN3009 two-phase BBD -> delay = N / (2 * f_clk) = 128 / f_clk (2.1..6.7 ms)
                // Triangle-wave anti-phase clock modulation (0 deg L, 180 deg R) -> constant linear pitch-shift ramps!
                // Signal chain: Pre-emphasis (+5.5dB @ 2.2kHz) -> 2-pole Butterworth AA LPF (9.6kHz, Q=0.707) -> MN3009 headroom
                // -> Cubic Hermite variable-clock BBD delay -> 2-pole Butterworth Recon LPF (9.6kHz) -> Exact De-emphasis!
                const float lfoHz   = juce::jlimit(0.18f, 3.8f, p.chorusRate);
                const float inc     = lfoHz / sr;
                const float baseMs  = 3.45f; // Center MN3009 delay (~37 kHz clock)
                const float depthMs = (1.65f + 1.55f * juce::jlimit(0.0f, 1.0f, p.chorusDepth)); // 1.8..6.6 ms authentic Juno sweep!
                const float emphA   = 1.0f - std::exp(-6.2831853f * 2200.0f / sr);
                const float hpAlpha = 1.0f - std::exp(-6.2831853f * 120.0f / sr);

                // Exact 2-Pole TPT Butterworth (Q = 0.7071 -> k = sqrt(2), fc = 9.6 kHz) for flat passband + crisp BBD image rejection!
                const float bwG  = fastTanPi(std::min(9600.0f / sr, 0.42f));
                constexpr float bwK = 1.41421356f;
                const float bwA1 = 1.0f / (1.0f + bwG * (bwG + bwK));
                const float bwA2 = bwG * bwA1;
                const float bwA3 = bwG * bwA2;

                auto stepButt2 = [&](float x, float& ic1, float& ic2) noexcept -> float
                {
                    const float v3 = x - ic2;
                    const float v1 = bwA1 * ic1 + bwA2 * v3;
                    const float v2 = ic2 + bwA2 * ic1 + bwA3 * v3;
                    ic1 = 2.0f * v1 - ic1;
                    ic2 = 2.0f * v2 - ic2;
                    return v2;
                };

                auto readHermite = [&](const std::vector<float>& buf, float d) noexcept -> float
                {
                    const int di = static_cast<int>(d);
                    const float t = d - static_cast<float>(di);
                    const int i0 = (chorusWrite - di) & mask;
                    const float ym1 = buf[static_cast<size_t>((i0 + 1) & mask)];
                    const float y0  = buf[static_cast<size_t>(i0)];
                    const float y1  = buf[static_cast<size_t>((i0 - 1) & mask)];
                    const float y2  = buf[static_cast<size_t>((i0 - 2) & mask)];
                    const float c0 = y0;
                    const float c1 = 0.5f * (y1 - ym1);
                    const float c2 = ym1 - 2.5f * y0 + 2.0f * y1 - 0.5f * y2;
                    const float c3 = 0.5f * (y2 - ym1) + 1.5f * (y0 - y1);
                    return ((c3 * t + c2) * t + c1) * t + c0;
                };

                for (int i = 0; i < numSamples; ++i)
                {
                    // 1. Pre-emphasis (+5.48 dB shelf @ 2.2 kHz) -> 2-pole Butterworth AA LPF -> MN3009 soft headroom saturation
                    const float monoInL = chL[i];
                    const float monoInR = chR[i];
                    bbdPreL += emphA * (monoInL - bbdPreL);
                    bbdPreR += emphA * (monoInR - bbdPreR);
                    const float preL = monoInL + 0.88f * (monoInL - bbdPreL);
                    const float preR = monoInR + 0.88f * (monoInR - bbdPreR);

                    const float aaL = stepButt2(preL, bbdAa1L, bbdAa2L);
                    const float aaR = stepButt2(preR, bbdAa1R, bbdAa2R);

                    chorusBufL[static_cast<size_t>(chorusWrite)] = fastTanh(aaL * 1.12f) * 0.92f;
                    chorusBufR[static_cast<size_t>(chorusWrite)] = fastTanh(aaR * 1.12f) * 0.92f;

                    // 2. True Triangle-Wave Anti-Phase Clock LFO (-1..+1 linear ramp!)
                    const float triL = (chorusPhase < 0.5f) ? (4.0f * chorusPhase - 1.0f) : (3.0f - 4.0f * chorusPhase);
                    const float triR = -triL;
                    chorusPhase += inc;
                    if (chorusPhase >= 1.0f) chorusPhase -= 1.0f;

                    const float dL = std::max(2.0f, (baseMs + depthMs * 0.5f * (1.0f + triL)) * msToSamp);
                    const float dR = std::max(2.0f, (baseMs + depthMs * 0.5f * (1.0f + triR)) * msToSamp);

                    // 3. Cubic Hermite BBD Readout -> 2-Pole Butterworth Recon LPF -> Exact Complementary De-Emphasis (1/1.88 = 0.531915)
                    const float rawL = readHermite(chorusBufL, dL);
                    const float rawR = readHermite(chorusBufR, dR);

                    const float recL = stepButt2(rawL, bbdRec1L, bbdRec2L);
                    const float recR = stepButt2(rawR, bbdRec1R, bbdRec2R);

                    bbdDeL += emphA * (recL - bbdDeL);
                    bbdDeR += emphA * (recR - bbdDeR);
                    const float deL = bbdDeL + 0.531915f * (recL - bbdDeL);
                    const float deR = bbdDeR + 0.531915f * (recR - bbdDeR);

                    // Keep sub-120 Hz bass focused and mono-compatible
                    chorusHpL += hpAlpha * (deL - chorusHpL);
                    chorusHpR += hpAlpha * (deR - chorusHpR);

                    chL[i] = monoInL * dryGain + (deL - chorusHpL) * wetGain;
                    chR[i] = monoInR * dryGain + (deR - chorusHpR) * wetGain;
                    chorusWrite = (chorusWrite + 1) & mask;
                }
            }
            else
            {
                const float inc = p.chorusRate / sr;
                const float baseMs1 = 6.2f, baseMs2 = 11.4f;
                const float depthMs = 4.6f * p.chorusDepth;
                const float hpAlpha = 1.0f - std::exp(-6.2831853f * 140.0f / sr);
                const float lpAlpha = 1.0f - std::exp(-6.2831853f * 8500.0f / sr);

                auto readFrac = [&](const std::vector<float>& buf, float d) noexcept -> float
                {
                    // 4-point Cubic Hermite interpolation preserves pristine upper-harmonic air across chorus sweeps!
                    const int di = static_cast<int>(d);
                    const float t = d - static_cast<float>(di);
                    const int i0 = (chorusWrite - di) & mask;
                    const float ym1 = buf[static_cast<size_t>((i0 + 1) & mask)];
                    const float y0  = buf[static_cast<size_t>(i0)];
                    const float y1  = buf[static_cast<size_t>((i0 - 1) & mask)];
                    const float y2  = buf[static_cast<size_t>((i0 - 2) & mask)];
                    const float c0 = y0;
                    const float c1 = 0.5f * (y1 - ym1);
                    const float c2 = ym1 - 2.5f * y0 + 2.0f * y1 - 0.5f * y2;
                    const float c3 = 0.5f * (y2 - ym1) + 1.5f * (y0 - y1);
                    return ((c3 * t + c2) * t + c1) * t + c0;
                };

                for (int i = 0; i < numSamples; ++i)
                {
                    chorusBufL[static_cast<size_t>(chorusWrite)] = chL[i];
                    chorusBufR[static_cast<size_t>(chorusWrite)] = chR[i];

                    // 4-phase quadrature BBD LFOs (0, 90, 180, 270 deg) eliminate metallic static comb-phasing!
                    float m0 = fastSin01(chorusPhase);
                    float m1 = fastSin01(chorusPhase + 0.25f);
                    float m2 = -m0;
                    float m3 = -m1;
                    chorusPhase += inc;
                    if (chorusPhase >= 1.0f) chorusPhase -= 1.0f;

                    float dL1 = (baseMs1 + depthMs * (0.5f + 0.5f * m0)) * msToSamp;
                    float dL2 = (baseMs2 + depthMs * (0.5f + 0.5f * m1)) * msToSamp;
                    float dR1 = (baseMs1 + depthMs * (0.5f + 0.5f * m2)) * msToSamp;
                    float dR2 = (baseMs2 + depthMs * (0.5f + 0.5f * m3)) * msToSamp;

                    // Cross-coupled stereo BBD voices for massive Dimension-D width!
                    float rawWetL = 0.60f * readFrac(chorusBufL, dL1) + 0.40f * readFrac(chorusBufR, dL2);
                    float rawWetR = 0.60f * readFrac(chorusBufR, dR1) + 0.40f * readFrac(chorusBufL, dR2);

                    chorusHpL += hpAlpha * (rawWetL - chorusHpL);
                    chorusHpR += hpAlpha * (rawWetR - chorusHpR);
                    chorusLpL += lpAlpha * ((rawWetL - chorusHpL) - chorusLpL);
                    chorusLpR += lpAlpha * ((rawWetR - chorusHpR) - chorusLpR);

                    chL[i] = chL[i] * dryGain + chorusLpL * wetGain;
                    chR[i] = chR[i] * dryGain + chorusLpR * wetGain;
                    chorusWrite = (chorusWrite + 1) & mask;
                }
            }
        }

        // 4. Clean 3-Band Master EQ (Zero-allocation inline RBJ Stereo Biquads)
        if (p.eqOn)
        {
            if (std::abs(p.eqLow - lastEqLow) > 0.05f ||
                std::abs(p.eqMid - lastEqMid) > 0.05f ||
                std::abs(p.eqHigh - lastEqHigh) > 0.05f)
            {
                eqLow.setLowShelf(sr, 130.0f, 0.707f, p.eqLow);
                eqMid.setPeak(sr, 1100.0f, 0.85f, p.eqMid);
                eqHigh.setHighShelf(sr, 4500.0f, 0.707f, p.eqHigh);
                lastEqLow = p.eqLow; lastEqMid = p.eqMid; lastEqHigh = p.eqHigh;
            }
            for (int i = 0; i < numSamples; ++i)
            {
                chL[i] = eqHigh.processL(eqMid.processL(eqLow.processL(chL[i])));
                chR[i] = eqHigh.processR(eqMid.processR(eqLow.processR(chR[i])));
            }
        }

        // 5. Analog Tape Stereo Ping-Pong Delay (135 Hz Mud-Free HPF + Tone LPF + Subtle Tape Drift!)
        if (p.delayOn && p.delayMix > 0.001f && delayBufSize > 0)
        {
            const float targetDL = juce::jlimit(24.0f, static_cast<float>(delayBufSize - 24), p.delayTimeL * sr);
            const float targetDR = juce::jlimit(24.0f, static_cast<float>(delayBufSize - 24), p.delayTimeR * sr);
            if (delaySmoothL < 0.0f) { delaySmoothL = targetDL; delaySmoothR = targetDR; }

            const float toneHz    = 700.0f + 13500.0f * p.delayTone * p.delayTone;
            const float toneAlpha = 1.0f - std::exp(-6.2831853f * toneHz / sr);
            const float hpAlpha   = 1.0f - std::exp(-6.2831853f * 135.0f / sr);
            const float fb        = juce::jlimit(0.0f, 0.82f, p.delayFb);
            const float dryG      = 1.0f - p.delayMix * 0.32f;
            const float wetG      = p.delayMix * 0.78f;
            const float modInc    = 0.42f / sr;
            const float modDepth  = 0.00035f * sr; // +/-0.35 ms lush analog Space Echo shimmer!

            auto readDelayFrac = [&](const std::vector<float>& buf, float d) noexcept -> float
            {
                // 4-point Cubic Hermite tape-head readout eliminates fractional-sample high-frequency dulling!
                const float dc = juce::jlimit(3.0f, static_cast<float>(delayBufSize - 4), d);
                const int di = static_cast<int>(dc);
                const float t = dc - static_cast<float>(di);
                int i0 = delayWrite - di; if (i0 < 0) i0 += delayBufSize;
                int im1 = i0 + 1; if (im1 >= delayBufSize) im1 -= delayBufSize;
                int i1  = i0 - 1; if (i1 < 0) i1 += delayBufSize;
                int i2  = i1 - 1; if (i2 < 0) i2 += delayBufSize;
                const float ym1 = buf[static_cast<size_t>(im1)];
                const float y0  = buf[static_cast<size_t>(i0)];
                const float y1  = buf[static_cast<size_t>(i1)];
                const float y2  = buf[static_cast<size_t>(i2)];
                const float c0 = y0;
                const float c1 = 0.5f * (y1 - ym1);
                const float c2 = ym1 - 2.5f * y0 + 2.0f * y1 - 0.5f * y2;
                const float c3 = 0.5f * (y2 - ym1) + 1.5f * (y0 - y1);
                return ((c3 * t + c2) * t + c1) * t + c0;
            };

            const float delaySmoothA = 1.0f - std::exp(-1.0f / std::max(1.0f, 0.011f * sr)); // SR-invariant 11ms tape-glide!
            for (int i = 0; i < numSamples; ++i)
            {
                delaySmoothL += delaySmoothA * (targetDL - delaySmoothL);
                delaySmoothR += delaySmoothA * (targetDR - delaySmoothR);

                delayModPh += modInc;
                if (delayModPh >= 1.0f) delayModPh -= 1.0f;
                float mL = fastSin01(delayModPh) * modDepth;
                float mR = fastSin01(delayModPh + 0.25f) * modDepth;

                float tapL = readDelayFrac(delayBufL, delaySmoothL + mL);
                float tapR = readDelayFrac(delayBufR, delaySmoothR + mR);

                // Band-limited analog tape echo path (HPF kills low-end mud + LPF darkens repeats organically!)
                delayHpL   += hpAlpha   * (tapL - delayHpL);
                delayHpR   += hpAlpha   * (tapR - delayHpR);
                delayToneL += toneAlpha * ((tapL - delayHpL) - delayToneL);
                delayToneR += toneAlpha * ((tapR - delayHpR) - delayToneR);

                delayBufL[static_cast<size_t>(delayWrite)] = softClipDrive(chL[i] + delayToneR * fb, 1.15f);
                delayBufR[static_cast<size_t>(delayWrite)] = softClipDrive(chR[i] + delayToneL * fb, 1.15f);

                chL[i] = chL[i] * dryG + delayToneL * wetG;
                chR[i] = chR[i] * dryG + delayToneR * wetG;

                if (++delayWrite >= delayBufSize) delayWrite = 0;
            }
        }

        // 6. Valhalla-Style 8-Channel Modulated FDN Concert Hall Reverb (or ARP 2600 Dual-Spring Voicing!)
        if (p.reverbOn && p.reverbMix > 0.001f)
        {
            hallReverb.processStereo(chL, chR, numSamples,
                                     p.reverbSize, p.reverbDamp, p.reverbWidth, p.reverbMix,
                                     p.springReverbMode);
        }

        // 6b. VHS Tape Machine (80s Wow + Flutter + Warm Head-Bump + Tape Age Saturation!)
        if (p.vhsOn && p.vhsMix > 0.001f && vhsBufSize > 0)
        {
            const int mask = vhsBufSize - 1;
            const float wowInc   = 0.55f / sr;
            const float flutInc  = 6.20f / sr;
            const float vhsCutHz = 14000.0f * std::pow(0.12f, juce::jlimit(0.0f, 1.0f, p.vhsAge));
            const float lpAlpha  = 1.0f - std::exp(-6.2831853f * vhsCutHz / sr);
            const float bumpA    = 1.0f - std::exp(-6.2831853f * 165.0f / sr);
            const float drv      = 1.0f + p.vhsAge * 1.45f;
            const float invSqrtD = 1.0f / std::sqrt(drv);
            const float msToSamp = 0.001f * sr;

            for (int i = 0; i < numSamples; ++i)
            {
                vhsBufL[static_cast<size_t>(vhsWrite)] = chL[i];
                vhsBufR[static_cast<size_t>(vhsWrite)] = chR[i];

                float modL = fastSin01(vhsWowPh) * (p.vhsWow * 4.5f)
                           + fastSin01(vhsFlutPh) * (p.vhsFlutter * 1.3f);
                float modR = fastSin01(vhsWowPh + 0.072f) * (p.vhsWow * 4.5f)
                           + fastSin01(vhsFlutPh + 0.143f) * (p.vhsFlutter * 1.3f);
                vhsWowPh  += wowInc;  if (vhsWowPh  >= 1.0f) vhsWowPh  -= 1.0f;
                vhsFlutPh += flutInc; if (vhsFlutPh >= 1.0f) vhsFlutPh -= 1.0f;

                auto readTap = [&](const std::vector<float>& buf, float ms) -> float
                {
                    float d = juce::jlimit(2.0f, static_cast<float>(vhsBufSize - 4), ms * msToSamp);
                    int di = static_cast<int>(d);
                    float fr = d - static_cast<float>(di);
                    int r0 = (vhsWrite - di) & mask;
                    int r1 = (r0 - 1) & mask;
                    return buf[static_cast<size_t>(r0)] + fr * (buf[static_cast<size_t>(r1)] - buf[static_cast<size_t>(r0)]);
                };

                float tL = readTap(vhsBufL, 8.0f + modL);
                float tR = readTap(vhsBufR, 8.2f + modR); // Subtle stereo tape azimuth warmth

                // Subtle analog tape head-bump warmth around 165 Hz
                vhsBumpL += bumpA * (tL - vhsBumpL);
                vhsBumpR += bumpA * (tR - vhsBumpR);
                tL = fastTanh((tL + vhsBumpL * 0.16f * p.vhsAge) * drv) * invSqrtD;
                tR = fastTanh((tR + vhsBumpR * 0.16f * p.vhsAge) * drv) * invSqrtD;
                vhsLpL += lpAlpha * (tL - vhsLpL);
                vhsLpR += lpAlpha * (tR - vhsLpR);

                chL[i] = chL[i] + p.vhsMix * (vhsLpL - chL[i]);
                chR[i] = chR[i] + p.vhsMix * (vhsLpR - chR[i]);
                vhsWrite = (vhsWrite + 1) & mask;
            }
        }

        // 6c. OTT 3-Band Multiband Upward/Downward Compressor (Per-sample smoothed gains & silent noise-floor gate!)
        if (p.ottOn && p.ottMix > 0.001f && p.ottDepth > 0.001f)
        {
            const float lowAlpha  = 1.0f - std::exp(-6.2831853f * 260.0f / sr);
            const float highAlpha = 1.0f - std::exp(-6.2831853f * 2400.0f / sr);
            const float atk = std::exp(-1.0f / ((0.006f + 0.025f * p.ottTime) * sr));
            const float rel = std::exp(-1.0f / ((0.070f + 0.250f * p.ottTime) * sr));
            const float depthExp = 0.50f * p.ottDepth;

            const float ottGainA = 1.0f - std::exp(-1.0f / std::max(1.0f, 0.00065f * sr)); // SR-invariant 0.65ms smoothing!
            static constexpr float targetLvl[3] = { 0.22f, 0.20f, 0.16f };

            for (int i = 0; i < numSamples; ++i)
            {
                float dryL = chL[i], dryR = chR[i];

                ottLowL  += lowAlpha  * (dryL - ottLowL);
                ottLowR  += lowAlpha  * (dryR - ottLowR);
                ottHighL += highAlpha * (dryL - ottHighL);
                ottHighR += highAlpha * (dryR - ottHighR);

                float bL[3] = { ottLowL, ottHighL - ottLowL, dryL - ottHighL };
                float bR[3] = { ottLowR, ottHighR - ottLowR, dryR - ottHighR };

                const bool updateGain = ((i & 7) == 0);
                float wetL = 0.0f, wetR = 0.0f;

                for (int b = 0; b < 3; ++b)
                {
                    float pk = std::max(std::abs(bL[b]), std::abs(bR[b]));
                    float coeff = (pk > ottEnv[b]) ? atk : rel;
                    ottEnv[b] = pk + coeff * (ottEnv[b] - pk);

                    if (updateGain)
                    {
                        if (ottEnv[b] < 0.004f)
                        {
                            ottTargetGain[b] = 1.0f;
                        }
                        else
                        {
                            float rawG = juce::jlimit(0.38f, 2.2f, std::pow(targetLvl[b] / std::max(0.018f, ottEnv[b]), depthExp));
                            float gate = juce::jlimit(0.0f, 1.0f, (ottEnv[b] - 0.004f) / 0.012f);
                            ottTargetGain[b] = 1.0f + gate * (rawG - 1.0f);
                        }
                    }
                    ottGainSmooth[b] += ottGainA * (ottTargetGain[b] - ottGainSmooth[b]);
                    wetL += bL[b] * ottGainSmooth[b];
                    wetR += bR[b] * ottGainSmooth[b];
                }

                chL[i] = dryL + p.ottMix * (wetL - dryL);
                chR[i] = dryR + p.ottMix * (wetR - dryR);
            }
        }

        // 6d. Celestial Shimmer Reverb (Signalsmith Stretch Phase-Coherent +12st Pitch Shifter + 3-Stage Allpass Halo!)
        if (p.shimmerOn && p.shimmerMix > 0.001f && shimmerBufSize > 0)
        {
            const int mask = shimmerBufSize - 1;
            const float fb = juce::jlimit(0.05f, 0.70f, 0.16f + p.shimmerAmt * 0.48f);
            const float shimCutHz = 1100.0f + 11500.0f * p.shimmerTone * p.shimmerTone;
            const float lpAlpha = 1.0f - std::exp(-6.2831853f * shimCutHz / sr);
            const float hpAlpha = 1.0f - std::exp(-6.2831853f * 220.0f / sr);
            static constexpr float kShimG[3] = { 0.62f, 0.58f, 0.54f };
            const int dTapL = juce::jlimit(64, shimmerBufSize - 8, static_cast<int>(sr * 0.17f));
            const int dTapR = juce::jlimit(64, shimmerBufSize - 8, static_cast<int>(sr * 0.21f));

            const int cap = static_cast<int>(shimmerInL.size());
            int pos = 0;
            while (pos < numSamples)
            {
                const int n = std::min(cap, numSamples - pos);
                for (int i = 0; i < n; ++i)
                {
                    int rL = (shimmerWrite - dTapL + i) & mask;
                    int rR = (shimmerWrite - dTapR + i) & mask;
                    shimmerInL[static_cast<size_t>(i)] = chL[pos + i] * 0.55f + shimmerBufR[static_cast<size_t>(rL)] * fb;
                    shimmerInR[static_cast<size_t>(i)] = chR[pos + i] * 0.55f + shimmerBufL[static_cast<size_t>(rR)] * fb;
                }

                // Polyphonic phase-coherent +12 semitone octave shift via Signalsmith Stretch (splitComputation=true!)
                signalsmithShimmer.processOctaveUp(shimmerInL.data(), shimmerInR.data(),
                                                   shimmerWetL.data(), shimmerWetR.data(), n);

                for (int i = 0; i < n; ++i)
                {
                    float wetL = shimmerWetL[static_cast<size_t>(i)];
                    float wetR = shimmerWetR[static_cast<size_t>(i)];

                    // 3-Stage Stereo Allpass Cloud Diffusion smears octave harmonics into an ethereal Valhalla halo!
                    for (int s = 0; s < 3; ++s)
                    {
                        float g = kShimG[s];
                        float boL = shimDiffBufL[s][static_cast<size_t>(shimDiffIdxL[s])];
                        float vL = wetL - g * boL;
                        shimDiffBufL[s][static_cast<size_t>(shimDiffIdxL[s])] = vL;
                        wetL = boL + g * vL;
                        if (++shimDiffIdxL[s] >= shimDiffLenL[s]) shimDiffIdxL[s] = 0;

                        float boR = shimDiffBufR[s][static_cast<size_t>(shimDiffIdxR[s])];
                        float vR = wetR - g * boR;
                        shimDiffBufR[s][static_cast<size_t>(shimDiffIdxR[s])] = vR;
                        wetR = boR + g * vR;
                        if (++shimDiffIdxR[s] >= shimDiffLenR[s]) shimDiffIdxR[s] = 0;
                    }

                    shimmerHpL += hpAlpha * (wetL - shimmerHpL);
                    shimmerHpR += hpAlpha * (wetR - shimmerHpR);
                    shimmerLpL += lpAlpha * ((wetL - shimmerHpL) - shimmerLpL);
                    shimmerLpR += lpAlpha * ((wetR - shimmerHpR) - shimmerLpR);

                    shimmerBufL[static_cast<size_t>(shimmerWrite)] = softClipDrive(shimmerLpL, 1.15f);
                    shimmerBufR[static_cast<size_t>(shimmerWrite)] = softClipDrive(shimmerLpR, 1.15f);
                    shimmerWrite = (shimmerWrite + 1) & mask;

                    chL[pos + i] += shimmerLpL * p.shimmerMix * 0.85f;
                    chR[pos + i] += shimmerLpR * p.shimmerMix * 0.85f;
                }
                pos += n;
            }
        }

        // 6e. Tempo-Synced Sidechain Pump (Click-free smoothed ducking envelope!)
        if (p.pumpOn && p.pumpDepth > 0.001f)
        {
            static constexpr double beatsPerCycle[4] = { 1.0, 0.5, 0.25, 2.0 };
            const double cycleBeats = beatsPerCycle[juce::jlimit(0, 3, p.pumpRate)];
            const double beatsPerSec = std::max(20.0, p.bpm) / 60.0;
            const double phaseInc = (beatsPerSec / cycleBeats) / static_cast<double>(sr);
            const float expCurve = 0.8f + p.pumpShape * 3.8f;

            double ph = p.hostPlaying
                ? std::fmod(std::max(0.0, p.ppqPosition) / cycleBeats, 1.0)
                : pumpPhase;

            const float pumpSmoothA = 1.0f - std::exp(-1.0f / std::max(1.0f, 0.0009f * sr)); // SR-invariant 0.9ms de-click!
            float targetGain = 1.0f;
            for (int i = 0; i < numSamples; ++i)
            {
                if ((i & 7) == 0)
                {
                    float t = static_cast<float>(ph);
                    float env = (t > 0.96f) ? ((1.0f - t) / 0.04f) : (1.0f - std::pow(1.0f - (t / 0.96f), expCurve));
                    targetGain = 1.0f - p.pumpDepth * (1.0f - env);
                }
                pumpGainSmooth += pumpSmoothA * (targetGain - pumpGainSmooth);
                chL[i] *= pumpGainSmooth;
                chR[i] *= pumpGainSmooth;

                ph += phaseInc;
                if (ph >= 1.0) ph -= 1.0;
            }
            pumpPhase = ph;
        }

        // 7. Master Studio Console Stage: Analog Air/Walnut Voicing Shelf + 18 Hz DC Blocker + Bus Glue + Soft-Knee Limiter!
        const float dcR      = 1.0f - (6.2831853f * 18.0f / sr);
        const float atkCoeff = std::exp(-1.0f / (0.0005f * sr));
        const float relCoeff = std::exp(-1.0f / (0.120f * sr));
        const bool  hasAir   = (std::abs(p.highShelfAir) > 0.002f);
        const float airAlpha = 1.0f - std::exp(-6.2831853f * 3600.0f / sr);
        const float airGain  = juce::jlimit(-0.28f, 0.35f, p.highShelfAir * 1.65f);
        constexpr float threshold = 0.82f;

        for (int i = 0; i < numSamples; ++i)
        {
            // Transparent 18 Hz DC blocker keeps waveforms centered and maximizes clean bass headroom!
            float xL = std::isfinite(chL[i]) ? chL[i] : 0.0f;
            float yL = xL - dcX1L + dcR * dcY1L;
            dcX1L = xL; dcY1L = std::isfinite(yL) ? yL : 0.0f;

            float xR = std::isfinite(chR[i]) ? chR[i] : 0.0f;
            float yR = xR - dcX1R + dcR * dcY1R;
            dcX1R = xR; dcY1R = std::isfinite(yR) ? yR : 0.0f;

            if (hasAir)
            {
                airShelfLpL += airAlpha * (yL - airShelfLpL);
                airShelfLpR += airAlpha * (yR - airShelfLpR);
                yL += airGain * (yL - airShelfLpL);
                yR += airGain * (yR - airShelfLpR);
            }

            // Genuine Airwindows PurestDrive dynamic analog console bus glue (silky harmonic sheen, zero harshness!)
            airwindowsPurest.processSample(yL, yR, 0.24f);

            float peak = std::max(std::abs(yL), std::abs(yR));
            if (peak > limEnv)
                limEnv = peak + atkCoeff * (limEnv - peak);
            else
                limEnv = peak + relCoeff * (limEnv - peak);

            float gain = 1.0f;
            if (limEnv > threshold)
                gain = (threshold + (limEnv - threshold) * 0.14f) / limEnv;

            chL[i] = softCeiling(yL * gain);
            chR[i] = softCeiling(yR * gain);
        }
    }

private:
    static inline float softCeiling(float x) noexcept
    {
        if (!std::isfinite(x)) return 0.0f;
        constexpr float knee = 0.85f;
        constexpr float range = 0.12f; // asymptote = 0.97
        float ax = std::abs(x);
        if (ax <= knee) return x;
        float excess = (ax - knee) / range;
        float out = knee + range * (excess / (1.0f + excess));
        return (x >= 0.0f) ? out : -out;
    }

    static inline float softClipDrive(float x, float limit) noexcept
    {
        float ax = std::abs(x);
        if (ax <= limit * 0.75f) return x;
        float knee = limit * 0.75f;
        float span = limit * 0.25f;
        float ex = (ax - knee) / span;
        float out = knee + span * (ex / (1.0f + ex));
        return (x >= 0.0f) ? out : -out;
    }

    struct StereoBiquad
    {
        float b0 = 1.0f, b1 = 0.0f, b2 = 0.0f, a1 = 0.0f, a2 = 0.0f;
        float z1L = 0.0f, z2L = 0.0f, z1R = 0.0f, z2R = 0.0f;
        void reset() noexcept { z1L = z2L = z1R = z2R = 0.0f; }
        inline float processL(float x) noexcept { float y = b0 * x + z1L; z1L = b1 * x - a1 * y + z2L; z2L = b2 * x - a2 * y; return y; }
        inline float processR(float x) noexcept { float y = b0 * x + z1R; z1R = b1 * x - a1 * y + z2R; z2R = b2 * x - a2 * y; return y; }
        void setLowShelf(float sr, float freq, float q, float dB) noexcept
        {
            float A = std::pow(10.0f, dB / 40.0f);
            float w0 = 6.2831853f * freq / sr;
            float cw = std::cos(w0), sw = std::sin(w0);
            float alpha = sw / (2.0f * q);
            float twoSqrtA = 2.0f * std::sqrt(A) * alpha;
            float a0 = (A + 1.0f) + (A - 1.0f) * cw + twoSqrtA;
            float inv = 1.0f / std::max(1e-6f, a0);
            b0 = (A * ((A + 1.0f) - (A - 1.0f) * cw + twoSqrtA)) * inv;
            b1 = (2.0f * A * ((A - 1.0f) - (A + 1.0f) * cw)) * inv;
            b2 = (A * ((A + 1.0f) - (A - 1.0f) * cw - twoSqrtA)) * inv;
            a1 = (-2.0f * ((A - 1.0f) + (A + 1.0f) * cw)) * inv;
            a2 = ((A + 1.0f) + (A - 1.0f) * cw - twoSqrtA) * inv;
        }
        void setHighShelf(float sr, float freq, float q, float dB) noexcept
        {
            float A = std::pow(10.0f, dB / 40.0f);
            float w0 = 6.2831853f * freq / sr;
            float cw = std::cos(w0), sw = std::sin(w0);
            float alpha = sw / (2.0f * q);
            float twoSqrtA = 2.0f * std::sqrt(A) * alpha;
            float a0 = (A + 1.0f) - (A - 1.0f) * cw + twoSqrtA;
            float inv = 1.0f / std::max(1e-6f, a0);
            b0 = (A * ((A + 1.0f) + (A - 1.0f) * cw + twoSqrtA)) * inv;
            b1 = (-2.0f * A * ((A - 1.0f) + (A + 1.0f) * cw)) * inv;
            b2 = (A * ((A + 1.0f) + (A - 1.0f) * cw - twoSqrtA)) * inv;
            a1 = (2.0f * ((A - 1.0f) - (A + 1.0f) * cw)) * inv;
            a2 = ((A + 1.0f) - (A - 1.0f) * cw - twoSqrtA) * inv;
        }
        void setPeak(float sr, float freq, float q, float dB) noexcept
        {
            float A = std::pow(10.0f, dB / 40.0f);
            float w0 = 6.2831853f * freq / sr;
            float cw = std::cos(w0), sw = std::sin(w0);
            float alpha = sw / (2.0f * q);
            float a0 = 1.0f + alpha / A;
            float inv = 1.0f / std::max(1e-6f, a0);
            b0 = (1.0f + alpha * A) * inv;
            b1 = (-2.0f * cw) * inv;
            b2 = (1.0f - alpha * A) * inv;
            a1 = (-2.0f * cw) * inv;
            a2 = (1.0f - alpha / A) * inv;
        }
    };

    void resetEqState() noexcept { eqLow.reset(); eqMid.reset(); eqHigh.reset(); }

    static inline float fastSin01(float p) noexcept
    {
        p -= std::floor(p);
        float x = p * 2.0f - 1.0f;
        float y = 4.0f * (x - x * std::abs(x));
        return y * (0.225f * std::abs(y) + 0.775f);
    }

    static inline float fastTanh(float x) noexcept
    {
        if (x < -3.0f) return -1.0f;
        if (x >  3.0f) return  1.0f;
        float x2 = x * x;
        return x * (27.0f + x2) / (27.0f + 9.0f * x2);
    }

    static inline float fastTanPi(float normFreq) noexcept
    {
        float x = juce::jlimit(0.0001f, 0.445f, normFreq) * 3.14159265f;
        float x2 = x * x;
        return x * (15.0f - x2) / (15.0f - 6.0f * x2);
    }

    float sr = 44100.0f;

    // 2x OS Distortion state
    float distPrevL = 0.0f, distPrevR = 0.0f, distToneL = 0.0f, distToneR = 0.0f;
    float crushHoldL = 0.0f, crushHoldR = 0.0f, crushCounter = 0.0f;

    // Dual-BBD Juno Ensemble Chorus
    std::vector<float> chorusBufL, chorusBufR;
    int chorusBufSize = 0, chorusWrite = 0;
    float chorusPhase = 0.0f;
    float chorusHpL = 0.0f, chorusHpR = 0.0f, chorusLpL = 0.0f, chorusLpR = 0.0f;
    float bbdPreL = 0.0f, bbdPreR = 0.0f, bbdDeL = 0.0f, bbdDeR = 0.0f;
    float bbdAa1L = 0.0f, bbdAa2L = 0.0f, bbdAa1R = 0.0f, bbdAa2R = 0.0f;
    float bbdRec1L = 0.0f, bbdRec2L = 0.0f, bbdRec1R = 0.0f, bbdRec2R = 0.0f;
    float airShelfLpL = 0.0f, airShelfLpR = 0.0f;

    // 6-Stage Optical Phaser
    float apL[6] {}, apR[6] {};
    float phaserFbL = 0.0f, phaserFbR = 0.0f, phaserPhase = 0.0f;

    // Analog Tape Ping-Pong Delay
    std::vector<float> delayBufL, delayBufR;
    int delayBufSize = 0, delayWrite = 0;
    float delayToneL = 0.0f, delayToneR = 0.0f, delayHpL = 0.0f, delayHpR = 0.0f;
    float delaySmoothL = -1.0f, delaySmoothR = -1.0f, delayModPh = 0.0f;

    // Valhalla-Style 8-Channel Modulated FDN Hall Reverb
    StudioHallReverb hallReverb;

    StereoBiquad eqLow, eqMid, eqHigh;
    float lastEqLow = -999.0f, lastEqMid = -999.0f, lastEqHigh = -999.0f;

    // Master DC Blocker + Limiter
    float dcX1L = 0.0f, dcY1L = 0.0f, dcX1R = 0.0f, dcY1R = 0.0f;
    float limEnv = 0.0f;

    // VHS Tape Machine
    std::vector<float> vhsBufL, vhsBufR;
    int vhsBufSize = 0, vhsWrite = 0;
    float vhsWowPh = 0.0f, vhsFlutPh = 0.0f, vhsLpL = 0.0f, vhsLpR = 0.0f, vhsBumpL = 0.0f, vhsBumpR = 0.0f;

    // OTT 3-Band Multiband Compressor
    float ottLowL = 0.0f, ottLowR = 0.0f, ottHighL = 0.0f, ottHighR = 0.0f;
    float ottEnv[3] { 0.02f, 0.02f, 0.02f };
    float ottTargetGain[3] { 1.0f, 1.0f, 1.0f };
    float ottGainSmooth[3] { 1.0f, 1.0f, 1.0f };

    // Pro Open-Source DSP Engines (Airwindows, RTNeural, Signalsmith Stretch)
    AirwindowsPurestDrive airwindowsPurest;
    AirwindowsTapeStage airwindowsTape;
    NeuralAnalogTubeStage neuralTube;
    SignalsmithShimmerShifter signalsmithShimmer;
    std::vector<float> shimmerInL, shimmerInR, shimmerWetL, shimmerWetR;

    // Diffused Shimmer Reverb
    std::vector<float> shimmerBufL, shimmerBufR;
    int shimmerBufSize = 0, shimmerWrite = 0;
    float shimmerPhase = 0.0f;
    float shimmerLpL = 0.0f, shimmerLpR = 0.0f, shimmerHpL = 0.0f, shimmerHpR = 0.0f;
    std::vector<float> shimDiffBufL[3], shimDiffBufR[3];
    int shimDiffLenL[3] {}, shimDiffLenR[3] {}, shimDiffIdxL[3] {}, shimDiffIdxR[3] {};

    double pumpPhase = 0.0;
    float pumpGainSmooth = 1.0f;
};

} // namespace larus
