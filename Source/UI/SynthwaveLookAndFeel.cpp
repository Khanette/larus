#include "SynthwaveLookAndFeel.h"
#include "ArturiaButtonSprites.h"
#include "ArturiaHardwareSprites.h"
#include "../DSP/SynthModelProfiles.h"
#include <melatonin_blur/melatonin_blur.h>
#include <cmath>

namespace larus
{

namespace LarusColors
{

void applyThemePalette(LarusThemeId themeId)
{
    currentTheme       = themeId;
    isAnalogStyle      = false;
    isMatrixStyle      = false;
    isMinimalDark      = false;
    isCyberStyle       = false;
    showHardwareScrews = true;  // Every theme is a real physical hardware desktop unit!
    woodGrainCheeks    = false;
    silverKnobCap      = false;

    switch (themeId)
    {
        case LarusThemeId::Synthwave84:
            // Midnight Neon Studio Hardware: Dark mahogany-violet lacquered wood cheeks, brushed obsidian-indigo aluminum deck
            woodGrainCheeks = true;
            deskTop      = juce::Colour(0xFF100C1A);
            deskBot      = juce::Colour(0xFF06040B);
            bgDeep       = juce::Colour(0xFF140D24);
            bgPanel      = juce::Colour(0xFF1A112F);
            bgCard       = juce::Colour(0xFF22163D);
            bgInset      = juce::Colour(0xFF0B0718);
            borderDim    = juce::Colour(0xFF3E266E);
            borderGlow   = juce::Colour(0xFF7B3FD8);
            cyan         = juce::Colour(0xFF00F0FF);
            magenta      = juce::Colour(0xFFFF2A85);
            purple       = juce::Colour(0xFFC06BFF);
            amber        = juce::Colour(0xFFFFA524);
            lime         = juce::Colour(0xFF39FF9C);
            danger       = juce::Colour(0xFFFF4060);
            textMain     = juce::Colour(0xFFF6F2FF);
            textDim      = juce::Colour(0xFFA99AD0);
            headerTop    = juce::Colour(0xFF28184A);
            headerBot    = juce::Colour(0xFF130B24);
            knobSkirtTop = juce::Colour(0xFF2A1D4A);
            knobSkirtBot = juce::Colour(0xFF0C071A);
            knobCapTop   = juce::Colour(0xFF42316E);
            knobCapBot   = juce::Colour(0xFF18102E);
            keyWhiteTop  = juce::Colour(0xFFF3EEFF);
            keyWhiteBot  = juce::Colour(0xFFD8CDF0);
            keyBlackTop  = juce::Colour(0xFF241642);
            keyBlackBot  = juce::Colour(0xFF0B0617);
            woodCheekTop = juce::Colour(0xFF692B3B); // Glossy dark cherry-plum synthwave wood cheeks
            woodCheekBot = juce::Colour(0xFF2B0E18);
            keybedFelt   = juce::Colour(0xFFB5165E); // Electric magenta felt strip
            deckTop      = juce::Colour(0xFF23183D);
            deckBot      = juce::Colour(0xFF150E26);
            screwMetal   = juce::Colour(0xFF8373A8);
            chassisRim   = juce::Colour(0xFF553A8C);
            break;

        case LarusThemeId::ObsidianDark:
            // Flagship Larus Obsidian Noir Hardware: Bead-blasted stealth aluminum + machined gunmetal cheeks + spun-silver caps on studio desk!
            isMinimalDark = true;
            silverKnobCap = true;
            deskTop      = juce::Colour(0xFF282019); // Same warm dark studio oak/walnut desk as all 10 classic synths!
            deskBot      = juce::Colour(0xFF120E0B);
            bgDeep       = juce::Colour(0xFF141820);
            bgPanel      = juce::Colour(0xFF1A1F29);
            bgCard       = juce::Colour(0xFF222835);
            bgInset      = juce::Colour(0xFF0A0D12);
            borderDim    = juce::Colour(0xFF323C4E);
            borderGlow   = juce::Colour(0xFF52627E);
            cyan         = juce::Colour(0xFF38BDF8);
            magenta      = juce::Colour(0xFF818CF8);
            purple       = juce::Colour(0xFF94A3B8);
            amber        = juce::Colour(0xFFF59E0B);
            lime         = juce::Colour(0xFF34D399);
            danger       = juce::Colour(0xFFF43F5E);
            textMain     = juce::Colour(0xFFF1F5F9);
            textDim      = juce::Colour(0xFF96A4BA);
            headerTop    = juce::Colour(0xFF232A37);
            headerBot    = juce::Colour(0xFF12161E);
            knobSkirtTop = juce::Colour(0xFF2B3240);
            knobSkirtBot = juce::Colour(0xFF0C0F14);
            knobCapTop   = juce::Colour(0xFFDCE3EE); // CNC lathe-turned satin silver metal caps!
            knobCapBot   = juce::Colour(0xFF6B7586);
            keyWhiteTop  = juce::Colour(0xFFF0F4FA);
            keyWhiteBot  = juce::Colour(0xFFD1DAE6);
            keyBlackTop  = juce::Colour(0xFF222833);
            keyBlackBot  = juce::Colour(0xFF0A0D12);
            woodCheekTop = juce::Colour(0xFF424B5C); // Machined anodized gunmetal-titanium cheeks
            woodCheekBot = juce::Colour(0xFF181C24);
            keybedFelt   = juce::Colour(0xFF194569); // Deep studio sapphire velvet felt
            deckTop      = juce::Colour(0xFF1F2532);
            deckBot      = juce::Colour(0xFF131720);
            screwMetal   = juce::Colour(0xFF94A1B5);
            chassisRim   = juce::Colour(0xFF4A566B);
            break;

        case LarusThemeId::MatrixCode:
            // Military Phosphor CRT Rack Synth: Brushed black steel cheeks, tactical dark gunmetal panel, green phosphor CRT glass
            isMatrixStyle = true;
            deskTop      = juce::Colour(0xFF0A100C);
            deskBot      = juce::Colour(0xFF040705);
            bgDeep       = juce::Colour(0xFF0B140E);
            bgPanel      = juce::Colour(0xFF0F1B13);
            bgCard       = juce::Colour(0xFF142419);
            bgInset      = juce::Colour(0xFF040B06);
            borderDim    = juce::Colour(0xFF1C472B);
            borderGlow   = juce::Colour(0xFF2B8A4B);
            cyan         = juce::Colour(0xFF00FF66);
            magenta      = juce::Colour(0xFF00D68F);
            purple       = juce::Colour(0xFF4ADE80);
            amber        = juce::Colour(0xFFA3E635);
            lime         = juce::Colour(0xFFBBF7D0);
            danger       = juce::Colour(0xFFFF3B5C);
            textMain     = juce::Colour(0xFFD8FFE4);
            textDim      = juce::Colour(0xFF69B582);
            headerTop    = juce::Colour(0xFF15291C);
            headerBot    = juce::Colour(0xFF09140D);
            knobSkirtTop = juce::Colour(0xFF1C3022);
            knobSkirtBot = juce::Colour(0xFF070F0A);
            knobCapTop   = juce::Colour(0xFF284733);
            knobCapBot   = juce::Colour(0xFF0D1C12);
            keyWhiteTop  = juce::Colour(0xFFDCF8E5);
            keyWhiteBot  = juce::Colour(0xFFA9E5BE);
            keyBlackTop  = juce::Colour(0xFF142B1C);
            keyBlackBot  = juce::Colour(0xFF050E08);
            woodCheekTop = juce::Colour(0xFF25382B); // Tactical black-olive machined steel cheeks
            woodCheekBot = juce::Colour(0xFF0D1710);
            keybedFelt   = juce::Colour(0xFF0E6B33); // Emerald felt strip
            deckTop      = juce::Colour(0xFF122117);
            deckBot      = juce::Colour(0xFF0A140D);
            screwMetal   = juce::Colour(0xFF4C805E);
            chassisRim   = juce::Colour(0xFF265C38);
            break;

        case LarusThemeId::VintageAnalog:
            // Classic Arturia Prophet-5 V / Mini V / Jupiter-8 V Flagship:
            // Oiled American Walnut sculpted cheeks, warm charcoal powder-coated metal, fluted Bakelite + satin silver knobs, red velvet felt!
            isAnalogStyle   = true;
            woodGrainCheeks = true;
            silverKnobCap   = true;
            deskTop      = juce::Colour(0xFF1E1915); // Warm dark studio oak/slate desk
            deskBot      = juce::Colour(0xFF0D0B09);
            bgDeep       = juce::Colour(0xFF1E1B18);
            bgPanel      = juce::Colour(0xFF26221E);
            bgCard       = juce::Colour(0xFF2F2A25);
            bgInset      = juce::Colour(0xFF12100D);
            borderDim    = juce::Colour(0xFF4E443B);
            borderGlow   = juce::Colour(0xFF8C7964);
            cyan         = juce::Colour(0xFFF59E0B); // Warm Moog/Prophet amber LED
            magenta      = juce::Colour(0xFFEA580C); // Vintage Jupiter tangerine-red LED
            purple       = juce::Colour(0xFFD8BE92); // Brushed champagne brass
            amber        = juce::Colour(0xFFFBBF24); // VU meter gold
            lime         = juce::Colour(0xFFFDE68A); // Cream silkscreen accent
            danger       = juce::Colour(0xFFEF4444);
            textMain     = juce::Colour(0xFFF8F0E3); // Crisp cream silkscreen ink
            textDim      = juce::Colour(0xFFBBA993);
            headerTop    = juce::Colour(0xFF38312A);
            headerBot    = juce::Colour(0xFF201C18);
            knobSkirtTop = juce::Colour(0xFF332E29); // Classic black fluted Bakelite skirt
            knobSkirtBot = juce::Colour(0xFF0E0C0A);
            knobCapTop   = juce::Colour(0xFFE2D9CB); // Brushed satin aluminum top insert!
            knobCapBot   = juce::Colour(0xFF72685D);
            keyWhiteTop  = juce::Colour(0xFFFFF8E8); // Authentic warm vintage ivory keys
            keyWhiteBot  = juce::Colour(0xFFE6D6B8);
            keyBlackTop  = juce::Colour(0xFF2E2721);
            keyBlackBot  = juce::Colour(0xFF120F0C);
            woodCheekTop = juce::Colour(0xFF945229); // Rich oiled American walnut wood cheeks
            woodCheekBot = juce::Colour(0xFF44200C);
            keybedFelt   = juce::Colour(0xFF9B1C24); // Iconic Arturia / Moog crimson velvet felt strip!
            deckTop      = juce::Colour(0xFF2E2924);
            deckBot      = juce::Colour(0xFF1D1916);
            screwMetal   = juce::Colour(0xFFB09E86); // Warm satin brass/steel screws
            chassisRim   = juce::Colour(0xFF665A4D);
            break;

        case LarusThemeId::Cyberpunk:
            // Industrial Titanium & Safety-Yellow Anodized Desktop Hardware
            isCyberStyle = true;
            deskTop      = juce::Colour(0xFF11131C);
            deskBot      = juce::Colour(0xFF07080D);
            bgDeep       = juce::Colour(0xFF141724);
            bgPanel      = juce::Colour(0xFF1A1E30);
            bgCard       = juce::Colour(0xFF21263B);
            bgInset      = juce::Colour(0xFF0A0C15);
            borderDim    = juce::Colour(0xFF3B4163);
            borderGlow   = juce::Colour(0xFFCFC015);
            cyan         = juce::Colour(0xFFFCEE0A);
            magenta      = juce::Colour(0xFFFF2A6D);
            purple       = juce::Colour(0xFF05D9E8);
            amber        = juce::Colour(0xFFFF7A00);
            lime         = juce::Colour(0xFF00FF9F);
            danger       = juce::Colour(0xFFFF1E56);
            textMain     = juce::Colour(0xFFFCFCE8);
            textDim      = juce::Colour(0xFFA2ABC9);
            headerTop    = juce::Colour(0xFF252A42);
            headerBot    = juce::Colour(0xFF121524);
            knobSkirtTop = juce::Colour(0xFF2D334F);
            knobSkirtBot = juce::Colour(0xFF0D0F1B);
            knobCapTop   = juce::Colour(0xFF4A5175);
            knobCapBot   = juce::Colour(0xFF1A1E30);
            keyWhiteTop  = juce::Colour(0xFFF4F6FF);
            keyWhiteBot  = juce::Colour(0xFFD2DAFA);
            keyBlackTop  = juce::Colour(0xFF20243E);
            keyBlackBot  = juce::Colour(0xFF0B0D1A);
            woodCheekTop = juce::Colour(0xFFD4B516); // Industrial anodized cyber-yellow metal cheeks!
            woodCheekBot = juce::Colour(0xFF6B5808);
            keybedFelt   = juce::Colour(0xFFC47A00); // Industrial safety-amber felt
            deckTop      = juce::Colour(0xFF1E2236);
            deckBot      = juce::Colour(0xFF121524);
            screwMetal   = juce::Colour(0xFF8C94B5);
            chassisRim   = juce::Colour(0xFF5A6185);
            break;

        case LarusThemeId::CrimsonHardware:
            // Boutique Nord / Sequential Studio Hardware: Painted crimson anodized metal cheeks + charcoal deck + satin silver caps
            silverKnobCap = true;
            deskTop      = juce::Colour(0xFF151012);
            deskBot      = juce::Colour(0xFF090607);
            bgDeep       = juce::Colour(0xFF181113);
            bgPanel      = juce::Colour(0xFF21171A);
            bgCard       = juce::Colour(0xFF2A1D21);
            bgInset      = juce::Colour(0xFF0E090B);
            borderDim    = juce::Colour(0xFF522731);
            borderGlow   = juce::Colour(0xFFA82C40);
            cyan         = juce::Colour(0xFFFF3B4E);
            magenta      = juce::Colour(0xFFF8FAFC);
            purple       = juce::Colour(0xFFE11D48);
            amber        = juce::Colour(0xFFFB923C);
            lime         = juce::Colour(0xFF4ADE80);
            danger       = juce::Colour(0xFFFF2442);
            textMain     = juce::Colour(0xFFFFF5F6);
            textDim      = juce::Colour(0xFFC79CA4);
            headerTop    = juce::Colour(0xFF331B21);
            headerBot    = juce::Colour(0xFF180D10);
            knobSkirtTop = juce::Colour(0xFF2E2226);
            knobSkirtBot = juce::Colour(0xFF0F0A0C);
            knobCapTop   = juce::Colour(0xFFE0D7D9);
            knobCapBot   = juce::Colour(0xFF706064);
            keyWhiteTop  = juce::Colour(0xFFFAF7F7);
            keyWhiteBot  = juce::Colour(0xFFDFD5D7);
            keyBlackTop  = juce::Colour(0xFF26171B);
            keyBlackBot  = juce::Colour(0xFF0F080A);
            woodCheekTop = juce::Colour(0xFFC22132); // Iconic Nord painted scarlet-crimson metal side cheeks!
            woodCheekBot = juce::Colour(0xFF610E18);
            keybedFelt   = juce::Colour(0xFF9E1124); // Deep velvet scarlet felt
            deckTop      = juce::Colour(0xFF261A1E);
            deckBot      = juce::Colour(0xFF160E11);
            screwMetal   = juce::Colour(0xFFA88F95);
            chassisRim   = juce::Colour(0xFF703441);
            break;
    }
}

void applySynthHardwareOverride(int modelIdx, LarusThemeId baseTheme)
{
    applyThemePalette(baseTheme);
    activeSynthModel = juce::jlimit(0, static_cast<int>(Model_Count) - 1, modelIdx);
    if (activeSynthModel == 0)
        return; // Larus Default uses the full user-chosen Larus Theme!

    const auto& prof = getSynthModelProfile(activeSynthModel);
    const juce::Colour pri(prof.accentPrimary);
    const juce::Colour sec(prof.accentSecondary);
    const juce::Colour faceTop(prof.faceplateTop);
    const juce::Colour faceBot(prof.faceplateBot);

    // Classic hardware units ALWAYS render with authentic studio hardware chrome (never neon/matrix tint)
    isAnalogStyle   = true;
    isMatrixStyle   = false;
    isMinimalDark   = false;
    isCyberStyle    = false;
    silverKnobCap   = true;

    // Authentic cabinet side cheeks: oiled walnut/mahogany for wood synths, machined aluminum/steel for metal synths!
    woodGrainCheeks = (activeSynthModel == Model_OracleV
                    || activeSynthModel == Model_Solstice80
                    || activeSynthModel == Model_Aurelia106
                    || activeSynthModel == Model_TitanXa
                    || activeSynthModel == Model_MonolithD
                    || activeSynthModel == Model_ModelV);
    woodCheekTop = juce::Colour(prof.sideCheekHi);
    woodCheekBot = juce::Colour(prof.sideCheekLo);

    // Warm dark oak/walnut studio tabletop behind every physical hardware instrument
    deskTop = juce::Colour(0xFF282019);
    deskBot = juce::Colour(0xFF120E0B);

    // Neutral satin machined hardware bridge chrome derived harmoniously from each instrument's metalwork!
    if (activeSynthModel == Model_Acidline303)
    {
        // Roland TB-303: Brushed anodized silver-slate upper studio bridge & dark graphite recesses
        headerTop  = juce::Colour(0xFF2B3038);
        headerBot  = juce::Colour(0xFF191C22);
        deckTop    = juce::Colour(0xFF252A32);
        deckBot    = juce::Colour(0xFF16191F);
        bgDeep     = juce::Colour(0xFF16191F);
        bgPanel    = juce::Colour(0xFF1E2229);
        bgCard     = juce::Colour(0xFF2B3039);
        bgInset    = juce::Colour(0xFF0E1014);
        borderDim  = juce::Colour(0xFF3E4552);
        borderGlow = juce::Colour(0xFF6B7485);
        chassisRim = juce::Colour(0xFF626A78);
        screwMetal = juce::Colour(0xFFC2CAD6);
        keybedFelt = juce::Colour(0xFF2B3038);
    }
    else if (activeSynthModel == Model_OracleV || activeSynthModel == Model_Solstice80
          || activeSynthModel == Model_MonolithD || activeSynthModel == Model_ModelV
          || activeSynthModel == Model_VirtuosoVL1 || activeSynthModel == Model_Colossus55)
    {
        // Walnut/rosewood-cabinet synths (Prophet-5, CS-80, Minimoog, Model V): Warm satin anodized bronze-charcoal bridge
        headerTop  = juce::Colour(0xFF24211E);
        headerBot  = juce::Colour(0xFF141210);
        deckTop    = juce::Colour(0xFF211E1B);
        deckBot    = juce::Colour(0xFF13110F);
        bgDeep     = juce::Colour(0xFF13110F);
        bgPanel    = juce::Colour(0xFF1C1916);
        bgCard     = juce::Colour(0xFF282420);
        bgInset    = juce::Colour(0xFF0C0B0A);
        borderDim  = juce::Colour(0xFF3F3831);
        borderGlow = juce::Colour(0xFF6B5E50);
        chassisRim = juce::Colour(0xFF544B42);
        screwMetal = juce::Colour(0xFFACA090);
        keybedFelt = juce::Colour(0xFF8E1820);
    }
    else if (activeSynthModel == Model_TitanXa || activeSynthModel == Model_Cobalt22 || activeSynthModel == Model_PhaseZ1)
    {
        // Oberheim OB-Xa: Deep obsidian-slate studio chrome with royal cobalt velvet felt!
        headerTop  = juce::Colour(0xFF1C2029);
        headerBot  = juce::Colour(0xFF0E1117);
        deckTop    = juce::Colour(0xFF181C24);
        deckBot    = juce::Colour(0xFF0D1016);
        bgDeep     = juce::Colour(0xFF0E1117);
        bgPanel    = juce::Colour(0xFF151922);
        bgCard     = juce::Colour(0xFF202633);
        bgInset    = juce::Colour(0xFF090B0F);
        borderDim  = juce::Colour(0xFF2D384D);
        borderGlow = juce::Colour(0xFF47608C);
        chassisRim = juce::Colour(0xFF3E4D69);
        screwMetal = juce::Colour(0xFFA2AFC4);
        keybedFelt = juce::Colour(0xFF163A70);
    }
    else if (activeSynthModel == Model_HyperTwin)
    {
        // UDO Super Gemini: Satin anodized architectural aluminum bridge + warm vermilion-orange modern studio accents!
        headerTop  = juce::Colour(0xFF282B31);
        headerBot  = juce::Colour(0xFF191B20);
        deckTop    = juce::Colour(0xFF23262C);
        deckBot    = juce::Colour(0xFF15171C);
        bgDeep     = juce::Colour(0xFF15171C);
        bgPanel    = juce::Colour(0xFF1D2026);
        bgCard     = juce::Colour(0xFF292D35);
        bgInset    = juce::Colour(0xFF0E1014);
        borderDim  = juce::Colour(0xFF3F4550);
        borderGlow = juce::Colour(0xFFE84E24);
        chassisRim = juce::Colour(0xFF5A616E);
        screwMetal = juce::Colour(0xFFD2D6DC);
        keybedFelt = juce::Colour(0xFFB83416); // Signature vermilion-red velvet felt above keybed!
    }
    else if (activeSynthModel == Model_Slap)
    {
        // Slap (3D Real-Time Physical Modeling Slap Bass): Satin Dark Gunmetal Steel, Warm Walnut Cheeks & 1980s P31 Green-Phosphor CRT Bridge!
        headerTop  = juce::Colour(0xFF212427);
        headerBot  = juce::Colour(0xFF121417);
        deckTop    = juce::Colour(0xFF1B1E21);
        deckBot    = juce::Colour(0xFF0E1012);
        bgDeep     = juce::Colour(0xFF0D0F11);
        bgPanel    = juce::Colour(0xFF171A1D);
        bgCard     = juce::Colour(0xFF23272C);
        bgInset    = juce::Colour(0xFF070A09);
        borderDim  = juce::Colour(0xFF3A4145);
        borderGlow = juce::Colour(0xFF34F58C); // Classic 1980s P31 CRT phosphor green!
        chassisRim = juce::Colour(0xFF6B533B); // Warm walnut/bronze accent rim!
        screwMetal = juce::Colour(0xFFD2D5D8);
        keybedFelt = juce::Colour(0xFF6E1A1E); // Studio bass-case deep burgundy velvet felt!
    }
    else if (activeSynthModel == Model_Bratty)
    {
        // Bratty (BR-1 Modern Physical Modeling Brass & Woodwind Workstation): Matte Obsidian-Graphite, Titanium & Champagne Gold/Cyan LED!
        headerTop  = juce::Colour(0xFF1A1F2B);
        headerBot  = juce::Colour(0xFF0E1118);
        deckTop    = juce::Colour(0xFF151922);
        deckBot    = juce::Colour(0xFF0B0E14);
        bgDeep     = juce::Colour(0xFF0B0D13);
        bgPanel    = juce::Colour(0xFF131720);
        bgCard     = juce::Colour(0xFF1D2330);
        bgInset    = juce::Colour(0xFF06090F);
        borderDim  = juce::Colour(0xFF2D3648);
        borderGlow = juce::Colour(0xFFE8BE6A); // Satin champagne-gold modern brass LED accent!
        chassisRim = juce::Colour(0xFF434E64); // Anodized brushed titanium rim!
        screwMetal = juce::Colour(0xFFD8DEE8);
        keybedFelt = juce::Colour(0xFF1B3A4B); // Deep modern sapphire-slate keybed felt!
    }
    else if (activeSynthModel == Model_Clav)
    {
        // Clav (1971 Hohner Clavinet D6): Warm American Walnut, Pebbled Black Tolex, Vintage Ivory & Burnt Amber Studio Bridge!
        headerTop  = juce::Colour(0xFF231D18);
        headerBot  = juce::Colour(0xFF14100D);
        deckTop    = juce::Colour(0xFF1E1915);
        deckBot    = juce::Colour(0xFF110E0B);
        bgDeep     = juce::Colour(0xFF110E0B);
        bgPanel    = juce::Colour(0xFF1B1612);
        bgCard     = juce::Colour(0xFF28211B);
        bgInset    = juce::Colour(0xFF0A0807);
        borderDim  = juce::Colour(0xFF4A3D31);
        borderGlow = juce::Colour(0xFFE69A3A); // Warm vintage amber funk lamp glow!
        chassisRim = juce::Colour(0xFF725F4D);
        screwMetal = juce::Colour(0xFFD8D0C2);
        keybedFelt = juce::Colour(0xFF8C181C); // Classic 1971 West German Hohner crimson keybed felt!
    }
    else if (activeSynthModel == Model_TitanX8)
    {
        // Titan X8 (2022 Oberheim OB-X8): Matte Obsidian Steel, Cool Slate-Blue-Grey Module Plates, Walnut Cheeks & Crimson Red LEDs!
        headerTop  = juce::Colour(0xFF1D2127);
        headerBot  = juce::Colour(0xFF101317);
        deckTop    = juce::Colour(0xFF171A20);
        deckBot    = juce::Colour(0xFF0C0E12);
        bgDeep     = juce::Colour(0xFF0C0E12);
        bgPanel    = juce::Colour(0xFF161A20);
        bgCard     = juce::Colour(0xFF222730);
        bgInset    = juce::Colour(0xFF080A0D);
        borderDim  = juce::Colour(0xFF39424E);
        borderGlow = juce::Colour(0xFFE63936); // Signature Oberheim crimson-red LED glow!
        chassisRim = juce::Colour(0xFF8E9AA8); // Cool slate-blue-grey OB-X8 module rim!
        screwMetal = juce::Colour(0xFFD0D6DE);
        keybedFelt = juce::Colour(0xFF7C1418); // Classic Oberheim deep burgundy keybed felt!
    }
    else if (activeSynthModel == Model_GrandM)
    {
        // Grand M (2018 Moog Grandmother): Matte Jet-Black Steel Chassis, Iconic Color-Blocked Bauhaus Modules (Yellow / Powder-Blue / Acid-Green / Hot-Pink)!
        headerTop  = juce::Colour(0xFF1D2026);
        headerBot  = juce::Colour(0xFF101216);
        deckTop    = juce::Colour(0xFF15171B);
        deckBot    = juce::Colour(0xFF0B0D10);
        bgDeep     = juce::Colour(0xFF0B0D10);
        bgPanel    = juce::Colour(0xFF14161A);
        bgCard     = juce::Colour(0xFF1F232A);
        bgInset    = juce::Colour(0xFF08090C);
        borderDim  = juce::Colour(0xFF343A44);
        borderGlow = juce::Colour(0xFF7EBBE6); // Iconic Grandmother powder-blue ribbon accent!
        chassisRim = juce::Colour(0xFF7AD138); // Signature lime-green ladder filter rim!
        screwMetal = juce::Colour(0xFFD8DCE2);
        keybedFelt = juce::Colour(0xFF181A1E); // Clean matte-black Fatar keybed felt like the real Grandmother!
    }
    else if (activeSynthModel == Model_Brute12)
    {
        // Brute 12 (2024 Arturia PolyBrute 12): Warm Champagne-Cream Aluminum, Oiled Walnut Cheeks, Chocolate-Brown Steiner & Deep-Teal Ladder Accents!
        headerTop  = juce::Colour(0xFF28231E);
        headerBot  = juce::Colour(0xFF171411);
        deckTop    = juce::Colour(0xFF201C18);
        deckBot    = juce::Colour(0xFF12100E);
        bgDeep     = juce::Colour(0xFF12100E);
        bgPanel    = juce::Colour(0xFF1E1A16);
        bgCard     = juce::Colour(0xFF2B2520);
        bgInset    = juce::Colour(0xFF0C0A09);
        borderDim  = juce::Colour(0xFF4A4138);
        borderGlow = juce::Colour(0xFF3BA8A0); // Signature PolyBrute 12 teal-turquoise LED glow!
        chassisRim = juce::Colour(0xFFDFD5C3); // Champagne-cream anodized aluminum rim!
        screwMetal = juce::Colour(0xFFDAD2C5);
        keybedFelt = juce::Colour(0xFF5A3722); // Warm walnut-brown FullTouch keybed ribbon accent!
    }
    else
    {
        // Japanese / Modular aluminum & black-steel classics (Jupiter-8, Juno-106, ARP 2600, MS-20, SH-101, Meridian M1)
        // Light-faceplate instruments (Velotron D4, Chroma Plane, Putney VCS3, Page IIx) use dark machined charcoal headers
        // so the top LARUS toolbar title & controls always maintain high legibility!
        const bool darkHeader = prof.isLightFace
                             || (activeSynthModel == Model_Patchwerk2600 || activeSynthModel == Model_Viper20 || activeSynthModel == Model_MeridianM1);
        headerTop  = darkHeader ? juce::Colour(0xFF1E2025) : faceTop.darker(0.18f);
        headerBot  = darkHeader ? juce::Colour(0xFF111216) : faceBot.darker(0.28f);
        deckTop    = darkHeader ? juce::Colour(0xFF191B20) : faceTop.darker(0.22f);
        deckBot    = darkHeader ? juce::Colour(0xFF0F1014) : faceBot.darker(0.32f);
        bgDeep     = juce::Colour(0xFF101217);
        bgPanel    = juce::Colour(0xFF181B22);
        bgCard     = juce::Colour(0xFF242832);
        bgInset    = juce::Colour(0xFF0B0D11);
        borderDim  = juce::Colour(0xFF383E4A);
        borderGlow = juce::Colour(0xFF5A6375);
        chassisRim = juce::Colour(0xFF4F5766);
        screwMetal = juce::Colour(0xFFA8B0BC);
        keybedFelt = (activeSynthModel == Model_Patchwerk2600 || activeSynthModel == Model_Viper20 || activeSynthModel == Model_MeridianM1)
                                ? juce::Colour(0xFF2A1818)
                                : (activeSynthModel == Model_Pulse101 ? juce::Colour(0xFF8C1D24) : juce::Colour(0xFF8E1A22));
    }

    // Active Instrument Signature LED Accents (drives OLED scope, combo arrows, active tab LEDs, Pitch/Mod wheels!)
    cyan     = pri;
    magenta  = sec;
    purple   = pri.interpolatedWith(juce::Colour(0xFFE6ECF5), 0.35f);
    amber    = pri.interpolatedWith(juce::Colour(0xFFFFB830), 0.45f);
    lime     = juce::Colour(0xFF4ADE80);
    textMain = juce::Colour(0xFFF2F5FA);
    textDim  = juce::Colour(0xFF9EA6B4);

    knobSkirtTop = juce::Colour(0xFF2D3139);
    knobSkirtBot = juce::Colour(0xFF0B0D10);
    knobCapTop   = juce::Colour(0xFFE5EAF0);
    knobCapBot   = juce::Colour(0xFF7B8390);
    keyWhiteTop  = (activeSynthModel == Model_OracleV || activeSynthModel == Model_MonolithD || activeSynthModel == Model_Solstice80)
                    ? juce::Colour(0xFFFFF8E8) : juce::Colour(0xFFF6F8FC);
    keyWhiteBot  = (activeSynthModel == Model_OracleV || activeSynthModel == Model_MonolithD || activeSynthModel == Model_Solstice80)
                    ? juce::Colour(0xFFE5D4B6) : juce::Colour(0xFFD8DEE8);
    keyBlackTop  = juce::Colour(0xFF262930);
    keyBlackBot  = juce::Colour(0xFF0C0E12);
}

static juce::File getThemePrefFile()
{
    auto dir = juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory).getChildFile("Larus");
    dir.createDirectory();
    return dir.getChildFile("ui_theme.json");
}

void saveThemePreference(LarusThemeId themeId)
{
    auto* obj = new juce::DynamicObject();
    obj->setProperty("themeId", static_cast<int>(themeId));
    getThemePrefFile().replaceWithText(juce::JSON::toString(juce::var(obj), true));
}

LarusThemeId loadThemePreference()
{
    // Larus Default is permanently styled in flagship Obsidian Dark hardware; each classic synth brings its own authentic hardware look!
    return LarusThemeId::ObsidianDark;
}

} // namespace LarusColors

SynthwaveLookAndFeel::SynthwaveLookAndFeel()
{
    LarusColors::applyThemePalette(LarusColors::currentTheme);
    syncJuceColours();
}

void SynthwaveLookAndFeel::applyTheme(LarusThemeId themeId)
{
    LarusColors::applySynthHardwareOverride(LarusColors::activeSynthModel, themeId);
    syncJuceColours();
}

void SynthwaveLookAndFeel::applySynthHardwareTheme(int modelIdx, LarusThemeId baseTheme)
{
    LarusColors::applySynthHardwareOverride(modelIdx, baseTheme);
    syncJuceColours();
}

void SynthwaveLookAndFeel::syncJuceColours()
{
    setColour(juce::ResizableWindow::backgroundColourId, LarusColors::deskBot);
    setColour(juce::Label::textColourId, LarusColors::textMain);
    setColour(juce::Slider::rotarySliderFillColourId, LarusColors::cyan);
    setColour(juce::Slider::rotarySliderOutlineColourId, LarusColors::borderDim);
    setColour(juce::Slider::thumbColourId, LarusColors::cyan);
    setColour(juce::Slider::trackColourId, LarusColors::magenta);
    setColour(juce::Slider::textBoxTextColourId, LarusColors::textMain);
    setColour(juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);

    setColour(juce::ComboBox::backgroundColourId, LarusColors::bgInset);
    setColour(juce::ComboBox::textColourId, LarusColors::textMain);
    setColour(juce::ComboBox::outlineColourId, LarusColors::borderGlow);
    setColour(juce::ComboBox::arrowColourId, LarusColors::cyan);

    setColour(juce::PopupMenu::backgroundColourId, LarusColors::bgPanel);
    setColour(juce::PopupMenu::textColourId, LarusColors::textMain);
    setColour(juce::PopupMenu::highlightedBackgroundColourId, LarusColors::cyan.withAlpha(0.28f));
    setColour(juce::PopupMenu::highlightedTextColourId, juce::Colours::white);

    setColour(juce::TextButton::buttonColourId, LarusColors::bgCard);
    setColour(juce::TextButton::buttonOnColourId, LarusColors::cyan);
    setColour(juce::TextButton::textColourOffId, LarusColors::textMain);
    // Hardware toggle tabs & backlit switches always sit on dark satin metal/silicone -> always crisp luminous white!
    setColour(juce::TextButton::textColourOnId, juce::Colour(0xFFFFFCF5));

    setColour(juce::TextEditor::backgroundColourId, LarusColors::bgInset);
    setColour(juce::TextEditor::textColourId, LarusColors::textMain);
    setColour(juce::TextEditor::outlineColourId, LarusColors::borderGlow);
    setColour(juce::TextEditor::focusedOutlineColourId, LarusColors::cyan);
    setColour(juce::TextEditor::highlightColourId, LarusColors::cyan.withAlpha(0.35f));
    setColour(juce::CaretComponent::caretColourId, LarusColors::cyan);
}

void SynthwaveLookAndFeel::drawHardwareScrew(juce::Graphics& g, float cx, float cy, float r)
{
    ArturiaHardwareSprites::drawScrew(g, cx, cy, r);
}

void SynthwaveLookAndFeel::drawThemeBackground(juce::Graphics& g, juce::Rectangle<float> bounds)
{
    const float w = bounds.getWidth();
    const float h = bounds.getHeight();
    const float padX   = static_cast<float>(LarusColors::kDeskPadX);
    const float padTop = static_cast<float>(LarusColors::kDeskPadTop);
    const float padBot = static_cast<float>(LarusColors::kDeskPadBot);
    const float cheekW = static_cast<float>(LarusColors::kCheekWidth);

    // Clean full-bleed hardware chassis when outer desk/side-cheek frame is disabled (each synth owns its own 3D cabinet!)
    if constexpr (LarusColors::kCheekWidth == 0 && LarusColors::kDeskPadX == 0)
    {
        (void) padX; (void) padTop; (void) padBot; (void) cheekW;
        juce::ColourGradient deckG(LarusColors::deckTop, bounds.getTopLeft(),
                                   LarusColors::deckBot, bounds.getBottomLeft(), false);
        g.setGradientFill(deckG);
        g.fillRect(bounds);

        juce::ColourGradient overheadSheen(juce::Colours::white.withAlpha(0.04f), w * 0.5f, 0.0f,
                                           juce::Colours::transparentBlack, w * 0.5f, h * 0.65f, true);
        g.setGradientFill(overheadSheen);
        g.fillRect(bounds);
        return;
    }

    // 1. PHOTOREALISTIC WARM STUDIO WOODEN DESK SURFACE (overhead studio lamp + natural oak/walnut planks!)
    juce::ColourGradient deskG(LarusColors::deskTop.brighter(0.14f), w * 0.5f, 0.0f,
                               LarusColors::deskBot.darker(0.25f),   w * 0.5f, h, false);
    g.setGradientFill(deskG);
    g.fillRect(bounds);

    // Overhead studio desk softbox pool (subtle depth vignette so the desk feels physically lit!)
    juce::ColourGradient deskSpot(juce::Colours::white.withAlpha(0.055f), w * 0.5f, h * 0.15f,
                                  juce::Colours::black.withAlpha(0.35f),  w * 0.5f, h * 0.98f, true);
    g.setGradientFill(deskSpot);
    g.fillRect(bounds);

    // Organic horizontal studio tabletop woodgrain & subtle plank seams
    for (int y = 2; y < static_cast<int>(h); y += 3)
    {
        float alpha = ((y * 13) % 7 == 0) ? 0.040f : 0.016f;
        g.setColour(((y * 7) % 5 == 0) ? juce::Colours::black.withAlpha(alpha * 1.4f) : juce::Colours::white.withAlpha(alpha));
        g.drawHorizontalLine(y, 0.0f, w);
    }
    // Two subtle horizontal studio desk plank join lines visible in the margins
    g.setColour(juce::Colours::black.withAlpha(0.32f));
    g.drawHorizontalLine(static_cast<int>(h * 0.34f), 0.0f, w);
    g.drawHorizontalLine(static_cast<int>(h * 0.72f), 0.0f, w);

    auto synthOuter = juce::Rectangle<float>(padX, padTop, w - padX * 2.0f, h - padTop - padBot);

    // 2. DEEP SIMD-ACCELERATED GROUNDED PERSPECTIVE CAST SHADOW ON THE STUDIO DESK (Sudara melatonin_blur)!
    {
        juce::Path chassisPath;
        chassisPath.addRoundedRectangle(synthOuter, 7.0f);
        melatonin::DropShadow deskShadow({
            { juce::Colours::black.withAlpha(0.72f), 22, { 0, 12 }, 2 },
            { juce::Colours::black.withAlpha(0.86f),  6, { 0,  3 }, 1 }
        });
        deskShadow.render(g, chassisPath);
    }

    // 3. MAIN METAL HARDWARE CHASSIS DECK (between left & right sculpted side cheeks)
    auto deckRect = juce::Rectangle<float>(padX + cheekW - 2.0f, padTop + 1.0f,
                                           synthOuter.getWidth() - cheekW * 2.0f + 4.0f,
                                           synthOuter.getHeight() - 2.0f);
    juce::ColourGradient deckG(LarusColors::deckTop, deckRect.getTopLeft(),
                               LarusColors::deckBot, deckRect.getBottomLeft(), false);
    g.setGradientFill(deckG);
    g.fillRect(deckRect);

    // Realistic brushed anodized aluminum micro-grain + overhead softbox studio sheen across the entire metal chassis
    juce::ColourGradient overheadSheen(juce::Colours::white.withAlpha(0.045f), deckRect.getCentreX(), deckRect.getY(),
                                       juce::Colours::transparentBlack, deckRect.getCentreX(), deckRect.getCentreY() + 80.0f, true);
    g.setGradientFill(overheadSheen);
    g.fillRect(deckRect);

    for (int y = static_cast<int>(deckRect.getY()) + 2; y < static_cast<int>(deckRect.getBottom()) - 2; y += 3)
    {
        float a = ((y * 19) % 7 == 0) ? 0.032f : 0.014f;
        g.setColour(juce::Colours::white.withAlpha(a));
        g.drawHorizontalLine(y, deckRect.getX(), deckRect.getRight());
    }

    // Theme-specific subtle faceplate etching (Matrix scanlines / Cyber tech grid)
    if (LarusColors::isMatrixStyle)
    {
        g.setColour(LarusColors::cyan.withAlpha(0.03f));
        for (int y = static_cast<int>(deckRect.getY()); y < static_cast<int>(deckRect.getBottom()); y += 4)
            g.drawHorizontalLine(y, deckRect.getX(), deckRect.getRight());
    }
    else if (LarusColors::isCyberStyle)
    {
        g.setColour(LarusColors::purple.withAlpha(0.028f));
        for (int x = -static_cast<int>(h); x < static_cast<int>(w); x += 52)
            g.drawLine(static_cast<float>(x), deckRect.getY(), static_cast<float>(x) + h, deckRect.getBottom(), 1.0f);
    }

    // Physical top & bottom 3D beveled metal chassis lips
    g.setColour(juce::Colours::white.withAlpha(0.18f));
    g.drawHorizontalLine(static_cast<int>(deckRect.getY()), deckRect.getX(), deckRect.getRight());
    g.setColour(LarusColors::chassisRim);
    g.drawHorizontalLine(static_cast<int>(deckRect.getY()) + 1, deckRect.getX(), deckRect.getRight());

    // Bottom 3D front steel chassis bevel chin (sits physically on the studio desk right under the keyboard!)
    auto frontChin = juce::Rectangle<float>(deckRect.getX(), deckRect.getBottom() - 9.0f, deckRect.getWidth(), 9.0f);
    juce::ColourGradient chinG(LarusColors::chassisRim.brighter(0.18f), frontChin.getTopLeft(),
                               juce::Colours::black.withAlpha(0.95f), frontChin.getBottomLeft(), false);
    chinG.addColour(0.32, LarusColors::deckTop.darker(0.18f));
    g.setGradientFill(chinG);
    g.fillRect(frontChin);
    g.setColour(juce::Colours::white.withAlpha(0.24f));
    g.drawHorizontalLine(static_cast<int>(frontChin.getY()), frontChin.getX(), frontChin.getRight());
    g.setColour(juce::Colours::black.withAlpha(0.75f));
    g.drawHorizontalLine(static_cast<int>(frontChin.getBottom()) - 1, frontChin.getX(), frontChin.getRight());

    // 4. 3D SCULPTED HARDWARE SIDE CHEEKS (Arturia Walnut Wood / Brushed Metal / Nord Crimson / Cyber Titanium!)
    auto drawSculptedCheek = [&](juce::Rectangle<float> r, bool isLeft)
    {
        // Outer rounded 3D block
        juce::ColourGradient bodyG(
            LarusColors::woodCheekTop.brighter(isLeft ? 0.14f : 0.04f), r.getTopLeft(),
            LarusColors::woodCheekBot.darker(isLeft ? 0.05f : 0.16f), r.getBottomRight(), false);
        g.setGradientFill(bodyG);
        g.fillRoundedRectangle(r, 5.0f);

        // Top-to-bottom 3D light sheen across sculpted cheek crown + sloped 3D top/bottom beveled end-caps!
        auto crown = r.reduced(3.0f, 3.0f);
        juce::ColourGradient crownG(juce::Colours::white.withAlpha(0.18f), crown.getTopLeft(),
                                    juce::Colours::black.withAlpha(0.30f), crown.getBottomLeft(), false);
        g.setGradientFill(crownG);
        g.fillRoundedRectangle(crown, 3.0f);

        // 3D beveled top slope cap catching overhead studio light & bottom bevel facet
        juce::ColourGradient topCap(juce::Colours::white.withAlpha(0.28f), r.getTopLeft(),
                                    juce::Colours::transparentBlack, juce::Point<float>(r.getX(), r.getY() + 10.0f), false);
        g.setGradientFill(topCap);
        g.fillRoundedRectangle(r.withHeight(10.0f), 4.0f);
        juce::ColourGradient botCap(juce::Colours::transparentBlack, juce::Point<float>(r.getX(), r.getBottom() - 12.0f),
                                    juce::Colours::black.withAlpha(0.42f), r.getBottomLeft(), false);
        g.setGradientFill(botCap);
        g.fillRoundedRectangle(r.withTop(r.getBottom() - 12.0f), 4.0f);

        if (LarusColors::woodGrainCheeks)
        {
            // Realistic oiled walnut / mahogany vertical woodgrain figure!
            for (int i = 0; i < 6; ++i)
            {
                float gx = r.getX() + 3.0f + static_cast<float>(i) * (r.getWidth() - 6.0f) / 5.5f;
                juce::Path grain;
                grain.startNewSubPath(gx, r.getY() + 3.0f);
                for (float gy = r.getY() + 28.0f; gy < r.getBottom() - 3.0f; gy += 28.0f)
                {
                    float wave = std::sin(gy * 0.025f + static_cast<float>(i) * 1.4f) * 1.5f;
                    grain.lineTo(gx + wave, gy);
                }
                g.setColour(juce::Colours::black.withAlpha((i % 2 == 0) ? 0.24f : 0.13f));
                g.strokePath(grain, juce::PathStrokeType(1.1f));
            }
        }
        else
        {
            // Anodized brushed aluminum / steel cheek micro-brushing + vertical studio specular highlight band!
            juce::ColourGradient metalSheen(juce::Colours::transparentBlack, r.getX(), 0.0f,
                                            juce::Colours::white.withAlpha(0.16f), r.getCentreX() - 2.0f, 0.0f, false);
            metalSheen.addColour(0.75, juce::Colours::black.withAlpha(0.18f));
            g.setGradientFill(metalSheen);
            g.fillRoundedRectangle(crown, 2.5f);

            g.setColour(juce::Colours::white.withAlpha(0.07f));
            for (float y = r.getY() + 4.0f; y < r.getBottom() - 4.0f; y += 3.0f)
                g.drawHorizontalLine(static_cast<int>(y), r.getX() + 2.0f, r.getRight() - 2.0f);
        }

        // 3D Chamfered outer rim catchlight & inner recess shadow onto faceplate
        if (isLeft)
        {
            g.setColour(juce::Colours::white.withAlpha(0.25f));
            g.drawLine(r.getX() + 1.5f, r.getY() + 4.0f, r.getX() + 1.5f, r.getBottom() - 4.0f, 1.4f);
            // Ambient occlusion shadow cast onto the faceplate to the right
            juce::ColourGradient ao(juce::Colours::black.withAlpha(0.68f), r.getRight(), 0.0f,
                                    juce::Colours::transparentBlack, r.getRight() + 7.0f, 0.0f, false);
            g.setGradientFill(ao);
            g.fillRect(r.getRight(), r.getY() + 2.0f, 7.0f, r.getHeight() - 4.0f);
        }
        else
        {
            g.setColour(juce::Colours::black.withAlpha(0.45f));
            g.drawLine(r.getRight() - 1.5f, r.getY() + 4.0f, r.getRight() - 1.5f, r.getBottom() - 4.0f, 1.4f);
            // Inner bevel catchlight & ambient occlusion shadow to the left
            juce::ColourGradient ao(juce::Colours::transparentBlack, r.getX() - 7.0f, 0.0f,
                                    juce::Colours::black.withAlpha(0.62f), r.getX(), 0.0f, false);
            g.setGradientFill(ao);
            g.fillRect(r.getX() - 7.0f, r.getY() + 2.0f, 7.0f, r.getHeight() - 4.0f);
        }

        // Outer bevel outline & hardware mounting bolts on top/bottom of side cheeks
        g.setColour(juce::Colours::black.withAlpha(0.55f));
        g.drawRoundedRectangle(r, 5.0f, 1.1f);
        drawHardwareScrew(g, r.getCentreX(), r.getY() + 14.0f, 3.3f);
        drawHardwareScrew(g, r.getCentreX(), r.getBottom() - 14.0f, 3.3f);
    };

    drawSculptedCheek(juce::Rectangle<float>(padX, padTop, cheekW, synthOuter.getHeight()), true);
    drawSculptedCheek(juce::Rectangle<float>(w - padX - cheekW, padTop, cheekW, synthOuter.getHeight()), false);
}

void SynthwaveLookAndFeel::drawModuleCard(juce::Graphics& g, juce::Rectangle<float> bounds,
                                          juce::Colour accent, bool /*is3D*/,
                                          const juce::String& title)
{
    auto b = bounds.reduced(1.5f);
    float corner = LarusColors::isMatrixStyle ? 3.5f : (LarusColors::isCyberStyle ? 4.5f : 6.0f);

    // 1. Physical recessed faceplate bay SIMD drop shadow (Sudara melatonin_blur — cached once per card!)
    juce::Path cardPath;
    cardPath.addRoundedRectangle(b, corner);
    melatonin::DropShadow cardDrop(juce::Colours::black.withAlpha(0.62f), 6, { 0, 2 }, 0);
    cardDrop.render(g, cardPath);

    // 2. Brushed anodized module faceplate surface
    juce::ColourGradient grad(LarusColors::bgCard.brighter(0.04f), b.getTopLeft(),
                              LarusColors::bgPanel.darker(0.08f), b.getBottomLeft(), false);
    g.setGradientFill(grad);
    g.fillPath(cardPath);

    // Subtle machined inner bevel shadow (recessed hardware depth!)
    melatonin::InnerShadow cardInset(juce::Colours::black.withAlpha(0.34f), 4, { 0, 1 }, 0);
    cardInset.render(g, cardPath);

    // Subtle horizontal brushed-aluminum micro-sheen inside module bay
    g.setColour(juce::Colours::white.withAlpha(0.018f));
    for (int y = static_cast<int>(b.getY()) + 4; y < static_cast<int>(b.getBottom()) - 3; y += 4)
        g.drawHorizontalLine(y, b.getX() + 3.0f, b.getRight() - 3.0f);

    // 3D beveled metallic edge (top catchlight, bottom deep shade)
    g.setColour(juce::Colours::white.withAlpha(0.11f));
    g.drawHorizontalLine(static_cast<int>(b.getY() + 1.0f), b.getX() + corner, b.getRight() - corner);
    g.setColour(juce::Colours::black.withAlpha(0.42f));
    g.drawHorizontalLine(static_cast<int>(b.getBottom() - 1.0f), b.getX() + corner, b.getRight() - corner);

    // 3. Hardware silkscreen accent rail along top of module bay
    float railMargin = (b.getWidth() > 110.0f) ? 18.0f : 10.0f;
    if (LarusColors::isAnalogStyle || LarusColors::isMinimalDark)
    {
        g.setColour(accent.withAlpha(0.75f));
        g.fillRoundedRectangle(b.getX() + railMargin, b.getY() + 2.2f, b.getWidth() - railMargin * 2.0f, 2.0f, 1.0f);
        g.setColour(LarusColors::borderGlow.withAlpha(0.55f));
        g.drawRoundedRectangle(b, corner, 1.15f);
    }
    else
    {
        g.setColour(accent.withAlpha(0.22f));
        g.fillRoundedRectangle(b.getX() + railMargin - 3.0f, b.getY() + 1.0f, b.getWidth() - (railMargin - 3.0f) * 2.0f, 4.5f, 2.0f);
        g.setColour(accent.withAlpha(0.88f));
        g.fillRoundedRectangle(b.getX() + railMargin, b.getY() + 2.0f, b.getWidth() - railMargin * 2.0f, 2.0f, 1.0f);
        g.setColour(accent.withAlpha(0.42f));
        g.drawRoundedRectangle(b, corner, 1.15f);
    }

    // 4. Machined corner screws on every hardware module bay!
    if (LarusColors::showHardwareScrews && b.getWidth() > 95.0f && b.getHeight() > 70.0f)
    {
        drawHardwareScrew(g, b.getX() + 7.5f, b.getY() + 7.5f, 2.7f);
        drawHardwareScrew(g, b.getRight() - 7.5f, b.getY() + 7.5f, 2.7f);
        drawHardwareScrew(g, b.getX() + 7.5f, b.getBottom() - 7.5f, 2.7f);
        drawHardwareScrew(g, b.getRight() - 7.5f, b.getBottom() - 7.5f, 2.7f);
    }

    if (title.isNotEmpty())
    {
        auto titleRect = bounds.reduced(16.0f, 5.0f).removeFromTop(16.0f);
        // Tiny engraved hardware LED dot next to silkscreen title
        g.setColour(accent.withAlpha(0.85f));
        g.fillEllipse(titleRect.getX(), titleRect.getCentreY() - 2.5f, 5.0f, 5.0f);
        g.setColour(LarusColors::isAnalogStyle ? LarusColors::textMain : accent);
        g.setFont(juce::FontOptions(10.8f, juce::Font::bold));
        g.drawText(title, titleRect.withTrimmedLeft(9.0f), juce::Justification::centredLeft);
    }
}

void SynthwaveLookAndFeel::drawScreenBezel(juce::Graphics& g, juce::Rectangle<float> b,
                                           juce::Colour accent, bool /*is3D*/)
{
    float corner = LarusColors::isMatrixStyle ? 3.0f : 5.5f;

    // Deep recessed physical OLED glass bezel (dark top/left inner shadow, bright bottom bezel catchlight)
    g.setColour(juce::Colours::black.withAlpha(0.75f));
    g.drawRoundedRectangle(b.reduced(0.8f), corner, 2.0f);

    // Subtle angled glass reflection sheen across upper portion of OLED glass
    juce::Path gloss;
    gloss.addRoundedRectangle(b.getX() + 2.0f, b.getY() + 2.0f, b.getWidth() - 4.0f, std::min(15.0f, b.getHeight() * 0.25f), corner * 0.5f);
    juce::ColourGradient glG(juce::Colours::white.withAlpha(0.085f), b.getTopLeft(),
                             juce::Colours::transparentBlack, juce::Point<float>(b.getX(), b.getY() + 18.0f), false);
    g.setGradientFill(glG);
    g.fillPath(gloss);

    // Crisp metal outer bezel lip
    g.setColour(LarusColors::chassisRim.withAlpha(0.75f));
    g.drawRoundedRectangle(b, corner, 1.1f);
    g.setColour(accent.withAlpha(0.32f));
    g.drawRoundedRectangle(b.reduced(1.4f), corner * 0.8f, 0.9f);
}

static juce::Colour resolveSliderAccent(juce::Slider& slider)
{
    if (slider.getProperties().contains("larusRole"))
        return LarusColors::forRoleInt(static_cast<int>(slider.getProperties()["larusRole"]));
    return slider.findColour(juce::Slider::rotarySliderFillColourId);
}

void SynthwaveLookAndFeel::drawRotarySlider(juce::Graphics& g, int x, int y, int width, int height,
                                            float sliderPos, float rotaryStartAngle,
                                            float rotaryEndAngle, juce::Slider& slider)
{
    auto bounds = juce::Rectangle<float>(static_cast<float>(x), static_cast<float>(y),
                                         static_cast<float>(width), static_cast<float>(height)).reduced(2.0f);
    float radius = std::min(bounds.getWidth(), bounds.getHeight()) * 0.5f;
    auto centre = bounds.getCentre();
    float angle = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);

    auto accent = resolveSliderAccent(slider);
    if (!slider.isEnabled()) accent = accent.withAlpha(0.30f);

    float arcRadius = radius - 2.4f;

    // 1. Etched Silkscreen Calibration Tick Ring around the faceplate collar (Arturia Prophet/Mini V style!)
    if (radius >= 15.5f)
    {
        g.setColour(LarusColors::textDim.withAlpha(LarusColors::isAnalogStyle ? 0.52f : 0.32f));
        for (int t = 0; t <= 10; ++t)
        {
            float ta = rotaryStartAngle + (static_cast<float>(t) / 10.0f) * (rotaryEndAngle - rotaryStartAngle) - juce::MathConstants<float>::halfPi;
            float rIn  = arcRadius + 0.4f;
            float rOut = arcRadius + ((t == 0 || t == 5 || t == 10) ? 2.8f : 1.7f);
            g.drawLine(centre.x + std::cos(ta) * rIn, centre.y + std::sin(ta) * rIn,
                       centre.x + std::cos(ta) * rOut, centre.y + std::sin(ta) * rOut,
                       (t == 0 || t == 5 || t == 10) ? 1.15f : 0.85f);
        }
    }

    // 2. Recessed LED collar groove
    juce::Path bgArc;
    bgArc.addCentredArc(centre.x, centre.y, arcRadius, arcRadius, 0.0f, rotaryStartAngle, rotaryEndAngle, true);
    g.setColour(juce::Colours::black.withAlpha(0.62f));
    g.strokePath(bgArc, juce::PathStrokeType(3.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    // 3. Illuminated LED value collar (supports bipolar knobs)
    float startA = rotaryStartAngle;
    if (slider.getMinimum() < 0.0 && slider.getMaximum() > 0.0)
        startA = rotaryStartAngle + static_cast<float>(-slider.getMinimum() / (slider.getMaximum() - slider.getMinimum())) * (rotaryEndAngle - rotaryStartAngle);

    if (std::abs(angle - startA) > 0.01f)
    {
        juce::Path valArc;
        valArc.addCentredArc(centre.x, centre.y, arcRadius, arcRadius, 0.0f,
                             std::min(startA, angle), std::max(startA, angle), true);
        g.setColour(accent.withAlpha(0.24f));
        g.strokePath(valArc, juce::PathStrokeType(5.8f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setColour(accent);
        g.strokePath(valArc, juce::PathStrokeType(2.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

    // 4. Real Blender 4.3 Cycles OptiX 31-Frame Ray-Traced 3D Machined Hardware Knob!
    const float skirtR = radius * 0.78f;
    using Hw = ArturiaHardwareSprites;
    const auto kid = LarusColors::silverKnobCap ? Hw::KnobMoog : Hw::KnobLarusDark;
    Hw::drawKnob(g, centre.x, centre.y, skirtR * 2.0f, kid, sliderPos, 1.22f);

    // Hover highlight ring around anodized rim
    if (slider.isMouseOverOrDragging())
    {
        g.setColour(accent.withAlpha(0.75f));
        g.drawEllipse(centre.x - skirtR, centre.y - skirtR, skirtR * 2.0f, skirtR * 2.0f, 1.15f);
    }

    // Precision luminous accent pointer bar inlaid into obsidian titanium cap (KnobLarusDark)
    if (!LarusColors::silverKnobCap)
    {
        juce::Path pointer;
        const float pLen = skirtR * 0.58f;
        pointer.addRoundedRectangle(-1.35f, -skirtR * 0.76f, 2.7f, pLen, 1.0f);
        pointer.applyTransform(juce::AffineTransform::rotation(angle).translated(centre.x, centre.y));
        g.setColour(juce::Colours::black.withAlpha(0.65f));
        g.strokePath(pointer, juce::PathStrokeType(1.3f));
        g.setColour(accent.brighter(0.35f));
        g.fillPath(pointer);
    }
}

void SynthwaveLookAndFeel::drawLinearSlider(juce::Graphics& g, int x, int y, int width, int height,
                                            float sliderPos, float /*minSliderPos*/, float /*maxSliderPos*/,
                                            juce::Slider::SliderStyle /*style*/, juce::Slider& slider)
{
    auto bounds = juce::Rectangle<float>(static_cast<float>(x), static_cast<float>(y),
                                         static_cast<float>(width), static_cast<float>(height));
    auto track = bounds.withSizeKeepingCentre(bounds.getWidth() - 12.0f, 6.0f);

    // Recessed fader slot
    g.setColour(juce::Colours::black.withAlpha(0.75f));
    g.fillRoundedRectangle(track, 3.0f);
    g.setColour(LarusColors::chassisRim.withAlpha(0.55f));
    g.drawRoundedRectangle(track, 3.0f, 0.9f);

    auto accent = LarusColors::cyan;
    float center = track.getX();
    if (slider.getMinimum() < 0.0 && slider.getMaximum() > 0.0)
        center = track.getCentreX();

    float clampedPos = juce::jlimit(track.getX(), track.getRight(), sliderPos);
    float left = std::min(center, clampedPos);
    float right = std::max(center, clampedPos);

    if (right - left > 1.0f)
    {
        auto fillRect = juce::Rectangle<float>(left, track.getY() + 1.0f, right - left, track.getHeight() - 2.0f);
        auto col = (clampedPos < center) ? LarusColors::magenta : accent;
        g.setColour(col);
        g.fillRoundedRectangle(fillRect, 2.0f);
    }

    // Real Blender 4.3 Cycles 3D sculpted horizontal fader cap + accent indicator line!
    auto cap = juce::Rectangle<float>(clampedPos - 6.5f, track.getCentreY() - 8.0f, 13.0f, 16.0f);
    ArturiaHardwareSprites::drawHorizFader(g, cap);
    g.setColour(accent);
    g.fillRect(clampedPos - 0.9f, cap.getY() + 2.5f, 1.8f, cap.getHeight() - 5.0f);
}

void SynthwaveLookAndFeel::drawToggleButton(juce::Graphics& g, juce::ToggleButton& button,
                                            bool isHighlighted, bool isDown)
{
    auto bounds = button.getLocalBounds().toFloat().reduced(1.0f);
    bool on = button.getToggleState();

    juce::Colour accent = LarusColors::cyan;
    if (button.getProperties().contains("larusRole"))
        accent = LarusColors::forRoleInt(static_cast<int>(button.getProperties()["larusRole"]));
    else
    {
        auto c = button.findColour(juce::ToggleButton::tickColourId);
        if (!c.isTransparent()) accent = c;
    }

    float corner = LarusColors::isMatrixStyle ? 2.5f : 4.5f;

    // Physical cutout bezel shadow
    g.setColour(juce::Colours::black.withAlpha(0.75f));
    g.fillRoundedRectangle(bounds.expanded(0.5f), corner);

    // Tactile 3D push-switch cap
    auto cap = bounds.reduced(0.8f);
    if (isDown) cap = cap.translated(0.0f, 0.8f);

    auto topCol = on ? LarusColors::bgCard.interpolatedWith(accent, 0.28f)
                     : (isHighlighted ? LarusColors::bgCard.brighter(0.12f) : LarusColors::bgCard);
    auto botCol = on ? LarusColors::bgInset.interpolatedWith(accent, 0.16f) : LarusColors::bgInset;
    juce::ColourGradient capG(topCol, cap.getTopLeft(), botCol, cap.getBottomLeft(), false);
    g.setGradientFill(capG);
    g.fillRoundedRectangle(cap, corner);

    // 3D top specular lip
    g.setColour(juce::Colours::white.withAlpha(on ? 0.22f : 0.12f));
    g.drawHorizontalLine(static_cast<int>(cap.getY() + 0.8f), cap.getX() + 3.0f, cap.getRight() - 3.0f);

    g.setColour(on ? accent.withAlpha(0.85f) : (isHighlighted ? LarusColors::borderGlow : LarusColors::borderDim));
    g.drawRoundedRectangle(cap, corner, on ? 1.25f : 0.95f);

    juce::String txt = button.getButtonText();
    if (txt.isNotEmpty())
    {
        // Embedded physical hardware jewel LED!
        float ledR = 3.1f;
        float ledX = cap.getX() + 8.5f;
        float ledY = cap.getCentreY();
        g.setColour(juce::Colours::black.withAlpha(0.8f));
        g.fillEllipse(ledX - ledR - 0.8f, ledY - ledR - 0.8f, (ledR + 0.8f) * 2.0f, (ledR + 0.8f) * 2.0f);
        if (on)
        {
            g.setColour(accent.withAlpha(0.42f));
            g.fillEllipse(ledX - ledR * 2.2f, ledY - ledR * 2.2f, ledR * 4.4f, ledR * 4.4f);
            g.setColour(accent.brighter(0.45f));
            g.fillEllipse(ledX - ledR, ledY - ledR, ledR * 2.0f, ledR * 2.0f);
            g.setColour(juce::Colours::white.withAlpha(0.8f));
            g.fillEllipse(ledX - 1.1f, ledY - 1.5f, 2.0f, 1.8f);
        }
        else
        {
            g.setColour(accent.withAlpha(0.18f));
            g.fillEllipse(ledX - ledR, ledY - ledR, ledR * 2.0f, ledR * 2.0f);
        }

        g.setColour(on ? LarusColors::textMain : LarusColors::textDim);
        g.setFont(juce::FontOptions(10.5f, juce::Font::bold));
        g.drawText(txt, cap.withTrimmedLeft(15.0f).withTrimmedRight(3.0f), juce::Justification::centred);
    }
    else
    {
        float ledR = 3.8f;
        g.setColour(on ? accent : LarusColors::borderDim);
        g.fillEllipse(cap.getCentreX() - ledR, cap.getCentreY() - ledR, ledR * 2.0f, ledR * 2.0f);
    }
}

void SynthwaveLookAndFeel::drawButtonBackground(juce::Graphics& g, juce::Button& button,
                                                const juce::Colour& /*backgroundColour*/,
                                                bool isHighlighted, bool isDown)
{
    auto bounds = button.getLocalBounds().toFloat().reduced(1.0f);
    bool toggled = button.getToggleState();
    const bool isHwTab    = static_cast<bool>(button.getProperties().getWithDefault("larusHardwareTab", false));
    const bool isMicroChip = static_cast<bool>(button.getProperties().getWithDefault("larusMicroChip", false));
    float corner = isHwTab ? 3.0f : (isMicroChip ? 3.0f : (LarusColors::isMatrixStyle ? 3.0f : 4.0f));

    if (isHwTab)
    {
        // Flush Arturia / SSL-style machined hardware bank selector switch with glowing 3D miniature LED pip!
        auto cap = isDown ? bounds.translated(0.0f, 0.6f) : bounds;
        juce::Colour topC = toggled ? LarusColors::bgCard.interpolatedWith(LarusColors::cyan, 0.22f)
                                    : (isHighlighted ? LarusColors::bgCard.brighter(0.10f) : LarusColors::bgPanel);
        juce::Colour botC = toggled ? LarusColors::bgInset.interpolatedWith(LarusColors::cyan, 0.10f)
                                    : LarusColors::bgInset;
        juce::ColourGradient tg(topC, cap.getTopLeft(), botC, cap.getBottomLeft(), false);
        g.setGradientFill(tg);
        g.fillRoundedRectangle(cap, corner);

        // Crisp metallic top edge catchlight
        g.setColour(juce::Colours::white.withAlpha(toggled ? 0.22f : 0.10f));
        g.drawHorizontalLine(static_cast<int>(cap.getY()) + 1, cap.getX() + 2.0f, cap.getRight() - 2.0f);

        // Active glowing top LED strip + recessed 3D indicator dome LED on left!
        if (toggled)
        {
            g.setColour(LarusColors::cyan);
            g.fillRoundedRectangle(cap.getX() + 18.0f, cap.getY() + 1.0f, cap.getWidth() - 36.0f, 2.0f, 1.0f);
        }
        const float lx = cap.getX() + 12.0f, ly = cap.getCentreY(), lr = 3.2f;
        g.setColour(juce::Colours::black.withAlpha(0.85f));
        g.fillEllipse(lx - lr - 1.0f, ly - lr - 1.0f, (lr + 1.0f) * 2.0f, (lr + 1.0f) * 2.0f);
        if (toggled)
        {
            g.setColour(LarusColors::cyan.withAlpha(0.45f));
            g.fillEllipse(lx - lr * 2.2f, ly - lr * 2.2f, lr * 4.4f, lr * 4.4f);
            g.setColour(LarusColors::cyan.brighter(0.45f));
            g.fillEllipse(lx - lr, ly - lr, lr * 2.0f, lr * 2.0f);
            g.setColour(juce::Colours::white.withAlpha(0.85f));
            g.fillEllipse(lx - 1.0f, ly - 1.3f, 1.8f, 1.5f);
        }
        else
        {
            g.setColour(LarusColors::borderDim.withAlpha(0.65f));
            g.fillEllipse(lx - lr, ly - lr, lr * 2.0f, lr * 2.0f);
        }

        g.setColour(toggled ? LarusColors::cyan.withAlpha(0.85f) : (isHighlighted ? LarusColors::borderGlow : LarusColors::borderDim.withAlpha(0.85f)));
        g.drawRoundedRectangle(cap, corner, toggled ? 1.15f : 0.9f);
        return;
    }

    if (isMicroChip)
    {
        using Spr = ArturiaButtonSprites;
        Spr::drawWide3Slice(g, bounds, (isDown || toggled) ? Spr::WideDarkOn : Spr::WideDarkOff, isHighlighted);
        return;
    }

    bool hasActionRole = button.getProperties().contains("larusActionRole");
    juce::Colour actionCol = hasActionRole
        ? LarusColors::forRoleInt(static_cast<int>(button.getProperties()["larusActionRole"]))
        : LarusColors::bgCard;

    // Real Blender 4.3 Cycles OptiX Ray-Traced 3D Molded Console Keycap + Precision Top LED Light-Pipe!
    using Spr = ArturiaButtonSprites;
    const auto sprId = (isDown || toggled) ? Spr::WideDarkOn : Spr::WideDarkOff;
    Spr::drawWide3Slice(g, bounds, sprId, isHighlighted);

    if (toggled || hasActionRole)
    {
        const juce::Colour ledCol = hasActionRole ? actionCol : LarusColors::cyan;
        const float slitW = std::max(8.0f, bounds.getWidth() * 0.46f);
        const float slitX = bounds.getCentreX() - slitW * 0.5f;
        const float slitY = bounds.getY() + (isDown ? 3.2f : 2.6f);
        g.setColour(ledCol.withAlpha(toggled ? 0.55f : 0.30f));
        g.fillRoundedRectangle(slitX - 1.5f, slitY - 0.8f, slitW + 3.0f, 3.0f, 1.4f);
        g.setColour(ledCol.brighter(toggled ? 0.45f : 0.15f).withAlpha(toggled ? 0.98f : 0.85f));
        g.fillRoundedRectangle(slitX, slitY, slitW, 1.5f, 0.75f);
    }
}

void SynthwaveLookAndFeel::drawButtonText(juce::Graphics& g, juce::TextButton& button,
                                          bool isHighlighted, bool isDown)
{
    const bool isHwTab     = static_cast<bool>(button.getProperties().getWithDefault("larusHardwareTab", false));
    const bool isMicroChip = static_cast<bool>(button.getProperties().getWithDefault("larusMicroChip", false));
    const bool toggled     = button.getToggleState();

    float fontSize = isMicroChip ? 11.2f : (isHwTab ? 13.0f : std::min(13.5f, static_cast<float>(button.getHeight()) * 0.54f));
    g.setFont(juce::FontOptions(fontSize, juce::Font::bold));

    auto textArea = button.getLocalBounds().toFloat().reduced(isHwTab ? 6.0f : 3.0f, 1.0f);
    if (isHwTab) textArea = textArea.withTrimmedLeft(15.0f); // Clear of glowing 3D left LED dome!
    if (isDown)  textArea = textArea.translated(0.0f, 0.7f);

    juce::Colour textCol = toggled ? juce::Colour(0xFFFFFCF5)
                                   : (isHighlighted ? juce::Colours::white : LarusColors::textMain.withAlpha(isMicroChip ? 0.88f : 0.96f));
    if (!button.isEnabled())
        textCol = textCol.withAlpha(0.42f);

    // Subtle 1px engraved shadow beneath hardware legend for crisp studio legibility!
    g.setColour(juce::Colours::black.withAlpha(0.72f));
    g.drawFittedText(button.getButtonText(), textArea.translated(0.0f, 1.0f).toNearestInt(), juce::Justification::centred, 1);
    g.setColour(textCol);
    g.drawFittedText(button.getButtonText(), textArea.toNearestInt(), juce::Justification::centred, 1);
}

void SynthwaveLookAndFeel::drawComboBox(juce::Graphics& g, int width, int height, bool /*isButtonDown*/,
                                        int /*buttonX*/, int /*buttonY*/, int /*buttonW*/, int /*buttonH*/,
                                        juce::ComboBox& box)
{
    auto bounds = juce::Rectangle<float>(0.0f, 0.0f, static_cast<float>(width), static_cast<float>(height)).reduced(0.5f);
    float corner = 3.0f;

    // 1. Recessed Machined Metal OLED Window Frame (deep sunken bezel!)
    g.setColour(juce::Colour(0xFF040507));
    g.fillRoundedRectangle(bounds, corner);

    // Smoked OLED glass cavity
    auto glass = bounds.reduced(1.2f);
    juce::ColourGradient oledG(juce::Colour(0xFF06080C), glass.getTopLeft(),
                               LarusColors::bgInset.brighter(0.05f), glass.getBottomLeft(), false);
    g.setGradientFill(oledG);
    g.fillRoundedRectangle(glass, corner * 0.7f);

    // Subtle OLED dot-matrix horizontal micro-scanlines
    g.setColour(LarusColors::cyan.withAlpha(0.032f));
    for (int y = 3; y < height - 2; y += 2)
        g.drawHorizontalLine(y, glass.getX() + 2.0f, glass.getRight() - 18.0f);

    // Subtle angled smoked-glass reflection sheen across upper third!
    juce::ColourGradient glare(juce::Colours::white.withAlpha(0.075f), glass.getTopLeft(),
                               juce::Colours::transparentBlack, juce::Point<float>(glass.getX(), glass.getY() + glass.getHeight() * 0.48f), false);
    g.setGradientFill(glare);
    g.fillRoundedRectangle(glass.withHeight(glass.getHeight() * 0.46f), corner * 0.5f);

    // Right-side machined hardware stepper compartment (replaces generic web dropdown chevron!)
    auto stepBox = glass.withLeft(glass.getRight() - 17.0f);
    juce::ColourGradient sbG(LarusColors::bgCard.brighter(0.08f), stepBox.getTopLeft(),
                             LarusColors::bgInset, stepBox.getBottomLeft(), false);
    g.setGradientFill(sbG);
    g.fillRect(stepBox);
    g.setColour(juce::Colours::black.withAlpha(0.75f));
    g.drawVerticalLine(static_cast<int>(stepBox.getX()), stepBox.getY(), stepBox.getBottom());

    float cx = stepBox.getCentreX();
    float cy = stepBox.getCentreY();
    juce::Path tri;
    tri.addTriangle(cx - 3.4f, cy - 1.5f, cx + 3.4f, cy - 1.5f, cx, cy + 3.0f);
    g.setColour(box.isMouseOver() ? LarusColors::cyan.brighter(0.3f) : LarusColors::cyan.withAlpha(0.88f));
    g.fillPath(tri);

    // Outer recessed bezel border + crisp bottom metallic catchlight lip
    g.setColour(box.isMouseOver() ? LarusColors::cyan.withAlpha(0.85f) : LarusColors::chassisRim.withAlpha(0.68f));
    g.drawRoundedRectangle(bounds, corner, 0.95f);
    g.setColour(juce::Colours::white.withAlpha(0.14f));
    g.drawHorizontalLine(static_cast<int>(bounds.getBottom()), bounds.getX() + 2.0f, bounds.getRight() - 2.0f);
}

juce::Font SynthwaveLookAndFeel::getComboBoxFont(juce::ComboBox& box)
{
    const float h = static_cast<float>(box.getHeight());
    return juce::Font(juce::FontOptions(juce::jlimit(11.5f, 14.5f, h * 0.54f)));
}

void SynthwaveLookAndFeel::drawPopupMenuBackground(juce::Graphics& g, int width, int height)
{
    g.fillAll(LarusColors::bgPanel);
    g.setColour(LarusColors::borderGlow);
    g.drawRect(0, 0, width, height, 1);
}

void SynthwaveLookAndFeel::fillTextEditorBackground(juce::Graphics& g, int width, int height, juce::TextEditor& ed)
{
    auto b = juce::Rectangle<float>(0.0f, 0.0f, static_cast<float>(width), static_cast<float>(height));
    const float corner = 3.0f;

    // Deep sunken smoked-glass OLED Terminal Window built into the hardware faceplate!
    g.setColour(juce::Colour(0xFF040507));
    g.fillRoundedRectangle(b, corner);

    auto glass = b.reduced(1.2f);
    juce::ColourGradient oledG(juce::Colour(0xFF06080C), glass.getTopLeft(),
                               LarusColors::bgInset.brighter(0.04f), glass.getBottomLeft(), false);
    g.setGradientFill(oledG);
    g.fillRoundedRectangle(glass, corner * 0.7f);

    // Ultra-fine OLED phosphor scanlines
    g.setColour(LarusColors::cyan.withAlpha(ed.hasKeyboardFocus(true) ? 0.055f : 0.028f));
    for (int y = 3; y < height - 2; y += 2)
        g.drawHorizontalLine(y, glass.getX() + 2.0f, glass.getRight() - 2.0f);

    // Subtle top smoked-glass reflection glare + inner sunken top/left recess shadow
    float sheenH = std::min(12.0f, glass.getHeight() * 0.42f);
    juce::ColourGradient glare(juce::Colours::white.withAlpha(0.068f), glass.getTopLeft(),
                               juce::Colours::transparentBlack, juce::Point<float>(glass.getX(), glass.getY() + sheenH), false);
    g.setGradientFill(glare);
    g.fillRoundedRectangle(glass.withHeight(sheenH), corner * 0.5f);

    g.setColour(juce::Colours::black.withAlpha(0.65f));
    g.drawHorizontalLine(static_cast<int>(glass.getY()), glass.getX() + 1.0f, glass.getRight() - 1.0f);
    g.drawVerticalLine(static_cast<int>(glass.getX()), glass.getY() + 1.0f, glass.getBottom() - 1.0f);
}

void SynthwaveLookAndFeel::drawTextEditorOutline(juce::Graphics& g, int width, int height, juce::TextEditor& ed)
{
    auto b = juce::Rectangle<float>(0.5f, 0.5f, static_cast<float>(width) - 1.0f, static_cast<float>(height) - 1.0f);
    const float corner = 3.0f;
    const bool focused = ed.hasKeyboardFocus(true);

    // Machined bezel frame + subtle bottom metal edge catchlight (makes glass look sunken into the chassis!)
    g.setColour(focused ? LarusColors::cyan.withAlpha(0.92f) : LarusColors::chassisRim.withAlpha(0.65f));
    g.drawRoundedRectangle(b, corner, focused ? 1.25f : 0.95f);
    g.setColour(juce::Colours::white.withAlpha(focused ? 0.20f : 0.14f));
    g.drawHorizontalLine(height - 1, 3.0f, static_cast<float>(width) - 3.0f);
}

} // namespace larus
