#pragma once
#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_audio_processors/juce_audio_processors.h>
#include "Parameters.h"
#include <array>
#include <vector>
#include <atomic>
#include <algorithm>
#include <cmath>

namespace larus
{

// Built-in Synthwave Arpeggiator + 16-Step Pattern Sequencer + Chord Memory + Scale Lock!
class ArpChordEngine
{
public:
    static constexpr int kNumSteps = 16;

    struct Step
    {
        bool active = true;
        int semitoneOffset = 0; // -12..+12
        float velocity = 0.85f; // 0.2..1.0
        bool accent = false;
        bool slide = false;     // Legato overlap / TB-303 portamento tie into next step!
    };

    ArpChordEngine()
    {
        rawToQuantizedArp.fill(-1);
        loadPresetOutrun();
    }

    void prepare(double sr)
    {
        sampleRate = std::max(8000.0, sr);
        reset();
    }

    void reset()
    {
        heldNotes.clear();
        activeOutputNotes.clear();
        pendingStrumNotes.clear();
        for (auto& nc : activeNoteChords) nc.clear();
        activeNoteChordCount = 0;
        rawToQuantizedArp.fill(-1);
        stepCounter = 0;
        samplesUntilNextStep = 0.0;
        currentStepSlide = false;
        wasArpOn = false;
        currentPlayStep.store(-1, std::memory_order_relaxed);
    }

    // Lock-free wait-free double-buffered step access (UI writes inactive buffer & atomically swaps; audio thread NEVER locks!)
    void setStep(int idx, const Step& s)
    {
        if (idx < 0 || idx >= kNumSteps) return;
        const juce::SpinLock::ScopedLockType sl(stepLock);
        const int cur = activeStepBuf.load(std::memory_order_relaxed);
        const int nxt = 1 - cur;
        stepBufs[static_cast<size_t>(nxt)] = stepBufs[static_cast<size_t>(cur)];
        stepBufs[static_cast<size_t>(nxt)][static_cast<size_t>(idx)] = s;
        activeStepBuf.store(nxt, std::memory_order_release);
    }

    std::array<Step, kNumSteps> getSteps() const noexcept
    {
        return stepBufs[static_cast<size_t>(activeStepBuf.load(std::memory_order_acquire))];
    }

    int getCurrentPlayStep() const noexcept { return currentPlayStep.load(std::memory_order_relaxed); }

    void loadPresetOutrun()
    {
        const juce::SpinLock::ScopedLockType sl(stepLock);
        const int nxt = 1 - activeStepBuf.load(std::memory_order_relaxed);
        static constexpr int offs[16] = { 0, 0, 12, 0, 0, 0, 10, 0, 0, 0, 12, 0, 7, 0, 10, 12 };
        for (int i = 0; i < kNumSteps; ++i)
            stepBufs[static_cast<size_t>(nxt)][static_cast<size_t>(i)] = { true, offs[i], (i % 4 == 0) ? 0.95f : 0.72f, (i % 4 == 0) };
        activeStepBuf.store(nxt, std::memory_order_release);
    }

    void loadPresetDreamArp()
    {
        const juce::SpinLock::ScopedLockType sl(stepLock);
        const int nxt = 1 - activeStepBuf.load(std::memory_order_relaxed);
        static constexpr int offs[16] = { 0, 3, 7, 12, 7, 3, 10, 12, 0, 5, 7, 12, 15, 12, 7, 5 };
        for (int i = 0; i < kNumSteps; ++i)
            stepBufs[static_cast<size_t>(nxt)][static_cast<size_t>(i)] = { true, offs[i], 0.80f, (i == 0 || i == 8) };
        activeStepBuf.store(nxt, std::memory_order_release);
    }

    void loadPresetAcidSeq()
    {
        const juce::SpinLock::ScopedLockType sl(stepLock);
        const int nxt = 1 - activeStepBuf.load(std::memory_order_relaxed);
        static constexpr bool act[16] = { 1, 0, 1, 1, 0, 1, 1, 0, 1, 1, 0, 1, 1, 0, 1, 1 };
        static constexpr int offs[16] = { 0, 0, 12, 0, 0, 3, 0, 0, 7, 0, 0, 10, 12, 0, 5, 3 };
        static constexpr bool sld[16] = { 0, 0, 1, 0, 0, 1, 0, 0, 0, 1, 0, 0, 1, 0, 0, 0 };
        for (int i = 0; i < kNumSteps; ++i)
            stepBufs[static_cast<size_t>(nxt)][static_cast<size_t>(i)] = { act[i], offs[i], (i % 3 == 0) ? 0.95f : 0.72f, (i % 3 == 0), sld[i] };
        activeStepBuf.store(nxt, std::memory_order_release);
    }

    void loadPresetBerlin8()
    {
        const juce::SpinLock::ScopedLockType sl(stepLock);
        const int nxt = 1 - activeStepBuf.load(std::memory_order_relaxed);
        static constexpr int offs[16] = { 0, 7, 12, 7, 3, 7, 10, 7, 0, 7, 12, 10, 7, 5, 3, -2 };
        for (int i = 0; i < kNumSteps; ++i)
            stepBufs[static_cast<size_t>(nxt)][static_cast<size_t>(i)] = { true, offs[i], (i % 4 == 0) ? 0.92f : 0.76f, (i == 0 || i == 8 || i == 11), (i == 2 || i == 10) };
        activeStepBuf.store(nxt, std::memory_order_release);
    }

    void loadPresetTechnoFm()
    {
        const juce::SpinLock::ScopedLockType sl(stepLock);
        const int nxt = 1 - activeStepBuf.load(std::memory_order_relaxed);
        static constexpr bool act[16] = { 1, 0, 1, 1, 0, 1, 0, 1, 1, 0, 1, 0, 1, 1, 0, 1 };
        static constexpr int offs[16] = { 0, 0, 0, 3, 0, 7, 0, 0, 0, 0, 10, 0, 7, 3, 0, -2 };
        static constexpr bool acc[16] = { 1, 0, 0, 1, 0, 0, 0, 0, 1, 0, 1, 0, 0, 0, 0, 1 };
        static constexpr bool sld[16] = { 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0 };
        for (int i = 0; i < kNumSteps; ++i)
            stepBufs[static_cast<size_t>(nxt)][static_cast<size_t>(i)] = { act[i], offs[i], acc[i] ? 0.96f : 0.74f, acc[i], sld[i] };
        activeStepBuf.store(nxt, std::memory_order_release);
    }

    static int quantizeToScale(int midiNote, int scaleIdx, int rootPc) noexcept
    {
        if (scaleIdx <= 0) return juce::jlimit(0, 127, midiNote);
        static constexpr uint16_t scaleMasks[7] = {
            0x0FFF, // 0: Off
            0x05AD, // 1: Minor (0,2,3,5,7,8,10)
            0x0AB5, // 2: Major (0,2,4,5,7,9,11)
            0x06AD, // 3: Dorian (0,2,3,5,7,9,10)
            0x05AB, // 4: Phrygian (0,1,3,5,7,8,10)
            0x04A9, // 5: Pentatonic Min (0,3,5,7,10)
            0x09AD  // 6: Harmonic Min (0,2,3,5,7,8,11)
        };
        uint16_t mask = scaleMasks[juce::jlimit(0, 6, scaleIdx)];
        int rel = ((midiNote - rootPc) % 12 + 12) % 12;
        if ((mask & (1u << rel)) != 0) return juce::jlimit(0, 127, midiNote);

        // Snap to nearest in-scale semitone
        for (int d = 1; d <= 6; ++d)
        {
            if ((mask & (1u << ((rel + d) % 12))) != 0) return juce::jlimit(0, 127, midiNote + d);
            if ((mask & (1u << ((rel - d + 12) % 12))) != 0) return juce::jlimit(0, 127, midiNote - d);
        }
        return juce::jlimit(0, 127, midiNote);
    }

    // Zero-allocation fixed-capacity list for 100% realtime-safe audio-thread MIDI processing!
    template <typename T, size_t Cap>
    struct FixedList
    {
        std::array<T, Cap> data {};
        size_t count = 0;

        bool empty() const noexcept { return count == 0; }
        size_t size() const noexcept { return count; }
        void clear() noexcept { count = 0; }
        T* begin() noexcept { return data.data(); }
        T* end() noexcept { return data.data() + count; }
        const T* begin() const noexcept { return data.data(); }
        const T* end() const noexcept { return data.data() + count; }
        T& operator[](size_t i) noexcept { return data[i]; }
        const T& operator[](size_t i) const noexcept { return data[i]; }
        const T& front() const noexcept { return data[0]; }
        void push_back(const T& v) noexcept { if (count < Cap) data[count++] = v; }
        bool contains(const T& v) const noexcept
        {
            for (size_t i = 0; i < count; ++i)
                if (data[i] == v) return true;
            return false;
        }
        void removeValue(const T& v) noexcept
        {
            size_t w = 0;
            for (size_t r = 0; r < count; ++r)
                if (!(data[r] == v)) data[w++] = data[r];
            count = w;
        }
    };

    static FixedList<int, 8> expandChord(int baseNote, int chordModeIdx, int scaleIdx, int scaleRoot) noexcept
    {
        FixedList<int, 8> out;
        auto push = [&](int semi) noexcept
        {
            int n = quantizeToScale(baseNote + semi, scaleIdx, scaleRoot);
            if (!out.contains(n))
                out.push_back(n);
        };
        push(0);
        switch (chordModeIdx)
        {
            case 1: push(7); break;                                  // Power 5th
            case 2: push(3); push(7); break;                         // Minor
            case 3: push(4); push(7); break;                         // Major
            case 4: push(3); push(7); push(10); break;               // Minor 7
            case 5: push(4); push(7); push(11); break;               // Major 7
            case 6: push(3); push(7); push(10); push(14); break;     // Minor 9
            case 7: push(2); push(7); break;                         // Sus2
            case 8: push(7); push(12); push(19); break;              // Synthwave Oct+5
            default: break;
        }
        return out;
    }

    // Transforms incoming MIDI buffer through Scale Lock, Chord Mode, and Arp/Step Sequencer (ZERO audio-thread heap allocs!)
    void processMidi(juce::MidiBuffer& midi,
                     int numSamples,
                     juce::AudioProcessorValueTreeState& apvts,
                     double bpm)
    {
        if (boundApvts != &apvts)
        {
            boundApvts   = &apvts;
            pArpOn       = apvts.getRawParameterValue(ParamID::arpOn);
            pArpMode     = apvts.getRawParameterValue(ParamID::arpMode);
            pArpRate     = apvts.getRawParameterValue(ParamID::arpRate);
            pArpOctaves  = apvts.getRawParameterValue(ParamID::arpOctaves);
            pArpGate     = apvts.getRawParameterValue(ParamID::arpGate);
            pArpSwing    = apvts.getRawParameterValue(ParamID::arpSwing);
            pChordMode   = apvts.getRawParameterValue(ParamID::chordMode);
            pChordStrum  = apvts.getRawParameterValue(ParamID::chordStrum);
            pArpHumanize = apvts.getRawParameterValue(ParamID::arpHumanize);
            pScaleLock   = apvts.getRawParameterValue(ParamID::scaleLock);
            pScaleRoot   = apvts.getRawParameterValue(ParamID::scaleRoot);
        }
        auto getF = [](std::atomic<float>* p) noexcept -> float { return p ? p->load(std::memory_order_relaxed) : 0.0f; };

        const bool arpOn     = getF(pArpOn) >= 0.5f;
        const int arpMode    = static_cast<int>(std::round(getF(pArpMode)));
        const int arpRate    = static_cast<int>(std::round(getF(pArpRate)));
        const int arpOcts    = juce::jlimit(1, 4, static_cast<int>(std::round(getF(pArpOctaves))));
        const float arpGate  = juce::jlimit(0.10f, 0.98f, getF(pArpGate));
        const float arpSwing = juce::jlimit(0.0f, 0.50f, getF(pArpSwing));
        const int chordMode  = static_cast<int>(std::round(getF(pChordMode)));
        const float strumMs  = juce::jlimit(0.0f, 80.0f, getF(pChordStrum));
        const float humanize = juce::jlimit(0.0f, 1.0f, getF(pArpHumanize));
        const int scaleLock  = static_cast<int>(std::round(getF(pScaleLock)));
        const int scaleRoot  = static_cast<int>(std::round(getF(pScaleRoot)));

        const int strumStepSamples = static_cast<int>(strumMs * 0.001 * sampleRate);
        auto randSigned = [&]() noexcept -> float
        {
            rngState = rngState * 1664525u + 1013904223u;
            return (static_cast<float>(rngState & 0x00FFFFFFu) / 8388608.0f) - 1.0f;
        };

        // Fast pass-through if Arp, Chord, Scale, pending strum queue, and active expanded chords are all inactive
        if (!arpOn && chordMode == 0 && scaleLock == 0 && pendingStrumNotes.empty() && activeNoteChordCount == 0)
        {
            if (wasArpOn || !activeOutputNotes.empty() || !heldNotes.empty())
            {
                for (int n : activeOutputNotes)
                    midi.addEvent(juce::MidiMessage::noteOff(lastInputChannel, n), 0);
                activeOutputNotes.clear();
                heldNotes.clear();
                rawToQuantizedArp.fill(-1);
                pendingStrumNotes.clear();
                currentStepSlide = false;
                wasArpOn = false;
                currentPlayStep.store(-1, std::memory_order_relaxed);
            }
            return;
        }

        outMidiScratch.clear();

        // Handle Arp ON <-> OFF transitions cleanly BEFORE flushing pending strummed notes (prevents delayed noteOn after noteOff!)
        if (wasArpOn && !arpOn)
        {
            pendingStrumNotes.clear();
            for (int n : activeOutputNotes)
                outMidiScratch.addEvent(juce::MidiMessage::noteOff(lastInputChannel, n), 0);
            activeOutputNotes.clear();
            heldNotes.clear();
            rawToQuantizedArp.fill(-1);
            currentStepSlide = false;
            currentPlayStep.store(-1, std::memory_order_relaxed);
        }
        else if (!wasArpOn && arpOn)
        {
            pendingStrumNotes.clear();
            if (activeNoteChordCount > 0)
            {
                for (auto& nc : activeNoteChords)
                {
                    for (int oldN : nc)
                        outMidiScratch.addEvent(juce::MidiMessage::noteOff(lastInputChannel, oldN), 0);
                    nc.clear();
                }
                activeNoteChordCount = 0;
            }
        }
        wasArpOn = arpOn;

        // Flush any queued strummed chord notes due in this block (in-place compaction, zero alloc!)
        {
            size_t w = 0;
            for (size_t r = 0; r < pendingStrumNotes.size(); ++r)
            {
                auto& pn = pendingStrumNotes[r];
                if (pn.delaySamples < numSamples)
                {
                    int posS = juce::jlimit(0, std::max(0, numSamples - 1), pn.delaySamples);
                    outMidiScratch.addEvent(juce::MidiMessage::noteOn(pn.channel, pn.note, pn.velocity), posS);
                    if (arpOn && !activeOutputNotes.contains(pn.note))
                        activeOutputNotes.push_back(pn.note);
                }
                else
                {
                    pn.delaySamples -= numSamples;
                    pendingStrumNotes[w++] = pn;
                }
            }
            pendingStrumNotes.count = w;
        }

        // Non-Arp Chord + Scale + Strum + Humanize mode
        if (!arpOn)
        {
            if (!activeOutputNotes.empty() || !heldNotes.empty())
            {
                for (int n : activeOutputNotes)
                    outMidiScratch.addEvent(juce::MidiMessage::noteOff(lastInputChannel, n), 0);
                activeOutputNotes.clear();
                heldNotes.clear();
                rawToQuantizedArp.fill(-1);
                currentStepSlide = false;
                currentPlayStep.store(-1, std::memory_order_relaxed);
            }

            for (const auto meta : midi)
            {
                auto msg = meta.getMessage();
                if (msg.isNoteOn())
                {
                    lastInputChannel = juce::jlimit(1, 16, msg.getChannel());
                    const int rawNote = juce::jlimit(0, 127, msg.getNoteNumber());
                    auto notes = expandChord(rawNote, chordMode, scaleLock, scaleRoot);
                    // Record exact expanded notes for this raw key so changing chordMode/scaleLock mid-note NEVER causes stuck notes!
                    auto& rec = activeNoteChords[static_cast<size_t>(rawNote)];
                    if (!rec.empty())
                    {
                        for (int oldN : rec)
                            outMidiScratch.addEvent(juce::MidiMessage::noteOff(msg.getChannel(), oldN), meta.samplePosition);
                        rec.clear();
                        activeNoteChordCount = std::max(0, activeNoteChordCount - 1);
                    }
                    if (!notes.empty())
                        ++activeNoteChordCount;
                    for (size_t idx = 0; idx < notes.size(); ++idx)
                    {
                        rec.push_back(notes[idx]);
                        float vel = juce::jlimit(0.12f, 1.0f, msg.getFloatVelocity() * (1.0f + randSigned() * humanize * 0.18f));
                        int humDelay = (humanize > 0.01f && idx > 0) ? static_cast<int>(std::abs(randSigned()) * humanize * 0.012 * sampleRate) : 0;
                        int totalOffset = meta.samplePosition + static_cast<int>(idx) * strumStepSamples + humDelay;
                        if (totalOffset < numSamples)
                            outMidiScratch.addEvent(juce::MidiMessage::noteOn(msg.getChannel(), notes[idx], vel), totalOffset);
                        else
                            pendingStrumNotes.push_back({ msg.getChannel(), notes[idx], vel, totalOffset - numSamples });
                    }
                }
                else if (msg.isNoteOff())
                {
                    const int rawNote = juce::jlimit(0, 127, msg.getNoteNumber());
                    auto& rec = activeNoteChords[static_cast<size_t>(rawNote)];
                    if (!rec.empty())
                    {
                        for (int n : rec)
                        {
                            size_t w = 0;
                            for (size_t r = 0; r < pendingStrumNotes.size(); ++r)
                                if (pendingStrumNotes[r].note != n) pendingStrumNotes[w++] = pendingStrumNotes[r];
                            pendingStrumNotes.count = w;
                            outMidiScratch.addEvent(juce::MidiMessage::noteOff(msg.getChannel(), n), meta.samplePosition);
                        }
                        rec.clear();
                        activeNoteChordCount = std::max(0, activeNoteChordCount - 1);
                    }
                    else
                    {
                        auto notes = expandChord(rawNote, chordMode, scaleLock, scaleRoot);
                        for (int n : notes)
                        {
                            size_t w = 0;
                            for (size_t r = 0; r < pendingStrumNotes.size(); ++r)
                                if (pendingStrumNotes[r].note != n) pendingStrumNotes[w++] = pendingStrumNotes[r];
                            pendingStrumNotes.count = w;
                            outMidiScratch.addEvent(juce::MidiMessage::noteOff(msg.getChannel(), n), meta.samplePosition);
                        }
                    }
                }
                else if (msg.isAllNotesOff() || msg.isAllSoundOff())
                {
                    pendingStrumNotes.clear();
                    for (auto& nc : activeNoteChords) nc.clear();
                    activeNoteChordCount = 0;
                    outMidiScratch.addEvent(msg, meta.samplePosition);
                }
                else
                {
                    outMidiScratch.addEvent(msg, meta.samplePosition);
                }
            }
            midi.swapWith(outMidiScratch);
            return;
        }

        // ARP + 16-STEP SEQUENCER MODE!
        for (const auto meta : midi)
        {
            auto msg = meta.getMessage();
            if (msg.isNoteOn())
            {
                lastInputChannel = juce::jlimit(1, 16, msg.getChannel());
                const int rawNote = juce::jlimit(0, 127, msg.getNoteNumber());
                int note = quantizeToScale(rawNote, scaleLock, scaleRoot);
                rawToQuantizedArp[static_cast<size_t>(rawNote)] = static_cast<int8_t>(note);
                bool wasEmpty = heldNotes.empty();
                if (!heldNotes.contains(note))
                    heldNotes.push_back(note);
                lastVelocity = msg.getFloatVelocity();
                if (wasEmpty)
                {
                    stepCounter = 0;
                    samplesUntilNextStep = 0.0;
                }
            }
            else if (msg.isNoteOff())
            {
                const int rawNote = juce::jlimit(0, 127, msg.getNoteNumber());
                int mapped = static_cast<int>(rawToQuantizedArp[static_cast<size_t>(rawNote)]);
                rawToQuantizedArp[static_cast<size_t>(rawNote)] = -1;
                int note = (mapped >= 0) ? mapped : quantizeToScale(rawNote, scaleLock, scaleRoot);
                const bool wasHeld = heldNotes.contains(note);
                heldNotes.removeValue(note);
                if (!wasHeld)
                    outMidiScratch.addEvent(msg, meta.samplePosition);
                if (heldNotes.empty())
                {
                    pendingStrumNotes.clear();
                    for (int n : activeOutputNotes)
                        outMidiScratch.addEvent(juce::MidiMessage::noteOff(lastInputChannel, n), meta.samplePosition);
                    activeOutputNotes.clear();
                    currentStepSlide = false;
                    currentPlayStep.store(-1, std::memory_order_relaxed);
                }
            }
            else if (msg.isAllNotesOff() || msg.isAllSoundOff())
            {
                heldNotes.clear();
                rawToQuantizedArp.fill(-1);
                pendingStrumNotes.clear();
                for (int n : activeOutputNotes)
                    outMidiScratch.addEvent(juce::MidiMessage::noteOff(lastInputChannel, n), meta.samplePosition);
                activeOutputNotes.clear();
                outMidiScratch.addEvent(msg, meta.samplePosition);
                currentStepSlide = false;
                currentPlayStep.store(-1, std::memory_order_relaxed);
            }
            else
            {
                outMidiScratch.addEvent(msg, meta.samplePosition);
            }
        }

        if (heldNotes.empty())
        {
            midi.swapWith(outMidiScratch);
            return;
        }

        // Step duration in samples from BPM & arpRate (1/4, 1/8, 1/16, 1/8T, 1/16T, 1/32)
        static constexpr double rateBeats[6] = { 1.0, 0.5, 0.25, 1.0 / 3.0, 1.0 / 6.0, 0.125 };
        double beatSec = 60.0 / std::max(30.0, bpm);
        double baseStepSamples = beatSec * rateBeats[juce::jlimit(0, 5, arpRate)] * sampleRate;

        auto localSteps = getSteps();

        int pos = 0;
        while (pos < numSamples)
        {
            // Check gate-off (suppressed on slide/tie steps so mono/legato synths glide cleanly into next note!)
            if ((!activeOutputNotes.empty() || !pendingStrumNotes.empty()) && !currentStepSlide && samplesUntilGateOff <= 0.0)
            {
                pendingStrumNotes.clear();
                for (int n : activeOutputNotes)
                    outMidiScratch.addEvent(juce::MidiMessage::noteOff(lastInputChannel, n), pos);
                activeOutputNotes.clear();
            }

            if (samplesUntilNextStep <= 0.0)
            {
                int stepIdx = stepCounter % kNumSteps;
                currentPlayStep.store(stepIdx, std::memory_order_relaxed);
                const auto& st = localSteps[static_cast<size_t>(stepIdx)];

                // Purge any un-emitted delayed strum notes from the previous step so they NEVER fire after noteOff!
                pendingStrumNotes.clear();

                // Remember previous active notes when sliding so new NoteOn overlaps BEFORE old NoteOff (authentic TB-303/legato slide!)
                FixedList<int, 64> prevSlideNotes;
                if (currentStepSlide && st.active && !activeOutputNotes.empty())
                {
                    prevSlideNotes = activeOutputNotes;
                    activeOutputNotes.clear();
                }
                else
                {
                    for (int n : activeOutputNotes)
                        outMidiScratch.addEvent(juce::MidiMessage::noteOff(lastInputChannel, n), pos);
                    activeOutputNotes.clear();
                }

                currentStepSlide = st.active && st.slide;

                if (st.active)
                {
                    // Build sorted octave-expanded pool on stack (ZERO heap allocation!)
                    FixedList<int, 32> sortedHeld = heldNotes;
                    if (arpMode != 5)
                        std::sort(sortedHeld.begin(), sortedHeld.end());

                    FixedList<int, 128> pool;
                    for (int oct = 0; oct < arpOcts; ++oct)
                        for (int n : sortedHeld)
                            pool.push_back(juce::jlimit(0, 127, n + oct * 12));

                    FixedList<int, 64> notesToPlay;
                    if (!pool.empty())
                    {
                        if (arpMode == 4) // Chord pulse
                        {
                            for (int n : sortedHeld)
                            {
                                auto ch = expandChord(n, chordMode, scaleLock, scaleRoot);
                                for (int cn : ch)
                                    notesToPlay.push_back(juce::jlimit(0, 127, cn + st.semitoneOffset));
                            }
                        }
                        else if (arpMode == 5) // 16-Step Sequencer relative to root note
                        {
                            int root = sortedHeld.front();
                            int target = quantizeToScale(root + st.semitoneOffset, scaleLock, scaleRoot);
                            auto ch = expandChord(target, chordMode, scaleLock, scaleRoot);
                            for (int cn : ch) notesToPlay.push_back(cn);
                        }
                        else
                        {
                            int idx = 0;
                            int sz = static_cast<int>(pool.size());
                            if (arpMode == 0) idx = stepCounter % sz; // Up
                            else if (arpMode == 1) idx = (sz - 1) - (stepCounter % sz); // Down
                            else if (arpMode == 2) // Up-Down
                            {
                                int span = std::max(1, sz * 2 - 2);
                                int m = stepCounter % span;
                                idx = (m < sz) ? m : (span - m);
                            }
                            else // Random
                            {
                                rngState = rngState * 1664525u + 1013904223u;
                                idx = static_cast<int>((rngState >> 16) % static_cast<uint32_t>(sz));
                            }
                            int chosen = pool[static_cast<size_t>(idx)];
                            auto ch = expandChord(chosen, chordMode, scaleLock, scaleRoot);
                            for (int cn : ch) notesToPlay.push_back(cn);
                        }
                    }

                    float baseVel = juce::jlimit(0.1f, 1.0f, lastVelocity * st.velocity * (st.accent ? 1.15f : 1.0f));
                    for (size_t ni = 0; ni < notesToPlay.size(); ++ni)
                    {
                        int n = notesToPlay[ni];
                        // If tied via slide onto the EXACT same note, keep it smoothly tied without duplicate NoteOn!
                        if (prevSlideNotes.contains(n))
                        {
                            activeOutputNotes.push_back(n);
                            continue;
                        }
                        float vel = juce::jlimit(0.10f, 1.0f, baseVel * (1.0f + randSigned() * humanize * 0.22f));
                        int offset = pos + static_cast<int>(ni) * strumStepSamples;
                        if (offset < numSamples)
                        {
                            outMidiScratch.addEvent(juce::MidiMessage::noteOn(lastInputChannel, n, vel), offset);
                            activeOutputNotes.push_back(n);
                        }
                        else
                        {
                            pendingStrumNotes.push_back({ lastInputChannel, n, vel, offset - numSamples });
                        }
                    }
                }

                // Release overlapped slide notes AFTER new NoteOn so legato/portamento glides smoothly without re-attack!
                for (int oldN : prevSlideNotes)
                    if (!activeOutputNotes.contains(oldN))
                        outMidiScratch.addEvent(juce::MidiMessage::noteOff(lastInputChannel, oldN), pos);

                // Swing alternates even/odd step lengths cleanly
                double swingFactor = ((stepCounter & 1) == 0) ? (1.0 + arpSwing * 0.65) : (1.0 - arpSwing * 0.65);
                double thisStepLen = std::max(64.0, baseStepSamples * swingFactor);
                samplesUntilNextStep = thisStepLen;
                samplesUntilGateOff  = thisStepLen * static_cast<double>(arpGate);
                ++stepCounter;
            }

            double nextEvent = samplesUntilNextStep;
            if (!activeOutputNotes.empty() && samplesUntilGateOff > 0.0)
                nextEvent = std::min(nextEvent, samplesUntilGateOff);

            int adv = std::max(1, std::min(numSamples - pos, static_cast<int>(std::ceil(nextEvent))));
            pos += adv;
            samplesUntilNextStep -= adv;
            samplesUntilGateOff  -= adv;
        }

        midi.swapWith(outMidiScratch);
    }

private:
    double sampleRate = 44100.0;
    FixedList<int, 32> heldNotes;
    FixedList<int, 64> activeOutputNotes;
    int lastInputChannel = 1;
    float lastVelocity = 0.85f;
    int stepCounter = 0;
    double samplesUntilNextStep = 0.0;
    double samplesUntilGateOff  = 0.0;
    bool currentStepSlide = false;
    bool wasArpOn = false;
    uint32_t rngState = 0x9E3779B9u;

    mutable juce::SpinLock stepLock;
    std::array<std::array<Step, kNumSteps>, 2> stepBufs {};
    std::atomic<int> activeStepBuf { 0 };
    std::atomic<int> currentPlayStep { -1 };

    std::array<FixedList<int, 8>, 128> activeNoteChords {};
    int activeNoteChordCount = 0;
    std::array<int8_t, 128> rawToQuantizedArp {};

    struct PendingStrumNote { int channel; int note; float velocity; int delaySamples; };
    FixedList<PendingStrumNote, 64> pendingStrumNotes;
    juce::MidiBuffer outMidiScratch;

    const juce::AudioProcessorValueTreeState* boundApvts = nullptr;
    std::atomic<float>* pArpOn = nullptr;
    std::atomic<float>* pArpMode = nullptr;
    std::atomic<float>* pArpRate = nullptr;
    std::atomic<float>* pArpOctaves = nullptr;
    std::atomic<float>* pArpGate = nullptr;
    std::atomic<float>* pArpSwing = nullptr;
    std::atomic<float>* pChordMode = nullptr;
    std::atomic<float>* pChordStrum = nullptr;
    std::atomic<float>* pArpHumanize = nullptr;
    std::atomic<float>* pScaleLock = nullptr;
    std::atomic<float>* pScaleRoot = nullptr;
};

} // namespace larus
