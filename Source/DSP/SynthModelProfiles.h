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
            4, 0.08f, 0.0f, 0.12f, 0.24f, 0.25f, 0.0f, 0.08f,
            0xFF211A22u, 0xFF130F15u, 0xFF1B151Du, 0xFF7D3438u, 0xFF331317u,
            0xFFFF5C72u, 0xFFF2B654u, 0xFFF6EFEAu, 0xFFB6A5B4u, false, false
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

} // namespace larus
