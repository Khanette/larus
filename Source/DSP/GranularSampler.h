#pragma once
#include <juce_audio_formats/juce_audio_formats.h>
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
        double wrapped = std::fmod(indexF, static_cast<double>(sz));
        if (wrapped < 0.0) wrapped += static_cast<double>(sz);
        size_t i0 = static_cast<size_t>(wrapped);
        size_t i1 = (i0 + 1) % sz;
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
        dst.sampleRate = reader->sampleRate;
        dst.name = file.getFileNameWithoutExtension();
        dst.left.resize(static_cast<size_t>(maxSamples));
        dst.right.resize(static_cast<size_t>(maxSamples));

        float peak = 0.001f;
        const float* srcL = tmp.getReadPointer(0);
        const float* srcR = (tmp.getNumChannels() > 1) ? tmp.getReadPointer(1) : srcL;
        for (int i = 0; i < maxSamples; ++i)
        {
            dst.left[static_cast<size_t>(i)]  = srcL[i];
            dst.right[static_cast<size_t>(i)] = srcR[i];
            peak = std::max(peak, std::max(std::abs(srcL[i]), std::abs(srcR[i])));
        }
        float norm = 0.90f / peak;
        for (int i = 0; i < maxSamples; ++i)
        {
            dst.left[static_cast<size_t>(i)]  *= norm;
            dst.right[static_cast<size_t>(i)] *= norm;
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
                gr.pitchJit = 1.0 + static_cast<double>(nextRandSigned(rngState) * detune01 * 0.018f);
            }

            // Smooth Hann window (zero grain clicks!)
            float win = 0.5f * (1.0f - std::cos(6.2831853f * gr.phase));
            float sL = 0.0f, sR = 0.0f;
            sample.sampleStereo(gr.readPos, sL, sR);

            float panL = std::cos((gr.pan + 1.0f) * 0.785398f);
            float panR = std::sin((gr.pan + 1.0f) * 0.785398f);
            sumL += sL * win * panL;
            sumR += sR * win * panR;

            gr.readPos += pitchRatio * gr.pitchJit;
            gr.phase += phaseInc;
        }

        outL = sumL * 0.44f;
        outR = sumR * 0.44f;
    }

private:
    struct Grain
    {
        float phase = 0.0f;
        double readPos = 0.0;
        double pitchJit = 1.0;
        float pan = 0.0f;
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
