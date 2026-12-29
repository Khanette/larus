#pragma once
#include "Parameters.h"
#include "SynthModelProfiles.h"
#include "WavetableBank.h"
#include "WavetableOscillator.h"
#include "GranularSampler.h"
#include "SynthFilter.h"
#include "Modulation.h"
#include "CustomLfoCurve.h"
#include "ArpChordEngine.h"
#include "FXRack.h"
#include "ChimeraVocalBridge.h"
#include <array>
#include <atomic>

namespace larus
{

struct SynthVoice
{
    bool active = false;
    bool held = false;
    bool sustained = false;
    int midiNote = 60;
    int midiChannel = 1;
    float velocity = 1.0f;
    float currentFreq = 261.63f;
    float targetFreq = 261.63f;
    uint64_t noteOnAge = 0;

    // Per-Note MPE (MIDI Polyphonic Expression) state: Pitch Bend (+/-48 st), Pressure & Slide (CC #74)!
    float mpePitchBend = 0.0f;       // -1..+1 target per-note bend
    float mpePitchSmooth = 0.0f;     // smoothed per-sample bend (zero zipper on slides!)
    float mpePressure = 0.0f;        // 0..1 per-note pressure / poly-aftertouch
    float mpePressureSmooth = 0.0f;
    float mpeSlide = 0.0f;           // 0..1 per-note CC #74 Y-axis timbre slide
    float mpeSlideSmooth = 0.0f;

    WavetableOscillator oscA;
    WavetableOscillator oscB;
    SubAndNoiseOsc subNoise;
    SynthFilter filter;
    SynthFilter filter2;
    std::array<ADSREnvelope, 3> envs;
    std::array<LFOGenerator, 3> lfos;
    uint32_t rngState = 1234567u;
    float keytrackRatio = 1.0f;
    float cachedKeytrackAmt = -99.0f;
    int cachedKeytrackNote = -1;
    std::array<float, ModDst_Count> cachedMod {};
    float cachedCutoffModRatio = 1.0f;
    float cachedCutoff2ModRatio = 1.0f;
    float cachedPitchModA = 1.0f;
    float cachedPitchModB = 1.0f;
    bool needsCtrlUpdate = true;
    // Per-voice Vintage Analog Drift state (Prophet-5 / Diva organic warmth!)
    float vintagePitchSeed = 0.0f;   // -1..+1 per-voice fixed calibration tolerance
    float vintageFilterSeed = 0.0f;  // -1..+1 per-voice filter tolerance
    float vintageDriftPhase = 0.0f;  // slow thermal drift oscillator
    // Anti-click micro-crossfade state (eliminates pops on mono retrigger / voice steal!)
    float lastOutL = 0.0f;
    float lastOutR = 0.0f;
    // Dedicated 6-Operator Yamaha DX7 / Synclavier / Polysix Voice State (zero alloc!)
    std::array<float, 6> dx7Phase {};
    float dx7Fb1 = 0.0f;
    float dx7Fb2 = 0.0f;
    // Dedicated Korg Polysix SSM2044 / Fairlight SSM2045 / Linear 50 Stereo 24dB TVF + RingMod DC Blocker (zero alloc!)
    std::array<float, 4> ssm2044 {};
    std::array<float, 4> ssm2044R {};
    float ssmPrevIn = 0.0f;
    float ssmPrevInR = 0.0f;
    float laPcmAge = 0.0f; // Sample-accurate elapsed seconds since NoteOn for Roland D-50 LA PCM attack transients!
    float laRingPrevL = 0.0f;
    float laRingPrevR = 0.0f;
    float laRingDcL = 0.0f;
    float laRingDcR = 0.0f;
    // Dedicated Yamaha VL1 Virtual Acoustic Physical Waveguide State (zero extra heap allocations!)
    int   vlWriteIdx = 0;
    float vlStepPhase = 0.0f;
    float vlPrevSample = 0.0f;
    float vlCurrSample = 0.0f;
    float vlJetState = 0.0f;
    float vlApPrev = 0.0f;
    float vlApState = 0.0f;
    float vlAirLpHi = 0.0f;
};

class LarusSynthEngine
{
public:
    static constexpr int kMaxVoices = 16;
    static constexpr int kScopeSize = 512;

    LarusSynthEngine();

    void prepare(double sampleRate, int maxBlockSize);
    void reset();

    void renderBlock(juce::AudioBuffer<float>& buffer,
                     juce::MidiBuffer& midiMessages,
                     juce::AudioProcessorValueTreeState& apvts,
                     double bpm,
                     double ppqPosition = 0.0,
                     bool hostPlaying = false);

    WavetableBank& getWavetableBank() noexcept { return wavetableBank; }
    const WavetableBank& getWavetableBank() const noexcept { return wavetableBank; }

    GranularSampleBank& getGranularBank() noexcept { return granularBank; }
    const GranularSampleBank& getGranularBank() const noexcept { return granularBank; }

    CustomLfoCurve& getCustomLfoCurve(int idx) noexcept { return customLfoCurves[static_cast<size_t>(juce::jlimit(0, 2, idx))]; }
    const CustomLfoCurve& getCustomLfoCurve(int idx) const noexcept { return customLfoCurves[static_cast<size_t>(juce::jlimit(0, 2, idx))]; }

    ArpChordEngine& getArpEngine() noexcept { return arpEngine; }
    const ArpChordEngine& getArpEngine() const noexcept { return arpEngine; }

    ChimeraVocalBridge& getChimeraVocal() noexcept { return chimeraVocal; }
    const ChimeraVocalBridge& getChimeraVocal() const noexcept { return chimeraVocal; }

    // Unified UI + MIDI 3D Wheel state (thread-safe, bidirectional!)
    void setUiPitchBend(float normMinus1To1) noexcept { livePitchBend.store(juce::jlimit(-1.0f, 1.0f, normMinus1To1), std::memory_order_relaxed); }
    void setUiModWheel(float norm0To1) noexcept { liveModWheel.store(juce::jlimit(0.0f, 1.0f, norm0To1), std::memory_order_relaxed); }
    float getUiPitchBend() const noexcept { return livePitchBend.load(std::memory_order_relaxed); }
    float getUiModWheel() const noexcept { return liveModWheel.load(std::memory_order_relaxed); }

    void copyScopeData(std::array<float, kScopeSize>& dest) const noexcept;
    void copyScopeStereo(std::array<float, kScopeSize>& destL, std::array<float, kScopeSize>& destR) const noexcept;
    float getMasterPeakLevel() const noexcept { return masterPeak.load(std::memory_order_relaxed); }
    int getActiveVoiceCount() const noexcept { return activeVoiceCount.load(std::memory_order_relaxed); }

    // Built-in Audio Resampler / Recorder (capture up to 8s stereo -> export .wav for Drag to Ableton or Granular!)
    void startRecording();
    juce::File stopRecordingAndExportWav();
    bool isRecording() const noexcept { return recordingActive.load(std::memory_order_relaxed); }
    float getRecordingSeconds() const noexcept { return static_cast<float>(recWritePos.load(std::memory_order_relaxed)) / static_cast<float>(std::max(8000.0, sampleRate)); }
    juce::File getLastRecordedWav() const { const juce::SpinLock::ScopedLockType sl(recFileLock); return lastRecordedWav; }

    // Real-time modulation value per ModDest for animated modulation rings on knobs!
    float getLiveModOffset(int modDest) const noexcept
    {
        if (modDest <= 0 || modDest >= ModDst_Count) return 0.0f;
        return liveModTelemetry[static_cast<size_t>(modDest)].load(std::memory_order_relaxed);
    }

private:
    struct ParamSnapshot
    {
        float masterGain = 0.75f;
        int polyMode = 0;
        float glideTime = 0.0f;
        float vintageDrift = 0.0f;
        int pbRange = 0;
        bool mpeEnabled = false;
        int synthModel = 0;

        bool oscAOn = true;
        int oscAEngine = 0;
        int oscAWt = 0;
        float oscAWtPos = 0.5f;
        int oscAUnison = 1;
        int oscAUnisonMode = 0;
        float oscADetune = 0.15f, oscABlend = 0.70f, oscAWidth = 0.75f;
        int oscAWarpMode = 0;
        float oscAWarpAmt = 0.0f;
        int oscAOct = 0, oscASemi = 0;
        float oscAFine = 0.0f, oscALevel = 0.70f, oscAPan = 0.0f, oscARandPhase = 0.25f;

        bool oscBOn = false;
        int oscBEngine = 1;
        int oscBWt = 1;
        float oscBWtPos = 0.35f;
        int oscBUnison = 1;
        int oscBUnisonMode = 0;
        float oscBDetune = 0.15f, oscBBlend = 0.70f, oscBWidth = 0.75f;
        int oscBWarpMode = 0;
        float oscBWarpAmt = 0.0f;
        int oscBOct = 0, oscBSemi = 0;
        float oscBFine = 0.0f, oscBLevel = 0.50f, oscBPan = 0.0f, oscBRandPhase = 0.25f;

        bool subOn = false, subDirect = false;
        int subShape = 0, subOct = -1;
        float subLevel = 0.30f;

        bool noiseOn = false;
        int noiseType = 1;
        float noiseLevel = 0.08f, noisePitch = 0.5f;

        bool fltOn = true;
        int fltMode = 0;
        float fltCutoff = 14000.0f, fltRes = 0.05f, fltDrive = 0.0f, fltFat = 0.0f;
        float fltKeytrack = 0.25f, fltMix = 1.0f;
        bool fltRouteA = true, fltRouteB = true, fltRouteSub = true, fltRouteNoise = true;

        bool flt2On = false, flt2Parallel = false;
        int flt2Mode = 2;
        float flt2Cutoff = 120.0f, flt2Res = 0.08f, flt2Drive = 0.0f, flt2Mix = 1.0f;

        float envA[3] {}, envD[3] {}, envS[3] {}, envR[3] {};
        int lfoShape[3] {}, lfoSyncDiv[3] {}, lfoMode[3] {};
        bool lfoSync[3] {};
        float lfoRate[3] {};

        float macros[4] {};

        int modSrc[8] {}, modDst[8] {};
        float modAmt[8] {};

        FXRack::Params fx;
    };

    void readParameters(juce::AudioProcessorValueTreeState& apvts, ParamSnapshot& s);
    void bindParamPointers(juce::AudioProcessorValueTreeState& apvts);
    void handleMidiMessage(const juce::MidiMessage& msg, const ParamSnapshot& s);
    void triggerVoice(SynthVoice& v, int note, int channel, float vel, const ParamSnapshot& s, bool isLegato);

    // Zero-allocation cached raw atomic pointers (eliminates ~135 string hash lookups per audio buffer!)
    struct ParamPtrCache
    {
        const juce::AudioProcessorValueTreeState* boundApvts = nullptr;
        std::atomic<float>* masterGain = nullptr;
        std::atomic<float>* polyMode = nullptr;
        std::atomic<float>* glideTime = nullptr;
        std::atomic<float>* vintageDrift = nullptr;
        std::atomic<float>* pbRange = nullptr;
        std::atomic<float>* mpeEnabled = nullptr;
        std::atomic<float>* synthModel = nullptr;
        std::atomic<float>* oscAOn = nullptr; std::atomic<float>* oscAEngine = nullptr; std::atomic<float>* oscAWt = nullptr; std::atomic<float>* oscAWtPos = nullptr;
        std::atomic<float>* oscAUnison = nullptr; std::atomic<float>* oscAUnisonMode = nullptr; std::atomic<float>* oscADetune = nullptr; std::atomic<float>* oscABlend = nullptr; std::atomic<float>* oscAWidth = nullptr;
        std::atomic<float>* oscAWarpMode = nullptr; std::atomic<float>* oscAWarpAmt = nullptr; std::atomic<float>* oscAOct = nullptr; std::atomic<float>* oscASemi = nullptr;
        std::atomic<float>* oscAFine = nullptr; std::atomic<float>* oscALevel = nullptr; std::atomic<float>* oscAPan = nullptr; std::atomic<float>* oscARandPhase = nullptr;
        std::atomic<float>* oscBOn = nullptr; std::atomic<float>* oscBEngine = nullptr; std::atomic<float>* oscBWt = nullptr; std::atomic<float>* oscBWtPos = nullptr;
        std::atomic<float>* oscBUnison = nullptr; std::atomic<float>* oscBUnisonMode = nullptr; std::atomic<float>* oscBDetune = nullptr; std::atomic<float>* oscBBlend = nullptr; std::atomic<float>* oscBWidth = nullptr;
        std::atomic<float>* oscBWarpMode = nullptr; std::atomic<float>* oscBWarpAmt = nullptr; std::atomic<float>* oscBOct = nullptr; std::atomic<float>* oscBSemi = nullptr;
        std::atomic<float>* oscBFine = nullptr; std::atomic<float>* oscBLevel = nullptr; std::atomic<float>* oscBPan = nullptr; std::atomic<float>* oscBRandPhase = nullptr;
        std::atomic<float>* subOn = nullptr; std::atomic<float>* subShape = nullptr; std::atomic<float>* subOct = nullptr; std::atomic<float>* subLevel = nullptr; std::atomic<float>* subDirect = nullptr;
        std::atomic<float>* noiseOn = nullptr; std::atomic<float>* noiseType = nullptr; std::atomic<float>* noiseLevel = nullptr; std::atomic<float>* noisePitch = nullptr;
        std::atomic<float>* fltOn = nullptr; std::atomic<float>* fltMode = nullptr; std::atomic<float>* fltCutoff = nullptr; std::atomic<float>* fltRes = nullptr;
        std::atomic<float>* fltDrive = nullptr; std::atomic<float>* fltFat = nullptr; std::atomic<float>* fltKeytrack = nullptr; std::atomic<float>* fltMix = nullptr;
        std::atomic<float>* fltRouteA = nullptr; std::atomic<float>* fltRouteB = nullptr; std::atomic<float>* fltRouteSub = nullptr; std::atomic<float>* fltRouteNoise = nullptr;
        std::atomic<float>* flt2On = nullptr; std::atomic<float>* flt2Parallel = nullptr; std::atomic<float>* flt2Mode = nullptr;
        std::atomic<float>* flt2Cutoff = nullptr; std::atomic<float>* flt2Res = nullptr; std::atomic<float>* flt2Drive = nullptr; std::atomic<float>* flt2Mix = nullptr;
        std::atomic<float>* envA[3] {}; std::atomic<float>* envD[3] {}; std::atomic<float>* envS[3] {}; std::atomic<float>* envR[3] {};
        std::atomic<float>* lfoShape[3] {}; std::atomic<float>* lfoRate[3] {}; std::atomic<float>* lfoSync[3] {}; std::atomic<float>* lfoSyncDiv[3] {}; std::atomic<float>* lfoMode[3] {};
        std::atomic<float>* macros[4] {};
        std::atomic<float>* modSrc[8] {}; std::atomic<float>* modDst[8] {}; std::atomic<float>* modAmt[8] {};
        std::atomic<float>* fxChorusOn = nullptr; std::atomic<float>* fxChorusRate = nullptr; std::atomic<float>* fxChorusDepth = nullptr; std::atomic<float>* fxChorusMix = nullptr;
        std::atomic<float>* fxDistOn = nullptr; std::atomic<float>* fxDistType = nullptr; std::atomic<float>* fxDistDrive = nullptr; std::atomic<float>* fxDistMix = nullptr;
        std::atomic<float>* fxPhaserOn = nullptr; std::atomic<float>* fxPhaserRate = nullptr; std::atomic<float>* fxPhaserDepth = nullptr; std::atomic<float>* fxPhaserFb = nullptr; std::atomic<float>* fxPhaserMix = nullptr;
        std::atomic<float>* fxDelayOn = nullptr; std::atomic<float>* fxDelayTimeL = nullptr; std::atomic<float>* fxDelayTimeR = nullptr; std::atomic<float>* fxDelayFb = nullptr; std::atomic<float>* fxDelayTone = nullptr; std::atomic<float>* fxDelayMix = nullptr;
        std::atomic<float>* fxReverbOn = nullptr; std::atomic<float>* fxReverbSize = nullptr; std::atomic<float>* fxReverbDamp = nullptr; std::atomic<float>* fxReverbWidth = nullptr; std::atomic<float>* fxReverbMix = nullptr;
        std::atomic<float>* fxEqOn = nullptr; std::atomic<float>* fxEqLow = nullptr; std::atomic<float>* fxEqMid = nullptr; std::atomic<float>* fxEqHigh = nullptr;
        std::atomic<float>* fxVhsOn = nullptr; std::atomic<float>* fxVhsWow = nullptr; std::atomic<float>* fxVhsFlutter = nullptr; std::atomic<float>* fxVhsAge = nullptr; std::atomic<float>* fxVhsMix = nullptr;
        std::atomic<float>* fxOttOn = nullptr; std::atomic<float>* fxOttDepth = nullptr; std::atomic<float>* fxOttTime = nullptr; std::atomic<float>* fxOttMix = nullptr;
        std::atomic<float>* fxShimmerOn = nullptr; std::atomic<float>* fxShimmerAmt = nullptr; std::atomic<float>* fxShimmerTone = nullptr; std::atomic<float>* fxShimmerMix = nullptr;
        std::atomic<float>* fxPumpOn = nullptr; std::atomic<float>* fxPumpDepth = nullptr; std::atomic<float>* fxPumpRate = nullptr; std::atomic<float>* fxPumpShape = nullptr;
    };
    ParamPtrCache ptrs;

    double sampleRate = 44100.0;
    WavetableBank wavetableBank;
    GranularSampleBank granularBank;
    std::array<CustomLfoCurve, 3> customLfoCurves;
    ArpChordEngine arpEngine;
    FXRack fxRack;
    std::array<SynthVoice, kMaxVoices> voices;
    uint64_t ageCounter = 1;
    float aftertouch = 0.0f;
    float mpeMasterSlide = 0.0f;
    bool sustainPedalDown = false;
    // Per-channel MPE pre-NoteOn state (channels 1..16 -> indices 0..15)
    std::array<float, 16> mpeChanBend {};
    std::array<float, 16> mpeChanPressure {};
    std::array<float, 16> mpeChanSlide {};
    std::array<int, 16> rpnMsb {};
    std::array<int, 16> rpnLsb {};
    bool hostMpeZoneActive = false;
    float hostMpeMemberRangeSemis = 48.0f;
    int lastChimeraChannel = 1;
    std::atomic<float> livePitchBend { 0.0f }; // Unified global/Ch 1 Pitch Wheel (-1..+1)
    std::atomic<float> liveModWheel  { 0.0f }; // Unified MIDI CC #1 + UI Mod Wheel (0..1)
    float modWheelSmooth = 0.0f;
    float modVibPhase = 0.0f;
    float lastMonoFreq = 261.63f;
    bool hasLastMonoNote = false;

    // Zero-allocation Mono / Legato Last-Note-Priority Held-Note Stack (authentic Minimoog / 303 / MS-20 / SH-101 trills!)
    struct MonoHeldNote { int note = 60; int channel = 1; float velocity = 0.85f; };
    std::array<MonoHeldNote, 16> monoNoteStack {};
    int monoStackSize = 0;

    std::array<float, kScopeSize> scopeBufferL {};
    std::array<float, kScopeSize> scopeBufferR {};
    std::atomic<int> scopeWritePos { 0 };
    std::atomic<float> masterPeak { 0.0f };
    std::atomic<int> activeVoiceCount { 0 };
    std::array<std::atomic<float>, ModDst_Count> liveModTelemetry {};
    int fxSilentSamples = 0;
    bool fxIsSleeping = false;
    float masterGainSmooth = 0.75f;
    float clickTailL = 0.0f;
    float clickTailR = 0.0f;

    // Built-in 8-second stereo resampler buffer (allocated lazily ONLY while recording -> saves 3.07 MB per instance!)
    static constexpr int kMaxRecSamples = 48000 * 8;
    std::vector<float> recBufL;
    std::vector<float> recBufR;
    juce::SpinLock recAudioLock;
    std::atomic<bool> recordingActive { false };
    std::atomic<int> recWritePos { 0 };
    mutable juce::SpinLock recFileLock;
    juce::File lastRecordedWav;
    ChimeraVocalBridge chimeraVocal;

    // Dedicated Korg Polysix MN3004 3-Phase BBD Ensemble / Chorus / 6-Stage Analog Phaser (lazy-allocated: 0 bytes until Hexa 6 is used!)
    struct PolysixBbdUnit
    {
        static constexpr int kBufSize = 4096; // 16 KB -> supports up to 192 kHz without buffer wrap!
        std::vector<float> delayLine;
        int writeIdx = 0;
        float phSlow = 0.0f;
        float phFast = 0.0f;
        float bbdLpL = 0.0f;
        float bbdLpR = 0.0f;
        float apL[6] {};
        float apR[6] {};
        float phFbL = 0.0f;
        float phFbR = 0.0f;

        void prepare()
        {
            if (delayLine.size() != static_cast<size_t>(kBufSize))
                delayLine.assign(static_cast<size_t>(kBufSize), 0.0f);
            reset();
        }

        void reset()
        {
            std::fill(delayLine.begin(), delayLine.end(), 0.0f);
            writeIdx = 0;
            bbdLpL = bbdLpR = phFbL = phFbR = 0.0f;
            for (int i = 0; i < 6; ++i) apL[i] = apR[i] = 0.0f;
        }

        void process(float* outL, float* outR, int numSamples, float sr, int mode, float speed01, float mix01)
        {
            if (mode <= 0 || mix01 <= 0.002f) return;
            if (delayLine.size() != static_cast<size_t>(kBufSize))
                return;

            const float invSr = 1.0f / std::max(8000.0f, sr);
            const auto& trig = FastTrigLUT::get();
            const float wet = juce::jlimit(0.0f, 1.0f, mix01);
            const float spd = juce::jlimit(0.0f, 1.0f, speed01);

            if (mode == 2) // Authentic Polysix Liquid 6-Stage Analog Phaser!
            {
                const float rateHz = 0.12f + spd * spd * 3.8f;
                const float dPh = rateHz * invSr;
                const float fb = 0.42f + spd * 0.22f;
                for (int i = 0; i < numSamples; ++i)
                {
                    const float lfoL = 0.5f + 0.5f * trig.sin01(phSlow);
                    const float lfoR = 0.5f + 0.5f * trig.sin01(phSlow + 0.25f - (phSlow >= 0.75f ? 1.0f : 0.0f));
                    const float fL = 220.0f * std::pow(14.0f, lfoL);
                    const float fR = 220.0f * std::pow(14.0f, lfoR);
                    const float gL = std::min(0.88f, 3.14159265f * fL * invSr);
                    const float gR = std::min(0.88f, 3.14159265f * fR * invSr);
                    const float aL = (1.0f - gL) / (1.0f + gL);
                    const float aR = (1.0f - gR) / (1.0f + gR);

                    float xL = outL[i] + phFbL * fb;
                    float xR = outR[i] + phFbR * fb;
                    for (int s = 0; s < 6; ++s)
                    {
                        float yL = -aL * xL + apL[s]; apL[s] = xL + aL * yL; xL = yL;
                        float yR = -aR * xR + apR[s]; apR[s] = xR + aR * yR; xR = yR;
                    }
                    phFbL = juce::jlimit(-1.2f, 1.2f, xL);
                    phFbR = juce::jlimit(-1.2f, 1.2f, xR);
                    outL[i] = outL[i] * (1.0f - 0.35f * wet) + xL * (0.55f * wet);
                    outR[i] = outR[i] * (1.0f - 0.35f * wet) + xR * (0.55f * wet);

                    phSlow += dPh;
                    if (phSlow >= 1.0f) phSlow -= 1.0f;
                }
                return;
            }

            // MN3004 BBD Delay Engine (Mode 1 = Warm BBD Chorus | Mode 3 = Iconic 3-Phase 0/120/240 Dual-LFO BBD Ensemble!)
            const bool isEnsemble = (mode >= 3);
            const float slowHz = isEnsemble ? (0.42f + spd * 0.72f) : (0.20f + spd * 2.4f);
            const float fastHz = 5.45f + spd * 1.15f;
            const float dSlow = slowHz * invSr;
            const float dFast = fastHz * invSr;
            const float bbdAlpha = std::min(0.95f, 6.2831853f * 8400.0f * invSr); // Authentic MN3004 warm reconstruction LPF!
            const float msToSamp = sr * 0.001f;
            const float baseMs = isEnsemble ? 7.2f : 8.5f;
            const float slowDepthMs = isEnsemble ? (2.6f + spd * 1.4f) : (1.8f + spd * 2.6f);
            const float fastDepthMs = isEnsemble ? (0.42f + spd * 0.32f) : 0.0f;

            // 4-point Cubic Hermite BBD readout preserves crisp upper-harmonic shimmer on Polysix Ensemble strings!
            auto readTap = [&](float delaySamp) noexcept -> float
            {
                float rPos = static_cast<float>(writeIdx) - delaySamp;
                while (rPos < 0.0f) rPos += static_cast<float>(kBufSize);
                const int i0 = static_cast<int>(rPos) & (kBufSize - 1);
                const float t = rPos - std::floor(rPos);
                const float ym1 = delayLine[static_cast<size_t>((i0 - 1) & (kBufSize - 1))];
                const float y0  = delayLine[static_cast<size_t>(i0)];
                const float y1  = delayLine[static_cast<size_t>((i0 + 1) & (kBufSize - 1))];
                const float y2  = delayLine[static_cast<size_t>((i0 + 2) & (kBufSize - 1))];
                const float c0 = y0;
                const float c1 = 0.5f * (y1 - ym1);
                const float c2 = ym1 - 2.5f * y0 + 2.0f * y1 - 0.5f * y2;
                const float c3 = 0.5f * (y2 - ym1) + 1.5f * (y0 - y1);
                return ((c3 * t + c2) * t + c1) * t + c0;
            };

            for (int i = 0; i < numSamples; ++i)
            {
                const float dryL = outL[i];
                const float dryR = outR[i];
                delayLine[static_cast<size_t>(writeIdx)] = 0.5f * (dryL + dryR);

                float wetL = 0.0f, wetR = 0.0f;
                if (isEnsemble)
                {
                    // 3-Phase 0° / 120° / 240° Dual-LFO MN3004 BBD Taps (Korg Polysix / Solina Lush String Swirl!)
                    const float p1 = phSlow + 0.3333333f; const float s1 = (p1 >= 1.0f) ? (p1 - 1.0f) : p1;
                    const float p2 = phSlow + 0.6666667f; const float s2 = (p2 >= 1.0f) ? (p2 - 1.0f) : p2;
                    const float f1 = phFast + 0.3333333f; const float q1 = (f1 >= 1.0f) ? (f1 - 1.0f) : f1;
                    const float f2 = phFast + 0.6666667f; const float q2 = (f2 >= 1.0f) ? (f2 - 1.0f) : f2;

                    const float d0 = (baseMs + trig.sin01(phSlow) * slowDepthMs + trig.sin01(phFast) * fastDepthMs) * msToSamp;
                    const float d1 = (baseMs + trig.sin01(s1)     * slowDepthMs + trig.sin01(q1)     * fastDepthMs) * msToSamp;
                    const float d2 = (baseMs + trig.sin01(s2)     * slowDepthMs + trig.sin01(q2)     * fastDepthMs) * msToSamp;

                    const float t0 = readTap(d0);
                    const float t1 = readTap(d1);
                    const float t2 = readTap(d2);

                    wetL = t0 * 0.62f + t1 * 0.42f + t2 * 0.14f;
                    wetR = t2 * 0.62f + t1 * 0.42f + t0 * 0.14f;
                }
                else
                {
                    // Classic MN3004 Stereo BBD Chorus (quadrature 0° / 90° L/R taps!)
                    const float pR = phSlow + 0.25f; const float sR = (pR >= 1.0f) ? (pR - 1.0f) : pR;
                    wetL = readTap((baseMs + trig.sin01(phSlow) * slowDepthMs) * msToSamp);
                    wetR = readTap((baseMs + trig.sin01(sR)     * slowDepthMs) * msToSamp);
                }

                // Authentic BBD warm anti-alias / reconstruction lowpass
                bbdLpL += bbdAlpha * (wetL - bbdLpL);
                bbdLpR += bbdAlpha * (wetR - bbdLpR);

                outL[i] = dryL * (1.0f - 0.35f * wet) + bbdLpL * (0.68f * wet);
                outR[i] = dryR * (1.0f - 0.35f * wet) + bbdLpR * (0.68f * wet);

                writeIdx = (writeIdx + 1) & (kBufSize - 1);
                phSlow += dSlow; if (phSlow >= 1.0f) phSlow -= 1.0f;
                phFast += dFast; if (phFast >= 1.0f) phFast -= 1.0f;
            }
        }
    };
    PolysixBbdUnit polysixBbd;

    // Dedicated 1973 Moog 914 Fixed Filter Bank (12 Half-Octave Resonant LC Bandpass Filters: 125 Hz .. 5.6 kHz + LP/HP Shelves!)
    // Zero-alloc, 100% sample-rate invariant (44.1..192 kHz), runs on master modular bus just like the single hardware 914 module!
    struct Moog914FixedFilterBank
    {
        float ic1L[12] {}, ic2L[12] {};
        float ic1R[12] {}, ic2R[12] {};
        float lp125L = 0.0f, lp125R = 0.0f;
        float hp5600L = 0.0f, hp5600R = 0.0f;

        void reset() noexcept
        {
            for (int b = 0; b < 12; ++b) ic1L[b] = ic2L[b] = ic1R[b] = ic2R[b] = 0.0f;
            lp125L = lp125R = hp5600L = hp5600R = 0.0f;
        }

        void process(float* outL, float* outR, int numSamples, float sr, int profileIdx, float mix01, float tilt01) noexcept
        {
            const float wet = juce::jlimit(0.0f, 1.0f, mix01);
            if (profileIdx <= 0 || wet < 0.004f || numSamples <= 0) return;

            std::array<float, 12> gains {};
            getMoog914BandGains(profileIdx, tilt01, gains);

            const float invSr = 1.0f / std::max(8000.0f, sr);
            constexpr float kDamp = 0.36f; // Authentic 1973 Moog 914 LC resonator Q ≈ 2.8!
            float a1[12], a2[12], a3[12];
            for (int b = 0; b < 12; ++b)
            {
                const float fc = std::min(kMoog914BandHz[b], 0.42f * sr);
                const float g = std::tan(3.14159265f * fc * invSr);
                a1[b] = 1.0f / (1.0f + g * (g + kDamp));
                a2[b] = g * a1[b];
                a3[b] = g * a2[b];
            }
            const float lpA = 1.0f - std::exp(-6.2831853f * 105.0f * invSr);
            const float hpA = 1.0f - std::exp(-6.2831853f * 6200.0f * invSr);
            const float lowShelfG  = gains[0] * 0.42f;
            const float highShelfG = gains[11] * 0.36f;
            const float dryG = 1.0f - wet;

            for (int i = 0; i < numSamples; ++i)
            {
                const float xL = outL[i];
                const float xR = outR[i];
                float sumL = 0.0f, sumR = 0.0f;

                for (int b = 0; b < 12; ++b)
                {
                    const float v3L = xL - ic2L[b];
                    const float v1L = a1[b] * ic1L[b] + a2[b] * v3L;
                    const float v2L = ic2L[b] + a2[b] * ic1L[b] + a3[b] * v3L;
                    ic1L[b] = 2.0f * v1L - ic1L[b];
                    ic2L[b] = 2.0f * v2L - ic2L[b];
                    sumL += (v1L * kDamp) * gains[static_cast<size_t>(b)];

                    const float v3R = xR - ic2R[b];
                    const float v1R = a1[b] * ic1R[b] + a2[b] * v3R;
                    const float v2R = ic2R[b] + a2[b] * ic1R[b] + a3[b] * v3R;
                    ic1R[b] = 2.0f * v1R - ic1R[b];
                    ic2R[b] = 2.0f * v2R - ic2R[b];
                    sumR += (v1R * kDamp) * gains[static_cast<size_t>(b)];
                }

                lp125L  += lpA * (xL - lp125L);
                lp125R  += lpA * (xR - lp125R);
                hp5600L += hpA * (xL - hp5600L);
                hp5600R += hpA * (xR - hp5600R);
                const float wL = (sumL * 0.46f) + lp125L * lowShelfG + (xL - hp5600L) * highShelfG;
                const float wR = (sumR * 0.46f) + lp125R * lowShelfG + (xR - hp5600R) * highShelfG;

                // Soft analog headroom guard so resonant 914 clusters never clip
                auto softC = [](float v) noexcept -> float
                {
                    v = juce::jlimit(-2.85f, 2.85f, v);
                    const float v2 = v * v;
                    return v * (27.0f + v2) / (27.0f + 9.0f * v2);
                };
                outL[i] = xL * dryG + softC(wL * 1.12f) * wet;
                outR[i] = xR * dryG + softC(wR * 1.12f) * wet;
            }
            for (int b = 0; b < 12; ++b)
            {
                if (!(ic2L[b] > -1e4f && ic2L[b] < 1e4f)) ic1L[b] = ic2L[b] = 0.0f;
                if (!(ic2R[b] > -1e4f && ic2R[b] < 1e4f)) ic1R[b] = ic2R[b] = 0.0f;
            }
        }
    };
    Moog914FixedFilterBank moog914Ffb;
};

} // namespace larus
