#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include "../Presets/FactoryPresets.h"
#include "../DSP/SynthModelProfiles.h"
#include "SynthwaveLookAndFeel.h"
#include "ArturiaHardwareSprites.h"
#include <functional>
#include <vector>

namespace larus
{

// =============================================================================
// RECESSED SMOKED-GLASS OLED PRESET DISPLAY BUTTON (Top Master Toolbar)
// Replaces plain Serum-style dropdown; clicking opens the Analog Patch Vault!
// =============================================================================
class OledPresetDisplayButton : public juce::Component, public juce::SettableTooltipClient
{
public:
    OledPresetDisplayButton()
    {
        setMouseCursor(juce::MouseCursor::PointingHandCursor);
        const int activeSynths = static_cast<int>(Model_Count) - 1;
        const int totalPresets = static_cast<int>(FactoryPresets::getAll().size());
        setTooltip("Open Larus Analog Patch Vault (" + juce::String(totalPresets)
                   + " Iconic Presets across " + juce::String(activeSynths)
                   + " Synthesizers: 5 Bass / 5 Keys / 5 Lead each)");
    }

    std::function<void()> onClick;

    void setDisplay(const juce::String& synthNameIn,
                    const juce::String& presetNameIn,
                    const juce::String& soundTypeIn,
                    bool vaultOpenIn = false)
    {
        synthName  = synthNameIn;
        presetName = presetNameIn;
        soundType  = soundTypeIn;
        vaultOpen  = vaultOpenIn;
        repaint();
    }

    void setVaultOpen(bool isOpen)
    {
        if (vaultOpen != isOpen)
        {
            vaultOpen = isOpen;
            repaint();
        }
    }

    static juce::Colour badgeColourForType(const juce::String& t) noexcept
    {
        if (t.equalsIgnoreCase("Bass")) return juce::Colour(0xFFFF9E2C); // Warm analog amber
        if (t.equalsIgnoreCase("Keys")) return juce::Colour(0xFF38D4FF); // Crystalline ice cyan
        if (t.equalsIgnoreCase("Lead")) return juce::Colour(0xFFFF4DA6); // Electric synth magenta
        if (t.equalsIgnoreCase("AI"))   return juce::Colour(0xFF68F07A); // Gemini AI lime
        return juce::Colour(0xFFE6C260);                                 // Vintage gold (User/Init)
    }

    void paint(juce::Graphics& g) override
    {
        auto b = getLocalBounds().toFloat().reduced(0.5f);

        // Outer machined aluminum bezel
        g.setColour(juce::Colour(0xFF040507));
        g.fillRoundedRectangle(b, 4.0f);

        auto glass = b.reduced(1.2f);
        juce::ColourGradient oledGrad(
            vaultOpen ? juce::Colour(0xFF101924) : (hovered ? juce::Colour(0xFF0E141D) : juce::Colour(0xFF070A0F)),
            glass.getTopLeft(),
            juce::Colour(0xFF040609),
            glass.getBottomLeft(), false);
        g.setGradientFill(oledGrad);
        g.fillRoundedRectangle(glass, 3.0f);

        // Subtle glass top reflection
        g.setColour(juce::Colours::white.withAlpha(0.055f));
        g.fillRoundedRectangle(glass.withHeight(glass.getHeight() * 0.42f), 2.5f);

        // Outer rim highlight (glows when Vault is open or hovered)
        const auto rimCol = vaultOpen ? LarusColors::cyan
                          : (hovered ? LarusColors::cyan.withAlpha(0.75f) : LarusColors::chassisRim.withAlpha(0.75f));
        g.setColour(rimCol);
        g.drawRoundedRectangle(b, 4.0f, vaultOpen ? 1.35f : 0.95f);

        auto inner = glass.reduced(5.0f, 1.5f);

        // Right vault launcher glyph (crisp & prominent!)
        auto rightBox = inner.removeFromRight(22.0f);
        g.setColour(vaultOpen ? LarusColors::cyan : LarusColors::textDim);
        g.setFont(juce::FontOptions(13.0f, juce::Font::bold));
        g.drawText(vaultOpen ? juce::String::fromUTF8("\xE2\x96\xB4") : juce::String::fromUTF8("\xE2\x96\xBE"),
                   rightBox, juce::Justification::centred);

        // Left Sound-Type glowing hardware pill (BASS / KEYS / LEAD / AI / USER)
        if (soundType.isNotEmpty())
        {
            const auto badgeCol = badgeColourForType(soundType);
            auto pill = inner.removeFromLeft(44.0f).withSizeKeepingCentre(42.0f, 18.0f);
            g.setColour(badgeCol.withAlpha(0.20f));
            g.fillRoundedRectangle(pill, 3.2f);
            g.setColour(badgeCol.withAlpha(0.85f));
            g.drawRoundedRectangle(pill, 3.2f, 0.95f);
            g.setColour(badgeCol.brighter(0.30f));
            g.setFont(juce::FontOptions(10.0f, juce::Font::bold));
            g.drawText(soundType.toUpperCase(), pill, juce::Justification::centred, false);
            inner.removeFromLeft(6.0f);
        }

        // Two-line crisp hardware OLED readout: top Synth Name, bottom bright Preset Name
        auto topLine = inner.removeFromTop(11.5f);
        g.setColour(LarusColors::cyan.withAlpha(0.86f));
        g.setFont(juce::FontOptions(9.6f, juce::Font::bold));
        g.drawText(synthName.toUpperCase() + "  \xC2\xB7  PATCH VAULT", topLine, juce::Justification::centredLeft, true);

        g.setColour(LarusColors::textMain);
        g.setFont(juce::FontOptions(13.6f, juce::Font::bold));
        g.drawText(presetName.isNotEmpty() ? presetName : "Select Preset...", inner, juce::Justification::centredLeft, true);
    }

    void mouseEnter(const juce::MouseEvent&) override { hovered = true; repaint(); }
    void mouseExit(const juce::MouseEvent&)  override { hovered = false; repaint(); }
    void mouseUp(const juce::MouseEvent& e) override
    {
        if (getLocalBounds().contains(e.getPosition()) && onClick)
            onClick();
    }

private:
    juce::String synthName  { "Larus Default" };
    juce::String presetName { "Neon Outrun Analog Bass" };
    juce::String soundType  { "Bass" };
    bool hovered   = false;
    bool vaultOpen = false;
};

// =============================================================================
// LARUS ANALOG PATCH VAULT OVERLAY (Boutique Hardware Preset Browser Window)
// Organizes all 465 iconic presets under each Synthesizer's own name with
// Bass / Keys / Lead hardware filter rockers, live search, and inspector card!
// =============================================================================
class AnalogPresetBrowserOverlay : public juce::Component
{
public:
    struct Callbacks
    {
        std::function<void(int factoryPresetIndex)> onPresetAudition;
        std::function<void(int factoryPresetIndex)> onPresetCommitAndClose;
        std::function<void()> onClose;
        std::function<void()> onSearchFocused;
    };

    explicit AnalogPresetBrowserOverlay(Callbacks cbs)
        : callbacks(std::move(cbs)),
          synthListModel(*this),
          presetListModel(*this)
    {
        setWantsKeyboardFocus(true);

        // Search input styled as recessed smoked-glass OLED text bay
        searchEdit.setTextToShowWhenEmpty("Search preset, synth, or tone...", juce::Colour(0xFF8C9AB0));
        searchEdit.setFont(juce::FontOptions(14.2f));
        searchEdit.setColour(juce::TextEditor::backgroundColourId, juce::Colour(0xFF070A0F));
        searchEdit.setColour(juce::TextEditor::outlineColourId,    juce::Colour(0xFF2B3544));
        searchEdit.setColour(juce::TextEditor::focusedOutlineColourId, LarusColors::cyan);
        searchEdit.setColour(juce::TextEditor::textColourId,       juce::Colour(0xFFEFF4FA));
        searchEdit.onTextChange = [this]()
        {
            if (callbacks.onSearchFocused) callbacks.onSearchFocused();
            searchQuery = searchEdit.getText().trim();
            rebuildPresetRows();
        };
        searchEdit.onEscapeKey = [this]() { closeBrowser(); };
        searchEdit.onReturnKey = [this]() { commitSelectedPreset(); };
        addAndMakeVisible(searchEdit);

        // Tactile Hardware Filter Buttons: ALL / BASS / KEYS / LEAD / THIS SYNTH
        auto setupFilterBtn = [this](juce::TextButton& btn, const juce::String& txt, const juce::String& typeKey)
        {
            btn.setButtonText(txt);
            btn.setClickingTogglesState(false);
            btn.onClick = [this, typeKey]() { setSelectedSoundTypeFilter(typeKey); };
            addAndMakeVisible(btn);
        };
        setupFilterBtn(filterAllBtn,  "ALL",  "");
        setupFilterBtn(filterBassBtn, "BASS", "Bass");
        setupFilterBtn(filterKeysBtn, "KEYS", "Keys");
        setupFilterBtn(filterLeadBtn, "LEAD", "Lead");

        thisSynthBtn.setButtonText("ACTIVE SYNTH");
        thisSynthBtn.onClick = [this]()
        {
            if (selectedSynthModel == currentHostSynthModel)
                setSelectedSynthFilter(-1);
            else
                setSelectedSynthFilter(currentHostSynthModel);
        };
        addAndMakeVisible(thisSynthBtn);

        closeBtn.setButtonText("CLOSE");
        closeBtn.onClick = [this]() { closeBrowser(); };
        addAndMakeVisible(closeBtn);

        // Left Rack: Synthesizer Selector ListBox (larger rows & hardware swatch icons!)
        synthListBox.setModel(&synthListModel);
        synthListBox.setRowHeight(36);
        synthListBox.setColour(juce::ListBox::backgroundColourId, juce::Colour(0xFF0A0D12));
        synthListBox.setColour(juce::ListBox::outlineColourId,    juce::Colour(0xFF232B38));
        synthListBox.setOutlineThickness(1);
        addAndMakeVisible(synthListBox);

        // Center Vault: Presets Grouped Under Each Synth Name (generous 46px cards!)
        presetListBox.setModel(&presetListModel);
        presetListBox.setRowHeight(46);
        presetListBox.setColour(juce::ListBox::backgroundColourId, juce::Colour(0xFF090C11));
        presetListBox.setColour(juce::ListBox::outlineColourId,    juce::Colour(0xFF232B38));
        presetListBox.setOutlineThickness(1);
        addAndMakeVisible(presetListBox);

        // Right Inspector Action Buttons
        prevBtn.setButtonText("< PREV");
        prevBtn.onClick = [this]() { stepSelection(-1); };
        addAndMakeVisible(prevBtn);

        nextBtn.setButtonText("NEXT >");
        nextBtn.onClick = [this]() { stepSelection(+1); };
        addAndMakeVisible(nextBtn);

        loadCloseBtn.setButtonText("LOAD & CLOSE");
        loadCloseBtn.getProperties().set("larusActionRole", static_cast<int>(AccentRole::Secondary));
        loadCloseBtn.onClick = [this]() { commitSelectedPreset(); };
        addAndMakeVisible(loadCloseBtn);

        buildSynthRackRows();
        rebuildPresetRows();
    }

    void openForCurrentState(int activeSynthModel, int activePresetIdx)
    {
        currentHostSynthModel = (activeSynthModel == Model_Vektor7) ? Model_LarusDefault : activeSynthModel;
        selectedPresetIdx = activePresetIdx;
        selectedSynthModel = currentHostSynthModel;
        selectedSoundType.clear();
        searchQuery.clear();
        searchEdit.clear();

        buildSynthRackRows();
        rebuildPresetRows();
        syncListSelectionsToCurrent();
        updateFilterButtonStyles();

        setVisible(true);
        toFront(true);
        grabKeyboardFocus();
        repaint();
    }

    void closeBrowser()
    {
        setVisible(false);
        if (callbacks.onClose)
            callbacks.onClose();
    }

    void setSelectedSynthFilter(int synthModelId)
    {
        selectedSynthModel = synthModelId;
        rebuildPresetRows();
        syncSynthRowSelection();
        updateFilterButtonStyles();
        repaint();
    }

    void setSelectedSoundTypeFilter(const juce::String& type)
    {
        selectedSoundType = type;
        buildSynthRackRows();
        rebuildPresetRows();
        syncSynthRowSelection();
        updateFilterButtonStyles();
        repaint();
    }

    void setSearchText(const juce::String& q)
    {
        searchEdit.setText(q, false);
        searchQuery = q.trim();
        rebuildPresetRows();
        repaint();
    }

    int getVisiblePresetCount() const noexcept
    {
        int count = 0;
        for (const auto& r : presetRows)
            if (!r.isHeader) ++count;
        return count;
    }

    int getSelectedPresetIndex() const noexcept { return selectedPresetIdx; }

    void paint(juce::Graphics& g) override
    {
        // Dimmed studio backdrop around floating hardware vault
        g.fillAll(juce::Colours::black.withAlpha(0.72f));

        if (vaultRect.isEmpty()) return;
        auto vf = vaultRect.toFloat();

        // Deep drop shadow under the analog vault chassis
        g.setColour(juce::Colours::black.withAlpha(0.75f));
        g.fillRoundedRectangle(vf.translated(0.0f, 6.0f).expanded(3.0f), 10.0f);

        // Walnut wood side cheeks framing the Analog Patch Vault like a boutique studio rack unit!
        const float cheekW = 12.0f;
        auto leftCheek  = vf.withWidth(cheekW);
        auto rightCheek = vf.withLeft(vf.getRight() - cheekW);
        auto drawWalnutCheek = [&](juce::Rectangle<float> c)
        {
            juce::ColourGradient wg(juce::Colour(0xFF7B4A26), c.getTopLeft(),
                                    juce::Colour(0xFF331B0B), c.getBottomRight(), false);
            g.setGradientFill(wg);
            g.fillRoundedRectangle(c, 5.0f);
            g.setColour(juce::Colours::black.withAlpha(0.28f));
            for (int k = 1; k < 7; ++k)
            {
                float gx = c.getX() + c.getWidth() * (static_cast<float>(k) / 7.0f);
                g.drawLine(gx, c.getY() + 3.0f, gx, c.getBottom() - 3.0f, 0.7f);
            }
            g.setColour(juce::Colours::white.withAlpha(0.14f));
            g.drawRoundedRectangle(c.reduced(0.5f), 5.0f, 0.8f);
        };
        drawWalnutCheek(leftCheek);
        drawWalnutCheek(rightCheek);

        // Main brushed obsidian anodized metal vault chassis
        auto chassis = vf.reduced(cheekW - 1.0f, 0.0f);
        if (vaultBgCache.getWidth() != static_cast<int>(chassis.getWidth())
            || vaultBgCache.getHeight() != static_cast<int>(chassis.getHeight()))
        {
            vaultBgCache = juce::Image(juce::Image::RGB,
                                       std::max(1, static_cast<int>(chassis.getWidth())),
                                       std::max(1, static_cast<int>(chassis.getHeight())),
                                       true, juce::SoftwareImageType());
            ArturiaHardwareSprites::renderPbrMetal(vaultBgCache, vaultBgCache.getBounds(),
                                                   juce::Colour(0xFF222730), juce::Colour(0xFF12161C),
                                                   true, 0.024f, 911u);
        }
        g.drawImageAt(vaultBgCache, static_cast<int>(chassis.getX()), static_cast<int>(chassis.getY()));

        // Machined chamfer rim & overhead catchlight
        g.setColour(juce::Colour(0xFF3E4858));
        g.drawRoundedRectangle(chassis.reduced(0.5f), 4.0f, 1.2f);
        g.setColour(juce::Colours::white.withAlpha(0.14f));
        g.drawHorizontalLine(static_cast<int>(chassis.getY()) + 1, chassis.getX() + 4.0f, chassis.getRight() - 4.0f);

        // 4 Countersunk stainless chassis bolts
        SynthwaveLookAndFeel::drawHardwareScrew(g, chassis.getX() + 9.0f, chassis.getY() + 9.0f, 3.0f);
        SynthwaveLookAndFeel::drawHardwareScrew(g, chassis.getRight() - 9.0f, chassis.getY() + 9.0f, 3.0f);
        SynthwaveLookAndFeel::drawHardwareScrew(g, chassis.getX() + 9.0f, chassis.getBottom() - 9.0f, 3.0f);
        SynthwaveLookAndFeel::drawHardwareScrew(g, chassis.getRight() - 9.0f, chassis.getBottom() - 9.0f, 3.0f);

        // Header Silkscreen Bar
        auto hdr = headerRect.toFloat();
        g.setColour(juce::Colours::black.withAlpha(0.55f));
        g.drawHorizontalLine(static_cast<int>(hdr.getBottom()), chassis.getX() + 6.0f, chassis.getRight() - 6.0f);
        g.setColour(LarusColors::cyan.withAlpha(0.35f));
        g.drawHorizontalLine(static_cast<int>(hdr.getBottom()) + 1, chassis.getX() + 6.0f, chassis.getRight() - 6.0f);

        // Glowing Amber/Cyan Jewel LED + Engraved Vault Title
        const float ledX = hdr.getX() + 12.0f;
        const float ledY = hdr.getCentreY() - 6.5f;
        g.setColour(LarusColors::cyan.withAlpha(0.32f));
        g.fillEllipse(ledX - 4.5f, ledY - 4.5f, 22.0f, 22.0f);
        g.setColour(LarusColors::cyan);
        g.fillEllipse(ledX, ledY, 13.0f, 13.0f);
        g.setColour(juce::Colours::white.withAlpha(0.88f));
        g.fillEllipse(ledX + 2.8f, ledY + 2.5f, 3.8f, 3.2f);

        g.setColour(juce::Colour(0xFFF4F7FC));
        g.setFont(juce::FontOptions(18.5f, juce::Font::bold));
        g.drawText("ANALOG PATCH VAULT", static_cast<int>(ledX + 20.0f), static_cast<int>(hdr.getY()) + 2, 240, 23, juce::Justification::centredLeft);

        g.setColour(juce::Colour(0xFF9CB0CA));
        g.setFont(juce::FontOptions(11.0f, juce::Font::bold));
        const int activeSynths = static_cast<int>(Model_Count) - 1;
        juce::String subStats = juce::String(getVisiblePresetCount()) + " / "
                              + juce::String(static_cast<int>(FactoryPresets::getAll().size()))
                              + " PRESETS  \xC2\xB7  " + juce::String(activeSynths)
                              + " SYNTHS  \xC2\xB7  5 BASS / 5 KEYS / 5 LEAD";
        const int subX = static_cast<int>(ledX + 20.0f);
        const int maxSubW = searchEdit.getX() > subX + 80
            ? std::min(360, searchEdit.getX() - subX - 8)
            : 360;
        g.drawText(subStats, subX, static_cast<int>(hdr.getY()) + 25, maxSubW, 16, juce::Justification::centredLeft, true);

        // Column Engraved Silkscreen Labels
        g.setColour(juce::Colour(0xFFA8B7CC));
        g.setFont(juce::FontOptions(11.4f, juce::Font::bold));
        g.drawText("SYNTHESIZER RACK (" + juce::String(activeSynths) + ")", synthListBox.getX() + 2, synthListBox.getY() - 19, synthListBox.getWidth(), 16, juce::Justification::centredLeft);

        juce::String centerTitle = (selectedSynthModel < 0)
            ? "ALL SYNTHESIZERS  (GROUPED BY INSTRUMENT)"
            : (juce::String(getSynthModelProfile(selectedSynthModel).name).toUpperCase() + "  \xE2\x80\x94  ICONIC PRESETS");
        g.drawText(centerTitle, presetListBox.getX() + 2, presetListBox.getY() - 19, presetListBox.getWidth(), 16, juce::Justification::centredLeft);
        g.drawText("HARDWARE INSPECTOR", inspectorRect.getX() + 2, inspectorRect.getY() - 19, inspectorRect.getWidth(), 16, juce::Justification::centredLeft);

        // Right Inspector Card
        paintInspectorCard(g, inspectorRect.toFloat());
    }

    void resized() override
    {
        auto b = getLocalBounds();
        // Leave bottom 88px clear so the 3D Hardware Keybed & Pitch/Mod Wheels stay 100% playable while browsing!
        auto usable = b.withTrimmedTop(50).withTrimmedBottom(90).reduced(18, 4);
        vaultRect = usable;

        auto inner = vaultRect.reduced(18, 9);
        headerRect = inner.removeFromTop(46);

        // Top Bar Controls (Right-to-Left)
        auto hdrCtrl = headerRect.reduced(4, 7);
        closeBtn.setBounds(hdrCtrl.removeFromRight(66));
        hdrCtrl.removeFromRight(6);
        thisSynthBtn.setBounds(hdrCtrl.removeFromRight(98));
        hdrCtrl.removeFromRight(8);
        filterLeadBtn.setBounds(hdrCtrl.removeFromRight(54));
        hdrCtrl.removeFromRight(3);
        filterKeysBtn.setBounds(hdrCtrl.removeFromRight(54));
        hdrCtrl.removeFromRight(3);
        filterBassBtn.setBounds(hdrCtrl.removeFromRight(54));
        hdrCtrl.removeFromRight(3);
        filterAllBtn.setBounds(hdrCtrl.removeFromRight(48));
        hdrCtrl.removeFromRight(10);

        int searchW = juce::jlimit(155, 250, hdrCtrl.getWidth() - 345);
        searchEdit.setBounds(hdrCtrl.removeFromRight(searchW));

        // 3-Column Studio Rack Body (wider left rack + right inspector for larger readable fonts!)
        inner.removeFromTop(24); // space for silkscreen column headers
        auto leftCol = inner.removeFromLeft(260);
        inner.removeFromLeft(10);
        auto rightCol = inner.removeFromRight(292);
        inner.removeFromRight(10);
        auto midCol = inner;

        synthListBox.setBounds(leftCol);
        presetListBox.setBounds(midCol);
        inspectorRect = rightCol;

        // Inspector Bottom Buttons
        auto btnStrip = inspectorRect.reduced(10, 10).removeFromBottom(68);
        auto navRow = btnStrip.removeFromTop(30);
        prevBtn.setBounds(navRow.removeFromLeft((navRow.getWidth() - 6) / 2));
        navRow.removeFromLeft(6);
        nextBtn.setBounds(navRow);
        btnStrip.removeFromTop(6);
        loadCloseBtn.setBounds(btnStrip);
    }

    bool keyPressed(const juce::KeyPress& key) override
    {
        if (key == juce::KeyPress::escapeKey)
        {
            closeBrowser();
            return true;
        }
        if (key == juce::KeyPress::returnKey)
        {
            commitSelectedPreset();
            return true;
        }
        if (key == juce::KeyPress::upKey)
        {
            stepSelection(-1);
            return true;
        }
        if (key == juce::KeyPress::downKey)
        {
            stepSelection(+1);
            return true;
        }
        return false;
    }

    void mouseUp(const juce::MouseEvent& e) override
    {
        // Clicking the dimmed backdrop outside the Vault closes it cleanly
        if (!vaultRect.contains(e.getPosition()))
            closeBrowser();
    }

private:
    struct SynthRackRow
    {
        bool isFamilyHeader = false;
        int synthModel = -1; // -1 = ALL INSTRUMENTS
        juce::String label;
        juce::String subLabel;
        int count = 0;
    };

    struct PresetListRow
    {
        bool isHeader = false;
        int synthModel = 0;
        int factoryIndex = -1;
        int numberInSynth = 0; // 1..15
    };

    class SynthListModel : public juce::ListBoxModel
    {
    public:
        explicit SynthListModel(AnalogPresetBrowserOverlay& o) : owner(o) {}
        int getNumRows() override { return static_cast<int>(owner.synthRows.size()); }

        void paintListBoxItem(int rowNumber, juce::Graphics& g, int w, int h, bool rowIsSelected) override
        {
            if (rowNumber < 0 || rowNumber >= static_cast<int>(owner.synthRows.size())) return;
            const auto& row = owner.synthRows[static_cast<size_t>(rowNumber)];
            auto r = juce::Rectangle<float>(0.0f, 0.0f, static_cast<float>(w), static_cast<float>(h));

            if (row.isFamilyHeader)
            {
                g.setColour(juce::Colour(0xFF131820));
                g.fillRect(r);
                g.setColour(juce::Colour(0xFF283344));
                g.drawHorizontalLine(h - 1, 4.0f, static_cast<float>(w) - 4.0f);
                g.setColour(LarusColors::cyan.withAlpha(0.88f));
                g.setFont(juce::FontOptions(10.8f, juce::Font::bold));
                g.drawText(row.label, 10, 2, w - 18, h - 4, juce::Justification::centredLeft);
                return;
            }

            const bool isActive = (row.synthModel == owner.selectedSynthModel);
            if (isActive || rowIsSelected)
            {
                g.setColour(isActive ? juce::Colour(0xFF1B2738) : juce::Colour(0xFF141B26));
                g.fillRoundedRectangle(r.reduced(2.0f, 1.5f), 3.5f);
                const auto railCol = (row.synthModel >= 0)
                    ? juce::Colour(getSynthModelProfile(row.synthModel).accentPrimary)
                    : LarusColors::cyan;
                g.setColour(railCol);
                g.fillRect(2.0f, 4.0f, 3.5f, static_cast<float>(h) - 8.0f);
            }

            // Larger Hardware Faceplate + Cheek Mini-Swatch Icon (26x18)!
            if (row.synthModel >= 0)
            {
                const auto& prof = getSynthModelProfile(row.synthModel);
                auto sw = juce::Rectangle<float>(10.0f, static_cast<float>(h) * 0.5f - 9.0f, 26.0f, 18.0f);
                g.setColour(juce::Colour(prof.sideCheekHi));
                g.fillRoundedRectangle(sw, 2.5f);
                g.setColour(juce::Colour(prof.faceplateTop));
                g.fillRect(sw.reduced(3.8f, 1.5f));
                g.setColour(juce::Colour(prof.accentPrimary));
                g.fillRect(sw.getX() + 5.5f, sw.getBottom() - 4.5f, sw.getWidth() - 11.0f, 2.4f);
                g.setColour(juce::Colours::white.withAlpha(0.22f));
                g.drawRoundedRectangle(sw, 2.5f, 0.8f);
            }
            else
            {
                auto sw = juce::Rectangle<float>(12.0f, static_cast<float>(h) * 0.5f - 8.0f, 22.0f, 16.0f);
                g.setColour(LarusColors::cyan.withAlpha(0.30f));
                g.fillRoundedRectangle(sw, 2.5f);
                g.setColour(LarusColors::cyan);
                g.drawRoundedRectangle(sw, 2.5f, 1.1f);
            }

            // Synth name (crisp 14pt typography!)
            g.setColour(isActive ? juce::Colour(0xFFFFFFFF) : juce::Colour(0xFFDCE4F0));
            g.setFont(juce::FontOptions(14.0f, isActive ? juce::Font::bold : juce::Font::plain));
            g.drawText(row.label, 42, 0, w - 84, h, juce::Justification::centredLeft, true);

            // Count badge pill (34x21)
            auto pill = juce::Rectangle<float>(static_cast<float>(w) - 40.0f, static_cast<float>(h) * 0.5f - 10.5f, 32.0f, 21.0f);
            g.setColour(isActive ? LarusColors::cyan.withAlpha(0.24f) : juce::Colour(0xFF171D27));
            g.fillRoundedRectangle(pill, 3.5f);
            g.setColour(isActive ? LarusColors::cyan : juce::Colour(0xFF8C9BB2));
            g.setFont(juce::FontOptions(11.0f, juce::Font::bold));
            g.drawText(juce::String(row.count), pill, juce::Justification::centred);
        }

        void listBoxItemClicked(int row, const juce::MouseEvent&) override
        {
            if (row < 0 || row >= static_cast<int>(owner.synthRows.size())) return;
            const auto& r = owner.synthRows[static_cast<size_t>(row)];
            if (r.isFamilyHeader) return;
            owner.setSelectedSynthFilter(r.synthModel);
        }

    private:
        AnalogPresetBrowserOverlay& owner;
    };

    class PresetListModel : public juce::ListBoxModel
    {
    public:
        explicit PresetListModel(AnalogPresetBrowserOverlay& o) : owner(o) {}
        int getNumRows() override { return static_cast<int>(owner.presetRows.size()); }

        void paintListBoxItem(int rowNumber, juce::Graphics& g, int w, int h, bool /*rowIsSelected*/) override
        {
            if (rowNumber < 0 || rowNumber >= static_cast<int>(owner.presetRows.size())) return;
            const auto& row = owner.presetRows[static_cast<size_t>(rowNumber)];
            auto r = juce::Rectangle<float>(0.0f, 0.0f, static_cast<float>(w), static_cast<float>(h));

            if (row.isHeader)
            {
                const auto& prof = getSynthModelProfile(row.synthModel);
                const auto acc = juce::Colour(prof.accentPrimary);

                juce::ColourGradient hdrG(juce::Colour(0xFF1A202B), r.getTopLeft(),
                                          juce::Colour(0xFF11151C), r.getBottomLeft(), false);
                g.setGradientFill(hdrG);
                g.fillRect(r.reduced(1.0f, 2.0f));

                // Left accent stripe + subtle bottom divider
                g.setColour(acc);
                g.fillRect(2.0f, 4.0f, 4.5f, static_cast<float>(h) - 8.0f);
                g.setColour(acc.withAlpha(0.38f));
                g.drawHorizontalLine(h - 2, 6.0f, static_cast<float>(w) - 6.0f);

                g.setColour(juce::Colour(0xFFF5F8FC));
                g.setFont(juce::FontOptions(15.2f, juce::Font::bold));
                g.drawText(juce::String(prof.name).toUpperCase(), 14, 4, 240, 20, juce::Justification::centredLeft, true);

                g.setColour(acc.brighter(0.22f));
                g.setFont(juce::FontOptions(10.6f, juce::Font::bold));
                g.drawText(juce::String(prof.badgeCode) + "  \xC2\xB7  " + prof.tagline, 14, 24, w - 24, 16, juce::Justification::centredLeft, true);
                return;
            }

            const auto& all = FactoryPresets::getAll();
            if (row.factoryIndex < 0 || row.factoryIndex >= static_cast<int>(all.size())) return;
            const auto& fp = all[static_cast<size_t>(row.factoryIndex)];
            const bool isCurrent = (row.factoryIndex == owner.selectedPresetIdx);
            const auto badgeCol = OledPresetDisplayButton::badgeColourForType(fp.soundType);

            // Tactile strip card background (generous 46px height!)
            auto card = r.reduced(4.0f, 2.5f);
            if (isCurrent)
            {
                juce::ColourGradient selG(juce::Colour(0xFF1B2B3E), card.getTopLeft(),
                                          juce::Colour(0xFF101925), card.getBottomLeft(), false);
                g.setGradientFill(selG);
                g.fillRoundedRectangle(card, 4.0f);
                g.setColour(badgeCol.withAlpha(0.88f));
                g.drawRoundedRectangle(card, 4.0f, 1.25f);
                g.fillRect(card.getX(), card.getY() + 3.0f, 3.8f, card.getHeight() - 6.0f);
            }
            else
            {
                g.setColour((rowNumber & 1) ? juce::Colour(0xFF0E131A) : juce::Colour(0xFF0B0F15));
                g.fillRoundedRectangle(card, 3.5f);
                g.setColour(juce::Colour(0xFF1D2430));
                g.drawRoundedRectangle(card, 3.5f, 0.75f);
            }

            // Preset slot number (#01..#15)
            g.setColour(juce::Colour(0xFF7B8BA2));
            g.setFont(juce::FontOptions(11.4f, juce::Font::bold));
            g.drawText(juce::String::formatted("%02d", row.numberInSynth),
                       static_cast<int>(card.getX()) + 9, static_cast<int>(card.getY()), 26, static_cast<int>(card.getHeight()),
                       juce::Justification::centredLeft);

            // Glowing Sound Type pill (BASS / KEYS / LEAD — larger 50x22 badge!)
            auto pill = juce::Rectangle<float>(card.getX() + 38.0f, card.getCentreY() - 11.0f, 50.0f, 22.0f);
            g.setColour(badgeCol.withAlpha(isCurrent ? 0.30f : 0.18f));
            g.fillRoundedRectangle(pill, 3.4f);
            g.setColour(badgeCol.withAlpha(isCurrent ? 0.96f : 0.76f));
            g.drawRoundedRectangle(pill, 3.4f, 0.95f);
            g.setColour(badgeCol.brighter(0.30f));
            g.setFont(juce::FontOptions(10.6f, juce::Font::bold));
            g.drawText(fp.soundType.toUpperCase(), pill, juce::Justification::centred);

            // Preset Name + crisp 1-line description preview
            const int textX = static_cast<int>(pill.getRight()) + 10;
            const int textW = static_cast<int>(card.getRight()) - textX - 10;
            g.setColour(isCurrent ? juce::Colours::white : juce::Colour(0xFFEAF0F8));
            g.setFont(juce::FontOptions(14.8f, juce::Font::bold));
            g.drawText(fp.name, textX, static_cast<int>(card.getY()) + 3, textW, 20, juce::Justification::centredLeft, true);

            g.setColour(isCurrent ? juce::Colour(0xFFB4C8DE) : juce::Colour(0xFF8898AE));
            g.setFont(juce::FontOptions(11.4f));
            g.drawText(fp.description, textX, static_cast<int>(card.getY()) + 22, textW, 16, juce::Justification::centredLeft, true);
        }

        void listBoxItemClicked(int row, const juce::MouseEvent&) override
        {
            owner.auditionRow(row);
        }

        void listBoxItemDoubleClicked(int row, const juce::MouseEvent&) override
        {
            owner.auditionRow(row);
            owner.commitSelectedPreset();
        }

    private:
        AnalogPresetBrowserOverlay& owner;
    };

    void paintInspectorCard(juce::Graphics& g, juce::Rectangle<float> area)
    {
        if (area.isEmpty()) return;

        // Recessed hardware inspector chassis
        g.setColour(juce::Colour(0xFF0A0E14));
        g.fillRoundedRectangle(area, 5.0f);
        g.setColour(juce::Colour(0xFF283241));
        g.drawRoundedRectangle(area, 5.0f, 1.0f);

        const auto& all = FactoryPresets::getAll();
        if (selectedPresetIdx < 0 || selectedPresetIdx >= static_cast<int>(all.size()))
        {
            g.setColour(juce::Colour(0xFF7E8B9E));
            g.setFont(juce::FontOptions(11.5f));
            g.drawText("Select any preset to audition & inspect its analog hardware profile.", area.reduced(14.0f), juce::Justification::centred);
            return;
        }

        const auto& fp = all[static_cast<size_t>(selectedPresetIdx)];
        const auto& prof = getSynthModelProfile(fp.synthModel);
        const auto acc = juce::Colour(prof.accentPrimary);
        const auto typeCol = OledPresetDisplayButton::badgeColourForType(fp.soundType);

        auto r = area.reduced(10.0f);
        r.removeFromBottom(74.0f); // reserve bottom area for PREV / NEXT / LOAD & CLOSE buttons

        // 1. Miniature 3D Hardware Synth Cabinet Preview (enlarged 86px tall w/ bigger knobs & LED!)
        auto miniCab = r.removeFromTop(86.0f);
        g.setColour(juce::Colours::black.withAlpha(0.60f));
        g.fillRoundedRectangle(miniCab.translated(0.0f, 2.0f), 5.0f);

        // Mini side cheeks
        g.setColour(juce::Colour(prof.sideCheekHi));
        g.fillRoundedRectangle(miniCab, 4.5f);
        auto miniFace = miniCab.reduced(9.0f, 2.0f);
        juce::ColourGradient faceG(juce::Colour(prof.faceplateTop), miniFace.getTopLeft(),
                                   juce::Colour(prof.faceplateBot), miniFace.getBottomLeft(), false);
        g.setGradientFill(faceG);
        g.fillRoundedRectangle(miniFace, 2.5f);

        // Mini hardware accent stripe + stylized knob row silhouette
        g.setColour(acc);
        g.fillRect(miniFace.getX() + 6.0f, miniFace.getY() + 29.0f, miniFace.getWidth() - 12.0f, 2.6f);
        for (int k = 0; k < 6; ++k)
        {
            float kx = miniFace.getX() + 18.0f + static_cast<float>(k) * ((miniFace.getWidth() - 36.0f) / 5.0f);
            float ky = miniFace.getY() + 48.0f;
            g.setColour(juce::Colours::black.withAlpha(0.65f));
            g.fillEllipse(kx - 9.0f, ky - 8.0f, 18.0f, 18.0f);
            g.setColour(prof.isLightFace ? juce::Colour(0xFF282D35) : juce::Colour(0xFF191D24));
            g.fillEllipse(kx - 8.0f, ky - 9.0f, 16.0f, 16.0f);
            g.setColour(acc.withAlpha(0.88f));
            g.drawLine(kx, ky - 1.0f, kx + 3.4f, ky - 6.2f, 1.6f);
        }

        // Mini faceplate silkscreen brand + power LED
        g.setColour(juce::Colour(prof.silkscreenText));
        g.setFont(juce::FontOptions(15.2f, juce::Font::bold));
        g.drawText(juce::String(prof.name).toUpperCase(), miniFace.withHeight(26.0f).reduced(8.0f, 2.0f), juce::Justification::centredLeft, true);

        g.setColour(acc);
        g.fillEllipse(miniFace.getRight() - 18.0f, miniFace.getY() + 8.0f, 9.0f, 9.0f);
        g.setColour(juce::Colours::white.withAlpha(0.82f));
        g.fillEllipse(miniFace.getRight() - 16.0f, miniFace.getY() + 9.5f, 3.0f, 2.4f);

        g.setColour(juce::Colour(prof.silkscreenDim));
        g.setFont(juce::FontOptions(9.6f, juce::Font::bold));
        g.drawText(prof.badgeCode, miniFace.withTop(miniFace.getBottom() - 16.0f).reduced(8.0f, 0.0f), juce::Justification::centredLeft);

        r.removeFromTop(10.0f);

        // 2. Preset Title & Type Pill
        auto badgeRow = r.removeFromTop(24.0f);
        auto pill = badgeRow.removeFromLeft(60.0f).withHeight(22.0f);
        g.setColour(typeCol.withAlpha(0.24f));
        g.fillRoundedRectangle(pill, 3.5f);
        g.setColour(typeCol);
        g.drawRoundedRectangle(pill, 3.5f, 1.0f);
        g.setFont(juce::FontOptions(11.0f, juce::Font::bold));
        g.drawText(fp.soundType.toUpperCase(), pill, juce::Justification::centred);

        g.setColour(juce::Colour(0xFFA8B7CC));
        g.setFont(juce::FontOptions(11.0f, juce::Font::bold));
        g.drawText(juce::String(prof.name) + "  \xC2\xB7  " + juce::String(prof.voiceCap) + "V",
                   badgeRow.reduced(6.0f, 0.0f), juce::Justification::centredRight, true);

        r.removeFromTop(5.0f);
        g.setColour(juce::Colours::white);
        g.setFont(juce::FontOptions(17.5f, juce::Font::bold));
        g.drawFittedText(fp.name, r.removeFromTop(40.0f).toNearestInt(), juce::Justification::topLeft, 2);

        // 3. Recessed Smoked-Glass Historical Notes & Hardware Telemetry OLED Window
        r.removeFromTop(6.0f);
        auto notesBox = r.removeFromTop(juce::jmax(96.0f, r.getHeight() - 82.0f));
        g.setColour(juce::Colour(0xFF06090E));
        g.fillRoundedRectangle(notesBox, 4.0f);
        g.setColour(juce::Colour(0xFF1F2836));
        g.drawRoundedRectangle(notesBox, 4.0f, 0.9f);

        auto notesInner = notesBox.reduced(8.0f, 6.0f);
        auto specStrip  = notesInner.removeFromBottom(66.0f);
        g.setColour(juce::Colour(0xFFC8D4E6));
        g.setFont(juce::FontOptions(12.8f));
        g.drawFittedText(fp.description, notesInner.toNearestInt(), juce::Justification::topLeft, 5);

        // Engraved Hardware Circuit Telemetry inside bottom of OLED bay
        g.setColour(juce::Colour(0xFF1B2432));
        g.drawHorizontalLine(static_cast<int>(specStrip.getY()), specStrip.getX(), specStrip.getRight());
        specStrip.removeFromTop(5.0f);

        auto getParam = [&](const char* k, float defVal) -> float
        {
            auto it = fp.params.find(k);
            return (it != fp.params.end()) ? it->second : defVal;
        };
        const int pm = static_cast<int>(std::round(getParam("poly_mode", 0.0f)));
        const juce::String modeStr = (pm == 1) ? "MONO" : ((pm == 2) ? "LEGATO" : ("POLY (" + juce::String(prof.voiceCap) + "V)"));
        const float cutHz = getParam("flt_cutoff", 2400.0f);
        const juce::String cutStr = (cutHz >= 1000.0f) ? (juce::String(cutHz / 1000.0f, 1) + " kHz")
                                                       : (juce::String(static_cast<int>(std::round(cutHz))) + " Hz");
        juce::StringArray fxTags;
        if (getParam("fx_chorus_on", 0.0f) >= 0.5f)  fxTags.add("CHORUS");
        if (getParam("fx_phaser_on", 0.0f) >= 0.5f)  fxTags.add("PHASER");
        if (getParam("fx_delay_on", 0.0f) >= 0.5f)   fxTags.add("DELAY");
        if (getParam("fx_reverb_on", 0.0f) >= 0.5f)  fxTags.add("REVERB");
        if (getParam("fx_dist_on", 0.0f) >= 0.5f)    fxTags.add("DRIVE");
        if (getParam("fx_vhs_on", 0.0f) >= 0.5f)     fxTags.add("VHS");
        if (getParam("fx_shimmer_on", 0.0f) >= 0.5f) fxTags.add("SHIM");
        const juce::String fxStr = fxTags.isEmpty() ? "PURE ANALOG DRY" : fxTags.joinIntoString(" \xC2\xB7 ");

        auto drawSpecRow = [&](juce::Rectangle<float> rowRect, const juce::String& lbl, const juce::String& val, juce::Colour valCol)
        {
            g.setColour(juce::Colour(0xFF7B8CA6));
            g.setFont(juce::FontOptions(10.2f, juce::Font::bold));
            g.drawText(lbl, rowRect.withWidth(82.0f), juce::Justification::centredLeft);
            g.setColour(valCol);
            g.setFont(juce::FontOptions(10.8f, juce::Font::bold));
            g.drawText(val, rowRect.withTrimmedLeft(84.0f), juce::Justification::centredRight, true);
        };
        drawSpecRow(specStrip.removeFromTop(20.0f), "VOICE MODE", modeStr, acc.brighter(0.22f));
        drawSpecRow(specStrip.removeFromTop(20.0f), "VCF CUTOFF", cutStr,  juce::Colour(0xFFE8F0FB));
        drawSpecRow(specStrip.removeFromTop(20.0f), "FX CHAIN",   fxStr,   LarusColors::cyan.withAlpha(0.92f));

        // 4. 4 Engraved Macro Scribble-Strip Badges (larger readable 10.6pt!)
        r.removeFromTop(7.0f);
        g.setColour(juce::Colour(0xFF93A4BC));
        g.setFont(juce::FontOptions(10.0f, juce::Font::bold));
        g.drawText("CALIBRATED HARDWARE MACROS", r.removeFromTop(15.0f), juce::Justification::centredLeft);

        auto macroGrid = r.removeFromTop(54.0f);
        auto rowTop = macroGrid.removeFromTop(25.0f);
        macroGrid.removeFromTop(4.0f);
        auto rowBot = macroGrid.removeFromTop(25.0f);
        auto drawMacroChip = [&](juce::Rectangle<float> chip, int idx)
        {
            g.setColour(juce::Colour(0xFF121822));
            g.fillRoundedRectangle(chip, 3.5f);
            g.setColour(acc.withAlpha(0.55f));
            g.drawRoundedRectangle(chip, 3.5f, 0.9f);
            g.setColour(juce::Colour(0xFFEDF3FA));
            g.setFont(juce::FontOptions(10.6f, juce::Font::bold));
            g.drawText("M" + juce::String(idx + 1) + ": " + fp.macroNames[static_cast<size_t>(idx)],
                       chip.reduced(4.0f, 0.0f), juce::Justification::centred, true);
        };
        float halfW = (rowTop.getWidth() - 5.0f) * 0.5f;
        drawMacroChip(rowTop.withWidth(halfW), 0);
        drawMacroChip(rowTop.withLeft(rowTop.getX() + halfW + 5.0f), 1);
        drawMacroChip(rowBot.withWidth(halfW), 2);
        drawMacroChip(rowBot.withLeft(rowBot.getX() + halfW + 5.0f), 3);
    }

    int countMatchingForSynth(int modelId) const noexcept
    {
        const auto& all = FactoryPresets::getAll();
        int c = 0;
        for (const auto& fp : all)
        {
            if (fp.synthModel == Model_Vektor7) continue;
            if (modelId >= 0 && fp.synthModel != modelId) continue;
            if (selectedSoundType.isNotEmpty() && !fp.soundType.equalsIgnoreCase(selectedSoundType)) continue;
            ++c;
        }
        return c;
    }

    void buildSynthRackRows()
    {
        synthRows.clear();

        // Master "All Instruments" row
        synthRows.push_back({ false, -1, "All Instruments", "40 Synths", countMatchingForSynth(-1) });

        struct GroupDef { const char* title; std::vector<int> models; };
        const std::vector<GroupDef> groups = {
            { "MODERN SYNTHS (10)", { Model_LarusDefault, Model_HyperTwin, Model_TitanX8, Model_GrandM, Model_Brute12, Model_SubStationII, Model_MelloMicro, Model_MatrixII, Model_Leviathan8, Model_OpBoxII } },
            { "ICONIC SYNTHS (22)", {
                Model_OracleV, Model_Helios8, Model_Solstice80, Model_Aurelia106, Model_TitanXa,
                Model_MonolithD, Model_Patchwerk2600, Model_Viper20, Model_Acidline303, Model_Pulse101,
                Model_NomadII, Model_ClavierII, Model_Hexa6, Model_PageIIx, Model_Linear50,
                Model_MeridianM1, Model_VirtuosoVL1, Model_Colossus55, Model_Cobalt22, Model_PhaseZ1,
                Model_PutneyVCS3, Model_NordicLead
            } },
            { "VOCAL SYNTHS (1)", { Model_ModelV } },
            { "PHYSICAL MODELING (3)", { Model_Clav, Model_Slap, Model_Bratty } },
            { "EXPERIMENTAL SYNTHS (3)", { Model_MagneOM1, Model_ChromaPlane, Model_Cosmograph } },
            { "PERCUSSIVE SYNTHS (1)", { Model_Subharmonix } }
        };

        for (const auto& grp : groups)
        {
            synthRows.push_back({ true, -2, grp.title, {}, 0 });
            for (int m : grp.models)
            {
                const auto& prof = getSynthModelProfile(m);
                synthRows.push_back({ false, m, prof.name, prof.badgeCode, countMatchingForSynth(m) });
            }
        }
        synthListBox.updateContent();
    }

    void rebuildPresetRows()
    {
        presetRows.clear();
        const auto& all = FactoryPresets::getAll();
        const juce::String q = searchQuery.toLowerCase();

        int lastHeaderSynth = -999;
        int numInSynth = 0;

        for (int i = 0; i < static_cast<int>(all.size()); ++i)
        {
            const auto& fp = all[static_cast<size_t>(i)];
            if (fp.synthModel == Model_Vektor7) continue;
            if (selectedSynthModel >= 0 && fp.synthModel != selectedSynthModel) continue;
            if (selectedSoundType.isNotEmpty() && !fp.soundType.equalsIgnoreCase(selectedSoundType)) continue;

            if (q.isNotEmpty())
            {
                const bool match = fp.name.toLowerCase().contains(q)
                                || fp.category.toLowerCase().contains(q)
                                || fp.soundType.toLowerCase().contains(q)
                                || fp.description.toLowerCase().contains(q);
                if (!match) continue;
            }

            if (fp.synthModel != lastHeaderSynth)
            {
                lastHeaderSynth = fp.synthModel;
                numInSynth = 0;
                presetRows.push_back({ true, fp.synthModel, -1, 0 });
            }
            presetRows.push_back({ false, fp.synthModel, i, ++numInSynth });
        }

        presetListBox.updateContent();
        presetListBox.repaint();
        repaint();
    }

    void syncSynthRowSelection()
    {
        for (int i = 0; i < static_cast<int>(synthRows.size()); ++i)
        {
            if (!synthRows[static_cast<size_t>(i)].isFamilyHeader
                && synthRows[static_cast<size_t>(i)].synthModel == selectedSynthModel)
            {
                synthListBox.selectRow(i, false, true);
                synthListBox.scrollToEnsureRowIsOnscreen(i);
                break;
            }
        }
        synthListBox.repaint();
    }

    void syncListSelectionsToCurrent()
    {
        syncSynthRowSelection();
        for (int i = 0; i < static_cast<int>(presetRows.size()); ++i)
        {
            if (!presetRows[static_cast<size_t>(i)].isHeader
                && presetRows[static_cast<size_t>(i)].factoryIndex == selectedPresetIdx)
            {
                presetListBox.selectRow(i, false, true);
                presetListBox.scrollToEnsureRowIsOnscreen(i);
                break;
            }
        }
        presetListBox.repaint();
    }

    void updateFilterButtonStyles()
    {
        auto styleBtn = [](juce::TextButton& b, bool active, juce::Colour col)
        {
            b.setToggleState(active, juce::dontSendNotification);
            b.setColour(juce::TextButton::buttonColourId, active ? col.withAlpha(0.28f) : juce::Colour(0xFF151A23));
            b.setColour(juce::TextButton::textColourOffId, active ? col.brighter(0.35f) : juce::Colour(0xFFAAB6C8));
            b.repaint();
        };
        styleBtn(filterAllBtn,  selectedSoundType.isEmpty(),              LarusColors::cyan);
        styleBtn(filterBassBtn, selectedSoundType.equalsIgnoreCase("Bass"), OledPresetDisplayButton::badgeColourForType("Bass"));
        styleBtn(filterKeysBtn, selectedSoundType.equalsIgnoreCase("Keys"), OledPresetDisplayButton::badgeColourForType("Keys"));
        styleBtn(filterLeadBtn, selectedSoundType.equalsIgnoreCase("Lead"), OledPresetDisplayButton::badgeColourForType("Lead"));
        styleBtn(thisSynthBtn,  selectedSynthModel == currentHostSynthModel, LarusColors::lime);
    }

    void auditionRow(int rowIdx)
    {
        if (rowIdx < 0 || rowIdx >= static_cast<int>(presetRows.size())) return;
        const auto& r = presetRows[static_cast<size_t>(rowIdx)];
        if (r.isHeader || r.factoryIndex < 0) return;

        selectedPresetIdx = r.factoryIndex;
        currentHostSynthModel = r.synthModel;
        presetListBox.selectRow(rowIdx, false, true);
        presetListBox.repaint();
        repaint();

        if (callbacks.onPresetAudition)
            callbacks.onPresetAudition(selectedPresetIdx);
    }

    void commitSelectedPreset()
    {
        if (selectedPresetIdx >= 0 && callbacks.onPresetCommitAndClose)
            callbacks.onPresetCommitAndClose(selectedPresetIdx);
        else
            closeBrowser();
    }

    void stepSelection(int delta)
    {
        std::vector<int> validRows;
        int curPos = -1;
        for (int i = 0; i < static_cast<int>(presetRows.size()); ++i)
        {
            if (presetRows[static_cast<size_t>(i)].isHeader) continue;
            if (presetRows[static_cast<size_t>(i)].factoryIndex == selectedPresetIdx)
                curPos = static_cast<int>(validRows.size());
            validRows.push_back(i);
        }
        if (validRows.empty()) return;

        int nextPos = (curPos < 0) ? 0 : (curPos + delta + static_cast<int>(validRows.size())) % static_cast<int>(validRows.size());
        int targetRow = validRows[static_cast<size_t>(nextPos)];
        presetListBox.scrollToEnsureRowIsOnscreen(targetRow);
        auditionRow(targetRow);
    }

    Callbacks callbacks;
    SynthListModel synthListModel;
    PresetListModel presetListModel;

    juce::Rectangle<int> vaultRect, headerRect, inspectorRect;
    juce::Image vaultBgCache;

    juce::TextEditor searchEdit;
    juce::TextButton filterAllBtn, filterBassBtn, filterKeysBtn, filterLeadBtn, thisSynthBtn, closeBtn;
    juce::TextButton prevBtn, nextBtn, loadCloseBtn;
    juce::ListBox synthListBox, presetListBox;

    std::vector<SynthRackRow> synthRows;
    std::vector<PresetListRow> presetRows;

    int currentHostSynthModel = 0;
    int selectedSynthModel    = 0; // -1 = All Instruments
    int selectedPresetIdx     = 0;
    juce::String selectedSoundType;
    juce::String searchQuery;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(AnalogPresetBrowserOverlay)
};

} // namespace larus
