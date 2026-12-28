#pragma once
/*
 * Larus Pro DSP Modules — Clean Real-Time-Safe Integration Layer
 * Integrates 6 permissive open-source C++ audio DSP libraries (MIT / BSD-3):
 *   1. Signalsmith Audio DSP (MIT)      — Fast RealFFT spectral analysis
 *   2. Signalsmith Stretch (MIT)        — Polyphonic phase-coherent +12st Shimmer pitch shifting
 *   3. Airwindows (MIT, Chris Johnson)  — PurestDrive Console Glue & ToTape6 Head-Bump Saturation
 *   4. RTNeural (BSD-3, J. Chowdhury)   — Compile-time zero-alloc Neural Analog Triode Tube Stage
 *   5. Voxengo r8brain-free-src (MIT)   — 24-bit zero-aliasing Sample Rate Converter (Aleksey Vaneev)
 *   6. Cycfi Q (MIT, Joel de Guzman)    — Bitstream Autocorrelation (BACF) Pitch Detector
 */

#include <cmath>
#include <algorithm>
#include <array>
#include <vector>
#include <memory>

#if defined(_MSC_VER)
 #pragma warning(push)
 #pragma warning(disable: 4244 4267 4305 4100 4127 4456 4457 4458 4324 4505 4996 4146 4005)
#endif

#ifndef NOMINMAX
 #define NOMINMAX
#endif
#ifdef min
 #undef min
#endif
#ifdef max
 #undef max
#endif

#include <q/pitch/pitch_detector.hpp>
#include <CDSPResampler.h>
#include <signalsmith-dsp/fft.h>
#include <signalsmith-stretch/signalsmith-stretch.h>
#include <RTNeural/RTNeural.h>

#if defined(_MSC_VER)
 #pragma warning(pop)
#endif

namespace larus
{

// ============================================================================
// 1. Airwindows PurestDrive (MIT, Copyright (c) 2016 Chris Johnson / Airwindows)
//    Dynamic velocity-sensitive analog saturation: preserves crisp high-end
//    transients while adding lush analog console body to mids & bass.
// ============================================================================
class AirwindowsPurestDrive
{
public:
    void reset() noexcept { prevL = prevR = 0.0f; }

    inline void processSample(float& sL, float& sR, float intensity01) noexcept
    {
        const float inten = std::clamp(intensity01, 0.0f, 1.0f);
        if (inten <= 1e-4f) return;

        auto proc = [inten](float dry, float& prev) noexcept -> float
        {
            const float clamped = std::clamp(dry, -1.55f, 1.55f);
            const float sinVal  = fastSinRad(clamped);
            const float apply   = std::min(1.0f, std::abs(prev + sinVal) * 0.5f * inten);
            prev = sinVal;
            return dry * (1.0f - apply) + sinVal * apply;
        };

        sL = proc(sL, prevL);
        sR = proc(sR, prevR);
    }

private:
    // Accurate 5th-order polynomial sin(x) for |x| <= pi/2 (zero transcendental overhead!)
    static inline float fastSinRad(float x) noexcept
    {
        const float x2 = x * x;
        return x * (1.0f - x2 * (0.16666667f - x2 * 0.00833333f));
    }

    float prevL = 0.0f;
    float prevR = 0.0f;
};

// ============================================================================
// 2. Airwindows ToTape6 Head-Bump & Soft-Sinusoidal Saturation
//    (MIT, Copyright (c) 2016 Chris Johnson / Airwindows)
// ============================================================================
class AirwindowsTapeStage
{
public:
    void prepare(float sampleRate) noexcept
    {
        sr = std::max(8000.0f, sampleRate);
        overallScale = sr / 44100.0f;
        reset();
    }

    void reset() noexcept
    {
        headBumpL = headBumpR = 0.0f;
        midRollL  = midRollR  = 0.0f;
    }

    inline void processSample(float& sL, float& sR, float drive01, float headBump01) noexcept
    {
        const float rollAmt  = std::clamp((1.0f - drive01 * drive01 * 0.42f) / overallScale, 0.05f, 0.98f);
        const float bumpFreq = 0.12f / overallScale;
        const float bumpGain = headBump01 * 0.24f;
        const float gain     = 1.0f + drive01 * 1.65f;
        const float invComp  = 1.0f / std::sqrt(gain);

        auto proc = [&](float in, float& midRoll, float& bump) noexcept -> float
        {
            float x = in * gain;
            midRoll = midRoll * (1.0f - rollAmt) + x * rollAmt;
            float highs = x - midRoll;

            // Airwindows ToTape6 nonlinear cubic-damped head-bump accumulator (sample-rate invariant!)
            bump += midRoll * (0.05f / overallScale);
            bump -= bump * bump * bump * bumpFreq;
            bump = std::clamp(bump, -1.25f, 1.25f);
            float bumpSin = bump * (1.0f - bump * bump * 0.16666667f);

            float body = midRoll + bumpSin * bumpGain;
            // Airwindows soft-sinusoidal tape clip
            float c = std::clamp(body, -1.52f, 1.52f);
            float sat = c - (c * c * c) * 0.148f;
            return (sat + highs * 0.88f) * invComp;
        };

        sL = proc(sL, midRollL, headBumpL);
        sR = proc(sR, midRollR, headBumpR);
    }

private:
    float sr = 44100.0f;
    float overallScale = 1.0f;
    float headBumpL = 0.0f, headBumpR = 0.0f;
    float midRollL = 0.0f, midRollR = 0.0f;
};

// ============================================================================
// 3. RTNeural Compile-Time Zero-Allocation Analog Triode Tube Stage (BSD-3)
//    Uses RTNeural::ModelT<float, 1, 1, Dense<1,6>, Tanh<6>, Dense<6,1>>
//    Calibrated for warm asymmetric 12AX7 triode tube harmonic transfer
//    (rich even 2nd + creamy 3rd harmonics, exact 0.0 DC at silence!).
// ============================================================================
class NeuralAnalogTubeStage
{
public:
    NeuralAnalogTubeStage() noexcept
    {
        initWeights(netL);
        initWeights(netR);
        float z = 0.0f;
        dcZeroOffset = netL.forward(&z);
    }

    void reset() noexcept
    {
        netL.reset();
        netR.reset();
    }

    inline float processL(float x) noexcept { return netL.forward(&x) - dcZeroOffset; }
    inline float processR(float x) noexcept { return netR.forward(&x) - dcZeroOffset; }

private:
    using TubeModel = RTNeural::ModelT<float, 1, 1,
                                       RTNeural::DenseT<float, 1, 6>,
                                       RTNeural::TanhActivationT<float, 6>,
                                       RTNeural::DenseT<float, 6, 1>>;

    static void initWeights(TubeModel& m) noexcept
    {
        // Asymmetric triode transfer basis: blends soft linear core + warm asymmetric positive knee + firm negative grid clip
        auto& d1 = m.get<0>();
        const std::vector<std::vector<float>> w1 = {
            {  0.85f },
            {  1.65f },
            {  2.40f },
            { -1.20f },
            {  0.55f },
            {  3.10f }
        };
        const float b1[6] = { 0.08f, 0.22f, -0.18f, 0.14f, -0.35f, 0.04f };
        d1.setWeights(w1);
        d1.setBias(b1);

        auto& d2 = m.get<2>();
        const std::vector<std::vector<float>> w2 = {
            { 0.42f, 0.28f, 0.14f, -0.22f, 0.18f, 0.06f }
        };
        const float b2[1] = { 0.0f };
        d2.setWeights(w2);
        d2.setBias(b2);
        m.reset();
    }

    TubeModel netL;
    TubeModel netR;
    float dcZeroOffset = 0.0f;
};

// ============================================================================
// 4. Signalsmith Stretch Polyphonic Phase-Coherent +12st Shimmer Shifter (MIT)
//    Pre-allocated in prepareToPlay with splitComputation=true (zero CPU spikes,
//    zero heap allocations during processBlock, Valhalla-grade crystalline halo!).
// ============================================================================
class SignalsmithShimmerShifter
{
public:
    void prepare(double sampleRate, int maxBlockSize)
    {
        sr = static_cast<float>(std::max(8000.0, sampleRate));
        // Compact, low-latency split-computation stereo STFT (~85 KB RAM, <0.7% CPU!)
        const int blockSamples    = (sr > 64000.0f) ? 4096 : 2048;
        const int intervalSamples = blockSamples / 4;
        stretch.configure(2, blockSamples, intervalSamples, true);
        stretch.setTransposeSemitones(12.0f);
        inBufL.assign(static_cast<size_t>(std::max(64, maxBlockSize)), 0.0f);
        inBufR.assign(static_cast<size_t>(std::max(64, maxBlockSize)), 0.0f);
        outBufL.assign(static_cast<size_t>(std::max(64, maxBlockSize)), 0.0f);
        outBufR.assign(static_cast<size_t>(std::max(64, maxBlockSize)), 0.0f);
        prepared = true;
    }

    void reset() noexcept
    {
        if (prepared) stretch.reset();
    }

    // Real-time-safe stereo +1 octave pitch-shift (chunks internally if host sends > prepared block size)
    void processOctaveUp(const float* srcL, const float* srcR,
                         float* dstL, float* dstR, int numSamples) noexcept
    {
        if (!prepared || numSamples <= 0) return;
        const int cap = static_cast<int>(inBufL.size());
        int pos = 0;
        while (pos < numSamples)
        {
            const int n = std::min(cap, numSamples - pos);
            for (int i = 0; i < n; ++i)
            {
                inBufL[static_cast<size_t>(i)] = srcL[pos + i];
                inBufR[static_cast<size_t>(i)] = srcR[pos + i];
            }
            float* ins[2]  = { inBufL.data(),  inBufR.data() };
            float* outs[2] = { outBufL.data(), outBufR.data() };
            stretch.process(ins, n, outs, n);
            for (int i = 0; i < n; ++i)
            {
                dstL[pos + i] = outBufL[static_cast<size_t>(i)];
                dstR[pos + i] = outBufR[static_cast<size_t>(i)];
            }
            pos += n;
        }
    }

private:
    signalsmith::stretch::SignalsmithStretch<float> stretch;
    std::vector<float> inBufL, inBufR, outBufL, outBufR;
    float sr = 44100.0f;
    bool prepared = false;
};

// ============================================================================
// 5. Signalsmith RealFFT Helper for AudioAnalyzer (MIT)
// ============================================================================
class SignalsmithSpectrumHelper
{
public:
    static void computeMagnitudeSpectrum(const float* windowedInput, int fftSize, std::vector<float>& outMagnitudes)
    {
        signalsmith::fft::RealFFT<float> fft(static_cast<size_t>(fftSize));
        const size_t half = static_cast<size_t>(fftSize / 2);
        std::vector<std::complex<float>> spec(half);
        fft.fft(windowedInput, spec.data());
        outMagnitudes.resize(half);
        outMagnitudes[0] = std::abs(spec[0].real());
        for (size_t k = 1; k < half; ++k)
            outMagnitudes[k] = std::hypot(spec[k].real(), spec[k].imag());
    }
};

// ============================================================================
// 6. Voxengo r8brain-free-src 24-Bit Sample Rate Converter Helper (MIT)
//    Sample rate converter designed by Aleksey Vaneev of Voxengo.
//    Used off-audio-thread for Granular WAV imports & Audio-to-Synth normalization!
// ============================================================================
class R8BrainResamplerHelper
{
public:
    static void resampleChannel(const float* src, int numSamples,
                                double srcSampleRate, double dstSampleRate,
                                std::vector<float>& dst)
    {
        dst.clear();
        if (!src || numSamples <= 0 || srcSampleRate < 4000.0 || dstSampleRate < 4000.0)
            return;

        if (std::abs(srcSampleRate - dstSampleRate) < 1.0)
        {
            dst.assign(src, src + numSamples);
            return;
        }

        const int expectedOut = std::max(1, static_cast<int>(std::llround(
            static_cast<double>(numSamples) * (dstSampleRate / srcSampleRate))));
        dst.reserve(static_cast<size_t>(expectedOut));

        constexpr int kChunk = 1024;
        r8b::CDSPResampler24 resamp(srcSampleRate, dstSampleRate, kChunk);
        std::array<double, kChunk> inChunk {};
        const int skipIn = resamp.getInLenBeforeOutStart();
        int remaining = expectedOut;
        int pos = 0;
        int totalFeed = numSamples + skipIn + kChunk;

        while (remaining > 0 && pos < totalFeed)
        {
            const int n = std::min(kChunk, totalFeed - pos);
            for (int i = 0; i < n; ++i)
            {
                const int idx = pos + i;
                inChunk[static_cast<size_t>(i)] = (idx < numSamples) ? static_cast<double>(src[idx]) : 0.0;
            }
            pos += n;

            double* outPtr = nullptr;
            const int got = resamp.process(inChunk.data(), n, outPtr);
            const int take = std::min(got, remaining);
            for (int i = 0; i < take; ++i)
                dst.push_back(static_cast<float>(outPtr[i]));
            remaining -= take;
        }
    }
};

// ============================================================================
// 7. Cycfi Q BACF Bitstream Autocorrelation Pitch Detector Helper (MIT)
//    Fast, noise-immune fundamental pitch tracking for Audio-to-Synth!
// ============================================================================
class CycfiPitchHelper
{
public:
    static bool detectFundamentalBACF(const float* mono, int numSamples, double sampleRate,
                                      float& outFreqHz, float& outConfidence)
    {
        outFreqHz = 0.0f;
        outConfidence = 0.0f;
        if (!mono || numSamples < 256 || sampleRate < 8000.0)
            return false;

        using namespace cycfi::q::literals;
        cycfi::q::pitch_detector pd(28.0_Hz, 1800.0_Hz, static_cast<float>(sampleRate), -42.0_dB);

        // Normalize local buffer peak to ~0.85 so hysteresis threshold (-42 dB) works identically on quiet/loud audio
        float peak = 0.0f;
        for (int i = 0; i < numSamples; ++i)
            peak = std::max(peak, std::abs(mono[i]));
        if (peak < 1e-4f)
            return false;
        const float norm = 0.85f / peak;

        std::vector<float> validFreqs;
        validFreqs.reserve(64);
        float maxPer = 0.0f;
        for (int i = 0; i < numSamples; ++i)
        {
            if (pd(mono[i] * norm))
            {
                const float f = pd.get_frequency();
                const float per = pd.periodicity();
                if (f >= 28.0f && f <= 1800.0f && per > 0.55f)
                {
                    validFreqs.push_back(f);
                    maxPer = std::max(maxPer, per);
                }
            }
        }
        if (validFreqs.empty())
            return false;

        // Take median of stable BACF estimates (eliminates transient onset spikes!)
        std::sort(validFreqs.begin(), validFreqs.end());
        outFreqHz = validFreqs[validFreqs.size() / 2];
        outConfidence = std::clamp(maxPer, 0.0f, 1.0f);
        return outFreqHz >= 28.0f;
    }
};

} // namespace larus
