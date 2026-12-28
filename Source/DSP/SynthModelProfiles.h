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
            Model_Helios8, "Helios 8", "POLY-8 COMPUPHONIC", "8-VOICE DUAL-VCO CROSS-MOD POLY",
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
        case Model_OracleV: // Prophet-5 warm analog poly brass/keys
            p = {
                {"synth_model", 1.0f}, {"poly_mode", 0.0f}, {"vintage_drift", 0.32f},
                {"osca_on", 1.0f}, {"osca_engine", 0.0f}, {"osca_wt_pos", 0.66f}, {"osca_unison", 1.0f}, {"osca_level", 0.72f},
                {"oscb_on", 1.0f}, {"oscb_engine", 0.0f}, {"oscb_wt_pos", 0.96f}, {"oscb_fine", 7.0f}, {"oscb_level", 0.56f},
                {"flt_on", 1.0f}, {"flt_mode", 1.0f}, {"flt_cutoff", 1650.0f}, {"flt_res", 0.22f}, {"flt_drive", 0.10f}, {"flt_fat", 0.32f}, {"flt_keytrack", 0.55f},
                {"env1_attack", 0.014f}, {"env1_decay", 0.75f}, {"env1_sustain", 0.78f}, {"env1_release", 0.55f},
                {"env2_attack", 0.018f}, {"env2_decay", 0.55f}, {"env2_sustain", 0.28f}, {"env2_release", 0.45f},
                {"mod1_src", 2.0f}, {"mod1_dst", 11.0f}, {"mod1_amt", 0.42f},
                {"mod2_src", 7.0f}, {"mod2_dst", 11.0f}, {"mod2_amt", 0.22f},
                {"fx_chorus_on", 1.0f}, {"fx_chorus_mix", 0.16f},
                {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.68f}, {"fx_reverb_mix", 0.22f}
            };
            break;

        case Model_Helios8: // Jupiter-8 lush 8-voice Japanese dual-VCO stereo poly
            p = {
                {"synth_model", 2.0f}, {"poly_mode", 0.0f}, {"vintage_drift", 0.20f},
                {"osca_on", 1.0f}, {"osca_engine", 0.0f}, {"osca_wt_pos", 0.66f}, {"osca_unison", 2.0f}, {"osca_detune", 0.18f}, {"osca_width", 0.75f}, {"osca_level", 0.70f},
                {"oscb_on", 1.0f}, {"oscb_engine", 0.0f}, {"oscb_wt_pos", 0.66f}, {"oscb_oct", 1.0f}, {"oscb_fine", -6.0f}, {"oscb_level", 0.44f},
                {"flt_on", 1.0f}, {"flt_mode", 1.0f}, {"flt_cutoff", 2400.0f}, {"flt_res", 0.18f}, {"flt_keytrack", 0.50f},
                {"flt2_on", 1.0f}, {"flt2_mode", 2.0f}, {"flt2_cutoff", 140.0f}, {"flt2_res", 0.05f},
                {"env1_attack", 0.08f}, {"env1_decay", 1.10f}, {"env1_sustain", 0.82f}, {"env1_release", 0.95f},
                {"env2_attack", 0.12f}, {"env2_decay", 0.85f}, {"env2_sustain", 0.35f}, {"env2_release", 0.75f},
                {"mod1_src", 2.0f}, {"mod1_dst", 11.0f}, {"mod1_amt", 0.38f},
                {"mod2_src", 4.0f}, {"mod2_dst", 2.0f}, {"mod2_amt", 0.20f},
                {"fx_chorus_on", 1.0f}, {"fx_chorus_mix", 0.28f},
                {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.78f}, {"fx_reverb_mix", 0.28f}
            };
            break;

        case Model_Solstice80: // Yamaha CS-80 Blade Runner expressive dual-filter brass/pad
            p = {
                {"synth_model", 3.0f}, {"poly_mode", 0.0f}, {"vintage_drift", 0.36f}, {"mpe_enabled", 1.0f},
                {"osca_on", 1.0f}, {"osca_engine", 0.0f}, {"osca_wt_pos", 0.68f}, {"osca_unison", 3.0f}, {"osca_detune", 0.24f}, {"osca_width", 0.85f}, {"osca_level", 0.68f},
                {"oscb_on", 1.0f}, {"oscb_engine", 0.0f}, {"oscb_wt_pos", 0.92f}, {"oscb_warp_mode", 4.0f}, {"oscb_warp_amt", 0.32f}, {"oscb_fine", 8.0f}, {"oscb_level", 0.48f},
                {"flt_on", 1.0f}, {"flt_mode", 0.0f}, {"flt_cutoff", 920.0f}, {"flt_res", 0.26f}, {"flt_fat", 0.30f}, {"flt_keytrack", 0.45f},
                {"flt2_on", 1.0f}, {"flt2_mode", 2.0f}, {"flt2_cutoff", 180.0f}, {"flt2_res", 0.18f},
                {"env1_attack", 0.28f}, {"env1_decay", 1.40f}, {"env1_sustain", 0.85f}, {"env1_release", 1.85f},
                {"env2_attack", 0.45f}, {"env2_decay", 1.60f}, {"env2_sustain", 0.40f}, {"env2_release", 1.50f},
                {"mod1_src", 2.0f}, {"mod1_dst", 11.0f}, {"mod1_amt", 0.54f},
                {"mod2_src", 13.0f}, {"mod2_dst", 11.0f}, {"mod2_amt", 0.42f},
                {"mod3_src", 7.0f}, {"mod3_dst", 11.0f}, {"mod3_amt", 0.26f},
                {"fx_chorus_on", 1.0f}, {"fx_chorus_mix", 0.26f},
                {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.92f}, {"fx_reverb_damp", 0.28f}, {"fx_reverb_mix", 0.44f}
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

        case Model_TitanXa: // Oberheim OB-Xa wide stadium brass poly
            p = {
                {"synth_model", 5.0f}, {"poly_mode", 0.0f}, {"vintage_drift", 0.26f},
                {"osca_on", 1.0f}, {"osca_engine", 0.0f}, {"osca_wt_pos", 0.66f}, {"osca_unison", 2.0f}, {"osca_detune", 0.22f}, {"osca_width", 0.85f}, {"osca_level", 0.72f},
                {"oscb_on", 1.0f}, {"oscb_engine", 0.0f}, {"oscb_wt_pos", 0.66f}, {"oscb_fine", 9.0f}, {"oscb_level", 0.66f},
                {"flt_on", 1.0f}, {"flt_mode", 0.0f}, {"flt_cutoff", 1850.0f}, {"flt_res", 0.22f}, {"flt_fat", 0.38f}, {"flt_keytrack", 0.45f},
                {"env1_attack", 0.012f}, {"env1_decay", 0.55f}, {"env1_sustain", 0.85f}, {"env1_release", 0.48f},
                {"env2_attack", 0.025f}, {"env2_decay", 0.45f}, {"env2_sustain", 0.42f}, {"env2_release", 0.40f},
                {"mod1_src", 2.0f}, {"mod1_dst", 11.0f}, {"mod1_amt", 0.45f},
                {"mod2_src", 7.0f}, {"mod2_dst", 11.0f}, {"mod2_amt", 0.24f},
                {"fx_chorus_on", 1.0f}, {"fx_chorus_mix", 0.22f},
                {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.72f}, {"fx_reverb_mix", 0.24f}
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

        case Model_Viper20: // Korg MS-20 screaming dual HPF+LPF semi-modular mono
            p = {
                {"synth_model", 8.0f}, {"poly_mode", 1.0f}, {"glide_time", 0.05f}, {"vintage_drift", 0.22f},
                {"osca_on", 1.0f}, {"osca_engine", 0.0f}, {"osca_wt_pos", 0.66f}, {"osca_oct", -1.0f}, {"osca_level", 0.76f},
                {"oscb_on", 1.0f}, {"oscb_engine", 0.0f}, {"oscb_wt_pos", 1.0f}, {"oscb_oct", 0.0f}, {"oscb_semi", 0.0f}, {"oscb_fine", 10.0f}, {"oscb_level", 0.58f},
                {"flt_on", 1.0f}, {"flt_mode", 1.0f}, {"flt_cutoff", 1150.0f}, {"flt_res", 0.54f}, {"flt_drive", 0.34f}, {"flt_fat", 0.24f},
                {"flt2_on", 1.0f}, {"flt2_mode", 2.0f}, {"flt2_cutoff", 78.0f}, {"flt2_res", 0.52f}, {"flt2_drive", 0.22f},
                {"env1_attack", 0.003f}, {"env1_decay", 0.42f}, {"env1_sustain", 0.72f}, {"env1_release", 0.18f},
                {"env2_attack", 0.002f}, {"env2_decay", 0.24f}, {"env2_sustain", 0.14f}, {"env2_release", 0.16f},
                {"mod1_src", 2.0f}, {"mod1_dst", 11.0f}, {"mod1_amt", 0.52f},
                {"fx_dist_on", 1.0f}, {"fx_dist_type", 2.0f}, {"fx_dist_drive", 0.28f}, {"fx_dist_mix", 0.32f}
            };
            break;

        case Model_Acidline303: // Roland TB-303 squelchy diode-ladder acid bassline
            p = {
                {"synth_model", 9.0f}, {"poly_mode", 2.0f}, {"glide_time", 0.14f}, {"vintage_drift", 0.08f},
                {"osca_on", 1.0f}, {"osca_engine", 0.0f}, {"osca_wt_pos", 0.66f}, {"osca_oct", -1.0f}, {"osca_rand_phase", 0.0f}, {"osca_level", 0.80f},
                {"flt_on", 1.0f}, {"flt_mode", 1.0f}, {"flt_cutoff", 260.0f}, {"flt_res", 0.68f}, {"flt_drive", 0.32f}, {"flt_fat", 0.30f}, {"flt_keytrack", 0.30f},
                {"env1_attack", 0.002f}, {"env1_decay", 0.28f}, {"env1_sustain", 0.15f}, {"env1_release", 0.09f},
                {"env2_attack", 0.002f}, {"env2_decay", 0.22f}, {"env2_sustain", 0.02f}, {"env2_release", 0.08f},
                {"mod1_src", 2.0f}, {"mod1_dst", 11.0f}, {"mod1_amt", 0.72f},
                {"mod2_src", 7.0f}, {"mod2_dst", 11.0f}, {"mod2_amt", 0.34f},
                {"fx_dist_on", 1.0f}, {"fx_dist_type", 2.0f}, {"fx_dist_drive", 0.34f}, {"fx_dist_mix", 0.36f}
            };
            break;

        case Model_Pulse101: // Roland SH-101 snappy sub-heavy mono bass & rave lead
            p = {
                {"synth_model", 10.0f}, {"poly_mode", 1.0f}, {"glide_time", 0.05f}, {"vintage_drift", 0.08f},
                {"osca_on", 1.0f}, {"osca_engine", 0.0f}, {"osca_wt_pos", 0.78f}, {"osca_warp_mode", 4.0f}, {"osca_warp_amt", 0.25f}, {"osca_oct", -1.0f}, {"osca_rand_phase", 0.0f}, {"osca_level", 0.76f},
                {"sub_on", 1.0f}, {"sub_shape", 3.0f}, {"sub_oct", -1.0f}, {"sub_level", 0.48f}, {"sub_direct", 0.0f},
                {"flt_on", 1.0f}, {"flt_mode", 1.0f}, {"flt_cutoff", 540.0f}, {"flt_res", 0.32f}, {"flt_drive", 0.14f}, {"flt_fat", 0.34f}, {"flt_keytrack", 0.50f},
                {"env1_attack", 0.002f}, {"env1_decay", 0.34f}, {"env1_sustain", 0.48f}, {"env1_release", 0.14f},
                {"env2_attack", 0.002f}, {"env2_decay", 0.24f}, {"env2_sustain", 0.08f}, {"env2_release", 0.12f},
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

} // namespace larus
