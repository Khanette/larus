#include "LarusSynthEngine.h"
#include <cmath>

namespace larus
{

static inline float midiNoteToHz(float midiNote) noexcept
{
    return 440.0f * std::pow(2.0f, (midiNote - 69.0f) / 12.0f);
}

LarusSynthEngine::LarusSynthEngine()
{
    uint32_t seed = 0x51A7F321u;
    for (auto& v : voices)
    {
        seed = seed * 1664525u + 1013904223u;
        v.rngState = seed;
        // Distinct per-voice vintage analog hardware tolerances (-1..+1)
        seed = seed * 1664525u + 1013904223u;
        v.vintagePitchSeed  = (static_cast<float>(seed & 0xFFFFu) / 32768.0f) - 1.0f;
        seed = seed * 1664525u + 1013904223u;
        v.vintageFilterSeed = (static_cast<float>(seed & 0xFFFFu) / 32768.0f) - 1.0f;
        seed = seed * 1664525u + 1013904223u;
        v.vintageDriftPhase = static_cast<float>(seed & 0xFFFFu) / 65536.0f;
    }
    for (auto& m : liveModTelemetry)
        m.store(0.0f, std::memory_order_relaxed);
}

void LarusSynthEngine::prepare(double sr, int maxBlockSize)
{
    sampleRate = std::max(8000.0, sr);
    chimeraVocal.prepare(sampleRate);
    arpEngine.prepare(sampleRate);
    fxRack.prepare(sampleRate, maxBlockSize);
    reset();
}

void LarusSynthEngine::reset()
{
    for (auto& v : voices)
    {
        v.active = false;
        v.held = false;
        v.sustained = false;
        v.midiChannel = 1;
        v.mpePitchBend = v.mpePitchSmooth = 0.0f;
        v.mpePressure = v.mpePressureSmooth = 0.0f;
        v.mpeSlide = v.mpeSlideSmooth = 0.0f;
        v.lastOutL = 0.0f;
        v.lastOutR = 0.0f;
        v.filter.reset();
        v.filter2.reset();
        v.subNoise.reset();
        for (auto& e : v.envs) e.reset();
        for (auto& l : v.lfos) l.reset();
    }
    mpeChanBend.fill(0.0f);
    mpeChanPressure.fill(0.0f);
    mpeChanSlide.fill(0.0f);
    mpeMasterSlide = 0.0f;
    sustainPedalDown = false;
    livePitchBend.store(0.0f, std::memory_order_relaxed);
    liveModWheel.store(0.0f, std::memory_order_relaxed);
    modWheelSmooth = 0.0f;
    modVibPhase = 0.0f;
    arpEngine.reset();
    fxRack.reset();
    chimeraVocal.reset();
    scopeBufferL.fill(0.0f);
    scopeBufferR.fill(0.0f);
    masterPeak.store(0.0f, std::memory_order_relaxed);
    activeVoiceCount.store(0, std::memory_order_relaxed);
    for (auto& m : liveModTelemetry) m.store(0.0f, std::memory_order_relaxed);
    fxSilentSamples = static_cast<int>(sampleRate * 4.0);
    fxIsSleeping = true;
    clickTailL = clickTailR = 0.0f;
}

void LarusSynthEngine::bindParamPointers(juce::AudioProcessorValueTreeState& apvts)
{
    auto p = [&](const juce::String& id) { return apvts.getRawParameterValue(id); };
    ptrs.boundApvts   = &apvts;
    ptrs.masterGain   = p(ParamID::masterGain);
    ptrs.polyMode     = p(ParamID::polyMode);
    ptrs.glideTime    = p(ParamID::glideTime);
    ptrs.vintageDrift = p(ParamID::vintageDrift);
    ptrs.pbRange      = p(ParamID::pbRange);
    ptrs.mpeEnabled   = p(ParamID::mpeEnabled);
    ptrs.synthModel   = p(ParamID::synthModel);
    ptrs.oscAOn       = p(ParamID::oscAOn);       ptrs.oscAEngine = p(ParamID::oscAEngine); ptrs.oscAWt = p(ParamID::oscAWt); ptrs.oscAWtPos = p(ParamID::oscAWtPos);
    ptrs.oscAUnison   = p(ParamID::oscAUnison);   ptrs.oscAUnisonMode = p(ParamID::oscAUnisonMode); ptrs.oscADetune = p(ParamID::oscADetune); ptrs.oscABlend = p(ParamID::oscABlend); ptrs.oscAWidth = p(ParamID::oscAWidth);
    ptrs.oscAWarpMode = p(ParamID::oscAWarpMode); ptrs.oscAWarpAmt = p(ParamID::oscAWarpAmt); ptrs.oscAOct = p(ParamID::oscAOct); ptrs.oscASemi = p(ParamID::oscASemi);
    ptrs.oscAFine     = p(ParamID::oscAFine);     ptrs.oscALevel = p(ParamID::oscALevel); ptrs.oscAPan = p(ParamID::oscAPan); ptrs.oscARandPhase = p(ParamID::oscARandPhase);
    ptrs.oscBOn       = p(ParamID::oscBOn);       ptrs.oscBEngine = p(ParamID::oscBEngine); ptrs.oscBWt = p(ParamID::oscBWt); ptrs.oscBWtPos = p(ParamID::oscBWtPos);
    ptrs.oscBUnison   = p(ParamID::oscBUnison);   ptrs.oscBUnisonMode = p(ParamID::oscBUnisonMode); ptrs.oscBDetune = p(ParamID::oscBDetune); ptrs.oscBBlend = p(ParamID::oscBBlend); ptrs.oscBWidth = p(ParamID::oscBWidth);
    ptrs.oscBWarpMode = p(ParamID::oscBWarpMode); ptrs.oscBWarpAmt = p(ParamID::oscBWarpAmt); ptrs.oscBOct = p(ParamID::oscBOct); ptrs.oscBSemi = p(ParamID::oscBSemi);
    ptrs.oscBFine     = p(ParamID::oscBFine);     ptrs.oscBLevel = p(ParamID::oscBLevel); ptrs.oscBPan = p(ParamID::oscBPan); ptrs.oscBRandPhase = p(ParamID::oscBRandPhase);
    ptrs.subOn = p(ParamID::subOn); ptrs.subShape = p(ParamID::subShape); ptrs.subOct = p(ParamID::subOct); ptrs.subLevel = p(ParamID::subLevel); ptrs.subDirect = p(ParamID::subDirect);
    ptrs.noiseOn = p(ParamID::noiseOn); ptrs.noiseType = p(ParamID::noiseType); ptrs.noiseLevel = p(ParamID::noiseLevel); ptrs.noisePitch = p(ParamID::noisePitch);
    ptrs.fltOn = p(ParamID::fltOn); ptrs.fltMode = p(ParamID::fltMode); ptrs.fltCutoff = p(ParamID::fltCutoff); ptrs.fltRes = p(ParamID::fltRes);
    ptrs.fltDrive = p(ParamID::fltDrive); ptrs.fltFat = p(ParamID::fltFat); ptrs.fltKeytrack = p(ParamID::fltKeytrack); ptrs.fltMix = p(ParamID::fltMix);
    ptrs.fltRouteA = p(ParamID::fltRouteA); ptrs.fltRouteB = p(ParamID::fltRouteB); ptrs.fltRouteSub = p(ParamID::fltRouteSub); ptrs.fltRouteNoise = p(ParamID::fltRouteNoise);
    ptrs.flt2On = p(ParamID::flt2On); ptrs.flt2Parallel = p(ParamID::flt2Parallel); ptrs.flt2Mode = p(ParamID::flt2Mode);
    ptrs.flt2Cutoff = p(ParamID::flt2Cutoff); ptrs.flt2Res = p(ParamID::flt2Res); ptrs.flt2Drive = p(ParamID::flt2Drive); ptrs.flt2Mix = p(ParamID::flt2Mix);
    for (int i = 0; i < 3; ++i)
    {
        ptrs.envA[i] = p(ParamID::envAttack(i + 1)); ptrs.envD[i] = p(ParamID::envDecay(i + 1)); ptrs.envS[i] = p(ParamID::envSustain(i + 1)); ptrs.envR[i] = p(ParamID::envRelease(i + 1));
        ptrs.lfoShape[i] = p(ParamID::lfoShape(i + 1)); ptrs.lfoRate[i] = p(ParamID::lfoRate(i + 1)); ptrs.lfoSync[i] = p(ParamID::lfoSync(i + 1)); ptrs.lfoSyncDiv[i] = p(ParamID::lfoSyncDiv(i + 1)); ptrs.lfoMode[i] = p(ParamID::lfoMode(i + 1));
    }
    for (int i = 0; i < 4; ++i) ptrs.macros[i] = p(ParamID::macro(i + 1));
    for (int i = 0; i < 8; ++i) { ptrs.modSrc[i] = p(ParamID::modSrc(i + 1)); ptrs.modDst[i] = p(ParamID::modDst(i + 1)); ptrs.modAmt[i] = p(ParamID::modAmt(i + 1)); }
    ptrs.fxChorusOn = p(ParamID::fxChorusOn); ptrs.fxChorusRate = p(ParamID::fxChorusRate); ptrs.fxChorusDepth = p(ParamID::fxChorusDepth); ptrs.fxChorusMix = p(ParamID::fxChorusMix);
    ptrs.fxDistOn = p(ParamID::fxDistOn); ptrs.fxDistType = p(ParamID::fxDistType); ptrs.fxDistDrive = p(ParamID::fxDistDrive); ptrs.fxDistMix = p(ParamID::fxDistMix);
    ptrs.fxPhaserOn = p(ParamID::fxPhaserOn); ptrs.fxPhaserRate = p(ParamID::fxPhaserRate); ptrs.fxPhaserDepth = p(ParamID::fxPhaserDepth); ptrs.fxPhaserFb = p(ParamID::fxPhaserFb); ptrs.fxPhaserMix = p(ParamID::fxPhaserMix);
    ptrs.fxDelayOn = p(ParamID::fxDelayOn); ptrs.fxDelayTimeL = p(ParamID::fxDelayTimeL); ptrs.fxDelayTimeR = p(ParamID::fxDelayTimeR); ptrs.fxDelayFb = p(ParamID::fxDelayFb); ptrs.fxDelayTone = p(ParamID::fxDelayTone); ptrs.fxDelayMix = p(ParamID::fxDelayMix);
    ptrs.fxReverbOn = p(ParamID::fxReverbOn); ptrs.fxReverbSize = p(ParamID::fxReverbSize); ptrs.fxReverbDamp = p(ParamID::fxReverbDamp); ptrs.fxReverbWidth = p(ParamID::fxReverbWidth); ptrs.fxReverbMix = p(ParamID::fxReverbMix);
    ptrs.fxEqOn = p(ParamID::fxEqOn); ptrs.fxEqLow = p(ParamID::fxEqLow); ptrs.fxEqMid = p(ParamID::fxEqMid); ptrs.fxEqHigh = p(ParamID::fxEqHigh);
    ptrs.fxVhsOn = p(ParamID::fxVhsOn); ptrs.fxVhsWow = p(ParamID::fxVhsWow); ptrs.fxVhsFlutter = p(ParamID::fxVhsFlutter); ptrs.fxVhsAge = p(ParamID::fxVhsAge); ptrs.fxVhsMix = p(ParamID::fxVhsMix);
    ptrs.fxOttOn = p(ParamID::fxOttOn); ptrs.fxOttDepth = p(ParamID::fxOttDepth); ptrs.fxOttTime = p(ParamID::fxOttTime); ptrs.fxOttMix = p(ParamID::fxOttMix);
    ptrs.fxShimmerOn = p(ParamID::fxShimmerOn); ptrs.fxShimmerAmt = p(ParamID::fxShimmerAmt); ptrs.fxShimmerTone = p(ParamID::fxShimmerTone); ptrs.fxShimmerMix = p(ParamID::fxShimmerMix);
    ptrs.fxPumpOn = p(ParamID::fxPumpOn); ptrs.fxPumpDepth = p(ParamID::fxPumpDepth); ptrs.fxPumpRate = p(ParamID::fxPumpRate); ptrs.fxPumpShape = p(ParamID::fxPumpShape);
}

void LarusSynthEngine::readParameters(juce::AudioProcessorValueTreeState& apvts, ParamSnapshot& s)
{
    if (ptrs.boundApvts != &apvts)
        bindParamPointers(apvts);

    auto getF = [](std::atomic<float>* a) noexcept -> float { return a ? a->load(std::memory_order_relaxed) : 0.0f; };
    auto getI = [](std::atomic<float>* a) noexcept -> int   { return a ? static_cast<int>(std::round(a->load(std::memory_order_relaxed))) : 0; };
    auto getB = [](std::atomic<float>* a) noexcept -> bool  { return a && (a->load(std::memory_order_relaxed) >= 0.5f); };

    s.masterGain   = getF(ptrs.masterGain);
    s.polyMode     = getI(ptrs.polyMode);
    s.glideTime    = getF(ptrs.glideTime);
    s.vintageDrift = getF(ptrs.vintageDrift);
    s.pbRange      = getI(ptrs.pbRange);
    s.mpeEnabled   = getB(ptrs.mpeEnabled);
    s.synthModel   = getI(ptrs.synthModel);

    s.oscAOn         = getB(ptrs.oscAOn);
    s.oscAEngine     = getI(ptrs.oscAEngine);
    s.oscAWt         = getI(ptrs.oscAWt);
    s.oscAWtPos      = getF(ptrs.oscAWtPos);
    s.oscAUnison     = getI(ptrs.oscAUnison);
    s.oscAUnisonMode = getI(ptrs.oscAUnisonMode);
    s.oscADetune    = getF(ptrs.oscADetune);
    s.oscABlend     = getF(ptrs.oscABlend);
    s.oscAWidth     = getF(ptrs.oscAWidth);
    s.oscAWarpMode  = getI(ptrs.oscAWarpMode);
    s.oscAWarpAmt   = getF(ptrs.oscAWarpAmt);
    s.oscAOct       = getI(ptrs.oscAOct);
    s.oscASemi      = getI(ptrs.oscASemi);
    s.oscAFine      = getF(ptrs.oscAFine);
    s.oscALevel     = getF(ptrs.oscALevel);
    s.oscAPan       = getF(ptrs.oscAPan);
    s.oscARandPhase = getF(ptrs.oscARandPhase);

    s.oscBOn        = getB(ptrs.oscBOn);
    s.oscBEngine    = getI(ptrs.oscBEngine);
    s.oscBWt        = getI(ptrs.oscBWt);
    s.oscBWtPos     = getF(ptrs.oscBWtPos);
    s.oscBUnison     = getI(ptrs.oscBUnison);
    s.oscBUnisonMode = getI(ptrs.oscBUnisonMode);
    s.oscBDetune    = getF(ptrs.oscBDetune);
    s.oscBBlend     = getF(ptrs.oscBBlend);
    s.oscBWidth     = getF(ptrs.oscBWidth);
    s.oscBWarpMode  = getI(ptrs.oscBWarpMode);
    s.oscBWarpAmt   = getF(ptrs.oscBWarpAmt);
    s.oscBOct       = getI(ptrs.oscBOct);
    s.oscBSemi      = getI(ptrs.oscBSemi);
    s.oscBFine      = getF(ptrs.oscBFine);
    s.oscBLevel     = getF(ptrs.oscBLevel);
    s.oscBPan       = getF(ptrs.oscBPan);
    s.oscBRandPhase = getF(ptrs.oscBRandPhase);

    s.subOn     = getB(ptrs.subOn);
    s.subShape  = getI(ptrs.subShape);
    s.subOct    = getI(ptrs.subOct);
    s.subLevel  = getF(ptrs.subLevel);
    s.subDirect = getB(ptrs.subDirect);

    s.noiseOn    = getB(ptrs.noiseOn);
    s.noiseType  = getI(ptrs.noiseType);
    s.noiseLevel = getF(ptrs.noiseLevel);
    s.noisePitch = getF(ptrs.noisePitch);

    s.fltOn         = getB(ptrs.fltOn);
    s.fltMode       = getI(ptrs.fltMode);
    s.fltCutoff     = getF(ptrs.fltCutoff);
    s.fltRes        = getF(ptrs.fltRes);
    s.fltDrive      = getF(ptrs.fltDrive);
    s.fltFat        = getF(ptrs.fltFat);
    s.fltKeytrack   = getF(ptrs.fltKeytrack);
    s.fltMix        = getF(ptrs.fltMix);
    s.fltRouteA     = getB(ptrs.fltRouteA);
    s.fltRouteB     = getB(ptrs.fltRouteB);
    s.fltRouteSub   = getB(ptrs.fltRouteSub);
    s.fltRouteNoise = getB(ptrs.fltRouteNoise);

    s.flt2On        = getB(ptrs.flt2On);
    s.flt2Parallel  = getB(ptrs.flt2Parallel);
    s.flt2Mode      = getI(ptrs.flt2Mode);
    s.flt2Cutoff    = getF(ptrs.flt2Cutoff);
    s.flt2Res       = getF(ptrs.flt2Res);
    s.flt2Drive     = getF(ptrs.flt2Drive);
    s.flt2Mix       = getF(ptrs.flt2Mix);

    for (int i = 0; i < 3; ++i)
    {
        s.envA[i] = getF(ptrs.envA[i]);
        s.envD[i] = getF(ptrs.envD[i]);
        s.envS[i] = getF(ptrs.envS[i]);
        s.envR[i] = getF(ptrs.envR[i]);

        s.lfoShape[i]   = getI(ptrs.lfoShape[i]);
        s.lfoRate[i]    = getF(ptrs.lfoRate[i]);
        s.lfoSync[i]    = getB(ptrs.lfoSync[i]);
        s.lfoSyncDiv[i] = getI(ptrs.lfoSyncDiv[i]);
        s.lfoMode[i]    = getI(ptrs.lfoMode[i]);
    }

    for (int i = 0; i < 4; ++i)
        s.macros[i] = getF(ptrs.macros[i]);

    for (int i = 0; i < 8; ++i)
    {
        s.modSrc[i] = getI(ptrs.modSrc[i]);
        s.modDst[i] = getI(ptrs.modDst[i]);
        s.modAmt[i] = getF(ptrs.modAmt[i]);
    }

    s.fx.chorusOn    = getB(ptrs.fxChorusOn);
    s.fx.chorusRate  = getF(ptrs.fxChorusRate);
    s.fx.chorusDepth = getF(ptrs.fxChorusDepth);
    s.fx.chorusMix   = getF(ptrs.fxChorusMix);

    s.fx.distOn      = getB(ptrs.fxDistOn);
    s.fx.distType    = getI(ptrs.fxDistType);
    s.fx.distDrive   = getF(ptrs.fxDistDrive);
    s.fx.distMix     = getF(ptrs.fxDistMix);

    s.fx.phaserOn    = getB(ptrs.fxPhaserOn);
    s.fx.phaserRate  = getF(ptrs.fxPhaserRate);
    s.fx.phaserDepth = getF(ptrs.fxPhaserDepth);
    s.fx.phaserFb    = getF(ptrs.fxPhaserFb);
    s.fx.phaserMix   = getF(ptrs.fxPhaserMix);

    s.fx.delayOn     = getB(ptrs.fxDelayOn);
    s.fx.delayTimeL  = getF(ptrs.fxDelayTimeL);
    s.fx.delayTimeR  = getF(ptrs.fxDelayTimeR);
    s.fx.delayFb     = getF(ptrs.fxDelayFb);
    s.fx.delayTone   = getF(ptrs.fxDelayTone);
    s.fx.delayMix    = getF(ptrs.fxDelayMix);

    s.fx.reverbOn    = getB(ptrs.fxReverbOn);
    s.fx.reverbSize  = getF(ptrs.fxReverbSize);
    s.fx.reverbDamp  = getF(ptrs.fxReverbDamp);
    s.fx.reverbWidth = getF(ptrs.fxReverbWidth);
    s.fx.reverbMix   = getF(ptrs.fxReverbMix);

    s.fx.eqOn        = getB(ptrs.fxEqOn);
    s.fx.eqLow       = getF(ptrs.fxEqLow);
    s.fx.eqMid       = getF(ptrs.fxEqMid);
    s.fx.eqHigh      = getF(ptrs.fxEqHigh);

    s.fx.vhsOn       = getB(ptrs.fxVhsOn);
    s.fx.vhsWow      = getF(ptrs.fxVhsWow);
    s.fx.vhsFlutter  = getF(ptrs.fxVhsFlutter);
    s.fx.vhsAge      = getF(ptrs.fxVhsAge);
    s.fx.vhsMix      = getF(ptrs.fxVhsMix);

    s.fx.ottOn       = getB(ptrs.fxOttOn);
    s.fx.ottDepth    = getF(ptrs.fxOttDepth);
    s.fx.ottTime     = getF(ptrs.fxOttTime);
    s.fx.ottMix      = getF(ptrs.fxOttMix);

    s.fx.shimmerOn   = getB(ptrs.fxShimmerOn);
    s.fx.shimmerAmt  = getF(ptrs.fxShimmerAmt);
    s.fx.shimmerTone = getF(ptrs.fxShimmerTone);
    s.fx.shimmerMix  = getF(ptrs.fxShimmerMix);

    s.fx.pumpOn      = getB(ptrs.fxPumpOn);
    s.fx.pumpDepth   = getF(ptrs.fxPumpDepth);
    s.fx.pumpRate    = getI(ptrs.fxPumpRate);
    s.fx.pumpShape   = getF(ptrs.fxPumpShape);
}

void LarusSynthEngine::triggerVoice(SynthVoice& v, int note, int channel, float vel, const ParamSnapshot& s, bool isLegato)
{
    bool wasActive = v.active;
    int chIdx = juce::jlimit(0, 15, channel - 1);
    float target = midiNoteToHz(static_cast<float>(note));
    v.midiNote = note;
    v.midiChannel = channel;
    v.velocity = vel;
    v.targetFreq = target;
    v.noteOnAge = ++ageCounter;
    v.held = true;
    v.sustained = false;
    v.needsCtrlUpdate = true;

    // Initialize per-note MPE pitch/pressure/slide from pre-NoteOn channel values (per MPE spec!)
    if (s.mpeEnabled && channel >= 2)
    {
        v.mpePitchBend = v.mpePitchSmooth = mpeChanBend[static_cast<size_t>(chIdx)];
        v.mpePressure  = v.mpePressureSmooth = mpeChanPressure[static_cast<size_t>(chIdx)];
        v.mpeSlide     = v.mpeSlideSmooth = mpeChanSlide[static_cast<size_t>(chIdx)];
    }
    else
    {
        v.mpePitchBend = v.mpePitchSmooth = 0.0f;
        v.mpePressure  = v.mpePressureSmooth = 0.0f;
        v.mpeSlide     = v.mpeSlideSmooth = 0.0f;
    }

    if (!isLegato)
    {
        // Capture current audio output into click-free 4 ms micro-fade tail if stealing/retriggering an active voice!
        if (wasActive)
        {
            clickTailL += v.lastOutL;
            clickTailR += v.lastOutR;
            v.lastOutL = 0.0f;
            v.lastOutR = 0.0f;
        }

        v.currentFreq = (s.glideTime > 0.002f && hasLastMonoNote) ? lastMonoFreq : target;
        v.active = true;

        float freqA = target * std::pow(2.0f, (static_cast<float>(s.oscAOct) * 12.0f + static_cast<float>(s.oscASemi)) / 12.0f);
        float freqB = target * std::pow(2.0f, (static_cast<float>(s.oscBOct) * 12.0f + static_cast<float>(s.oscBSemi)) / 12.0f);

        v.oscA.reset(s.oscAEngine, s.oscARandPhase, v.rngState, freqA, static_cast<float>(sampleRate), vel);
        v.oscB.reset(s.oscBEngine, s.oscBRandPhase, v.rngState, freqB, static_cast<float>(sampleRate), vel);
        v.subNoise.reset();
        v.filter.reset();
        if (s.flt2On) v.filter2.reset();
        // Start amp envelope smoothly from 0 (never jumps from old high level on retrigger!)
        for (int e = 0; e < 3; ++e)
        {
            v.envs[static_cast<size_t>(e)].reset();
            v.envs[static_cast<size_t>(e)].noteOn();
        }
        for (int l = 0; l < 3; ++l) v.lfos[static_cast<size_t>(l)].trigger(s.lfoMode[l]);
    }
    else
    {
        v.active = true;
    }
    lastMonoFreq = target;
    hasLastMonoNote = true;
}

void LarusSynthEngine::handleMidiMessage(const juce::MidiMessage& msg, const ParamSnapshot& s)
{
    const int ch = juce::jlimit(1, 16, msg.getChannel());
    const size_t chIdx = static_cast<size_t>(ch - 1);

    if (msg.isNoteOn())
    {
        int note = msg.getNoteNumber();
        float vel = msg.getFloatVelocity();

        if (s.synthModel == Model_ModelV)
        {
            chimeraVocal.noteOnRT(note, vel, ch);
            return;
        }

        // In MPE mode, ALWAYS allow polyphonic per-channel voices (never collapse MPE chords into Mono!)
        if (!s.mpeEnabled && (s.polyMode == 1 || s.polyMode == 2))
        {
            bool anyHeld = voices[0].active && voices[0].held;
            bool legato = (s.polyMode == 2 && anyHeld);
            for (int i = 1; i < kMaxVoices; ++i)
            {
                auto& ov = voices[static_cast<size_t>(i)];
                if (ov.active)
                {
                    clickTailL += ov.lastOutL;
                    clickTailR += ov.lastOutR;
                    ov.lastOutL = ov.lastOutR = 0.0f;
                }
                ov.active = false;
                ov.held = false;
                ov.sustained = false;
            }
            triggerVoice(voices[0], note, ch, vel, s, legato);
        }
        else
        {
            // Enforce authentic hardware polyphony cap (Arturia Analog Lab style: Oracle V=5, Aurelia=6, Helios/Solstice/Titan=8)
            // plus smart unison polyphony cap on heavy multi-unison / dual-granular pads to prevent runaway CPU spikes!
            const auto& prof = getSynthModelProfile(s.synthModel);
            int voiceCap = kMaxVoices;
            if (prof.voiceCap >= 4)
            {
                voiceCap = prof.voiceCap;
            }
            else if (prof.voiceCap > 0 && prof.voiceCap < 4)
            {
                voiceCap = 8;
            }
            if (s.synthModel == Model_LarusDefault)
            {
                const int totUni = (s.oscAOn ? s.oscAUnison : 0) + (s.oscBOn ? s.oscBUnison : 0);
                const bool dualGran = (s.oscAOn && s.oscAEngine == Engine_Granular && s.oscBOn && s.oscBEngine == Engine_Granular);
                if (dualGran || totUni >= 8)      voiceCap = 8;
                else if (totUni >= 5)             voiceCap = 10;
                else                              voiceCap = 12;
            }
            if (s.mpeEnabled && voiceCap < 8)
                voiceCap = 8;
            voiceCap = juce::jlimit(1, kMaxVoices, voiceCap);

            for (int i = voiceCap; i < kMaxVoices; ++i)
            {
                auto& ov = voices[static_cast<size_t>(i)];
                if (ov.active)
                {
                    clickTailL += ov.lastOutL;
                    clickTailR += ov.lastOutR;
                    ov.lastOutL = ov.lastOutR = 0.0f;
                    ov.active = ov.held = ov.sustained = false;
                }
            }

            SynthVoice* chosen = nullptr;
            if (s.mpeEnabled && ch >= 2)
            {
                for (int i = 0; i < voiceCap; ++i)
                {
                    auto& v = voices[static_cast<size_t>(i)];
                    if (v.active && v.midiChannel == ch && v.midiNote == note) { chosen = &v; break; }
                }
            }
            if (!chosen)
            {
                for (int i = 0; i < voiceCap; ++i)
                {
                    auto& v = voices[static_cast<size_t>(i)];
                    if (v.active && !v.held && v.midiNote == note) { chosen = &v; break; }
                }
            }
            if (!chosen)
            {
                for (int i = 0; i < voiceCap; ++i)
                {
                    auto& v = voices[static_cast<size_t>(i)];
                    if (!v.active) { chosen = &v; break; }
                }
            }
            if (!chosen)
            {
                float lowestAmp = 999.0f;
                for (int i = 0; i < voiceCap; ++i)
                {
                    auto& v = voices[static_cast<size_t>(i)];
                    if (!v.held)
                    {
                        float a = v.envs[0].getCurrentValue();
                        if (a < lowestAmp) { lowestAmp = a; chosen = &v; }
                    }
                }
            }
            if (!chosen)
            {
                chosen = &voices[0];
                for (int i = 1; i < voiceCap; ++i)
                {
                    auto& v = voices[static_cast<size_t>(i)];
                    if (v.noteOnAge < chosen->noteOnAge) chosen = &v;
                }
            }
            triggerVoice(*chosen, note, ch, vel, s, false);
        }
    }
    else if (msg.isNoteOff())
    {
        int note = msg.getNoteNumber();
        if (s.synthModel == Model_ModelV)
        {
            chimeraVocal.noteOffRT(note, ch);
            return;
        }
        for (auto& v : voices)
        {
            bool chMatches = (!s.mpeEnabled) || (v.midiChannel == ch);
            if (v.active && v.held && v.midiNote == note && chMatches)
            {
                v.held = false;
                if (sustainPedalDown)
                    v.sustained = true;
                else
                    for (auto& e : v.envs) e.noteOff();
            }
        }
    }
    else if (msg.isAllNotesOff() || msg.isAllSoundOff())
    {
        if (s.synthModel == Model_ModelV)
            chimeraVocal.reset();
        sustainPedalDown = false;
        for (auto& v : voices)
        {
            v.held = false;
            v.sustained = false;
            for (auto& e : v.envs) e.noteOff();
            if (msg.isAllSoundOff()) v.active = false;
        }
    }
    else if (msg.isPitchWheel())
    {
        float bendVal = (static_cast<float>(msg.getPitchWheelValue()) - 8192.0f) / 8192.0f;
        if (!s.mpeEnabled || ch == 1)
        {
            livePitchBend.store(juce::jlimit(-1.0f, 1.0f, bendVal), std::memory_order_relaxed);
        }
        else
        {
            mpeChanBend[chIdx] = bendVal;
            for (auto& v : voices)
                if (v.active && v.midiChannel == ch)
                    v.mpePitchBend = bendVal;
        }
    }
    else if (msg.isController())
    {
        int cc = msg.getControllerNumber();
        float val = static_cast<float>(msg.getControllerValue()) / 127.0f;
        if (cc == 1)
        {
            liveModWheel.store(juce::jlimit(0.0f, 1.0f, val), std::memory_order_relaxed);
        }
        else if (cc == 64 && (!s.mpeEnabled || ch == 1))
        {
            bool down = (msg.getControllerValue() >= 64);
            if (sustainPedalDown && !down)
            {
                for (auto& v : voices)
                {
                    if (v.active && v.sustained && !v.held)
                    {
                        v.sustained = false;
                        for (auto& e : v.envs) e.noteOff();
                    }
                }
            }
            sustainPedalDown = down;
        }
        else if (cc == 74) // MPE Slide / Timbre (Y-Axis)
        {
            if (!s.mpeEnabled || ch == 1)
            {
                mpeMasterSlide = val;
            }
            else
            {
                mpeChanSlide[chIdx] = val;
                for (auto& v : voices)
                    if (v.active && v.midiChannel == ch)
                        v.mpeSlide = val;
            }
        }
    }
    else if (msg.isChannelPressure())
    {
        float pr = static_cast<float>(msg.getChannelPressureValue()) / 127.0f;
        if (!s.mpeEnabled || ch == 1)
        {
            aftertouch = pr;
        }
        else
        {
            mpeChanPressure[chIdx] = pr;
            for (auto& v : voices)
                if (v.active && v.midiChannel == ch)
                    v.mpePressure = pr;
        }
    }
    else if (msg.isAftertouch()) // Polyphonic Key Pressure (per-note!)
    {
        int note = msg.getNoteNumber();
        float pr = static_cast<float>(msg.getAfterTouchValue()) / 127.0f;
        for (auto& v : voices)
            if (v.active && v.midiNote == note)
                v.mpePressure = pr;
    }
}

void LarusSynthEngine::renderBlock(juce::AudioBuffer<float>& buffer,
                                   juce::MidiBuffer& midiMessages,
                                   juce::AudioProcessorValueTreeState& apvts,
                                   double bpm,
                                   double ppqPosition,
                                   bool hostPlaying)
{
    const int numSamples = buffer.getNumSamples();
    buffer.clear();
    if (numSamples <= 0 || buffer.getNumChannels() < 2)
        return;

    // 1. Process Scale Lock, Chord Mode, Strum/Humanize, and 16-Step Arpeggiator BEFORE synthesis!
    arpEngine.processMidi(midiMessages, numSamples, apvts, bpm);

    ParamSnapshot s;
    readParameters(apvts, s);
    s.fx.bpm         = bpm;
    s.fx.ppqPosition = ppqPosition;
    s.fx.hostPlaying = hostPlaying;

    float* outL = buffer.getWritePointer(0);
    float* outR = buffer.getWritePointer(1);
    const float sr = static_cast<float>(sampleRate);

    const auto& granA = granularBank.getSample(0);
    const auto& granB = granularBank.getSample(1);

    float lfoRates[3];
    for (int i = 0; i < 3; ++i)
        lfoRates[i] = s.lfoSync[i] ? LFOGenerator::syncDivToHz(s.lfoSyncDiv[i], static_cast<float>(bpm)) : s.lfoRate[i];

    const bool hasGlide = (s.glideTime > 0.001f);
    const float invGlideTau = hasGlide ? (-1.0f / std::max(1.0f, s.glideTime * sr * 0.25f)) : 0.0f;

    float totalSrcWeight = (s.oscAOn ? s.oscALevel : 0.0f)
                         + (s.oscBOn ? s.oscBLevel : 0.0f)
                         + (s.subOn  ? s.subLevel * 0.65f : 0.0f);
    float srcHeadroom = (totalSrcWeight > 1.0f) ? (1.0f / std::sqrt(totalSrcWeight)) : 1.0f;

    auto midiIt = midiMessages.cbegin();
    const auto midiEnd = midiMessages.cend();

    float fxReverbModAccum = 0.0f;
    float fxDelayModAccum = 0.0f;
    int fxModSamples = 0;
    std::array<float, ModDst_Count> lastVoiceMod {};
    bool capturedMod = false;

    static constexpr float kPbRangeSemis[5] = { 2.0f, 7.0f, 12.0f, 24.0f, 48.0f };
    const float pbSemisRange = kPbRangeSemis[juce::jlimit(0, 4, s.pbRange)];
    // Standard MPE Member Channel pitch bend range is +/-48 semitones (Ableton Live / Push 3 / ROLI Seaboard default!)
    const float mpeMemberBendSemis = (s.pbRange == 3) ? 24.0f : 48.0f;
    const auto& modelProf = getSynthModelProfile(s.synthModel);
    const float effVintageDrift = std::max(s.vintageDrift, modelProf.baseDrift);

    // Precompute block-constant oscillator pitch ratios & active modulation slot list ONCE per block!
    const float basePitchA = (s.oscAOct == 0 && s.oscASemi == 0 && std::abs(s.oscAFine) < 1e-3f)
        ? 1.0f
        : std::pow(2.0f, (static_cast<float>(s.oscAOct) * 12.0f + static_cast<float>(s.oscASemi) + s.oscAFine * 0.01f) / 12.0f);
    const float basePitchB = (s.oscBOct == 0 && s.oscBSemi == 0 && std::abs(s.oscBFine) < 1e-3f)
        ? 1.0f
        : std::pow(2.0f, (static_cast<float>(s.oscBOct) * 12.0f + static_cast<float>(s.oscBSemi) + s.oscBFine * 0.01f) / 12.0f);

    struct ActiveModSlot { int src; int dst; float amt; };
    ActiveModSlot activeMods[8];
    int numActiveMods = 0;
    bool needLfo[3] = { false, false, false };
    bool needEnv[3] = { true, false, false };
    bool modWheelRoutedInMatrix = false;
    for (int m = 0; m < 8; ++m)
    {
        if (s.modSrc[m] != ModSrc_Off && s.modDst[m] != ModDst_None && std::abs(s.modAmt[m]) >= 1e-4f)
        {
            int dst = juce::jlimit(0, static_cast<int>(ModDst_Count) - 1, s.modDst[m]);
            activeMods[numActiveMods++] = { s.modSrc[m], dst, s.modAmt[m] };
            if (s.modSrc[m] >= ModSrc_Lfo1 && s.modSrc[m] <= ModSrc_Lfo3)
                needLfo[s.modSrc[m] - ModSrc_Lfo1] = true;
            if (s.modSrc[m] >= ModSrc_Env1 && s.modSrc[m] <= ModSrc_Env3)
                needEnv[s.modSrc[m] - ModSrc_Env1] = true;
            if (s.modSrc[m] == ModSrc_ModWheel)
                modWheelRoutedInMatrix = true;
        }
    }

    float lastBendTotal = -999.0f;
    float bendRatio = 1.0f;

    // Voice-Outer, MIDI-Sliced 32-Sample Sub-Block Renderer (Arturia / Diva / Vital architecture!)
    // Eliminates L1/L2 cache thrashing across voices & allows full CPU register hoisting + SIMD pipelining!
    static constexpr int kSubBlock = 32;
    float env0Buf[kSubBlock];
    float bBufL[kSubBlock], bBufR[kSubBlock];
    float aBufL[kSubBlock], aBufR[kSubBlock];
    float fmMono[kSubBlock];
    float toFltL[kSubBlock], toFltR[kSubBlock];
    float fltOutL[kSubBlock], fltOutR[kSubBlock];
    float f2BufL[kSubBlock], f2BufR[kSubBlock];
    float bypassL[kSubBlock], bypassR[kSubBlock];

    const bool needFmBuf = (s.oscAOn && s.oscBOn && s.oscAWarpMode == Warp_FM && s.oscAWarpAmt > 1e-4f);
    const bool routeA = s.fltOn && s.fltRouteA;
    const bool routeB = s.fltOn && s.fltRouteB;
    const bool routeSub = s.fltOn && s.fltRouteSub && !s.subDirect;
    const bool routeNoise = s.fltOn && s.fltRouteNoise;
    const bool anyBypass = (s.oscAOn && !routeA) || (s.oscBOn && !routeB) || (s.subOn && !routeSub) || (s.noiseOn && !routeNoise);

    int samplePos = 0;
    int chimeraActiveVoices = 0;
    if (s.synthModel == Model_ModelV)
    {
        chimeraVocal.ensureInitialized();
        const float targetMw = liveModWheel.load(std::memory_order_relaxed);
        modWheelSmooth += (1.0f - std::exp(-0.019f * static_cast<float>(numSamples))) * (targetMw - modWheelSmooth);

        ChimeraParamsC cp {};
        cp.mode          = juce::jlimit(0, 4, s.oscAWt);
        cp.body          = juce::jlimit(0, 2, s.oscBWt);
        cp.creature_idx  = chimeraVocal.getCreatureIndex();
        cp.lang          = chimeraVocal.getLang();
        cp.tongue_x      = juce::jlimit(0.0f, 1.0f, s.oscAWtPos);
        cp.tongue_y      = juce::jlimit(0.0f, 1.0f, s.oscAWarpAmt);
        cp.jaw_open      = juce::jlimit(0.0f, 1.0f, s.oscADetune);
        cp.lip_round     = juce::jlimit(0.0f, 1.0f, s.oscABlend);
        cp.tension       = juce::jlimit(0.0f, 1.0f, s.oscBWtPos);
        cp.breathiness   = juce::jlimit(0.0f, 1.0f, s.oscBWarpAmt);
        cp.brightness    = juce::jlimit(0.0f, 1.0f, s.oscBDetune);
        cp.nasality      = juce::jlimit(0.0f, 1.0f, s.oscBBlend);
        cp.roughness     = juce::jlimit(0.0f, 1.0f, s.fltDrive);
        cp.larynx        = juce::jlimit(0.0f, 1.0f, s.fltRes);
        cp.vibrato_rate  = juce::jlimit(0.5f, 10.0f, s.lfoRate[0]);
        cp.vibrato_depth = juce::jlimit(0.0f, 80.0f, std::abs(s.modAmt[0]) * 75.0f + modWheelSmooth * 35.0f);
        cp.glide         = juce::jlimit(0.01f, 0.50f, 0.015f + s.glideTime * 0.45f);
        cp.voiced        = s.oscBOn ? 1 : 0;
        chimeraVocal.setParamsRT(cp);

        const float pbSemi = livePitchBend.load(std::memory_order_relaxed) * pbSemisRange;
        chimeraVocal.setPitchBendRT(std::pow(2.0, static_cast<double>(pbSemi) / 12.0));

        const float vGain = juce::jlimit(0.0f, 1.5f, s.oscALevel * 1.15f);
        while (samplePos < numSamples)
        {
            while (midiIt != midiEnd && (*midiIt).samplePosition <= samplePos)
            {
                handleMidiMessage((*midiIt).getMessage(), s);
                ++midiIt;
            }
            int chunkEnd = numSamples;
            if (midiIt != midiEnd && (*midiIt).samplePosition < chunkEnd)
                chunkEnd = (*midiIt).samplePosition;
            const int n = chunkEnd - samplePos;
            if (n > 0)
            {
                int vc = chimeraVocal.renderRT(outL + samplePos, outR + samplePos, n);
                if (vc > chimeraActiveVoices) chimeraActiveVoices = vc;
                for (int i = 0; i < n; ++i)
                {
                    outL[samplePos + i] *= vGain;
                    outR[samplePos + i] *= vGain;
                }
            }
            samplePos = chunkEnd;
        }
    }
    while (samplePos < numSamples)
    {
        while (midiIt != midiEnd && (*midiIt).samplePosition <= samplePos)
        {
            handleMidiMessage((*midiIt).getMessage(), s);
            ++midiIt;
        }

        int chunkEnd = std::min(numSamples, samplePos + kSubBlock);
        if (midiIt != midiEnd && (*midiIt).samplePosition < chunkEnd)
            chunkEnd = (*midiIt).samplePosition;
        const int n = chunkEnd - samplePos;
        if (n <= 0) continue;

        const float nF = static_cast<float>(n);
        const float ctrlSr = sr / nF;

        const float bendTotal = livePitchBend.load(std::memory_order_relaxed) * pbSemisRange;
        if (std::abs(bendTotal - lastBendTotal) > 1e-4f)
        {
            lastBendTotal = bendTotal;
            bendRatio = (std::abs(bendTotal) < 1e-4f) ? 1.0f : std::pow(2.0f, bendTotal / 12.0f);
        }

        const float targetMw = liveModWheel.load(std::memory_order_relaxed);
        modWheelSmooth += (1.0f - std::exp(-0.019f * nF)) * (targetMw - modWheelSmooth);
        if (modWheelSmooth > 0.001f)
        {
            modVibPhase += 5.6f * (nF / sr);
            if (modVibPhase >= 1.0f) modVibPhase -= std::floor(modVibPhase);
        }
        const float effModWheel = modWheelSmooth;
        const float defaultVibRatio = (!modWheelRoutedInMatrix && effModWheel > 0.002f)
            ? std::pow(2.0f, (FastTrigLUT::get().sin01(modVibPhase) * effModWheel * 0.55f) / 12.0f)
            : 1.0f;

        const float chunkGlideCoeff = hasGlide ? std::exp(invGlideTau * nF) : 0.0f;
        float* chunkOutL = outL + samplePos;
        float* chunkOutR = outR + samplePos;

        for (size_t vIdx = 0; vIdx < voices.size(); ++vIdx)
        {
            auto& v = voices[vIdx];
            if (!v.active) continue;

            // 1. Render Amp Envelope (ENV1) across the n-sample sub-block first (early-out if idle!)
            int activeLen = 0;
            for (int i = 0; i < n; ++i)
            {
                env0Buf[i] = v.envs[0].process(sr, s.envA[0], s.envD[0], s.envS[0], s.envR[0]);
                if (!v.envs[0].isActive())
                {
                    v.active = false;
                    break;
                }
                activeLen = i + 1;
            }
            if (activeLen == 0)
            {
                v.lastOutL = v.lastOutR = 0.0f;
                continue;
            }

            // 2. Glide & Control-Rate Mod Matrix / LFOs / ENV2-3 / MPE / Vintage Drift ONCE per sub-block!
            if (hasGlide)
                v.currentFreq = v.targetFreq + (v.currentFreq - v.targetFreq) * chunkGlideCoeff;
            else
                v.currentFreq = v.targetFreq;

            v.needsCtrlUpdate = false;
            float envVal[3] = { env0Buf[0], 0.0f, 0.0f };
            if (needEnv[1]) envVal[1] = v.envs[1].process(ctrlSr, s.envA[1], s.envD[1], s.envS[1], s.envR[1]);
            if (needEnv[2]) envVal[2] = v.envs[2].process(ctrlSr, s.envA[2], s.envD[2], s.envS[2], s.envR[2]);

            float lfoVal[3] = { 0.0f, 0.0f, 0.0f };
            for (int l = 0; l < 3; ++l)
            {
                if (needLfo[l])
                    lfoVal[l] = v.lfos[static_cast<size_t>(l)].process(ctrlSr, lfoRates[l], s.lfoShape[l], s.lfoMode[l], v.rngState,
                                                                       &customLfoCurves[static_cast<size_t>(l)]);
            }

            if (s.mpeEnabled)
            {
                const float mpeAlpha = std::min(1.0f, 0.016f * nF);
                v.mpePressureSmooth += mpeAlpha * (v.mpePressure - v.mpePressureSmooth);
                v.mpeSlideSmooth    += mpeAlpha * (v.mpeSlide    - v.mpeSlideSmooth);
            }

            v.cachedMod.fill(0.0f);
            for (int m = 0; m < numActiveMods; ++m)
            {
                const auto& am = activeMods[m];
                float srcV = 0.0f;
                switch (am.src)
                {
                    case ModSrc_Env1:     srcV = envVal[0]; break;
                    case ModSrc_Env2:     srcV = envVal[1]; break;
                    case ModSrc_Env3:     srcV = envVal[2]; break;
                    case ModSrc_Lfo1:     srcV = lfoVal[0]; break;
                    case ModSrc_Lfo2:     srcV = lfoVal[1]; break;
                    case ModSrc_Lfo3:     srcV = lfoVal[2]; break;
                    case ModSrc_Velocity: srcV = v.velocity; break;
                    case ModSrc_ModWheel: srcV = effModWheel; break;
                    case ModSrc_Macro1:   srcV = s.macros[0]; break;
                    case ModSrc_Macro2:   srcV = s.macros[1]; break;
                    case ModSrc_Macro3:   srcV = s.macros[2]; break;
                    case ModSrc_Macro4:   srcV = s.macros[3]; break;
                    case ModSrc_Aftertouch: srcV = std::max(aftertouch, v.mpePressureSmooth); break;
                    case ModSrc_Slide:      srcV = std::max(mpeMasterSlide, v.mpeSlideSmooth); break;
                    default: break;
                }
                v.cachedMod[static_cast<size_t>(am.dst)] += srcV * am.amt;
            }

            if (!modWheelRoutedInMatrix && effModWheel > 0.002f)
            {
                v.cachedMod[ModDst_FltCutoff] += effModWheel * 0.38f;
                v.cachedMod[ModDst_OscAWtPos] += effModWheel * 0.20f;
                v.cachedMod[ModDst_FltRes]    += effModWheel * 0.08f;
            }

            const float effPres = std::max(aftertouch, v.mpePressureSmooth);
            if (effPres > 0.005f && (s.mpeEnabled || modelProf.aftertouchBoost > 0.01f))
                v.cachedMod[ModDst_FltCutoff] += effPres * ((s.mpeEnabled ? 0.22f : 0.0f) + modelProf.aftertouchBoost * 0.45f);

            float driftPitchRatio = 1.0f;
            if (effVintageDrift > 0.002f)
            {
                v.vintageDriftPhase += (0.18f + 0.07f * std::abs(v.vintagePitchSeed)) * (nF / sr);
                if (v.vintageDriftPhase >= 1.0f) v.vintageDriftPhase -= std::floor(v.vintageDriftPhase);
                float slowLfo = FastTrigLUT::get().sin01(v.vintageDriftPhase);
                float cents = effVintageDrift * (v.vintagePitchSeed * 10.0f + slowLfo * 4.5f);
                driftPitchRatio = std::pow(2.0f, cents * (1.0f / 1200.0f));
            }

            float mpeBendRatio = 1.0f;
            if (s.mpeEnabled)
            {
                v.mpePitchSmooth += std::min(1.0f, 0.022f * nF) * (v.mpePitchBend - v.mpePitchSmooth);
                if (std::abs(v.mpePitchSmooth) > 1e-4f)
                    mpeBendRatio = std::pow(2.0f, (v.mpePitchSmooth * mpeMemberBendSemis) / 12.0f);
            }

            const auto& mod = v.cachedMod;
            const float sharedPitchMul = mpeBendRatio * driftPitchRatio * defaultVibRatio;
            v.cachedPitchModA = sharedPitchMul * ((std::abs(mod[ModDst_OscAPitch]) < 1e-4f)
                ? basePitchA : (basePitchA * std::pow(2.0f, mod[ModDst_OscAPitch])));
            v.cachedPitchModB = sharedPitchMul * ((std::abs(mod[ModDst_OscBPitch]) < 1e-4f)
                ? basePitchB : (basePitchB * std::pow(2.0f, mod[ModDst_OscBPitch])));

            if (s.fltOn)
            {
                if (v.cachedKeytrackNote != v.midiNote || std::abs(v.cachedKeytrackAmt - s.fltKeytrack) > 1e-4f)
                {
                    v.cachedKeytrackNote = v.midiNote;
                    v.cachedKeytrackAmt  = s.fltKeytrack;
                    v.keytrackRatio = (std::abs(s.fltKeytrack) < 1e-4f)
                        ? 1.0f : std::pow(2.0f, s.fltKeytrack * (static_cast<float>(v.midiNote) - 60.0f) / 12.0f);
                }
                float driftFltMul = 1.0f + effVintageDrift * v.vintageFilterSeed * 0.10f;
                v.cachedCutoffModRatio = driftFltMul * ((std::abs(mod[ModDst_FltCutoff]) < 1e-4f)
                    ? 1.0f : std::pow(2.0f, mod[ModDst_FltCutoff] * 4.5f));
            }
            if (s.flt2On)
            {
                v.cachedCutoff2ModRatio = (std::abs(mod[ModDst_Flt2Cutoff]) < 1e-4f)
                    ? 1.0f : std::pow(2.0f, mod[ModDst_Flt2Cutoff] * 4.5f);
            }

            if (chunkEnd == numSamples)
            {
                lastVoiceMod = mod;
                capturedMod = true;
            }
            fxReverbModAccum += mod[ModDst_ReverbMix] * static_cast<float>(activeLen);
            fxDelayModAccum  += mod[ModDst_DelayMix]  * static_cast<float>(activeLen);
            fxModSamples     += activeLen;

            const float baseFreq = v.currentFreq * bendRatio;

            // 3. Render Oscillators B & A over the contiguous activeLen sub-block!
            if (s.oscBOn)
            {
                WavetableOscillator::Params pb;
                pb.engine     = s.oscBEngine;
                pb.wtIndex    = s.oscBWt;
                pb.wtPos      = juce::jlimit(0.0f, 1.0f, s.oscBWtPos + mod[ModDst_OscBWtPos]);
                pb.unison     = s.oscBUnison;
                pb.unisonMode = s.oscBUnisonMode;
                pb.detune     = juce::jlimit(0.0f, 1.0f, s.oscBDetune + mod[ModDst_OscBDetune]);
                pb.blend      = s.oscBBlend;
                pb.width      = s.oscBWidth;
                pb.warpMode   = s.oscBWarpMode;
                pb.warpAmt    = juce::jlimit(0.0f, 1.0f, s.oscBWarpAmt + mod[ModDst_OscBWarp]);
                pb.level      = juce::jlimit(0.0f, 1.0f, s.oscBLevel + mod[ModDst_OscBLevel]);
                pb.pan        = s.oscBPan;
                v.oscB.processBlock(wavetableBank, baseFreq * v.cachedPitchModB, sr, pb, bBufL, bBufR, activeLen, nullptr, &granB, &v.rngState);
                if (needFmBuf)
                    for (int i = 0; i < activeLen; ++i) fmMono[i] = 0.5f * (bBufL[i] + bBufR[i]);
            }

            if (s.oscAOn)
            {
                WavetableOscillator::Params pa;
                pa.engine     = s.oscAEngine;
                pa.wtIndex    = s.oscAWt;
                pa.wtPos      = juce::jlimit(0.0f, 1.0f, s.oscAWtPos + mod[ModDst_OscAWtPos]);
                pa.unison     = s.oscAUnison;
                pa.unisonMode = s.oscAUnisonMode;
                pa.detune     = juce::jlimit(0.0f, 1.0f, s.oscADetune + mod[ModDst_OscADetune]);
                pa.blend      = s.oscABlend;
                pa.width      = s.oscAWidth;
                pa.warpMode   = s.oscAWarpMode;
                pa.warpAmt    = juce::jlimit(0.0f, 1.0f, s.oscAWarpAmt + mod[ModDst_OscAWarp]);
                pa.level      = juce::jlimit(0.0f, 1.0f, s.oscALevel + mod[ModDst_OscALevel]);
                pa.pan        = s.oscAPan;
                v.oscA.processBlock(wavetableBank, baseFreq * v.cachedPitchModA, sr, pa, aBufL, aBufR, activeLen,
                                    needFmBuf ? fmMono : nullptr, &granA, &v.rngState);
            }

            // 4. Route & Mix Sources (Osc A, Osc B, Sub, Noise) into Filter & Bypass Buffers
            std::fill(toFltL, toFltL + activeLen, 0.0f);
            std::fill(toFltR, toFltR + activeLen, 0.0f);
            if (anyBypass)
            {
                std::fill(bypassL, bypassL + activeLen, 0.0f);
                std::fill(bypassR, bypassR + activeLen, 0.0f);
            }

            if (s.oscAOn)
            {
                float* dstL = routeA ? toFltL : bypassL;
                float* dstR = routeA ? toFltR : bypassR;
                for (int i = 0; i < activeLen; ++i) { dstL[i] += aBufL[i]; dstR[i] += aBufR[i]; }
            }
            if (s.oscBOn)
            {
                float* dstL = routeB ? toFltL : bypassL;
                float* dstR = routeB ? toFltR : bypassR;
                for (int i = 0; i < activeLen; ++i) { dstL[i] += bBufL[i]; dstR[i] += bBufR[i]; }
            }
            if (s.subOn)
            {
                const float subGain = juce::jlimit(0.0f, 1.0f, s.subLevel + mod[ModDst_SubLevel]) * 0.55f;
                float* dstL = routeSub ? toFltL : bypassL;
                float* dstR = routeSub ? toFltR : bypassR;
                for (int i = 0; i < activeLen; ++i)
                {
                    float subS = v.subNoise.processSub(baseFreq, sr, s.subShape, s.subOct) * subGain;
                    dstL[i] += subS;
                    dstR[i] += subS;
                }
            }
            if (s.noiseOn)
            {
                const float nzGain = juce::jlimit(0.0f, 1.0f, s.noiseLevel + mod[ModDst_NoiseLevel]) * 0.22f;
                float* dstL = routeNoise ? toFltL : bypassL;
                float* dstR = routeNoise ? toFltR : bypassR;
                for (int i = 0; i < activeLen; ++i)
                {
                    float nzS = v.subNoise.processNoise(s.noiseType, s.noisePitch, sr, v.rngState) * nzGain;
                    dstL[i] += nzS;
                    dstR[i] += nzS;
                }
            }

            if (srcHeadroom < 0.9999f)
            {
                for (int i = 0; i < activeLen; ++i) { toFltL[i] *= srcHeadroom; toFltR[i] *= srcHeadroom; }
                if (anyBypass)
                    for (int i = 0; i < activeLen; ++i) { bypassL[i] *= srcHeadroom; bypassR[i] *= srcHeadroom; }
            }

            // 5. Filter 1 & Optional Dual Filter 2 (Contiguous Register-Resident Block Processing!)
            float* voiceSigL = toFltL;
            float* voiceSigR = toFltR;
            if (s.fltOn)
            {
                float cutoff = juce::jlimit(24.0f, 20000.0f, s.fltCutoff * v.keytrackRatio * v.cachedCutoffModRatio);
                float res = juce::jlimit(0.0f, 0.90f, s.fltRes + mod[ModDst_FltRes] * 0.5f + modelProf.acidDiodeSquelch * 0.14f * s.fltRes);
                float drv = juce::jlimit(0.0f, 1.0f, s.fltDrive + modelProf.filterDriveBoost + mod[ModDst_FltDrive] * 0.4f);
                float fat = juce::jlimit(0.0f, 1.0f, s.fltFat + modelProf.filterFatBoost);
                v.filter.processStereoBlock(toFltL, toFltR, fltOutL, fltOutR, activeLen, sr, s.fltMode, cutoff, res, drv, fat, s.fltMix);
                voiceSigL = fltOutL;
                voiceSigR = fltOutR;
            }

            if (s.flt2On)
            {
                float cutoff2 = juce::jlimit(24.0f, 20000.0f, s.flt2Cutoff * v.cachedCutoff2ModRatio);
                if (s.flt2Parallel)
                {
                    v.filter2.processStereoBlock(toFltL, toFltR, f2BufL, f2BufR, activeLen, sr, s.flt2Mode, cutoff2, s.flt2Res, s.flt2Drive, 0.0f, s.flt2Mix);
                    for (int i = 0; i < activeLen; ++i)
                    {
                        voiceSigL[i] = 0.5f * (voiceSigL[i] + f2BufL[i]);
                        voiceSigR[i] = 0.5f * (voiceSigR[i] + f2BufR[i]);
                    }
                }
                else
                {
                    v.filter2.processStereoBlock(voiceSigL, voiceSigR, f2BufL, f2BufR, activeLen, sr, s.flt2Mode, cutoff2, s.flt2Res, s.flt2Drive, 0.0f, s.flt2Mix);
                    voiceSigL = f2BufL;
                    voiceSigR = f2BufR;
                }
            }

            // 6. Voice-Card Pan, Velocity, Amp Envelope & Sum into Stereo Bus!
            float voiceCardPan = (modelProf.voicePanSpread > 0.01f)
                ? ((((vIdx & 1u) == 0u) ? -1.0f : 1.0f) * modelProf.voicePanSpread * 0.42f)
                : 0.0f;
            float panM = juce::jlimit(-1.0f, 1.0f, mod[ModDst_MasterPan] + voiceCardPan);
            const float velScale = (0.28f + 0.72f * v.velocity) * 0.45f;
            const float gainL = velScale * (1.0f - std::max(0.0f, panM));
            const float gainR = velScale * (1.0f + std::min(0.0f, panM));

            if (anyBypass)
            {
                for (int i = 0; i < activeLen; ++i)
                {
                    const float e = env0Buf[i];
                    chunkOutL[i] += (voiceSigL[i] + bypassL[i]) * (e * gainL);
                    chunkOutR[i] += (voiceSigR[i] + bypassR[i]) * (e * gainR);
                }
                const float eLast = env0Buf[activeLen - 1];
                v.lastOutL = (voiceSigL[activeLen - 1] + bypassL[activeLen - 1]) * (eLast * gainL);
                v.lastOutR = (voiceSigR[activeLen - 1] + bypassR[activeLen - 1]) * (eLast * gainR);
            }
            else
            {
                for (int i = 0; i < activeLen; ++i)
                {
                    const float e = env0Buf[i];
                    chunkOutL[i] += voiceSigL[i] * (e * gainL);
                    chunkOutR[i] += voiceSigR[i] * (e * gainR);
                }
                const float eLast = env0Buf[activeLen - 1];
                v.lastOutL = voiceSigL[activeLen - 1] * (eLast * gainL);
                v.lastOutR = voiceSigR[activeLen - 1] * (eLast * gainR);
            }
        }

        // Smooth 4 ms exponential decay of any stolen/retriggered voice tail (eliminates 100% of retrigger clicks!)
        if (std::abs(clickTailL) > 1e-6f || std::abs(clickTailR) > 1e-6f)
        {
            for (int i = 0; i < n; ++i)
            {
                chunkOutL[i] += clickTailL;
                chunkOutR[i] += clickTailR;
                clickTailL *= 0.985f;
                clickTailR *= 0.985f;
            }
        }
        else
        {
            clickTailL = clickTailR = 0.0f;
        }

        samplePos = chunkEnd;
    }

    // Publish real-time modulation telemetry for animated UI knob rings!
    for (int d = 1; d < ModDst_Count; ++d)
        liveModTelemetry[static_cast<size_t>(d)].store(capturedMod ? lastVoiceMod[static_cast<size_t>(d)] : 0.0f, std::memory_order_relaxed);

    if (fxModSamples > 0)
    {
        float invN = 1.0f / static_cast<float>(fxModSamples);
        s.fx.reverbMix = juce::jlimit(0.0f, 1.0f, s.fx.reverbMix + fxReverbModAccum * invN);
        s.fx.delayMix  = juce::jlimit(0.0f, 1.0f, s.fx.delayMix  + fxDelayModAccum  * invN);
    }

    int activeCnt = chimeraActiveVoices;
    for (const auto& v : voices) if (v.active) ++activeCnt;

    // Auto-sleep FX Rack once voices are off and reverb/delay/shimmer tails have fully decayed (0% idle CPU, zero wake pops!)
    if (activeCnt > 0)
    {
        fxSilentSamples = 0;
        fxIsSleeping = false;
    }

    const bool hasTailFx = s.fx.delayOn || s.fx.reverbOn || s.fx.shimmerOn;
    const int sleepThresh = static_cast<int>(sr * (hasTailFx ? 3.5f : 0.65f));
    const bool fxAwake = (activeCnt > 0) || (fxSilentSamples < sleepThresh);
    float peak = 0.0f;

    if (fxAwake)
    {
        fxRack.process(buffer, s.fx);

        int wp = scopeWritePos.load(std::memory_order_relaxed);
        const bool recOn = recordingActive.load(std::memory_order_relaxed);
        int recPos = recWritePos.load(std::memory_order_relaxed);
        for (int i = 0; i < numSamples; ++i)
        {
            masterGainSmooth += 0.005f * (s.masterGain - masterGainSmooth);
            outL[i] *= masterGainSmooth;
            outR[i] *= masterGainSmooth;
            scopeBufferL[static_cast<size_t>(wp)] = outL[i];
            scopeBufferR[static_cast<size_t>(wp)] = outR[i];
            wp = (wp + 1) & (kScopeSize - 1);
            peak = std::max(peak, std::max(std::abs(outL[i]), std::abs(outR[i])));
        }
        scopeWritePos.store(wp, std::memory_order_relaxed);

        if (recOn)
        {
            const juce::SpinLock::ScopedTryLockType recSl(recAudioLock);
            if (recSl.isLocked() && recordingActive.load(std::memory_order_acquire))
            {
                const int cap = static_cast<int>(std::min(recBufL.size(), recBufR.size()));
                for (int i = 0; i < numSamples && recPos < cap; ++i)
                {
                    recBufL[static_cast<size_t>(recPos)] = outL[i];
                    recBufR[static_cast<size_t>(recPos)] = outR[i];
                    ++recPos;
                }
                recWritePos.store(recPos, std::memory_order_relaxed);
                if (recPos >= cap)
                    recordingActive.store(false, std::memory_order_release);
            }
        }

        if (activeCnt == 0 && peak < 1e-5f)
            fxSilentSamples += numSamples;
        else
            fxSilentSamples = 0;
    }
    else if (!fxIsSleeping)
    {
        // Flush any residual sub-audible reverb/delay tails on sleep so next note NEVER wakes with a pop!
        fxRack.reset();
        fxIsSleeping = true;
    }

    float prevPeak = masterPeak.load(std::memory_order_relaxed);
    float newPeak = std::max(peak, prevPeak * 0.85f);
    if (newPeak < 1e-5f) newPeak = 0.0f;
    masterPeak.store(newPeak, std::memory_order_relaxed);
    activeVoiceCount.store(activeCnt, std::memory_order_relaxed);
}

void LarusSynthEngine::copyScopeData(std::array<float, kScopeSize>& dest) const noexcept
{
    int wp = scopeWritePos.load(std::memory_order_relaxed);
    for (int i = 0; i < kScopeSize; ++i)
    {
        size_t idx = static_cast<size_t>((wp + i) & (kScopeSize - 1));
        dest[static_cast<size_t>(i)] = 0.5f * (scopeBufferL[idx] + scopeBufferR[idx]);
    }
}

void LarusSynthEngine::copyScopeStereo(std::array<float, kScopeSize>& destL,
                                       std::array<float, kScopeSize>& destR) const noexcept
{
    int wp = scopeWritePos.load(std::memory_order_relaxed);
    for (int i = 0; i < kScopeSize; ++i)
    {
        size_t idx = static_cast<size_t>((wp + i) & (kScopeSize - 1));
        destL[static_cast<size_t>(i)] = scopeBufferL[idx];
        destR[static_cast<size_t>(i)] = scopeBufferR[idx];
    }
}

void LarusSynthEngine::startRecording()
{
    recordingActive.store(false, std::memory_order_release);
    const juce::SpinLock::ScopedLockType recSl(recAudioLock);
    recBufL.assign(static_cast<size_t>(kMaxRecSamples), 0.0f);
    recBufR.assign(static_cast<size_t>(kMaxRecSamples), 0.0f);
    recWritePos.store(0, std::memory_order_relaxed);
    recordingActive.store(true, std::memory_order_release);
}

juce::File LarusSynthEngine::stopRecordingAndExportWav()
{
    recordingActive.store(false, std::memory_order_release);

    std::vector<float> localL, localR;
    int n = 0;
    {
        const juce::SpinLock::ScopedLockType recSl(recAudioLock);
        n = juce::jlimit(0, static_cast<int>(std::min(recBufL.size(), recBufR.size())),
                         recWritePos.load(std::memory_order_acquire));
        if (n >= 64)
        {
            localL.assign(recBufL.begin(), recBufL.begin() + n);
            localR.assign(recBufR.begin(), recBufR.begin() + n);
        }
        // Release 3.07 MB recording buffer immediately back to the OS!
        std::vector<float>().swap(recBufL);
        std::vector<float>().swap(recBufR);
        recWritePos.store(0, std::memory_order_relaxed);
    }

    if (n < 64) return {};

    // Trim leading silence so dragged one-shots hit tight on the Ableton grid!
    int startIdx = 0;
    while (startIdx < n - 64 && std::abs(localL[static_cast<size_t>(startIdx)]) < 0.002f
                             && std::abs(localR[static_cast<size_t>(startIdx)]) < 0.002f)
        ++startIdx;

    int outLen = n - startIdx;
    if (outLen < 64) return {};

    auto outDir = juce::File::getSpecialLocation(juce::File::tempDirectory).getChildFile("LarusCaptures");
    outDir.createDirectory();
    auto wavFile = outDir.getChildFile("Larus_Bounce_" + juce::String(juce::Time::currentTimeMillis() % 100000) + ".wav");

    juce::WavAudioFormat wavFmt;
    if (auto stream = std::unique_ptr<juce::FileOutputStream>(wavFile.createOutputStream()))
    {
        stream->setPosition(0);
        stream->truncate();
        if (auto writer = std::unique_ptr<juce::AudioFormatWriter>(
                wavFmt.createWriterFor(stream.get(), sampleRate, 2, 24, {}, 0)))
        {
            stream.release(); // writer now owns stream
            juce::AudioBuffer<float> tmp(2, outLen);
            std::copy(localL.begin() + startIdx, localL.begin() + n, tmp.getWritePointer(0));
            std::copy(localR.begin() + startIdx, localR.begin() + n, tmp.getWritePointer(1));
            writer->writeFromAudioSampleBuffer(tmp, 0, outLen);
            writer->flush();

            const juce::SpinLock::ScopedLockType sl(recFileLock);
            lastRecordedWav = wavFile;
            return wavFile;
        }
    }
    return {};
}

} // namespace larus
