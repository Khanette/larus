#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "PluginProcessor.h"
#include "UI/SynthwaveLookAndFeel.h"
#include "UI/SynthwaveKeyboard.h"
#include "UI/Visualizers.h"
#include "UI/KnobBox.h"
#include "UI/MainSynthPage.h"
#include "UI/ClassicSynthDeck.h"
#include "UI/ArpChordPage.h"
#include "UI/FXRackPage.h"
#include "UI/ModMatrixPage.h"
#include "UI/AIStudioPage.h"
#include "UI/WavetableEditorModal.h"
#include "UI/AnalogPresetBrowserOverlay.h"

namespace larus
{

// Draggable WAV Pill: Drag straight out of Larus onto an Ableton Live audio track (or click to load into Granular!)
class WavDragPill : public juce::Component, public juce::SettableTooltipClient
{
public:
    WavDragPill()
    {
        setMouseCursor(juce::MouseCursor::DraggingHandCursor);
        setTooltip("Drag onto Ableton track to drop recorded WAV  |  Click to load into Granular Osc A");
    }

    void setFile(const juce::File& f) { wavFile = f; repaint(); }
    bool hasFile() const noexcept { return wavFile.existsAsFile(); }
    std::function<void(const juce::File&)> onLoadGranular;

    void paint(juce::Graphics& g) override
    {
        auto b = getLocalBounds().toFloat().reduced(1.0f);
        bool ready = wavFile.existsAsFile();
        auto col = ready ? LarusColors::lime : LarusColors::textDim;

        // Recessed hardware WAV sampler slot readout
        g.setColour(juce::Colour(0xFF040507));
        g.fillRoundedRectangle(b, 3.0f);
        auto inner = b.reduced(1.0f);
        g.setColour(ready ? col.withAlpha(isMouseOver() ? 0.28f : 0.16f) : juce::Colour(0xFF090B0F));
        g.fillRoundedRectangle(inner, 2.2f);
        g.setColour(ready ? col.withAlpha(0.85f) : LarusColors::chassisRim.withAlpha(0.55f));
        g.drawRoundedRectangle(b, 3.0f, 0.9f);
        g.setColour(ready ? LarusColors::textMain : LarusColors::textDim);
        g.setFont(juce::FontOptions(8.8f, juce::Font::bold));
        g.drawText(ready ? "DRAG WAV" : "NO WAV", inner, juce::Justification::centred);
    }

    void mouseDown(const juce::MouseEvent&) override
    {
        dragStarted = false;
    }

    void mouseDrag(const juce::MouseEvent& e) override
    {
        if (!dragStarted && wavFile.existsAsFile() && e.getDistanceFromDragStart() > 4)
        {
            dragStarted = true;
            juce::Component::SafePointer<WavDragPill> safeThis(this);
            juce::DragAndDropContainer::performExternalDragDropOfFiles(
                { wavFile.getFullPathName() }, false, this,
                [safeThis]()
                {
                    if (safeThis)
                        safeThis->dragStarted = false;
                });
        }
    }

    void mouseUp(const juce::MouseEvent& e) override
    {
        if (!dragStarted && wavFile.existsAsFile() && e.getDistanceFromDragStart() <= 4 && onLoadGranular)
            onLoadGranular(wavFile);
        dragStarted = false;
    }

private:
    juce::File wavFile;
    bool dragStarted = false;
};

class LarusAudioProcessorEditor : public juce::AudioProcessorEditor,
                                  public juce::DragAndDropContainer,
                                  public juce::FileDragAndDropTarget,
                                  public KnobContextMenuHost,
                                  private juce::Timer
{
public:
    explicit LarusAudioProcessorEditor(LarusAudioProcessor& processor);
    ~LarusAudioProcessorEditor() override;

    void selectTab(int tabIndex);
    void syncActiveSynthView(bool forceRefresh = false);
    void setTheme(LarusThemeId themeId, bool savePreference = true);
    void openWavetableEditor(int oscIdx);
    void togglePresetBrowser();
    void openPresetBrowser(int synthModelFilter = -2);
    AnalogPresetBrowserOverlay* getPresetBrowserOverlay() noexcept { return presetBrowser.get(); }
    void showKnobContextMenu(const juce::String& paramId, int modDest, juce::Component* anchor) override;

    // Global DAW/Explorer Audio File Drag & Drop -> AI Audio-to-Synth!
    bool isInterestedInFileDrag(const juce::StringArray& files) override;
    void fileDragEnter(const juce::StringArray& files, int x, int y) override;
    void fileDragExit(const juce::StringArray& files) override;
    void filesDropped(const juce::StringArray& files, int x, int y) override;

    void paint(juce::Graphics& g) override;
    void paintOverChildren(juce::Graphics& g) override;
    void resized() override;
    void focusLost(FocusChangeType cause) override;
    bool keyPressed(const juce::KeyPress& key) override;
    void parentHierarchyChanged() override;
    void visibilityChanged() override;

private:
    void timerCallback() override;
    void ensureTabCreated(int tabIndex);
    void syncPresetDisplay(const juce::String& customTitle = {}, const juce::String& customType = {});
    void rebuildBackgroundCache();
    void syncMacroLabels();
    void handleApiKeyConnect(const juce::String& newKey);
    void handleAiGenerate(const juce::String& prompt, bool evolveMode);
    void handleAi4Variations(const juce::String& prompt);
    void handleAudioToSynth(const juce::File& audioFile, const juce::String& hint);
    void handleAiArpGenerate(const juce::String& prompt);
    void refreshModelDropdown(const std::vector<GeminiModelInfo>& models, const juce::String& activeModel);
    void setAiStatus(const juce::String& msg, juce::Colour col);
    void setAiBusy(bool busy);

    LarusAudioProcessor& audioProcessor;
    SynthwaveLookAndFeel lookAndFeel;

    // Header controls (Analog Lab Multi-Synth Switcher + OLED Patch Vault + Util + Scope + MPE + Voicing)
    juce::ComboBox synthModelBox;
    juce::TextButton prevPresetBtn { "<" }, nextPresetBtn { ">" };
    OledPresetDisplayButton presetDisplayBtn;
    juce::TextButton undoBtn { "UNDO" }, redoBtn { "REDO" }, abBtn { "A/B" };
    juce::TextButton recBtn { "REC" };
    WavDragPill wavDragPill;
    ScopeDisplay scopeDisplay;
    juce::ToggleButton mpeBtn { "MPE" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> mpeAtt;
    juce::ComboBox polyModeBox;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> polyModeAtt;
    std::unique_ptr<KnobBox> glideKnob, masterKnob;

    // Always-visible Gemini AI Quick Bar + 6 One-Click Polish Chips
    juce::TextEditor quickPromptEdit;
    juce::TextButton quickGenBtn { "AI DESIGN" };
    juce::TextButton quickEvolveBtn { "EVOLVE" };
    juce::ComboBox modelBox;
    juce::TextButton apiKeyBtn { "API KEY" };
    juce::Label aiStatusLabel;
    std::array<juce::TextButton, 6> polishChipBtns;

    // 5 Navigation Tabs
    std::array<juce::TextButton, 5> tabButtons;
    int activeTab = 0;

    std::unique_ptr<MainSynthPage> synthPage;
    std::unique_ptr<ClassicSynthDeck> classicDeck;
    std::unique_ptr<ArpChordPage> arpPage;
    std::unique_ptr<FXRackPage> fxPage;
    std::unique_ptr<ModMatrixPage> modPage;
    std::unique_ptr<AIStudioPage> aiPage;
    std::unique_ptr<WavetableEditorModal> wtEditorModal;
    std::unique_ptr<AnalogPresetBrowserOverlay> presetBrowser;

    // Bottom Arturia-Style 3D Hardware Keybed + Left Pitch/Mod Wheel Bay
    HardwareWheelsPanel hwWheels;
    SynthwaveKeyboard midiKeyboard;

    bool globalAudioDragHover = false;
    int currentTimerHz = 18;
    juce::Rectangle<int> lastPageArea;
    juce::Rectangle<float> aiBarBounds;
    juce::Image bgCache;
    std::vector<GeminiModelInfo> cachedModels;
    juce::String activeModelId;
    bool updatingModelBox = false;
    bool updatingSynthModelBox = false;
    bool aiRequestInFlight = false;
    int displayedSynthModel = -1;
    LarusThemeId userSelectedTheme = LarusThemeId::ObsidianDark;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(LarusAudioProcessorEditor)
};

} // namespace larus
