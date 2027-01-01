#pragma once
#include "Parameters.h"
#include <juce_graphics/juce_graphics.h>
#include <array>
#include <map>

namespace larus
{

// Official 1983 Yamaha DX7 YM21280 OPS 32-Algorithm Hardware ROM (Service Manual p.16)
// Single source of truth shared by LarusSynthEngine (DSP) & ClassicSynthDeck (LCD + 32-Alg Chart)!
struct Dx7AlgorithmDef
{
    uint8_t carrierMask; // bit k (0..5) = OP(k+1) outputs to BA9221 DAC
    uint8_t modMask[6];  // modMask[k]: bit m (m > k) = OP(m+1) phase-modulates OP(k+1)
    uint8_t fbSrc;       // 0..5: Feedback source operator (OP1..OP6)
    uint8_t fbDst;       // 0..5: Feedback destination operator (multi-op loops on Alg #4 & #6!)
};

inline const Dx7AlgorithmDef& getDx7AlgorithmDef(int alg1to32) noexcept
{
    static constexpr Dx7AlgorithmDef kAlg32[32] = {
        { 0x05, {0x02,0x00,0x08,0x10,0x20,0x00}, 5, 5 }, // #1:  6->5->4->3, 2->1 (FB6)
        { 0x05, {0x02,0x00,0x08,0x10,0x20,0x00}, 1, 1 }, // #2:  6->5->4->3, 2->1 (FB2)
        { 0x09, {0x02,0x04,0x00,0x10,0x20,0x00}, 5, 5 }, // #3:  6->5->4, 3->2->1 (FB6)
        { 0x09, {0x02,0x04,0x00,0x10,0x20,0x00}, 3, 5 }, // #4:  6->5->4, 3->2->1 (3-Op Loop 4->6!)
        { 0x15, {0x02,0x00,0x08,0x00,0x20,0x00}, 5, 5 }, // #5:  6->5, 4->3, 2->1 (E.PIANO 1!)
        { 0x15, {0x02,0x00,0x08,0x00,0x20,0x00}, 4, 5 }, // #6:  6->5, 4->3, 2->1 (2-Op Loop 5->6!)
        { 0x05, {0x02,0x00,0x18,0x00,0x20,0x00}, 5, 5 }, // #7:  (6->5+4)->3, 2->1 (TUBULAR BELLS!)
        { 0x05, {0x02,0x00,0x18,0x00,0x20,0x00}, 3, 3 }, // #8:  (6->5+4)->3, 2->1 (FB4)
        { 0x05, {0x02,0x00,0x18,0x00,0x20,0x00}, 1, 1 }, // #9:  (6->5+4)->3, 2->1 (FB2)
        { 0x09, {0x02,0x04,0x00,0x30,0x00,0x00}, 2, 2 }, // #10: 3->2->1, (6+5)->4 (FB3)
        { 0x09, {0x02,0x04,0x00,0x30,0x00,0x00}, 5, 5 }, // #11: 3->2->1, (6+5)->4 (FB6)
        { 0x05, {0x02,0x00,0x38,0x00,0x00,0x00}, 1, 1 }, // #12: 2->1, (6+5+4)->3 (FB2)
        { 0x05, {0x02,0x00,0x38,0x00,0x00,0x00}, 5, 5 }, // #13: 2->1, (6+5+4)->3 (FB6)
        { 0x05, {0x02,0x00,0x08,0x30,0x00,0x00}, 5, 5 }, // #14: (6+5)->4->3, 2->1 (FB6)
        { 0x05, {0x02,0x00,0x08,0x30,0x00,0x00}, 1, 1 }, // #15: (6+5)->4->3, 2->1 (FB2)
        { 0x01, {0x16,0x00,0x08,0x00,0x20,0x00}, 5, 5 }, // #16: (6->5+4->3+2)->1 (SLAP/LATELY BASS!)
        { 0x01, {0x16,0x00,0x08,0x00,0x20,0x00}, 1, 1 }, // #17: (6->5+4->3+2)->1 (FB2)
        { 0x01, {0x0E,0x00,0x00,0x10,0x20,0x00}, 2, 2 }, // #18: (6->5->4+3+2)->1 (FB3)
        { 0x19, {0x02,0x04,0x00,0x20,0x20,0x00}, 5, 5 }, // #19: 6->(5,4), 3->2->1 (80s FM BRASS!)
        { 0x0B, {0x04,0x04,0x00,0x30,0x00,0x00}, 2, 2 }, // #20: 3->(2,1), (6+5)->4 (FB3)
        { 0x1B, {0x04,0x04,0x00,0x20,0x20,0x00}, 2, 2 }, // #21: 3->(2,1), 6->(5,4) (FB3)
        { 0x1D, {0x02,0x00,0x20,0x20,0x20,0x00}, 5, 5 }, // #22: 6->(5,4,3), 2->1 (FM PAD/STRINGS!)
        { 0x1B, {0x00,0x04,0x00,0x20,0x20,0x00}, 5, 5 }, // #23: 6->(5,4), 3->2, 1 (FB6)
        { 0x1F, {0x00,0x00,0x20,0x20,0x20,0x00}, 5, 5 }, // #24: 6->(5,4,3), 2, 1 (FB6)
        { 0x1F, {0x00,0x00,0x00,0x20,0x20,0x00}, 5, 5 }, // #25: 6->(5,4), 3, 2, 1 (FB6)
        { 0x0B, {0x00,0x04,0x00,0x30,0x00,0x00}, 5, 5 }, // #26: (6+5)->4, 3->2, 1 (FB6)
        { 0x0B, {0x00,0x04,0x00,0x30,0x00,0x00}, 2, 2 }, // #27: (6+5)->4, 3->2, 1 (FB3)
        { 0x25, {0x02,0x00,0x08,0x10,0x00,0x00}, 4, 4 }, // #28: 6, 5->4->3, 2->1 (FB5)
        { 0x17, {0x00,0x00,0x08,0x00,0x20,0x00}, 5, 5 }, // #29: 6->5, 4->3, 2, 1 (FB6)
        { 0x27, {0x00,0x00,0x08,0x10,0x00,0x00}, 4, 4 }, // #30: 6, 5->4->3, 2, 1 (FB5)
        { 0x1F, {0x00,0x00,0x00,0x00,0x20,0x00}, 5, 5 }, // #31: 6->5, 4, 3, 2, 1 (FB6)
        { 0x3F, {0x00,0x00,0x00,0x00,0x00,0x00}, 5, 5 }  // #32: 6-Op Pure Additive Carriers (FB6)
    };
    return kAlg32[juce::jlimit(1, 32, alg1to32) - 1];
}

// 4-Bank x 8-Slot Mapping = ALL 32 DX7 Algorithms while keeping Bank 0 100% backward-compatible!
inline int mapVektor7SlotToDx7Alg(int bank0to3, int slot0to7) noexcept
{
    static constexpr int kBankMap[4][8] = {
        {  1,  5, 16,  7, 19, 22,  3, 32 }, // Bank A (Classic 8: Brass, EP1, Slap, Bell, PopBrass, Pad, Organ, Add6)
        {  2,  4,  6,  8, 10, 12, 14, 18 }, // Bank B (Multi-Op Feedback Loops #4/#6 & Dual Stacks)
        {  9, 11, 13, 15, 17, 20, 21, 23 }, // Bank C (Parallel Fans & Y-Modulators)
        { 24, 25, 26, 27, 28, 29, 30, 31 }  // Bank D (Multi-Carrier Organs, Harpsichords & Bells)
    };
    return kBankMap[juce::jlimit(0, 3, bank0to3)][juce::jlimit(0, 7, slot0to7)];
}

// Authentic Hardware Character & Visual Identity Profile for all 12 Larus Lab Instruments!
struct SynthModelProfile
{
    SynthModelId id = Model_LarusDefault;
    const char* name = "Larus Default";
    const char* badgeCode = "MODEL L-6";
    const char* tagline = "6-ENGINE HYBRID AI SYNTHESIZER";

    // Authentic hardware DSP character modifiers (blended cleanly inside LarusSynthEngine!)
    int   voiceCap          = 16;    // Authentic polyphony cap (e.g. 5 for Oracle V, 6 for Aurelia 106, 8 for Helios 8, 1 for Mono legends)
    float baseDrift         = 0.0f;  // Natural analog component tolerance baseline
    float filterDriveBoost  = 0.0f;  // Extra analog ladder / Korg-35 / diode saturation
    float filterFatBoost    = 0.0f;  // Bass-preserving resonance body warmth
    float voicePanSpread    = 0.0f;  // Per-voice stereo voice-card pan spread (iconic Titan Xa / Helios 8 width!)
    float aftertouchBoost   = 0.0f;  // Expressive poly-aftertouch filter/timbre response (Solstice 80!)
    float acidDiodeSquelch  = 0.0f;  // Extra 18dB diode-ladder resonance bite (Acidline 303 / Viper 20!)
    float highShelfAir      = 0.0f;  // Subtle Japanese hi-fi sheen (Helios 8 / Aurelia 106) vs dark warm walnut (Monolith D)

    // Authentic Hardware Desktop Chassis Palette
    uint32_t faceplateTop   = 0xFF282623u;
    uint32_t faceplateBot   = 0xFF1A1816u;
    uint32_t panelCard      = 0xFF211F1Cu;
    uint32_t sideCheekHi    = 0xFF7A4824u;
    uint32_t sideCheekLo    = 0xFF341C0Cu;
    uint32_t accentPrimary  = 0xFFE8A23Au;
    uint32_t accentSecondary= 0xFFD96432u;
    uint32_t silkscreenText = 0xFFEDE6D8u;
    uint32_t silkscreenDim  = 0xFFA69B8Au;
    bool     isMetalCheeks  = false;
    bool     isLightFace    = false; // Brushed silver (Acidline 303) or light grey (Pulse 101)
};

inline const SynthModelProfile& getSynthModelProfile(int modelIndex) noexcept
{
    static const std::array<SynthModelProfile, Model_Count> kProfiles = {{
        // 0: Larus Default (Flagship 6-Engine Hybrid Synth)
        {
            Model_LarusDefault, "Larus Default", "MODEL L-6", "6-ENGINE HYBRID AI WORKSTATION",
            16, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
            0xFF282623u, 0xFF1A1816u, 0xFF211F1Cu, 0xFF7A4824u, 0xFF341C0Cu,
            0xFFE8A23Au, 0xFFD96432u, 0xFFEDE6D8u, 0xFFA69B8Au, false, false
        },
        // 1: Oracle V (Prophet-5 inspired — 5-voice walnut & dark steel analog poly)
        {
            Model_OracleV, "Oracle V", "POLY-SYNTH V", "5-VOICE ANALOG POLYPHONIC SYNTHESIZER",
            5, 0.22f, 0.14f, 0.26f, 0.18f, 0.12f, 0.0f, -0.05f,
            0xFF22211Fu, 0xFF151412u, 0xFF1B1A18u, 0xFF8C5228u, 0xFF3E200Eu,
            0xFFE6B655u, 0xFFC94A32u, 0xFFF2ECE0u, 0xFFA89E8Eu, false, false
        },
        // 2: Helios 8 (Jupiter-8 inspired — iconic gunmetal, silver cheeks & coral/orange/blue Japanese stripes)
        {
            Model_Helios8, "Helios 8", "POLY-8 ANALOG", "8-VOICE DUAL-VCO CROSS-MOD POLY",
            8, 0.14f, 0.08f, 0.18f, 0.42f, 0.15f, 0.0f, 0.12f,
            0xFF2D3036u, 0xFF1E2126u, 0xFF25282Eu, 0xFFB8BDC5u, 0xFF6B717Bu,
            0xFFFF6D2Du, 0xFF47B8E8u, 0xFFF2F4F8u, 0xFFB0B7C4u, true, false
        },
        // 3: Solstice 80 (CS-80 inspired — expressive black console, color faders & ribbon controller)
        {
            Model_Solstice80, "Solstice 80", "POLY-CONSOLE 80", "DUAL-PATH EXPRESSIVE RIBBON SYNTHESIZER",
            8, 0.26f, 0.12f, 0.22f, 0.35f, 0.48f, 0.0f, 0.06f,
            0xFF1C1B1Du, 0xFF101012u, 0xFF171619u, 0xFF5A331Cu, 0xFF271409u,
            0xFFF2A42Eu, 0xFF4EC27Du, 0xFFF0EDE6u, 0xFF9F9A90u, false, false
        },
        // 4: Aurelia 106 (Juno-60 / 106 inspired — dark slate, turquoise & red lines, faders + BBD Chorus I/II)
        {
            Model_Aurelia106, "Aurelia 106", "DCO-106 CHORUS", "6-VOICE DCO ANALOG + BBD STEREO CHORUS",
            6, 0.06f, 0.06f, 0.22f, 0.20f, 0.10f, 0.0f, 0.10f,
            0xFF262A30u, 0xFF1A1D22u, 0xFF20242Au, 0xFF5C3820u, 0xFF2A170Cu,
            0xFF38B8E0u, 0xFFE63E4Cu, 0xFFEFF4FAu, 0xFF9EAAB8u, false, false
        },
        // 5: Titan Xa (OB-Xa inspired — matte black with iconic electric-blue horizontal pinstripes & huge stereo spread)
        {
            Model_TitanXa, "Titan Xa", "POLY-BRASS Xa", "8-VOICE WIDE-PAN SEM/CURTIS ANALOG",
            8, 0.20f, 0.12f, 0.32f, 0.72f, 0.14f, 0.0f, 0.04f,
            0xFF1B1D22u, 0xFF111317u, 0xFF17191Eu, 0xFF4A2B18u, 0xFF211108u,
            0xFF3E9BFFu, 0xFFE4EAF2u, 0xFFEEF3FAu, 0xFF8FA6C4u, false, false
        },
        // 6: Monolith D (Minimoog Model D inspired — rich dark walnut cabinet, silver-cap skirted knobs & red/blue rockers)
        {
            Model_MonolithD, "Monolith D", "MODEL D MONO", "3-OSCILLATOR 24dB LADDER MONOSYNTH",
            1, 0.16f, 0.28f, 0.45f, 0.0f, 0.10f, 0.0f, -0.08f,
            0xFF1E1D1Bu, 0xFF121110u, 0xFF181715u, 0xFF7D431Eu, 0xFF361909u,
            0xFFE24A3Au, 0xFF4A9BE8u, 0xFFF2EFE8u, 0xFFAFA89Au, false, false
        },
        // 7: Patchwerk 2600 (ARP 2600 inspired — grey-meanie/orange-on-black semi-modular studio console with patch cables)
        {
            Model_Patchwerk2600, "Patchwerk 2600", "SEMI-MOD 2600", "SEMI-MODULAR 3-VCO PATCHABLE CONSOLE",
            2, 0.15f, 0.18f, 0.24f, 0.12f, 0.10f, 0.14f, 0.04f,
            0xFF232528u, 0xFF17181Bu, 0xFF1D1F22u, 0xFF383C42u, 0xFF1E2024u,
            0xFFFF7A1Fu, 0xFF48C79Eu, 0xFFF4F0E8u, 0xFF9EA5AFu, true, false
        },
        // 8: Viper 20 (Korg MS-20 inspired — rugged matte black steel + right-side patchbay + screaming dual HPF/LPF peaks)
        {
            Model_Viper20, "Viper 20", "DUAL-PEAK 20", "SEMI-MODULAR DUAL-FILTER MONOSYNTH",
            1, 0.18f, 0.34f, 0.20f, 0.0f, 0.12f, 0.32f, 0.06f,
            0xFF1A1B1Du, 0xFF0E0F11u, 0xFF151618u, 0xFF34363Au, 0xFF17181Au,
            0xFFF0F2F5u, 0xFFFF5242u, 0xFFF4F6FAu, 0xFF99A0AAu, true, false
        },
        // 9: Acidline 303 (Roland TB-303 inspired — iconic brushed silver aluminum compact acid bassline machine!)
        {
            Model_Acidline303, "Acidline 303", "BASS LINE 303", "18dB DIODE-LADDER ACID BASSLINE MACHINE",
            1, 0.08f, 0.30f, 0.28f, 0.0f, 0.08f, 0.42f, 0.02f,
            0xFFD6DAE0u, 0xFFB0B6C0u, 0xFF30343Au, 0xFF9BA2ACu, 0xFF6B727Cu,
            0xFFFF6E24u, 0xFFE83A3Au, 0xFF1D2025u, 0xFF4B525Eu, true, true
        },
        // 10: Pulse 101 (Roland SH-101 inspired — iconic slate-grey/crimson mono synth with snappy faders & sub divider)
        {
            Model_Pulse101, "Pulse 101", "MONO-SYNTH 101", "SNAPPY VCO + SUB-DIVIDER MONOSYNTH",
            1, 0.06f, 0.14f, 0.28f, 0.0f, 0.10f, 0.12f, 0.05f,
            0xFF434952u, 0xFF30353Cu, 0xFF282D34u, 0xFF5A626Du, 0xFF333840u,
            0xFFE83D48u, 0xFF55C4F2u, 0xFFF4F7FAu, 0xFFB8C2CEu, true, false
        },
        // 11: Model V (CHIMERA Physical-Modeling Airway Vocal, Singing & Creature Synth — MIT Rust Core!)
        {
            Model_ModelV, "Model V", "CHIMERA VOCAL V", "PHYSICAL AIRWAY VOCAL & SINGING SYNTH",
            1, 0.08f, 0.0f, 0.12f, 0.24f, 0.25f, 0.0f, 0.08f,
            0xFF211A22u, 0xFF130F15u, 0xFF1B151Du, 0xFF7D3438u, 0xFF331317u,
            0xFFFF5C72u, 0xFFF2B654u, 0xFFF6EFEAu, 0xFFB6A5B4u, false, false
        },
        // 12: Nomad II (ARP Odyssey Mk3 inspired — iconic black & blazing orange duophonic LED-fader analog synth!)
        {
            Model_NomadII, "Nomad II", "DUOPHONIC II", "2-VCO DUOPHONIC ANALOG LEAD & S&H SYNTH",
            2, 0.16f, 0.22f, 0.26f, 0.18f, 0.14f, 0.16f, 0.06f,
            0xFF1A1B1Eu, 0xFF0E0F12u, 0xFF141518u, 0xFF2D3036u, 0xFF14161Au,
            0xFFFF6A1Au, 0xFF2CC8A8u, 0xFFF5F6FAu, 0xFFA2A8B4u, true, false
        },
        // 13: Vektor 7 (Yamaha DX7 inspired — iconic charcoal-slate & mint-teal 6-Operator Digital FM Synthesizer!)
        {
            Model_Vektor7, "Vektor 7", "6-OP DIGITAL FM", "6-OPERATOR PHASE-MODULATION FM SYNTH",
            16, 0.02f, 0.0f, 0.0f, 0.26f, 0.18f, 0.0f, 0.14f,
            0xFF282524u, 0xFF181615u, 0xFF211E1Du, 0xFF423D3Bu, 0xFF1E1B1Au,
            0xFF28C8A0u, 0xFFC098D8u, 0xFFF2F0ECu, 0xFFA5B5B0u, true, false
        },
        // 14: Clavier II (Synclavier II inspired — American Walnut case, charcoal console & iconic glowing Red ORK pushbuttons!)
        {
            Model_ClavierII, "Clavier II", "ADDITIVE + FM II", "24-HARMONIC ADDITIVE + FM PARTIAL TIMBRE SYNTH",
            16, 0.01f, 0.0f, 0.0f, 0.28f, 0.22f, 0.08f, 0.12f,
            0xFF1B1C20u, 0xFF0D0E12u, 0xFF141519u, 0xFF5C351Eu, 0xFF28140Bu,
            0xFFE82626u, 0xFFFF9A38u, 0xFFF4F2ECu, 0xFF9EA4B0u, false, false
        },
        // 15: Hexa 6 (Korg Polysix inspired — Dark Walnut cheeks, blue-black Korg faceplate, ice-cyan silkscreen & glowing red LEDs!)
        {
            Model_Hexa6, "Hexa 6", "SSM2044 POLY-6", "6-VOICE SSM2044 ANALOG POLY + MN3004 BBD ENSEMBLE",
            6, 0.24f, 0.18f, 0.24f, 0.34f, 0.28f, 0.0f, 0.0f,
            0xFF191D26u, 0xFF0D1016u, 0xFF13161Eu, 0xFF54331Cu, 0xFF231309u,
            0xFF52C4F2u, 0xFFE83A3Au, 0xFFF2F5FAu, 0xFF95A3B8u, false, false
        },
        // 16: Page IIx (Fairlight CMI Series IIx inspired — 1983 Putty-Cream 3D CRT Monitor Housing & P31 Phosphor Green Display!)
        {
            Model_PageIIx, "Page IIx", "CMI IIx CRT", "8-VOICE 3D GREEN-CRT DIGITAL SAMPLING WORKSTATION",
            8, 0.03f, 0.06f, 0.12f, 0.24f, 0.20f, 0.0f, 0.10f,
            0xFFCDC7B8u, 0xFF9E9889u, 0xFFB8B2A3u, 0xFF7A7467u, 0xFF3E3B34u,
            0xFF36F268u, 0xFF1CC852u, 0xFF181A18u, 0xFF4A4E48u, true, true
        },
        // 17: Linear 50 (Roland D-50 1987 inspired — Matte Charcoal-Black Ribbed Chassis, Electric-Blue Logo, Olive LCD & XY Joystick!)
        {
            Model_Linear50, "Linear 50", "LA-50 LINEAR", "8-VOICE LINEAR ARITHMETIC PCM+SYNTH WORKSTATION",
            8, 0.03f, 0.04f, 0.10f, 0.28f, 0.22f, 0.0f, 0.12f,
            0xFF1A1C20u, 0xFF0E1013u, 0xFF15171Bu, 0xFF2B2F36u, 0xFF121418u,
            0xFF28B4F2u, 0xFFFF3A3Au, 0xFFE6ECF2u, 0xFF929CA8u, true, false
        },
        // 18: Meridian M1 (Korg M1 1988 inspired — Matte Satin-Black AI Synthesis Music Workstation, Yellow-Green 40x2 LCD & Sky-Blue M1 Badge!)
        {
            Model_MeridianM1, "Meridian M1", "M1 WORKSTATION", "16-VOICE AI SYNTHESIS PCM MUSIC WORKSTATION",
            16, 0.02f, 0.02f, 0.08f, 0.24f, 0.18f, 0.0f, 0.14f,
            0xFF1D2024u, 0xFF121418u, 0xFF171A1Eu, 0xFF262A30u, 0xFF101216u,
            0xFF6BA8E5u, 0xFFE82C2Au, 0xFFE8EDF4u, 0xFF95A0AEu, true, false
        },
        // 19: Virtuoso VL1 (Yamaha VL1 1994 inspired — Champagne Titanium Wings, Gloss Burl-Walnut Console, Triple Wheels & Amber Graphic LCD!)
        {
            Model_VirtuosoVL1, "Virtuoso VL1", "VL1 ACOUSTIC", "VIRTUAL ACOUSTIC PHYSICAL-MODELING WAVEGUIDE SYNTH",
            8, 0.04f, 0.02f, 0.08f, 0.22f, 0.34f, 0.0f, 0.16f,
            0xFF432114u, 0xFF220F08u, 0xFF33180Eu, 0xFF9C9284u, 0xFF5C5348u,
            0xFFF0B44Cu, 0xFFA66CE8u, 0xFFF4EDE4u, 0xFFC2B2A2u, false, false
        },
        // 20: Colossus 55 (1973 Moog System 55 inspired — Two-Tier American Walnut Modular Cabinet, 921 VCOs, CP3A, 904A/B/C, 914 FFB & 960 Seq!)
        {
            Model_Colossus55, "Colossus 55", "SYSTEM 55 MOD", "1973 MODULAR 921-VCO + 904-LADDER + 914-FFB + 960-SEQ",
            6, 0.22f, 0.28f, 0.42f, 0.24f, 0.14f, 0.0f, -0.04f,
            0xFF1A1B1Eu, 0xFF0E0F11u, 0xFF151619u, 0xFF936234u, 0xFF462A12u,
            0xFFF0E6D4u, 0xFFE83A2Eu, 0xFFF2EFEAu, 0xFFA8A49Cu, false, false
        },
        // 21: Cobalt 2.2 (1982 PPG Wave 2.2 inspired — Electric German Cobalt-Blue Steel Panel, Dual 8-Bit 64-Wave Oscillators & Analog SSM2044 24dB LPF!)
        {
            Model_Cobalt22, "Cobalt 2.2", "WAVE 2.2 HYBRID", "8-VOICE 8-BIT WAVETABLE + ANALOG SSM2044 24dB SYNTH",
            8, 0.10f, 0.12f, 0.22f, 0.32f, 0.24f, 0.0f, 0.14f,
            0xFF1548A8u, 0xFF0A286Eu, 0xFF0F3586u, 0xFF262A32u, 0xFF0E1014u,
            0xFFFFFFFFu, 0xFF68C8FFu, 0xFFF6F9FFu, 0xFFAEC6F0u, true, false
        },
        // 22: Phase Z1 (1984 Casio CZ-101 inspired — Slate-Grey Digital Chassis, Powder-Blue PD Flow Diagrams, Khaki Keys & Gold Section Headers!)
        {
            Model_PhaseZ1, "Phase Z1", "PD DIGITAL SYNTH", "8-VOICE PHASE DISTORTION SYNTH (8 PD WAVES + DCW + RING/NOISE)",
            8, 0.02f, 0.0f, 0.10f, 0.28f, 0.18f, 0.0f, 0.16f,
            0xFF5A626Du, 0xFF3E454Fu, 0xFF242830u, 0xFF22252Bu, 0xFF0E1014u,
            0xFF6FB3E0u, 0xFFE5C23Eu, 0xFFF2F5F8u, 0xFFC4CCD6u, true, false
        },
        // 23: Hyper Twin (UDO Super Gemini inspired — Warm Pearl-White Anodized Aluminum Chassis, Dark Charcoal Bays, Vermilion-Orange Lower Layer, 20-Voice Binaural FPGA Super-Wave + SSI2144!)
        {
            Model_HyperTwin, "Hyper Twin", "BINAURAL 20", "20-VOICE DUAL-LAYER BINAURAL FPGA SUPER-WAVE + SSI2144 HYBRID",
            10, 0.06f, 0.10f, 0.24f, 0.65f, 0.44f, 0.0f, 0.18f,
            0xFFECEEEBu, 0xFFD6DADCu, 0xFF22252Au, 0xFFCFD4D9u, 0xFF7D828Bu,
            0xFFE84E24u, 0xFF2B2F38u, 0xFF1A1D24u, 0xFF525864u, true, true
        },
        // 24: Clav (1971 Hohner Clavinet D6 inspired — American Walnut Wood Cabinet, Black Tolex Lid, Ivory/Black Rocker Switches, Mechanical Yarn Mute & Mu-Tron III Auto-Wah!)
        {
            Model_Clav, "Clav", "CLAV D6", "1971 ELECTRO-MECHANICAL CLAVINET D6 (WAVEGUIDE STRING + A/B/C/D PICKUPS + YARN MUTE)",
            12, 0.04f, 0.0f, 0.0f, 0.18f, 0.10f, 0.0f, 0.12f,
            0xFF241E1Au, 0xFF14110Eu, 0xFF2B241Eu, 0xFF6B3E22u, 0xFF331B0Du,
            0xFFE69A3Au, 0xFFF2EAD8u, 0xFFF6F0E4u, 0xFFC0B298u, false, true
        },
        // 25: Titan X8 (2022 Oberheim OB-X8 — 8-Voice Modern Flagship Analog: Discrete SEM 12dB LP/HP/BP/Notch + CEM3320 12/24dB + Vintage + Bi-Timbral!)
        {
            Model_TitanX8, "Titan X8", "MODERN ANALOG X8", "8-VOICE DISCRETE SEM & CEM3320 ANALOG FLAGSHIP (OB-X / OB-Xa / OB-8)",
            8, 0.18f, 0.10f, 0.24f, 0.78f, 0.12f, 0.0f, 0.06f,
            0xFF191C21u, 0xFF0E1014u, 0xFF8C97A4u, 0xFF693E23u, 0xFF2C170Bu,
            0xFFE63936u, 0xFF96A4B4u, 0xFFF2F5FAu, 0xFFA2AEBCu, false, false
        },
        // 26: Grand M (2018 Moog Grandmother — Semi-Modular Bauhaus Analog Mono/Paraphonic: 921B Dual VCO + Audio-Rate Mod + CP3 Mixer + 904A 24dB Ladder + 911 ADSR + 905 Spring Reverb!)
        {
            Model_GrandM, "Grand M", "SEMI-MODULAR 905", "SEMI-MODULAR ANALOG SYNTH (CP3 MIXER + 904A LADDER + 911 ENV + 905 SPRING REVERB)",
            1, 0.08f, 0.0f, 0.18f, 0.30f, 0.12f, 0.0f, 0.08f,
            0xFF181A1Eu, 0xFF0E1014u, 0xFF7EBBE6u, 0xFF1E2228u, 0xFF0B0D10u,
            0xFF7AD138u, 0xFFDF3E64u, 0xFFF2F6FAu, 0xFF9EA8B6u, false, false
        },
        // 27: Brute 12 (2024 Arturia PolyBrute 12 — Champagne-Cream Aluminum & Walnut 12-Voice Analog Morphing Flagship: Metalizer + Steiner-Parker + 24dB Ladder + Brute Factor + 3D Morphee + FullTouch MPE!)
        {
            Model_Brute12, "Brute 12", "ANALOG MORPH 12", "12-VOICE ANALOG MORPHING SYNTH (STEINER + LADDER + METALIZER + 3D MORPHEE + FULLTOUCH)",
            12, 0.10f, 0.12f, 0.22f, 0.72f, 0.14f, 0.0f, 0.10f,
            0xFFDFD5C3u, 0xFFC8BCA6u, 0xFF2B6E68u, 0xFF6B442Au, 0xFF341E11u,
            0xFF3BA8A0u, 0xFF8C5338u, 0xFF1D1B18u, 0xFF645C52u, true, true
        },
        // 28: Magne OM-1 (2023 Onde Magnetique OM-1 Aluminum — Experimental Cassette Tape Synth + Built-In AM/FM Radio + FSVC FSR Pad + 8" Pitch Ribbon!)
        {
            Model_MagneOM1, "Magne OM-1", "CASSETTE OM-1", "EXPERIMENTAL VARISPEED CASSETTE TAPE & AM/FM RADIO SYNTH",
            6, 0.18f, 0.14f, 0.20f, 0.36f, 0.42f, 0.0f, 0.04f,
            0xFF282B30u, 0xFF17191Du, 0xFF1B1C1Eu, 0xFF242629u, 0xFF111214u,
            0xFFE24C4Eu, 0xFFE8EAE8u, 0xFFEAECEBu, 0xFF9EA4AAu, false, false
        },
        // 29: Sub Station II (Novation Bass Station II Swifty Edition — Silver/Cyan/Amber-Gold Analog Mono/Paraphonic Synth + Dual Classic/Acid Filter + Overdrive/Distortion + Osc Filter Mod + AFX Mode!)
        {
            Model_SubStationII, "Sub Station II", "SWIFTY EDITION", "ANALOG MONO / PARAPHONIC SYNTH (CLASSIC + ACID FILTER + OVERDRIVE + AFX MODE)",
            2, 0.08f, 0.0f, 0.22f, 0.18f, 0.0f, 0.0f, 0.06f,
            0xFF1E2228u, 0xFF12151Au, 0xFF1D9AD6u, 0xFF252A32u, 0xFF101318u,
            0xFF1D9AD6u, 0xFFEE9824u, 0xFFF2F6FAu, 0xFF9EA8B6u, false, false
        },
        // 30: Putney VCS3 (1969 EMS VCS 3 "The Putney" — Oiled Afromosia Walnut & Brushed Cream-Silver Aluminum British Matrix Modular!)
        {
            Model_PutneyVCS3, "Putney VCS3", "EMS VCS 3", "1969 BRITISH 16x16 MATRIX MODULAR (3 VCO + DIODE VCF + TRAPEZOID + RING MOD + SPRING)",
            4, 0.24f, 0.16f, 0.22f, 0.24f, 0.18f, 0.26f, 0.04f,
            0xFFD4D2C6u, 0xFFB8B6A9u, 0xFF262624u, 0xFF7B4820u, 0xFF3A1F0Bu,
            0xFFC8322Cu, 0xFF2A62A8u, 0xFF181816u, 0xFF4A4944u, false, true
        },
        // 31: Chroma Plane (KOMA Elektronik x Passepartout Duo Chromaplane — Brushed Silver Aluminum & Blonde Beech Wood Electromagnetic Synth!)
        {
            Model_ChromaPlane, "Chroma Plane", "EM FIELD 10", "ANALOG ELECTROMAGNETIC SYNTH (10 COIL FIELDS + DUAL PICKUPS + 4-POLE VCF + PT2399 DELAY)",
            10, 0.14f, 0.08f, 0.14f, 0.22f, 0.30f, 0.0f, 0.06f,
            0xFFDADCDCu, 0xFFBFC2C4u, 0xFF1E2022u, 0xFFD2B48Cu, 0xFF9C7B52u,
            0xFFE89838u, 0xFF32C274u, 0xFF1A1B1Du, 0xFF5A5E64u, false, true
        },
        // 32: Nordic Lead (1995/1996 Clavia Nord Lead v2.x — Iconic Swedish Crimson-Red Steel Virtual Analog Synthesizer w/ Mahogany End Cheeks!)
        {
            Model_NordicLead, "Nordic Lead", "VA-1996", "1996 VIRTUAL ANALOG (DUAL VA OSC + LINEAR FM + SYNC + 5-MODE VCF + MORPH + UNISON)",
            12, 0.06f, 0.04f, 0.14f, 0.20f, 0.12f, 0.0f, 0.08f,
            0xFFBA1C24u, 0xFF7D1016u, 0xFF1C1E22u, 0xFF7A3B1Eu, 0xFF3B1A0Bu,
            0xFFFF3B30u, 0xFFE8ECF2u, 0xFFF7F8FAu, 0xFF4A4E56u, true, true
        },
        // 33: Subharmonix (2020 Moog Subharmonicon — Semi-Modular Analog Polyrhythmic Subharmonic Synthesizer w/ Dark Walnut End Cheeks!)
        {
            Model_Subharmonix, "Subharmonix", "SUBH-M", "SEMI-MODULAR POLYRHYTHMIC SYNTH (2 VCO + 4 SUBHARMONICS + 4 RHYTHM GENS + DUAL 4-STEP SEQ + 24dB LADDER)",
            4, 0.14f, 0.18f, 0.22f, 0.14f, 0.10f, 0.0f, -0.05f,
            0xFF1F2024u, 0xFF121316u, 0xFF1A1B1Fu, 0xFF5A371Eu, 0xFF28160Au,
            0xFFE53935u, 0xFFE4E7ECu, 0xFFF2F4F8u, 0xFF8C929Cu, false, false
        },
        // 34: Velotron D4 (Compact White & Brushed Silver Dual-TFT Master-Tape Replay Module!)
        {
            Model_MelloMicro, "Velotron D4", "VT-4000", "DUAL-BANK MASTER-TAPE SYNTH (16 CLASSIC TAPE VOICES + A/B MIX + HALF-SPEED + ANALOG TONE + DUAL TFT)",
            10, 0.10f, 0.06f, 0.10f, 0.08f, 0.25f, 0.0f, -0.04f,
            0xFFF2F2EEu, 0xFFDADAD4u, 0xFFD4D7DCu, 0xFFE8E8E2u, 0xFFC2C4C0u,
            0xFF2088C8u, 0xFF1A1D22u, 0xFF181A1Eu, 0xFF565B64u, true, true
        },
        // 35: Matrix II (Modern Baltic Analog 16x16 Digitally-Controlled Patch Matrix Modular Synthesizer!)
        {
            Model_MatrixII, "Matrix II", "MX-II", "ANALOG 16x16 MATRIX MODULAR (SHARKFIN/SUPERSAW VCO + SERIAL HPF/LPF + 4-QUAD RING + TRAPEZOID + TAPE/BBD FX + JOYSTICK)",
            4, 0.14f, 0.18f, 0.20f, 0.12f, 0.14f, 0.0f, -0.04f,
            0xFF1D1F23u, 0xFF111216u, 0xFF17191Du, 0xFF54331Au, 0xFF241308u,
            0xFFFF9A2Eu, 0xFFE8ECF2u, 0xFFF2F5FAu, 0xFF949AA6u, false, false
        },
        // 36: Cosmograph (Experimental Sculpted CNC Aluminum Microtonal Phase-Distortion / West-Coast Wavefolding Synth!)
        {
            Model_Cosmograph, "Cosmograph", "CG-01", "u-TONAL EXPRESSIVE SYNTH (SIZE/TILT/FOLD + ALIAS F1/F2 + MOD OSC + KARPLUS DELAY + 6-MODE DIFFUSE + DUAL-REEL LOOPER)",
            6, 0.08f, 0.10f, 0.14f, 0.10f, 0.22f, 0.0f, -0.04f,
            0xFF18191Du, 0xFF0C0D10u, 0xFF121317u, 0xFF7A381Cu, 0xFF3E1A0Au,
            0xFFA66BFFu, 0xFF42D4FFu, 0xFFF2F5FAu, 0xFF9098A8u, false, false
        },
        // 37: Leviathan 8 (Modern 8-Voice Wavemorphing + Dual-Mutant + Dual-Filter Synthesizer w/ Brushed Aluminum Cheeks & Orange OLED Accents!)
        {
            Model_Leviathan8, "Leviathan 8", "LV-08", "8-VOICE WAVEMORPH SYNTH (WAVESCAN + 8 MUTANTS + DUAL SERIES/PARALLEL FILTERS + 4-OCT RIBBON)",
            8, 0.06f, 0.08f, 0.16f, 0.28f, 0.36f, 0.0f, 0.12f,
            0xFF14161Au, 0xFF0A0B0Eu, 0xFF101216u, 0xFFD2D8E0u, 0xFF7D8592u,
            0xFFF26C1Du, 0xFF36E2C4u, 0xFFF2F5FAu, 0xFF9CA4B2u, true, true
        },
        // 38: OpBox II (Modern 16-Voice Scandinavian Multi-Machine Digital FM Groovebox Synth!)
        {
            Model_OpBoxII, "OpBox II", "OP-16", "16-VOICE MULTI-MACHINE FM SYNTH (FM TONE / FM DRUM / WAVETONE / SWARMER + 6 FILTERS + BR/SRR/OVER)",
            12, 0.02f, 0.04f, 0.12f, 0.22f, 0.26f, 0.0f, 0.08f,
            0xFF17191Du, 0xFF0C0E11u, 0xFF111318u, 0xFF22262Eu, 0xFF0B0C0Fu,
            0xFF2CE0D0u, 0xFFFF5244u, 0xFFF4F7FCu, 0xFF9AA4B2u, false, false
        },
        // 39: Lowline (Physical Modeling Real-Time Electric Bass Synth - Analog Studio Chassis + Center 1980s Macro Fretboard Vector CRT!)
        {
            Model_Slap, "Lowline", "LL-4", "REAL-TIME PHYSICAL MODELING ELECTRIC BASS (28-MODE FTM + DUAL PICKUPS + 80s MACRO CRT)",
            8, 0.04f, 0.06f, 0.14f, 0.24f, 0.20f, 0.0f, 0.08f,
            0xFF1E2124u, 0xFF111316u, 0xFF171A1Du, 0xFF7B4A27u, 0xFF3A1E0Cu,
            0xFF34F58Cu, 0xFFF5A623u, 0xFFF2EFE8u, 0xFFA4A8AEu, true, false
        },
        // 40: Bratty (Modern Flagship Physical Modeling Brass & Woodwind Acoustic Workstation w/ 3D Photorealistic OLED Display!)
        {
            Model_Bratty, "Bratty", "BR-1", "PHYSICAL MODELING BRASS & WOODWIND WORKSTATION (12 INSTRUMENTS + 3D OLED)",
            12, 0.03f, 0.05f, 0.10f, 0.22f, 0.42f, 0.0f, 0.10f,
            0xFF151820u, 0xFF0C0E14u, 0xFF11141Cu, 0xFF323744u, 0xFF14171Eu,
            0xFFE8BE6Au, 0xFF38D9F5u, 0xFFF4F6FAu, 0xFF9AA3B5u, true, false
        }
    }};

    return kProfiles[static_cast<size_t>(juce::jlimit(0, static_cast<int>(Model_Count) - 1, modelIndex))];
}

// Returns the authentic signature init parameter map for each classic hardware emulation!
inline std::map<juce::String, float> getClassicInitParams(int modelIndex)
{
    std::map<juce::String, float> p;
    p[ParamID::synthModel] = static_cast<float>(juce::jlimit(0, static_cast<int>(Model_Count) - 1, modelIndex));

    switch (modelIndex)
    {
        case Model_OracleV: // Sequential Prophet-5 Rev 4 (Manual Basic Brass: Dual CEM3340 + Rev 1/2 SSI2140 / Rev 3 CEM3320 + Poly-Mod Pitch Blip!)
            p = {
                {"synth_model", 1.0f}, {"poly_mode", 0.0f}, {"glide_time", 0.0f}, {"vintage_drift", 0.34f},
                // Dual CEM3340 VCOs w/ Simultaneous Additive Waveforms (osca_wt: 1=Saw, 2=Pls, 3=Saw+Pls | oscb_wt: 1=Saw, 2=Tri, 4=Pls)
                {"osca_on", 1.0f}, {"osca_engine", 0.0f}, {"osca_wt", 1.0f}, {"osca_wt_pos", 0.50f},
                {"osca_unison", 1.0f}, {"osca_detune", 0.0f}, // Wheel-Mod Source Mix (0=LFO .. 1=White Noise)
                {"osca_blend", 0.28f},    // Unison Detune (0..8)
                {"osca_warp_mode", 0.0f}, // 0=Off, 1=Hard Sync (Osc A synced to Osc B!)
                {"osca_warp_amt", 0.0f},  // Poly-Mod OSC B Amount!
                {"osca_level", 0.80f},
                {"oscb_on", 1.0f}, {"oscb_engine", 0.0f}, {"oscb_wt", 5.0f}, {"oscb_wt_pos", 0.44f}, // Saw + Pulse stacked!
                {"oscb_semi", 0.0f}, {"oscb_fine", 9.0f}, {"oscb_level", 0.68f},
                {"sub_on", 0.0f}, {"sub_direct", 0.0f}, // sub_on = Osc B LO FREQ (Per-Voice LFO), sub_direct=0 -> Osc B KBD ON!
                {"noise_on", 0.0f}, {"noise_level", 0.0f},
                // Switchable 4-Pole Filter: flt2_on=0 -> REV 1/2 (SSI 2140 / SSM 2040), flt2_on=1 -> REV 3 (CEM 3320)!
                // flt2_mode (0..7) = LFO Wave bitmask (1=SAW, 2=TRI, 4=SQR); flt2_parallel=0 -> Release ON!
                {"flt_on", 1.0f}, {"flt_mode", 1.0f}, {"flt2_on", 0.0f}, {"flt2_mode", 2.0f}, {"flt2_parallel", 0.0f},
                {"flt_cutoff", 980.0f}, {"flt_res", 0.24f}, {"flt_drive", 0.24f}, {"flt_keytrack", 0.50f}, // KEYBD HALF!
                // Envelopes (ENV1=Amp, ENV2=Filter w/ SSM2050 vs CEM3310 curve!)
                {"env1_attack", 0.022f}, {"env1_decay", 0.72f}, {"env1_sustain", 0.80f}, {"env1_release", 0.48f},
                {"env2_attack", 0.036f}, {"env2_decay", 0.62f}, {"env2_sustain", 0.34f}, {"env2_release", 0.42f},
                // Zero-clamp Bitmasks: lfo1_shape=Poly-Mod Dest (1=FRQ A,2=PW A,4=FILT), lfo2_shape=WM Freq/Filt (1=FRQA,2=FRQB,4=FILT), lfo3_shape=WM PW (1=PWA,2=PWB)
                {"lfo1_rate", 4.6f}, {"lfo1_shape", 1.0f}, {"lfo2_shape", 3.0f}, {"lfo3_shape", 0.0f},
                {"mod1_src", 2.0f}, {"mod1_dst", 11.0f}, {"mod1_amt", 0.52f}, // FILTER ENV AMOUNT
                {"mod2_src", 4.0f}, {"mod2_dst", 2.0f},  {"mod2_amt", 0.0f},  // LFO INITIAL AMOUNT (Mod Wheel adds vibrato!)
                {"mod3_src", 2.0f}, {"mod3_dst", 2.0f},  {"mod3_amt", 0.028f},// POLY-MOD FILT ENV -> FREQ A (subtle Manual p.50 brass pitch blip!)
                {"mod4_src", 7.0f}, {"mod4_dst", 11.0f}, {"mod4_amt", 0.36f}, // VELOCITY -> Filter & Amp!
                {"mod5_src", 13.0f},{"mod5_dst", 11.0f}, {"mod5_amt", 0.35f}, // AFTERTOUCH -> Filter & LFO!
                {"fx_chorus_on", 0.0f}, {"fx_delay_on", 0.0f},
                {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.66f}, {"fx_reverb_mix", 0.20f}
            };
            break;

        case Model_Helios8: // Roland Jupiter-8 / JUPITER-08 — Lush 8-Voice Dual-Layer Japanese Strings (Discrete VCO-1/2 + 6dB HPF + IR3109 -12dB + BA662!)
            p = {
                {"synth_model", 2.0f}, {"poly_mode", 0.0f}, {"glide_time", 0.0f}, {"vintage_drift", 0.24f},
                // VCO-1 (Saw 8') + VCO-2 (PW +1 Oct / slight detune) + DUAL Stereo Layer (oscb_unison=2)!
                {"osca_on", 1.0f}, {"osca_engine", 0.0f}, {"osca_wt", 2.0f}, {"osca_oct", 0.0f},
                {"osca_unison", 1.0f}, {"osca_detune", 0.22f}, {"osca_blend", 0.26f}, // LFO Delay Time (~0.9s lush vibrato bloom!)
                {"osca_warp_mode", 0.0f}, {"osca_warp_amt", 0.36f}, // PW Mod depth!
                {"osca_level", 0.78f},
                {"oscb_on", 1.0f}, {"oscb_engine", 0.0f}, {"oscb_wt", 3.0f}, {"oscb_oct", 0.0f}, {"oscb_semi", 0.0f}, {"oscb_fine", 8.0f},
                {"oscb_unison", 2.0f}, // DUAL Stereo Layer ON!
                {"oscb_warp_amt", 0.0f}, // CROSS MOD depth!
                {"oscb_level", 0.68f},
                {"sub_on", 0.0f}, {"sub_direct", 0.0f}, {"sub_shape", 0.0f}, // VCO-2 Normal, ENV-1 Polarity Normal, VCA LFO Step=0
                // Pre-VCF 6dB HPF (130 Hz) + IR3109 -12dB Silky Strings Slope + JP8-1 Crisp Type + ENV-1 + Key Follow 65%!
                {"flt_on", 1.0f}, {"flt_mode", 0.0f}, {"flt_cutoff", 2200.0f}, {"flt_res", 0.20f}, {"flt_drive", 0.14f}, {"flt_keytrack", 0.55f},
                {"flt2_on", 0.0f}, {"flt2_mode", 0.0f}, {"flt2_cutoff", 130.0f}, {"flt2_parallel", 0.0f}, // ENV-1 to VCF, JP8-1, HPF 130Hz, Env KeyFollow OFF
                // Dual IR3R01 Envelopes (ENV-2=env1 Amp, ENV-1=env2 Filter!)
                {"env1_attack", 0.14f}, {"env1_decay", 1.05f}, {"env1_sustain", 0.84f}, {"env1_release", 0.88f},
                {"env2_attack", 0.18f}, {"env2_decay", 0.90f}, {"env2_sustain", 0.42f}, {"env2_release", 0.72f},
                // LFO (Sine 4.8 Hz + Delay) & VCO Modulator (LFO->PW strings animation!)
                {"lfo1_shape", 0.0f}, {"lfo1_rate", 4.8f}, {"lfo2_shape", 1.0f}, {"lfo3_shape", 0.0f}, // FreqMod=BOTH, PW Mode=LFO!
                {"mod1_src", 2.0f}, {"mod1_dst", 11.0f}, {"mod1_amt", 0.42f}, // VCF ENV MOD
                {"mod2_src", 4.0f}, {"mod2_dst", 3.0f},  {"mod2_amt", 0.04f}, // VCO LFO MOD (gentle delayed vibrato!)
                {"mod3_src", 2.0f}, {"mod3_dst", 3.0f},  {"mod3_amt", 0.0f},  // VCO ENV-1 MOD
                {"mod4_src", 4.0f}, {"mod4_dst", 11.0f}, {"mod4_amt", 0.0f},  // VCF LFO MOD
                {"fx_chorus_on", 1.0f}, {"fx_chorus_rate", 0.46f}, {"fx_chorus_depth", 0.42f}, {"fx_chorus_mix", 0.28f},
                {"fx_delay_on", 0.0f},
                {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.78f}, {"fx_reverb_mix", 0.26f}
            };
            break;

        case Model_Solstice80: // 1977 Yamaha CS-80 — Blade Runner Expressive Dual-Channel IG00153/IG00156 Brass (IL-AL-A-D-R + Post-VCF Sine + Poly-Aftertouch!)
            p = {
                {"synth_model", 3.0f}, {"poly_mode", 0.0f}, {"vintage_drift", 0.36f}, {"mpe_enabled", 1.0f},
                // Channel I + II IG00153 VCOs (Simultaneous Saw+Pulse 50..90%, PWM, Detune CH II!)
                {"osca_on", 1.0f}, {"osca_engine", 0.0f}, {"osca_wt", 3.0f}, {"osca_wt_pos", 0.36f}, {"osca_warp_amt", 0.32f}, {"osca_level", 0.78f},
                {"osca_blend", 0.45f}, // Initial Velocity Brilliance Touch Response!
                {"osca_detune", 0.30f}, // Ring Modulator Env Sweep Depth (when Ring Mod engaged!)
                {"oscb_on", 1.0f}, {"oscb_engine", 0.0f}, {"oscb_wt", 1.0f}, {"oscb_wt_pos", 0.50f}, {"oscb_fine", 12.0f}, {"oscb_warp_amt", 0.0f}, {"oscb_level", 0.70f},
                // Post-VCF Pure SINE WAVE Direct Injection into VCA (Manual pp.20, 35!) + Smooth Portamento (sub_on=0)
                {"sub_on", 0.0f}, {"sub_level", 0.28f}, {"noise_level", 0.0f},
                // Dual Cascaded 12dB IG00156 Resonant HPF -> Resonant LPF + Global Brilliance (flt_fat=0.35)!
                {"flt_on", 1.0f}, {"flt_mode", 0.0f}, {"flt_cutoff", 980.0f}, {"flt_res", 0.28f}, {"flt_fat", 0.34f}, {"flt_drive", 0.20f}, {"flt_keytrack", 0.45f},
                {"flt2_on", 1.0f}, {"flt2_mode", 2.0f}, {"flt2_cutoff", 140.0f}, {"flt2_res", 0.20f},
                // VCA ADSR (env1) + Authentic Yamaha IL-AL-A-D-R VCF Envelope (env2_sustain=IL -oct, mod1_amt=AL +oct!) + Ring Mod Env (env3)
                {"env1_attack", 0.22f}, {"env1_decay", 1.25f}, {"env1_sustain", 0.85f}, {"env1_release", 1.55f},
                {"env2_attack", 0.42f}, {"env2_decay", 1.45f}, {"env2_sustain", 0.48f}, {"env2_release", 1.35f}, // IL = -1.9 oct!
                {"env3_attack", 0.02f}, {"env3_decay", 0.85f}, {"env3_sustain", 0.0f}, {"env3_release", 0.40f},
                // Sub-Oscillator (Sine 5.4 Hz) + Ring Mod Carrier (lfo2) + Dedicated PWM LFO (lfo3)
                {"lfo1_shape", 0.0f}, {"lfo1_rate", 5.4f}, {"lfo2_rate", 4.5f}, {"lfo3_rate", 1.2f},
                {"mod1_src", 2.0f},  {"mod1_dst", 11.0f}, {"mod1_amt", 0.54f}, // AL (+2.3 oct crest!)
                {"mod2_src", 4.0f},  {"mod2_dst", 3.0f},  {"mod2_amt", 0.06f}, // Sub-Osc -> VCO gentle vibrato!
                {"mod3_src", 4.0f},  {"mod3_dst", 11.0f}, {"mod3_amt", 0.0f},  // Sub-Osc -> VCF
                {"mod4_src", 4.0f},  {"mod4_dst", 4.0f},  {"mod4_amt", 0.0f},  // Sub-Osc -> VCA
                {"mod5_src", 13.0f}, {"mod5_dst", 11.0f}, {"mod5_amt", 0.65f}, // Poly-Aftertouch -> Brilliance + Level + Vibrato!
                {"fx_chorus_on", 1.0f}, {"fx_chorus_rate", 0.55f}, {"fx_chorus_depth", 0.48f}, {"fx_chorus_mix", 0.28f},
                {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.92f}, {"fx_reverb_damp", 0.28f}, {"fx_reverb_mix", 0.42f}
            };
            break;

        case Model_Aurelia106: // 1982 Roland JUNO-60 / JUNO-106 — 8253 DCO (Simultaneous Saw+PWM+Sub) + IR3109 24dB VCF + Panasonic MN3009 Stereo BBD Chorus II!
            p = {
                {"synth_model", 4.0f}, {"poly_mode", 0.0f}, {"vintage_drift", 0.22f},
                // Simultaneous Additive DCO (osca_wt=3: Pulse+Saw!) + LFO PWM (lfo3_shape=1) + Phase-Locked -1 Oct Sub Square!
                {"osca_on", 1.0f}, {"osca_engine", 0.0f}, {"osca_wt", 3.0f}, {"osca_warp_amt", 0.44f},
                {"osca_unison", 1.0f}, {"osca_detune", 0.14f}, {"osca_blend", 0.20f}, {"osca_level", 0.78f},
                {"sub_on", 1.0f}, {"sub_shape", 2.0f}, {"sub_oct", -1.0f}, {"sub_level", 0.36f}, {"sub_direct", 0.0f}, // sub_shape=2 -> Built-in MN3009 BBD Chorus II!
                {"noise_on", 0.0f}, {"noise_level", 0.0f},
                // Switchable HPF ("60"=0 vs "106"=1) + 2x-OS IR3109 24dB VCF + BA662 VCA (lfo2_shape=0: Classic Single Juno ENV!)
                {"flt_on", 1.0f}, {"flt_mode", 1.0f}, {"flt_cutoff", 1320.0f}, {"flt_res", 0.22f}, {"flt_drive", 0.16f}, {"flt_keytrack", 0.55f},
                {"flt2_on", 0.0f}, {"flt2_mode", 0.0f}, {"flt2_cutoff", 95.0f}, // HPF Type 60, 95 Hz!
                {"env1_attack", 0.065f}, {"env1_decay", 0.95f}, {"env1_sustain", 0.76f}, {"env1_release", 0.88f},
                {"env2_attack", 0.045f}, {"env2_decay", 0.65f}, {"env2_sustain", 0.28f}, {"env2_release", 0.65f},
                {"lfo1_shape", 0.0f}, {"lfo1_rate", 0.72f}, {"lfo1_mode", 0.0f},
                {"lfo2_shape", 0.0f}, {"lfo3_shape", 1.0f}, // VCA=ENV-1 (classic single EG), PWM Mode=LFO!
                {"mod1_src", 2.0f}, {"mod1_dst", 11.0f}, {"mod1_amt", 0.42f}, // VCF ENV
                {"mod2_src", 4.0f}, {"mod2_dst", 3.0f},  {"mod2_amt", 0.0f},  // DCO LFO
                {"mod3_src", 4.0f}, {"mod3_dst", 11.0f}, {"mod3_amt", 0.0f},  // VCF LFO
                {"mod4_src", 7.0f}, {"mod4_dst", 11.0f}, {"mod4_amt", 0.30f}, // Velocity Sens!
                // Built-in MN3009 BBD Chorus II handles the authentic stereo swirl -> keep generic FX Rack chorus OFF!
                {"fx_chorus_on", 0.0f}, {"fx_delay_on", 0.0f},
                {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.72f}, {"fx_reverb_mix", 0.22f}
            };
            break;

        case Model_TitanXa: // 1981 Oberheim OB-Xa (Dual CEM3340 VCOs, Dual 2/4-Pole CEM3320 VCF, F-ENV, 8-Voice Pan Pots, NO chorus!)
            p = {
                {"synth_model", 5.0f}, {"poly_mode", 0.0f}, {"glide_time", 0.0f}, {"vintage_drift", 0.28f},
                {"osca_on", 1.0f}, {"osca_engine", 0.0f}, {"osca_wt", 1.0f}, // OSC 1 bitmask: 1=SAW, 2=PULSE, 3=SAW+PULSE
                {"osca_oct", 0.0f}, {"osca_wt_pos", 0.28f}, // Shared PW: 0=50% Square -> 1=thin nasal pulse
                {"osca_unison", 1.0f}, {"osca_detune", 0.22f}, {"osca_warp_mode", 0.0f},
                {"osca_blend", 0.50f}, {"osca_width", 0.85f}, {"osca_level", 0.80f},
                {"oscb_on", 1.0f}, {"oscb_engine", 0.0f}, {"oscb_wt", 1.0f}, // OSC 2 bitmask: 1=SAW, 2=PULSE, 3=SAW+PULSE
                {"oscb_semi", 0.0f}, {"oscb_fine", 11.0f}, {"oscb_level", 0.90f}, // oscb_level > 0.65 = FULL, <= 0.65 = HALF (-5 dB)!
                {"sub_on", 0.0f}, {"sub_shape", 0.0f}, {"sub_direct", 0.0f}, // sub_on=F-ENV, sub_shape=PW dest bitmask, sub_direct=OSC2-only Bend
                {"noise_on", 0.0f}, {"noise_level", 0.24f},
                {"flt_on", 1.0f}, {"flt_mode", 0.0f}, {"flt_cutoff", 2200.0f}, {"flt_res", 0.22f}, {"flt_drive", 0.16f}, {"flt_keytrack", 0.65f},
                {"flt2_mode", 0.0f}, // 0=SINGLE, 1=DOUBLE, 2=SPLIT
                {"env1_attack", 0.010f}, {"env1_decay", 0.55f}, {"env1_sustain", 0.85f}, {"env1_release", 0.48f},
                {"env2_attack", 0.020f}, {"env2_decay", 0.48f}, {"env2_sustain", 0.42f}, {"env2_release", 0.40f},
                {"lfo1_shape", 0.0f}, {"lfo1_rate", 4.8f}, {"lfo2_shape", 3.0f}, // lfo2_shape=FREQ dest bitmask (1=O1, 2=O2, 4=FLT)
                {"mod1_src", 2.0f}, {"mod1_dst", 11.0f}, {"mod1_amt", 0.48f}, // FILTER MODULATION
                {"mod2_src", 4.0f}, {"mod2_dst", 0.0f},  {"mod2_amt", 0.0f},  // LFO FREQ DEPTH
                {"mod3_src", 4.0f}, {"mod3_dst", 2.0f},  {"mod3_amt", 0.0f},  // LFO PW DEPTH
                {"fx_chorus_on", 0.0f}, {"fx_chorus_mix", 0.20f},
                {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.72f}, {"fx_reverb_mix", 0.22f}
            };
            break;

        case Model_MonolithD: // 1970/2022 Minimoog Model D (3x VCO w/ Sharktooth, CP3 Ext-In Feedback Overload, 24dB Ladder!)
            p = {
                {"synth_model", 6.0f}, {"poly_mode", 1.0f}, {"glide_time", 0.06f}, {"vintage_drift", 0.22f},
                {"osca_on", 1.0f}, {"osca_engine", 0.0f}, {"osca_wt", 2.0f}, {"osca_oct", -1.0f}, {"osca_semi", 0.0f}, {"osca_level", 0.80f},
                {"oscb_on", 1.0f}, {"oscb_engine", 0.0f}, {"oscb_wt", 1.0f}, {"oscb_oct", -1.0f}, {"oscb_semi", 0.0f}, {"oscb_fine", 8.0f}, {"oscb_level", 0.72f}, // Sharktooth!
                {"sub_on", 1.0f},  {"sub_oct", -2.0f}, {"sub_level", 0.56f}, {"sub_direct", 1.0f}, // OSC 3: 32' Sub, KB Control ON!
                {"lfo3_shape", 3.0f}, // OSC 3 Wave: 3=Square 50%! (0=Tri, 1=RevSaw, 2=Saw, 3=Sqr, 4=Wide, 5=Narrow)
                {"osca_warp_mode", 0.0f}, // OSC 3 LO Range (0=Audio, 1=LO LFO)
                {"osca_blend", 1.0f},     // MODULATION MIX (0=OSC3/FEG, 1=NOISE/LFO)
                {"osca_detune", 0.45f},   // 2022 Velocity/Aftertouch expression depth
                {"noise_on", 0.0f}, {"noise_type", 0.0f}, {"noise_level", 0.20f},
                {"flt_on", 1.0f}, {"flt_mode", 1.0f}, {"flt_cutoff", 480.0f}, {"flt_res", 0.26f}, {"flt_drive", 0.22f}, {"flt_fat", 0.42f}, {"flt_keytrack", 0.67f},
                {"flt2_on", 0.0f}, {"flt2_mode", 2.0f}, {"flt2_parallel", 0.0f}, // flt2_on=A-440, flt2_mode=KB1(1/3)+KB2(2/3), flt2_parallel=DECAY switch (OFF=snappy bass!)
                {"env1_attack", 0.003f}, {"env1_decay", 0.18f}, {"env1_sustain", 0.76f}, {"env1_release", 0.18f},
                {"env2_attack", 0.003f}, {"env2_decay", 0.28f}, {"env2_sustain", 0.14f}, {"env2_release", 0.28f},
                {"lfo1_shape", 0.0f}, {"lfo1_rate", 5.4f}, {"lfo2_shape", 2.0f}, // lfo2_shape: bit0=FEG, bit1=LFO (default OSC3 + LFO!)
                {"mod1_src", 2.0f}, {"mod1_dst", 11.0f}, {"mod1_amt", 0.58f}, // AMOUNT OF CONTOUR (0..4 oct)
                {"mod2_src", 4.0f}, {"mod2_dst", 0.0f},  {"mod2_amt", 0.0f},  // OSCILLATOR MODULATION rocker
                {"mod3_src", 4.0f}, {"mod3_dst", 11.0f}, {"mod3_amt", 0.0f}   // FILTER MODULATION rocker
            };
            break;

        case Model_Patchwerk2600: // 1971/FS ARP 2600 (3-VCO + 4014 Ring Mod + 4012/4072 24dB VCF + S&H + Physical Spring Tank!)
            p = {
                {"synth_model", 7.0f}, {"poly_mode", 1.0f}, {"glide_time", 0.05f}, {"vintage_drift", 0.20f},
                {"osca_on", 1.0f}, {"osca_engine", 0.0f}, {"osca_wt", 0.0f}, {"osca_oct", 0.0f}, {"osca_level", 0.78f}, // VCO-1 Square!
                {"osca_warp_mode", 0.0f}, {"osca_warp_amt", 0.16f}, // 4014 Ring Mod subtle sheen!
                {"osca_blend", 0.55f}, {"osca_detune", 0.12f}, // VCA AR<->ADSR blend, S&H Lag Slew
                {"oscb_on", 1.0f}, {"oscb_engine", 0.0f}, {"oscb_wt", 0.0f}, {"oscb_oct", -1.0f}, {"oscb_semi", 0.0f}, {"oscb_fine", -6.0f},
                {"oscb_wt_pos", 0.36f}, {"oscb_warp_amt", 0.18f}, {"oscb_level", 0.64f}, // VCO-2 Variable Pulse!
                {"sub_on", 1.0f}, {"sub_shape", 0.0f}, {"sub_oct", -1.0f}, {"sub_level", 0.44f}, {"sub_direct", 0.0f}, // VCO-3 Saw, RM AC!
                {"noise_on", 0.0f}, {"noise_level", 0.18f}, {"noise_pitch", 0.50f}, // Continuous Noise Color (0.5 = Pink!)
                {"flt_on", 1.0f}, {"flt_mode", 0.0f}, {"flt_cutoff", 1050.0f}, {"flt_res", 0.36f}, {"flt_drive", 0.18f}, {"flt_fat", 0.0f}, {"flt_keytrack", 0.60f},
                {"flt2_mode", 0.0f}, // S&H route: 0=VCF, 1=VCF+VCO1/2 (R2-D2!)
                {"env1_attack", 0.004f}, {"env1_decay", 0.48f}, {"env1_sustain", 0.64f}, {"env1_release", 0.24f}, // ADSR
                {"env2_attack", 0.004f}, {"env2_decay", 0.34f}, {"env2_sustain", 0.18f}, {"env2_release", 0.22f}, // AR
                {"lfo1_shape", 5.0f}, {"lfo1_rate", 5.2f}, {"lfo3_shape", 0.0f}, // S&H Internal Clock, VCO-2 AUDIO/LF
                {"mod1_src", 2.0f}, {"mod1_dst", 11.0f}, {"mod1_amt", 0.54f}, // ADSR -> VCF
                {"mod2_src", 4.0f}, {"mod2_dst", 0.0f},  {"mod2_amt", 0.0f},  // FM1 (VCO-2 Sine -> VCO-1)
                {"mod3_src", 4.0f}, {"mod3_dst", 3.0f},  {"mod3_amt", 0.0f},  // FM2 (VCO-1 Sqr -> VCO-2)
                {"mod4_src", 4.0f}, {"mod4_dst", 11.0f}, {"mod4_amt", 0.0f},  // S&H Level
                {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.58f}, {"fx_reverb_damp", 0.50f}, {"fx_reverb_mix", 0.26f}
            };
            break;

        case Model_Viper20: // 1978 Korg MS-20 / MS-20 FS (Rev 1 Korg-35 6dB HPF + 12dB LPF Diode Sallen-Key, VCO-2 Ring Mod, EG-1 DAR, EG-2 HADSR, ESP OD!)
            p = {
                {"synth_model", 8.0f}, {"poly_mode", 1.0f}, {"glide_time", 0.03f}, {"vintage_drift", 0.16f},
                {"osca_on", 1.0f}, {"osca_engine", 0.0f}, {"osca_wt_pos", 0.40f}, {"osca_warp_amt", 0.15f}, {"osca_detune", 0.50f}, {"osca_oct", -1.0f}, {"osca_fine", 0.0f}, {"osca_level", 0.85f},
                {"oscb_on", 1.0f}, {"oscb_engine", 0.0f}, {"oscb_wt_pos", 0.40f}, {"oscb_oct", 0.0f}, {"oscb_semi", 0.0f}, {"oscb_fine", 7.0f}, {"oscb_level", 0.64f},
                {"sub_on", 0.0f}, {"sub_direct", 0.0f}, {"sub_level", 0.18f}, {"noise_level", 0.0f},
                {"flt_on", 1.0f}, {"flt_mode", 0.0f}, {"flt_cutoff", 1150.0f}, {"flt_res", 0.54f}, {"flt_drive", 0.34f}, {"flt_fat", 0.0f}, {"flt_keytrack", 0.36f},
                {"flt2_on", 1.0f}, {"flt2_mode", 2.0f}, {"flt2_cutoff", 68.0f}, {"flt2_res", 0.48f}, {"flt2_drive", 0.0f},
                {"lfo1_rate", 4.2f},
                {"env1_attack", 0.003f}, {"env1_decay", 0.36f}, {"env1_sustain", 0.68f}, {"env1_release", 0.16f},
                {"env2_attack", 0.001f}, {"env2_decay", 0.14f}, {"env2_sustain", 0.0f}, {"env2_release", 0.18f},
                {"mod1_amt", 0.54f}, {"mod2_amt", 0.0f}, {"mod3_amt", 0.0f}, {"mod4_amt", 0.0f},
                {"fx_dist_on", 0.0f}, {"fx_dist_type", 2.0f}, {"fx_dist_drive", 0.72f}, {"fx_dist_mix", 0.0f}
            };
            break;

        case Model_Acidline303: // 1982 Roland TB-303 Bass Line (C/2,C,C,C 18dB Diode Ladder + C13 Accent Cap + 60ms RC Slide + Acid Overdrive!)
            p = {
                {"synth_model", 9.0f}, {"poly_mode", 2.0f}, {"glide_time", 0.14f}, {"vintage_drift", 0.14f},
                {"osca_on", 1.0f}, {"osca_engine", 0.0f}, {"osca_wt_pos", 0.45f}, {"osca_oct", -1.0f}, {"osca_fine", 0.0f}, {"osca_rand_phase", 0.0f}, {"osca_level", 0.90f},
                {"sub_direct", 0.0f},
                {"flt_on", 1.0f}, {"flt_mode", 1.0f}, {"flt_cutoff", 440.0f}, {"flt_res", 0.68f}, {"flt_drive", 0.36f}, {"flt_fat", 0.50f}, {"flt_keytrack", 0.0f},
                {"env1_attack", 0.002f}, {"env1_decay", 0.34f}, {"env1_sustain", 0.58f}, {"env1_release", 0.028f},
                {"env2_attack", 0.002f}, {"env2_decay", 0.28f}, {"env2_sustain", 0.0f}, {"env2_release", 0.06f},
                {"mod1_src", 2.0f}, {"mod1_dst", 11.0f}, {"mod1_amt", 0.72f},
                {"mod2_src", 7.0f}, {"mod2_dst", 11.0f}, {"mod2_amt", 0.58f},
                {"fx_dist_on", 1.0f}, {"fx_dist_type", 2.0f}, {"fx_dist_drive", 0.42f}, {"fx_dist_mix", 0.30f}
            };
            break;

        case Model_Pulse101: // 1982 Roland SH-101 / ACB (CEM3340 Simultaneous Pulse+Saw+CMOS Sub-Divider + IR3109 24dB + VCA GATE/LFO TRIG + Tone/Crusher!)
            p = {
                {"synth_model", 10.0f}, {"poly_mode", 1.0f}, {"glide_time", 0.04f}, {"vintage_drift", 0.10f},
                {"osca_on", 1.0f}, {"osca_engine", 0.0f}, {"osca_blend", 0.65f}, {"osca_level", 0.85f},
                {"osca_warp_mode", 1.0f}, {"osca_warp_amt", 0.30f}, {"osca_oct", -1.0f}, {"osca_fine", 0.0f}, {"osca_rand_phase", 0.0f},
                {"sub_on", 1.0f}, {"sub_shape", 0.0f}, {"sub_oct", -1.0f}, {"sub_level", 0.68f}, {"sub_direct", 0.0f},
                {"noise_level", 0.0f},
                {"flt_on", 1.0f}, {"flt_mode", 1.0f}, {"flt_cutoff", 680.0f}, {"flt_res", 0.34f}, {"flt_drive", 0.52f}, {"flt_fat", 0.0f}, {"flt_keytrack", 0.50f},
                {"flt2_mode", 0.0f},
                {"lfo1_shape", 1.0f}, {"lfo1_rate", 4.5f},
                {"env1_attack", 0.002f}, {"env1_decay", 0.32f}, {"env1_sustain", 0.52f}, {"env1_release", 0.14f},
                {"mod1_amt", 0.58f}, {"mod2_amt", 0.0f}, {"mod3_amt", 0.0f}
            };
            break;

        case Model_ModelV: // Model V — CHIMERA Physical Airway Vocal & Singing Synth (Lush Ethereal Female Choir!)
            p = {
                {"synth_model", 11.0f}, {"poly_mode", 0.0f}, {"glide_time", 0.05f}, {"vintage_drift", 0.12f},
                {"osca_on", 1.0f}, {"osca_wt", 0.0f}, {"osca_wt_pos", 0.42f}, {"osca_warp_amt", 0.36f},
                {"osca_detune", 0.58f}, {"osca_blend", 0.22f}, {"osca_level", 0.84f},
                {"oscb_on", 1.0f}, {"oscb_wt", 1.0f}, {"oscb_wt_pos", 0.48f}, {"oscb_warp_amt", 0.22f},
                {"oscb_detune", 0.56f}, {"oscb_blend", 0.14f},
                {"flt_on", 0.0f}, {"flt_res", 0.50f}, {"flt_drive", 0.06f},
                {"lfo1_rate", 5.4f}, {"mod1_amt", 0.30f},
                {"fx_eq_on", 1.0f}, {"fx_eq_low", 1.0f}, {"fx_eq_mid", 1.5f}, {"fx_eq_high", 2.0f},
                {"fx_chorus_on", 1.0f}, {"fx_chorus_rate", 0.45f}, {"fx_chorus_depth", 0.42f}, {"fx_chorus_mix", 0.30f},
                {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.82f}, {"fx_reverb_damp", 0.32f}, {"fx_reverb_mix", 0.38f},
                {"fx_shimmer_on", 1.0f}, {"fx_shimmer_amt", 0.45f}, {"fx_shimmer_tone", 0.65f}, {"fx_shimmer_mix", 0.24f}
            };
            break;

        case Model_NomadII: // 1972-1978 ARP Odyssey (Rev I 4023 / Rev II 4035 / Rev III 4075) Duophonic Sync/XOR-Ring/S&H Synth
            p = {
                {"synth_model", 12.0f}, {"poly_mode", 0.0f}, {"glide_time", 0.04f}, {"vintage_drift", 0.16f},
                {"osca_on", 1.0f}, {"osca_engine", 0.0f}, {"osca_oct", 0.0f}, {"osca_fine", 0.0f},
                {"osca_wt_pos", 0.15f}, {"osca_warp_mode", 1.0f}, {"osca_warp_amt", 0.25f}, {"osca_detune", 0.45f}, {"osca_level", 0.80f},
                {"oscb_on", 1.0f}, {"oscb_engine", 0.0f}, {"oscb_semi", 0.0f}, {"oscb_fine", 8.0f},
                {"oscb_wt_pos", 0.20f}, {"oscb_warp_amt", 0.10f}, {"oscb_level", 0.72f},
                {"sub_direct", 0.0f}, {"noise_on", 1.0f}, {"noise_type", 0.0f}, {"noise_level", 0.0f},
                {"flt_route_a", 1.0f}, {"flt_route_b", 1.0f}, // VCO1=SAW, VCO2=PULSE
                {"flt_on", 1.0f}, {"flt_mode", 1.0f}, {"flt_cutoff", 1320.0f}, {"flt_res", 0.36f}, {"flt_drive", 0.18f}, {"flt_fat", 0.08f}, {"flt_keytrack", 0.65f},
                {"flt2_on", 1.0f}, {"flt2_mode", 2.0f}, {"flt2_cutoff", 22.0f}, {"flt2_res", 0.0f}, {"flt2_parallel", 0.0f},
                {"env1_attack", 0.005f}, {"env1_decay", 0.42f}, {"env1_sustain", 0.74f}, {"env1_release", 0.24f},
                {"env2_attack", 0.005f}, {"env2_decay", 0.01f}, {"env2_sustain", 1.0f}, {"env2_release", 0.22f},
                {"lfo1_shape", 5.0f}, {"lfo1_rate", 6.2f}, {"lfo1_mode", 0.0f},
                {"mod1_src", 2.0f}, {"mod1_dst", 11.0f}, {"mod1_amt", 0.56f},
                {"mod2_src", 4.0f}, {"mod2_dst", 3.0f},  {"mod2_amt", 0.0f},
                {"mod3_src", 1.0f}, {"mod3_dst", 4.0f},  {"mod3_amt", 0.0f},
                {"mod4_src", 4.0f}, {"mod4_dst", 11.0f}, {"mod4_amt", 0.45f},
                {"fx_chorus_on", 0.0f},
                {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.62f}, {"fx_reverb_damp", 0.42f}, {"fx_reverb_mix", 0.20f}
            };
            break;

        case Model_Vektor7: // 1983 Yamaha DX7 YM21280 OPS + YM21290 EGS + BA9221 12-Bit DAC (Iconic E.Piano 1!)
            p = {
                {"synth_model", 13.0f}, {"poly_mode", 0.0f}, {"vintage_drift", 0.02f},
                {"osca_on", 1.0f}, {"osca_engine", 2.0f}, {"osca_wt", 1.0f}, // Bank A Slot 2 = DX7 Alg #5 (3x2 E.Piano 1!)
                {"oscb_wt", 0.0f},        // Algorithm Bank A (0..3 -> all 32 DX7 algorithms!)
                {"osca_wt_pos", 0.18f},   // Mod Ratio = 1:1 warm Rhodes body
                {"osca_warp_amt", 0.48f}, // FM Index / Brilliance (DATA ENTRY)
                {"osca_detune", 0.24f},   // Lush DX7 carrier detune shimmer
                {"osca_blend", 0.60f},    // Tine / Bell harmonic balance
                {"osca_level", 0.85f},
                {"oscb_on", 1.0f}, {"oscb_engine", 2.0f},
                {"oscb_wt_pos", 0.96f},   // Tine Ratio = 14:1 (iconic DX7 E.Piano 1 tine!)
                {"oscb_warp_amt", 0.0f},  // Pure harmonic (0 = EP1, >0 = metallic bell shift)
                {"oscb_level", 0.60f},
                {"sub_direct", 1.0f},     // 1983 BA9221 12-Bit Floating-Point DAC ON!
                {"flt2_parallel", 1.0f},  // YM21280 OSC KEY SYNC ON!
                {"flt_on", 1.0f}, {"flt_mode", 0.0f}, {"flt_cutoff", 14200.0f}, {"flt_res", 0.0f},
                {"flt_drive", 0.26f},     // YM21280 Feedback Shifter (FL 0..7)
                {"flt_fat", 0.08f},       // DX7 LFO AMD (Tremolo Depth)
                {"flt_keytrack", 0.55f},  // YM21290 KRS (Keyboard Rate Scaling: crisp high keys!)
                {"env1_attack", 0.002f}, {"env1_decay", 2.40f}, {"env1_sustain", 0.12f}, {"env1_release", 0.62f},
                {"env2_attack", 0.001f}, {"env2_decay", 0.34f}, {"env2_sustain", 0.04f}, {"env2_release", 0.24f},
                {"env3_attack", 0.001f}, {"env3_decay", 0.028f},{"env3_sustain", 0.0f},  {"env3_release", 0.04f},
                {"lfo1_shape", 0.0f}, {"lfo1_rate", 4.6f},
                {"mod1_src", 4.0f}, {"mod1_dst", 3.0f},  {"mod1_amt", 0.05f}, // DX7 LFO PMD (Vibrato)
                {"mod2_src", 7.0f}, {"mod2_dst", 11.0f}, {"mod2_amt", 0.65f}, // Velocity -> FM Index (KVS!)
                {"mod3_src", 3.0f}, {"mod3_dst", 3.0f},  {"mod3_amt", 0.0f},  // DX7 Pitch EG Depth
                {"fx_chorus_on", 1.0f}, {"fx_chorus_rate", 0.55f}, {"fx_chorus_depth", 0.48f}, {"fx_chorus_mix", 0.34f},
                {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.72f}, {"fx_reverb_damp", 0.34f}, {"fx_reverb_mix", 0.24f}
            };
            break;

        case Model_ClavierII: // 1980-1984 NED Synclavier II 24-Harmonic Additive + FM 4-Partial + Timbre Frames + RTE (Glass Harp!)
            p = {
                {"synth_model", 14.0f}, {"poly_mode", 0.0f}, {"vintage_drift", 0.01f},
                {"osca_on", 1.0f}, {"osca_engine", 4.0f}, {"osca_wt", 1.0f}, // Bank 1 = Glass Harp 24-Harmonic Additive!
                {"oscb_wt", 0.0f},        // Timbre Frame Mode (0=24H Static, 1=2-Frame Splice, 2=4-Frame Wave, 3=8-Bit ABLE!)
                {"osca_wt_pos", 0.62f},   // 24-Harmonic Brightness / Frame Morph
                {"osca_warp_amt", 0.36f}, // Clean Key-Scaled FM Index
                {"osca_detune", 0.28f},   // Lush 4-Partial Stereo Detune Spread
                {"osca_blend", 0.52f},    // Partial 3-4 Upper Shimmer Layer Mix
                {"osca_level", 0.80f},
                {"oscb_on", 1.0f}, {"oscb_engine", 4.0f},
                {"oscb_wt_pos", 0.58f},   // FM Ratio = 2.756 (glassy crystalline bell/harp ratio!)
                {"oscb_warp_amt", 0.04f}, // Subtle FM Shimmer Fine Detune
                {"oscb_semi", 12.0f},     // Partial 3-4 Pitch Offset (+12st octave shimmer)
                {"oscb_level", 0.52f},
                {"sub_direct", 0.0f},     // Dynamic Stereo Panning Orbit (0=Fixed Stereo, 1=Animated Pan!)
                {"flt2_parallel", 0.0f},  // Manual p.48 Inverted Dynamic RTE (1=Harder velocity -> faster attack!)
                {"flt_on", 1.0f}, {"flt_mode", 0.0f}, {"flt_cutoff", 10800.0f}, {"flt_res", 0.0f},
                {"flt_drive", 0.22f},     // Silky Air Sheen!
                {"flt_fat", 0.0f},        // Staggered Partial 3-4 Envelope Delay (0..350 ms!)
                {"env1_attack", 0.008f}, {"env1_decay", 2.20f}, {"env1_sustain", 0.36f}, {"env1_release", 1.25f}, // Volume Envelope (VE)
                {"env2_attack", 0.004f}, {"env2_decay", 0.68f}, {"env2_sustain", 0.14f}, {"env2_release", 0.55f}, // Harmonic Envelope (HE)
                {"lfo1_shape", 0.0f}, {"lfo1_rate", 4.5f},
                {"mod1_src", 4.0f}, {"mod1_dst", 3.0f}, {"mod1_amt", 0.04f},  // Gentle Vibrato w/ Attack Ramp
                {"mod2_src", 7.0f}, {"mod2_dst", 11.0f}, {"mod2_amt", 0.52f}, // Velocity -> Harmonic/FM Expression (RTE!)
                {"fx_chorus_on", 1.0f}, {"fx_chorus_rate", 0.42f}, {"fx_chorus_depth", 0.40f}, {"fx_chorus_mix", 0.26f},
                {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.84f}, {"fx_reverb_damp", 0.34f}, {"fx_reverb_mix", 0.34f},
                {"fx_shimmer_on", 0.0f}, {"fx_shimmer_amt", 0.42f}, {"fx_shimmer_tone", 0.65f}, {"fx_shimmer_mix", 0.16f}
            };
            break;

        case Model_Hexa6: // 1981 Korg Polysix KLM-366 (6x SSM2044 + SSM2056) + KLM-368 (3x MN3004 BBD Ensemble + NE571)!
            p = {
                {"synth_model", 15.0f}, {"poly_mode", 0.0f}, {"glide_time", 0.08f}, {"vintage_drift", 0.24f},
                {"osca_on", 1.0f}, {"osca_engine", 0.0f}, {"osca_oct", 0.0f}, {"osca_fine", 0.0f},
                {"osca_wt_pos", 0.24f},   // 0.0..0.45 = Rich Sawtooth, 0.45..0.80 = Variable Pulse, 0.80..1.0 = PWM!
                {"osca_warp_amt", 0.38f}, // Dedicated Polysix PWM Depth
                {"osca_level", 0.82f},
                {"sub_on", 1.0f}, {"sub_shape", 3.0f}, {"sub_oct", -1.0f}, {"sub_level", 0.34f}, // Phase-locked Square Sub -1/-2 Oct!
                {"sub_direct", 0.0f},     // VCA MODE: 0 = SSM2056 EG, 1 = GATE (Organ Gate, Service Manual p.1!)
                {"oscb_wt", 3.0f},        // KLM-368 BBD FX Mode: 0=OFF, 1=CHORUS (120..60k), 2=PHASE (300..100k), 3=ENSEMBLE (100..30k)!
                {"oscb_wt_pos", 0.52f},   // BBD FX Speed / Intensity
                {"oscb_blend", 0.72f},    // BBD FX Wet Depth / Stereo Spread
                {"flt_on", 1.0f}, {"flt_mode", 1.0f}, {"flt_cutoff", 1650.0f}, {"flt_res", 0.28f},
                {"flt_drive", 0.46f},     // VCA ATTENUATOR (-10dB..+10dB, 0.5=0dB nominal, Manual p.1!)
                {"flt_keytrack", 0.55f},  // 0 ~ 150% KBD TRK (Manual p.1!)
                {"flt2_mode", 0.0f},      // MG MOD DEST: 0 = VCO, 1 = VCF, 2 = VCA (Manual p.1!)
                {"env1_attack", 0.18f}, {"env1_decay", 1.25f}, {"env1_sustain", 0.82f}, {"env1_release", 1.15f}, // SSM2056 ADSR
                {"env2_attack", 0.18f}, {"env2_decay", 1.25f}, {"env2_sustain", 0.82f}, {"env2_release", 1.15f},
                {"lfo1_shape", 0.0f}, {"lfo1_rate", 4.6f},  // MG Frequency
                {"lfo2_shape", 0.0f}, {"lfo2_rate", 0.75f}, // Independent PWM Speed (max 20 Hz!)
                {"mod1_src", 2.0f}, {"mod1_dst", 11.0f}, {"mod1_amt", 0.42f}, // SSM2056 EG -> SSM2044 Cutoff Intensity
                {"mod2_src", 4.0f}, {"mod2_dst", 3.0f},  {"mod2_amt", 0.06f}, // MG Level (routed to VCO/VCF/VCA!)
                {"fx_chorus_on", 0.0f}, // Native KLM-368 3x MN3004 3-Phase BBD Ensemble handles stereo magic!
                {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.76f}, {"fx_reverb_damp", 0.36f}, {"fx_reverb_mix", 0.24f}
            };
            break;

        case Model_PageIIx: // Fairlight CMI Series IIx (1983 CMI-01 Channel Card + 8-Bit Multiplying DAC + SSM2045 Tracking Filter!)
            p = {
                {"synth_model", 16.0f}, {"poly_mode", 0.0f}, {"vintage_drift", 0.04f},
                {"osca_on", 1.0f}, {"osca_engine", 4.0f}, {"osca_wt", 0.0f}, // 0 = ARR1.VC (Iconic Fairlight Breath-Choir!)
                {"osca_wt_pos", 0.45f},   // Page D Time-Spectral Morph / Segment Speed
                {"osca_warp_amt", 0.72f}, // CMI-01 Variable Sample Clock (8.5..30.2 kHz -> ~19.8 kHz classic IIx!)
                {"osca_detune", 0.28f},   // Subtle 8-voice stereo richness
                {"osca_level", 0.84f},
                {"sub_direct", 0.0f},     // CMI-01 CLK TRK: 0=Fixed Clock, 1=Authentic Pitch-Tracked Variable Sample Clock!
                {"oscb_on", 1.0f}, {"oscb_engine", 4.0f}, {"oscb_wt", 0.0f}, // Page 7 Loop Mode: 0=FWD LOOP, 1=PING-PONG, 2=1-SHOT ($7F)!
                {"oscb_wt_pos", 0.48f},   // Breath / Bow / Chiff Attack Layer!
                {"flt_on", 1.0f}, {"flt_mode", 1.0f}, {"flt_cutoff", 6400.0f}, {"flt_res", 0.16f},
                {"flt_drive", 0.36f},     // Authentic CMI-01 8-Bit Linear Waveform DAC + Vref Envelope DAC!
                {"flt_keytrack", 0.70f},  // Page 7 F=1..15 SSM2045 pitch-tracking analog anti-alias filter!
                {"env1_attack", 0.065f}, {"env1_decay", 1.40f}, {"env1_sustain", 0.84f}, {"env1_release", 0.95f},
                {"env2_attack", 0.035f}, {"env2_decay", 1.10f}, {"env2_sustain", 0.38f}, {"env2_release", 0.75f},
                {"lfo1_shape", 0.0f}, {"lfo1_rate", 4.8f},
                {"mod1_src", 4.0f}, {"mod1_dst", 3.0f}, {"mod1_amt", 0.03f},
                {"fx_chorus_on", 1.0f}, {"fx_chorus_rate", 0.38f}, {"fx_chorus_depth", 0.36f}, {"fx_chorus_mix", 0.24f},
                {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.84f}, {"fx_reverb_damp", 0.36f}, {"fx_reverb_mix", 0.34f}
            };
            break;

        case Model_Linear50: // Roland D-50 (1987 LA-32 Chip) — Iconic I-11 "Fantasia" (Structure 3: PCM Bell + Warm TVF + 2-Band EQ + Chorus & Hall!)
            p = {
                {"synth_model", 17.0f}, {"poly_mode", 0.0f}, {"vintage_drift", 0.04f},
                {"osca_on", 1.0f}, {"osca_engine", 4.0f}, {"osca_wt", 2.0f}, // Structure 3: P (PCM Attack) + S (Warm Synth TVF)!
                {"osca_wt_pos", 0.62f},   // PCM Attack Decay / Presence
                {"osca_warp_amt", 0.25f}, // Ring Modulator Depth (active in Structures 2, 4, 5, 7)
                {"osca_blend", 0.48f},    // XY Joystick X: Partial 1 (PCM) <-> Partial 2 (Synth) Balance!
                {"osca_detune", 0.34f},   // Lush 1987 Dual-Tone Stereo Detune Spread
                {"osca_level", 0.86f},
                {"sub_direct", 1.0f},     // Built-In 2-Band Digital Tone EQ ON (Low Shelf 180Hz + High Presence Bell 4.2kHz!)
                {"oscb_on", 1.0f}, {"oscb_engine", 0.0f}, {"oscb_wt", 0.0f}, // PCM Wave 0: FANTASIA BELL!
                {"oscb_wt_pos", 0.24f},   // Synth WG Shape (0=LA-32 PW Sawtooth -> 1=50..97% Pulse!)
                {"oscb_warp_amt", 0.36f}, // Synth WG PWM Depth (modulates BOTH Sawtooth & Square on D-50!)
                {"oscb_semi", 0.0f},      // Lower/Partial 2 Semitone Offset
                {"oscb_level", 0.72f},
                {"flt_on", 1.0f}, {"flt_mode", 1.0f}, {"flt_cutoff", 2650.0f}, {"flt_res", 0.22f}, // XY Joystick Y: Digital 24dB TVF!
                {"flt_drive", 0.18f},     // 1987 32 kHz Digital DAC Warmth
                {"flt_fat", 0.44f},       // 2-Band Digital Tone EQ Depth!
                {"flt_keytrack", 0.50f},
                {"env1_attack", 0.008f}, {"env1_decay", 1.85f}, {"env1_sustain", 0.82f}, {"env1_release", 1.45f}, // TVA
                {"env2_attack", 0.32f},  {"env2_decay", 1.40f}, {"env2_sustain", 0.42f}, {"env2_release", 1.10f}, // TVF
                {"env3_attack", 0.002f}, {"env3_decay", 0.045f}, {"env3_sustain", 0.0f}, {"env3_release", 0.12f}, // P-ENV (Common Pitch Env!)
                {"lfo1_shape", 0.0f}, {"lfo1_rate", 4.2f},
                {"mod1_src", 2.0f}, {"mod1_dst", 11.0f}, {"mod1_amt", 0.34f}, // TVF Envelope Depth!
                {"mod2_src", 4.0f}, {"mod2_dst", 3.0f},  {"mod2_amt", 0.03f},
                {"mod3_src", 3.0f}, {"mod3_dst", 0.0f},  {"mod3_amt", 0.0f},  // P-ENV Depth (+/-2 octaves!)
                {"fx_chorus_on", 1.0f}, {"fx_chorus_rate", 0.52f}, {"fx_chorus_depth", 0.54f}, {"fx_chorus_mix", 0.42f},
                {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.86f}, {"fx_reverb_damp", 0.30f}, {"fx_reverb_mix", 0.38f},
                {"fx_delay_on", 0.0f},  {"fx_delay_time_l", 0.25f}, {"fx_delay_time_r", 0.375f}, {"fx_delay_fb", 0.34f}, {"fx_delay_mix", 0.22f}
            };
            break;

        case Model_MeridianM1: // 1988 Korg M1 (KLM-1266 Dual MB87404 VDF I/II + KLM-1261 32kHz PCM54HP DAC + NJM5532S 24dB Recon!)
            p = {
                {"synth_model", 18.0f}, {"poly_mode", 0.0f}, {"vintage_drift", 0.02f},
                {"osca_on", 1.0f}, {"osca_engine", 4.0f}, {"osca_wt", 2.0f}, // OSC 1: 2 = UNIVERSE CHOIR!
                {"osca_wt_pos", 0.64f},   // PCM Attack / Chiff Presence
                {"osca_warp_amt", 0.14f}, // Pitch Attack Snap EG
                {"osca_blend", 0.46f},    // OSC 1 <-> OSC 2 Double Mix (0=Single, 0.5=50/50 Double!)
                {"osca_detune", 0.32f},   // Lush 1988 Double-Mode Stereo Detune
                {"osca_level", 0.88f},
                {"sub_direct", 1.0f},     // KLM-1261 32 kHz PCM54HP S/H + 24dB NJM5532S Analog Reconstruction Filter ON!
                {"oscb_on", 1.0f}, {"oscb_engine", 4.0f}, {"oscb_wt", 3.0f}, // OSC 2: 3 = LORE / BELL SHIMMER!
                {"oscb_warp_amt", 0.28f}, // OSC 2 Start Delay (0..250 ms — classic M1 Universe staggered choir bloom!)
                {"oscb_semi", 12.0f},     // OSC 2 Octave Interval (+12 st shimmer!)
                {"oscb_level", 0.78f},
                {"flt_on", 1.0f}, {"flt_mode", 0.0f}, {"flt_cutoff", 3800.0f}, {"flt_res", 0.06f}, // MB87404 VDF I (12dB Digital!)
                {"flt2_cutoff", 7200.0f}, // Independent MB87404 VDF II for OSC 2 Lore shimmer!
                {"flt_drive", 0.24f},     // 1988 Burr-Brown PCM54HP 16-bit/32kHz DAC Punch & Presence!
                {"flt_keytrack", 0.55f},
                {"env1_attack", 0.16f},  {"env1_decay", 1.90f}, {"env1_sustain", 0.84f}, {"env1_release", 1.65f}, // VDA
                {"env2_attack", 0.24f},  {"env2_decay", 1.50f}, {"env2_sustain", 0.45f}, {"env2_release", 1.25f}, // VDF EG
                {"lfo1_shape", 0.0f}, {"lfo1_rate", 4.6f}, // Pitch/VDF MG
                {"mod1_src", 2.0f}, {"mod1_dst", 11.0f}, {"mod1_amt", 0.36f}, // VDF EG Intensity!
                {"mod2_src", 7.0f}, {"mod2_dst", 11.0f}, {"mod2_amt", 0.22f}, // Velocity -> VDF Brightness!
                {"fx_chorus_on", 1.0f}, {"fx_chorus_rate", 0.46f}, {"fx_chorus_depth", 0.48f}, {"fx_chorus_mix", 0.34f},
                {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.88f}, {"fx_reverb_damp", 0.32f}, {"fx_reverb_mix", 0.40f},
                {"fx_delay_on", 0.0f},  {"fx_delay_time_l", 0.375f}, {"fx_delay_time_r", 0.50f}, {"fx_delay_fb", 0.32f}, {"fx_delay_mix", 0.20f}
            };
            break;

        case Model_VirtuosoVL1: // Yamaha VL1 (1994) — Iconic Virtual Acoustic Breathy Tenor Saxophone (Conical Single-Reed Waveguide!)
            p = {
                {"synth_model", 19.0f}, {"poly_mode", 2.0f}, {"glide_time", 0.045f}, {"vintage_drift", 0.06f},
                {"osca_on", 1.0f}, {"osca_engine", 3.0f}, {"osca_wt", 0.0f}, // 0 = BREATHY TENOR SAX!
                {"osca_wt_pos", 0.68f},   // CS1: Breath Pressure / Bow Velocity
                {"osca_warp_amt", 0.52f}, // CS2: Embouchure (Reed Stiffness / Lip Tension / Jet Offset / Bow Pressure)
                {"osca_blend", 0.46f},    // Bore Damping / Wall Absorption (0=dark warm wood -> 1=bright open brass!)
                {"osca_detune", 0.50f},   // Instrument Body Size / Formant Scale (0.5=neutral)
                {"osca_level", 0.90f},
                {"oscb_on", 1.0f}, {"oscb_engine", 3.0f},
                {"oscb_wt_pos", 0.14f},   // Growl (28 Hz throat-flutter modulation!)
                {"oscb_warp_amt", 0.28f}, // Breath / Rosin Air Turbulence
                {"flt_on", 1.0f}, {"flt_mode", 0.0f}, {"flt_cutoff", 2600.0f}, {"flt_res", 0.32f}, // Throat / Body Formant!
                {"flt_drive", 0.22f},     // Scream / Overblow Nonlinearity!
                {"flt_fat", 0.0f},        // 3-Point Mixing: Variable Bore/String Tap Location (Manual pp.48-50!)
                {"sub_direct", 0.0f},     // VL1 Modifier #1: Harmonic Enhancer ON/OFF (Manual pp.51-53!)
                {"flt2_mode", 0.0f},      // VL1 Modifiers #4/#5: 0=BODY, 1=IMPULSE EXPANDER, 2=WOOD RESONATOR!
                {"flt2_parallel", 0.0f},  // 3-Point Mixing: Tap Sign (0 = +, 1 = -, Manual p.50!)
                {"flt_keytrack", 0.35f},
                {"env1_attack", 0.042f}, {"env1_decay", 0.55f}, {"env1_sustain", 0.88f}, {"env1_release", 0.26f}, // Acoustic Amp
                {"env2_attack", 0.055f}, {"env2_decay", 0.45f}, {"env2_sustain", 0.72f}, {"env2_release", 0.20f}, // Breath Contour!
                {"lfo1_shape", 0.0f}, {"lfo1_rate", 5.2f},
                {"mod1_src", 2.0f}, {"mod1_dst", 11.0f}, {"mod1_amt", 0.24f}, // Breath Env -> Throat Formant
                {"mod2_src", 7.0f}, {"mod2_dst", 11.0f}, {"mod2_amt", 0.28f}, // Velocity -> Breath Brightness
                {"fx_chorus_on", 0.0f}, {"fx_chorus_mix", 0.16f},
                {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.76f}, {"fx_reverb_damp", 0.38f}, {"fx_reverb_mix", 0.30f},
                {"fx_delay_on", 0.0f},  {"fx_delay_time_l", 0.25f}, {"fx_delay_time_r", 0.375f}, {"fx_delay_fb", 0.28f}, {"fx_delay_mix", 0.18f}
            };
            break;

        case Model_Colossus55: // 1973 Moog System 55 — Monumental 3x 921B VCO + CP3A + 904A/B/C Ladder + 914 12-Band Fixed Filter Bank + 960 Seq!
            p = {
                {"synth_model", 20.0f}, {"poly_mode", 1.0f}, {"glide_time", 0.032f}, {"vintage_drift", 0.22f},
                {"osca_on", 1.0f}, {"osca_engine", 0.0f}, {"osca_wt", 1.0f}, // 921B Combo: 0=Triple Saw, 1=Saw+Sq+Sub, 2=Pulse+Tri+Saw, 3=Hollow Tri/Sine
                {"osca_wt_pos", 0.50f},   // 921B Pulse Width / Harmonic Symmetry
                {"osca_warp_amt", 0.22f}, // 921A Clamping / Hard-Sync Punch!
                {"osca_detune", 0.24f},   // 921B Triple-VCO Analog Detune
                {"osca_blend", 0.34f},    // 914 Fixed Filter Bank Wet/Dry Depth
                {"osca_level", 0.88f},
                {"oscb_on", 1.0f}, {"oscb_engine", 0.0f}, {"oscb_wt", 1.0f}, // 914 FFB Profile (0=Bypass, 1=Carlos Cello..7=Deep Sub)
                {"oscb_wt_pos", 0.50f},   // 914 FFB Spectral Tilt (125Hz <-> 5.6kHz)
                {"oscb_warp_amt", 0.08f}, // 921B #3 -> VCO1/904A Audio-Rate Modular FM!
                {"oscb_semi", 0.0f}, {"oscb_level", 0.72f},
                {"sub_on", 1.0f}, {"sub_shape", 2.0f}, {"sub_oct", -1.0f}, {"sub_level", 0.62f}, // 921B #3 Sub / Bass!
                {"flt_on", 1.0f}, {"flt_mode", 0.0f}, // 904C Filter Coupler: 0=904A LP, 1=Series BP, 2=Parallel Notch, 3=904B HP
                {"flt_cutoff", 1380.0f}, {"flt_res", 0.28f}, // 904A 24dB Ladder LPF
                {"flt_drive", 0.42f},     // CP3A Discrete Transistor Mixer Asymmetrical Overdrive!
                {"flt_fat", 0.46f}, {"flt_keytrack", 0.45f},
                {"flt2_on", 1.0f}, {"flt2_mode", 3.0f}, {"flt2_cutoff", 85.0f}, {"flt2_res", 0.12f}, // 904B 24dB HPF
                {"env1_attack", 0.004f}, {"env1_decay", 0.65f}, {"env1_sustain", 0.82f}, {"env1_release", 0.32f}, // 911 EG1 -> 902 VCA
                {"env2_attack", 0.008f}, {"env2_decay", 0.58f}, {"env2_sustain", 0.28f}, {"env2_release", 0.38f}, // 911 EG2 -> 904A/B VCF
                {"lfo1_shape", 0.0f}, {"lfo1_rate", 4.6f},
                {"mod1_src", 2.0f}, {"mod1_dst", 11.0f}, {"mod1_amt", 0.52f}, // 911 EG2 -> 904A/B Cutoff Contour!
                {"mod2_src", 7.0f}, {"mod2_dst", 11.0f}, {"mod2_amt", 0.24f}, // Velocity -> 904A Brightness
                {"fx_chorus_on", 0.0f}, {"fx_chorus_mix", 0.18f},
                {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.78f}, {"fx_reverb_damp", 0.36f}, {"fx_reverb_mix", 0.26f},
                {"fx_delay_on", 0.0f},  {"fx_delay_time_l", 0.375f}, {"fx_delay_time_r", 0.25f}, {"fx_delay_fb", 0.36f}, {"fx_delay_mix", 0.24f}
            };
            break;

        case Model_Cobalt22: // 1982 PPG Wave 2.2 — Iconic German 8-Bit 64-Wave Glass Choir + Liquid Analog SSM2044 24dB Lowpass!
            p = {
                {"synth_model", 21.0f}, {"poly_mode", 0.0f}, {"glide_time", 0.0f}, {"vintage_drift", 0.12f},
                {"osca_on", 1.0f}, {"osca_engine", 1.0f}, {"osca_wt", 1.0f}, // WT 01 = GLASS CHOIR (0..7 PPG Wavetables!)
                {"osca_wt_pos", 0.28f},   // Starting Wave Position (0..63)
                {"osca_warp_amt", 0.56f}, // Waves Env (ENV2 -> Wavetable Scan Depth!)
                {"osca_detune", 0.28f},   // Dual-Osc Analog Stereo Detune
                {"osca_blend", 0.35f},    // LFO 1 -> Wavetable Sweep Depth!
                {"osca_level", 0.88f},
                {"oscb_on", 1.0f}, {"oscb_engine", 1.0f}, {"oscb_wt", 1.0f},
                {"oscb_semi", 12.0f},     // OSC B Octave Shimmer (+12 st, or 0 / +7)
                {"oscb_level", 0.56f},
                {"oscb_warp_amt", 0.52f}, // TRUE PPG 8-Bit Stepped Quantization & Digital Sparkle!
                {"sub_on", 0.0f}, {"sub_shape", 0.0f}, {"sub_oct", -1.0f}, {"sub_level", 0.0f}, // Authentic dual-osc PPG Wave 2.2!
                {"flt_on", 1.0f}, {"flt_mode", 1.0f}, {"flt_cutoff", 2950.0f}, {"flt_res", 0.26f}, // Analog SSM2044 24dB LPF!
                {"flt_drive", 0.24f},     // Warm SSM2044 +/-5V Analog OTA Drive
                {"flt_fat", 0.30f}, {"flt_keytrack", 0.52f}, // KF Keyfollow!
                {"env1_attack", 0.095f}, {"env1_decay", 1.40f}, {"env1_sustain", 0.84f}, {"env1_release", 1.25f}, // VCA Env
                {"env2_attack", 0.140f}, {"env2_decay", 1.65f}, {"env2_sustain", 0.42f}, {"env2_release", 1.10f}, // VCF + Waves Env!
                {"lfo1_shape", 0.0f}, {"lfo1_rate", 0.62f},
                {"mod1_src", 2.0f}, {"mod1_dst", 11.0f}, {"mod1_amt", 0.44f}, // VCF Env -> SSM2044 Cutoff!
                {"mod2_src", 7.0f}, {"mod2_dst", 11.0f}, {"mod2_amt", 0.22f}, // Velocity -> SSM2044 Brightness
                {"fx_chorus_on", 1.0f}, {"fx_chorus_rate", 0.42f}, {"fx_chorus_depth", 0.46f}, {"fx_chorus_mix", 0.34f},
                {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.86f}, {"fx_reverb_damp", 0.32f}, {"fx_reverb_mix", 0.36f},
                {"fx_delay_on", 0.0f},  {"fx_delay_time_l", 0.375f}, {"fx_delay_time_r", 0.50f}, {"fx_delay_fb", 0.36f}, {"fx_delay_mix", 0.22f}
            };
            break;

        case Model_PhaseZ1: // 1984 Casio CZ-101 — Iconic Patch #01 CZ Brass Ensemble (Phase Distortion SAW + RES I, LINE 1+1' Detune!)
            p = {
                {"synth_model", 22.0f}, {"poly_mode", 0.0f}, {"glide_time", 0.0f}, {"vintage_drift", 0.04f},
                {"osca_on", 1.0f}, {"osca_engine", 1.0f}, {"osca_wt", 0.0f}, // DCO 1 Wave 1 = 0: SAW (0..7 PD Waves!)
                {"osca_wt_pos", 0.34f},   // DCW 1 Base Phase Distortion Depth (0=pure sine, 1=max harmonic edge!)
                {"osca_warp_amt", 0.62f}, // DCW 1 Envelope Amount (ENV2 -> PD brightness sweep!)
                {"osca_detune", 0.26f},   // Line 1'/Line 2 Detune Cents (classic CZ dual-line stereo width!)
                {"osca_blend", 0.14f},    // DCO Pitch Transient Envelope Depth (ENV3 -> subtle brass lip pitch!)
                {"osca_level", 0.88f},
                {"oscb_on", 1.0f}, {"oscb_engine", 1.0f}, {"oscb_wt", 5.0f}, // DCO 2 / Alt Wave = 5: RS1 (Resonance I Saw!)
                {"oscb_wt_pos", 0.42f},   // DCW 2 Base Depth
                {"oscb_semi", 0.0f},      // Line 2 Semitone Offset (-24..+24 st)
                {"oscb_level", 0.62f},    // Line 2 Balance / Dual-Wave Alt Blend
                {"flt_on", 0.0f}, {"flt_mode", 1.0f}, // flt_mode = LINE SELECT (0=LINE 1, 1=LINE 1+1', 2=LINE 1+2', 3=LINE 2!)
                {"flt_cutoff", 9500.0f}, {"flt_res", 0.0f},
                {"flt_drive", 0.18f},     // NEC uPD933 14-Bit Digital Sheen & Warmth
                {"flt_keytrack", 0.42f},  // Authentic CZ-101 DCW Key Follow!
                {"flt2_on", 0.0f},        // RING MODULATION (0=OFF, 1=RING MOD ON!)
                {"noise_on", 0.0f}, {"noise_level", 0.0f}, // NOISE MODULATION (CZ digital LFSR noise!)
                {"env1_attack", 0.032f}, {"env1_decay", 0.65f}, {"env1_sustain", 0.84f}, {"env1_release", 0.34f}, // DCA Env
                {"env2_attack", 0.068f}, {"env2_decay", 0.82f}, {"env2_sustain", 0.56f}, {"env2_release", 0.28f}, // DCW Env!
                {"env3_attack", 0.002f}, {"env3_decay", 0.065f}, {"env3_sustain", 0.0f}, {"env3_release", 0.05f}, // DCO Pitch Env!
                {"lfo1_shape", 0.0f}, {"lfo1_rate", 5.2f}, // 4-Wave CZ Vibrato (0=Tri, 1=SawUp, 2=SawDown, 3=Sqr)
                {"mod1_src", 4.0f}, {"mod1_dst", 3.0f}, {"mod1_amt", 0.05f}, // Subtle CZ Vibrato depth
                {"mod2_src", 7.0f}, {"mod2_dst", 11.0f}, {"mod2_amt", 0.28f}, // Velocity -> DCW brilliance!
                {"fx_chorus_on", 1.0f}, {"fx_chorus_rate", 0.48f}, {"fx_chorus_depth", 0.36f}, {"fx_chorus_mix", 0.24f},
                {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.72f}, {"fx_reverb_damp", 0.36f}, {"fx_reverb_mix", 0.26f},
                {"fx_delay_on", 0.0f},  {"fx_delay_time_l", 0.375f}, {"fx_delay_time_r", 0.25f}, {"fx_delay_fb", 0.32f}, {"fx_delay_mix", 0.20f}
            };
            break;

        case Model_HyperTwin: // UDO Super Gemini — Signature 20-Voice Dual-Layer Binaural Super-Wave + Dual SSI2144 Hybrid Pad!
            p = {
                {"synth_model", 23.0f}, {"poly_mode", 0.0f}, {"glide_time", 0.0f}, {"vintage_drift", 0.08f}, {"mpe_enabled", 1.0f},
                {"osca_on", 1.0f}, {"osca_engine", 1.0f}, {"osca_wt", 0.0f}, // DDS 1 Wave = 0: SUPER SAW (0..7 FPGA Waves!)
                {"osca_wt_pos", 0.36f},   // DDS 1 Wave Morph / PWM Position
                {"osca_detune", 0.48f},   // DDS 1 7-Core Super-Wave Detune Spread (1 centroid + 6 stereo sisters!)
                {"osca_warp_mode", 0.0f}, // 0 = Normal, 1 = Hard Sync (DDS 1 -> DDS 2!)
                {"osca_warp_amt", 0.12f}, // Cross-Mod (DDS 2 -> DDS 1 Exponential FM!)
                {"osca_blend", 0.42f},    // DUAL LAYER MIX (Upper + Lower independent binaural layer blend!)
                {"osca_level", 0.86f},
                {"oscb_on", 1.0f}, {"oscb_engine", 1.0f}, {"oscb_wt", 1.0f}, // DDS 2 Wave = 1: Pulse/PWM (0=Saw, 1=Pulse, 2=Tri, 3=SubSqr)
                {"oscb_wt_pos", 0.44f},   // Lower Layer Timbre / Cutoff Brightness
                {"oscb_oct", 0.0f},       // Lower Layer Octave (-1, 0, +1)
                {"oscb_semi", 0.0f},      // DDS 2 Tune Semitones (-24..+24)
                {"oscb_detune", 0.50f},   // BINAURAL LFO 1 L/R PHASE SPREAD (0.50 = 180 deg true binaural stereo orbit!)
                {"oscb_level", 0.46f},    // Mixer DDS 2 Level
                {"sub_on", 1.0f}, {"sub_shape", 3.0f}, {"sub_oct", -1.0f}, {"sub_level", 0.24f}, {"sub_direct", 1.0f}, // sub_direct = BINAURAL MODE ON!
                {"flt_on", 1.0f}, {"flt_mode", 1.0f}, {"flt_cutoff", 2850.0f}, {"flt_res", 0.24f}, // Dual 2x-OS SSI2144 4-Pole 24dB Analog VCF!
                {"flt_drive", 0.28f},     // Analog SSI2144 Drive (Off / Warm / Hot)
                {"flt_fat", 0.28f}, {"flt_keytrack", 0.55f},
                {"flt2_on", 0.0f},        // RING MOD ON/OFF!
                {"flt2_cutoff", 90.0f},   // Pre-VCF Analog HPF Cutoff (20..2000 Hz!)
                {"env1_attack", 0.24f}, {"env1_decay", 1.45f}, {"env1_sustain", 0.82f}, {"env1_release", 1.65f}, // Amp Env
                {"env2_attack", 0.32f}, {"env2_decay", 1.80f}, {"env2_sustain", 0.44f}, {"env2_release", 1.40f}, // VCF + Wave Env!
                {"lfo1_shape", 0.0f}, {"lfo1_rate", 0.55f}, // Binaural LFO 1 (0=Tri, 1=RevSaw, 2=S&H, 3=Sqr)
                {"mod1_src", 4.0f}, {"mod1_dst", 11.0f}, {"mod1_amt", 0.30f}, // LFO 1 -> Binaural L/R VCF & Wave!
                {"mod2_src", 2.0f}, {"mod2_dst", 11.0f}, {"mod2_amt", 0.48f}, // ENV 2 -> SSI2144 VCF Contour!
                {"mod3_src", 7.0f}, {"mod3_dst", 11.0f}, {"mod3_amt", 0.26f}, // Velocity -> VCF/Wave Expression!
                {"fx_chorus_on", 1.0f}, {"fx_chorus_rate", 0.42f}, {"fx_chorus_depth", 0.52f}, {"fx_chorus_mix", 0.36f}, // Dual-Mode Stereo Chorus I/II!
                {"fx_delay_on", 1.0f},  {"fx_delay_time_l", 0.375f}, {"fx_delay_time_r", 0.50f}, {"fx_delay_fb", 0.38f}, {"fx_delay_mix", 0.26f},
                {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.86f}, {"fx_reverb_damp", 0.30f}, {"fx_reverb_mix", 0.30f}
            };
            break;

        case Model_Clav: // 1971 Hohner Clavinet D6 — Iconic 1972 Superstition Funk (D+B Out-Of-Phase + Brilliant/Treble + Yarn Mute!)
            p = {
                {"synth_model", 24.0f}, {"poly_mode", 0.0f}, {"glide_time", 0.0f}, {"vintage_drift", 0.18f}, {"mpe_enabled", 1.0f},
                {"osca_on", 1.0f}, {"osca_engine", 3.0f}, {"osca_wt", 3.0f}, // Pickup Matrix: 0=C+A Lower, 1=C+B Upper, 2=D+A Both In-Phase, 3=D+B Both Out-Of-Phase (Superstition!)
                {"osca_wt_pos", 0.62f},   // TANGENT HARDNESS (snappy funky rubber tip on steel anvil!)
                {"oscb_wt_pos", 0.48f},   // STRING STIFFNESS / TWANG (authentic steel wire allpass dispersion!)
                {"osca_detune", 0.36f},   // MECHANICAL YARN MUTE BAR (0=Open harpsichord, 0.36=Funk pocket, 1.0=Dead staccato!)
                {"osca_level", 0.92f},
                // 4 Authentic Parallel Hohner D6 Rocker EQ Switches: sub_on=BRILLIANT, oscb_on=TREBLE, flt2_on=MEDIUM, flt2_parallel=SOFT
                {"sub_on", 1.0f}, {"oscb_on", 1.0f}, {"flt2_on", 0.0f}, {"flt2_parallel", 0.0f},
                // Built-in 1972 Mu-Tron III Auto-Wah (flt_on=Wah On, sub_direct=0 Up/1 Down, flt_cutoff=Freq, flt_res=Peak, flt_drive=Sens)
                {"flt_on", 0.0f}, {"flt_mode", 4.0f}, {"flt_cutoff", 560.0f}, {"flt_res", 0.56f}, {"flt_drive", 0.65f}, {"sub_direct", 0.0f},
                {"flt_fat", 0.34f},       // FENDER TWIN REVERB TUBE AMP & 2x12 JENSEN CABINET (0=DI, 0.34=Warm Funk Twin, 0.85=Rock Overdrive!)
                {"sub_level", 0.54f},     // PREAMP BASS EQ (0.5=flat)
                {"oscb_level", 0.56f},    // PREAMP TREBLE EQ (0.5=flat)
                {"noise_on", 1.0f}, {"noise_level", 0.46f}, // ANVIL SNAP & KEY-OFF RELEASE TWANG!
                {"env1_attack", 0.001f}, {"env1_decay", 3.50f}, {"env1_sustain", 0.92f}, {"env1_release", 0.14f},
                {"fx_phaser_on", 0.0f}, {"fx_phaser_rate", 0.38f}, {"fx_phaser_depth", 0.58f}, {"fx_phaser_fb", 0.44f}, {"fx_phaser_mix", 0.34f},
                {"fx_chorus_on", 0.0f}, {"fx_chorus_rate", 0.45f}, {"fx_chorus_depth", 0.44f}, {"fx_chorus_mix", 0.24f},
                {"fx_delay_on", 0.0f},  {"fx_delay_time_l", 0.25f}, {"fx_delay_time_r", 0.375f}, {"fx_delay_fb", 0.34f}, {"fx_delay_mix", 0.22f},
                {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.36f}, {"fx_reverb_damp", 0.52f}, {"fx_reverb_mix", 0.12f}
            };
            break;

        case Model_TitanX8: // 2022 Oberheim OB-X8 — Iconic 1984 OB-X SEM Brass (Dual Discrete VCOs, SEM 12dB LP, Vintage, Wide Pan!)
            p = {
                {"synth_model", 25.0f}, {"poly_mode", 0.0f}, {"glide_time", 0.0f}, {"vintage_drift", 0.34f}, {"mpe_enabled", 1.0f},
                {"osca_on", 1.0f}, {"osca_engine", 0.0f}, {"osca_wt", 0.0f}, // OSC 1 Wave: 0=SAW, 1=PULSE, 2=SAW+PLS, 3=TRIANGLE
                {"osca_wt_pos", 0.50f},   // Shared OB-X8 PULSE WIDTH (0.05..0.95)
                {"osca_unison", 1.0f},    // 1=8-Voice Poly, 4..8=Massive Oberheim Unison!
                {"osca_detune", 0.24f},   // Iconic OB-X8 CONTROL Panel OSC 2 DETUNE!
                {"osca_warp_mode", 0.0f}, // 0=Normal, 1=Hard Sync (OSC 1 -> OSC 2!)
                {"osca_warp_amt", 0.0f},  // OB-X Variable Cross-Mod (X-MOD) Depth!
                {"osca_blend", 0.35f},    // VOL/BALANCE (Bi-Timbral Double Layer Balance!)
                {"osca_width", 0.78f},    // Programmable Per-Voice Stereo Pan Spread!
                {"osca_level", 0.88f},
                {"oscb_on", 1.0f}, {"oscb_engine", 0.0f}, {"oscb_wt", 0.0f}, // OSC 2 Wave: 0=SAW, 1=PULSE, 2=SAW+PLS, 3=TRIANGLE
                {"oscb_semi", 0.0f},      // OSC 2 Frequency Semitones (-24..+24)
                {"oscb_level", 0.84f},
                {"sub_on", 0.0f}, {"sub_oct", -1.0f}, {"sub_level", 0.45f}, // SPLIT / Lower Layer Octave!
                {"noise_on", 0.0f}, {"noise_level", 0.24f},
                // Dual-Architecture OB-X8 Filter: 0=OB-X SEM 12dB LP, 1=CEM3320 24dB LP, 2=CEM3320 12dB LP, 3=SEM HP, 4=SEM BP, 5=SEM NOTCH!
                {"flt_on", 1.0f}, {"flt_mode", 0.0f}, {"flt_cutoff", 1850.0f}, {"flt_res", 0.24f}, {"flt_drive", 0.18f},
                {"flt_fat", 0.45f},       // TOUCH (Channel Aftertouch -> Filter & Vibrato Depth!)
                {"flt_keytrack", 0.65f},  // KBD Filter Keytrack (0=Off, 0.5=Half, 1.0=Full)
                {"flt2_parallel", 0.0f},  // 0=Single, 1=Bi-Timbral DOUBLE Layer!
                {"env1_attack", 0.012f}, {"env1_decay", 0.85f}, {"env1_sustain", 0.82f}, {"env1_release", 0.52f}, // Volume Envelope
                {"env2_attack", 0.018f}, {"env2_decay", 0.62f}, {"env2_sustain", 0.34f}, {"env2_release", 0.46f}, // Filter Envelope
                {"lfo1_shape", 0.0f}, {"lfo1_rate", 4.6f}, // LFO (0=Sine, 1=Square, 2=S&H)
                {"mod1_src", 2.0f}, {"mod1_dst", 11.0f}, {"mod1_amt", 0.56f}, // FILTER MODULATION (Filter Env -> Cutoff!)
                {"mod2_src", 7.0f}, {"mod2_dst", 11.0f}, {"mod2_amt", 0.34f}, // VELO (Velocity -> Filter & Amp!)
                {"mod3_src", 4.0f}, {"mod3_dst", 11.0f}, {"mod3_amt", 0.0f},  // LFO DEPTH 1 (Dest: OSC1 / OSC2 / FILTER)
                {"mod4_src", 4.0f}, {"mod4_dst", 2.0f},  {"mod4_amt", 0.16f}, // LFO DEPTH 2 (Dest: PWM1 / PWM2 / VOLUME)
                {"fx_chorus_on", 0.0f}, {"fx_chorus_rate", 0.48f}, {"fx_chorus_depth", 0.42f}, {"fx_chorus_mix", 0.24f},
                {"fx_delay_on", 0.0f},  {"fx_delay_time_l", 0.375f}, {"fx_delay_time_r", 0.50f}, {"fx_delay_fb", 0.34f}, {"fx_delay_mix", 0.22f},
                {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.72f}, {"fx_reverb_damp", 0.32f}, {"fx_reverb_mix", 0.22f}
            };
            break;

        case Model_GrandM: // 2018 Moog Grandmother: Warm CP3 Overdriven Bass + 904A 24dB Ladder + 911 Snappy ADSR + Built-In 905 Spring Reverb!
            p = {
                {"synth_model", 26.0f}, {"poly_mode", 1.0f}, {"glide_time", 0.04f}, {"vintage_drift", 0.22f},
                {"osca_on", 1.0f}, {"osca_engine", 0.0f}, {"osca_wt", 1.0f}, // OSC 1: 0=TRI, 1=SAW, 2=SQR, 3=PULSE
                {"osca_oct", 0.0f},       // OSC 1 Octave: -2=32', -1=16', 0=8', +1=4'
                {"osca_wt_pos", 0.36f},   // Shared Pulse Width (0.08..0.92)
                {"osca_warp_mode", 0.0f}, // 0=Off, 1=Hard Sync (OSC 2 -> OSC 1, iconic Red Square Button!)
                {"osca_blend", 0.50f},    // UTILITIES Attenuverter (0.0=-100%, 0.5=0%, 1.0=+100%!)
                {"osca_width", 0.20f},    // Built-In Moog 905 Accutronics 3-Spring Reverb Tank MIX (0..1)!
                {"osca_level", 0.78f},    // CP3 Mixer OSC 1 (>0.55 drives authentic asymmetric CP3 crunch!)
                {"oscb_on", 1.0f}, {"oscb_engine", 0.0f}, {"oscb_wt", 2.0f}, // OSC 2: Square/Saw warmth
                {"oscb_oct", 0.0f},       // OSC 2 Octave: -1=16', 0=8', +1=4', +2=2'
                {"oscb_semi", 0.0f}, {"oscb_fine", 8.0f}, // OSC 2 Frequency (-7..+7st) + subtle analog beat
                {"oscb_level", 0.64f},    // CP3 Mixer OSC 2
                {"noise_on", 0.0f}, {"noise_level", 0.0f}, // CP3 Mixer White Noise
                // 904A 24dB Ladder Filter + Utilities -6dB/oct High-Pass + Semi-Modular Quick-Patch Selector!
                {"flt_on", 1.0f}, {"flt_mode", 0.0f}, // 0=NORMALLED, 1=AUDIO-RATE FM, 2=CP3 FEEDBACK, 3=S&H->CUTOFF, 4=ENV->OSC2, 5=REV PRE-FLT
                {"flt_cutoff", 1080.0f}, {"flt_res", 0.28f}, {"flt_drive", 0.32f}, {"flt_keytrack", 0.50f}, // KB Track: 0=OFF, 0.5=1:2, 1.0=1:1
                {"flt2_cutoff", 28.0f},   // UTILITIES -6dB/oct Static High-Pass Filter (20..1800 Hz)!
                {"flt2_mode", 0.0f},      // OUTPUT VCA MODE: 0=ENV, 1=KB RLS, 2=DRONE!
                // Shared Moog 911 ADSR Envelope (Attack / Decay / Vertical Sustain Fader / Release!)
                {"env1_attack", 0.005f}, {"env1_decay", 0.42f}, {"env1_sustain", 0.48f}, {"env1_release", 0.26f},
                // Audio-Rate MODULATION Oscillator (0.07 Hz LFO .. 900 Hz Audio-Rate FM!)
                {"lfo1_shape", 0.0f}, {"lfo1_rate", 3.2f}, // 0=Sine, 1=Saw, 2=Ramp, 3=Square, 4=S&H
                {"mod1_src", 4.0f}, {"mod1_dst", 3.0f},  {"mod1_amt", 0.0f},  // MOD PITCH AMT
                {"mod2_src", 4.0f}, {"mod2_dst", 11.0f}, {"mod2_amt", 0.08f}, // MOD CUTOFF AMT
                {"mod3_src", 4.0f}, {"mod3_dst", 2.0f},  {"mod3_amt", 0.12f}, // MOD PULSE WIDTH AMT
                {"mod4_src", 1.0f}, {"mod4_dst", 11.0f}, {"mod4_amt", 0.62f}, // FILTER 911 ENV AMT (bipolar -1..+1!)
                {"fx_chorus_on", 0.0f}, {"fx_delay_on", 0.0f}, {"fx_reverb_on", 0.0f}
            };
            break;

        case Model_Brute12: // 2024 Arturia PolyBrute 12: Lush Cinematic 12-Voice Morphing Pad/Brass (Steiner-Parker + 24dB Ladder + Metalizer + Brute Factor + FullTouch!)
            p = {
                {"synth_model", 27.0f}, {"poly_mode", 0.0f}, {"glide_time", 0.02f}, {"vintage_drift", 0.18f}, {"mpe_enabled", 1.0f},
                {"osca_on", 1.0f}, {"osca_engine", 0.0f}, {"osca_wt", 0.0f},
                {"osca_wt_pos", 0.28f},   // VCO 1 Continuous Wave: 0=Saw <-> 0.5=Tri <-> 1.0=Square/PWM
                {"osca_warp_amt", 0.18f}, // Signature Arturia METALIZER Triangle Wavefolder (0..1)!
                {"osca_detune", 0.0f},    // VCO 2 Continuous Hard-Sync (0=free-running .. 1=locked sync!)
                {"osca_blend", 0.22f},    // Big Silver MORPH A <-> B Macro Dial (0.0=State A .. 1.0=State B!)
                {"osca_width", 0.72f},    // Stereo Filter Spread (Steiner L <-> Ladder R + 12-voice card pan!)
                {"osca_level", 0.84f},    // Mixer VCO 1
                {"oscb_on", 1.0f}, {"oscb_engine", 0.0f}, {"oscb_wt", 0.0f},
                {"oscb_wt_pos", 0.18f},   // VCO 2 Continuous Wave: Saw <-> Tri <-> Square
                {"oscb_warp_amt", 0.06f}, // VCO 2 -> VCO 1 Analog Linear/Expo FM!
                {"oscb_blend", 0.0f},     // Steiner-Parker Continuous Mode: 0=Pure LP, 0.33=Notch, 0.67=HP, 1.0=BP!
                {"oscb_semi", 0.0f}, {"oscb_fine", 7.0f},
                {"oscb_level", 0.76f},    // Mixer VCO 2
                {"sub_on", 1.0f}, {"sub_oct", -1.0f}, {"sub_level", 0.32f}, // VCO 2 -1 Oct Pure Analog Sub!
                {"noise_on", 0.0f}, {"noise_level", 0.04f}, {"noise_pitch", 0.52f}, // Continuous Red <-> White <-> Blue Noise!
                // Dual Analog Filters: Filter 1 = Steiner-Parker 12dB (Brown), Filter 2 = 24dB Ladder (Teal)!
                {"flt_on", 1.0f}, {"flt_cutoff", 2600.0f}, {"flt_res", 0.24f}, {"flt_drive", 0.22f}, // flt_drive = BRUTE FACTOR!
                {"flt_fat", 0.62f},       // FullTouch MPE / Poly-Aftertouch Expression Depth!
                {"flt_keytrack", 0.55f}, {"flt_mix", 0.65f}, // flt_mix: 0.0=Series -> 1.0=Parallel Stereo Routing!
                {"flt2_on", 0.0f}, {"flt2_cutoff", 1950.0f}, {"flt2_res", 0.22f}, {"flt2_drive", 0.18f}, // 24dB Ladder!
                // 3 Dedicated Envelopes: ENV1=VCA, ENV2=VCF, ENV3=MOD (Metalizer/Steiner Mode)!
                {"env1_attack", 0.035f}, {"env1_decay", 0.90f}, {"env1_sustain", 0.80f}, {"env1_release", 0.75f},
                {"env2_attack", 0.045f}, {"env2_decay", 0.78f}, {"env2_sustain", 0.36f}, {"env2_release", 0.68f},
                {"env3_attack", 0.080f}, {"env3_decay", 0.65f}, {"env3_sustain", 0.25f}, {"env3_release", 0.50f},
                // LFOs + Matrix + Morphee Y/Z live axes!
                {"lfo1_rate", 2.4f}, {"lfo2_rate", 0.42f},
                {"mod1_src", 2.0f}, {"mod1_dst", 11.0f}, {"mod1_amt", 0.54f}, // VCF ENV -> Dual Cutoff!
                {"mod2_src", 4.0f}, {"mod2_dst", 11.0f}, {"mod2_amt", 0.12f}, // LFO 1 -> Cutoff / Vibrato!
                {"mod3_src", 3.0f}, {"mod3_dst", 1.0f},  {"mod3_amt", 0.24f}, // MOD ENV -> Metalizer / Steiner Mode!
                {"macro2", 0.50f}, {"macro3", 0.0f}, // Morphee Y-axis (0.5=neutral) & Z-axis pressure!
                {"fx_chorus_on", 1.0f}, {"fx_chorus_rate", 0.38f}, {"fx_chorus_depth", 0.42f}, {"fx_chorus_mix", 0.24f},
                {"fx_delay_on", 0.0f},  {"fx_delay_time_l", 0.375f}, {"fx_delay_time_r", 0.50f}, {"fx_delay_fb", 0.36f}, {"fx_delay_mix", 0.20f},
                {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.76f}, {"fx_reverb_damp", 0.34f}, {"fx_reverb_mix", 0.26f}
            };
            break;

        case Model_MagneOM1: // 2023 Onde Magnetique OM-1 (Aluminum): Authentic Sound Tape 01 FLUTE + DC Capstan Motor Inertia + Wow/Flutter + FSVC + Built-In AM/FM Radio!
            p = {
                {"synth_model", 28.0f}, {"poly_mode", 0.0f}, {"glide_time", 0.065f}, {"vintage_drift", 0.22f}, {"mpe_enabled", 1.0f},
                {"osca_on", 1.0f}, {"osca_engine", 0.0f},
                {"osca_wt", 0.0f},        // Sound Tape 0..7 (0 = Sound Tape 01: FLUTE!)
                {"osca_semi", 0.0f},      // Tape Speed Transpose (-12..+12 st)
                {"osca_fine", 0.0f},      // Rear Hole #16 Tape Speed Fine Tune (-50..+50c)
                {"osca_detune", 0.22f},   // Physical Capstan Wow & Pinch-Roller Flutter!
                {"osca_blend", 0.0f},     // #13 TAPE <-> RADIO Selector / Crossfade (0.0=Pure Cassette Tape .. 1.0=AM/FM Radio!)
                {"osca_width", 0.72f},    // True Stereo Ribbon-Mic & Room Width!
                {"osca_level", 0.88f},    // #12 Cassette Deck Volume Wheel
                {"oscb_wt_pos", 0.28f},   // #14 Radio Tuning Dial (0..1 -> 5 phantom stations + heterodyne whistles!)
                {"noise_on", 1.0f}, {"noise_level", 0.08f}, // Silky Ferric Cassette Tape Floor Hiss!
                {"flt_on", 1.0f}, {"flt_mode", 1.0f}, // #4 FSVC Response Switch: 0=STACCATO, 1=SENSITIVE SWELL!
                {"flt_cutoff", 9200.0f},  // Magnetic Playback Head Tone / Azimuth Bandwidth
                {"flt_res", 0.14f},       // Warm Tape Head-Bump Resonance
                {"flt_drive", 0.24f},     // Creamy IEC 120us Ferric Type-I Oxide Saturation & Tape Age!
                {"flt2_on", 0.0f},        // #15 Radio Band Switch: 0=AM (3.4kHz gritty), 1=FM (11.5kHz stereo!)
                {"env1_attack", 0.042f}, {"env1_decay", 0.65f}, {"env1_sustain", 0.88f}, {"env1_release", 0.52f},
                {"macro1", 0.88f},        // #3 FSVC Force-Sensitive Volume Control (live FSR pad pressure!)
                {"macro2", 0.50f},        // #5 Optional 8" Pitch Ribbon (0.5=center, 0..1=+/-12 semitones!)
                {"fx_chorus_on", 0.0f}, {"fx_delay_on", 0.0f},
                {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.78f}, {"fx_reverb_damp", 0.36f}, {"fx_reverb_mix", 0.28f}
            };
            break;

        case Model_SubStationII: // Novation Bass Station II (Swifty Edition): Iconic Punchy UK Analog Sub-Bass (Dual DCO + Sub + Classic 24dB LP + Pre-Filter Overdrive + Snappy Mod Env!)
            p = {
                {"synth_model", 29.0f}, {"poly_mode", 1.0f}, {"glide_time", 0.032f}, {"vintage_drift", 0.14f}, {"mpe_enabled", 0.0f},
                {"osca_on", 1.0f}, {"osca_engine", 0.0f},
                {"osca_wt", 2.0f},        // OSC 1 Wave: 0=Sine, 1=Tri, 2=Saw, 3=Pulse!
                {"osca_oct", -1.0f},      // 16' Bass Range!
                {"osca_semi", 0.0f}, {"osca_fine", 0.0f},
                {"osca_wt_pos", 0.50f},   // Manual Pulse Width (0.05..0.95)
                {"osca_warp_mode", 0.0f}, // 0=Off, 1=Hard Sync (SYNC 1-2!)
                {"osca_warp_amt", 0.0f},  // MIXER RING MOD Level (OSC 1 x OSC 2!)
                {"osca_level", 0.88f},    // MIXER OSC 1 Level
                {"oscb_on", 1.0f}, {"oscb_engine", 0.0f},
                {"oscb_wt", 3.0f},        // OSC 2 Wave: 3=Punchy Square/Pulse!
                {"oscb_oct", -1.0f}, {"oscb_semi", 0.0f}, {"oscb_fine", 9.0f}, // Classic tight bass detune!
                {"oscb_warp_amt", 0.0f},  // EFFECTS: Audio-Rate OSC FILTER MOD (OSC 2 -> Filter Cutoff!)
                {"oscb_level", 0.64f},    // MIXER OSC 2 Level
                {"sub_on", 1.0f}, {"sub_shape", 0.0f}, {"sub_oct", -1.0f}, {"sub_level", 0.72f}, // Chest-rattling Sine Sub Osc (-1 Oct)!
                {"sub_direct", 0.0f},     // Firmware v4.14 AFX MODE (0=Off, 1=Per-Key Aphex Twin Timbre Overlay!)
                {"noise_on", 0.0f}, {"noise_level", 0.08f},
                // Dual Analog Filter: 0=Classic LP12, 1=Classic LP24, 2=BP12, 3=BP24, 4=HP12, 5=HP24, 6=ACID 24dB Diode!
                {"flt_on", 1.0f}, {"flt_mode", 1.0f}, {"flt_cutoff", 540.0f}, {"flt_res", 0.28f},
                {"flt_drive", 0.34f},     // Pre-Filter Analog OVERDRIVE!
                {"flt_fat", 0.16f},       // EFFECTS: Post-Filter Analog DISTORTION!
                {"flt_keytrack", 0.45f},
                // Dual ADSR Envelopes: ENV1 = AMP ENV, ENV2 = MOD ENV!
                {"env1_attack", 0.002f}, {"env1_decay", 0.42f}, {"env1_sustain", 0.76f}, {"env1_release", 0.14f},
                {"env2_attack", 0.002f}, {"env2_decay", 0.28f}, {"env2_sustain", 0.14f}, {"env2_release", 0.18f},
                // Dual LFOs: LFO 1 (Pitch/PW), LFO 2 (Filter/PW)
                {"lfo1_shape", 0.0f}, {"lfo1_rate", 4.8f},
                {"lfo2_shape", 0.0f}, {"lfo2_rate", 2.4f},
                // Dedicated BSII Front-Panel Modulation Depths!
                {"mod1_src", 2.0f}, {"mod1_dst", 11.0f}, {"mod1_amt", 0.62f}, // MOD ENV -> FILTER DEPTH!
                {"mod2_src", 5.0f}, {"mod2_dst", 11.0f}, {"mod2_amt", 0.0f},  // LFO 2 -> FILTER DEPTH!
                {"mod3_src", 4.0f}, {"mod3_dst", 15.0f}, {"mod3_amt", 0.0f},  // LFO 1 -> PITCH DEPTH!
                {"mod4_src", 2.0f}, {"mod4_dst", 15.0f}, {"mod4_amt", 0.0f},  // MOD ENV -> PITCH DEPTH!
                {"fx_chorus_on", 0.0f}, {"fx_delay_on", 0.0f}, {"fx_reverb_on", 0.0f}
            };
            break;

        case Model_PutneyVCS3: // 1969 EMS VCS 3 ("The Putney"): Iconic British 16x16 Matrix Modular — Fat 3-VCO + 18dB Diode-Ladder Squelch + Trapezoid Shaper + Spring Reverb!
            p = {
                {"synth_model", 30.0f}, {"poly_mode", 1.0f}, {"glide_time", 0.0f}, {"vintage_drift", 0.24f}, {"mpe_enabled", 0.0f},
                // OSC 1 (Sine + Sawtooth, Vernier Freq + Shape + Sine<->Saw Mix + Level)
                {"osca_on", 1.0f}, {"osca_engine", 0.0f},
                {"osca_wt", 0.0f},        // 16x16 Matrix Patch Bank 0..7 (0 = Classic Putney Lead/Bass!)
                {"osca_oct", 0.0f}, {"osca_semi", 0.0f}, {"osca_fine", 0.0f},
                {"osca_wt_pos", 0.50f},   // OSC 1 SHAPE (0.5=Classic, <0.5=Warm Round, >0.5=Pinched Fold!)
                {"osca_blend", 0.78f},    // OSC 1 Sine <-> Sawtooth Mix (0=Pure Sine .. 1=Pure Saw!)
                {"osca_level", 0.84f},    // OSC 1 Output Level
                {"osca_width", 0.22f},    // ENVELOPE SHAPER SIGNAL Throughput (0=Pure Gated Trap .. 1=Continuous Drone!)
                {"osca_warp_amt", 0.0f},  // RING MODULATOR Level (4-quadrant diode multiplier!)
                {"osca_pan", -0.35f},     // OUTPUT CH.1 PAN
                // OSC 2 (Square/Pulse + Triangle/Saw, Vernier Freq + Shape + Mix + Level)
                {"oscb_on", 1.0f}, {"oscb_engine", 0.0f},
                {"oscb_oct", 0.0f}, {"oscb_semi", 0.0f}, {"oscb_fine", 8.0f},
                {"oscb_wt_pos", 0.45f},   // OSC 2 SHAPE (Pulse Width & Tri-to-Saw Tilt!)
                {"oscb_blend", 0.35f},    // OSC 2 Square <-> Triangle Mix
                {"oscb_level", 0.68f},    // OSC 2 Output Level
                {"oscb_warp_amt", 0.35f}, // REVERBERATION LEVEL / CV Modulation Depth!
                {"oscb_pan", 0.35f},      // OUTPUT CH.2 PAN
                // OSC 3 (Audio 3rd VCO OR Free-Run LFO Modulator via sub_direct!)
                {"sub_on", 1.0f}, {"sub_oct", 0.0f}, {"sub_level", 0.44f},
                {"sub_direct", 0.0f},     // 0=Audio 3rd VCO (Keyboard Tracked), 1=Free-Run LFO/Mod Oscillator!
                {"osca_detune", 0.50f},   // OSC 3 SHAPE (Square PW / Tri-Saw Morph!)
                {"lfo1_rate", 4.2f},      // OSC 3 FREQUENCY (LFO Hz in Mod mode / Subtle Detune in Audio mode!)
                // NOISE GENERATOR (Colour Low<->White<->High + Level)
                {"noise_on", 1.0f}, {"noise_pitch", 0.50f}, {"noise_level", 0.06f},
                // FILTER / OSCILLATOR (2x-OS ZDF EMS 18dB Mk1 / 24dB Mk2 Diode Ladder!)
                {"flt_on", 1.0f}, {"flt_cutoff", 1450.0f}, {"flt_res", 0.46f}, {"flt_drive", 0.42f},
                {"flt_fat", 0.24f},       // REVERBERATION MIX (Built-In 3-Spring Tank Dry <-> Wet!)
                {"flt_keytrack", 0.48f},
                // OUTPUT FILTER CH.1 / CH.2 Tilt & EMS Circuit Switches (1970 Manual)
                {"flt_mode", 0.0f},       // EMS Specimen Route Mode: 0=STD, 1=X-FADE (Inv Trap->Out Ch.2), 2=BOUNCE (VC Decay Col L), 3=BOW RM (AC-Coupled), 4=STAIRS (Osc2+3 Staircase CV)!
                {"flt2_on", 0.0f},        // 0 = 18dB/oct 3-Pole Mk1 Diode Ladder, 1 = 24dB/oct 4-Pole Mk2 Diode Ladder!
                {"flt2_mode", 0.0f},      // Analog mA Meter Mode: 0 = CONTROL VOLTAGES (Center-Zero DC), 1 = SIGNAL LEVELS (Left-Zero AC)!
                {"flt2_parallel", 0.0f},  // 0 = Manual Gated Trapezoid, 1 = Auto-Repeating CYCLIC Trapezoid!
                {"flt2_cutoff", 1600.0f}, // OUTPUT FILTER CH.1 TONE (Tilt Low <-> High, ~1600Hz = Neutral!)
                {"flt2_res", 0.48f},      // OUTPUT FILTER CH.2 TONE (0=Dark Low <-> 0.45=Neutral <-> 0.9=Bright High!)
                // ENVELOPE SHAPER (Trapezoid: ATTACK / ON / DECAY / OFF)
                {"env1_attack", 0.008f}, {"env1_sustain", 0.72f}, {"env1_decay", 0.48f}, {"env1_release", 0.34f},
                // 2-AXIS JOYSTICK (X=macro1, Y=macro2, RANGE X=macro3, RANGE Y=macro4)
                {"macro1", 0.50f}, {"macro2", 0.50f}, {"macro3", 0.55f}, {"macro4", 0.65f},
                // 16x16 PIN MATRIX LIVE MODULATION PINS (mod1..mod8!)
                {"mod1_src", 1.0f}, {"mod1_dst", 11.0f}, {"mod1_amt", 0.62f}, // Pin: TRAPEZOID -> FILTER FREQ!
                {"mod2_src", 4.0f}, {"mod2_dst", 11.0f}, {"mod2_amt", 0.0f},  // Pin: OSC 3     -> FILTER FREQ!
                {"mod3_src", 4.0f}, {"mod3_dst", 3.0f},  {"mod3_amt", 0.0f},  // Pin: OSC 3     -> OSC 1/2 FREQ!
                {"mod4_src", 4.0f}, {"mod4_dst", 2.0f},  {"mod4_amt", 0.0f},  // Pin: OSC 2     -> OSC 1 AUDIO FM!
                {"mod5_src", 4.0f}, {"mod5_dst", 12.0f}, {"mod5_amt", 0.0f},  // Pin: NOISE     -> FILTER CUTOFF FM!
                {"mod6_src", 9.0f}, {"mod6_dst", 3.0f},  {"mod6_amt", 0.35f}, // Pin: STICK X   -> OSC 1/2 PITCH / PAN!
                {"mod7_src", 10.0f},{"mod7_dst", 11.0f}, {"mod7_amt", 0.55f}, // Pin: STICK Y   -> FILTER FREQ / RES!
                {"mod8_src", 1.0f}, {"mod8_dst", 17.0f}, {"mod8_amt", 0.0f},  // Pin: TRAPEZOID -> REVERB MIX / RING CV!
                {"fx_chorus_on", 0.0f}, {"fx_delay_on", 0.0f}, {"fx_reverb_on", 0.0f}
            };
            break;

        case Model_ChromaPlane: // KOMA Elektronik x Passepartout Duo Chromaplane — Official Manual Basic Sound Setup (Pentatonic Tuning + Warm Electromagnetic Cloud + 4-Pole VCF + PT2399 Lo-Fi Delay!)
            p = {
                {"synth_model", 31.0f}, {"poly_mode", 0.0f}, {"glide_time", 0.04f}, {"vintage_drift", 0.18f}, {"mpe_enabled", 1.0f},
                // 10-Coil Electromagnetic Surface Tuning & Octave Switches
                {"osca_on", 1.0f}, {"osca_engine", 0.0f},
                {"osca_wt", 0.0f},        // Tuning Bank 0..7 (0 = Official Manual #1: Pentatonic!)
                {"osca_oct", 0.0f},       // OCTAVES ROW 1 (Bass: -1 or 0)
                {"oscb_oct", 0.0f},       // OCTAVES ROW 2 (Mid:  -1 or 0)
                {"sub_oct",  0.0f},       // OCTAVES ROW 3 (High: -1 or 0)
                {"osca_level", 0.72f},    // Pickup Preamp +25dB Gain / Proximity Intensity!
                {"osca_detune", 0.18f},   // Electromagnetic Adjacent-Coil Cloud / Field Spill (0=Pure Single Field .. 1=Dense Cloud!)
                {"osca_blend", 0.12f},    // Pickup Orientation / Polarity Phase Shimmer (0=Perpendicular .. 1=Parallel Double-Note!)
                // Front-Edge Patch Modes (EXT. Field & ENV. Follower Routing!)
                {"flt_mode", 0.0f},       // ENV. CV Route: 0=Default Preamp Audio-Rate Self-Mod, 1=Auto-Wah (ENV->FLT), 2=Sighing Delays (ENV->DLY)!
                {"flt2_mode", 0.0f},      // EXT. Field: 0=Normal Osc 1, 1=Delay Feedback, 2=Filter Feedback, 3=Cell Phone RFI!
                {"flt2_parallel", 0.0f},  // 0=Manual Pickups, 1=Pendulum Music Autonomous Swinging Pickups!
                // 4-Pole -24dB/oct Analog Low-Pass Filter (Manual Basic Setup: Cutoff 75%, CV 14%, Res 15%)
                {"flt_on", 1.0f}, {"flt_cutoff", 3400.0f}, {"flt_res", 0.18f}, {"flt_drive", 0.14f}, // flt_drive = FILTER CV AMT!
                // Built-In PT2399 Lo-Fi Voltage-Controlled Delay (40ms..400ms, 0..133% Feedback, Dry/Wet!)
                {"fx_delay_time_l", 0.19f},  // PT2399 Delay Time (~175 ms!)
                {"fx_delay_fb", 0.20f},      // PT2399 Delay Feedback (lush warm lo-fi echoes with clean decay!)
                {"flt_fat", 0.44f},          // PT2399 Delay DRY/WET Mix!
                // Gestural Proximity Envelope (smooth bow-like electromagnetic hover swell!)
                {"env1_attack", 0.055f}, {"env1_decay", 0.85f}, {"env1_sustain", 0.84f}, {"env1_release", 0.48f},
                // Default 2D Pickup A & Pickup B surface parking coordinates (for visual rendering & dragging!)
                {"macro1", 0.28f}, {"macro2", 0.56f}, // Pickup A (X, Y)
                {"macro3", 0.66f}, {"macro4", 0.38f}, // Pickup B (X, Y)
                {"fx_chorus_on", 0.0f}, {"fx_delay_on", 0.0f}, {"fx_reverb_on", 0.0f}
            };
            break;

        case Model_NordicLead: // 1995/1996 Clavia Nord Lead (Software v2.x) — Official Manual #01 Sawbrass Init!
            p = {
                {"synth_model", 32.0f}, {"poly_mode", 0.0f}, {"glide_time", 0.0f}, {"vintage_drift", 0.08f},
                // Dual Band-Limited VA Oscillators (OSC 1: 0=Tri, 1=Saw, 2=Pulse | OSC 2: 0=Tri, 1=Saw, 2=Pulse, 3=Noise w/ Colour)
                {"osca_on", 1.0f}, {"osca_engine", 0.0f}, {"osca_wt", 1.0f}, {"osca_oct", 0.0f},
                {"osca_wt_pos", 0.0f},    // Common Pulse Width (0=50% Square .. 1=5% Needle Pulse, Manual p.40!)
                {"osca_warp_mode", 0.0f}, // 0=Off, 1=Hard Sync (OSC 1 -> OSC 2, Manual p.39!)
                {"osca_warp_amt", 0.0f},  // Deep Linear FM Amount (OSC 2 -> OSC 1, Manual p.39!)
                {"osca_blend", 0.50f},    // OSC 1 <-> OSC 2 Mix (0=OSC 1, 0.5=50/50, 1=OSC 2!)
                {"osca_unison", 1.0f},    // 1=Normal (12v), >1=UNISON (Auto-Stereo! 2v/key in Poly, 4v/key in Mono/Legato!)
                {"osca_detune", 0.24f},   // System Unison Detune (U.0..U.8, Manual p.66!)
                {"osca_level", 0.84f},    // Amplifier Program Gain (Manual p.41!)
                {"oscb_on", 1.0f}, {"oscb_engine", 0.0f}, {"oscb_wt", 1.0f}, {"oscb_oct", 0.0f},
                {"oscb_semi", 0.0f}, {"oscb_fine", 8.0f}, {"oscb_level", 0.82f},
                {"flt2_parallel", 0.0f},  // OSC 2 KBD TRACK: 0=ON (tracks pitch), 1=OFF (fixed pitch for Sync/FM/Perc, Manual p.39!)
                {"flt2_on", 0.0f},        // Portamento AUTO switch: 0=Always glide, 1=Legato-only Auto glide (Manual p.54!)
                // 5-Mode Resonant Multimode Filter (0=LP12, 1=LP24, 2=HP24, 3=BP24, 4=NOTCH+LP12, Manual pp.42-44!)
                {"flt_on", 1.0f}, {"flt_mode", 1.0f}, {"flt_cutoff", 2200.0f}, {"flt_res", 0.16f},
                {"flt_keytrack", 0.50f},  // Filter KBD TRACK (Manual p.46!)
                {"sub_direct", 1.0f},     // Filter VELOCITY switch (Manual p.25 & 46: velocity scales Filter Env Amt!)
                {"flt_drive", 0.0f},      // Velocity/Wheel MORPH Depth (Manual pp.25-28!)
                {"flt_fat", 0.22f},       // Out Mode Stereo Voice Spread (Manual pp.57-58; auto-wide when Unison ON!)
                // Filter ADSR (ENV 2) & Amp ADSR (ENV 1) & Bipolar AD Mod Env (ENV 3)
                {"env1_attack", 0.008f}, {"env1_decay", 0.48f}, {"env1_sustain", 0.82f}, {"env1_release", 0.34f},
                {"env2_attack", 0.012f}, {"env2_decay", 0.42f}, {"env2_sustain", 0.34f}, {"env2_release", 0.32f},
                {"env3_attack", 0.002f}, {"env3_decay", 0.18f},
                // LFO 1 (Tri/Saw/Rnd -> Osc1+2/Osc2/Flt/PW), LFO 2 (Osc1+2/Amp/Echo), Mod Env (Off/FM/Osc2), Mod Wheel Dest!
                {"lfo1_rate", 4.8f}, {"lfo1_shape", 0.0f}, // 0=Tri, 1=Saw, 2=Random S&H
                {"lfo2_shape", 2.0f},     // LFO 1 Destination: 0=OSC1+2, 1=OSC2, 2=FILTER, 3=P WIDTH (Manual p.47!)
                {"lfo2_rate", 5.6f}, {"lfo2_mode", 0.0f}, // LFO 2 Dest: 0=OSC1+2 Vib, 1=AMP Trem, 2=ECHO (Manual p.48!)
                {"lfo3_mode", 0.0f},      // Mod Env Dest: 0=OFF, 1=FM AMT, 2=OSC 2 PITCH (Manual p.50!)
                {"lfo3_shape", 4.0f},     // Mod Wheel Dest: 0=LFO1, 1=OSC2, 2=FM AMT, 3=FILTER, 4=MORPH (Manual p.52!)
                {"mod1_amt", 0.48f},      // Filter Envelope Amount (Manual p.45!)
                {"mod2_amt", 0.0f},       // LFO 1 Amount (Manual p.48!)
                {"mod3_amt", 0.0f},       // LFO 2 Amount / Echo Repeats (Manual p.49!)
                {"mod4_amt", 0.0f},       // Bipolar Mod Env Amount (-1..+1, Manual p.50!)
                {"fx_chorus_on", 0.0f}, {"fx_delay_on", 0.0f}, {"fx_reverb_on", 0.0f}
            };
            break;

        case Model_Subharmonix: // 2020 Moog Subharmonicon — Official Manual p.45 "Aquatic Chords" 3-vs-4 Polyrhythmic Subharmonic Init!
            p = {
                {"synth_model", 33.0f}, {"poly_mode", 1.0f}, {"glide_time", 0.0f}, {"vintage_drift", 0.12f},
                // VCO 1 Bank (0=Square all, 1=SQ+Sub1-Saw-PWM, 2=Saw all | Sub Freq 0..1 -> /16..1 CW!)
                {"osca_on", 1.0f}, {"osca_engine", 0.0f}, {"osca_wt", 2.0f},
                {"osca_oct", -1.0f},      // SEQ OCT Range: -1=+/-1 Oct, 0=+/-2 Oct, +1=+/-5 Oct (Manual p.28!)
                {"osca_semi", 0.0f}, {"osca_fine", 0.0f},
                {"osca_warp_amt", 0.87f}, // VCO 1 SUB 1 FREQ: /3 (Subharmonic fifth below octave!)
                {"osca_wt_pos", 0.80f},   // VCO 1 SUB 2 FREQ: /4 (2 octaves below VCO 1!)
                {"osca_level", 0.78f},    // VCO 1 LEVEL
                {"osca_blend", 0.68f},    // VCO 1 SUB 1 LEVEL
                {"osca_detune", 0.58f},   // VCO 1 SUB 2 LEVEL
                {"osca_warp_mode", 1.0f}, // SEQ 1 ASSIGN bitmask: 1=OSC1 (bit0=OSC1, bit1=SUB1, bit2=SUB2!)
                // VCO 2 Bank
                {"oscb_on", 1.0f}, {"oscb_engine", 0.0f}, {"oscb_wt", 1.0f}, // SQ + Audio-Rate SUB 1 Saw PWM!
                {"oscb_semi", 7.0f}, {"oscb_fine", 4.0f},
                {"oscb_warp_amt", 0.80f}, // VCO 2 SUB 1 FREQ: /4
                {"oscb_wt_pos", 0.73f},   // VCO 2 SUB 2 FREQ: /5 (Just major 3rd below 2 octaves!)
                {"oscb_level", 0.72f},    // VCO 2 LEVEL
                {"oscb_blend", 0.62f},    // VCO 2 SUB 1 LEVEL
                {"oscb_detune", 0.54f},   // VCO 2 SUB 2 LEVEL
                {"oscb_warp_mode", 1.0f}, // SEQ 2 ASSIGN bitmask: 1=OSC2
                // Quantize & 4-Pole (-24 dB/Oct) Self-Oscillating Moog Ladder Filter + Dual AD EGs
                {"flt_on", 1.0f}, {"flt_mode", 4.0f}, // QUANTIZE: 0=OFF, 1=12-ET, 2=8-ET, 3=12-JI, 4=8-JI (Manual p.21!)
                {"flt_cutoff", 920.0f}, {"flt_res", 0.34f},
                {"mod1_amt", 0.56f},      // Bipolar VCF EG AMT (-1..+1, Manual p.24!)
                {"sub_level", 0.86f},     // Output VOLUME
                {"env1_attack", 0.004f}, {"env1_decay", 0.34f}, {"env1_sustain", 0.0f}, {"env1_release", 0.16f}, // VCA EG
                {"env2_attack", 0.006f}, {"env2_decay", 0.28f}, {"env2_sustain", 0.0f}, {"env2_release", 0.14f}, // VCF EG
                // Sequencer 1 (STEP 1..4) & Sequencer 2 (STEP 1..4) Bipolar Pitch Steps (-1..+1)
                {"mod2_amt", 0.00f}, {"mod3_amt", 0.42f}, {"mod4_amt", 0.25f}, {"mod5_amt", 0.67f},
                {"mod6_amt", 0.00f}, {"mod7_amt", -0.25f}, {"mod8_amt", 0.50f}, {"osca_pan", 0.17f},
                // 4 Polyrhythm Generators (Divisors /16..1 CW: R1=/3, R2=/4, R3=/5, R4=/7!)
                {"osca_width", 0.87f},    // RHYTHM 1 = /3
                {"oscb_width", 0.80f},    // RHYTHM 2 = /4
                {"flt_fat", 0.73f},       // RHYTHM 3 = /5
                {"flt_drive", 0.60f},     // RHYTHM 4 = /7
                {"lfo1_shape", 1.0f},     // R1 -> SEQ 1 (0=OFF, 1=SEQ1, 2=SEQ2, 3=SEQ1+2)
                {"lfo2_shape", 2.0f},     // R2 -> SEQ 2
                {"lfo3_shape", 1.0f},     // R3 -> SEQ 1
                {"sub_shape", 0.0f},      // R4 -> OFF
                // Master TEMPO, Transport (PLAY, EG, OR/XOR Logic) & 32-Point Patchbay Preset!
                {"lfo1_rate", 14.0f},     // Master Clock Tempo (Hz: 14 Hz /3 = 4.67 Hz, /4 = 3.5 Hz polyrhythm!)
                {"sub_direct", 1.0f},     // PLAY: 1=Polyrhythm Running, 0=Direct Single Percussive Hit!
                {"flt2_on", 1.0f},        // EG: 1=Percussive Trigger per step, 0=Held/Gate smooth steps!
                {"flt2_parallel", 0.0f},  // Rhythm Logic: 0=OR, 1=XOR (Manual CC 113!)
                {"flt2_mode", 0.0f},      // 32-Point Patchbay Routing: 0=Normalled .. 7=SEQ2->VCO1 SUBS
                {"fx_chorus_on", 0.0f}, {"fx_delay_on", 0.0f}, {"fx_reverb_on", 0.0f}
            };
            break;

        case Model_MelloMicro: // Mellotron M4000D Micro — Iconic MkII Flute + M400 3 Violins Dual-Bank Init!
            p = {
                {"synth_model", 34.0f}, {"poly_mode", 0.0f}, {"glide_time", 0.0f}, {"vintage_drift", 0.14f},
                {"osca_on", 1.0f}, {"osca_engine", 0.0f}, {"oscb_on", 1.0f}, {"oscb_engine", 0.0f},
                // Bank A (SELECT A: 0..1 -> 0..15) & Bank B (SELECT B: 0..1 -> 0..15)
                {"osca_wt_pos", 0.0f},         // Bank A = 0: MkII Flute ("Strawberry Fields")
                {"oscb_wt_pos", 1.0f / 15.0f}, // Bank B = 1: M400 3 Violins
                {"osca_blend", 0.35f},         // A / MIX / B crossfade (0=A, 0.5=MIX, 1=B)
                {"osca_oct", 0.0f},            // LOW / HIGH range toggle (-1=LOW, 0=MID, +1=HIGH)
                {"mod1_amt", 0.0f},            // PITCH Varispeed (-1..+1 -> -7..+7 semitones!)
                {"sub_level", 0.86f},          // VOLUME
                {"flt_on", 1.0f}, {"flt_cutoff", 6200.0f}, // Passive Analog TONE (650 Hz .. 11 kHz)
                {"flt_mode", 0.0f},            // SPEED: 0=1x Normal, 1=1/2x Half-Speed (-1 Oct), 2=1/4x Quarter-Speed (-2 Oct)
                {"osca_warp_mode", 0.0f},      // CHAR: 0=M400, 1=MkII Tube, 2=Chamberlin
                {"flt_drive", 0.28f},          // FLUTTER: Capstan Wow/Flutter & Pinch-Roller Scoop
                {"flt_fat", 0.26f},            // TAPE AGE: 3/8" Oxide Hiss, Warmth & Mechanical Key Click
                {"sub_direct", 1.0f},          // LOOP: 0=Authentic 8s Tape End, 1=Looped Sustain (Card 05/Optical)
                {"env1_attack", 0.014f}, {"env1_decay", 0.45f}, {"env1_sustain", 0.96f}, {"env1_release", 0.22f},
                {"fx_chorus_on", 0.0f}, {"fx_delay_on", 0.0f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.22f}
            };
            break;

        case Model_MatrixII: // Matrix II — Classic Manual p.20-21 Dual-VCO + Serial HPF/LPF + Trapezoid + 16x16 Matrix + Tape Delay!
            p = {
                {"synth_model", 35.0f}, {"poly_mode", 0.0f}, {"glide_time", 0.0f}, {"vintage_drift", 0.14f},
                {"osca_on", 1.0f}, {"osca_engine", 0.0f}, {"oscb_on", 1.0f}, {"oscb_engine", 0.0f},
                // 16x16 Patch Matrix Topology (0..7) & Ringmod Source B (0..5)
                {"osca_wt", 0.0f},        // Matrix Bank 0: Classic Lead/Bass (Osc1+2 -> Filter -> Trap VCA -> Ch1/2 + FX)
                {"oscb_wt", 0.0f},        // Ringmod Source B: 0=OSC2, 1=OSC3, 2=IN1/SCOPE, 3=IN2/INV, 4=NOISE, 5=VCF
                // Osc 1 (Pulse + Sine/Sharkfin) & Osc 2 (Pulse + Saw/Dual-SuperSaw + Hard Sync)
                {"osca_oct", 0.0f}, {"osca_semi", 0.0f}, {"osca_fine", 0.0f},
                {"osca_wt_pos", 0.64f},   // Osc 1 Shape (0.5=Sine/50%Sq; >0.5=Sharkfin + PWM)
                {"osca_level", 0.72f},    // Osc 1 Pulse Level
                {"osca_blend", 0.56f},    // Osc 1 Sine/Sharkfin Level
                {"osca_warp_mode", 0.0f}, // SYNC: 0=OFF, 1=OSC2->OSC1 Hard Sync
                {"lfo2_shape", 1.0f},     // Osc 1 Shape CV Switch: 0=PWM, 1=BOTH, 2=SINE
                {"oscb_oct", 0.0f}, {"oscb_semi", 0.0f}, {"oscb_fine", 7.0f},
                {"oscb_wt_pos", 0.58f},   // Osc 2 Shape (0=Saw -> 1=Dual Super-Saw + PWM)
                {"oscb_level", 0.38f},    // Osc 2 Pulse Level
                {"oscb_blend", 0.68f},    // Osc 2 Saw/SuperSaw Level
                {"lfo3_shape", 2.0f},     // Osc 2 Shape CV Switch: 0=PWM, 1=OFF, 2=SAW
                // Osc 3 (0.05..500Hz / KEY FOL) & Random S&H / Bitcrush + Zener Noise
                {"lfo1_rate", 2.4f},      // Osc 3 Tune (0.05..500Hz Free or KEY FOL)
                {"sub_direct", 0.0f},     // Osc 3 FREE(0) / KEY FOL(1)
                {"osca_detune", 0.50f},   // Osc 3 Shape (Tri/Saw/Ramp + PW)
                {"sub_level", 0.25f},     // Osc 3 Tri/Ramp Level
                {"lfo2_rate", 5.5f},      // Random S&H Rate (0.2Hz..3.5kHz Bitcrush)
                {"sub_shape", 1.0f},      // 0=OSC3 Pulse, 1=S&H Free, 2=S&H Gate
                {"oscb_detune", 0.20f},   // Random / Osc 3 Pulse Level
                {"noise_on", 1.0f}, {"noise_pitch", 0.52f}, {"noise_level", 0.06f},
                // Serial HPF + LPF Multimode Filter (Res >= 0.70 pure sine self-osc!)
                {"flt_on", 1.0f}, {"flt2_cutoff", 24.0f}, {"flt_cutoff", 3200.0f}, {"flt_res", 0.28f},
                {"flt_mode", 2.0f},       // Filter CV Switch: 0=BOTH(BP), 1=HPF, 2=LPF
                {"flt_drive", 0.32f},     // Filter Level / Warmth + VELC
                {"flt_keytrack", 0.55f},  // KEYC Filter Tracking
                // Ringmod, Built-in 112dB Tape/BBD Delay & Drone Reverb, Dual Output Ch1/2 + Tilt EQ
                {"osca_warp_amt", 0.0f},  // Ringmod Level
                {"flt2_on", 0.0f},        // Effects: 0=DELAY, 1=REVERB
                {"flt2_mode", 0.0f},      // FX Character: 0=TAPE, 1=BBD
                {"fx_delay_time_l", 0.32f}, {"fx_delay_fb", 0.36f}, {"flt_fat", 0.28f}, // FX Time, Feedback, Wet Level
                {"osca_pan", 0.28f}, {"oscb_pan", 0.72f}, // Output Ch1 / Ch2 Stereo Pan
                {"flt2_res", 0.50f},      // Output Filter Tilt EQ (0.5=Flat)
                {"sub_on", 0.0f},         // Input 2 Invert Stereo Autopan (0=Off, 1=On)
                // Looping Trapezoid EG & VCA + Matrix CV Depths + Joystick X/Y & X/Y Level
                {"env1_attack", 0.008f}, {"env1_sustain", 0.78f}, {"env1_decay", 0.42f}, {"env1_release", 0.34f},
                {"flt2_parallel", 0.0f},  // Trapezoid: 0=Manual/MIDI Gate (OFF>9), 1=Looping
                {"osca_width", 0.86f},    // Trapezoid SIGNAL VCA Level
                {"mod1_amt", 0.48f},      // Trapezoid CV -> Filter Cutoff
                {"mod2_amt", 0.14f},      // Osc3/S&H -> Filter Freq
                {"mod3_amt", 0.0f},       // Osc3/S&H -> Osc1+2 Pitch
                {"mod4_amt", 0.22f},      // Osc3/JoyX -> Osc1+2 Shape
                {"mod5_amt", 0.0f},       // Osc2 -> Osc1 Audio FM
                {"mod6_amt", 0.24f},      // Joystick X -> Shape/Pitch
                {"mod7_amt", 0.40f},      // Joystick Y -> Filter Cutoff
                {"mod8_amt", 0.0f},       // Osc3 -> VC Decay / Autopan Depth
                {"macro1", 0.50f}, {"macro2", 0.50f}, {"macro3", 0.65f}, {"macro4", 0.65f},
                {"fx_chorus_on", 0.0f}, {"fx_delay_on", 0.0f}, {"fx_reverb_on", 0.0f}
            };
            break;

        case Model_Cosmograph: // Cosmograph — Expressive Phase-Distortion + Wavefold + Harmonic Alias + Bliss Reverb Init!
            p = {
                {"synth_model", 36.0f}, {"poly_mode", 0.0f}, {"glide_time", 0.04f}, {"vintage_drift", 0.06f},
                {"osca_on", 1.0f}, {"osca_engine", 0.0f}, {"oscb_on", 1.0f}, {"oscb_engine", 0.0f},
                // Core Sine Phase-Distortion + West-Coast Wavefolding
                {"osca_wt_pos", 0.34f},   // SIZE (0=pure sine -> 1=metallic glassy spike wave)
                {"osca_blend", 0.62f},    // TILT (bipolar 0.5=neutral; <0.5 / >0.5 asymmetric formant/brass)
                {"osca_warp_amt", 0.36f}, // FOLD (0..0.25 clean gain -> 0.25..1.0 West Coast wavefolder)
                {"osca_level", 0.85f},    // MAIN SYNTH VOLUME
                // Harmonic Aliasing (F1/F2 intervals +/-12st) + Microtonal Scale (0..7)
                {"osca_wt", 0.0f},        // SCALE: 0=Chromatic, 1=Just, 2=Hijaz, 3=Hirajoshi, 4=Pelog, 5=Slendro, 6=24-TET, 7=19-TET
                {"oscb_level", 0.38f},    // ALIAS blend level (2 harmonic clone voices!)
                {"osca_semi", 7.0f},      // F1 Alias 1 interval (+7st fifth)
                {"oscb_semi", 12.0f},     // F2 Alias 2 interval (+12st octave)
                // Dedicated Sub Oscillator
                {"sub_shape", 0.0f},      // SUB WAVE: 0=Sine, 1=Saw, 2=Square
                {"sub_oct", -1.0f},       // SUB OCT: 0=Unison, -1=-1 Oct, -2=-2 Oct
                {"sub_level", 0.32f},     // SUB AMP
                // 5th Osc: Complex Modulation Oscillator (0.001 Hz .. 3 kHz)
                {"lfo1_rate", 4.5f},      // MOD SPEED
                {"lfo1_shape", 0.0f},     // MOD WAVE: 0=Sine, 1=Saw, 2=Random
                {"oscb_wt", 3.0f},        // MOD DEST: 0=AM, 1=FM, 2=SIZE, 3=TILT, 4=FOLD, 5=MIX
                {"mod1_amt", 0.18f},      // MOD AMOUNT
                {"sub_direct", 0.0f},     // MOD TRACK: 0=Key Track, 1=Fixed Free
                // Dynamic LPG-like Filter (LP/HP/BP) + Pan + Complex LFO
                {"flt_on", 1.0f}, {"flt_mode", 0.0f}, // 0=LP, 1=HP, 2=BP
                {"flt_cutoff", 4800.0f}, {"flt_res", 0.22f}, {"mod2_amt", 0.38f}, // Cutoff, Res, ENV->Filter
                {"osca_pan", 0.50f},      // PAN
                {"lfo2_shape", 0.0f},     // LFO WAVE: 0=Sin, 1=Tri, 2=Ramp, 3=Saw, 4=Sqr, 5=Rnd
                {"lfo2_rate", 1.8f},      // LFO SPEED
                {"mod3_amt", 0.24f},      // LFO AMOUNT
                {"lfo3_shape", 0.0f},     // LFO DEST: 0=PAN, 1=FILTER, 2=TILT, 3=FOLD, 4=PITCH, 5=DIFFUSE
                // ASR Envelope + Staccato Vactrol + Reference Tune
                {"env1_attack", 0.025f}, {"env1_decay", 0.45f}, {"env1_sustain", 0.86f}, {"env1_release", 0.65f},
                {"flt2_parallel", 0.0f},  // STACCATO: 0=ASR Sustain, 1=Vactrol Staccato
                {"osca_fine", 0.0f},      // 440Hz Reference Fine Tune
                // Stereo Morphing Delay (0..0.25 Karplus-Strong / 0.25..1.0 Synced) + 6-Mode Diffuse Reverb + Dual-Reel Looper
                {"fx_delay_time_l", 0.44f}, // DELAY DeltaT (0..0.25 Karplus resonator, 0.25..1.0 tempo-synced)
                {"fx_delay_fb", 0.42f},     // REGEN (up to infinite non-clipping hold)
                {"osca_detune", 0.22f},     // DELAY SHIFT stereo L/R offset
                {"flt_fat", 0.26f},         // DELAY MIX
                {"flt_drive", 0.42f},       // DIFFUSE (Reverb intensity/gate)
                {"flt2_mode", 1.0f},        // DIFFUSE MODE: 0=Normal, 1=Bliss(Shimmer), 2=Ducked, 3=Gated, 4=Dark, 5=Space
                {"oscb_detune", 0.72f},     // LOOP A VOLUME
                {"oscb_blend", 0.72f},      // LOOP B VOLUME
                {"flt2_on", 0.0f},          // LOOP A REC/OVERDUB
                {"sub_on", 0.0f},           // LOOP B REC/OVERDUB
                {"osca_warp_mode", 0.0f},   // LOOP REVERSE (0=Fwd, 1=Rev)
                {"osca_width", 0.15f},      // LOOP DRIFT (0..50% stereo phase drift)
                {"macro1", 0.0f}, {"macro2", 0.0f}, // ModKeys P1 (->Sub) & P2 (->Alias)
                {"fx_chorus_on", 0.0f}, {"fx_delay_on", 0.0f}, {"fx_reverb_on", 0.0f}
            };
            break;

        case Model_Leviathan8: // Leviathan 8 — 8-Voice Wavemorphing + Dual Mutant + Dual Series/Parallel Filter Init!
            p = {
                {"synth_model", 37.0f}, {"poly_mode", 0.0f}, {"glide_time", 0.02f}, {"vintage_drift", 0.16f}, {"mpe_enabled", 1.0f},
                {"osca_on", 1.0f}, {"osca_engine", 0.0f}, {"oscb_on", 1.0f}, {"oscb_engine", 0.0f},
                // OSC 1 (WaveList 0..7 + WaveScan 0..1 + Mutant 1 Mode 0..7 + Depth + Blend + BitRedux)
                {"osca_wt", 0.0f},        // OSC 1 WaveList (0=Classic .. 7=Harmon)
                {"osca_wt_pos", 0.42f},   // OSC 1 WaveScan 1.0..8.0
                {"osca_oct", 0.0f}, {"osca_semi", 0.0f}, {"osca_fine", 0.0f},
                {"osca_warp_mode", 1.0f}, // MUTANT 1: 0=FM-Lin, 1=WavStack, 2=OSC Sync, 3=PW-Orig, 4=PW-Sqeez, 5=PW-Warp, 6=Harmonic, 7=PhazDiff
                {"osca_warp_amt", 0.36f}, // MUTANT 1 Depth
                {"osca_blend", 0.65f},    // MUTANT 1 Dry/Wet & Ratio
                {"osca_detune", 0.0f},    // Oscillator BitRedux (0=Off .. 1=3-bit crush!)
                {"osca_level", 0.84f},    // Mixer OSC 1 Level
                {"osca_width", 0.68f},    // Voice Stereo Width (Rotate/Alter spread)
                // OSC 2 (WaveList 0..7 + WaveScan 0..1 + Mutant 2 Mode 0..7 + Depth + Blend + Ring Mod)
                {"oscb_wt", 1.0f},        // OSC 2 WaveList (1=SpectGlass)
                {"oscb_wt_pos", 0.34f},   // OSC 2 WaveScan 1.0..8.0
                {"oscb_oct", 0.0f}, {"oscb_semi", 0.0f}, {"oscb_fine", 7.0f},
                {"oscb_warp_mode", 0.0f}, // MUTANT 2: 0=FM-Lin .. 7=PhazDiff
                {"oscb_warp_amt", 0.22f}, // MUTANT 2 Depth
                {"oscb_blend", 0.55f},    // MUTANT 2 Dry/Wet & Ratio
                {"oscb_detune", 0.0f},    // Ring Mod Level (OSC 1 x OSC 2!)
                {"oscb_level", 0.72f},    // Mixer OSC 2 Level
                // OSC 3 (Single-Wave Fixed Sub/Harmonic) + Noise + Warm Mode
                {"sub_on", 1.0f}, {"sub_shape", 0.0f}, {"sub_oct", -1.0f}, {"sub_level", 0.36f},
                {"sub_direct", 1.0f},     // Voice WARM MODE (0=HiFi Digital, 1=Warm Low-Boost/Silky HF!)
                {"noise_on", 1.0f}, {"noise_pitch", 0.55f}, {"noise_level", 0.04f},
                // Dual Filters: Filter 1 (8 Models: Ldr24/Fat24/Ldr12/MS20LP/MS20HP/LPG/8Pole/Vowel) + Filter 2 (SEM 12dB Continuous Morph!)
                {"flt_on", 1.0f}, {"flt_mode", 1.0f}, {"flt_cutoff", 2600.0f}, {"flt_res", 0.22f}, {"flt_drive", 0.24f}, {"flt_keytrack", 0.55f},
                {"flt2_on", 1.0f}, {"flt2_mode", 0.0f}, {"flt2_cutoff", 6400.0f}, {"flt2_res", 0.14f}, {"flt2_drive", 0.0f}, {"flt2_parallel", 0.0f},
                // Envelopes (ENV1=Amp, ENV2=Filter, ENV3=WaveScan/Mutant) & LFOs (LFO1=Filter, LFO2=WaveScan/Mutant, LFO3=Vibrato)
                {"env1_attack", 0.024f}, {"env1_decay", 0.72f}, {"env1_sustain", 0.80f}, {"env1_release", 0.58f},
                {"env2_attack", 0.018f}, {"env2_decay", 0.58f}, {"env2_sustain", 0.32f}, {"env2_release", 0.48f},
                {"env3_attack", 0.065f}, {"env3_decay", 0.85f}, {"env3_sustain", 0.25f}, {"env3_release", 0.55f},
                {"lfo1_shape", 0.0f}, {"lfo1_rate", 1.8f},
                {"lfo2_shape", 0.0f}, {"lfo2_rate", 0.48f},
                {"lfo3_shape", 0.0f}, {"lfo3_rate", 5.2f},
                // Pre-wired Mod Routes + 4 Live Macro Encoders (Master Control OLED Strip!)
                {"mod1_amt", 0.52f},      // ENV 1 -> Filter 1 Cutoff (bipolar)
                {"mod2_amt", 0.12f},      // LFO 1 -> Filter 1 Cutoff (bipolar)
                {"mod3_amt", 0.28f},      // ENV 1 -> Filter 2 Cutoff (bipolar)
                {"mod4_amt", 0.08f},      // LFO 1 -> Filter 2 Cutoff (bipolar)
                {"mod5_amt", 0.26f},      // ENV 3 -> WaveScan 1+2 Morph!
                {"mod6_amt", 0.22f},      // LFO 2 -> WaveScan + Mutant Depth!
                {"mod7_amt", 0.08f},      // LFO 3 -> Pitch Vibrato / Tremolo
                {"macro1", 0.50f}, {"macro2", 0.50f}, {"macro3", 0.50f}, {"macro4", 0.35f},
                // Built-In Studio FX (Chorus Pre-FX + Stereo Delay + Cloud Reverb)
                {"fx_chorus_on", 1.0f}, {"fx_chorus_rate", 0.42f}, {"fx_chorus_depth", 0.44f}, {"fx_chorus_mix", 0.26f},
                {"fx_delay_on", 1.0f},  {"fx_delay_time_l", 0.375f}, {"fx_delay_time_r", 0.50f}, {"fx_delay_fb", 0.36f}, {"fx_delay_mix", 0.20f},
                {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.78f}, {"fx_reverb_damp", 0.32f}, {"fx_reverb_mix", 0.28f}
            };
            break;

        case Model_OpBoxII: // OpBox II — 16-Voice Multi-Machine Digital FM Synth (FM Tone Init w/ Supervoid Reverb & Saturator Delay!)
            p = {
                {"synth_model", 38.0f}, {"poly_mode", 0.0f}, {"glide_time", 0.0f}, {"vintage_drift", 0.04f},
                {"osca_on", 1.0f}, {"osca_engine", 0.0f}, {"oscb_on", 1.0f}, {"oscb_engine", 0.0f},
                // SYN Machine (0=FM TONE, 1=FM DRUM, 2=WAVETONE, 3=SWARMER) & Algorithm / Mod Mode
                {"osca_wt", 0.0f},        // Machine: 0=FM TONE
                {"osca_warp_mode", 0.0f}, // FM Tone Algo 0..7 (or Wavetone Mod: 0=OFF, 1=RING, 2=RING FIX, 3=SYNC)
                {"osca_oct", 0.0f}, {"osca_semi", 0.0f}, {"osca_fine", 0.0f},
                {"osca_wt_pos", 0.54f},   // HARM (bipolar 0.5=Sine, <0.5=OpC Harm, >0.5=OpA/B1 Harm) / WAV1 / MAIN
                {"osca_warp_amt", 0.24f}, // FDBK / SDEP / PD1 / ANIM
                {"osca_blend", 0.38f},    // X/Y MIX / FOLD / PD2
                {"osca_detune", 0.14f},   // DTUN / STIM / SWARM DET
                {"osca_level", 0.78f},    // LEV A / LEV 1 / BODY LEV
                {"oscb_wt_pos", 0.36f},   // WAV2 / SWARM WAVE
                {"oscb_semi", 12.0f},     // Ratio B / TUN2 (semitones)
                {"oscb_fine", 5.0f},
                {"oscb_warp_amt", 0.20f}, // PD2 / FM B Mod
                {"oscb_level", 0.56f},    // LEV B / LEV 2 / SWARM MIX
                {"sub_oct", 0.0f}, {"sub_level", 0.88f}, // M.OCT / Track Volume
                {"noise_on", 1.0f}, {"noise_pitch", 0.55f}, {"noise_level", 0.0f}, // Drum/Wavetone Noise / Swarmer N.MOD
                // 6 Filter Machines (0=Multi-Mode, 1=Lowpass 4, 2=Legacy LP/HP, 3=Comb-, 4=Comb+, 5=Equalizer) + Base-Width Filter!
                {"flt_on", 1.0f}, {"flt_mode", 0.0f}, {"flt_cutoff", 3400.0f}, {"flt_res", 0.24f}, {"flt_keytrack", 0.50f},
                {"flt2_drive", 0.0f},     // Filter TYPE (Multi-Mode 0=LP..0.5=BP..1=HP / Legacy <0.5 LP >=0.5 HP / Comb LPF / EQ Q)
                {"flt2_cutoff", 24.0f},   // Base-Width Filter BASE (HPF 20..8000 Hz)
                {"flt2_res", 0.90f},      // Base-Width Filter WIDTH (LPF 0..0.90 -> 280..19500 Hz / Bypass)
                {"flt2_parallel", 0.0f},  // Per-Voice FX Routing: 0=PRE-FILTER, 1=POST-FILTER!
                // Per-Voice FX (Overdrive, Bit Reduction, Sample Rate Reduction)
                {"flt_drive", 0.16f},     // OVER (Per-voice Overdrive!)
                {"oscb_detune", 0.0f},    // BR (Bit Reduction 0..1!)
                {"flt_fat", 0.0f},        // SRR (Sample Rate Reduction 0..1!)
                // Envelopes (ENV1=AMP, ENV2=FLTR/OpA, ENV3=OpB) & 3 Assignable LFOs
                {"env1_attack", 0.008f}, {"env1_decay", 0.68f}, {"env1_sustain", 0.72f}, {"env1_release", 0.48f},
                {"env2_attack", 0.004f}, {"env2_decay", 0.42f}, {"env2_sustain", 0.22f}, {"env2_release", 0.36f},
                {"env3_attack", 0.006f}, {"env3_decay", 0.34f}, {"env3_sustain", 0.18f}, {"env3_release", 0.32f},
                {"lfo1_shape", 0.0f}, {"lfo1_rate", 1.6f},
                {"lfo2_shape", 0.0f}, {"lfo2_rate", 0.65f},
                {"lfo3_shape", 0.0f}, {"lfo3_rate", 4.8f},
                {"mod1_amt", 0.48f},      // FLTR ENV Depth (bipolar)
                {"mod2_amt", 0.10f},      // LFO 1 -> Filter Freq
                {"mod3_amt", 0.14f},      // LFO 2 -> SYN HARM / PD / ANIM
                {"mod4_amt", 0.04f},      // LFO 3 -> Pitch / Stereo Pan
                {"osca_pan", 0.0f},
                // Send FX (Panoramic Chorus + Saturator Delay + Supervoid Reverb)
                {"fx_chorus_on", 1.0f}, {"fx_chorus_rate", 0.45f}, {"fx_chorus_depth", 0.48f}, {"fx_chorus_mix", 0.24f},
                {"fx_delay_on", 1.0f},  {"fx_delay_time_l", 0.375f}, {"fx_delay_time_r", 0.50f}, {"fx_delay_fb", 0.38f}, {"fx_delay_mix", 0.22f},
                {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.80f}, {"fx_reverb_damp", 0.30f}, {"fx_reverb_mix", 0.28f}
            };
            break;

        case Model_Slap: // Slap — 3D Real-Time Physical Modeling Organic Electric & Slap Bass (Clean Studio J-Bass Fingerstyle Init!)
            p = {
                {"synth_model", 39.0f}, {"poly_mode", 0.0f}, {"glide_time", 0.015f}, {"vintage_drift", 0.05f},
                {"osca_on", 1.0f}, {"osca_engine", 3.0f}, {"oscb_on", 1.0f}, {"oscb_engine", 3.0f},
                // Articulation (0=FINGERSTYLE, 1=AUTO SLAP, 2=THUMB SLAP, 3=INDEX POP, 4=PICK / MUTE)
                {"osca_wt", 0.0f},        // Clean organic studio Fingerstyle Electric Bass init (zero distortion/noise!)
                {"osca_oct", -1.0f},      // Authentic 4-string electric bass register (E1..G3)
                {"osca_semi", 0.0f}, {"osca_fine", 0.0f},
                {"osca_level", 0.74f},    // PLUCK / SLAP FORCE
                {"flt_drive", 0.04f},     // FRET CLANK (clean on fingerstyle; raise for fret growl & slap!)
                {"osca_wt_pos", 0.26f},   // STRIKE POS (warm sweet spot between neck & bridge)
                {"osca_detune", 0.28f},   // STIFFNESS (wound steel inharmonicity B)
                {"oscb_detune", 0.24f},   // STRING AGE (0=fresh roundwound steel .. 1=vintage flatwound)
                {"env1_attack", 0.001f}, {"env1_decay", 1.35f}, {"env1_sustain", 0.85f}, {"env1_release", 0.12f},
                // Dual Magnetic Pickups + Clean 18V Preamp + Wood Body + Gentle Optical Comp + Clean Amp Cab
                {"osca_blend", 0.42f},    // PICKUP BLEND (warm organic J-Bass neck+bridge blend)
                {"flt_cutoff", 4200.0f},  // COIL TONE (clean magnetic pickup passive/active LPF)
                {"flt_res", 0.18f},       // COIL Q (subtle pickup LCR resonance)
                {"oscb_level", 0.36f},    // BODY WOOD (Ash/Alder 4-mode FTM solidbody wood warmth)
                {"sub_level", 0.38f},     // BASS EQ (clean warm 68 Hz low shelf)
                {"flt_fat", 0.28f},       // OPT COMP (gentle studio optical bass leveler)
                {"flt2_drive", 0.0f},     // AMP DRIVE = 0.0 (100% CLEAN studio headroom by default!)
                {"sub_on", 0.0f},         // MID SCOOP off on clean fingerstyle init (on for studio slap!)
                {"noise_on", 0.0f},       // BRIGHT off on warm fingerstyle init (on for slap sparkle!)
                {"flt2_on", 1.0f},        // AMP CAB (clean studio bass cab voicing)
                {"flt_on", 0.0f},         // ENV FILTER (Mu-Tron funk auto-wah)
                {"sub_direct", 0.0f},     // 80s CRT Phosphor Color: 0=P31 GREEN, 1=AMBER EL
                {"fx_reverb_on", 0.0f}, {"fx_chorus_on", 0.0f}, {"fx_delay_on", 0.0f}
            };
            break;

        case Model_Bratty: // Bratty (BR-1) - Modern Physical Modeling Brass & Woodwind Workstation (Bb Trumpet Init!)
            p = {
                {"synth_model", 40.0f}, {"poly_mode", 0.0f}, {"glide_time", 0.025f}, {"vintage_drift", 0.06f},
                {"osca_on", 1.0f}, {"osca_engine", 3.0f}, {"oscb_engine", 3.0f},
                // Instrument Selection: oscb_on=0 (BRASS) / 1 (WOODWIND), osca_wt=0..5 (exact instrument!)
                {"oscb_on", 0.0f},        // 0 = BRASS FAMILY (1 = WOODWIND FAMILY)
                {"osca_wt", 0.0f},        // 0 = Bb Trumpet
                {"osca_oct", 0.0f}, {"osca_semi", 0.0f}, {"osca_fine", 0.0f},
                // Embouchure & Physical Exciter Controls
                {"osca_wt_pos", 0.68f},   // BREATH PRESSURE (drives brass shockwave / reed bite / flute overblow)
                {"osca_warp_amt", 0.56f}, // BRATTY / BITE (nonlinear shockwave steepening / reed stiffness)
                {"osca_detune", 0.48f},   // EMBOUCHURE (lip tension / oral formant shift)
                {"noise_level", 0.14f},   // AIR / CHIFF (band-shaped labium chiff & embouchure air)
                // Articulation & Expression
                {"osca_blend", 0.0f},     // GROWL (uvular / flutter-tongue 26-38 Hz AM+FM)
                {"flt_drive", 0.52f},     // TONGUE (attack tonguing articulation: soft breath -> crisp staccato)
                {"oscb_wt_pos", 0.24f},   // VIB DEPTH (delayed diaphragm / lip vibrato)
                {"lfo1_rate", 5.4f},      // VIB RATE (Hz)
                // Bore / Mute / Ensemble
                {"flt_on", 1.0f},
                {"flt_mode", 0.0f},       // MUTE / BORE: 0=OPEN, 1=STRAIGHT, 2=HARMON/SUBTONE, 3=CUP/VELVET
                {"flt_cutoff", 9200.0f},  // BELL TONE (acoustic radiation cutoff)
                {"flt_res", 0.32f},       // FORMANT Q (body & bell formant prominence)
                {"oscb_detune", 0.0f},    // ENSEMBLE (solo -> multi-player stereo section)
                // Envelope & Studio Room
                {"env1_attack", 0.022f}, {"env1_decay", 0.45f}, {"env1_sustain", 0.92f}, {"env1_release", 0.14f},
                {"sub_level", 0.34f},     // BODY ROOM (built-in scoring stage early reflections)
                {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.72f}, {"fx_reverb_damp", 0.38f}, {"fx_reverb_mix", 0.22f},
                {"fx_chorus_on", 0.0f}, {"fx_delay_on", 0.0f}
            };
            break;

        case Model_LarusDefault:
        default:
            p = {
                {"synth_model", 0.0f}, {"poly_mode", 0.0f},
                {"osca_on", 1.0f}, {"osca_engine", 0.0f}, {"osca_wt_pos", 0.66f}, {"osca_unison", 3.0f}, {"osca_detune", 0.18f}, {"osca_level", 0.72f},
                {"flt_on", 1.0f}, {"flt_mode", 1.0f}, {"flt_cutoff", 2800.0f}, {"flt_res", 0.12f},
                {"env1_attack", 0.006f}, {"env1_decay", 0.45f}, {"env1_sustain", 0.78f}, {"env1_release", 0.35f},
                {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.65f}, {"fx_reverb_mix", 0.20f}
            };
            break;
    }
    return p;
}

// Shared 24-Harmonic Additive Timbre Spectra for Clavier II (Synclavier II) — musical 1/k^p rolloff for silky hi-fi clarity!
inline void getClavier24Harmonics(int bankIdx, float morph01, std::array<float, 24>& outH) noexcept
{
    static constexpr float kBanks[7][24] = {
        // 0: Beat It Gong (deep resonant fundamental + bell-like prime harmonics with smooth upper decay!)
        { 1.00f, 0.26f, 0.54f, 0.14f, 0.38f, 0.10f, 0.30f, 0.12f, 0.22f, 0.07f, 0.18f, 0.08f,
          0.14f, 0.05f, 0.11f, 0.05f, 0.08f, 0.04f, 0.06f, 0.03f, 0.05f, 0.02f, 0.04f, 0.02f },
        // 1: Glass Harp (silky pure liquid crystal overtones — zero brittle upper hash!)
        { 1.00f, 0.44f, 0.14f, 0.30f, 0.08f, 0.18f, 0.20f, 0.06f, 0.11f, 0.04f, 0.10f, 0.05f,
          0.03f, 0.07f, 0.02f, 0.05f, 0.02f, 0.04f, 0.01f, 0.03f, 0.01f, 0.02f, 0.01f, 0.01f },
        // 2: 80s Synclavier Brass (warm lush harmonic ramp with musical 1/k decay!)
        { 1.00f, 0.72f, 0.56f, 0.44f, 0.35f, 0.28f, 0.22f, 0.18f, 0.14f, 0.11f, 0.09f, 0.07f,
          0.06f, 0.05f, 0.04f, 0.035f, 0.03f, 0.025f, 0.02f, 0.018f, 0.015f, 0.012f, 0.01f, 0.008f },
        // 3: Hollow Flute (pure velvety fundamental + soft odd woodwind harmonics!)
        { 1.00f, 0.12f, 0.30f, 0.05f, 0.14f, 0.03f, 0.07f, 0.02f, 0.04f, 0.01f, 0.02f, 0.01f,
          0.01f, 0.00f, 0.00f, 0.00f, 0.00f, 0.00f, 0.00f, 0.00f, 0.00f, 0.00f, 0.00f, 0.00f },
        // 4: Cathedral Pipe Organ (classic balanced drawbar 1,2,3,4,6,8,12,16 partials!)
        { 0.95f, 0.70f, 0.42f, 0.52f, 0.05f, 0.28f, 0.04f, 0.26f, 0.03f, 0.08f, 0.02f, 0.14f,
          0.02f, 0.03f, 0.01f, 0.10f, 0.01f, 0.02f, 0.01f, 0.05f, 0.01f, 0.01f, 0.01f, 0.04f },
        // 5: Digital Vocal Choir (warm singing vocal-formant peaks!)
        { 1.00f, 0.62f, 0.44f, 0.66f, 0.46f, 0.20f, 0.12f, 0.26f, 0.30f, 0.18f, 0.08f, 0.05f,
          0.09f, 0.10f, 0.06f, 0.03f, 0.02f, 0.02f, 0.01f, 0.01f, 0.01f, 0.01f, 0.00f, 0.00f },
        // 6: Silk Digital Strings (creamy orchestral cinema strings!)
        { 1.00f, 0.68f, 0.48f, 0.36f, 0.28f, 0.22f, 0.17f, 0.14f, 0.11f, 0.09f, 0.075f, 0.06f,
          0.05f, 0.042f, 0.035f, 0.03f, 0.025f, 0.02f, 0.018f, 0.015f, 0.012f, 0.01f, 0.008f, 0.006f }
    };

    const int b = juce::jlimit(0, 6, bankIdx);
    const float m = juce::jlimit(0.0f, 1.0f, morph01);
    const float maxActive = 2.0f + m * 22.0f;
    for (int h = 0; h < 24; ++h)
    {
        float gate = juce::jlimit(0.0f, 1.0f, (maxActive - static_cast<float>(h)) * 0.38f);
        float tilt = (h == 0) ? 1.0f : (0.18f + 0.82f * gate);
        outH[static_cast<size_t>(h)] = kBanks[b][h] * tilt;
    }
}

// Shared 32-Harmonic Time-Evolving Spectral Profiles for Page IIx (Fairlight CMI Series IIx)!
// Used identically by BOTH the DSP engine AND the iconic 3D Green-Phosphor CRT Page D Isometric Waterfall!
inline void getFairlight32Harmonics(int voiceIdx, float time01, std::array<float, 32>& outH) noexcept
{
    const int v = juce::jlimit(0, 6, voiceIdx);
    const float t = juce::jlimit(0.0f, 1.0f, time01);

    for (int i = 0; i < 32; ++i)
    {
        const float k = static_cast<float>(i + 1); // harmonic number 1..32
        float amp = 0.0f;
        switch (v)
        {
            case 0: // ARR1 VOX — Famous Fairlight Breath-Choir ("Aah" -> "Ooh" formant evolution!)
            {
                const float f1 = 2.6f - 0.8f * t;   // Formant 1 sweeps gently darker on sustain
                const float f2 = 6.4f - 1.8f * t;   // Formant 2
                const float f3 = 13.5f - 2.0f * t;  // Ethereal airy singer formant
                const float g1 = std::exp(-0.55f * (k - f1) * (k - f1));
                const float g2 = 0.72f * std::exp(-0.24f * (k - f2) * (k - f2));
                const float g3 = 0.26f * std::exp(-0.12f * (k - f3) * (k - f3)) * (1.0f - 0.45f * t);
                amp = (i == 0 ? 0.92f : 0.0f) + 0.85f * g1 + g2 + g3;
                amp *= 1.0f / (1.0f + 0.045f * k);
                break;
            }
            case 1: // ORCH5 HIT — Legendary Fairlight Orchestra Stab (Firebird chordal harmonic cluster!)
            {
                const float decay = std::exp(-t * (0.35f + 0.14f * k));
                const bool isChordPartial = (i == 0 || i == 1 || i == 2 || i == 3 || i == 4 || i == 5
                                          || i == 7 || i == 9 || i == 11 || i == 14 || i == 15);
                const float base = (isChordPartial ? 1.05f : 0.36f) / std::pow(k, 0.72f);
                amp = base * decay * (1.0f + 0.35f * (1.0f - t));
                break;
            }
            case 2: // SARARR STR — Haunting Glassy 1983 Fairlight Loop Strings!
            {
                const float bowBloom = 0.45f + 0.55f * std::sin(3.14159265f * std::min(1.0f, t * 0.85f + 0.15f));
                const float saw = 1.0f / std::pow(k, 0.88f);
                const float shimmer = 0.78f + 0.22f * std::cos(k * 0.85f + t * 5.2f);
                amp = saw * shimmer * (i < 4 ? 1.0f : bowBloom);
                break;
            }
            case 3: // FLUTE BRTH — Peter Gabriel Shakuhachi / Pan Flute (pure hollow odd partials + airy attack!)
            {
                const bool isOdd = ((i & 1) == 0);
                const float attackAir = std::exp(-t * 4.5f);
                amp = (i == 0) ? 1.0f
                    : (isOdd ? (0.48f / std::pow(k, 1.35f)) : (0.14f / std::pow(k, 1.55f)));
                amp += 0.28f * attackAir * std::exp(-0.18f * (k - 7.0f) * (k - 7.0f));
                break;
            }
            case 4: // CELLO BOW — Expressive Warm Bowed Cello with Wooden Body Formants!
            {
                const float body1 = 1.0f + 0.55f * std::exp(-0.35f * (k - 2.2f) * (k - 2.2f));
                const float body2 = 1.0f + 0.42f * std::exp(-0.18f * (k - 5.5f) * (k - 5.5f));
                const float bowRoll = 1.0f / std::pow(k, 0.92f + 0.28f * t);
                amp = bowRoll * body1 * body2 * 0.72f;
                break;
            }
            case 5: // GLASS BELL — Crystalline Fairlight Digital Chime (sparkling transient -> pure glass sustain!)
            {
                const float hiDecay = std::exp(-t * (0.25f + 0.22f * k));
                const bool bellPeak = (i == 0 || i == 1 || i == 3 || i == 6 || i == 10 || i == 15 || i == 21);
                amp = (bellPeak ? 0.96f : 0.10f) / std::pow(k, 0.65f) * (i == 0 ? 1.0f : hiDecay);
                break;
            }
            case 6: // BRASS IIx — 1983 Fairlight Pop Brass Swell!
            default:
            {
                const float swell = 0.28f + 0.72f * (1.0f - std::exp(-t * 3.8f));
                const float midBoost = 1.0f + 0.45f * std::exp(-0.15f * (k - 4.5f) * (k - 4.5f));
                amp = (1.0f / std::pow(k, 0.85f)) * midBoost * (i < 2 ? 1.0f : swell) * 0.80f;
                break;
            }
        }
        outH[static_cast<size_t>(i)] = juce::jlimit(0.0f, 1.0f, amp);
    }
}

// Shared 1973 Moog 914 Fixed Filter Bank (12 Authentic Half-Octave Resonant Bandpass Frequencies: 125 Hz .. 5.6 kHz)!
// Used identically by BOTH the real-time 12-band ZDF SVF DSP bank AND the 914 FFB module panel UI!
inline constexpr float kMoog914BandHz[12] = {
    125.0f, 175.0f, 250.0f, 350.0f, 500.0f, 700.0f,
    1000.0f, 1400.0f, 2000.0f, 2800.0f, 4000.0f, 5600.0f
};

inline void getMoog914BandGains(int profileIdx, float tilt01, std::array<float, 12>& outGains) noexcept
{
    static constexpr float kProfiles[8][12] = {
        // 0: FLAT / DIRECT (All bands balanced)
        { 0.78f, 0.78f, 0.78f, 0.78f, 0.78f, 0.78f, 0.78f, 0.78f, 0.78f, 0.78f, 0.78f, 0.78f },
        // 1: CARLOS CELLO (Switched-On Bach wooden string body formants @ 175/350/700/2000 Hz!)
        { 0.92f, 1.28f, 0.86f, 1.32f, 0.72f, 1.18f, 0.65f, 0.88f, 1.12f, 0.74f, 0.56f, 0.42f },
        // 2: BERLIN PULSE (Tangerine Dream / Klaus Schulze rhythmic sequence cut @ 250/1k/2.8k Hz!)
        { 0.95f, 0.62f, 1.24f, 0.54f, 0.88f, 0.58f, 1.34f, 0.66f, 0.92f, 1.30f, 0.82f, 0.68f },
        // 3: VOCAL FORMANT (Choir / Clockwork Orange singing formants @ 500/1.4k/2.8k Hz!)
        { 0.45f, 0.55f, 0.78f, 1.05f, 1.38f, 0.85f, 0.52f, 1.35f, 0.78f, 1.28f, 0.55f, 0.40f },
        // 4: EMERSON BRASS (Monumental progressive-rock modular horn @ 350/1k/2k/4k Hz!)
        { 0.84f, 0.92f, 1.04f, 1.28f, 0.88f, 1.08f, 1.32f, 1.14f, 1.28f, 1.02f, 1.22f, 0.88f },
        // 5: HOLLOW WOOD (Odd-band comb sculpture @ 125/500/2000/5600 Hz — spooky modular resonance!)
        { 1.30f, 0.26f, 0.44f, 0.30f, 1.36f, 0.28f, 0.46f, 0.32f, 1.34f, 0.28f, 0.48f, 1.18f },
        // 6: COSMIC SHIMMER (Deep 125 Hz sub foundation + airy 1.4k..5.6k Hz halo!)
        { 1.22f, 0.72f, 0.42f, 0.38f, 0.52f, 0.74f, 0.98f, 1.26f, 1.32f, 1.36f, 1.30f, 1.24f },
        // 7: DEEP SUB WALL (Massive 125/175/250 Hz Moog bass chest + smooth 1.4k presence!)
        { 1.40f, 1.34f, 1.22f, 0.86f, 0.64f, 0.52f, 0.68f, 0.96f, 0.62f, 0.44f, 0.32f, 0.24f }
    };

    const int p = juce::jlimit(0, 7, profileIdx);
    const float t = (juce::jlimit(0.0f, 1.0f, tilt01) - 0.5f) * 2.0f; // -1 (dark/low) .. +1 (bright/high)
    for (int i = 0; i < 12; ++i)
    {
        const float pos = (static_cast<float>(i) / 11.0f) * 2.0f - 1.0f; // -1..+1 across 125Hz..5.6kHz
        const float tiltGain = std::pow(2.0f, pos * t * 0.68f);
        outGains[static_cast<size_t>(i)] = juce::jlimit(0.10f, 1.60f, kProfiles[p][i] * tiltGain);
    }
}

// Shared 1982 PPG Wave 2.2 8-Bit 64-Wave Wavetable Harmonic Profiles (WT 00..07 + WT 08 = UPPER WAVES [UW] + Waves 60..63 Tri/Pls/Sqr/Saw!)
// Used by BOTH Cobalt22StaticRom DSP & Cobalt 2.2 Backlit LCD Waveform Scope (Owner's Manual pp. 2, 4, 11, 14)!
inline void getCobalt22WaveHarmonics(int wtIdx, float pos01, std::array<float, 16>& outH) noexcept
{
    const int wt = juce::jlimit(0, 8, wtIdx);
    const float t = juce::jlimit(0.0f, 1.0f, pos01);

    // PPG Wave 2.2 Owner's Manual p.4 & p.11: Waves 60..63 at the top of EVERY wavetable are Triangle, Pulse, Rectangle, Sawtooth!
    if (t >= 0.945f)
    {
        const int tailW = juce::jlimit(0, 3, static_cast<int>((t - 0.945f) / 0.014f));
        for (int i = 0; i < 16; ++i)
        {
            const float k = static_cast<float>(i + 1);
            float a = 0.0f;
            if (tailW == 0)      a = ((i & 1) == 0) ? (1.0f / (k * k)) : 0.0f;                 // 60: Triangle
            else if (tailW == 1) a = std::abs(std::sin(3.14159265f * k * 0.22f)) / k * 1.45f;  // 61: Narrow Pulse
            else if (tailW == 2) a = ((i & 1) == 0) ? (1.0f / k) : 0.0f;                       // 62: Rectangular / Square
            else                 a = 1.0f / k;                                                 // 63: Classic Sawtooth
            outH[static_cast<size_t>(i)] = juce::jlimit(0.0f, 1.0f, a);
        }
        return;
    }

    // WT 08 = PPG UPPER WAVES (UW = 1, Manual p.2 & p.14): Curated dramatic metallic/bell/hollow highlights across all PPG tables!
    if (wt == 8)
    {
        static constexpr int kUwSeq[8] = { 2, 1, 6, 7, 5, 4, 3, 0 }; // Metallic Bell -> Glass Choir -> Hollow Clav -> Formant -> Organ -> Strings -> Brass -> ResSweep!
        const int seg = juce::jlimit(0, 7, static_cast<int>(t * 8.0f));
        const int effW = kUwSeq[seg];
        const float effT = juce::jlimit(0.0f, 0.93f, 0.30f + 0.62f * ((t * 8.0f) - static_cast<float>(seg)));
        getCobalt22WaveHarmonics(effW, effT, outH);
        // Authentic PPG Upper Waves glassy metallic emphasis: crystalline upper bell/formant partials!
        outH[0] *= 0.25f;
        outH[1] = juce::jlimit(0.0f, 1.0f, outH[1] * 0.65f + 0.42f);
        for (int i = 2; i < 16; ++i)
        {
            const float metallic = ((i % 3) == 0 || (i % 5) == 2) ? 1.55f : 0.68f;
            outH[static_cast<size_t>(i)] = juce::jlimit(0.0f, 1.0f, outH[static_cast<size_t>(i)] * metallic + ((i == 4 || i == 7 || i == 11 || i == 14) ? 0.30f : 0.0f));
        }
        return;
    }

    int effWt = wt;
    float effT = t;

    for (int i = 0; i < 16; ++i)
    {
        const float k = static_cast<float>(i + 1);
        float a = 0.0f;
        switch (effWt)
        {
            case 0: // WT 00: PPG RESONANT SWEEP (Sine -> sweeping resonant digital peak across harmonics 2..14!)
            {
                const float pk = 1.5f + effT * 11.5f;
                const float res = std::exp(-0.22f * (k - pk) * (k - pk));
                a = (i == 0 ? 0.92f : (0.18f * effT / std::pow(k, 0.7f))) + 0.85f * res;
                break;
            }
            case 1: // WT 01: GLASS CHOIR (Iconic ethereal metallic PPG vocal choir morphing Aah -> Icy Shimmer!)
            {
                const float f1 = 2.4f + 1.2f * effT;
                const float f2 = 6.0f + 4.8f * effT;
                const float g1 = 0.82f * std::exp(-0.42f * (k - f1) * (k - f1));
                const float g2 = 0.68f * std::exp(-0.18f * (k - f2) * (k - f2));
                const float bell = (i == 6 || i == 9 || i == 13) ? (0.34f * effT) : 0.0f;
                a = (i == 0 ? 0.96f : 0.0f) + g1 + g2 + bell;
                break;
            }
            case 2: // WT 02: METALLIC BELL (Glassy German 8-bit FM-like steel chime & tubular harmonics!)
            {
                const bool chime = (i == 0 || i == 2 || i == 5 || i == 8 || i == 11 || i == 14);
                const float shimmer = 0.25f + 0.75f * effT;
                a = (i == 0 ? 0.90f : (chime ? (0.85f * shimmer / std::pow(k, 0.45f)) : (0.08f * effT / k)));
                break;
            }
            case 3: // WT 03: ANALOG BRASS (Bold hybrid PPG saw-brass harmonic sweep!)
            {
                const float cutoffH = 2.0f + effT * 13.0f;
                const float roll = 1.0f / (1.0f + std::pow(k / cutoffH, 2.6f));
                a = (1.0f / std::pow(k, 0.68f)) * roll * (i == 1 ? 1.15f : 1.0f);
                break;
            }
            case 4: // WT 04: PPG STRINGS (Icy-warm 80s synth-pop shimmering digital string ensemble!)
            {
                const float comb = 0.68f + 0.32f * std::cos(k * 0.95f + effT * 4.2f);
                a = (1.0f / std::pow(k, 0.76f)) * comb * (0.38f + 0.62f * effT);
                if (i == 0) a = 0.96f;
                break;
            }
            case 5: // WT 05: DIGITAL ORGAN (Hollow reed/drawbar digital pipe organ!)
            {
                const bool draw = (i == 0 || i == 1 || i == 2 || i == 3 || i == 5 || i == 7 || i == 11 || i == 15);
                a = draw ? (0.90f / std::pow(k, 0.55f) * (i < 3 ? 1.0f : (0.20f + 0.80f * effT))) : (0.04f * effT);
                break;
            }
            case 6: // WT 06: SLAP / CLAV (Funky metallic PPG clavinet & crisp bass pop!)
            {
                const bool odd = ((i & 1) == 0);
                const float bite = std::exp(-0.14f * (k - (4.0f + 6.0f * effT)) * (k - (4.0f + 6.0f * effT)));
                a = (odd ? 0.76f : 0.42f) / std::pow(k, 0.62f) + 0.55f * bite * effT;
                break;
            }
            case 7: // WT 07: FORMANT VOX (Sweeping Ooh -> Aah -> Eeh vocal wavetable!)
            default:
            {
                const float f1 = 2.0f + 2.8f * effT;
                const float f2 = 4.5f + 8.5f * effT;
                a = (i == 0 ? 0.88f : 0.0f)
                  + 0.90f * std::exp(-0.50f * (k - f1) * (k - f1))
                  + 0.75f * std::exp(-0.22f * (k - f2) * (k - f2));
                break;
            }
        }
        outH[static_cast<size_t>(i)] = juce::jlimit(0.0f, 1.0f, a);
    }
}

// =========================================================================
// SHARED 10-OSCILLATOR CHROMAPLANE ELECTROMAGNETIC FIELD LAYOUT & TUNINGS
// Official 4-3-3 Staggered Coil Coordinates + Official Manual Tunings (pp.37-40)!
// =========================================================================
// Order: Row 1 Bass (0..2), Row 2 Mid (3..5), Row 3 High (6..9)
inline constexpr float kChromaCoilX[10] = {
    0.16f, 0.42f, 0.68f,         // Row 1 (Bass: Bottom-Left EXT., Bottom-Mid, Bottom-Right)
    0.26f, 0.52f, 0.78f,         // Row 2 (Mid: Staggered center row)
    0.16f, 0.39f, 0.62f, 0.85f   // Row 3 (High: Top 4 coils!)
};
inline constexpr float kChromaCoilY[10] = {
    0.76f, 0.76f, 0.76f,         // Row 1 (Bottom)
    0.49f, 0.49f, 0.49f,         // Row 2 (Middle)
    0.22f, 0.22f, 0.22f, 0.22f   // Row 3 (Top)
};
inline constexpr int kChromaCoilRow[10] = { 0, 0, 0, 1, 1, 1, 2, 2, 2, 2 };

inline void getChromaPlaneTuningHz(int bankIdx, std::array<float, 10>& outHz) noexcept
{
    // Exact frequencies from the Official Chromaplane User Manual (pp.37-40) + 4 curated ambient tunings!
    static constexpr float kTunings[8][10] = {
        // 0: Pentatonic (Official Manual p.37: C2, G2, A2 | C3, F3, G3 | A3, D4, F4, G4)
        { 65.41f, 98.00f, 110.00f, 130.81f, 174.61f, 196.00f, 220.00f, 293.66f, 349.23f, 392.00f },
        // 1: Miyako-bushi (Official Manual p.38: A2, A4, B4 | E5, F5, A5 | B5, E6, F6, C6)
        { 110.00f, 440.00f, 493.88f, 659.26f, 698.46f, 880.00f, 987.77f, 1318.51f, 1396.91f, 1046.50f },
        // 2: Mode Mixing (Official Manual p.39: A2, A4, B4 | E5, F5, A5 | B5, E6, G6, C#6)
        { 110.00f, 440.00f, 493.88f, 659.26f, 698.46f, 880.00f, 987.77f, 1318.51f, 1567.98f, 1108.73f },
        // 3: Quintal Harmony (Official Manual p.40: C2, G2, D3 | A3, E4, B4 | F#5, C#6, G#6, D#7)
        { 65.41f, 98.00f, 146.83f, 220.00f, 329.63f, 493.88f, 739.99f, 1108.73f, 1661.22f, 2489.02f },
        // 4: Just Drone C (Pure Just-Intonation Harmonic Cloud: C2, G2, C3 | E3, G3, Bb3 | D4, E4, G4, B4)
        { 65.41f, 98.11f, 130.81f, 163.52f, 196.22f, 228.92f, 294.33f, 327.03f, 392.44f, 490.55f },
        // 5: Lydian Cloud (Dreamy F Lydian: F2, C3, G3 | A3, B3, E4 | F4, G4, A4, C5)
        { 87.31f, 130.81f, 196.00f, 220.00f, 246.94f, 329.63f, 349.23f, 392.00f, 440.00f, 523.25f },
        // 6: Dark Minor 9 (Cinematic D Minor 9: D2, A2, D3 | F3, A3, C4 | E4, F4, A4, D5)
        { 73.42f, 110.00f, 146.83f, 174.61f, 220.00f, 261.63f, 329.63f, 349.23f, 440.00f, 587.33f },
        // 7: Microtonal Halo (Eerie Passepartout Detuned Spectral Shimmer!)
        { 82.41f, 121.00f, 164.81f, 204.00f, 249.50f, 311.13f, 372.00f, 456.00f, 558.00f, 684.00f }
    };
    const int b = juce::jlimit(0, 7, bankIdx);
    for (int i = 0; i < 10; ++i)
        outHz[static_cast<size_t>(i)] = kTunings[b][i];
}

// =========================================================================
// SHARED MELLOTRON M4000D MICRO (SOUND CARD 01) 16 ICONIC MASTER TAPE BANK
// Single source of truth shared by ClassicSynthDeck Dual TFTs & DSP Engine!
// =========================================================================
struct MelloTapeInfo
{
    const char* modelBadge; // "MkI", "MkII", "M300", "M400", "CHMB"
    const char* category;   // "Woodwind", "Strings Bowed", "Choir", "Brass", "Organ", "Keys", "Percussion", "Chamberlin"
    const char* name;       // Exact Sound Card 01 master tape name!
    uint32_t    cabAccent;  // Miniature vintage Mellotron/Chamberlin cabinet illustration accent colour
};

inline const MelloTapeInfo& getMelloMicroTapeInfo(int idx) noexcept
{
    static constexpr MelloTapeInfo kTapes[16] = {
        { "MkII", "Woodwind",      "MkII Flute",        0xFFC88C48u }, // 0: Iconic Strawberry Fields Flute
        { "M400", "Strings Bowed", "3 Violins",         0xFFE6E4DCu }, // 1: Definitive Prog-Rock 3 Violins
        { "M400", "Choir",         "8 Voice Choir",     0xFFE6E4DCu }, // 2: Classic 8-Voice SATB Tape Choir
        { "M400", "Strings Bowed", "M400 Cello",        0xFFE6E4DCu }, // 3: Deep Woody Rosin Cello
        { "M300", "Strings Bowed", "Strings B Low",     0xFFC68446u }, // 4: Rare 1968 M300 Dark Strings (on Micro photo!)
        { "M400", "Strings Bowed", "16 Violins",        0xFFE6E4DCu }, // 5: Sweeping Orchestral 16 Violins
        { "M400", "Choir",         "4V Female Choir",   0xFFE6E4DCu }, // 6: Ethereal Female Choir
        { "M400", "Choir",         "Boys Choir",        0xFFE6E4DCu }, // 7: Cathedral Boys Choir
        { "MkII", "Brass",         "MkII Brass",        0xFFC88C48u }, // 8: 1963 British Big-Band Brass
        { "M400", "Brass",         "M400 2 Brass",      0xFFE6E4DCu }, // 9: Warm Dual Brass & Horn
        { "MkI",  "Organ",         "Rev Organ Loop",    0xFF9C5E32u }, // 10: 1963 MkI Reverb Organ (on Micro photo!)
        { "M400", "Organ",         "Pipe Organ",        0xFFE6E4DCu }, // 11: Majestic Church Pipe Organ
        { "M400", "Keys",          "'66 Celeste",       0xFFE6E4DCu }, // 12: Delicate Steel-Bar Celesta
        { "M400", "Percussion",    "Vibes w/ Vib",      0xFFE6E4DCu }, // 13: Motor-Tremolo Vibraphone
        { "CHMB", "Chamberlin",    "MM500 Flute",       0xFFB47840u }, // 14: 1950s Chamberlin Music Master Flute
        { "CHMB", "Chamberlin",    "M-Series Cello",    0xFFB47840u }  // 15: Dusty 1950s Chamberlin Solo Cello
    };
    return kTapes[juce::jlimit(0, 15, idx)];
}

// =========================================================================
// SHARED MATRIX II (16x16 ANALOG MATRIX MODULAR) PATCH BANKS & RINGMOD SOURCES
// =========================================================================
inline const char* getMatrixIIPatchName(int idx) noexcept
{
    static constexpr const char* kBanks[8] = {
        "01 CLASSIC LEAD/BASS",
        "02 FILTER MOD + JOY",
        "03 IN2 INVERT AUTOPAN",
        "04 4-QUAD RING MOD",
        "05 S&H BITCRUSH/STEP",
        "06 CROSS-FM + VCF FM",
        "07 LOOPING TRAP DRONE",
        "08 SELF-OSC FILTER"
    };
    return kBanks[juce::jlimit(0, 7, idx)];
}

inline const char* getMatrixIIRingSourceName(int idx) noexcept
{
    static constexpr const char* kSrc[6] = { "OSC2", "OSC3", "IN1", "IN2", "NOISE", "VCF" };
    return kSrc[juce::jlimit(0, 5, idx)];
}

// =========================================================================
// SHARED COSMOGRAPH (u-TONAL EXPRESSIVE SYNTH) SCALES, MOD TARGETS & DIFFUSE MODES
// =========================================================================
inline const char* getCosmographScaleName(int idx) noexcept
{
    static constexpr const char* kScales[8] = {
        "01 Chromatic", "02 Just Inton.", "03 Maqam Hijaz", "04 Hirajoshi",
        "05 Pelog Bali", "06 Slendro 5", "07 24-TET uTon", "08 19-TET Xeno"
    };
    return kScales[juce::jlimit(0, 7, idx)];
}

inline float getCosmographScaleSemitones(int scaleIdx, int plateIdx0to11) noexcept
{
    // Exact microtonal intervals (in semitones from C4) for the 12 stainless touch plates!
    static constexpr float kTable[8][12] = {
        { 0.0f, 1.0f, 2.0f, 3.0f, 4.0f, 5.0f, 6.0f, 7.0f, 8.0f, 9.0f, 10.0f, 11.0f },               // 0: Chromatic
        { 0.0f, 1.117f, 2.039f, 3.156f, 3.863f, 4.980f, 5.902f, 7.020f, 8.137f, 8.844f, 9.961f, 10.883f }, // 1: 5-Limit Just
        { 0.0f, 1.0f, 4.0f, 5.0f, 7.0f, 8.0f, 10.5f, 12.0f, 13.0f, 16.0f, 17.0f, 19.0f },            // 2: Maqam Hijaz (w/ quarter-flat B)
        { 0.0f, 2.0f, 3.0f, 7.0f, 8.0f, 12.0f, 14.0f, 15.0f, 19.0f, 20.0f, 24.0f, 26.0f },           // 3: Japanese Hirajoshi
        { 0.0f, 1.25f, 2.85f, 5.75f, 6.95f, 8.15f, 10.65f, 12.0f, 13.25f, 14.85f, 17.75f, 18.95f },  // 4: Balinese Pelog
        { 0.0f, 2.40f, 4.80f, 7.20f, 9.60f, 12.0f, 14.40f, 16.80f, 19.20f, 21.60f, 24.0f, 26.40f },  // 5: Indonesian Slendro (5-TET)
        { 0.0f, 0.5f, 1.0f, 1.5f, 2.0f, 2.5f, 3.0f, 3.5f, 4.0f, 4.5f, 5.0f, 5.5f },                  // 6: Quarter-Tones (24-TET)
        { 0.0f, 0.632f, 1.895f, 3.158f, 3.789f, 5.053f, 6.316f, 6.947f, 8.211f, 9.474f, 10.105f, 11.368f } // 7: 19-TET Xenoharmonic
    };
    return kTable[juce::jlimit(0, 7, scaleIdx)][juce::jlimit(0, 11, plateIdx0to11)];
}

inline const char* getCosmographModDestName(int idx) noexcept
{
    static constexpr const char* kDst[6] = { "AM", "FM", "SIZE", "TILT", "FOLD", "MIX" };
    return kDst[juce::jlimit(0, 5, idx)];
}

inline const char* getCosmographDiffuseName(int idx) noexcept
{
    static constexpr const char* kRev[6] = { "NORMAL", "BLISS", "DUCKED", "GATED", "DARK", "SPACE" };
    return kRev[juce::jlimit(0, 5, idx)];
}

// =========================================================================
// SHARED LEVIATHAN 8 (8-VOICE WAVEMORPH SYNTH) WAVELISTS, MUTANTS & FILTERS
// =========================================================================
inline const char* getLeviathan8WaveListName(int idx) noexcept
{
    static constexpr const char* kLists[8] = {
        "01 Classic", "02 SpectGlass", "03 VokzForm", "04 Klangor",
        "05 Scorpio", "06 Horizon", "07 Tronic", "08 Harmon"
    };
    return kLists[juce::jlimit(0, 7, idx)];
}

inline const char* getLeviathan8MutantName(int idx) noexcept
{
    static constexpr const char* kMut[8] = {
        "FM-Lin", "WavStack", "OSC Sync", "PW-Orig",
        "PW-Sqeez", "PW-Warp", "Harmonic", "PhazDiff"
    };
    return kMut[juce::jlimit(0, 7, idx)];
}

inline const char* getLeviathan8Filter1Name(int idx) noexcept
{
    static constexpr const char* kF1[8] = {
        "LP Ldr24", "LP Fat24", "LP Ldr12", "LP MS20",
        "HP MS20", "LP Gate", "LP 8Pole", "Vowel"
    };
    return kF1[juce::jlimit(0, 7, idx)];
}

inline void getLeviathan8Harmonics(int listIdx, float scan01, std::array<float, 16>& outH) noexcept
{
    const int w = juce::jlimit(0, 7, listIdx);
    const float t = juce::jlimit(0.0f, 1.0f, scan01);
    for (int i = 0; i < 16; ++i)
    {
        const float k = static_cast<float>(i + 1);
        float a = 0.0f;
        switch (w)
        {
            case 0: // 01 Classic: Sine -> Tri -> Saw -> Pulse -> Horizon -> SyncLav
            {
                const float sinA = (i == 0) ? 1.0f : 0.0f;
                const float sawA = 1.0f / k;
                const float plsA = std::abs(std::sin(3.14159265f * k * (0.50f - 0.34f * t))) / k * 1.35f;
                if (t < 0.33f)      a = sinA + (t / 0.33f) * (sawA - sinA);
                else if (t < 0.67f) a = sawA + ((t - 0.33f) / 0.34f) * (plsA - sawA);
                else                a = plsA * (0.82f + 0.38f * std::cos(k * (1.2f + t * 2.5f)));
                break;
            }
            case 1: // 02 SpectGlass: Crystalline FM/bell/organ glass wavemorph!
            {
                const float pk = 2.0f + t * 11.0f;
                const float glass = std::exp(-0.20f * (k - pk) * (k - pk));
                const bool chime = (i == 0 || i == 2 || i == 5 || i == 8 || i == 11 || i == 14);
                a = (i == 0 ? 0.92f : 0.0f) + (chime ? 0.55f / std::pow(k, 0.55f) : 0.08f / k) + 0.78f * glass;
                break;
            }
            case 2: // 03 VokzForm: Sweeping vocal formant wavetable (Ooh -> Aah -> Eeh -> Choir)!
            {
                const float f1 = 1.8f + 2.6f * t;
                const float f2 = 4.2f + 9.2f * t;
                a = (i == 0 ? 0.88f : 0.0f)
                  + 0.92f * std::exp(-0.46f * (k - f1) * (k - f1))
                  + 0.76f * std::exp(-0.22f * (k - f2) * (k - f2));
                break;
            }
            case 3: // 04 Klangor: Metallic steel/induct/gong partials!
            {
                const bool oddish = (i == 0 || i == 3 || i == 6 || i == 9 || i == 12 || i == 15);
                const float ring = 0.5f + 0.5f * std::sin(k * (1.7f + t * 4.8f));
                a = (i == 0 ? 0.84f : 0.0f) + (oddish ? 0.82f : 0.24f) * ring / std::pow(k, 0.42f);
                break;
            }
            case 4: // 05 Scorpio: Aggressive acid saw/cluster/squroo buzz!
            {
                const float resPk = 2.5f + t * 10.5f;
                const float bite = 0.85f * std::exp(-0.18f * (k - resPk) * (k - resPk));
                a = (1.0f / std::pow(k, 0.62f)) * (0.65f + 0.35f * ((i & 1) == 0 ? 1.0f : t)) + bite;
                break;
            }
            case 5: // 06 Horizon: Lush warm string/organ/alweg cinematic pad morph!
            {
                const float comb = 0.62f + 0.38f * std::cos(k * 0.85f - t * 4.4f);
                a = (i == 0 ? 0.96f : (0.85f / std::pow(k, 0.82f))) * comb;
                break;
            }
            case 6: // 07 Tronic: Digital sync/chebyshev cyber shimmer!
            {
                const float syncF = 1.5f + t * 8.5f;
                const float sEnv = std::abs(std::sin(3.14159265f * (k - syncF) * 0.32f)) / (1.0f + 0.28f * std::abs(k - syncF));
                a = (i == 0 ? 0.82f : 0.0f) + 0.92f * sEnv + (0.28f / k);
                break;
            }
            case 7: // 08 Harmon: Pure additive harmonic series scanner (Harmon 1..16)!
            default:
            {
                const float targetH = 1.0f + t * 14.0f;
                a = (i == 0 ? 0.72f : 0.0f) + 0.96f * std::exp(-0.35f * (k - targetH) * (k - targetH))
                  + 0.38f * std::exp(-0.45f * (k - targetH * 0.5f) * (k - targetH * 0.5f));
                break;
            }
        }
        outH[static_cast<size_t>(i)] = juce::jlimit(0.0f, 1.0f, a);
    }
}

// =========================================================================
// SHARED OPBOX II (16-VOICE MULTI-MACHINE FM SYNTH) MACHINES & FILTER NAMES
// =========================================================================
inline const char* getOpBoxIIMachineName(int idx) noexcept
{
    static constexpr const char* kMach[4] = { "FM TONE", "FM DRUM", "WAVETONE", "SWARMER" };
    return kMach[juce::jlimit(0, 3, idx)];
}

inline const char* getOpBoxIIFilterName(int idx) noexcept
{
    static constexpr const char* kFlt[6] = { "MULTI-MODE", "LOWPASS 4", "LEGACY LP/HP", "COMB-", "COMB+", "EQUALIZER" };
    return kFlt[juce::jlimit(0, 5, idx)];
}

// =========================================================================
// SHARED SLAP (3D PHYSICAL MODELING ELECTRIC & SLAP BASS) ARTICULATION NAMES
// =========================================================================
inline const char* getSlapArticulationName(int idx) noexcept
{
    static constexpr const char* kArt[5] = { "FINGERSTYLE", "AUTO SLAP", "THUMB SLAP", "INDEX POP", "PICK / MUTE" };
    return kArt[juce::jlimit(0, 4, idx)];
}

} // namespace larus
