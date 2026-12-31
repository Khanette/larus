#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include "SynthwaveLookAndFeel.h"
#include "../AI/GeminiClient.h"
#include "../Presets/PresetManager.h"
#include <functional>

namespace larus
{

// Interactive Synthwave XY Patch Morph Pad (X: Patch A <-> Patch B, Y: Dark <-> Bright/Space)
class XYMorphPad : public juce::Component
{
public:
    void setOnMorphChanged(std::function<void(float x, float y)> cb) { onChange = std::move(cb); }

    void mouseDown(const juce::MouseEvent& e) override { updateFromMouse(e.position); }
    void mouseDrag(const juce::MouseEvent& e) override { updateFromMouse(e.position); }

    void paint(juce::Graphics& g) override
    {
        auto b = getLocalBounds().toFloat().reduced(1.0f);

        // Recessed PolyBrute Morphee / Prophet-VS Physical Capacitive Glass Vector Touchpad!
        g.setColour(juce::Colour(0xFF040507));
        g.fillRoundedRectangle(b, 4.0f);

        auto pad = b.reduced(2.5f);
        juce::ColourGradient bg(juce::Colour(0xFF0B0E14), pad.getTopLeft(),
                                juce::Colour(0xFF141923), pad.getBottomRight(), false);
        g.setGradientFill(bg);
        g.fillRoundedRectangle(pad, 3.0f);

        // Etched precision capacitive grid + coordinate ticks
        g.setColour(LarusColors::cyan.withAlpha(0.08f));
        for (int i = 1; i < 4; ++i)
        {
            float gx = pad.getX() + pad.getWidth() * (static_cast<float>(i) / 4.0f);
            float gy = pad.getY() + pad.getHeight() * (static_cast<float>(i) / 4.0f);
            g.drawVerticalLine(static_cast<int>(gx), pad.getY() + 3.0f, pad.getBottom() - 3.0f);
            g.drawHorizontalLine(static_cast<int>(gy), pad.getX() + 3.0f, pad.getRight() - 3.0f);
        }
        g.setColour(LarusColors::cyan.withAlpha(0.24f));
        g.drawHorizontalLine(static_cast<int>(pad.getCentreY()), pad.getX() + 4.0f, pad.getRight() - 4.0f);
        g.drawVerticalLine(static_cast<int>(pad.getCentreX()), pad.getY() + 4.0f, pad.getBottom() - 4.0f);

        // Subtle glass sheen across upper quarter
        juce::ColourGradient glare(juce::Colours::white.withAlpha(0.055f), pad.getTopLeft(),
                                   juce::Colours::transparentBlack, juce::Point<float>(pad.getX(), pad.getY() + pad.getHeight() * 0.35f), false);
        g.setGradientFill(glare);
        g.fillRoundedRectangle(pad.withHeight(pad.getHeight() * 0.35f), 2.5f);

        // Silkscreen engraved axis legends (clear of puck at x=0 and x=1!)
        g.setFont(juce::FontOptions(8.5f, juce::Font::bold));
        g.setColour(LarusColors::cyan.withAlpha(0.88f));
        g.drawText("SLOT A", pad.reduced(7.0f, 4.0f), juce::Justification::topLeft);
        g.setColour(LarusColors::magenta.withAlpha(0.88f));
        g.drawText("SLOT B", pad.reduced(7.0f, 4.0f), juce::Justification::topRight);
        g.setColour(LarusColors::textMain.withAlpha(0.75f));
        g.drawText("BRIGHT + SPACE", pad.reduced(4.0f, 4.0f), juce::Justification::centredTop);
        g.setColour(LarusColors::textDim.withAlpha(0.75f));
        g.drawText("DARK / WARM", pad.reduced(4.0f, 4.0f), juce::Justification::centredBottom);

        float px = pad.getX() + 12.0f + posX * (pad.getWidth() - 24.0f);
        float py = pad.getBottom() - 12.0f - posY * (pad.getHeight() - 24.0f);

        // Vector tracking crosshairs
        auto col = LarusColors::cyan.interpolatedWith(LarusColors::magenta, posX);
        g.setColour(col.withAlpha(0.28f));
        g.drawLine(pad.getX() + 3.0f, py, pad.getRight() - 3.0f, py, 0.9f);
        g.drawLine(px, pad.getY() + 3.0f, px, pad.getBottom() - 3.0f, 0.9f);

        // Photorealistic 3D Machined Metal + Glowing Core Joystick Puck with cast shadow!
        g.setColour(juce::Colours::black.withAlpha(0.65f));
        g.fillEllipse(px - 10.0f + 2.0f, py - 10.0f + 3.0f, 20.0f, 20.0f);
        g.setColour(col.withAlpha(0.32f));
        g.fillEllipse(px - 15.0f, py - 15.0f, 30.0f, 30.0f);
        juce::ColourGradient puckG(juce::Colour(0xFFE6ECF5), px - 7.0f, py - 7.0f,
                                   juce::Colour(0xFF4F5663), px + 7.0f, py + 7.0f, false);
        g.setGradientFill(puckG);
        g.fillEllipse(px - 9.0f, py - 9.0f, 18.0f, 18.0f);
        g.setColour(col.brighter(0.25f));
        g.fillEllipse(px - 4.8f, py - 4.8f, 9.6f, 9.6f);
        g.setColour(juce::Colours::white.withAlpha(0.88f));
        g.fillEllipse(px - 2.2f, py - 2.8f, 3.0f, 2.5f);

        // Outer machined metal bezel & bottom catchlight
        g.setColour(LarusColors::chassisRim.withAlpha(0.85f));
        g.drawRoundedRectangle(b, 4.0f, 1.2f);
        g.setColour(juce::Colours::white.withAlpha(0.18f));
        g.drawHorizontalLine(static_cast<int>(b.getBottom()), b.getX() + 3.0f, b.getRight() - 3.0f);
    }

private:
    void updateFromMouse(juce::Point<float> pt)
    {
        auto b = getLocalBounds().toFloat().reduced(8.0f);
        posX = juce::jlimit(0.0f, 1.0f, (pt.x - b.getX()) / std::max(1.0f, b.getWidth()));
        posY = juce::jlimit(0.0f, 1.0f, 1.0f - (pt.y - b.getY()) / std::max(1.0f, b.getHeight()));
        if (onChange) onChange(posX, posY);
        repaint();
    }

    float posX = 0.0f;
    float posY = 0.5f;
    std::function<void(float, float)> onChange;
};

class AIStudioPage : public juce::Component,
                     public juce::FileDragAndDropTarget
{
public:
    static bool isAudioFilePath(const juce::String& path)
    {
        auto low = path.toLowerCase();
        return low.endsWith(".wav") || low.endsWith(".wave") || low.endsWith(".aif") || low.endsWith(".aiff")
            || low.endsWith(".mp3") || low.endsWith(".flac") || low.endsWith(".ogg") || low.endsWith(".m4a");
    }
    struct Callbacks
    {
        std::function<void(const juce::String& apiKey)> onKeySubmitted;
        std::function<void(const juce::String& prompt, bool evolveMode)> onGenerate;
        std::function<void(const juce::String& prompt)> onGenerate4Variations;
        std::function<void(const juce::File& audioFile, const juce::String& hint)> onAudioToSynth;
        std::function<void(const juce::var& patchJson)> onSelectVariation;
        std::function<void()> onCaptureSlotA;
        std::function<void()> onCaptureSlotB;
        std::function<void(float x, float y)> onXYMorph;
        std::function<void(float amount)> onMutatePatch;
        std::function<void()> onHybridizeAB;
        std::function<void(int factoryIdx)> onLoadFactoryPreset;
        std::function<void(const juce::String& name, const juce::String& cat)> onSaveUserPreset;
        std::function<void(const juce::File& presetFile)> onLoadUserPreset;
    };

    AIStudioPage(GeminiClient& clientRef, Callbacks cbs)
        : client(clientRef), callbacks(std::move(cbs))
    {
        setOpaque(true);
        // --- LEFT COLUMN: API Key + Models + User Preset Library ---
        apiKeyEditor.setPasswordCharacter(0x2022);
        apiKeyEditor.setTextToShowWhenEmpty("Enter Gemini API Key (AIza...)", LarusColors::textDim);
        apiKeyEditor.setText(client.getApiKey(), false);
        apiKeyEditor.onReturnKey = [this]() { triggerFetch(); };
        addAndMakeVisible(apiKeyEditor);

        showKeyBtn.setButtonText("SHOW");
        showKeyBtn.setClickingTogglesState(true);
        showKeyBtn.onClick = [this]()
        {
            apiKeyEditor.setPasswordCharacter(showKeyBtn.getToggleState() ? 0 : 0x2022);
            showKeyBtn.setButtonText(showKeyBtn.getToggleState() ? "HIDE" : "SHOW");
        };
        addAndMakeVisible(showKeyBtn);

        connectBtn.setButtonText("CONNECT & FETCH MODELS");
        connectBtn.getProperties().set("larusActionRole", static_cast<int>(AccentRole::Secondary));
        connectBtn.onClick = [this]() { triggerFetch(); };
        addAndMakeVisible(connectBtn);

        modelListBox.setMultiLine(true);
        modelListBox.setReadOnly(true);
        modelListBox.setScrollbarsShown(true);
        modelListBox.setFont(juce::FontOptions(11.5f));
        modelListBox.setText("Enter your API key to auto-select the latest Flash-Lite model.\nAutomatically falls back to the next ranked model under heavy load.");
        addAndMakeVisible(modelListBox);

        // User Preset Library (.laruspreset)
        presetNameEdit.setTextToShowWhenEmpty("Patch name (e.g. Neon Pad)...", LarusColors::textDim);
        addAndMakeVisible(presetNameEdit);

        savePresetBtn.setButtonText("SAVE");
        savePresetBtn.getProperties().set("larusActionRole", static_cast<int>(AccentRole::Highlight));
        savePresetBtn.onClick = [this]()
        {
            juce::String nm = presetNameEdit.getText().trim();
            if (nm.isEmpty()) nm = "My Larus Patch";
            if (callbacks.onSaveUserPreset) callbacks.onSaveUserPreset(nm, "User");
            presetNameEdit.clear();
            refreshUserPresetList();
        };
        addAndMakeVisible(savePresetBtn);

        presetSearchEdit.setTextToShowWhenEmpty("Search presets...", LarusColors::textDim);
        presetSearchEdit.onTextChange = [this]() { refreshUserPresetList(); };
        addAndMakeVisible(presetSearchEdit);

        favFilterBtn.setButtonText("FAV");
        favFilterBtn.setClickingTogglesState(true);
        favFilterBtn.onClick = [this]() { refreshUserPresetList(); };
        addAndMakeVisible(favFilterBtn);

        userPresetBox.setTextWhenNothingSelected("Saved User Presets...");
        userPresetBox.onChange = [this]()
        {
            int idx = userPresetBox.getSelectedItemIndex();
            if (idx >= 0 && idx < static_cast<int>(filteredPresets.size()))
            {
                if (callbacks.onLoadUserPreset)
                    callbacks.onLoadUserPreset(filteredPresets[static_cast<size_t>(idx)].file);
            }
        };
        addAndMakeVisible(userPresetBox);

        toggleFavBtn.setButtonText("FAV +/-");
        toggleFavBtn.onClick = [this]()
        {
            int idx = userPresetBox.getSelectedItemIndex();
            if (idx >= 0 && idx < static_cast<int>(filteredPresets.size()))
            {
                PresetManager::toggleFavorite(filteredPresets[static_cast<size_t>(idx)].file);
                refreshUserPresetList();
            }
        };
        addAndMakeVisible(toggleFavBtn);

        // Categorized Factory Preset Browser (200+ Studio Presets!)
        categoryBox.addItem("All Categories", 1);
        {
            juce::StringArray cats;
            for (const auto& fp : FactoryPresets::getAll())
                if (fp.category != "Vektor 7" && !cats.contains(fp.category)) cats.add(fp.category);
            cats.sort(true);
            for (int i = 0; i < cats.size(); ++i)
                categoryBox.addItem(cats[i], i + 2);
        }
        categoryBox.setSelectedId(1, juce::dontSendNotification);
        categoryBox.onChange = [this]() { refreshFactoryCategoryList(); };
        addAndMakeVisible(categoryBox);

        factoryBrowserBox.setTextWhenNothingSelected("Browse "
            + juce::String(static_cast<int>(FactoryPresets::getAll().size()))
            + " Iconic Presets (" + juce::String(static_cast<int>(Model_Count) - 1) + " Synths)...");
        factoryBrowserBox.onChange = [this]()
        {
            int idx = factoryBrowserBox.getSelectedItemIndex();
            if (idx >= 0 && idx < static_cast<int>(filteredFactoryIndices.size()) && callbacks.onLoadFactoryPreset)
                callbacks.onLoadFactoryPreset(filteredFactoryIndices[static_cast<size_t>(idx)]);
        };
        addAndMakeVisible(factoryBrowserBox);
        refreshFactoryCategoryList();

        // --- RIGHT COLUMN: Prompt + Audio-to-Synth + 4x Variations + XY Morph Pad + Log ---
        promptEditor.setMultiLine(true);
        promptEditor.setReturnKeyStartsNewLine(false);
        promptEditor.setFont(juce::FontOptions(13.0f));
        promptEditor.setTextToShowWhenEmpty("Describe any sound you imagine (English, Turkish, or any language)...", LarusColors::textDim);
        promptEditor.onReturnKey = [this]()
        {
            if (callbacks.onGenerate && promptEditor.getText().trim().isNotEmpty())
                callbacks.onGenerate(promptEditor.getText().trim(), false);
        };
        addAndMakeVisible(promptEditor);

        genNewBtn.setButtonText("DESIGN NEW");
        genNewBtn.getProperties().set("larusActionRole", static_cast<int>(AccentRole::Secondary));
        genNewBtn.onClick = [this]()
        {
            if (callbacks.onGenerate && promptEditor.getText().trim().isNotEmpty())
                callbacks.onGenerate(promptEditor.getText().trim(), false);
        };
        addAndMakeVisible(genNewBtn);

        evolveBtn.setButtonText("EVOLVE");
        evolveBtn.getProperties().set("larusActionRole", static_cast<int>(AccentRole::Tertiary));
        evolveBtn.onClick = [this]()
        {
            if (callbacks.onGenerate && promptEditor.getText().trim().isNotEmpty())
                callbacks.onGenerate(promptEditor.getText().trim(), true);
        };
        addAndMakeVisible(evolveBtn);

        var4Btn.setButtonText("4 VARIATIONS");
        var4Btn.getProperties().set("larusActionRole", static_cast<int>(AccentRole::Primary));
        var4Btn.onClick = [this]()
        {
            if (callbacks.onGenerate4Variations && promptEditor.getText().trim().isNotEmpty())
                callbacks.onGenerate4Variations(promptEditor.getText().trim());
        };
        addAndMakeVisible(var4Btn);

        audioToSynthBtn.setButtonText("AUDIO-TO-SYNTH");
        audioToSynthBtn.getProperties().set("larusActionRole", static_cast<int>(AccentRole::Warm));
        audioToSynthBtn.onClick = [this]() { openAudioToSynthChooser(); };
        addAndMakeVisible(audioToSynthBtn);

        // 4 Backlit Hardware Variation Memory Bank Switches!
        for (int i = 0; i < 4; ++i)
        {
            auto& b = varSlotBtns[static_cast<size_t>(i)];
            b.setButtonText("VAR " + juce::String(i + 1) + " (-)");
            b.getProperties().set("larusHardwareTab", true);
            b.setEnabled(false);
            b.onClick = [this, i]()
            {
                if (i < static_cast<int>(variationPatches.size()) && callbacks.onSelectVariation)
                {
                    callbacks.onSelectVariation(variationPatches[static_cast<size_t>(i)]);
                    for (int k = 0; k < 4; ++k)
                        varSlotBtns[static_cast<size_t>(k)].setToggleState(k == i, juce::dontSendNotification);
                }
            };
            addAndMakeVisible(b);
        }

        // XY Morph Pad + Capture Slot A/B + Smart Mutator & Genetic Hybridizer!
        capSlotABtn.setButtonText("SET SLOT A");
        capSlotABtn.onClick = [this]() { if (callbacks.onCaptureSlotA) callbacks.onCaptureSlotA(); appendLog("XY Morph Slot A captured."); };
        capSlotBBtn.setButtonText("SET SLOT B");
        capSlotBBtn.onClick = [this]() { if (callbacks.onCaptureSlotB) callbacks.onCaptureSlotB(); appendLog("XY Morph Slot B captured."); };
        mutateBtn.setButtonText("MUTATE");
        mutateBtn.getProperties().set("larusActionRole", static_cast<int>(AccentRole::Warm));
        mutateBtn.onClick = [this]() { if (callbacks.onMutatePatch) callbacks.onMutatePatch(0.42f); appendLog("Mutated current patch DNA!"); };
        hybridBtn.setButtonText("HYBRID A+B");
        hybridBtn.getProperties().set("larusActionRole", static_cast<int>(AccentRole::Primary));
        hybridBtn.onClick = [this]() { if (callbacks.onHybridizeAB) callbacks.onHybridizeAB(); appendLog("Hybridized Patch A + Patch B DNA!"); };
        addAndMakeVisible(capSlotABtn);
        addAndMakeVisible(capSlotBBtn);
        addAndMakeVisible(mutateBtn);
        addAndMakeVisible(hybridBtn);

        xyMorphPad.setOnMorphChanged([this](float x, float y)
        {
            if (callbacks.onXYMorph) callbacks.onXYMorph(x, y);
        });
        addAndMakeVisible(xyMorphPad);

        // Log
        logBox.setMultiLine(true);
        logBox.setReadOnly(true);
        logBox.setScrollbarsShown(true);
        logBox.setFont(juce::FontOptions(11.5f));
        logBox.setText("LARUS AI Studio ready: Text-to-Synth, Drag & Drop DAW Audio-to-Synth, 4x Variations & XY Morph Pad!");
        addAndMakeVisible(logBox);

        refreshUserPresetList();
    }

    // DAW / Explorer Drag & Drop target for Audio-to-Synth!
    bool isInterestedInFileDrag(const juce::StringArray& files) override
    {
        for (const auto& f : files)
            if (isAudioFilePath(f))
                return true;
        return false;
    }

    void fileDragEnter(const juce::StringArray&, int, int) override { audioDragHover = true; repaint(); }
    void fileDragExit(const juce::StringArray&) override { audioDragHover = false; repaint(); }

    void filesDropped(const juce::StringArray& files, int, int) override
    {
        audioDragHover = false;
        for (const auto& f : files)
        {
            if (isAudioFilePath(f))
            {
                juce::File audioFile(f);
                if (audioFile.existsAsFile())
                {
                    lastDroppedAudioName = audioFile.getFileName();
                    appendLog("[DROP AUDIO] Analyzing '" + lastDroppedAudioName + "' from DAW/Explorer...");
                    if (callbacks.onAudioToSynth)
                        callbacks.onAudioToSynth(audioFile, promptEditor.getText().trim());
                    break;
                }
            }
        }
        repaint();
    }

    void setLastDroppedAudioName(const juce::String& fileName)
    {
        lastDroppedAudioName = fileName;
        repaint();
    }

    void mouseUp(const juce::MouseEvent& e) override
    {
        if (dropZoneRect.contains(e.getPosition()))
            openAudioToSynthChooser();
    }

    void setVariations(const std::vector<juce::var>& vars)
    {
        variationPatches = vars;
        for (int i = 0; i < 4; ++i)
        {
            auto& b = varSlotBtns[static_cast<size_t>(i)];
            if (i < static_cast<int>(vars.size()) && vars[static_cast<size_t>(i)].isObject())
            {
                juce::String nm = vars[static_cast<size_t>(i)].getProperty("name", "Var " + juce::String(i + 1)).toString();
                b.setButtonText(juce::String(i + 1) + ": " + nm);
                b.setEnabled(true);
                b.setToggleState(i == 0, juce::dontSendNotification);
            }
            else
            {
                b.setButtonText("VAR " + juce::String(i + 1) + " (-)");
                b.setEnabled(false);
                b.setToggleState(false, juce::dontSendNotification);
            }
        }
    }

    void refreshUserPresetList()
    {
        auto all = PresetManager::scanUserPresets();
        juce::String q = presetSearchEdit.getText().trim().toLowerCase();
        bool favOnly = favFilterBtn.getToggleState();

        filteredPresets.clear();
        userPresetBox.clear(juce::dontSendNotification);
        int id = 1;
        for (const auto& e : all)
        {
            if (favOnly && !e.favorite) continue;
            if (q.isNotEmpty() && !e.name.toLowerCase().contains(q) && !e.tags.toLowerCase().contains(q) && !e.category.toLowerCase().contains(q))
                continue;
            filteredPresets.push_back(e);
            juce::String lbl = (e.favorite ? "* " : "") + e.category + " | " + e.name;
            userPresetBox.addItem(lbl, id++);
        }
    }

    void updateModelListView(const std::vector<GeminiModelInfo>& ranked, const juce::String& activeModelId)
    {
        juce::String text;
        if (ranked.empty())
            text = "Enter your API key and click 'CONNECT & FETCH MODELS'.";
        else
        {
            text << "Fallback Priority (" << static_cast<int>(ranked.size()) << " models):\n";
            for (size_t i = 0; i < ranked.size(); ++i)
            {
                const auto& m = ranked[i];
                juce::String tier = (m.tier == 0) ? "LITE" : (m.tier == 1 ? "FLASH" : "PRO");
                text << "#" << static_cast<int>(i + 1) << " " << m.id << " [" << tier << "]"
                     << (m.id == activeModelId ? " <- ACTIVE" : "") << "\n";
            }
        }
        modelListBox.setText(text, false);
    }

    void appendLog(const juce::String& line)
    {
        juce::String cur = logBox.getText();
        if (cur.length() > 3000) cur = cur.substring(cur.length() - 2000);
        logBox.setText(cur + "\n> " + line, false);
        logBox.moveCaretToEnd();
    }

    void setBusy(bool busy)
    {
        genNewBtn.setEnabled(!busy);
        evolveBtn.setEnabled(!busy);
        var4Btn.setEnabled(!busy);
        audioToSynthBtn.setEnabled(!busy);
        connectBtn.setEnabled(!busy);
    }

    void paint(juce::Graphics& g) override
    {
        auto full = getLocalBounds().toFloat();

        // Physical Brushed Anodized Hardware Expansion Module Backplate (bolted inside the studio synth chassis!)
        juce::ColourGradient deckG(LarusColors::deckTop.brighter(0.06f), full.getTopLeft(),
                                   LarusColors::deckBot.darker(0.08f), full.getBottomLeft(), false);
        g.setGradientFill(deckG);
        g.fillRect(full);

        // Overhead studio softbox sheen + fine brushed aluminum micro-grain
        juce::ColourGradient studioLight(juce::Colours::white.withAlpha(0.05f), full.getCentreX(), 0.0f,
                                         juce::Colours::transparentBlack, full.getCentreX(), full.getHeight() * 0.7f, true);
        g.setGradientFill(studioLight);
        g.fillRect(full);
        g.setColour(juce::Colours::white.withAlpha(0.02f));
        for (int y = 2; y < getHeight(); y += 2)
            g.drawHorizontalLine(y, 0.0f, full.getWidth());

        // Recessed ambient occlusion shadow along top & bottom seam
        juce::ColourGradient aoTop(juce::Colours::black.withAlpha(0.45f), 0.0f, 0.0f,
                                   juce::Colours::transparentBlack, 0.0f, 12.0f, false);
        g.setGradientFill(aoTop);
        g.fillRect(0.0f, 0.0f, full.getWidth(), 12.0f);

        // 4 Countersunk Corner Machine Screws holding the AI Hardware Expansion Plate!
        SynthwaveLookAndFeel::drawHardwareScrew(g, 9.0f, 9.0f, 3.2f);
        SynthwaveLookAndFeel::drawHardwareScrew(g, full.getRight() - 9.0f, 9.0f, 3.2f);
        SynthwaveLookAndFeel::drawHardwareScrew(g, 9.0f, full.getBottom() - 9.0f, 3.2f);
        SynthwaveLookAndFeel::drawHardwareScrew(g, full.getRight() - 9.0f, full.getBottom() - 9.0f, 3.2f);

        // Crisp Hardware Silkscreen Console Sections (matching our vintage synth faceplates!)
        auto drawHardwareBay = [&](juce::Rectangle<int> ri, const juce::String& title, juce::Colour accent)
        {
            auto r = ri.toFloat();
            g.setColour(juce::Colours::black.withAlpha(0.28f));
            g.fillRoundedRectangle(r, 3.0f);
            g.setColour(accent.withAlpha(0.62f));
            g.drawRoundedRectangle(r, 3.0f, 1.15f);

            auto hdr = r.removeFromTop(18.0f);
            g.setColour(accent.withAlpha(0.18f));
            g.fillRect(hdr.reduced(1.0f, 1.0f));
            g.setColour(accent.withAlpha(0.70f));
            g.drawHorizontalLine(static_cast<int>(hdr.getBottom()), r.getX() + 1.0f, r.getRight() - 1.0f);

            // Embedded miniature power jewel LED on section header!
            float lx = hdr.getX() + 10.0f, ly = hdr.getCentreY();
            g.setColour(juce::Colours::black.withAlpha(0.85f));
            g.fillEllipse(lx - 3.5f, ly - 3.5f, 7.0f, 7.0f);
            g.setColour(accent);
            g.fillEllipse(lx - 2.4f, ly - 2.4f, 4.8f, 4.8f);
            g.setColour(juce::Colours::white.withAlpha(0.8f));
            g.fillEllipse(lx - 1.2f, ly - 1.5f, 1.8f, 1.5f);

            g.setColour(LarusColors::textMain);
            g.setFont(juce::FontOptions(9.5f, juce::Font::bold));
            g.drawText(title, hdr.withTrimmedLeft(18.0f), juce::Justification::centredLeft);
        };

        drawHardwareBay(apiCard,    "GEMINI NEURAL LINK & MODEL ROUTER",            LarusColors::cyan);
        drawHardwareBay(presetCard, "PATCH MEMORY & BANK BROWSER (.laruspreset)",   LarusColors::lime);
        drawHardwareBay(aiCard,     "AI SYNTHESIS CONSOLE  |  AUDIO-TO-SYNTH",      LarusColors::magenta);
        drawHardwareBay(morphCard,  "VECTOR XY MORPH PAD & DNA HYBRIDIZER",         LarusColors::purple);

        // Hardware 1/4" TRS AUDIO-IN Sampling Bay (replaces web dashed drop box!)
        auto dz = dropZoneRect.toFloat();
        auto dzCol = audioDragHover ? LarusColors::lime : (lastDroppedAudioName.isNotEmpty() ? LarusColors::cyan : LarusColors::amber);
        g.setColour(juce::Colour(0xFF07090D));
        g.fillRoundedRectangle(dz, 3.0f);
        g.setColour(dzCol.withAlpha(audioDragHover ? 0.95f : 0.62f));
        g.drawRoundedRectangle(dz, 3.0f, audioDragHover ? 1.5f : 1.0f);
        g.setColour(juce::Colours::white.withAlpha(0.12f));
        g.drawHorizontalLine(static_cast<int>(dz.getBottom()), dz.getX() + 2.0f, dz.getRight() - 2.0f);

        // Machined chrome 6.35mm TRS Audio Input Jack nut on left side of bay!
        float jx = dz.getX() + 16.0f, jy = dz.getCentreY();
        juce::Path hex;
        for (int k = 0; k < 6; ++k)
        {
            float a = static_cast<float>(k) * (juce::MathConstants<float>::twoPi / 6.0f);
            float px = jx + std::cos(a) * 8.0f, py = jy + std::sin(a) * 8.0f;
            if (k == 0) hex.startNewSubPath(px, py); else hex.lineTo(px, py);
        }
        hex.closeSubPath();
        juce::ColourGradient nutG(juce::Colour(0xFFE2E7EE), jx - 8.0f, jy - 8.0f, juce::Colour(0xFF5D6570), jx + 8.0f, jy + 8.0f, false);
        g.setGradientFill(nutG);
        g.fillPath(hex);
        g.setColour(juce::Colour(0xFF050608));
        g.fillEllipse(jx - 3.8f, jy - 3.8f, 7.6f, 7.6f);

        // Active status dome LED next to jack
        g.setColour(dzCol.withAlpha(0.35f));
        g.fillEllipse(jx + 10.0f, jy - 5.5f, 11.0f, 11.0f);
        g.setColour(dzCol);
        g.fillEllipse(jx + 12.5f, jy - 3.0f, 6.0f, 6.0f);
        g.setColour(juce::Colours::white.withAlpha(0.85f));
        g.fillEllipse(jx + 13.8f, jy - 2.2f, 2.0f, 1.6f);

        g.setColour(audioDragHover ? LarusColors::lime : LarusColors::textMain);
        g.setFont(juce::FontOptions(10.2f, juce::Font::bold));
        juce::String dzText = audioDragHover
            ? "AUDIO IN: RELEASE TO SAMPLE INTO GEMINI AI AUDIO-TO-SYNTH"
            : (lastDroppedAudioName.isNotEmpty()
                ? ("AUDIO IN: " + lastDroppedAudioName + "  |  Drop clip from DAW or click to resample")
                : "AUDIO IN  |  Drag & Drop clip from Ableton/DAW (.wav .aiff .mp3 .flac .ogg) or click to sample");
        g.drawText(dzText, dz.withTrimmedLeft(44.0f).withTrimmedRight(8.0f), juce::Justification::centredLeft, true);
    }

    void paintOverChildren(juce::Graphics& g) override
    {
        if (!audioDragHover) return;
        auto b = aiCard.toFloat().reduced(2.0f);
        g.setColour(LarusColors::lime.withAlpha(0.14f));
        g.fillRoundedRectangle(b, 9.0f);
        g.setColour(LarusColors::lime);
        g.drawRoundedRectangle(b, 9.0f, 2.2f);
    }

    void resized() override
    {
        auto area = getLocalBounds().reduced(8);
        auto leftCol = area.removeFromLeft(static_cast<int>(area.getWidth() * 0.40f));
        area.removeFromLeft(6);
        auto rightCol = area;

        apiCard    = leftCol.removeFromTop(static_cast<int>(leftCol.getHeight() * 0.56f)).reduced(2);
        leftCol.removeFromTop(6);
        presetCard = leftCol.reduced(2);

        aiCard    = rightCol.removeFromTop(static_cast<int>(rightCol.getHeight() * 0.57f)).reduced(2);
        rightCol.removeFromTop(6);
        morphCard = rightCol.reduced(2);

        // API Card
        {
            auto r = apiCard.reduced(12);
            r.removeFromTop(22);
            auto kRow = r.removeFromTop(28);
            showKeyBtn.setBounds(kRow.removeFromRight(62));
            kRow.removeFromRight(4);
            apiKeyEditor.setBounds(kRow);
            r.removeFromTop(6);
            connectBtn.setBounds(r.removeFromTop(28));
            r.removeFromTop(6);
            modelListBox.setBounds(r);
        }

        // User & Factory Preset Library Card
        {
            auto r = presetCard.reduced(12, 8);
            r.removeFromTop(20);
            auto facRow = r.removeFromTop(26);
            categoryBox.setBounds(facRow.removeFromLeft(132));
            facRow.removeFromLeft(6);
            factoryBrowserBox.setBounds(facRow);
            r.removeFromTop(6);
            auto saveRow = r.removeFromTop(26);
            savePresetBtn.setBounds(saveRow.removeFromRight(68));
            saveRow.removeFromRight(6);
            presetNameEdit.setBounds(saveRow);
            r.removeFromTop(6);
            auto srchRow = r.removeFromTop(24);
            favFilterBtn.setBounds(srchRow.removeFromRight(52));
            srchRow.removeFromRight(6);
            presetSearchEdit.setBounds(srchRow);
            r.removeFromTop(6);
            auto loadRow = r.removeFromTop(26);
            toggleFavBtn.setBounds(loadRow.removeFromRight(66));
            loadRow.removeFromRight(6);
            userPresetBox.setBounds(loadRow);
        }

        // AI Sound Design + Audio-to-Synth + 4x Variations Card
        {
            auto r = aiCard.reduced(12);
            r.removeFromTop(20);
            promptEditor.setBounds(r.removeFromTop(48));
            r.removeFromTop(5);
            auto btnRow = r.removeFromTop(28);
            int bw = btnRow.getWidth() / 4;
            genNewBtn.setBounds(btnRow.removeFromLeft(bw).reduced(2, 0));
            evolveBtn.setBounds(btnRow.removeFromLeft(bw).reduced(2, 0));
            var4Btn.setBounds(btnRow.removeFromLeft(bw).reduced(2, 0));
            audioToSynthBtn.setBounds(btnRow.reduced(2, 0));
            r.removeFromTop(5);
            dropZoneRect = r.removeFromTop(28);
            r.removeFromTop(5);
            auto varRow = r.removeFromTop(24);
            int vw = varRow.getWidth() / 4;
            for (int i = 0; i < 4; ++i)
                varSlotBtns[static_cast<size_t>(i)].setBounds(varRow.removeFromLeft(vw).reduced(2, 0));
            r.removeFromTop(5);
            logBox.setBounds(r);
        }

        // XY Morph Pad & Genetic Mutator Card
        {
            auto r = morphCard.reduced(12);
            r.removeFromTop(22);
            auto side = r.removeFromLeft(112);
            capSlotABtn.setBounds(side.removeFromTop(28));
            side.removeFromTop(6);
            capSlotBBtn.setBounds(side.removeFromTop(28));
            side.removeFromTop(10);
            mutateBtn.setBounds(side.removeFromTop(28));
            side.removeFromTop(6);
            hybridBtn.setBounds(side.removeFromTop(28));
            r.removeFromLeft(10);
            xyMorphPad.setBounds(r);
        }
    }

private:
    void refreshFactoryCategoryList()
    {
        filteredFactoryIndices.clear();
        factoryBrowserBox.clear(juce::dontSendNotification);
        const auto& all = FactoryPresets::getAll();
        juce::String chosenCat = (categoryBox.getSelectedId() <= 1) ? juce::String() : categoryBox.getText();
        int itemId = 1;
        for (int i = 0; i < static_cast<int>(all.size()); ++i)
        {
            if (all[static_cast<size_t>(i)].category == "Vektor 7") continue; // DX7 DSP temporarily shelved!
            if (chosenCat.isNotEmpty() && all[static_cast<size_t>(i)].category != chosenCat)
                continue;
            filteredFactoryIndices.push_back(i);
            const auto& fp = all[static_cast<size_t>(i)];
            factoryBrowserBox.addItem(fp.category + " | [" + fp.soundType.toUpperCase() + "] " + fp.name, itemId++);
        }
    }

    void triggerFetch()
    {
        if (callbacks.onKeySubmitted)
            callbacks.onKeySubmitted(apiKeyEditor.getText().trim());
    }

    void openAudioToSynthChooser()
    {
        audioChooser = std::make_unique<juce::FileChooser>(
            "Select Reference Audio (.wav, .aiff, .mp3, .ogg, .flac, .m4a)",
            juce::File(), "*.wav;*.wave;*.aif;*.aiff;*.mp3;*.ogg;*.flac;*.m4a");
        juce::Component::SafePointer<AIStudioPage> safeThis(this);
        audioChooser->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                                  [safeThis](const juce::FileChooser& fc)
                                  {
                                      if (!safeThis) return;
                                      auto file = fc.getResult();
                                      if (file.existsAsFile() && safeThis->callbacks.onAudioToSynth)
                                      {
                                          safeThis->lastDroppedAudioName = file.getFileName();
                                          safeThis->repaint();
                                          safeThis->callbacks.onAudioToSynth(file, safeThis->promptEditor.getText().trim());
                                      }
                                  });
    }

    GeminiClient& client;
    Callbacks callbacks;

    juce::Rectangle<int> apiCard, presetCard, aiCard, morphCard, dropZoneRect;
    bool audioDragHover = false;
    juce::String lastDroppedAudioName;
    juce::TextEditor apiKeyEditor, modelListBox, promptEditor, logBox;
    juce::TextEditor presetNameEdit, presetSearchEdit;
    juce::TextButton showKeyBtn, connectBtn, genNewBtn, evolveBtn, var4Btn, audioToSynthBtn;
    juce::TextButton savePresetBtn, favFilterBtn, toggleFavBtn, capSlotABtn, capSlotBBtn, mutateBtn, hybridBtn;
    juce::ComboBox userPresetBox, categoryBox, factoryBrowserBox;
    std::array<juce::TextButton, 4> varSlotBtns;
    std::vector<juce::var> variationPatches;
    std::vector<UserPresetEntry> filteredPresets;
    std::vector<int> filteredFactoryIndices;
    XYMorphPad xyMorphPad;
    std::unique_ptr<juce::FileChooser> audioChooser;
};

} // namespace larus
