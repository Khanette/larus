#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace larus
{

LarusAudioProcessor::LarusAudioProcessor()
    : AudioProcessor(BusesProperties()
                         .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "LARUS_STATE", createParameterLayout())
{
    loadFactoryPreset(0);
    // Pre-populate Morph Slot A (Outrun Bass) and Slot B (Juno Warm Dream Pad) so XY Morph works immediately!
    morphSlotA = PresetManager::captureSnapshot(apvts);
    abSlotA = morphSlotA;

    const auto& all = FactoryPresets::getAll();
    if (all.size() > 5)
    {
        FactoryPresets::applyPreset(all[5], apvts, engine.getWavetableBank());
        morphSlotB = PresetManager::captureSnapshot(apvts);
        abSlotB = morphSlotB;
        FactoryPresets::applyPreset(all[0], apvts, engine.getWavetableBank());
    }
    for (auto& slot : midiCcParams)
        slot.store(nullptr, std::memory_order_relaxed);
    for (auto& d : pendingMidiCcDirty)
        d.store(false, std::memory_order_relaxed);
    loadMidiLearnConfig();
}

LarusAudioProcessor::~LarusAudioProcessor()
{
    cancelPendingUpdate();
}

void LarusAudioProcessor::flushPendingMidiCc()
{
    // Flush hardware MIDI CC -> APVTS updates safely on the Message Thread (zero host callback locks on audio thread!)
    for (int cc = 0; cc < 128; ++cc)
    {
        if (pendingMidiCcDirty[static_cast<size_t>(cc)].exchange(false, std::memory_order_acq_rel))
        {
            if (auto* target = midiCcParams[static_cast<size_t>(cc)].load(std::memory_order_acquire))
                target->setValueNotifyingHost(pendingMidiCcVal[static_cast<size_t>(cc)].load(std::memory_order_relaxed));
        }
    }
}

void LarusAudioProcessor::handleAsyncUpdate()
{
    flushPendingMidiCc();
    // Prepare lazy per-synth DSP pools off the audio thread if DAW automation switched synth_model directly!
    const int pm = engine.consumePendingModelPrepare();
    if (pm >= 0)
        engine.ensureModelResourcesPrepared(pm);
}

void LarusAudioProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    engine.prepare(sampleRate, samplesPerBlock);
}

void LarusAudioProcessor::releaseResources()
{
    engine.reset();
}

bool LarusAudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    return layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

void LarusAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    juce::ScopedNoDenormals noDenormals;

    keyboardState.processNextMidiBuffer(midiMessages, 0, buffer.getNumSamples(), true);

    // Process MIDI Learn & mapped Hardware MIDI CC -> APVTS parameters!
    // In MPE mode, preserve CC #74 (MPE Slide / Timbre) on member channels 2..16 for per-note expression!
    const bool mpeActive = (apvts.getRawParameterValue(ParamID::mpeEnabled)->load(std::memory_order_relaxed) >= 0.5f);
    if (!midiMessages.isEmpty())
    {
        for (const auto meta : midiMessages)
        {
            auto msg = meta.getMessage();
            if (msg.isController())
            {
                int cc = msg.getControllerNumber();
                int ch = msg.getChannel();
                if (mpeActive && cc == 74 && ch >= 2)
                    continue; // Reserve CC #74 on member channels for MPE per-note Slide!
                if (cc >= 0 && cc < 128 && cc != 1 && cc != 64 && cc != 120 && cc != 123)
                {
                    float normVal = static_cast<float>(msg.getControllerValue()) / 127.0f;
                    if (midiLearnWaiting.load(std::memory_order_acquire))
                    {
                        // 100% wait-free, zero-lock, zero-alloc audio-thread MIDI Learn capture!
                        if (auto* learnParam = pendingLearnParamPtr.load(std::memory_order_acquire))
                        {
                            for (int k = 0; k < 128; ++k)
                                if (midiCcParams[static_cast<size_t>(k)].load(std::memory_order_relaxed) == learnParam)
                                    midiCcParams[static_cast<size_t>(k)].store(nullptr, std::memory_order_release);
                            midiCcParams[static_cast<size_t>(cc)].store(learnParam, std::memory_order_release);
                            pendingLearnCapturedCc.store(cc, std::memory_order_release);
                        }
                        midiLearnWaiting.store(false, std::memory_order_release);
                    }
                    else
                    {
                        if (midiCcParams[static_cast<size_t>(cc)].load(std::memory_order_acquire) != nullptr)
                        {
                            pendingMidiCcVal[static_cast<size_t>(cc)].store(normVal, std::memory_order_relaxed);
                            pendingMidiCcDirty[static_cast<size_t>(cc)].store(true, std::memory_order_release);
                            triggerAsyncUpdate();
                        }
                    }
                }
            }
        }
    }

    double bpm = 120.0;
    double ppqPos = 0.0;
    bool hostPlaying = false;
    if (auto* ph = getPlayHead())
    {
        if (auto pos = ph->getPosition())
        {
            if (pos->getBpm().hasValue())         bpm = *pos->getBpm();
            if (pos->getPpqPosition().hasValue()) ppqPos = *pos->getPpqPosition();
            hostPlaying = pos->getIsPlaying();
        }
    }

    engine.renderBlock(buffer, midiMessages, apvts, bpm, ppqPos, hostPlaying);
    if (!engine.isModelResourceReady(getActiveSynthModel()))
        triggerAsyncUpdate();
}

juce::AudioProcessorEditor* LarusAudioProcessor::createEditor()
{
    return new LarusAudioProcessorEditor(*this);
}

int LarusAudioProcessor::getNumPrograms()
{
    return static_cast<int>(FactoryPresets::getAll().size());
}

int LarusAudioProcessor::getCurrentProgram()
{
    const juce::ScopedLock sl(metaLock);
    return currentPresetIdx;
}

void LarusAudioProcessor::setCurrentProgram(int index)
{
    loadFactoryPreset(index);
}

const juce::String LarusAudioProcessor::getProgramName(int index)
{
    const auto& all = FactoryPresets::getAll();
    if (index >= 0 && index < static_cast<int>(all.size()))
        return all[static_cast<size_t>(index)].name;
    return {};
}

void LarusAudioProcessor::changeProgramName(int, const juce::String&) {}

void LarusAudioProcessor::pushUndoSnapshot()
{
    undoStack.push_back(PresetManager::captureSnapshot(apvts));
    if (undoStack.size() > 16) undoStack.pop_front();
    redoStack.clear();
}

bool LarusAudioProcessor::undo()
{
    if (undoStack.empty()) return false;
    redoStack.push_back(PresetManager::captureSnapshot(apvts));
    auto prev = undoStack.back();
    undoStack.pop_back();
    PresetManager::restoreSnapshot(apvts, prev);
    return true;
}

bool LarusAudioProcessor::redo()
{
    if (redoStack.empty()) return false;
    undoStack.push_back(PresetManager::captureSnapshot(apvts));
    auto next = redoStack.back();
    redoStack.pop_back();
    PresetManager::restoreSnapshot(apvts, next);
    return true;
}

void LarusAudioProcessor::captureMorphSlotA()
{
    morphSlotA = PresetManager::captureSnapshot(apvts);
}

void LarusAudioProcessor::captureMorphSlotB()
{
    morphSlotB = PresetManager::captureSnapshot(apvts);
}

void LarusAudioProcessor::toggleABCompare()
{
    if (!abSlotBActive)
    {
        abSlotA = PresetManager::captureSnapshot(apvts);
        abSlotBActive = true;
        if (!abSlotB.empty())
            PresetManager::restoreSnapshot(apvts, abSlotB);
    }
    else
    {
        abSlotB = PresetManager::captureSnapshot(apvts);
        abSlotBActive = false;
        if (!abSlotA.empty())
            PresetManager::restoreSnapshot(apvts, abSlotA);
    }
}

void LarusAudioProcessor::applyXYMorph(float x, float y)
{
    PresetManager::applyXYMorph(apvts, morphSlotA, morphSlotB, x, y);
}

bool LarusAudioProcessor::assignModulation(int modSrc, int modDst, float defaultAmt)
{
    if (modSrc <= ModSrc_Off || modDst <= ModDst_None) return false;
    pushUndoSnapshot();

    // Update existing slot if same src->dst already exists
    int freeSlot = -1;
    for (int i = 1; i <= 8; ++i)
    {
        int curSrc = static_cast<int>(std::round(apvts.getRawParameterValue(ParamID::modSrc(i))->load()));
        int curDst = static_cast<int>(std::round(apvts.getRawParameterValue(ParamID::modDst(i))->load()));
        if (curSrc == modSrc && curDst == modDst)
        {
            if (auto* p = apvts.getParameter(ParamID::modAmt(i)))
                p->setValueNotifyingHost(p->convertTo0to1(defaultAmt));
            return true;
        }
        if (freeSlot < 0 && (curSrc == ModSrc_Off || curDst == ModDst_None))
            freeSlot = i;
    }

    int slot = (freeSlot > 0) ? freeSlot : 8;
    if (auto* ps = apvts.getParameter(ParamID::modSrc(slot))) ps->setValueNotifyingHost(ps->convertTo0to1(static_cast<float>(modSrc)));
    if (auto* pd = apvts.getParameter(ParamID::modDst(slot))) pd->setValueNotifyingHost(pd->convertTo0to1(static_cast<float>(modDst)));
    if (auto* pa = apvts.getParameter(ParamID::modAmt(slot))) pa->setValueNotifyingHost(pa->convertTo0to1(defaultAmt));
    return true;
}

void LarusAudioProcessor::panicAllNotesOff()
{
    keyboardState.reset();
    engine.requestAllNotesOff();
}

void LarusAudioProcessor::loadFactoryPreset(int index)
{
    const auto& all = FactoryPresets::getAll();
    if (index < 0 || index >= static_cast<int>(all.size())) return;

    panicAllNotesOff();
    pushUndoSnapshot();
    const auto& preset = all[static_cast<size_t>(index)];
    FactoryPresets::applyPreset(preset, apvts, engine.getWavetableBank());
    engine.ensureModelResourcesPrepared(getActiveSynthModel());

    const juce::ScopedLock sl(metaLock);
    currentPresetIdx = index;
    factoryPresetActive = true;
    currentPatchName = preset.name;
    currentPatchDesc = preset.description;
    macroNames       = preset.macroNames;
}

void LarusAudioProcessor::selectSynthModel(int modelIndex, bool loadClassicInit)
{
    int clamped = juce::jlimit(0, static_cast<int>(Model_Count) - 1, modelIndex);
    panicAllNotesOff();
    pushUndoSnapshot();

    if (clamped == Model_ModelV)
        engine.getChimeraVocal().ensureInitialized();
    engine.ensureModelResourcesPrepared(clamped);

    if (loadClassicInit)
    {
        // Reset cleanly & apply the authentic hardware init patch for this legendary synth!
        PresetData initP;
        const auto& prof = getSynthModelProfile(clamped);
        initP.name        = juce::String(prof.name) + " Init";
        initP.category    = prof.name;
        initP.description = prof.tagline;
        initP.params      = getClassicInitParams(clamped);
        FactoryPresets::applyPreset(initP, apvts, engine.getWavetableBank());

        const juce::ScopedLock sl(metaLock);
        factoryPresetActive = false;
        currentPatchName = initP.name;
        currentPatchDesc = initP.description;
        macroNames       = { "TONE", "MOD", "WARMTH", "SPACE" };
    }
    else
    {
        if (auto* p = apvts.getParameter(ParamID::synthModel))
            p->setValueNotifyingHost(p->convertTo0to1(static_cast<float>(clamped)));
    }
}

int LarusAudioProcessor::getActiveSynthModel() const noexcept
{
    if (auto* v = apvts.getRawParameterValue(ParamID::synthModel))
        return juce::jlimit(0, static_cast<int>(Model_Count) - 1, static_cast<int>(std::round(v->load(std::memory_order_relaxed))));
    return 0;
}

bool LarusAudioProcessor::applyAIPatchJson(const juce::var& json, juce::String& outName, juce::String& outDesc, bool preserveExistingState)
{
    if (!preserveExistingState)
        panicAllNotesOff();
    pushUndoSnapshot();
    // Save pre-AI state into A/B compare slot so user can instantly A/B compare old vs AI!
    if (!abSlotBActive) abSlotA = PresetManager::captureSnapshot(apvts);
    else abSlotB = PresetManager::captureSnapshot(apvts);

    bool ok = FactoryPresets::applyFromJson(json, apvts, engine.getWavetableBank(), outName, outDesc, preserveExistingState);
    if (ok)
    {
        const int activeSm = getActiveSynthModel();
        engine.ensureModelResourcesPrepared(activeSm);
        if (activeSm == Model_ModelV)
        {
            auto& chimera = engine.getChimeraVocal();
            chimera.ensureInitialized();

            // 1. Optional language ("lang": 0=TR, 1=EN, 2=ES, 3=FI or "tr"/"en"/"es"/"fi")
            int targetLang = chimera.getLang();
            auto langVar = json.getProperty("lang", juce::var());
            if (langVar.isInt() || langVar.isInt64() || langVar.isDouble())
                targetLang = juce::jlimit(0, 3, static_cast<int>(std::round(static_cast<double>(langVar))));
            else if (langVar.isString())
            {
                auto ls = langVar.toString().trim().toLowerCase();
                if (ls.startsWith("tr") || ls.contains("turk")) targetLang = 0;
                else if (ls.startsWith("en") || ls.contains("eng")) targetLang = 1;
                else if (ls.startsWith("es") || ls.contains("span")) targetLang = 2;
                else if (ls.startsWith("fi") || ls.contains("finn")) targetLang = 3;
            }

            // 2. Optional lyrics (Sing / Speak TTS modes)
            juce::String aiLyrics = json.getProperty("lyrics", "").toString().trim();
            if (aiLyrics.isNotEmpty())
                chimera.setLyrics(aiLyrics, targetLang);
            else if (langVar.isInt() || langVar.isInt64() || langVar.isDouble() || langVar.isString())
                chimera.setLyrics(chimera.getLyrics(), targetLang);

            // 3. Optional creature species (0=Songbird, 1=Seal, 2=Alligator, 3=Elephant, 4=Cat, 5=Whale)
            auto crVar = json.getProperty("creature_idx", juce::var());
            if (crVar.isVoid()) crVar = json.getProperty("creature", juce::var());
            if (crVar.isInt() || crVar.isInt64() || crVar.isDouble())
                chimera.setCreatureIndex(juce::jlimit(0, 5, static_cast<int>(std::round(static_cast<double>(crVar)))));
            else if (crVar.isString())
            {
                auto cs = crVar.toString().trim().toLowerCase();
                if (cs.contains("bird") || cs.contains("kus")) chimera.setCreatureIndex(0);
                else if (cs.contains("seal") || cs.contains("fok")) chimera.setCreatureIndex(1);
                else if (cs.contains("gator") || cs.contains("alli") || cs.contains("timsah")) chimera.setCreatureIndex(2);
                else if (cs.contains("eleph") || cs.contains("fil")) chimera.setCreatureIndex(3);
                else if (cs.contains("cat") || cs.contains("kedi") || cs.contains("meow")) chimera.setCreatureIndex(4);
                else if (cs.contains("whale") || cs.contains("balina")) chimera.setCreatureIndex(5);
            }

            // 4. Optional beatbox pattern (0..6) & auto-stop beatbox if mode != 3
            auto bpVar = json.getProperty("beat_preset", juce::var());
            if (bpVar.isInt() || bpVar.isInt64() || bpVar.isDouble())
                chimera.setBeatPreset(juce::jlimit(0, 6, static_cast<int>(std::round(static_cast<double>(bpVar)))));
            int mvMode = static_cast<int>(std::round(apvts.getRawParameterValue(ParamID::oscAWt)->load(std::memory_order_relaxed)));
            if (mvMode != 3 && chimera.isBeatPlaying())
                chimera.setBeatPlaying(false);
        }
        // Apply AI-drawn Custom MSEG LFO curves (customLfo1 / customLfo2 / customLfo3) -> sets LFO shape to 8 (Custom Draw)!
        for (int l = 0; l < 3; ++l)
        {
            juce::var lfoArr = json.getProperty("customLfo" + juce::String(l + 1), juce::var());
            if (lfoArr.isArray() && lfoArr.size() >= 2)
            {
                const int n = std::min(32, lfoArr.size());
                bool hasNegative = false;
                for (int i = 0; i < n; ++i)
                    if (static_cast<double>(lfoArr[i]) < -0.001) { hasNegative = true; break; }

                std::vector<CustomLfoCurve::Point> pts;
                pts.reserve(static_cast<size_t>(n));
                for (int i = 0; i < n; ++i)
                {
                    float raw = static_cast<float>(static_cast<double>(lfoArr[i]));
                    float y01 = hasNegative ? (juce::jlimit(-1.0f, 1.0f, raw) * 0.5f + 0.5f) : juce::jlimit(0.0f, 1.0f, raw);
                    float x01 = static_cast<float>(i) / static_cast<float>(n - 1);
                    pts.push_back({ x01, y01 });
                }
                engine.getCustomLfoCurve(l).setPoints(std::move(pts));
                if (auto* sp = apvts.getParameter(ParamID::lfoShape(l + 1)))
                    sp->setValueNotifyingHost(sp->convertTo0to1(8.0f));
            }
        }

        // Apply optional AI-designed 16-Step Sequence ("sequence" / "arp" / "arpSteps" / "steps") right inside main AI synth patch JSON!
        {
            juce::var seqVar = json.getProperty("sequence", juce::var());
            if (!seqVar.isObject()) seqVar = json.getProperty("arp", juce::var());
            juce::var stepsVar = seqVar.isObject() ? seqVar.getProperty("steps", juce::var()) : juce::var();
            if (!stepsVar.isArray()) stepsVar = json.getProperty("arpSteps", juce::var());
            if (!stepsVar.isArray()) stepsVar = json.getProperty("steps", juce::var());

            const bool hasStepsArr = (stepsVar.isArray() && stepsVar.size() > 0);
            const bool hasExplicitArpMode = (seqVar.isObject() && seqVar.hasProperty("arp_mode")
                                             && static_cast<int>(seqVar.getProperty("arp_mode", 5)) < 5);
            if (hasStepsArr || hasExplicitArpMode)
            {
                auto setSeqP = [&](const char* pid, const char* key)
                {
                    if (seqVar.isObject() && seqVar.hasProperty(key))
                    {
                        if (auto* p = apvts.getParameter(pid))
                        {
                            float v = static_cast<float>(static_cast<double>(seqVar.getProperty(key, 0.0)));
                            p->setValueNotifyingHost(juce::jlimit(0.0f, 1.0f, p->convertTo0to1(v)));
                        }
                    }
                };
                if (auto* p = apvts.getParameter(ParamID::arpOn)) p->setValueNotifyingHost(1.0f);
                setSeqP(ParamID::arpMode,    "arp_mode");
                setSeqP(ParamID::arpRate,    "arp_rate");
                setSeqP(ParamID::arpOctaves, "arp_octaves");
                setSeqP(ParamID::arpGate,    "arp_gate");
                setSeqP(ParamID::arpSwing,   "arp_swing");
                setSeqP(ParamID::chordMode,  "chord_mode");
                setSeqP(ParamID::scaleLock,  "scale_lock");
                setSeqP(ParamID::scaleRoot,  "scale_root");

                if (stepsVar.isArray())
                {
                    for (int i = 0; i < std::min(ArpChordEngine::kNumSteps, stepsVar.size()); ++i)
                    {
                        auto s = stepsVar[i];
                        if (!s.isObject()) continue;
                        ArpChordEngine::Step st;
                        st.active         = static_cast<bool>(s.getProperty("active", true));
                        st.semitoneOffset = juce::jlimit(-12, 12, static_cast<int>(s.getProperty("semi", 0)));
                        st.velocity       = juce::jlimit(0.15f, 1.0f, static_cast<float>(static_cast<double>(s.getProperty("vel", 0.85))));
                        st.accent         = static_cast<bool>(s.getProperty("accent", false));
                        st.slide          = static_cast<bool>(s.getProperty("slide", false));
                        engine.getArpEngine().setStep(i, st);
                    }
                }
            }
        }

        const juce::ScopedLock sl(metaLock);
        if (!preserveExistingState)
            factoryPresetActive = false;
        currentPatchName = outName;
        currentPatchDesc = outDesc;
        if (!preserveExistingState)
            macroNames = { "MACRO 1", "MACRO 2", "MACRO 3", "MACRO 4" };
        auto mNames = json.getProperty("macroNames", juce::var());
        if (mNames.isArray())
        {
            for (int i = 0; i < std::min(4, mNames.size()); ++i)
            {
                juce::String mn = mNames[i].toString().trim().toUpperCase().substring(0, 10);
                if (mn.isNotEmpty())
                    macroNames[static_cast<size_t>(i)] = mn;
            }
        }
    }
    return ok;
}

void LarusAudioProcessor::clearModulationsForDest(int modDst)
{
    if (modDst <= ModDst_None) return;
    for (int i = 1; i <= 8; ++i)
    {
        int dst = static_cast<int>(std::round(apvts.getRawParameterValue(ParamID::modDst(i))->load()));
        if (dst == modDst)
        {
            if (auto* p = apvts.getParameter(ParamID::modSrc(i))) p->setValueNotifyingHost(0.0f);
            if (auto* p = apvts.getParameter(ParamID::modDst(i))) p->setValueNotifyingHost(0.0f);
            if (auto* p = apvts.getParameter(ParamID::modAmt(i))) p->setValueNotifyingHost(p->convertTo0to1(0.0f));
        }
    }
}

void LarusAudioProcessor::mutatePatch(float amount01)
{
    pushUndoSnapshot();
    PresetManager::mutateCurrentPatch(apvts, amount01);
}

void LarusAudioProcessor::hybridizeMorphSlots()
{
    if (morphSlotA.empty() || morphSlotB.empty()) return;
    pushUndoSnapshot();
    PresetManager::hybridizeSlots(apvts, morphSlotA, morphSlotB);
}

juce::String LarusAudioProcessor::getMacroName(int idx) const
{
    if (idx < 0 || idx >= 4) return "MACRO";
    const juce::ScopedLock sl(metaLock);
    return macroNames[static_cast<size_t>(idx)];
}

void LarusAudioProcessor::setMacroName(int idx, const juce::String& name)
{
    if (idx < 0 || idx >= 4) return;
    const juce::ScopedLock sl(metaLock);
    macroNames[static_cast<size_t>(idx)] = name.trim().isNotEmpty() ? name.trim().toUpperCase().substring(0, 10)
                                                                    : ("MACRO " + juce::String(idx + 1));
}

void LarusAudioProcessor::startMidiLearn(const juce::String& paramId)
{
    auto* paramPtr = paramId.isNotEmpty() ? apvts.getParameter(paramId) : nullptr;
    const juce::SpinLock::ScopedLockType sl(midiLearnLock);
    pendingLearnParamId = (paramPtr != nullptr) ? paramId : juce::String();
    pendingLearnParamPtr.store(paramPtr, std::memory_order_release);
    pendingLearnCapturedCc.store(-1, std::memory_order_release);
    midiLearnWaiting.store(paramPtr != nullptr, std::memory_order_release);
}

void LarusAudioProcessor::cancelMidiLearn()
{
    const juce::SpinLock::ScopedLockType sl(midiLearnLock);
    midiLearnWaiting.store(false, std::memory_order_release);
    pendingLearnParamPtr.store(nullptr, std::memory_order_release);
    pendingLearnCapturedCc.store(-1, std::memory_order_release);
    pendingLearnParamId.clear();
}

void LarusAudioProcessor::clearMidiLearnForParam(const juce::String& paramId)
{
    commitPendingMidiLearn();
    auto* paramPtr = paramId.isNotEmpty() ? apvts.getParameter(paramId) : nullptr;
    {
        const juce::SpinLock::ScopedLockType sl(midiLearnLock);
        for (int k = 0; k < 128; ++k)
        {
            if (midiCcParamIds[static_cast<size_t>(k)] == paramId
                || (paramPtr != nullptr && midiCcParams[static_cast<size_t>(k)].load(std::memory_order_relaxed) == paramPtr))
            {
                midiCcParamIds[static_cast<size_t>(k)].clear();
                midiCcParams[static_cast<size_t>(k)].store(nullptr, std::memory_order_release);
            }
        }
    }
    saveMidiLearnConfig();
}

bool LarusAudioProcessor::commitPendingMidiLearn()
{
    const int cc = pendingLearnCapturedCc.exchange(-1, std::memory_order_acq_rel);
    if (cc < 0 || cc >= 128) return false;
    bool changed = false;
    {
        const juce::SpinLock::ScopedLockType sl(midiLearnLock);
        if (pendingLearnParamId.isNotEmpty())
        {
            for (int k = 0; k < 128; ++k)
                if (midiCcParamIds[static_cast<size_t>(k)] == pendingLearnParamId)
                    midiCcParamIds[static_cast<size_t>(k)].clear();
            midiCcParamIds[static_cast<size_t>(cc)] = pendingLearnParamId;
            pendingLearnParamId.clear();
            pendingLearnParamPtr.store(nullptr, std::memory_order_release);
            changed = true;
        }
    }
    if (changed) saveMidiLearnConfig();
    return changed;
}

int LarusAudioProcessor::getMidiLearnCCForParam(const juce::String& paramId) const
{
    const juce::SpinLock::ScopedLockType sl(midiLearnLock);
    const int capCc = pendingLearnCapturedCc.load(std::memory_order_acquire);
    if (capCc >= 0 && capCc < 128 && pendingLearnParamId == paramId)
        return capCc;
    for (int k = 0; k < 128; ++k)
        if (midiCcParamIds[static_cast<size_t>(k)] == paramId)
            return k;
    return -1;
}

juce::String LarusAudioProcessor::getMidiLearnPendingParam() const
{
    if (!midiLearnWaiting.load(std::memory_order_acquire))
        return {};
    const juce::SpinLock::ScopedLockType sl(midiLearnLock);
    return pendingLearnParamId;
}

static juce::File getMidiLearnConfigFile()
{
    auto dir = juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory).getChildFile("Larus");
    dir.createDirectory();
    return dir.getChildFile("midi_learn.json");
}

void LarusAudioProcessor::saveMidiLearnConfig()
{
    auto* obj = new juce::DynamicObject();
    {
        const juce::SpinLock::ScopedLockType sl(midiLearnLock);
        for (int k = 0; k < 128; ++k)
            if (midiCcParamIds[static_cast<size_t>(k)].isNotEmpty())
                obj->setProperty(juce::String(k), midiCcParamIds[static_cast<size_t>(k)]);
    }
    getMidiLearnConfigFile().replaceWithText(juce::JSON::toString(juce::var(obj), true));
}

void LarusAudioProcessor::loadMidiLearnConfig()
{
    auto f = getMidiLearnConfigFile();
    if (!f.existsAsFile()) return;
    auto parsed = juce::JSON::parse(f.loadFileAsString());
    if (auto* obj = parsed.getDynamicObject())
    {
        const juce::SpinLock::ScopedLockType sl(midiLearnLock);
        for (const auto& prop : obj->getProperties())
        {
            int cc = prop.name.toString().getIntValue();
            juce::String pid = prop.value.toString();
            if (cc >= 0 && cc < 128 && pid.isNotEmpty())
            {
                if (auto* p = apvts.getParameter(pid))
                {
                    midiCcParamIds[static_cast<size_t>(cc)] = pid;
                    midiCcParams[static_cast<size_t>(cc)].store(p, std::memory_order_release);
                }
            }
        }
    }
}

bool LarusAudioProcessor::applyAIArpJson(const juce::var& json, juce::String& outName)
{
    if (!json.isObject()) return false;
    outName = json.getProperty("name", "AI Arp Pattern").toString();

    auto setP = [&](const char* id, const char* key)
    {
        if (json.hasProperty(key))
        {
            if (auto* p = apvts.getParameter(id))
            {
                float v = static_cast<float>(static_cast<double>(json.getProperty(key, 0.0)));
                p->setValueNotifyingHost(juce::jlimit(0.0f, 1.0f, p->convertTo0to1(v)));
            }
        }
    };
    if (auto* p = apvts.getParameter(ParamID::arpOn)) p->setValueNotifyingHost(1.0f);
    setP(ParamID::arpMode,    "arp_mode");
    setP(ParamID::arpRate,    "arp_rate");
    setP(ParamID::arpOctaves, "arp_octaves");
    setP(ParamID::arpGate,    "arp_gate");
    setP(ParamID::arpSwing,   "arp_swing");
    setP(ParamID::chordMode,  "chord_mode");
    setP(ParamID::scaleLock,  "scale_lock");
    setP(ParamID::scaleRoot,  "scale_root");

    auto stepsVar = json.getProperty("steps", juce::var());
    if (stepsVar.isArray())
    {
        for (int i = 0; i < std::min(ArpChordEngine::kNumSteps, stepsVar.size()); ++i)
        {
            auto s = stepsVar[i];
            if (!s.isObject()) continue;
            ArpChordEngine::Step st;
            st.active         = static_cast<bool>(s.getProperty("active", true));
            st.semitoneOffset = juce::jlimit(-12, 12, static_cast<int>(s.getProperty("semi", 0)));
            st.velocity       = juce::jlimit(0.15f, 1.0f, static_cast<float>(static_cast<double>(s.getProperty("vel", 0.85))));
            st.accent         = static_cast<bool>(s.getProperty("accent", false));
            st.slide          = static_cast<bool>(s.getProperty("slide", false));
            engine.getArpEngine().setStep(i, st);
        }
        return true;
    }
    return false;
}

bool LarusAudioProcessor::saveUserPreset(const juce::String& name, const juce::String& category, const juce::String& tags)
{
    return PresetManager::saveUserPreset(name, category, tags, getCurrentPatchDescription(),
                                         false, apvts, engine.getWavetableBank(), engine.getArpEngine());
}

bool LarusAudioProcessor::loadUserPreset(const juce::File& file, juce::String& outName, juce::String& outDesc)
{
    panicAllNotesOff();
    pushUndoSnapshot();
    bool ok = PresetManager::loadUserPreset(file, apvts, engine.getWavetableBank(), engine.getArpEngine(), outName, outDesc);
    if (ok)
    {
        const int activeSm = getActiveSynthModel();
        if (activeSm == Model_ModelV)
            engine.getChimeraVocal().ensureInitialized();
        engine.ensureModelResourcesPrepared(activeSm);

        const juce::ScopedLock sl(metaLock);
        factoryPresetActive = false; // user preset loaded -> top-bar shows the user patch name
        currentPatchName = outName;
        currentPatchDesc = outDesc;
        macroNames = { "MACRO 1", "MACRO 2", "MACRO 3", "MACRO 4" };
    }
    return ok;
}

juce::String LarusAudioProcessor::exportCurrentPatchJson()
{
    return juce::JSON::toString(
        FactoryPresets::serializeCurrentStateToJson(apvts, engine.getWavetableBank(), getCurrentPatchName()),
        false);
}

juce::String LarusAudioProcessor::getCurrentPatchName() const
{
    const juce::ScopedLock sl(metaLock);
    return currentPatchName;
}

juce::String LarusAudioProcessor::getCurrentPatchDescription() const
{
    const juce::ScopedLock sl(metaLock);
    return currentPatchDesc;
}

void LarusAudioProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    {
        const juce::ScopedLock sl(metaLock);
        state.setProperty("patchName", currentPatchName, nullptr);
        state.setProperty("patchDesc", currentPatchDesc, nullptr);
        state.setProperty("factoryPresetActive", factoryPresetActive, nullptr);
        state.setProperty("currentPresetIdx", currentPresetIdx, nullptr);
        for (int m = 0; m < 4; ++m)
            state.setProperty("macroName" + juce::String(m), macroNames[static_cast<size_t>(m)], nullptr);
    }

    // Persist Custom Draw MSEG LFO curves (LFO 1..3) in DAW project state!
    for (int l = 0; l < 3; ++l)
    {
        const auto pts = engine.getCustomLfoCurve(l).getPoints();
        juce::StringArray ptToks;
        for (const auto& pt : pts)
            ptToks.add(juce::String(pt.x, 4) + ":" + juce::String(pt.y, 4));
        state.setProperty("customLfo" + juce::String(l), ptToks.joinIntoString(";"), nullptr);
    }

    auto vecToCsv = [](const std::vector<float>& v)
    {
        juce::StringArray arr;
        for (float f : v) arr.add(juce::String(f, 4));
        return arr.joinIntoString(",");
    };
    state.setProperty("customAStart", vecToCsv(engine.getWavetableBank().getCustomHarmonicsStart(0)), nullptr);
    state.setProperty("customAEnd",   vecToCsv(engine.getWavetableBank().getCustomHarmonicsEnd(0)), nullptr);
    state.setProperty("customBStart", vecToCsv(engine.getWavetableBank().getCustomHarmonicsStart(1)), nullptr);
    state.setProperty("customBEnd",   vecToCsv(engine.getWavetableBank().getCustomHarmonicsEnd(1)), nullptr);

    // Persist 16-Step Sequencer pattern (active, semi, vel, accent, slide) in DAW project state!
    {
        auto steps = engine.getArpEngine().getSteps();
        juce::StringArray stepToks;
        for (const auto& st : steps)
            stepToks.add(juce::String(st.active ? 1 : 0) + ":" + juce::String(st.semitoneOffset) + ":"
                       + juce::String(st.velocity, 3) + ":" + juce::String(st.accent ? 1 : 0) + ":"
                       + juce::String(st.slide ? 1 : 0));
        state.setProperty("arpSteps", stepToks.joinIntoString(";"), nullptr);
    }

    // Persist Model V (CHIMERA Vocal) lyrics, language, creature & beatbox preset in DAW project state!
    const auto& chv = engine.getChimeraVocal();
    state.setProperty("chimeraLyrics",     chv.getLyrics(), nullptr);
    state.setProperty("chimeraLang",       chv.getLang(), nullptr);
    state.setProperty("chimeraCreature",   chv.getCreatureIndex(), nullptr);
    state.setProperty("chimeraBeatPreset", chv.getBeatPreset(), nullptr);

    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    copyXmlToBinary(*xml, destData);
}

void LarusAudioProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xml(getXmlFromBinary(data, sizeInBytes));
    if (xml && xml->hasTagName(apvts.state.getType()))
    {
        panicAllNotesOff();
        auto tree = juce::ValueTree::fromXml(*xml);
        apvts.replaceState(tree);

        const int activeSm = getActiveSynthModel();
        if (activeSm == Model_ModelV)
            engine.getChimeraVocal().ensureInitialized();
        engine.ensureModelResourcesPrepared(activeSm);
        {
            const juce::ScopedLock sl(metaLock);
            currentPatchName = tree.getProperty("patchName", "Loaded Patch").toString();
            currentPatchDesc = tree.getProperty("patchDesc", "").toString();
            factoryPresetActive = static_cast<bool>(tree.getProperty("factoryPresetActive", false));
            if (tree.hasProperty("currentPresetIdx"))
                currentPresetIdx = static_cast<int>(tree.getProperty("currentPresetIdx", 0));
            for (int m = 0; m < 4; ++m)
            {
                const juce::String key = "macroName" + juce::String(m);
                if (tree.hasProperty(key))
                    macroNames[static_cast<size_t>(m)] = tree.getProperty(key, "MACRO " + juce::String(m + 1)).toString();
                else
                    macroNames[static_cast<size_t>(m)] = "MACRO " + juce::String(m + 1);
            }
        }

        // Restore Custom Draw MSEG LFO curves (LFO 1..3) from DAW project state!
        for (int l = 0; l < 3; ++l)
        {
            const juce::String key = "customLfo" + juce::String(l);
            if (tree.hasProperty(key))
            {
                juce::StringArray ptToks;
                ptToks.addTokens(tree.getProperty(key, "").toString(), ";", "");
                std::vector<CustomLfoCurve::Point> pts;
                for (const auto& tok : ptToks)
                {
                    juce::StringArray xy;
                    xy.addTokens(tok, ":", "");
                    if (xy.size() >= 2)
                        pts.push_back({ juce::jlimit(0.0f, 1.0f, xy[0].getFloatValue()),
                                        juce::jlimit(0.0f, 1.0f, xy[1].getFloatValue()) });
                }
                if (pts.size() >= 2)
                    engine.getCustomLfoCurve(l).setPoints(std::move(pts));
            }
        }

        auto csvToVec = [](const juce::String& csv)
        {
            std::vector<float> v;
            juce::StringArray tokens;
            tokens.addTokens(csv, ",", "");
            for (const auto& t : tokens)
                if (t.isNotEmpty()) v.push_back(t.getFloatValue());
            return v;
        };
        auto a0 = csvToVec(tree.getProperty("customAStart", "").toString());
        auto a1 = csvToVec(tree.getProperty("customAEnd", "").toString());
        if (!a0.empty()) engine.getWavetableBank().setCustomHarmonics(0, a0, a1.empty() ? a0 : a1);

        auto b0 = csvToVec(tree.getProperty("customBStart", "").toString());
        auto b1 = csvToVec(tree.getProperty("customBEnd", "").toString());
        if (!b0.empty()) engine.getWavetableBank().setCustomHarmonics(1, b0, b1.empty() ? b0 : b1);

        // Restore 16-Step Sequencer pattern from DAW project state!
        if (tree.hasProperty("arpSteps"))
        {
            juce::StringArray stepToks;
            stepToks.addTokens(tree.getProperty("arpSteps", "").toString(), ";", "");
            for (int i = 0; i < std::min(ArpChordEngine::kNumSteps, stepToks.size()); ++i)
            {
                juce::StringArray f;
                f.addTokens(stepToks[i], ":", "");
                if (f.size() >= 4)
                {
                    ArpChordEngine::Step st;
                    st.active         = (f[0].getIntValue() != 0);
                    st.semitoneOffset = juce::jlimit(-12, 12, f[1].getIntValue());
                    st.velocity       = juce::jlimit(0.15f, 1.0f, f[2].getFloatValue());
                    st.accent         = (f[3].getIntValue() != 0);
                    st.slide          = (f.size() >= 5) ? (f[4].getIntValue() != 0) : false;
                    engine.getArpEngine().setStep(i, st);
                }
            }
        }

        // Restore Model V (CHIMERA Vocal) lyrics, language, creature & beatbox preset cleanly!
        auto& chv = engine.getChimeraVocal();
        if (tree.hasProperty("chimeraLyrics") || tree.hasProperty("chimeraLang"))
        {
            juce::String lyr = tree.getProperty("chimeraLyrics", chv.getLyrics()).toString();
            int lng = static_cast<int>(tree.getProperty("chimeraLang", chv.getLang()));
            chv.setLyrics(lyr, lng);
        }
        if (tree.hasProperty("chimeraCreature"))
            chv.setCreatureIndex(static_cast<int>(tree.getProperty("chimeraCreature", 0)));
        if (tree.hasProperty("chimeraBeatPreset"))
            chv.setBeatPreset(static_cast<int>(tree.getProperty("chimeraBeatPreset", 0)));
    }
}

} // namespace larus

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new larus::LarusAudioProcessor();
}
