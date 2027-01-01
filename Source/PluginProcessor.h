#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_utils/juce_audio_utils.h>
#include "DSP/Parameters.h"
#include "DSP/LarusSynthEngine.h"
#include "Presets/FactoryPresets.h"
#include "Presets/PresetManager.h"
#include "AI/GeminiClient.h"
#include <deque>

namespace larus
{

class LarusAudioProcessor : public juce::AudioProcessor,
                            private juce::AsyncUpdater
{
public:
    LarusAudioProcessor();
    ~LarusAudioProcessor() override;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    void reset() override { engine.reset(); }
    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Larus"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    bool supportsMPE() const override { return true; }
    double getTailLengthSeconds() const override { return 3.0; }

    int getNumPrograms() override;
    int getCurrentProgram() override;
    bool isFactoryPresetActive() const noexcept { return factoryPresetActive; }
    void setCurrentProgram(int index) override;
    const juce::String getProgramName(int index) override;
    void changeProgramName(int index, const juce::String& newName) override;

    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState& getAPVTS() noexcept { return apvts; }
    LarusSynthEngine& getEngine() noexcept { return engine; }
    GeminiClient& getGeminiClient() noexcept { return geminiClient; }
    juce::MidiKeyboardState& getKeyboardState() noexcept { return keyboardState; }

    void loadFactoryPreset(int index);
    void selectSynthModel(int modelIndex, bool loadClassicInit = true);
    void panicAllNotesOff();
    int getActiveSynthModel() const noexcept;
    bool applyAIPatchJson(const juce::var& json, juce::String& outName, juce::String& outDesc, bool preserveExistingState = false);
    bool applyAIArpJson(const juce::var& json, juce::String& outName);
    juce::String exportCurrentPatchJson();

    // Undo / Redo Stack
    void pushUndoSnapshot();
    bool undo();
    bool redo();
    bool canUndo() const noexcept { return !undoStack.empty(); }
    bool canRedo() const noexcept { return !redoStack.empty(); }

    // A / B Compare & XY Morph Slots
    void captureMorphSlotA();
    void captureMorphSlotB();
    void toggleABCompare();
    bool isSlotBActive() const noexcept { return abSlotBActive; }
    void applyXYMorph(float x, float y);
    bool hasMorphSlots() const noexcept { return !morphSlotA.empty() && !morphSlotB.empty(); }

    // Drag & Drop Modulation Assignment & Clear Helpers
    bool assignModulation(int modSrc, int modDst, float defaultAmt = 0.40f);
    void clearModulationsForDest(int modDst);

    // Smart Musical Mutator & DNA Hybridizer
    void mutatePatch(float amount01);
    void hybridizeMorphSlots();

    // AI Smart Macro Labels (dynamically named by Gemini or Factory Presets!)
    juce::String getMacroName(int idx) const;
    void setMacroName(int idx, const juce::String& name);

    // MIDI Learn Engine (Right-click any knob -> MIDI Learn -> twist hardware CC!)
    void startMidiLearn(const juce::String& paramId);
    void cancelMidiLearn();
    void clearMidiLearnForParam(const juce::String& paramId);
    int getMidiLearnCCForParam(const juce::String& paramId) const;
    juce::String getMidiLearnPendingParam() const;
    bool commitPendingMidiLearn();
    void flushPendingMidiCc();
    void saveMidiLearnConfig();
    void loadMidiLearnConfig();

    // User Preset Save/Load
    bool saveUserPreset(const juce::String& name, const juce::String& category, const juce::String& tags);
    bool loadUserPreset(const juce::File& file, juce::String& outName, juce::String& outDesc);

    juce::String getCurrentPatchName() const;
    juce::String getCurrentPatchDescription() const;

private:
    juce::AudioProcessorValueTreeState apvts;
    LarusSynthEngine engine;
    GeminiClient geminiClient;
    juce::MidiKeyboardState keyboardState;

    mutable juce::CriticalSection metaLock;
    int currentPresetIdx = 0;
    bool factoryPresetActive = true; // false after Classic Init / AI DESIGN so the top-bar never shows a stale factory preset name!
    juce::String currentPatchName = "Neon Outrun Bass";
    juce::String currentPatchDesc = "Clean 80s analog wavetable bass.";
    std::array<juce::String, 4> macroNames { "MACRO 1", "MACRO 2", "MACRO 3", "MACRO 4" };

    // Wait-free realtime-safe MIDI CC Learn table (CC 0..127 -> RangedAudioParameter*)
    // Audio thread ONLY touches atomic midiCcParams / pendingMidiCc* / pendingLearn* / midiLearnWaiting!
    void handleAsyncUpdate() override;
    mutable juce::SpinLock midiLearnLock;
    std::array<juce::String, 128> midiCcParamIds;
    std::array<std::atomic<juce::RangedAudioParameter*>, 128> midiCcParams {};
    std::array<std::atomic<float>, 128> pendingMidiCcVal {};
    std::array<std::atomic<bool>, 128>  pendingMidiCcDirty {};
    juce::String pendingLearnParamId;
    std::atomic<juce::RangedAudioParameter*> pendingLearnParamPtr { nullptr };
    std::atomic<int> pendingLearnCapturedCc { -1 };
    std::atomic<bool> midiLearnWaiting { false };

    std::deque<PresetManager::ParamSnapshotMap> undoStack;
    std::deque<PresetManager::ParamSnapshotMap> redoStack;
    PresetManager::ParamSnapshotMap abSlotA;
    PresetManager::ParamSnapshotMap abSlotB;
    bool abSlotBActive = false;

    PresetManager::ParamSnapshotMap morphSlotA;
    PresetManager::ParamSnapshotMap morphSlotB;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(LarusAudioProcessor)
};

} // namespace larus
