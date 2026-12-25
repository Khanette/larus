#pragma once
#include <array>
#include <vector>
#include <atomic>
#include <algorithm>
#include <cmath>
#include <juce_core/juce_core.h>

namespace larus
{

// Thread-safe drawable MSEG / Custom LFO Curve (double-buffered 256-sample LUT!)
struct CustomLfoCurve
{
    static constexpr int kTableSize = 256;

    struct Point
    {
        float x = 0.0f; // 0..1
        float y = 0.5f; // 0..1 (maps to -1..+1 modulation)
    };

    CustomLfoCurve()
    {
        setPresetPump();
    }

    void setPoints(std::vector<Point> pts)
    {
        if (pts.size() < 2)
            pts = { {0.0f, 0.0f}, {1.0f, 1.0f} };

        std::sort(pts.begin(), pts.end(), [](const Point& a, const Point& b) { return a.x < b.x; });
        pts.front().x = 0.0f;
        pts.back().x  = 1.0f;
        for (auto& pt : pts)
        {
            pt.x = juce::jlimit(0.0f, 1.0f, pt.x);
            pt.y = juce::jlimit(0.0f, 1.0f, pt.y);
        }

        int nextBuf = 1 - activeBuf.load(std::memory_order_relaxed);
        auto& lut = luts[static_cast<size_t>(nextBuf)];

        for (int i = 0; i < kTableSize; ++i)
        {
            float t = static_cast<float>(i) / static_cast<float>(kTableSize - 1);
            size_t seg = 0;
            while (seg + 1 < pts.size() && pts[seg + 1].x < t)
                ++seg;
            const auto& p0 = pts[seg];
            const auto& p1 = pts[std::min(seg + 1, pts.size() - 1)];
            float dx = std::max(1e-5f, p1.x - p0.x);
            float frac = juce::jlimit(0.0f, 1.0f, (t - p0.x) / dx);
            float val01 = p0.y + frac * (p1.y - p0.y);
            lut[static_cast<size_t>(i)] = val01 * 2.0f - 1.0f;
        }

        activeBuf.store(nextBuf, std::memory_order_release);
        const juce::SpinLock::ScopedLockType sl(lock);
        savedPoints = std::move(pts);
    }

    std::vector<Point> getPoints() const
    {
        const juce::SpinLock::ScopedLockType sl(lock);
        return savedPoints;
    }

    inline float sample(float phase01) const noexcept
    {
        float p = phase01 - std::floor(phase01);
        float idx = p * static_cast<float>(kTableSize - 1);
        int i0 = static_cast<int>(idx);
        int i1 = std::min(i0 + 1, kTableSize - 1);
        float frac = idx - static_cast<float>(i0);
        const auto& lut = luts[static_cast<size_t>(activeBuf.load(std::memory_order_acquire))];
        return lut[static_cast<size_t>(i0)] + frac * (lut[static_cast<size_t>(i1)] - lut[static_cast<size_t>(i0)]);
    }

    void setPresetPump()
    {
        setPoints({ {0.0f, 0.0f}, {0.15f, 0.15f}, {0.45f, 0.82f}, {0.85f, 1.0f}, {1.0f, 0.0f} });
    }

    void setPresetWobble()
    {
        setPoints({ {0.0f, 0.1f}, {0.25f, 0.95f}, {0.50f, 0.15f}, {0.75f, 0.85f}, {1.0f, 0.1f} });
    }

    void setPresetStair()
    {
        setPoints({ {0.0f, 1.0f}, {0.24f, 1.0f}, {0.25f, 0.65f}, {0.49f, 0.65f},
                    {0.50f, 0.35f}, {0.74f, 0.35f}, {0.75f, 0.05f}, {1.0f, 0.05f} });
    }

    void setPresetPluck()
    {
        setPoints({ {0.0f, 1.0f}, {0.08f, 0.62f}, {0.28f, 0.20f}, {0.65f, 0.04f}, {1.0f, 0.0f} });
    }

private:
    std::array<std::array<float, kTableSize>, 2> luts {};
    std::atomic<int> activeBuf { 0 };
    mutable juce::SpinLock lock;
    std::vector<Point> savedPoints;
};

} // namespace larus
