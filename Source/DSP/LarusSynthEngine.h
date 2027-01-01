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
#include "BrattyWindEngine.h"
#include <array>
#include <atomic>
#include <memory>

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
    // Real-time-safe lock-free All-Notes-Off / Panic request (consumed on audio thread in renderBlock!)
    void requestAllNotesOff() noexcept { pendingAllNotesOff.store(true, std::memory_order_release); }

    // Real-time telemetry for Putney VCS3 (1969 EMS VCS 3) analog mA meter & red jewel Attack LED!
    float getVcs3MeterLevel() const noexcept { return vcs3MeterLevel.load(std::memory_order_relaxed); }
    float getVcs3TrapEnv()    const noexcept { return vcs3TrapEnv.load(std::memory_order_relaxed); }
    // Real-time telemetry & interactive 16x16 3-level pin matrix for Matrix II (Modern Analog Matrix Modular)!
    float getMatrixIIScopeLevel() const noexcept { return matrixIIScopeLevel.load(std::memory_order_relaxed); }
    float getMatrixIITrapLed()    const noexcept { return matrixIITrapLed.load(std::memory_order_relaxed); }
    void  cycleMatrixIIPin(int row, int col) noexcept
    {
        if (row < 0 || row >= 16 || col < 0 || col >= 16) return;
        const size_t idx = static_cast<size_t>(row * 16 + col);
        uint8_t cur = matrixIIPins[idx].load(std::memory_order_relaxed);
        // Manual p.16: 0=OFF -> 3 (gain 1.0) -> 2 (gain 0.7) -> 1 (gain 0.3) -> 0 (OFF)
        uint8_t nxt = (cur == 0u) ? 3u : static_cast<uint8_t>(cur - 1u);
        matrixIIPins[idx].store(nxt, std::memory_order_relaxed);
        matrixIIHasUserPins.store(true, std::memory_order_relaxed);
    }
    uint8_t getMatrixIIPin(int row, int col) const noexcept
    {
        if (row < 0 || row >= 16 || col < 0 || col >= 16) return 0u;
        return matrixIIPins[static_cast<size_t>(row * 16 + col)].load(std::memory_order_relaxed);
    }
    void clearMatrixIIUserPins() noexcept
    {
        for (auto& p : matrixIIPins) p.store(0u, std::memory_order_relaxed);
        matrixIIHasUserPins.store(false, std::memory_order_relaxed);
    }
    bool hasMatrixIIUserPins() const noexcept { return matrixIIHasUserPins.load(std::memory_order_relaxed); }

    // Real-time telemetry & lock-free controls for Cosmograph (Experimental u-Tonal Expressive Synth)!
    float   getCosmoPressureEnv() const noexcept { return cosmoPressureEnv.load(std::memory_order_relaxed); }
    float   getCosmoReelPhase()   const noexcept { return cosmoReelPhase.load(std::memory_order_relaxed); }
    bool    hasCosmoLoopA()       const noexcept { return cosmoLoopAHasAudio.load(std::memory_order_relaxed); }
    bool    hasCosmoLoopB()       const noexcept { return cosmoLoopBHasAudio.load(std::memory_order_relaxed); }
    int     getCosmoActivePlate() const noexcept { return cosmoActivePlate.load(std::memory_order_relaxed); }
    void    requestCosmoClearLoops() noexcept    { cosmoPendingClearLoops.store(true, std::memory_order_release); }
    void    setCosmoTouchPlate(int plate0to11, float vel01) noexcept
    {
        cosmoTouchPlateReq.store(plate0to11, std::memory_order_relaxed);
        cosmoTouchVelReq.store(juce::jlimit(0.0f, 1.0f, vel01), std::memory_order_release);
    }
    // Real-time telemetry for Viper 20 (1978 Korg MS-20) MG LED & ESP Peak LED!
    float getMs20MgLed()      const noexcept { return ms20MgLed.load(std::memory_order_relaxed); }
    float getMs20EspPeak()    const noexcept { return ms20EspPeak.load(std::memory_order_relaxed); }
    // Real-time telemetry & live transport commands for Subharmonix (2020 Moog Subharmonicon)!
    int   getSubhSeq1Step()   const noexcept { return subhSeq1Step.load(std::memory_order_relaxed); }
    int   getSubhSeq2Step()   const noexcept { return subhSeq2Step.load(std::memory_order_relaxed); }
    float getSubhTrigLed()    const noexcept { return subhTrigLed.load(std::memory_order_relaxed); }
    void  requestSubhReset()        noexcept { subhPendingReset.store(true, std::memory_order_release); }
    void  requestSubhNext()         noexcept { subhPendingNext.store(true, std::memory_order_release); }
    void  requestSubhTrigger()      noexcept { subhPendingTrig.store(true, std::memory_order_release); }
    // Real-time Dual-TFT level meters & 25-key Fatar live keybed telemetry for Mello Micro (Mellotron M4000D Micro)!
    float    getMelloMeterA()   const noexcept { return melloMeterA.load(std::memory_order_relaxed); }
    float    getMelloMeterB()   const noexcept { return melloMeterB.load(std::memory_order_relaxed); }
    uint32_t getMelloKeyMask()  const noexcept { return melloKeyMask.load(std::memory_order_relaxed); }
    // Real-time interactive 3D Pickup Coils & Electromagnetic Tuner telemetry for Chroma Plane!
    void ensureChromaPlanePrepared() { chromaPlane.prepare(); }
    void ensureJuno60Prepared()      { juno60Bbd.prepare(); }
    bool isModelResourceReady(int modelIndex) const noexcept
    {
        if (modelIndex == Model_ChromaPlane) return chromaPlane.isReady();
        if (modelIndex == Model_Aurelia106)  return juno60Bbd.isReady();
        if (modelIndex == Model_Hexa6)       return polysixBbd.isReady();
        if (modelIndex == Model_GrandM || modelIndex == Model_PutneyVCS3 || modelIndex == Model_Patchwerk2600)
            return moog905Spring.isReady();
        if (modelIndex == Model_MatrixII)    return matrixIIFx.isReady();
        if (modelIndex == Model_Cosmograph)  return cosmoFx.isReady();
        if (modelIndex == Model_OpBoxII)     return opBoxComb.isReady();
        if (modelIndex == Model_ModelV)      return chimeraVocal.isInitialized();
        return true;
    }
    int consumePendingModelPrepare() noexcept
    {
        return pendingModelPrepare.exchange(-1, std::memory_order_acq_rel);
    }
    void ensureModelResourcesPrepared(int modelIndex)
    {
        if (modelIndex == Model_ChromaPlane) chromaPlane.prepare();
        else if (modelIndex == Model_Aurelia106) juno60Bbd.prepare();
        else if (modelIndex == Model_Hexa6) polysixBbd.prepare();
        else if (modelIndex == Model_GrandM || modelIndex == Model_PutneyVCS3 || modelIndex == Model_Patchwerk2600) moog905Spring.prepare();
        else if (modelIndex == Model_MatrixII) matrixIIFx.ensurePrepared();
        else if (modelIndex == Model_Cosmograph) cosmoFx.ensurePrepared();
        else if (modelIndex == Model_OpBoxII)    opBoxComb.ensurePrepared();
        else if (modelIndex == Model_Slap)       slapStrings.ensurePrepared();
        else if (modelIndex == Model_ModelV)     chimeraVocal.ensureInitialized();
    }
    // Real-time 3D Physical Model CRT telemetry getters for Model_Slap (0 allocs, lock-free!)
    float getSlapMeshNode(int idx) const noexcept
    {
        if (idx < 0 || idx >= 32) return 0.0f;
        return slapMeshY[static_cast<size_t>(idx)].load(std::memory_order_relaxed);
    }
    float getSlapFretFlash()  const noexcept { return slapFretFlash.load(std::memory_order_relaxed); }
    float getSlapBodyEnergy() const noexcept { return slapBodyEnergy.load(std::memory_order_relaxed); }
    float getSlapActiveMidi() const noexcept { return slapActiveMidi.load(std::memory_order_relaxed); }
    int   getSlapLastArtic()  const noexcept { return slapLastArtic.load(std::memory_order_relaxed); }
    int   getSlapStringFret(int s) const noexcept
    {
        if (s < 0 || s >= 4) return -1;
        return slapStrFret[static_cast<size_t>(s)].load(std::memory_order_relaxed);
    }
    // Real-time Modern OLED telemetry getters for Model_Bratty (BR-1 Brass & Woodwind Engine - 0 allocs, lock-free!)
    float    getBrattyBreathEnv()   const noexcept { return brattyWind.getBreathEnv(); }
    float    getBrattyBellGlow()    const noexcept { return brattyWind.getBellGlow(); }
    float    getBrattyChiffFlash()  const noexcept { return brattyWind.getChiffFlash(); }
    float    getBrattyVibVal()      const noexcept { return brattyWind.getVibVal(); }
    float    getBrattyActiveMidi()  const noexcept { return brattyWind.getActiveMidi(); }
    float    getBrattyContMidi()    const noexcept { return brattyWind.getContMidi(); }
    uint32_t getBrattyValveMask()   const noexcept { return brattyWind.getValveMask(); }
    float    getBrattyHarmonicBar(int idx) const noexcept { return brattyWind.getHarmonicBar(idx); }
    float    getBrattyWaveSample(int idx)  const noexcept { return brattyWind.getWaveSample(idx); }
    float getSlapStringAmp(int s) const noexcept
    {
        if (s < 0 || s >= 4) return 0.0f;
        return slapStrAmp[static_cast<size_t>(s)].load(std::memory_order_relaxed);
    }
    void setChromaPickupA(float x01, float y01, float zProx01) noexcept
    {
        chromaPlane.pickAX.store(juce::jlimit(0.0f, 1.0f, x01), std::memory_order_relaxed);
        chromaPlane.pickAY.store(juce::jlimit(0.0f, 1.0f, y01), std::memory_order_relaxed);
        chromaPlane.pickAZ.store(juce::jlimit(0.0f, 1.0f, zProx01), std::memory_order_relaxed);
    }
    void setChromaPickupB(float x01, float y01, float zProx01) noexcept
    {
        chromaPlane.pickBX.store(juce::jlimit(0.0f, 1.0f, x01), std::memory_order_relaxed);
        chromaPlane.pickBY.store(juce::jlimit(0.0f, 1.0f, y01), std::memory_order_relaxed);
        chromaPlane.pickBZ.store(juce::jlimit(0.0f, 1.0f, zProx01), std::memory_order_relaxed);
    }
    float getChromaPickupAZ()     const noexcept { return chromaPlane.pickAZ.load(std::memory_order_relaxed); }
    float getChromaPickupBZ()     const noexcept { return chromaPlane.pickBZ.load(std::memory_order_relaxed); }
    float getChromaEnvFollower()  const noexcept { return chromaPlane.liveEnvFol.load(std::memory_order_relaxed); }
    float getChromaDetectedHz()   const noexcept { return chromaPlane.livePitchHz.load(std::memory_order_relaxed); }
    float getChromaCoilEnergy(int idx) const noexcept
    {
        if (idx < 0 || idx >= 10) return 0.0f;
        return chromaPlane.liveCoilGlow[static_cast<size_t>(idx)].load(std::memory_order_relaxed);
    }

    // Lock-free OpBox II Interactive 16-Trig Keyboard Audition & Live OLED Telemetry!
    void  setOpBoxTrigKey(int trigIdx0to15, float vel = 0.88f) noexcept { opBoxTrigVelReq.store(vel, std::memory_order_relaxed); opBoxTrigReq.store(trigIdx0to15, std::memory_order_relaxed); }
    int   getOpBoxActiveTrig() const noexcept                           { return opBoxActiveTrig.load(std::memory_order_relaxed); }
    float getOpBoxLevelEnv()   const noexcept                           { return opBoxLevelEnv.load(std::memory_order_relaxed); }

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
    void renderLeviathan8Voice(SynthVoice& v, size_t vIdx, const ParamSnapshot& s, float baseFreq, float sr,
                               const float envVal[3], const float* env0Buf, float* toFltL, float* toFltR, int activeLen) noexcept;
    void renderOpBoxIIVoice(SynthVoice& v, size_t vIdx, const ParamSnapshot& s, float baseFreq, float sharedPitchMul,
                            float sr, const float lfoRates[3], const float envVal[3],
                            float* toFltL, float* toFltR, int activeLen) noexcept;
    void renderSlapVoice(SynthVoice& v, size_t vIdx, const ParamSnapshot& s, float baseFreq, float sr,
                         float* toFltL, float* toFltR, int activeLen) noexcept;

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
    std::atomic<float> liveBreathCc  { -1.0f }; // MIDI CC #2 Breath Controller (-1 = inactive, 0..1 when received!)
    std::atomic<float> liveExprCc    { 1.0f };  // MIDI CC #11 Expression (0..1, defaults to 1.0!)
    float breathCcSmooth = -1.0f;
    float exprCcSmooth   = 1.0f;
    float modVibPhase = 0.0f;
    float p5LfoPhase = 0.0f; // Global Prophet-5 LFO (0.022 Hz .. 500 Hz, shared across all 5 voices!)
    float jp8LfoPhase = 0.0f; // Global Roland Jupiter-8 / JUPITER-08 LFO (6 waveforms + S&H + Chaos!)
    float jp8LfoHold  = 0.0f;
    uint32_t jp8LfoRng = 0x5A17D391u;
    float cs80SubPhase  = 0.0f; // Global Yamaha CS-80 Sub-Oscillator (VCO/VCF/VCA)
    float cs80RingPhase = 0.0f; // Global Yamaha CS-80 Ring Modulator carrier base phase
    float cs80PwmPhase  = 0.0f; // Global Yamaha CS-80 dedicated VCO PWM LFO
    float juno60LfoPhase = 0.0f; // Global Roland Juno-60 / 106 LFO (0.05..25 Hz)
    float obXaLfoPhase   = 0.0f; // Global Oberheim OB-Xa Master LFO (0.1..20 Hz, Sine/Sqr/S&H)
    float obXaLfoHold    = 0.0f;
    uint32_t obXaLfoRng  = 0x3C9A7F15u;
    float miniLfoPhase   = 0.0f; // Global 2022 Minimoog Model D Dedicated LFO (0.05..200 Hz, Tri/Sqr)
    float miniA440Phase  = 0.0f; // Built-in Minimoog A-440 Hz Reference Tuner Oscillator!
    float arpShPhase     = 0.0f; // ARP 2600 Internal Clock (0.2..30 Hz) for Sample & Hold!
    float arpShHold      = 0.0f;
    float arpShSlew      = 0.0f;
    uint32_t arpShRng    = 0x7A41E9B3u;
    float ms20MgPhase    = 0.0f; // 1978 Korg MS-20 Modulation Generator (Morphing Saw/Tri + CLK Pulse) & S&H!
    float ms20ShHold     = 0.0f;
    uint32_t ms20ShRng   = 0x4E81C3A7u;
    std::atomic<float> ms20MgLed   { 0.0f };
    std::atomic<float> ms20EspPeak { 0.0f };
    float tb303AccCap    = 0.0f; // 1982 Roland TB-303 mainboard C13 Accent ("Wow") Capacitor (stacks across rapid accented steps!)
    float sh101LfoPhase  = 0.0f; // 1982 Roland SH-101 Global Modulator (0.1..30 Hz: Sin/Tri/Saw/Sqr/Random/Noise + LFO ENV TRIG!)
    float sh101LfoHold   = 0.0f;
    uint32_t sh101LfoRng = 0x91D4B263u;
    float odysseyLfoPhase = 0.0f; // 1972-1978 ARP Odyssey LFO (0.1..25 Hz: Sine + Square + Trigger) & S&H + Output Lag (P16)!
    float odysseyShHold   = 0.0f;
    float odysseyShLag    = 0.0f;
    uint32_t odysseyShRng = 0x51A9F27Du;
    float dx7LfoPhase     = 0.0f; // 1983 Yamaha DX7 YM21290 Global LFO (Tri/SawDn/SawUp/Sqr/Sin/S&H + PMD/AMD + Delay!)
    float dx7LfoHold      = 0.0f;
    uint32_t dx7LfoRng    = 0x2D87C419u;
    float clavierLfoPhase = 0.0f; // 1980-1984 NED Synclavier II Vibrato & Timbre Frame Scanner LFO!
    float clavierPanPhase = 0.0f; // Synclavier II Dynamic Stereo Panning Orbit LFO!
    float polysixMgPhase  = 0.0f; // 1981 Korg Polysix KLM-367 Global Modulation Generator (MG -> VCO/VCF/VCA w/ Delay!)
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
    std::atomic<float> vcs3MeterLevel { 0.0f };
    std::atomic<float> vcs3TrapEnv    { 0.0f };
    float vcs3SpringCvMod = 0.0f;
    std::array<std::atomic<float>, ModDst_Count> liveModTelemetry {};
    int fxSilentSamples = 0;
    bool fxIsSleeping = false;
    int lastRenderedModel = -1;
    int lastPolyMode = -1;
    std::atomic<bool> pendingAllNotesOff { false };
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

    // Dedicated 1981 Korg Polysix KLM-368 3x MN3004 (512-Stage) BBD Ensemble / Chorus / BBD-Comb Phaser + NE571 Compander!
    // Service Manual p.8 (KLM-368): Delay = N / (2 * f_clk) for N=512 two-phase MN3004:
    //   - CHORUS   (mode 1): 120 kHz ~ 60 kHz clock -> 2.13 ms ~ 4.27 ms quadrature stereo BBD!
    //   - PHASE    (mode 2): 300 kHz ~ 100 kHz clock -> 0.85 ms ~ 2.56 ms regenerative 3-BBD comb + 6-stage liquid phaser!
    //   - ENSEMBLE (mode 3): 100 kHz ~ 30 kHz clock -> 2.56 ms ~ 8.53 ms 3-phase 0/120/240 14069 dual-LFO string swirl!
    // Lazy-allocated (0 bytes until Hexa 6 is used; 16 KB when active; 100% SR-invariant 44.1..192 kHz!)
    struct PolysixBbdUnit
    {
        static constexpr int kBufSize = 4096; // 16 KB -> supports up to 192 kHz without buffer wrap!
        std::vector<float> delayLine;
        int writeIdx = 0;
        float phSlow = 0.0f;
        float phFast = 0.0f;
        float bbdLpL = 0.0f;
        float bbdLpR = 0.0f;
        float bbdLp2L = 0.0f;
        float bbdLp2R = 0.0f;
        float apL[6] {};
        float apR[6] {};
        float phFbL = 0.0f;
        float phFbR = 0.0f;
        std::atomic<bool> ready { false };
        juce::SpinLock initLock;

        bool isReady() const noexcept { return ready.load(std::memory_order_acquire); }

        void prepare()
        {
            if (ready.load(std::memory_order_acquire)) return;
            const juce::SpinLock::ScopedLockType sl(initLock);
            if (ready.load(std::memory_order_relaxed)) return;
            delayLine.assign(static_cast<size_t>(kBufSize), 0.0f);
            resetInternal();
            ready.store(true, std::memory_order_release);
        }

        void reset()
        {
            if (!ready.load(std::memory_order_acquire)) return;
            resetInternal();
        }

        void resetInternal()
        {
            std::fill(delayLine.begin(), delayLine.end(), 0.0f);
            writeIdx = 0;
            bbdLpL = bbdLpR = bbdLp2L = bbdLp2R = phFbL = phFbR = 0.0f;
            for (int i = 0; i < 6; ++i) apL[i] = apR[i] = 0.0f;
        }

        void process(float* outL, float* outR, int numSamples, float sr, int mode, float speed01, float mix01)
        {
            if (mode <= 0 || mix01 <= 0.002f) return;
            if (!ready.load(std::memory_order_acquire))
                return;

            const float invSr = 1.0f / std::max(8000.0f, sr);
            const auto& trig = FastTrigLUT::get();
            const float wet = juce::jlimit(0.0f, 1.0f, mix01);
            const float spd = juce::jlimit(0.0f, 1.0f, speed01);
            const float msToSamp = sr * 0.001f;
            const float bbdAlpha = 1.0f - std::exp(-6.2831853f * 8500.0f * invSr); // KLM-368 2-pole ~8.5 kHz reconstruction LPF!

            auto softCompand = [](float x) noexcept -> float
            {
                // KLM-368 IC7/IC8 NE571 soft compander headroom guard
                x = juce::jlimit(-2.6f, 2.6f, x);
                const float x2 = x * x;
                return x * (27.0f + x2) / (27.0f + 9.0f * x2);
            };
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

            if (mode == 2) // KLM-368 PHASE: 300 kHz ~ 100 kHz (0.85..2.56 ms) Regenerative BBD Comb + 6-Stage Liquid Sweep!
            {
                const float rateHz = 0.14f + spd * spd * 3.6f;
                const float dPh = rateHz * invSr;
                const float fb = 0.42f + spd * 0.24f;
                for (int i = 0; i < numSamples; ++i)
                {
                    const float lfoL = 0.5f + 0.5f * trig.sin01(phSlow);
                    const float lfoR = 0.5f + 0.5f * trig.sin01(phSlow + 0.25f - (phSlow >= 0.75f ? 1.0f : 0.0f));
                    // 1) KLM-368 300..100 kHz ultra-short MN3004 BBD comb delay (0.85..2.56 ms!)
                    delayLine[static_cast<size_t>(writeIdx)] = softCompand(0.5f * (outL[i] + outR[i]) + 0.28f * (phFbL + phFbR) * 0.5f);
                    const float bCombL = readTap((0.88f + lfoL * 1.64f) * msToSamp);
                    const float bCombR = readTap((0.88f + lfoR * 1.64f) * msToSamp);

                    // 2) Liquid 6-Stage Phase Sweep blended with MN3004 Comb!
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
                    const float phOutL = xL * 0.65f + bCombL * 0.35f;
                    const float phOutR = xR * 0.65f + bCombR * 0.35f;
                    outL[i] = outL[i] * (1.0f - 0.36f * wet) + phOutL * (0.58f * wet);
                    outR[i] = outR[i] * (1.0f - 0.36f * wet) + phOutR * (0.58f * wet);

                    writeIdx = (writeIdx + 1) & (kBufSize - 1);
                    phSlow += dPh; if (phSlow >= 1.0f) phSlow -= 1.0f;
                }
                return;
            }

            // KLM-368 3x MN3004 BBD Engine:
            //   Mode 1 = CHORUS   (120..60 kHz -> 2.13..4.27 ms quadrature stereo!)
            //   Mode 3 = ENSEMBLE (100..30 kHz -> 2.56..8.53 ms 3-phase 0/120/240 14069 Dual-LFO string swirl!)
            const bool isEnsemble = (mode >= 3);
            const float slowHz = isEnsemble ? (0.48f + spd * 0.68f) : (0.22f + spd * 2.4f);
            const float fastHz = 5.55f + spd * 1.20f;
            const float dSlow = slowHz * invSr;
            const float dFast = fastHz * invSr;
            const float baseMs      = isEnsemble ? 5.55f : 3.20f;
            const float slowDepthMs = isEnsemble ? (2.15f + spd * 0.35f) : (0.68f + spd * 0.38f);
            const float fastDepthMs = isEnsemble ? (0.44f + spd * 0.24f) : 0.0f;

            for (int i = 0; i < numSamples; ++i)
            {
                const float dryL = outL[i];
                const float dryR = outR[i];
                delayLine[static_cast<size_t>(writeIdx)] = softCompand(0.5f * (dryL + dryR) * 1.12f);

                float wetL = 0.0f, wetR = 0.0f;
                if (isEnsemble)
                {
                    // Exact 3-Phase 0° / 120° / 240° 14069 Dual-LFO MN3004 BBD Taps (KLM-368 p.8!)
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

                    wetL = t0 * 0.68f + t1 * 0.34f + t2 * 0.08f;
                    wetR = t2 * 0.68f + t1 * 0.34f + t0 * 0.08f;
                }
                else
                {
                    // KLM-368 CHORUS (120..60 kHz -> 2.13..4.27 ms quadrature 0° / 90° L/R taps!)
                    const float pR = phSlow + 0.25f; const float sR = (pR >= 1.0f) ? (pR - 1.0f) : pR;
                    wetL = readTap((baseMs + trig.sin01(phSlow) * slowDepthMs) * msToSamp);
                    wetR = readTap((baseMs + trig.sin01(sR)     * slowDepthMs) * msToSamp);
                }

                // Authentic KLM-368 2-Pole Analog Reconstruction LPF (~8.5 kHz, SR-invariant!)
                bbdLpL  += bbdAlpha * (wetL   - bbdLpL);
                bbdLp2L += bbdAlpha * (bbdLpL - bbdLp2L);
                bbdLpR  += bbdAlpha * (wetR   - bbdLpR);
                bbdLp2R += bbdAlpha * (bbdLpR - bbdLp2R);

                outL[i] = dryL * (1.0f - 0.35f * wet) + bbdLp2L * (0.68f * wet);
                outR[i] = dryR * (1.0f - 0.35f * wet) + bbdLp2R * (0.68f * wet);

                writeIdx = (writeIdx + 1) & (kBufSize - 1);
                phSlow += dSlow; if (phSlow >= 1.0f) phSlow -= 1.0f;
                phFast += dFast; if (phFast >= 1.0f) phFast -= 1.0f;
            }
        }
    };
    PolysixBbdUnit polysixBbd;

    // Dedicated 1982 Roland JUNO-60 Panasonic MN3009 256-Stage Dual-Phase Stereo BBD Chorus (OFF / I / II / I+II!)
    // Lazy single-buffer 2048-sample BBD line (0 bytes until Aurelia 106 is used; 8 KB when active; supports up to 192 kHz),
    // pre/de-emphasis, 2-pole anti-alias/recon LPFs, antiphase Triangle LFOs (I: 0.513 Hz, II: 0.863 Hz, I+II: 9.75 Hz Rotary!).
    struct Juno60BbdChorus
    {
        static constexpr int kBufSize = 2048;
        static constexpr int kMask    = kBufSize - 1;
        std::vector<float> line;
        int   writeIdx = 0;
        float lfoPh    = 0.0f;
        float preLpL = 0.0f;
        float aa1L = 0.0f, aa2L = 0.0f;
        float rc1L = 0.0f, rc2L = 0.0f, rc1R = 0.0f, rc2R = 0.0f;
        float deLpL = 0.0f, deLpR = 0.0f;
        float wetSmooth = 0.0f;
        std::atomic<bool> ready { false };
        juce::SpinLock initLock;

        bool isReady() const noexcept { return ready.load(std::memory_order_acquire); }

        void prepare()
        {
            if (ready.load(std::memory_order_acquire)) return;
            const juce::SpinLock::ScopedLockType sl(initLock);
            if (ready.load(std::memory_order_relaxed)) return;
            line.assign(static_cast<size_t>(kBufSize), 0.0f);
            resetInternal();
            ready.store(true, std::memory_order_release);
        }

        void reset() noexcept
        {
            if (!ready.load(std::memory_order_acquire)) return;
            resetInternal();
        }

        void resetInternal() noexcept
        {
            if (!line.empty()) std::fill(line.begin(), line.end(), 0.0f);
            writeIdx = 0; lfoPh = 0.0f;
            preLpL = aa1L = aa2L = 0.0f;
            rc1L = rc2L = rc1R = rc2R = deLpL = deLpR = 0.0f;
            wetSmooth = 0.0f;
        }

        void process(float* outL, float* outR, int numSamples, float sr, int mode, float condition) noexcept
        {
            if (!ready.load(std::memory_order_acquire)) return;
            const int m = juce::jlimit(0, 3, mode);
            const float tgtWet = (m == 0) ? 0.0f : ((m == 1) ? 0.54f : ((m == 2) ? 0.66f : 0.60f));
            if (m == 0 && wetSmooth < 1e-5f) return;

            // Exact MN3009 256-stage BBD clock & Triangle LFO parameters (Roland Juno-60 Service Notes!)
            const float lfoHz   = (m == 1) ? 0.513f : ((m == 2) ? 0.863f : 9.75f);
            const float minMs   = (m == 1) ? 1.66f  : ((m == 2) ? 1.55f  : 3.10f);
            const float maxMs   = (m == 1) ? 5.35f  : ((m == 2) ? 5.55f  : 3.65f);
            const float midMs   = 0.5f * (minMs + maxMs);
            const float depMs   = 0.5f * (maxMs - minMs);
            const float invSr   = 1.0f / std::max(8000.0f, sr);
            const float dPh     = lfoHz * invSr;
            const float msToSmp = sr * 0.001f;

            // Authentic BBD pre-emphasis (~2.1 kHz shelf), 2-pole anti-alias/recon (~9.8 kHz - condition rolloff) & de-emphasis!
            const float emAlpha = 1.0f - std::exp(-6.2831853f * 2100.0f * invSr);
            const float bbdCut  = juce::jlimit(5200.0f, 11200.0f, 10200.0f - condition * 2600.0f);
            const float aaAlpha = 1.0f - std::exp(-6.2831853f * std::min(bbdCut, 0.42f * sr) * invSr);
            const float smAlpha = 1.0f - std::exp(-1.0f / std::max(1.0f, 0.008f * sr));
            const float* bufPtr = line.data();
            auto fastTanh = [](float x) noexcept -> float
            {
                x = juce::jlimit(-2.95f, 2.95f, x);
                const float x2 = x * x;
                return x * (27.0f + x2) / (27.0f + 9.0f * x2);
            };
            auto readHermite = [&](float dSmp) noexcept -> float
            {
                const float clamped = juce::jlimit(1.5f, static_cast<float>(kBufSize - 4), dSmp);
                const int   iD = static_cast<int>(clamped);
                const float f  = clamped - static_cast<float>(iD);
                const float y0 = bufPtr[(writeIdx - iD + 1) & kMask];
                const float y1 = bufPtr[(writeIdx - iD    ) & kMask];
                const float y2 = bufPtr[(writeIdx - iD - 1) & kMask];
                const float y3 = bufPtr[(writeIdx - iD - 2) & kMask];
                const float c0 = y1;
                const float c1 = 0.5f * (y2 - y0);
                const float c2 = y0 - 2.5f * y1 + 2.0f * y2 - 0.5f * y3;
                const float c3 = 0.5f * (y3 - y0) + 1.5f * (y1 - y2);
                return ((c3 * f + c2) * f + c1) * f + c0;
            };

            for (int i = 0; i < numSamples; ++i)
            {
                wetSmooth += smAlpha * (tgtWet - wetSmooth);
                const float inL = outL[i], inR = outR[i];
                const float monoIn = 0.5f * (inL + inR); // Juno-60 feeds summed mono bus into twin antiphase MN3009 BBDs!

                // Pre-emphasis (+3.2 dB HF shelf) + 2-pole anti-aliasing filter + warm MN3009 bucket saturation
                preLpL += emAlpha * (monoIn - preLpL);
                const float emph = monoIn + (monoIn - preLpL) * 0.42f;
                aa1L += aaAlpha * (emph - aa1L);
                aa2L += aaAlpha * (aa1L - aa2L);
                const float bbdIn = fastTanh(aa2L * 1.12f) * 0.92f;

                writeIdx = (writeIdx + 1) & kMask;
                line[static_cast<size_t>(writeIdx)] = bbdIn;

                // Exact antiphase Triangle LFO (Ch L goes up while Ch R goes down -> iconic wide Juno stereo!)
                lfoPh += dPh; if (lfoPh >= 1.0f) lfoPh -= 1.0f;
                const float tri = (lfoPh < 0.25f) ? (4.0f * lfoPh) : ((lfoPh < 0.75f) ? (2.0f - 4.0f * lfoPh) : (4.0f * lfoPh - 4.0f));
                const float dL = (midMs + tri * depMs) * msToSmp;
                const float dR = (midMs - tri * depMs) * msToSmp;

                const float tapL = readHermite(dL);
                const float tapR = readHermite(dR);

                // 2-pole BBD reconstruction LPF + matching de-emphasis shelf
                rc1L += aaAlpha * (tapL - rc1L); rc2L += aaAlpha * (rc1L - rc2L);
                rc1R += aaAlpha * (tapR - rc1R); rc2R += aaAlpha * (rc1R - rc2R);
                deLpL += emAlpha * (rc2L - deLpL);
                deLpR += emAlpha * (rc2R - deLpR);
                const float wetL = rc2L - (rc2L - deLpL) * 0.30f;
                const float wetR = rc2R - (rc2R - deLpR) * 0.30f;

                // Classic Roland Juno-60 Stereo Sum (Dry + Antiphase BBD Wet!)
                const float dryG = 1.0f - wetSmooth * 0.26f;
                outL[i] = inL * dryG + wetL * wetSmooth;
                outR[i] = inR * dryG + wetR * wetSmooth;
            }
        }
    };
    Juno60BbdChorus juno60Bbd;

    // Dedicated 1973 Moog 914 Fixed Filter Bank (Schematic Fig. 20, 993-041820:
    //   14 Parallel Passive LC Sections — 12dB/oct LO PASS <125Hz + 12 Coupled-LC Bandpass 125Hz..5.6kHz + 12dB/oct HI PASS >5.6kHz
    //   -> Discrete 2N3391A/2N2925 Output Summing Amplifier!)
    // Zero-alloc, 100% sample-rate invariant (44.1..192 kHz), runs on master modular bus just like the single hardware 914 module!
    struct Moog914FixedFilterBank
    {
        float ic1L[12] {}, ic2L[12] {};
        float ic1R[12] {}, ic2R[12] {};
        float lp1L = 0.0f, lp2L = 0.0f, lp1R = 0.0f, lp2R = 0.0f; // 2-Pole 12dB/oct LC LO PASS (L1/L2 5H)
        float hp1L = 0.0f, hp2L = 0.0f, hp1R = 0.0f, hp2R = 0.0f; // 2-Pole 12dB/oct LC HI PASS (L27/L28 150mH)

        void reset() noexcept
        {
            for (int b = 0; b < 12; ++b) ic1L[b] = ic2L[b] = ic1R[b] = ic2R[b] = 0.0f;
            lp1L = lp2L = lp1R = lp2R = 0.0f;
            hp1L = hp2L = hp1R = hp2R = 0.0f;
        }

        void process(float* outL, float* outR, int numSamples, float sr, int profileIdx, float mix01, float tilt01) noexcept
        {
            const float wet = juce::jlimit(0.0f, 1.0f, mix01);
            if (profileIdx <= 0 || wet < 0.004f || numSamples <= 0) return;

            std::array<float, 12> gains {};
            getMoog914BandGains(profileIdx, tilt01, gains);

            const float invSr = 1.0f / std::max(8000.0f, sr);
            constexpr float kDamp = 0.28f; // Authentic 1973 Moog 914 dual-inductor coupled LC resonator Q ≈ 3.6!
            float a1[12], a2[12], a3[12];
            for (int b = 0; b < 12; ++b)
            {
                const float fc = std::min(kMoog914BandHz[b], 0.42f * sr);
                const float g = std::tan(3.14159265f * fc * invSr);
                a1[b] = 1.0f / (1.0f + g * (g + kDamp));
                a2[b] = g * a1[b];
                a3[b] = g * a2[b];
            }
            // 2-Pole 12dB/oct LC LO PASS (<125 Hz) & HI PASS (>5.6 kHz) ZDF SVFs (100% SR-invariant!)
            constexpr float kShelfK = 1.41421356f;
            const float gLp = std::tan(3.14159265f * std::min(110.0f, 0.42f * sr) * invSr);
            const float lpA1 = 1.0f / (1.0f + gLp * (gLp + kShelfK));
            const float lpA2 = gLp * lpA1, lpA3 = gLp * lpA2;

            const float gHp = std::tan(3.14159265f * std::min(5900.0f, 0.42f * sr) * invSr);
            const float hpA1 = 1.0f / (1.0f + gHp * (gHp + kShelfK));
            const float hpA2 = gHp * hpA1, hpA3 = gHp * hpA2;

            const float lowShelfG  = gains[0] * 0.42f;
            const float highShelfG = gains[11] * 0.38f;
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

                // 2-Pole 12dB/oct LO PASS (<125 Hz)
                const float lv3L = xL - lp2L; const float lv1L = lpA1 * lp1L + lpA2 * lv3L; const float lv2L = lp2L + lpA2 * lp1L + lpA3 * lv3L;
                lp1L = 2.0f * lv1L - lp1L; lp2L = 2.0f * lv2L - lp2L;
                const float lv3R = xR - lp2R; const float lv1R = lpA1 * lp1R + lpA2 * lv3R; const float lv2R = lp2R + lpA2 * lp1R + lpA3 * lv3R;
                lp1R = 2.0f * lv1R - lp1R; lp2R = 2.0f * lv2R - lp2R;

                // 2-Pole 12dB/oct HI PASS (>5.6 kHz)
                const float hv3L = xL - hp2L; const float hv1L = hpA1 * hp1L + hpA2 * hv3L; const float hv2L = hp2L + hpA2 * hp1L + hpA3 * hv3L;
                hp1L = 2.0f * hv1L - hp1L; hp2L = 2.0f * hv2L - hp2L;
                const float hiOutL = xL - kShelfK * hv1L - hv2L;

                const float hv3R = xR - hp2R; const float hv1R = hpA1 * hp1R + hpA2 * hv3R; const float hv2R = hp2R + hpA2 * hp1R + hpA3 * hv3R;
                hp1R = 2.0f * hv1R - hp1R; hp2R = 2.0f * hv2R - hp2R;
                const float hiOutR = xR - kShelfK * hv1R - hv2R;

                const float wL = (sumL * 0.50f) + lv2L * lowShelfG + hiOutL * highShelfG;
                const float wR = (sumR * 0.50f) + lv2R * lowShelfG + hiOutR * highShelfG;

                // Discrete 2N3391A/2N2925 914 Output Amplifier soft headroom guard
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
            if (!(lp2L > -1e4f && lp2L < 1e4f)) lp1L = lp2L = 0.0f;
            if (!(lp2R > -1e4f && lp2R < 1e4f)) lp1R = lp2R = 0.0f;
            if (!(hp2L > -1e4f && hp2L < 1e4f)) hp1L = hp2L = 0.0f;
            if (!(hp2R > -1e4f && hp2R < 1e4f)) hp1R = hp2R = 0.0f;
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

        std::array<std::vector<float>, kNumSprings> line;
        std::array<int, kNumSprings> wIdx {};
        std::array<float, kNumSprings> lpState {};
        std::array<float, kNumSprings> hpState {};
        std::array<float, kNumSprings> hpPrev {};
        std::array<float, kNumDisp> apZ {};
        float inHpState = 0.0f, inHpPrev = 0.0f, inLpState = 0.0f;
        float outDcXL = 0.0f, outDcYL = 0.0f, outDcXR = 0.0f, outDcYR = 0.0f;
        float flutterPhase = 0.0f;
        std::atomic<float> liveSpringEnv { 0.0f };
        std::atomic<bool> ready { false };
        juce::SpinLock initLock;

        bool isReady() const noexcept { return ready.load(std::memory_order_acquire); }

        void prepare()
        {
            if (ready.load(std::memory_order_acquire)) return;
            const juce::SpinLock::ScopedLockType sl(initLock);
            if (ready.load(std::memory_order_relaxed)) return;
            for (auto& l : line)
                l.assign(static_cast<size_t>(kMaxSpringBuf), 0.0f);
            resetInternal();
            ready.store(true, std::memory_order_release);
        }

        void reset() noexcept
        {
            if (!ready.load(std::memory_order_acquire)) return;
            resetInternal();
        }

        void resetInternal() noexcept
        {
            for (auto& l : line) if (!l.empty()) std::fill(l.begin(), l.end(), 0.0f);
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

        void process(float* outL, float* outR, int numSamples, float sr, float mix01,
                     bool darkPreFilter = false, bool fullWetAtMax = false) noexcept
        {
            const float mix = juce::jlimit(0.0f, 1.0f, mix01);
            if (mix < 0.002f || numSamples <= 0 || !ready.load(std::memory_order_acquire))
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

            const float dryG = fullWetAtMax ? std::cos(mix * 1.5707963f) : (1.0f - 0.30f * mix);
            const float wetG = fullWetAtMax ? (std::sin(mix * 1.5707963f) * 2.15f) : (mix * 2.25f);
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

    // =========================================================================
    // KOMA ELEKTRONIK x PASSEPARTOUT DUO CHROMAPLANE MASTER ELECTROMAGNETIC UNIT
    // =========================================================================
    // Zero-alloc real-time physics model (Official Chromaplane User Manual PR1-0):
    //   1) 10-Coil Continuous Electromagnetic Surface Field (4-3-3 staggered, inverse-cube dipole coupling to Pickup A & B!)
    //   2) Aluminum Faceplate Eddy-Current LPF (~2.15 kHz) + Inductive Pickup Coil HPF (~270 Hz) -> Exact Manual p.23 waveforms!
    //   3) +25 dB Analog Preamp/Mixer + 250ms Envelope Follower (0..6V CV!)
    //   4) EXT. Field Patching (Delay Feedback, Filter Feedback, or GSM/TDMA Cell-Phone RFI Glitch Beat!)
    //   5) 2x-OS ZDF 4-Pole (-24 dB/oct) Analog Resonant LPF (Default Preamp Audio-Rate Self-Mod, Auto-Wah, Self-Osc >80%!)
    //   6) Authentic Lo-Fi PT2399 Voltage-Controlled Delay (40..400ms, 0..133% Feedback, ENV->Time Sighing Delays & Bucket Grit!)
    struct ChromaPlaneMasterUnit
    {
        static constexpr int kMaxDelayBuf = 131072; // 512 KB — supports 400ms even at 192 kHz (76,800 samples) cleanly!
        static constexpr int kMask = kMaxDelayBuf - 1;

        std::vector<float> ptBuf; // Lazy-allocated: 0 bytes until Chroma Plane is active!
        int   ptWrite = 0;
        float ptTimeSmooth = 0.20f;
        float ptLpIn = 0.0f, ptLpOut = 0.0f, ptHpFb = 0.0f, ptHpPrev = 0.0f;
        float ptClockPhase = 0.0f, ptHeldSample = 0.0f;

        // 10 continuous electromagnetic surface oscillators + electromagnetic transfer filters
        std::array<float, 10> oscPhase {};
        float surfAluLpA = 0.0f, surfCoilHpA = 0.0f, surfCoilPrevA = 0.0f;
        float surfAluLpB = 0.0f, surfCoilHpB = 0.0f, surfCoilPrevB = 0.0f;
        float extFieldSig = 0.0f;
        float pendulumPh = 0.0f;
        float rfiPh1 = 0.0f, rfiPh2 = 0.0f;
        float extGateEnv = 0.0f; // MIDI-voice activity gate for EXT. field coupling (no endless RFI buzz after key release!)
        uint32_t rng = 0xC403A10u;

        // +25dB Preamp, 250ms Envelope Follower, 2x-OS ZDF 4-Pole VCF
        float envFol = 0.0f;
        float prevPreIn = 0.0f;
        float prevOsX = 0.0f;
        float fS0 = 0.0f, fS1 = 0.0f, fS2 = 0.0f, fS3 = 0.0f;
        float fC20 = 0.0f;
        float cutSmooth = 3400.0f, resSmooth = 0.18f;
        float lastFltOut = 0.0f, lastDlyOut = 0.0f;
        float dcXL = 0.0f, dcYL = 0.0f, dcXR = 0.0f, dcYR = 0.0f;

        // Lock-free UI <-> Audio Pickup Coordinates & Live Electromagnetic Tuner Telemetry
        std::atomic<float> pickAX { 0.28f }, pickAY { 0.56f }, pickAZ { 0.0f };
        std::atomic<float> pickBX { 0.66f }, pickBY { 0.38f }, pickBZ { 0.0f };
        std::atomic<float> liveEnvFol  { 0.0f };
        std::atomic<float> livePitchHz { 0.0f };
        std::array<std::atomic<float>, 10> liveCoilGlow {};
        std::atomic<bool> ready { false };
        juce::SpinLock initLock;

        bool isReady() const noexcept { return ready.load(std::memory_order_acquire); }

        void prepare()
        {
            if (ready.load(std::memory_order_acquire)) return;
            const juce::SpinLock::ScopedLockType sl(initLock);
            if (ready.load(std::memory_order_relaxed)) return;
            ptBuf.assign(static_cast<size_t>(kMaxDelayBuf), 0.0f);
            resetInternal();
            ready.store(true, std::memory_order_release);
        }

        void reset() noexcept
        {
            if (!ready.load(std::memory_order_acquire)) return;
            resetInternal();
        }

        void resetInternal() noexcept
        {
            if (!ptBuf.empty()) std::fill(ptBuf.begin(), ptBuf.end(), 0.0f);
            ptWrite = 0; ptTimeSmooth = 0.20f;
            ptLpIn = ptLpOut = ptHpFb = ptHpPrev = ptClockPhase = ptHeldSample = 0.0f;
            surfAluLpA = surfCoilHpA = surfCoilPrevA = 0.0f;
            surfAluLpB = surfCoilHpB = surfCoilPrevB = 0.0f;
            extFieldSig = 0.0f;
            envFol = prevPreIn = prevOsX = fS0 = fS1 = fS2 = fS3 = fC20 = lastFltOut = lastDlyOut = 0.0f;
            dcXL = dcYL = dcXR = dcYR = 0.0f;
            liveEnvFol.store(0.0f, std::memory_order_relaxed);
            livePitchHz.store(0.0f, std::memory_order_relaxed);
            for (auto& g : liveCoilGlow) g.store(0.0f, std::memory_order_relaxed);
        }

        bool isSurfaceActive() const noexcept
        {
            return pickAZ.load(std::memory_order_relaxed) > 0.005f
                || pickBZ.load(std::memory_order_relaxed) > 0.005f;
        }

        void process(float* outL, float* outR, int numSamples, float sr,
                     int tuningBank, int row1Oct, int row2Oct, int row3Oct,
                     float preampGain01, float polarityTilt, float drift01,
                     int envRouteMode, int extPatchMode, bool pendulumOn,
                     float fltCutoffHz, float fltRes01, float fltCvAmt01,
                     float dlyTimeParam, float dlyFbParam, float dlyMix01,
                     float activeMidiHz) noexcept
        {
            if (numSamples <= 0) return;
            const bool hasPtBuf = ready.load(std::memory_order_acquire);

            const float safeSr = std::max(8000.0f, sr);
            const float invSr  = 1.0f / safeSr;
            const float inv2SrPi = 3.14159265f / (2.0f * safeSr);

            auto fastTanh = [](float x) noexcept -> float
            {
                if (!(x > -1e4f && x < 1e4f)) return 0.0f;
                x = juce::jlimit(-2.95f, 2.95f, x);
                const float x2 = x * x;
                return x * (27.0f + x2) / (27.0f + 9.0f * x2);
            };
            auto polyBlep = [](float t, float dt) noexcept -> float
            {
                if (t < dt) { const float x = t / dt; return x + x - x * x - 1.0f; }
                if (t > 1.0f - dt) { const float x = (t - 1.0f) / dt; return x * x + x + x + 1.0f; }
                return 0.0f;
            };

            // 10 Tuned Electromagnetic Field Frequencies (Official Manual Tunings + Row 1/2/3 -1 Oct Slide Switches!)
            std::array<float, 10> coilHz {};
            getChromaPlaneTuningHz(tuningBank, coilHz);
            const float rowMul[3] = { (row1Oct < 0) ? 0.5f : 1.0f, (row2Oct < 0) ? 0.5f : 1.0f, (row3Oct < 0) ? 0.5f : 1.0f };
            float coilDt[10];
            for (int c = 0; c < 10; ++c)
            {
                const float driftR = 1.0f + drift01 * 0.0045f * std::sin(static_cast<float>(c) * 1.93f + pendulumPh * 0.7f);
                const float hz = juce::jlimit(8.0f, 0.42f * safeSr, coilHz[static_cast<size_t>(c)] * rowMul[kChromaCoilRow[c]] * driftR);
                coilHz[static_cast<size_t>(c)] = hz;
                coilDt[c] = hz * invSr;
            }

            // Live 3D Pickup A & Pickup B Coordinates (with optional Pendulum Music autonomous arc!)
            float ax = pickAX.load(std::memory_order_relaxed);
            float ay = pickAY.load(std::memory_order_relaxed);
            float az = pickAZ.load(std::memory_order_relaxed);
            float bx = pickBX.load(std::memory_order_relaxed);
            float by = pickBY.load(std::memory_order_relaxed);
            float bz = pickBZ.load(std::memory_order_relaxed);
            const bool surfOn = (az > 0.005f || bz > 0.005f);

            if (pendulumOn && surfOn)
            {
                pendulumPh += static_cast<float>(numSamples) * invSr * 0.55f;
                if (pendulumPh >= 6.2831853f) pendulumPh -= 6.2831853f;
                ax = juce::jlimit(0.08f, 0.92f, ax + 0.16f * std::sin(pendulumPh * 1.0f));
                ay = juce::jlimit(0.14f, 0.86f, ay + 0.12f * std::cos(pendulumPh * 1.37f));
                bx = juce::jlimit(0.08f, 0.92f, bx - 0.15f * std::sin(pendulumPh * 0.83f + 0.9f));
                by = juce::jlimit(0.14f, 0.86f, by + 0.11f * std::cos(pendulumPh * 1.19f + 0.4f));
            }

            // Inverse-cube magnetic dipole coupling weights for all 10 coils -> Pickup A & Pickup B!
            float wA[10] {}, wB[10] {};
            float maxCoilW = 0.0f; int domCoil = -1;
            const float polB = (polarityTilt > 0.5f) ? -1.0f : 1.0f; // Manual p.22: inverted suction-cup polarity -> phase cancellation!
            if (surfOn)
            {
                for (int c = 0; c < 10; ++c)
                {
                    const float dxA = ax - kChromaCoilX[c], dyA = ay - kChromaCoilY[c];
                    const float dxB = bx - kChromaCoilX[c], dyB = by - kChromaCoilY[c];
                    const float d2A = dxA * dxA + dyA * dyA;
                    const float d2B = dxB * dxB + dyB * dyB;
                    // Z proximity height: z=1.0 -> close to plate (height ~0.075), z=0.05 -> hovering high (height ~0.35)!
                    const float hA = 0.072f + (1.0f - az) * 0.28f;
                    const float hB = 0.072f + (1.0f - bz) * 0.28f;
                    const float cA = (az > 0.005f) ? (az * (hA * hA * hA) / std::pow(d2A + hA * hA, 1.5f) * 1.35f) : 0.0f;
                    const float cB = (bz > 0.005f) ? (bz * (hB * hB * hB) / std::pow(d2B + hB * hB, 1.5f) * 1.35f) : 0.0f;
                    // Parallel pickup tilt creates dipole null right over the coil center ("double notes" from Manual p.22!)
                    const float nullA = (polarityTilt > 0.25f) ? juce::jlimit(0.18f, 1.0f, 1.0f - polarityTilt * 0.85f * std::exp(-d2A * 320.0f)) : 1.0f;
                    const float nullB = (polarityTilt > 0.25f) ? juce::jlimit(0.18f, 1.0f, 1.0f - polarityTilt * 0.85f * std::exp(-d2B * 320.0f)) : 1.0f;
                    wA[c] = cA * nullA;
                    wB[c] = cB * nullB * polB;
                    const float tot = std::abs(wA[c]) + std::abs(wB[c]);
                    if (tot > maxCoilW) { maxCoilW = tot; domCoil = c; }
                    liveCoilGlow[static_cast<size_t>(c)].store(juce::jlimit(0.0f, 1.0f, tot), std::memory_order_relaxed);
                }
            }
            else
            {
                for (int c = 0; c < 10; ++c)
                {
                    float g = liveCoilGlow[static_cast<size_t>(c)].load(std::memory_order_relaxed) * 0.82f;
                    if (activeMidiHz > 20.0f)
                    {
                        const float ratio = std::abs(std::log2(activeMidiHz / std::max(10.0f, coilHz[static_cast<size_t>(c)])));
                        if (ratio < 0.22f) g = std::max(g, 1.0f - ratio * 4.0f);
                    }
                    liveCoilGlow[static_cast<size_t>(c)].store(g, std::memory_order_relaxed);
                }
            }

            // Electromagnetic aluminum eddy-current LPF (~2150 Hz) & inductive pickup HPF (~270 Hz)
            const float aluLpA   = 1.0f - std::exp(-6.2831853f * 2150.0f * invSr);
            const float coilHpA  = std::exp(-6.2831853f * 270.0f * invSr);
            // Official 250ms Envelope Follower time constant (Manual p.18!)
            const float envAlpha = 1.0f - std::exp(-1.0f / std::max(1.0f, 0.250f * safeSr));
            const float preGain  = 0.65f + juce::jlimit(0.0f, 1.0f, preampGain01) * 2.85f; // +25 dB analog preamp headroom!
            const float preComp  = 1.0f / (1.0f + juce::jlimit(0.0f, 1.0f, preampGain01) * 0.55f);

            const float maxCutHz = std::min(18800.0f, 0.41f * safeSr);
            const float cutTgt   = juce::jlimit(22.0f, maxCutHz, fltCutoffHz);
            const float resTgt   = juce::jlimit(0.0f, 0.96f, fltRes01);
            const float dCut     = (cutTgt - cutSmooth) / static_cast<float>(numSamples);
            const float dRes     = (resTgt - resSmooth) / static_cast<float>(numSamples);
            const float c20A     = 1.0f - std::exp(-6.2831853f * 36.0f * invSr);

            // Official PT2399 Lo-Fi Delay (40ms .. 400ms, progressive feedback up to 133% self-oscillation!)
            const float timeNorm = juce::jlimit(0.0f, 1.0f, (dlyTimeParam - 0.05f) / 1.15f);
            const float baseDlySec = 0.040f + timeNorm * 0.360f; // Exact 40ms..400ms hardware range!
            const float fbNorm   = juce::jlimit(0.0f, 1.0f, dlyFbParam / 0.82f);
            const float ptFb     = fbNorm * (0.64f + 0.69f * fbNorm); // Musical mid-range, up to 133% runaway oscillation!
            const float ptMix    = hasPtBuf ? juce::jlimit(0.0f, 1.0f, dlyMix01) : 0.0f;
            const float ptInLpA  = 1.0f - std::exp(-6.2831853f * (5200.0f - timeNorm * 2300.0f) * invSr);
            const float ptOutLpA = 1.0f - std::exp(-6.2831853f * (4200.0f - timeNorm * 1900.0f) * invSr);
            const float ptHpA    = std::exp(-6.2831853f * 85.0f * invSr);
            const float ptTimeSmA = 1.0f - std::exp(-1.0f / std::max(1.0f, 0.018f * safeSr));
            const float dcA      = std::exp(-6.2831853f * 18.0f * invSr);
            const float dRfi1    = 217.0f * invSr; // Classic GSM TDMA 217 Hz cell-phone RFI buzz (Manual p.42!)
            const float dRfi2    = 6.4f * invSr;   // Packet burst cadence
            const float extGateAtk = 1.0f - std::exp(-1.0f / std::max(1.0f, 0.005f * safeSr));
            const float extGateRel = 1.0f - std::exp(-1.0f / std::max(1.0f, 0.180f * safeSr));

            const float cvAmt = juce::jlimit(0.0f, 1.0f, fltCvAmt01);

            for (int i = 0; i < numSamples; ++i)
            {
                cutSmooth += dCut;
                resSmooth += dRes;

                rng = rng * 1664525u + 1013904223u;
                const float wNoise = (static_cast<float>(rng >> 8) * (1.0f / 8388608.0f)) - 1.0f;

                // Optional EXT. Bottom-Left Field Source (Delay FB, Filter FB, or Cell-Phone RFI!)
                float extSig = 0.0f;
                if (extPatchMode == 1)      extSig = lastDlyOut * 0.92f;
                else if (extPatchMode == 2) extSig = lastFltOut * 0.88f;
                else if (extPatchMode == 3)
                {
                    rfiPh1 += dRfi1; if (rfiPh1 >= 1.0f) rfiPh1 -= 1.0f;
                    rfiPh2 += dRfi2; if (rfiPh2 >= 1.0f) rfiPh2 -= 1.0f;
                    const float burst = (rfiPh2 < 0.14f || (rfiPh2 > 0.22f && rfiPh2 < 0.30f)) ? 1.0f : 0.08f;
                    const float pulse = (rfiPh1 < 0.12f ? 1.0f : -0.15f);
                    extSig = (pulse * 0.72f + wNoise * 0.28f) * burst * 0.55f;
                }

                // 1. Live 10-Oscillator Surface Field Pickup A + B (when pickups are hovering over the aluminum plate!)
                float surfL = 0.0f, surfR = 0.0f;
                if (surfOn)
                {
                    float rawA = 0.0f, rawB = 0.0f;
                    for (int c = 0; c < 10; ++c)
                    {
                        float ph = oscPhase[static_cast<size_t>(c)] + coilDt[c];
                        if (ph >= 1.0f) ph -= 1.0f;
                        oscPhase[static_cast<size_t>(c)] = ph;

                        float s = (c == 0 && extPatchMode > 0)
                            ? extSig
                            : ((ph < 0.5f ? 1.0f : -1.0f) + polyBlep(ph, coilDt[c]) - polyBlep(ph >= 0.5f ? ph - 0.5f : ph + 0.5f, coilDt[c]));
                        rawA += s * wA[c];
                        rawB += s * wB[c];
                    }
                    // Apply Exact Aluminum Eddy-Current LPF + Inductive Pickup Coil HPF (Manual p.23!)
                    surfAluLpA += aluLpA * (rawA - surfAluLpA);
                    surfCoilHpA = coilHpA * (surfCoilHpA + surfAluLpA - surfCoilPrevA); surfCoilPrevA = surfAluLpA;
                    surfAluLpB += aluLpA * (rawB - surfAluLpB);
                    surfCoilHpB = coilHpA * (surfCoilHpB + surfAluLpB - surfCoilPrevB); surfCoilPrevB = surfAluLpB;
                    surfL = surfCoilHpA * 0.62f + surfCoilHpB * 0.38f;
                    surfR = surfCoilHpA * 0.38f + surfCoilHpB * 0.62f;
                }
                else if (extPatchMode > 0)
                {
                    // When playing MIDI with EXT. Feedback / Cell RFI enabled, softly couple EXT. field into the preamp,
                    // gated by live MIDI voice activity (5 ms attack / 180 ms release) so the RFI buzz stops after key release!
                    const float vAbs = std::abs(outL[i]) + std::abs(outR[i]);
                    const float gTgt = (vAbs > 2.0e-4f && vAbs < 1.0e3f) ? 1.0f : 0.0f;
                    extGateEnv += ((gTgt > extGateEnv) ? extGateAtk : extGateRel) * (gTgt - extGateEnv);
                    const float extScale = (extPatchMode == 3) ? 0.32f : 0.24f;
                    surfL = surfR = extSig * extScale * extGateEnv;
                }

                // 2. +25 dB Analog Preamp / Mixer Summing (MIDI voices + 3D Surface Pickups!)
                const float safeOutL = (outL[i] > -1e3f && outL[i] < 1e3f) ? outL[i] : 0.0f;
                const float safeOutR = (outR[i] > -1e3f && outR[i] < 1e3f) ? outR[i] : 0.0f;
                const float inL = safeOutL + surfL;
                const float inR = safeOutR + surfR;
                const float inM = 0.5f * (inL + inR);
                const float preM = fastTanh(inM * preGain + 0.05f) - 0.0499f;
                const float preS = 0.5f * (inL - inR) * preComp;

                // 3. Official 250ms Envelope Follower (0..6V CV tracking pickup proximity / audio level!)
                const float rect = std::min(1.5f, std::abs(preM) * 2.2f);
                envFol += envAlpha * (rect - envFol);

                // 4. 2x-OS ZDF 4-Pole (-24 dB/oct) Analog Resonant Low-Pass Filter!
                //    - envRouteMode == 0: Default Internal Audio-Rate Preamp -> Filter CV Self-Modulation (Manual p.20!)
                //    - envRouteMode == 1: Auto-Wah (ENV. Follower -> Filter CV, Manual p.35!)
                //    - envRouteMode == 2: Sighing Delays (ENV. Follower -> Delay Time CV, Manual p.36!)
                const float selfOscSeed = (resSmooth > 0.78f) ? (wNoise * 0.0024f) : 0.0f;
                const float xPre = preM * preComp + selfOscSeed;
                const float xOs[2] = { 0.5f * (prevPreIn + xPre), xPre };
                prevPreIn = xPre;

                const float envWahMul = (envRouteMode == 1) ? std::pow(2.0f, envFol * cvAmt * 4.4f) : 1.0f;
                const float resCurve  = resSmooth * (0.48f + 0.52f * resSmooth);
                const float k4        = resCurve * 5.75f; // Pure sine self-oscillation above 80%!
                const float comp4     = 1.0f + k4 * 0.34f;
                float fltY = 0.0f;

                for (int os = 0; os < 2; ++os)
                {
                    // Official Manual p.20: Preamp audio normalled to Filter CV -> audio-rate cutoff FM + AC-coupled OTA CV bleed grit!
                    const float preDiff = xOs[os] - prevOsX;
                    prevOsX = xOs[os];
                    const float selfEdge = (envRouteMode == 0 && cvAmt > 0.01f)
                        ? fastTanh(preDiff * (8.5f * cvAmt)) * (0.45f * cvAmt) : 0.0f;
                    const float audioFmMul = (envRouteMode == 0 && cvAmt > 0.005f)
                        ? std::pow(2.0f, juce::jlimit(-2.8f, 3.6f, xOs[os] * cvAmt * 6.8f))
                        : 1.0f;
                    const float instCut = juce::jlimit(22.0f, maxCutHz, cutSmooth * envWahMul * audioFmMul);
                    const float g = std::tan(instCut * inv2SrPi);
                    const float a = g / (1.0f + g);

                    fC20 += c20A * (fS3 - fC20);
                    const float fb = fastTanh((fS3 - fC20) * 1.12f + 0.04f) - 0.0399f;
                    const float u  = fastTanh(((xOs[os] + selfEdge * 0.55f) * comp4 - k4 * fb) * 0.90f);
                    const float v0 = (u  - fS0) * a; const float y0 = v0 + fS0; fS0 = juce::jlimit(-3.2f, 3.2f, y0 + v0);
                    const float v1 = (y0 - fS1) * a; const float y1 = v1 + fS1; fS1 = juce::jlimit(-3.2f, 3.2f, y1 + v1);
                    const float v2 = (y1 - fS2) * a; const float y2 = v2 + fS2; fS2 = juce::jlimit(-3.2f, 3.2f, y2 + v2);
                    const float v3 = (y2 - fS3) * a; const float y3 = v3 + fS3; fS3 = juce::jlimit(-3.2f, 3.2f, y3 + v3);
                    fltY += 0.5f * (y3 * 1.28f + selfEdge * 0.34f);
                }
                lastFltOut = fltY;

                // 5. Authentic PT2399 Lo-Fi Voltage-Controlled Delay (40ms..400ms, 0..133% Feedback, Sighing Delays CV!)
                float dWet = 0.0f;
                if (hasPtBuf)
                {
                    float tgtDlySec = baseDlySec;
                    if (envRouteMode == 2)
                    {
                        // Manual p.21 & p.36: Higher ENV CV voltage -> FASTER delay time -> organic "Sighing Delays" pitch warp!
                        const float sighScale = juce::jlimit(0.28f, 1.0f, 1.0f - envFol * (0.45f + 0.50f * cvAmt));
                        tgtDlySec = juce::jlimit(0.040f, 0.400f, baseDlySec * sighScale);
                    }
                    ptTimeSmooth += ptTimeSmA * (tgtDlySec - ptTimeSmooth);

                    const float dSamp = juce::jlimit(4.0f, static_cast<float>(kMaxDelayBuf - 8), ptTimeSmooth * safeSr);
                    const int   dInt  = static_cast<int>(dSamp);
                    const float frac  = dSamp - static_cast<float>(dInt);
                    const int   r0    = (ptWrite - dInt) & kMask;
                    const int   rm1   = (r0 + 1) & kMask;
                    const int   r1    = (r0 - 1) & kMask;
                    const int   r2    = (r0 - 2) & kMask;
                    // Smooth Cubic Hermite Interpolation (zero aliasing clicks during Sighing Delays pitch warp!)
                    const float y_m1 = ptBuf[static_cast<size_t>(rm1)];
                    const float y_0  = ptBuf[static_cast<size_t>(r0)];
                    const float y_1  = ptBuf[static_cast<size_t>(r1)];
                    const float y_2  = ptBuf[static_cast<size_t>(r2)];
                    const float c0 = y_0;
                    const float c1 = 0.5f * (y_1 - y_m1);
                    const float c2 = y_m1 - 2.5f * y_0 + 2.0f * y_1 - 0.5f * y_2;
                    const float c3 = 0.5f * (y_2 - y_m1) + 1.5f * (y_0 - y_1);
                    float dRaw = ((c3 * frac + c2) * frac + c1) * frac + c0;
                    if (!(dRaw > -4.0f && dRaw < 4.0f)) dRaw = 0.0f;

                    // PT2399 Lo-Fi Clock-Rate Delta-Sigma Grit & Warm Dark Anti-Alias Filter (intensifies at longer times!)
                    const float ptGrit = 0.0012f * (0.35f + 1.85f * timeNorm) * std::min(1.0f, std::abs(dRaw) * 6.0f + 0.05f);
                    ptLpOut += ptOutLpA * ((dRaw + wNoise * ptGrit) - ptLpOut);
                    ptHpFb = ptHpA * (ptHpFb + ptLpOut - ptHpPrev); ptHpPrev = ptLpOut;
                    dWet = ptHpFb;
                    lastDlyOut = dWet;

                    // Write into PT2399 delay buffer with warm soft-clipping feedback loop (up to 133% self-oscillation!)
                    ptLpIn += ptInLpA * (fltY - ptLpIn);
                    const float fbWrite = fastTanh(ptLpIn + dWet * ptFb * 0.88f);
                    ptBuf[static_cast<size_t>(ptWrite)] = fbWrite;
                    ptWrite = (ptWrite + 1) & kMask;
                }

                // Mix Dry (Filter Out) + Wet (PT2399 Delay Out) + subtle wide stereo side from dual pickups
                const float yMid = fltY * (1.0f - ptMix) + dWet * ptMix * 1.15f;
                const float rawL = fastTanh(yMid + preS * 0.55f + (dWet * ptMix * 0.14f));
                const float rawR = fastTanh(yMid - preS * 0.55f - (dWet * ptMix * 0.14f));

                dcYL = rawL - dcXL + dcA * dcYL; dcXL = rawL;
                dcYR = rawR - dcXR + dcA * dcYR; dcXR = rawR;
                outL[i] = (dcYL > -4.0f && dcYL < 4.0f) ? dcYL : 0.0f;
                outR[i] = (dcYR > -4.0f && dcYR < 4.0f) ? dcYR : 0.0f;
            }

            auto clean = [](float& x) noexcept { if (!(x > -1e4f && x < 1e4f)) x = 0.0f; };
            clean(ptLpIn); clean(ptLpOut); clean(ptHpFb); clean(ptHpPrev);
            clean(surfAluLpA); clean(surfCoilHpA); clean(surfCoilPrevA);
            clean(surfAluLpB); clean(surfCoilHpB); clean(surfCoilPrevB);
            clean(envFol); clean(prevPreIn); clean(fS0); clean(fS1); clean(fS2); clean(fS3); clean(fC20);
            clean(lastFltOut); clean(lastDlyOut); clean(dcYL); clean(dcYR);

            liveEnvFol.store(juce::jlimit(0.0f, 1.0f, envFol), std::memory_order_relaxed);
            if (domCoil >= 0)
                livePitchHz.store(coilHz[static_cast<size_t>(domCoil)], std::memory_order_relaxed);
            else if (activeMidiHz > 20.0f)
                livePitchHz.store(activeMidiHz, std::memory_order_relaxed);
            else
                livePitchHz.store(0.0f, std::memory_order_relaxed);
        }
    };
    ChromaPlaneMasterUnit chromaPlane;
    // Lock-free Subharmonix (Moog Subharmonicon) step LED telemetry & front-panel RESET/NEXT/TRIGGER actions
    std::atomic<int>   subhSeq1Step     { 0 };
    std::atomic<int>   subhSeq2Step     { 0 };
    std::atomic<float> subhTrigLed      { 0.0f };
    std::atomic<bool>  subhPendingReset { false };
    std::atomic<bool>  subhPendingNext  { false };
    std::atomic<bool>  subhPendingTrig  { false };
    // Lock-free Mello Micro (Mellotron M4000D Micro) Dual-TFT level meters & live 25-key Fatar active mask
    std::atomic<float>    melloMeterA  { 0.0f };
    std::atomic<float>    melloMeterB  { 0.0f };
    std::atomic<uint32_t> melloKeyMask { 0u };

    // Built-In Matrix II Dual-Mode Stereo Effects Unit (112dB-Style Tape/BBD Delay & Drone-Looping Feedback Reverb!)
    // Zero heap allocations in process(); pre-allocated in prepare()!
    struct MatrixIIFxUnit
    {
        static constexpr int kDlySize = 131072; // ~0.68s @ 192 kHz, ~2.73s @ 48 kHz (lazy-allocated!)
        static constexpr int kDlyMask = kDlySize - 1;
        static constexpr int kFdnSize = 16384;
        static constexpr int kFdnMask = kFdnSize - 1;

        std::vector<float> dlyL, dlyR;
        std::array<std::vector<float>, 4> fdn;
        int dlyWrite = 0;
        std::array<int, 4> fdnWrite { 0, 0, 0, 0 };
        float timeSmooth = 0.25f;
        float wowPhase = 0.0f;
        float lpL = 0.0f, lpR = 0.0f;
        float hpL = 0.0f, hpPrevL = 0.0f, hpR = 0.0f, hpPrevR = 0.0f;
        float tiltLpL = 0.0f, tiltLpR = 0.0f;
        std::array<float, 4> fdnLp { 0.0f, 0.0f, 0.0f, 0.0f };
        float dcXL = 0.0f, dcYL = 0.0f, dcXR = 0.0f, dcYR = 0.0f;
        std::atomic<bool> ready { false };
        juce::SpinLock initLock;

        bool isReady() const noexcept { return ready.load(std::memory_order_acquire); }

        void ensurePrepared()
        {
            if (ready.load(std::memory_order_acquire)) return;
            const juce::SpinLock::ScopedLockType sl(initLock);
            if (ready.load(std::memory_order_relaxed)) return;
            dlyL.assign(kDlySize, 0.0f);
            dlyR.assign(kDlySize, 0.0f);
            for (auto& b : fdn) b.assign(kFdnSize, 0.0f);
            resetInternal();
            ready.store(true, std::memory_order_release);
        }

        void reset()
        {
            if (!ready.load(std::memory_order_acquire)) return;
            resetInternal();
        }

        void resetInternal()
        {
            std::fill(dlyL.begin(), dlyL.end(), 0.0f);
            std::fill(dlyR.begin(), dlyR.end(), 0.0f);
            for (auto& b : fdn) std::fill(b.begin(), b.end(), 0.0f);
            dlyWrite = 0;
            fdnWrite.fill(0);
            wowPhase = 0.0f;
            lpL = lpR = hpL = hpPrevL = hpR = hpPrevR = tiltLpL = tiltLpR = 0.0f;
            fdnLp.fill(0.0f);
            dcXL = dcYL = dcXR = dcYR = 0.0f;
        }

        void process(float* outL, float* outR, int numSamples, float sr,
                     bool reverbMode, bool bbdMode,
                     float timeParam, float feedbackParam, float wetLevel,
                     float tiltParam) noexcept
        {
            if (!ready.load(std::memory_order_acquire)) return;
            const float safeSr = std::max(8000.0f, sr);
            const float invSr = 1.0f / safeSr;
            const float wet = juce::jlimit(0.0f, 1.0f, wetLevel);
            const float fb = juce::jlimit(0.0f, 0.96f, feedbackParam);
            const float tNorm = juce::jlimit(0.02f, 1.0f, timeParam);

            auto fastTanh = [](float x) noexcept -> float
            {
                x = juce::jlimit(-2.95f, 2.95f, x);
                const float x2 = x * x;
                return x * (27.0f + x2) / (27.0f + 9.0f * x2);
            };

            // Output Filter Tilt EQ (Manual p.11: 0.5=Flat, <0.5=Low boost, >0.5=High boost!)
            const float tilt = (juce::jlimit(0.0f, 1.0f, tiltParam) - 0.5f) * 2.0f; // -1..+1
            const float tiltAlpha = 1.0f - std::exp(-6.2831853f * 950.0f * invSr);
            const float lpCutoff = bbdMode ? 2900.0f : 7200.0f;
            const float lpA = 1.0f - std::exp(-6.2831853f * lpCutoff * invSr);
            const float fdnDampA = 1.0f - std::exp(-6.2831853f * (bbdMode ? 2600.0f : 6400.0f) * invSr);
            const float hpA = std::exp(-6.2831853f * 65.0f * invSr);
            const float dcA = std::exp(-6.2831853f * 18.0f * invSr);
            const float smA = 1.0f - std::exp(-1.0f / std::max(1.0f, 0.018f * safeSr));

            // Base prime FDN tap delays (in seconds @ nominal room size, scaled by TIME knob!)
            static constexpr float kFdnBaseSec[4] = { 0.0297f, 0.0371f, 0.0439f, 0.0531f };
            const float wowHz = bbdMode ? 0.85f : 0.42f;
            const float wowDepthSec = bbdMode ? 0.00055f : 0.00110f;
            const auto& trig = FastTrigLUT::get();

            for (int i = 0; i < numSamples; ++i)
            {
                const float inL = outL[i];
                const float inR = outR[i];
                timeSmooth += smA * (tNorm - timeSmooth);
                wowPhase += wowHz * invSr;
                if (wowPhase >= 1.0f) wowPhase -= 1.0f;
                const float wowSin = trig.sin01(wowPhase);

                float wetL = 0.0f, wetR = 0.0f;
                if (wet > 0.001f)
                {
                    if (!reverbMode)
                    {
                        // TAPE / BBD STEREO DELAY (5ms .. 1.2s with Tape wow/flutter & soft-saturated self-oscillation!)
                        const float baseSec = 0.012f + timeSmooth * 0.92f;
                        const float dSecL = juce::jlimit(0.005f, 1.25f, baseSec + wowSin * wowDepthSec);
                        const float dSecR = juce::jlimit(0.005f, 1.25f, baseSec * 1.045f - wowSin * wowDepthSec);
                        auto readTap = [&](const std::vector<float>& buf, float sec) noexcept -> float
                        {
                            const float dSamp = juce::jlimit(2.0f, static_cast<float>(kDlySize - 4), sec * safeSr);
                            const int dInt = static_cast<int>(dSamp);
                            const float frac = dSamp - static_cast<float>(dInt);
                            const int r0 = (dlyWrite - dInt) & kDlyMask;
                            const int r1 = (r0 - 1) & kDlyMask;
                            return buf[static_cast<size_t>(r0)] + frac * (buf[static_cast<size_t>(r1)] - buf[static_cast<size_t>(r0)]);
                        };
                        const float tapL = readTap(dlyL, dSecL);
                        const float tapR = readTap(dlyR, dSecR);
                        lpL += lpA * (tapL - lpL);
                        lpR += lpA * (tapR - lpR);
                        hpL = hpA * (hpL + lpL - hpPrevL); hpPrevL = lpL;
                        hpR = hpA * (hpR + lpR - hpPrevR); hpPrevR = lpR;
                        wetL = hpL;
                        wetR = hpR;
                        const float fbGain = fb * 0.92f;
                        dlyL[static_cast<size_t>(dlyWrite)] = fastTanh(inL + (wetL * 0.82f + wetR * 0.18f) * fbGain);
                        dlyR[static_cast<size_t>(dlyWrite)] = fastTanh(inR + (wetR * 0.82f + wetL * 0.18f) * fbGain);
                        dlyWrite = (dlyWrite + 1) & kDlyMask;
                    }
                    else
                    {
                        // 112dB-STYLE MODULATED 4-LINE HADAMARD FDN REVERB (feedback -> infinite drone loop @ high FB!)
                        const float roomScale = 0.50f + timeSmooth * 1.15f;
                        const float fdnFb = 0.48f + fb * 0.485f; // up to 0.965 = lush frozen drone loop!
                        const float dampA = fdnDampA;
                        float x[4];
                        for (int k = 0; k < 4; ++k)
                        {
                            const float modSec = (k & 1 ? wowSin : -wowSin) * 0.00045f;
                            const float dSamp = juce::jlimit(8.0f, static_cast<float>(kFdnSize - 4),
                                                             (kFdnBaseSec[k] * roomScale + modSec) * safeSr);
                            const int dInt = static_cast<int>(dSamp);
                            const float frac = dSamp - static_cast<float>(dInt);
                            const int r0 = (fdnWrite[static_cast<size_t>(k)] - dInt) & kFdnMask;
                            const int r1 = (r0 - 1) & kFdnMask;
                            const auto& b = fdn[static_cast<size_t>(k)];
                            float sVal = b[static_cast<size_t>(r0)] + frac * (b[static_cast<size_t>(r1)] - b[static_cast<size_t>(r0)]);
                            fdnLp[static_cast<size_t>(k)] += dampA * (sVal - fdnLp[static_cast<size_t>(k)]);
                            x[k] = fdnLp[static_cast<size_t>(k)];
                        }
                        // Orthogonal 4x4 Hadamard diffusion matrix (energy-preserving!)
                        const float h0 = 0.5f * (x[0] + x[1] + x[2] + x[3]);
                        const float h1 = 0.5f * (x[0] - x[1] + x[2] - x[3]);
                        const float h2 = 0.5f * (x[0] + x[1] - x[2] - x[3]);
                        const float h3 = 0.5f * (x[0] - x[1] - x[2] + x[3]);
                        const float inFeed = (fb > 0.92f) ? 0.25f : 0.65f;
                        fdn[0][static_cast<size_t>(fdnWrite[0])] = fastTanh(inL * inFeed + h0 * fdnFb);
                        fdn[1][static_cast<size_t>(fdnWrite[1])] = fastTanh(inR * inFeed + h1 * fdnFb);
                        fdn[2][static_cast<size_t>(fdnWrite[2])] = fastTanh(inL * inFeed + h2 * fdnFb);
                        fdn[3][static_cast<size_t>(fdnWrite[3])] = fastTanh(inR * inFeed + h3 * fdnFb);
                        for (int k = 0; k < 4; ++k)
                            fdnWrite[static_cast<size_t>(k)] = (fdnWrite[static_cast<size_t>(k)] + 1) & kFdnMask;
                        wetL = 0.55f * (x[0] + x[2]);
                        wetR = 0.55f * (x[1] + x[3]);
                    }
                }

                float yL = inL + wetL * wet * 0.92f;
                float yR = inR + wetR * wet * 0.92f;

                // Output Filter Tilt EQ (Manual p.11: 0.5=Flat, <0.5=Low boost, >0.5=High boost!)
                if (std::abs(tilt) > 0.02f)
                {
                    const float lowGain = 1.0f - tilt * 0.38f;
                    const float hiGain  = 1.0f + tilt * 0.44f;
                    tiltLpL += tiltAlpha * (yL - tiltLpL);
                    tiltLpR += tiltAlpha * (yR - tiltLpR);
                    yL = tiltLpL * lowGain + (yL - tiltLpL) * hiGain;
                    yR = tiltLpR * lowGain + (yR - tiltLpR) * hiGain;
                }

                dcYL = yL - dcXL + dcA * dcYL; dcXL = yL;
                dcYR = yR - dcXR + dcA * dcYR; dcXR = yR;
                outL[i] = (dcYL > -3.5f && dcYL < 3.5f) ? fastTanh(dcYL) : 0.0f;
                outR[i] = (dcYR > -3.5f && dcYR < 3.5f) ? fastTanh(dcYR) : 0.0f;
            }
        }
    };
    MatrixIIFxUnit matrixIIFx;
    std::atomic<float> matrixIIScopeLevel { 0.0f };
    std::atomic<float> matrixIITrapLed    { 0.0f };
    std::array<std::atomic<uint8_t>, 256> matrixIIPins {};
    std::atomic<bool>  matrixIIHasUserPins { false };

    // Built-In Cosmograph FX & Dual-Reel Frippertronics Looper Unit (Lazy-Allocated in ensureModelResourcesPrepared!)
    // Includes: Stereo Morphing Delay (0..25% Karplus-Strong Comb Resonator / 25..100% Tempo-Synced Delay + Shift),
    //           6-Mode Diffuse Reverb (Normal, Bliss Shimmer, Ducked, Gated, Dark, Space) & Dual-Reel Looper (Loop A/B, Reverse, Drift)!
    struct CosmographFxUnit
    {
        static constexpr int kDlySize  = 131072; // ~2.7s @ 48kHz
        static constexpr int kDlyMask  = kDlySize - 1;
        static constexpr int kFdnSize  = 16384;
        static constexpr int kFdnMask  = kFdnSize - 1;
        static constexpr int kReelSize = 131072; // ~2.7s @ 48kHz per stereo reel

        std::vector<float> dlyL, dlyR;
        std::array<std::vector<float>, 4> fdn;
        std::vector<float> reelAL, reelAR, reelBL, reelBR;
        int dlyWrite = 0;
        std::array<int, 4> fdnWrite { 0, 0, 0, 0 };
        float reelPosA = 0.0f, reelPosB = 0.0f;
        float shimmerPhase = 0.0f;
        float ksLpL = 0.0f, ksLpR = 0.0f;
        float envIn = 0.0f, gateHoldSec = 0.0f, gateGain = 0.0f;
        std::array<float, 4> fdnLp { 0.0f, 0.0f, 0.0f, 0.0f };
        float dcXL = 0.0f, dcYL = 0.0f, dcXR = 0.0f, dcYR = 0.0f;
        std::atomic<bool> ready { false };
        juce::SpinLock initLock;
        bool hasAudioA = false, hasAudioB = false;

        bool isReady() const noexcept { return ready.load(std::memory_order_acquire); }

        void ensurePrepared()
        {
            if (ready.load(std::memory_order_acquire)) return;
            const juce::SpinLock::ScopedLockType sl(initLock);
            if (ready.load(std::memory_order_relaxed)) return;
            dlyL.assign(kDlySize, 0.0f);
            dlyR.assign(kDlySize, 0.0f);
            for (auto& b : fdn) b.assign(kFdnSize, 0.0f);
            reelAL.assign(kReelSize, 0.0f); reelAR.assign(kReelSize, 0.0f);
            reelBL.assign(kReelSize, 0.0f); reelBR.assign(kReelSize, 0.0f);
            resetInternal();
            ready.store(true, std::memory_order_release);
        }

        void clearLoops() noexcept
        {
            if (!ready.load(std::memory_order_acquire)) return;
            clearLoopsInternal();
        }

        void clearLoopsInternal() noexcept
        {
            std::fill(reelAL.begin(), reelAL.end(), 0.0f);
            std::fill(reelAR.begin(), reelAR.end(), 0.0f);
            std::fill(reelBL.begin(), reelBL.end(), 0.0f);
            std::fill(reelBR.begin(), reelBR.end(), 0.0f);
            hasAudioA = false;
            hasAudioB = false;
        }

        void reset() noexcept
        {
            if (!ready.load(std::memory_order_acquire)) return;
            resetInternal();
        }

        void resetInternal() noexcept
        {
            std::fill(dlyL.begin(), dlyL.end(), 0.0f);
            std::fill(dlyR.begin(), dlyR.end(), 0.0f);
            for (auto& b : fdn) std::fill(b.begin(), b.end(), 0.0f);
            clearLoopsInternal();
            dlyWrite = 0;
            fdnWrite.fill(0);
            reelPosA = reelPosB = 0.0f;
            shimmerPhase = 0.0f;
            ksLpL = ksLpR = envIn = gateHoldSec = gateGain = 0.0f;
            fdnLp.fill(0.0f);
            dcXL = dcYL = dcXR = dcYR = 0.0f;
        }

        void process(float* outL, float* outR, int numSamples, float sr, float bpm,
                     float deltaT01, float regen01, float shift01, float dlyMix01,
                     float diffuse01, int diffuseMode,
                     bool recA, bool recB, float loopALvl, float loopBLvl,
                     bool reverseLoop, float loopDrift01) noexcept
        {
            if (!ready.load(std::memory_order_acquire)) return;
            const float safeSr = std::max(8000.0f, sr);
            const float invSr = 1.0f / safeSr;
            const float safeBpm = juce::jlimit(40.0f, 240.0f, bpm);
            const float beatSec = 60.0f / safeBpm;

            auto fastTanh = [](float x) noexcept -> float
            {
                x = juce::jlimit(-2.95f, 2.95f, x);
                const float x2 = x * x;
                return x * (27.0f + x2) / (27.0f + 9.0f * x2);
            };

            // 1. Stereo Morphing Delay: 0..0.25 = Karplus-Strong Resonator (0.5..18ms); 0.25..1.0 = Synced 1/32..1/2!
            const float dt = juce::jlimit(0.0f, 1.0f, deltaT01);
            const bool karplusMode = (dt <= 0.25f);
            float baseDlySec = 0.12f;
            if (karplusMode)
            {
                const float kNorm = dt * 4.0f; // 0..1
                baseDlySec = 0.00055f * std::pow(32.0f, kNorm); // 0.55 ms (~1.8 kHz) .. 17.6 ms (~57 Hz) Karplus-Strong!
            }
            else
            {
                static constexpr float kDivBeats[8] = { 0.125f, 0.1667f, 0.25f, 0.3333f, 0.5f, 0.6667f, 1.0f, 2.0f };
                const int dIdx = juce::jlimit(0, 7, static_cast<int>(std::floor(((dt - 0.25f) / 0.75f) * 7.99f)));
                baseDlySec = juce::jlimit(0.02f, 1.20f, beatSec * kDivBeats[dIdx]);
            }
            const float shiftRatio = 1.0f + juce::jlimit(0.0f, 0.50f, shift01 * 0.42f);
            const float dSecL = baseDlySec;
            const float dSecR = karplusMode ? (baseDlySec * (1.0f + shift01 * 0.018f)) : std::min(1.25f, baseDlySec * shiftRatio);
            const float dlyFb = karplusMode ? (0.45f + regen01 * 0.51f) : (regen01 * 0.96f);
            const float dlyMix = juce::jlimit(0.0f, 1.0f, dlyMix01);
            const float ksDampA = 1.0f - std::exp(-6.2831853f * (karplusMode ? 4800.0f : 7800.0f) * invSr);

            // 2. 6-Mode DIFFUSE Parallel Reverb (0=Normal, 1=Bliss, 2=Ducked, 3=Gated, 4=Dark, 5=Space)
            const int rMode = juce::jlimit(0, 5, diffuseMode);
            const float diff = juce::jlimit(0.0f, 1.0f, diffuse01);
            static constexpr float kFdnSec[4] = { 0.0313f, 0.0389f, 0.0471f, 0.0563f };
            const float roomMul = (rMode == 5) ? 1.55f : ((rMode == 4) ? 1.30f : ((rMode == 3) ? 0.85f : (0.65f + diff * 0.65f)));
            const float fdnFb = (rMode == 5) ? (0.82f + diff * 0.145f)
                              : ((rMode == 4) ? (0.76f + diff * 0.16f)
                              : ((rMode == 1) ? (0.68f + diff * 0.24f)
                              : ((rMode == 3) ? 0.84f
                              : (0.42f + diff * 0.48f))));
            const float fdnDampHz = (rMode == 4) ? 1450.0f : ((rMode == 1) ? 8200.0f : 4800.0f);
            const float fdnDampA = 1.0f - std::exp(-6.2831853f * fdnDampHz * invSr);
            const float dcA = std::exp(-6.2831853f * 16.0f * invSr);
            const float envAtkA = 1.0f - std::exp(-1.0f / std::max(1.0f, 0.008f * safeSr));
            const float envRelA = 1.0f - std::exp(-1.0f / std::max(1.0f, 0.160f * safeSr));
            const float gateAtkA = 1.0f - std::exp(-1.0f / std::max(1.0f, 0.00028f * safeSr)); // SR-invariant ~0.28ms gate open
            const float gateRelA = 1.0f - std::exp(-1.0f / std::max(1.0f, 0.0056f * safeSr));  // SR-invariant ~5.6ms gate close

            // 3. Dual-Reel Looper Length (4 beats capped to kReelSize) & Hoisted Block-Invariant Delay/FDN Tap Offsets!
            const int reelLen = juce::jlimit(4096, kReelSize - 8, static_cast<int>(beatSec * 2.0f * safeSr));
            const float reelDir = reverseLoop ? -1.0f : 1.0f;
            const float driftStep = 1.0f + juce::jlimit(0.0f, 0.50f, loopDrift01 * 0.50f) * 0.0045f;

            const float dSampL = juce::jlimit(2.0f, static_cast<float>(kDlySize - 4), dSecL * safeSr);
            const int   dIntL  = static_cast<int>(dSampL);
            const float dFracL = dSampL - static_cast<float>(dIntL);
            const float dSampR = juce::jlimit(2.0f, static_cast<float>(kDlySize - 4), dSecR * safeSr);
            const int   dIntR  = static_cast<int>(dSampR);
            const float dFracR = dSampR - static_cast<float>(dIntR);
            const float dlyWetScale = dlyMix * (karplusMode ? 0.85f : 0.78f);
            const float cross = karplusMode ? 0.04f : 0.20f;
            const float keep  = 1.0f - cross;

            int   fdnInt[4];
            float fdnFrac[4];
            for (int k = 0; k < 4; ++k)
            {
                const float ds = juce::jlimit(8.0f, static_cast<float>(kFdnSize - 4), (kFdnSec[k] * roomMul) * safeSr);
                fdnInt[k]  = static_cast<int>(ds);
                fdnFrac[k] = ds - static_cast<float>(fdnInt[k]);
            }
            const bool anyDly  = (dlyMix > 0.001f);
            const bool anyRev  = (diff > 0.002f) || (rMode == 3);
            const bool anyLoop = (recA || hasAudioA || recB || hasAudioB);
            const float blissScale = 0.48f * diff;

            float* __restrict dL = dlyL.data();
            float* __restrict dR = dlyR.data();
            float* __restrict f0 = fdn[0].data();
            float* __restrict f1 = fdn[1].data();
            float* __restrict f2 = fdn[2].data();
            float* __restrict f3 = fdn[3].data();
            float* fPtr[4] = { f0, f1, f2, f3 };

            for (int i = 0; i < numSamples; ++i)
            {
                const float dryL = outL[i];
                const float dryR = outR[i];
                const float inMag = std::max(std::abs(dryL), std::abs(dryR));
                envIn += ((inMag > envIn) ? envAtkA : envRelA) * (inMag - envIn);

                // A) Stereo Morphing Delay / Karplus-Strong Comb Resonator
                float postDlyL = dryL, postDlyR = dryR;
                if (anyDly)
                {
                    const int r0L = (dlyWrite - dIntL) & kDlyMask;
                    const int r1L = (r0L - 1) & kDlyMask;
                    const float tapL = dL[r0L] + dFracL * (dL[r1L] - dL[r0L]);
                    const int r0R = (dlyWrite - dIntR) & kDlyMask;
                    const int r1R = (r0R - 1) & kDlyMask;
                    const float tapR = dR[r0R] + dFracR * (dR[r1R] - dR[r0R]);
                    ksLpL += ksDampA * (tapL - ksLpL);
                    ksLpR += ksDampA * (tapR - ksLpR);
                    dL[dlyWrite] = fastTanh(dryL + (ksLpL * keep + ksLpR * cross) * dlyFb);
                    dR[dlyWrite] = fastTanh(dryR + (ksLpR * keep + ksLpL * cross) * dlyFb);
                    dlyWrite = (dlyWrite + 1) & kDlyMask;
                    postDlyL += ksLpL * dlyWetScale;
                    postDlyR += ksLpR * dlyWetScale;
                }

                // B) 6-Mode Parallel DIFFUSE Reverb (Normal / Bliss Shimmer / Ducked / Gated / Dark / Space)
                float sumL = postDlyL, sumR = postDlyR;
                if (anyRev)
                {
                    float x[4];
                    for (int k = 0; k < 4; ++k)
                    {
                        const int r0 = (fdnWrite[static_cast<size_t>(k)] - fdnInt[k]) & kFdnMask;
                        const int r1 = (r0 - 1) & kFdnMask;
                        const float* b = fPtr[k];
                        float sVal = b[r0] + fdnFrac[k] * (b[r1] - b[r0]);
                        if (rMode == 1)
                            sVal = sVal * 0.74f + (sVal * sVal - 0.12f) * blissScale;
                        fdnLp[static_cast<size_t>(k)] += fdnDampA * (sVal - fdnLp[static_cast<size_t>(k)]);
                        x[k] = fdnLp[static_cast<size_t>(k)];
                    }
                    const float h0 = 0.5f * (x[0] + x[1] + x[2] + x[3]);
                    const float h1 = 0.5f * (x[0] - x[1] + x[2] - x[3]);
                    const float h2 = 0.5f * (x[0] + x[1] - x[2] - x[3]);
                    const float h3 = 0.5f * (x[0] - x[1] - x[2] + x[3]);
                    f0[fdnWrite[0]] = fastTanh(postDlyL * 0.62f + h0 * fdnFb);
                    f1[fdnWrite[1]] = fastTanh(postDlyR * 0.62f + h1 * fdnFb);
                    f2[fdnWrite[2]] = fastTanh(postDlyL * 0.62f + h2 * fdnFb);
                    f3[fdnWrite[3]] = fastTanh(postDlyR * 0.62f + h3 * fdnFb);
                    for (int k = 0; k < 4; ++k)
                        fdnWrite[static_cast<size_t>(k)] = (fdnWrite[static_cast<size_t>(k)] + 1) & kFdnMask;

                    float rWet = (rMode == 3) ? 0.52f : juce::jlimit(0.0f, 0.92f, diff * 0.92f);
                    if (rMode == 2)
                        rWet *= juce::jlimit(0.18f, 1.0f, 1.0f - envIn * 3.8f);
                    else if (rMode == 3)
                    {
                        if (inMag > 0.015f) gateHoldSec = 0.04f + diff * 0.60f;
                        else gateHoldSec = std::max(0.0f, gateHoldSec - invSr);
                        const float tgtG = (gateHoldSec > 0.0f) ? 1.0f : 0.0f;
                        gateGain += ((tgtG > gateGain) ? gateAtkA : gateRelA) * (tgtG - gateGain);
                        rWet *= gateGain;
                    }
                    sumL += 0.58f * (x[0] + x[2]) * rWet;
                    sumR += 0.58f * (x[1] + x[3]) * rWet;
                }

                // C) Dual-Reel Frippertronics Tape Looper (Loop A & Loop B w/ Reverse & Stereo Drift!)
                if (anyLoop)
                {
                    auto stepReel = [&](std::vector<float>& rL, std::vector<float>& rR, float& pos, bool rec, bool& hasA, float lvl) noexcept
                    {
                        const float reelLenF = static_cast<float>(reelLen);
                        if (pos >= reelLenF || pos < 0.0f)
                        {
                            pos = std::fmod(pos, reelLenF);
                            if (pos < 0.0f) pos += reelLenF;
                        }
                        const int idxL = juce::jlimit(0, reelLen - 1, static_cast<int>(pos));
                        float posR = std::fmod(pos * driftStep, reelLenF);
                        if (posR < 0.0f) posR += reelLenF;
                        const int idxR = juce::jlimit(0, reelLen - 1, static_cast<int>(posR));
                        const float playL = hasA ? rL[static_cast<size_t>(idxL)] : 0.0f;
                        const float playR = hasA ? rR[static_cast<size_t>(idxR)] : 0.0f;
                        if (rec)
                        {
                            rL[static_cast<size_t>(idxL)] = fastTanh(playL * 0.88f + sumL);
                            rR[static_cast<size_t>(idxR)] = fastTanh(playR * 0.88f + sumR);
                            hasA = true;
                        }
                        if (hasA && lvl > 0.002f)
                        {
                            sumL += playL * lvl * 0.82f;
                            sumR += playR * lvl * 0.82f;
                        }
                        pos += reelDir;
                        if (pos >= reelLenF) pos -= reelLenF;
                        else if (pos < 0.0f) pos += reelLenF;
                    };
                    stepReel(reelAL, reelAR, reelPosA, recA, hasAudioA, loopALvl);
                    stepReel(reelBL, reelBR, reelPosB, recB, hasAudioB, loopBLvl);
                }

                dcYL = sumL - dcXL + dcA * dcYL; dcXL = sumL;
                dcYR = sumR - dcXR + dcA * dcYR; dcXR = sumR;
                outL[i] = (dcYL > -3.5f && dcYL < 3.5f) ? fastTanh(dcYL) : 0.0f;
                outR[i] = (dcYR > -3.5f && dcYR < 3.5f) ? fastTanh(dcYR) : 0.0f;
            }
        }
    };
    CosmographFxUnit cosmoFx;
    std::atomic<float> cosmoPressureEnv       { 0.0f };
    std::atomic<float> cosmoReelPhase         { 0.0f };
    std::atomic<bool>  cosmoLoopAHasAudio     { false };
    std::atomic<bool>  cosmoLoopBHasAudio     { false };
    std::atomic<bool>  cosmoPendingClearLoops { false };
    std::atomic<int>   cosmoTouchPlateReq     { -1 };
    std::atomic<float> cosmoTouchVelReq       { 0.0f };
    std::atomic<int>   cosmoActivePlate       { -1 };
    int                cosmoPrevPlate         = -1;

    // Lazy-Allocated Per-Voice Comb-/Comb+ Resonator Bank for Model_OpBoxII (0 bytes unless OpBox II is active!)
    struct OpBoxCombBank
    {
        static constexpr int kVoices = 16;
        static constexpr int kLen    = 2048;
        static constexpr int kMask   = kLen - 1;
        std::vector<float> buf;
        std::array<int, kVoices> wr {};
        std::array<float, kVoices> lp {};
        std::atomic<bool> ready { false };
        juce::SpinLock initLock;

        bool isReady() const noexcept { return ready.load(std::memory_order_acquire); }

        void ensurePrepared()
        {
            if (ready.load(std::memory_order_acquire)) return;
            const juce::SpinLock::ScopedLockType sl(initLock);
            if (ready.load(std::memory_order_relaxed)) return;
            buf.assign(static_cast<size_t>(kVoices * kLen), 0.0f);
            resetInternal();
            ready.store(true, std::memory_order_release);
        }
        void reset() noexcept
        {
            if (!ready.load(std::memory_order_acquire)) return;
            resetInternal();
        }
        void resetInternal() noexcept
        {
            std::fill(buf.begin(), buf.end(), 0.0f);
            wr.fill(0);
            lp.fill(0.0f);
        }
        inline void resetVoice(int vIdx) noexcept
        {
            if (!ready.load(std::memory_order_acquire) || vIdx < 0 || vIdx >= kVoices) return;
            float* ptr = buf.data() + static_cast<size_t>(vIdx * kLen);
            std::fill(ptr, ptr + kLen, 0.0f);
            wr[static_cast<size_t>(vIdx)] = 0;
            lp[static_cast<size_t>(vIdx)] = 0.0f;
        }
        inline float processSample(int vIdx, float x, float delaySamp, float fbSigned, float lpAlpha) noexcept
        {
            if (!ready.load(std::memory_order_acquire) || vIdx < 0 || vIdx >= kVoices) return x;
            float* ptr = buf.data() + static_cast<size_t>(vIdx * kLen);
            const int w = wr[static_cast<size_t>(vIdx)];
            const float d = juce::jlimit(2.0f, static_cast<float>(kLen - 4), delaySamp);
            const int dInt = static_cast<int>(d);
            const float frac = d - static_cast<float>(dInt);
            const int r0 = (w - dInt) & kMask;
            const int r1 = (r0 - 1) & kMask;
            const float tap = ptr[r0] + frac * (ptr[r1] - ptr[r0]);
            float& lps = lp[static_cast<size_t>(vIdx)];
            lps += lpAlpha * (tap - lps);
            const float y = x + lps * fbSigned;
            const float yClamped = juce::jlimit(-2.85f, 2.85f, y);
            const float y2 = yClamped * yClamped;
            ptr[w] = yClamped * (27.0f + y2) / (27.0f + 9.0f * y2);
            wr[static_cast<size_t>(vIdx)] = (w + 1) & kMask;
            return ptr[w];
        }
    };
    OpBoxCombBank      opBoxComb;
    std::atomic<int>   opBoxTrigReq    { -1 };
    std::atomic<float> opBoxTrigVelReq { 0.0f };
    std::atomic<int>   opBoxActiveTrig { -1 };
    std::atomic<float> opBoxLevelEnv   { 0.0f };
    int                opBoxPrevTrig   = -1;

    // =========================================================================
    // 28-MODE DUAL-POLARIZATION FTM MODAL ELECTRIC & SLAP BASS ENGINE (Model_Slap)
    // Grounded in Rabenstein & Trautmann (ISPA'01 Fig.14/Eq.21-29 FTM Modal PDE),
    // IK MODO BASS Modal Architecture, Karjalainen/Valimaki/Erkut Dual-Polarization
    // =========================================================================
    // SLAP-PM1: Hybrid Coupled-Form FTM Modal + Upper-Harmonic Steel-String
    // Electric & Slap Bass Engine (Rabenstein & Trautmann ISPA'01 Eq. 7, 14, 21
    // + Karjalainen/Valimaki/Erkut Dual-Polarization & Finite-Aperture Pickups
    // + Rank & Kubin ICASSP'97 Time-Bounded Nickel-Fret Bounce!)
    // ZERO white noise, ZERO feedback-loop fuzz, <2% 4-voice CPU, 40Hz-9kHz!
    // =========================================================================
    struct SlapStringBank
    {
        static constexpr int kVoices    = 8;
        static constexpr int kModes     = 28; // 28 pure coupled-form stiff-string eigenmodes (silky clean, ZERO buzz!)
        static constexpr int kHModes    = 6;  // 6 coupled horizontal-polarization modes for living organic beating!

        struct VoiceModal
        {
            std::array<float, kModes>     reV {}; // Vertical polarization complex state Re(z_m)
            std::array<float, kModes>     imV {}; // Vertical polarization complex state Im(z_m)
            std::array<float, kHModes>    reH {}; // Horizontal polarization complex state Re(z_h)
            std::array<float, kHModes>    imH {}; // Horizontal polarization complex state Im(z_h)
            float fretWallEnv = 0.0f;             // Time-bounded Rank-Kubin one-sided fret-wall contact (0..55ms Slap/Pop ONLY!)
            float fretPrevRaw = 0.0f;             // 2x-oversampled midpoint state for alias-free fret barrier!
            float fretSlapHpZ = 0.0f;             // Subtle high-pass body separation for crisp slap presence!
            float slapPulsePh = 0.0f;             // Phase-locked 1.4-4.4kHz consecutive-harmonic slap-snap pulse (0..38ms!)
            float slapPulseEnv = 0.0f;            // Fast 32ms slap-snap envelope (0 on Fingerstyle/Pick -> ZERO buzz!)
            float slapBpIc1   = 0.0f, slapBpIc2 = 0.0f; // 2-pole SVF bandpass (2.4kHz Q=0.85 -> pure wood/steel slap bite!)
            float thumpRe     = 0.0f, thumpIm = 0.0f; // Clean thumb/finger low-end chest thump (0 white noise!)
            float clickRe     = 0.0f, clickIm = 0.0f; // Ultra-short dry tactile release (1.8-3ms, ZERO metallic ring!)
            float pickupIc1   = 0.0f, pickupIc2 = 0.0f;
            float dcPrev      = 0.0f, dcOut = 0.0f;
            float noteAgeSec  = 0.0f;
            float bloomEnv    = 0.0f;
            float vibPhase    = 0.0f; // Left-hand finger vibrato phase (Mod Wheel / Aftertouch!)
            float fretFlash   = 0.0f;
            int   articResolved = 0; // 0=Fingerstyle, 2=Thumb Slap, 3=Index Pop, 4=Pick/Mute
            float initStrikePos = 0.28f;
            float initForce     = 0.72f;
            float initFretAmt   = 0.12f;
            float initVel       = 0.80f;
        };

        std::array<VoiceModal, kVoices> vm {};
        bool prepared = true; // Fixed-size zero-allocation struct (~3.5 KB total!)

        void ensurePrepared() noexcept { prepared = true; }
        void reset() noexcept
        {
            for (auto& v : vm) v = VoiceModal {};
        }

        static inline float sincNorm(float x) noexcept
        {
            const float ax = std::abs(x);
            if (ax < 1e-4f) return 1.0f;
            const float px = 3.14159265f * x;
            return std::sin(px) / px;
        }

        static inline float polyBlep(float t, float dt) noexcept
        {
            if (dt <= 1e-6f) return 0.0f;
            if (t < dt)
            {
                const float x = t / dt;
                return x + x - x * x - 1.0f;
            }
            if (t > 1.0f - dt)
            {
                const float x = (t - 1.0f) / dt;
                return x * x + x + x + 1.0f;
            }
            return 0.0f;
        }

        inline void resetVoice(int vIdx, int /*midiNote*/, float vel, int modeParam,
                               float strikePos, float forceKnob, float fretKnob) noexcept
        {
            if (vIdx < 0 || vIdx >= kVoices) return;
            auto& v = vm[static_cast<size_t>(vIdx)];
            v = VoiceModal {};

            // Resolve articulation: 0=Fingerstyle (pure clean organic electric bass!),
            // 1=Auto Slap (musical velocity zones: <0.45 finger, 0.45..0.84 Thumb Slap, >=0.85 Index Pop!),
            // 2=Thumb Slap, 3=Index Pop, 4=Pick/Mute
            int art = juce::jlimit(0, 4, modeParam);
            if (art == 1)
            {
                if (vel >= 0.85f)      art = 3; // Crisp Index Pop on accented hit!
                else if (vel >= 0.45f) art = 2; // Authentic Marcus/Larry Thumb Slap on normal-to-firm hit!
                else                   art = 0; // Soft organic Fingerstyle on ghost/light touch!
            }
            v.articResolved = art;
            v.initStrikePos = juce::jlimit(0.08f, 0.50f, strikePos);
            v.initForce     = juce::jlimit(0.15f, 1.0f, forceKnob);
            v.initFretAmt   = juce::jlimit(0.0f, 1.0f, fretKnob);
            v.initVel       = juce::jlimit(0.15f, 1.0f, vel);

            // Clean organic Fingerstyle/Pick preserved verbatim; continuous bright spectrum on Slap & Pop!
            const float wf    = (art == 0) ? 0.044f : ((art == 2) ? 0.014f : ((art == 3) ? 0.009f : 0.019f));
            const float slope = (art == 0) ? 1.24f  : ((art == 2) ? 0.86f  : ((art == 3) ? 0.68f  : 1.08f));
            const float velBright = 0.74f + 0.42f * v.initVel * v.initForce;
            const float baseGain  = (0.56f + 0.44f * v.initVel) * (0.64f + 0.46f * v.initForce);

            const float xe = (art == 2) ? juce::jlimit(0.16f, 0.30f, v.initStrikePos) : v.initStrikePos;
            const float clankScale = (art == 3) ? (0.62f + 0.58f * v.initFretAmt)
                                   : ((art == 2) ? (0.54f + 0.66f * v.initFretAmt)
                                   : ((art == 4) ? (0.04f + 0.10f * v.initFretAmt)
                                                 : (std::max(0.0f, v.initFretAmt - 0.65f) * 0.18f)));

            for (int m = 0; m < kModes; ++m)
            {
                const float mf = static_cast<float>(m + 1);
                const float pluckComb = std::sin(3.14159265f * mf * xe);
                const float combMag   = (pluckComb >= 0.0f ? 1.0f : -1.0f) * (0.30f + 0.70f * std::abs(pluckComb));
                const float fleshLp   = std::abs(sincNorm(mf * wf));
                const float brightPow = std::pow(mf, -slope / std::max(0.76f, velBright * 0.96f));

                float amp = baseGain * combMag * (0.22f + 0.78f * fleshLp) * brightPow;
                if (m == 0) amp *= (art == 3 ? 0.88f : (art == 2 ? 1.30f : 1.24f));
                if (m == 1) amp *= (art == 0 ? 1.15f : (art == 2 ? 1.12f : 1.05f));
                if (m == 2) amp *= (art == 0 ? 1.06f : (art == 2 ? 0.86f : 0.90f));
                // Natural Marcus Miller / J-Bass hollow funk scoop around modes 5..9 (~250..550 Hz)
                if ((art == 2 || art == 3) && m >= 4 && m <= 8)
                    amp *= 0.64f;

                v.reV[static_cast<size_t>(m)] = 0.0f;
                v.imV[static_cast<size_t>(m)] = -amp;

                if (m < kHModes)
                {
                    const float hRatio = (art == 0) ? 0.36f : ((art == 2) ? 0.18f : 0.24f);
                    const float hAmp   = amp * hRatio;
                    const float ph0    = (0.17f + 0.07f * mf) * 6.2831853f;
                    v.reH[static_cast<size_t>(m)] = hAmp * std::cos(ph0);
                    v.imH[static_cast<size_t>(m)] = hAmp * std::sin(ph0);
                }
            }

            // Real Physical Rank-Kubin One-Sided Fret Wall Contact Envelope (ZERO sparse bells, ZERO white noise!)
            // Active ONLY during the brief 0..55ms string-against-fret impact of Thumb Slap & Index Pop!
            // Generates ALL consecutive harmonics (m = 1..80) in exact phase lock -> real bass string slap, ZERO "ting-tang"!
            v.fretWallEnv = (art == 3) ? ((0.95f + 0.95f * v.initFretAmt) * baseGain)
                          : ((art == 2) ? ((0.78f + 0.92f * v.initFretAmt) * baseGain)
                                        : 0.0f);
            v.fretPrevRaw = 0.0f;
            v.fretSlapHpZ = 0.0f;

            // Phase-locked 32ms band-limited slap-snap pulse (gap-free consecutive harmonics in 1.4-4.4kHz on low E1/A1!)
            // 100% OFF (0.0) on Fingerstyle & Pick -> ZERO ting-tang, ZERO white noise, ZERO lingering buzz!
            v.slapPulsePh  = 0.0f;
            v.slapPulseEnv = (art == 2) ? ((0.42f + 0.48f * v.initFretAmt) * baseGain)
                           : ((art == 3) ? ((0.38f + 0.44f * v.initFretAmt) * baseGain)
                                         : 0.0f);
            v.slapBpIc1 = 0.0f; v.slapBpIc2 = 0.0f;

            // Punchy Chest-Thumping Thumb Impact (105Hz) + Dry Ultra-Short Tactile Release (ZERO metallic ring!)
            const float thumpAmp = (art == 2) ? (0.48f * baseGain)
                                 : ((art == 0) ? (0.11f * baseGain)
                                 : ((art == 4) ? (0.16f * baseGain) : (0.18f * baseGain)));
            v.thumpRe = 0.0f; v.thumpIm = -thumpAmp;

            const float clickAmp = (art == 4) ? (0.10f * baseGain)
                                 : ((art == 0) ? (0.032f * baseGain)
                                 : ((art == 2) ? (0.14f * baseGain) : (0.16f * baseGain)));
            v.clickRe = 0.0f; v.clickIm = -clickAmp;

            // Authentic Nonlinear Slap/Pop String-Tension Pitch Snap (+28c Thumb Slap, +48c Index Pop!)
            v.bloomEnv  = (art == 3) ? (0.48f * v.initVel * v.initForce)
                        : ((art == 2) ? (0.28f * v.initVel * v.initForce) : (0.035f * v.initVel));
            v.fretFlash = juce::jlimit(0.0f, 1.0f, clankScale * 1.15f);
        }

        // True Legato Hammer-On / Fretless Slide (preserves singing fundamental ring + soft left-hand hammer energy!)
        inline void hammerOnVoice(int vIdx, float vel, float strikePos, float forceKnob, bool fretlessMwah) noexcept
        {
            if (vIdx < 0 || vIdx >= kVoices) return;
            auto& v = vm[static_cast<size_t>(vIdx)];
            const float xe = juce::jlimit(0.10f, 0.48f, strikePos);
            const float hGain = (0.26f + 0.28f * juce::jlimit(0.15f, 1.0f, vel)) * (0.65f + 0.35f * juce::jlimit(0.15f, 1.0f, forceKnob));
            for (int m = 0; m < kModes; ++m)
            {
                const float mf = static_cast<float>(m + 1);
                const float comb = 0.35f + 0.65f * std::abs(std::sin(3.14159265f * mf * xe));
                const float addAmp = hGain * comb * std::pow(mf, -1.35f);
                const float curMag = std::hypot(v.reV[static_cast<size_t>(m)], v.imV[static_cast<size_t>(m)]);
                if (curMag < addAmp * 1.35f)
                    v.imV[static_cast<size_t>(m)] -= addAmp;
            }
            // Subtle upward ebony-fingerboard fretless pitch-in (-10c -> 0c "mwah"!) or gentle finger tap
            if (fretlessMwah)
                v.bloomEnv = -0.16f;
            v.clickIm -= 0.022f * hGain;
        }
    };

    // High-Headroom Studio Bass Rig: 4-Mode Ash/Alder Wood Body + Electric Bass Presence Contour +
    // Clean 18V Preamp + Mu-Tron Funk Auto-Filter + Transparent Optical Leveler + Optional Warm Tube Drive & Cab!
    struct SlapMasterBus
    {
        std::array<float, 4> bmY1 {}, bmY2 {};
        struct Bq { float z1 = 0.0f, z2 = 0.0f; };
        Bq eqBassL, eqBassR, eqMidL, eqMidR, eqPresL, eqPresR, eqHiL, eqHiR, cabLowL, cabLowR;
        float cabHpfPrevL = 0.0f, cabHpfPrevR = 0.0f, cabHpfOutL = 0.0f, cabHpfOutR = 0.0f;
        float subHpfPrevL = 0.0f, subHpfPrevR = 0.0f, subHpfOutL = 0.0f, subHpfOutR = 0.0f;
        float cabLpfL = 0.0f, cabLpfR = 0.0f;
        float envFol = 0.0f;
        float mutIc1L = 0.0f, mutIc2L = 0.0f, mutIc1R = 0.0f, mutIc2R = 0.0f;
        float optEnv = 0.0f;
        float lastBodyEnergy = 0.0f;

        void reset() noexcept
        {
            bmY1.fill(0.0f); bmY2.fill(0.0f);
            eqBassL = {}; eqBassR = {}; eqMidL = {}; eqMidR = {};
            eqPresL = {}; eqPresR = {}; eqHiL = {}; eqHiR = {};
            cabLowL = {}; cabLowR = {};
            cabHpfPrevL = cabHpfPrevR = cabHpfOutL = cabHpfOutR = 0.0f;
            subHpfPrevL = subHpfPrevR = subHpfOutL = subHpfOutR = 0.0f;
            cabLpfL = cabLpfR = 0.0f;
            envFol = 0.0f; mutIc1L = mutIc2L = mutIc1R = mutIc2R = 0.0f;
            optEnv = 0.0f; lastBodyEnergy = 0.0f;
        }

        static inline float runBq(Bq& s, float x, float b0, float b1, float b2, float a1, float a2) noexcept
        {
            const float y = b0 * x + s.z1;
            s.z1 = b1 * x - a1 * y + s.z2;
            s.z2 = b2 * x - a2 * y;
            return y;
        }

        void process(float* L, float* R, int numSamples, float sr,
                     float bodyMix, float bassBoost01, bool midScoop, bool brightOn,
                     bool envFltOn, float compAmt, bool ampCabOn, float ampDrive) noexcept
        {
            if (numSamples <= 0) return;
            const float invSr = 1.0f / std::max(8000.0f, sr);
            const float twoPi = 6.2831853f;

            // 1. Subtle 4-Mode Ash/Alder Solidbody Wood FTM Resonators (108, 224, 440, 880 Hz - warm woody punch!)
            static constexpr float kBodyF[4] = { 108.0f, 224.0f, 440.0f, 880.0f };
            static constexpr float kBodyQ[4] = { 4.2f,   4.8f,   5.5f,   6.0f };
            static constexpr float kBodyG[4] = { 0.30f,  0.24f,  0.16f,  0.12f };
            float bmA1[4], bmA2[4], bmIn[4];
            for (int m = 0; m < 4; ++m)
            {
                const float w = twoPi * std::min(kBodyF[m], sr * 0.42f) * invSr;
                const float r = std::exp(-w / (2.0f * kBodyQ[m]));
                bmA1[m] = 2.0f * r * std::cos(w);
                bmA2[m] = r * r;
                bmIn[m] = (1.0f - r) * kBodyG[m];
            }

            // 2. Clean 18V Studio Bass Preamp EQ (RBJ Audio EQ Cookbook - 100% SR-invariant!)
            auto calcLowShelf = [&](float fc, float gainDb, float& b0, float& b1, float& b2, float& a1, float& a2)
            {
                const float A  = std::pow(10.0f, gainDb / 40.0f);
                const float w0 = twoPi * std::min(fc, sr * 0.40f) * invSr;
                const float cw = std::cos(w0), sw = std::sin(w0);
                const float al = sw * 0.70710678f;
                const float sqA = 2.0f * std::sqrt(A) * al;
                const float a0 = (A + 1.0f) + (A - 1.0f) * cw + sqA;
                const float inv = 1.0f / std::max(1e-6f, a0);
                b0 = (A * ((A + 1.0f) - (A - 1.0f) * cw + sqA)) * inv;
                b1 = (2.0f * A * ((A - 1.0f) - (A + 1.0f) * cw)) * inv;
                b2 = (A * ((A + 1.0f) - (A - 1.0f) * cw - sqA)) * inv;
                a1 = (-2.0f * ((A - 1.0f) + (A + 1.0f) * cw)) * inv;
                a2 = ((A + 1.0f) + (A - 1.0f) * cw - sqA) * inv;
            };
            auto calcHighShelf = [&](float fc, float gainDb, float& b0, float& b1, float& b2, float& a1, float& a2)
            {
                const float A  = std::pow(10.0f, gainDb / 40.0f);
                const float w0 = twoPi * std::min(fc, sr * 0.42f) * invSr;
                const float cw = std::cos(w0), sw = std::sin(w0);
                const float al = sw * 0.70710678f;
                const float sqA = 2.0f * std::sqrt(A) * al;
                const float a0 = (A + 1.0f) - (A - 1.0f) * cw + sqA;
                const float inv = 1.0f / std::max(1e-6f, a0);
                b0 = (A * ((A + 1.0f) + (A - 1.0f) * cw + sqA)) * inv;
                b1 = (-2.0f * A * ((A - 1.0f) + (A + 1.0f) * cw)) * inv;
                b2 = (A * ((A + 1.0f) + (A - 1.0f) * cw - sqA)) * inv;
                a1 = (2.0f * ((A - 1.0f) - (A + 1.0f) * cw)) * inv;
                a2 = ((A + 1.0f) - (A - 1.0f) * cw - sqA) * inv;
            };
            auto calcPeak = [&](float fc, float q, float gainDb, float& b0, float& b1, float& b2, float& a1, float& a2)
            {
                const float A  = std::pow(10.0f, gainDb / 40.0f);
                const float w0 = twoPi * std::min(fc, sr * 0.42f) * invSr;
                const float cw = std::cos(w0), sw = std::sin(w0);
                const float al = sw / (2.0f * q);
                const float a0 = 1.0f + al / A;
                const float inv = 1.0f / std::max(1e-6f, a0);
                b0 = (1.0f + al * A) * inv;
                b1 = (-2.0f * cw) * inv;
                b2 = (1.0f - al * A) * inv;
                a1 = (-2.0f * cw) * inv;
                a2 = (1.0f - al / A) * inv;
            };

            float bb0, bb1, bb2, ba1, ba2;
            calcLowShelf(68.0f, juce::jlimit(0.0f, 1.0f, bassBoost01) * 6.5f, bb0, bb1, bb2, ba1, ba2);
            float mb0, mb1, mb2, ma1, ma2;
            calcPeak(440.0f, 1.15f, midScoop ? -5.5f : 0.0f, mb0, mb1, mb2, ma1, ma2);
            // Authentic Fender/StingRay wound-steel string presence growl (940 Hz, +2.4 dB!)
            float pb0, pb1, pb2, pa1, pa2;
            calcPeak(940.0f, 0.95f, 2.4f, pb0, pb1, pb2, pa1, pa2);
            float hb0, hb1, hb2, ha1, ha2;
            calcHighShelf(3200.0f, brightOn ? 4.8f : 0.0f, hb0, hb1, hb2, ha1, ha2);
            float cb0, cb1, cb2, ca1, ca2;
            calcPeak(92.0f, 1.20f, ampCabOn ? 2.2f : 0.0f, cb0, cb1, cb2, ca1, ca2);

            const float cabHpfR  = std::exp(-twoPi * 32.0f * invSr);
            const float subHpfR  = std::exp(-twoPi * 26.0f * invSr); // Always-on subsonic 26Hz rumble guard (clean DI & Cab!)
            const float cabLpfFc = brightOn ? 9600.0f : 5600.0f;
            const float cabLpfA  = 1.0f - std::exp(-twoPi * std::min(cabLpfFc, sr * 0.42f) * invSr);
            const float envAtkA  = 1.0f - std::exp(-invSr / 0.0045f);
            const float envRelA  = 1.0f - std::exp(-invSr / 0.160f);
            const float optAtkA  = 1.0f - std::exp(-invSr / 0.016f); // 16ms studio optical attack lets slap/pop transient snap right through!
            const float optRelA  = 1.0f - std::exp(-invSr / 0.125f);
            const float drv      = juce::jlimit(0.0f, 1.0f, ampDrive);
            const float drvGain  = 1.0f + drv * 2.20f;
            const float drvComp  = 1.0f / (1.0f + drv * 0.92f);
            const float drvBias  = 0.03f * drv;
            const float drvBiasTanh = (drv > 0.02f) ? std::tanh(drvBias) : 0.0f;
            const float bodyGain = juce::jlimit(0.0f, 1.0f, bodyMix) * 0.48f;
            const float comp     = juce::jlimit(0.0f, 1.0f, compAmt);
            auto fastTanPi = [](float nf) noexcept -> float
            {
                const float x = juce::jlimit(0.0001f, 0.445f, nf) * 3.14159265f;
                const float x2 = x * x;
                return x * (15.0f - x2) / (15.0f - 6.0f * x2);
            };

            float bodyEnergyAcc = 0.0f;
            for (int i = 0; i < numSamples; ++i)
            {
                float xL = L[i];
                float xR = R[i];
                const float mono = 0.5f * (xL + xR);

                // A. 4-Mode Ash/Alder Solidbody Wood FTM Resonator (clean organic wood resonance!)
                float bodyOut = 0.0f;
                for (int m = 0; m < 4; ++m)
                {
                    const float y = bmIn[m] * mono + bmA1[m] * bmY1[m] - bmA2[m] * bmY2[m];
                    bmY2[m] = bmY1[m];
                    bmY1[m] = y;
                    bodyOut += y;
                }
                bodyEnergyAcc += std::abs(bodyOut);
                xL += bodyOut * bodyGain;
                xR += bodyOut * bodyGain;

                // B. Clean 18V Active Preamp (Bass Boost + Mid Scoop + Steel-String Presence + Bright Shelf)
                xL = runBq(eqBassL, xL, bb0, bb1, bb2, ba1, ba2);
                xR = runBq(eqBassR, xR, bb0, bb1, bb2, ba1, ba2);
                if (midScoop)
                {
                    xL = runBq(eqMidL, xL, mb0, mb1, mb2, ma1, ma2);
                    xR = runBq(eqMidR, xR, mb0, mb1, mb2, ma1, ma2);
                }
                xL = runBq(eqPresL, xL, pb0, pb1, pb2, pa1, pa2);
                xR = runBq(eqPresR, xR, pb0, pb1, pb2, pa1, pa2);
                if (brightOn)
                {
                    xL = runBq(eqHiL, xL, hb0, hb1, hb2, ha1, ha2);
                    xR = runBq(eqHiR, xR, hb0, hb1, hb2, ha1, ha2);
                }

                // C. Optional Funky Mu-Tron III Bass Envelope Auto-Filter
                if (envFltOn)
                {
                    const float det = std::max(std::abs(xL), std::abs(xR));
                    envFol += (det > envFol ? envAtkA : envRelA) * (det - envFol);
                    const float envNorm = juce::jlimit(0.0f, 1.0f, envFol * 3.8f);
                    const float fc = 200.0f * std::pow(16.0f, envNorm);
                    const float g  = fastTanPi(std::min(fc, sr * 0.42f) * invSr);
                    const float k  = 0.40f;
                    const float a1 = 1.0f / (1.0f + g * (g + k));
                    const float a2 = g * a1, a3 = g * a2;
                    const float v3L = xL - mutIc2L;
                    const float v1L = a1 * mutIc1L + a2 * v3L;
                    const float v2L = mutIc2L + a2 * mutIc1L + a3 * v3L;
                    mutIc1L = 2.0f * v1L - mutIc1L; mutIc2L = 2.0f * v2L - mutIc2L;
                    const float v3R = xR - mutIc2R;
                    const float v1R = a1 * mutIc1R + a2 * v3R;
                    const float v2R = mutIc2R + a2 * mutIc1R + a3 * v3R;
                    mutIc1R = 2.0f * v1R - mutIc1R; mutIc2R = 2.0f * v2R - mutIc2R;
                    xL = xL * 0.25f + v2L * 0.52f + v1L * 0.44f;
                    xR = xR * 0.25f + v2R * 0.52f + v1R * 0.44f;
                }

                // D. Transparent Studio Optical Bass Leveler (zero clipping, smooth dynamics!)
                if (comp > 0.01f)
                {
                    const float det = std::max(std::abs(xL), std::abs(xR));
                    optEnv += (det > optEnv ? optAtkA : optRelA) * (det - optEnv);
                    const float thresh = 0.28f - 0.14f * comp;
                    const float over = std::max(0.0f, optEnv - thresh);
                    const float gr = 1.0f / (1.0f + over * (2.0f + 6.5f * comp));
                    const float makeup = 1.0f + 0.38f * comp;
                    xL *= gr * makeup;
                    xR *= gr * makeup;
                }

                // E. Optional Warm SVT Tube Preamp (100% BYPASSED when DRIVE <= 0.02 -> pure clean headroom!)
                if (drv > 0.02f)
                {
                    const float dL = xL * drvGain + drvBias;
                    const float dR = xR * drvGain + drvBias;
                    xL = (std::tanh(dL) - drvBiasTanh) * drvComp;
                    xR = (std::tanh(dR) - drvBiasTanh) * drvComp;
                }

                // F. Clean Studio 4x10 / B-15 Bass Cabinet Voicing (zero distortion!)
                if (ampCabOn)
                {
                    const float hpL = xL - cabHpfPrevL + cabHpfR * cabHpfOutL;
                    cabHpfPrevL = xL; cabHpfOutL = hpL;
                    const float hpR = xR - cabHpfPrevR + cabHpfR * cabHpfOutR;
                    cabHpfPrevR = xR; cabHpfOutR = hpR;
                    xL = runBq(cabLowL, hpL, cb0, cb1, cb2, ca1, ca2);
                    xR = runBq(cabLowR, hpR, cb0, cb1, cb2, ca1, ca2);
                    cabLpfL += cabLpfA * (xL - cabLpfL);
                    cabLpfR += cabLpfA * (xR - cabLpfR);
                    xL = cabLpfL;
                    xR = cabLpfR;
                }

                // G. Always-on 26 Hz Subsonic Rumble Guard (keeps both Studio DI & Amp Cab ultra-tight on subwoofers!)
                {
                    const float shL = xL - subHpfPrevL + subHpfR * subHpfOutL;
                    subHpfPrevL = xL; subHpfOutL = shL; xL = shL;
                    const float shR = xR - subHpfPrevR + subHpfR * subHpfOutR;
                    subHpfPrevR = xR; subHpfOutR = shR; xR = shR;
                }

                L[i] = std::isfinite(xL) ? juce::jlimit(-1.8f, 1.8f, xL) : 0.0f;
                R[i] = std::isfinite(xR) ? juce::jlimit(-1.8f, 1.8f, xR) : 0.0f;
            }
            lastBodyEnergy = juce::jlimit(0.0f, 1.0f, (bodyEnergyAcc / static_cast<float>(numSamples)) * 5.0f);
        }
    };

    SlapStringBank     slapStrings;
    SlapMasterBus      slapMasterBus;
    BrattyWindEngine   brattyWind;
    std::array<std::atomic<float>, 32> slapMeshY {};
    std::atomic<float> slapFretFlash  { 0.0f };
    std::atomic<float> slapBodyEnergy { 0.0f };
    std::atomic<float> slapActiveMidi { 40.0f };
    std::atomic<int>   slapLastArtic  { 0 };
    std::array<std::atomic<int>, 4>   slapStrFret { -1, -1, -1, -1 };
    std::array<std::atomic<float>, 4> slapStrAmp  { 0.0f, 0.0f, 0.0f, 0.0f };
    std::atomic<int> pendingModelPrepare { -1 };
};

} // namespace larus
