#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "../DSP/WavetableBank.h"
#include "../DSP/ArpChordEngine.h"
#include "FactoryPresets.h"
#include <vector>
#include <map>

namespace larus
{

struct UserPresetEntry
{
    juce::File file;
    juce::String name;
    juce::String category;
    juce::String tags;
    juce::String description;
    bool favorite = false;
};

// Manages .laruspreset user files (%APPDATA%/Larus/Presets), Undo/Redo stack, A/B Compare, and XY Patch Morph!
class PresetManager
{
public:
    static juce::File getPresetsDirectory()
    {
        auto dir = juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory)
                       .getChildFile("Larus")
                       .getChildFile("Presets");
        dir.createDirectory();
        return dir;
    }

    // Save current synth state as .laruspreset JSON file
    static bool saveUserPresetToFile(const juce::File& targetFile,
                                     const juce::String& name,
                                     const juce::String& category,
                                     const juce::String& tags,
                                     const juce::String& description,
                                     bool favorite,
                                     juce::AudioProcessorValueTreeState& apvts,
                                     const WavetableBank& bank,
                                     const ArpChordEngine& arp)
    {
        auto jsonVar = FactoryPresets::serializeCurrentStateToJson(apvts, bank, name.trim(), true);
        if (auto* obj = jsonVar.getDynamicObject())
        {
            obj->setProperty("category", category.isNotEmpty() ? category : "User");
            obj->setProperty("tags", tags);
            obj->setProperty("description", description);
            obj->setProperty("favorite", favorite);

            // Serialize 16-step Arp pattern too!
            auto steps = arp.getSteps();
            juce::Array<juce::var> stepArr;
            for (const auto& st : steps)
            {
                auto* so = new juce::DynamicObject();
                so->setProperty("active", st.active);
                so->setProperty("semi", st.semitoneOffset);
                so->setProperty("vel", static_cast<double>(st.velocity));
                so->setProperty("accent", st.accent);
                so->setProperty("slide", st.slide);
                stepArr.add(juce::var(so));
            }
            obj->setProperty("arpSteps", stepArr);
        }

        return targetFile.replaceWithText(juce::JSON::toString(jsonVar, true));
    }

    static bool saveUserPreset(const juce::String& name,
                               const juce::String& category,
                               const juce::String& tags,
                               const juce::String& description,
                               bool favorite,
                               juce::AudioProcessorValueTreeState& apvts,
                               const WavetableBank& bank,
                               const ArpChordEngine& arp)
    {
        juce::String safeName = juce::File::createLegalFileName(name.trim());
        if (safeName.isEmpty()) safeName = "Untitled Patch";
        auto file = getPresetsDirectory().getChildFile(safeName + ".laruspreset");
        return saveUserPresetToFile(file, name, category, tags, description, favorite, apvts, bank, arp);
    }

    static std::vector<UserPresetEntry> scanUserPresets()
    {
        std::vector<UserPresetEntry> list;
        auto dir = getPresetsDirectory();
        auto files = dir.findChildFiles(juce::File::findFiles, false, "*.laruspreset");
        files.sort();
        for (const auto& f : files)
        {
            auto parsed = juce::JSON::parse(f.loadFileAsString());
            if (!parsed.isObject()) continue;
            UserPresetEntry e;
            e.file        = f;
            e.name        = parsed.getProperty("name", f.getFileNameWithoutExtension()).toString();
            e.category    = parsed.getProperty("category", "User").toString();
            e.tags        = parsed.getProperty("tags", "").toString();
            e.description = parsed.getProperty("description", "").toString();
            e.favorite    = static_cast<bool>(parsed.getProperty("favorite", false));
            list.push_back(e);
        }
        return list;
    }

    static bool toggleFavorite(const juce::File& file)
    {
        if (!file.existsAsFile()) return false;
        auto parsed = juce::JSON::parse(file.loadFileAsString());
        if (auto* obj = parsed.getDynamicObject())
        {
            bool cur = static_cast<bool>(obj->getProperty("favorite"));
            obj->setProperty("favorite", !cur);
            return file.replaceWithText(juce::JSON::toString(parsed, true));
        }
        return false;
    }

    static bool loadUserPreset(const juce::File& file,
                               juce::AudioProcessorValueTreeState& apvts,
                               WavetableBank& bank,
                               ArpChordEngine& arp,
                               juce::String& outName,
                               juce::String& outDesc)
    {
        if (!file.existsAsFile()) return false;
        auto parsed = juce::JSON::parse(file.loadFileAsString());
        if (!FactoryPresets::applyFromJson(parsed, apvts, bank, outName, outDesc, false, false))
            return false;

        auto stepsVar = parsed.getProperty("arpSteps", juce::var());
        if (stepsVar.isArray())
        {
            for (int i = 0; i < std::min(ArpChordEngine::kNumSteps, stepsVar.size()); ++i)
            {
                auto s = stepsVar[i];
                if (!s.isObject()) continue;
                ArpChordEngine::Step st;
                st.active         = static_cast<bool>(s.getProperty("active", true));
                st.semitoneOffset = juce::jlimit(-12, 12, static_cast<int>(s.getProperty("semi", 0)));
                st.velocity       = juce::jlimit(0.1f, 1.0f, static_cast<float>(static_cast<double>(s.getProperty("vel", 0.8))));
                st.accent         = static_cast<bool>(s.getProperty("accent", false));
                st.slide          = static_cast<bool>(s.getProperty("slide", false));
                arp.setStep(i, st);
            }
        }
        return true;
    }

    // Compact flat contiguous snapshot of all normalized parameter values (0..1) — zero map/string heap nodes!
    using ParamSnapshotMap = std::vector<float>;

    static ParamSnapshotMap captureSnapshot(juce::AudioProcessorValueTreeState& apvts)
    {
        const auto& params = apvts.processor.getParameters();
        ParamSnapshotMap snap;
        snap.reserve(static_cast<size_t>(params.size()));
        for (auto* param : params)
            snap.push_back(param ? param->getValue() : 0.0f);
        return snap;
    }

    static void restoreSnapshot(juce::AudioProcessorValueTreeState& apvts, const ParamSnapshotMap& snap)
    {
        const auto& params = apvts.processor.getParameters();
        const size_t n = std::min(static_cast<size_t>(params.size()), snap.size());
        for (size_t i = 0; i < n; ++i)
        {
            if (auto* p = params[static_cast<int>(i)])
                p->setValueNotifyingHost(juce::jlimit(0.0f, 1.0f, snap[i]));
        }
    }

    // Smoothly morph between Patch A and Patch B using X (0..1), while Y (0..1) sculpts filter brightness & space!
    static void applyXYMorph(juce::AudioProcessorValueTreeState& apvts,
                             const ParamSnapshotMap& slotA,
                             const ParamSnapshotMap& slotB,
                             float morphX,
                             float morphY)
    {
        if (slotA.empty() || slotB.empty()) return;
        float x = juce::jlimit(0.0f, 1.0f, morphX);
        float y = juce::jlimit(0.0f, 1.0f, morphY);

        const auto& params = apvts.processor.getParameters();
        const size_t n = std::min({ static_cast<size_t>(params.size()), slotA.size(), slotB.size() });
        for (size_t i = 0; i < n; ++i)
        {
            auto* ranged = dynamic_cast<juce::RangedAudioParameter*>(params[static_cast<int>(i)]);
            if (!ranged) continue;
            const auto& id = ranged->getParameterID();
            float aVal = slotA[i];
            float bVal = slotB[i];

            // Discrete choice/bool params switch cleanly at midpoint 0.5; float params interpolate smoothly!
            bool isDiscrete = (dynamic_cast<juce::AudioParameterBool*>(ranged) != nullptr)
                           || (dynamic_cast<juce::AudioParameterChoice*>(ranged) != nullptr)
                           || (dynamic_cast<juce::AudioParameterInt*>(ranged) != nullptr);

            float val = isDiscrete ? (x < 0.5f ? aVal : bVal)
                                   : (aVal + x * (bVal - aVal));

            // Y axis (0.5 = neutral): upward adds brightness & lush reverb/chorus shimmer, downward darkens!
            float yDelta = (y - 0.5f) * 2.0f; // -1..+1
            if (id == ParamID::fltCutoff)
                val = juce::jlimit(0.05f, 1.0f, val + yDelta * 0.25f);
            else if (id == ParamID::fxReverbMix || id == ParamID::fxChorusMix || id == ParamID::fxShimmerMix)
                val = juce::jlimit(0.0f, 0.85f, val + std::max(0.0f, yDelta) * 0.22f);

            ranged->setValueNotifyingHost(juce::jlimit(0.0f, 1.0f, val));
        }
    }

    // Smart Musical Sound Mutator (Synplant-style safe mutation - NEVER blows up levels or enables harsh noise!)
    static void mutateCurrentPatch(juce::AudioProcessorValueTreeState& apvts, float amount01)
    {
        float amt = juce::jlimit(0.05f, 1.0f, amount01);
        juce::Random rng;

        // Safe musical parameter IDs that transform timbre expressively without clipping/distortion
        static const char* safeFloatIds[] = {
            ParamID::oscAWtPos, ParamID::oscADetune, ParamID::oscAWarpAmt, ParamID::oscAWidth,
            ParamID::oscBWtPos, ParamID::oscBDetune, ParamID::oscBWarpAmt,
            ParamID::fltCutoff, ParamID::fltRes, ParamID::fltKeytrack,
            ParamID::vintageDrift,
            ParamID::fxChorusMix, ParamID::fxDelayMix, ParamID::fxReverbMix, ParamID::fxReverbSize,
            ParamID::fxShimmerMix, ParamID::fxVhsWow
        };
        for (const char* id : safeFloatIds)
        {
            if (auto* p = apvts.getParameter(id))
            {
                float cur = p->getValue();
                float delta = (rng.nextFloat() * 2.0f - 1.0f) * amt * 0.42f;
                float lo = (juce::String(id) == ParamID::fltCutoff) ? 0.16f : 0.0f;
                float hi = (juce::String(id) == ParamID::fltRes) ? 0.65f : 0.88f;
                p->setValueNotifyingHost(juce::jlimit(lo, hi, cur + delta));
            }
        }

        // Gently mutate envelopes 1 & 2 while keeping patch playable
        for (int e = 1; e <= 2; ++e)
        {
            for (const auto& eid : { ParamID::envAttack(e), ParamID::envDecay(e), ParamID::envSustain(e), ParamID::envRelease(e) })
            {
                if (auto* p = apvts.getParameter(eid))
                {
                    float delta = (rng.nextFloat() * 2.0f - 1.0f) * amt * 0.25f;
                    p->setValueNotifyingHost(juce::jlimit(0.02f, 0.85f, p->getValue() + delta));
                }
            }
        }

        // At higher mutation amounts (> 0.45), also mutate wavetable bank & subtle unison stack
        if (amt > 0.45f)
        {
            if (auto* wtA = apvts.getParameter(ParamID::oscAWt))
                wtA->setValueNotifyingHost(wtA->convertTo0to1(static_cast<float>(rng.nextInt(8))));
            if (auto* uA = apvts.getParameter(ParamID::oscAUnison))
                uA->setValueNotifyingHost(uA->convertTo0to1(static_cast<float>(1 + rng.nextInt(5))));
        }
    }

    // Genetic DNA Hybridizer: Breeds Patch A + Patch B by crossing Osc A/Filter from A with Osc B/Sub/FX from B!
    static void hybridizeSlots(juce::AudioProcessorValueTreeState& apvts,
                               const ParamSnapshotMap& slotA,
                               const ParamSnapshotMap& slotB)
    {
        if (slotA.empty() || slotB.empty()) return;
        juce::Random rng;

        const auto& params = apvts.processor.getParameters();
        const size_t n = std::min({ static_cast<size_t>(params.size()), slotA.size(), slotB.size() });
        for (size_t i = 0; i < n; ++i)
        {
            auto* ranged = dynamic_cast<juce::RangedAudioParameter*>(params[static_cast<int>(i)]);
            if (!ranged) continue;
            const auto& id = ranged->getParameterID();
            float aVal = slotA[i];
            float bVal = slotB[i];

            float val = aVal;
            if (id.startsWith("osca_"))
                val = aVal; // Inherit Osc A DNA from Parent A
            else if (id.startsWith("oscb_") || id.startsWith("fx_"))
                val = bVal; // Inherit Osc B & FX DNA from Parent B
            else if (id.startsWith("flt_") || id.startsWith("env"))
            {
                float w = 0.35f + rng.nextFloat() * 0.30f; // Blend envelopes & filter organically
                bool isDiscrete = (dynamic_cast<juce::AudioParameterBool*>(ranged) != nullptr)
                               || (dynamic_cast<juce::AudioParameterChoice*>(ranged) != nullptr);
                val = isDiscrete ? (rng.nextBool() ? aVal : bVal)
                                 : (aVal * (1.0f - w) + bVal * w);
            }
            else
            {
                val = rng.nextBool() ? aVal : bVal;
            }
            ranged->setValueNotifyingHost(juce::jlimit(0.0f, 1.0f, val));
        }

        // Ensure Osc A is always audible & Master Gain stays healthy
        if (auto* p = apvts.getParameter(ParamID::oscAOn)) p->setValueNotifyingHost(1.0f);
        if (auto* p = apvts.getParameter(ParamID::masterGain)) p->setValueNotifyingHost(0.75f);
    }
};

} // namespace larus
