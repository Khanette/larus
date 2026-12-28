#pragma once
#include <cmath>
#include <algorithm>
#include <cstdint>
#include <juce_core/juce_core.h>
#include "CustomLfoCurve.h"

namespace larus
{

class ADSREnvelope
{
public:
    enum Stage { Idle, Attack, Decay, Sustain, Release };

    void reset() noexcept
    {
        stage = Idle;
        value = 0.0f;
    }

    void noteOn() noexcept
    {
        stage = Attack;
    }

    void noteOff() noexcept
    {
        if (stage != Idle)
            stage = Release;
    }

    bool isActive() const noexcept { return stage != Idle; }
    float getCurrentValue() const noexcept { return value; }

    inline float process(float sampleRate, float attackSec, float decaySec, float sustainLvl, float releaseSec) noexcept
    {
        const float sr = std::max(1.0f, sampleRate);
        switch (stage)
        {
            case Idle:
                value = 0.0f;
                return 0.0f;

            case Attack:
            {
                float safeAtk = std::max(0.002f, attackSec); // 2 ms minimum ramp eliminates harsh onset clicks
                if (safeAtk != cachedAtkSec || sr != cachedAtkSr)
                {
                    cachedAtkSec = safeAtk;
                    cachedAtkSr = sr;
                    // Authentic analog RC convex charging curve (snappier plucks/basses & lusher pad swells than linear!)
                    // Approaches target 1.28 so it reaches 1.0 smoothly in exactly safeAtk seconds: exp(-1.52) ~ 0.218 -> 1.28*(1-0.218)=1.0
                    cachedAtkCoeff = 1.0f - std::exp(-1.52f / std::max(1.0f, safeAtk * sr));
                }
                value += cachedAtkCoeff * (1.28f - value);
                if (value >= 1.0f)
                {
                    value = 1.0f;
                    stage = Decay;
                }
                return value;
            }

            case Decay:
            {
                if (decaySec != cachedDecSec || sr != cachedDecSr)
                {
                    cachedDecSec = decaySec;
                    cachedDecSr = sr;
                    cachedDecCoeff = std::exp(-4.5f / std::max(1.0f, decaySec * sr));
                }
                value = sustainLvl + (value - sustainLvl) * cachedDecCoeff;
                if (std::abs(value - sustainLvl) < 0.0005f)
                {
                    value = sustainLvl;
                    stage = Sustain;
                }
                return value;
            }

            case Sustain:
            {
                // Sample-rate & control-rate invariant 4 ms click-free sustain smoothing!
                if (sr != cachedSusSr)
                {
                    cachedSusSr = sr;
                    cachedSusAlpha = std::min(1.0f, 1.0f - std::exp(-1.0f / std::max(1.0f, 0.004f * sr)));
                }
                value += cachedSusAlpha * (sustainLvl - value);
                return value;
            }

            case Release:
            {
                if (releaseSec != cachedRelSec || sr != cachedRelSr)
                {
                    cachedRelSec = releaseSec;
                    cachedRelSr = sr;
                    cachedRelCoeff = std::exp(-5.0f / std::max(1.0f, releaseSec * sr));
                }
                value *= cachedRelCoeff;
                if (value < 0.0005f)
                {
                    value = 0.0f;
                    stage = Idle;
                }
                return value;
            }
        }
        return 0.0f;
    }

private:
    Stage stage = Idle;
    float value = 0.0f;
    float cachedAtkSr = -1.0f, cachedDecSr = -1.0f, cachedRelSr = -1.0f, cachedSusSr = -1.0f;
    float cachedAtkSec = -1.0f, cachedAtkCoeff = 0.01f;
    float cachedDecSec = -1.0f, cachedDecCoeff = 0.999f;
    float cachedRelSec = -1.0f, cachedRelCoeff = 0.999f;
    float cachedSusAlpha = 0.015f;
};

class LFOGenerator
{
public:
    void reset() noexcept
    {
        phase = 0.0f;
        shValue = 0.0f;
        finishedEnv = false;
    }

    void trigger(int mode) noexcept
    {
        if (mode == 1 || mode == 2) // Trig or Env
        {
            phase = 0.0f;
            finishedEnv = false;
        }
    }

    static inline float syncDivToHz(int divIdx, float bpm) noexcept
    {
        float beatHz = std::max(20.0f, bpm) / 60.0f;
        // 4/1, 2/1, 1/1, 1/2, 1/4, 1/8, 1/16, 1/4T, 1/8T, 1/8D
        static constexpr float mults[10] = {
            0.0625f, 0.125f, 0.25f, 0.5f, 1.0f, 2.0f, 4.0f, 1.5f, 3.0f, 1.333333f
        };
        int idx = juce::jlimit(0, 9, divIdx);
        return beatHz * mults[idx];
    }

    static inline float evaluateShape(float p, int shape, float shVal) noexcept
    {
        switch (shape)
        {
            case 0: return std::sin(6.2831853f * p); // Sine (-1..1)
            case 1: return 1.0f - 4.0f * std::abs(std::round(p - 0.25f) - (p - 0.25f)); // Triangle
            case 2: return 2.0f * p - 1.0f; // Saw Up
            case 3: return 1.0f - 2.0f * p; // Saw Down
            case 4: return (p < 0.5f) ? 1.0f : -1.0f; // Square
            case 5: return shVal; // Sample & Hold
            case 6: return 2.0f * std::exp(-5.0f * p) - 1.0f; // Exp Pluck
            case 7: // Synthwave sidechain pump curve
            {
                float pump = 1.0f - std::exp(-6.5f * p);
                return 2.0f * pump - 1.0f;
            }
            default: return std::sin(6.2831853f * p);
        }
    }

    inline float process(float sampleRate, float rateHz, int shape, int mode, uint32_t& rngState,
                         const CustomLfoCurve* customCurve = nullptr) noexcept
    {
        auto eval = [&](float ph) noexcept -> float
        {
            if (shape == 8 && customCurve != nullptr)
                return customCurve->sample(ph);
            return evaluateShape(ph, shape, shValue);
        };

        if (mode == 2 && finishedEnv)
            return eval(0.999f);

        float val = eval(phase);
        phase += rateHz / std::max(1.0f, sampleRate);
        if (phase >= 1.0f)
        {
            if (mode == 2)
            {
                phase = 0.999f;
                finishedEnv = true;
            }
            else
            {
                phase -= std::floor(phase);
                rngState = rngState * 1664525u + 1013904223u;
                shValue = static_cast<float>(static_cast<int32_t>(rngState)) / 2147483648.0f;
            }
        }
        return val;
    }

    float getPhase() const noexcept { return phase; }

private:
    float phase = 0.0f;
    float shValue = 0.0f;
    bool finishedEnv = false;
};

} // namespace larus
