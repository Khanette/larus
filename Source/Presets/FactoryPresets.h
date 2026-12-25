#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "../DSP/WavetableBank.h"
#include "../DSP/SynthModelProfiles.h"
#include <vector>
#include <map>

namespace larus
{

struct PresetData
{
    juce::String name;
    juce::String category;
    juce::String description;
    std::array<juce::String, 4> macroNames { "MACRO 1", "MACRO 2", "MACRO 3", "MACRO 4" };
    std::map<juce::String, float> params;
    std::vector<float> customHarmonicsAStart;
    std::vector<float> customHarmonicsAEnd;
    std::vector<float> customHarmonicsBStart;
    std::vector<float> customHarmonicsBEnd;
};

class FactoryPresets
{
public:
    static const std::vector<PresetData>& getAll();
    static void applyPreset(const PresetData& preset,
                            juce::AudioProcessorValueTreeState& apvts,
                            WavetableBank& bank);
    static juce::var serializeCurrentStateToJson(juce::AudioProcessorValueTreeState& apvts,
                                                 const WavetableBank& bank,
                                                 const juce::String& name);
    static bool applyFromJson(const juce::var& json,
                              juce::AudioProcessorValueTreeState& apvts,
                              WavetableBank& bank,
                              juce::String& outPresetName,
                              juce::String& outDescription,
                              bool preserveExistingState = false);
};

} // namespace larus
