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
    };

    ArpChordEngine()
    {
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
        stepCounter = 0;
        samplesUntilNextStep = 0.0;
        currentPlayStep.store(-1, std::memory_order_relaxed);
    }

    // Thread-safe step access for UI & AI Pattern Generator
    void setStep(int idx, const Step& s)
    {
        if (idx < 0 || idx >= kNumSteps) return;
        const juce::SpinLock::ScopedLockType sl(stepLock);
        steps[static_cast<size_t>(idx)] = s;
    }

    std::array<Step, kNumSteps> getSteps() const
    {
        const juce::SpinLock::ScopedLockType sl(stepLock);
        return steps;
    }

    int getCurrentPlayStep() const noexcept { return currentPlayStep.load(std::memory_order_relaxed); }

    void loadPresetOutrun()
    {
        const juce::SpinLock::ScopedLockType sl(stepLock);
        static constexpr int offs[16] = { 0, 0, 12, 0, 0, 0, 10, 0, 0, 0, 12, 0, 7, 0, 10, 12 };
        for (int i = 0; i < kNumSteps; ++i)
            steps[static_cast<size_t>(i)] = { true, offs[i], (i % 4 == 0) ? 0.95f : 0.72f, (i % 4 == 0) };
    }

    void loadPresetDreamArp()
    {
        const juce::SpinLock::ScopedLockType sl(stepLock);
        static constexpr int offs[16] = { 0, 3, 7, 12, 7, 3, 10, 12, 0, 5, 7, 12, 15, 12, 7, 5 };
        for (int i = 0; i < kNumSteps; ++i)
            steps[static_cast<size_t>(i)] = { true, offs[i], 0.80f, (i == 0 || i == 8) };
    }

    void loadPresetAcidSeq()
    {
        const juce::SpinLock::ScopedLockType sl(stepLock);
        static constexpr bool act[16] = { 1, 0, 1, 1, 0, 1, 1, 0, 1, 1, 0, 1, 1, 0, 1, 1 };
        static constexpr int offs[16] = { 0, 0, 12, 0, 0, 3, 0, 0, 7, 0, 0, 10, 12, 0, 5, 3 };
        for (int i = 0; i < kNumSteps; ++i)
            steps[static_cast<size_t>(i)] = { act[i], offs[i], (i % 3 == 0) ? 0.95f : 0.70f, (i % 3 == 0) };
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

    static std::vector<int> expandChord(int baseNote, int chordModeIdx, int scaleIdx, int scaleRoot)
    {
        std::vector<int> out;
        auto push = [&](int semi)
        {
            int n = quantizeToScale(baseNote + semi, scaleIdx, scaleRoot);
            if (std::find(out.begin(), out.end(), n) == out.end())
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

    // Transforms incoming MIDI buffer through Scale Lock, Chord Mode, and Arp/Step Sequencer!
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

        // Fast pass-through if Arp, Chord, Scale, and pending strum queue are all inactive
        if (!arpOn && chordMode == 0 && scaleLock == 0 && pendingStrumNotes.empty())
        {
            if (!activeOutputNotes.empty() || !heldNotes.empty())
            {
                for (int n : activeOutputNotes)
                    midi.addEvent(juce::MidiMessage::noteOff(1, n), 0);
                activeOutputNotes.clear();
                heldNotes.clear();
                pendingStrumNotes.clear();
                currentPlayStep.store(-1, std::memory_order_relaxed);
            }
            return;
        }

        juce::MidiBuffer outMidi;

        // Flush any queued strummed chord notes due in this block
        for (auto it = pendingStrumNotes.begin(); it != pendingStrumNotes.end(); )
        {
            if (it->delaySamples < numSamples)
            {
                int posS = juce::jlimit(0, std::max(0, numSamples - 1), it->delaySamples);
                outMidi.addEvent(juce::MidiMessage::noteOn(it->channel, it->note, it->velocity), posS);
                it = pendingStrumNotes.erase(it);
            }
            else
            {
                it->delaySamples -= numSamples;
                ++it;
            }
        }

        // Non-Arp Chord + Scale + Strum + Humanize mode
        if (!arpOn)
        {
            if (!activeOutputNotes.empty())
            {
                for (int n : activeOutputNotes)
                    outMidi.addEvent(juce::MidiMessage::noteOff(1, n), 0);
                activeOutputNotes.clear();
                currentPlayStep.store(-1, std::memory_order_relaxed);
            }

            for (const auto meta : midi)
            {
                auto msg = meta.getMessage();
                if (msg.isNoteOn())
                {
                    auto notes = expandChord(msg.getNoteNumber(), chordMode, scaleLock, scaleRoot);
                    for (size_t idx = 0; idx < notes.size(); ++idx)
                    {
                        float vel = juce::jlimit(0.12f, 1.0f, msg.getFloatVelocity() * (1.0f + randSigned() * humanize * 0.18f));
                        int humDelay = (humanize > 0.01f && idx > 0) ? static_cast<int>(std::abs(randSigned()) * humanize * 0.012 * sampleRate) : 0;
                        int totalOffset = meta.samplePosition + static_cast<int>(idx) * strumStepSamples + humDelay;
                        if (totalOffset < numSamples)
                            outMidi.addEvent(juce::MidiMessage::noteOn(msg.getChannel(), notes[idx], vel), totalOffset);
                        else
                            pendingStrumNotes.push_back({ msg.getChannel(), notes[idx], vel, totalOffset - numSamples });
                    }
                }
                else if (msg.isNoteOff())
                {
                    auto notes = expandChord(msg.getNoteNumber(), chordMode, scaleLock, scaleRoot);
                    for (int n : notes)
                    {
                        pendingStrumNotes.erase(std::remove_if(pendingStrumNotes.begin(), pendingStrumNotes.end(),
                                                               [n](const PendingStrumNote& pn) { return pn.note == n; }),
                                                pendingStrumNotes.end());
                        outMidi.addEvent(juce::MidiMessage::noteOff(msg.getChannel(), n), meta.samplePosition);
                    }
                }
                else
                {
                    outMidi.addEvent(msg, meta.samplePosition);
                }
            }
            midi.swapWith(outMidi);
            return;
        }

        // ARP + 16-STEP SEQUENCER MODE!
        for (const auto meta : midi)
        {
            auto msg = meta.getMessage();
            if (msg.isNoteOn())
            {
                lastInputChannel = juce::jlimit(1, 16, msg.getChannel());
                int note = quantizeToScale(msg.getNoteNumber(), scaleLock, scaleRoot);
                bool wasEmpty = heldNotes.empty();
                if (std::find(heldNotes.begin(), heldNotes.end(), note) == heldNotes.end())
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
                int note = quantizeToScale(msg.getNoteNumber(), scaleLock, scaleRoot);
                heldNotes.erase(std::remove(heldNotes.begin(), heldNotes.end(), note), heldNotes.end());
                if (heldNotes.empty())
                {
                    for (int n : activeOutputNotes)
                        outMidi.addEvent(juce::MidiMessage::noteOff(lastInputChannel, n), meta.samplePosition);
                    activeOutputNotes.clear();
                    currentPlayStep.store(-1, std::memory_order_relaxed);
                }
            }
            else if (msg.isAllNotesOff() || msg.isAllSoundOff())
            {
                heldNotes.clear();
                for (int n : activeOutputNotes)
                    outMidi.addEvent(juce::MidiMessage::noteOff(lastInputChannel, n), meta.samplePosition);
                activeOutputNotes.clear();
                outMidi.addEvent(msg, meta.samplePosition);
                currentPlayStep.store(-1, std::memory_order_relaxed);
            }
            else
            {
                outMidi.addEvent(msg, meta.samplePosition);
            }
        }

        if (heldNotes.empty())
        {
            midi.swapWith(outMidi);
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
            // Check gate-off
            if (!activeOutputNotes.empty() && samplesUntilGateOff <= 0.0)
            {
                for (int n : activeOutputNotes)
                    outMidi.addEvent(juce::MidiMessage::noteOff(lastInputChannel, n), pos);
                activeOutputNotes.clear();
            }

            if (samplesUntilNextStep <= 0.0)
            {
                // Turn off previous notes
                for (int n : activeOutputNotes)
                    outMidi.addEvent(juce::MidiMessage::noteOff(lastInputChannel, n), pos);
                activeOutputNotes.clear();

                int stepIdx = stepCounter % kNumSteps;
                currentPlayStep.store(stepIdx, std::memory_order_relaxed);
                const auto& st = localSteps[static_cast<size_t>(stepIdx)];

                if (st.active)
                {
                    // Build sorted octave-expanded pool
                    std::vector<int> sortedHeld = heldNotes;
                    if (arpMode != 5)
                        std::sort(sortedHeld.begin(), sortedHeld.end());

                    std::vector<int> pool;
                    for (int oct = 0; oct < arpOcts; ++oct)
                        for (int n : sortedHeld)
                            pool.push_back(juce::jlimit(0, 127, n + oct * 12));

                    std::vector<int> notesToPlay;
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
                            notesToPlay = expandChord(target, chordMode, scaleLock, scaleRoot);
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
                            notesToPlay = expandChord(chosen, chordMode, scaleLock, scaleRoot);
                        }
                    }

                    float baseVel = juce::jlimit(0.1f, 1.0f, lastVelocity * st.velocity * (st.accent ? 1.15f : 1.0f));
                    for (size_t ni = 0; ni < notesToPlay.size(); ++ni)
                    {
                        int n = notesToPlay[ni];
                        float vel = juce::jlimit(0.10f, 1.0f, baseVel * (1.0f + randSigned() * humanize * 0.22f));
                        int offset = pos + static_cast<int>(ni) * strumStepSamples;
                        if (offset < numSamples)
                            outMidi.addEvent(juce::MidiMessage::noteOn(lastInputChannel, n, vel), offset);
                        else
                            pendingStrumNotes.push_back({ lastInputChannel, n, vel, offset - numSamples });
                        activeOutputNotes.push_back(n);
                    }
                }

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

        midi.swapWith(outMidi);
    }

private:
    double sampleRate = 44100.0;
    std::vector<int> heldNotes;
    std::vector<int> activeOutputNotes;
    int lastInputChannel = 1;
    float lastVelocity = 0.85f;
    int stepCounter = 0;
    double samplesUntilNextStep = 0.0;
    double samplesUntilGateOff  = 0.0;
    uint32_t rngState = 0x9E3779B9u;

    mutable juce::SpinLock stepLock;
    std::array<Step, kNumSteps> steps;
    std::atomic<int> currentPlayStep { -1 };

    struct PendingStrumNote { int channel; int note; float velocity; int delaySamples; };
    std::vector<PendingStrumNote> pendingStrumNotes;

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
