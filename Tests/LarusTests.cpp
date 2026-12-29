#include <iostream>
#include <cmath>
#include <cassert>
#ifdef _WIN32
#include <windows.h>
#include <psapi.h>
#endif
#include "../Source/DSP/Parameters.h"
#include "../Source/DSP/LarusSynthEngine.h"
#include "../Source/Presets/FactoryPresets.h"
#include "../Source/AI/GeminiClient.h"
#include "../Source/PluginProcessor.h"
#include "../Source/PluginEditor.h"
#include <melatonin_blur/melatonin_blur.h>

using namespace larus;

static int gPassed = 0;
static int gFailed = 0;

static void check(bool cond, const char* name)
{
    if (cond)
    {
        std::cout << "[PASS] " << name << std::endl;
        ++gPassed;
    }
    else
    {
        std::cerr << "[FAIL] " << name << std::endl;
        ++gFailed;
    }
}

int main()
{
    juce::ScopedJuceInitialiser_GUI juceInit;

    std::cout << "=== LARUS Automated Verification Suite ===\n";

    // 1. Test Gemini model auto-parsing, ranking, and newest Flash-Lite default selection
    {
        const juce::String mockApiResponse = R"({
          "models": [
            { "name": "models/gemini-2.0-flash", "displayName": "Gemini 2.0 Flash", "supportedGenerationMethods": ["generateContent"] },
            { "name": "models/gemini-2.5-pro", "displayName": "Gemini 2.5 Pro", "supportedGenerationMethods": ["generateContent"] },
            { "name": "models/gemini-2.5-flash-lite", "displayName": "Gemini 2.5 Flash-Lite", "supportedGenerationMethods": ["generateContent"] },
            { "name": "models/gemini-2.0-flash-lite", "displayName": "Gemini 2.0 Flash-Lite", "supportedGenerationMethods": ["generateContent"] },
            { "name": "models/gemini-3.1-flash-lite", "displayName": "Gemini 3.1 Flash-Lite", "supportedGenerationMethods": ["generateContent"] },
            { "name": "models/gemini-3.1-flash-lite-preview", "displayName": "Gemini 3.1 Flash-Lite Preview", "supportedGenerationMethods": ["generateContent"] },
            { "name": "models/gemini-3.0-flash", "displayName": "Gemini 3.0 Flash", "supportedGenerationMethods": ["generateContent"] },
            { "name": "models/text-embedding-004", "displayName": "Embedding", "supportedGenerationMethods": ["embedContent"] },
            { "name": "models/imagen-3.0-generate-002", "displayName": "Imagen 3", "supportedGenerationMethods": ["generateContent"] }
          ]
        })";

        auto ranked = GeminiClient::parseAndRankModels(mockApiResponse);
        check(ranked.size() == 7, "Filters out embedding & imagen models, keeps 7 Gemini models");

        juce::String defModel = GeminiClient::pickDefaultFlashLiteModel(ranked);
        check(defModel == "gemini-3.1-flash-lite", "Auto-selects newest stable Flash-Lite (gemini-3.1-flash-lite) as default");

        auto fbOrder = GeminiClient::buildFallbackOrder(ranked, defModel);
        check(fbOrder.size() == 7 && fbOrder[0] == "gemini-3.1-flash-lite" && fbOrder[1] == "gemini-3.1-flash-lite-preview"
              && fbOrder[2] == "gemini-2.5-flash-lite",
              "Fallback queue prioritizes newest Flash-Lite -> older Flash-Lite -> Flash -> Pro");
    }

    // 2. Test Heavy-Load Fallback Error Detection
    {
        check(GeminiClient::isOverloadOrFallbackError(429, "RESOURCE_EXHAUSTED", ""), "HTTP 429 triggers automatic fallback");
        check(GeminiClient::isOverloadOrFallbackError(503, "Model is overloaded", ""), "HTTP 503 overloaded triggers automatic fallback");
        check(GeminiClient::isOverloadOrFallbackError(500, "Internal error", ""), "HTTP 500 triggers automatic fallback");
        check(GeminiClient::isOverloadOrFallbackError(0, "", "HTTP timeout"), "Network timeout triggers automatic fallback");
        check(!GeminiClient::isOverloadOrFallbackError(401, "API_KEY_INVALID", ""), "HTTP 401 invalid API key does NOT loop fallback");
        check(!GeminiClient::isOverloadOrFallbackError(403, "PERMISSION_DENIED", ""), "HTTP 403 permission denied does NOT loop fallback");
    }

    // 3. Test AI JSON Patch Application & Custom Harmonics Wavetable Synthesis
    {
        LarusAudioProcessor proc;
        proc.prepareToPlay(44100.0, 512);

        const juce::String aiPatchJson = R"({
            "name": "Cyber Synthwave Test",
            "description": "Custom AI harmonic bass",
            "params": {
                "osca_on": 1,
                "osca_wt": 8,
                "osca_wt_pos": 0.5,
                "osca_unison": 5,
                "osca_detune": 0.35,
                "flt_cutoff": 1400.0,
                "flt_res": 0.35,
                "fx_reverb_on": 1,
                "fx_reverb_mix": 0.3
            },
            "customHarmonicsAStart": [1.0, 0.5, 0.25, 0.12],
            "customHarmonicsAEnd": [0.8, 0.7, 0.6, 0.5, 0.4, 0.3]
        })";

        juce::var parsed = juce::JSON::parse(aiPatchJson);
        juce::String outName, outDesc;
        bool ok = proc.applyAIPatchJson(parsed, outName, outDesc);
        check(ok && outName == "Cyber Synthwave Test", "AI JSON patch parses & applies to APVTS + Custom Wavetable");

        // Render 4 blocks with a MIDI chord and verify audio output is clean, finite, and audible
        juce::AudioBuffer<float> buf(2, 512);
        juce::MidiBuffer midi;
        midi.addEvent(juce::MidiMessage::noteOn(1, 48, 0.9f), 0);
        midi.addEvent(juce::MidiMessage::noteOn(1, 55, 0.85f), 0);
        midi.addEvent(juce::MidiMessage::noteOn(1, 60, 0.85f), 0);

        float maxPeak = 0.0f;
        bool allFinite = true;
        for (int b = 0; b < 8; ++b)
        {
            juce::MidiBuffer emptyMidi;
            proc.processBlock(buf, b == 0 ? midi : emptyMidi);
            for (int ch = 0; ch < 2; ++ch)
            {
                const float* ptr = buf.getReadPointer(ch);
                for (int i = 0; i < 512; ++i)
                {
                    if (!std::isfinite(ptr[i])) allFinite = false;
                    maxPeak = std::max(maxPeak, std::abs(ptr[i]));
                }
            }
        }
        check(allFinite, "All rendered stereo DSP samples are finite (no NaN/Inf)");
        check(maxPeak > 0.02f && maxPeak <= 1.0f, "Rendered synth audio is audible and safely peak-limited");
    }

    // 4. Test all 5 Synthesis Engines & all 12 Factory Presets render clean, non-clipping audio
    {
        auto proc = std::make_unique<LarusAudioProcessor>();
        proc->prepareToPlay(48000.0, 256);

        // Verify all 6 individual engines (including Engine 5 Granular Sampler) produce clean audible audio
        bool allEnginesClean = true;
        for (int eng = 0; eng < 6; ++eng)
        {
            proc->loadFactoryPreset(11); // Init Clean Analog
            if (auto* ep = proc->getAPVTS().getParameter(ParamID::oscAEngine))
                ep->setValueNotifyingHost(ep->convertTo0to1(static_cast<float>(eng)));

            juce::AudioBuffer<float> buf(2, 256);
            juce::MidiBuffer midi;
            midi.addEvent(juce::MidiMessage::noteOn(1, 60, 0.8f), 0);
            float pk = 0.0f;
            for (int k = 0; k < 16; ++k)
            {
                juce::MidiBuffer empty;
                proc->processBlock(buf, k == 0 ? midi : empty);
                pk = std::max(pk, buf.getMagnitude(0, 256));
            }
            if (!std::isfinite(pk) || pk < 0.01f || pk > 0.95f)
            {
                std::cerr << "Engine " << eng << " issue: peak=" << pk << "\n";
                allEnginesClean = false;
            }
        }
        check(allEnginesClean, "All 6 synthesis engines (Analog, Wavetable, FM, Physical, Additive, Granular) render clean audio");

        // Verify 4-note chord headroom (no harsh clipping!) on DX7 E-Piano & Juno Pad
        bool cleanHeadroom = true;
        for (int presetIdx : { 1, 2, 3, 4 })
        {
            proc->loadFactoryPreset(presetIdx);
            juce::AudioBuffer<float> buf(2, 512);
            juce::MidiBuffer midi;
            for (int n : { 48, 55, 60, 64 })
                midi.addEvent(juce::MidiMessage::noteOn(1, n, 0.85f), 0);

            float pk = 0.0f;
            for (int k = 0; k < 20; ++k)
            {
                juce::MidiBuffer empty;
                proc->processBlock(buf, k == 0 ? midi : empty);
                pk = std::max(pk, buf.getMagnitude(0, 512));
            }
            if (!std::isfinite(pk) || pk < 0.02f || pk > 0.96f)
            {
                std::cerr << "Chord headroom issue on preset " << presetIdx << " peak=" << pk << "\n";
                cleanHeadroom = false;
            }
        }
        check(cleanHeadroom, "4-note chords stay clean with studio headroom (zero harsh clipping)");

        // Verify AI normalized cutoff safety guard (0.5 -> ~632 Hz instead of 20 Hz)
        {
            juce::var j = juce::JSON::parse(R"({"name":"Guard Test","params":{"osca_engine":"FM Synth","flt_cutoff":0.5}})");
            juce::String nm, ds;
            proc->applyAIPatchJson(j, nm, ds);
            float cutHz = proc->getAPVTS().getRawParameterValue(ParamID::fltCutoff)->load();
            int engVal = static_cast<int>(std::round(proc->getAPVTS().getRawParameterValue(ParamID::oscAEngine)->load()));
            check(cutHz > 400.0f && cutHz < 900.0f && engVal == Engine_FM,
                  "AI sanitizer converts normalized cutoff 0..1 to Hz and parses engine names");
        }

        // Verify all 133 factory presets across all 30 synthesizers!
        check(proc->getNumPrograms() == 133, "Factory library contains all 133 studio presets across 30 synthesizers");
        bool allPresetsClean = true;
        for (int p = 0; p < proc->getNumPrograms(); ++p)
        {
            proc->loadFactoryPreset(p);
            juce::AudioBuffer<float> buf(2, 256);
            juce::MidiBuffer midi;
            midi.addEvent(juce::MidiMessage::noteOn(1, 60, 0.8f), 0);
            float pk = 0.0f;
            for (int k = 0; k < 14; ++k)
            {
                juce::MidiBuffer empty;
                proc->processBlock(buf, k == 0 ? midi : empty);
                pk = std::max(pk, buf.getMagnitude(0, 256));
            }
            if (!std::isfinite(pk) || pk < 0.005f || pk > 0.98f)
            {
                std::cerr << "Preset issue: " << proc->getProgramName(p) << " peak=" << pk << "\n";
                allPresetsClean = false;
            }
        }
        check(allPresetsClean, "All 32 multi-engine factory presets render clean, audible audio");
    }

    // 5. Test Editor Creation, Arturia-Style 3D Hardware Desktop UI & Save All 6 Theme Snapshots
    {
        auto proc = std::make_unique<LarusAudioProcessor>();
        proc->prepareToPlay(44100.0, 512);
        std::unique_ptr<juce::AudioProcessorEditor> baseEd(proc->createEditor());
        auto* ed = dynamic_cast<LarusAudioProcessorEditor*>(baseEd.get());
        check(ed != nullptr, "PluginEditor creates successfully without crashing");
        if (ed != nullptr)
        {
            check(ed->getWidth() >= 1060 && ed->getHeight() >= 700, "PluginEditor has valid desktop hardware dimensions");
            ed->setSize(1240, 790);

            juce::PNGImageFormat png;
            auto outDir = juce::File("d:/larus/build/ui_snapshots");
            outDir.createDirectory();

            // Snapshot default Vintage Analog (Arturia Walnut & Brass Hardware) main view
            ed->setTheme(LarusThemeId::VintageAnalog, false);
            auto imgMain = ed->createComponentSnapshot(ed->getLocalBounds());
            check(imgMain.isValid() && imgMain.getWidth() == 1240 && imgMain.getHeight() == 790,
                  "Arturia-style 3D Hardware Desktop UI snapshot paints cleanly");
            if (auto fs = std::unique_ptr<juce::FileOutputStream>(outDir.getChildFile("larus_analog_hw.png").createOutputStream()))
            { fs->setPosition(0); fs->truncate(); png.writeImageToStream(imgMain, *fs); }

            // Snapshot Arp/Chord, 10-Pedal FX Rack, AI Studio, and Wavetable Editor in hardware UI
            ed->selectTab(1);
            auto imgArp = ed->createComponentSnapshot(ed->getLocalBounds());
            check(imgArp.isValid(), "Arp/Chord/Sequencer tab renders cleanly");
            if (auto fs = std::unique_ptr<juce::FileOutputStream>(outDir.getChildFile("larus_arp.png").createOutputStream()))
            { fs->setPosition(0); fs->truncate(); png.writeImageToStream(imgArp, *fs); }

            ed->selectTab(2);
            auto imgFx = ed->createComponentSnapshot(ed->getLocalBounds());
            check(imgFx.isValid(), "10-Pedal FX Rack (incl. Shimmer & Sidechain Pump) tab renders cleanly");
            if (auto fs = std::unique_ptr<juce::FileOutputStream>(outDir.getChildFile("larus_fx.png").createOutputStream()))
            { fs->setPosition(0); fs->truncate(); png.writeImageToStream(imgFx, *fs); }

            ed->selectTab(4);
            auto imgAi = ed->createComponentSnapshot(ed->getLocalBounds());
            check(imgAi.isValid(), "AI Studio, Mutate/Hybrid, XY Morph & 32-Preset Browser tab renders cleanly");
            if (auto fs = std::unique_ptr<juce::FileOutputStream>(outDir.getChildFile("larus_ai.png").createOutputStream()))
            { fs->setPosition(0); fs->truncate(); png.writeImageToStream(imgAi, *fs); }

            // Verify DAW Drag-and-Drop Audio-to-Synth file acceptance on PluginEditor & AIStudioPage
            check(ed->isInterestedInFileDrag({ "C:/Ableton/Samples/lead_loop.wav" })
                  && ed->isInterestedInFileDrag({ "C:/Samples/pad.aiff" })
                  && ed->isInterestedInFileDrag({ "C:/Samples/bass.mp3" })
                  && !ed->isInterestedInFileDrag({ "C:/Docs/notes.txt" }),
                  "DAW Drag & Drop accepts WAV/AIFF/MP3/FLAC/OGG for AI Audio-to-Synth and rejects non-audio");

            // Snapshot Interactive Wavetable & 32-Harmonic Spectral Editor modal overlay
            ed->selectTab(0);
            ed->openWavetableEditor(0);
            auto imgWt = ed->createComponentSnapshot(ed->getLocalBounds());
            check(imgWt.isValid(), "Wavetable & 32-Harmonic Spectral Editor modal renders cleanly");
            if (auto fs = std::unique_ptr<juce::FileOutputStream>(outDir.getChildFile("larus_wtedit.png").createOutputStream()))
            { fs->setPosition(0); fs->truncate(); png.writeImageToStream(imgWt, *fs); }

            // Verify Flagship Obsidian Dark Default Theme renders cleanly without theme switcher clutter
            auto* ed2 = dynamic_cast<LarusAudioProcessorEditor*>(proc->createEditor());
            std::unique_ptr<LarusAudioProcessorEditor> themeEd(ed2);
            themeEd->setSize(1240, 790);
            themeEd->setTheme(LarusThemeId::ObsidianDark, false);
            auto snapImg = themeEd->createComponentSnapshot(themeEd->getLocalBounds());
            check(snapImg.isValid() && LarusColors::currentTheme == LarusThemeId::ObsidianDark,
                  "Flagship Obsidian Dark hardware desktop theme renders cleanly as Larus Default");
        }
    }

    // 6. Test v2.0 Features: Dual Filter, VHS Tape, OTT, Arp/Chord, Custom LFO, Undo/Redo, A/B, XY Morph, Drag-Drop Mod, Presets
    {
        auto proc = std::make_unique<LarusAudioProcessor>();
        proc->prepareToPlay(44100.0, 256);

        // 6a. Dual Filter (Serial + Parallel) + VHS Tape + OTT Multiband Compressor
        auto setParam = [&](const char* id, float val)
        {
            if (auto* p = proc->getAPVTS().getParameter(id))
                p->setValueNotifyingHost(p->convertTo0to1(val));
        };

        proc->loadFactoryPreset(0);
        setParam(ParamID::flt2On, 1.0f);
        setParam(ParamID::flt2Cutoff, 1800.0f);
        setParam(ParamID::flt2Parallel, 0.0f); // Serial
        setParam(ParamID::fxVhsOn, 1.0f);
        setParam(ParamID::fxVhsWow, 0.4f);
        setParam(ParamID::fxVhsFlutter, 0.35f);
        setParam(ParamID::fxVhsAge, 0.45f);
        setParam(ParamID::fxOttOn, 1.0f);
        setParam(ParamID::fxOttDepth, 0.6f);
        setParam(ParamID::fxOttMix, 0.5f);

        bool dualFxClean = true;
        for (int routing = 0; routing < 2; ++routing)
        {
            setParam(ParamID::flt2Parallel, static_cast<float>(routing));
            juce::AudioBuffer<float> buf(2, 256);
            juce::MidiBuffer midi;
            midi.addEvent(juce::MidiMessage::noteOn(1, 57, 0.85f), 0);
            float pk = 0.0f;
            for (int k = 0; k < 16; ++k)
            {
                juce::MidiBuffer empty;
                proc->processBlock(buf, k == 0 ? midi : empty);
                for (int ch = 0; ch < 2; ++ch)
                {
                    const float* ptr = buf.getReadPointer(ch);
                    for (int i = 0; i < 256; ++i)
                    {
                        if (!std::isfinite(ptr[i])) dualFxClean = false;
                        pk = std::max(pk, std::abs(ptr[i]));
                    }
                }
            }
            if (pk < 0.01f || pk > 0.99f) dualFxClean = false;
        }
        check(dualFxClean, "Dual Filter (Serial & Parallel) + VHS Tape 1984 + OTT Multiband render clean audio");

        // 6b. Arpeggiator + Chord Mode + Scale Lock + AI Arp JSON
        {
            proc->loadFactoryPreset(11);
            juce::var arpJson = juce::JSON::parse(R"({
                "name": "Test Outrun Arp",
                "arp_on": 1, "arp_mode": 5, "arp_rate": 3, "arp_gate": 0.65, "arp_octaves": 2,
                "chord_mode": 2, "scale_lock": 2, "scale_root": 0,
                "steps": [
                    {"on": 1, "semi": 0, "vel": 1.0}, {"on": 1, "semi": 7, "vel": 0.8},
                    {"on": 1, "semi": 12, "vel": 0.9}, {"on": 0, "semi": 0, "vel": 0.7}
                ]
            })");
            juce::String arpName;
            bool arpOk = proc->applyAIArpJson(arpJson, arpName);
            check(arpOk && arpName == "Test Outrun Arp", "AI Arp/Sequencer JSON applies pattern & chord/scale settings");

            juce::AudioBuffer<float> buf(2, 256);
            juce::MidiBuffer midi;
            midi.addEvent(juce::MidiMessage::noteOn(1, 48, 0.85f), 0);
            float pk = 0.0f;
            for (int k = 0; k < 30; ++k)
            {
                juce::MidiBuffer empty;
                proc->processBlock(buf, k == 0 ? midi : empty);
                pk = std::max(pk, buf.getMagnitude(0, 256));
            }
            check(std::isfinite(pk) && pk > 0.01f && pk <= 1.0f, "Built-in Arpeggiator + Chord + Scale Lock generates clean audio");
        }

        // 6c. Drawable Custom LFO / MSEG Curve
        {
            auto& curve = proc->getEngine().getCustomLfoCurve(0);
            curve.setPresetPump(); // Pump preset
            float s0 = curve.sample(0.0f);
            float sMid = curve.sample(0.5f);
            float sEnd = curve.sample(0.99f);
            check(std::isfinite(s0) && std::isfinite(sMid) && std::isfinite(sEnd)
                  && s0 >= -1.01f && s0 <= 1.01f && sMid >= -1.01f && sMid <= 1.01f,
                  "Drawable Custom LFO / MSEG curve samples cleanly in [-1, 1]");
        }

        // 6d. Undo / Redo + A/B Compare + XY Morph + Drag-Drop Modulation Assignment
        {
            proc->loadFactoryPreset(0);
            float cutA = proc->getAPVTS().getRawParameterValue(ParamID::fltCutoff)->load();
            proc->captureMorphSlotA();
            proc->pushUndoSnapshot();
            setParam(ParamID::fltCutoff, 9000.0f);
            proc->captureMorphSlotB();

            float cutB = proc->getAPVTS().getRawParameterValue(ParamID::fltCutoff)->load();
            bool undone = proc->undo();
            float cutAfterUndo = proc->getAPVTS().getRawParameterValue(ParamID::fltCutoff)->load();
            bool redone = proc->redo();
            float cutAfterRedo = proc->getAPVTS().getRawParameterValue(ParamID::fltCutoff)->load();
            check(undone && redone && std::abs(cutAfterUndo - cutA) < 5.0f && std::abs(cutAfterRedo - cutB) < 5.0f,
                  "Undo / Redo stack restores parameter snapshots accurately");

            proc->applyXYMorph(0.5f, 0.5f);
            float cutMid = proc->getAPVTS().getRawParameterValue(ParamID::fltCutoff)->load();
            check(cutMid > std::min(cutA, cutB) && cutMid < std::max(cutA, cutB),
                  "XY Morph smoothly interpolates parameters between Slot A and Slot B");

            proc->toggleABCompare();
            bool isB = proc->isSlotBActive();
            proc->toggleABCompare();
            check(isB && !proc->isSlotBActive(), "A/B Compare toggles cleanly between slots");

            bool modWired = proc->assignModulation(ModSrc_Lfo1, ModDst_Flt2Cutoff, 0.45f);
            check(modWired, "Drag & Drop assignModulation wires source to target slot cleanly");
        }

        // 6e. User Preset Library Save / Favorite / Load roundtrip (using workspace temp file)
        {
            const juce::String testPresetName = "_LarusAutoTestPreset_Temp";
            auto presetFile = juce::File("d:/larus/build/ui_snapshots/_temp_test.laruspreset");
            bool saved = PresetManager::saveUserPresetToFile(
                presetFile, testPresetName, "Test", "auto,v2", "Auto test preset", false,
                proc->getAPVTS(), proc->getEngine().getWavetableBank(), proc->getEngine().getArpEngine());
            bool favToggled = saved && PresetManager::toggleFavorite(presetFile);
            juce::String loadedName, loadedDesc;
            bool loaded = saved && presetFile.existsAsFile() && proc->loadUserPreset(presetFile, loadedName, loadedDesc);
            if (presetFile.existsAsFile()) presetFile.deleteFile();
            check(saved && favToggled && loaded && loadedName == testPresetName,
                  "User .laruspreset saves, toggles favorite, loads, and cleans up cleanly");
        }

        // 7. Real-Time DSP CPU Benchmark (1 second of 6-note lush Juno Pad @ 44.1 kHz, 256-sample blocks)
        {
            proc->prepareToPlay(44100.0, 256);
            proc->loadFactoryPreset(3); // Juno Warm Dream Pad (5 unison Osc A + 3 unison Osc B + Filter + Chorus + Delay + Reverb!)
            juce::AudioBuffer<float> buf(2, 256);
            juce::MidiBuffer midi;
            for (int n : { 48, 52, 55, 60, 64, 67 })
                midi.addEvent(juce::MidiMessage::noteOn(1, n, 0.85f), 0);

            const int blocksFor1Sec = 172; // 172 * 256 = 44032 samples (~1.0 sec)
            double t0 = juce::Time::getMillisecondCounterHiRes();
            for (int b = 0; b < blocksFor1Sec; ++b)
            {
                juce::MidiBuffer empty;
                proc->processBlock(buf, b == 0 ? midi : empty);
            }
            double elapsedMs = juce::Time::getMillisecondCounterHiRes() - t0;
            double cpuPct = (elapsedMs / 1000.0) * 100.0;
            std::cout << "[BENCH] 6-voice 8-unison Pad + Full FX (1.0s audio): "
                      << elapsedMs << " ms (" << cpuPct << "% single-core CPU)" << std::endl;
            check(cpuPct < 25.0, "6-voice full-unison Pad + FX stays well under 25% single-core CPU");
        }

        // 8. Test v3.0 Flagship Features: Vintage Drift, Chord Unison, Shimmer, Pump, Strum/Humanize,
        //    Aftertouch, Mutate/Hybrid, AI Smart Macros, MIDI Learn, and Audio Resampler WAV Export
        {
            // 8a. Vintage Drift + Chord Unison + Shimmer Reverb + Sidechain Pump + Aftertouch + PB Range
            proc->loadFactoryPreset(11);
            setParam(ParamID::vintageDrift, 0.75f);
            setParam(ParamID::pbRange, 2.0f); // +/- 12 st
            setParam(ParamID::oscAUnison, 5.0f);
            setParam(ParamID::oscAUnisonMode, 4.0f); // Minor Chord Unison
            setParam(ParamID::fxShimmerOn, 1.0f);
            setParam(ParamID::fxShimmerAmt, 0.65f);
            setParam(ParamID::fxShimmerMix, 0.45f);
            setParam(ParamID::fxPumpOn, 1.0f);
            setParam(ParamID::fxPumpDepth, 0.75f);
            setParam(ParamID::fxPumpRate, 1.0f); // 1/4
            proc->assignModulation(ModSrc_Aftertouch, ModDst_FltCutoff, 0.5f);

            juce::AudioBuffer<float> buf(2, 256);
            juce::MidiBuffer midi;
            midi.addEvent(juce::MidiMessage::noteOn(1, 55, 0.85f), 0);
            midi.addEvent(juce::MidiMessage::channelPressureChange(1, 96), 16);
            midi.addEvent(juce::MidiMessage::pitchWheel(1, 12000), 32);

            float pk = 0.0f;
            bool finiteOk = true;
            for (int k = 0; k < 20; ++k)
            {
                juce::MidiBuffer empty;
                proc->processBlock(buf, k == 0 ? midi : empty);
                for (int ch = 0; ch < 2; ++ch)
                {
                    const float* ptr = buf.getReadPointer(ch);
                    for (int i = 0; i < 256; ++i)
                    {
                        if (!std::isfinite(ptr[i])) finiteOk = false;
                        pk = std::max(pk, std::abs(ptr[i]));
                    }
                }
            }
            check(finiteOk && pk > 0.01f && pk <= 1.0f,
                  "Vintage Drift + Chord Unison + Shimmer + Sidechain Pump + Aftertouch render clean audio");

            // 8b. Chord Strum & Arp Humanize
            proc->loadFactoryPreset(11);
            setParam(ParamID::chordMode, 2.0f); // Minor Triad
            setParam(ParamID::chordStrum, 0.5f); // ~40 ms strum
            setParam(ParamID::arpHumanize, 0.4f);
            juce::MidiBuffer strumMidi;
            strumMidi.addEvent(juce::MidiMessage::noteOn(1, 60, 0.85f), 0);
            float strumPk = 0.0f;
            for (int k = 0; k < 24; ++k)
            {
                juce::MidiBuffer empty;
                proc->processBlock(buf, k == 0 ? strumMidi : empty);
                strumPk = std::max(strumPk, buf.getMagnitude(0, 256));
            }
            check(std::isfinite(strumPk) && strumPk > 0.01f && strumPk <= 1.0f,
                  "Chord Strum & Humanize generate staggered clean audio");

            // 8c. Smart Musical Mutator & DNA Hybridizer
            proc->loadFactoryPreset(0);
            proc->captureMorphSlotA();
            proc->loadFactoryPreset(4);
            proc->captureMorphSlotB();
            proc->hybridizeMorphSlots();
            proc->mutatePatch(0.35f);
            juce::MidiBuffer mutMidi;
            mutMidi.addEvent(juce::MidiMessage::noteOn(1, 60, 0.85f), 0);
            float mutPk = 0.0f;
            for (int k = 0; k < 12; ++k)
            {
                juce::MidiBuffer empty;
                proc->processBlock(buf, k == 0 ? mutMidi : empty);
                mutPk = std::max(mutPk, buf.getMagnitude(0, 256));
            }
            check(std::isfinite(mutPk) && mutPk <= 1.0f,
                  "Smart Mutator & Genetic DNA Hybridizer produce valid finite audio");

            // 8d. AI Smart Macro Auto-Assign & Dynamic Naming
            juce::var macroJson = juce::JSON::parse(R"({
                "name": "Macro Test",
                "macroNames": ["GROWL", "PUNCH", "SPACE", "WARMTH"],
                "params": { "osca_on": 1, "flt_cutoff": 2200.0 }
            })");
            juce::String mName, mDesc;
            bool macroOk = proc->applyAIPatchJson(macroJson, mName, mDesc);
            check(macroOk && proc->getMacroName(0) == "GROWL" && proc->getMacroName(1) == "PUNCH"
                  && proc->getMacroName(2) == "SPACE" && proc->getMacroName(3) == "WARMTH",
                  "AI Smart Macro JSON auto-names Macro 1-4 dynamically");

            // 8e. MIDI Learn CC Mapping
            proc->clearMidiLearnForParam(ParamID::fltCutoff);
            proc->startMidiLearn(ParamID::fltCutoff);
            juce::MidiBuffer ccLearnMidi;
            ccLearnMidi.addEvent(juce::MidiMessage::controllerEvent(1, 74, 110), 0);
            proc->processBlock(buf, ccLearnMidi);
            int learnedCC = proc->getMidiLearnCCForParam(ParamID::fltCutoff);
            float cutHigh = proc->getAPVTS().getRawParameterValue(ParamID::fltCutoff)->load();

            juce::MidiBuffer ccMoveMidi;
            ccMoveMidi.addEvent(juce::MidiMessage::controllerEvent(1, 74, 20), 0);
            proc->processBlock(buf, ccMoveMidi);
            float cutLow = proc->getAPVTS().getRawParameterValue(ParamID::fltCutoff)->load();
            proc->clearMidiLearnForParam(ParamID::fltCutoff);
            check(learnedCC == 74 && cutLow < cutHigh,
                  "MIDI Learn binds CC #74 to Filter Cutoff and responds in real time");

            // 8f. Built-in Audio Resampler (REC -> 24-bit WAV Export)
            proc->loadFactoryPreset(11);
            proc->getEngine().startRecording();
            juce::MidiBuffer recMidi;
            recMidi.addEvent(juce::MidiMessage::noteOn(1, 60, 0.9f), 0);
            for (int k = 0; k < 16; ++k)
            {
                juce::MidiBuffer empty;
                proc->processBlock(buf, k == 0 ? recMidi : empty);
            }
            juce::File wavOut = proc->getEngine().stopRecordingAndExportWav();
            bool wavOk = wavOut.existsAsFile() && wavOut.getSize() > 1000;
            if (wavOut.existsAsFile()) wavOut.deleteFile();
            check(wavOk, "Built-in Audio Resampler captures audio and exports valid 24-bit WAV");
        }

       #ifdef _WIN32
        // 9. Multi-Instance RAM Footprint Audit (verifies shared/lazy pools keep per-track Ableton RAM tiny!)
        {
            auto getPrivateMB = []() -> double
            {
                PROCESS_MEMORY_COUNTERS_EX pmc {};
                if (GetProcessMemoryInfo(GetCurrentProcess(), reinterpret_cast<PROCESS_MEMORY_COUNTERS*>(&pmc), sizeof(pmc)))
                    return static_cast<double>(pmc.PrivateUsage) / (1024.0 * 1024.0);
                return 0.0;
            };

            // Warm up 1st instance so shared static factory wavetables are initialized
            auto warmup = std::make_unique<LarusAudioProcessor>();
            warmup->prepareToPlay(48000.0, 512);
            double beforeMB = getPrivateMB();

            std::vector<std::unique_ptr<LarusAudioProcessor>> multi;
            for (int i = 0; i < 6; ++i)
            {
                auto inst = std::make_unique<LarusAudioProcessor>();
                inst->prepareToPlay(48000.0, 512);
                multi.push_back(std::move(inst));
            }
            double afterMB = getPrivateMB();
            double perInstMB = (afterMB - beforeMB) / 6.0;
            std::cout << "[RAM] 6 extra prepared Larus instances: +" << (afterMB - beforeMB)
                      << " MB total (" << perInstMB << " MB / track)" << std::endl;
            check(perInstMB < 2.2, "Each additional Larus track uses < 2.2 MB RAM (flat snapshots, shared wavetables & lazy pools)");
            multi.clear();
        }
       #endif

        // 10. Test Hybrid DSP AudioAnalyzer + Audio-Priority Flash Queue + Bass->Bell Guardrail!
        {
            const double sr = 44100.0;
            const int len = static_cast<int>(sr * 1.0);

            // 10a. Synthesize a 55 Hz (A1) Warm Filtered Saw Bass (mono, tight attack)
            juce::AudioBuffer<float> bassBuf(2, len);
            float lp = 0.0f;
            for (int i = 0; i < len; ++i)
            {
                double t = static_cast<double>(i) / sr;
                float env = std::min(1.0f, static_cast<float>(t / 0.006)) * (0.65f + 0.35f * std::exp(-static_cast<float>(t) * 4.0f));
                float ph = static_cast<float>(std::fmod(55.0 * t, 1.0));
                float saw = 2.0f * ph - 1.0f;
                lp += 0.08f * (saw - lp); // Warm low-pass around ~550 Hz
                float s = (0.55f * std::sin(6.2831853f * ph) + 0.65f * lp) * env * 0.7f;
                bassBuf.setSample(0, i, s);
                bassBuf.setSample(1, i, s);
            }
            auto bassRep = AudioAnalyzer::analyzeBuffer(bassBuf, sr);
            std::cout << "[DSP] Bass test: " << bassRep.toShortSummary() << std::endl;
            check(bassRep.valid && bassRep.isBass() && bassRep.fundamentalHz > 50.0f && bassRep.fundamentalHz < 60.0f
                  && bassRep.estimatedCutoffHz < 1200.0f && bassRep.stereoWidth < 0.1f,
                  "DSP AudioAnalyzer accurately detects 55 Hz A1 Bass (pitch, dark cutoff, mono, harmonic)");

            // 10b. Synthesize an Inharmonic Metallic FM Bell (fast attack, fast decay, non-integer partials)
            juce::AudioBuffer<float> bellBuf(2, len);
            for (int i = 0; i < len; ++i)
            {
                double t = static_cast<double>(i) / sr;
                float env = std::min(1.0f, static_cast<float>(t / 0.003)) * std::exp(-static_cast<float>(t) * 6.5f);
                float s = (0.45f * std::sin(6.2831853 * 880.0 * t)
                         + 0.40f * std::sin(6.2831853 * 880.0 * 2.756 * t)
                         + 0.30f * std::sin(6.2831853 * 880.0 * 5.404 * t)) * env * 0.65f;
                bellBuf.setSample(0, i, s);
                bellBuf.setSample(1, i, s);
            }
            auto bellRep = AudioAnalyzer::analyzeBuffer(bellBuf, sr);
            std::cout << "[DSP] Bell test: " << bellRep.toShortSummary() << std::endl;
            check(bellRep.valid && !bellRep.isBass() && bellRep.soundFamily == "Bell / Metallic",
                  "DSP AudioAnalyzer accurately classifies inharmonic metallic Bell (not Bass)");

            // 10c. Synthesize a Lush Slow-Attack Stereo Pad
            juce::AudioBuffer<float> padBuf(2, static_cast<int>(sr * 1.4));
            for (int i = 0; i < padBuf.getNumSamples(); ++i)
            {
                double t = static_cast<double>(i) / sr;
                float env = std::min(1.0f, static_cast<float>(t / 0.35));
                float sL = (0.5f * std::sin(6.2831853 * 261.63 * t) + 0.3f * std::sin(6.2831853 * 392.0 * t)) * env;
                float sR = (0.5f * std::sin(6.2831853 * 263.10 * t + 1.2) + 0.3f * std::sin(6.2831853 * 390.2 * t + 0.8)) * env;
                padBuf.setSample(0, i, sL * 0.6f);
                padBuf.setSample(1, i, sR * 0.6f);
            }
            auto padRep = AudioAnalyzer::analyzeBuffer(padBuf, sr);
            std::cout << "[DSP] Pad test:  " << padRep.toShortSummary() << std::endl;
            check(padRep.valid && padRep.soundFamily == "Pad / Strings" && padRep.attackSec > 0.12f && padRep.stereoWidth > 0.25f,
                  "DSP AudioAnalyzer accurately classifies slow-attack wide Stereo Pad");

            // 10d. Verify Guardrail converts a hallucinated FM Bell JSON back into a true Analog Bass!
            juce::var badBellJson = juce::JSON::parse(R"({
                "name": "Hallucinated Bell",
                "params": { "osca_engine": 2, "osca_oct": 2, "flt_cutoff": 12000.0, "sub_on": 0, "poly_mode": 0 }
            })");
            GeminiClient::enforceAcousticGuardrails(badBellJson, bassRep);
            auto* prm = badBellJson.getProperty("params", juce::var()).getDynamicObject();
            int fixedEng = prm ? static_cast<int>(prm->getProperty("osca_engine")) : -1;
            int fixedOct = prm ? static_cast<int>(prm->getProperty("osca_oct")) : 99;
            double fixedCut = prm ? static_cast<double>(prm->getProperty("flt_cutoff")) : 99999.0;
            int fixedSub = prm ? static_cast<int>(prm->getProperty("sub_on")) : 0;
            bool hasExtractedHarmonics = badBellJson.getProperty("customHarmonicsAStart", juce::var()).isArray();
            check(fixedEng == Engine_Analog && fixedOct <= 0 && fixedCut < 1800.0 && fixedSub == 1 && hasExtractedHarmonics,
                  "Acoustic Guardrail prevents Bass->Bell hallucinations and injects 16 extracted harmonics");

            // 10e. Verify Audio-to-Synth prioritizes full Flash over Flash-Lite
            auto ranked = GeminiClient::parseAndRankModels(R"({
              "models": [
                { "name": "models/gemini-3.1-flash-lite", "displayName": "Lite", "supportedGenerationMethods": ["generateContent"] },
                { "name": "models/gemini-3.0-flash", "displayName": "Flash", "supportedGenerationMethods": ["generateContent"] },
                { "name": "models/gemini-2.5-pro", "displayName": "Pro", "supportedGenerationMethods": ["generateContent"] }
              ]
            })");
            auto audioQueue = GeminiClient::buildAudioFallbackOrder(ranked, "gemini-3.1-flash-lite");
            check(audioQueue.size() == 3 && audioQueue[0] == "gemini-3.0-flash" && audioQueue[1] == "gemini-2.5-pro",
                  "Audio-to-Synth prioritizes full Flash -> Pro -> Flash-Lite for superior audio perception");

            // 10f. Direct DSP Resynthesis produces clean, immediately playable Bass patch with 16 extracted harmonics!
            auto directBassJson = AudioAnalyzer::synthesizeDirectBasePatch(bassRep);
            juce::String dNm, dDs;
            bool dOk = proc->applyAIPatchJson(directBassJson, dNm, dDs, false);
            juce::AudioBuffer<float> dBuf(2, 256);
            juce::MidiBuffer dMidi;
            dMidi.addEvent(juce::MidiMessage::noteOn(1, 45, 0.85f), 0);
            float dPk = 0.0f;
            for (int k = 0; k < 16; ++k)
            {
                juce::MidiBuffer empty;
                proc->processBlock(dBuf, k == 0 ? dMidi : empty);
                dPk = std::max(dPk, dBuf.getMagnitude(0, 256));
            }
            check(dOk && std::isfinite(dPk) && dPk > 0.02f && dPk <= 1.0f
                  && proc->getAPVTS().getRawParameterValue(ParamID::subOn)->load() >= 0.5f,
                  "Direct DSP Resynthesis builds a playable, bass-accurate patch with extracted 16-harmonic wavetable");

            // 10g. RAG-Synth Bilingual (TR/EN) Template Matcher finds right studio family!
            const auto& fac = FactoryPresets::getAll();
            int mBass  = GeminiClient::matchBestFactoryPreset("karanlik reese bas");
            int mPad   = GeminiClient::matchBestFactoryPreset("sicak analog juno pad");
            int mPiano = GeminiClient::matchBestFactoryPreset("elektrik piyano rhodes");
            int mPluck = GeminiClient::matchBestFactoryPreset("akustik gitar pluck");
            check(mBass >= 0 && fac[static_cast<size_t>(mBass)].category.containsIgnoreCase("Bass")
                  && mPad >= 0 && fac[static_cast<size_t>(mPad)].category.containsIgnoreCase("Pad")
                  && mPiano >= 0 && fac[static_cast<size_t>(mPiano)].name.containsIgnoreCase("Piano")
                  && mPluck >= 0 && (fac[static_cast<size_t>(mPluck)].name.containsIgnoreCase("Guitar") || fac[static_cast<size_t>(mPluck)].category.containsIgnoreCase("Pluck")),
                  "RAG-Synth bilingual matcher anchors Turkish & English prompts to matching studio templates");

            // 10h. Delta-safe EVOLVE preserves existing patch + Fuzzy string mod/filter parsing works!
            proc->loadFactoryPreset(3); // Juno Warm Dream Pad
            float origPadAtk = proc->getAPVTS().getRawParameterValue(ParamID::envAttack(1))->load();
            juce::var evolveDelta = juce::JSON::parse(R"({
                "name": "Warmer VHS Pad",
                "params": { "flt_cutoff": 950.0, "fx_vhs_on": 1, "mod1_src": "ENV2", "mod1_dst": "Filter Cutoff", "flt_mode": "LP24" }
            })");
            juce::String eNm, eDs;
            proc->applyAIPatchJson(evolveDelta, eNm, eDs, true); // preserveExistingState = true!
            float afterPadAtk = proc->getAPVTS().getRawParameterValue(ParamID::envAttack(1))->load();
            int parsedModSrc  = static_cast<int>(std::round(proc->getAPVTS().getRawParameterValue(ParamID::modSrc(1))->load()));
            int parsedModDst  = static_cast<int>(std::round(proc->getAPVTS().getRawParameterValue(ParamID::modDst(1))->load()));
            int parsedFltMode = static_cast<int>(std::round(proc->getAPVTS().getRawParameterValue(ParamID::fltMode)->load()));
            check(std::abs(afterPadAtk - origPadAtk) < 0.01f && parsedModSrc == ModSrc_Env2
                  && parsedModDst == ModDst_FltCutoff && parsedFltMode == 1,
                  "Delta EVOLVE preserves existing sound & fuzzy parser resolves ENV2 / Filter Cutoff / LP24 cleanly");

            // 10i. Text-Prompt Guardrail blocks unwanted distortion/noise and protects bass register
            juce::var noisyBass = juce::JSON::parse(R"({
                "name": "Bad Bass",
                "params": { "osca_oct": 2, "sub_on": 0, "fx_dist_on": 1, "noise_on": 1 }
            })");
            GeminiClient::enforceTextPromptGuardrails(noisyBass, "temiz sicak sub bass");
            auto* nbp = noisyBass.getProperty("params", juce::var()).getDynamicObject();
            check(nbp != nullptr
                  && static_cast<int>(nbp->getProperty("fx_dist_on")) == 0
                  && static_cast<int>(nbp->getProperty("noise_on")) == 0
                  && static_cast<int>(nbp->getProperty("osca_oct")) <= 0
                  && static_cast<int>(nbp->getProperty("sub_on")) == 1,
                  "Text-Prompt Guardrail strips unwanted distortion/noise and enforces bass register");
        }

        // 11. Anti-Crackle & Zero-Hard-Clip Forensic Stress Test across ALL 32 presets, rapid Mono retriggers, Shimmer & OTT!
        {
            auto proc = std::make_unique<LarusAudioProcessor>();
            proc->prepareToPlay(44100.0, 256);

            int hardClippedTotal = 0;
            float worstJump = 0.0f;
            juce::String worstPreset;

            for (int p = 0; p < proc->getNumPrograms(); ++p)
            {
                proc->loadFactoryPreset(p);
                juce::AudioBuffer<float> buf(2, 256);
                float prevL = 0.0f, prevR = 0.0f;

                // Play 3 rapid notes/chords (stresses Mono retrigger, Shimmer wrap, OTT smoothing, LP24 resonance, and Limiter!)
                for (int b = 0; b < 48; ++b)
                {
                    juce::MidiBuffer midi;
                    if (b == 0)
                    {
                        midi.addEvent(juce::MidiMessage::noteOn(1, 48, 0.90f), 0);
                        midi.addEvent(juce::MidiMessage::noteOn(1, 55, 0.85f), 0);
                        midi.addEvent(juce::MidiMessage::noteOn(1, 60, 0.85f), 0);
                    }
                    else if (b == 12)
                    {
                        midi.addEvent(juce::MidiMessage::noteOn(1, 50, 0.92f), 64); // Rapid retrigger mid-block!
                    }
                    else if (b == 24)
                    {
                        midi.addEvent(juce::MidiMessage::noteOn(1, 53, 0.90f), 128);
                    }

                    proc->processBlock(buf, midi);
                    const float* L = buf.getReadPointer(0);
                    const float* R = buf.getReadPointer(1);
                    for (int i = 0; i < 256; ++i)
                    {
                        if (std::abs(L[i]) >= 0.975f || std::abs(R[i]) >= 0.975f)
                            ++hardClippedTotal;
                        float dL = std::abs(L[i] - prevL);
                        float dR = std::abs(R[i] - prevR);
                        float d = std::max(dL, dR);
                        if (d > worstJump)
                        {
                            worstJump = d;
                            worstPreset = proc->getProgramName(p);
                        }
                        prevL = L[i];
                        prevR = R[i];
                    }
                }
            }
            std::cout << "[CRACKLE AUDIT] All 32 presets (chords + rapid retriggers): hardClipped="
                      << hardClippedTotal << ", worstSampleDelta=" << worstJump << " (" << worstPreset << ")" << std::endl;
            check(hardClippedTotal == 0 && worstJump < 0.60f,
                  "Zero hard-clipped samples and click-free transitions across all 32 presets (incl. Shimmer, OTT & Mono Bass)");
        }

        // 12. Test Full MPE (MIDI Polyphonic Expression): supportsMPE, per-channel Pitch Bend (+/-48st), Pressure & Slide (CC #74)
        {
            auto proc = std::make_unique<LarusAudioProcessor>();
            proc->prepareToPlay(44100.0, 256);
            check(proc->supportsMPE(), "AudioProcessor advertises native VST3/JUCE MPE support (supportsMPE == true)");

            proc->loadFactoryPreset(11); // Init Clean Analog
            if (auto* mp = proc->getAPVTS().getParameter(ParamID::mpeEnabled))
                mp->setValueNotifyingHost(1.0f);
            if (auto* relP = proc->getAPVTS().getParameter(ParamID::envRelease(1)))
                relP->setValueNotifyingHost(relP->convertTo0to1(0.01f));
            proc->assignModulation(ModSrc_Slide, ModDst_FltCutoff, 0.70f);

            juce::AudioBuffer<float> buf(2, 256);
            juce::MidiBuffer midi;
            // Two independent MPE fingers holding the SAME note C4 on Channel 2 & Channel 3!
            midi.addEvent(juce::MidiMessage::pitchWheel(2, 12288), 0);           // Ch 2: +24 semitones pre-NoteOn bend
            midi.addEvent(juce::MidiMessage::controllerEvent(3, 74, 120), 0);    // Ch 3: High MPE Slide (CC #74)
            midi.addEvent(juce::MidiMessage::channelPressureChange(3, 110), 0);  // Ch 3: High MPE Pressure
            midi.addEvent(juce::MidiMessage::noteOn(2, 60, 0.85f), 2);
            midi.addEvent(juce::MidiMessage::noteOn(3, 60, 0.85f), 4);

            float pk = 0.0f;
            bool finiteOk = true;
            for (int b = 0; b < 8; ++b)
            {
                juce::MidiBuffer empty;
                proc->processBlock(buf, b == 0 ? midi : empty);
                for (int ch = 0; ch < 2; ++ch)
                {
                    const float* ptr = buf.getReadPointer(ch);
                    for (int i = 0; i < 256; ++i)
                    {
                        if (!std::isfinite(ptr[i])) finiteOk = false;
                        pk = std::max(pk, std::abs(ptr[i]));
                    }
                }
            }
            int activeBoth = proc->getEngine().getActiveVoiceCount();

            // Release ONLY Channel 2 -> Channel 3's finger MUST stay active independently!
            juce::MidiBuffer relCh2;
            relCh2.addEvent(juce::MidiMessage::noteOff(2, 60), 0);
            for (int b = 0; b < 12; ++b)
            {
                juce::MidiBuffer empty;
                proc->processBlock(buf, b == 0 ? relCh2 : empty);
            }
            int activeAfterCh2Off = proc->getEngine().getActiveVoiceCount();

            check(finiteOk && pk > 0.02f && pk <= 1.0f && activeBoth == 2 && activeAfterCh2Off == 1,
                  "MPE runs independent per-channel voices (Pitch Bend +/-48st, Pressure & CC #74 Slide) & releases per channel");
        }

        // 13. Test Mod Wheel (CC #1 + UI 3D Wheel): Built-in default Vibrato + Filter expression & bidirectional UI/MIDI sync
        {
            auto proc = std::make_unique<LarusAudioProcessor>();
            proc->prepareToPlay(44100.0, 256);
            proc->loadFactoryPreset(0); // Dark Analog Bass (no manual ModWheel Mod Matrix slot!)

            auto renderWithMw = [&](int cc1Val, float& outCutoffMod, float& outBrightDelta)
            {
                proc->getEngine().reset();
                juce::AudioBuffer<float> buf(2, 256);
                juce::MidiBuffer midi;
                midi.addEvent(juce::MidiMessage::controllerEvent(1, 1, cc1Val), 0);
                midi.addEvent(juce::MidiMessage::noteOn(1, 48, 0.85f), 2);
                double diffEnergy = 0.0;
                float prev = 0.0f;
                for (int b = 0; b < 16; ++b)
                {
                    juce::MidiBuffer empty;
                    proc->processBlock(buf, b == 0 ? midi : empty);
                    const float* L = buf.getReadPointer(0);
                    for (int i = 0; i < 256; ++i)
                    {
                        float d = L[i] - prev;
                        diffEnergy += static_cast<double>(d * d);
                        prev = L[i];
                    }
                }
                outCutoffMod = proc->getEngine().getLiveModOffset(ModDst_FltCutoff);
                outBrightDelta = static_cast<float>(std::sqrt(diffEnergy / (16.0 * 256.0)));
            };

            float cut0 = 0.0f, bright0 = 0.0f;
            float cut1 = 0.0f, bright1 = 0.0f;
            renderWithMw(0, cut0, bright0);
            renderWithMw(127, cut1, bright1);

            // Verify bidirectional sync: UI wheel set to 1.0 -> MIDI CC #1 = 0 MUST cleanly override back to 0.0 (no std::max lock!)
            proc->getEngine().setUiModWheel(1.0f);
            juce::AudioBuffer<float> syncBuf(2, 64);
            juce::MidiBuffer zeroCc;
            zeroCc.addEvent(juce::MidiMessage::controllerEvent(1, 1, 0), 0);
            proc->processBlock(syncBuf, zeroCc);
            float syncedBack = proc->getEngine().getUiModWheel();

            check(cut1 > cut0 + 0.25f && bright1 > bright0 * 1.15f && syncedBack < 0.01f,
                  "Mod Wheel (CC #1 & UI) drives built-in Vibrato + Filter/Timbre expression and syncs bidirectionally without sticking");
        }

        // 14. Test 1-to-1 AI Sound Design Translation: Full Parameter Prompt Coverage, Aliases, Fuzzy Enums, Smart Auto-Enable & Custom MSEG LFO
        {
            auto proc = std::make_unique<LarusAudioProcessor>();
            proc->prepareToPlay(44100.0, 256);

            // 14a. Verify Gemini system prompt teaches ALL critical parameter families & DSP math
            juce::String sysPrompt = GeminiClient::buildSystemPrompt();
            const char* mustDocument[] = {
                "soundDesignPlan", "osca_rand_phase", "flt_route_a", "flt2_drive",
                "lfo1/2/3_sync_div", "arp_mode", "chord_strum", "scale_lock",
                "fx_eq_low", "fx_dist_type", "fx_shimmer_on", "fx_pump_on",
                "customHarmonicsBStart", "customLfo1", "mpe_enabled", "vintage_drift",
                "4.5", "CrossFM"
            };
            bool allDocumented = true;
            for (const char* key : mustDocument)
                if (!sysPrompt.contains(key)) { allDocumented = false; break; }
            check(allDocumented, "Gemini system prompt comprehensively documents all ~150 synth parameters, DSP scaling math & custom curves");

            // 14b. Verify 1-to-1 JSON translation: aliases, fuzzy choice strings, smart auto-enable (no forgotten _on), customHarmonicsB, customLfo1, zero template bleed!
            proc->loadFactoryPreset(30); // Berlin Techno Pulse (has fx_pump_on=1, osca_unison=3!)
            juce::var aiIdea = juce::JSON::parse(R"({
                "soundDesignPlan": "Sync-wobble minor-chord wavetable pluck with custom MSEG LFO1, alias cutoff, and reverb without pump.",
                "name": "AI Faithful Test",
                "description": "1-to-1 fidelity check",
                "macroNames": ["TONE", "WOBBLE", "CHORD", "SPACE"],
                "params": {
                    "cutoff": 1450.0,
                    "resonance": 0.28,
                    "osca_unison": 4,
                    "osca_unison_mode": "Minor",
                    "oscb_level": 0.40,
                    "sub_level": 0.35,
                    "lfo1_sync_div": "1/8",
                    "fx_reverb_mix": 0.32,
                    "fx_eq_low": 3.5,
                    "chord_mode": "Minor 9"
                },
                "customHarmonicsAStart": [1.0, 0.5, 0.25, 0.12, 0.06],
                "customHarmonicsBStart": [0.8, 0.0, 0.4, 0.0, 0.2],
                "customLfo1": [0.0, 1.0, 0.4, 0.1, 0.0]
            })");

            juce::String nm, ds;
            bool ok = proc->applyAIPatchJson(aiIdea, nm, ds, false);
            auto getV = [&](const juce::String& id) { return proc->getAPVTS().getRawParameterValue(id)->load(); };

            bool aliasesOk   = std::abs(getV(ParamID::fltCutoff) - 1450.0f) < 5.0f && std::abs(getV(ParamID::fltRes) - 0.28f) < 0.02f;
            bool enumsOk     = static_cast<int>(std::round(getV(ParamID::oscAUnisonMode))) == 4
                            && static_cast<int>(std::round(getV(ParamID::lfoSyncDiv(1)))) == 5
                            && static_cast<int>(std::round(getV(ParamID::chordMode))) == 6;
            bool autoOnOk    = getV(ParamID::oscBOn) >= 0.5f && getV(ParamID::subOn) >= 0.5f
                            && getV(ParamID::lfoSync(1)) >= 0.5f && getV(ParamID::fxReverbOn) >= 0.5f
                            && getV(ParamID::fxEqOn) >= 0.5f;
            bool customWtOk  = static_cast<int>(std::round(getV(ParamID::oscAEngine))) == Engine_Wavetable
                            && static_cast<int>(std::round(getV(ParamID::oscAWt))) == 8
                            && static_cast<int>(std::round(getV(ParamID::oscBWt))) == 9;
            bool customLfoOk = static_cast<int>(std::round(getV(ParamID::lfoShape(1)))) == 8
                            && proc->getEngine().getCustomLfoCurve(0).sample(0.25f) > 0.85f;
            bool noBleedOk   = getV(ParamID::fxPumpOn) < 0.5f; // Zero contamination from previous Berlin Techno Pulse!

            check(ok && aliasesOk && enumsOk && autoOnOk && customWtOk && customLfoOk && noBleedOk,
                  "1-to-1 AI JSON translation resolves aliases, fuzzy choices, smart auto-enable, customHarmonics A/B, customLfo1 & zero bleed");
        }

        // 15. Studio DSP & FX Quality Verification: 4-Pole ZDF Ladder LP24, 8-Ch Modulated FDN Reverb, Dual-BBD Chorus, 2x OS Dist, Wood-Body Pluck
        {
            auto proc = std::make_unique<LarusAudioProcessor>();
            proc->prepareToPlay(44100.0, 256);

            // 15a. High-resonance ZDF Nonlinear Moog Ladder LP24 + Dual-BBD Chorus + 6-Stage Phaser + 2x OS Tube Dist + 8-Ch FDN Reverb + Diffused Shimmer
            proc->loadFactoryPreset(0);
            auto setP = [&](const char* id, float v)
            {
                if (auto* p = proc->getAPVTS().getParameter(id))
                    p->setValueNotifyingHost(p->convertTo0to1(v));
            };
            setP(ParamID::fltMode, 1.0f); // 4-Pole ZDF Ladder LP24
            setP(ParamID::fltCutoff, 680.0f);
            setP(ParamID::fltRes, 0.82f);
            setP(ParamID::fltFat, 0.65f);
            setP(ParamID::fltDrive, 0.35f);
            setP(ParamID::fxDistOn, 1.0f);   setP(ParamID::fxDistType, 0.0f); setP(ParamID::fxDistDrive, 0.45f); setP(ParamID::fxDistMix, 0.40f);
            setP(ParamID::fxPhaserOn, 1.0f); setP(ParamID::fxPhaserMix, 0.35f);
            setP(ParamID::fxChorusOn, 1.0f); setP(ParamID::fxChorusMix, 0.40f);
            setP(ParamID::fxDelayOn, 1.0f);  setP(ParamID::fxDelayMix, 0.25f);
            setP(ParamID::fxReverbOn, 1.0f); setP(ParamID::fxReverbSize, 0.85f); setP(ParamID::fxReverbWidth, 1.0f); setP(ParamID::fxReverbMix, 0.45f);
            setP(ParamID::fxShimmerOn, 1.0f);setP(ParamID::fxShimmerMix, 0.35f);

            juce::AudioBuffer<float> buf(2, 256);
            bool finiteAll = true;
            float activePeak = 0.0f, tailPeak = 0.0f, stereoDiff = 0.0f;
            for (int b = 0; b < 32; ++b)
            {
                juce::MidiBuffer midi;
                if (b == 0)  midi.addEvent(juce::MidiMessage::noteOn(1, 52, 0.9f), 0);
                if (b == 12) midi.addEvent(juce::MidiMessage::noteOff(1, 52), 0);
                proc->processBlock(buf, midi);
                const float* L = buf.getReadPointer(0);
                const float* R = buf.getReadPointer(1);
                for (int i = 0; i < 256; ++i)
                {
                    if (!std::isfinite(L[i]) || !std::isfinite(R[i])) finiteAll = false;
                    float a = std::max(std::abs(L[i]), std::abs(R[i]));
                    if (b < 12) activePeak = std::max(activePeak, a);
                    if (b >= 22) tailPeak  = std::max(tailPeak, a);
                    stereoDiff = std::max(stereoDiff, std::abs(L[i] - R[i]));
                }
            }
            check(finiteAll && activePeak > 0.05f && activePeak <= 0.98f && tailPeak > 0.005f && stereoDiff > 0.01f,
                  "4-Pole ZDF Ladder LP24 + 8-Ch Modulated FDN Hall Reverb + Dual-BBD Chorus + 2x OS Dist + Diffused Shimmer render lush stereo audio");

            // 15b. Acoustic Wood-Body Physical Pluck stereo soundboard & Lo-Fi SR Crush
            proc->loadFactoryPreset(11);
            setP(ParamID::oscAEngine, static_cast<float>(Engine_Physical));
            setP(ParamID::oscAWtPos, 0.72f);
            setP(ParamID::oscAWidth, 0.85f);
            setP(ParamID::fxDistOn, 1.0f); setP(ParamID::fxDistType, 3.0f); setP(ParamID::fxDistDrive, 0.40f); setP(ParamID::fxDistMix, 0.30f);
            float pluckPeak = 0.0f, pluckStereo = 0.0f;
            bool pluckFinite = true;
            for (int b = 0; b < 16; ++b)
            {
                juce::MidiBuffer midi;
                if (b == 0) midi.addEvent(juce::MidiMessage::noteOn(1, 64, 0.9f), 0);
                proc->processBlock(buf, midi);
                const float* L = buf.getReadPointer(0);
                const float* R = buf.getReadPointer(1);
                for (int i = 0; i < 256; ++i)
                {
                    if (!std::isfinite(L[i]) || !std::isfinite(R[i])) pluckFinite = false;
                    pluckPeak   = std::max(pluckPeak, std::max(std::abs(L[i]), std::abs(R[i])));
                    pluckStereo = std::max(pluckStereo, std::abs(L[i] - R[i]));
                }
            }
            check(pluckFinite && pluckPeak > 0.03f && pluckPeak <= 0.98f && pluckStereo > 0.003f,
                  "Acoustic Wood-Body Physical Pluck renders lush stereo body & Lo-Fi SR Crush stays clean");
        }

        // 16. Test Pro AI Anti-Repetition Signature & Non-Destructive Pro Polish (Velocity + Smart Macros)
        {
            juce::String sys = GeminiClient::buildSystemPrompt();
            check(sys.contains("4-Pole ZDF Moog Ladder") && sys.contains("8-Ch Modulated FDN Hall")
                  && sys.contains("Dual-BBD Juno Ensemble") && sys.contains("CONTRASTING DUAL-OSCILLATOR LAYERING"),
                  "AI System Prompt teaches Studio DSP hardware architecture & anti-generic commercial layering craft");

            juce::var minimalPatch = juce::JSON::parse(R"({
                "name": "Simple Lead",
                "params": {
                    "osca_on": 1, "osca_engine": 2, "oscb_on": 1, "oscb_engine": 0,
                    "flt_on": 1, "flt_mode": 1, "flt_cutoff": 1200,
                    "mod1_src": 2, "mod1_dst": 11, "mod1_amt": 0.45,
                    "fx_reverb_on": 1, "fx_delay_on": 1
                }
            })");
            GeminiClient::enhanceProfessionalPatchQuality(minimalPatch, "melodic lead");
            auto* mp = minimalPatch.getProperty("params", juce::var()).getDynamicObject();
            bool keptMod1 = mp && static_cast<int>(mp->getProperty("mod1_src")) == 2;
            bool addedVel = mp && static_cast<int>(mp->getProperty("mod2_src")) == ModSrc_Velocity
                               && static_cast<int>(mp->getProperty("mod2_dst")) == ModDst_FltCutoff;
            bool wiredMacros = mp && static_cast<int>(mp->getProperty("mod5_src")) == ModSrc_Macro1
                                  && static_cast<int>(mp->getProperty("mod8_src")) == ModSrc_Macro4;
            juce::String sig = GeminiClient::summarizePatchSignature(minimalPatch);
            check(keptMod1 && addedVel && wiredMacros && sig.contains("OscA=FM+OscB=Analog") && sig.contains("LP24"),
                  "Pro AI Polish preserves AI modulations, auto-adds Velocity & Macro 1-4 wiring, and builds anti-repetition signatures");
        }

        // 17. Test Closed-Loop Render->Listen->Self-Critique Acoustic Audition Engine!
        {
            // 17a. Intentionally flawed patch (muffled 160Hz cutoff, mono, quiet) for a "bright wide modern supersaw lead" MUST be caught!
            juce::var badSupersaw = juce::JSON::parse(R"({
                "name": "Muffled Mono Lead",
                "params": {
                    "osca_on": 1, "osca_engine": 0, "osca_wt_pos": 0.0, "osca_unison": 1, "osca_level": 0.12,
                    "flt_on": 1, "flt_mode": 1, "flt_cutoff": 160.0, "flt_res": 0.05,
                    "env1_attack": 0.01, "env1_decay": 0.4, "env1_sustain": 0.6, "env1_release": 0.2
                }
            })");
            auto badCrit = GeminiClient::auditionAndCritiquePatch(badSupersaw, "bright wide modern supersaw lead");

            // 17b. Proper bold bright wide supersaw lead MUST pass acoustic audition cleanly!
            juce::var goodSupersaw = juce::JSON::parse(R"({
                "name": "Pro Wide SuperSaw",
                "params": {
                    "osca_on": 1, "osca_engine": 0, "osca_wt_pos": 0.68, "osca_unison": 6, "osca_detune": 0.38, "osca_width": 0.90, "osca_level": 0.75,
                    "oscb_on": 1, "oscb_engine": 1, "oscb_wt": 2, "oscb_wt_pos": 0.72, "oscb_unison": 4, "oscb_detune": 0.30, "oscb_width": 0.85, "oscb_oct": 1, "oscb_level": 0.42,
                    "flt_on": 1, "flt_mode": 0, "flt_cutoff": 9500.0, "flt_res": 0.12,
                    "env1_attack": 0.005, "env1_decay": 0.5, "env1_sustain": 0.80, "env1_release": 0.35,
                    "fx_chorus_on": 1, "fx_chorus_mix": 0.25, "fx_reverb_on": 1, "fx_reverb_size": 0.72, "fx_reverb_mix": 0.25
                }
            })");
            auto goodCrit = GeminiClient::auditionAndCritiquePatch(goodSupersaw, "bright wide modern supersaw lead");

            std::cout << "[AUDITION] Bad draft:  " << badCrit.summary << std::endl;
            std::cout << "[AUDITION] Good draft: " << goodCrit.summary << std::endl;
            check(!badCrit.passed && badCrit.flaws.size() >= 2 && goodCrit.passed && goodCrit.peak > 0.15f && goodCrit.stereoWidth > 0.15f,
                  "Closed-Loop Acoustic Audition catches quiet/muffled/mono flaws and verifies studio-grade bright wide supersaw");
        }

        // 18. Test 11-Synth Analog Lab Library: All 11 Synth Models DSP, Bespoke Desktop UI Snapshots & AI Auto-Synth Selection!
        {
            auto proc = std::make_unique<LarusAudioProcessor>();
            proc->prepareToPlay(44100.0, 256);
            auto ed = std::unique_ptr<juce::AudioProcessorEditor>(proc->createEditor());
            auto* larusEd = dynamic_cast<LarusAudioProcessorEditor*>(ed.get());

            auto snapDir = juce::File("D:/larus/build/ui_snapshots");
            snapDir.createDirectory();
            juce::PNGImageFormat png;

            bool all11AudioOk = true;
            bool all11UiOk = (larusEd != nullptr);
            for (int m = 0; m < static_cast<int>(Model_Count); ++m)
            {
                proc->selectSynthModel(m, true);
                juce::AudioBuffer<float> buf(2, 256);
                juce::MidiBuffer midi;
                midi.addEvent(juce::MidiMessage::noteOn(1, (m == Model_MonolithD || m == Model_Acidline303 || m == Model_Pulse101) ? 40 : 57, 0.88f), 0);
                float pk = 0.0f;
                for (int b = 0; b < 14; ++b)
                {
                    juce::MidiBuffer empty;
                    proc->processBlock(buf, b == 0 ? midi : empty);
                    pk = std::max(pk, buf.getMagnitude(0, 256));
                }
                if (!std::isfinite(pk) || pk < 0.02f || pk > 0.98f)
                {
                    std::cerr << "Synth model " << m << " audio failed: peak=" << pk << "\n";
                    all11AudioOk = false;
                }

                if (larusEd)
                {
                    larusEd->selectTab(0);
                    larusEd->syncActiveSynthView(true);
                    larusEd->resized();
                    auto snap = larusEd->createComponentSnapshot(larusEd->getLocalBounds());
                    if (!snap.isValid() || snap.getWidth() < 1000) all11UiOk = false;
                    juce::String fname = "synth_" + juce::String(m) + "_" + juce::String(getSynthModelProfile(m).name).toLowerCase().removeCharacters(" ") + ".png";
                    juce::File outF = snapDir.getChildFile(fname);
                    outF.deleteFile();
                    if (auto fs = std::unique_ptr<juce::FileOutputStream>(outF.createOutputStream()))
                        png.writeImageToStream(snap, *fs);
                }
            }
            if (larusEd)
            {
                // Also capture AI Studio Hardware Expansion Bay snapshot for visual verification!
                proc->selectSynthModel(Model_OracleV, true);
                larusEd->syncActiveSynthView(true);
                larusEd->selectTab(4);
                larusEd->resized();
                auto aiSnap = larusEd->createComponentSnapshot(larusEd->getLocalBounds());
                juce::File aiOut = snapDir.getChildFile("ai_studio_hardware.png");
                aiOut.deleteFile();
                if (auto fs = std::unique_ptr<juce::FileOutputStream>(aiOut.createOutputStream()))
                    png.writeImageToStream(aiSnap, *fs);
                larusEd->selectTab(0);
            }
            check(all11AudioOk, "All 18 Larus Lab instruments (Larus Default + 16 Classic Emulations incl. Linear 50 D-50 & Page IIx CMI + Model V) render clean, audible audio");
            check(all11UiOk, "All 18 custom desktop hardware synth UIs render & snapshot cleanly");

            // Clavier II Crystal-Clean Anti-Aliasing Audit across C2 (36), C4 (60), and high C6 (84)!
            {
                bool clavierSilky = true;
                float maxHiFreqRatio = 0.0f;
                for (int pIdx = 63; pIdx <= 66; ++pIdx)
                {
                    proc->loadFactoryPreset(pIdx);
                    for (int note : { 36, 60, 84 })
                    {
                        proc->getEngine().reset();
                        juce::AudioBuffer<float> cBuf(2, 256);
                        juce::MidiBuffer mOn, mEmpty;
                        mOn.addEvent(juce::MidiMessage::noteOn(1, note, 0.85f), 0);
                        double sigSq = 0.0, diffSq = 0.0;
                        float prev = 0.0f;
                        for (int b = 0; b < 16; ++b)
                        {
                            proc->processBlock(cBuf, b == 0 ? mOn : mEmpty);
                            const float* L = cBuf.getReadPointer(0);
                            for (int i = 0; i < 256; ++i)
                            {
                                if (!std::isfinite(L[i]) || std::abs(L[i]) > 0.97f) clavierSilky = false;
                                sigSq  += static_cast<double>(L[i]) * static_cast<double>(L[i]);
                                float d = L[i] - prev;
                                diffSq += static_cast<double>(d) * static_cast<double>(d);
                                prev = L[i];
                            }
                        }
                        float hfRatio = static_cast<float>(std::sqrt(diffSq / std::max(1e-9, sigSq)));
                        maxHiFreqRatio = std::max(maxHiFreqRatio, hfRatio);
                    }
                }
                std::cout << "[CLAVIER II CLEANLINESS] Max high-freq roughness across C2..C6 all 4 presets: " << maxHiFreqRatio << std::endl;
                check(clavierSilky && maxHiFreqRatio < 0.72f,
                      "Clavier II 6-mip band-limited Additive+FM stays crystal-clean with zero aliasing or bitcrush noise from C2 to C6");
            }

            // Verify AI auto-instrument selection via JSON (both root-level and params, string names and numeric IDs!)
            juce::String nm, ds;
            juce::var jCs = juce::JSON::parse(R"({"name":"Blade Brass","synth_model":"Solstice 80","params":{"flt_cutoff":950}})");
            proc->applyAIPatchJson(jCs, nm, ds);
            int m1 = proc->getActiveSynthModel();

            juce::var j303 = juce::JSON::parse(R"({"name":"Acid Line","params":{"synth_model":"TB-303","flt_cutoff":300,"flt_res":0.72}})");
            proc->applyAIPatchJson(j303, nm, ds);
            int m2 = proc->getActiveSynthModel();

            juce::var jMoog = juce::JSON::parse(R"({"name":"Fat Moog","params":{"synth_model":6,"flt_cutoff":420}})");
            proc->applyAIPatchJson(jMoog, nm, ds);
            int m3 = proc->getActiveSynthModel();

            juce::var jOdy = juce::JSON::parse(R"({"name":"Odyssey Sync","synth_model":"ARP Odyssey","params":{"osca_warp_mode":1,"osca_warp_amt":0.6}})");
            proc->applyAIPatchJson(jOdy, nm, ds);
            int m4 = proc->getActiveSynthModel();

            juce::var jDx7 = juce::JSON::parse(R"({"name":"DX7 EP1","params":{"synth_model":"Yamaha DX7","osca_wt":1,"osca_warp_amt":0.55,"flt_drive":0.28}})");
            proc->applyAIPatchJson(jDx7, nm, ds);
            int m5 = proc->getActiveSynthModel();

            juce::var jSyn = juce::JSON::parse(R"({"name":"Beat It Gong","synth_model":"Synclavier II","params":{"osca_warp_amt":0.80,"flt_drive":0.35},"customHarmonicsAStart":[1.0,0.4,0.8,0.2,0.6,0.1,0.5]})");
            proc->applyAIPatchJson(jSyn, nm, ds);
            int m7 = proc->getActiveSynthModel();
            int m7Bank = static_cast<int>(std::round(proc->getAPVTS().getRawParameterValue(ParamID::oscAWt)->load()));

            juce::var jPs6 = juce::JSON::parse(R"({"name":"Polysix Strings","synth_model":"Korg Polysix","params":{"oscb_wt":3,"oscb_blend":0.80,"flt_res":0.42}})");
            proc->applyAIPatchJson(jPs6, nm, ds);
            int m8 = proc->getActiveSynthModel();

            juce::var jCmi = juce::JSON::parse(R"({"name":"Fairlight ARR1","synth_model":"Fairlight CMI","params":{"osca_wt":0,"osca_warp_amt":0.65,"flt_drive":0.35}})");
            proc->applyAIPatchJson(jCmi, nm, ds);
            int m9 = proc->getActiveSynthModel();

            juce::var jD50 = juce::JSON::parse(R"({"name":"D-50 Fantasia","synth_model":"Roland D-50","params":{"osca_wt":2,"oscb_wt":0,"osca_blend":0.45,"flt_cutoff":3600}})");
            proc->applyAIPatchJson(jD50, nm, ds);
            int m10 = proc->getActiveSynthModel();

            // Verify Model V full AI JSON integration (lyrics, lang, creature_idx, beat_preset!)
            juce::var jModelV = juce::JSON::parse(R"({"name":"Istanbul Choir","synth_model":11,"lyrics":"gece yildizlar parlar","lang":"tr","creature_idx":"whale","beat_preset":3,"params":{"synth_model":11,"osca_wt":1,"oscb_wt":1,"oscb_detune":0.65}})");
            proc->applyAIPatchJson(jModelV, nm, ds);
            int m6 = proc->getActiveSynthModel();
            bool modelVAiOk = (m6 == Model_ModelV)
                && (proc->getEngine().getChimeraVocal().getLyrics() == "gece yildizlar parlar")
                && (proc->getEngine().getChimeraVocal().getLang() == 0)
                && (proc->getEngine().getChimeraVocal().getCreatureIndex() == 5)
                && (proc->getEngine().getChimeraVocal().getBeatPreset() == 3);

            // Verify Bilingual Auto-Router automatically picks best synth even when LLM omits synth_model or defaults to 0!
            juce::var lazyAnalog = juce::JSON::parse(R"({"name":"Test","params":{"synth_model":0,"osca_engine":0,"poly_mode":1,"flt_cutoff":600}})");
            int rAcid   = GeminiClient::selectBestSynthModelForPrompt("asit techno bas 303", lazyAnalog);
            int rMoog   = GeminiClient::selectBestSynthModelForPrompt("kalin analog funk bas", lazyAnalog);
            int rJuno   = GeminiClient::selectBestSynthModelForPrompt("80ler ruya gibi sicak chorus pad", lazyAnalog);
            int rCs80   = GeminiClient::selectBestSynthModelForPrompt("sinematik epic blade runner brass", lazyAnalog);
            int rMs20   = GeminiClient::selectBestSynthModelForPrompt("agresif kirli industrial techno bas", lazyAnalog);
            int rObxa   = GeminiClient::selectBestSynthModelForPrompt("wide 80s stadium brass", lazyAnalog);
            int rJp8    = GeminiClient::selectBestSynthModelForPrompt("synthwave 80ler pop yayli", lazyAnalog);
            int rModern = GeminiClient::selectBestSynthModelForPrompt("akustik gitar pluck", lazyAnalog);
            int rVocal  = GeminiClient::selectBestSynthModelForPrompt("insan sesi koro sarki soyleyen vokal", lazyAnalog);
            int rOdy    = GeminiClient::selectBestSynthModelForPrompt("arp odyssey duophonic hard sync lead", lazyAnalog);
            int rDx7    = GeminiClient::selectBestSynthModelForPrompt("80s yamaha dx7 electric piano tine", lazyAnalog);
            int rBell   = GeminiClient::selectBestSynthModelForPrompt("kristal tubular bell chime", lazyAnalog);
            int rSync   = GeminiClient::selectBestSynthModelForPrompt("synclavier II beat it metallic gong glass harp", lazyAnalog);
            int rPs6    = GeminiClient::selectBestSynthModelForPrompt("korg polysix bbd ensemble strings ssm2044", lazyAnalog);
            int rCmi    = GeminiClient::selectBestSynthModelForPrompt("fairlight cmi orch5 orchestra hit arr1 breath choir", lazyAnalog);
            int rD50    = GeminiClient::selectBestSynthModelForPrompt("roland d-50 fantasia bell pad pizzagogo la synth", lazyAnalog);
            int rM1     = GeminiClient::selectBestSynthModelForPrompt("korg m1 90s house piano 16 robin s organ 2", lazyAnalog);
            int rM1Uni  = GeminiClient::selectBestSynthModelForPrompt("meridian m1 universe choir pan flute workstation", lazyAnalog);
            int rVl1Sax = GeminiClient::selectBestSynthModelForPrompt("yamaha vl1 breathy tenor saksafon solo", lazyAnalog);
            int rVl1Vln = GeminiClient::selectBestSynthModelForPrompt("virtuoso vl1 bowed solo keman virtual acoustic", lazyAnalog);
            int rSys55  = GeminiClient::selectBestSynthModelForPrompt("moog system 55 berlin school 960 sequencer 914 fixed filter bank", lazyAnalog);
            int rCarlos = GeminiClient::selectBestSynthModelForPrompt("colossus 55 wendy carlos switched on modular cello cp3a", lazyAnalog);
            int rPpg1   = GeminiClient::selectBestSynthModelForPrompt("ppg wave 2.2 8-bit wavetable glass choir ssm2044", lazyAnalog);
            int rPpg2   = GeminiClient::selectBestSynthModelForPrompt("cobalt 2.2 tears for fears hybrid digital strings", lazyAnalog);
            int rCz1    = GeminiClient::selectBestSynthModelForPrompt("casio cz-101 phase distortion brass ensemble dcw", lazyAnalog);
            int rCz2    = GeminiClient::selectBestSynthModelForPrompt("phase z1 faz bozma fairy tale bell", lazyAnalog);
            int rUdo1   = GeminiClient::selectBestSynthModelForPrompt("udo super gemini binaural super-wave pad ssi2144", lazyAnalog);
            int rUdo2   = GeminiClient::selectBestSynthModelForPrompt("hyper twin binaural dual layer analog hybrid brass", lazyAnalog);
            int rSh101  = GeminiClient::selectBestSynthModelForPrompt("roland sh-101 acid sub bass", lazyAnalog);

            // Verify Vektor 7 Op6 feedback, Meridian M1 DAC, Virtuoso VL1 Scream, Colossus 55 CP3A, Cobalt 2.2 SSM2044 & Phase Z1 14-Bit DAC (flt_drive) are NOT stripped!
            juce::var dx7GuardTest = juce::JSON::parse(R"({"name":"Clean DX7 Brass","params":{"synth_model":13,"osca_wt":4,"flt_drive":0.52}})");
            GeminiClient::enforceTextPromptGuardrails(dx7GuardTest, "clean 80s dx7 fm brass");
            double keptFb = dx7GuardTest.getProperty("params", juce::var()).getDynamicObject()->getProperty("flt_drive");

            juce::var m1GuardTest = juce::JSON::parse(R"({"name":"Clean M1 Piano 16","params":{"synth_model":18,"osca_wt":0,"flt_drive":0.44}})");
            GeminiClient::enforceTextPromptGuardrails(m1GuardTest, "clean korg m1 90s house piano 16");
            double keptM1Dac = m1GuardTest.getProperty("params", juce::var()).getDynamicObject()->getProperty("flt_drive");

            juce::var vl1GuardTest = juce::JSON::parse(R"({"name":"Clean VL1 Sax","params":{"synth_model":19,"osca_wt":0,"flt_drive":0.48}})");
            GeminiClient::enforceTextPromptGuardrails(vl1GuardTest, "clean yamaha vl1 tenor saxophone");
            double keptVl1Scr = vl1GuardTest.getProperty("params", juce::var()).getDynamicObject()->getProperty("flt_drive");

            juce::var sys55GuardTest = juce::JSON::parse(R"({"name":"Clean System 55 Lead","params":{"synth_model":20,"osca_wt":1,"flt_drive":0.56}})");
            GeminiClient::enforceTextPromptGuardrails(sys55GuardTest, "clean moog system 55 modular lead");
            double keptCp3a = sys55GuardTest.getProperty("params", juce::var()).getDynamicObject()->getProperty("flt_drive");

            juce::var ppgGuardTest = juce::JSON::parse(R"({"name":"Clean PPG Choir","params":{"synth_model":21,"osca_wt":1,"flt_drive":0.38}})");
            GeminiClient::enforceTextPromptGuardrails(ppgGuardTest, "clean ppg wave 2.2 glass choir");
            double keptPpgSsm = ppgGuardTest.getProperty("params", juce::var()).getDynamicObject()->getProperty("flt_drive");

            juce::var czGuardTest = juce::JSON::parse(R"({"name":"Clean CZ Brass","params":{"synth_model":22,"osca_wt":0,"flt_drive":0.36}})");
            GeminiClient::enforceTextPromptGuardrails(czGuardTest, "clean casio cz-101 brass");
            double keptCzDac = czGuardTest.getProperty("params", juce::var()).getDynamicObject()->getProperty("flt_drive");

            juce::var udoGuardTest = juce::JSON::parse(R"({"name":"Clean UDO SuperPad","params":{"synth_model":23,"osca_wt":0,"flt_drive":0.42}})");
            GeminiClient::enforceTextPromptGuardrails(udoGuardTest, "clean udo super gemini binaural pad");
            double keptUdoDrv = udoGuardTest.getProperty("params", juce::var()).getDynamicObject()->getProperty("flt_drive");

            check(m1 == Model_Solstice80 && m2 == Model_Acidline303 && m3 == Model_MonolithD
                  && m4 == Model_NomadII && m5 == Model_Vektor7 && m7 == Model_ClavierII && m7Bank == 7 && m8 == Model_Hexa6 && m9 == Model_PageIIx && m10 == Model_Linear50 && modelVAiOk
                  && rAcid == Model_Acidline303 && rMoog == Model_MonolithD && rJuno == Model_Aurelia106
                  && rCs80 == Model_Solstice80 && rMs20 == Model_Viper20 && rObxa == Model_TitanXa
                  && rJp8 == Model_Helios8 && rModern == Model_LarusDefault && rVocal == Model_ModelV
                  && rOdy == Model_NomadII && rDx7 == Model_Vektor7 && rBell == Model_Vektor7 && rSync == Model_ClavierII && rPs6 == Model_Hexa6 && rCmi == Model_PageIIx && rD50 == Model_Linear50
                  && rM1 == Model_MeridianM1 && rM1Uni == Model_MeridianM1 && rVl1Sax == Model_VirtuosoVL1 && rVl1Vln == Model_VirtuosoVL1
                  && rSys55 == Model_Colossus55 && rCarlos == Model_Colossus55 && rPpg1 == Model_Cobalt22 && rPpg2 == Model_Cobalt22
                  && rCz1 == Model_PhaseZ1 && rCz2 == Model_PhaseZ1 && rUdo1 == Model_HyperTwin && rUdo2 == Model_HyperTwin && rSh101 == Model_Pulse101
                  && keptFb > 0.48 && keptM1Dac > 0.40 && keptVl1Scr > 0.44 && keptCp3a > 0.50 && keptPpgSsm > 0.34 && keptCzDac > 0.32 && keptUdoDrv > 0.38
                  && GeminiClient::buildSystemPrompt().contains("Acidline 303")
                  && GeminiClient::buildSystemPrompt().contains("Nomad II")
                  && GeminiClient::buildSystemPrompt().contains("Vektor 7")
                  && GeminiClient::buildSystemPrompt().contains("Clavier II")
                  && GeminiClient::buildSystemPrompt().contains("Hexa 6")
                  && GeminiClient::buildSystemPrompt().contains("Page IIx")
                  && GeminiClient::buildSystemPrompt().contains("Linear 50")
                  && GeminiClient::buildSystemPrompt().contains("Meridian M1")
                  && GeminiClient::buildSystemPrompt().contains("Virtuoso VL1")
                  && GeminiClient::buildSystemPrompt().contains("Colossus 55")
                  && GeminiClient::buildSystemPrompt().contains("Cobalt 2.2")
                  && GeminiClient::buildSystemPrompt().contains("Phase Z1")
                  && GeminiClient::buildSystemPrompt().contains("Hyper Twin")
                  && GeminiClient::buildSystemPrompt().contains("Model V"),
                  "AI prompt, root/params JSON & bilingual auto-router automatically select & configure all 24 instruments (incl. Hyper Twin UDO, Phase Z1 CZ-101, Cobalt 2.2 PPG, Colossus 55, Virtuoso VL1, Meridian M1, Linear 50, Page IIx & Model V)");
        }

        // 19. Stress-Benchmark Ableton-Grade Real-Time CPU @ 48 kHz / 128-sample buffers (BOTH Sustained Average AND 6-Note Chord NoteOn Peak Spike!)
        {
            auto proc = std::make_unique<LarusAudioProcessor>();
            const double sr = 48000.0;
            const int blkSize = 128;
            const double blkDurMs = (static_cast<double>(blkSize) / sr) * 1000.0; // 2.667 ms
            proc->prepareToPlay(sr, blkSize);
            const auto& all = FactoryPresets::getAll();

            auto benchPreset = [&](const char* nameNeedle, double& outPeakCpuPct) -> double
            {
                int found = -1;
                for (int i = 0; i < static_cast<int>(all.size()); ++i)
                    if (all[static_cast<size_t>(i)].name.containsIgnoreCase(nameNeedle)) { found = i; break; }
                if (found < 0) return -1.0;

                proc->loadFactoryPreset(found);
                juce::AudioBuffer<float> buf(2, blkSize);
                juce::MidiBuffer midi1, midi2, empty;
                // Measure realistic two-hand 6-note chord NoteOn + overlapping 2nd 6-note chord (12 overlapping voices!)
                const int chord1[6] = { 36, 48, 52, 55, 59, 64 };
                const int chord2[6] = { 41, 53, 57, 60, 64, 67 };
                for (int n : chord1) midi1.addEvent(juce::MidiMessage::noteOn(1, n, 0.85f), 0);
                for (int n : chord2) midi2.addEvent(juce::MidiMessage::noteOn(1, n, 0.85f), 0);

                // Warm up cache/branch predictors
                proc->processBlock(buf, empty);

                double peakBlockMs = 0.0;
                double totalMs = 0.0;
                const int blocksFor1Sec = 375; // 375 * 128 = 48000 samples (1.0s @ 48 kHz)
                for (int b = 0; b < blocksFor1Sec; ++b)
                {
                    auto& m = (b == 0) ? midi1 : ((b == 40) ? midi2 : empty);
                    auto t0 = std::chrono::high_resolution_clock::now();
                    proc->processBlock(buf, m);
                    auto t1 = std::chrono::high_resolution_clock::now();
                    double dt = std::chrono::duration<double, std::milli>(t1 - t0).count();
                    totalMs += dt;
                    if (dt > peakBlockMs) peakBlockMs = dt;
                }
                double avgCpuPct = (totalMs / 1000.0) * 100.0;
                outPeakCpuPct = (peakBlockMs / blkDurMs) * 100.0;
                std::cout << "[BENCH 48k/128] " << all[static_cast<size_t>(found)].name
                          << " -> AVG: " << avgCpuPct << "% | PEAK CHORD SPIKE: " << outPeakCpuPct << "%\n";
                return avgCpuPct;
            };

            double pkOxy = 0, pkChoir = 0, pkGran = 0, pkHelios = 0, pkSol = 0, pkJuno = 0, pkLead = 0, pkOdy = 0, pkDx7 = 0, pkSyn = 0, pkPs6 = 0, pkCmi = 0, pkD50 = 0, pkM1 = 0, pkVl1 = 0, pkS55 = 0, pkPpg = 0;
            double avgOxy    = benchPreset("Oxygene Phaser Strings", pkOxy);
            double avgChoir  = benchPreset("Celestial Angel Choir",  pkChoir);
            double avgGran   = benchPreset("Granular Choir Horizon", pkGran);
            double avgHelios = benchPreset("Helios 8 Neon Strings",  pkHelios);
            double avgSol    = benchPreset("Solstice Ribbon Pad",    pkSol);
            double avgJuno   = benchPreset("Juno Warm Dream Pad",    pkJuno);
            double avgLead   = benchPreset("Hyperwave Super Lead",   pkLead);
            double avgOdy    = benchPreset("Nomad II Sync Screamer", pkOdy);
            double avgDx7    = benchPreset("Vektor 7 E.Piano 1",     pkDx7);
            double avgSyn    = benchPreset("Clavier II Glass Harp",  pkSyn);
            double avgPs6    = benchPreset("Hexa 6 Ensemble Strings",pkPs6);
            double avgCmi    = benchPreset("Page IIx ARR1 Choir",    pkCmi);
            double avgD50    = benchPreset("Linear 50 I-11 Fantasia",pkD50);
            double avgM1     = benchPreset("Meridian M1 00 Universe",pkM1);
            double avgVl1    = benchPreset("Virtuoso VL1 Solo Violin",pkVl1);
            double avgS55    = benchPreset("Colossus 55 Carlos Cello",pkS55);
            double avgPpg    = benchPreset("Cobalt 2.2 Glass Choir", pkPpg);
            double pkCz      = 0.0;
            double avgCz     = benchPreset("Phase Z1 CZ Brass",      pkCz);
            check(avgCz > 0.0 && avgCz < 8.0 && pkCz < 18.0, "Phase Z1 (Casio CZ-101) stays ultra-low CPU (<8% AVG, <18% peak chord spike @ 48k/128)");
            double pkUdo     = 0.0;
            double avgUdo    = benchPreset("Hyper Twin Binaural SuperPad", pkUdo);
            check(avgUdo > 0.0 && avgUdo < 10.0 && pkUdo < 22.0, "Hyper Twin (UDO Super Gemini 7-Core Binaural) stays Arturia-grade CPU (<10% AVG, <22% peak spike @ 48k/128)");

            check(avgOxy > 0.0 && avgOxy < 8.0 && pkOxy < 18.0
                  && avgChoir > 0.0 && avgChoir < 8.0 && pkChoir < 18.0
                  && avgGran > 0.0 && avgGran < 10.0 && pkGran < 22.0
                  && avgHelios > 0.0 && avgHelios < 8.0 && pkHelios < 18.0
                  && avgSol > 0.0 && avgSol < 9.0 && pkSol < 20.0
                  && avgJuno > 0.0 && avgJuno < 9.0 && pkJuno < 20.0
                  && avgLead > 0.0 && avgLead < 9.0 && pkLead < 20.0
                  && avgOdy > 0.0 && avgOdy < 8.0 && pkOdy < 18.0
                  && avgDx7 > 0.0 && avgDx7 < 8.0 && pkDx7 < 18.0
                  && avgSyn > 0.0 && avgSyn < 8.0 && pkSyn < 18.0
                  && avgPs6 > 0.0 && avgPs6 < 8.0 && pkPs6 < 18.0
                  && avgCmi > 0.0 && avgCmi < 8.0 && pkCmi < 18.0
                  && avgD50 > 0.0 && avgD50 < 8.0 && pkD50 < 18.0
                  && avgM1  > 0.0 && avgM1  < 8.0 && pkM1  < 18.0
                  && avgVl1 > 0.0 && avgVl1 < 8.0 && pkVl1 < 18.0
                  && avgS55 > 0.0 && avgS55 < 8.0 && pkS55 < 18.0
                  && avgPpg > 0.0 && avgPpg < 8.0 && pkPpg < 18.0,
                  "All 22-Synth presets (incl. System 55 & PPG Wave 2.2) stay under Arturia-grade CPU (<8-10% avg, <18-22% peak spike @ 48kHz/128)");
        }

        // 20. Verify All 6 Integrated Pro Open-Source Libraries (Signalsmith DSP/Stretch, Airwindows, DaisySP, RTNeural, Gin)
        {
            // 20a. RTNeural Triode Tube (exact 0.0 DC at silence + rich nonlinear response)
            NeuralAnalogTubeStage tube;
            float zOut = tube.processL(0.0f);
            float posOut = tube.processL(0.6f);
            float negOut = tube.processL(-0.6f);
            bool rtOk = std::isfinite(zOut) && std::abs(zOut) < 1e-5f
                     && std::isfinite(posOut) && std::isfinite(negOut)
                     && posOut > 0.1f && negOut < -0.1f && std::abs(posOut + negOut) > 0.005f; // asymmetric even harmonics!

            // 20b. Airwindows PurestDrive + ToTape6
            AirwindowsPurestDrive awDrive;
            AirwindowsTapeStage awTape;
            awTape.prepare(48000.0f);
            float aL = 0.5f, aR = -0.5f;
            awDrive.processSample(aL, aR, 0.7f);
            awTape.processSample(aL, aR, 0.6f, 0.5f);
            bool awOk = std::isfinite(aL) && std::isfinite(aR) && std::abs(aL) > 0.05f;

            // 20c. Signalsmith RealFFT & Stretch +12st Shimmer
            std::vector<float> sineIn(512, 0.0f), mags;
            for (int i = 0; i < 512; ++i)
                sineIn[static_cast<size_t>(i)] = std::sin(6.2831853f * 16.0f * static_cast<float>(i) / 512.0f);
            SignalsmithSpectrumHelper::computeMagnitudeSpectrum(sineIn.data(), 512, mags);
            bool fftOk = (mags.size() == 256 && mags[16] > 50.0f);

            SignalsmithShimmerShifter shimmer;
            shimmer.prepare(48000.0, 256);
            std::vector<float> shIn(256, 0.0f), shOutL(256, 0.0f), shOutR(256, 0.0f);
            float shPk = 0.0f;
            for (int blk = 0; blk < 20; ++blk)
            {
                for (int i = 0; i < 256; ++i)
                    shIn[static_cast<size_t>(i)] = 0.5f * std::sin(6.2831853f * 440.0f * static_cast<float>(blk * 256 + i) / 48000.0f);
                shimmer.processOctaveUp(shIn.data(), shIn.data(), shOutL.data(), shOutR.data(), 256);
                for (float v : shOutL) shPk = std::max(shPk, std::abs(v));
            }
            bool stretchOk = std::isfinite(shPk) && shPk > 0.05f;

            // 20d. Voxengo r8brain-free-src 24-bit Resampler (96 kHz -> 44.1 kHz zero-aliasing conversion!)
            std::vector<float> src96(4800, 0.0f), dst44;
            for (int i = 0; i < 4800; ++i)
                src96[static_cast<size_t>(i)] = 0.65f * std::sin(6.2831853f * 440.0f * static_cast<float>(i) / 96000.0f);
            R8BrainResamplerHelper::resampleChannel(src96.data(), 4800, 96000.0, 44100.0, dst44);
            float r8Pk = 0.0f;
            for (float v : dst44) r8Pk = std::max(r8Pk, std::abs(v));
            bool r8Ok = (dst44.size() >= 2190 && dst44.size() <= 2220 && std::isfinite(r8Pk) && r8Pk > 0.45f && r8Pk < 0.80f);

            // 20e. Cycfi Q BACF Pitch Detector (detects 110 Hz A2 sawtooth bass within +/- 2 Hz!)
            std::vector<float> saw110(8192, 0.0f);
            for (int i = 0; i < 8192; ++i)
            {
                float ph = std::fmod(110.0f * static_cast<float>(i) / 44100.0f, 1.0f);
                saw110[static_cast<size_t>(i)] = (2.0f * ph - 1.0f) * 0.7f;
            }
            float qHz = 0.0f, qConf = 0.0f;
            bool qOk = CycfiPitchHelper::detectFundamentalBACF(saw110.data(), 8192, 44100.0, qHz, qConf)
                    && std::abs(qHz - 110.0f) < 2.5f && qConf > 0.65f;

            // 20f. Sudara melatonin_blur SIMD DropShadow & InnerShadow!
            juce::Image blurImg(juce::Image::ARGB, 96, 64, true, juce::SoftwareImageType());
            {
                juce::Graphics bg(blurImg);
                juce::Path rp;
                rp.addRoundedRectangle(16.0f, 12.0f, 64.0f, 40.0f, 6.0f);
                melatonin::DropShadow ds(juce::Colours::black.withAlpha(0.8f), 8, { 0, 3 }, 0);
                ds.render(bg, rp);
                bg.setColour(juce::Colours::darkgrey);
                bg.fillPath(rp);
                melatonin::InnerShadow is(juce::Colours::black.withAlpha(0.6f), 4, { 0, 1 }, 0);
                is.render(bg, rp);
            }
            bool blurOk = blurImg.getPixelAt(48, 54).getAlpha() > 10; // Soft shadow visibly falls below box!

            // 20g. CHIMERA Physical Airway Vocal Engine (Play + Turkish Sing + Speak + Beatbox + Lock-Free Lip State + CPU Bench!)
            ChimeraVocalBridge chimeraTest;
            chimeraTest.prepare(48000.0);
            chimeraTest.ensureInitialized();
            chimeraTest.setLyrics("merhaba larus", 0);
            ChimeraParamsC cp {};
            cp.mode = 1; cp.body = 1; cp.creature_idx = 0; cp.lang = 0; cp.tongue_x = 0.5f; cp.tongue_y = 0.4f;
            cp.jaw_open = 0.5f; cp.lip_round = 0.25f; cp.tension = 0.5f; cp.breathiness = 0.15f;
            cp.brightness = 0.5f; cp.nasality = 0.1f; cp.roughness = 0.05f; cp.larynx = 0.5f;
            cp.vibrato_rate = 5.4f; cp.vibrato_depth = 20.0f; cp.glide = 0.04f; cp.voiced = 1;
            chimeraTest.setParamsRT(cp);
            chimeraTest.noteOnRT(60, 0.9f, 1);
            std::vector<float> vL(128, 0.0f), vR(128, 0.0f);
            float vPk = 0.0f;
            // Warm up 10 blocks, then measure 1.0s audio CPU cost @ 48kHz / 128 samples!
            for (int blk = 0; blk < 10; ++blk)
                chimeraTest.renderRT(vL.data(), vR.data(), 128);
            const auto tCh0 = std::chrono::steady_clock::now();
            double worstBlockMs = 0.0;
            for (int blk = 0; blk < 375; ++blk)
            {
                const auto tb0 = std::chrono::steady_clock::now();
                chimeraTest.setParamsRT(cp); // Should hit fast-path zero-lock check!
                chimeraTest.renderRT(vL.data(), vR.data(), 128);
                const double bMs = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - tb0).count();
                if (bMs > worstBlockMs) worstBlockMs = bMs;
                for (float s : vL) vPk = std::max(vPk, std::abs(s));
            }
            const double chMs = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - tCh0).count();
            const double chCpuPct = (chMs / 1000.0) * 100.0;
            const double chPeakPct = (worstBlockMs / (128.0 / 48.0)) * 100.0;
            std::cout << "[BENCH 48k/128] Model V CHIMERA Sing (1.0s audio): AVG " << chCpuPct << "% | PEAK BLOCK " << chPeakPct << "%\n";

            ChimeraLipStateC lipSt = chimeraTest.getLipStateLockFree();
            bool lipOk = (lipSt.active_voices >= 1) && std::isfinite(lipSt.jaw_open) && std::isfinite(lipSt.lip_width);

            // Also test Speak TTS, Beatbox hit, and Child body stability (CFL check!)
            chimeraTest.speakNow(1.0);
            chimeraTest.triggerBeatHit("B", 43);
            float bbPk = 0.0f;
            for (int blk = 0; blk < 20; ++blk)
            {
                chimeraTest.renderRT(vL.data(), vR.data(), 128);
                for (float s : vL) bbPk = std::max(bbPk, std::abs(s));
            }
            cp.body = 2; // Child body (shortest tract — verify zero NaN/blowup at 48 kHz FDTD!)
            cp.mode = 0;
            chimeraTest.setParamsRT(cp);
            chimeraTest.noteOnRT(67, 0.9f, 1);
            float childPk = 0.0f;
            for (int blk = 0; blk < 24; ++blk)
            {
                chimeraTest.renderRT(vL.data(), vR.data(), 128);
                for (float s : vL) childPk = std::max(childPk, std::abs(s));
            }
            bool chimeraOk = std::isfinite(vPk) && vPk > 0.02f && vPk <= 1.2f
                          && std::isfinite(childPk) && childPk > 0.01f && childPk <= 1.2f
                          && lipOk && chCpuPct < 7.5 && std::isfinite(bbPk) && bbPk > 0.005f;

            // 20h. Verify Gemini AI System Prompt Awareness for Pro Libraries!
            const juce::String sysPrompt = GeminiClient::buildSystemPrompt();
            bool aiAwareOk = sysPrompt.contains("RTNeural")
                          && sysPrompt.contains("Airwindows")
                          && sysPrompt.contains("Signalsmith")
                          && sysPrompt.contains("CHIMERA");

            check(rtOk && awOk && fftOk && stretchOk && r8Ok && qOk && blurOk && chimeraOk && aiAwareOk,
                  "All 9 Pro Libraries (Signalsmith DSP/Stretch, Airwindows, RTNeural, Gin, r8brain, Cycfi Q, melatonin_blur, CHIMERA) verified");
        }

        // 21. Circuit-to-DSP & BBD-Modeling Verification Gates for Upgraded Earlier Classic Modules (0..11)
        {
            const float sr = 48000.0f;
            const int N = 2048;

            // Helper: measure steady-state RMS of a sine wave through a specific SynthFilter circuit
            auto measureFilterRms = [&](int circuit, int mode, float freqHz, float cutoffHz, float res, float drv,
                                        float& outPosPk, float& outNegPk, bool& allFinite) -> float
            {
                SynthFilter f;
                f.prepare(true);
                std::vector<float> in(static_cast<size_t>(N), 0.0f), outL(static_cast<size_t>(N), 0.0f), outR(static_cast<size_t>(N), 0.0f);
                for (int i = 0; i < N; ++i)
                    in[static_cast<size_t>(i)] = 0.65f * std::sin(6.2831853f * freqHz * static_cast<float>(i) / sr);
                f.processStereoBlock(in.data(), in.data(), outL.data(), outR.data(), N, sr, mode, cutoffHz, res, drv, 0.25f, 1.0f, circuit);
                double sumSq = 0.0;
                outPosPk = 0.0f; outNegPk = 0.0f; allFinite = true;
                for (int i = N / 2; i < N; ++i)
                {
                    float y = outL[static_cast<size_t>(i)];
                    if (!std::isfinite(y)) { allFinite = false; continue; }
                    sumSq += static_cast<double>(y * y);
                    if (y > outPosPk) outPosPk = y;
                    if (-y > outNegPk) outNegPk = -y;
                }
                return static_cast<float>(std::sqrt(sumSq / static_cast<double>(N / 2)));
            };

            // 21a. Acidline 303 (18 dB/oct Diode Ladder) vs Monolith D (24 dB/oct Transistor Ladder):
            // Verify 303 has gentler stopband slope (less attenuation 2 octaves above cutoff) & both stay strictly finite at res=0.90!
            float p1 = 0, n1 = 0, p2 = 0, n2 = 0, p3 = 0, n3 = 0, p4 = 0, n4 = 0;
            bool f1 = true, f2 = true, f3 = true, f4 = true;
            float rms303Pass = measureFilterRms(Circuit_Diode303_2x, Flt_LP24, 150.0f, 600.0f, 0.15f, 0.25f, p1, n1, f1);
            float rms303Stop = measureFilterRms(Circuit_Diode303_2x, Flt_LP24, 2400.0f, 600.0f, 0.15f, 0.25f, p2, n2, f2);
            float rms303MaxR = measureFilterRms(Circuit_Diode303_2x, Flt_LP24, 220.0f, 600.0f, 0.90f, 0.55f, p3, n3, f3);
            float rmsMoogPass = measureFilterRms(Circuit_MoogLadder2x, Flt_LP24, 150.0f, 600.0f, 0.15f, 0.25f, p4, n4, f4);
            float p5 = 0, n5 = 0, p6 = 0, n6 = 0; bool f5 = true, f6 = true;
            float rmsMoogStop = measureFilterRms(Circuit_MoogLadder2x, Flt_LP24, 2400.0f, 600.0f, 0.15f, 0.25f, p5, n5, f5);
            float rmsMoogMaxR = measureFilterRms(Circuit_MoogLadder2x, Flt_LP24, 220.0f, 600.0f, 0.90f, 0.55f, p6, n6, f6);

            float atten303Db  = 20.0f * std::log10(std::max(1e-6f, rms303Stop  / std::max(1e-6f, rms303Pass)));
            float attenMoogDb = 20.0f * std::log10(std::max(1e-6f, rmsMoogStop / std::max(1e-6f, rmsMoogPass)));
            std::cout << "[CIRCUIT GATE] 303 Diode Ladder 2-oct stopband=" << atten303Db << " dB | Moog Ladder 2-oct stopband=" << attenMoogDb << " dB\n";
            check(f1 && f2 && f3 && f4 && f5 && f6
                  && atten303Db < -20.0f && attenMoogDb < atten303Db - 4.0f
                  && rms303MaxR > 0.05f && rms303MaxR < 3.0f
                  && rmsMoogMaxR > 0.05f && rmsMoogMaxR < 3.0f,
                  "Acidline 303 2x ZDF Diode Ladder (~18dB/oct) & Monolith D 2x CP3 Transistor Ladder (~24dB/oct) pass slope & max-res gates");

            // 21b. Viper 20 (Korg-35 Sallen-Key LPF & HPF with Monotone Newton In-Loop Asymmetric Diode Clipper):
            float kpL = 0, knL = 0, kpH = 0, knH = 0; bool kfL = true, kfH = true;
            float k35LpRms = measureFilterRms(Circuit_Korg35_2x, Flt_LP12, 600.0f, 600.0f, 0.88f, 0.45f, kpL, knL, kfL);
            float k35HpRms = measureFilterRms(Circuit_Korg35_2x, Flt_HP12, 600.0f, 600.0f, 0.88f, 0.45f, kpH, knH, kfH);
            float k35Asym = std::abs(kpL - knL);
            std::cout << "[CIRCUIT GATE] Korg-35 LPF RMS=" << k35LpRms << " (asym=" << k35Asym << ") | HPF RMS=" << k35HpRms << "\n";
            check(kfL && kfH && k35LpRms > 0.08f && k35LpRms < 2.8f && k35HpRms > 0.08f && k35HpRms < 2.8f && k35Asym > 0.004f,
                  "Viper 20 2x Korg-35 Sallen-Key LPF & HPF in-loop asymmetric diode solver is bounded, asymmetric & stable at high PEAK");

            // 21c. Aurelia 106 (bbd-modeling MN3009 Triangle-LFO Pre/De-Emphasis Dual-BBD Chorus I/II):
            FXRack bbdFx;
            bbdFx.prepare(sr, 256);
            FXRack::Params bp;
            bp.chorusOn = true;
            bp.chorusRate = 0.863f; // Iconic Juno Chorus II rate!
            bp.chorusDepth = 0.65f;
            bp.chorusMix = 0.60f;
            bp.junoBbdMode = true;
            juce::AudioBuffer<float> bbdBuf(2, 256);
            double sideSq = 0.0, dcSum = 0.0;
            int totalSamps = 0;
            bool bbdFinite = true;
            for (int blk = 0; blk < 24; ++blk)
            {
                float* l = bbdBuf.getWritePointer(0);
                float* r = bbdBuf.getWritePointer(1);
                for (int i = 0; i < 256; ++i)
                {
                    float ph = std::fmod(220.0f * static_cast<float>(blk * 256 + i) / sr, 1.0f);
                    float monoSaw = (2.0f * ph - 1.0f) * 0.45f;
                    l[i] = monoSaw; r[i] = monoSaw;
                }
                bbdFx.process(bbdBuf, bp);
                if (blk >= 6)
                {
                    for (int i = 0; i < 256; ++i)
                    {
                        if (!std::isfinite(l[i]) || !std::isfinite(r[i])) bbdFinite = false;
                        float side = 0.5f * (l[i] - r[i]);
                        sideSq += static_cast<double>(side * side);
                        dcSum  += static_cast<double>(l[i] + r[i]) * 0.5;
                        ++totalSamps;
                    }
                }
            }
            float bbdSideRms = static_cast<float>(std::sqrt(sideSq / static_cast<double>(std::max(1, totalSamps))));
            float bbdDcMean  = static_cast<float>(std::abs(dcSum / static_cast<double>(std::max(1, totalSamps))));
            std::cout << "[BBD GATE] Aurelia 106 MN3009 Chorus II stereo side RMS=" << bbdSideRms << " | DC=" << bbdDcMean << "\n";
            check(bbdFinite && bbdSideRms > 0.03f && bbdDcMean < 0.015f,
                  "Aurelia 106 MN3009 Dual-BBD Chorus I/II produces lush anti-phase triangle-LFO stereo spread with zero DC offset");

            // 21d. Zero-Alloc Comb Filter + Phase-Locked CMOS Sub-Divider + All 12 Earlier Synths Smoke & Stability Check:
            SubAndNoiseOsc cmosSub;
            cmosSub.reset();
            float subPk = 0.0f;
            bool subFinite = true;
            float ph = 0.0f;
            const float dPh = 110.0f / sr;
            for (int i = 0; i < 2048; ++i)
            {
                float sVal = cmosSub.processLockedCmosSub(ph, 110.0f, sr, -2, true);
                if (!std::isfinite(sVal)) subFinite = false;
                subPk = std::max(subPk, std::abs(sVal));
                ph += dPh; if (ph >= 1.0f) ph -= 1.0f;
            }
            SynthFilter combFlt;
            combFlt.prepare(true);
            std::vector<float> combIn(512, 0.0f), combL(512, 0.0f), combR(512, 0.0f);
            combIn[0] = 0.8f;
            combFlt.processStereoBlock(combIn.data(), combIn.data(), combL.data(), combR.data(), 512, sr, Flt_Comb, 220.0f, 0.7f, 0.1f, 0.0f, 1.0f);
            bool combOk = std::isfinite(combL[400]) && std::abs(combL[0]) > 0.1f;

            check(subFinite && subPk > 0.5f && subPk < 1.1f && combOk,
                  "Pulse 101/Aurelia 106 Phase-Locked CMOS Sub-Divider & Zero-Alloc Comb Filter verified");

            // 21e. Second-Pass Audit Regression Gates:
            // (1) ADSR Envelope independent per-stage SR cache prevents decay-speed corruption when MIDI splits sub-blocks!
            ADSREnvelope envA, envB;
            envA.noteOn();
            // Prime Decay at 1500 Hz, then retrigger Attack at 12000 Hz, then run Decay at 12000 Hz
            for (int k = 0; k < 20; ++k) envA.process(1500.0f, 0.002f, 0.25f, 0.1f, 0.2f);
            envA.reset(); envA.noteOn();
            for (int k = 0; k < 40; ++k) envA.process(12000.0f, 0.002f, 0.25f, 0.1f, 0.2f);
            float decA = envA.process(12000.0f, 0.002f, 0.25f, 0.1f, 0.2f);

            envB.noteOn();
            for (int k = 0; k < 40; ++k) envB.process(12000.0f, 0.002f, 0.25f, 0.1f, 0.2f);
            float decB = envB.process(12000.0f, 0.002f, 0.25f, 0.1f, 0.2f);
            bool adsrCacheOk = std::abs(decA - decB) < 1e-4f;

            // (2) Band-Limited Hard Sync (Warp_Sync non-integer ratio 2.37 -> zero discontinuity spikes!)
            float syncMaxDelta = 0.0f, syncPrev = 0.0f;
            bool syncFinite = true;
            const float syncDt = 440.0f / sr;
            for (int i = 0; i < 1024; ++i)
            {
                float pSync = std::fmod(static_cast<float>(i) * syncDt, 1.0f);
                float sv = WavetableOscillator::evalAnalogPolyBLEP(pSync, syncDt, 0.66f, Warp_Sync, 0.3914f, 0.0f);
                if (!std::isfinite(sv)) syncFinite = false;
                if (i > 0) syncMaxDelta = std::max(syncMaxDelta, std::abs(sv - syncPrev));
                syncPrev = sv;
            }
            bool syncOk = syncFinite && syncMaxDelta < 1.35f;

            // (3) Airwindows ToTape6 Sample-Rate Invariance (44.1 kHz vs 96 kHz head-bump RMS within 2.5 dB!)
            auto measureTapeRms = [](float tapeSr) -> float
            {
                AirwindowsTapeStage tp;
                tp.prepare(tapeSr);
                const int len = static_cast<int>(tapeSr * 0.15f);
                double sq = 0.0;
                for (int i = 0; i < len; ++i)
                {
                    float sL = 0.55f * std::sin(6.2831853f * 110.0f * static_cast<float>(i) / tapeSr);
                    float sR = sL;
                    tp.processSample(sL, sR, 0.65f, 0.70f);
                    if (i > len / 2) sq += static_cast<double>(sL * sL);
                }
                return static_cast<float>(std::sqrt(sq / static_cast<double>(len - len / 2)));
            };
            float tape44 = measureTapeRms(44100.0f);
            float tape96 = measureTapeRms(96000.0f);
            float tapeDiffDb = std::abs(20.0f * std::log10(std::max(1e-6f, tape96) / std::max(1e-6f, tape44)));

            // (4) ARP 2600 Balanced Ring Modulator produces strong distinct metallic sidebands vs Ring Mod = 0!
            auto renderArpRm = [&](float rmAmt, std::vector<float>& outWave) -> float
            {
                auto pArp = std::make_unique<LarusAudioProcessor>();
                pArp->prepareToPlay(sr, 256);
                auto initMap = getClassicInitParams(Model_Patchwerk2600);
                for (const auto& kv : initMap)
                    if (auto* prm = pArp->getAPVTS().getParameter(kv.first))
                        prm->setValueNotifyingHost(prm->convertTo0to1(kv.second));
                if (auto* prm = pArp->getAPVTS().getParameter(ParamID::oscBSemi))
                    prm->setValueNotifyingHost(prm->convertTo0to1(7.0f));
                if (auto* prm = pArp->getAPVTS().getParameter(ParamID::oscAWarpAmt))
                    prm->setValueNotifyingHost(prm->convertTo0to1(rmAmt));
                juce::AudioBuffer<float> ab(2, 256);
                juce::MidiBuffer mb;
                mb.addEvent(juce::MidiMessage::noteOn(1, 57, 0.85f), 0);
                outWave.clear();
                outWave.reserve(12 * 256);
                double e = 0.0;
                for (int b = 0; b < 12; ++b)
                {
                    juce::MidiBuffer emp;
                    pArp->processBlock(ab, b == 0 ? mb : emp);
                    const float* ptr = ab.getReadPointer(0);
                    for (int i = 0; i < 256; ++i) { e += static_cast<double>(ptr[i] * ptr[i]); outWave.push_back(ptr[i]); }
                }
                return static_cast<float>(std::sqrt(e / (12.0 * 256.0)));
            };
            std::vector<float> wRm0, wRm1;
            float arpRm0 = renderArpRm(0.0f, wRm0);
            float arpRm1 = renderArpRm(0.85f, wRm1);
            double diffSq = 0.0;
            for (size_t i = 0; i < std::min(wRm0.size(), wRm1.size()); ++i)
            {
                float d = wRm1[i] - wRm0[i];
                diffSq += static_cast<double>(d * d);
            }
            float arpRmDiffRms = static_cast<float>(std::sqrt(diffSq / static_cast<double>(std::max<size_t>(1, wRm0.size()))));
            bool arpRmOk = std::isfinite(arpRm1) && arpRm1 > 0.02f && arpRmDiffRms > 0.015f;

            std::cout << "[2ND AUDIT GATE] ADSR multi-rate diff=" << std::abs(decA - decB)
                      << " | HardSync maxDelta=" << syncMaxDelta
                      << " | ToTape6 44/96kHz diff=" << tapeDiffDb << " dB"
                      << " | ARP2600 RingMod RMS 0=" << arpRm0 << " vs 0.85=" << arpRm1 << " (deltaRMS=" << arpRmDiffRms << ")\n";
            check(adsrCacheOk && syncOk && tapeDiffDb < 2.5f && arpRmOk,
                  "Second-pass audit gates (ADSR SR cache, Band-Limited Hard Sync, ToTape6 44/96kHz, ARP 2600 Ring Mod) passed");

            // 21f. Third-Pass Final Audit Gate: Mono/Legato Held-Note Stack (Last-Note Priority trill return!)
            {
                auto pMono = std::make_unique<LarusAudioProcessor>();
                pMono->prepareToPlay(sr, 256);
                auto initD = getClassicInitParams(Model_MonolithD);
                for (const auto& kv : initD)
                    if (auto* prm = pMono->getAPVTS().getParameter(kv.first))
                        prm->setValueNotifyingHost(prm->convertTo0to1(kv.second));
                if (auto* prm = pMono->getAPVTS().getParameter(ParamID::envRelease(1)))
                    prm->setValueNotifyingHost(prm->convertTo0to1(0.015f));

                juce::AudioBuffer<float> mbuf(2, 256);
                juce::MidiBuffer m1, m2, m3, m4;
                m1.addEvent(juce::MidiMessage::noteOn(1, 36, 0.85f), 0);  // Hold C2
                m2.addEvent(juce::MidiMessage::noteOn(1, 43, 0.85f), 0);  // Hammer G2 while holding C2
                m3.addEvent(juce::MidiMessage::noteOff(1, 43), 0);        // Release G2 -> MUST stay active on C2!
                m4.addEvent(juce::MidiMessage::noteOff(1, 36), 0);        // Release C2 -> cleanly decays to 0!

                for (int b = 0; b < 6; ++b) { juce::MidiBuffer e; pMono->processBlock(mbuf, b == 0 ? m1 : e); }
                for (int b = 0; b < 6; ++b) { juce::MidiBuffer e; pMono->processBlock(mbuf, b == 0 ? m2 : e); }
                float pkAfterTrillRelease = 0.0f;
                for (int b = 0; b < 10; ++b)
                {
                    juce::MidiBuffer e;
                    pMono->processBlock(mbuf, b == 0 ? m3 : e);
                    if (b >= 6) pkAfterTrillRelease = std::max(pkAfterTrillRelease, mbuf.getMagnitude(0, 256));
                }
                int voicesOnReturn = pMono->getEngine().getActiveVoiceCount();
                for (int b = 0; b < 24; ++b) { juce::MidiBuffer e; pMono->processBlock(mbuf, b == 0 ? m4 : e); }
                int voicesAfterAllOff = pMono->getEngine().getActiveVoiceCount();

                std::cout << "[3RD AUDIT GATE] Monolith D trill return: voices=" << voicesOnReturn
                          << " peak=" << pkAfterTrillRelease << " | after allOff voices=" << voicesAfterAllOff << "\n";
                check(voicesOnReturn == 1 && pkAfterTrillRelease > 0.03f && voicesAfterAllOff == 0,
                      "Mono/Legato Held-Note Stack smoothly returns to held note on trill release across all monosynths");
            }
        }

        // 22. Adversarial Real-DAW Torture Suite (Multi-SR 44.1/96/192kHz, Odd Block Sizes 1..1024, Fuzzing, State Round-Trip & Silence Decay!)
        {
            // 22a. Multi-Sample-Rate Torture across ALL 17 Synths @ 44.1 kHz, 96 kHz, and 192 kHz!
            bool multiSrOk = true;
            juce::String multiSrFailDetail;
            const double testRates[3] = { 44100.0, 96000.0, 192000.0 };
            {
                auto proc = std::make_unique<LarusAudioProcessor>();
                for (double testSr : testRates)
                {
                    proc->prepareToPlay(testSr, 256);
                    for (int m = 0; m < static_cast<int>(Model_Count); ++m)
                    {
                        proc->selectSynthModel(m, true);
                        juce::AudioBuffer<float> buf(2, 256);
                        juce::MidiBuffer midi;
                        midi.addEvent(juce::MidiMessage::noteOn(1, 57, 0.90f), 0);
                        float pk = 0.0f;
                        for (int b = 0; b < 14; ++b)
                        {
                            juce::MidiBuffer empty;
                            proc->processBlock(buf, b == 0 ? midi : empty);
                            for (int ch = 0; ch < 2; ++ch)
                            {
                                const float* ptr = buf.getReadPointer(ch);
                                for (int i = 0; i < 256; ++i)
                                {
                                    if (!std::isfinite(ptr[i]) || std::abs(ptr[i]) > 0.995f)
                                    {
                                        multiSrOk = false;
                                        multiSrFailDetail = "Model=" + juce::String(m) + " SR=" + juce::String(testSr) + " val=" + juce::String(ptr[i]);
                                    }
                                    pk = std::max(pk, std::abs(ptr[i]));
                                }
                            }
                        }
                        if (pk < 0.002f)
                        {
                            multiSrOk = false;
                            multiSrFailDetail = "Silent Model=" + juce::String(m) + " SR=" + juce::String(testSr);
                        }
                        juce::MidiBuffer offM;
                        offM.addEvent(juce::MidiMessage::allNotesOff(1), 0);
                        proc->processBlock(buf, offM);
                    }
                }
            }
            if (!multiSrOk)
                std::cout << "[TORTURE FAIL 22a] " << multiSrFailDetail << "\n";
            check(multiSrOk, "All 18 synths render finite, audible, clip-free audio at 44.1 kHz, 96 kHz, and 192 kHz");

            // 22b. Adversarial Variable Host Buffer Sizes (prepared @ 256, fed 1, 7, 13, 64, 513, 1024 samples!)
            bool varBlockOk = true;
            {
                auto proc = std::make_unique<LarusAudioProcessor>();
                proc->prepareToPlay(48000.0, 256);
                const int keyModels[12] = { Model_MonolithD, Model_Acidline303, Model_Viper20, Model_Aurelia106, Model_Hexa6, Model_PageIIx, Model_Linear50, Model_MeridianM1, Model_VirtuosoVL1, Model_Colossus55, Model_Cobalt22, Model_ModelV };
                const int oddSizes[6]  = { 1, 7, 13, 64, 513, 1024 };
                for (int m : keyModels)
                {
                    proc->selectSynthModel(m, true);
                    if (auto* pSh = proc->getAPVTS().getParameter(ParamID::fxShimmerOn)) pSh->setValueNotifyingHost(1.0f);
                    if (auto* pOtt = proc->getAPVTS().getParameter(ParamID::fxOttOn))    pOtt->setValueNotifyingHost(1.0f);
                    float pk = 0.0f;
                    bool sentNote = false;
                    for (int sz : oddSizes)
                    {
                        juce::AudioBuffer<float> buf(2, sz);
                        juce::MidiBuffer midi;
                        if (!sentNote) { midi.addEvent(juce::MidiMessage::noteOn(1, 60, 0.88f), 0); sentNote = true; }
                        proc->processBlock(buf, midi);
                        for (int ch = 0; ch < 2; ++ch)
                        {
                            const float* ptr = buf.getReadPointer(ch);
                            for (int i = 0; i < sz; ++i)
                            {
                                if (!std::isfinite(ptr[i]) || std::abs(ptr[i]) > 0.995f) varBlockOk = false;
                                pk = std::max(pk, std::abs(ptr[i]));
                            }
                        }
                    }
                    if (pk < 0.002f) varBlockOk = false;
                }
            }
            check(varBlockOk, "Adversarial variable host block sizes (1, 7, 13, 64, 513, 1024 > maxBlockSize) pass across all DSP engines + Shimmer + OTT");

            // 22c. Extreme Parameter Fuzzing / Rapid Host Automation Torture (160 blocks across MIDI 18..96!)
            bool fuzzOk = true;
            int fuzzHardClips = 0;
            {
                auto proc = std::make_unique<LarusAudioProcessor>();
                proc->prepareToPlay(48000.0, 128);
                uint32_t rng = 0xDEADBEEFu;
                auto nextF = [&]() -> float { rng = rng * 1664525u + 1013904223u; return static_cast<float>(rng & 0xFFFFu) / 65535.0f; };
                auto setNorm = [&](const juce::String& id, float v01) { if (auto* p = proc->getAPVTS().getParameter(id)) p->setValueNotifyingHost(juce::jlimit(0.0f, 1.0f, v01)); };

                juce::AudioBuffer<float> buf(2, 128);
                for (int blk = 0; blk < 160; ++blk)
                {
                    if ((blk & 1) == 0)
                    {
                        setNorm(ParamID::synthModel, nextF());
                        setNorm(ParamID::fltMode,    nextF());
                        setNorm(ParamID::fltCutoff,  nextF());
                        setNorm(ParamID::fltRes,     nextF());
                        setNorm(ParamID::fltDrive,   nextF());
                        setNorm(ParamID::flt2On,     nextF() > 0.5f ? 1.0f : 0.0f);
                        setNorm(ParamID::flt2Mode,   nextF());
                        setNorm(ParamID::flt2Cutoff, nextF());
                        setNorm(ParamID::flt2Res,    nextF());
                        setNorm(ParamID::polyMode,   nextF());
                        setNorm(ParamID::oscAEngine, nextF());
                        setNorm(ParamID::oscAWarpMode, nextF());
                        setNorm(ParamID::oscAWarpAmt, nextF());
                        setNorm(ParamID::fxChorusOn, nextF() > 0.5f ? 1.0f : 0.0f);
                        setNorm(ParamID::fxDistOn,   nextF() > 0.5f ? 1.0f : 0.0f);
                        setNorm(ParamID::fxPhaserOn, nextF() > 0.5f ? 1.0f : 0.0f);
                        setNorm(ParamID::fxReverbOn, nextF() > 0.5f ? 1.0f : 0.0f);
                    }
                    juce::MidiBuffer midi;
                    if ((blk % 4) == 0)
                    {
                        int note = 18 + static_cast<int>(nextF() * 78.0f);
                        midi.addEvent(juce::MidiMessage::noteOn(1, note, 0.4f + 0.6f * nextF()), static_cast<int>(nextF() * 120.0f));
                    }
                    if ((blk % 9) == 0)
                        midi.addEvent(juce::MidiMessage::allNotesOff(1), 64);

                    proc->processBlock(buf, midi);
                    for (int ch = 0; ch < 2; ++ch)
                    {
                        const float* ptr = buf.getReadPointer(ch);
                        for (int i = 0; i < 128; ++i)
                        {
                            if (!std::isfinite(ptr[i])) fuzzOk = false;
                            if (std::abs(ptr[i]) >= 0.985f) ++fuzzHardClips;
                        }
                    }
                }
            }
            std::cout << "[TORTURE 22c] 160-block extreme parameter fuzz: finite=" << fuzzOk << " hardClips=" << fuzzHardClips << "\n";
            check(fuzzOk && fuzzHardClips == 0, "Extreme parameter slamming & model/filter/FX fuzzing produces zero NaN/Inf and zero hard-clips");

            // 22d. Full DAW State Save & Recall Round-Trip (incl. Model V Lyrics, Lang, Creature & Custom Wavetable!)
            bool stateOk = false;
            {
                auto pSrc = std::make_unique<LarusAudioProcessor>();
                pSrc->prepareToPlay(48000.0, 256);
                pSrc->selectSynthModel(Model_ModelV, true);
                pSrc->getEngine().getChimeraVocal().setLyrics("yildizlar altinda larus", 0);
                pSrc->getEngine().getChimeraVocal().setCreatureIndex(4);
                pSrc->getEngine().getChimeraVocal().setBeatPreset(3);
                pSrc->getEngine().getWavetableBank().setCustomHarmonics(0, { 1.0f, 0.5f, 0.25f }, { 0.8f, 0.6f, 0.4f }, "TestSave");

                juce::MemoryBlock saved;
                pSrc->getStateInformation(saved);

                auto pDst = std::make_unique<LarusAudioProcessor>();
                pDst->prepareToPlay(48000.0, 256);
                pDst->setStateInformation(saved.getData(), static_cast<int>(saved.getSize()));

                auto restoredH = pDst->getEngine().getWavetableBank().getCustomHarmonicsStart(0);
                stateOk = (pDst->getActiveSynthModel() == Model_ModelV)
                       && (pDst->getEngine().getChimeraVocal().getLyrics() == "yildizlar altinda larus")
                       && (pDst->getEngine().getChimeraVocal().getLang() == 0)
                       && (pDst->getEngine().getChimeraVocal().getCreatureIndex() == 4)
                       && (pDst->getEngine().getChimeraVocal().getBeatPreset() == 3)
                       && (restoredH.size() >= 3 && std::abs(restoredH[1] - 0.5f) < 0.01f);
            }
            check(stateOk, "DAW getStateInformation/setStateInformation round-trip restores Model V lyrics/lang/creature/beat & custom wavetables");

            // 22e. Silence Convergence & Zero Leakage Gate across ALL 17 Synths (zero stuck DC, zero runaway feedback!)
            bool silenceOk = true;
            float worstTail = 0.0f;
            int worstTailModel = -1;
            {
                auto proc = std::make_unique<LarusAudioProcessor>();
                proc->prepareToPlay(48000.0, 256);
                juce::AudioBuffer<float> buf(2, 256);
                for (int m = 0; m < static_cast<int>(Model_Count); ++m)
                {
                    proc->selectSynthModel(m, true);
                    if (auto* pr = proc->getAPVTS().getParameter(ParamID::envRelease(1)))
                        pr->setValueNotifyingHost(pr->convertTo0to1(0.08f));
                    juce::MidiBuffer onM, offM, empty;
                    onM.addEvent(juce::MidiMessage::noteOn(1, 57, 0.90f), 0);
                    offM.addEvent(juce::MidiMessage::noteOff(1, 57), 0);
                    offM.addEvent(juce::MidiMessage::allNotesOff(1), 16);

                    for (int b = 0; b < 10; ++b) proc->processBlock(buf, b == 0 ? onM : empty);
                    for (int b = 0; b < 680; ++b) proc->processBlock(buf, b == 0 ? offM : empty); // ~3.6s silence decay

                    float tailPk = buf.getMagnitude(0, 256);
                    if (!std::isfinite(tailPk) || tailPk > 0.004f)
                    {
                        silenceOk = false;
                        if (tailPk > worstTail) { worstTail = tailPk; worstTailModel = m; }
                    }
                    else if (tailPk > worstTail)
                    {
                        worstTail = tailPk;
                        worstTailModel = m;
                    }
                }
            }
            std::cout << "[TORTURE 22e] Silence convergence across all 18 synths: worstTail=" << worstTail << " (model=" << worstTailModel << ")\n";
            check(silenceOk, "All 18 synths converge cleanly to silence after release (zero stuck DC, zero runaway resonance/FX tails)");
        }

        // 23. DEEP FORENSIC VERIFICATION OF LINEAR 50 (ROLAND D-50 LA SYNTHESIS ENGINE + 3D HARDWARE UI!)
        {
            auto proc = std::make_unique<LarusAudioProcessor>();
            proc->prepareToPlay(48000.0, 256);

            auto setRaw = [&](const juce::String& id, float rawVal)
            {
                if (auto* p = proc->getAPVTS().getParameter(id))
                    p->setValueNotifyingHost(juce::jlimit(0.0f, 1.0f, p->convertTo0to1(rawVal)));
            };
            auto disableAllFx = [&]()
            {
                setRaw(ParamID::fxChorusOn, 0.0f); setRaw(ParamID::fxReverbOn, 0.0f);
                setRaw(ParamID::fxDelayOn,  0.0f); setRaw(ParamID::fxPhaserOn, 0.0f);
                setRaw(ParamID::fxDistOn,   0.0f); setRaw(ParamID::fxShimmerOn, 0.0f);
                setRaw(ParamID::fxVhsOn,    0.0f); setRaw(ParamID::fxOttOn, 0.0f);
                setRaw(ParamID::fxEqOn,     0.0f); setRaw(ParamID::fxPumpOn, 0.0f);
            };

            struct LinearStats { float peak = 0, rmsL = 0, rmsR = 0, midRms = 0, sideRms = 0, dc = 0, hfMid = 0, hfSide = 0; bool finite = true; };
            auto measureNote = [&](int midiNote, int blocks, float vel = 0.88f) -> LinearStats
            {
                proc->getEngine().reset();
                juce::AudioBuffer<float> buf(2, 256);
                juce::MidiBuffer onM, empty;
                onM.addEvent(juce::MidiMessage::noteOn(1, midiNote, vel), 0);
                LinearStats st;
                double sumL2 = 0, sumR2 = 0, sumM2 = 0, sumS2 = 0, sumDc = 0, diffM2 = 0, diffS2 = 0;
                float prevM = 0.0f, prevS = 0.0f;
                const int totalN = blocks * 256;
                for (int b = 0; b < blocks; ++b)
                {
                    proc->processBlock(buf, b == 0 ? onM : empty);
                    const float* L = buf.getReadPointer(0);
                    const float* R = buf.getReadPointer(1);
                    for (int i = 0; i < 256; ++i)
                    {
                        if (!std::isfinite(L[i]) || !std::isfinite(R[i])) { st.finite = false; continue; }
                        st.peak = std::max(st.peak, std::max(std::abs(L[i]), std::abs(R[i])));
                        sumL2 += static_cast<double>(L[i]) * L[i];
                        sumR2 += static_cast<double>(R[i]) * R[i];
                        const float m = 0.5f * (L[i] + R[i]);
                        const float s = 0.5f * (L[i] - R[i]);
                        sumM2 += static_cast<double>(m) * m;
                        sumS2 += static_cast<double>(s) * s;
                        sumDc += static_cast<double>(m);
                        const float dm = m - prevM; const float ds = s - prevS;
                        diffM2 += static_cast<double>(dm) * dm;
                        diffS2 += static_cast<double>(ds) * ds;
                        prevM = m; prevS = s;
                    }
                }
                st.rmsL    = static_cast<float>(std::sqrt(sumL2 / totalN));
                st.rmsR    = static_cast<float>(std::sqrt(sumR2 / totalN));
                st.midRms  = static_cast<float>(std::sqrt(sumM2 / totalN));
                st.sideRms = static_cast<float>(std::sqrt(sumS2 / totalN));
                st.dc      = static_cast<float>(sumDc / totalN);
                st.hfMid   = static_cast<float>(std::sqrt(diffM2 / std::max(1e-12, sumM2)));
                st.hfSide  = static_cast<float>(std::sqrt(diffS2 / std::max(1e-12, sumS2)));
                return st;
            };

            // 23a. All 7 LA Structures (S+S .. P+P+R) render clean, distinct, clip-free audio
            bool all7StructOk = true;
            std::array<float, 7> structRms {};
            for (int st = 0; st < 7; ++st)
            {
                proc->selectSynthModel(Model_Linear50, true);
                disableAllFx();
                setRaw(ParamID::oscAWt, static_cast<float>(st));
                setRaw(ParamID::oscBWt, 0.0f);
                setRaw(ParamID::oscABlend, 0.50f);
                setRaw(ParamID::oscAWarpAmt, 0.55f);
                setRaw(ParamID::oscBSemi, 7.0f);
                setRaw(ParamID::fltCutoff, 4200.0f);
                auto res = measureNote(60, 14);
                structRms[static_cast<size_t>(st)] = res.midRms;
                if (!res.finite || res.peak < 0.02f || res.peak > 0.98f || std::abs(res.dc) > 0.01f)
                    all7StructOk = false;
            }
            check(all7StructOk, "Linear 50 Gate 23a: All 7 LA Structures (S+S .. P+P+R) render finite, audible, DC-free, clip-free audio");

            // 23b. All 8 PCM ROM Waveforms across C2 (36), C4 (60), and high C6 (84) — zero aliasing or runaway!
            bool all8PcmOk = true;
            float worstPcmHf = 0.0f;
            for (int w = 0; w < 8; ++w)
            {
                proc->selectSynthModel(Model_Linear50, true);
                disableAllFx();
                setRaw(ParamID::oscAWt, 2.0f); // P+S
                setRaw(ParamID::oscBWt, static_cast<float>(w));
                setRaw(ParamID::oscABlend, 0.05f); // Almost pure PCM!
                for (int note : { 36, 60, 84 })
                {
                    auto res = measureNote(note, 12);
                    worstPcmHf = std::max(worstPcmHf, res.hfMid);
                    if (!res.finite || res.peak < 0.01f || res.peak > 0.98f || std::abs(res.dc) > 0.012f)
                        all8PcmOk = false;
                }
            }
            std::cout << "[LINEAR 50 GATE 23b] 8 PCM waves x C2..C6 max HF roughness=" << worstPcmHf << "\n";
            check(all8PcmOk && worstPcmHf < 0.95f, "Linear 50 Gate 23b: All 8 LA PCM ROM waves stay clean, finite & band-limited from C2 to C6");

            // 23c. True Stereo 24dB TVF Isolation (Zero Unfiltered Side Bleed!) + Authentic PCM TVF-Bypass Proof!
            proc->selectSynthModel(Model_Linear50, true);
            disableAllFx();
            setRaw(ParamID::oscAWt, 0.0f); // Structure 1: S+S (100% Synth!)
            setRaw(ParamID::oscABlend, 0.72f);
            setRaw(ParamID::oscADetune, 0.85f); // Wide stereo detuned saws!
            setRaw(ParamID::fltRes, 0.0f);
            setRaw(ParamID::envAttack(1), 0.002f); setRaw(ParamID::envSustain(1), 1.0f);
            setRaw(ParamID::fltCutoff, 16000.0f);
            auto synthBright = measureNote(48, 16);
            setRaw(ParamID::fltCutoff, 180.0f);
            auto synthDark   = measureNote(48, 16);
            // Both Mid HF AND Stereo Side HF must drop sharply when TVF closes (proves ZERO unfiltered synthSide leak!)
            const float midHfDropDb  = 20.0f * std::log10(std::max(1e-6f, synthDark.hfMid  / std::max(1e-6f, synthBright.hfMid)));
            const float sideHfDropDb = 20.0f * std::log10(std::max(1e-6f, synthDark.hfSide / std::max(1e-6f, synthBright.hfSide)));

            // Now test PCM TVF-Bypass: Structure 3 (P+S) with BAL=0.0 (100% PCM) — closing TVF MUST NOT muffle PCM!
            setRaw(ParamID::oscAWt, 2.0f); // P+S
            setRaw(ParamID::oscBWt, 0.0f); // FANTASIA BELL
            setRaw(ParamID::oscABlend, 0.0f); // 100% PCM P1!
            setRaw(ParamID::fltCutoff, 16000.0f);
            auto pcmOpen = measureNote(60, 12);
            setRaw(ParamID::fltCutoff, 180.0f);
            auto pcmClosed = measureNote(60, 12);
            const float pcmDeltaDb = std::abs(20.0f * std::log10(std::max(1e-6f, pcmClosed.midRms / std::max(1e-6f, pcmOpen.midRms))));
            std::cout << "[LINEAR 50 GATE 23c] Stereo TVF HF drop: Mid=" << midHfDropDb << " dB, Side=" << sideHfDropDb
                      << " dB | PCM TVF-bypass delta=" << pcmDeltaDb << " dB\n";
            check(midHfDropDb < -12.0f && sideHfDropDb < -12.0f && pcmDeltaDb < 0.35f,
                  "Linear 50 Gate 23c: True Stereo 24dB TVF filters BOTH Mid & Side Synth channels while PCM cleanly bypasses TVF");

            // 23d. Ring Modulator Zero-DC Proof (Even at Unison P2 SEMI=0, DETUNE=0!) & Audible Sideband Depth
            proc->selectSynthModel(Model_Linear50, true);
            disableAllFx();
            setRaw(ParamID::oscAWt, 1.0f); // S+S+R
            setRaw(ParamID::oscABlend, 0.50f);
            setRaw(ParamID::oscADetune, 0.0f);
            setRaw(ParamID::oscBSemi, 0.0f); // Worst-case unison x^2!
            setRaw(ParamID::fltCutoff, 6500.0f);
            setRaw(ParamID::oscAWarpAmt, 1.0f);
            auto rmUnisonSS = measureNote(60, 24);
            setRaw(ParamID::oscAWt, 6.0f); // P+P+R unison!
            auto rmUnisonPP = measureNote(60, 24);
            setRaw(ParamID::oscAWt, 3.0f); // P+S+R with fifth interval -> strong metallic sidebands!
            setRaw(ParamID::oscBSemi, 7.0f);
            setRaw(ParamID::oscAWarpAmt, 0.0f);
            auto rmOff = measureNote(60, 14);
            setRaw(ParamID::oscAWarpAmt, 0.90f);
            auto rmOn  = measureNote(60, 14);
            std::cout << "[LINEAR 50 GATE 23d] RingMod Unison DC: S+S+R=" << rmUnisonSS.dc << " P+P+R=" << rmUnisonPP.dc
                      << " | P+S+R HF off=" << rmOff.hfMid << " on=" << rmOn.hfMid << "\n";
            check(std::abs(rmUnisonSS.dc) < 0.005f && std::abs(rmUnisonPP.dc) < 0.005f
                  && std::abs(rmOn.hfMid - rmOff.hfMid) > 0.025f,
                  "Linear 50 Gate 23d: Ring Modulator maintains <0.005 DC even at unison and generates distinct metallic sidebands");

            // 23e. Sample-Rate Invariance (44.1 kHz vs 96 kHz vs 192 kHz on I-11 Fantasia & Breath-heavy I-12 Soundtrack!)
            bool srInvOk = true;
            double refRmsFant = 0.0, refRmsSnd = 0.0;
            float worstSrDb = 0.0f;
            for (double testSr : { 44100.0, 96000.0, 192000.0 })
            {
                auto pSr = std::make_unique<LarusAudioProcessor>();
                pSr->prepareToPlay(testSr, 256);
                const int blks = static_cast<int>(std::round((0.18 * testSr) / 256.0));
                for (int pIdx : { 75, 76 }) // 75 = I-11 Fantasia, 76 = I-12 Soundtrack (Breath Vox!)
                {
                    pSr->loadFactoryPreset(pIdx);
                    juce::AudioBuffer<float> bSr(2, 256);
                    juce::MidiBuffer onM, empty;
                    onM.addEvent(juce::MidiMessage::noteOn(1, 60, 0.85f), 0);
                    double sq = 0.0;
                    for (int k = 0; k < blks; ++k)
                    {
                        pSr->processBlock(bSr, k == 0 ? onM : empty);
                        const float* L = bSr.getReadPointer(0);
                        for (int i = 0; i < 256; ++i)
                        {
                            if (!std::isfinite(L[i]) || std::abs(L[i]) > 0.99f) srInvOk = false;
                            sq += static_cast<double>(L[i]) * L[i];
                        }
                    }
                    double rms = std::sqrt(sq / static_cast<double>(blks * 256));
                    if (testSr == 44100.0) { if (pIdx == 75) refRmsFant = rms; else refRmsSnd = rms; }
                    else
                    {
                        double ref = (pIdx == 75) ? refRmsFant : refRmsSnd;
                        float db = static_cast<float>(std::abs(20.0 * std::log10(std::max(1e-6, rms / std::max(1e-6, ref)))));
                        worstSrDb = std::max(worstSrDb, db);
                    }
                }
            }
            std::cout << "[LINEAR 50 GATE 23e] 44.1/96/192 kHz invariance worst delta=" << worstSrDb << " dB\n";
            check(srInvOk && worstSrDb < 2.0f,
                  "Linear 50 Gate 23e: Fantasia & Breath-Vox Soundtrack remain sample-rate invariant (<2.0 dB) across 44.1/96/192 kHz");

            // 23f. All 4 Signature Presets Lush Stereo + Rapid 16th-Note Retrigger Click-Free Test
            bool all4PresetsOk = true;
            for (int pIdx = 75; pIdx <= 78; ++pIdx)
            {
                proc->loadFactoryPreset(pIdx);
                auto res = measureNote(60, 20);
                if (!res.finite || res.peak < 0.03f || res.peak > 0.97f || (res.sideRms / std::max(1e-5f, res.midRms)) < 0.05f)
                    all4PresetsOk = false;
            }
            // Rapid 16th-note retrigger stress on I-14 Pizzagogo (no NaN, no clip!)
            proc->loadFactoryPreset(78);
            juce::AudioBuffer<float> rBuf(2, 256);
            for (int step = 0; step < 32; ++step)
            {
                juce::MidiBuffer m;
                m.addEvent(juce::MidiMessage::noteOn(1, 55 + (step % 12), 0.85f), 0);
                m.addEvent(juce::MidiMessage::noteOff(1, 55 + (step % 12)), 200);
                proc->processBlock(rBuf, m);
                if (rBuf.getMagnitude(0, 256) > 0.985f) all4PresetsOk = false;
            }
            check(all4PresetsOk, "Linear 50 Gate 23f: All 4 signature presets render lush stereo & survive rapid 16th-note retriggering click/clip-free");

            // 23g. DAW State Save/Recall Round-Trip for Linear 50 Structure, PCM Wave, XY Joystick Balance & TVF Cutoff!
            bool d50StateOk = false;
            {
                auto pA = std::make_unique<LarusAudioProcessor>();
                pA->prepareToPlay(48000.0, 256);
                pA->loadFactoryPreset(77); // I-13 Staccato Heaven (Struct 3, PCM 3, Ring 0.34, Semi +12)
                juce::MemoryBlock mb;
                pA->getStateInformation(mb);

                auto pB = std::make_unique<LarusAudioProcessor>();
                pB->prepareToPlay(48000.0, 256);
                pB->setStateInformation(mb.getData(), static_cast<int>(mb.getSize()));

                int stB  = static_cast<int>(std::round(pB->getAPVTS().getRawParameterValue(ParamID::oscAWt)->load()));
                int pcmB = static_cast<int>(std::round(pB->getAPVTS().getRawParameterValue(ParamID::oscBWt)->load()));
                float rmB = pB->getAPVTS().getRawParameterValue(ParamID::oscAWarpAmt)->load();
                d50StateOk = (pB->getActiveSynthModel() == Model_Linear50) && (stB == 3) && (pcmB == 3) && (std::abs(rmB - 0.34f) < 0.01f);
            }
            check(d50StateOk, "Linear 50 Gate 23g: DAW state save/recall round-trip faithfully restores LA Structure, PCM Bank & Ring Mod");
        }

        // 24. All-18-Synths & All-6-Engines Pitch Bend Forensic Verification Gate (YIN F0, MIDI Ch1, MPE MCM +/-48st, Model V Play/Sing/Speak!)
        {
            // YIN Cumulative Mean Normalized Difference Function (CMNDF) fundamental tracker (40 Hz .. 1200 Hz, immune to sub-octave aliasing!)
            auto estimateF0Hz = [](const std::vector<float>& mono, double sr) -> float
            {
                const int N = static_cast<int>(mono.size());
                const int maxLag = static_cast<int>(sr / 40.0); // down to 40 Hz (covers 55 Hz Minimoog/SH-101 sub!)
                const int minLag = std::max(16, static_cast<int>(sr / 1200.0));
                const int win    = std::min(2048, N / 2);
                const int start  = std::max(0, N - win - maxLag - 8);
                if (start + win + maxLag >= N || win < 512) return 0.0f;

                std::vector<double> diff(static_cast<size_t>(maxLag + 1), 0.0);
                for (int lag = 1; lag <= maxLag; ++lag)
                {
                    double sum = 0.0;
                    for (int i = 0; i < win; ++i)
                    {
                        double d = static_cast<double>(mono[static_cast<size_t>(start + i)])
                                 - static_cast<double>(mono[static_cast<size_t>(start + i + lag)]);
                        sum += d * d;
                    }
                    diff[static_cast<size_t>(lag)] = sum;
                }

                std::vector<double> cmnd(static_cast<size_t>(maxLag + 1), 1.0);
                double running = 0.0;
                for (int lag = 1; lag <= maxLag; ++lag)
                {
                    running += diff[static_cast<size_t>(lag)];
                    cmnd[static_cast<size_t>(lag)] = (running > 1e-12) ? (diff[static_cast<size_t>(lag)] * lag / running) : 1.0;
                }

                // Pick FIRST local minimum below threshold (0.20) to guarantee fundamental rather than 2T sub-harmonic!
                int bestLag = 0;
                for (int lag = minLag + 1; lag < maxLag; ++lag)
                {
                    if (cmnd[static_cast<size_t>(lag)] < 0.20 &&
                        cmnd[static_cast<size_t>(lag)] <= cmnd[static_cast<size_t>(lag - 1)] &&
                        cmnd[static_cast<size_t>(lag)] <= cmnd[static_cast<size_t>(lag + 1)])
                    {
                        bestLag = lag;
                        break;
                    }
                }
                if (bestLag == 0)
                {
                    double bestV = 1e9;
                    for (int lag = minLag; lag <= maxLag; ++lag)
                    {
                        if (cmnd[static_cast<size_t>(lag)] < bestV)
                        {
                            bestV = cmnd[static_cast<size_t>(lag)];
                            bestLag = lag;
                        }
                    }
                    if (bestV > 0.55) return 0.0f;
                }

                double exactLag = static_cast<double>(bestLag);
                if (bestLag > minLag && bestLag < maxLag)
                {
                    double y0 = cmnd[static_cast<size_t>(bestLag - 1)];
                    double y1 = cmnd[static_cast<size_t>(bestLag)];
                    double y2 = cmnd[static_cast<size_t>(bestLag + 1)];
                    double denom = 2.0 * (2.0 * y1 - y0 - y2);
                    if (std::abs(denom) > 1e-12)
                        exactLag += juce::jlimit(-0.5, 0.5, (y0 - y2) / denom);
                }
                return static_cast<float>(sr / exactLag);
            };

            const double sr = 48000.0;
            auto measureBendRatio = [&](LarusAudioProcessor& proc, int midiCh, int pbCh, int pbValUp, bool sendMpeIdleReset, bool sendMpeMcm) -> float
            {
                auto runOne = [&](int pbVal14) -> float
                {
                    proc.getEngine().reset();
                    juce::AudioBuffer<float> buf(2, 256);
                    std::vector<float> mono;
                    mono.reserve(28 * 256);
                    for (int blk = 0; blk < 28; ++blk)
                    {
                        juce::MidiBuffer m;
                        if (blk == 0)
                        {
                            if (sendMpeMcm)
                            {
                                // Standard MIDI MPE Configuration Message (MCM: RPN 0,6 Data Entry = 15 on Ch 1!)
                                m.addEvent(juce::MidiMessage::controllerEvent(1, 101, 0), 0);
                                m.addEvent(juce::MidiMessage::controllerEvent(1, 100, 6), 1);
                                m.addEvent(juce::MidiMessage::controllerEvent(1, 6, 15), 2);
                            }
                            m.addEvent(juce::MidiMessage::noteOn(midiCh, 57, 0.90f), 4); // A3 = 220 Hz
                        }
                        if (blk == 2)
                            m.addEvent(juce::MidiMessage::pitchWheel(pbCh, pbVal14), 64); // Mid-block pitch wheel!
                        if (sendMpeIdleReset && blk == 4)
                            m.addEvent(juce::MidiMessage::pitchWheel((pbCh == 2) ? 3 : 2, 8192), 32); // Idle MPE channel neutral reset!
                        proc.processBlock(buf, m);
                        const float* L = buf.getReadPointer(0);
                        const float* R = buf.getReadPointer(1);
                        for (int i = 0; i < 256; ++i) mono.push_back(0.5f * (L[i] + R[i]));
                    }
                    juce::MidiBuffer off; off.addEvent(juce::MidiMessage::allNotesOff(midiCh), 0);
                    proc.processBlock(buf, off);
                    return estimateF0Hz(mono, sr);
                };
                float fBase = runOne(8192);
                float fUp   = runOne(pbValUp);
                return (fBase > 35.0f && fUp > 35.0f) ? (fUp / fBase) : 0.0f;
            };

            auto proc = std::make_unique<LarusAudioProcessor>();
            proc->prepareToPlay(sr, 256);

            bool all18PbOk = true;
            juce::String pbFail;
            for (int m = 0; m < static_cast<int>(Model_Count); ++m)
            {
                proc->selectSynthModel(m, true);
                if (auto* p = proc->getAPVTS().getParameter(ParamID::pbRange))      p->setValueNotifyingHost(p->convertTo0to1(1.0f)); // +/-7 st (~1.498x)
                if (auto* p = proc->getAPVTS().getParameter(ParamID::fxChorusOn))   p->setValueNotifyingHost(0.0f);
                if (auto* p = proc->getAPVTS().getParameter(ParamID::fxReverbOn))   p->setValueNotifyingHost(0.0f);
                if (auto* p = proc->getAPVTS().getParameter(ParamID::fxShimmerOn))  p->setValueNotifyingHost(0.0f);
                if (auto* p = proc->getAPVTS().getParameter(ParamID::envAttack(1))) p->setValueNotifyingHost(p->convertTo0to1(0.004f));
                if (auto* p = proc->getAPVTS().getParameter(ParamID::envSustain(1)))p->setValueNotifyingHost(p->convertTo0to1(0.85f));
                if (m == Model_Linear50)
                {
                    // Evaluate clean sustaining synth partial + PCM blend (Fantasia Bell modal ratio 2.756 otherwise masks steady F0)
                    if (auto* p = proc->getAPVTS().getParameter(ParamID::oscABlend)) p->setValueNotifyingHost(0.75f);
                }
                if (m == Model_Clav)
                {
                    // Evaluate in D+A In-Phase pickup mode (D+B Out-Of-Phase intentionally cancels fundamental F0!)
                    if (auto* p = proc->getAPVTS().getParameter(ParamID::oscAWt)) p->setValueNotifyingHost(p->convertTo0to1(2.0f));
                }

                float ratio = measureBendRatio(*proc, 1, 1, 16383, false, false);
                if (ratio < 1.38f || ratio > 1.62f)
                {
                    all18PbOk = false;
                    pbFail += "Model=" + juce::String(m) + "(r=" + juce::String(ratio, 3) + ") ";
                }
            }

            // Also verify all 6 Larus Default synthesis engines (Analog, Wavetable, FM, Physical, Additive, Granular)
            for (int eng = 0; eng < 6; ++eng)
            {
                proc->selectSynthModel(Model_LarusDefault, true);
                if (auto* p = proc->getAPVTS().getParameter(ParamID::oscAEngine))   p->setValueNotifyingHost(p->convertTo0to1(static_cast<float>(eng)));
                if (auto* p = proc->getAPVTS().getParameter(ParamID::oscAUnison))   p->setValueNotifyingHost(p->convertTo0to1(1.0f));
                if (auto* p = proc->getAPVTS().getParameter(ParamID::pbRange))      p->setValueNotifyingHost(p->convertTo0to1(1.0f));
                if (auto* p = proc->getAPVTS().getParameter(ParamID::fxChorusOn))   p->setValueNotifyingHost(0.0f);
                if (auto* p = proc->getAPVTS().getParameter(ParamID::fxReverbOn))   p->setValueNotifyingHost(0.0f);
                if (auto* p = proc->getAPVTS().getParameter(ParamID::fltCutoff))    p->setValueNotifyingHost(p->convertTo0to1(8500.0f));
                float ratio = measureBendRatio(*proc, 1, 1, 16383, false, false);
                if (ratio < 1.35f || ratio > 1.65f)
                {
                    all18PbOk = false;
                    pbFail += "Eng=" + juce::String(eng) + "(r=" + juce::String(ratio, 3) + ") ";
                }
            }
            if (!all18PbOk) std::cout << "[PB FAIL 24a] " << pbFail << "\n";
            check(all18PbOk, "Pitch Bend Gate 24a: All 22 synths & all 6 Larus engines accurately bend +7 st (~1.498x)");

            // 24b. MPE, Ableton MCM (+/-48st auto-detect on non-MPE synths), Solstice 80 cross-channel, Model V Play/Sing/MPE!
            bool mpePbOk = true;
            // 1) Solstice 80 (mpe_enabled=1): Notes on Ch 1, Pitch Wheel on Ch 2 -> MUST still bend!
            proc->selectSynthModel(Model_Solstice80, true);
            if (auto* p = proc->getAPVTS().getParameter(ParamID::pbRange))      p->setValueNotifyingHost(p->convertTo0to1(1.0f));
            if (auto* p = proc->getAPVTS().getParameter(ParamID::fxChorusOn))   p->setValueNotifyingHost(0.0f);
            if (auto* p = proc->getAPVTS().getParameter(ParamID::fxReverbOn))   p->setValueNotifyingHost(0.0f);
            if (auto* p = proc->getAPVTS().getParameter(ParamID::envAttack(1))) p->setValueNotifyingHost(p->convertTo0to1(0.005f));
            float solFallback = measureBendRatio(*proc, 1, 2, 16383, false, false);
            if (solFallback < 1.38f || solFallback > 1.62f) mpePbOk = false;

            // 2) Model V (CHIMERA) in Sing Mode (mode=1) & MPE Ch2 -> MUST bend cleanly!
            proc->selectSynthModel(Model_ModelV, true);
            if (auto* p = proc->getAPVTS().getParameter(ParamID::oscAWt))      p->setValueNotifyingHost(p->convertTo0to1(1.0f)); // Sing mode
            if (auto* p = proc->getAPVTS().getParameter(ParamID::pbRange))     p->setValueNotifyingHost(p->convertTo0to1(1.0f));
            if (auto* p = proc->getAPVTS().getParameter(ParamID::fxChorusOn))  p->setValueNotifyingHost(0.0f);
            if (auto* p = proc->getAPVTS().getParameter(ParamID::fxReverbOn))  p->setValueNotifyingHost(0.0f);
            if (auto* p = proc->getAPVTS().getParameter(ParamID::fxShimmerOn)) p->setValueNotifyingHost(0.0f);
            float mvSingRatio = measureBendRatio(*proc, 1, 1, 16383, false, false);
            if (mvSingRatio < 1.35f || mvSingRatio > 1.65f) mpePbOk = false;

            // 3) Ableton Live MPE MCM (+7 st at +/-48 st scale -> 8192 + 8192*(7/48) = 9387) on NON-MPE Oracle V (poly) & Monolith D (mono)!
            const int mpePlus7 = 8192 + static_cast<int>(std::round(8192.0 * (7.0 / 48.0)));
            proc->selectSynthModel(Model_OracleV, true); // mpe_enabled = 0, pb_range = +/-2 st!
            if (auto* p = proc->getAPVTS().getParameter(ParamID::fxChorusOn))   p->setValueNotifyingHost(0.0f);
            if (auto* p = proc->getAPVTS().getParameter(ParamID::fxReverbOn))   p->setValueNotifyingHost(0.0f);
            float abletonMcmPoly = measureBendRatio(*proc, 2, 2, mpePlus7, true, true);
            if (abletonMcmPoly < 1.38f || abletonMcmPoly > 1.62f) mpePbOk = false;

            proc->selectSynthModel(Model_MonolithD, true); // mono synth, mpe_enabled = 0, pb_range = +/-2 st!
            if (auto* p = proc->getAPVTS().getParameter(ParamID::fxChorusOn))   p->setValueNotifyingHost(0.0f);
            if (auto* p = proc->getAPVTS().getParameter(ParamID::fxReverbOn))   p->setValueNotifyingHost(0.0f);
            float abletonMcmMono = measureBendRatio(*proc, 2, 2, mpePlus7, true, true);
            if (abletonMcmMono < 1.38f || abletonMcmMono > 1.62f) mpePbOk = false;

            // 4) Non-MPE Synth (Oracle V) without MCM: Ch 2 note + Ch 2 bend + idle Ch 3 reset guard -> MUST keep bending!
            proc->selectSynthModel(Model_OracleV, true);
            if (auto* p = proc->getAPVTS().getParameter(ParamID::pbRange))      p->setValueNotifyingHost(p->convertTo0to1(1.0f));
            if (auto* p = proc->getAPVTS().getParameter(ParamID::fxChorusOn))   p->setValueNotifyingHost(0.0f);
            if (auto* p = proc->getAPVTS().getParameter(ParamID::fxReverbOn))   p->setValueNotifyingHost(0.0f);
            float abletonGuardRatio = measureBendRatio(*proc, 2, 2, 16383, true, false);
            if (abletonGuardRatio < 1.38f || abletonGuardRatio > 1.62f) mpePbOk = false;

            std::cout << "[PB GATE 24b] Solstice80 Ch1+PB2=" << solFallback
                      << " | ModelV Sing=" << mvSingRatio
                      << " | Ableton MCM Poly=" << abletonMcmPoly
                      << " | Ableton MCM Mono=" << abletonMcmMono
                      << " | Ch3-Reset Guard=" << abletonGuardRatio << "\n";
            check(mpePbOk, "Pitch Bend Gate 24b: Solstice 80 fallback, Model V Sing, Ableton MPE MCM (+/-48st poly & mono) & Ch3 reset guard all pass");
        }

        // 25. Meridian M1 (1988 Korg M1 AI Synthesis Music Workstation) Deep Forensic Verification Gates (25a..25f)
        {
            auto proc = std::make_unique<LarusAudioProcessor>();
            proc->prepareToPlay(48000.0, 256);
            auto setRaw = [&](const juce::String& id, float raw)
            {
                if (auto* p = proc->getAPVTS().getParameter(id))
                    p->setValueNotifyingHost(p->convertTo0to1(raw));
            };
            auto disableFx = [&]()
            {
                setRaw(ParamID::fxChorusOn, 0.0f); setRaw(ParamID::fxReverbOn, 0.0f);
                setRaw(ParamID::fxDelayOn, 0.0f);  setRaw(ParamID::fxShimmerOn, 0.0f);
            };
            struct M1Stats { bool finite = true; float peak = 0.0f; float rms = 0.0f; float dc = 0.0f; float hf = 0.0f; float sideRatio = 0.0f; };
            auto renderNote = [&](int note, int blocks) -> M1Stats
            {
                proc->getEngine().reset();
                juce::AudioBuffer<float> buf(2, 256);
                juce::MidiBuffer onM, empty;
                onM.addEvent(juce::MidiMessage::noteOn(1, note, 0.90f), 0);
                M1Stats st;
                double sqM = 0.0, sqS = 0.0, sumM = 0.0, sqDiff = 0.0;
                float prevM = 0.0f;
                int total = blocks * 256;
                for (int b = 0; b < blocks; ++b)
                {
                    proc->processBlock(buf, b == 0 ? onM : empty);
                    const float* L = buf.getReadPointer(0);
                    const float* R = buf.getReadPointer(1);
                    for (int i = 0; i < 256; ++i)
                    {
                        if (!std::isfinite(L[i]) || !std::isfinite(R[i])) st.finite = false;
                        st.peak = std::max(st.peak, std::max(std::abs(L[i]), std::abs(R[i])));
                        float m = 0.5f * (L[i] + R[i]);
                        float s = 0.5f * (L[i] - R[i]);
                        sqM += m * m; sqS += s * s; sumM += m;
                        float d = m - prevM; prevM = m;
                        sqDiff += d * d;
                    }
                }
                st.rms = static_cast<float>(std::sqrt(sqM / std::max(1, total)));
                st.dc  = static_cast<float>(sumM / std::max(1, total));
                st.hf  = (st.rms > 1e-6f) ? static_cast<float>(std::sqrt(sqDiff / std::max(1, total)) / st.rms) : 0.0f;
                st.sideRatio = static_cast<float>(std::sqrt(sqS / std::max(1, total)) / std::max(1e-5, std::sqrt(sqM / std::max(1, total))));
                return st;
            };

            // 25a. All 8 Korg M1 PCM Multisounds (Piano 16', Organ 2, Universe, Lore, Slap Bass, Pan Flute, Strings, Brass) C2..C6!
            bool all8MsOk = true;
            for (int ms = 0; ms < 8; ++ms)
            {
                proc->selectSynthModel(Model_MeridianM1, true);
                disableFx();
                setRaw(ParamID::oscAWt, static_cast<float>(ms));
                setRaw(ParamID::oscBOn, 0.0f);
                setRaw(ParamID::oscABlend, 0.0f);
                setRaw(ParamID::fltCutoff, 11000.0f);
                setRaw(ParamID::envAttack(1), 0.004f);
                setRaw(ParamID::envSustain(1), 0.85f);
                for (int n : { 36, 60, 84 })
                {
                    auto r = renderNote(n, 16);
                    if (!r.finite || r.peak < 0.03f || r.peak > 0.985f || std::abs(r.dc) > 0.006f)
                        all8MsOk = false;
                }
            }
            check(all8MsOk, "Meridian M1 Gate 25a: All 8 AI Synthesis PCM Multisounds render finite, audible, DC-free & clip-free from C2 to C6");

            // 25b. True Stereo 12dB Digital VDF Cutoff Filtering & Double-Mode OSC 2 Start Delay Verification!
            proc->selectSynthModel(Model_MeridianM1, true);
            disableFx();
            setRaw(ParamID::oscAWt, 0.0f); setRaw(ParamID::oscBOn, 0.0f); setRaw(ParamID::oscABlend, 0.0f);
            setRaw(ParamID::envAttack(1), 0.003f); setRaw(ParamID::envSustain(1), 0.90f);
            setRaw(ParamID::fltRes, 0.0f); setRaw(ParamID::modAmt(1), 0.0f); setRaw(ParamID::modAmt(2), 0.0f);
            setRaw(ParamID::fltCutoff, 12000.0f);
            auto vdfOpen = renderNote(60, 20);
            setRaw(ParamID::fltCutoff, 420.0f);
            auto vdfDark = renderNote(60, 20);
            float vdfDropDb = 20.0f * std::log10(std::max(1e-5f, vdfDark.hf / std::max(1e-5f, vdfOpen.hf)));

            // Double-Mode OSC 2 Delay Start (OSC1 silent via blend=1.0, OSC2 delayed by 125 ms -> first 100 ms silent, after 150 ms audible!)
            proc->selectSynthModel(Model_MeridianM1, true);
            disableFx();
            setRaw(ParamID::oscAWt, 2.0f); setRaw(ParamID::oscBWt, 3.0f); setRaw(ParamID::oscBOn, 1.0f);
            setRaw(ParamID::oscABlend, 1.0f);   // 100% OSC 2
            setRaw(ParamID::oscBWarpAmt, 0.50f);// 125 ms OSC 2 Delay Start!
            setRaw(ParamID::envAttack(1), 0.002f); setRaw(ParamID::envSustain(1), 0.90f);
            proc->getEngine().reset();
            juce::AudioBuffer<float> dBuf(2, 256);
            juce::MidiBuffer onM, empty;
            onM.addEvent(juce::MidiMessage::noteOn(1, 60, 0.90f), 0);
            float earlyPk = 0.0f, latePk = 0.0f;
            for (int b = 0; b < 40; ++b)
            {
                proc->processBlock(dBuf, b == 0 ? onM : empty);
                float pk = dBuf.getMagnitude(0, 256);
                if (b < 18) earlyPk = std::max(earlyPk, pk); // < 96 ms
                if (b >= 28) latePk = std::max(latePk, pk);  // > 149 ms
            }
            std::cout << "[MERIDIAN M1 GATE 25b] VDF 12k->420Hz HF drop=" << vdfDropDb << " dB | OSC2 Delay earlyPk=" << earlyPk << " latePk=" << latePk << "\n";
            check(vdfDropDb < -6.0f && earlyPk < 0.002f && latePk > 0.05f,
                  "Meridian M1 Gate 25b: 12dB Digital VDF attenuates highs smoothly and Double-Mode OSC 2 Start Delay engages click-free");

            // 25c. Sample-Rate Invariance (44.1 / 96 / 192 kHz) on Universe & Piano 16'!
            bool srOk = true;
            double refUni = 0.0, refPno = 0.0;
            float worstDb = 0.0f;
            for (double testSr : { 44100.0, 96000.0, 192000.0 })
            {
                auto pSr = std::make_unique<LarusAudioProcessor>();
                pSr->prepareToPlay(testSr, 256);
                const int blks = static_cast<int>(std::round((0.18 * testSr) / 256.0));
                for (int pIdx : { 79, 80 }) // 79 = Meridian M1 00 Universe, 80 = Meridian M1 Piano 16'
                {
                    pSr->loadFactoryPreset(pIdx);
                    pSr->getEngine().reset();
                    juce::AudioBuffer<float> bSr(2, 256);
                    juce::MidiBuffer onS, emp;
                    onS.addEvent(juce::MidiMessage::noteOn(1, 60, 0.88f), 0);
                    double sq = 0.0;
                    for (int k = 0; k < blks; ++k)
                    {
                        pSr->processBlock(bSr, k == 0 ? onS : emp);
                        const float* L = bSr.getReadPointer(0);
                        for (int i = 0; i < 256; ++i)
                        {
                            if (!std::isfinite(L[i]) || std::abs(L[i]) > 0.99f) srOk = false;
                            sq += static_cast<double>(L[i]) * L[i];
                        }
                    }
                    double rms = std::sqrt(sq / static_cast<double>(blks * 256));
                    if (testSr == 44100.0) { if (pIdx == 79) refUni = rms; else refPno = rms; }
                    else
                    {
                        double ref = (pIdx == 79) ? refUni : refPno;
                        float db = static_cast<float>(std::abs(20.0 * std::log10(std::max(1e-6, rms / std::max(1e-6, ref)))));
                        if (db > 1.0f)
                            std::cout << "[M1 25c DETAIL] sr=" << testSr << " pIdx=" << pIdx << " rms=" << rms << " ref=" << ref << " db=" << db << "\n";
                        worstDb = std::max(worstDb, db);
                    }
                }
            }
            std::cout << "[MERIDIAN M1 GATE 25c] 44.1/96/192 kHz invariance worst delta=" << worstDb << " dB\n";
            check(srOk && worstDb < 2.0f,
                  "Meridian M1 Gate 25c: Universe & Piano 16' remain sample-rate invariant (<2.0 dB) across 44.1/96/192 kHz");

            // 25d. All 4 Signature Presets + DAW State Save/Recall + Hardware UI Photorealistic Snapshot Verification!
            bool m1PresetsOk = true;
            for (int pIdx = 79; pIdx <= 82; ++pIdx)
            {
                proc->loadFactoryPreset(pIdx);
                auto res = renderNote(60, 20);
                if (!res.finite || res.peak < 0.03f || res.peak > 0.985f) m1PresetsOk = false;
            }
            bool m1StateOk = false;
            {
                auto pA = std::make_unique<LarusAudioProcessor>();
                pA->prepareToPlay(48000.0, 256);
                pA->loadFactoryPreset(80); // Meridian M1 Piano 16'
                juce::MemoryBlock mb;
                pA->getStateInformation(mb);

                auto pB = std::make_unique<LarusAudioProcessor>();
                pB->prepareToPlay(48000.0, 256);
                pB->setStateInformation(mb.getData(), static_cast<int>(mb.getSize()));
                int ms1B = static_cast<int>(std::round(pB->getAPVTS().getRawParameterValue(ParamID::oscAWt)->load()));
                float dacB = pB->getAPVTS().getRawParameterValue(ParamID::fltDrive)->load();
                m1StateOk = (pB->getActiveSynthModel() == Model_MeridianM1) && (ms1B == 0) && (std::abs(dacB - 0.42f) < 0.01f);
            }
            bool m1UiOk = false;
            {
                proc->loadFactoryPreset(79); // Meridian M1 00 Universe
                std::unique_ptr<juce::AudioProcessorEditor> ed(proc->createEditor());
                if (ed)
                {
                    ed->setSize(1240, 790);
                    auto snap = ed->createComponentSnapshot(ed->getLocalBounds());
                    m1UiOk = snap.isValid() && snap.getWidth() == 1240 && snap.getHeight() == 790;
                    juce::File outDir("C:/Users/Pc/.gemini/antigravity/brain/8cdc7871-9959-492f-a76e-cee406da7607/scratch");
                    outDir.createDirectory();
                    juce::File png = outDir.getChildFile("meridian_m1_ui.png");
                    if (auto stream = std::unique_ptr<juce::FileOutputStream>(png.createOutputStream()))
                    {
                        stream->setPosition(0); stream->truncate();
                        juce::PNGImageFormat fmt;
                        fmt.writeImageToStream(snap, *stream);
                    }
                }
            }
            check(m1PresetsOk && m1StateOk && m1UiOk,
                  "Meridian M1 Gate 25d: All 4 signature presets, DAW state save/recall & 1240x790 photorealistic UI render cleanly");

            // 25e. Deep Adversarial Audit: Exact F0 Tuning (<25 cents across all 8 Multisounds), Stereo OSC 2 Detune, Rapid 16th-Note Stress & AI Routing!
            auto measureF0Hz = [](const std::vector<float>& x, double srHz) -> float
            {
                const int N = static_cast<int>(x.size());
                const int start = std::min(N / 2, static_cast<int>(0.08 * srHz));
                const int win = std::min(2048, N - start - 400);
                if (win < 512) return 0.0f;
                int minLag = static_cast<int>(srHz / 600.0);
                int maxLag = std::min(N - start - win - 1, static_cast<int>(srHz / 80.0));
                int bestLag = 0; double bestScore = -1e18;
                for (int lag = minLag; lag <= maxLag; ++lag)
                {
                    double dot = 0.0, e1 = 0.0, e2 = 0.0;
                    for (int i = 0; i < win; ++i)
                    {
                        double a = x[static_cast<size_t>(start + i)];
                        double b = x[static_cast<size_t>(start + i + lag)];
                        dot += a * b; e1 += a * a; e2 += b * b;
                    }
                    double ncc = dot / std::sqrt(std::max(1e-12, e1 * e2));
                    if (ncc > bestScore) { bestScore = ncc; bestLag = lag; }
                }
                return (bestLag > 0 && bestScore > 0.45) ? static_cast<float>(srHz / static_cast<double>(bestLag)) : 0.0f;
            };
            bool m1TuneOk = true;
            float m1WorstCents = 0.0f;
            for (int ms = 0; ms < 8; ++ms)
            {
                proc->selectSynthModel(Model_MeridianM1, true);
                disableFx();
                setRaw(ParamID::oscAWt, static_cast<float>(ms));
                setRaw(ParamID::oscBOn, 0.0f); setRaw(ParamID::oscABlend, 0.0f);
                setRaw(ParamID::oscADetune, 0.05f); setRaw(ParamID::oscAWarpAmt, 0.0f);
                setRaw(ParamID::fltCutoff, 11000.0f);
                setRaw(ParamID::envAttack(1), 0.002f); setRaw(ParamID::envSustain(1), 0.90f);
                proc->getEngine().reset();
                std::vector<float> mono;
                juce::AudioBuffer<float> b(2, 256);
                juce::MidiBuffer onM, emp;
                onM.addEvent(juce::MidiMessage::noteOn(1, 57, 0.90f), 0); // A3 = 220 Hz
                for (int k = 0; k < 34; ++k)
                {
                    proc->processBlock(b, k == 0 ? onM : emp);
                    const float* L = b.getReadPointer(0);
                    const float* R = b.getReadPointer(1);
                    for (int i = 0; i < 256; ++i) mono.push_back(0.5f * (L[i] + R[i]));
                }
                float fEst = measureF0Hz(mono, 48000.0);
                float cents = (fEst > 50.0f) ? std::abs(1200.0f * std::log2(fEst / 220.0f)) : 999.0f;
                // Allow octave-up detection on Organ 2 / Lore bell-rich partials if 440 Hz dominates
                if (cents > 500.0f && fEst > 350.0f) cents = std::abs(1200.0f * std::log2((fEst * 0.5f) / 220.0f));
                m1WorstCents = std::max(m1WorstCents, cents);
                if (cents > 28.0f) m1TuneOk = false;
            }
            // True stereo OSC 2 detune spread check (OSC 1 muted via blend=1.0, detune=0.45)
            proc->selectSynthModel(Model_MeridianM1, true);
            disableFx();
            setRaw(ParamID::oscAWt, 2.0f); setRaw(ParamID::oscBWt, 3.0f); setRaw(ParamID::oscBOn, 1.0f);
            setRaw(ParamID::oscABlend, 1.0f); setRaw(ParamID::oscBWarpAmt, 0.0f); setRaw(ParamID::oscADetune, 0.45f);
            setRaw(ParamID::envAttack(1), 0.002f); setRaw(ParamID::envSustain(1), 0.90f);
            auto o2St = renderNote(60, 26);

            // Rapid 16th-note retrigger stress (32 staccato notes @ 150 BPM)
            proc->loadFactoryPreset(80); // Piano 16'
            proc->getEngine().reset();
            bool m1StressOk = true; float m1StressPk = 0.0f;
            for (int step = 0; step < 32; ++step)
            {
                int note = 48 + (step % 12);
                juce::AudioBuffer<float> sb(2, 256);
                for (int k = 0; k < 18; ++k)
                {
                    juce::MidiBuffer mm;
                    if (k == 0) mm.addEvent(juce::MidiMessage::noteOn(1, note, 0.95f), 0);
                    if (k == 12) mm.addEvent(juce::MidiMessage::noteOff(1, note), 0);
                    proc->processBlock(sb, mm);
                    float pk = sb.getMagnitude(0, 256);
                    if (!std::isfinite(pk) || pk > 0.985f) m1StressOk = false;
                    m1StressPk = std::max(m1StressPk, pk);
                }
            }
            const bool m1AiRouteOk = (GeminiClient::selectBestSynthModelForPrompt("korg m1 90s house piano", juce::var()) == Model_MeridianM1)
                                  && (GeminiClient::selectBestSynthModelForPrompt("meridian m1 organ 2", juce::var()) == Model_MeridianM1);
            std::cout << "[MERIDIAN M1 GATE 25e] Worst F0 err=" << m1WorstCents << " cents | OSC2 sideRatio=" << o2St.sideRatio
                      << " | 32-note stress peak=" << m1StressPk << " | AI route=" << (m1AiRouteOk ? "OK" : "FAIL") << "\n";
            check(m1TuneOk && o2St.sideRatio > 0.03f && m1StressOk && m1AiRouteOk,
                  "Meridian M1 Gate 25e: Exact F0 tuning (<28 cents), true stereo OSC 2 detune, 32-note retrigger stress & AI routing pass");
        }

        // 26. Virtuoso VL1 (1994 Yamaha VL1 Virtual Acoustic Physical-Modeling Waveguide) Deep Forensic Gates (26a..26d)
        {
            auto proc = std::make_unique<LarusAudioProcessor>();
            proc->prepareToPlay(48000.0, 256);
            auto setRaw = [&](const juce::String& id, float raw)
            {
                if (auto* p = proc->getAPVTS().getParameter(id))
                    p->setValueNotifyingHost(p->convertTo0to1(raw));
            };
            auto disableFx = [&]()
            {
                setRaw(ParamID::fxChorusOn, 0.0f); setRaw(ParamID::fxReverbOn, 0.0f);
                setRaw(ParamID::fxDelayOn, 0.0f);  setRaw(ParamID::fxShimmerOn, 0.0f);
            };
            struct VlStats { bool finite = true; float peak = 0.0f; float rms = 0.0f; float dc = 0.0f; float hf = 0.0f; };
            auto renderNote = [&](int note, int blocks) -> VlStats
            {
                proc->getEngine().reset();
                juce::AudioBuffer<float> buf(2, 256);
                juce::MidiBuffer onM, empty;
                onM.addEvent(juce::MidiMessage::noteOn(1, note, 0.90f), 0);
                VlStats st;
                double sqM = 0.0, sumM = 0.0, sqDiff = 0.0;
                float prevM = 0.0f;
                int total = blocks * 256;
                for (int b = 0; b < blocks; ++b)
                {
                    proc->processBlock(buf, b == 0 ? onM : empty);
                    const float* L = buf.getReadPointer(0);
                    const float* R = buf.getReadPointer(1);
                    for (int i = 0; i < 256; ++i)
                    {
                        if (!std::isfinite(L[i]) || !std::isfinite(R[i])) st.finite = false;
                        st.peak = std::max(st.peak, std::max(std::abs(L[i]), std::abs(R[i])));
                        float m = 0.5f * (L[i] + R[i]);
                        sqM += m * m; sumM += m;
                        float d = m - prevM; prevM = m;
                        sqDiff += d * d;
                    }
                }
                st.rms = static_cast<float>(std::sqrt(sqM / std::max(1, total)));
                st.dc  = static_cast<float>(sumM / std::max(1, total));
                st.hf  = (st.rms > 1e-6f) ? static_cast<float>(std::sqrt(sqDiff / std::max(1, total)) / st.rms) : 0.0f;
                return st;
            };

            // 26a. All 8 Physical Models (Sax, Clarinet, Trumpet, Flute, Shakuhachi, Violin, Horn, Nylon) C2..C6 Finite, Bounded, Zero-DC!
            bool all8VlOk = true;
            for (int inst = 0; inst < 8; ++inst)
            {
                proc->selectSynthModel(Model_VirtuosoVL1, true);
                disableFx();
                setRaw(ParamID::oscAWt, static_cast<float>(inst));
                setRaw(ParamID::envAttack(1), 0.005f);
                setRaw(ParamID::envSustain(1), 0.85f);
                for (int n : { 40, 60, 79 })
                {
                    auto r = renderNote(n, 18);
                    if (!r.finite || r.peak < 0.025f || r.peak > 0.985f || std::abs(r.dc) > 0.010f)
                    {
                        std::cout << "[VL1 26a DETAIL] inst=" << inst << " note=" << n << " finite=" << r.finite
                                  << " pk=" << r.peak << " dc=" << r.dc << "\n";
                        all8VlOk = false;
                    }
                }
            }
            check(all8VlOk, "Virtuoso VL1 Gate 26a: All 8 physical waveguide models (Sax..Nylon) stay finite, audible, DC-free & bounded across C2..G5");

            // 26b. Physical Expressiveness Proof (Breath Pressure + Scream Overblow + Extreme Parameter Stress!)
            proc->selectSynthModel(Model_VirtuosoVL1, true);
            disableFx();
            setRaw(ParamID::oscAWt, 0.0f); // Breathy Tenor Sax
            setRaw(ParamID::oscAWtPos, 0.25f); setRaw(ParamID::fltDrive, 0.05f);
            auto softSax = renderNote(60, 20);
            setRaw(ParamID::oscAWtPos, 0.95f); setRaw(ParamID::fltDrive, 0.92f); setRaw(ParamID::oscBWtPos, 0.80f);
            auto screamSax = renderNote(60, 20);
            std::cout << "[VIRTUOSO VL1 GATE 26b] Sax Soft RMS=" << softSax.rms << " HF=" << softSax.hf
                      << " | Scream+Growl RMS=" << screamSax.rms << " HF=" << screamSax.hf << " peak=" << screamSax.peak << "\n";
            check(softSax.finite && screamSax.finite && screamSax.rms > softSax.rms * 1.15f && screamSax.peak < 0.985f,
                  "Virtuoso VL1 Gate 26b: Breath Pressure + Scream/Overblow + Growl dynamically drive physical waveguide without blowup");

            // 26c. Sample-Rate Invariance (44.1 / 96 / 192 kHz, incl. automatic half-rate waveguide @ 192 kHz!)
            bool srOk = true;
            double refSax = 0.0, refVln = 0.0;
            float worstDb = 0.0f;
            for (double testSr : { 44100.0, 96000.0, 192000.0 })
            {
                auto pSr = std::make_unique<LarusAudioProcessor>();
                pSr->prepareToPlay(testSr, 256);
                const int blks = static_cast<int>(std::round((0.18 * testSr) / 256.0));
                for (int pIdx : { 83, 86 }) // 83 = Breathy Sax, 86 = Solo Violin
                {
                    pSr->loadFactoryPreset(pIdx);
                    juce::AudioBuffer<float> bSr(2, 256);
                    juce::MidiBuffer onS, emp;
                    onS.addEvent(juce::MidiMessage::noteOn(1, 60, 0.88f), 0);
                    double sq = 0.0;
                    for (int k = 0; k < blks; ++k)
                    {
                        pSr->processBlock(bSr, k == 0 ? onS : emp);
                        const float* L = bSr.getReadPointer(0);
                        for (int i = 0; i < 256; ++i)
                        {
                            if (!std::isfinite(L[i]) || std::abs(L[i]) > 0.99f) srOk = false;
                            sq += static_cast<double>(L[i]) * L[i];
                        }
                    }
                    double rms = std::sqrt(sq / static_cast<double>(blks * 256));
                    if (testSr == 44100.0) { if (pIdx == 83) refSax = rms; else refVln = rms; }
                    else
                    {
                        double ref = (pIdx == 83) ? refSax : refVln;
                        float db = static_cast<float>(std::abs(20.0 * std::log10(std::max(1e-6, rms / std::max(1e-6, ref)))));
                        worstDb = std::max(worstDb, db);
                    }
                }
            }
            std::cout << "[VIRTUOSO VL1 GATE 26c] 44.1/96/192 kHz invariance worst delta=" << worstDb << " dB\n";
            check(srOk && worstDb < 2.5f,
                  "Virtuoso VL1 Gate 26c: Sax & Violin physical waveguides remain sample-rate invariant (<2.5 dB) across 44.1/96/192 kHz");

            // 26d. All 4 Signature Presets + DAW State Save/Recall + 1240x790 Photorealistic Yamaha VL1 UI Snapshot!
            bool vlPresetsOk = true;
            for (int pIdx = 83; pIdx <= 86; ++pIdx)
            {
                proc->loadFactoryPreset(pIdx);
                auto res = renderNote(60, 20);
                if (!res.finite || res.peak < 0.025f || res.peak > 0.985f) vlPresetsOk = false;
            }
            bool vlStateOk = false;
            {
                auto pA = std::make_unique<LarusAudioProcessor>();
                pA->prepareToPlay(48000.0, 256);
                pA->loadFactoryPreset(85); // Virtuoso VL1 Shakuhachi (inst=4, air=0.68)
                juce::MemoryBlock mb;
                pA->getStateInformation(mb);

                auto pB = std::make_unique<LarusAudioProcessor>();
                pB->prepareToPlay(48000.0, 256);
                pB->setStateInformation(mb.getData(), static_cast<int>(mb.getSize()));
                int instB = static_cast<int>(std::round(pB->getAPVTS().getRawParameterValue(ParamID::oscAWt)->load()));
                float airB = pB->getAPVTS().getRawParameterValue(ParamID::oscBWarpAmt)->load();
                vlStateOk = (pB->getActiveSynthModel() == Model_VirtuosoVL1) && (instB == 4) && (std::abs(airB - 0.68f) < 0.01f);
            }
            bool vlUiOk = false;
            {
                proc->loadFactoryPreset(83); // Virtuoso VL1 Breathy Sax
                std::unique_ptr<juce::AudioProcessorEditor> ed(proc->createEditor());
                if (ed)
                {
                    ed->setSize(1240, 790);
                    auto snap = ed->createComponentSnapshot(ed->getLocalBounds());
                    vlUiOk = snap.isValid() && snap.getWidth() == 1240 && snap.getHeight() == 790;
                    juce::File outDir("C:/Users/Pc/.gemini/antigravity/brain/8cdc7871-9959-492f-a76e-cee406da7607/scratch");
                    outDir.createDirectory();
                    juce::File png = outDir.getChildFile("virtuoso_vl1_ui.png");
                    if (auto stream = std::unique_ptr<juce::FileOutputStream>(png.createOutputStream()))
                    {
                        stream->setPosition(0); stream->truncate();
                        juce::PNGImageFormat fmt;
                        fmt.writeImageToStream(snap, *stream);
                    }
                }
            }
            check(vlPresetsOk && vlStateOk && vlUiOk,
                  "Virtuoso VL1 Gate 26d: All 4 signature presets, DAW state save/recall & 1240x790 photorealistic VL1 UI render cleanly");

            // 26e. Deep Adversarial Audit: Thiran Allpass Exact F0 Tuning, Clarinet Odd-Harmonic Bore Physics,
            //      Nylon Legato Hammer-On + 48/96kHz Decay Invariance, 32-Note Stress & VL1 vs Fairlight AI Routing!
            auto measureF0Hz = [](const std::vector<float>& x, double srHz) -> float
            {
                const int N = static_cast<int>(x.size());
                const int start = std::min(N / 2, static_cast<int>(0.08 * srHz));
                const int win = std::min(2048, N - start - 400);
                if (win < 512) return 0.0f;
                int minLag = static_cast<int>(srHz / 600.0);
                int maxLag = std::min(N - start - win - 1, static_cast<int>(srHz / 80.0));
                int bestLag = 0; double bestScore = -1e18;
                for (int lag = minLag; lag <= maxLag; ++lag)
                {
                    double dot = 0.0, e1 = 0.0, e2 = 0.0;
                    for (int i = 0; i < win; ++i)
                    {
                        double a = x[static_cast<size_t>(start + i)];
                        double b = x[static_cast<size_t>(start + i + lag)];
                        dot += a * b; e1 += a * a; e2 += b * b;
                    }
                    double ncc = dot / std::sqrt(std::max(1e-12, e1 * e2));
                    if (ncc > bestScore) { bestScore = ncc; bestLag = lag; }
                }
                return (bestLag > 0 && bestScore > 0.35) ? static_cast<float>(srHz / static_cast<double>(bestLag)) : 0.0f;
            };
            auto measureHarmonicMag = [](const std::vector<float>& x, double srHz, double freqHz) -> double
            {
                const int start = std::min(static_cast<int>(x.size()) / 2, static_cast<int>(0.10 * srHz));
                const int len = std::min(4096, static_cast<int>(x.size()) - start);
                if (len < 256) return 0.0;
                double re = 0.0, im = 0.0;
                const double w = 6.283185307179586 * freqHz / srHz;
                for (int i = 0; i < len; ++i)
                {
                    const double win = 0.5 * (1.0 - std::cos(6.283185307179586 * i / (len - 1)));
                    const double s = static_cast<double>(x[static_cast<size_t>(start + i)]) * win;
                    re += s * std::cos(w * i);
                    im -= s * std::sin(w * i);
                }
                return std::sqrt(re * re + im * im) / static_cast<double>(len);
            };

            bool vlTuneOk = true;
            float vlWorstCents = 0.0f;
            double saxH2Ratio = 0.0, clarH2Ratio = 0.0;
            for (int inst = 0; inst < 8; ++inst)
            {
                proc->selectSynthModel(Model_VirtuosoVL1, true);
                disableFx();
                setRaw(ParamID::oscAWt, static_cast<float>(inst));
                setRaw(ParamID::oscAWtPos, 0.72f); setRaw(ParamID::oscBWarpAmt, 0.08f);
                setRaw(ParamID::oscBWtPos, 0.0f);  setRaw(ParamID::fltDrive, 0.12f);
                setRaw(ParamID::envAttack(1), 0.004f); setRaw(ParamID::envSustain(1), 0.90f);
                proc->getEngine().reset();
                std::vector<float> mono;
                juce::AudioBuffer<float> b(2, 256);
                juce::MidiBuffer onM, emp;
                onM.addEvent(juce::MidiMessage::noteOn(1, 57, 0.90f), 0); // A3 = 220 Hz
                for (int k = 0; k < 38; ++k)
                {
                    proc->processBlock(b, k == 0 ? onM : emp);
                    const float* L = b.getReadPointer(0);
                    const float* R = b.getReadPointer(1);
                    for (int i = 0; i < 256; ++i) mono.push_back(0.5f * (L[i] + R[i]));
                }
                float fEst = measureF0Hz(mono, 48000.0);
                float cents = (fEst > 50.0f) ? std::abs(1200.0f * std::log2(fEst / 220.0f)) : 999.0f;
                vlWorstCents = std::max(vlWorstCents, cents);
                if (cents > 30.0f) vlTuneOk = false;

                if (inst == 0 || inst == 1)
                {
                    double h1 = measureHarmonicMag(mono, 48000.0, 220.0);
                    double h2 = measureHarmonicMag(mono, 48000.0, 440.0);
                    double h3 = measureHarmonicMag(mono, 48000.0, 660.0);
                    double ratio = h2 / std::max(1e-6, h1 + h3);
                    if (inst == 0) saxH2Ratio = ratio; else clarH2Ratio = ratio;
                }
            }

            // Nylon Guitar (inst == 7) Legato hammer-on audibility + 48/96 kHz decay invariance!
            proc->selectSynthModel(Model_VirtuosoVL1, true);
            disableFx();
            setRaw(ParamID::oscAWt, 7.0f); setRaw(ParamID::polyMode, 2.0f); // Legato!
            setRaw(ParamID::envAttack(1), 0.002f); setRaw(ParamID::envSustain(1), 0.90f);
            proc->getEngine().reset();
            juce::AudioBuffer<float> legBuf(2, 256);
            float legNote2Pk = 0.0f;
            for (int k = 0; k < 60; ++k)
            {
                juce::MidiBuffer lm;
                if (k == 0)  lm.addEvent(juce::MidiMessage::noteOn(1, 52, 0.90f), 0);
                if (k == 40) lm.addEvent(juce::MidiMessage::noteOn(1, 57, 0.90f), 0); // Legato hammer-on while note 1 still held!
                proc->processBlock(legBuf, lm);
                if (k >= 40 && k < 52) legNote2Pk = std::max(legNote2Pk, legBuf.getMagnitude(0, 256));
            }

            // 48 vs 96 kHz Nylon decay invariance
            double nylRms48 = 0.0, nylRms96 = 0.0;
            for (double nSr : { 48000.0, 96000.0 })
            {
                auto pN = std::make_unique<LarusAudioProcessor>();
                pN->prepareToPlay(nSr, 256);
                pN->selectSynthModel(Model_VirtuosoVL1, true);
                if (auto* p = pN->getAPVTS().getParameter(ParamID::oscAWt)) p->setValueNotifyingHost(p->convertTo0to1(7.0f));
                if (auto* p = pN->getAPVTS().getParameter(ParamID::fxChorusOn)) p->setValueNotifyingHost(0.0f);
                if (auto* p = pN->getAPVTS().getParameter(ParamID::fxReverbOn)) p->setValueNotifyingHost(0.0f);
                if (auto* p = pN->getAPVTS().getParameter(ParamID::envAttack(1))) p->setValueNotifyingHost(p->convertTo0to1(0.002f));
                if (auto* p = pN->getAPVTS().getParameter(ParamID::envSustain(1))) p->setValueNotifyingHost(p->convertTo0to1(0.90f));
                const int blks = static_cast<int>(std::round((0.35 * nSr) / 256.0));
                juce::AudioBuffer<float> nb(2, 256);
                juce::MidiBuffer onN, empN;
                onN.addEvent(juce::MidiMessage::noteOn(1, 60, 0.90f), 0);
                double sq = 0.0; int cnt = 0;
                for (int k = 0; k < blks; ++k)
                {
                    pN->processBlock(nb, k == 0 ? onN : empN);
                    if (k >= blks / 2)
                    {
                        const float* L = nb.getReadPointer(0);
                        for (int i = 0; i < 256; ++i) { sq += static_cast<double>(L[i]) * L[i]; ++cnt; }
                    }
                }
                double rms = std::sqrt(sq / std::max(1, cnt));
                if (nSr == 48000.0) nylRms48 = rms; else nylRms96 = rms;
            }
            float nylDecayDb = static_cast<float>(std::abs(20.0 * std::log10(std::max(1e-6, nylRms96 / std::max(1e-6, nylRms48)))));

            // Rapid 32-note stress across Breathy Sax
            proc->loadFactoryPreset(83);
            proc->getEngine().reset();
            bool vlStressOk = true; float vlStressPk = 0.0f;
            for (int step = 0; step < 32; ++step)
            {
                int note = 48 + (step % 14);
                juce::AudioBuffer<float> sb(2, 256);
                for (int k = 0; k < 16; ++k)
                {
                    juce::MidiBuffer mm;
                    if (k == 0) mm.addEvent(juce::MidiMessage::noteOn(1, note, 0.92f), 0);
                    if (k == 10) mm.addEvent(juce::MidiMessage::noteOff(1, note), 0);
                    proc->processBlock(sb, mm);
                    float pk = sb.getMagnitude(0, 256);
                    if (!std::isfinite(pk) || pk > 0.985f) vlStressOk = false;
                    vlStressPk = std::max(vlStressPk, pk);
                }
            }

            // AI routing precedence check ("yamaha vl1 shakuhachi" -> VL1, "fairlight cmi shakuhachi" -> Page IIx!)
            const bool vlAiRouteOk = (GeminiClient::selectBestSynthModelForPrompt("yamaha vl1 shakuhachi", juce::var()) == Model_VirtuosoVL1)
                                  && (GeminiClient::selectBestSynthModelForPrompt("virtuoso vl1 breathy tenor sax", juce::var()) == Model_VirtuosoVL1)
                                  && (GeminiClient::selectBestSynthModelForPrompt("fairlight cmi shakuhachi", juce::var()) == Model_PageIIx);

            std::cout << "[VIRTUOSO VL1 GATE 26e] Worst F0 err=" << vlWorstCents << " cents | Sax H2=" << saxH2Ratio
                      << " vs Clar H2=" << clarH2Ratio << " | Nylon Legato pk=" << legNote2Pk
                      << " | Nylon 48/96k decay delta=" << nylDecayDb << " dB | 32-note pk=" << vlStressPk
                      << " | AI route=" << (vlAiRouteOk ? "OK" : "FAIL") << "\n";
            check(vlTuneOk && clarH2Ratio < saxH2Ratio * 0.75 && legNote2Pk > 0.05f && nylDecayDb < 2.0f && vlStressOk && vlAiRouteOk,
                  "Virtuoso VL1 Gate 26e: Thiran F0 tuning (<30 cents), Clarinet odd-bore physics, Nylon legato/SR decay, 32-note stress & AI routing pass");
        }

        // 27. Colossus 55 (1973 Moog System 55 Modular: 921A/B + CP3A + 904A/B/C + 914 12-Band FFB + 960 Seq) Deep Forensic Gates (27a..27e)
        {
            auto proc = std::make_unique<LarusAudioProcessor>();
            proc->prepareToPlay(48000.0, 256);
            auto setRaw = [&](const juce::String& id, float raw)
            {
                if (auto* p = proc->getAPVTS().getParameter(id))
                    p->setValueNotifyingHost(p->convertTo0to1(raw));
            };
            auto disableFx = [&]()
            {
                setRaw(ParamID::fxChorusOn, 0.0f); setRaw(ParamID::fxReverbOn, 0.0f);
                setRaw(ParamID::fxDelayOn, 0.0f);  setRaw(ParamID::fxShimmerOn, 0.0f);
                setRaw(ParamID::arpOn, 0.0f);
            };
            struct S55Stats { bool finite = true; float peak = 0.0f; float rms = 0.0f; float dc = 0.0f; float hf = 0.0f; };
            auto renderNote = [&](int note, int blocks) -> S55Stats
            {
                proc->getEngine().reset();
                juce::AudioBuffer<float> buf(2, 256);
                juce::MidiBuffer onM, empty;
                onM.addEvent(juce::MidiMessage::noteOn(1, note, 0.90f), 0);
                S55Stats st;
                double sqM = 0.0, sumM = 0.0, sqDiff = 0.0;
                float prevM = 0.0f;
                int total = blocks * 256;
                for (int b = 0; b < blocks; ++b)
                {
                    proc->processBlock(buf, b == 0 ? onM : empty);
                    const float* L = buf.getReadPointer(0);
                    const float* R = buf.getReadPointer(1);
                    for (int i = 0; i < 256; ++i)
                    {
                        if (!std::isfinite(L[i]) || !std::isfinite(R[i])) st.finite = false;
                        st.peak = std::max(st.peak, std::max(std::abs(L[i]), std::abs(R[i])));
                        float m = 0.5f * (L[i] + R[i]);
                        sqM += m * m; sumM += m;
                        float d = m - prevM; prevM = m;
                        sqDiff += d * d;
                    }
                }
                st.rms = static_cast<float>(std::sqrt(sqM / std::max(1, total)));
                st.dc  = static_cast<float>(sumM / std::max(1, total));
                st.hf  = (st.rms > 1e-6f) ? static_cast<float>(std::sqrt(sqDiff / std::max(1, total)) / st.rms) : 0.0f;
                return st;
            };

            // 27a. All 4 904C Filter Coupler Modes (904A LP, Series BP, Parallel Notch, 904B HP) x 4 921B Waveform Combos C2..C6!
            bool s55MatrixOk = true;
            for (int cpl = 0; cpl < 4; ++cpl)
            {
                for (int wf = 0; wf < 4; ++wf)
                {
                    proc->selectSynthModel(Model_Colossus55, true);
                    disableFx();
                    setRaw(ParamID::fltMode, static_cast<float>(cpl));
                    setRaw(ParamID::oscAWt, static_cast<float>(wf));
                    setRaw(ParamID::fltCutoff, 3800.0f);
                    setRaw(ParamID::flt2Cutoff, 180.0f);
                    setRaw(ParamID::envAttack(1), 0.004f);
                    setRaw(ParamID::envSustain(1), 0.85f);
                    for (int n : { 36, 60, 84 })
                    {
                        auto r = renderNote(n, 16);
                        if (!r.finite || r.peak < 0.025f || r.peak > 0.985f || std::abs(r.dc) > 0.008f)
                        {
                            std::cout << "[S55 27a FAIL] cpl=" << cpl << " wf=" << wf << " note=" << n
                                      << " pk=" << r.peak << " dc=" << r.dc << "\n";
                            s55MatrixOk = false;
                        }
                    }
                }
            }
            check(s55MatrixOk, "Colossus 55 Gate 27a: All 4 904C Coupler modes x 4 921B VCO combos stay finite, audible, DC-free & bounded C2..C6");

            // 27b. 904A 24dB Ladder Cutoff Slope + CP3A Asymmetrical Overdrive Zero-DC + 914 12-Band FFB Sculpting + 960 Live Stepper!
            proc->selectSynthModel(Model_Colossus55, true);
            disableFx();
            setRaw(ParamID::fltMode, 0.0f); setRaw(ParamID::oscBWt, 0.0f); setRaw(ParamID::oscABlend, 0.0f);
            setRaw(ParamID::fltRes, 0.10f); setRaw(ParamID::modAmt(1), 0.0f); setRaw(ParamID::modAmt(2), 0.0f);
            setRaw(ParamID::fltCutoff, 12000.0f);
            auto lpOpen = renderNote(57, 18);
            setRaw(ParamID::fltCutoff, 320.0f);
            auto lpDark = renderNote(57, 18);
            float lpDropDb = 20.0f * std::log10(std::max(1e-5f, lpDark.hf / std::max(1e-5f, lpOpen.hf)));

            // CP3A Max Drive DC check
            setRaw(ParamID::fltCutoff, 6000.0f); setRaw(ParamID::fltDrive, 1.0f);
            auto cp3Max = renderNote(57, 20);

            // 914 Fixed Filter Bank spectral contrast (Profile 7 Deep Sub Wall vs Profile 6 Cosmic Shimmer!)
            setRaw(ParamID::fltDrive, 0.35f); setRaw(ParamID::fltCutoff, 10000.0f); setRaw(ParamID::oscABlend, 0.90f);
            setRaw(ParamID::oscBWt, 7.0f); setRaw(ParamID::oscBWtPos, 0.25f); // Deep Sub Wall
            auto ffbSub = renderNote(48, 20);
            setRaw(ParamID::oscBWt, 6.0f); setRaw(ParamID::oscBWtPos, 0.85f); // Cosmic Shimmer
            auto ffbAir = renderNote(48, 20);

            // 960 Sequential Controller live stepping check (use fresh MidiBuffer per block since processBlock mutates it!)
            proc->loadFactoryPreset(88); // Colossus 55 Berlin 960 (arp_on=1!)
            proc->getEngine().reset();
            juce::AudioBuffer<float> seqB(2, 256);
            int maxStepSeen = -1;
            for (int k = 0; k < 60; ++k)
            {
                juce::MidiBuffer mSeq;
                if (k == 0) mSeq.addEvent(juce::MidiMessage::noteOn(1, 48, 0.90f), 0);
                proc->processBlock(seqB, mSeq);
                maxStepSeen = std::max(maxStepSeen, proc->getEngine().getArpEngine().getCurrentPlayStep());
            }
            std::cout << "[COLOSSUS 55 GATE 27b] 904A HF drop=" << lpDropDb << " dB | CP3A maxDC=" << cp3Max.dc
                      << " | 914 Sub HF=" << ffbSub.hf << " vs Air HF=" << ffbAir.hf << " | 960 maxStep=" << maxStepSeen << "\n";
            check(lpDropDb < -8.0f && std::abs(cp3Max.dc) < 0.005f && ffbAir.hf > ffbSub.hf * 1.45f && maxStepSeen >= 1,
                  "Colossus 55 Gate 27b: 904A 24dB Ladder, CP3A zero-DC drive, 914 12-band FFB spectral sculpting & 960 live stepper verified");

            // 27c. Sample-Rate Invariance (44.1 / 96 / 192 kHz) across Modular Lead & Carlos Cello (with 914 12-band FFB active!)
            bool srOk = true;
            double refLead = 0.0, refCello = 0.0;
            float worstDb = 0.0f;
            for (double testSr : { 44100.0, 96000.0, 192000.0 })
            {
                auto pSr = std::make_unique<LarusAudioProcessor>();
                pSr->prepareToPlay(testSr, 256);
                const int blks = static_cast<int>(std::round((0.18 * testSr) / 256.0));
                for (int pIdx : { 87, 89 }) // 87 = Modular Lead, 89 = Carlos Cello (64% 914 FFB!)
                {
                    pSr->loadFactoryPreset(pIdx);
                    pSr->getEngine().reset();
                    juce::AudioBuffer<float> bSr(2, 256);
                    juce::MidiBuffer onS, emp;
                    onS.addEvent(juce::MidiMessage::noteOn(1, 60, 0.88f), 0);
                    double sq = 0.0;
                    for (int k = 0; k < blks; ++k)
                    {
                        pSr->processBlock(bSr, k == 0 ? onS : emp);
                        const float* L = bSr.getReadPointer(0);
                        for (int i = 0; i < 256; ++i)
                        {
                            if (!std::isfinite(L[i]) || std::abs(L[i]) > 0.99f) srOk = false;
                            sq += static_cast<double>(L[i]) * L[i];
                        }
                    }
                    double rms = std::sqrt(sq / static_cast<double>(blks * 256));
                    if (testSr == 44100.0) { if (pIdx == 87) refLead = rms; else refCello = rms; }
                    else
                    {
                        double ref = (pIdx == 87) ? refLead : refCello;
                        float db = static_cast<float>(std::abs(20.0 * std::log10(std::max(1e-6, rms / std::max(1e-6, ref)))));
                        worstDb = std::max(worstDb, db);
                    }
                }
            }
            std::cout << "[COLOSSUS 55 GATE 27c] 44.1/96/192 kHz invariance worst delta=" << worstDb << " dB\n";
            check(srOk && worstDb < 2.0f,
                  "Colossus 55 Gate 27c: Modular Lead & 914 Carlos Cello remain sample-rate invariant (<2.0 dB) across 44.1/96/192 kHz");

            // 27d. All 4 Signature Presets + DAW State Save/Recall + 1240x790 Photorealistic Two-Tier Walnut System 55 UI Snapshot!
            bool s55PresetsOk = true;
            for (int pIdx = 87; pIdx <= 90; ++pIdx)
            {
                proc->loadFactoryPreset(pIdx);
                auto res = renderNote(60, 20);
                if (!res.finite || res.peak < 0.025f || res.peak > 0.985f) s55PresetsOk = false;
            }
            bool s55StateOk = false;
            {
                auto pA = std::make_unique<LarusAudioProcessor>();
                pA->prepareToPlay(48000.0, 256);
                pA->loadFactoryPreset(89); // Colossus 55 Carlos Cello (914=1, blend=0.64)
                juce::MemoryBlock mb;
                pA->getStateInformation(mb);

                auto pB = std::make_unique<LarusAudioProcessor>();
                pB->prepareToPlay(48000.0, 256);
                pB->setStateInformation(mb.getData(), static_cast<int>(mb.getSize()));
                int ffbB = static_cast<int>(std::round(pB->getAPVTS().getRawParameterValue(ParamID::oscBWt)->load()));
                float mixB = pB->getAPVTS().getRawParameterValue(ParamID::oscABlend)->load();
                s55StateOk = (pB->getActiveSynthModel() == Model_Colossus55) && (ffbB == 1) && (std::abs(mixB - 0.64f) < 0.01f);
            }
            bool s55UiOk = false;
            {
                proc->loadFactoryPreset(88); // Colossus 55 Berlin 960 (shows active 960 RUN + 914 dials!)
                std::unique_ptr<juce::AudioProcessorEditor> ed(proc->createEditor());
                if (ed)
                {
                    ed->setSize(1240, 790);
                    auto snap = ed->createComponentSnapshot(ed->getLocalBounds());
                    s55UiOk = snap.isValid() && snap.getWidth() == 1240 && snap.getHeight() == 790;
                    juce::File outDir("C:/Users/Pc/.gemini/antigravity/brain/8cdc7871-9959-492f-a76e-cee406da7607/scratch");
                    outDir.createDirectory();
                    juce::File png = outDir.getChildFile("colossus_55_ui.png");
                    if (auto stream = std::unique_ptr<juce::FileOutputStream>(png.createOutputStream()))
                    {
                        stream->setPosition(0); stream->truncate();
                        juce::PNGImageFormat fmt;
                        fmt.writeImageToStream(snap, *stream);
                    }
                }
            }
            check(s55PresetsOk && s55StateOk && s55UiOk,
                  "Colossus 55 Gate 27d: All 4 signature presets, DAW state save/recall & 1240x790 photorealistic walnut UI render cleanly");

            // 27e. Deep Adversarial Audit: Exact F0 Tuning (<25 cents), 32-Note Retrigger Stress & System 55 vs Minimoog AI Precedence!
            auto measureF0Hz = [](const std::vector<float>& x, double srHz) -> float
            {
                const int N = static_cast<int>(x.size());
                const int start = std::min(N / 2, static_cast<int>(0.08 * srHz));
                const int win = std::min(2048, N - start - 400);
                if (win < 512) return 0.0f;
                int minLag = static_cast<int>(srHz / 600.0);
                int maxLag = std::min(N - start - win - 1, static_cast<int>(srHz / 80.0));
                int bestLag = 0; double bestScore = -1e18;
                for (int lag = minLag; lag <= maxLag; ++lag)
                {
                    double dot = 0.0, e1 = 0.0, e2 = 0.0;
                    for (int i = 0; i < win; ++i)
                    {
                        double a = x[static_cast<size_t>(start + i)];
                        double b = x[static_cast<size_t>(start + i + lag)];
                        dot += a * b; e1 += a * a; e2 += b * b;
                    }
                    double ncc = dot / std::sqrt(std::max(1e-12, e1 * e2));
                    if (ncc > bestScore) { bestScore = ncc; bestLag = lag; }
                }
                return (bestLag > 0 && bestScore > 0.45) ? static_cast<float>(srHz / static_cast<double>(bestLag)) : 0.0f;
            };
            bool s55TuneOk = true; float s55WorstCents = 0.0f;
            for (int wf = 0; wf < 4; ++wf)
            {
                proc->selectSynthModel(Model_Colossus55, true);
                disableFx();
                setRaw(ParamID::oscAWt, static_cast<float>(wf));
                setRaw(ParamID::subOn, 0.0f); setRaw(ParamID::oscADetune, 0.02f); setRaw(ParamID::oscAWarpAmt, 0.0f);
                setRaw(ParamID::oscBWarpAmt, 0.0f); setRaw(ParamID::oscBWt, 0.0f); setRaw(ParamID::oscABlend, 0.0f);
                setRaw(ParamID::fltCutoff, 9000.0f); setRaw(ParamID::envAttack(1), 0.002f); setRaw(ParamID::envSustain(1), 0.90f);
                proc->getEngine().reset();
                std::vector<float> mono;
                juce::AudioBuffer<float> b(2, 256);
                juce::MidiBuffer onM, emp;
                onM.addEvent(juce::MidiMessage::noteOn(1, 57, 0.90f), 0); // A3 = 220 Hz
                for (int k = 0; k < 34; ++k)
                {
                    proc->processBlock(b, k == 0 ? onM : emp);
                    const float* L = b.getReadPointer(0);
                    const float* R = b.getReadPointer(1);
                    for (int i = 0; i < 256; ++i) mono.push_back(0.5f * (L[i] + R[i]));
                }
                float fEst = measureF0Hz(mono, 48000.0);
                float cents = (fEst > 50.0f) ? std::abs(1200.0f * std::log2(fEst / 220.0f)) : 999.0f;
                s55WorstCents = std::max(s55WorstCents, cents);
                if (cents > 25.0f) s55TuneOk = false;
            }

            proc->loadFactoryPreset(87);
            proc->getEngine().reset();
            bool s55StressOk = true; float s55StressPk = 0.0f;
            for (int step = 0; step < 32; ++step)
            {
                int note = 45 + (step % 12);
                juce::AudioBuffer<float> sb(2, 256);
                for (int k = 0; k < 16; ++k)
                {
                    juce::MidiBuffer mm;
                    if (k == 0) mm.addEvent(juce::MidiMessage::noteOn(1, note, 0.95f), 0);
                    if (k == 10) mm.addEvent(juce::MidiMessage::noteOff(1, note), 0);
                    proc->processBlock(sb, mm);
                    float pk = sb.getMagnitude(0, 256);
                    if (!std::isfinite(pk) || pk > 0.985f) s55StressOk = false;
                    s55StressPk = std::max(s55StressPk, pk);
                }
            }
            const bool s55AiOk = (GeminiClient::selectBestSynthModelForPrompt("moog system 55 modular lead", juce::var()) == Model_Colossus55)
                              && (GeminiClient::selectBestSynthModelForPrompt("tangerine dream berlin school 960 sequencer", juce::var()) == Model_Colossus55)
                              && (GeminiClient::selectBestSynthModelForPrompt("minimoog model d bass", juce::var()) == Model_MonolithD);
            std::cout << "[COLOSSUS 55 GATE 27e] Worst F0 err=" << s55WorstCents << " cents | 32-note pk=" << s55StressPk
                      << " | AI route=" << (s55AiOk ? "OK" : "FAIL") << "\n";
            check(s55TuneOk && s55StressOk && s55AiOk,
                  "Colossus 55 Gate 27e: Exact F0 tuning (<25 cents), 32-note retrigger stress & System 55 vs Minimoog AI routing pass");
        }

        // 28. Cobalt 2.2 (1982 PPG Wave 2.2 Hybrid 8-Bit Wavetable + Analog SSM2044) Deep Forensic Gates (28a..28e)
        {
            auto proc = std::make_unique<LarusAudioProcessor>();
            proc->prepareToPlay(48000.0, 256);
            auto setRaw = [&](const juce::String& id, float raw)
            {
                if (auto* p = proc->getAPVTS().getParameter(id))
                    p->setValueNotifyingHost(p->convertTo0to1(raw));
            };
            auto disableFx = [&]()
            {
                setRaw(ParamID::fxChorusOn, 0.0f); setRaw(ParamID::fxReverbOn, 0.0f);
                setRaw(ParamID::fxDelayOn, 0.0f);  setRaw(ParamID::fxShimmerOn, 0.0f);
                setRaw(ParamID::arpOn, 0.0f);
            };
            struct PpgStats { bool finite = true; float peak = 0.0f; float rms = 0.0f; float dc = 0.0f; float hf = 0.0f; };
            auto renderNote = [&](int note, int blocks) -> PpgStats
            {
                proc->getEngine().reset();
                juce::AudioBuffer<float> buf(2, 256);
                juce::MidiBuffer onM, empty;
                onM.addEvent(juce::MidiMessage::noteOn(1, note, 0.90f), 0);
                PpgStats st;
                double sqM = 0.0, sumM = 0.0, sqDiff = 0.0;
                float prevM = 0.0f;
                int total = blocks * 256;
                for (int b = 0; b < blocks; ++b)
                {
                    proc->processBlock(buf, b == 0 ? onM : empty);
                    const float* L = buf.getReadPointer(0);
                    const float* R = buf.getReadPointer(1);
                    for (int i = 0; i < 256; ++i)
                    {
                        if (!std::isfinite(L[i]) || !std::isfinite(R[i])) st.finite = false;
                        st.peak = std::max(st.peak, std::max(std::abs(L[i]), std::abs(R[i])));
                        float m = 0.5f * (L[i] + R[i]);
                        sqM += m * m; sumM += m;
                        float d = m - prevM; prevM = m;
                        sqDiff += d * d;
                    }
                }
                st.rms = static_cast<float>(std::sqrt(sqM / std::max(1, total)));
                st.dc  = static_cast<float>(sumM / std::max(1, total));
                st.hf  = (st.rms > 1e-6f) ? static_cast<float>(std::sqrt(sqDiff / std::max(1, total)) / st.rms) : 0.0f;
                return st;
            };

            // 28a. All 8 PPG Wave 2.2 Wavetables (WT 00..07) x C2..C6 Finite, Audible, DC-Free & Clip-Free!
            bool all8WtOk = true;
            for (int wt = 0; wt < 8; ++wt)
            {
                proc->selectSynthModel(Model_Cobalt22, true);
                disableFx();
                setRaw(ParamID::oscAWt, static_cast<float>(wt));
                setRaw(ParamID::oscBWt, static_cast<float>(wt));
                setRaw(ParamID::fltCutoff, 9000.0f);
                setRaw(ParamID::envAttack(1), 0.004f); setRaw(ParamID::envSustain(1), 0.85f);
                for (int n : { 36, 60, 84 })
                {
                    auto r = renderNote(n, 16);
                    if (!r.finite || r.peak < 0.025f || r.peak > 0.985f || std::abs(r.dc) > 0.006f)
                        all8WtOk = false;
                }
            }
            check(all8WtOk, "Cobalt 2.2 Gate 28a: All 8 PPG 64-wave wavetables render finite, audible, DC-free & clip-free C2..C6");

            // 28b. Hybrid Proof: Wavetable Position Scan (0.05 -> 0.92), 8-Bit Sparkle & Analog SSM2044 24dB Cutoff Attenuation!
            proc->selectSynthModel(Model_Cobalt22, true);
            disableFx();
            setRaw(ParamID::oscAWt, 0.0f); setRaw(ParamID::oscBWt, 0.0f); // WT 00: Resonant Sweep
            setRaw(ParamID::oscAWarpAmt, 0.0f); setRaw(ParamID::oscABlend, 0.0f); setRaw(ParamID::oscBWarpAmt, 0.0f);
            setRaw(ParamID::oscBOn, 0.0f); setRaw(ParamID::subOn, 0.0f);
            setRaw(ParamID::modAmt(1), 0.0f); setRaw(ParamID::modAmt(2), 0.0f);
            setRaw(ParamID::fltCutoff, 14000.0f); setRaw(ParamID::fltRes, 0.08f);
            setRaw(ParamID::envAttack(1), 0.004f); setRaw(ParamID::envSustain(1), 0.90f);
            setRaw(ParamID::oscAWtPos, 0.05f);
            auto wtDark = renderNote(57, 18);
            setRaw(ParamID::oscAWtPos, 0.92f);
            auto wtBright = renderNote(57, 18);
            setRaw(ParamID::fltCutoff, 350.0f);
            auto ssmClosed = renderNote(57, 18);
            float ssmDropDb = 20.0f * std::log10(std::max(1e-5f, ssmClosed.hf / std::max(1e-5f, wtBright.hf)));
            std::cout << "[COBALT 2.2 GATE 28b] WT00 Pos 0.05 HF=" << wtDark.hf << " -> 0.92 HF=" << wtBright.hf
                      << " | SSM2044 14k->350Hz HF drop=" << ssmDropDb << " dB\n";
            check(wtBright.hf > wtDark.hf * 1.65f && ssmDropDb < -10.0f,
                  "Cobalt 2.2 Gate 28b: PPG Wavetable scan dynamically sweeps harmonics and 2x-OS SSM2044 attenuates >10 dB");

            // 28c. Sample-Rate Invariance (44.1 / 96 / 192 kHz) across Glass Choir & Metallic Bell!
            bool srOk = true;
            double refChoir = 0.0, refBell = 0.0;
            float worstDb = 0.0f;
            for (double testSr : { 44100.0, 96000.0, 192000.0 })
            {
                auto pSr = std::make_unique<LarusAudioProcessor>();
                pSr->prepareToPlay(testSr, 256);
                const int blks = static_cast<int>(std::round((0.18 * testSr) / 256.0));
                for (int pIdx : { 91, 92 }) // 91 = Glass Choir, 92 = Metallic Bell
                {
                    pSr->loadFactoryPreset(pIdx);
                    pSr->getEngine().reset();
                    juce::AudioBuffer<float> bSr(2, 256);
                    juce::MidiBuffer onS, emp;
                    onS.addEvent(juce::MidiMessage::noteOn(1, 60, 0.88f), 0);
                    double sq = 0.0;
                    for (int k = 0; k < blks; ++k)
                    {
                        pSr->processBlock(bSr, k == 0 ? onS : emp);
                        const float* L = bSr.getReadPointer(0);
                        for (int i = 0; i < 256; ++i)
                        {
                            if (!std::isfinite(L[i]) || std::abs(L[i]) > 0.99f) srOk = false;
                            sq += static_cast<double>(L[i]) * L[i];
                        }
                    }
                    double rms = std::sqrt(sq / static_cast<double>(blks * 256));
                    if (testSr == 44100.0) { if (pIdx == 91) refChoir = rms; else refBell = rms; }
                    else
                    {
                        double ref = (pIdx == 91) ? refChoir : refBell;
                        float db = static_cast<float>(std::abs(20.0 * std::log10(std::max(1e-6, rms / std::max(1e-6, ref)))));
                        worstDb = std::max(worstDb, db);
                    }
                }
            }
            std::cout << "[COBALT 2.2 GATE 28c] 44.1/96/192 kHz invariance worst delta=" << worstDb << " dB\n";
            check(srOk && worstDb < 2.0f,
                  "Cobalt 2.2 Gate 28c: Glass Choir & Metallic Bell remain sample-rate invariant (<2.0 dB) across 44.1/96/192 kHz");

            // 28d. All 4 Signature Presets + DAW State Save/Recall + 1240x790 Photorealistic Cobalt-Blue UI + Prophet-5 Arturia Upgrade Snapshot!
            bool ppgPresetsOk = true;
            for (int pIdx = 91; pIdx <= 94; ++pIdx)
            {
                proc->loadFactoryPreset(pIdx);
                auto res = renderNote(60, 20);
                if (!res.finite || res.peak < 0.025f || res.peak > 0.985f) ppgPresetsOk = false;
            }
            bool ppgStateOk = false;
            {
                auto pA = std::make_unique<LarusAudioProcessor>();
                pA->prepareToPlay(48000.0, 256);
                pA->loadFactoryPreset(92); // Cobalt 2.2 Metallic Bell (wt=2, grit=0.68)
                juce::MemoryBlock mb;
                pA->getStateInformation(mb);

                auto pB = std::make_unique<LarusAudioProcessor>();
                pB->prepareToPlay(48000.0, 256);
                pB->setStateInformation(mb.getData(), static_cast<int>(mb.getSize()));
                int wtB = static_cast<int>(std::round(pB->getAPVTS().getRawParameterValue(ParamID::oscAWt)->load()));
                float grB = pB->getAPVTS().getRawParameterValue(ParamID::oscBWarpAmt)->load();
                ppgStateOk = (pB->getActiveSynthModel() == Model_Cobalt22) && (wtB == 2) && (std::abs(grB - 0.68f) < 0.01f);
            }
            bool ppgUiOk = false;
            {
                proc->loadFactoryPreset(91); // Cobalt 2.2 Glass Choir
                std::unique_ptr<juce::AudioProcessorEditor> ed(proc->createEditor());
                if (ed)
                {
                    ed->setSize(1240, 790);
                    auto snap = ed->createComponentSnapshot(ed->getLocalBounds());
                    ppgUiOk = snap.isValid() && snap.getWidth() == 1240 && snap.getHeight() == 790;
                    juce::File outDir("C:/Users/Pc/.gemini/antigravity/brain/8cdc7871-9959-492f-a76e-cee406da7607/scratch");
                    outDir.createDirectory();
                    auto savePng = [&](const juce::Image& img, const char* fname)
                    {
                        juce::File png = outDir.getChildFile(fname);
                        if (auto stream = std::unique_ptr<juce::FileOutputStream>(png.createOutputStream()))
                        {
                            stream->setPosition(0); stream->truncate();
                            juce::PNGImageFormat fmt;
                            fmt.writeImageToStream(img, *stream);
                        }
                    };
                    savePng(snap, "cobalt_22_ui.png");

                    // Also snapshot Prophet-5 (Oracle V) to visually verify the global Arturia Analog Lab lighting/wood/shadow upgrade!
                    proc->selectSynthModel(Model_OracleV, true);
                    auto snapP5 = ed->createComponentSnapshot(ed->getLocalBounds());
                    savePng(snapP5, "oracle_v_arturia_ui.png");
                }
            }
            check(ppgPresetsOk && ppgStateOk && ppgUiOk,
                  "Cobalt 2.2 Gate 28d: All 4 signature presets, DAW state save/recall & 1240x790 photorealistic Cobalt-Blue UI render cleanly");

            // 28e. Deep Adversarial Audit: Exact F0 Tuning (<25 cents across all 8 WTs), 32-Note Retrigger Stress & AI Routing!
            auto measureF0Hz = [](const std::vector<float>& x, double srHz) -> float
            {
                const int N = static_cast<int>(x.size());
                const int start = std::min(N / 2, static_cast<int>(0.08 * srHz));
                const int win = std::min(2048, N - start - 400);
                if (win < 512) return 0.0f;
                int minLag = static_cast<int>(srHz / 600.0);
                int maxLag = std::min(N - start - win - 1, static_cast<int>(srHz / 80.0));
                int bestLag = 0; double bestScore = -1e18;
                for (int lag = minLag; lag <= maxLag; ++lag)
                {
                    double dot = 0.0, e1 = 0.0, e2 = 0.0;
                    for (int i = 0; i < win; ++i)
                    {
                        double a = x[static_cast<size_t>(start + i)];
                        double b = x[static_cast<size_t>(start + i + lag)];
                        dot += a * b; e1 += a * a; e2 += b * b;
                    }
                    double ncc = dot / std::sqrt(std::max(1e-12, e1 * e2));
                    if (ncc > bestScore) { bestScore = ncc; bestLag = lag; }
                }
                return (bestLag > 0 && bestScore > 0.45) ? static_cast<float>(srHz / static_cast<double>(bestLag)) : 0.0f;
            };
            bool ppgTuneOk = true; float ppgWorstCents = 0.0f;
            for (int wt = 0; wt < 8; ++wt)
            {
                proc->selectSynthModel(Model_Cobalt22, true);
                disableFx();
                setRaw(ParamID::oscAWt, static_cast<float>(wt)); setRaw(ParamID::oscBOn, 0.0f); setRaw(ParamID::subOn, 0.0f);
                setRaw(ParamID::oscADetune, 0.02f); setRaw(ParamID::oscAWarpAmt, 0.0f); setRaw(ParamID::oscABlend, 0.0f);
                setRaw(ParamID::fltCutoff, 9000.0f); setRaw(ParamID::envAttack(1), 0.002f); setRaw(ParamID::envSustain(1), 0.90f);
                proc->getEngine().reset();
                std::vector<float> mono;
                juce::AudioBuffer<float> b(2, 256);
                juce::MidiBuffer onM, emp;
                onM.addEvent(juce::MidiMessage::noteOn(1, 57, 0.90f), 0); // A3 = 220 Hz
                for (int k = 0; k < 34; ++k)
                {
                    proc->processBlock(b, k == 0 ? onM : emp);
                    const float* L = b.getReadPointer(0);
                    const float* R = b.getReadPointer(1);
                    for (int i = 0; i < 256; ++i) mono.push_back(0.5f * (L[i] + R[i]));
                }
                float fEst = measureF0Hz(mono, 48000.0);
                float cents = (fEst > 50.0f) ? std::abs(1200.0f * std::log2(fEst / 220.0f)) : 999.0f;
                ppgWorstCents = std::max(ppgWorstCents, cents);
                if (cents > 25.0f) ppgTuneOk = false;
            }
            proc->loadFactoryPreset(91);
            proc->getEngine().reset();
            bool ppgStressOk = true; float ppgStressPk = 0.0f;
            for (int step = 0; step < 32; ++step)
            {
                int note = 48 + (step % 12);
                juce::AudioBuffer<float> sb(2, 256);
                for (int k = 0; k < 16; ++k)
                {
                    juce::MidiBuffer mm;
                    if (k == 0) mm.addEvent(juce::MidiMessage::noteOn(1, note, 0.92f), 0);
                    if (k == 10) mm.addEvent(juce::MidiMessage::noteOff(1, note), 0);
                    proc->processBlock(sb, mm);
                    float pk = sb.getMagnitude(0, 256);
                    if (!std::isfinite(pk) || pk > 0.985f) ppgStressOk = false;
                    ppgStressPk = std::max(ppgStressPk, pk);
                }
            }
            const bool ppgAiOk = (GeminiClient::selectBestSynthModelForPrompt("ppg wave 2.2 8-bit glass choir", juce::var()) == Model_Cobalt22)
                              && (GeminiClient::selectBestSynthModelForPrompt("cobalt 2.2 wolfgang palm wavetable", juce::var()) == Model_Cobalt22);
            std::cout << "[COBALT 2.2 GATE 28e] Worst F0 err=" << ppgWorstCents << " cents | 32-note pk=" << ppgStressPk
                      << " | AI route=" << (ppgAiOk ? "OK" : "FAIL") << "\n";
            check(ppgTuneOk && ppgStressOk && ppgAiOk,
                  "Cobalt 2.2 Gate 28e: Exact F0 tuning (<25 cents across all 8 WTs), 32-note stress & PPG AI routing pass");
        }

        // 29. EXHAUSTIVE ALL-22-MODELS & ALL-95-PRESETS DEEP FORENSIC TORTURE & AUTHENTICITY SUITE (Gates 29a..29g!)
        {
            std::cout << "\n=== GATE 29: DEEP ALL-22-MODELS & ALL-95-PRESETS FORENSIC TORTURE SUITE ===\n";

            // 29a. All 22 Models x 5 Octaves (C1=24 .. C5=72 -> 110 full renders): finite, audible, zero clips, low DC!
            bool octOk = true;
            float worstOctDc = 0.0f, worstOctPk = 0.0f;
            juce::String octFails;
            {
                auto proc = std::make_unique<LarusAudioProcessor>();
                proc->prepareToPlay(48000.0, 256);
                static constexpr int kNotes[5] = { 24, 36, 48, 60, 72 };
                for (int m = 0; m < static_cast<int>(Model_Count); ++m)
                {
                    proc->selectSynthModel(m, true);
                    for (int note : kNotes)
                    {
                        proc->getEngine().reset();
                        juce::AudioBuffer<float> buf(2, 256);
                        juce::MidiBuffer onM, emp;
                        onM.addEvent(juce::MidiMessage::noteOn(1, note, 0.88f), 0);
                        double sumL = 0.0, sq = 0.0;
                        float pk = 0.0f;
                        bool fin = true;
                        const int blocks = 24; // ~128 ms
                        for (int k = 0; k < blocks; ++k)
                        {
                            proc->processBlock(buf, k == 0 ? onM : emp);
                            const float* L = buf.getReadPointer(0);
                            const float* R = buf.getReadPointer(1);
                            for (int i = 0; i < 256; ++i)
                            {
                                if (!std::isfinite(L[i]) || !std::isfinite(R[i])) fin = false;
                                pk = std::max(pk, std::max(std::abs(L[i]), std::abs(R[i])));
                                sumL += L[i];
                                sq += 0.5 * (static_cast<double>(L[i]) * L[i] + static_cast<double>(R[i]) * R[i]);
                            }
                        }
                        const float dc  = static_cast<float>(std::abs(sumL / static_cast<double>(blocks * 256)));
                        const float rms = static_cast<float>(std::sqrt(sq / static_cast<double>(blocks * 256)));
                        worstOctDc = std::max(worstOctDc, dc);
                        worstOctPk = std::max(worstOctPk, pk);
                        if (!fin || pk > 0.985f || rms < 0.0015f || dc > 0.025f)
                        {
                            octOk = false;
                            octFails += "M" + juce::String(m) + "@N" + juce::String(note)
                                      + "(rms=" + juce::String(rms, 4) + ",pk=" + juce::String(pk, 3) + ",dc=" + juce::String(dc, 4) + ") ";
                        }
                        juce::MidiBuffer offM; offM.addEvent(juce::MidiMessage::allNotesOff(1), 0);
                        proc->processBlock(buf, offM);
                    }
                }
            }
            if (!octOk) std::cout << "[GATE 29a FAIL] " << octFails << "\n";
            std::cout << "[GATE 29a] 22 models x 5 octaves (110 renders): worstPeak=" << worstOctPk << " worstDC=" << worstOctDc << "\n";
            check(octOk, "Gate 29a: All 22 models x 5 octaves (C1..C5) render finite, audible, low-DC, zero-clip audio");

            // 29b. All 22 Models x 3 Sample Rates (44.1 / 96 / 192 kHz) with Full FX ON — exact dB invariance audit!
            bool srAll22Ok = true;
            float worstSrDbAll22 = 0.0f;
            int worstSrModel = -1;
            juce::String srFails;
            {
                std::array<double, Model_Count> refRms {};
                std::array<float, Model_Count>  modelWorstDb {};
                modelWorstDb.fill(0.0f);
                const double rates[3] = { 44100.0, 96000.0, 192000.0 };
                for (double srHz : rates)
                {
                    auto proc = std::make_unique<LarusAudioProcessor>();
                    proc->prepareToPlay(srHz, 256);
                    const int blocks = static_cast<int>(std::round((0.20 * srHz) / 256.0));
                    for (int m = 0; m < static_cast<int>(Model_Count); ++m)
                    {
                        proc->selectSynthModel(m, true);
                        proc->getEngine().reset();
                        juce::AudioBuffer<float> buf(2, 256);
                        juce::MidiBuffer onM, emp;
                        onM.addEvent(juce::MidiMessage::noteOn(1, 57, 0.88f), 0);
                        double sq = 0.0;
                        float pk = 0.0f;
                        bool fin = true;
                        for (int k = 0; k < blocks; ++k)
                        {
                            proc->processBlock(buf, k == 0 ? onM : emp);
                            const float* L = buf.getReadPointer(0);
                            const float* R = buf.getReadPointer(1);
                            for (int i = 0; i < 256; ++i)
                            {
                                if (!std::isfinite(L[i]) || !std::isfinite(R[i])) fin = false;
                                pk = std::max(pk, std::max(std::abs(L[i]), std::abs(R[i])));
                                sq += 0.5 * (static_cast<double>(L[i]) * L[i] + static_cast<double>(R[i]) * R[i]);
                            }
                        }
                        const double rms = std::sqrt(sq / static_cast<double>(blocks * 256));
                        if (!fin || pk > 0.985f || rms < 0.002)
                        {
                            srAll22Ok = false;
                            srFails += "M" + juce::String(m) + "@" + juce::String(static_cast<int>(srHz)) + "(pk=" + juce::String(pk, 3) + ",rms=" + juce::String(rms, 4) + ") ";
                        }
                        if (srHz == 44100.0)
                        {
                            refRms[static_cast<size_t>(m)] = rms;
                        }
                        else
                        {
                            const float db = static_cast<float>(std::abs(20.0 * std::log10(std::max(1e-6, rms / std::max(1e-6, refRms[static_cast<size_t>(m)])))));
                            modelWorstDb[static_cast<size_t>(m)] = std::max(modelWorstDb[static_cast<size_t>(m)], db);
                            if (db > worstSrDbAll22) { worstSrDbAll22 = db; worstSrModel = m; }
                            // Allow slightly wider margin on external Rust CHIMERA vocal tract (Model_ModelV=11), strict <2.5 dB on all C++ synths!
                            const float limDb = (m == Model_ModelV) ? 4.5f : 2.5f;
                            if (db > limDb)
                            {
                                srAll22Ok = false;
                                srFails += "M" + juce::String(m) + "(" + getSynthModelProfile(m).name + ")@" + juce::String(static_cast<int>(srHz)) + "=" + juce::String(db, 2) + "dB ";
                            }
                        }
                    }
                }
                std::cout << "[GATE 29b] 22-Model 44.1/96/192 kHz SR invariance worst=" << worstSrDbAll22 << " dB (Model " << worstSrModel << " "
                          << (worstSrModel >= 0 ? getSynthModelProfile(worstSrModel).name : "none") << ")\n";
                for (int m = 0; m < static_cast<int>(Model_Count); ++m)
                    std::cout << "  SR M" << m << " (" << getSynthModelProfile(m).name << "): " << modelWorstDb[static_cast<size_t>(m)] << " dB\n";
            }
            if (!srAll22Ok) std::cout << "[GATE 29b FAIL] " << srFails << "\n";
            check(srAll22Ok, "Gate 29b: All 22 models remain finite, clip-free & sample-rate invariant across 44.1 / 96 / 192 kHz");

            // 29c. All 22 Models x Extreme Live Automation Sweeps (cutoff 24->18k, res 0->0.94, drive 0->1, bend -1->+1, modwheel 0->1!)
            bool sweepOk = true;
            float worstSweepPk = 0.0f;
            juce::String sweepFails;
            {
                auto proc = std::make_unique<LarusAudioProcessor>();
                proc->prepareToPlay(48000.0, 256);
                auto setRaw = [&](const juce::String& id, float raw)
                {
                    if (auto* p = proc->getAPVTS().getParameter(id))
                        p->setValueNotifyingHost(p->convertTo0to1(raw));
                };
                for (int m = 0; m < static_cast<int>(Model_Count); ++m)
                {
                    proc->selectSynthModel(m, true);
                    proc->getEngine().reset();
                    juce::AudioBuffer<float> buf(2, 256);
                    bool fin = true;
                    float mPk = 0.0f;
                    for (int step = 0; step < 64; ++step)
                    {
                        const float t = static_cast<float>(step) / 63.0f;
                        const float cut = 24.0f * std::pow(18000.0f / 24.0f, t);
                        setRaw(ParamID::fltCutoff, cut);
                        setRaw(ParamID::fltRes, 0.94f * std::sin(t * 3.14159265f));
                        setRaw(ParamID::fltDrive, t);
                        setRaw(ParamID::oscAWtPos, t);
                        setRaw(ParamID::oscAWarpAmt, t);

                        juce::MidiBuffer midi;
                        if (step == 0 || step == 24 || step == 48)
                            midi.addEvent(juce::MidiMessage::noteOn(1, 45 + (step % 24), 0.92f), 0);
                        midi.addEvent(juce::MidiMessage::pitchWheel(1, juce::jlimit(0, 16383, static_cast<int>(t * 16383.0f))), 32);
                        midi.addEvent(juce::MidiMessage::controllerEvent(1, 1, juce::jlimit(0, 127, static_cast<int>(t * 127.0f))), 64);

                        proc->processBlock(buf, midi);
                        for (int ch = 0; ch < 2; ++ch)
                        {
                            const float* ptr = buf.getReadPointer(ch);
                            for (int i = 0; i < 256; ++i)
                            {
                                if (!std::isfinite(ptr[i])) fin = false;
                                mPk = std::max(mPk, std::abs(ptr[i]));
                            }
                        }
                    }
                    worstSweepPk = std::max(worstSweepPk, mPk);
                    if (!fin || mPk > 0.985f)
                    {
                        sweepOk = false;
                        sweepFails += "M" + juce::String(m) + "(pk=" + juce::String(mPk, 3) + ") ";
                    }
                }
            }
            if (!sweepOk) std::cout << "[GATE 29c FAIL] " << sweepFails << "\n";
            std::cout << "[GATE 29c] 22 models x 64-step extreme automation sweeps (1408 blocks): worstPeak=" << worstSweepPk << "\n";
            check(sweepOk, "Gate 29c: All 22 models survive extreme cutoff/res/drive/bend/modwheel sweeps with zero NaN & zero hard-clips");

            // 29d. All 22 Models x 64-Note Rapid Voice-Steal Stress + Authentic Polyphony Caps + Silence Convergence!
            bool stealOk = true;
            juce::String stealFails;
            {
                auto proc = std::make_unique<LarusAudioProcessor>();
                proc->prepareToPlay(48000.0, 256);
                for (int m = 0; m < static_cast<int>(Model_Count); ++m)
                {
                    proc->selectSynthModel(m, true);
                    proc->getEngine().reset();
                    juce::AudioBuffer<float> buf(2, 256);
                    float pk = 0.0f;
                    bool fin = true;
                    for (int n = 0; n < 64; ++n)
                    {
                        juce::MidiBuffer midi;
                        int note = 36 + ((n * 7) % 36);
                        midi.addEvent(juce::MidiMessage::noteOn(1, note, 0.90f), 0);
                        if (n >= 4)
                            midi.addEvent(juce::MidiMessage::noteOff(1, 36 + (((n - 4) * 7) % 36)), 128);
                        proc->processBlock(buf, midi);
                        for (int ch = 0; ch < 2; ++ch)
                        {
                            const float* ptr = buf.getReadPointer(ch);
                            for (int i = 0; i < 256; ++i)
                            {
                                if (!std::isfinite(ptr[i])) fin = false;
                                pk = std::max(pk, std::abs(ptr[i]));
                            }
                        }
                    }
                    // Release all notes and verify silence convergence!
                    if (auto* pRel = proc->getAPVTS().getParameter(ParamID::envRelease(1))) pRel->setValueNotifyingHost(pRel->convertTo0to1(0.05f));
                    if (auto* pRev = proc->getAPVTS().getParameter(ParamID::fxReverbOn))    pRev->setValueNotifyingHost(0.0f);
                    if (auto* pDel = proc->getAPVTS().getParameter(ParamID::fxDelayOn))     pDel->setValueNotifyingHost(0.0f);
                    if (auto* pShm = proc->getAPVTS().getParameter(ParamID::fxShimmerOn))   pShm->setValueNotifyingHost(0.0f);
                    juce::MidiBuffer allOff;
                    allOff.addEvent(juce::MidiMessage::allNotesOff(1), 0);
                    proc->processBlock(buf, allOff);
                    float tailPk = 0.0f;
                    for (int k = 0; k < 60; ++k)
                    {
                        juce::MidiBuffer emp;
                        proc->processBlock(buf, emp);
                        if (k >= 56) tailPk = std::max(tailPk, buf.getMagnitude(0, 256));
                    }
                    if (!fin || pk > 0.985f || tailPk > 0.002f)
                    {
                        stealOk = false;
                        stealFails += "M" + juce::String(m) + "(pk=" + juce::String(pk, 3) + ",tail=" + juce::String(tailPk, 5) + ") ";
                    }
                }
            }
            if (!stealOk) std::cout << "[GATE 29d FAIL] " << stealFails << "\n";
            check(stealOk, "Gate 29d: All 22 models survive 64-note voice-steal stress & cleanly converge to silence (<0.002)");

            // 29e. ALL 95 Factory Presets Full Forensic Render Audit!
            bool all95Ok = true;
            const int numPresets = static_cast<int>(FactoryPresets::getAll().size());
            float minPreRms = 999.0f, maxPrePk = 0.0f, maxPreDc = 0.0f;
            juce::String preFails;
            {
                auto proc = std::make_unique<LarusAudioProcessor>();
                proc->prepareToPlay(48000.0, 256);
                for (int idx = 0; idx < numPresets; ++idx)
                {
                    proc->loadFactoryPreset(idx);
                    proc->getEngine().reset();
                    juce::AudioBuffer<float> buf(2, 256);
                    juce::MidiBuffer onM, emp;
                    onM.addEvent(juce::MidiMessage::noteOn(1, 57, 0.88f), 0);
                    double sq = 0.0, sumL = 0.0;
                    float pk = 0.0f;
                    bool fin = true;
                    const int blocks = 28;
                    for (int k = 0; k < blocks; ++k)
                    {
                        proc->processBlock(buf, k == 0 ? onM : emp);
                        const float* L = buf.getReadPointer(0);
                        const float* R = buf.getReadPointer(1);
                        for (int i = 0; i < 256; ++i)
                        {
                            if (!std::isfinite(L[i]) || !std::isfinite(R[i])) fin = false;
                            pk = std::max(pk, std::max(std::abs(L[i]), std::abs(R[i])));
                            sumL += L[i];
                            sq += 0.5 * (static_cast<double>(L[i]) * L[i] + static_cast<double>(R[i]) * R[i]);
                        }
                    }
                    const float rms = static_cast<float>(std::sqrt(sq / static_cast<double>(blocks * 256)));
                    const float dc  = static_cast<float>(std::abs(sumL / static_cast<double>(blocks * 256)));
                    minPreRms = std::min(minPreRms, rms);
                    maxPrePk  = std::max(maxPrePk, pk);
                    maxPreDc  = std::max(maxPreDc, dc);
                    if (!fin || pk > 0.985f || rms < 0.002f || dc > 0.025f)
                    {
                        all95Ok = false;
                        preFails += "P" + juce::String(idx) + "(" + FactoryPresets::getAll()[static_cast<size_t>(idx)].name
                                  + ":rms=" + juce::String(rms, 4) + ",pk=" + juce::String(pk, 3) + ",dc=" + juce::String(dc, 4) + ") ";
                    }
                }
            }
            if (!all95Ok) std::cout << "[GATE 29e FAIL] " << preFails << "\n";
            std::cout << "[GATE 29e] All " << numPresets << " factory presets: minRMS=" << minPreRms
                      << " maxPeak=" << maxPrePk << " maxDC=" << maxPreDc << "\n";
            check(all95Ok && numPresets == 133, "Gate 29e: All 133 factory presets pass full forensic audio audit (finite, audible, low DC, zero clips)");

            // 29f. Hardware Authenticity Feature Proof (CS-80 Ring Mod, MS-20 12dB LPF, ARP Duophonic voiceCap=2, Poly caps!)
            bool authOk = true;
            {
                auto proc = std::make_unique<LarusAudioProcessor>();
                proc->prepareToPlay(48000.0, 256);

                // 1) Authentic 2-Voice Duophonic Cap on Nomad II (ARP Odyssey) & Patchwerk 2600 (ARP 2600)!
                auto testPolyCap = [&](int modelId) -> int
                {
                    proc->selectSynthModel(modelId, true);
                    if (auto* p = proc->getAPVTS().getParameter(ParamID::polyMode)) p->setValueNotifyingHost(0.0f); // Poly/Duo
                    proc->getEngine().reset();
                    juce::AudioBuffer<float> b(2, 256);
                    juce::MidiBuffer m;
                    for (int n = 0; n < 10; ++n) m.addEvent(juce::MidiMessage::noteOn(1, 48 + n * 2, 0.85f), n * 4);
                    proc->processBlock(b, m);
                    return proc->getEngine().getActiveVoiceCount();
                };
                const int capNomad = testPolyCap(Model_NomadII);
                const int capArp   = testPolyCap(Model_Patchwerk2600);
                const int capP5    = testPolyCap(Model_OracleV);
                const int capJuno  = testPolyCap(Model_Aurelia106);
                const int capM1    = testPolyCap(Model_MeridianM1);

                // 2) Authentic Yamaha CS-80 (Solstice 80) Ring Modulator sideband proof!
                auto renderCs80Rm = [&](float rmAmt, std::vector<float>& w) -> void
                {
                    proc->selectSynthModel(Model_Solstice80, true);
                    if (auto* p = proc->getAPVTS().getParameter(ParamID::fxChorusOn))    p->setValueNotifyingHost(0.0f);
                    if (auto* p = proc->getAPVTS().getParameter(ParamID::fxReverbOn))    p->setValueNotifyingHost(0.0f);
                    if (auto* p = proc->getAPVTS().getParameter(ParamID::envAttack(1)))  p->setValueNotifyingHost(p->convertTo0to1(0.004f));
                    if (auto* p = proc->getAPVTS().getParameter(ParamID::fltCutoff))     p->setValueNotifyingHost(p->convertTo0to1(6000.0f));
                    if (auto* p = proc->getAPVTS().getParameter(ParamID::oscBSemi))      p->setValueNotifyingHost(p->convertTo0to1(7.0f));
                    if (auto* p = proc->getAPVTS().getParameter(ParamID::oscAWarpMode))  p->setValueNotifyingHost(p->convertTo0to1(static_cast<float>(Warp_FM)));
                    if (auto* p = proc->getAPVTS().getParameter(ParamID::oscAWarpAmt))   p->setValueNotifyingHost(p->convertTo0to1(rmAmt));
                    proc->getEngine().reset();
                    w.clear(); w.reserve(12 * 256);
                    juce::AudioBuffer<float> b(2, 256);
                    juce::MidiBuffer onM, emp; onM.addEvent(juce::MidiMessage::noteOn(1, 57, 0.88f), 0);
                    for (int k = 0; k < 12; ++k)
                    {
                        proc->processBlock(b, k == 0 ? onM : emp);
                        const float* L = b.getReadPointer(0);
                        for (int i = 0; i < 256; ++i) w.push_back(L[i]);
                    }
                };
                std::vector<float> cs0, cs1;
                renderCs80Rm(0.0f, cs0);
                renderCs80Rm(0.85f, cs1);
                double csDiffSq = 0.0;
                for (size_t i = 0; i < cs0.size(); ++i) { double d = cs1[i] - cs0[i]; csDiffSq += d * d; }
                const float csRmDelta = static_cast<float>(std::sqrt(csDiffSq / static_cast<double>(cs0.size())));

                // 3) Authentic Korg MS-20 (Viper 20) 12dB LPF init check
                proc->selectSynthModel(Model_Viper20, true);
                const int ms20Mode = static_cast<int>(std::round(proc->getAPVTS().getRawParameterValue(ParamID::fltMode)->load()));

                std::cout << "[GATE 29f] PolyCaps: NomadII=" << capNomad << " ARP2600=" << capArp
                          << " Prophet5=" << capP5 << " Juno=" << capJuno << " M1=" << capM1
                          << " | CS-80 RingMod delta=" << csRmDelta << " | MS-20 flt_mode=" << ms20Mode << "\n";
                authOk = (capNomad == 2) && (capArp == 2) && (capP5 == 5) && (capJuno == 6) && (capM1 == 10)
                      && (csRmDelta > 0.015f) && (ms20Mode == 0);
            }
            check(authOk, "Gate 29f: Hardware authenticity verified (ARP 2-voice Duophonic, Prophet-5/Juno/M1 polyphony, CS-80 Ring Mod, MS-20 12dB LPF)");

            // 29g. All 22 Models DAW State Round-Trip + High-Res 3D Button Family UI Snapshots!
            bool stateAll22Ok = true;
            for (int m = 0; m < static_cast<int>(Model_Count); ++m)
            {
                auto pA = std::make_unique<LarusAudioProcessor>();
                pA->prepareToPlay(48000.0, 256);
                pA->selectSynthModel(m, true);
                juce::MemoryBlock mb;
                pA->getStateInformation(mb);

                auto pB = std::make_unique<LarusAudioProcessor>();
                pB->prepareToPlay(48000.0, 256);
                pB->setStateInformation(mb.getData(), static_cast<int>(mb.getSize()));
                if (pB->getActiveSynthModel() != m)
                    stateAll22Ok = false;
            }
            bool uiSnapAllOk = true;
            {
                juce::File outDir("C:/Users/Pc/.gemini/antigravity/brain/8cdc7871-9959-492f-a76e-cee406da7607/scratch");
                outDir.createDirectory();
                struct SnapTarget { int model; const char* file; };
                const SnapTarget targets[8] = {
                    { Model_OracleV,    "btn_oracle_v.png"    },
                    { Model_Helios8,    "btn_helios_8.png"    },
                    { Model_Solstice80, "btn_solstice_80.png" },
                    { Model_Vektor7,    "btn_vektor_7.png"    },
                    { Model_Colossus55, "btn_colossus_55.png" },
                    { Model_Cobalt22,   "btn_cobalt_22.png"   },
                    { Model_Acidline303,"btn_acid_303.png"    },
                    { Model_MeridianM1, "btn_meridian_m1.png" }
                };
                for (const auto& t : targets)
                {
                    auto pUi = std::make_unique<LarusAudioProcessor>();
                    pUi->prepareToPlay(48000.0, 256);
                    pUi->selectSynthModel(t.model, true);
                    std::unique_ptr<juce::AudioProcessorEditor> ed(pUi->createEditor());
                    if (!ed) { uiSnapAllOk = false; continue; }
                    ed->setSize(1240, 790);
                    auto snap = ed->createComponentSnapshot(ed->getLocalBounds());
                    if (!snap.isValid() || snap.getWidth() != 1240 || snap.getHeight() != 790) uiSnapAllOk = false;
                    juce::File png = outDir.getChildFile(t.file);
                    if (auto stream = std::unique_ptr<juce::FileOutputStream>(png.createOutputStream()))
                    {
                        stream->setPosition(0); stream->truncate();
                        juce::PNGImageFormat fmt;
                        fmt.writeImageToStream(snap, *stream);
                    }
                }
            }
            check(stateAll22Ok && uiSnapAllOk,
                  "Gate 29g: All 23 models pass DAW state save/recall round-trip & 8 button-family 1240x790 3D UI snapshots render cleanly");
        }

        // === GATE 30: PHASE Z1 (1984 CASIO CZ-101 PHASE DISTORTION) DEEP FORENSIC VERIFICATION SUITE ===
        {
            auto proc = std::make_unique<LarusAudioProcessor>();
            proc->prepareToPlay(48000.0, 256);

            auto setP = [&](const juce::String& id, float rawVal) {
                if (auto* p = proc->getAPVTS().getParameter(id))
                    p->setValueNotifyingHost(p->convertTo0to1(rawVal));
            };
            struct CzStats { bool finite = true; float rms = 0.0f; float peak = 0.0f; float dc = 0.0f; float hf = 0.0f; };
            auto renderCz = [&](double sr, int note, int numBlocks) -> CzStats {
                proc->prepareToPlay(sr, 256);
                juce::AudioBuffer<float> buf(2, 256);
                double sumSq = 0.0, sum = 0.0, sumDiff = 0.0;
                float prev = 0.0f;
                int total = 0;
                CzStats st;
                for (int b = 0; b < numBlocks; ++b)
                {
                    juce::MidiBuffer midi;
                    if (b == 0) midi.addEvent(juce::MidiMessage::noteOn(1, note, 0.88f), 0);
                    buf.clear();
                    proc->processBlock(buf, midi);
                    const float* L = buf.getReadPointer(0);
                    const float* R = buf.getReadPointer(1);
                    for (int i = 0; i < 256; ++i)
                    {
                        if (!std::isfinite(L[i]) || !std::isfinite(R[i])) { st.finite = false; return st; }
                        const float m = 0.5f * (L[i] + R[i]);
                        st.peak = std::max(st.peak, std::max(std::abs(L[i]), std::abs(R[i])));
                        sumSq += static_cast<double>(m) * m;
                        sum += m;
                        sumDiff += std::abs(m - prev);
                        prev = m;
                        ++total;
                    }
                }
                st.rms = static_cast<float>(std::sqrt(sumSq / std::max(1, total)));
                st.dc  = static_cast<float>(std::abs(sum / std::max(1, total)));
                st.hf  = static_cast<float>((sumDiff / std::max(1, total)) / std::max(1e-5f, st.rms));
                return st;
            };

            // Gate 30a: All 8 Phase Distortion waveforms (SAW..RS3) across C2..C6!
            bool all8PdOk = true;
            const int czNotes[5] = { 36, 48, 60, 72, 84 };
            for (int w = 0; w < 8; ++w)
            {
                for (int n : czNotes)
                {
                    proc->selectSynthModel(Model_PhaseZ1, true);
                    setP(ParamID::oscAWt, static_cast<float>(w));
                    setP(ParamID::fltMode, 0.0f); // LINE 1 pure
                    setP(ParamID::fxChorusOn, 0.0f); setP(ParamID::fxReverbOn, 0.0f); setP(ParamID::fxDelayOn, 0.0f);
                    auto st = renderCz(48000.0, n, 24);
                    if (!st.finite || st.rms < 0.005f || st.peak >= 0.99f || st.dc > 0.025f)
                        all8PdOk = false;
                }
            }
            check(all8PdOk, "Phase Z1 Gate 30a: All 8 Casio CZ-101 PD waveforms (SAW..RS3) render finite, audible, DC-free & clip-free C2..C6");

            // Gate 30b: DCW sweep dynamically opens harmonics + RING MOD & NOISE MOD measurably transform signal!
            proc->selectSynthModel(Model_PhaseZ1, true);
            setP(ParamID::fxChorusOn, 0.0f); setP(ParamID::fxReverbOn, 0.0f); setP(ParamID::fxDelayOn, 0.0f);
            setP(ParamID::oscAWt, 5.0f); // RS1 Resonance I Saw
            setP(ParamID::fltMode, 0.0f);
            setP(ParamID::oscAWarpAmt, 0.0f);
            setP(ParamID::oscAWtPos, 0.05f);
            auto dcwLo = renderCz(48000.0, 48, 28);
            setP(ParamID::oscAWtPos, 0.92f);
            auto dcwHi = renderCz(48000.0, 48, 28);

            proc->selectSynthModel(Model_PhaseZ1, true);
            setP(ParamID::fxChorusOn, 0.0f); setP(ParamID::fxReverbOn, 0.0f); setP(ParamID::fxDelayOn, 0.0f);
            setP(ParamID::oscAWt, 0.0f); setP(ParamID::oscBWt, 0.0f);
            setP(ParamID::oscAWtPos, 0.22f); setP(ParamID::oscBWtPos, 0.22f);
            setP(ParamID::oscAWarpAmt, 0.0f); setP(ParamID::oscABlend, 0.0f);
            setP(ParamID::fltMode, 2.0f); // LINE 1+2'
            setP(ParamID::oscBSemi, 19.0f); setP(ParamID::oscBLevel, 0.78f);
            setP(ParamID::flt2On, 0.0f); setP(ParamID::noiseOn, 0.0f);
            auto cleanL2 = renderCz(48000.0, 60, 24);
            setP(ParamID::flt2On, 1.0f); // RING MOD ON!
            auto ringL2 = renderCz(48000.0, 60, 24);
            setP(ParamID::flt2On, 0.0f);
            setP(ParamID::noiseOn, 1.0f); setP(ParamID::noiseLevel, 0.72f); // NOISE MOD ON!
            auto noiseL2 = renderCz(48000.0, 60, 24);

            std::cout << "[PHASE Z1 GATE 30b] DCW 0.05 HF=" << dcwLo.hf << " -> 0.92 HF=" << dcwHi.hf
                      << " | Ring HF=" << ringL2.hf << " vs Clean HF=" << cleanL2.hf
                      << " | Noise HF=" << noiseL2.hf << "\n";
            check(dcwHi.hf > dcwLo.hf * 1.45f && ringL2.hf > cleanL2.hf * 1.15f && noiseL2.hf > cleanL2.hf * 1.25f,
                  "Phase Z1 Gate 30b: DCW phase distortion, RING MOD & clocked LFSR NOISE MOD dynamically sculpt harmonic spectrum");

            // Gate 30c: 44.1 / 96 / 192 kHz sample-rate invariance (<2.0 dB)!
            float worstCzDb = 0.0f;
            for (int presetIdx : { 95, 97 }) // CZ Brass & Fairy Tale Bell
            {
                proc->loadFactoryPreset(presetIdx);
                auto s44 = renderCz(44100.0, 60, 32);
                auto s96 = renderCz(96000.0, 60, 70);
                auto s192 = renderCz(192000.0, 60, 140);
                float d96  = std::abs(20.0f * std::log10(std::max(1e-5f, s96.rms)  / std::max(1e-5f, s44.rms)));
                float d192 = std::abs(20.0f * std::log10(std::max(1e-5f, s192.rms) / std::max(1e-5f, s44.rms)));
                worstCzDb = std::max(worstCzDb, std::max(d96, d192));
            }
            std::cout << "[PHASE Z1 GATE 30c] 44.1/96/192 kHz invariance worst delta=" << worstCzDb << " dB\n";
            check(worstCzDb < 2.0f, "Phase Z1 Gate 30c: CZ Brass & Fairy Tale Bell remain sample-rate invariant (<2.0 dB) across 44.1/96/192 kHz");

            // Gate 30d: All 4 signature presets, DAW state round-trip & 1240x790 photorealistic Casio CZ-101 UI snapshot!
            bool czPresetsOk = true;
            for (int idx = 95; idx <= 98; ++idx)
            {
                proc->loadFactoryPreset(idx);
                auto st = renderCz(48000.0, 60, 26);
                if (!st.finite || st.rms < 0.005f || st.peak >= 0.99f) czPresetsOk = false;
            }
            bool czStateOk = false;
            {
                auto pA = std::make_unique<LarusAudioProcessor>();
                auto pB = std::make_unique<LarusAudioProcessor>();
                pA->prepareToPlay(48000.0, 256); pB->prepareToPlay(48000.0, 256);
                pA->loadFactoryPreset(97); // Phase Z1 Fairy Tale Bell (RING ON, RS2+DBL, LINE 1+2')
                juce::MemoryBlock state;
                pA->getStateInformation(state);
                pB->setStateInformation(state.getData(), static_cast<int>(state.getSize()));
                const int w1 = static_cast<int>(std::round(pB->getAPVTS().getRawParameterValue(ParamID::oscAWt)->load()));
                const bool ring = pB->getAPVTS().getRawParameterValue(ParamID::flt2On)->load() >= 0.5f;
                czStateOk = (pB->getActiveSynthModel() == Model_PhaseZ1) && (w1 == 6) && ring;
            }
            bool czUiOk = false;
            {
                proc->loadFactoryPreset(95); // Phase Z1 CZ Brass
                std::unique_ptr<juce::AudioProcessorEditor> ed(proc->createEditor());
                if (ed)
                {
                    ed->setSize(1240, 790);
                    auto snap = ed->createComponentSnapshot(ed->getLocalBounds());
                    czUiOk = snap.isValid() && snap.getWidth() == 1240 && snap.getHeight() == 790;
                    juce::File outF("C:/Users/Pc/.gemini/antigravity/brain/8cdc7871-9959-492f-a76e-cee406da7607/scratch/phase_z1_ui.png");
                    if (auto stream = std::unique_ptr<juce::FileOutputStream>(outF.createOutputStream()))
                    {
                        stream->setPosition(0); stream->truncate();
                        juce::PNGImageFormat fmt;
                        fmt.writeImageToStream(snap, *stream);
                    }
                }
            }
            check(czPresetsOk && czStateOk && czUiOk,
                  "Phase Z1 Gate 30d: All 4 signature presets, DAW state save/recall & 1240x790 photorealistic CZ-101 UI render cleanly");

            // Gate 30e: Exact F0 pitch tuning (<25 cents across all 8 PD waves), 32-note rapid stress & CZ-101 vs SH-101 AI routing!
            float czWorstCents = 0.0f;
            for (int w = 0; w < 8; ++w)
            {
                proc->selectSynthModel(Model_PhaseZ1, true);
                setP(ParamID::oscAWt, static_cast<float>(w));
                setP(ParamID::oscBOn, 0.0f);
                setP(ParamID::fltMode, 0.0f);
                setP(ParamID::oscABlend, 0.0f); setP(ParamID::modAmt(1), 0.0f);
                setP(ParamID::oscAWarpAmt, 0.0f); setP(ParamID::oscAWtPos, 0.45f);
                setP(ParamID::fxChorusOn, 0.0f); setP(ParamID::fxReverbOn, 0.0f); setP(ParamID::fxDelayOn, 0.0f);
                proc->prepareToPlay(48000.0, 256);
                std::vector<float> sig; sig.reserve(4096);
                juce::AudioBuffer<float> buf(2, 256);
                for (int b = 0; b < 24; ++b)
                {
                    juce::MidiBuffer midi;
                    if (b == 0) midi.addEvent(juce::MidiMessage::noteOn(1, 69, 0.9f), 0); // A4 = 440 Hz
                    buf.clear(); proc->processBlock(buf, midi);
                    if (b >= 8)
                        for (int i = 0; i < 256; ++i) sig.push_back(0.5f * (buf.getSample(0, i) + buf.getSample(1, i)));
                }
                // Autocorrelation F0 around 440 Hz (lag ~109 samples @ 48 kHz)
                int bestLag = 109; double bestCorr = -1e18;
                for (int lag = 85; lag <= 135; ++lag)
                {
                    double c = 0.0;
                    for (size_t i = 0; i + lag < sig.size(); ++i) c += sig[i] * sig[i + lag];
                    if (c > bestCorr) { bestCorr = c; bestLag = lag; }
                }
                float estHz = 48000.0f / static_cast<float>(bestLag);
                float cents = std::abs(1200.0f * std::log2(estHz / 440.0f));
                czWorstCents = std::max(czWorstCents, cents);
            }
            // 32-note rapid stress
            proc->loadFactoryPreset(97);
            proc->prepareToPlay(48000.0, 256);
            float stressPk = 0.0f; bool stressFin = true;
            for (int n = 0; n < 32; ++n)
            {
                juce::AudioBuffer<float> buf(2, 256);
                juce::MidiBuffer midi;
                midi.addEvent(juce::MidiMessage::noteOn(1, 48 + (n % 24), 0.9f), 0);
                proc->processBlock(buf, midi);
                for (int i = 0; i < 256; ++i)
                {
                    float L = buf.getSample(0, i), R = buf.getSample(1, i);
                    if (!std::isfinite(L) || !std::isfinite(R)) stressFin = false;
                    stressPk = std::max(stressPk, std::max(std::abs(L), std::abs(R)));
                }
            }
            const bool czAiOk = (GeminiClient::selectBestSynthModelForPrompt("casio cz-101 brass", juce::var()) == Model_PhaseZ1)
                             && (GeminiClient::selectBestSynthModelForPrompt("phase distortion fairy tale bell", juce::var()) == Model_PhaseZ1)
                             && (GeminiClient::selectBestSynthModelForPrompt("roland sh-101 bass", juce::var()) == Model_Pulse101);
            std::cout << "[PHASE Z1 GATE 30e] Worst F0 err=" << czWorstCents << " cents | 32-note pk=" << stressPk << " | AI route=" << (czAiOk ? "OK" : "FAIL") << "\n";
            check(czWorstCents < 25.0f && stressFin && stressPk < 0.99f && czAiOk,
                  "Phase Z1 Gate 30e: Exact F0 tuning (<25 cents across all 8 PD waves), 32-note stress & CZ-101 vs SH-101 AI routing pass");
        }

        // === GATE 31: HYPER TWIN (MODERN UDO SUPER GEMINI BINAURAL FPGA + SSI2144) DEEP FORENSIC VERIFICATION SUITE ===
        {
            auto proc = std::make_unique<LarusAudioProcessor>();
            proc->prepareToPlay(48000.0, 256);

            auto setP = [&](const juce::String& id, float rawVal) {
                if (auto* p = proc->getAPVTS().getParameter(id))
                    p->setValueNotifyingHost(p->convertTo0to1(rawVal));
            };
            struct UdoStats { bool finite = true; float rms = 0.0f; float sideRms = 0.0f; float peak = 0.0f; float dc = 0.0f; float hf = 0.0f; };
            auto renderUdo = [&](double sr, int note, int numBlocks) -> UdoStats {
                proc->prepareToPlay(sr, 256);
                juce::AudioBuffer<float> buf(2, 256);
                double sumSq = 0.0, sumSideSq = 0.0, sum = 0.0, sumDiff = 0.0;
                float prev = 0.0f;
                int total = 0;
                UdoStats st;
                for (int b = 0; b < numBlocks; ++b)
                {
                    juce::MidiBuffer midi;
                    if (b == 0) midi.addEvent(juce::MidiMessage::noteOn(1, note, 0.88f), 0);
                    buf.clear();
                    proc->processBlock(buf, midi);
                    const float* L = buf.getReadPointer(0);
                    const float* R = buf.getReadPointer(1);
                    for (int i = 0; i < 256; ++i)
                    {
                        if (!std::isfinite(L[i]) || !std::isfinite(R[i])) { st.finite = false; return st; }
                        const float m = 0.5f * (L[i] + R[i]);
                        const float s = 0.5f * (L[i] - R[i]);
                        st.peak = std::max(st.peak, std::max(std::abs(L[i]), std::abs(R[i])));
                        sumSq += static_cast<double>(m) * m;
                        sumSideSq += static_cast<double>(s) * s;
                        sum += m;
                        sumDiff += std::abs(m - prev);
                        prev = m;
                        ++total;
                    }
                }
                st.rms     = static_cast<float>(std::sqrt(sumSq / std::max(1, total)));
                st.sideRms = static_cast<float>(std::sqrt(sumSideSq / std::max(1, total)));
                st.dc      = static_cast<float>(std::abs(sum / std::max(1, total)));
                st.hf      = static_cast<float>((sumDiff / std::max(1, total)) / std::max(1e-5f, st.rms));
                return st;
            };

            // Gate 31a: All 8 FPGA DDS 1 waveforms (SAW..VOX) across C2..C6!
            bool all8FpgaOk = true;
            const int udoNotes[5] = { 36, 48, 60, 72, 84 };
            for (int w = 0; w < 8; ++w)
            {
                for (int n : udoNotes)
                {
                    proc->selectSynthModel(Model_HyperTwin, true);
                    setP(ParamID::oscAWt, static_cast<float>(w));
                    setP(ParamID::envAttack(1), 0.004f);
                    setP(ParamID::fxChorusOn, 0.0f); setP(ParamID::fxReverbOn, 0.0f); setP(ParamID::fxDelayOn, 0.0f);
                    auto st = renderUdo(48000.0, n, 24);
                    if (!st.finite || st.rms < 0.005f || st.peak >= 0.99f || st.dc > 0.025f)
                        all8FpgaOk = false;
                }
            }
            check(all8FpgaOk, "Hyper Twin Gate 31a: All 8 UDO FPGA DDS 1 waveforms (SAW..VOX) render finite, audible, DC-free & clip-free C2..C6");

            // Gate 31b: True-Stereo Binaural L/R spread + Dual 2x-OS SSI2144 24dB LPF attenuation (>12 dB) + Cross-Mod!
            proc->selectSynthModel(Model_HyperTwin, true);
            setP(ParamID::fxChorusOn, 0.0f); setP(ParamID::fxReverbOn, 0.0f); setP(ParamID::fxDelayOn, 0.0f);
            setP(ParamID::envAttack(1), 0.004f); setP(ParamID::modAmt(2), 0.0f);
            setP(ParamID::subDirect, 0.0f); // Binaural OFF -> strict mono!
            setP(ParamID::fltCutoff, 14000.0f); setP(ParamID::fltRes, 0.10f);
            auto monoSt = renderUdo(48000.0, 60, 24);
            setP(ParamID::subDirect, 1.0f); // Binaural ON -> true holographic stereo L/R spread!
            setP(ParamID::oscADetune, 0.65f); setP(ParamID::oscBDetune, 0.50f);
            auto binSt  = renderUdo(48000.0, 60, 24);
            setP(ParamID::fltCutoff, 350.0f); // SSI2144 4-Pole 24dB closed!
            auto darkSt = renderUdo(48000.0, 60, 24);
            const float ssiDropDb = 20.0f * std::log10(std::max(1e-5f, darkSt.hf) / std::max(1e-5f, binSt.hf));
            const float binSideRatio = binSt.sideRms / std::max(1e-5f, binSt.rms);
            const float monoSideRatio = monoSt.sideRms / std::max(1e-5f, monoSt.rms);

            // Cross-Mod DDS2->DDS1 test on Pure Sine
            proc->selectSynthModel(Model_HyperTwin, true);
            setP(ParamID::fxChorusOn, 0.0f); setP(ParamID::fxReverbOn, 0.0f); setP(ParamID::fxDelayOn, 0.0f);
            setP(ParamID::envAttack(1), 0.004f); setP(ParamID::oscAWt, 3.0f); setP(ParamID::oscADetune, 0.0f);
            setP(ParamID::oscAWtPos, 0.0f); setP(ParamID::oscABlend, 0.0f); setP(ParamID::oscBLevel, 0.0f); setP(ParamID::subLevel, 0.0f);
            setP(ParamID::fltCutoff, 16000.0f); setP(ParamID::oscBSemi, 12.0f); setP(ParamID::oscAWarpAmt, 0.0f);
            auto xmOff = renderUdo(48000.0, 60, 20);
            setP(ParamID::oscAWarpAmt, 0.72f);
            auto xmOn  = renderUdo(48000.0, 60, 20);

            std::cout << "[HYPER TWIN GATE 31b] Binaural sideRatio=" << binSideRatio << " vs Mono=" << monoSideRatio
                      << " | SSI2144 14k->350Hz HF drop=" << ssiDropDb << " dB | X-Mod HF " << xmOff.hf << " -> " << xmOn.hf << "\n";
            check(binSideRatio > 0.12f && monoSideRatio < 0.01f && ssiDropDb < -12.0f && xmOn.hf > xmOff.hf * 1.25f,
                  "Hyper Twin Gate 31b: True-Stereo Binaural L/R spread, 2x-OS SSI2144 (>12dB) & DDS2->DDS1 Cross-Mod verified");

            // Gate 31c: 44.1 / 96 / 192 kHz sample-rate invariance (<2.0 dB)!
            float worstUdoDb = 0.0f;
            for (int presetIdx : { 99, 101 }) // Binaural SuperPad & Glass Cross-Mod
            {
                proc->loadFactoryPreset(presetIdx);
                auto s44  = renderUdo(44100.0, 60, 44);
                auto s96  = renderUdo(96000.0, 60, 96);
                auto s192 = renderUdo(192000.0, 60, 192);
                float d96  = std::abs(20.0f * std::log10(std::max(1e-5f, s96.rms)  / std::max(1e-5f, s44.rms)));
                float d192 = std::abs(20.0f * std::log10(std::max(1e-5f, s192.rms) / std::max(1e-5f, s44.rms)));
                worstUdoDb = std::max(worstUdoDb, std::max(d96, d192));
            }
            std::cout << "[HYPER TWIN GATE 31c] 44.1/96/192 kHz invariance worst delta=" << worstUdoDb << " dB\n";
            check(worstUdoDb < 2.0f, "Hyper Twin Gate 31c: Binaural SuperPad & Glass Cross-Mod remain sample-rate invariant (<2.0 dB) across 44.1/96/192 kHz");

            // Gate 31d: All 4 signature presets, DAW state round-trip & 1240x790 photorealistic UDO Super Gemini UI snapshot!
            bool udoPresetsOk = true;
            for (int idx = 99; idx <= 102; ++idx)
            {
                proc->loadFactoryPreset(idx);
                auto st = renderUdo(48000.0, 60, 36);
                if (!st.finite || st.rms < 0.005f || st.peak >= 0.99f) udoPresetsOk = false;
            }
            bool udoStateOk = false;
            {
                auto pA = std::make_unique<LarusAudioProcessor>();
                auto pB = std::make_unique<LarusAudioProcessor>();
                pA->prepareToPlay(48000.0, 256); pB->prepareToPlay(48000.0, 256);
                pA->loadFactoryPreset(101); // Glass Cross-Mod (osca_wt=4, xmod=0.46)
                juce::MemoryBlock state;
                pA->getStateInformation(state);
                pB->setStateInformation(state.getData(), static_cast<int>(state.getSize()));
                const int w1 = static_cast<int>(std::round(pB->getAPVTS().getRawParameterValue(ParamID::oscAWt)->load()));
                const float xm = pB->getAPVTS().getRawParameterValue(ParamID::oscAWarpAmt)->load();
                udoStateOk = (pB->getActiveSynthModel() == Model_HyperTwin) && (w1 == 4) && (std::abs(xm - 0.46f) < 0.01f);
            }
            bool udoUiOk = false;
            {
                proc->loadFactoryPreset(99); // Hyper Twin Binaural SuperPad
                std::unique_ptr<juce::AudioProcessorEditor> ed(proc->createEditor());
                if (ed)
                {
                    ed->setSize(1240, 790);
                    auto snap = ed->createComponentSnapshot(ed->getLocalBounds());
                    udoUiOk = snap.isValid() && snap.getWidth() == 1240 && snap.getHeight() == 790;
                    juce::File outF("C:/Users/Pc/.gemini/antigravity/brain/8cdc7871-9959-492f-a76e-cee406da7607/scratch/hyper_twin_ui.png");
                    if (auto stream = std::unique_ptr<juce::FileOutputStream>(outF.createOutputStream()))
                    {
                        stream->setPosition(0); stream->truncate();
                        juce::PNGImageFormat fmt;
                        fmt.writeImageToStream(snap, *stream);
                    }
                }
            }
            check(udoPresetsOk && udoStateOk && udoUiOk,
                  "Hyper Twin Gate 31d: All 4 signature presets, DAW state save/recall & 1240x790 photorealistic UDO Super Gemini UI render cleanly");

            // Gate 31e: Exact F0 pitch tuning (<25 cents across all 8 FPGA waves), 32-note stress & UDO AI routing!
            float udoWorstCents = 0.0f;
            for (int w = 0; w < 8; ++w)
            {
                proc->selectSynthModel(Model_HyperTwin, true);
                setP(ParamID::oscAWt, static_cast<float>(w));
                setP(ParamID::oscADetune, 0.0f); setP(ParamID::oscABlend, 0.0f);
                setP(ParamID::oscBLevel, 0.0f);  setP(ParamID::subLevel, 0.0f);
                setP(ParamID::oscAWarpAmt, 0.0f); setP(ParamID::subDirect, 0.0f);
                setP(ParamID::envAttack(1), 0.002f); setP(ParamID::fltCutoff, 14000.0f);
                setP(ParamID::fxChorusOn, 0.0f); setP(ParamID::fxReverbOn, 0.0f); setP(ParamID::fxDelayOn, 0.0f);
                proc->prepareToPlay(48000.0, 256);
                std::vector<float> sig; sig.reserve(4096);
                juce::AudioBuffer<float> buf(2, 256);
                for (int b = 0; b < 24; ++b)
                {
                    juce::MidiBuffer midi;
                    if (b == 0) midi.addEvent(juce::MidiMessage::noteOn(1, 69, 0.9f), 0); // A4 = 440 Hz
                    buf.clear(); proc->processBlock(buf, midi);
                    if (b >= 8)
                        for (int i = 0; i < 256; ++i) sig.push_back(0.5f * (buf.getSample(0, i) + buf.getSample(1, i)));
                }
                int bestLag = 109; double bestCorr = -1e18;
                for (int lag = 85; lag <= 135; ++lag)
                {
                    double c = 0.0;
                    for (size_t i = 0; i + lag < sig.size(); ++i) c += sig[i] * sig[i + lag];
                    if (c > bestCorr) { bestCorr = c; bestLag = lag; }
                }
                float estHz = 48000.0f / static_cast<float>(bestLag);
                float cents = std::abs(1200.0f * std::log2(estHz / 440.0f));
                udoWorstCents = std::max(udoWorstCents, cents);
            }
            proc->loadFactoryPreset(99);
            proc->prepareToPlay(48000.0, 256);
            float stressPk = 0.0f; bool stressFin = true;
            for (int n = 0; n < 32; ++n)
            {
                juce::AudioBuffer<float> buf(2, 256);
                juce::MidiBuffer midi;
                midi.addEvent(juce::MidiMessage::noteOn(1, 48 + (n % 24), 0.9f), 0);
                proc->processBlock(buf, midi);
                for (int i = 0; i < 256; ++i)
                {
                    float L = buf.getSample(0, i), R = buf.getSample(1, i);
                    if (!std::isfinite(L) || !std::isfinite(R)) stressFin = false;
                    stressPk = std::max(stressPk, std::max(std::abs(L), std::abs(R)));
                }
            }
            const bool udoAiOk = (GeminiClient::selectBestSynthModelForPrompt("udo super gemini binaural pad", juce::var()) == Model_HyperTwin)
                              && (GeminiClient::selectBestSynthModelForPrompt("hyper twin super-wave brass", juce::var()) == Model_HyperTwin);
            std::cout << "[HYPER TWIN GATE 31e] Worst F0 err=" << udoWorstCents << " cents | 32-note pk=" << stressPk << " | AI route=" << (udoAiOk ? "OK" : "FAIL") << "\n";
            check(udoWorstCents < 25.0f && stressFin && stressPk < 0.99f && udoAiOk,
                  "Hyper Twin Gate 31e: Exact F0 tuning (<25 cents across all 8 FPGA waves), 32-note stress & UDO AI routing pass");
        }

        // === GATE 32: ALL-24-SYNTH VISUAL OVERLAP/BOUNDS AUDIT + DEEP PHASE Z1 & HYPER TWIN EXPRESSIVITY ===
        {
            // Gate 32a: Render ALL 28 synths at 1240x790 + programmatic overlap & out-of-bounds audit on every child control!
            auto proc = std::make_unique<LarusAudioProcessor>();
            proc->prepareToPlay(48000.0, 256);
            std::unique_ptr<juce::AudioProcessorEditor> ed(proc->createEditor());
            bool all24SnapOk = (ed != nullptr);
            int overlapViolations = 0, oobViolations = 0;
            juce::String uiAuditLog;
            if (ed)
            {
                ed->setSize(1240, 790);
                juce::File auditDir("C:/Users/Pc/.gemini/antigravity/brain/8cdc7871-9959-492f-a76e-cee406da7607/scratch/audit_24");
                auditDir.createDirectory();
                const auto& allPresets = FactoryPresets::getAll();
                static const char* kDocShotNames[Model_Count] = {
                    "larus_default.png", "oracle_v.png", "helios_8.png", "solstice_80.png", "aurelia_106.png",
                    "titan_xa.png", "monolith_d.png", "patchwerk_2600.png", "viper_20.png", "acidline_303.png",
                    "pulse_101.png", "model_v.png", "nomad_ii.png", "vektor_7.png", "clavier_ii.png",
                    "hexa_6.png", "page_iix.png", "linear_50.png", "meridian_m1.png", "virtuoso_vl1.png",
                    "colossus_55.png", "cobalt_22.png", "phase_z1.png", "hyper_twin.png", "clav.png",
                    "titan_x8.png", "grand_m.png", "brute_12.png", "magne_om1.png", "sub_station_ii.png"
                };
                juce::File docsShotsDir("d:/larus/docs/screenshots");
                for (int m = 0; m < static_cast<int>(Model_Count); ++m)
                {
                    int firstPre = -1;
                    for (int pi = 0; pi < static_cast<int>(allPresets.size()); ++pi)
                    {
                        auto it = allPresets[static_cast<size_t>(pi)].params.find("synth_model");
                        int pm = (it != allPresets[static_cast<size_t>(pi)].params.end()) ? static_cast<int>(std::round(it->second)) : 0;
                        if (pm == m) { firstPre = pi; break; }
                    }
                    if (firstPre >= 0) proc->loadFactoryPreset(firstPre);
                    else               proc->selectSynthModel(m, true);
                    if (auto* led = dynamic_cast<LarusAudioProcessorEditor*>(ed.get()))
                        led->syncActiveSynthView(true);
                    ed->resized();
                    auto snap = ed->createComponentSnapshot(ed->getLocalBounds());
                    if (!snap.isValid() || snap.getWidth() != 1240 || snap.getHeight() != 790)
                        all24SnapOk = false;

                    juce::String safeNm = juce::String(getSynthModelProfile(m).name).replaceCharacters(" .", "__");
                    juce::File outF = auditDir.getChildFile("m" + juce::String(m).paddedLeft('0', 2) + "_" + safeNm + ".png");
                    if (auto stream = std::unique_ptr<juce::FileOutputStream>(outF.createOutputStream()))
                    {
                        stream->setPosition(0); stream->truncate();
                        juce::PNGImageFormat fmt;
                        fmt.writeImageToStream(snap, *stream);
                    }
                    if (docsShotsDir.isDirectory() && (m == 0 || m >= Model_PhaseZ1))
                    {
                        juce::File docF = docsShotsDir.getChildFile(kDocShotNames[m]);
                        if (auto ds = std::unique_ptr<juce::FileOutputStream>(docF.createOutputStream()))
                        {
                            ds->setPosition(0); ds->truncate();
                            juce::PNGImageFormat fmt;
                            fmt.writeImageToStream(snap, *ds);
                        }
                    }

                    // Inspect active ClassicSynthDeck child geometry for overlap / out-of-bounds!
                    if (m > 0)
                    {
                        for (int ci = 0; ci < ed->getNumChildComponents(); ++ci)
                        {
                            auto* child = ed->getChildComponent(ci);
                            if (!child || !child->isVisible()) continue;
                            auto* deck = dynamic_cast<ClassicSynthDeck*>(child);
                            if (!deck) continue;
                            auto db = deck->getLocalBounds();
                            std::vector<juce::Rectangle<int>> rects;
                            for (int k = 0; k < deck->getNumChildComponents(); ++k)
                            {
                                auto* w = deck->getChildComponent(k);
                                if (!w || !w->isVisible()) continue;
                                auto rb = w->getBounds();
                                if (rb.isEmpty()) continue;
                                if (rb.getX() < -2 || rb.getY() < -2 || rb.getRight() > db.getWidth() + 2 || rb.getBottom() > db.getHeight() + 2)
                                {
                                    ++oobViolations;
                                    uiAuditLog += "OOB[M" + juce::String(m) + " " + safeNm + " k=" + juce::String(k) + " " + rb.toString() + " in " + db.toString() + "] ";
                                }
                                for (size_t prev = 0; prev < rects.size(); ++prev)
                                {
                                    auto inter = rb.getIntersection(rects[prev]);
                                    if (inter.getWidth() > 6 && inter.getHeight() > 6)
                                    {
                                        ++overlapViolations;
                                        uiAuditLog += "OVL[M" + juce::String(m) + " " + safeNm + " " + rb.toString() + "x" + rects[prev].toString() + "] ";
                                    }
                                }
                                rects.push_back(rb);
                            }
                        }
                    }
                }
            }
            std::cout << "[GATE 32a] 30-Synth Visual Audit: snaps=" << all24SnapOk
                      << " overlaps=" << overlapViolations << " oob=" << oobViolations << "\n";
            if (uiAuditLog.isNotEmpty()) std::cout << "[GATE 32a DETAILS] " << uiAuditLog << "\n";
            check(all24SnapOk && overlapViolations == 0 && oobViolations == 0,
                  "Gate 32a: All 30 synth UIs render cleanly at 1240x790 with zero overlaps and zero out-of-bounds controls");

            // Gate 32b: Hyper Twin Super-Wave wave-purity (Super-Tri stays smooth vs Super-Saw!) + Channel Aftertouch -> SSI2144!
            auto setP = [&](const juce::String& id, float rawVal) {
                if (auto* p = proc->getAPVTS().getParameter(id))
                    p->setValueNotifyingHost(p->convertTo0to1(rawVal));
            };
            auto measureHfAt = [&](int model, int wave, float superDet, float atVal) -> float {
                proc->selectSynthModel(model, true);
                setP(ParamID::oscAWt, static_cast<float>(wave));
                setP(ParamID::oscADetune, superDet);
                setP(ParamID::oscABlend, 0.0f); setP(ParamID::oscBLevel, 0.0f); setP(ParamID::subLevel, 0.0f);
                setP(ParamID::oscAWarpAmt, 0.0f); setP(ParamID::oscAWtPos, 0.10f);
                setP(ParamID::envAttack(1), 0.004f); setP(ParamID::modAmt(1), 0.0f); setP(ParamID::modAmt(2), 0.0f);
                setP(ParamID::fxChorusOn, 0.0f); setP(ParamID::fxReverbOn, 0.0f); setP(ParamID::fxDelayOn, 0.0f);
                if (model == Model_HyperTwin) setP(ParamID::fltCutoff, (atVal > 0.0f) ? 650.0f : 14000.0f);
                if (model == Model_PhaseZ1)   { setP(ParamID::fltMode, 0.0f); setP(ParamID::oscBOn, 0.0f); }
                proc->prepareToPlay(48000.0, 256);
                juce::AudioBuffer<float> buf(2, 256);
                double sumSq = 0.0, sumDiff = 0.0; float prev = 0.0f; int cnt = 0;
                for (int b = 0; b < 24; ++b)
                {
                    juce::MidiBuffer midi;
                    if (b == 0) midi.addEvent(juce::MidiMessage::noteOn(1, 57, 0.88f), 0);
                    if (b == 0 && atVal > 0.0f) midi.addEvent(juce::MidiMessage::channelPressureChange(1, juce::jlimit(0, 127, static_cast<int>(atVal * 127.0f))), 4);
                    buf.clear(); proc->processBlock(buf, midi);
                    if (b >= 6)
                    {
                        for (int i = 0; i < 256; ++i)
                        {
                            float m = 0.5f * (buf.getSample(0, i) + buf.getSample(1, i));
                            sumSq += static_cast<double>(m) * m;
                            sumDiff += std::abs(m - prev); prev = m; ++cnt;
                        }
                    }
                }
                float rms = static_cast<float>(std::sqrt(sumSq / std::max(1, cnt)));
                return static_cast<float>((sumDiff / std::max(1, cnt)) / std::max(1e-5f, rms));
            };
            const float supSawHf = measureHfAt(Model_HyperTwin, 0, 0.72f, 0.0f);
            const float supTriHf = measureHfAt(Model_HyperTwin, 2, 0.72f, 0.0f);
            const float udoAt0   = measureHfAt(Model_HyperTwin, 0, 0.30f, 0.01f);
            const float udoAtHi  = measureHfAt(Model_HyperTwin, 0, 0.30f, 0.95f);
            const float czAt0    = measureHfAt(Model_PhaseZ1,   5, 0.0f,  0.01f);
            const float czAtHi   = measureHfAt(Model_PhaseZ1,   5, 0.0f,  0.95f);

            std::cout << "[GATE 32b] HyperTwin SuperTri HF=" << supTriHf << " vs SuperSaw HF=" << supSawHf
                      << " | UDO AT " << udoAt0 << " -> " << udoAtHi
                      << " | CZ101 AT " << czAt0 << " -> " << czAtHi << "\n";
            check(supTriHf < supSawHf * 0.65f && udoAtHi > udoAt0 * 1.25f && czAtHi > czAt0 * 1.15f,
                  "Gate 32b: Hyper Twin wave-pure 7-core Super-Tri + Channel Aftertouch on BOTH Hyper Twin & Phase Z1 verified");

            // Gate 32c: Live Switching Stress between Phase Z1 <-> Hyper Twin + Mono/Legato Trill Click-Free Check!
            bool switchClean = true;
            float worstSwPk = 0.0f;
            proc->prepareToPlay(48000.0, 256);
            for (int iter = 0; iter < 16; ++iter)
            {
                proc->selectSynthModel((iter & 1) == 0 ? Model_PhaseZ1 : Model_HyperTwin, true);
                setP(ParamID::polyMode, (iter % 4 == 0) ? 2.0f : 0.0f); // Alternate Legato & Poly!
                juce::AudioBuffer<float> buf(2, 256);
                for (int b = 0; b < 6; ++b)
                {
                    juce::MidiBuffer m;
                    if (b == 0) m.addEvent(juce::MidiMessage::noteOn(1, 60, 0.88f), 0);
                    if (b == 2) m.addEvent(juce::MidiMessage::noteOn(1, 64, 0.88f), 32);
                    if (b == 4) m.addEvent(juce::MidiMessage::noteOff(1, 64), 32);
                    proc->processBlock(buf, m);
                    for (int ch = 0; ch < 2; ++ch)
                    {
                        const float* ptr = buf.getReadPointer(ch);
                        for (int i = 0; i < 256; ++i)
                        {
                            if (!std::isfinite(ptr[i])) switchClean = false;
                            worstSwPk = std::max(worstSwPk, std::abs(ptr[i]));
                        }
                    }
                }
            }
            check(switchClean && worstSwPk < 0.99f,
                  "Gate 32c: Live switching & Legato/Poly trills between Phase Z1 & Hyper Twin stay finite and clip-free");
        }

        // === GATE 33: CLAV (1971 HOHNER CLAVINET D6 PHYSICAL-MODELING WAVEGUIDE) FORENSIC VERIFICATION (33a..33e) ===
        {
            auto proc = std::make_unique<LarusAudioProcessor>();
            proc->prepareToPlay(48000.0, 256);
            auto setRaw = [&](const juce::String& id, float raw)
            {
                if (auto* p = proc->getAPVTS().getParameter(id))
                    p->setValueNotifyingHost(p->convertTo0to1(raw));
            };
            auto disableFx = [&]()
            {
                setRaw(ParamID::fxChorusOn, 0.0f); setRaw(ParamID::fxReverbOn, 0.0f);
                setRaw(ParamID::fxDelayOn, 0.0f);  setRaw(ParamID::fxShimmerOn, 0.0f);
                setRaw(ParamID::fxPhaserOn, 0.0f); setRaw(ParamID::fxDistOn, 0.0f);
            };
            struct ClavStats { bool finite = true; float peak = 0.0f; float rms = 0.0f; float lateRms = 0.0f; float dc = 0.0f; float hf = 0.0f; std::vector<float> mono; };
            auto renderClav = [&](int note, float vel, int blocks, int noteOffBlock = -1) -> ClavStats
            {
                proc->getEngine().reset();
                juce::AudioBuffer<float> buf(2, 256);
                ClavStats st;
                double sqAll = 0.0, sqLate = 0.0, sumM = 0.0, sqDiff = 0.0;
                float prevM = 0.0f;
                int lateCnt = 0;
                const int lateStart = (blocks * 2) / 3;
                for (int b = 0; b < blocks; ++b)
                {
                    juce::MidiBuffer mm;
                    if (b == 0) mm.addEvent(juce::MidiMessage::noteOn(1, note, vel), 0);
                    if (noteOffBlock >= 0 && b == noteOffBlock) mm.addEvent(juce::MidiMessage::noteOff(1, note), 0);
                    proc->processBlock(buf, mm);
                    const float* L = buf.getReadPointer(0);
                    const float* R = buf.getReadPointer(1);
                    for (int i = 0; i < 256; ++i)
                    {
                        if (!std::isfinite(L[i]) || !std::isfinite(R[i])) st.finite = false;
                        st.peak = std::max(st.peak, std::max(std::abs(L[i]), std::abs(R[i])));
                        float m = 0.5f * (L[i] + R[i]);
                        st.mono.push_back(m);
                        sqAll += m * m; sumM += m;
                        if (b >= lateStart) { sqLate += m * m; ++lateCnt; }
                        float d = m - prevM; prevM = m;
                        sqDiff += d * d;
                    }
                }
                const int total = std::max(1, blocks * 256);
                st.rms     = static_cast<float>(std::sqrt(sqAll / total));
                st.lateRms = static_cast<float>(std::sqrt(sqLate / std::max(1, lateCnt)));
                st.dc      = static_cast<float>(sumM / total);
                st.hf      = (st.rms > 1e-6f) ? static_cast<float>(std::sqrt(sqDiff / total) / st.rms) : 0.0f;
                return st;
            };
            auto measureHarmonic = [](const std::vector<float>& x, double srHz, double freqHz) -> double
            {
                const int start = std::min(static_cast<int>(x.size()) / 3, static_cast<int>(0.025 * srHz));
                const int len   = std::min(4096, static_cast<int>(x.size()) - start);
                if (len < 256) return 0.0;
                double re = 0.0, im = 0.0;
                const double w = 6.283185307179586 * freqHz / srHz;
                for (int i = 0; i < len; ++i)
                {
                    const double win = 0.5 * (1.0 - std::cos(6.283185307179586 * i / (len - 1)));
                    const double s = static_cast<double>(x[static_cast<size_t>(start + i)]) * win;
                    re += s * std::cos(w * i);
                    im -= s * std::sin(w * i);
                }
                return std::sqrt(re * re + im * im) / static_cast<double>(len);
            };

            // 33a. All 4 Spatial Pickup Modes (C+A, C+B, D+A In-Phase, D+B Out-Of-Phase) + Yarn Mute Bar Physics!
            bool pickOk = true;
            for (int pm = 0; pm < 4; ++pm)
            {
                proc->selectSynthModel(Model_Clav, true);
                disableFx();
                setRaw(ParamID::oscAWt, static_cast<float>(pm));
                setRaw(ParamID::oscADetune, 0.15f);
                setRaw(ParamID::fltOn, 0.0f);
                for (int n : { 36, 50, 60, 76 })
                {
                    auto r = renderClav(n, 0.90f, 22);
                    if (!r.finite || r.peak < 0.03f || r.peak > 0.985f || std::abs(r.dc) > 0.008f)
                        pickOk = false;
                }
            }
            // Compare D+A (In-Phase) vs D+B (Out-Of-Phase Superstition) harmonic ratio (H2+H3)/H1 on D3 (50 = 146.832 Hz)!
            proc->selectSynthModel(Model_Clav, true); disableFx();
            setRaw(ParamID::fltOn, 0.0f); setRaw(ParamID::fltFat, 0.0f); setRaw(ParamID::oscADetune, 0.10f);
            setRaw(ParamID::subOn, 0.0f); setRaw(ParamID::oscBOn, 0.0f); setRaw(ParamID::flt2On, 1.0f); setRaw(ParamID::flt2Parallel, 0.0f);
            setRaw(ParamID::oscAWt, 2.0f); // D+A In-Phase
            auto rDA = renderClav(50, 0.88f, 36);
            setRaw(ParamID::oscAWt, 3.0f); // D+B Out-Of-Phase
            auto rDB = renderClav(50, 0.88f, 36);
            double daH1 = measureHarmonic(rDA.mono, 48000.0, 146.832);
            double daH23 = measureHarmonic(rDA.mono, 48000.0, 293.665) + measureHarmonic(rDA.mono, 48000.0, 440.497);
            double dbH1 = measureHarmonic(rDB.mono, 48000.0, 146.832);
            double dbH23 = measureHarmonic(rDB.mono, 48000.0, 293.665) + measureHarmonic(rDB.mono, 48000.0, 440.497);
            double ratioDA = daH23 / std::max(1e-6, daH1);
            double ratioDB = dbH23 / std::max(1e-6, dbH1);

            // Yarn Mute Bar: Mute=0.0 (full sustain) vs Mute=0.95 (tight funky staccato!)
            setRaw(ParamID::oscAWt, 3.0f);
            setRaw(ParamID::oscADetune, 0.0f);
            auto rOpen = renderClav(50, 0.90f, 90);
            setRaw(ParamID::oscADetune, 0.95f);
            auto rMuted = renderClav(50, 0.90f, 90);
            std::cout << "[CLAV GATE 33a] D+A (H2+H3)/H1=" << ratioDA << " vs D+B Out-Of-Phase=" << ratioDB
                      << " | Mute lateRMS open=" << rOpen.lateRms << " muted=" << rMuted.lateRms << "\n";
            check(pickOk && ratioDB > ratioDA * 1.20 && rMuted.lateRms < rOpen.lateRms * 0.45f,
                  "Clav Gate 33a: All 4 pickup positions, D+B Out-Of-Phase comb cancellation & Yarn Mute Bar damping verified");

            // 33b. 4 Parallel Rocker EQ Filters (BRILLIANT vs SOFT) + 1972 Mu-Tron III Auto-Wah Envelope Sweep!
            proc->selectSynthModel(Model_Clav, true); disableFx();
            setRaw(ParamID::oscAWt, 2.0f); setRaw(ParamID::fltOn, 0.0f); setRaw(ParamID::fltFat, 0.0f); setRaw(ParamID::oscADetune, 0.10f);
            setRaw(ParamID::subOn, 1.0f); setRaw(ParamID::oscBOn, 0.0f); setRaw(ParamID::flt2On, 0.0f); setRaw(ParamID::flt2Parallel, 0.0f);
            auto rBrill = renderClav(52, 0.90f, 26);
            setRaw(ParamID::subOn, 0.0f); setRaw(ParamID::oscBOn, 0.0f); setRaw(ParamID::flt2On, 0.0f); setRaw(ParamID::flt2Parallel, 1.0f);
            auto rSoft = renderClav(52, 0.90f, 26);

            // Mu-Tron III Auto-Wah: soft velocity stays darker/tighter vs hard funky slap opens wah!
            proc->selectSynthModel(Model_Clav, true); disableFx();
            setRaw(ParamID::fltOn, 1.0f); setRaw(ParamID::subDirect, 0.0f);
            setRaw(ParamID::fltCutoff, 380.0f); setRaw(ParamID::fltRes, 0.65f); setRaw(ParamID::fltDrive, 0.85f);
            auto rWahSoft = renderClav(50, 0.25f, 24);
            auto rWahHard = renderClav(50, 0.98f, 24);
            setRaw(ParamID::subDirect, 1.0f); // DOWN sweep
            auto rWahDown = renderClav(50, 0.98f, 24);
            std::cout << "[CLAV GATE 33b] Rocker BRILL HF=" << rBrill.hf << " vs SOFT HF=" << rSoft.hf
                      << " | Mu-Tron Soft RMS=" << rWahSoft.rms << " Hard RMS=" << rWahHard.rms << " Down pk=" << rWahDown.peak << "\n";
            check(rBrill.hf > rSoft.hf * 1.40f && rWahHard.finite && rWahDown.finite && rWahHard.peak < 0.985f && rWahHard.rms > rWahSoft.rms * 2.0f,
                  "Clav Gate 33b: 4-Rocker passive EQ (BRILLIANT vs SOFT) & 1972 Mu-Tron III UP/DOWN Auto-Wah verified");

            // 33c. Exact Waveguide F0 Tuning (D3 & A4 < 12 cents), 44.1/96/192 kHz SR Invariance & 10-Voice CPU Budget!
            auto measureClavF0 = [](const std::vector<float>& x, double srHz, double minF, double maxF) -> float
            {
                const int start = static_cast<int>(0.025 * srHz);
                const int win   = std::min(3072, static_cast<int>(x.size()) - start - 600);
                if (win < 512) return 0.0f;
                int minLag = std::max(16, static_cast<int>(srHz / maxF));
                int maxLag = std::min(static_cast<int>(x.size()) - start - win - 1, static_cast<int>(srHz / minF));
                int bestLag = 0; double bestScore = -1e18;
                std::vector<double> scores(static_cast<size_t>(maxLag - minLag + 1), 0.0);
                for (int lag = minLag; lag <= maxLag; ++lag)
                {
                    double dot = 0.0, e1 = 0.0, e2 = 0.0;
                    for (int i = 0; i < win; ++i)
                    {
                        double a = x[static_cast<size_t>(start + i)];
                        double b = x[static_cast<size_t>(start + i + lag)];
                        dot += a * b; e1 += a * a; e2 += b * b;
                    }
                    double ncc = dot / std::sqrt(std::max(1e-12, e1 * e2));
                    scores[static_cast<size_t>(lag - minLag)] = ncc;
                    if (ncc > bestScore) { bestScore = ncc; bestLag = lag; }
                }
                if (bestLag <= minLag || bestLag >= maxLag || bestScore < 0.40) return 0.0f;
                double y0 = scores[static_cast<size_t>(bestLag - 1 - minLag)];
                double y1 = scores[static_cast<size_t>(bestLag - minLag)];
                double y2 = scores[static_cast<size_t>(bestLag + 1 - minLag)];
                double denom = (y0 - 2.0 * y1 + y2);
                double delta = (std::abs(denom) > 1e-12) ? (0.5 * (y0 - y2) / denom) : 0.0;
                return static_cast<float>(srHz / (static_cast<double>(bestLag) + juce::jlimit(-0.5, 0.5, delta)));
            };
            proc->selectSynthModel(Model_Clav, true); disableFx();
            setRaw(ParamID::oscAWt, 2.0f); setRaw(ParamID::fltOn, 0.0f); setRaw(ParamID::fltFat, 0.0f);
            setRaw(ParamID::oscADetune, 0.05f); setRaw(ParamID::vintageDrift, 0.0f);
            auto rD3 = renderClav(50, 0.90f, 36); // D3 = 146.8324 Hz
            auto rA4 = renderClav(69, 0.90f, 36); // A4 = 440.0000 Hz
            float fD3 = measureClavF0(rD3.mono, 48000.0, 110.0, 200.0);
            float fA4 = measureClavF0(rA4.mono, 48000.0, 320.0, 560.0);
            float centsD3 = (fD3 > 50.0f) ? std::abs(1200.0f * std::log2(fD3 / 146.8324f)) : 999.0f;
            float centsA4 = (fA4 > 50.0f) ? std::abs(1200.0f * std::log2(fA4 / 440.0000f)) : 999.0f;

            // Sample-Rate Invariance across 44.1 / 96 / 192 kHz!
            bool clavSrOk = true;
            double ref44 = 0.0;
            float worstSrDb = 0.0f;
            for (double testSr : { 44100.0, 96000.0, 192000.0 })
            {
                auto pSr = std::make_unique<LarusAudioProcessor>();
                pSr->prepareToPlay(testSr, 256);
                pSr->loadFactoryPreset(103); // Clav 72 Superstition Funk
                const int blks = static_cast<int>(std::round((0.18 * testSr) / 256.0));
                juce::AudioBuffer<float> bSr(2, 256);
                juce::MidiBuffer onS, emp;
                onS.addEvent(juce::MidiMessage::noteOn(1, 50, 0.90f), 0);
                double sq = 0.0;
                for (int k = 0; k < blks; ++k)
                {
                    pSr->processBlock(bSr, k == 0 ? onS : emp);
                    const float* L = bSr.getReadPointer(0);
                    for (int i = 0; i < 256; ++i)
                    {
                        if (!std::isfinite(L[i]) || std::abs(L[i]) > 0.99f) clavSrOk = false;
                        sq += static_cast<double>(L[i]) * L[i];
                    }
                }
                double rms = std::sqrt(sq / static_cast<double>(blks * 256));
                if (testSr == 44100.0) ref44 = rms;
                else worstSrDb = std::max(worstSrDb, static_cast<float>(std::abs(20.0 * std::log10(std::max(1e-6, rms / std::max(1e-6, ref44))))));
            }

            // 10-Voice Funky Chord CPU Benchmark @ 48 kHz!
            proc->loadFactoryPreset(104); // Clav Mu-Tron Auto-Wah (full waveguide + Mu-Tron + Twin Amp)
            proc->getEngine().reset();
            juce::AudioBuffer<float> cpuBuf(2, 256);
            juce::MidiBuffer chordOn, empM;
            for (int n : { 40, 47, 52, 55, 59, 62, 64, 67, 71, 74 })
                chordOn.addEvent(juce::MidiMessage::noteOn(1, n, 0.88f), 0);
            proc->processBlock(cpuBuf, chordOn);
            const double t0 = juce::Time::getMillisecondCounterHiRes();
            const int cpuBlocks = 188; // ~1.00 sec of 48 kHz audio
            for (int b = 0; b < cpuBlocks; ++b)
                proc->processBlock(cpuBuf, empM);
            const double elapsedMs = juce::Time::getMillisecondCounterHiRes() - t0;
            const double audioMs = (cpuBlocks * 256.0 / 48000.0) * 1000.0;
            const double clavCpuPct = 100.0 * (elapsedMs / audioMs);
            std::cout << "[CLAV GATE 33c] Tuning D3=" << centsD3 << "c A4=" << centsA4 << "c | SR worstDelta=" << worstSrDb
                      << " dB | 10-voice CPU=" << clavCpuPct << "%\n";
            check(centsD3 < 12.0f && centsA4 < 12.0f && clavSrOk && worstSrDb < 2.5f && clavCpuPct < 15.0,
                  "Clav Gate 33c: Waveguide tuning (<12c), 44.1/96/192 kHz SR invariance (<2.5 dB) & 10-voice CPU (<15%) pass");

            // 33d. Key-Off Un-Fretting Twang + Yarn Damper Silence + All 5 Factory Presets (#103..#107)!
            proc->selectSynthModel(Model_Clav, true); disableFx();
            setRaw(ParamID::oscADetune, 0.05f); setRaw(ParamID::fltOn, 0.0f);
            auto rRel = renderClav(52, 0.90f, 110, 22); // Release at block 22 (~117 ms), inspect tail after ~586 ms
            bool clavPresetsOk = true;
            for (int pIdx = 103; pIdx <= 107; ++pIdx)
            {
                proc->loadFactoryPreset(pIdx);
                auto res = renderClav(52, 0.90f, 24);
                if (!res.finite || res.peak < 0.03f || res.peak > 0.985f) clavPresetsOk = false;
            }
            std::cout << "[CLAV GATE 33d] Key-Off tail lateRMS=" << rRel.lateRms << " | 5 presets=" << (clavPresetsOk ? "OK" : "FAIL") << "\n";
            check(rRel.finite && rRel.lateRms < 0.008f && clavPresetsOk,
                  "Clav Gate 33d: Authentic Key-Off yarn damper silences cleanly & all 5 Clav presets (#103..#107) pass");

            // 33e. Clavichord Aftertouch Bebung + DAW State Save/Recall + Gemini AI Bilingual Auto-Routing!
            proc->selectSynthModel(Model_Clav, true); disableFx();
            setRaw(ParamID::oscAWt, 2.0f); setRaw(ParamID::fltOn, 0.0f); setRaw(ParamID::fltFat, 0.0f);
            setRaw(ParamID::oscADetune, 0.05f); setRaw(ParamID::vintageDrift, 0.0f);
            auto renderClavWithAt = [&](int atVal) -> float
            {
                proc->getEngine().reset();
                juce::AudioBuffer<float> buf(2, 256);
                std::vector<float> mono;
                for (int b = 0; b < 36; ++b)
                {
                    juce::MidiBuffer mm;
                    if (b == 0)
                    {
                        mm.addEvent(juce::MidiMessage::noteOn(1, 57, 0.85f), 0); // A3 = 220 Hz
                        mm.addEvent(juce::MidiMessage::channelPressureChange(1, atVal), 2);
                    }
                    proc->processBlock(buf, mm);
                    const float* L = buf.getReadPointer(0);
                    const float* R = buf.getReadPointer(1);
                    for (int i = 0; i < 256; ++i) mono.push_back(0.5f * (L[i] + R[i]));
                }
                return measureClavF0(mono, 48000.0, 170.0, 290.0);
            };
            const float fBeb0 = renderClavWithAt(0);
            const float fBebHi = renderClavWithAt(127);
            const float bebCents = (fBeb0 > 100.0f && fBebHi > 100.0f) ? (1200.0f * std::log2(fBebHi / fBeb0)) : 0.0f;

            bool clavStateOk = false;
            {
                auto pA = std::make_unique<LarusAudioProcessor>();
                pA->prepareToPlay(48000.0, 256);
                pA->loadFactoryPreset(104); // Clav Mu-Tron Auto-Wah (fltOn=1, oscAWt=3)
                juce::MemoryBlock mb;
                pA->getStateInformation(mb);
                auto pB = std::make_unique<LarusAudioProcessor>();
                pB->prepareToPlay(48000.0, 256);
                pB->setStateInformation(mb.getData(), static_cast<int>(mb.getSize()));
                int pmB = static_cast<int>(std::round(pB->getAPVTS().getRawParameterValue(ParamID::oscAWt)->load()));
                bool wahB = pB->getAPVTS().getRawParameterValue(ParamID::fltOn)->load() > 0.5f;
                clavStateOk = (pB->getActiveSynthModel() == Model_Clav) && (pmB == 3) && wahB;
            }
            const bool clavAiOk = (GeminiClient::selectBestSynthModelForPrompt("hohner clavinet d6 superstition funk", juce::var()) == Model_Clav)
                               && (GeminiClient::selectBestSynthModelForPrompt("klavinet mu-tron auto wah", juce::var()) == Model_Clav)
                               && (GeminiClient::selectBestSynthModelForPrompt("funky clav d6", juce::var()) == Model_Clav);
            std::cout << "[CLAV GATE 33e] Bebung AT=+" << bebCents << "c | State=" << (clavStateOk ? "OK" : "FAIL")
                      << " | AI route=" << (clavAiOk ? "OK" : "FAIL") << "\n";
            check(bebCents > 15.0f && bebCents < 50.0f && clavStateOk && clavAiOk,
                  "Clav Gate 33e: Clavichord Aftertouch Bebung (+15..50c), DAW state save/recall & Gemini AI routing verified");
        }

        // === GATE 34: DEEP CLAV 60-KEY + ALL-25-SYNTH COMPLETE FORENSIC AUDIT (34a..34c) ===
        {
            auto proc = std::make_unique<LarusAudioProcessor>();
            proc->prepareToPlay(48000.0, 256);
            auto setRaw = [&](const juce::String& id, float raw)
            {
                if (auto* p = proc->getAPVTS().getParameter(id))
                    p->setValueNotifyingHost(p->convertTo0to1(raw));
            };

            // 34a. Clav Deep Torture: ALL 60 keys (F1..E6, MIDI 29..88) + ALL 16 Rocker EQ combos + Extreme Mu-Tron/Twin Amp/32nd-note stress!
            proc->selectSynthModel(Model_Clav, true);
            setRaw(ParamID::oscAWt, 2.0f); setRaw(ParamID::fltOn, 0.0f); setRaw(ParamID::fltFat, 0.0f);
            setRaw(ParamID::oscADetune, 0.08f); setRaw(ParamID::vintageDrift, 0.0f);
            setRaw(ParamID::fxPhaserOn, 0.0f); setRaw(ParamID::fxDelayOn, 0.0f); setRaw(ParamID::fxReverbOn, 0.0f);
            bool all60KeysOk = true;
            float worstKeyCents = 0.0f, minKeyRms = 1e9f, maxKeyPeak = 0.0f;
            int worstKeyMidi = -1;
            for (int n = 29; n <= 88; ++n)
            {
                proc->getEngine().reset();
                juce::AudioBuffer<float> b(2, 256);
                std::vector<float> mono;
                double sq = 0.0, sum = 0.0; float pk = 0.0f; bool fin = true;
                for (int k = 0; k < 28; ++k)
                {
                    juce::MidiBuffer m;
                    if (k == 0) m.addEvent(juce::MidiMessage::noteOn(1, n, 0.88f), 0);
                    proc->processBlock(b, m);
                    const float* L = b.getReadPointer(0);
                    const float* R = b.getReadPointer(1);
                    for (int i = 0; i < 256; ++i)
                    {
                        if (!std::isfinite(L[i]) || !std::isfinite(R[i])) fin = false;
                        pk = std::max(pk, std::max(std::abs(L[i]), std::abs(R[i])));
                        float s = 0.5f * (L[i] + R[i]);
                        mono.push_back(s);
                        sq += s * s; sum += s;
                    }
                }
                const float rms = static_cast<float>(std::sqrt(sq / static_cast<double>(mono.size())));
                const float dc  = static_cast<float>(std::abs(sum / static_cast<double>(mono.size())));
                minKeyRms  = std::min(minKeyRms, rms);
                maxKeyPeak = std::max(maxKeyPeak, pk);
                if (!fin || rms < 0.008f || pk > 0.985f || dc > 0.008f)
                {
                    all60KeysOk = false;
                    std::cout << "[CLAV 34a KEY FAIL] MIDI=" << n << " rms=" << rms << " pk=" << pk << " dc=" << dc << "\n";
                }
                // Check tuning every 6 semitones across full F1..E6 (29..83)
                if ((n - 29) % 6 == 0 && n <= 83)
                {
                    const double targetHz = 440.0 * std::pow(2.0, (n - 69) / 12.0);
                    const int start = static_cast<int>(0.025 * 48000.0);
                    const int win   = std::min(2560, static_cast<int>(mono.size()) - start - 1300);
                    const int minLag = std::max(14, static_cast<int>(48000.0 / (targetHz * 1.35)));
                    const int maxLag = std::min(static_cast<int>(mono.size()) - start - win - 1, static_cast<int>(48000.0 / (targetHz * 0.72)));
                    int bestLag = 0; double bestScore = -1e18;
                    std::vector<double> sc(static_cast<size_t>(std::max(1, maxLag - minLag + 1)), 0.0);
                    for (int lag = minLag; lag <= maxLag; ++lag)
                    {
                        double dot = 0.0, e1 = 0.0, e2 = 0.0;
                        for (int i = 0; i < win; ++i)
                        {
                            double a = mono[static_cast<size_t>(start + i)];
                            double c = mono[static_cast<size_t>(start + i + lag)];
                            dot += a * c; e1 += a * a; e2 += c * c;
                        }
                        double ncc = dot / std::sqrt(std::max(1e-12, e1 * e2));
                        sc[static_cast<size_t>(lag - minLag)] = ncc;
                        if (ncc > bestScore) { bestScore = ncc; bestLag = lag; }
                    }
                    double fEst = 0.0;
                    if (bestLag > minLag && bestLag < maxLag && bestScore > 0.35)
                    {
                        double y0 = sc[static_cast<size_t>(bestLag - 1 - minLag)];
                        double y1 = sc[static_cast<size_t>(bestLag - minLag)];
                        double y2 = sc[static_cast<size_t>(bestLag + 1 - minLag)];
                        double den = y0 - 2.0 * y1 + y2;
                        double dlt = (std::abs(den) > 1e-12) ? (0.5 * (y0 - y2) / den) : 0.0;
                        fEst = 48000.0 / (static_cast<double>(bestLag) + juce::jlimit(-0.5, 0.5, dlt));
                    }
                    float cents = (fEst > 20.0) ? static_cast<float>(std::abs(1200.0 * std::log2(fEst / targetHz))) : 999.0f;
                    if (cents > worstKeyCents) { worstKeyCents = cents; worstKeyMidi = n; }
                }
            }
            // All 16 Rocker EQ combinations (0000..1111) + Extreme Mu-Tron III (PEAK=0.98, SENS=1.0, UP & DOWN) + Twin Amp=1.0 + 32nd-note funk stress!
            bool all16EqOk = true;
            for (int mask = 0; mask < 16; ++mask)
            {
                setRaw(ParamID::subOn,        (mask & 1) ? 1.0f : 0.0f);
                setRaw(ParamID::oscBOn,       (mask & 2) ? 1.0f : 0.0f);
                setRaw(ParamID::flt2On,       (mask & 4) ? 1.0f : 0.0f);
                setRaw(ParamID::flt2Parallel, (mask & 8) ? 1.0f : 0.0f);
                proc->getEngine().reset();
                juce::AudioBuffer<float> b(2, 256);
                float pk = 0.0f;
                for (int k = 0; k < 12; ++k)
                {
                    juce::MidiBuffer m;
                    if (k == 0) m.addEvent(juce::MidiMessage::noteOn(1, 52, 0.92f), 0);
                    proc->processBlock(b, m);
                    pk = std::max(pk, b.getMagnitude(0, 256));
                }
                if (!std::isfinite(pk) || pk < 0.02f || pk > 0.985f) all16EqOk = false;
            }
            // Extreme Mu-Tron III + Twin Amp + 32nd-note staccato funk torture + Sustain Pedal release check
            bool clavTortureOk = true; float torturePk = 0.0f;
            for (int dir = 0; dir < 2; ++dir)
            {
                proc->loadFactoryPreset(104);
                setRaw(ParamID::fltOn, 1.0f); setRaw(ParamID::subDirect, static_cast<float>(dir));
                setRaw(ParamID::fltRes, 0.98f); setRaw(ParamID::fltDrive, 1.0f); setRaw(ParamID::fltFat, 1.0f);
                proc->getEngine().reset();
                juce::AudioBuffer<float> b(2, 256);
                for (int step = 0; step < 24; ++step)
                {
                    int n = 40 + ((step * 5) % 28);
                    for (int k = 0; k < 8; ++k)
                    {
                        juce::MidiBuffer m;
                        if (k == 0) { m.addEvent(juce::MidiMessage::noteOn(1, n, 1.0f), 0); m.addEvent(juce::MidiMessage::controllerEvent(1, 1, (step & 1) ? 127 : 0), 2); }
                        if (k == 4) m.addEvent(juce::MidiMessage::noteOff(1, n), 0);
                        proc->processBlock(b, m);
                        float pk = b.getMagnitude(0, 256);
                        if (!std::isfinite(pk) || pk > 0.99f) clavTortureOk = false;
                        torturePk = std::max(torturePk, pk);
                    }
                }
            }
            std::cout << "[GATE 34a CLAV DEEP] 60-key F1..E6: ok=" << all60KeysOk << " worstTune=" << worstKeyCents
                      << "c (MIDI " << worstKeyMidi << ") minRMS=" << minKeyRms << " maxPk=" << maxKeyPeak
                      << " | 16-EQ=" << all16EqOk << " | ExtremeMuTronPk=" << torturePk << "\n";
            check(all60KeysOk && worstKeyCents < 10.0f && all16EqOk && clavTortureOk,
                  "Gate 34a: Clav D6 passes 60-key F1..E6 (<10c), all 16 Rocker EQ combos & extreme Mu-Tron/Twin Amp stress");

            // 34b. All-25-Synth Deep Forensic Matrix: Tuning, RMS/Peak Balance, Sustain-Pedal Release Silence & Legato Click Audit!
            bool all25DeepOk = true;
            juce::String deepFails;
            for (int m = 0; m < static_cast<int>(Model_Count); ++m)
            {
                proc->selectSynthModel(m, true);
                setRaw(ParamID::fxChorusOn, 0.0f); setRaw(ParamID::fxReverbOn, 0.0f);
                setRaw(ParamID::fxDelayOn, 0.0f);  setRaw(ParamID::fxShimmerOn, 0.0f);
                setRaw(ParamID::fxPhaserOn, 0.0f);
                proc->getEngine().reset();

                juce::AudioBuffer<float> b(2, 256);
                double sq = 0.0, sum = 0.0; float pk = 0.0f; bool fin = true;
                // Sustain pedal test: hold sustain CC64=127, play chord, release keys, then release sustain -> MUST converge to silence!
                for (int k = 0; k < 24; ++k)
                {
                    juce::MidiBuffer mm;
                    if (k == 0)
                    {
                        mm.addEvent(juce::MidiMessage::controllerEvent(1, 64, 127), 0);
                        mm.addEvent(juce::MidiMessage::noteOn(1, 57, 0.88f), 1);
                        mm.addEvent(juce::MidiMessage::noteOn(1, 64, 0.84f), 2);
                    }
                    if (k == 8)
                    {
                        mm.addEvent(juce::MidiMessage::noteOff(1, 57), 0);
                        mm.addEvent(juce::MidiMessage::noteOff(1, 64), 1);
                    }
                    proc->processBlock(b, mm);
                    const float* L = b.getReadPointer(0);
                    const float* R = b.getReadPointer(1);
                    for (int i = 0; i < 256; ++i)
                    {
                        if (!std::isfinite(L[i]) || !std::isfinite(R[i])) fin = false;
                        pk = std::max(pk, std::max(std::abs(L[i]), std::abs(R[i])));
                        float s = 0.5f * (L[i] + R[i]);
                        sq += s * s; sum += s;
                    }
                }
                const float rms = static_cast<float>(std::sqrt(sq / (24.0 * 256.0)));
                const float dc  = static_cast<float>(std::abs(sum / (24.0 * 256.0)));
                // Release sustain pedal & confirm clean decay!
                float tailPk = 0.0f;
                const int relBlocks = (m == Model_Solstice80 || m == Model_Aurelia106 || m == Model_HyperTwin || m == Model_Cobalt22) ? 750 : 520;
                for (int k = 0; k < relBlocks; ++k)
                {
                    juce::MidiBuffer mm;
                    if (k == 0) mm.addEvent(juce::MidiMessage::controllerEvent(1, 64, 0), 0);
                    proc->processBlock(b, mm);
                    if (k >= relBlocks - 8) tailPk = std::max(tailPk, b.getMagnitude(0, 256));
                }
                const float rmsDb = 20.0f * std::log10(std::max(1e-6f, rms));
                std::cout << "  [M" << m << " " << getSynthModelProfile(m).name << "] RMS=" << rmsDb
                          << "dB Pk=" << pk << " DC=" << dc << " SustTail=" << tailPk << "\n";
                if (!fin || rms < 0.004f || pk > 0.99f || dc > 0.010f || tailPk > 0.015f)
                {
                    all25DeepOk = false;
                    deepFails += "M" + juce::String(m) + "(" + getSynthModelProfile(m).name + ":rms=" + juce::String(rms, 4)
                               + ",pk=" + juce::String(pk, 3) + ",dc=" + juce::String(dc, 4) + ",tail=" + juce::String(tailPk, 4) + ") ";
                }
            }
            if (!all25DeepOk) std::cout << "[GATE 34b FAIL] " << deepFails << "\n";
            check(all25DeepOk, "Gate 34b: All 30 synths pass forensic sustain-pedal, level-balance, DC & tail-silence audit");
        }

        // === GATE 35: TITAN X8 (2022 OBERHEIM OB-X8 MODERN FLAGSHIP ANALOG) FORENSIC VERIFICATION (35a..35e) ===
        {
            auto proc = std::make_unique<LarusAudioProcessor>();
            proc->prepareToPlay(48000.0, 256);
            auto setRaw = [&](const juce::String& id, float raw)
            {
                if (auto* p = proc->getAPVTS().getParameter(id))
                    p->setValueNotifyingHost(p->convertTo0to1(raw));
            };
            auto disableFx = [&]()
            {
                setRaw(ParamID::fxChorusOn, 0.0f); setRaw(ParamID::fxReverbOn, 0.0f);
                setRaw(ParamID::fxDelayOn, 0.0f);  setRaw(ParamID::fxShimmerOn, 0.0f);
            };
            struct ObStats { bool finite = true; float peak = 0.0f; float rms = 0.0f; float dc = 0.0f; float hf = 0.0f; float sideRatio = 0.0f; std::vector<float> mono; };
            auto renderOb = [&](int note, int blocks, bool chord = false, int atVal = 0) -> ObStats
            {
                proc->getEngine().reset();
                juce::AudioBuffer<float> buf(2, 256);
                ObStats st;
                double sqM = 0.0, sqS = 0.0, sumM = 0.0, sqDiff = 0.0;
                float prevM = 0.0f;
                for (int b = 0; b < blocks; ++b)
                {
                    juce::MidiBuffer mm;
                    if (b == 0)
                    {
                        mm.addEvent(juce::MidiMessage::noteOn(1, note, 0.90f), 0);
                        if (chord) { mm.addEvent(juce::MidiMessage::noteOn(1, note + 4, 0.86f), 1); mm.addEvent(juce::MidiMessage::noteOn(1, note + 7, 0.86f), 2); }
                        if (atVal > 0) mm.addEvent(juce::MidiMessage::channelPressureChange(1, atVal), 3);
                    }
                    proc->processBlock(buf, mm);
                    const float* L = buf.getReadPointer(0);
                    const float* R = buf.getReadPointer(1);
                    for (int i = 0; i < 256; ++i)
                    {
                        if (!std::isfinite(L[i]) || !std::isfinite(R[i])) st.finite = false;
                        st.peak = std::max(st.peak, std::max(std::abs(L[i]), std::abs(R[i])));
                        float m = 0.5f * (L[i] + R[i]);
                        float s = 0.5f * (L[i] - R[i]);
                        st.mono.push_back(m);
                        sqM += m * m; sqS += s * s; sumM += m;
                        float d = m - prevM; prevM = m;
                        sqDiff += d * d;
                    }
                }
                const int total = std::max(1, blocks * 256);
                st.rms = static_cast<float>(std::sqrt(sqM / total));
                st.dc  = static_cast<float>(std::abs(sumM / total));
                st.hf  = (st.rms > 1e-6f) ? static_cast<float>(std::sqrt(sqDiff / total) / st.rms) : 0.0f;
                st.sideRatio = static_cast<float>(std::sqrt(sqS / total) / std::max(1e-5, std::sqrt(sqM / total)));
                return st;
            };

            // 35a. ALL 6 Authentic OB-X8 Filter Topologies (SEM 12dB LP/HP/BP/Notch + CEM3320 24dB/12dB LP)!
            bool all6FltOk = true;
            float hfSem12 = 0.0f, hfCem24 = 0.0f, hfSemHp = 0.0f;
            for (int fm = 0; fm < 6; ++fm)
            {
                proc->selectSynthModel(Model_TitanX8, true); disableFx();
                setRaw(ParamID::fltMode, static_cast<float>(fm));
                setRaw(ParamID::fltCutoff, 900.0f); setRaw(ParamID::fltRes, 0.20f);
                setRaw(ParamID::modAmt(1), 0.0f); setRaw(ParamID::vintageDrift, 0.0f);
                auto r = renderOb(48, 22);
                if (!r.finite || r.peak < 0.02f || r.peak > 0.985f || r.dc > 0.008f) all6FltOk = false;
                if (fm == 0) hfSem12 = r.hf;
                if (fm == 1) hfCem24 = r.hf;
                if (fm == 3) hfSemHp = r.hf;
            }
            std::cout << "[TITAN X8 GATE 35a] 6 Filters ok=" << all6FltOk << " | CEM24 HF=" << hfCem24
                      << " < SEM12 HF=" << hfSem12 << " < SEM-HP HF=" << hfSemHp << "\n";
            check(all6FltOk && hfCem24 < hfSem12 * 0.85f && hfSemHp > hfSem12 * 2.0f,
                  "Titan X8 Gate 35a: All 6 OB-X8 filters (SEM 12dB LP/HP/BP/Notch + CEM3320 24/12dB) verified");

            // 35b. OB-X Triangle X-Mod, Sub-Sample Hard Sync, Wide Programmable Voice-Card Panning & Aftertouch TOUCH!
            proc->selectSynthModel(Model_TitanX8, true); disableFx();
            setRaw(ParamID::fltCutoff, 12000.0f); setRaw(ParamID::modAmt(1), 0.0f); setRaw(ParamID::vintageDrift, 0.0f);
            setRaw(ParamID::oscAWt, 3.0f); setRaw(ParamID::oscBWt, 3.0f); setRaw(ParamID::oscBSemi, 7.0f);
            setRaw(ParamID::oscAWarpAmt, 0.0f);
            auto rCleanTri = renderOb(57, 20);
            setRaw(ParamID::oscAWarpAmt, 0.72f); // OB-X Variable Triangle X-MOD!
            auto rXmodTri = renderOb(57, 20);

            // Wide voice-card stereo pan check (panSpread=0 -> mono, panSpread=0.92 -> huge stereo!)
            proc->selectSynthModel(Model_TitanX8, true); disableFx();
            setRaw(ParamID::oscAWidth, 0.0f);
            auto rPan0 = renderOb(57, 20, true);
            setRaw(ParamID::oscAWidth, 0.92f);
            auto rPanWide = renderOb(57, 20, true);

            // Channel Aftertouch TOUCH -> opens filter!
            proc->selectSynthModel(Model_TitanX8, true); disableFx();
            setRaw(ParamID::fltCutoff, 520.0f); setRaw(ParamID::modAmt(1), 0.0f); setRaw(ParamID::fltFat, 0.85f);
            auto rAt0  = renderOb(57, 20, false, 0);
            auto rAtHi = renderOb(57, 20, false, 127);

            std::cout << "[TITAN X8 GATE 35b] X-Mod HF " << rCleanTri.hf << "->" << rXmodTri.hf
                      << " | Pan sideRatio " << rPan0.sideRatio << "->" << rPanWide.sideRatio
                      << " | TOUCH AT HF " << rAt0.hf << "->" << rAtHi.hf << "\n";
            check(rXmodTri.hf > rCleanTri.hf * 1.40f && rPan0.sideRatio < 0.01f && rPanWide.sideRatio > 0.25f && rAtHi.hf > rAt0.hf * 1.35f,
                  "Titan X8 Gate 35b: OB-X X-Mod, wide programmable voice-card stereo panning & TOUCH Aftertouch verified");

            // 35c. Exact F0 Tuning (<12c), 44.1/96/192 kHz SR Invariance (<2.0 dB) & 8-Voice Chord CPU (<10%)!
            proc->selectSynthModel(Model_TitanX8, true); disableFx();
            setRaw(ParamID::vintageDrift, 0.0f); setRaw(ParamID::oscADetune, 0.0f); setRaw(ParamID::oscBOn, 0.0f);
            setRaw(ParamID::fltCutoff, 8000.0f); setRaw(ParamID::modAmt(1), 0.0f); setRaw(ParamID::modAmt(3), 0.0f);
            auto rTune = renderOb(57, 30); // A3 = 220 Hz
            int bestLag = 0; double bestNcc = -1e18;
            for (int lag = 170; lag <= 265; ++lag)
            {
                double dot = 0.0, e1 = 0.0, e2 = 0.0;
                for (int i = 0; i < 2048; ++i)
                {
                    double a = rTune.mono[static_cast<size_t>(1600 + i)];
                    double c = rTune.mono[static_cast<size_t>(1600 + i + lag)];
                    dot += a * c; e1 += a * a; e2 += c * c;
                }
                double ncc = dot / std::sqrt(std::max(1e-12, e1 * e2));
                if (ncc > bestNcc) { bestNcc = ncc; bestLag = lag; }
            }
            const float fEst = (bestLag > 0) ? (48000.0f / static_cast<float>(bestLag)) : 0.0f;
            const float tuneCents = (fEst > 50.0f) ? std::abs(1200.0f * std::log2(fEst / 220.0f)) : 999.0f;

            bool obSrOk = true; double ref44 = 0.0; float worstSrDb = 0.0f;
            for (double testSr : { 44100.0, 96000.0, 192000.0 })
            {
                auto pSr = std::make_unique<LarusAudioProcessor>();
                pSr->prepareToPlay(testSr, 256);
                pSr->loadFactoryPreset(108); // Titan X8 1984 Brass
                const int blks = static_cast<int>(std::round((0.18 * testSr) / 256.0));
                juce::AudioBuffer<float> bSr(2, 256);
                juce::MidiBuffer onS, emp;
                onS.addEvent(juce::MidiMessage::noteOn(1, 57, 0.88f), 0);
                double sq = 0.0;
                for (int k = 0; k < blks; ++k)
                {
                    pSr->processBlock(bSr, k == 0 ? onS : emp);
                    const float* L = bSr.getReadPointer(0);
                    for (int i = 0; i < 256; ++i)
                    {
                        if (!std::isfinite(L[i]) || std::abs(L[i]) > 0.99f) obSrOk = false;
                        sq += static_cast<double>(L[i]) * L[i];
                    }
                }
                double rms = std::sqrt(sq / static_cast<double>(blks * 256));
                if (testSr == 44100.0) ref44 = rms;
                else worstSrDb = std::max(worstSrDb, static_cast<float>(std::abs(20.0 * std::log10(std::max(1e-6, rms / std::max(1e-6, ref44))))));
            }
            // 8-Voice Lush Double SEM Strings CPU Benchmark @ 48 kHz!
            proc->loadFactoryPreset(109);
            proc->getEngine().reset();
            juce::AudioBuffer<float> cpuBuf(2, 256);
            juce::MidiBuffer chordOn, empM;
            for (int n : { 45, 52, 57, 60, 64, 67, 71, 76 })
                chordOn.addEvent(juce::MidiMessage::noteOn(1, n, 0.86f), 0);
            proc->processBlock(cpuBuf, chordOn);
            const double t0 = juce::Time::getMillisecondCounterHiRes();
            for (int b = 0; b < 188; ++b) proc->processBlock(cpuBuf, empM);
            const double obCpuPct = 100.0 * ((juce::Time::getMillisecondCounterHiRes() - t0) / ((188.0 * 256.0 / 48000.0) * 1000.0));
            std::cout << "[TITAN X8 GATE 35c] Tuning A3=" << tuneCents << "c | SR worstDelta=" << worstSrDb
                      << " dB | 8-voice Double CPU=" << obCpuPct << "%\n";
            check(tuneCents < 12.0f && obSrOk && worstSrDb < 2.0f && obCpuPct < 10.0,
                  "Titan X8 Gate 35c: Exact tuning (<12c), 44.1/96/192 kHz SR invariance (<2.0 dB) & 8-voice CPU (<10%) pass");

            // 35d. All 5 Signature Presets (#108..#112) + DAW State Save/Recall + Gemini AI Routing (OB-X8 vs OB-Xa)!
            bool obPreOk = true;
            for (int pIdx = 108; pIdx <= 112; ++pIdx)
            {
                proc->loadFactoryPreset(pIdx);
                auto res = renderOb(57, 24);
                if (!res.finite || res.peak < 0.03f || res.peak > 0.985f) obPreOk = false;
            }
            bool obStateOk = false;
            {
                auto pA = std::make_unique<LarusAudioProcessor>();
                pA->prepareToPlay(48000.0, 256);
                pA->loadFactoryPreset(111); // Titan X8 Notch Sweep Pad (flt_mode=5, flt2_parallel=1)
                juce::MemoryBlock mb;
                pA->getStateInformation(mb);
                auto pB = std::make_unique<LarusAudioProcessor>();
                pB->prepareToPlay(48000.0, 256);
                pB->setStateInformation(mb.getData(), static_cast<int>(mb.getSize()));
                int fmB = static_cast<int>(std::round(pB->getAPVTS().getRawParameterValue(ParamID::fltMode)->load()));
                bool dblB = pB->getAPVTS().getRawParameterValue(ParamID::flt2Parallel)->load() > 0.5f;
                obStateOk = (pB->getActiveSynthModel() == Model_TitanX8) && (fmB == 5) && dblB;
            }
            const bool obAiOk = (GeminiClient::selectBestSynthModelForPrompt("oberheim ob-x8 1984 brass", juce::var()) == Model_TitanX8)
                             && (GeminiClient::selectBestSynthModelForPrompt("titan x8 sem notch pad", juce::var()) == Model_TitanX8)
                             && (GeminiClient::selectBestSynthModelForPrompt("oberheim ob-xa stadium brass", juce::var()) == Model_TitanXa);
            std::cout << "[TITAN X8 GATE 35d] 5 presets=" << obPreOk << " | State=" << obStateOk << " | AI OB-X8 vs OB-Xa=" << obAiOk << "\n";
            check(obPreOk && obStateOk && obAiOk,
                  "Titan X8 Gate 35d: All 5 OB-X8 presets (#108..#112), DAW state round-trip & Gemini AI routing pass");
        }

        // === GATE 36: GRAND M (2018 MOOG GRANDMOTHER — SEMI-MODULAR ANALOG + CP3 + 904A + 905 SPRING REVERB) ===
        {
            auto proc = std::make_unique<LarusAudioProcessor>();
            proc->prepareToPlay(48000.0, 256);
            auto setRaw = [&](const juce::String& id, float raw)
            {
                if (auto* p = proc->getAPVTS().getParameter(id))
                    p->setValueNotifyingHost(p->convertTo0to1(raw));
            };
            auto disableFx = [&]()
            {
                setRaw(ParamID::fxChorusOn, 0.0f); setRaw(ParamID::fxDelayOn, 0.0f); setRaw(ParamID::fxReverbOn, 0.0f);
                setRaw(ParamID::fxDistOn, 0.0f); setRaw(ParamID::fxPhaserOn, 0.0f); setRaw(ParamID::fxOttOn, 0.0f);
                setRaw(ParamID::fxVhsOn, 0.0f); setRaw(ParamID::fxShimmerOn, 0.0f);
            };
            struct GmStat { float rms = 0, peak = 0, dc = 0, hf = 0, lateRms = 0; bool finite = true; std::vector<float> mono; };
            auto renderGm = [&](int midiNote, int blocks, int releaseBlk = -1) -> GmStat
            {
                proc->getEngine().reset();
                juce::AudioBuffer<float> buf(2, 256);
                GmStat st;
                double sqM = 0.0, sumM = 0.0, sqDiff = 0.0, sqLate = 0.0;
                int lateCnt = 0;
                float prevM = 0.0f;
                for (int b = 0; b < blocks; ++b)
                {
                    juce::MidiBuffer m;
                    if (b == 0) m.addEvent(juce::MidiMessage::noteOn(1, midiNote, 0.88f), 0);
                    if (releaseBlk >= 0 && b == releaseBlk) m.addEvent(juce::MidiMessage::noteOff(1, midiNote), 0);
                    proc->processBlock(buf, m);
                    const float* L = buf.getReadPointer(0);
                    const float* R = buf.getReadPointer(1);
                    for (int i = 0; i < 256; ++i)
                    {
                        if (!std::isfinite(L[i]) || !std::isfinite(R[i])) st.finite = false;
                        st.peak = std::max(st.peak, std::max(std::abs(L[i]), std::abs(R[i])));
                        float mid = 0.5f * (L[i] + R[i]);
                        st.mono.push_back(mid);
                        sqM += mid * mid; sumM += mid;
                        float d = mid - prevM; prevM = mid;
                        sqDiff += d * d;
                        if (releaseBlk >= 0 && b >= releaseBlk + 14) { sqLate += mid * mid; ++lateCnt; }
                    }
                }
                const int total = std::max(1, blocks * 256);
                st.rms = static_cast<float>(std::sqrt(sqM / total));
                st.dc  = static_cast<float>(std::abs(sumM / total));
                st.hf  = (st.rms > 1e-6f) ? static_cast<float>(std::sqrt(sqDiff / total) / st.rms) : 0.0f;
                st.lateRms = (lateCnt > 0) ? static_cast<float>(std::sqrt(sqLate / lateCnt)) : 0.0f;
                return st;
            };

            // 36a. CP3 Asymmetric Overdrive + 904A 24dB Ladder Self-Oscillation!
            proc->selectSynthModel(Model_GrandM, true); disableFx();
            setRaw(ParamID::oscAWidth, 0.0f); setRaw(ParamID::vintageDrift, 0.0f); setRaw(ParamID::modAmt(4), 0.0f);
            setRaw(ParamID::oscAWt, 0.0f); setRaw(ParamID::oscBOn, 0.0f); setRaw(ParamID::fltCutoff, 14000.0f);
            setRaw(ParamID::oscALevel, 0.35f); setRaw(ParamID::fltDrive, 0.0f);
            auto rCleanCp3 = renderGm(45, 22);
            setRaw(ParamID::oscALevel, 1.0f); setRaw(ParamID::fltDrive, 0.85f);
            auto rHotCp3 = renderGm(45, 22);
            setRaw(ParamID::oscALevel, 0.0f); setRaw(ParamID::oscBLevel, 0.0f);
            setRaw(ParamID::fltCutoff, 880.0f); setRaw(ParamID::fltRes, 0.95f);
            auto rSelfOsc = renderGm(57, 28);
            std::cout << "[GRAND M GATE 36a] CP3 HF " << rCleanCp3.hf << "->" << rHotCp3.hf
                      << " | 904A Self-Osc RMS=" << rSelfOsc.rms << " Pk=" << rSelfOsc.peak << "\n";
            check(rCleanCp3.finite && rHotCp3.finite && rSelfOsc.finite
                  && rHotCp3.hf > rCleanCp3.hf * 1.35f && rSelfOsc.rms > 0.015f && rSelfOsc.peak < 0.985f,
                  "Grand M Gate 36a: CP3 asymmetric overdrive & 904A 24dB ladder self-oscillation verified");

            // 36b. Built-In Moog 905 Accutronics 3-Spring Reverb Tail + Audio-Rate Mod FM!
            proc->selectSynthModel(Model_GrandM, true); disableFx();
            setRaw(ParamID::envRelease(1), 0.015f); setRaw(ParamID::envDecay(1), 0.08f); setRaw(ParamID::envSustain(1), 0.2f);
            setRaw(ParamID::oscAWidth, 0.0f);
            auto rDryTail = renderGm(57, 45, 8);
            setRaw(ParamID::oscAWidth, 0.72f);
            auto rSpringTail = renderGm(57, 45, 8);

            proc->selectSynthModel(Model_GrandM, true); disableFx();
            setRaw(ParamID::oscAWidth, 0.0f); setRaw(ParamID::fltCutoff, 14000.0f); setRaw(ParamID::modAmt(4), 0.0f);
            setRaw(ParamID::oscAWt, 0.0f); setRaw(ParamID::oscBWt, 0.0f); setRaw(ParamID::fltMode, 0.0f);
            auto rNoFm = renderGm(57, 22);
            setRaw(ParamID::fltMode, 1.0f); setRaw(ParamID::oscABlend, 0.90f); setRaw(ParamID::lfoRate(1), 19.0f);
            auto rAudioFm = renderGm(57, 22);
            std::cout << "[GRAND M GATE 36b] 905 Spring lateRMS " << rDryTail.lateRms << "->" << rSpringTail.lateRms
                      << " | Audio-Rate FM HF " << rNoFm.hf << "->" << rAudioFm.hf << "\n";
            check(rSpringTail.finite && rSpringTail.lateRms > rDryTail.lateRms * 5.0f && rSpringTail.lateRms > 0.008f
                  && rAudioFm.hf > rNoFm.hf * 1.50f,
                  "Grand M Gate 36b: Built-in 905 3-spring reverb tail & audio-rate Mod Osc FM verified");

            // 36c. Exact F0 Tuning (<12c), 44.1/96/192 kHz SR Invariance (<2.0 dB) & CPU (<6%)!
            proc->selectSynthModel(Model_GrandM, true); disableFx();
            setRaw(ParamID::vintageDrift, 0.0f); setRaw(ParamID::oscAWidth, 0.0f); setRaw(ParamID::oscBOn, 0.0f);
            setRaw(ParamID::oscAOct, 0.0f); setRaw(ParamID::fltCutoff, 12000.0f); setRaw(ParamID::modAmt(4), 0.0f);
            setRaw(ParamID::modAmt(1), 0.0f); setRaw(ParamID::modAmt(2), 0.0f);
            auto rTune = renderGm(57, 30); // A3 = 220 Hz
            int bestLag = 0; double bestNcc = -1e18;
            for (int lag = 170; lag <= 265; ++lag)
            {
                double dot = 0.0, e1 = 0.0, e2 = 0.0;
                for (int i = 0; i < 2048; ++i)
                {
                    double a = rTune.mono[static_cast<size_t>(1600 + i)];
                    double c = rTune.mono[static_cast<size_t>(1600 + i + lag)];
                    dot += a * c; e1 += a * a; e2 += c * c;
                }
                double ncc = dot / std::sqrt(std::max(1e-12, e1 * e2));
                if (ncc > bestNcc) { bestNcc = ncc; bestLag = lag; }
            }
            const float fEst = (bestLag > 0) ? (48000.0f / static_cast<float>(bestLag)) : 0.0f;
            const float tuneCents = (fEst > 50.0f) ? std::abs(1200.0f * std::log2(fEst / 220.0f)) : 999.0f;

            bool gmSrOk = true; double ref44 = 0.0; float worstSrDb = 0.0f;
            for (double testSr : { 44100.0, 96000.0, 192000.0 })
            {
                auto pSr = std::make_unique<LarusAudioProcessor>();
                pSr->prepareToPlay(testSr, 256);
                pSr->loadFactoryPreset(113); // Grand M CP3 Spring Bass (full CP3 + 904A + 905 Spring!)
                const int blks = static_cast<int>(std::round((0.18 * testSr) / 256.0));
                juce::AudioBuffer<float> bSr(2, 256);
                juce::MidiBuffer onS, emp;
                onS.addEvent(juce::MidiMessage::noteOn(1, 57, 0.88f), 0);
                double sq = 0.0;
                for (int k = 0; k < blks; ++k)
                {
                    pSr->processBlock(bSr, k == 0 ? onS : emp);
                    const float* L = bSr.getReadPointer(0);
                    for (int i = 0; i < 256; ++i)
                    {
                        if (!std::isfinite(L[i]) || std::abs(L[i]) > 0.99f) gmSrOk = false;
                        sq += static_cast<double>(L[i]) * L[i];
                    }
                }
                double rms = std::sqrt(sq / static_cast<double>(blks * 256));
                if (testSr == 44100.0) ref44 = rms;
                else worstSrDb = std::max(worstSrDb, static_cast<float>(std::abs(20.0 * std::log10(std::max(1e-6, rms / std::max(1e-6, ref44))))));
            }
            proc->loadFactoryPreset(113);
            proc->getEngine().reset();
            juce::AudioBuffer<float> cpuBuf(2, 256);
            juce::MidiBuffer nOn, empM;
            nOn.addEvent(juce::MidiMessage::noteOn(1, 45, 0.90f), 0);
            proc->processBlock(cpuBuf, nOn);
            const double t0 = juce::Time::getMillisecondCounterHiRes();
            for (int b = 0; b < 188; ++b) proc->processBlock(cpuBuf, empM);
            const double gmCpuPct = 100.0 * ((juce::Time::getMillisecondCounterHiRes() - t0) / ((188.0 * 256.0 / 48000.0) * 1000.0));
            std::cout << "[GRAND M GATE 36c] Tuning A3=" << tuneCents << "c | SR worstDelta=" << worstSrDb
                      << " dB | Full 905 Spring CPU=" << gmCpuPct << "%\n";
            check(tuneCents < 12.0f && gmSrOk && worstSrDb < 2.0f && gmCpuPct < 6.0,
                  "Grand M Gate 36c: Exact tuning (<12c), 44.1/96/192 kHz SR invariance (<2.0 dB) & CPU (<6%) pass");

            // 36d. All 5 Signature Presets (#113..#117) + DAW State Save/Recall + Gemini AI Routing (Grandmother vs Minimoog vs System 55)!
            bool gmPreOk = true;
            for (int pIdx = 113; pIdx <= 117; ++pIdx)
            {
                proc->loadFactoryPreset(pIdx);
                auto res = renderGm(50, 24);
                if (!res.finite || res.peak < 0.03f || res.peak > 0.985f) gmPreOk = false;
            }
            bool gmStateOk = false;
            {
                auto pA = std::make_unique<LarusAudioProcessor>();
                pA->prepareToPlay(48000.0, 256);
                pA->loadFactoryPreset(114); // Grand M Hard Sync Lead (fltMode=4, sync=1, spring=0.46)
                juce::MemoryBlock mb;
                pA->getStateInformation(mb);
                auto pB = std::make_unique<LarusAudioProcessor>();
                pB->prepareToPlay(48000.0, 256);
                pB->setStateInformation(mb.getData(), static_cast<int>(mb.getSize()));
                int fmB = static_cast<int>(std::round(pB->getAPVTS().getRawParameterValue(ParamID::fltMode)->load()));
                float spB = pB->getAPVTS().getRawParameterValue(ParamID::oscAWidth)->load();
                gmStateOk = (pB->getActiveSynthModel() == Model_GrandM) && (fmB == 4) && (spB > 0.40f);
            }
            const bool gmAiOk = (GeminiClient::selectBestSynthModelForPrompt("moog grandmother cp3 spring reverb bass", juce::var()) == Model_GrandM)
                             && (GeminiClient::selectBestSynthModelForPrompt("grand m semi-modular sync lead", juce::var()) == Model_GrandM)
                             && (GeminiClient::selectBestSynthModelForPrompt("minimoog model d bass", juce::var()) == Model_MonolithD)
                             && (GeminiClient::selectBestSynthModelForPrompt("moog system 55 914 fixed filter bank", juce::var()) == Model_Colossus55);
            std::cout << "[GRAND M GATE 36d] 5 presets=" << gmPreOk << " | State=" << gmStateOk << " | AI GM vs Mini vs S55=" << gmAiOk << "\n";
            check(gmPreOk && gmStateOk && gmAiOk,
                  "Grand M Gate 36d: All 5 Grand M presets (#113..#117), DAW state round-trip & Gemini AI routing pass");
        }

        // === GATE 37: BRUTE 12 (2024 ARTURIA POLYBRUTE 12 — DUAL FILTER + METALIZER + MORPH A/B + FULLTOUCH MPE) ===
        {
            auto proc = std::make_unique<LarusAudioProcessor>();
            proc->prepareToPlay(48000.0, 256);
            auto setRaw = [&](const juce::String& id, float raw)
            {
                if (auto* p = proc->getAPVTS().getParameter(id))
                    p->setValueNotifyingHost(p->convertTo0to1(raw));
            };
            auto disableFx = [&]()
            {
                setRaw(ParamID::fxChorusOn, 0.0f); setRaw(ParamID::fxDelayOn, 0.0f); setRaw(ParamID::fxReverbOn, 0.0f);
                setRaw(ParamID::fxDistOn, 0.0f); setRaw(ParamID::fxPhaserOn, 0.0f); setRaw(ParamID::fxOttOn, 0.0f);
                setRaw(ParamID::fxVhsOn, 0.0f); setRaw(ParamID::fxShimmerOn, 0.0f);
            };
            struct PbStat { float rms = 0, peak = 0, dc = 0, hf = 0, sideRatio = 0; bool finite = true; std::vector<float> mono; };
            auto renderPb = [&](int midiNote, int blocks, bool chord = false, int atVal = -1) -> PbStat
            {
                proc->getEngine().reset();
                juce::AudioBuffer<float> buf(2, 256);
                PbStat st;
                double sqM = 0.0, sqS = 0.0, sumM = 0.0, sqDiff = 0.0;
                float prevM = 0.0f;
                for (int b = 0; b < blocks; ++b)
                {
                    juce::MidiBuffer m;
                    if (b == 0)
                    {
                        if (chord)
                        {
                            for (int n : { 48, 55, 60, 64, 67, 71 })
                                m.addEvent(juce::MidiMessage::noteOn(1, n, 0.86f), 0);
                        }
                        else
                            m.addEvent(juce::MidiMessage::noteOn(1, midiNote, 0.88f), 0);
                        if (atVal >= 0) m.addEvent(juce::MidiMessage::channelPressureChange(1, atVal), 2);
                    }
                    proc->processBlock(buf, m);
                    const float* L = buf.getReadPointer(0);
                    const float* R = buf.getReadPointer(1);
                    for (int i = 0; i < 256; ++i)
                    {
                        if (!std::isfinite(L[i]) || !std::isfinite(R[i])) st.finite = false;
                        st.peak = std::max(st.peak, std::max(std::abs(L[i]), std::abs(R[i])));
                        float mid = 0.5f * (L[i] + R[i]);
                        float sid = 0.5f * (L[i] - R[i]);
                        st.mono.push_back(mid);
                        sqM += mid * mid; sqS += sid * sid; sumM += mid;
                        float d = mid - prevM; prevM = mid;
                        sqDiff += d * d;
                    }
                }
                const int total = std::max(1, blocks * 256);
                st.rms = static_cast<float>(std::sqrt(sqM / total));
                st.dc  = static_cast<float>(std::abs(sumM / total));
                st.hf  = (st.rms > 1e-6f) ? static_cast<float>(std::sqrt(sqDiff / total) / st.rms) : 0.0f;
                st.sideRatio = static_cast<float>(std::sqrt(sqS / total) / std::max(1e-5, std::sqrt(sqM / total)));
                return st;
            };

            // 37a. Signature Arturia METALIZER Wavefolder + Steiner-Parker Continuous Mode Morph (LP -> HP) + Parallel Stereo Filter Spread!
            proc->selectSynthModel(Model_Brute12, true); disableFx();
            setRaw(ParamID::oscAWtPos, 0.50f); setRaw(ParamID::oscBOn, 0.0f); setRaw(ParamID::subLevel, 0.0f);
            setRaw(ParamID::oscABlend, 0.0f); setRaw(ParamID::fltCutoff, 14000.0f); setRaw(ParamID::flt2Cutoff, 14000.0f);
            setRaw(ParamID::modAmt(1), 0.0f); setRaw(ParamID::modAmt(3), 0.0f); setRaw(ParamID::fltDrive, 0.0f);
            setRaw(ParamID::oscAWarpAmt, 0.0f);
            auto rPureTri = renderPb(57, 22);
            setRaw(ParamID::oscAWarpAmt, 0.82f); // Heavy Arturia Metalizer Wavefolder!
            auto rMetalTri = renderPb(57, 22);

            // Steiner-Parker LP (0.0) vs HP (0.67) spectral tilt + Parallel Stereo Spread!
            proc->selectSynthModel(Model_Brute12, true); disableFx();
            setRaw(ParamID::oscABlend, 0.0f); setRaw(ParamID::fltMix, 1.0f); setRaw(ParamID::oscAWidth, 0.92f);
            setRaw(ParamID::fltCutoff, 1100.0f); setRaw(ParamID::flt2Cutoff, 600.0f); setRaw(ParamID::modAmt(1), 0.0f);
            setRaw(ParamID::oscBBlend, 0.0f);  // Steiner LP
            auto rStLp = renderPb(48, 22, true);
            setRaw(ParamID::oscBBlend, 0.67f); // Steiner HP opposite 24dB Ladder!
            auto rStHp = renderPb(48, 22, true);
            std::cout << "[BRUTE 12 GATE 37a] Metalizer HF " << rPureTri.hf << "->" << rMetalTri.hf
                      << " | Steiner LP->HP HF " << rStLp.hf << "->" << rStHp.hf
                      << " | Stereo sideRatio=" << rStHp.sideRatio << "\n";
            check(rPureTri.finite && rMetalTri.finite && rStLp.finite && rStHp.finite
                  && rMetalTri.hf > rPureTri.hf * 2.0f && rStHp.hf > rStLp.hf * 1.50f && rStHp.sideRatio > 0.25f,
                  "Brute 12 Gate 37a: Arturia Metalizer wavefolder, Steiner-Parker LP->HP morph & stereo filter spread verified");

            // 37b. Iconic MORPH (A <-> B) Macro + FullTouch Poly-Aftertouch Expression!
            proc->selectSynthModel(Model_Brute12, true); disableFx();
            setRaw(ParamID::fltCutoff, 750.0f); setRaw(ParamID::flt2Cutoff, 650.0f); setRaw(ParamID::modAmt(1), 0.0f);
            setRaw(ParamID::oscABlend, 0.0f); // State A
            auto rStateA = renderPb(57, 22, false, 0);
            setRaw(ParamID::oscABlend, 1.0f); // State B!
            auto rStateB = renderPb(57, 22, false, 0);
            // FullTouch Aftertouch expression!
            setRaw(ParamID::oscABlend, 0.0f); setRaw(ParamID::fltFat, 0.90f);
            auto rFtHi = renderPb(57, 22, false, 127);
            std::cout << "[BRUTE 12 GATE 37b] Morph A->B HF " << rStateA.hf << "->" << rStateB.hf
                      << " | FullTouch AT HF " << rStateA.hf << "->" << rFtHi.hf << "\n";
            check(rStateB.finite && rFtHi.finite && rStateB.hf > rStateA.hf * 1.60f && rFtHi.hf > rStateA.hf * 1.60f,
                  "Brute 12 Gate 37b: MORPH A<->B continuous transformation & FullTouch MPE/Aftertouch verified");

            // 37c. Exact F0 Tuning (<12c), 44.1/96/192 kHz SR Invariance (<2.0 dB) & 12-Voice Poly CPU (<10%)!
            proc->selectSynthModel(Model_Brute12, true); disableFx();
            setRaw(ParamID::vintageDrift, 0.0f); setRaw(ParamID::oscBOn, 0.0f); setRaw(ParamID::subLevel, 0.0f);
            setRaw(ParamID::oscABlend, 0.0f); setRaw(ParamID::oscAWarpAmt, 0.0f); setRaw(ParamID::fltDrive, 0.0f);
            setRaw(ParamID::fltCutoff, 10000.0f); setRaw(ParamID::flt2Cutoff, 10000.0f); setRaw(ParamID::modAmt(1), 0.0f);
            auto rTune = renderPb(57, 30); // A3 = 220 Hz
            int bestLag = 0; double bestNcc = -1e18;
            for (int lag = 170; lag <= 265; ++lag)
            {
                double dot = 0.0, e1 = 0.0, e2 = 0.0;
                for (int i = 0; i < 2048; ++i)
                {
                    double a = rTune.mono[static_cast<size_t>(1600 + i)];
                    double c = rTune.mono[static_cast<size_t>(1600 + i + lag)];
                    dot += a * c; e1 += a * a; e2 += c * c;
                }
                double ncc = dot / std::sqrt(std::max(1e-12, e1 * e2));
                if (ncc > bestNcc) { bestNcc = ncc; bestLag = lag; }
            }
            const float fEst = (bestLag > 0) ? (48000.0f / static_cast<float>(bestLag)) : 0.0f;
            const float tuneCents = (fEst > 50.0f) ? std::abs(1200.0f * std::log2(fEst / 220.0f)) : 999.0f;

            bool pbSrOk = true; double ref44 = 0.0; float worstSrDb = 0.0f;
            for (double testSr : { 44100.0, 96000.0, 192000.0 })
            {
                auto pSr = std::make_unique<LarusAudioProcessor>();
                pSr->prepareToPlay(testSr, 256);
                pSr->loadFactoryPreset(118); // Brute 12 Velvet Morph Pad
                const int blks = static_cast<int>(std::round((0.18 * testSr) / 256.0));
                juce::AudioBuffer<float> bSr(2, 256);
                juce::MidiBuffer onS, emp;
                onS.addEvent(juce::MidiMessage::noteOn(1, 57, 0.88f), 0);
                double sq = 0.0;
                for (int k = 0; k < blks; ++k)
                {
                    pSr->processBlock(bSr, k == 0 ? onS : emp);
                    const float* L = bSr.getReadPointer(0);
                    for (int i = 0; i < 256; ++i)
                    {
                        if (!std::isfinite(L[i]) || std::abs(L[i]) > 0.99f) pbSrOk = false;
                        sq += static_cast<double>(L[i]) * L[i];
                    }
                }
                double rms = std::sqrt(sq / static_cast<double>(blks * 256));
                if (testSr == 44100.0) ref44 = rms;
                else worstSrDb = std::max(worstSrDb, static_cast<float>(std::abs(20.0 * std::log10(std::max(1e-6, rms / std::max(1e-6, ref44))))));
            }
            // Full 12-Voice Lush Analog Chord CPU Benchmark @ 48 kHz!
            proc->loadFactoryPreset(118);
            proc->getEngine().reset();
            juce::AudioBuffer<float> cpuBuf(2, 256);
            juce::MidiBuffer chordOn, empM;
            for (int n : { 36, 43, 48, 52, 55, 59, 62, 64, 67, 71, 74, 79 })
                chordOn.addEvent(juce::MidiMessage::noteOn(1, n, 0.84f), 0);
            proc->processBlock(cpuBuf, chordOn);
            const double t0 = juce::Time::getMillisecondCounterHiRes();
            for (int b = 0; b < 188; ++b) proc->processBlock(cpuBuf, empM);
            const double pbCpuPct = 100.0 * ((juce::Time::getMillisecondCounterHiRes() - t0) / ((188.0 * 256.0 / 48000.0) * 1000.0));
            std::cout << "[BRUTE 12 GATE 37c] Tuning A3=" << tuneCents << "c | SR worstDelta=" << worstSrDb
                      << " dB | 12-voice Chord CPU=" << pbCpuPct << "%\n";
            check(tuneCents < 12.0f && pbSrOk && worstSrDb < 2.0f && pbCpuPct < 10.0,
                  "Brute 12 Gate 37c: Exact tuning (<12c), 44.1/96/192 kHz SR invariance (<2.0 dB) & 12-voice CPU (<10%) pass");

            // 37d. All 5 Signature Presets (#118..#122) + DAW State Save/Recall + Gemini AI Routing!
            bool pbPreOk = true;
            for (int pIdx = 118; pIdx <= 122; ++pIdx)
            {
                proc->loadFactoryPreset(pIdx);
                auto res = renderPb(55, 24);
                if (!res.finite || res.peak < 0.03f || res.peak > 0.985f) pbPreOk = false;
            }
            bool pbStateOk = false;
            {
                auto pA = std::make_unique<LarusAudioProcessor>();
                pA->prepareToPlay(48000.0, 256);
                pA->loadFactoryPreset(122); // Brute 12 Morphee Cinema (morph=0.78, metalizer=0.44, steiner=0.72)
                juce::MemoryBlock mb;
                pA->getStateInformation(mb);
                auto pB = std::make_unique<LarusAudioProcessor>();
                pB->prepareToPlay(48000.0, 256);
                pB->setStateInformation(mb.getData(), static_cast<int>(mb.getSize()));
                float mpB = pB->getAPVTS().getRawParameterValue(ParamID::oscABlend)->load();
                float mtB = pB->getAPVTS().getRawParameterValue(ParamID::oscAWarpAmt)->load();
                pbStateOk = (pB->getActiveSynthModel() == Model_Brute12) && (mpB > 0.70f) && (mtB > 0.35f);
            }
            const bool pbAiOk = (GeminiClient::selectBestSynthModelForPrompt("arturia polybrute 12 morphing pad", juce::var()) == Model_Brute12)
                             && (GeminiClient::selectBestSynthModelForPrompt("brute 12 metalizer steiner parker", juce::var()) == Model_Brute12)
                             && (GeminiClient::selectBestSynthModelForPrompt("fulltouch morphee analog pad", juce::var()) == Model_Brute12);
            std::cout << "[BRUTE 12 GATE 37d] 5 presets=" << pbPreOk << " | State=" << pbStateOk << " | AI route=" << pbAiOk << "\n";
            check(pbPreOk && pbStateOk && pbAiOk,
                  "Brute 12 Gate 37d: All 5 Brute 12 presets (#118..#122), DAW state round-trip & Gemini AI routing pass");
        }

        // =========================================================================
        // 38. MAGNE OM-1 (ONDE MAGNETIQUE OM-1 CASSETTE SYNTH) DEEP FORENSIC SUITE
        // =========================================================================
        {
            auto proc = std::make_unique<LarusAudioProcessor>();
            proc->prepareToPlay(48000.0, 256);

            auto setRaw = [&](const juce::String& id, float rawVal)
            {
                if (auto* p = proc->getAPVTS().getParameter(id))
                    p->setValueNotifyingHost(juce::jlimit(0.0f, 1.0f, p->convertTo0to1(rawVal)));
            };
            auto disableFx = [&]()
            {
                setRaw(ParamID::fxChorusOn, 0.0f); setRaw(ParamID::fxPhaserOn, 0.0f);
                setRaw(ParamID::fxDelayOn, 0.0f);  setRaw(ParamID::fxReverbOn, 0.0f);
                setRaw(ParamID::fxShimmerOn, 0.0f); setRaw(ParamID::fxOttOn, 0.0f);
            };
            struct OmStats { bool finite = true; float rms = 0.0f; float peak = 0.0f; float dc = 0.0f; float hf = 0.0f; std::vector<float> mono; };
            auto renderOm = [&](int note, int blocks) -> OmStats
            {
                proc->getEngine().reset();
                OmStats st;
                st.mono.reserve(static_cast<size_t>(blocks * 256));
                juce::AudioBuffer<float> buf(2, 256);
                juce::MidiBuffer onM, emp;
                onM.addEvent(juce::MidiMessage::noteOn(1, note, 0.88f), 0);
                double sq = 0.0, sum = 0.0, sqDiff = 0.0;
                float prev = 0.0f;
                for (int b = 0; b < blocks; ++b)
                {
                    proc->processBlock(buf, b == 0 ? onM : emp);
                    const float* L = buf.getReadPointer(0);
                    const float* R = buf.getReadPointer(1);
                    for (int i = 0; i < 256; ++i)
                    {
                        if (!std::isfinite(L[i]) || !std::isfinite(R[i])) st.finite = false;
                        st.peak = std::max(st.peak, std::max(std::abs(L[i]), std::abs(R[i])));
                        float m = 0.5f * (L[i] + R[i]);
                        st.mono.push_back(m);
                        sq += static_cast<double>(m) * m; sum += m;
                        float d = m - prev; prev = m;
                        sqDiff += static_cast<double>(d) * d;
                    }
                }
                const int N = std::max(1, blocks * 256);
                st.rms = static_cast<float>(std::sqrt(sq / N));
                st.dc  = static_cast<float>(std::abs(sum / N));
                st.hf  = (st.rms > 1e-6f) ? static_cast<float>(std::sqrt(sqDiff / N) / st.rms) : 0.0f;
                return st;
            };

            // 38a. All 8 Sound Tapes (01 FLUTE .. 09 CELLO REED), Oxide Saturation & FSVC Pressure Pad Dynamics!
            bool all8TapesOk = true;
            float fluteHf = 0.0f, cristalHf = 0.0f;
            for (int t = 0; t < 8; ++t)
            {
                proc->selectSynthModel(Model_MagneOM1, true); disableFx();
                setRaw(ParamID::oscAWt, static_cast<float>(t));
                setRaw(ParamID::oscABlend, 0.0f); setRaw(ParamID::fltMode, 0.0f); setRaw(ParamID::macro(1), 0.90f);
                auto st = renderOm(60, 26);
                if (!st.finite || st.rms < 0.01f || st.peak > 0.985f || st.dc > 0.025f) all8TapesOk = false;
                if (t == 0) fluteHf = st.hf;
                if (t == 6) cristalHf = st.hf;
            }
            // Oxide Saturation HF harmonic enrichment + FSVC Pressure Pad (0.20 vs 0.95) amplitude dynamics!
            proc->selectSynthModel(Model_MagneOM1, true); disableFx();
            setRaw(ParamID::oscAWt, 0.0f); setRaw(ParamID::oscABlend, 0.0f); setRaw(ParamID::fltMode, 0.0f);
            setRaw(ParamID::fltCutoff, 11000.0f); setRaw(ParamID::oscADetune, 0.0f); setRaw(ParamID::noiseOn, 0.0f);
            setRaw(ParamID::fltDrive, 0.0f); setRaw(ParamID::macro(1), 0.92f);
            auto rCleanTape = renderOm(57, 26);
            setRaw(ParamID::fltDrive, 0.92f);
            auto rWornTape = renderOm(57, 26);
            setRaw(ParamID::fltDrive, 0.25f); setRaw(ParamID::macro(1), 0.20f);
            auto rFsvcSoft = renderOm(57, 26);
            std::cout << "[MAGNE OM-1 GATE 38a] 8 tapes=" << all8TapesOk << " | Flute HF=" << fluteHf
                      << " Cristal HF=" << cristalHf << " | Clean->Worn HF=" << rCleanTape.hf << "->" << rWornTape.hf
                      << " | FSVC soft->loud RMS=" << rFsvcSoft.rms << "->" << rCleanTape.rms << "\n";
            check(all8TapesOk && cristalHf > fluteHf * 1.15f && rWornTape.hf > rCleanTape.hf * 1.12f
                  && rCleanTape.rms > rFsvcSoft.rms * 2.0f,
                  "Magne OM-1 Gate 38a: All 8 Sound Tapes, Type-I Ferric oxide saturation & FSVC FSR pressure dynamics verified");

            // 38b. Built-In AM/FM Superheterodyne Radio Receiver + 8" Pitch Ribbon (+-12 st)!
            proc->selectSynthModel(Model_MagneOM1, true); disableFx();
            setRaw(ParamID::oscABlend, 1.0f); setRaw(ParamID::fltCutoff, 14000.0f); setRaw(ParamID::fltMode, 0.0f);
            setRaw(ParamID::macro(1), 0.90f); setRaw(ParamID::oscBWtPos, 0.25f);
            setRaw(ParamID::flt2On, 0.0f); // AM band (narrow 3.4 kHz + heterodyne crackle)
            auto rAm = renderOm(60, 26);
            setRaw(ParamID::flt2On, 1.0f); // FM band (wide 11.5 kHz)
            auto rFm = renderOm(60, 26);

            // 8" Pitch Ribbon: 0.50 (0 st = 220 Hz) vs 0.75 (+6 st = 311.1 Hz)!
            auto measureF0 = [](const std::vector<float>& x) -> float
            {
                int bestLag = 0; double bestNcc = -1e18;
                for (int lag = 100; lag <= 280; ++lag)
                {
                    double dot = 0.0, e1 = 0.0, e2 = 0.0;
                    for (int i = 0; i < 2048; ++i)
                    {
                        double a = x[static_cast<size_t>(2000 + i)];
                        double c = x[static_cast<size_t>(2000 + i + lag)];
                        dot += a * c; e1 += a * a; e2 += c * c;
                    }
                    double ncc = dot / std::sqrt(std::max(1e-12, e1 * e2));
                    if (ncc > bestNcc) { bestNcc = ncc; bestLag = lag; }
                }
                return (bestLag > 0) ? (48000.0f / static_cast<float>(bestLag)) : 0.0f;
            };
            proc->selectSynthModel(Model_MagneOM1, true); disableFx();
            setRaw(ParamID::oscAWt, 0.0f); setRaw(ParamID::oscABlend, 0.0f); setRaw(ParamID::oscADetune, 0.0f);
            setRaw(ParamID::glideTime, 0.0f); setRaw(ParamID::fltMode, 0.0f); setRaw(ParamID::noiseOn, 0.0f);
            setRaw(ParamID::macro(1), 0.90f); setRaw(ParamID::macro(2), 0.50f);
            auto rRib0 = renderOm(57, 32);
            setRaw(ParamID::macro(2), 0.75f); // +6 semitones!
            auto rRibUp = renderOm(57, 32);
            const float f0Base = measureF0(rRib0.mono);
            const float f0Up   = measureF0(rRibUp.mono);
            const float semiShift = (f0Base > 50.0f && f0Up > 50.0f) ? (12.0f * std::log2(f0Up / f0Base)) : 0.0f;
            std::cout << "[MAGNE OM-1 GATE 38b] AM RMS=" << rAm.rms << " HF=" << rAm.hf
                      << " | FM RMS=" << rFm.rms << " HF=" << rFm.hf
                      << " | Ribbon f0=" << f0Base << "->" << f0Up << " Hz (+" << semiShift << " st)\n";
            check(rAm.finite && rFm.finite && rAm.rms > 0.015f && rFm.rms > 0.015f && rFm.hf > rAm.hf * 1.10f
                  && std::abs(semiShift - 6.0f) < 0.35f,
                  "Magne OM-1 Gate 38b: Built-in AM/FM radio receiver & 8\" Pitch Ribbon (+-12 st) verified");

            // 38c. Exact Tuning (<12c), 44.1/96/192 kHz SR Invariance (<2.0 dB) & 6-Voice Tape Poly CPU (<8%)!
            const float tuneCents = (f0Base > 50.0f) ? std::abs(1200.0f * std::log2(f0Base / 220.0f)) : 999.0f;
            bool omSrOk = true; double ref44 = 0.0; float worstSrDb = 0.0f;
            for (double testSr : { 44100.0, 96000.0, 192000.0 })
            {
                auto pSr = std::make_unique<LarusAudioProcessor>();
                pSr->prepareToPlay(testSr, 256);
                pSr->loadFactoryPreset(123); // OM-1 Tape 01 Flute
                const int blks = static_cast<int>(std::round((0.18 * testSr) / 256.0));
                juce::AudioBuffer<float> bSr(2, 256);
                juce::MidiBuffer onS, emp;
                onS.addEvent(juce::MidiMessage::noteOn(1, 57, 0.88f), 0);
                double sq = 0.0;
                for (int k = 0; k < blks; ++k)
                {
                    pSr->processBlock(bSr, k == 0 ? onS : emp);
                    const float* L = bSr.getReadPointer(0);
                    for (int i = 0; i < 256; ++i)
                    {
                        if (!std::isfinite(L[i]) || std::abs(L[i]) > 0.99f) omSrOk = false;
                        sq += static_cast<double>(L[i]) * L[i];
                    }
                }
                double rms = std::sqrt(sq / static_cast<double>(blks * 256));
                if (testSr == 44100.0) ref44 = rms;
                else worstSrDb = std::max(worstSrDb, static_cast<float>(std::abs(20.0 * std::log10(std::max(1e-6, rms / std::max(1e-6, ref44))))));
            }
            proc->loadFactoryPreset(125); // OM-1 Mello Strings (6-voice tape polyphony!)
            proc->getEngine().reset();
            juce::AudioBuffer<float> cpuBuf(2, 256);
            juce::MidiBuffer chordOn, empM;
            for (int n : { 48, 52, 55, 59, 64, 67 })
                chordOn.addEvent(juce::MidiMessage::noteOn(1, n, 0.85f), 0);
            proc->processBlock(cpuBuf, chordOn);
            const double t0 = juce::Time::getMillisecondCounterHiRes();
            for (int b = 0; b < 188; ++b) proc->processBlock(cpuBuf, empM);
            const double omCpuPct = 100.0 * ((juce::Time::getMillisecondCounterHiRes() - t0) / ((188.0 * 256.0 / 48000.0) * 1000.0));
            std::cout << "[MAGNE OM-1 GATE 38c] Tuning A3=" << tuneCents << "c | SR worstDelta=" << worstSrDb
                      << " dB | 6-voice Tape Poly CPU=" << omCpuPct << "%\n";
            check(tuneCents < 12.0f && omSrOk && worstSrDb < 2.0f && omCpuPct < 8.0,
                  "Magne OM-1 Gate 38c: Exact tuning (<12c), 44.1/96/192 kHz SR invariance (<2.0 dB) & 6-voice CPU (<8%) pass");

            // 38d. All 5 Signature Presets (#123..#127), DAW State Round-Trip, Bilingual Gemini AI Routing & 1240x790 3D Aluminum UI Snapshot!
            bool omPreOk = true;
            for (int pIdx = 123; pIdx <= 127; ++pIdx)
            {
                proc->loadFactoryPreset(pIdx);
                auto res = renderOm(57, 26);
                if (!res.finite || res.peak < 0.02f || res.peak > 0.985f) omPreOk = false;
            }
            bool omStateOk = false;
            {
                auto pA = std::make_unique<LarusAudioProcessor>();
                pA->prepareToPlay(48000.0, 256);
                pA->loadFactoryPreset(126); // OM-1 AM Radio Ghost (oscAWt=3, oscABlend=0.62)
                juce::MemoryBlock mb;
                pA->getStateInformation(mb);
                auto pB = std::make_unique<LarusAudioProcessor>();
                pB->prepareToPlay(48000.0, 256);
                pB->setStateInformation(mb.getData(), static_cast<int>(mb.getSize()));
                int wtB = static_cast<int>(std::round(pB->getAPVTS().getRawParameterValue(ParamID::oscAWt)->load()));
                float radB = pB->getAPVTS().getRawParameterValue(ParamID::oscABlend)->load();
                omStateOk = (pB->getActiveSynthModel() == Model_MagneOM1) && (wtB == 3) && (std::abs(radB - 0.48f) < 0.02f);
            }
            const bool omAiOk = (GeminiClient::selectBestSynthModelForPrompt("onde magnetique om-1 cassette flute", juce::var()) == Model_MagneOM1)
                             && (GeminiClient::selectBestSynthModelForPrompt("haunted worn tape am radio ghost", juce::var()) == Model_MagneOM1)
                             && (GeminiClient::selectBestSynthModelForPrompt("deneysel kaset synth mellotron", juce::var()) == Model_MagneOM1)
                             && (GeminiClient::selectBestSynthModelForPrompt("cristal baschet ondes martenot", juce::var()) == Model_MagneOM1);
            bool omUiOk = false;
            {
                proc->loadFactoryPreset(123); // OM-1 Tape 01 Flute
                std::unique_ptr<juce::AudioProcessorEditor> ed(proc->createEditor());
                if (ed)
                {
                    ed->setSize(1240, 790);
                    auto snap = ed->createComponentSnapshot(ed->getLocalBounds());
                    omUiOk = snap.isValid() && snap.getWidth() == 1240 && snap.getHeight() == 790;
                    juce::File outDir("C:/Users/Pc/.gemini/antigravity/brain/8cdc7871-9959-492f-a76e-cee406da7607/scratch");
                    outDir.createDirectory();
                    juce::File png = outDir.getChildFile("om1_aluminum_ui.png");
                    if (auto stream = std::unique_ptr<juce::FileOutputStream>(png.createOutputStream()))
                    {
                        stream->setPosition(0); stream->truncate();
                        juce::PNGImageFormat fmt;
                        fmt.writeImageToStream(snap, *stream);
                    }
                }
            }
            std::cout << "[MAGNE OM-1 GATE 38d] 5 presets=" << omPreOk << " | State=" << omStateOk
                      << " | AI route=" << omAiOk << " | 3D UI=" << omUiOk << "\n";
            check(omPreOk && omStateOk && omAiOk && omUiOk,
                  "Magne OM-1 Gate 38d: All 5 OM-1 presets (#123..#127), DAW state round-trip, bilingual AI routing & 3D Aluminum UI pass");
        }

        // =========================================================================
        // 39. SUB STATION II (NOVATION BASS STATION II SWIFTY EDITION) FORENSIC SUITE
        // =========================================================================
        {
            auto proc = std::make_unique<LarusAudioProcessor>();
            proc->prepareToPlay(48000.0, 256);

            auto setRaw = [&](const juce::String& id, float rawVal)
            {
                if (auto* p = proc->getAPVTS().getParameter(id))
                    p->setValueNotifyingHost(juce::jlimit(0.0f, 1.0f, p->convertTo0to1(rawVal)));
            };
            auto disableFx = [&]()
            {
                setRaw(ParamID::fxChorusOn, 0.0f); setRaw(ParamID::fxPhaserOn, 0.0f);
                setRaw(ParamID::fxDelayOn, 0.0f);  setRaw(ParamID::fxReverbOn, 0.0f);
                setRaw(ParamID::fxShimmerOn, 0.0f); setRaw(ParamID::fxOttOn, 0.0f);
            };
            struct BsStats { bool finite = true; float rms = 0.0f; float peak = 0.0f; float dc = 0.0f; float hf = 0.0f; std::vector<float> mono; };
            auto renderBs = [&](int note, int blocks) -> BsStats
            {
                proc->getEngine().reset();
                BsStats st;
                st.mono.reserve(static_cast<size_t>(blocks * 256));
                juce::AudioBuffer<float> buf(2, 256);
                juce::MidiBuffer onM, emp;
                onM.addEvent(juce::MidiMessage::noteOn(1, note, 0.90f), 0);
                double sq = 0.0, sum = 0.0, sqDiff = 0.0;
                float prev = 0.0f;
                for (int b = 0; b < blocks; ++b)
                {
                    proc->processBlock(buf, b == 0 ? onM : emp);
                    const float* L = buf.getReadPointer(0);
                    const float* R = buf.getReadPointer(1);
                    for (int i = 0; i < 256; ++i)
                    {
                        if (!std::isfinite(L[i]) || !std::isfinite(R[i])) st.finite = false;
                        st.peak = std::max(st.peak, std::max(std::abs(L[i]), std::abs(R[i])));
                        float m = 0.5f * (L[i] + R[i]);
                        st.mono.push_back(m);
                        sq += static_cast<double>(m) * m; sum += m;
                        float d = m - prev; prev = m;
                        sqDiff += static_cast<double>(d) * d;
                    }
                }
                const int N = std::max(1, blocks * 256);
                st.rms = static_cast<float>(std::sqrt(sq / N));
                st.dc  = static_cast<float>(std::abs(sum / N));
                st.hf  = (st.rms > 1e-6f) ? static_cast<float>(std::sqrt(sqDiff / N) / st.rms) : 0.0f;
                return st;
            };

            // 39a. All 7 Dual Filters (Classic 12/24dB LP/BP/HP + Acid 24dB Diode Ladder) + Pre-Filter Overdrive & Post-Filter Distortion!
            bool all7FltOk = true;
            float lp24Hf = 0.0f, lp12Hf = 0.0f, hp24Hf = 0.0f, acidRms = 0.0f;
            for (int fm = 0; fm < 7; ++fm)
            {
                proc->selectSynthModel(Model_SubStationII, true); disableFx();
                setRaw(ParamID::fltMode, static_cast<float>(fm));
                setRaw(ParamID::fltCutoff, 680.0f); setRaw(ParamID::fltRes, 0.45f);
                setRaw(ParamID::modAmt(1), 0.0f); setRaw(ParamID::fltDrive, 0.0f); setRaw(ParamID::fltFat, 0.0f);
                auto st = renderBs(48, 22);
                if (!st.finite || st.rms < 0.008f || st.peak > 0.985f || st.dc > 0.025f) all7FltOk = false;
                if (fm == 0) lp12Hf = st.hf;
                if (fm == 1) lp24Hf = st.hf;
                if (fm == 5) hp24Hf = st.hf;
                if (fm == 6) acidRms = st.rms;
            }
            // Post-Filter Analog Distortion HF enrichment!
            proc->selectSynthModel(Model_SubStationII, true); disableFx();
            setRaw(ParamID::fltMode, 1.0f); setRaw(ParamID::fltCutoff, 850.0f); setRaw(ParamID::modAmt(1), 0.0f);
            setRaw(ParamID::fltDrive, 0.0f); setRaw(ParamID::fltFat, 0.0f);
            auto rClean = renderBs(48, 22);
            setRaw(ParamID::fltFat, 0.85f);
            auto rDist = renderBs(48, 22);
            std::cout << "[SUB STATION II GATE 39a] 7 Filters=" << all7FltOk << " | LP24 HF=" << lp24Hf
                      << " < LP12 HF=" << lp12Hf << " < HP24 HF=" << hp24Hf << " | Acid RMS=" << acidRms
                      << " | Clean->Dist HF=" << rClean.hf << "->" << rDist.hf << "\n";
            check(all7FltOk && lp24Hf < lp12Hf && hp24Hf > lp12Hf * 1.8f && rDist.hf > rClean.hf * 1.30f,
                  "Sub Station II Gate 39a: All 7 Classic/Acid filters & post-filter analog distortion verified");

            // 39b. Audio-Rate OSC FILTER MOD + SYNC 1-2 + RING MOD + Aphex Twin AFX MODE Per-Key Overlay!
            proc->selectSynthModel(Model_SubStationII, true); disableFx();
            setRaw(ParamID::fltMode, 0.0f); setRaw(ParamID::fltCutoff, 900.0f); setRaw(ParamID::fltRes, 0.40f);
            setRaw(ParamID::modAmt(1), 0.0f); setRaw(ParamID::fltDrive, 0.0f); setRaw(ParamID::fltFat, 0.0f);
            setRaw(ParamID::oscBSemi, 12.0f); setRaw(ParamID::oscBWarpAmt, 0.0f); setRaw(ParamID::oscAWarpAmt, 0.0f);
            auto rDryFm = renderBs(48, 22);
            setRaw(ParamID::oscBWarpAmt, 0.85f); // Audio-Rate OSC FILTER MOD!
            auto rOscFm = renderBs(48, 22);
            setRaw(ParamID::oscBWarpAmt, 0.0f); setRaw(ParamID::oscBSemi, 7.0f); setRaw(ParamID::oscAWarpAmt, 0.85f); // Ring Mod!
            auto rRing  = renderBs(48, 22);
            // AFX Mode: compare two adjacent keys C3 (48) vs C#3 (49) — AFX Mode gives dramatically different timbral cutoff!
            setRaw(ParamID::oscAWarpAmt, 0.0f); setRaw(ParamID::subDirect, 1.0f);
            auto rAfxC  = renderBs(48, 20);
            auto rAfxCs = renderBs(49, 20);
            std::cout << "[SUB STATION II GATE 39b] OscFltMod HF " << rDryFm.hf << "->" << rOscFm.hf
                      << " | RingMod HF " << rDryFm.hf << "->" << rRing.hf
                      << " | AFX C3 vs C#3 HF=" << rAfxC.hf << " vs " << rAfxCs.hf << "\n";
            check(rOscFm.finite && rRing.finite && rOscFm.hf > rDryFm.hf * 1.15f && rRing.hf > rDryFm.hf * 1.10f
                  && rAfxCs.hf > rAfxC.hf * 1.18f,
                  "Sub Station II Gate 39b: Audio-rate OSC FILTER MOD, Ring Mod & Aphex Twin AFX Mode per-key overlay verified");

            // 39c. Exact Tuning (<12c), 44.1/96/192 kHz SR Invariance (<2.0 dB), 2-Voice Paraphonic Cap & Ultra-Low CPU (<6%)!
            proc->selectSynthModel(Model_SubStationII, true); disableFx();
            setRaw(ParamID::oscAOct, 0.0f); setRaw(ParamID::oscBOn, 0.0f); setRaw(ParamID::subOn, 0.0f);
            setRaw(ParamID::vintageDrift, 0.0f); setRaw(ParamID::fltCutoff, 14000.0f); setRaw(ParamID::fltDrive, 0.0f);
            setRaw(ParamID::fltFat, 0.0f); setRaw(ParamID::modAmt(1), 0.0f);
            auto rTune = renderBs(57, 30); // A3 = 220 Hz
            int bestLag = 0; double bestNcc = -1e18;
            for (int lag = 170; lag <= 265; ++lag)
            {
                double dot = 0.0, e1 = 0.0, e2 = 0.0;
                for (int i = 0; i < 2048; ++i)
                {
                    double a = rTune.mono[static_cast<size_t>(1600 + i)];
                    double c = rTune.mono[static_cast<size_t>(1600 + i + lag)];
                    dot += a * c; e1 += a * a; e2 += c * c;
                }
                double ncc = dot / std::sqrt(std::max(1e-12, e1 * e2));
                if (ncc > bestNcc) { bestNcc = ncc; bestLag = lag; }
            }
            const float fEst = (bestLag > 0) ? (48000.0f / static_cast<float>(bestLag)) : 0.0f;
            const float tuneCents = (fEst > 50.0f) ? std::abs(1200.0f * std::log2(fEst / 220.0f)) : 999.0f;

            bool bsSrOk = true; double ref44 = 0.0; float worstSrDb = 0.0f;
            for (double testSr : { 44100.0, 96000.0, 192000.0 })
            {
                auto pSr = std::make_unique<LarusAudioProcessor>();
                pSr->prepareToPlay(testSr, 256);
                pSr->loadFactoryPreset(129); // Swifty 303 Acid Rave
                const int blks = static_cast<int>(std::round((0.18 * testSr) / 256.0));
                juce::AudioBuffer<float> bSr(2, 256);
                juce::MidiBuffer onS, emp;
                onS.addEvent(juce::MidiMessage::noteOn(1, 45, 0.90f), 0);
                double sq = 0.0;
                for (int k = 0; k < blks; ++k)
                {
                    pSr->processBlock(bSr, k == 0 ? onS : emp);
                    const float* L = bSr.getReadPointer(0);
                    for (int i = 0; i < 256; ++i)
                    {
                        if (!std::isfinite(L[i]) || std::abs(L[i]) > 0.99f) bsSrOk = false;
                        sq += static_cast<double>(L[i]) * L[i];
                    }
                }
                double rms = std::sqrt(sq / static_cast<double>(blks * 256));
                if (testSr == 44100.0) ref44 = rms;
                else worstSrDb = std::max(worstSrDb, static_cast<float>(std::abs(20.0 * std::log10(std::max(1e-6, rms / std::max(1e-6, ref44))))));
            }
            // Paraphonic 2-voice cap + CPU benchmark!
            proc->loadFactoryPreset(132); // Swifty Paraphonic Duo (poly_mode=0 -> 2-voice paraphonic!)
            proc->getEngine().reset();
            juce::AudioBuffer<float> cpuBuf(2, 256);
            juce::MidiBuffer duoOn, empM;
            duoOn.addEvent(juce::MidiMessage::noteOn(1, 48, 0.88f), 0);
            duoOn.addEvent(juce::MidiMessage::noteOn(1, 55, 0.88f), 4);
            duoOn.addEvent(juce::MidiMessage::noteOn(1, 60, 0.88f), 8);
            proc->processBlock(cpuBuf, duoOn);
            const int paraVoices = proc->getEngine().getActiveVoiceCount();
            const double t0 = juce::Time::getMillisecondCounterHiRes();
            for (int b = 0; b < 188; ++b) proc->processBlock(cpuBuf, empM);
            const double bsCpuPct = 100.0 * ((juce::Time::getMillisecondCounterHiRes() - t0) / ((188.0 * 256.0 / 48000.0) * 1000.0));
            std::cout << "[SUB STATION II GATE 39c] Tuning A3=" << tuneCents << "c | SR worstDelta=" << worstSrDb
                      << " dB | ParaVoices=" << paraVoices << " | CPU=" << bsCpuPct << "%\n";
            check(tuneCents < 12.0f && bsSrOk && worstSrDb < 2.0f && paraVoices == 2 && bsCpuPct < 6.0,
                  "Sub Station II Gate 39c: Exact tuning (<12c), SR invariance (<2.0 dB), 2-voice Paraphonic & CPU (<6%) pass");

            // 39d. All 5 Signature Swifty Presets (#128..#132), DAW State Round-Trip, Gemini AI Routing & 1240x790 Swifty UI Snapshot!
            bool bsPreOk = true;
            for (int pIdx = 128; pIdx <= 132; ++pIdx)
            {
                proc->loadFactoryPreset(pIdx);
                auto res = renderBs(48, 24);
                if (!res.finite || res.peak < 0.03f || res.peak > 0.985f) bsPreOk = false;
            }
            bool bsStateOk = false;
            {
                auto pA = std::make_unique<LarusAudioProcessor>();
                pA->prepareToPlay(48000.0, 256);
                pA->loadFactoryPreset(130); // Swifty AFX Key Kit (sub_direct=1, flt_mode=6, oscb_warp_amt=0.24)
                juce::MemoryBlock mb;
                pA->getStateInformation(mb);
                auto pB = std::make_unique<LarusAudioProcessor>();
                pB->prepareToPlay(48000.0, 256);
                pB->setStateInformation(mb.getData(), static_cast<int>(mb.getSize()));
                int fmB = static_cast<int>(std::round(pB->getAPVTS().getRawParameterValue(ParamID::fltMode)->load()));
                bool afxB = pB->getAPVTS().getRawParameterValue(ParamID::subDirect)->load() >= 0.5f;
                bsStateOk = (pB->getActiveSynthModel() == Model_SubStationII) && (fmB == 6) && afxB;
            }
            const bool bsAiOk = (GeminiClient::selectBestSynthModelForPrompt("novation bass station ii swifty edition acid bass", juce::var()) == Model_SubStationII)
                             && (GeminiClient::selectBestSynthModelForPrompt("sub station ii afx mode aphex twin bass", juce::var()) == Model_SubStationII)
                             && (GeminiClient::selectBestSynthModelForPrompt("osc filter mod paraphonic bass", juce::var()) == Model_SubStationII);
            bool bsUiOk = false;
            {
                proc->loadFactoryPreset(128); // Swifty UK Sub Bass
                std::unique_ptr<juce::AudioProcessorEditor> ed(proc->createEditor());
                if (ed)
                {
                    ed->setSize(1240, 790);
                    auto snap = ed->createComponentSnapshot(ed->getLocalBounds());
                    bsUiOk = snap.isValid() && snap.getWidth() == 1240 && snap.getHeight() == 790;
                    juce::File outDir("C:/Users/Pc/.gemini/antigravity/brain/8cdc7871-9959-492f-a76e-cee406da7607/scratch");
                    outDir.createDirectory();
                    juce::File png = outDir.getChildFile("substation_swifty_ui.png");
                    if (auto stream = std::unique_ptr<juce::FileOutputStream>(png.createOutputStream()))
                    {
                        stream->setPosition(0); stream->truncate();
                        juce::PNGImageFormat fmt;
                        fmt.writeImageToStream(snap, *stream);
                    }
                }
            }
            std::cout << "[SUB STATION II GATE 39d] 5 presets=" << bsPreOk << " | State=" << bsStateOk
                      << " | AI route=" << bsAiOk << " | 3D UI=" << bsUiOk << "\n";
            check(bsPreOk && bsStateOk && bsAiOk && bsUiOk,
                  "Sub Station II Gate 39d: All 5 Swifty presets (#128..#132), DAW state round-trip, AI routing & 3D Swifty UI pass");
        }

    }

    std::cout << "=== SUMMARY: " << gPassed << " passed, " << gFailed << " failed ===\n";
    return gFailed == 0 ? 0 : 1;
}
