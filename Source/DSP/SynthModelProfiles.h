#pragma once
#include "Parameters.h"
#include <juce_graphics/juce_graphics.h>
#include <array>
#include <map>

namespace larus
{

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
        // 23: Hyper Twin (UDO Super Gemini inspired — Satin Silver-White Aluminum Chassis, Vermilion-Orange Lower Layer, 20-Voice Binaural FPGA Super-Wave + Dual SSI2144!)
        {
            Model_HyperTwin, "Hyper Twin", "BINAURAL 20", "20-VOICE DUAL-LAYER BINAURAL FPGA SUPER-WAVE + SSI2144 HYBRID",
            10, 0.06f, 0.10f, 0.24f, 0.65f, 0.44f, 0.0f, 0.18f,
            0xFFDFE2E6u, 0xFFC4C8CEu, 0xFF24272Eu, 0xFFBFC4CCu, 0xFF7D828Bu,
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
        case Model_OracleV: // Prophet-5 warm analog poly brass/keys (authentic 5-voice dry Rev 3/4 — NO built-in chorus!)
            p = {
                {"synth_model", 1.0f}, {"poly_mode", 0.0f}, {"vintage_drift", 0.32f},
                {"osca_on", 1.0f}, {"osca_engine", 0.0f}, {"osca_wt_pos", 0.66f}, {"osca_unison", 1.0f}, {"osca_level", 0.74f},
                {"oscb_on", 1.0f}, {"oscb_engine", 0.0f}, {"oscb_wt_pos", 0.96f}, {"oscb_fine", 7.0f}, {"oscb_level", 0.58f},
                {"flt_on", 1.0f}, {"flt_mode", 1.0f}, {"flt_cutoff", 1650.0f}, {"flt_res", 0.22f}, {"flt_drive", 0.10f}, {"flt_fat", 0.32f}, {"flt_keytrack", 0.55f},
                {"env1_attack", 0.014f}, {"env1_decay", 0.75f}, {"env1_sustain", 0.78f}, {"env1_release", 0.55f},
                {"env2_attack", 0.018f}, {"env2_decay", 0.55f}, {"env2_sustain", 0.28f}, {"env2_release", 0.45f},
                {"mod1_src", 2.0f}, {"mod1_dst", 11.0f}, {"mod1_amt", 0.42f},
                {"mod2_src", 7.0f}, {"mod2_dst", 11.0f}, {"mod2_amt", 0.22f},
                {"fx_chorus_on", 0.0f}, {"fx_chorus_mix", 0.16f},
                {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.66f}, {"fx_reverb_mix", 0.20f}
            };
            break;

        case Model_Helios8: // Jupiter-8 lush 8-voice Japanese dual-VCO stereo poly (authentic 2 VCOs/voice + HPF, NO BBD chorus!)
            p = {
                {"synth_model", 2.0f}, {"poly_mode", 0.0f}, {"vintage_drift", 0.20f},
                {"osca_on", 1.0f}, {"osca_engine", 0.0f}, {"osca_wt_pos", 0.66f}, {"osca_unison", 1.0f}, {"osca_detune", 0.18f}, {"osca_width", 0.75f}, {"osca_level", 0.74f},
                {"oscb_on", 1.0f}, {"oscb_engine", 0.0f}, {"oscb_wt_pos", 0.66f}, {"oscb_oct", 1.0f}, {"oscb_fine", -7.0f}, {"oscb_level", 0.56f},
                {"flt_on", 1.0f}, {"flt_mode", 1.0f}, {"flt_cutoff", 2400.0f}, {"flt_res", 0.18f}, {"flt_keytrack", 0.50f},
                {"flt2_on", 1.0f}, {"flt2_mode", 2.0f}, {"flt2_cutoff", 140.0f}, {"flt2_res", 0.05f},
                {"env1_attack", 0.08f}, {"env1_decay", 1.10f}, {"env1_sustain", 0.82f}, {"env1_release", 0.95f},
                {"env2_attack", 0.12f}, {"env2_decay", 0.85f}, {"env2_sustain", 0.35f}, {"env2_release", 0.75f},
                {"mod1_src", 2.0f}, {"mod1_dst", 11.0f}, {"mod1_amt", 0.38f},
                {"mod2_src", 4.0f}, {"mod2_dst", 2.0f}, {"mod2_amt", 0.20f},
                {"fx_chorus_on", 0.0f}, {"fx_chorus_mix", 0.24f},
                {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.76f}, {"fx_reverb_mix", 0.24f}
            };
            break;

        case Model_Solstice80: // Yamaha CS-80 Blade Runner expressive dual-channel (Ch I + Ch II) IG00156 dual-12dB brass/pad
            p = {
                {"synth_model", 3.0f}, {"poly_mode", 0.0f}, {"vintage_drift", 0.36f}, {"mpe_enabled", 1.0f},
                {"osca_on", 1.0f}, {"osca_engine", 0.0f}, {"osca_wt_pos", 0.68f}, {"osca_unison", 1.0f}, {"osca_detune", 0.24f}, {"osca_width", 0.85f}, {"osca_level", 0.74f},
                {"oscb_on", 1.0f}, {"oscb_engine", 0.0f}, {"oscb_wt_pos", 0.92f}, {"oscb_warp_mode", 4.0f}, {"oscb_warp_amt", 0.32f}, {"oscb_fine", 10.0f}, {"oscb_level", 0.62f},
                {"flt_on", 1.0f}, {"flt_mode", 0.0f}, {"flt_cutoff", 920.0f}, {"flt_res", 0.26f}, {"flt_fat", 0.30f}, {"flt_keytrack", 0.45f},
                {"flt2_on", 1.0f}, {"flt2_mode", 2.0f}, {"flt2_cutoff", 180.0f}, {"flt2_res", 0.18f},
                {"env1_attack", 0.28f}, {"env1_decay", 1.40f}, {"env1_sustain", 0.85f}, {"env1_release", 1.85f},
                {"env2_attack", 0.45f}, {"env2_decay", 1.60f}, {"env2_sustain", 0.40f}, {"env2_release", 1.50f},
                {"mod1_src", 2.0f}, {"mod1_dst", 11.0f}, {"mod1_amt", 0.54f},
                {"mod2_src", 13.0f}, {"mod2_dst", 11.0f}, {"mod2_amt", 0.42f},
                {"mod3_src", 7.0f}, {"mod3_dst", 11.0f}, {"mod3_amt", 0.26f},
                {"fx_chorus_on", 1.0f}, {"fx_chorus_mix", 0.28f},
                {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.92f}, {"fx_reverb_damp", 0.28f}, {"fx_reverb_mix", 0.42f}
            };
            break;

        case Model_Aurelia106: // Roland Juno-60 / 106 warm DCO + Sub + BBD Stereo Chorus II
            p = {
                {"synth_model", 4.0f}, {"poly_mode", 0.0f}, {"vintage_drift", 0.10f},
                {"osca_on", 1.0f}, {"osca_engine", 0.0f}, {"osca_wt_pos", 0.82f}, {"osca_warp_mode", 4.0f}, {"osca_warp_amt", 0.35f}, {"osca_unison", 1.0f}, {"osca_level", 0.70f},
                {"sub_on", 1.0f}, {"sub_shape", 3.0f}, {"sub_oct", -1.0f}, {"sub_level", 0.36f},
                {"flt_on", 1.0f}, {"flt_mode", 1.0f}, {"flt_cutoff", 1450.0f}, {"flt_res", 0.20f}, {"flt_keytrack", 0.50f},
                {"flt2_on", 1.0f}, {"flt2_mode", 2.0f}, {"flt2_cutoff", 95.0f}, {"flt2_res", 0.04f},
                {"env1_attack", 0.045f}, {"env1_decay", 0.95f}, {"env1_sustain", 0.78f}, {"env1_release", 0.85f},
                {"env2_attack", 0.03f}, {"env2_decay", 0.65f}, {"env2_sustain", 0.25f}, {"env2_release", 0.60f},
                {"lfo1_shape", 0.0f}, {"lfo1_rate", 0.65f},
                {"mod1_src", 2.0f}, {"mod1_dst", 11.0f}, {"mod1_amt", 0.36f},
                {"mod2_src", 4.0f}, {"mod2_dst", 2.0f}, {"mod2_amt", 0.32f},
                {"fx_chorus_on", 1.0f}, {"fx_chorus_rate", 0.52f}, {"fx_chorus_depth", 0.62f}, {"fx_chorus_mix", 0.55f},
                {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.70f}, {"fx_reverb_mix", 0.22f}
            };
            break;

        case Model_TitanXa: // Oberheim OB-Xa wide stadium brass poly (authentic 2 VCOs/voice + per-voice stereo pan, NO chorus!)
            p = {
                {"synth_model", 5.0f}, {"poly_mode", 0.0f}, {"vintage_drift", 0.26f},
                {"osca_on", 1.0f}, {"osca_engine", 0.0f}, {"osca_wt_pos", 0.66f}, {"osca_unison", 1.0f}, {"osca_detune", 0.22f}, {"osca_width", 0.85f}, {"osca_level", 0.76f},
                {"oscb_on", 1.0f}, {"oscb_engine", 0.0f}, {"oscb_wt_pos", 0.66f}, {"oscb_fine", 9.0f}, {"oscb_level", 0.70f},
                {"flt_on", 1.0f}, {"flt_mode", 0.0f}, {"flt_cutoff", 1850.0f}, {"flt_res", 0.22f}, {"flt_fat", 0.38f}, {"flt_keytrack", 0.45f},
                {"env1_attack", 0.012f}, {"env1_decay", 0.55f}, {"env1_sustain", 0.85f}, {"env1_release", 0.48f},
                {"env2_attack", 0.025f}, {"env2_decay", 0.45f}, {"env2_sustain", 0.42f}, {"env2_release", 0.40f},
                {"mod1_src", 2.0f}, {"mod1_dst", 11.0f}, {"mod1_amt", 0.45f},
                {"mod2_src", 7.0f}, {"mod2_dst", 11.0f}, {"mod2_amt", 0.24f},
                {"fx_chorus_on", 0.0f}, {"fx_chorus_mix", 0.20f},
                {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.72f}, {"fx_reverb_mix", 0.22f}
            };
            break;

        case Model_MonolithD: // Minimoog Model D fat 3-oscillator 24dB Ladder mono bass/lead
            p = {
                {"synth_model", 6.0f}, {"poly_mode", 1.0f}, {"glide_time", 0.08f}, {"vintage_drift", 0.20f},
                {"osca_on", 1.0f}, {"osca_engine", 0.0f}, {"osca_wt_pos", 0.66f}, {"osca_oct", -1.0f}, {"osca_rand_phase", 0.0f}, {"osca_level", 0.76f},
                {"oscb_on", 1.0f}, {"oscb_engine", 0.0f}, {"oscb_wt_pos", 0.66f}, {"oscb_oct", -1.0f}, {"oscb_fine", 8.0f}, {"oscb_level", 0.68f},
                {"sub_on", 1.0f}, {"sub_shape", 2.0f}, {"sub_oct", -2.0f}, {"sub_level", 0.44f},
                {"flt_on", 1.0f}, {"flt_mode", 1.0f}, {"flt_cutoff", 420.0f}, {"flt_res", 0.26f}, {"flt_drive", 0.22f}, {"flt_fat", 0.48f}, {"flt_keytrack", 0.40f},
                {"env1_attack", 0.003f}, {"env1_decay", 0.45f}, {"env1_sustain", 0.75f}, {"env1_release", 0.16f},
                {"env2_attack", 0.003f}, {"env2_decay", 0.28f}, {"env2_sustain", 0.12f}, {"env2_release", 0.14f},
                {"mod1_src", 2.0f}, {"mod1_dst", 11.0f}, {"mod1_amt", 0.56f},
                {"mod2_src", 7.0f}, {"mod2_dst", 11.0f}, {"mod2_amt", 0.22f}
            };
            break;

        case Model_Patchwerk2600: // ARP 2600 semi-modular 3-VCO studio console
            p = {
                {"synth_model", 7.0f}, {"poly_mode", 1.0f}, {"glide_time", 0.06f}, {"vintage_drift", 0.18f},
                {"osca_on", 1.0f}, {"osca_engine", 0.0f}, {"osca_wt_pos", 0.66f}, {"osca_warp_mode", 5.0f}, {"osca_warp_amt", 0.14f}, {"osca_level", 0.74f},
                {"oscb_on", 1.0f}, {"oscb_engine", 0.0f}, {"oscb_wt_pos", 1.0f}, {"oscb_oct", -1.0f}, {"oscb_fine", -5.0f}, {"oscb_level", 0.56f},
                {"sub_on", 1.0f}, {"sub_shape", 1.0f}, {"sub_oct", -1.0f}, {"sub_level", 0.34f},
                {"flt_on", 1.0f}, {"flt_mode", 1.0f}, {"flt_cutoff", 980.0f}, {"flt_res", 0.34f}, {"flt_drive", 0.16f}, {"flt_fat", 0.28f},
                {"env1_attack", 0.004f}, {"env1_decay", 0.55f}, {"env1_sustain", 0.68f}, {"env1_release", 0.24f},
                {"env2_attack", 0.003f}, {"env2_decay", 0.34f}, {"env2_sustain", 0.16f}, {"env2_release", 0.20f},
                {"lfo1_shape", 5.0f}, {"lfo1_rate", 4.5f},
                {"mod1_src", 2.0f}, {"mod1_dst", 11.0f}, {"mod1_amt", 0.50f},
                {"mod2_src", 4.0f}, {"mod2_dst", 2.0f}, {"mod2_amt", 0.14f},
                {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.58f}, {"fx_reverb_damp", 0.50f}, {"fx_reverb_mix", 0.24f}
            };
            break;

        case Model_Viper20: // Korg MS-20 screaming dual 12dB Korg-35 HPF+LPF semi-modular mono (pure Korg-35 diode scream, no digital dist!)
            p = {
                {"synth_model", 8.0f}, {"poly_mode", 1.0f}, {"glide_time", 0.05f}, {"vintage_drift", 0.22f},
                {"osca_on", 1.0f}, {"osca_engine", 0.0f}, {"osca_wt_pos", 0.66f}, {"osca_oct", -1.0f}, {"osca_level", 0.78f},
                {"oscb_on", 1.0f}, {"oscb_engine", 0.0f}, {"oscb_wt_pos", 1.0f}, {"oscb_oct", 0.0f}, {"oscb_semi", 0.0f}, {"oscb_fine", 10.0f}, {"oscb_level", 0.60f},
                {"flt_on", 1.0f}, {"flt_mode", 0.0f}, {"flt_cutoff", 1150.0f}, {"flt_res", 0.56f}, {"flt_drive", 0.44f}, {"flt_fat", 0.24f},
                {"flt2_on", 1.0f}, {"flt2_mode", 2.0f}, {"flt2_cutoff", 78.0f}, {"flt2_res", 0.52f}, {"flt2_drive", 0.26f},
                {"env1_attack", 0.003f}, {"env1_decay", 0.42f}, {"env1_sustain", 0.72f}, {"env1_release", 0.18f},
                {"env2_attack", 0.002f}, {"env2_decay", 0.24f}, {"env2_sustain", 0.14f}, {"env2_release", 0.16f},
                {"mod1_src", 2.0f}, {"mod1_dst", 11.0f}, {"mod1_amt", 0.52f},
                {"fx_dist_on", 0.0f}, {"fx_dist_type", 2.0f}, {"fx_dist_drive", 0.24f}, {"fx_dist_mix", 0.0f}
            };
            break;

        case Model_Acidline303: // Roland TB-303 squelchy 18dB diode-ladder acid bassline
            p = {
                {"synth_model", 9.0f}, {"poly_mode", 2.0f}, {"glide_time", 0.14f}, {"vintage_drift", 0.08f},
                {"osca_on", 1.0f}, {"osca_engine", 0.0f}, {"osca_wt_pos", 0.66f}, {"osca_oct", -1.0f}, {"osca_rand_phase", 0.0f}, {"osca_level", 0.90f},
                {"flt_on", 1.0f}, {"flt_mode", 1.0f}, {"flt_cutoff", 420.0f}, {"flt_res", 0.68f}, {"flt_drive", 0.42f}, {"flt_fat", 0.36f}, {"flt_keytrack", 0.30f},
                {"env1_attack", 0.002f}, {"env1_decay", 0.32f}, {"env1_sustain", 0.34f}, {"env1_release", 0.10f},
                {"env2_attack", 0.002f}, {"env2_decay", 0.24f}, {"env2_sustain", 0.04f}, {"env2_release", 0.09f},
                {"mod1_src", 2.0f}, {"mod1_dst", 11.0f}, {"mod1_amt", 0.72f},
                {"mod2_src", 7.0f}, {"mod2_dst", 11.0f}, {"mod2_amt", 0.34f},
                {"fx_dist_on", 1.0f}, {"fx_dist_type", 2.0f}, {"fx_dist_drive", 0.42f}, {"fx_dist_mix", 0.30f}
            };
            break;

        case Model_Pulse101: // Roland SH-101 snappy sub-heavy mono bass & rave lead
            p = {
                {"synth_model", 10.0f}, {"poly_mode", 1.0f}, {"glide_time", 0.05f}, {"vintage_drift", 0.08f},
                {"osca_on", 1.0f}, {"osca_engine", 0.0f}, {"osca_wt_pos", 0.78f}, {"osca_warp_mode", 4.0f}, {"osca_warp_amt", 0.25f}, {"osca_oct", -1.0f}, {"osca_rand_phase", 0.0f}, {"osca_level", 0.88f},
                {"sub_on", 1.0f}, {"sub_shape", 3.0f}, {"sub_oct", -1.0f}, {"sub_level", 0.62f}, {"sub_direct", 0.0f},
                {"flt_on", 1.0f}, {"flt_mode", 1.0f}, {"flt_cutoff", 720.0f}, {"flt_res", 0.32f}, {"flt_drive", 0.18f}, {"flt_fat", 0.38f}, {"flt_keytrack", 0.50f},
                {"env1_attack", 0.002f}, {"env1_decay", 0.34f}, {"env1_sustain", 0.54f}, {"env1_release", 0.14f},
                {"env2_attack", 0.002f}, {"env2_decay", 0.24f}, {"env2_sustain", 0.10f}, {"env2_release", 0.12f},
                {"mod1_src", 2.0f}, {"mod1_dst", 11.0f}, {"mod1_amt", 0.58f},
                {"mod2_src", 7.0f}, {"mod2_dst", 11.0f}, {"mod2_amt", 0.24f}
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

        case Model_NomadII: // ARP Odyssey Mk3 duophonic sync/ring-mod lead & S&H synth
            p = {
                {"synth_model", 12.0f}, {"poly_mode", 0.0f}, {"glide_time", 0.06f}, {"vintage_drift", 0.18f},
                {"osca_on", 1.0f}, {"osca_engine", 0.0f}, {"osca_wt_pos", 0.66f}, {"osca_warp_mode", 1.0f}, {"osca_warp_amt", 0.18f}, {"osca_level", 0.78f},
                {"oscb_on", 1.0f}, {"oscb_engine", 0.0f}, {"oscb_wt_pos", 0.96f}, {"oscb_semi", 0.0f}, {"oscb_fine", 9.0f}, {"oscb_level", 0.64f},
                {"flt_on", 1.0f}, {"flt_mode", 1.0f}, {"flt_cutoff", 1280.0f}, {"flt_res", 0.36f}, {"flt_drive", 0.22f}, {"flt_fat", 0.28f}, {"flt_keytrack", 0.55f},
                {"flt2_on", 1.0f}, {"flt2_mode", 2.0f}, {"flt2_cutoff", 85.0f}, {"flt2_res", 0.06f},
                {"env1_attack", 0.004f}, {"env1_decay", 0.42f}, {"env1_sustain", 0.76f}, {"env1_release", 0.24f},
                {"env2_attack", 0.003f}, {"env2_decay", 0.30f}, {"env2_sustain", 0.18f}, {"env2_release", 0.20f},
                {"lfo1_shape", 5.0f}, {"lfo1_rate", 6.2f},
                {"mod1_src", 2.0f}, {"mod1_dst", 11.0f}, {"mod1_amt", 0.54f},
                {"mod2_src", 4.0f}, {"mod2_dst", 11.0f}, {"mod2_amt", 0.08f},
                {"fx_chorus_on", 0.0f},
                {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.62f}, {"fx_reverb_damp", 0.42f}, {"fx_reverb_mix", 0.22f}
            };
            break;

        case Model_Vektor7: // Yamaha DX7 6-Operator FM (Signature Crystalline E.Piano 1!)
            p = {
                {"synth_model", 13.0f}, {"poly_mode", 0.0f}, {"vintage_drift", 0.02f},
                {"osca_on", 1.0f}, {"osca_engine", 2.0f}, {"osca_wt", 1.0f}, // Alg 2 (DX7 #5: 3x2 parallel EP1!)
                {"osca_wt_pos", 0.18f},   // Mod Ratio = 1:1 warm Rhodes body
                {"osca_warp_amt", 0.46f}, // FM Index / Brilliance
                {"osca_detune", 0.22f},   // Lush DX7 carrier detune shimmer
                {"osca_blend", 0.58f},    // Tine / Bell harmonic balance
                {"osca_level", 0.85f},
                {"oscb_on", 1.0f}, {"oscb_engine", 2.0f},
                {"oscb_wt_pos", 0.96f},   // Tine Ratio = 14:1 (iconic DX7 E.Piano 1 tine!)
                {"oscb_warp_amt", 0.0f},  // Pure harmonic (0 = EP1, >0 = metallic bell shift)
                {"oscb_level", 0.60f},
                {"flt_on", 1.0f}, {"flt_mode", 0.0f}, {"flt_cutoff", 13500.0f}, {"flt_res", 0.04f}, {"flt_drive", 0.22f}, // Op6 Feedback
                {"env1_attack", 0.002f}, {"env1_decay", 2.40f}, {"env1_sustain", 0.12f}, {"env1_release", 0.62f},
                {"env2_attack", 0.001f}, {"env2_decay", 0.34f}, {"env2_sustain", 0.04f}, {"env2_release", 0.24f},
                {"lfo1_shape", 0.0f}, {"lfo1_rate", 4.6f},
                {"mod1_src", 4.0f}, {"mod1_dst", 3.0f}, {"mod1_amt", 0.06f},
                {"mod2_src", 7.0f}, {"mod2_dst", 11.0f}, {"mod2_amt", 0.65f}, // Velocity -> FM Index!
                {"fx_chorus_on", 1.0f}, {"fx_chorus_rate", 0.55f}, {"fx_chorus_depth", 0.48f}, {"fx_chorus_mix", 0.34f},
                {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.72f}, {"fx_reverb_damp", 0.34f}, {"fx_reverb_mix", 0.26f}
            };
            break;

        case Model_ClavierII: // Synclavier II 24-Harmonic Additive + FM 4-Partial Timbre (Ultra-Clean Glass Harp!)
            p = {
                {"synth_model", 14.0f}, {"poly_mode", 0.0f}, {"vintage_drift", 0.01f},
                {"osca_on", 1.0f}, {"osca_engine", 4.0f}, {"osca_wt", 1.0f}, // Bank 1 = Glass Harp 24-Harmonic Additive!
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
                {"flt_on", 1.0f}, {"flt_mode", 0.0f}, {"flt_cutoff", 9800.0f}, {"flt_res", 0.04f}, {"flt_drive", 0.22f}, // Silky Air Sheen!
                {"env1_attack", 0.008f}, {"env1_decay", 2.20f}, {"env1_sustain", 0.36f}, {"env1_release", 1.25f}, // Volume Envelope (VE)
                {"env2_attack", 0.004f}, {"env2_decay", 0.68f}, {"env2_sustain", 0.14f}, {"env2_release", 0.55f}, // Harmonic Envelope (HE)
                {"lfo1_shape", 0.0f}, {"lfo1_rate", 4.5f},
                {"mod1_src", 4.0f}, {"mod1_dst", 3.0f}, {"mod1_amt", 0.04f},  // Gentle Vibrato
                {"mod2_src", 7.0f}, {"mod2_dst", 11.0f}, {"mod2_amt", 0.52f}, // Velocity -> Harmonic/FM Expression
                {"fx_chorus_on", 1.0f}, {"fx_chorus_rate", 0.42f}, {"fx_chorus_depth", 0.40f}, {"fx_chorus_mix", 0.26f},
                {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.84f}, {"fx_reverb_damp", 0.34f}, {"fx_reverb_mix", 0.34f},
                {"fx_shimmer_on", 0.0f}, {"fx_shimmer_amt", 0.42f}, {"fx_shimmer_tone", 0.65f}, {"fx_shimmer_mix", 0.16f}
            };
            break;

        case Model_Hexa6: // Korg Polysix (1981) — Lush 6-Voice SSM2044 + MN3004 3-Phase BBD Ensemble Strings/Pad!
            p = {
                {"synth_model", 15.0f}, {"poly_mode", 0.0f}, {"vintage_drift", 0.26f},
                {"osca_on", 1.0f}, {"osca_engine", 0.0f}, {"osca_oct", 0.0f},
                {"osca_wt_pos", 0.24f},   // 0.0..0.45 = Rich Sawtooth, 0.45..0.80 = Variable Pulse, 0.80..1.0 = PWM!
                {"osca_warp_amt", 0.38f}, // Dedicated Polysix PWM Depth
                {"osca_level", 0.82f},
                {"sub_on", 1.0f}, {"sub_shape", 3.0f}, {"sub_oct", -1.0f}, {"sub_level", 0.34f}, // Phase-locked Square Sub -1 Oct!
                {"oscb_wt", 3.0f},        // Dedicated Polysix BBD FX Mode: 0=OFF, 1=CHORUS, 2=PHASER, 3=ENSEMBLE!
                {"oscb_wt_pos", 0.52f},   // BBD FX Speed / Intensity
                {"oscb_blend", 0.72f},    // BBD FX Wet Depth / Stereo Spread
                {"flt_on", 1.0f}, {"flt_mode", 1.0f}, {"flt_cutoff", 1650.0f}, {"flt_res", 0.28f},
                {"flt_drive", 0.22f}, {"flt_keytrack", 0.55f},
                {"env1_attack", 0.18f}, {"env1_decay", 1.25f}, {"env1_sustain", 0.82f}, {"env1_release", 1.15f}, // SSM2056 ADSR
                {"env2_attack", 0.22f}, {"env2_decay", 1.10f}, {"env2_sustain", 0.45f}, {"env2_release", 0.95f},
                {"lfo1_shape", 0.0f}, {"lfo1_rate", 4.6f},  // MG (Modulation Generator)
                {"lfo2_shape", 0.0f}, {"lfo2_rate", 0.75f}, // Dedicated PWM Speed!
                {"mod1_src", 2.0f}, {"mod1_dst", 11.0f}, {"mod1_amt", 0.42f}, // EG -> SSM2044 Cutoff Intensity
                {"mod2_src", 4.0f}, {"mod2_dst", 3.0f},  {"mod2_amt", 0.05f}, // MG -> Pitch/Filter Depth
                {"fx_chorus_on", 0.0f}, // Native MN3004 3-Phase BBD Ensemble handles stereo magic!
                {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.76f}, {"fx_reverb_damp", 0.36f}, {"fx_reverb_mix", 0.26f}
            };
            break;

        case Model_PageIIx: // Fairlight CMI Series IIx (1983) — Iconic ARR1 Breath-Choir ("Aah") + SSM2045 Tracking Filter!
            p = {
                {"synth_model", 16.0f}, {"poly_mode", 0.0f}, {"vintage_drift", 0.04f},
                {"osca_on", 1.0f}, {"osca_engine", 4.0f}, {"osca_wt", 0.0f}, // 0 = ARR1 VOX (Iconic Fairlight Breath-Choir!)
                {"osca_wt_pos", 0.45f},   // Page D Time-Spectral Morph / Loop Position
                {"osca_warp_amt", 0.74f}, // Variable Sample Clock (~24.5 kHz authentic CMI IIx warmth!)
                {"osca_detune", 0.28f},   // Subtle 8-voice stereo richness
                {"osca_level", 0.84f},
                {"oscb_on", 1.0f}, {"oscb_engine", 4.0f},
                {"oscb_wt_pos", 0.48f},   // Breath / Bow / Chiff Attack Layer!
                {"flt_on", 1.0f}, {"flt_mode", 1.0f}, {"flt_cutoff", 6400.0f}, {"flt_res", 0.16f},
                {"flt_drive", 0.30f},     // Musical companded 8-bit Fairlight DAC character!
                {"flt_keytrack", 0.65f},  // SSM2045 pitch-tracking analog anti-alias filter!
                {"env1_attack", 0.065f}, {"env1_decay", 1.40f}, {"env1_sustain", 0.84f}, {"env1_release", 0.95f},
                {"env2_attack", 0.035f}, {"env2_decay", 1.10f}, {"env2_sustain", 0.38f}, {"env2_release", 0.75f},
                {"lfo1_shape", 0.0f}, {"lfo1_rate", 4.8f},
                {"mod1_src", 4.0f}, {"mod1_dst", 3.0f}, {"mod1_amt", 0.03f},
                {"fx_chorus_on", 1.0f}, {"fx_chorus_rate", 0.38f}, {"fx_chorus_depth", 0.36f}, {"fx_chorus_mix", 0.24f},
                {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.84f}, {"fx_reverb_damp", 0.36f}, {"fx_reverb_mix", 0.34f}
            };
            break;

        case Model_Linear50: // Roland D-50 (1987) — Iconic I-11 "Fantasia" (Structure 3: PCM Bell Attack + Warm TVF Pad + Chorus & Hall!)
            p = {
                {"synth_model", 17.0f}, {"poly_mode", 0.0f}, {"vintage_drift", 0.04f},
                {"osca_on", 1.0f}, {"osca_engine", 4.0f}, {"osca_wt", 2.0f}, // Structure 3: P (PCM Attack) + S (Warm Synth TVF)!
                {"osca_wt_pos", 0.62f},   // PCM Attack Decay / Presence
                {"osca_warp_amt", 0.25f}, // Ring Modulator Depth (active in Structures 2, 4, 5, 7)
                {"osca_blend", 0.48f},    // XY Joystick X: Partial 1 (PCM) <-> Partial 2 (Synth) Balance!
                {"osca_detune", 0.34f},   // Lush 1987 Dual-Tone Stereo Detune Spread
                {"osca_level", 0.86f},
                {"oscb_on", 1.0f}, {"oscb_engine", 0.0f}, {"oscb_wt", 0.0f}, // PCM Wave 0: FANTASIA BELL!
                {"oscb_wt_pos", 0.24f},   // Synth WG Shape (0=Rich Saw -> 1=PWM Square)
                {"oscb_warp_amt", 0.36f}, // Synth WG PWM Depth
                {"oscb_semi", 0.0f},      // Lower/Partial 2 Semitone Offset
                {"oscb_level", 0.72f},
                {"flt_on", 1.0f}, {"flt_mode", 1.0f}, {"flt_cutoff", 2650.0f}, {"flt_res", 0.22f}, // XY Joystick Y: Digital 24dB TVF!
                {"flt_drive", 0.18f},     // 1987 32 kHz Digital DAC Warmth
                {"flt_keytrack", 0.50f},
                {"env1_attack", 0.008f}, {"env1_decay", 1.85f}, {"env1_sustain", 0.82f}, {"env1_release", 1.45f}, // TVA
                {"env2_attack", 0.32f},  {"env2_decay", 1.40f}, {"env2_sustain", 0.42f}, {"env2_release", 1.10f}, // TVF
                {"lfo1_shape", 0.0f}, {"lfo1_rate", 4.2f},
                {"mod1_src", 2.0f}, {"mod1_dst", 11.0f}, {"mod1_amt", 0.34f}, // TVF Envelope Depth!
                {"mod2_src", 4.0f}, {"mod2_dst", 3.0f},  {"mod2_amt", 0.03f},
                {"fx_chorus_on", 1.0f}, {"fx_chorus_rate", 0.52f}, {"fx_chorus_depth", 0.54f}, {"fx_chorus_mix", 0.42f},
                {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.86f}, {"fx_reverb_damp", 0.30f}, {"fx_reverb_mix", 0.38f},
                {"fx_delay_on", 0.0f},  {"fx_delay_time_l", 0.25f}, {"fx_delay_time_r", 0.375f}, {"fx_delay_fb", 0.34f}, {"fx_delay_mix", 0.22f}
            };
            break;

        case Model_MeridianM1: // Korg M1 (1988) — Iconic I00 "Universe" (Double-Mode Voice Choir + Lore Shimmer + 12dB VDF + Hall!)
            p = {
                {"synth_model", 18.0f}, {"poly_mode", 0.0f}, {"vintage_drift", 0.02f},
                {"osca_on", 1.0f}, {"osca_engine", 4.0f}, {"osca_wt", 2.0f}, // OSC 1: 2 = UNIVERSE CHOIR!
                {"osca_wt_pos", 0.64f},   // PCM Attack / Chiff Presence
                {"osca_warp_amt", 0.14f}, // Pitch Attack Snap EG
                {"osca_blend", 0.46f},    // OSC 1 <-> OSC 2 Double Mix (0=Single, 0.5=50/50 Double!)
                {"osca_detune", 0.32f},   // Lush 1988 Double-Mode Stereo Detune
                {"osca_level", 0.88f},
                {"oscb_on", 1.0f}, {"oscb_engine", 4.0f}, {"oscb_wt", 3.0f}, // OSC 2: 3 = LORE / BELL SHIMMER!
                {"oscb_warp_amt", 0.28f}, // OSC 2 Start Delay (0..250 ms — classic M1 Universe staggered choir bloom!)
                {"oscb_semi", 12.0f},     // OSC 2 Octave Interval (+12 st shimmer!)
                {"oscb_level", 0.78f},
                {"flt_on", 1.0f}, {"flt_mode", 0.0f}, {"flt_cutoff", 3800.0f}, {"flt_res", 0.06f}, // Authentic 12dB Digital VDF!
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

// Shared 1982 PPG Wave 2.2 8-Bit 64-Wave Wavetable Harmonic Profiles (used by BOTH DSP & Cobalt 2.2 LCD Waveform Scope!)
inline void getCobalt22WaveHarmonics(int wtIdx, float pos01, std::array<float, 16>& outH) noexcept
{
    const int wt = juce::jlimit(0, 7, wtIdx);
    const float t = juce::jlimit(0.0f, 1.0f, pos01);
    for (int i = 0; i < 16; ++i)
    {
        const float k = static_cast<float>(i + 1);
        float a = 0.0f;
        switch (wt)
        {
            case 0: // WT 00: PPG RESONANT SWEEP (Sine -> sweeping resonant digital peak across harmonics 2..14!)
            {
                const float pk = 1.5f + t * 11.5f;
                const float res = std::exp(-0.22f * (k - pk) * (k - pk));
                a = (i == 0 ? 0.92f : (0.18f * t / std::pow(k, 0.7f))) + 0.85f * res;
                break;
            }
            case 1: // WT 01: GLASS CHOIR (Iconic ethereal metallic PPG vocal choir morphing Aah -> Icy Shimmer!)
            {
                const float f1 = 2.4f + 1.2f * t;
                const float f2 = 6.0f + 4.8f * t;
                const float g1 = 0.82f * std::exp(-0.42f * (k - f1) * (k - f1));
                const float g2 = 0.68f * std::exp(-0.18f * (k - f2) * (k - f2));
                const float bell = (i == 6 || i == 9 || i == 13) ? (0.34f * t) : 0.0f;
                a = (i == 0 ? 0.96f : 0.0f) + g1 + g2 + bell;
                break;
            }
            case 2: // WT 02: METALLIC BELL (Glassy German 8-bit FM-like steel chime & tubular harmonics!)
            {
                const bool chime = (i == 0 || i == 2 || i == 5 || i == 8 || i == 11 || i == 14);
                const float shimmer = 0.25f + 0.75f * t;
                a = (i == 0 ? 0.90f : (chime ? (0.85f * shimmer / std::pow(k, 0.45f)) : (0.08f * t / k)));
                break;
            }
            case 3: // WT 03: ANALOG BRASS (Bold hybrid PPG saw-brass harmonic sweep!)
            {
                const float cutoffH = 2.0f + t * 13.0f;
                const float roll = 1.0f / (1.0f + std::pow(k / cutoffH, 2.6f));
                a = (1.0f / std::pow(k, 0.68f)) * roll * (i == 1 ? 1.15f : 1.0f);
                break;
            }
            case 4: // WT 04: PPG STRINGS (Icy-warm 80s synth-pop shimmering digital string ensemble!)
            {
                const float comb = 0.68f + 0.32f * std::cos(k * 0.95f + t * 4.2f);
                a = (1.0f / std::pow(k, 0.76f)) * comb * (0.38f + 0.62f * t);
                if (i == 0) a = 0.96f;
                break;
            }
            case 5: // WT 05: DIGITAL ORGAN (Hollow reed/drawbar digital pipe organ!)
            {
                const bool draw = (i == 0 || i == 1 || i == 2 || i == 3 || i == 5 || i == 7 || i == 11 || i == 15);
                a = draw ? (0.90f / std::pow(k, 0.55f) * (i < 3 ? 1.0f : (0.20f + 0.80f * t))) : (0.04f * t);
                break;
            }
            case 6: // WT 06: SLAP / CLAV (Funky metallic PPG clavinet & crisp bass pop!)
            {
                const bool odd = ((i & 1) == 0);
                const float bite = std::exp(-0.14f * (k - (4.0f + 6.0f * t)) * (k - (4.0f + 6.0f * t)));
                a = (odd ? 0.76f : 0.42f) / std::pow(k, 0.62f) + 0.55f * bite * t;
                break;
            }
            case 7: // WT 07: FORMANT VOX (Sweeping Ooh -> Aah -> Eeh vocal wavetable!)
            default:
            {
                const float f1 = 2.0f + 2.8f * t;
                const float f2 = 4.5f + 8.5f * t;
                a = (i == 0 ? 0.88f : 0.0f)
                  + 0.90f * std::exp(-0.50f * (k - f1) * (k - f1))
                  + 0.75f * std::exp(-0.22f * (k - f2) * (k - f2));
                break;
            }
        }
        outH[static_cast<size_t>(i)] = juce::jlimit(0.0f, 1.0f, a);
    }
}

} // namespace larus
