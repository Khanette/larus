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
    // Dedicated 1971 Hohner Clavinet D6 Dual-Polarization Waveguide String State (zero heap alloc — reuses oscA/oscB ksBuffer[2048]!)
    int   clavWriteIdx = 0;
    float clavStepPhase = 0.0f;
    float clavPrevSample = 0.0f;
    float clavCurrSample = 0.0f;
    float clavLpV = 0.0f, clavLpH = 0.0f, clavLpV2 = 0.0f, clavLpH2 = 0.0f;
    float clavApVx1 = 0.0f, clavApVy1 = 0.0f, clavApVx2 = 0.0f, clavApVy2 = 0.0f;
    float clavApHx1 = 0.0f, clavApHy1 = 0.0f, clavApHx2 = 0.0f, clavApHy2 = 0.0f;
    float clavPrevFlux1 = 0.0f, clavPrevFlux2 = 0.0f;
    float clavContactSec = 0.0f, clavContactDur = 0.0016f, clavContactAmp = 0.0f;
    float clavDcPrev = 0.0f, clavDcOut = 0.0f;
    float clavCoilIc1 = 0.0f, clavCoilIc2 = 0.0f;
    float clavAnvil1 = 0.0f, clavAnvil2 = 0.0f;
    float clavThump1 = 0.0f, clavThump2 = 0.0f;
    float clavTensionEnv = 0.0f;
    float clavReleaseGlide = 0.0f;
    float clavKeyOffEnv = 0.0f;
    float clavKeyOffAmp = 0.0f;
    float clavKeyOffWgPulse = 0.0f;
    float clavStringEnergy = 0.0f;
    float clavStrikeVar = 0.0f;
    bool  clavWasHeld = false;
    // Per-voice sub-block control-rate linear interpolation & ADAA states (zero zipper noise, zero alloc!)
    float smoothCtrlA = -1.0f;
    float smoothCtrlB = -1.0f;
    float smoothCtrlC = 0.0f;
    float smoothCtrlD = 0.0f;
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

    // Real-time telemetry for Clav D6 3D String / Pickup / Mute / Mu-Tron Auto-Wah Monitor!
    float getClavStringEnv() const noexcept { return clavD6Preamp.liveStringEnv.load(std::memory_order_relaxed); }
    float getClavWahNorm()   const noexcept { return clavD6Preamp.liveWahNorm.load(std::memory_order_relaxed); }
    // Real-time telemetry for Grand M (2018 Moog Grandmother) 905 Spring Reverb Tank Splash!
    float getGrandMSpringEnv() const noexcept { return moog905Spring.liveSpringEnv.load(std::memory_order_relaxed); }
    float getClavKeyOff()    const noexcept { return clavD6Preamp.liveKeyOff.load(std::memory_order_relaxed); }
    // Real-time telemetry for Magne OM-1 (Onde Magnetique OM-1) spinning cassette reels & audio LED!
    float getOm1MotorSpeed() const noexcept { return om1MotorSpeed.load(std::memory_order_relaxed); }
    float getOm1AudioLevel() const noexcept { return om1AudioEnv.load(std::memory_order_relaxed); }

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
    std::atomic<float> om1MotorSpeed { 0.0f };
    std::atomic<float> om1AudioEnv   { 0.0f };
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
            const float bbdAlpha = 1.0f - std::exp(-6.2831853f * 8400.0f * invSr); // Exact SR-invariant MN3004 reconstruction LPF!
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

    // Dedicated 1971 Hohner Clavinet D6 Master Acoustic Harp & Analog Console:
    //   1) Hollow Birch/Aluminum Harp Body Modes (152/325/760 Hz) + 4-Line Sympathetic Open-String Harp Resonator
    //   2) Beyer "Uebertrager" Input Transformer + 3-Transistor BC239C 9V Preamp (-2.5dB @ 130Hz, +2.8dB @ 4kHz)
    //   3) Authentic 4-Branch Parallel Passive Rocker EQ Network (BRILLIANT / TREBLE / MEDIUM / SOFT)
    //   4) 1972 Mu-Tron III Dual-Stage CdS Optical Vactrol Auto-Wah (Up/Down + Vocal Saturation + ModWheel Pedal!)
    //   5) Baxandall Bass/Treble + 2x-OS Fender Twin Reverb Tube Stage & 2x12 Jensen C12N Cabinet!
    // Zero-alloc, 100% sample-rate invariant (44.1..192 kHz), runs ONCE on master bus for Model_Clav!
    struct ClavD6PreampUnit
    {
        // 0) Live Polyphonic Bridge Sympathetic Coupling Bus (zero heap alloc, shared across all active Clav strings!)
        static constexpr int kBridgeLen = 2048;
        std::array<float, kBridgeLen> bridgePrev {}, bridgeAccum {};

        // 0b) Hollow Birch/Aluminum Harp Body (3 resonant modes) + 4-Line Sympathetic Harp Resonator (zero heap alloc!)
        static constexpr int kHarpLen = 1024;
        std::array<float, kHarpLen> harp0 {}, harp1 {}, harp2 {}, harp3 {};
        int   harpIdx = 0;
        float harpStepPh = 0.0f;
        float harpPrevL = 0.0f, harpCurrL = 0.0f, harpPrevR = 0.0f, harpCurrR = 0.0f;
        float harpLp0 = 0.0f, harpLp1 = 0.0f, harpLp2 = 0.0f, harpLp3 = 0.0f;
        float body1aL = 0.0f, body1bL = 0.0f, body1aR = 0.0f, body1bR = 0.0f;
        float body2aL = 0.0f, body2bL = 0.0f, body2aR = 0.0f, body2bR = 0.0f;
        float body3aL = 0.0f, body3bL = 0.0f, body3aR = 0.0f, body3bR = 0.0f;

        // 1) Beyer Input Transformer + BC239C 9V Preamp Shelves & DC blocker
        float bcLowL = 0.0f, bcLowR = 0.0f, bcHiL = 0.0f, bcHiR = 0.0f;
        float bcPrevL = 0.0f, bcPrevR = 0.0f;
        float bcDcXL = 0.0f, bcDcYL = 0.0f, bcDcXR = 0.0f, bcDcYR = 0.0f;

        // 2) 4 Parallel Rocker EQ Filter states (L & R)
        float br1L = 0.0f, br2L = 0.0f, br1R = 0.0f, br2R = 0.0f; // Brilliant (HP ~2.7 kHz)
        float tr1L = 0.0f, tr2L = 0.0f, tr1R = 0.0f, tr2R = 0.0f; // Treble (HP/BP ~1.15 kHz)
        float md1L = 0.0f, md2L = 0.0f, md1R = 0.0f, md2R = 0.0f; // Medium (Warm Mid LP ~2.25 kHz)
        float sf1L = 0.0f, sf2L = 0.0f, sf1R = 0.0f, sf2R = 0.0f; // Soft (Deep LP ~640 Hz)

        // 3) 1972 Mu-Tron III Dual-Stage Optical Vactrol Envelope Follower & Resonant ZDF Wah Filter
        float wahEnvFast = 0.0f, wahEnvSlow = 0.0f;
        float wahIc1L = 0.0f, wahIc2L = 0.0f, wahIc1R = 0.0f, wahIc2R = 0.0f;

        // 4) Preamp Bass/Treble EQ + 2x-OS Twin Reverb Tube Amp + 2x12 Jensen Cabinet
        float lowL = 0.0f, lowR = 0.0f, hiL = 0.0f, hiR = 0.0f;
        float prevL = 0.0f, prevR = 0.0f;
        float cabP1L = 0.0f, cabP2L = 0.0f, cabP1R = 0.0f, cabP2R = 0.0f;
        float cabM1L = 0.0f, cabM2L = 0.0f, cabM1R = 0.0f, cabM2R = 0.0f;
        float cabL1L = 0.0f, cabL2L = 0.0f, cabL1R = 0.0f, cabL2R = 0.0f;
        float cabHpL = 0.0f, cabHpR = 0.0f, cabHpPrevL = 0.0f, cabHpPrevR = 0.0f;

        std::atomic<float> liveStringEnv { 0.0f };
        std::atomic<float> liveWahNorm   { 0.35f };
        std::atomic<float> liveKeyOff    { 0.0f };

        void reset() noexcept
        {
            bridgePrev.fill(0.0f); bridgeAccum.fill(0.0f);
            harp0.fill(0.0f); harp1.fill(0.0f); harp2.fill(0.0f); harp3.fill(0.0f);
            harpIdx = 0; harpStepPh = 0.0f;
            harpPrevL = harpCurrL = harpPrevR = harpCurrR = 0.0f;
            harpLp0 = harpLp1 = harpLp2 = harpLp3 = 0.0f;
            body1aL = body1bL = body1aR = body1bR = 0.0f;
            body2aL = body2bL = body2aR = body2bR = 0.0f;
            body3aL = body3bL = body3aR = body3bR = 0.0f;
            bcLowL = bcLowR = bcHiL = bcHiR = 0.0f;
            bcPrevL = bcPrevR = 0.0f;
            bcDcXL = bcDcYL = bcDcXR = bcDcYR = 0.0f;
            br1L = br2L = br1R = br2R = 0.0f;
            tr1L = tr2L = tr1R = tr2R = 0.0f;
            md1L = md2L = md1R = md2R = 0.0f;
            sf1L = sf2L = sf1R = sf2R = 0.0f;
            wahEnvFast = wahEnvSlow = 0.0f;
            wahIc1L = wahIc2L = wahIc1R = wahIc2R = 0.0f;
            lowL = lowR = hiL = hiR = prevL = prevR = 0.0f;
            cabP1L = cabP2L = cabP1R = cabP2R = 0.0f;
            cabM1L = cabM2L = cabM1R = cabM2R = 0.0f;
            cabL1L = cabL2L = cabL1R = cabL2R = 0.0f;
            cabHpL = cabHpR = cabHpPrevL = cabHpPrevR = 0.0f;
            liveStringEnv.store(0.0f, std::memory_order_relaxed);
            liveWahNorm.store(0.35f, std::memory_order_relaxed);
            liveKeyOff.store(0.0f, std::memory_order_relaxed);
        }

        void process(float* outL, float* outR, int numSamples, float sr,
                     bool swBrilliant, bool swTreble, bool swMedium, bool swSoft,
                     bool wahOn, bool wahDown, float wahBaseHz, float wahPeak01, float wahSens01, float modWheel01,
                     float bass01, float treble01, float twinAmp01, float keyOffHint) noexcept
        {
            if (numSamples <= 0) return;
            const float invSr = 1.0f / std::max(8000.0f, sr);

            auto makeSvf = [&](float fcHz, float damp, float& a1, float& a2, float& a3) noexcept
            {
                const float g = std::tan(3.14159265f * std::min(fcHz, 0.42f * sr) * invSr);
                a1 = 1.0f / (1.0f + g * (g + damp));
                a2 = g * a1;
                a3 = g * a2;
            };
            auto stepSvf = [](float x, float& ic1, float& ic2, float a1, float a2, float a3, float damp,
                              float& lpOut, float& bpOut, float& hpOut) noexcept
            {
                const float v3 = x - ic2;
                const float v1 = a1 * ic1 + a2 * v3;
                const float v2 = ic2 + a2 * ic1 + a3 * v3;
                ic1 = 2.0f * v1 - ic1;
                ic2 = 2.0f * v2 - ic2;
                lpOut = v2;
                bpOut = v1;
                hpOut = x - damp * v1 - v2;
            };

            // 0. Hollow Birch-Plywood / Aluminum Harp Body Modes + 4-Line Sympathetic Open-String Harp!
            //    Internal harp rate <= 48 kHz so prime-ratio delays (5.3 / 7.9 / 11.3 / 15.7 ms) fit cleanly in kHarpLen=1024 at ALL SRs!
            const float harpSr = (sr > 54000.0f) ? (sr > 108000.0f ? (sr * 0.25f) : (sr * 0.5f)) : sr;
            const float harpRate = harpSr * invSr;
            const int dH0 = juce::jlimit(32, kHarpLen - 4, static_cast<int>(std::round(0.0053f * harpSr)));
            const int dH1 = juce::jlimit(32, kHarpLen - 4, static_cast<int>(std::round(0.0079f * harpSr)));
            const int dH2 = juce::jlimit(32, kHarpLen - 4, static_cast<int>(std::round(0.0113f * harpSr)));
            const int dH3 = juce::jlimit(32, kHarpLen - 4, static_cast<int>(std::round(0.0157f * harpSr)));
            // Short natural harp bloom (tau ~ 0.088s -> alive under riffs, vanishes cleanly on staccato stops!)
            const float fb0 = std::exp(-0.0053f / 0.082f) * 0.5f;
            const float fb1 = std::exp(-0.0079f / 0.088f) * 0.5f;
            const float fb2 = std::exp(-0.0113f / 0.092f) * 0.5f;
            const float fb3 = std::exp(-0.0157f / 0.096f) * 0.5f;
            const float harpDampA = 1.0f - std::exp(-6.2831853f * 2900.0f / std::max(8000.0f, harpSr));

            float b1A1, b1A2, b1A3, b2A1, b2A2, b2A3, b3A1, b3A2, b3A3;
            makeSvf(152.0f, 0.58f, b1A1, b1A2, b1A3); // Birch cabinet thump
            makeSvf(325.0f, 0.62f, b2A1, b2A2, b2A3); // Hollow wood midrange
            makeSvf(760.0f, 0.70f, b3A1, b3A2, b3A3); // Aluminum harp frame ring

            // 1. Beyer "Uebertrager" Transformer + BC239C 9V Preamp (-2.5 dB @ 130 Hz, +2.8 dB @ 4.0 kHz)
            const float bcLowA = 1.0f - std::exp(-6.2831853f * 130.0f * invSr);
            const float bcHiA  = 1.0f - std::exp(-6.2831853f * 4000.0f * invSr);
            const float bcDcA  = std::exp(-6.2831853f * 24.0f * invSr);
            constexpr float kBcLowMul = -0.250f; // -2.5 dB low shelf (tightens bass mud!)
            constexpr float kBcHiMul  =  0.380f; // +2.8 dB 4 kHz presence shelf!

            // 2. Authentic 4-Branch Parallel Hohner D6 Rocker EQ Network!
            const bool anySw = swBrilliant || swTreble || swMedium || swSoft;
            const float gBr = swBrilliant ? 1.22f : 0.0f;
            const float gTr = swTreble    ? 1.10f : 0.0f;
            const float gMd = (swMedium || !anySw) ? (anySw ? 1.02f : 0.35f) : 0.0f;
            const float gSf = swSoft      ? 1.14f : 0.0f;
            const int activeSwCnt = (swBrilliant ? 1 : 0) + (swTreble ? 1 : 0) + (swMedium ? 1 : 0) + (swSoft ? 1 : 0);
            const float eqNorm = 1.0f / std::sqrt(static_cast<float>(std::max(1, activeSwCnt)));

            float brA1, brA2, brA3, trA1, trA2, trA3, mdA1, mdA2, mdA3, sfA1, sfA2, sfA3;
            makeSvf(2680.0f, 1.12f, brA1, brA2, brA3); // Brilliant (Scharf): razor funk upper-treble HP!
            makeSvf(1140.0f, 1.20f, trA1, trA2, trA3); // Treble (Hoch): punchy upper-mid HP!
            makeSvf(2240.0f, 1.30f, mdA1, mdA2, mdA3); // Medium (Mittel): warm woody midrange LP!
            makeSvf( 640.0f, 1.24f, sfA1, sfA2, sfA3); // Soft (Tief): deep mellow jazz/dub LP!

            // 3. 1972 Mu-Tron III Dual-Stage CdS Optical Vactrol Envelope Auto-Wah!
            const float wahAtkA     = 1.0f - std::exp(-1.0f / std::max(1.0f, 0.0035f * sr)); // Snappy 3.5 ms LED attack!
            const float wahRelFastA = 1.0f - std::exp(-1.0f / std::max(1.0f, 0.055f * sr));  // Fast funk quack drop!
            const float wahRelSlowA = 1.0f - std::exp(-1.0f / std::max(1.0f, 0.210f * sr));  // Silky CdS optical tail!
            const float wahDamp = juce::jlimit(0.12f, 0.68f, 0.60f - 0.50f * juce::jlimit(0.0f, 0.92f, wahPeak01));
            const float wahSens = juce::jlimit(0.0f, 1.0f, wahSens01);
            const float baseWah = juce::jlimit(210.0f, 3400.0f, wahBaseHz * std::pow(2.0f, modWheel01 * 2.2f));

            // 4. Baxandall Bass/Treble + 2x-OS Fender Twin Reverb Tube Amp & 2x12 Jensen C12N Cabinet
            const float bassDb   = (juce::jlimit(0.0f, 1.0f, bass01) - 0.5f) * 18.0f;
            const float trebleDb = (juce::jlimit(0.0f, 1.0f, treble01) - 0.5f) * 18.0f;
            const float bassMul  = std::pow(10.0f, bassDb / 20.0f) - 1.0f;
            const float trebMul  = std::pow(10.0f, trebleDb / 20.0f) - 1.0f;
            const float lowA     = 1.0f - std::exp(-6.2831853f * 160.0f * invSr);
            const float hiA      = 1.0f - std::exp(-6.2831853f * 2800.0f * invSr);

            const float amp = juce::jlimit(0.0f, 1.0f, twinAmp01);
            const float cabMix = 0.20f + 0.80f * amp;
            const float preG = 1.0f + amp * amp * 5.2f;
            const float postComp = 1.0f / (1.0f + amp * 1.38f);
            float cpA1, cpA2, cpA3, cmA1, cmA2, cmA3, clA1, clA2, clA3;
            makeSvf(135.0f, 1.12f, cpA1, cpA2, cpA3); // 2x12 Twin low punch
            makeSvf(1950.0f, 1.15f, cmA1, cmA2, cmA3); // Jensen C12N funk bark presence
            makeSvf(6200.0f - amp * 1250.0f, 1.35f, clA1, clA2, clA3); // Paper-cone rolloff
            const float cabHpA = 1.0f / (1.0f + 6.2831853f * (38.0f + amp * 24.0f) * invSr);

            auto twinTube = [](float x, float g, float bias) noexcept -> float
            {
                const float u = x * g + bias;
                return std::tanh(u) - std::tanh(bias);
            };

            constexpr int kHarpMask = kHarpLen - 1;
            float maxOut = 0.0f;
            float lastWahNorm = juce::jlimit(0.0f, 1.0f, (std::log2(std::max(180.0f, baseWah) / 220.0f)) / 4.2f);
            for (int i = 0; i < numSamples; ++i)
            {
                const float rawL = outL[i];
                const float rawR = outR[i];

                // A. Hollow Birch/Aluminum Harp Body Modes + 4-Line Sympathetic Open-String Harp!
                float lp, bp, hp;
                float bm1L, bm2L, bm3L, bm1R, bm2R, bm3R;
                stepSvf(rawL, body1aL, body1bL, b1A1, b1A2, b1A3, 0.58f, lp, bm1L, hp);
                stepSvf(rawR, body1aR, body1bR, b1A1, b1A2, b1A3, 0.58f, lp, bm1R, hp);
                stepSvf(rawL, body2aL, body2bL, b2A1, b2A2, b2A3, 0.62f, lp, bm2L, hp);
                stepSvf(rawR, body2aR, body2bR, b2A1, b2A2, b2A3, 0.62f, lp, bm2R, hp);
                stepSvf(rawL, body3aL, body3bL, b3A1, b3A2, b3A3, 0.70f, lp, bm3L, hp);
                stepSvf(rawR, body3aR, body3bR, b3A1, b3A2, b3A3, 0.70f, lp, bm3R, hp);
                const float bodyL = bm1L * 0.075f + bm2L * 0.065f + bm3L * 0.055f;
                const float bodyR = bm1R * 0.075f + bm2R * 0.065f + bm3R * 0.055f;

                harpStepPh += harpRate;
                while (harpStepPh >= 1.0f)
                {
                    harpPrevL = harpCurrL;
                    harpPrevR = harpCurrR;
                    const float hIn = 0.5f * (rawL + rawR);
                    const float y0 = harp0[(harpIdx - dH0) & kHarpMask];
                    const float y1 = harp1[(harpIdx - dH1) & kHarpMask];
                    const float y2 = harp2[(harpIdx - dH2) & kHarpMask];
                    const float y3 = harp3[(harpIdx - dH3) & kHarpMask];
                    harpLp0 += harpDampA * (y0 - harpLp0);
                    harpLp1 += harpDampA * (y1 - harpLp1);
                    harpLp2 += harpDampA * (y2 - harpLp2);
                    harpLp3 += harpDampA * (y3 - harpLp3);
                    // Hadamard-coupled 4-string sympathetic harp matrix!
                    const float sA = harpLp0 + harpLp1, dA = harpLp0 - harpLp1;
                    const float sB = harpLp2 + harpLp3, dB = harpLp2 - harpLp3;
                    harp0[harpIdx] = hIn * 0.35f + (sA + sB) * fb0;
                    harp1[harpIdx] = hIn * 0.35f + (dA + dB) * fb1;
                    harp2[harpIdx] = hIn * 0.35f + (sA - sB) * fb2;
                    harp3[harpIdx] = hIn * 0.35f + (dA - dB) * fb3;
                    harpIdx = (harpIdx + 1) & kHarpMask;
                    harpCurrL = (harpLp0 + harpLp2 - harpLp1 * 0.45f) * 0.042f;
                    harpCurrR = (harpLp1 + harpLp3 - harpLp0 * 0.45f) * 0.042f;
                    harpStepPh -= 1.0f;
                }
                const float symL = harpPrevL + harpStepPh * (harpCurrL - harpPrevL);
                const float symR = harpPrevR + harpStepPh * (harpCurrR - harpPrevR);

                const float acL = rawL + bodyL + symL;
                const float acR = rawR + bodyR + symR;

                // B. 1971 Beyer "Uebertrager" Input Transformer + 3x BC239C 9V Transistor Preamp!
                bcLowL += bcLowA * (acL - bcLowL);
                bcLowR += bcLowA * (acR - bcLowR);
                bcHiL  += bcHiA  * (acL - bcHiL);
                bcHiR  += bcHiA  * (acR - bcHiR);
                const float bcShL = acL + bcLowL * kBcLowMul + (acL - bcHiL) * kBcHiMul;
                const float bcShR = acR + bcLowR * kBcLowMul + (acR - bcHiR) * kBcHiMul;
                // 2x-Oversampled asymmetric 9V BC239C silicon NPN class-A warmth (zero treble intermod aliasing!) + DC blocker
                const float bcMidL = 0.5f * (bcPrevL + bcShL); bcPrevL = bcShL;
                const float bcMidR = 0.5f * (bcPrevR + bcShR); bcPrevR = bcShR;
                auto bcSatFn = [](float u) noexcept -> float { return std::tanh(u * 1.12f + 0.055f * u * u) * 0.92f; };
                const float bcSatL = 0.5f * (bcSatFn(bcMidL) + bcSatFn(bcShL));
                const float bcSatR = 0.5f * (bcSatFn(bcMidR) + bcSatFn(bcShR));
                const float inL = bcSatL - bcDcXL + bcDcA * bcDcYL; bcDcXL = bcSatL; bcDcYL = inL;
                const float inR = bcSatR - bcDcXR + bcDcA * bcDcYR; bcDcXR = bcSatR; bcDcYR = inR;

                // C. 4 Parallel Passive Hohner D6 Rocker EQ Filters!
                float eqL = 0.0f, eqR = 0.0f;
                if (gBr > 0.0f)
                {
                    stepSvf(inL, br1L, br2L, brA1, brA2, brA3, 1.12f, lp, bp, hp); eqL += (hp * 0.88f + bp * 0.34f) * gBr;
                    stepSvf(inR, br1R, br2R, brA1, brA2, brA3, 1.12f, lp, bp, hp); eqR += (hp * 0.88f + bp * 0.34f) * gBr;
                }
                if (gTr > 0.0f)
                {
                    stepSvf(inL, tr1L, tr2L, trA1, trA2, trA3, 1.20f, lp, bp, hp); eqL += (hp * 0.74f + bp * 0.42f) * gTr;
                    stepSvf(inR, tr1R, tr2R, trA1, trA2, trA3, 1.20f, lp, bp, hp); eqR += (hp * 0.74f + bp * 0.42f) * gTr;
                }
                if (gMd > 0.0f)
                {
                    stepSvf(inL, md1L, md2L, mdA1, mdA2, mdA3, 1.30f, lp, bp, hp); eqL += (lp * 0.76f + bp * 0.32f) * gMd;
                    stepSvf(inR, md1R, md2R, mdA1, mdA2, mdA3, 1.30f, lp, bp, hp); eqR += (lp * 0.76f + bp * 0.32f) * gMd;
                }
                if (gSf > 0.0f)
                {
                    stepSvf(inL, sf1L, sf2L, sfA1, sfA2, sfA3, 1.24f, lp, bp, hp); eqL += lp * gSf;
                    stepSvf(inR, sf1R, sf2R, sfA1, sfA2, sfA3, 1.24f, lp, bp, hp); eqR += lp * gSf;
                }
                eqL *= eqNorm;
                eqR *= eqNorm;

                // D. 1972 Mu-Tron III Dual-Stage CdS Optical Vactrol Auto-Wah!
                if (wahOn)
                {
                    const float det = std::max(std::abs(eqL), std::abs(eqR));
                    wahEnvFast += (det > wahEnvFast ? wahAtkA : wahRelFastA) * (det - wahEnvFast);
                    wahEnvSlow += (det > wahEnvSlow ? wahAtkA : wahRelSlowA) * (det - wahEnvSlow);
                    const float vactrolEnv = 0.62f * wahEnvFast + 0.38f * wahEnvSlow;
                    const float envDrive = juce::jlimit(0.0f, 1.0f, vactrolEnv * (2.0f + 6.4f * wahSens));
                    const float sweepOct = wahDown ? (-2.7f * envDrive * wahSens) : (3.6f * envDrive * wahSens);
                    const float wahHz = juce::jlimit(185.0f, std::min(5900.0f, 0.38f * sr), baseWah * std::pow(2.0f, sweepOct));
                    const float wg = std::tan(3.14159265f * wahHz * invSr);
                    const float wA1 = 1.0f / (1.0f + wg * (wg + wahDamp));
                    const float wA2 = wg * wA1;
                    const float wA3 = wg * wA2;

                    // Soft op-amp feedback saturation inside Mu-Tron III resonator -> liquid vocal quack!
                    wahIc1L = std::tanh(wahIc1L * 0.92f) * 1.087f;
                    wahIc1R = std::tanh(wahIc1R * 0.92f) * 1.087f;
                    float wLp, wBp, wHp;
                    stepSvf(eqL, wahIc1L, wahIc2L, wA1, wA2, wA3, wahDamp, wLp, wBp, wHp);
                    eqL = eqL * 0.20f + (wBp * 0.88f + wLp * 0.36f) * 1.18f;
                    stepSvf(eqR, wahIc1R, wahIc2R, wA1, wA2, wA3, wahDamp, wLp, wBp, wHp);
                    eqR = eqR * 0.20f + (wBp * 0.88f + wLp * 0.36f) * 1.18f;
                    lastWahNorm = juce::jlimit(0.0f, 1.0f, std::log2(wahHz / 185.0f) / 5.0f);
                }

                // E. Baxandall Bass/Treble + 2x-OS Fender Twin Reverb Tube Stage & 2x12 Jensen C12N Cabinet!
                lowL += lowA * (eqL - lowL);
                lowR += lowA * (eqR - lowR);
                hiL  += hiA  * (eqL - hiL);
                hiR  += hiA  * (eqR - hiR);
                float preL = eqL + lowL * bassMul + (eqL - hiL) * trebMul;
                float preR = eqR + lowR * bassMul + (eqR - hiR) * trebMul;

                const float bias = 0.08f + 0.18f * amp;
                const float midL = 0.5f * (prevL + preL);
                const float midR = 0.5f * (prevR + preR);
                const float drvL = (amp > 0.005f) ? (0.5f * (twinTube(midL, preG, bias) + twinTube(preL, preG, bias)) * postComp) : preL;
                const float drvR = (amp > 0.005f) ? (0.5f * (twinTube(midR, preG, bias) + twinTube(preR, preG, bias)) * postComp) : preR;
                prevL = preL;
                prevR = preR;

                float pL, mL, lL, pR, mR, lR, dummy1, dummy2;
                stepSvf(drvL, cabP1L, cabP2L, cpA1, cpA2, cpA3, 1.12f, dummy1, pL, dummy2);
                stepSvf(drvR, cabP1R, cabP2R, cpA1, cpA2, cpA3, 1.12f, dummy1, pR, dummy2);
                stepSvf(drvL, cabM1L, cabM2L, cmA1, cmA2, cmA3, 1.15f, dummy1, mL, dummy2);
                stepSvf(drvR, cabM1R, cabM2R, cmA1, cmA2, cmA3, 1.15f, dummy1, mR, dummy2);
                const float shL = drvL + pL * 0.28f + mL * 0.34f;
                const float shR = drvR + pR * 0.28f + mR * 0.34f;
                stepSvf(shL, cabL1L, cabL2L, clA1, clA2, clA3, 1.35f, lL, dummy1, dummy2);
                stepSvf(shR, cabL1R, cabL2R, clA1, clA2, clA3, 1.35f, lR, dummy1, dummy2);
                cabHpL = cabHpA * (cabHpL + lL - cabHpPrevL); cabHpPrevL = lL;
                cabHpR = cabHpA * (cabHpR + lR - cabHpPrevR); cabHpPrevR = lR;

                const float yL = preL * (1.0f - cabMix) + cabHpL * cabMix;
                const float yR = preR * (1.0f - cabMix) + cabHpR * cabMix;

                auto softLim = [](float v) noexcept -> float
                {
                    v = juce::jlimit(-2.8f, 2.8f, v);
                    const float v2 = v * v;
                    return v * (27.0f + v2) / (27.0f + 9.0f * v2);
                };
                outL[i] = softLim(yL);
                outR[i] = softLim(yR);
                maxOut = std::max(maxOut, std::max(std::abs(outL[i]), std::abs(outR[i])));
            }

            auto clean = [](float& x) noexcept { if (!(x > -1e4f && x < 1e4f)) x = 0.0f; };
            clean(harpLp0); clean(harpLp1); clean(harpLp2); clean(harpLp3);
            clean(harpPrevL); clean(harpCurrL); clean(harpPrevR); clean(harpCurrR);
            clean(body1aL); clean(body1bL); clean(body1aR); clean(body1bR);
            clean(body2aL); clean(body2bL); clean(body2aR); clean(body2bR);
            clean(body3aL); clean(body3bL); clean(body3aR); clean(body3bR);
            clean(bcLowL); clean(bcLowR); clean(bcHiL); clean(bcHiR);
            clean(bcDcXL); clean(bcDcYL); clean(bcDcXR); clean(bcDcYR);
            clean(br1L); clean(br2L); clean(br1R); clean(br2R);
            clean(tr1L); clean(tr2L); clean(tr1R); clean(tr2R);
            clean(md1L); clean(md2L); clean(md1R); clean(md2R);
            clean(sf1L); clean(sf2L); clean(sf1R); clean(sf2R);
            clean(wahEnvFast); clean(wahEnvSlow); clean(wahIc1L); clean(wahIc2L); clean(wahIc1R); clean(wahIc2R);
            clean(lowL); clean(lowR); clean(hiL); clean(hiR);
            clean(cabP1L); clean(cabP2L); clean(cabP1R); clean(cabP2R);
            clean(cabM1L); clean(cabM2L); clean(cabM1R); clean(cabM2R);
            clean(cabL1L); clean(cabL2L); clean(cabL1R); clean(cabL2R);
            clean(cabHpL); clean(cabHpR);

            const float prevS = liveStringEnv.load(std::memory_order_relaxed);
            liveStringEnv.store(std::max(juce::jlimit(0.0f, 1.0f, maxOut * 1.35f), prevS * 0.84f), std::memory_order_relaxed);
            liveWahNorm.store(lastWahNorm, std::memory_order_relaxed);
            const float prevKo = liveKeyOff.load(std::memory_order_relaxed);
            liveKeyOff.store(std::max(keyOffHint, prevKo * 0.78f), std::memory_order_relaxed);

            // Advance live polyphonic bridge sympathetic coupling bus for next block!
            const int nSwap = std::min(numSamples, kBridgeLen);
            for (int i = 0; i < nSwap; ++i)
            {
                const float b = bridgeAccum[static_cast<size_t>(i)];
                bridgePrev[static_cast<size_t>(i)]  = (b > -4.0f && b < 4.0f) ? b : 0.0f;
                bridgeAccum[static_cast<size_t>(i)] = 0.0f;
            }
        }
    };
    ClavD6PreampUnit clavD6Preamp;

    // =========================================================================
    // AUTHENTIC 2018 MOOG GRANDMOTHER / 905 ACCUTRONICS 3-SPRING REVERB TANK
    // =========================================================================
    // Zero-alloc real-time physical spring tank:
    //   1) Coil Transducer Pre-Emphasis (240 Hz HPF + 4.6 kHz LPF + warm driver saturation)
    //   2) 6-Stage Cascaded Dispersive Allpass Chirp Chain (signature metallic spring "drip/boing"!)
    //   3) 3 Mutually-Prime Helical Spring Delay Lines (29.3 ms / 37.1 ms / 43.7 ms, SR-invariant 44.1..192 kHz!)
    //   4) Metallic Tank Damping + Cross-Spring Coupling + Dual-Tap Vintage Stereo Pickup Imaging!
    struct Moog905SpringReverbUnit
    {
        static constexpr int kMaxSpringBuf = 8192; // Compact 96 KB footprint — handles up to 192 kHz * 42.6 ms!
        static constexpr int kMask = kMaxSpringBuf - 1;
        static constexpr int kNumSprings = 3;
        static constexpr int kNumDisp = 6;

        std::array<std::array<float, kMaxSpringBuf>, kNumSprings> line {};
        std::array<int, kNumSprings> wIdx {};
        std::array<float, kNumSprings> lpState {};
        std::array<float, kNumSprings> hpState {};
        std::array<float, kNumSprings> hpPrev {};
        std::array<float, kNumDisp> apZ {};
        float inHpState = 0.0f, inHpPrev = 0.0f, inLpState = 0.0f;
        float outDcXL = 0.0f, outDcYL = 0.0f, outDcXR = 0.0f, outDcYR = 0.0f;
        float flutterPhase = 0.0f;
        std::atomic<float> liveSpringEnv { 0.0f };

        void reset() noexcept
        {
            for (auto& l : line) l.fill(0.0f);
            wIdx.fill(0);
            lpState.fill(0.0f);
            hpState.fill(0.0f);
            hpPrev.fill(0.0f);
            apZ.fill(0.0f);
            inHpState = inHpPrev = inLpState = 0.0f;
            outDcXL = outDcYL = outDcXR = outDcYR = 0.0f;
            flutterPhase = 0.0f;
            liveSpringEnv.store(0.0f, std::memory_order_relaxed);
        }

        void process(float* outL, float* outR, int numSamples, float sr, float mix01, bool darkPreFilter = false) noexcept
        {
            const float mix = juce::jlimit(0.0f, 1.0f, mix01);
            if (mix < 0.002f || numSamples <= 0)
            {
                const float prev = liveSpringEnv.load(std::memory_order_relaxed);
                liveSpringEnv.store(prev * 0.85f, std::memory_order_relaxed);
                return;
            }
            const float safeSr = std::max(8000.0f, sr);
            const float invSr = 1.0f / safeSr;

            static constexpr float kSpringMs[kNumSprings] = { 27.9f, 34.3f, 40.7f };
            int dLen[kNumSprings];
            for (int k = 0; k < kNumSprings; ++k)
                dLen[k] = juce::jlimit(32, kMaxSpringBuf - 64, static_cast<int>(std::round(kSpringMs[k] * 0.001f * safeSr)));

            const float inHpA = std::exp(-6.2831853f * 240.0f * invSr);
            const float inLpA = 1.0f - std::exp(-6.2831853f * (darkPreFilter ? 3000.0f : 4600.0f) * invSr);
            const float tkLpA = 1.0f - std::exp(-6.2831853f * (darkPreFilter ? 2100.0f : 3500.0f) * invSr);
            const float tkHpA = std::exp(-6.2831853f * 155.0f * invSr);
            const float dcA   = std::exp(-6.2831853f * 22.0f * invSr);
            const float chirpHz = 2100.0f;
            const float tChirp = std::tan(3.14159265f * std::min(0.42f * safeSr, chirpHz) * invSr);
            const float apG = juce::jlimit(0.25f, 0.86f, (1.0f - tChirp) / (1.0f + tChirp));
            // Authentic Moog 905 spring tank: tight dry-room slap at low mix (<0.25), lush 2.4s metallic splash at high mix (>0.65)!
            const float fbBase = 0.48f + 0.39f * mix;
            const float dFlut  = 1.65f * invSr;
            const auto& trig = FastTrigLUT::get();

            auto fastTanh = [](float x) noexcept -> float
            {
                x = juce::jlimit(-2.8f, 2.8f, x);
                const float x2 = x * x;
                return x * (27.0f + x2) / (27.0f + 9.0f * x2);
            };

            const float dryG = 1.0f - 0.30f * mix;
            const float wetG = mix * 2.25f;
            float peakWet = 0.0f;

            for (int i = 0; i < numSamples; ++i)
            {
                const float inM = 0.5f * (outL[i] + outR[i]);

                // 1) Driver Coil Pre-Emphasis
                inHpState = inHpA * (inHpState + inM - inHpPrev);
                inHpPrev = inM;
                inLpState += inLpA * (inHpState - inLpState);
                float drv = fastTanh(inLpState * 2.15f) * 0.92f;

                // 2) 6-Stage Cascaded Dispersive Allpass Chirp Chain (metallic coiled-spring splash!)
                float chirp = drv;
                for (int a = 0; a < kNumDisp; ++a)
                {
                    const float z = apZ[static_cast<size_t>(a)];
                    const float y = -apG * chirp + z;
                    apZ[static_cast<size_t>(a)] = chirp + apG * y;
                    chirp = y;
                }

                flutterPhase += dFlut;
                if (flutterPhase >= 1.0f) flutterPhase -= 1.0f;
                const float wob = trig.sin01(flutterPhase) * (0.048f * 0.001f * safeSr); // SR-invariant +/-0.048ms mechanical coil shimmer!

                // 3) Read 3 Mutually-Prime Helical Springs
                float sOut[kNumSprings];
                for (int k = 0; k < kNumSprings; ++k)
                {
                    const float dSamp = static_cast<float>(dLen[k]) + ((k == 1) ? wob : ((k == 2) ? -0.7f * wob : 0.4f * wob));
                    const int dInt = static_cast<int>(dSamp);
                    const float frac = dSamp - static_cast<float>(dInt);
                    const int r0 = (wIdx[static_cast<size_t>(k)] - dInt) & kMask;
                    const int r1 = (r0 - 1) & kMask;
                    const float raw = line[static_cast<size_t>(k)][static_cast<size_t>(r0)] * (1.0f - frac)
                                    + line[static_cast<size_t>(k)][static_cast<size_t>(r1)] * frac;
                    lpState[static_cast<size_t>(k)] += tkLpA * (raw - lpState[static_cast<size_t>(k)]);
                    const float lpd = lpState[static_cast<size_t>(k)];
                    hpState[static_cast<size_t>(k)] = tkHpA * (hpState[static_cast<size_t>(k)] + lpd - hpPrev[static_cast<size_t>(k)]);
                    hpPrev[static_cast<size_t>(k)] = lpd;
                    sOut[k] = hpState[static_cast<size_t>(k)];
                }

                // Cross-coupled helical spring feedback
                const float sumS = (sOut[0] + sOut[1] + sOut[2]) * 0.11f;
                static constexpr float kPol[kNumSprings] = { 1.0f, -1.0f, 1.0f };
                for (int k = 0; k < kNumSprings; ++k)
                {
                    const float fbIn = fastTanh(chirp * kPol[k] * 1.05f + (sOut[k] * fbBase - sumS * kPol[k]));
                    line[static_cast<size_t>(k)][static_cast<size_t>(wIdx[static_cast<size_t>(k)])] = fbIn;
                    wIdx[static_cast<size_t>(k)] = (wIdx[static_cast<size_t>(k)] + 1) & kMask;
                }

                // Dual-tap stereo spring pickup output
                const float wL = (sOut[0] * 0.64f + sOut[1] * 0.42f - sOut[2] * 0.36f);
                const float wR = (sOut[0] * 0.42f - sOut[1] * 0.64f + sOut[2] * 0.46f);
                outDcYL = wL - outDcXL + dcA * outDcYL; outDcXL = wL;
                outDcYR = wR - outDcXR + dcA * outDcYR; outDcXR = wR;

                outL[i] = fastTanh(outL[i] * dryG + outDcYL * wetG);
                outR[i] = fastTanh(outR[i] * dryG + outDcYR * wetG);
                peakWet = std::max(peakWet, std::max(std::abs(outDcYL), std::abs(outDcYR)) * wetG);
            }

            auto clean = [](float& x) noexcept { if (!(x > -1e4f && x < 1e4f)) x = 0.0f; };
            for (int k = 0; k < kNumSprings; ++k) { clean(lpState[static_cast<size_t>(k)]); clean(hpState[static_cast<size_t>(k)]); clean(hpPrev[static_cast<size_t>(k)]); }
            for (int a = 0; a < kNumDisp; ++a) clean(apZ[static_cast<size_t>(a)]);
            clean(inHpState); clean(inLpState); clean(outDcYL); clean(outDcYR);

            const float prev = liveSpringEnv.load(std::memory_order_relaxed);
            liveSpringEnv.store(std::max(juce::jlimit(0.0f, 1.0f, peakWet * 1.9f), prev * 0.86f), std::memory_order_relaxed);
        }
    };
    Moog905SpringReverbUnit moog905Spring;
};

} // namespace larus
