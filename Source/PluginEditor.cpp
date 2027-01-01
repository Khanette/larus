#include "PluginEditor.h"
#include "UI/ArturiaHardwareSprites.h"
#include <gin_graphics/gin_graphics.h>
#include <melatonin_blur/melatonin_blur.h>

namespace larus
{

LarusAudioProcessorEditor::LarusAudioProcessorEditor(LarusAudioProcessor& p)
    : AudioProcessorEditor(&p),
      audioProcessor(p),
      hwWheels(p.getEngine(), &p.getAPVTS()),
      midiKeyboard(p.getKeyboardState())
{
    // Larus Default uses flagship Obsidian Dark hardware; each classic synth transforms the hardware UI automatically!
    userSelectedTheme = LarusThemeId::ObsidianDark;
    lookAndFeel.applySynthHardwareTheme(audioProcessor.getActiveSynthModel(), userSelectedTheme);
    setOpaque(true);
    setLookAndFeel(&lookAndFeel);

    // --- Header Controls: Categorized 6-Submenu Instrument Library ---
    {
        const auto names = getSynthModelNames();
        juce::PopupMenu iconicMenu, modernMenu, vocalMenu, physicalMenu, experimentalMenu, percussiveMenu;
        for (int i = 0; i < names.size(); ++i)
        {
            if (i == Model_Vektor7) continue; // Yamaha DX7 DSP temporarily shelved for full ground-up rewrite (UI preserved intact!)
            const int itemId = i + 1; // 1-based JUCE ComboBox ID = SynthModelId + 1
            if (i == Model_LarusDefault || i == Model_HyperTwin || i == Model_TitanX8 || i == Model_GrandM || i == Model_Brute12 || i == Model_SubStationII || i == Model_MelloMicro || i == Model_MatrixII || i == Model_Leviathan8 || i == Model_OpBoxII)
                modernMenu.addItem(itemId, names[i]);
            else if (i == Model_ModelV)
                vocalMenu.addItem(itemId, names[i]);
            else if (i == Model_Clav || i == Model_Slap || i == Model_Bratty)
                physicalMenu.addItem(itemId, names[i]);
            else if (i == Model_MagneOM1 || i == Model_ChromaPlane || i == Model_Cosmograph)
                experimentalMenu.addItem(itemId, names[i]);
            else if (i == Model_Subharmonix)
                percussiveMenu.addItem(itemId, names[i]);
            else
                iconicMenu.addItem(itemId, names[i]);
        }
        auto* rootMenu = synthModelBox.getRootMenu();
        rootMenu->addSubMenu("Iconic Synths",            iconicMenu);
        rootMenu->addSubMenu("Modern Synths",            modernMenu);
        rootMenu->addSubMenu("Vocal Synths",             vocalMenu);
        rootMenu->addSubMenu("Physical Modeling Synths", physicalMenu);
        rootMenu->addSubMenu("Experimental Synths",      experimentalMenu);
        rootMenu->addSubMenu("Percussive Synths",        percussiveMenu);
    }
    synthModelBox.setTooltip("Larus Lab Instrument Library: Choose from " + juce::String(static_cast<int>(Model_Count) - 1) + " Active Studio Synthesizers (Iconic / Modern / Vocal / Physical Modeling / Experimental / Percussive - or let Gemini AI auto-pick!)");
    synthModelBox.onChange = [this]()
    {
        if (updatingSynthModelBox) return;
        const int idx = synthModelBox.getSelectedId() - 1;
        if (idx >= 0 && idx < static_cast<int>(Model_Count))
        {
            audioProcessor.selectSynthModel(idx, true);
            syncActiveSynthView(true);
            selectTab(0);
            syncMacroLabels();
            const auto& prof = getSynthModelProfile(idx);
            syncPresetDisplay(juce::String(prof.name) + " Init", "INIT");
            setAiStatus("Loaded Instrument: " + juce::String(prof.name) + " (" + prof.tagline + ")", LarusColors::lime);
        }
    };
    addAndMakeVisible(synthModelBox);

    auto stepPreset = [this](int delta)
    {
        const auto& all = FactoryPresets::getAll();
        const int n = static_cast<int>(all.size());
        if (n <= 0) return;

        const int curModel = audioProcessor.getActiveSynthModel();
        int cur = audioProcessor.getCurrentProgram();
        // If current preset belongs to a different synth (e.g. after switching via synthModelBox), jump directly into this synth's 15 presets!
        if (cur < 0 || cur >= n || all[static_cast<size_t>(cur)].synthModel != curModel)
        {
            for (int i = 0; i < n; ++i)
            {
                if (all[static_cast<size_t>(i)].synthModel == curModel)
                {
                    cur = (delta > 0) ? (i - 1 + n) % n : i;
                    break;
                }
            }
        }

        int next = cur;
        for (int tries = 0; tries < n; ++tries)
        {
            next = (next + delta + n) % n;
            if (all[static_cast<size_t>(next)].synthModel != Model_Vektor7) break;
        }
        audioProcessor.loadFactoryPreset(next);
        syncActiveSynthView();
        syncMacroLabels();
        syncPresetDisplay();
        if (synthPage) synthPage->refreshVisualizers();
    };

    prevPresetBtn.onClick = [stepPreset]() { stepPreset(-1); };
    nextPresetBtn.onClick = [stepPreset]() { stepPreset(+1); };
    addAndMakeVisible(prevPresetBtn);
    addAndMakeVisible(nextPresetBtn);

    presetDisplayBtn.onClick = [this]() { togglePresetBrowser(); };
    addAndMakeVisible(presetDisplayBtn);
    syncPresetDisplay();

    // Undo / Redo / A-B Compare Buttons!
    auto syncAfterStateRestore = [this]()
    {
        syncActiveSynthView(true);
        syncMacroLabels();
        syncPresetDisplay();
        if (synthPage) synthPage->refreshVisualizers();
    };
    undoBtn.onClick = [this, syncAfterStateRestore]()
    {
        if (audioProcessor.undo())
        {
            syncAfterStateRestore();
            setAiStatus("Undone.", LarusColors::cyan);
        }
    };
    redoBtn.onClick = [this, syncAfterStateRestore]()
    {
        if (audioProcessor.redo())
        {
            syncAfterStateRestore();
            setAiStatus("Redone.", LarusColors::cyan);
        }
    };
    abBtn.onClick = [this, syncAfterStateRestore]()
    {
        audioProcessor.toggleABCompare();
        bool bAct = audioProcessor.isSlotBActive();
        abBtn.setButtonText(bAct ? "SLOT B" : "SLOT A");
        abBtn.setToggleState(bAct, juce::dontSendNotification);
        syncAfterStateRestore();
        setAiStatus(bAct ? "A/B Compare: Slot B active" : "A/B Compare: Slot A active", LarusColors::purple);
    };
    addAndMakeVisible(undoBtn);
    addAndMakeVisible(redoBtn);
    addAndMakeVisible(abBtn);

    // Built-in Audio Resampler (REC) + Drag-to-Ableton WAV Pill!
    recBtn.setClickingTogglesState(true);
    recBtn.getProperties().set("larusActionRole", static_cast<int>(AccentRole::Secondary));
    recBtn.onClick = [this]()
    {
        if (recBtn.getToggleState())
        {
            audioProcessor.getEngine().startRecording();
            recBtn.setButtonText("STOP");
            setAiStatus("Recording internal audio (up to 8s)... Play notes then click STOP!", LarusColors::danger);
        }
        else
        {
            auto wav = audioProcessor.getEngine().stopRecordingAndExportWav();
            recBtn.setButtonText("REC");
            if (wav.existsAsFile())
            {
                wavDragPill.setFile(wav);
                setAiStatus("Captured WAV ready! Drag 'DRAG WAV' onto Ableton or click it to load into Granular!", LarusColors::lime);
            }
            else
            {
                setAiStatus("Recording was silent - play notes while REC is active.", LarusColors::amber);
            }
        }
    };
    addAndMakeVisible(recBtn);

    wavDragPill.onLoadGranular = [this](const juce::File& f)
    {
        if (audioProcessor.getEngine().getGranularBank().loadFromFile(0, f))
        {
            if (auto* ep = audioProcessor.getAPVTS().getParameter(ParamID::oscAEngine))
                ep->setValueNotifyingHost(ep->convertTo0to1(static_cast<float>(Engine_Granular)));
            setAiStatus("Loaded captured WAV into Osc A Granular Sampler!", LarusColors::lime);
        }
    };
    addAndMakeVisible(wavDragPill);

    addAndMakeVisible(scopeDisplay);

    LarusColors::tagAccentRole(mpeBtn, AccentRole::Highlight);
    mpeBtn.setTooltip("MPE (MIDI Polyphonic Expression): Per-note +/-48st Pitch Bend, Pressure & CC #74 Slide (Ableton Push 3 / Seaboard / Osmose)");
    addAndMakeVisible(mpeBtn);
    mpeAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(
        audioProcessor.getAPVTS(), ParamID::mpeEnabled, mpeBtn);

    polyModeBox.addItemList(getPolyModeNames(), 1);
    addAndMakeVisible(polyModeBox);
    polyModeAtt = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(
        audioProcessor.getAPVTS(), ParamID::polyMode, polyModeBox);

    glideKnob  = std::make_unique<KnobBox>(audioProcessor.getAPVTS(), ParamID::glideTime, "GLIDE", LarusColors::purple);
    masterKnob = std::make_unique<KnobBox>(audioProcessor.getAPVTS(), ParamID::masterGain, "MASTER", LarusColors::cyan);
    glideKnob->setLabelContrastsWithHeader(true);
    masterKnob->setLabelContrastsWithHeader(true);
    addAndMakeVisible(glideKnob.get());
    addAndMakeVisible(masterKnob.get());

    // --- Always-Visible Gemini AI Quick Bar ---
    quickPromptEdit.setTextToShowWhenEmpty("Gemini AI: Describe any sound (e.g. 'Prophet-5 warm brass', 'acoustic harp', 'analog bass' - any language)...", LarusColors::textDim);
    quickPromptEdit.setFont(juce::FontOptions(15.5f));
    quickPromptEdit.setJustification(juce::Justification::centredLeft);
    quickPromptEdit.setIndents(7, 0);
    quickPromptEdit.onTextChange = [this]()
    {
        // Prevent QWERTY piano keys from getting latched while typing in the AI prompt bar!
        midiKeyboard.releaseAllStuckUiKeys();
    };
    quickPromptEdit.onReturnKey = [this]()
    {
        if (quickPromptEdit.getText().trim().isNotEmpty())
            handleAiGenerate(quickPromptEdit.getText().trim(), false);
    };
    addAndMakeVisible(quickPromptEdit);

    quickGenBtn.getProperties().set("larusActionRole", static_cast<int>(AccentRole::Secondary));
    quickGenBtn.onClick = [this]()
    {
        if (quickPromptEdit.getText().trim().isNotEmpty())
            handleAiGenerate(quickPromptEdit.getText().trim(), false);
        else
            selectTab(4);
    };
    addAndMakeVisible(quickGenBtn);

    quickEvolveBtn.getProperties().set("larusActionRole", static_cast<int>(AccentRole::Tertiary));
    quickEvolveBtn.onClick = [this]()
    {
        if (quickPromptEdit.getText().trim().isNotEmpty())
            handleAiGenerate(quickPromptEdit.getText().trim(), true);
        else
            selectTab(4);
    };
    addAndMakeVisible(quickEvolveBtn);

    modelBox.setTextWhenNothingSelected("Gemini Model (Enter API Key)");
    modelBox.onChange = [this]()
    {
        if (updatingModelBox) return;
        int idx = modelBox.getSelectedItemIndex();
        if (idx >= 0 && idx < static_cast<int>(cachedModels.size()))
        {
            const auto& m = cachedModels[static_cast<size_t>(idx)];
            audioProcessor.getGeminiClient().setSelectedModel(m.id);
            audioProcessor.getGeminiClient().saveConfig();
            if (aiPage) aiPage->updateModelListView(cachedModels, m.id);
            setAiStatus("Active Model: " + m.id + " (Auto-fallback on high load enabled)", LarusColors::cyan);
        }
    };
    addAndMakeVisible(modelBox);

    apiKeyBtn.onClick = [this]() { selectTab(4); };
    addAndMakeVisible(apiKeyBtn);

    aiStatusLabel.setFont(juce::FontOptions(13.0f, juce::Font::bold));
    aiStatusLabel.setJustificationType(juce::Justification::centredLeft);
    setAiStatus("Enter Gemini API Key -> Latest Flash-Lite auto-selected  |  Right-Click any Knob: MIDI Learn  |  Click Scope: OSC/FFT/VEC", LarusColors::textDim);
    addAndMakeVisible(aiStatusLabel);

    // 6 One-Click AI Quick Polish Chips!
    struct PolishChip { const char* label; const char* prompt; };
    static constexpr PolishChip kChips[6] = {
        { "WARMER",   "Make the current sound warmer, rounder, more analog with subtle vintage drift and smooth low-mid warmth" },
        { "BRIGHTER", "Make the current sound brighter, clearer, with more sparkling upper harmonics and airy sheen" },
        { "WIDER",    "Make the current sound wider and more cinematic in stereo with lush chorus, shimmer and spatial width" },
        { "PUNCHIER", "Make the current sound punchier, tighter and more impactful with snappier attack and OTT punch" },
        { "80s VHS",  "Give the current sound authentic 1980s retro synthwave VHS tape warmth, subtle flutter and lush hall" },
        { "CLEANER",  "Make the current sound cleaner, purer, less noisy and more studio-polished" }
    };
    for (int i = 0; i < 6; ++i)
    {
        auto& b = polishChipBtns[static_cast<size_t>(i)];
        b.setButtonText(kChips[i].label);
        b.getProperties().set("larusMicroChip", true);
        juce::String pr = kChips[i].prompt;
        b.onClick = [this, pr]() { handleAiGenerate(pr, true); };
        addAndMakeVisible(b);
    }

    // --- 5 Hardware Console Bank Selector Tabs ---
    const char* tabNames[5] = { "LARUS DEFAULT (6 ENG)", "ARP / SEQ", "FX RACK (10)", "MOD MATRIX", "AI STUDIO & PRESETS" };
    for (int i = 0; i < 5; ++i)
    {
        tabButtons[static_cast<size_t>(i)].setButtonText(tabNames[i]);
        tabButtons[static_cast<size_t>(i)].getProperties().set("larusHardwareTab", true);
        tabButtons[static_cast<size_t>(i)].onClick = [this, i]() { selectTab(i); };
        addAndMakeVisible(tabButtons[static_cast<size_t>(i)]);
    }

    auto onModDrop = [this](int modSrc, int modDst)
    {
        if (audioProcessor.assignModulation(modSrc, modDst, 0.42f))
        {
            auto srcs = getModSourceNames();
            auto dsts = getModDestNames();
            setAiStatus("Mod Linked: " + srcs[modSrc] + " -> " + dsts[modDst], LarusColors::lime);
        }
    };

    // --- Pages: ONLY create MainSynthPage immediately; lazy-create other 4 tabs on first click to save RAM & startup time! ---
    synthPage = std::make_unique<MainSynthPage>(audioProcessor.getAPVTS(), audioProcessor.getEngine(), onModDrop,
                                                [this](int oscIdx) { openWavetableEditor(oscIdx); });
    addChildComponent(synthPage.get());

    // arpPage, fxPage, modPage, aiPage, and wtEditorModal are allocated LAZILY on first open!

    selectTab(0);
    syncActiveSynthView(true);
    syncMacroLabels();

    addAndMakeVisible(hwWheels);
    addAndMakeVisible(midiKeyboard);

    if (audioProcessor.getGeminiClient().getApiKey().isNotEmpty())
    {
        auto existing = audioProcessor.getGeminiClient().getAvailableModels();
        if (!existing.empty())
            refreshModelDropdown(existing, audioProcessor.getGeminiClient().getSelectedModel());
        else
            handleApiKeyConnect(audioProcessor.getGeminiClient().getApiKey());
    }

    setResizable(true, true);
    setResizeLimits(1060, 700, 1680, 1080);
    setSize(1240, 790);

    currentTimerHz = 18;
    startTimerHz(18);
}

void LarusAudioProcessorEditor::ensureTabCreated(int tabIndex)
{
    if (tabIndex == 1 && !arpPage)
    {
        arpPage = std::make_unique<ArpChordPage>(audioProcessor.getAPVTS(), audioProcessor.getEngine().getArpEngine(),
                                                 [this](const juce::String& pr) { handleAiArpGenerate(pr); });
        addChildComponent(arpPage.get());
        if (!lastPageArea.isEmpty()) arpPage->setBounds(lastPageArea);
    }
    else if (tabIndex == 2 && !fxPage)
    {
        fxPage = std::make_unique<FXRackPage>(audioProcessor.getAPVTS());
        addChildComponent(fxPage.get());
        if (!lastPageArea.isEmpty()) fxPage->setBounds(lastPageArea);
    }
    else if (tabIndex == 3 && !modPage)
    {
        modPage = std::make_unique<ModMatrixPage>(audioProcessor.getAPVTS());
        addChildComponent(modPage.get());
        if (!lastPageArea.isEmpty()) modPage->setBounds(lastPageArea);
    }
    else if (tabIndex == 4 && !aiPage)
    {
        AIStudioPage::Callbacks aiCbs;
        aiCbs.onKeySubmitted        = [this](const juce::String& k) { handleApiKeyConnect(k); };
        aiCbs.onGenerate            = [this](const juce::String& pr, bool ev) { handleAiGenerate(pr, ev); };
        aiCbs.onGenerate4Variations = [this](const juce::String& pr) { handleAi4Variations(pr); };
        aiCbs.onAudioToSynth        = [this](const juce::File& f, const juce::String& hint) { handleAudioToSynth(f, hint); };
        aiCbs.onSelectVariation     = [this](const juce::var& patchVar)
        {
            juce::String nm, ds;
            if (audioProcessor.applyAIPatchJson(patchVar, nm, ds))
            {
                syncActiveSynthView(true);
                syncMacroLabels();
                if (synthPage) synthPage->refreshVisualizers();
                const juce::String synthNm = getSynthModelProfile(audioProcessor.getActiveSynthModel()).name;
                syncPresetDisplay(nm, "AI");
                setAiStatus("Variation Loaded -> [" + synthNm + "] " + nm, LarusColors::lime);
            }
        };
        aiCbs.onCaptureSlotA = [this]() { audioProcessor.captureMorphSlotA(); };
        aiCbs.onCaptureSlotB = [this]() { audioProcessor.captureMorphSlotB(); };
        aiCbs.onXYMorph      = [this](float x, float y) { audioProcessor.applyXYMorph(x, y); };
        aiCbs.onMutatePatch  = [this](float amt)
        {
            audioProcessor.mutatePatch(amt);
            setAiStatus("Mutated current patch DNA! (Click UNDO to revert)", LarusColors::amber);
            if (synthPage) synthPage->refreshVisualizers();
        };
        aiCbs.onHybridizeAB  = [this]()
        {
            audioProcessor.hybridizeMorphSlots();
            setAiStatus("Hybridized Slot A + Slot B DNA! (Click UNDO to revert)", LarusColors::cyan);
            if (synthPage) synthPage->refreshVisualizers();
        };
        aiCbs.onLoadFactoryPreset = [this](int facIdx)
        {
            audioProcessor.loadFactoryPreset(facIdx);
            syncActiveSynthView(true);
            syncMacroLabels();
            if (synthPage) synthPage->refreshVisualizers();
            syncPresetDisplay();
            setAiStatus("Loaded Factory Preset: " + audioProcessor.getCurrentPatchName(), LarusColors::lime);
        };
        aiCbs.onSaveUserPreset = [this](const juce::String& nm, const juce::String& cat)
        {
            if (audioProcessor.saveUserPreset(nm, cat, "user"))
                setAiStatus("Preset saved: " + nm + ".laruspreset", LarusColors::lime);
        };
        aiCbs.onLoadUserPreset = [this](const juce::File& f)
        {
            juce::String nm, ds;
            if (audioProcessor.loadUserPreset(f, nm, ds))
            {
                syncActiveSynthView(true);
                syncMacroLabels();
                if (synthPage) synthPage->refreshVisualizers();
                syncPresetDisplay(nm, "USER");
                setAiStatus("User Preset Loaded: " + nm, LarusColors::lime);
            }
        };

        aiPage = std::make_unique<AIStudioPage>(audioProcessor.getGeminiClient(), std::move(aiCbs));
        addChildComponent(aiPage.get());
        if (!lastPageArea.isEmpty()) aiPage->setBounds(lastPageArea);
        if (!cachedModels.empty())
            aiPage->updateModelListView(cachedModels, activeModelId);
    }
}

LarusAudioProcessorEditor::~LarusAudioProcessorEditor()
{
    stopTimer();
    setLookAndFeel(nullptr);
}

void LarusAudioProcessorEditor::openWavetableEditor(int oscIdx)
{
    if (!wtEditorModal)
    {
        wtEditorModal = std::make_unique<WavetableEditorModal>(
            audioProcessor.getEngine().getWavetableBank(),
            audioProcessor.getAPVTS(),
            [safeEd = juce::Component::SafePointer<LarusAudioProcessorEditor>(this)]()
            {
                juce::MessageManager::callAsync([safeEd]()
                {
                    if (safeEd && safeEd->wtEditorModal)
                    {
                        safeEd->removeChildComponent(safeEd->wtEditorModal.get());
                        safeEd->wtEditorModal.reset();
                    }
                });
            });
        addChildComponent(wtEditorModal.get());
    }
    wtEditorModal->setBounds(getLocalBounds());
    wtEditorModal->openForOsc(oscIdx);
}

void LarusAudioProcessorEditor::parentHierarchyChanged()
{
    if (auto* peer = getPeer())
    {
        if (peer->getCurrentRenderingEngine() != 0)
            peer->setCurrentRenderingEngine(0); // Force lightweight GDI/Software renderer (zero Direct2D/D3D11 RAM bloat!)
    }
}

void LarusAudioProcessorEditor::visibilityChanged()
{
    // Safely persist any lock-free audio-thread MIDI Learn capture on the message thread
    audioProcessor.commitPendingMidiLearn();

    if (!isShowing())
        bgCache = {};
}

bool LarusAudioProcessorEditor::isInterestedInFileDrag(const juce::StringArray& files)
{
    for (const auto& f : files)
        if (AIStudioPage::isAudioFilePath(f))
            return true;
    return false;
}

void LarusAudioProcessorEditor::fileDragEnter(const juce::StringArray&, int, int)
{
    globalAudioDragHover = true;
    repaint();
}

void LarusAudioProcessorEditor::fileDragExit(const juce::StringArray&)
{
    globalAudioDragHover = false;
    repaint();
}

void LarusAudioProcessorEditor::filesDropped(const juce::StringArray& files, int, int)
{
    globalAudioDragHover = false;
    for (const auto& f : files)
    {
        if (AIStudioPage::isAudioFilePath(f))
        {
            juce::File audioFile(f);
            if (audioFile.existsAsFile())
            {
                if (aiPage) aiPage->setLastDroppedAudioName(audioFile.getFileName());
                handleAudioToSynth(audioFile, quickPromptEdit.getText().trim());
                break;
            }
        }
    }
    repaint();
}

void LarusAudioProcessorEditor::syncMacroLabels()
{
    if (synthPage)
        synthPage->setMacroLabels(audioProcessor.getMacroName(0), audioProcessor.getMacroName(1),
                                  audioProcessor.getMacroName(2), audioProcessor.getMacroName(3));
}

void LarusAudioProcessorEditor::showKnobContextMenu(const juce::String& paramId, int modDest, juce::Component* anchor)
{
    juce::PopupMenu menu;
    int mappedCc = audioProcessor.getMidiLearnCCForParam(paramId);
    bool waiting = (audioProcessor.getMidiLearnPendingParam() == paramId);

    if (waiting)
        menu.addItem(1, "Cancel MIDI Learn");
    else
        menu.addItem(1, "MIDI Learn (twist hardware knob...)" + (mappedCc >= 0 ? (" [CC #" + juce::String(mappedCc) + "]") : ""));

    if (mappedCc >= 0)
        menu.addItem(2, "Clear MIDI CC #" + juce::String(mappedCc));

    menu.addSeparator();
    menu.addItem(3, "Reset Parameter to Default");
    if (modDest > ModDst_None)
        menu.addItem(4, "Clear All Modulations on This Knob");

    juce::Component::SafePointer<LarusAudioProcessorEditor> safeThis(this);
    menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(anchor),
                       [safeThis, paramId, modDest, waiting](int choice)
    {
        if (!safeThis || choice == 0) return;
        if (choice == 1)
        {
            if (waiting)
            {
                safeThis->audioProcessor.cancelMidiLearn();
                safeThis->setAiStatus("MIDI Learn cancelled.", LarusColors::textDim);
            }
            else
            {
                safeThis->audioProcessor.startMidiLearn(paramId);
                safeThis->setAiStatus("MIDI LEARN ACTIVE for '" + paramId + "' - twist any knob on your MIDI controller!", LarusColors::amber);
            }
        }
        else if (choice == 2)
        {
            safeThis->audioProcessor.clearMidiLearnForParam(paramId);
            safeThis->setAiStatus("Cleared MIDI CC mapping for '" + paramId + "'.", LarusColors::cyan);
        }
        else if (choice == 3)
        {
            if (auto* p = safeThis->audioProcessor.getAPVTS().getParameter(paramId))
                p->setValueNotifyingHost(p->getDefaultValue());
        }
        else if (choice == 4)
        {
            safeThis->audioProcessor.clearModulationsForDest(modDest);
            safeThis->setAiStatus("Cleared modulations targeting '" + paramId + "'.", LarusColors::cyan);
        }
    });
}

void LarusAudioProcessorEditor::setTheme(LarusThemeId /*themeId*/, bool /*savePreference*/)
{
    userSelectedTheme = LarusThemeId::ObsidianDark;
    lookAndFeel.applySynthHardwareTheme(audioProcessor.getActiveSynthModel(), userSelectedTheme);

    quickPromptEdit.applyColourToAllText(LarusColors::textMain, true);
    quickPromptEdit.setTextToShowWhenEmpty(quickPromptEdit.getTextToShowWhenEmpty(), LarusColors::textDim);
    aiStatusLabel.setColour(juce::Label::textColourId, LarusColors::textDim);

    sendLookAndFeelChange();
    if (synthPage) synthPage->refreshVisualizers();
    resized();
    bgCache = {};
    repaint();
}

void LarusAudioProcessorEditor::openPresetBrowser(int synthModelFilter)
{
    midiKeyboard.releaseAllStuckUiKeys();
    if (!presetBrowser)
    {
        AnalogPresetBrowserOverlay::Callbacks cbs;
        cbs.onPresetAudition = [this](int facIdx)
        {
            audioProcessor.loadFactoryPreset(facIdx);
            syncActiveSynthView();
            syncMacroLabels();
            syncPresetDisplay();
            if (synthPage) synthPage->refreshVisualizers();
            if (presetBrowser && presetBrowser->isVisible())
                presetBrowser->toFront(false);
        };
        cbs.onPresetCommitAndClose = [this](int facIdx)
        {
            audioProcessor.loadFactoryPreset(facIdx);
            syncActiveSynthView(true);
            if (activeTab != 0) selectTab(0);
            syncMacroLabels();
            syncPresetDisplay();
            if (synthPage) synthPage->refreshVisualizers();
            if (presetBrowser) presetBrowser->closeBrowser();
            setAiStatus("Loaded Preset: " + audioProcessor.getCurrentPatchName(), LarusColors::lime);
        };
        cbs.onClose = [this]()
        {
            presetDisplayBtn.setVaultOpen(false);
        };
        cbs.onSearchFocused = [this]()
        {
            midiKeyboard.releaseAllStuckUiKeys();
        };
        presetBrowser = std::make_unique<AnalogPresetBrowserOverlay>(std::move(cbs));
        addChildComponent(presetBrowser.get());
    }

    presetBrowser->setBounds(getLocalBounds());
    presetBrowser->openForCurrentState(audioProcessor.getActiveSynthModel(), audioProcessor.getCurrentProgram());
    if (synthModelFilter >= -1)
        presetBrowser->setSelectedSynthFilter(synthModelFilter);
    presetDisplayBtn.setVaultOpen(true);
}

void LarusAudioProcessorEditor::togglePresetBrowser()
{
    if (presetBrowser && presetBrowser->isVisible())
        presetBrowser->closeBrowser();
    else
        openPresetBrowser(-2);
}

void LarusAudioProcessorEditor::syncPresetDisplay(const juce::String& customTitle, const juce::String& customType)
{
    const int curModel = audioProcessor.getActiveSynthModel();
    const juce::String synthNm = getSynthModelProfile(curModel).name;
    const bool vaultOpen = (presetBrowser && presetBrowser->isVisible());

    if (customTitle.isNotEmpty())
    {
        presetDisplayBtn.setDisplay(synthNm, customTitle, customType.isNotEmpty() ? customType : "INIT", vaultOpen);
        return;
    }

    const auto& all = FactoryPresets::getAll();
    const int curProg = audioProcessor.getCurrentProgram();
    if (audioProcessor.isFactoryPresetActive() && curProg >= 0 && curProg < static_cast<int>(all.size())
        && all[static_cast<size_t>(curProg)].synthModel == curModel)
    {
        const auto& fp = all[static_cast<size_t>(curProg)];
        presetDisplayBtn.setDisplay(fp.category, fp.name, fp.soundType, vaultOpen);
    }
    else
    {
        presetDisplayBtn.setDisplay(synthNm, audioProcessor.getCurrentPatchName(), "INIT", vaultOpen);
    }
}

void LarusAudioProcessorEditor::selectTab(int tabIndex)
{
    activeTab = tabIndex;
    ensureTabCreated(tabIndex);
    for (int i = 0; i < 5; ++i)
        tabButtons[static_cast<size_t>(i)].setToggleState(i == tabIndex, juce::dontSendNotification);

    const int curModel = audioProcessor.getActiveSynthModel();
    if (tabIndex == 0 && curModel > 0 && !classicDeck)
    {
        classicDeck = std::make_unique<ClassicSynthDeck>(audioProcessor.getAPVTS(), audioProcessor.getEngine(),
                                                         &audioProcessor.getKeyboardState());
        classicDeck->setPatchNameProvider([this]() { return audioProcessor.getCurrentPatchName(); });
        addChildComponent(classicDeck.get());
        if (!lastPageArea.isEmpty()) classicDeck->setBounds(lastPageArea);
    }

    if (synthPage)   synthPage->setVisible(tabIndex == 0 && curModel == 0);
    if (classicDeck) classicDeck->setVisible(tabIndex == 0 && curModel > 0);
    if (arpPage)     arpPage->setVisible(tabIndex == 1);
    if (fxPage)      fxPage->setVisible(tabIndex == 2);
    if (modPage)     modPage->setVisible(tabIndex == 3);
    if (aiPage)      aiPage->setVisible(tabIndex == 4);
}

void LarusAudioProcessorEditor::syncActiveSynthView(bool forceRefresh)
{
    int model = audioProcessor.getActiveSynthModel();
    if (!forceRefresh && model == displayedSynthModel)
        return;

    // Ensure lazy per-synth DSP pools are prepared even if DAW automation switched synth_model directly!
    audioProcessor.getEngine().ensureModelResourcesPrepared(model);
    displayedSynthModel = model;
    updatingSynthModelBox = true;
    synthModelBox.setSelectedId(model + 1, juce::dontSendNotification);
    updatingSynthModelBox = false;

    syncPresetDisplay();

    // Automatically harmonize the ENTIRE outer hardware console (header chrome, AI OLED bar, tabs, scope,
    // wheels, keybed felt, and wood/aluminum side cheeks!) to match the active physical instrument!
    lookAndFeel.applySynthHardwareTheme(model, userSelectedTheme);
    quickPromptEdit.applyColourToAllText(LarusColors::textMain, true);
    sendLookAndFeelChange();

    const auto& prof = getSynthModelProfile(model);
    tabButtons[0].setButtonText(model == 0 ? "LARUS DEFAULT (6 ENG)"
                                           : (juce::String(prof.name).toUpperCase() + " DECK"));

    if (model > 0)
    {
        if (!classicDeck)
        {
            classicDeck = std::make_unique<ClassicSynthDeck>(audioProcessor.getAPVTS(), audioProcessor.getEngine(),
                                                             &audioProcessor.getKeyboardState());
            classicDeck->setPatchNameProvider([this]() { return audioProcessor.getCurrentPatchName(); });
            addChildComponent(classicDeck.get());
        }
        classicDeck->setSynthModel(model);
        if (!lastPageArea.isEmpty()) classicDeck->setBounds(lastPageArea);
    }

    if (synthPage)   synthPage->setVisible(activeTab == 0 && model == 0);
    if (classicDeck) classicDeck->setVisible(activeTab == 0 && model > 0);
    bgCache = {};
    repaint();
}

void LarusAudioProcessorEditor::setAiStatus(const juce::String& msg, juce::Colour col)
{
    aiStatusLabel.setText(msg, juce::dontSendNotification);
    aiStatusLabel.setColour(juce::Label::textColourId, col);
}

void LarusAudioProcessorEditor::refreshModelDropdown(const std::vector<GeminiModelInfo>& models,
                                                     const juce::String& activeModel)
{
    cachedModels = models;
    activeModelId = activeModel;
    updatingModelBox = true;
    modelBox.clear(juce::dontSendNotification);
    int selectIdx = 0;
    for (int i = 0; i < static_cast<int>(models.size()); ++i)
    {
        const auto& m = models[static_cast<size_t>(i)];
        juce::String label = m.id;
        if (i == 0 && m.tier == 0) label += "  [AUTO LITE]";
        modelBox.addItem(label, i + 1);
        if (m.id == activeModel) selectIdx = i;
    }
    if (!models.empty())
        modelBox.setSelectedItemIndex(selectIdx, juce::dontSendNotification);
    updatingModelBox = false;

    if (aiPage) aiPage->updateModelListView(models, activeModel);
}

void LarusAudioProcessorEditor::handleApiKeyConnect(const juce::String& newKey)
{
    auto& client = audioProcessor.getGeminiClient();
    client.setApiKey(newKey);
    client.saveConfig();

    setAiStatus("Fetching latest Gemini models...", LarusColors::amber);
    if (aiPage) { aiPage->setBusy(true); aiPage->appendLog("Fetching available Gemini models..."); }

    juce::Component::SafePointer<LarusAudioProcessorEditor> safeThis(this);
    client.fetchModelsAsync([safeThis](bool ok, const std::vector<GeminiModelInfo>& models,
                                       const juce::String& defModel, const juce::String& statusMsg)
    {
        if (!safeThis) return;
        if (safeThis->aiPage) safeThis->aiPage->setBusy(false);
        if (ok)
        {
            safeThis->refreshModelDropdown(models, defModel);
            safeThis->setAiStatus("Ready | " + statusMsg, LarusColors::lime);
            if (safeThis->aiPage) safeThis->aiPage->appendLog("SUCCESS: " + statusMsg);
        }
        else
        {
            safeThis->setAiStatus(statusMsg, LarusColors::danger);
            if (safeThis->aiPage) safeThis->aiPage->appendLog("ERROR: " + statusMsg);
        }
    });
}

void LarusAudioProcessorEditor::setAiBusy(bool busy)
{
    aiRequestInFlight = busy;
    quickGenBtn.setEnabled(!busy);
    quickEvolveBtn.setEnabled(!busy);
    for (auto& chip : polishChipBtns)
        chip.setEnabled(!busy);
    if (aiPage)
        aiPage->setBusy(busy);
}

void LarusAudioProcessorEditor::handleAiGenerate(const juce::String& prompt, bool evolveMode)
{
    if (aiRequestInFlight)
    {
        setAiStatus("AI request already in progress - please wait...", LarusColors::amber);
        return;
    }

    auto& client = audioProcessor.getGeminiClient();
    if (client.getApiKey().isEmpty())
    {
        setAiStatus("Please enter your Gemini API key first (AI STUDIO tab).", LarusColors::amber);
        selectTab(4);
        return;
    }

    quickPromptEdit.setText(prompt, false);
    setAiBusy(true);
    if (aiPage) aiPage->appendLog((evolveMode ? "[EVOLVE] " : "[DESIGN] ") + prompt);

    juce::String currentState = evolveMode ? audioProcessor.exportCurrentPatchJson() : juce::String();
    juce::Component::SafePointer<LarusAudioProcessorEditor> safeThis(this);

    client.generateSynthPatchAsync(
        prompt, currentState,
        [safeThis](const juce::String& liveStatus)
        {
            if (!safeThis) return;
            auto col = liveStatus.containsIgnoreCase("busy") || liveStatus.containsIgnoreCase("fallback") || liveStatus.containsIgnoreCase("load")
                ? LarusColors::amber : LarusColors::cyan;
            safeThis->setAiStatus(liveStatus, col);
            if (safeThis->aiPage) safeThis->aiPage->appendLog(liveStatus);
        },
        [safeThis, evolveMode](const GeminiGenerateResult& res)
        {
            if (!safeThis) return;
            safeThis->setAiBusy(false);

            auto latestModels = safeThis->audioProcessor.getGeminiClient().getAvailableModels();
            if (!latestModels.empty())
                safeThis->refreshModelDropdown(latestModels, safeThis->audioProcessor.getGeminiClient().getSelectedModel());

            if (res.success)
            {
                juce::String patchName, patchDesc;
                if (safeThis->audioProcessor.applyAIPatchJson(res.parsedJson, patchName, patchDesc, evolveMode))
                {
                    safeThis->syncActiveSynthView(true);
                    if (!evolveMode && safeThis->activeTab != 0)
                        safeThis->selectTab(0);
                    safeThis->syncMacroLabels();
                    if (safeThis->synthPage) safeThis->synthPage->refreshVisualizers();
                    if (safeThis->arpPage) safeThis->arpPage->repaint();

                    const bool seqActive = (safeThis->audioProcessor.getAPVTS().getRawParameterValue(ParamID::arpOn)->load() >= 0.5f);
                    safeThis->tabButtons[1].setButtonText(seqActive ? "ARP / SEQ [ON]" : "ARP / SEQ");

                    const juce::String synthNm = getSynthModelProfile(safeThis->audioProcessor.getActiveSynthModel()).name;
                    safeThis->syncPresetDisplay(patchName, seqActive ? "AI SEQ" : "AI");
                    juce::String status = "AI Selected [" + synthNm + "]: " + patchName + (seqActive ? " + 16-Step Seq" : "") + " [" + res.usedModel + "]";
                    if (res.didFallback) status += " (Fallback: " + res.initialModel + " -> " + res.usedModel + ")";
                    safeThis->setAiStatus(status, LarusColors::lime);
                    if (safeThis->aiPage)
                    {
                        safeThis->aiPage->appendLog("SUCCESS -> [" + synthNm + "] " + patchName + " (" + res.usedModel + ")");
                        juce::String plan = res.parsedJson.getProperty("soundDesignPlan", "").toString().trim();
                        if (plan.isNotEmpty()) safeThis->aiPage->appendLog("Plan: " + plan);
                        juce::String aud = res.parsedJson.getProperty("auditionSummary", "").toString().trim();
                        if (aud.isNotEmpty()) safeThis->aiPage->appendLog("Audition: " + aud);
                        if (patchDesc.isNotEmpty()) safeThis->aiPage->appendLog("Notes: " + patchDesc);
                    }
                }
            }
            else
            {
                safeThis->setAiStatus(res.errorMessage, LarusColors::danger);
                if (safeThis->aiPage) safeThis->aiPage->appendLog("ERROR: " + res.errorMessage);
            }
        });
}

void LarusAudioProcessorEditor::handleAi4Variations(const juce::String& prompt)
{
    if (aiRequestInFlight)
    {
        setAiStatus("AI request already in progress - please wait...", LarusColors::amber);
        return;
    }
    auto& client = audioProcessor.getGeminiClient();
    if (client.getApiKey().isEmpty()) { setAiStatus("Please enter your Gemini API key first.", LarusColors::amber); return; }
    setAiBusy(true);
    if (aiPage) aiPage->appendLog("[4x VARIATIONS] " + prompt);

    juce::Component::SafePointer<LarusAudioProcessorEditor> safeThis(this);
    client.generateVariationsAsync(
        prompt,
        [safeThis](const juce::String& st) { if (safeThis) safeThis->setAiStatus(st, LarusColors::cyan); },
        [safeThis, prompt](const GeminiGenerateResult& res)
        {
            if (!safeThis) return;
            safeThis->setAiBusy(false);
            if (res.success && res.parsedJson.isObject())
            {
                auto varsArr = res.parsedJson.getProperty("variations", juce::var());
                std::vector<juce::var> list;
                if (varsArr.isArray())
                {
                    for (int i = 0; i < std::min(4, varsArr.size()); ++i)
                    {
                        juce::var v = varsArr[i];
                        if (auto* vo = v.getDynamicObject())
                        {
                            if (static_cast<int>(std::round(static_cast<double>(vo->getProperty("synth_model")))) == Model_Vektor7)
                                vo->setProperty("synth_model", static_cast<int>(Model_PhaseZ1));
                            if (auto* vp = vo->getProperty("params").getDynamicObject())
                                if (static_cast<int>(std::round(static_cast<double>(vp->getProperty("synth_model")))) == Model_Vektor7)
                                    vp->setProperty("synth_model", static_cast<int>(Model_PhaseZ1));
                        }
                        GeminiClient::enforceTextPromptGuardrails(v, prompt, true);
                        GeminiClient::enhanceProfessionalPatchQuality(v, prompt);
                        list.push_back(v);
                    }
                }
                if (!list.empty())
                {
                    if (safeThis->aiPage) safeThis->aiPage->setVariations(list);
                    juce::String nm, ds;
                    safeThis->audioProcessor.applyAIPatchJson(list[0], nm, ds);
                    safeThis->syncActiveSynthView(true);
                    safeThis->syncMacroLabels();
                    safeThis->syncPresetDisplay(nm, "AI");
                    if (safeThis->synthPage) safeThis->synthPage->refreshVisualizers();
                    const juce::String synthNm = getSynthModelProfile(safeThis->audioProcessor.getActiveSynthModel()).name;
                    safeThis->setAiStatus("4 Variations ready! Active: [" + synthNm + "] " + nm + " (" + res.usedModel + ")", LarusColors::lime);
                    if (safeThis->aiPage) safeThis->aiPage->appendLog("4 variations ready! Click VAR 1..4 to audition across synths.");
                    return;
                }
            }
            safeThis->setAiStatus(res.errorMessage.isNotEmpty() ? res.errorMessage : "Failed to generate variations.", LarusColors::danger);
        });
}

void LarusAudioProcessorEditor::handleAudioToSynth(const juce::File& audioFile, const juce::String& hint)
{
    if (aiRequestInFlight)
    {
        setAiStatus("AI request already in progress - please wait...", LarusColors::amber);
        return;
    }
    auto& client = audioProcessor.getGeminiClient();
    if (client.getApiKey().isEmpty())
    {
        setAiStatus("Drop received (" + audioFile.getFileName() + ") - please enter your Gemini API key first!", LarusColors::amber);
        selectTab(4);
        if (aiPage) aiPage->setLastDroppedAudioName(audioFile.getFileName());
        return;
    }
    setAiStatus("Analyzing dropped audio: " + audioFile.getFileName() + "...", LarusColors::amber);
    setAiBusy(true);
    if (aiPage)
    {
        aiPage->setLastDroppedAudioName(audioFile.getFileName());
        aiPage->appendLog("[AUDIO-TO-SYNTH] " + audioFile.getFileName());
    }

    juce::Component::SafePointer<LarusAudioProcessorEditor> safeThis(this);
    client.analyzeAudioToPatchAsync(
        audioFile, hint,
        [safeThis](const juce::String& st)
        {
            if (!safeThis) return;
            safeThis->setAiStatus(st, st.startsWith("[DSP") ? LarusColors::cyan : LarusColors::amber);
            if (safeThis->aiPage) safeThis->aiPage->appendLog(st);
        },
        [safeThis](const GeminiGenerateResult& res)
        {
            if (!safeThis) return;
            safeThis->setAiBusy(false);
            if (res.success)
            {
                juce::String nm, ds;
                if (safeThis->audioProcessor.applyAIPatchJson(res.parsedJson, nm, ds))
                {
                    safeThis->syncActiveSynthView(true);
                    if (safeThis->activeTab != 0)
                        safeThis->selectTab(0);
                    safeThis->syncMacroLabels();
                    if (safeThis->synthPage) safeThis->synthPage->refreshVisualizers();
                    const juce::String synthNm = getSynthModelProfile(safeThis->audioProcessor.getActiveSynthModel()).name;
                    safeThis->syncPresetDisplay(nm, "AI");
                    safeThis->setAiStatus("Audio-to-Synth -> [" + synthNm + "] " + nm + " [" + res.usedModel + "]", LarusColors::lime);
                    if (safeThis->aiPage) safeThis->aiPage->appendLog("AUDIO-TO-SYNTH SUCCESS -> [" + synthNm + "] " + nm + " - " + ds);
                    return;
                }
            }
            safeThis->setAiStatus(res.errorMessage, LarusColors::danger);
            if (safeThis->aiPage) safeThis->aiPage->appendLog("ERROR: " + res.errorMessage);
        });
}

void LarusAudioProcessorEditor::handleAiArpGenerate(const juce::String& prompt)
{
    if (aiRequestInFlight)
    {
        setAiStatus("AI request already in progress - please wait...", LarusColors::amber);
        return;
    }
    auto& client = audioProcessor.getGeminiClient();
    if (client.getApiKey().isEmpty()) { setAiStatus("Please enter your Gemini API key first.", LarusColors::amber); return; }
    setAiBusy(true);
    setAiStatus("Generating AI 16-step arpeggio...", LarusColors::cyan);

    juce::Component::SafePointer<LarusAudioProcessorEditor> safeThis(this);
    client.generateArpPatternAsync(
        prompt,
        [safeThis](const juce::String& st) { if (safeThis) safeThis->setAiStatus(st, LarusColors::cyan); },
        [safeThis](const GeminiGenerateResult& res)
        {
            if (!safeThis) return;
            safeThis->setAiBusy(false);
            if (res.success)
            {
                juce::String patName;
                if (safeThis->audioProcessor.applyAIArpJson(res.parsedJson, patName))
                {
                    safeThis->setAiStatus("AI Arp Loaded: " + patName + " [" + res.usedModel + "]", LarusColors::lime);
                    if (safeThis->arpPage) safeThis->arpPage->repaint();
                    return;
                }
            }
            safeThis->setAiStatus(res.errorMessage.isNotEmpty() ? res.errorMessage : "Failed to generate AI arpeggio.", LarusColors::danger);
        });
}

void LarusAudioProcessorEditor::timerCallback()
{
    // Safely persist any lock-free audio-thread MIDI Learn capture on the message thread
    audioProcessor.commitPendingMidiLearn();

    if (!isShowing())
    {
        if (currentTimerHz != 4) { currentTimerHz = 4; startTimerHz(4); }
        return;
    }

    const float peak = audioProcessor.getEngine().getMasterPeakLevel();
    const int voices = audioProcessor.getEngine().getActiveVoiceCount();
    const bool isActive = (voices > 0 || peak >= 0.0005f || recBtn.getToggleState());
    const int desiredHz = isActive ? 18 : 8;
    if (currentTimerHz != desiredHz)
    {
        currentTimerHz = desiredHz;
        startTimerHz(desiredHz);
    }

    // Keep ARP / SEQ tab indicator in sync with live arp_on parameter!
    if (auto* arpV = audioProcessor.getAPVTS().getRawParameterValue(ParamID::arpOn))
    {
        const juce::String wanted = (arpV->load(std::memory_order_relaxed) >= 0.5f) ? "ARP / SEQ [ON]" : "ARP / SEQ";
        if (tabButtons[1].getButtonText() != wanted)
            tabButtons[1].setButtonText(wanted);
    }

    // Auto-finish REC if 8-second capture buffer filled up
    if (recBtn.getToggleState() && !audioProcessor.getEngine().isRecording())
    {
        recBtn.setToggleState(false, juce::dontSendNotification);
        recBtn.setButtonText("REC");
        auto wav = audioProcessor.getEngine().stopRecordingAndExportWav();
        if (wav.existsAsFile())
        {
            wavDragPill.setFile(wav);
            setAiStatus("8s capture complete! Drag 'DRAG WAV' onto Ableton or click to load into Granular.", LarusColors::lime);
        }
    }

    std::array<float, LarusSynthEngine::kScopeSize> scopeL {}, scopeR {};
    if (voices > 0 || peak >= 0.0008f)
        audioProcessor.getEngine().copyScopeStereo(scopeL, scopeR);
    scopeDisplay.updateStereoData(scopeL, scopeR, peak, voices);
    hwWheels.syncFromEngine();
    syncActiveSynthView();

    if (synthPage && synthPage->isVisible())
        synthPage->refreshVisualizers();
    else if (classicDeck && classicDeck->isVisible())
        classicDeck->refreshLiveTelemetry();
    else if (arpPage && arpPage->isVisible())
        arpPage->refreshPlayhead();
}

void LarusAudioProcessorEditor::rebuildBackgroundCache()
{
    int w = getWidth();
    int h = getHeight();
    if (w <= 0 || h <= 0) return;

    bgCache = juce::Image(juce::Image::RGB, w, h, true, juce::SoftwareImageType());
    juce::Graphics g(bgCache);

    const float padTop  = static_cast<float>(LarusColors::kDeskPadTop);
    const float insetL  = static_cast<float>(LarusColors::kChassisInsetL);
    const float insetR  = static_cast<float>(LarusColors::kChassisInsetR);
    const float deckW   = static_cast<float>(w) - insetL - insetR;
    const int curModel  = audioProcessor.getActiveSynthModel();

    // 1. Photorealistic studio chassis background (Quixel-Megascans bead-blasted satin obsidian steel for Larus Default & full-bleed decks!)
    if constexpr (LarusColors::kCheekWidth == 0 && LarusColors::kDeskPadX == 0)
    {
        ArturiaHardwareSprites::renderPbrMetal(bgCache, { 0, 0, w, h },
                                               LarusColors::deckTop, LarusColors::deckBot, false, 0.022f, 307u);
    }
    else
    {
        SynthwaveLookAndFeel::drawThemeBackground(g, juce::Rectangle<float>(0.0f, 0.0f, static_cast<float>(w), static_cast<float>(h)));
    }

    // Subtle studio overhead desk lighting vignette via FigBug/Gin (runs once on resize/theme change -> 0% steady CPU!)
    gin::applyVignette(bgCache, 0.16f, 0.78f, 0.42f);

    // Photorealistic Gaussian-like chassis ambient shadow via gin::applyStackBlur (only when outer desk margin exists)
    if constexpr (LarusColors::kDeskPadX > 0 || LarusColors::kCheekWidth > 0)
    {
        juce::Image shadowLayer(juce::Image::ARGB, w, h, true, juce::SoftwareImageType());
        {
            juce::Graphics sg(shadowLayer);
            sg.setColour(juce::Colours::black.withAlpha(0.32f));
            sg.drawRoundedRectangle(juce::Rectangle<float>(insetL - 2.0f, padTop, deckW + 4.0f,
                                                           static_cast<float>(h) - padTop - static_cast<float>(LarusColors::kDeskPadBot) - 6.0f),
                                    8.0f, 8.0f);
        }
        gin::applyStackBlur(shadowLayer, 14);
        g.drawImageAt(shadowLayer, 0, 4);
    }

    // 2. Unified Machined Studio Master Bridge (48px Header + 58px Flush AI OLED Console + 29px Bank Rail = 143px)
    auto bridgeArea = juce::Rectangle<float>(insetL, padTop + 1.0f, deckW, 143.0f);
    ArturiaHardwareSprites::renderPbrMetal(bgCache, bridgeArea.toNearestInt(),
                                           LarusColors::headerTop, LarusColors::headerBot, true, 0.022f, 409u);

    // Subtle overhead CNC specular catchlight across the upper studio bridge
    juce::ColourGradient bridgeSheen(juce::Colours::white.withAlpha(0.055f), bridgeArea.getTopLeft(),
                                     juce::Colours::transparentBlack, juce::Point<float>(bridgeArea.getX(), bridgeArea.getY() + 22.0f), false);
    g.setGradientFill(bridgeSheen);
    g.fillRect(bridgeArea.withHeight(22.0f));

    // Countersunk corner micro-screws bolting the Studio Master Bridge into the hardware chassis!
    SynthwaveLookAndFeel::drawHardwareScrew(g, insetL + 5.5f, padTop + 7.5f, 2.2f);
    SynthwaveLookAndFeel::drawHardwareScrew(g, insetL + deckW - 5.5f, padTop + 7.5f, 2.2f);
    SynthwaveLookAndFeel::drawHardwareScrew(g, insetL + 5.5f, bridgeArea.getBottom() - 6.0f, 2.2f);
    SynthwaveLookAndFeel::drawHardwareScrew(g, insetL + deckW - 5.5f, bridgeArea.getBottom() - 6.0f, 2.2f);

    // Top beveled edge catchlight + subtle divider below top 48px master strip
    g.setColour(juce::Colours::white.withAlpha(0.18f));
    g.drawHorizontalLine(static_cast<int>(bridgeArea.getY()), bridgeArea.getX(), bridgeArea.getRight());
    g.setColour(juce::Colours::black.withAlpha(0.55f));
    g.drawHorizontalLine(static_cast<int>(padTop) + 50, bridgeArea.getX() + 6.0f, bridgeArea.getRight() - 6.0f);
    g.setColour(juce::Colours::white.withAlpha(0.07f));
    g.drawHorizontalLine(static_cast<int>(padTop) + 51, bridgeArea.getX() + 6.0f, bridgeArea.getRight() - 6.0f);

    // Physical 3D Machined Divider Seam separating the Universal Studio Bridge from the Vintage Synth Faceplate!
    float seamY = bridgeArea.getBottom();
    g.setColour(juce::Colours::black.withAlpha(0.88f));
    g.fillRect(insetL, seamY - 1.0f, deckW, 3.0f);
    g.setColour(LarusColors::cyan.withAlpha(0.55f));
    g.fillRect(insetL, seamY + 2.0f, deckW, 1.2f);
    g.setColour(juce::Colours::white.withAlpha(0.14f));
    g.drawHorizontalLine(static_cast<int>(seamY) + 3, insetL, insetL + deckW);

    // 3. Engraved Hardware Brand Medallion + Active-Synth Power Jewel
    float badgeX = insetL + 10.0f;
    float badgeY = padTop + 9.0f;
    auto emblem = juce::Rectangle<float>(badgeX, badgeY, 32.0f, 32.0f);
    g.setColour(juce::Colours::black.withAlpha(0.68f));
    g.fillRoundedRectangle(emblem.translated(1.0f, 2.0f), 5.0f);

    if (curModel == 0 && LarusColors::currentTheme == LarusThemeId::Synthwave84)
    {
        float cx = emblem.getCentreX(), cy = emblem.getCentreY(), r = 15.0f;
        juce::ColourGradient sunGrad(juce::Colour(0xFFFFD147), cx, cy - r, LarusColors::magenta, cx, cy + r, false);
        g.setGradientFill(sunGrad);
        g.fillEllipse(cx - r, cy - r, r * 2.0f, r * 2.0f);
        g.setColour(LarusColors::headerBot);
        for (int s = 0; s < 4; ++s)
        {
            float sy = cy + 1.5f + static_cast<float>(s) * 3.5f;
            g.fillRect(cx - r - 1.0f, sy, r * 2.0f + 2.0f, 1.3f + static_cast<float>(s) * 0.3f);
        }
    }
    else if (curModel == 0 && LarusColors::isMatrixStyle)
    {
        g.setColour(LarusColors::bgInset);
        g.fillRoundedRectangle(emblem, 3.0f);
        g.setColour(LarusColors::cyan);
        g.drawRoundedRectangle(emblem, 3.0f, 1.2f);
        g.setFont(juce::FontOptions(13.0f, juce::Font::bold));
        g.drawText(">_", emblem, juce::Justification::centred);
    }
    else
    {
        // Machined satin metallic hardware badge with active-instrument 3D glowing jewel LED!
        juce::ColourGradient brG(LarusColors::bgCard.brighter(0.22f), emblem.getTopLeft(),
                                 LarusColors::bgInset, emblem.getBottomRight(), false);
        g.setGradientFill(brG);
        g.fillRoundedRectangle(emblem, 5.0f);
        g.setColour(LarusColors::chassisRim);
        g.drawRoundedRectangle(emblem, 5.0f, 1.15f);
        g.setColour(LarusColors::cyan.withAlpha(0.38f));
        g.fillEllipse(emblem.getCentreX() - 9.0f, emblem.getCentreY() - 9.0f, 18.0f, 18.0f);
        g.setColour(LarusColors::cyan);
        g.fillEllipse(emblem.getCentreX() - 4.2f, emblem.getCentreY() - 4.2f, 8.4f, 8.4f);
        g.setColour(juce::Colours::white.withAlpha(0.85f));
        g.fillEllipse(emblem.getCentreX() - 2.0f, emblem.getCentreY() - 2.8f, 2.4f, 2.2f);
    }

    int titleX = static_cast<int>(badgeX) + 38;
    int titleY = static_cast<int>(padTop) + 6;
    const float hdrLum = 0.5f * (LarusColors::headerTop.getPerceivedBrightness() + LarusColors::headerBot.getPerceivedBrightness());
    const juce::Colour titleCol = (hdrLum > 0.52f) ? juce::Colour(0xFF14181E) : LarusColors::textMain;
    g.setFont(juce::FontOptions(21.0f, juce::Font::bold));
    g.setColour((hdrLum > 0.52f ? juce::Colours::white : juce::Colours::black).withAlpha(0.65f));
    g.drawText("LARUS", titleX + 1, titleY + 1, 108, 24, juce::Justification::centredLeft);
    g.setColour(titleCol);
    g.drawText("LARUS", titleX, titleY, 108, 24, juce::Justification::centredLeft);

    // Ensure badgeCode stays crisp even on red-on-red (Nordic Lead) or light headers!
    juce::Colour badgeCol = LarusColors::cyan;
    const int redDist = std::abs(static_cast<int>(badgeCol.getRed()) - static_cast<int>(LarusColors::headerTop.getRed()))
                      + std::abs(static_cast<int>(badgeCol.getGreen()) - static_cast<int>(LarusColors::headerTop.getGreen()))
                      + std::abs(static_cast<int>(badgeCol.getBlue()) - static_cast<int>(LarusColors::headerTop.getBlue()));
    if (redDist < 120)
        badgeCol = (hdrLum > 0.52f) ? juce::Colour(0xFF1A2028) : juce::Colour(0xFFFFE6B8);
    g.setFont(juce::FontOptions(8.2f, juce::Font::bold));
    g.setColour(badgeCol);
    const juce::String defaultBadge = "STUDIO LAB  " + juce::String(static_cast<int>(Model_Count) - 1) + "-SYNTH";
    g.drawText(curModel == 0 ? defaultBadge : getSynthModelProfile(curModel).badgeCode,
               titleX + 1, titleY + 25, 114, 13, juce::Justification::centredLeft);

    // 4. Flush Recessed Smoked-Glass AI Command Console (melatonin_blur SIMD InnerShadow -> true recessed glass depth!)
    auto aiBarRect = aiBarBounds.isEmpty()
        ? juce::Rectangle<float>(insetL + 8.0f, padTop + 53.0f, deckW - 16.0f, 58.0f)
        : aiBarBounds;
    juce::Path aiBarPath;
    aiBarPath.addRoundedRectangle(aiBarRect, 4.0f);
    g.setColour(LarusColors::bgInset.darker(0.18f));
    g.fillPath(aiBarPath);
    melatonin::InnerShadow oledInset(juce::Colours::black.withAlpha(0.72f), 5, { 0, 2 }, 0);
    oledInset.render(g, aiBarPath);
    g.setColour(juce::Colours::black.withAlpha(0.75f));
    g.drawHorizontalLine(static_cast<int>(aiBarRect.getY()) + 1, aiBarRect.getX() + 3.0f, aiBarRect.getRight() - 3.0f);
    g.setColour(LarusColors::borderDim.withAlpha(0.80f));
    g.drawRoundedRectangle(aiBarRect, 4.0f, 0.95f);

    // 5. Recessed Hardware Keybed & Pitch/Mod Wheel Bay Frame (with deep metal overhang shadow)
    auto kbBay = hwWheels.getBounds().getUnion(midiKeyboard.getBounds()).toFloat().expanded(3.0f, 3.0f);
    if (!kbBay.isEmpty())
    {
        g.setColour(juce::Colours::black.withAlpha(0.92f));
        g.fillRoundedRectangle(kbBay, 4.0f);
        g.setColour(LarusColors::chassisRim.withAlpha(0.75f));
        g.drawRoundedRectangle(kbBay, 4.0f, 1.1f);
    }
}

void LarusAudioProcessorEditor::paint(juce::Graphics& g)
{
    if (bgCache.getWidth() != getWidth() || bgCache.getHeight() != getHeight())
        rebuildBackgroundCache();
    if (bgCache.isValid())
        g.drawImageAt(bgCache, 0, 0);
}

void LarusAudioProcessorEditor::paintOverChildren(juce::Graphics& g)
{
    if (!globalAudioDragHover) return;
    auto b = aiBarBounds.isEmpty() ? juce::Rectangle<float>(38.0f, 74.0f, static_cast<float>(getWidth()) - 76.0f, 52.0f) : aiBarBounds;
    g.setColour(LarusColors::bgDeep.withAlpha(0.88f));
    g.fillRoundedRectangle(b, 6.0f);
    g.setColour(LarusColors::lime);
    g.drawRoundedRectangle(b, 6.0f, 2.2f);
    g.setFont(juce::FontOptions(14.0f, juce::Font::bold));
    g.drawText("DROP AUDIO CLIP FROM ABLETON / DAW HERE  ->  GEMINI AI AUDIO-TO-SYNTH", b, juce::Justification::centred);
}

void LarusAudioProcessorEditor::focusLost(FocusChangeType)
{
    midiKeyboard.releaseAllStuckUiKeys();
}

bool LarusAudioProcessorEditor::keyPressed(const juce::KeyPress& key)
{
    if (key == juce::KeyPress::escapeKey)
    {
        if (wtEditorModal && wtEditorModal->isVisible())
        {
            wtEditorModal->setVisible(false);
            return true;
        }
        if (presetBrowser && presetBrowser->isVisible())
        {
            presetBrowser->closeBrowser();
            return true;
        }
        midiKeyboard.releaseAllStuckUiKeys();
        audioProcessor.panicAllNotesOff();
        return true;
    }
    return false;
}

void LarusAudioProcessorEditor::resized()
{
    auto bounds = getLocalBounds();
    // Edge-to-edge layout when outer desk/side-cheek frame is disabled (each synth owns its own 3D hardware cabinet!)
    if constexpr (LarusColors::kDeskPadTop > 0) bounds.removeFromTop(LarusColors::kDeskPadTop + 1);
    if constexpr (LarusColors::kDeskPadBot > 0) bounds.removeFromBottom(LarusColors::kDeskPadBot + 9);
    if constexpr (LarusColors::kChassisInsetL > 0) bounds.removeFromLeft(LarusColors::kChassisInsetL);
    if constexpr (LarusColors::kChassisInsetR > 0) bounds.removeFromRight(LarusColors::kChassisInsetR);

    // 1. Sleek Machined Top Master Toolbar (48px)
    auto hdr = bounds.removeFromTop(48).reduced(8, 3);
    hdr.removeFromLeft(130);

    // Analog Lab Instrument Selector right next to LARUS brand badge!
    synthModelBox.setBounds(hdr.removeFromLeft(128).reduced(0, 7));
    hdr.removeFromLeft(5);

    auto masterSlot = hdr.removeFromRight(42);
    auto glideSlot  = hdr.removeFromRight(42);
    if (masterKnob) masterKnob->setBounds(masterSlot);
    if (glideKnob)  glideKnob->setBounds(glideSlot);
    hdr.removeFromRight(5);
    polyModeBox.setBounds(hdr.removeFromRight(80).reduced(0, 8));
    hdr.removeFromRight(5);
    mpeBtn.setBounds(hdr.removeFromRight(52).reduced(0, 8));
    hdr.removeFromRight(5);

    scopeDisplay.setBounds(hdr.removeFromRight(104).reduced(0, 2));
    hdr.removeFromRight(5);

    // Undo / Redo / A-B + Built-in REC / DRAG WAV (zero truncation!)
    auto utilArea = hdr.removeFromRight(254).reduced(0, 8);
    wavDragPill.setBounds(utilArea.removeFromRight(55));
    utilArea.removeFromRight(3);
    recBtn.setBounds(utilArea.removeFromRight(40));
    utilArea.removeFromRight(4);
    abBtn.setBounds(utilArea.removeFromRight(50));
    utilArea.removeFromRight(3);
    redoBtn.setBounds(utilArea.removeFromRight(48));
    utilArea.removeFromRight(3);
    undoBtn.setBounds(utilArea);
    hdr.removeFromRight(4);

    auto presetArea = hdr.reduced(0, 6);
    prevPresetBtn.setBounds(presetArea.removeFromLeft(22));
    presetArea.removeFromLeft(2);
    nextPresetBtn.setBounds(presetArea.removeFromRight(22));
    presetArea.removeFromRight(2);
    presetDisplayBtn.setBounds(presetArea);

    // 2. Flush Recessed Smoked-Glass Gemini AI Console + 6 Micro Polish Chips (58px)
    bounds.removeFromTop(4);
    auto aiBarOuter = bounds.removeFromTop(58);
    aiBarBounds = aiBarOuter.reduced(8, 0).toFloat();
    auto aiBar = aiBarOuter.reduced(12, 4);
    auto aiTop = aiBar.removeFromTop(27);
    aiBar.removeFromTop(3);
    auto aiBot = aiBar;

    apiKeyBtn.setBounds(aiTop.removeFromRight(80));
    aiTop.removeFromRight(5);
    modelBox.setBounds(aiTop.removeFromRight(256));
    aiTop.removeFromRight(5);
    quickEvolveBtn.setBounds(aiTop.removeFromRight(84));
    aiTop.removeFromRight(5);
    quickGenBtn.setBounds(aiTop.removeFromRight(100));
    aiTop.removeFromRight(6);
    quickPromptEdit.setBounds(aiTop);

    auto chipRow = aiBot.removeFromRight(438);
    int cw = chipRow.getWidth() / 6;
    for (int i = 0; i < 6; ++i)
        polishChipBtns[static_cast<size_t>(i)].setBounds(chipRow.removeFromLeft(cw).reduced(2, 0));
    aiBot.removeFromRight(6);
    aiStatusLabel.setBounds(aiBot);

    // 3. Flush Hardware Console Bank Selector Rail (29px)
    bounds.removeFromTop(3);
    auto tabBar = bounds.removeFromTop(29).reduced(8, 0);
    int tabW = tabBar.getWidth() / 5;
    for (int i = 0; i < 5; ++i)
        tabButtons[static_cast<size_t>(i)].setBounds(tabBar.removeFromLeft(tabW).reduced(2, 0));

    // 5px physical 3D machined chassis divider seam below studio bridge!
    bounds.removeFromTop(5);

    // 4. Bottom Arturia-Style 3D Hardware Keybed + Left Pitch/Mod Wheel Bay!
    auto kbArea = bounds.removeFromBottom(86).reduced(8, 4);
    hwWheels.setBounds(kbArea.removeFromLeft(74));
    kbArea.removeFromLeft(4);
    midiKeyboard.setBounds(kbArea);

    // 5. Active Hardware Module Page (maximum vertical space for authentic vintage faceplates!)
    lastPageArea = bounds.reduced(3, 2);
    if (synthPage)   synthPage->setBounds(lastPageArea);
    if (classicDeck) classicDeck->setBounds(lastPageArea);
    if (arpPage)     arpPage->setBounds(lastPageArea);
    if (fxPage)    fxPage->setBounds(lastPageArea);
    if (modPage)   modPage->setBounds(lastPageArea);
    if (aiPage)    aiPage->setBounds(lastPageArea);
    if (wtEditorModal) wtEditorModal->setBounds(getLocalBounds());
    if (presetBrowser) presetBrowser->setBounds(getLocalBounds());

    bgCache = {};
}

} // namespace larus
