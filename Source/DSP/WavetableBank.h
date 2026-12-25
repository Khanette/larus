#pragma once
#include <vector>
#include <array>
#include <memory>
#include <cmath>
#include <algorithm>
#include <atomic>
#include <juce_core/juce_core.h>

namespace larus
{

// Band-Limited Mipmapped Wavetable (6 octave mipmaps x 32 morph frames x 256 samples = 196 KB/table)
// Eliminates high-frequency aliasing noise across the entire MIDI keyboard while fitting in CPU L2/L3 cache!
struct Wavetable
{
    static constexpr int kNumMipmaps = 6;   // Max harmonics per mip: 64, 32, 16, 8, 4, 1
    static constexpr int kNumFrames  = 32;
    static constexpr int kFrameSize  = 256;
    static constexpr int kNumTables  = 10;

    static constexpr int kMaxHarmonics[kNumMipmaps] = { 64, 32, 16, 8, 4, 1 };

    // Flat heap storage: [mip][frame][sample]
    std::vector<float> data;
    juce::String name;

    Wavetable() : data(static_cast<size_t>(kNumMipmaps * kNumFrames * kFrameSize), 0.0f) {}

    inline float* framePtr(int mip, int frameIdx) noexcept
    {
        return data.data() + (static_cast<size_t>(mip) * kNumFrames + static_cast<size_t>(frameIdx)) * kFrameSize;
    }

    inline const float* framePtr(int mip, int frameIdx) const noexcept
    {
        return data.data() + (static_cast<size_t>(mip) * kNumFrames + static_cast<size_t>(frameIdx)) * kFrameSize;
    }

    // 4-point cubic Hermite interpolation for silky-smooth, alias-free readout
    static inline float sampleCubic(const float* fr, float phase01) noexcept
    {
        constexpr int mask = kFrameSize - 1;
        float idx = phase01 * kFrameSize;
        int i1 = static_cast<int>(idx) & mask;
        float t = idx - std::floor(idx);

        float y0 = fr[(i1 - 1) & mask];
        float y1 = fr[i1];
        float y2 = fr[(i1 + 1) & mask];
        float y3 = fr[(i1 + 2) & mask];

        float c0 = y1;
        float c1 = 0.5f * (y2 - y0);
        float c2 = y0 - 2.5f * y1 + 2.0f * y2 - 0.5f * y3;
        float c3 = 0.5f * (y3 - y0) + 1.5f * (y1 - y2);
        return ((c3 * t + c2) * t + c1) * t + c0;
    }

    // Anti-aliased band-limited sample using note frequency & sample rate
    inline float sampleBandLimited(float phase01, float wtPos01, float freqHz, float sampleRate) const noexcept
    {
        float p = phase01 - std::floor(phase01);
        float pos = juce::jlimit(0.0f, 1.0f, wtPos01) * (kNumFrames - 1);
        int f0 = static_cast<int>(pos);
        int f1 = std::min(f0 + 1, kNumFrames - 1);
        float fFrac = pos - static_cast<float>(f0);

        // Choose mipmap level so highest harmonic stays safely below 0.44 * sampleRate
        float maxSafeH = std::max(1.0f, (0.44f * sampleRate) / std::max(20.0f, freqHz));
        float mipFloat = std::log2(64.0f / std::min(64.0f, maxSafeH));
        mipFloat = juce::jlimit(0.0f, static_cast<float>(kNumMipmaps - 1), mipFloat);

        int m0 = static_cast<int>(mipFloat);
        int m1 = std::min(m0 + 1, kNumMipmaps - 1);
        float mFrac = mipFloat - static_cast<float>(m0);

        auto evalMip = [&](int m) noexcept -> float
        {
            float v0 = sampleCubic(framePtr(m, f0), p);
            float v1 = sampleCubic(framePtr(m, f1), p);
            return v0 + fFrac * (v1 - v0);
        };

        float out0 = evalMip(m0);
        if (mFrac < 0.001f || m0 == m1) return out0;
        float out1 = evalMip(m1);
        return out0 + mFrac * (out1 - out0);
    }

    // UI preview helper (uses highest-detail mipmap 0)
    inline float sample(float phase01, float wtPos01) const noexcept
    {
        float p = phase01 - std::floor(phase01);
        float pos = juce::jlimit(0.0f, 1.0f, wtPos01) * (kNumFrames - 1);
        int f0 = static_cast<int>(pos);
        int f1 = std::min(f0 + 1, kNumFrames - 1);
        float fFrac = pos - static_cast<float>(f0);
        float v0 = sampleCubic(framePtr(0, f0), p);
        float v1 = sampleCubic(framePtr(0, f1), p);
        return v0 + fFrac * (v1 - v0);
    }

    // Build all 7 band-limited mipmaps from a single frame's harmonic spectrum (cos & sin coeffs up to 64)
    void synthesizeFrameMipmaps(int frameIdx, const float* sinCoeffs, const float* cosCoeffs, int numHarmonics);
};

class WavetableBank
{
public:
    WavetableBank();

    const Wavetable& getTable(int index) const noexcept
    {
        int clamped = juce::jlimit(0, Wavetable::kNumTables - 1, index);
        if (clamped == 8)
        {
            if (const auto* p = activeCustomAPtr.load(std::memory_order_acquire))
                return *p;
            return getDefaultCustomTable(0);
        }
        if (clamped == 9)
        {
            if (const auto* p = activeCustomBPtr.load(std::memory_order_acquire))
                return *p;
            return getDefaultCustomTable(1);
        }
        return getSharedFactoryTables()[static_cast<size_t>(clamped)];
    }

    void setCustomHarmonics(int slot,
                            const std::vector<float>& harmonicsStart,
                            const std::vector<float>& harmonicsEnd,
                            const juce::String& customName = {});

    std::vector<float> getCustomHarmonicsStart(int slot) const;
    std::vector<float> getCustomHarmonicsEnd(int slot) const;

private:
    static const std::vector<Wavetable>& getSharedFactoryTables();
    static const Wavetable& getDefaultCustomTable(int slot);
    static void buildBasicShapes(Wavetable& wt);
    static void buildAnalogSynthwave(Wavetable& wt);
    static void buildHyperSuperSaw(Wavetable& wt);
    static void buildFmMetallic(Wavetable& wt);
    static void buildVocalFormant(Wavetable& wt);
    static void buildReeseNeuro(Wavetable& wt);
    static void buildRetroChiptune(Wavetable& wt);
    static void buildGlassPluck(Wavetable& wt);
    static void buildFromHarmonics(Wavetable& wt,
                                   const std::vector<float>& hStart,
                                   const std::vector<float>& hEnd);

    // Lazily allocated ONLY when user/AI creates a custom wavetable (saves 3.67 MB per instance!)
    std::array<std::unique_ptr<Wavetable>, 2> customA;
    std::array<std::unique_ptr<Wavetable>, 2> customB;
    int nextCustomAIdx = 0;
    int nextCustomBIdx = 0;
    std::atomic<const Wavetable*> activeCustomAPtr { nullptr };
    std::atomic<const Wavetable*> activeCustomBPtr { nullptr };

    mutable juce::SpinLock customLock;
    std::vector<float> savedStartA, savedEndA;
    std::vector<float> savedStartB, savedEndB;
};

} // namespace larus
