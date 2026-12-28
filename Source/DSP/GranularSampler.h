#pragma once
#include <juce_audio_formats/juce_audio_formats.h>
#include "ProDSPModules.h"
#include <vector>
#include <array>
#include <memory>
#include <atomic>
#include <cmath>
#include <algorithm>

namespace larus
{

// Thread-safe double-buffered stereo audio sample storage for Engine 6 (Granular Sampler)
struct GranularSampleBuffer
{
    std::vector<float> left;
    std::vector<float> right;
    double sampleRate = 44100.0;
    juce::String name = "Built-in Dream Chime";

    bool isValid() const noexcept { return left.size() >= 64; }

    inline void sampleStereo(double indexF, float& outL, float& outR) const noexcept
    {
        const size_t sz = left.size();
        if (sz < 2) { outL = outR = 0.0f; return; }
        const double szD = static_cast<double>(sz);
        // Fast wrap without expensive x86 std::fmod!
        double wrapped = indexF;
        if (wrapped >= szD || wrapped < 0.0)
            wrapped -= std::floor(wrapped / szD) * szD;
        size_t i0 = static_cast<size_t>(wrapped);
        if (i0 >= sz) i0 = 0;
        size_t i1 = (i0 + 1 < sz) ? (i0 + 1) : 0;
        float frac = static_cast<float>(wrapped - static_cast<double>(i0));
        outL = left[i0]  + frac * (left[i1]  - left[i0]);
        outR = right[i0] + frac * (right[i1] - right[i0]);
    }
};

class GranularSampleBank
{
public:
    GranularSampleBank() = default;

    const GranularSampleBuffer& getSample(int oscIdx) const noexcept
    {
        int s = (oscIdx == 0) ? 0 : 1;
        if (const auto* p = activePtr[static_cast<size_t>(s)].load(std::memory_order_acquire))
            return *p;
        return getDefaultSample(s);
    }

    bool loadFromFile(int oscIdx, const juce::File& file)
    {
        juce::AudioFormatManager fm;
        fm.registerBasicFormats();
        std::unique_ptr<juce::AudioFormatReader> reader(fm.createReaderFor(file));
        if (!reader || reader->lengthInSamples <= 0)
            return false;

        // Cap sample length to 12 seconds to stay light and responsive
        int maxSamples = static_cast<int>(std::min<int64_t>(reader->lengthInSamples, static_cast<int64_t>(reader->sampleRate * 12.0)));
        juce::AudioBuffer<float> tmp(static_cast<int>(std::min<unsigned int>(2u, reader->numChannels)), maxSamples);
        reader->read(&tmp, 0, maxSamples, 0, true, true);

        int s = (oscIdx == 0) ? 0 : 1;
        int nextBuf = nextWriteIdx[static_cast<size_t>(s)];
        nextWriteIdx[static_cast<size_t>(s)] = 1 - nextBuf;
        auto& slotPtr = userSlots[static_cast<size_t>(s)][static_cast<size_t>(nextBuf)];
        if (!slotPtr) slotPtr = std::make_unique<GranularSampleBuffer>();
        auto& dst = *slotPtr;
        dst.name = file.getFileNameWithoutExtension();

        const float* srcL = tmp.getReadPointer(0);
        const float* srcR = (tmp.getNumChannels() > 1) ? tmp.getReadPointer(1) : srcL;

        // Zero-aliasing Voxengo r8brain 24-bit resample to canonical 44.1 kHz if sample rate differs!
        constexpr double kCanonicalSr = 44100.0;
        if (std::abs(reader->sampleRate - kCanonicalSr) > 1.0)
        {
            R8BrainResamplerHelper::resampleChannel(srcL, maxSamples, reader->sampleRate, kCanonicalSr, dst.left);
            if (tmp.getNumChannels() > 1)
                R8BrainResamplerHelper::resampleChannel(srcR, maxSamples, reader->sampleRate, kCanonicalSr, dst.right);
            else
                dst.right = dst.left;
            dst.sampleRate = kCanonicalSr;
        }
        else
        {
            dst.sampleRate = reader->sampleRate;
            dst.left.assign(srcL, srcL + maxSamples);
            dst.right.assign(srcR, srcR + maxSamples);
        }

        const size_t outLen = std::min(dst.left.size(), dst.right.size());
        if (outLen < 64)
            return false;
        dst.left.resize(outLen);
        dst.right.resize(outLen);

        float peak = 0.001f;
        for (size_t i = 0; i < outLen; ++i)
            peak = std::max(peak, std::max(std::abs(dst.left[i]), std::abs(dst.right[i])));
        float norm = 0.90f / peak;
        for (size_t i = 0; i < outLen; ++i)
        {
            dst.left[i]  *= norm;
            dst.right[i] *= norm;
        }

        activePtr[static_cast<size_t>(s)].store(slotPtr.get(), std::memory_order_release);
        return true;
    }

private:
    static const GranularSampleBuffer& getDefaultSample(int oscIdx)
    {
        static const GranularSampleBuffer def0 = []() { GranularSampleBuffer b; buildDefaultSample(b, false); return b; }();
        static const GranularSampleBuffer def1 = []() { GranularSampleBuffer b; buildDefaultSample(b, true);  return b; }();
        return (oscIdx == 0) ? def0 : def1;
    }

    // Built-in rich musical evolving pad/chime sample so Granular sounds gorgeous immediately!
    static void buildDefaultSample(GranularSampleBuffer& dst, bool warmChoir)
    {
        const int len = 44100; // 1-second lush stereo harmonic sample tuned to C4 (261.63 Hz)
        dst.sampleRate = 44100.0;
        dst.name = warmChoir ? "Built-in Synth Choir" : "Built-in Crystal Pad";
        dst.left.resize(static_cast<size_t>(len));
        dst.right.resize(static_cast<size_t>(len));

        const double baseF = 262.0; // Exact integer cycles over 1.0s (44100 samples) -> 0.0 loop wrap click!
        const double twoPi = 6.283185307179586;
        for (int i = 0; i < len; ++i)
        {
            double t = static_cast<double>(i) / 44100.0;
            double morph = 0.5 - 0.5 * std::cos(twoPi * t); // Smoothly periodic 0->1->0 (seamless wrap!)
            double morph2 = 0.5 - 0.5 * std::cos(twoPi * 2.0 * t);
            double sL = 0.0, sR = 0.0;
            if (!warmChoir)
            {
                // Lush ethereal crystalline shimmer cloud (warm fundamental + octave + fifth + bell air, all exact integer cycles!)
                sL += 0.48 * std::sin(twoPi * baseF * t) + 0.14 * std::sin(twoPi * (baseF + 1.0) * t + 0.5);
                sR += 0.48 * std::sin(twoPi * (baseF - 1.0) * t + 0.4) + 0.14 * std::sin(twoPi * baseF * t + 1.1);
                sL += (0.26 + 0.14 * morph) * std::sin(twoPi * baseF * 2.0 * t);
                sR += (0.26 + 0.14 * morph) * std::sin(twoPi * (baseF * 2.0 + 1.0) * t + 0.9);
                sL += (0.19 + 0.08 * morph2) * std::sin(twoPi * baseF * 3.0 * t + 0.2);
                sR += (0.19 + 0.08 * morph2) * std::sin(twoPi * (baseF * 3.0 - 1.0) * t + 1.3);
                sL += (0.14 * (0.4 + 0.6 * morph)) * std::sin(twoPi * baseF * 4.0 * t);
                sR += (0.14 * (0.4 + 0.6 * morph)) * std::sin(twoPi * (baseF * 4.0 + 2.0) * t + 0.6);
                sL += (0.09 * morph) * std::sin(twoPi * baseF * 6.0 * t);
                sR += (0.09 * morph) * std::sin(twoPi * (baseF * 6.0 - 2.0) * t + 1.7);
            }
            else
            {
                // Lush velvet vocal choir formant pad (rich ensemble detune + vocal 3rd/5th formants, exact integer cycles!)
                sL += 0.46 * std::sin(twoPi * baseF * t) + 0.18 * std::sin(twoPi * (baseF + 1.0) * t + 0.8);
                sR += 0.46 * std::sin(twoPi * (baseF - 1.0) * t + 0.3) + 0.18 * std::sin(twoPi * (baseF + 2.0) * t + 1.4);
                sL += 0.28 * std::sin(twoPi * (baseF * 1.5) * t);
                sR += 0.28 * std::sin(twoPi * (baseF * 1.5 + 1.0) * t + 0.7);
                sL += (0.22 + 0.12 * morph) * std::sin(twoPi * baseF * 2.0 * t + 0.3);
                sR += (0.22 + 0.12 * morph) * std::sin(twoPi * (baseF * 2.0 - 1.0) * t + 1.1);
                sL += (0.18 * (0.4 + 0.6 * morph)) * std::sin(twoPi * baseF * 3.0 * t);
                sR += (0.18 * (0.4 + 0.6 * morph)) * std::sin(twoPi * (baseF * 3.0 + 1.0) * t + 0.6);
                sL += (0.10 * morph2) * std::sin(twoPi * baseF * 5.0 * t);
                sR += (0.10 * morph2) * std::sin(twoPi * (baseF * 5.0 - 1.0) * t + 0.9);
            }
            dst.left[static_cast<size_t>(i)]  = static_cast<float>(sL * 0.68);
            dst.right[static_cast<size_t>(i)] = static_cast<float>(sR * 0.68);
        }
    }

    // Lazily allocated ONLY when user loads a custom WAV sample (saves 2.82 MB per instance!)
    std::array<std::array<std::unique_ptr<GranularSampleBuffer>, 2>, 2> userSlots;
    std::array<int, 2> nextWriteIdx { 0, 0 };
    std::array<std::atomic<const GranularSampleBuffer*>, 2> activePtr { nullptr, nullptr };
};

// Per-voice 6-grain overlapping Hann-windowed velvety granular cloud player
class GranularVoicePlayer
{
public:
    static constexpr int kNumGrains = 6;

    void reset(float pos01, uint32_t& rngState) noexcept
    {
        for (int g = 0; g < kNumGrains; ++g)
        {
            grains[static_cast<size_t>(g)].phase = static_cast<float>(g) / static_cast<float>(kNumGrains);
            grains[static_cast<size_t>(g)].readPos = 0.0;
            grains[static_cast<size_t>(g)].pan = (g % 2 == 0 ? -0.35f : 0.35f);
            grains[static_cast<size_t>(g)].needsInit = true;
            grains[static_cast<size_t>(g)].jitter = nextRandSigned(rngState) * 0.02f;
        }
        juce::ignoreUnused(pos01);
    }

    // High-throughput Grain-Outer / Sample-Inner block renderer (~3x faster than sample-by-sample!)
    void processBlock(const GranularSampleBuffer& sample,
                      float freqHz,
                      float sampleRate,
                      float pos01,
                      float warp01,
                      float detune01,
                      float width01,
                      uint32_t& rngState,
                      float* outL,
                      float* outR,
                      int numSamples,
                      float scaleL,
                      float scaleR) noexcept
    {
        if (numSamples <= 0) return;
        std::fill(outL, outL + numSamples, 0.0f);
        std::fill(outR, outR + numSamples, 0.0f);
        if (!sample.isValid()) return;

        const size_t sz = sample.left.size();
        const float* sLData = sample.left.data();
        const float* sRData = sample.right.data();
        const double bufLen = static_cast<double>(sz);
        const double pitchRatio = (static_cast<double>(freqHz) / 261.625565) * (sample.sampleRate / std::max(8000.0, static_cast<double>(sampleRate)));
        const float grainDurSec = 0.035f + 0.205f * (1.0f - juce::jlimit(0.0f, 1.0f, warp01 * 0.85f));
        const float phaseInc = 1.0f / std::max(64.0f, grainDurSec * sampleRate);
        const float* hann = getHannLUT().data();

        const float gScaleL = 0.44f * scaleL;
        const float gScaleR = 0.44f * scaleR;

        for (int g = 0; g < kNumGrains; ++g)
        {
            auto& gr = grains[static_cast<size_t>(g)];
            float ph = gr.phase;
            double rp = gr.readPos;
            double step = pitchRatio * gr.pitchJit;
            float pL = gr.panL * gScaleL;
            float pR = gr.panR * gScaleR;
            bool needInit = gr.needsInit;

            for (int i = 0; i < numSamples; ++i)
            {
                if (needInit || ph >= 1.0f)
                {
                    if (ph >= 1.0f) ph -= 1.0f;
                    needInit = false;
                    float scatter = nextRandSigned(rngState) * (0.015f + 0.08f * detune01);
                    double startNorm = juce::jlimit(0.0, 0.98, static_cast<double>(pos01 + scatter));
                    rp = startNorm * bufLen;
                    gr.pan = nextRandSigned(rngState) * width01 * 0.65f;
                    gr.panL = std::cos((gr.pan + 1.0f) * 0.785398f);
                    gr.panR = std::sin((gr.pan + 1.0f) * 0.785398f);
                    pL = gr.panL * gScaleL;
                    pR = gr.panR * gScaleR;
                    gr.pitchJit = 1.0 + static_cast<double>(nextRandSigned(rngState) * detune01 * 0.018f);
                    step = pitchRatio * gr.pitchJit;
                }

                float hPos = ph * 512.0f;
                int hi = static_cast<int>(hPos);
                if (hi > 511) hi = 511;
                float hf = hPos - static_cast<float>(hi);
                float win = hann[hi] + hf * (hann[hi + 1] - hann[hi]);

                if (rp >= bufLen) rp -= std::floor(rp / bufLen) * bufLen;
                size_t i0 = static_cast<size_t>(rp);
                if (i0 >= sz) i0 = 0;
                size_t i1 = (i0 + 1 < sz) ? (i0 + 1) : 0;
                float fr = static_cast<float>(rp - static_cast<double>(i0));
                float sL = sLData[i0] + fr * (sLData[i1] - sLData[i0]);
                float sR = sRData[i0] + fr * (sRData[i1] - sRData[i0]);

                outL[i] += sL * win * pL;
                outR[i] += sR * win * pR;

                rp += step;
                ph += phaseInc;
            }

            gr.phase = ph;
            gr.readPos = rp;
            gr.needsInit = needInit;
        }
    }

    inline void process(const GranularSampleBuffer& sample,
                        float freqHz,
                        float sampleRate,
                        float pos01,
                        float warp01,
                        float detune01,
                        float width01,
                        uint32_t& rngState,
                        float& outL,
                        float& outR) noexcept
    {
        if (!sample.isValid()) { outL = outR = 0.0f; return; }

        const double bufLen = static_cast<double>(sample.left.size());
        // Root note C4 = 261.625565 Hz
        const double pitchRatio = (static_cast<double>(freqHz) / 261.625565) * (sample.sampleRate / std::max(8000.0, static_cast<double>(sampleRate)));
        // Grain duration: 35ms .. 240ms controlled by warp01
        const float grainDurSec = 0.035f + 0.205f * (1.0f - juce::jlimit(0.0f, 1.0f, warp01 * 0.85f));
        const float phaseInc = 1.0f / std::max(64.0f, grainDurSec * sampleRate);

        const auto& hann = getHannLUT();
        float sumL = 0.0f, sumR = 0.0f;
        for (int g = 0; g < kNumGrains; ++g)
        {
            auto& gr = grains[static_cast<size_t>(g)];
            if (gr.needsInit || gr.phase >= 1.0f)
            {
                if (gr.phase >= 1.0f) gr.phase -= 1.0f;
                gr.needsInit = false;
                float scatter = nextRandSigned(rngState) * (0.015f + 0.08f * detune01);
                double startNorm = juce::jlimit(0.0, 0.98, static_cast<double>(pos01 + scatter));
                gr.readPos = startNorm * bufLen;
                gr.pan = nextRandSigned(rngState) * width01 * 0.65f;
                // Precompute stereo pan gains ONCE per grain spawn (eliminates 12x std::sin/cos per voice per sample!)
                gr.panL = std::cos((gr.pan + 1.0f) * 0.785398f);
                gr.panR = std::sin((gr.pan + 1.0f) * 0.785398f);
                gr.pitchJit = 1.0 + static_cast<double>(nextRandSigned(rngState) * detune01 * 0.018f);
            }

            // Smooth Hann window from L1 LUT (zero std::cos per sample!)
            float hPos = gr.phase * 512.0f;
            int hi = juce::jlimit(0, 511, static_cast<int>(hPos));
            float hf = hPos - static_cast<float>(hi);
            float win = hann[static_cast<size_t>(hi)] + hf * (hann[static_cast<size_t>(hi + 1)] - hann[static_cast<size_t>(hi)]);

            float sL = 0.0f, sR = 0.0f;
            sample.sampleStereo(gr.readPos, sL, sR);

            sumL += sL * win * gr.panL;
            sumR += sR * win * gr.panR;

            gr.readPos += pitchRatio * gr.pitchJit;
            if (gr.readPos >= bufLen) gr.readPos -= std::floor(gr.readPos / bufLen) * bufLen;
            gr.phase += phaseInc;
        }

        outL = sumL * 0.44f;
        outR = sumR * 0.44f;
    }

private:
    static const std::array<float, 513>& getHannLUT() noexcept
    {
        static const std::array<float, 513> lut = []()
        {
            std::array<float, 513> t {};
            for (int i = 0; i <= 512; ++i)
                t[static_cast<size_t>(i)] = 0.5f * (1.0f - std::cos(6.2831853f * static_cast<float>(i) / 512.0f));
            return t;
        }();
        return lut;
    }

    struct Grain
    {
        float phase = 0.0f;
        double readPos = 0.0;
        double pitchJit = 1.0;
        float pan = 0.0f;
        float panL = 0.7071f;
        float panR = 0.7071f;
        float jitter = 0.0f;
        bool needsInit = true;
    };

    static inline float nextRandSigned(uint32_t& state) noexcept
    {
        state = state * 1664525u + 1013904223u;
        return static_cast<float>(static_cast<int32_t>(state)) / 2147483648.0f;
    }

    std::array<Grain, kNumGrains> grains;
};

} // namespace larus
