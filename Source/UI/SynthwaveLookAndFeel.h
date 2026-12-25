#pragma once
#include <juce_gui_basics/juce_gui_basics.h>

namespace larus
{

enum class LarusThemeId
{
    Synthwave84 = 0,
    ObsidianDark,
    MatrixCode,
    VintageAnalog,
    Cyberpunk,
    CrimsonHardware
};

enum class AccentRole
{
    Primary = 0,
    Secondary,
    Tertiary,
    Warm,
    Highlight
};

inline juce::StringArray getThemeNames()
{
    return {
        "Synthwave 84",
        "Obsidian Noir",
        "Matrix CRT",
        "Vintage Analog",
        "Cyberpunk Titanium",
        "Crimson Studio"
    };
}

namespace LarusColors
{
    // Shared physical hardware console geometry (Arturia desktop synth sitting physically on a wooden studio desk!)
    inline constexpr int kDeskPadX    = 16;  // Visible warm oak/walnut studio desk reveal left/right
    inline constexpr int kDeskPadTop  = 10;  // Studio desk reveal above top metal rail
    inline constexpr int kDeskPadBot  = 18;  // Grounded studio desk & deep 3D cast drop shadow below keybed
    inline constexpr int kCheekWidth  = 24;  // 3D sculpted wood/anodized hardware side cheeks
    inline constexpr int kChassisInsetL = kDeskPadX + kCheekWidth;
    inline constexpr int kChassisInsetR = kDeskPadX + kCheekWidth;

    // Dynamic live theme palette
    inline juce::Colour bgDeep        { 0xFF1A1714 };
    inline juce::Colour bgPanel       { 0xFF231F1B };
    inline juce::Colour bgCard        { 0xFF2B2622 };
    inline juce::Colour bgInset       { 0xFF12100E };
    inline juce::Colour borderDim     { 0xFF473E35 };
    inline juce::Colour borderGlow    { 0xFF7D6B57 };

    inline juce::Colour cyan          { 0xFFF59E0B }; // Primary LED/Silkscreen
    inline juce::Colour magenta       { 0xFFEA580C }; // Secondary LED
    inline juce::Colour purple        { 0xFFD6B98C }; // Tertiary / Brass
    inline juce::Colour amber         { 0xFFFBBF24 }; // Warm LED
    inline juce::Colour lime          { 0xFFFDE68A }; // Highlight LED
    inline juce::Colour danger        { 0xFFEF4444 };

    inline juce::Colour textMain      { 0xFFF7EFE2 };
    inline juce::Colour textDim       { 0xFFB8A892 };

    // Arturia-style 3D Physical Hardware Materials & Studio Desk Surface
    inline juce::Colour deskTop       { 0xFF14110F };
    inline juce::Colour deskBot       { 0xFF0A0807 };
    inline juce::Colour headerTop     { 0xFF332D27 };
    inline juce::Colour headerBot     { 0xFF1D1916 };
    inline juce::Colour knobCapTop    { 0xFFDCD3C5 };
    inline juce::Colour knobCapBot    { 0xFF6B6156 };
    inline juce::Colour knobSkirtTop  { 0xFF2F2A25 };
    inline juce::Colour knobSkirtBot  { 0xFF0E0C0A };
    inline juce::Colour keyWhiteTop   { 0xFFFDF6E3 };
    inline juce::Colour keyWhiteBot   { 0xFFE5D6B7 };
    inline juce::Colour keyBlackTop   { 0xFF2B241E };
    inline juce::Colour keyBlackBot   { 0xFF100D0A };
    inline juce::Colour woodCheekTop  { 0xFF8B4D28 };
    inline juce::Colour woodCheekBot  { 0xFF3F1D0C };
    inline juce::Colour keybedFelt    { 0xFF8E1B24 }; // Classic red velvet keybed felt strip!
    inline juce::Colour deckTop       { 0xFF2E2924 };
    inline juce::Colour deckBot       { 0xFF1C1815 };
    inline juce::Colour screwMetal    { 0xFF9C8D7B };
    inline juce::Colour chassisRim    { 0xFF5A5046 };

    inline LarusThemeId currentTheme  = LarusThemeId::ObsidianDark;
    inline int activeSynthModel       = 0;
    inline bool isAnalogStyle         = false;
    inline bool isMatrixStyle         = false;
    inline bool isMinimalDark         = true;
    inline bool isCyberStyle          = false;
    inline bool showHardwareScrews    = true;
    inline bool woodGrainCheeks       = false;
    inline bool silverKnobCap         = true;

    inline juce::Colour forRole(AccentRole role) noexcept
    {
        switch (role)
        {
            case AccentRole::Primary:   return cyan;
            case AccentRole::Secondary: return magenta;
            case AccentRole::Tertiary:  return purple;
            case AccentRole::Warm:      return amber;
            case AccentRole::Highlight: return lime;
        }
        return cyan;
    }

    inline juce::Colour forRoleInt(int roleIdx) noexcept
    {
        return forRole(static_cast<AccentRole>(juce::jlimit(0, 4, roleIdx)));
    }

    inline void tagAccentRole(juce::Component& c, AccentRole role)
    {
        c.getProperties().set("larusRole", static_cast<int>(role));
    }

    inline AccentRole guessRoleFromColour(juce::Colour c) noexcept
    {
        if (c == magenta) return AccentRole::Secondary;
        if (c == purple)  return AccentRole::Tertiary;
        if (c == amber)   return AccentRole::Warm;
        if (c == lime)    return AccentRole::Highlight;
        return AccentRole::Primary;
    }

    void applyThemePalette(LarusThemeId themeId);
    void applySynthHardwareOverride(int modelIdx, LarusThemeId baseTheme);
    void saveThemePreference(LarusThemeId themeId);
    LarusThemeId loadThemePreference();
}

class SynthwaveLookAndFeel : public juce::LookAndFeel_V4
{
public:
    SynthwaveLookAndFeel();

    void applyTheme(LarusThemeId themeId);
    void applySynthHardwareTheme(int modelIdx, LarusThemeId baseTheme);
    LarusThemeId getTheme() const noexcept { return LarusColors::currentTheme; }

    // Always false for legacy flat-vs-3D branches (hardware 3D styling is now native & unified!)
    static bool is3DActive(const juce::Component&) noexcept { return false; }

    // Arturia-style 3D hardware chassis, desk surface, wood/metal cheeks, recessed modules & OLED bezels
    static void drawThemeBackground(juce::Graphics& g, juce::Rectangle<float> bounds);
    static void drawModuleCard(juce::Graphics& g, juce::Rectangle<float> bounds,
                               juce::Colour accent, bool is3D = false,
                               const juce::String& title = {});
    static void drawScreenBezel(juce::Graphics& g, juce::Rectangle<float> bounds,
                                juce::Colour accent, bool is3D = false);
    static void drawHardwareScrew(juce::Graphics& g, float cx, float cy, float radius = 3.2f);

    void drawRotarySlider(juce::Graphics& g, int x, int y, int width, int height,
                          float sliderPosProportional, float rotaryStartAngle,
                          float rotaryEndAngle, juce::Slider& slider) override;

    void drawLinearSlider(juce::Graphics& g, int x, int y, int width, int height,
                          float sliderPos, float minSliderPos, float maxSliderPos,
                          juce::Slider::SliderStyle style, juce::Slider& slider) override;

    void drawToggleButton(juce::Graphics& g, juce::ToggleButton& button,
                          bool shouldDrawButtonAsHighlighted, bool shouldDrawButtonAsDown) override;

    void drawButtonBackground(juce::Graphics& g, juce::Button& button,
                              const juce::Colour& backgroundColour,
                              bool shouldDrawButtonAsHighlighted, bool shouldDrawButtonAsDown) override;

    void drawButtonText(juce::Graphics& g, juce::TextButton& button,
                        bool shouldDrawButtonAsHighlighted, bool shouldDrawButtonAsDown) override;

    void drawComboBox(juce::Graphics& g, int width, int height, bool isButtonDown,
                      int buttonX, int buttonY, int buttonW, int buttonH,
                      juce::ComboBox& box) override;

    void drawPopupMenuBackground(juce::Graphics& g, int width, int height) override;

    void fillTextEditorBackground(juce::Graphics& g, int width, int height, juce::TextEditor& ed) override;
    void drawTextEditorOutline(juce::Graphics& g, int width, int height, juce::TextEditor& ed) override;

private:
    void syncJuceColours();
};

} // namespace larus
