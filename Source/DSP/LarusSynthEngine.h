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
    std::atomic<float> livePitchBend { 0.0f }; // Unified global/Ch 1 Pitch Wheel (-1..+1)
    std::atomic<float> liveModWheel  { 0.0f }; // Unified MIDI CC #1 + UI Mod Wheel (0..1)
    float modWheelSmooth = 0.0f;
    float modVibPhase = 0.0f;
    float lastMonoFreq = 261.63f;
    bool hasLastMonoNote = false;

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
};

} // namespace larus
