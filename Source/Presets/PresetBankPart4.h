#pragma once
#include "PresetBankPart1.h"

namespace larus::preset_bank
{

inline void appendPart4(std::vector<PresetData>& list)
{
    // =========================================================================
    // 25. TITAN X8 (2022 Oberheim OB-X8 — SEM 12dB + CEM3320 24dB/12dB + Bi-Timbral)
    //     5 Bass + 5 Keys + 5 Lead
    // =========================================================================
    // --- BASS (5) ---
    pushPreset(list, Model_TitanX8, "Bass", "OB-X8 Unison Monster Bass",
        "Thunderous 8-voice unison Oberheim OB-X8 bass using OS v2.0 Modified 4-Pole LP (Xa4+ Bass Comp), Osc 2 Detune & Vintage spread.",
        { "Xa4+ CUT", "RES", "DETUNE", "VINTAGE" }, {
            {"poly_mode", 1.0f}, {"glide_time", 0.03f}, {"osca_wt", 4.0f}, {"oscb_wt", 0.0f}, {"osca_oct", -1.0f},
            {"osca_unison", 4.0f}, {"osca_detune", 0.26f}, {"osca_width", 0.38f},
            {"flt_mode", 6.0f}, {"flt_cutoff", 560.0f}, {"flt_res", 0.44f}, {"flt_drive", 0.28f},
            {"env1_attack", 0.003f}, {"env1_decay", 0.42f}, {"env1_sustain", 0.66f}, {"env1_release", 0.16f},
            {"env2_attack", 0.002f}, {"env2_decay", 0.24f}, {"env2_sustain", 0.12f}, {"mod1_amt", 0.62f},
            {"fx_reverb_on", 0.0f}
        });
    pushPreset(list, Model_TitanX8, "Bass", "SEM 12dB Funk Bass",
        "Punchy, growling OB-X SEM 12dB/oct lowpass funk bass with snappy filter envelope and discrete VCO tooth.",
        { "SEM CUT", "RES", "ENV AMT", "DETUNE" }, {
            {"poly_mode", 1.0f}, {"glide_time", 0.025f}, {"osca_wt", 2.0f}, {"oscb_wt", 1.0f}, {"osca_oct", -1.0f},
            {"osca_wt_pos", 0.38f}, {"osca_detune", 0.20f}, {"osca_width", 0.28f},
            {"flt_mode", 0.0f}, {"flt_cutoff", 640.0f}, {"flt_res", 0.34f}, {"flt_drive", 0.24f},
            {"env1_attack", 0.002f}, {"env1_decay", 0.36f}, {"env1_sustain", 0.52f}, {"env1_release", 0.14f},
            {"env2_attack", 0.002f}, {"env2_decay", 0.20f}, {"env2_sustain", 0.10f}, {"mod1_amt", 0.64f},
            {"fx_reverb_on", 0.0f}
        });
    pushPreset(list, Model_TitanX8, "Bass", "OB-8 Octave Pulse Sub",
        "Deep 1983 Prince-era OB-8 Era octave pulse/saw bass with punchy OB-8 linear attack & tight CEM3320 24dB filter pluck.",
        { "CEM CUT", "PW", "ENV AMT", "VINTAGE" }, {
            {"poly_mode", 1.0f}, {"flt2_on", 1.0f}, {"osca_wt", 1.0f}, {"oscb_wt", 0.0f}, {"osca_oct", -1.0f}, {"oscb_semi", 12.0f},
            {"osca_wt_pos", 0.44f}, {"osca_detune", 0.16f}, {"osca_width", 0.22f},
            {"flt_mode", 1.0f}, {"flt_cutoff", 580.0f}, {"flt_res", 0.22f}, {"flt_drive", 0.24f},
            {"env1_attack", 0.002f}, {"env1_decay", 0.38f}, {"env1_sustain", 0.56f}, {"env1_release", 0.15f},
            {"env2_attack", 0.002f}, {"env2_decay", 0.22f}, {"env2_sustain", 0.08f}, {"mod1_amt", 0.58f},
            {"fx_reverb_on", 0.0f}
        });
    pushPreset(list, Model_TitanX8, "Bass", "X-Mod Industrial OB Bass",
        "Snarling modern OB-X8 bass using authentic OB-X Cross-Mod (X-MOD) into overdriven CEM3320 24dB lowpass.",
        { "X-MOD", "CUTOFF", "RES", "DRIVE" }, {
            {"poly_mode", 1.0f}, {"glide_time", 0.035f}, {"osca_wt", 0.0f}, {"oscb_wt", 0.0f}, {"osca_oct", -1.0f},
            {"osca_warp_amt", 0.38f}, {"osca_detune", 0.22f}, {"osca_width", 0.30f},
            {"flt_mode", 1.0f}, {"flt_cutoff", 620.0f}, {"flt_res", 0.38f}, {"flt_drive", 0.38f},
            {"env1_attack", 0.002f}, {"env1_decay", 0.40f}, {"env1_sustain", 0.62f}, {"env1_release", 0.16f},
            {"env2_attack", 0.002f}, {"env2_decay", 0.22f}, {"env2_sustain", 0.12f}, {"mod1_amt", 0.60f},
            {"fx_reverb_on", 0.0f}
        });
    pushPreset(list, Model_TitanX8, "Bass", "Double-Layer Synthwave Bass",
        "Wide bi-timbral OB-X8 Double-Layer bass combining sub-octave weight with shimmering upper stereo saws.",
        { "CUTOFF", "DBL BAL", "PAN", "VINTAGE" }, {
            {"poly_mode", 1.0f}, {"osca_wt", 0.0f}, {"oscb_wt", 2.0f}, {"osca_oct", -1.0f}, {"flt2_parallel", 1.0f},
            {"osca_blend", 0.44f}, {"osca_detune", 0.24f}, {"osca_width", 0.56f},
            {"flt_mode", 1.0f}, {"flt_cutoff", 640.0f}, {"flt_res", 0.24f}, {"flt_drive", 0.26f},
            {"env1_attack", 0.003f}, {"env1_decay", 0.44f}, {"env1_sustain", 0.62f}, {"env1_release", 0.18f},
            {"env2_attack", 0.002f}, {"env2_decay", 0.24f}, {"env2_sustain", 0.12f}, {"mod1_amt", 0.56f},
            {"fx_chorus_on", 1.0f}, {"fx_chorus_mix", 0.16f}, {"fx_reverb_on", 0.0f}
        });
    // --- KEYS (5) ---
    pushPreset(list, Model_TitanX8, "Keys", "1984 OB-X SEM Brass",
        "THE flagship Oberheim OB-X8 SEM 12dB brass: dual discrete VCO saws, wide per-voice pan spread & Vintage glow.",
        { "SEM CUT", "DETUNE", "PAN", "VINTAGE" }, {
            {"poly_mode", 0.0f}, {"osca_wt", 0.0f}, {"oscb_wt", 0.0f}, {"osca_detune", 0.26f}, {"osca_width", 0.80f},
            {"flt_mode", 0.0f}, {"flt_cutoff", 1950.0f}, {"flt_res", 0.24f}, {"flt_drive", 0.20f},
            {"env1_attack", 0.012f}, {"env1_decay", 0.85f}, {"env1_sustain", 0.84f}, {"env1_release", 0.54f},
            {"env2_attack", 0.018f}, {"env2_decay", 0.62f}, {"env2_sustain", 0.36f}, {"mod1_amt", 0.56f},
            {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.72f}, {"fx_reverb_mix", 0.22f}
        });
    pushPreset(list, Model_TitanX8, "Keys", "Bi-Timbral Double Strings",
        "Colossal OB-X8 OS v2.0 Instant Binaural (4L-4R Double-Layer) string pad combining lush SEM 12dB voices with silky PWM drift.",
        { "SEM CUT", "PWM", "DBL BAL", "HALL" }, {
            {"poly_mode", 0.0f}, {"osca_wt", 2.0f}, {"oscb_wt", 4.0f}, {"flt2_parallel", 1.0f}, {"sub_shape", 1.0f}, {"osca_blend", 0.48f},
            {"osca_detune", 0.32f}, {"osca_width", 0.90f}, {"mod4_amt", 0.28f},
            {"flt_mode", 0.0f}, {"flt_cutoff", 2400.0f}, {"flt_res", 0.18f}, {"flt_drive", 0.16f},
            {"env1_attack", 0.12f}, {"env1_decay", 1.45f}, {"env1_sustain", 0.86f}, {"env1_release", 1.35f},
            {"env2_attack", 0.18f}, {"env2_decay", 1.25f}, {"env2_sustain", 0.46f}, {"mod1_amt", 0.42f},
            {"fx_chorus_on", 1.0f}, {"fx_chorus_mix", 0.28f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.84f}, {"fx_reverb_mix", 0.34f}
        });
    pushPreset(list, Model_TitanX8, "Keys", "SEM Notch Phaser Pad",
        "Signature Oberheim SEM 12dB State-Variable Notch filter pad sweeping creamy phase-shifted harmonics across stereo.",
        { "NOTCH", "RES", "LFO MOD", "HALL" }, {
            {"poly_mode", 0.0f}, {"osca_wt", 0.0f}, {"oscb_wt", 2.0f}, {"osca_detune", 0.28f}, {"osca_width", 0.84f},
            {"flt_mode", 5.0f}, {"flt_cutoff", 1650.0f}, {"flt_res", 0.38f}, {"flt_drive", 0.18f},
            {"lfo1_rate", 0.42f}, {"mod3_amt", 0.32f},
            {"env1_attack", 0.11f}, {"env1_decay", 1.40f}, {"env1_sustain", 0.84f}, {"env1_release", 1.25f},
            {"env2_attack", 0.16f}, {"env2_decay", 1.15f}, {"env2_sustain", 0.44f}, {"mod1_amt", 0.38f},
            {"fx_chorus_on", 1.0f}, {"fx_chorus_mix", 0.30f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.36f}
        });
    pushPreset(list, Model_TitanX8, "Keys", "CEM3320 Warm Poly Keys",
        "Velvety 1982 OB-Xa/OB-8 CEM3320 24dB lowpass poly keys with crisp percussive filter pluck & subtle vintage drift.",
        { "CEM CUT", "ENV AMT", "VINTAGE", "DELAY" }, {
            {"poly_mode", 0.0f}, {"osca_wt", 2.0f}, {"oscb_wt", 3.0f}, {"osca_detune", 0.20f}, {"osca_width", 0.72f},
            {"flt_mode", 1.0f}, {"flt_cutoff", 1450.0f}, {"flt_res", 0.22f}, {"flt_drive", 0.18f},
            {"env1_attack", 0.005f}, {"env1_decay", 0.92f}, {"env1_sustain", 0.42f}, {"env1_release", 0.65f},
            {"env2_attack", 0.004f}, {"env2_decay", 0.48f}, {"env2_sustain", 0.18f}, {"mod1_amt", 0.54f},
            {"fx_delay_on", 1.0f}, {"fx_delay_mix", 0.20f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.26f}
        });
    pushPreset(list, Model_TitanX8, "Keys", "Triangle Bell Choir OB",
        "Pure, dreamy OB-X8 Triangle-wave keys (exclusive Page-2 wave) with delicate fifth shimmer and wide hall.",
        { "SEM CUT", "5TH MIX", "CHORUS", "HALL" }, {
            {"poly_mode", 0.0f}, {"osca_wt", 3.0f}, {"oscb_wt", 3.0f}, {"oscb_semi", 12.0f}, {"oscb_level", 0.52f},
            {"osca_detune", 0.18f}, {"osca_width", 0.78f},
            {"flt_mode", 0.0f}, {"flt_cutoff", 3600.0f}, {"flt_res", 0.14f}, {"flt_drive", 0.12f},
            {"env1_attack", 0.008f}, {"env1_decay", 1.35f}, {"env1_sustain", 0.36f}, {"env1_release", 1.15f},
            {"env2_attack", 0.012f}, {"env2_decay", 0.68f}, {"env2_sustain", 0.24f}, {"mod1_amt", 0.34f},
            {"fx_chorus_on", 1.0f}, {"fx_chorus_mix", 0.28f}, {"fx_delay_on", 1.0f}, {"fx_delay_mix", 0.22f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.36f}
        });
    // --- LEAD (5) ---
    pushPreset(list, Model_TitanX8, "Lead", "OB-X Hard-Sync Ripper",
        "Searing classic rock Oberheim OB-X8 Hard-Sync + F-Env->Osc2 lead locking OSC 1 -> OSC 2 through gritty SEM 12dB filter.",
        { "SYNC", "SEM CUT", "RES", "DELAY" }, {
            {"poly_mode", 2.0f}, {"glide_time", 0.048f}, {"osca_wt", 0.0f}, {"oscb_wt", 0.0f},
            {"osca_warp_mode", 1.0f}, {"sub_direct", 1.0f}, {"oscb_semi", 7.0f}, {"osca_detune", 0.20f}, {"osca_width", 0.50f},
            {"flt_mode", 0.0f}, {"flt_cutoff", 2600.0f}, {"flt_res", 0.34f}, {"flt_drive", 0.30f},
            {"env1_attack", 0.005f}, {"env1_decay", 0.62f}, {"env1_sustain", 0.86f}, {"env1_release", 0.36f},
            {"env2_attack", 0.010f}, {"env2_decay", 0.48f}, {"env2_sustain", 0.42f}, {"mod1_amt", 0.52f},
            {"fx_delay_on", 1.0f}, {"fx_delay_mix", 0.22f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.24f}
        });
    pushPreset(list, Model_TitanX8, "Lead", "Tom Sawyer X-Mod Lead",
        "Aggressive Rush-inspired Oberheim OB-X8 lead driven by authentic Cross-Modulation and resonant SEM 12dB sweep.",
        { "X-MOD", "SEM CUT", "RES", "DRIVE" }, {
            {"poly_mode", 1.0f}, {"glide_time", 0.04f}, {"osca_wt", 0.0f}, {"oscb_wt", 2.0f},
            {"osca_warp_amt", 0.42f}, {"osca_detune", 0.22f}, {"osca_width", 0.44f},
            {"flt_mode", 0.0f}, {"flt_cutoff", 2200.0f}, {"flt_res", 0.42f}, {"flt_drive", 0.32f},
            {"env1_attack", 0.004f}, {"env1_decay", 0.58f}, {"env1_sustain", 0.84f}, {"env1_release", 0.32f},
            {"env2_attack", 0.008f}, {"env2_decay", 0.44f}, {"env2_sustain", 0.36f}, {"mod1_amt", 0.56f},
            {"fx_delay_on", 1.0f}, {"fx_delay_mix", 0.20f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.22f}
        });
    pushPreset(list, Model_TitanX8, "Lead", "Unison Arena Saw Lead",
        "Colossal 4-voice Unison Oberheim OB-X8 solo with silky legato glide, wide stereo pan & stadium reverb.",
        { "CEM CUT", "UNISON", "DETUNE", "HALL" }, {
            {"poly_mode", 2.0f}, {"glide_time", 0.058f}, {"osca_wt", 0.0f}, {"oscb_wt", 0.0f},
            {"osca_unison", 4.0f}, {"osca_detune", 0.28f}, {"osca_width", 0.72f},
            {"flt_mode", 1.0f}, {"flt_cutoff", 2800.0f}, {"flt_res", 0.26f}, {"flt_drive", 0.26f},
            {"env1_attack", 0.008f}, {"env1_decay", 0.65f}, {"env1_sustain", 0.86f}, {"env1_release", 0.42f},
            {"env2_attack", 0.012f}, {"env2_decay", 0.50f}, {"env2_sustain", 0.44f}, {"mod1_amt", 0.48f},
            {"fx_delay_on", 1.0f}, {"fx_delay_mix", 0.24f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.30f}
        });
    pushPreset(list, Model_TitanX8, "Lead", "SEM Bandpass Vocal Lead",
        "Expressive singing Oberheim OB-X8 solo routed through the 12dB SEM Bandpass filter for hollow vocal focus.",
        { "BP FREQ", "RES", "GLIDE", "DELAY" }, {
            {"poly_mode", 2.0f}, {"glide_time", 0.052f}, {"osca_wt", 0.0f}, {"oscb_wt", 1.0f},
            {"osca_detune", 0.18f}, {"osca_width", 0.58f},
            {"flt_mode", 4.0f}, {"flt_cutoff", 1850.0f}, {"flt_res", 0.44f}, {"flt_drive", 0.28f},
            {"env1_attack", 0.012f}, {"env1_decay", 0.62f}, {"env1_sustain", 0.86f}, {"env1_release", 0.38f},
            {"env2_attack", 0.018f}, {"env2_decay", 0.48f}, {"env2_sustain", 0.44f}, {"mod1_amt", 0.44f},
            {"fx_delay_on", 1.0f}, {"fx_delay_mix", 0.26f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.30f}
        });
    pushPreset(list, Model_TitanX8, "Lead", "Prince Purple Octave Lead",
        "Iconic 1984 Minneapolis funk-rock Oberheim lead stacking +12st square shimmer over creamy CEM3320 12dB saw.",
        { "CEM 12DB", "OCTAVE", "CHORUS", "HALL" }, {
            {"poly_mode", 0.0f}, {"osca_wt", 0.0f}, {"oscb_wt", 1.0f}, {"oscb_semi", 12.0f}, {"oscb_level", 0.64f},
            {"osca_detune", 0.24f}, {"osca_width", 0.74f},
            {"flt_mode", 2.0f}, {"flt_cutoff", 3200.0f}, {"flt_res", 0.24f}, {"flt_drive", 0.24f},
            {"env1_attack", 0.008f}, {"env1_decay", 0.68f}, {"env1_sustain", 0.84f}, {"env1_release", 0.48f},
            {"env2_attack", 0.012f}, {"env2_decay", 0.52f}, {"env2_sustain", 0.46f}, {"mod1_amt", 0.42f},
            {"fx_chorus_on", 1.0f}, {"fx_chorus_mix", 0.30f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.30f}
        });

    // =========================================================================
    // 26. GRAND M (2018 Moog Grandmother — Semi-Modular CP3 + 904A + 905 Spring!)
    //     5 Bass + 5 Keys + 5 Lead
    // =========================================================================
    // --- BASS (5) ---
    pushPreset(list, Model_GrandM, "Bass", "CP3 Overdriven Ladder Bass",
        "THE flagship Moog Grandmother bass: dual saw/square slamming asymmetrical CP3 mixer into 904A 24dB Ladder.",
        { "904A CUT", "RES", "CP3 DRV", "905 SPR" }, {
            {"poly_mode", 1.0f}, {"glide_time", 0.032f}, {"osca_wt", 1.0f}, {"osca_oct", -1.0f}, {"osca_level", 0.84f},
            {"oscb_wt", 2.0f}, {"oscb_oct", -1.0f}, {"oscb_fine", 8.0f}, {"oscb_level", 0.70f}, {"osca_width", 0.06f},
            {"flt_mode", 0.0f}, {"flt_cutoff", 580.0f}, {"flt_res", 0.28f}, {"flt_drive", 0.44f},
            {"env1_attack", 0.003f}, {"env1_decay", 0.38f}, {"env1_sustain", 0.56f}, {"env1_release", 0.16f},
            {"mod4_amt", 0.64f}
        });
    pushPreset(list, Model_GrandM, "Bass", "CP3 Feedback Sub Growl",
        "Classic Moog Grandmother patch-bay trick (Quick-Patch 2: CP3 Feedback) feeding output back for seismic bass grit!",
        { "904A CUT", "FB GRIT", "RES", "ENV AMT" }, {
            {"poly_mode", 1.0f}, {"glide_time", 0.03f}, {"osca_wt", 1.0f}, {"osca_oct", -1.0f}, {"osca_level", 0.88f},
            {"oscb_wt", 0.0f}, {"oscb_oct", -1.0f}, {"oscb_level", 0.74f}, {"osca_width", 0.04f},
            {"flt_mode", 2.0f}, {"flt_cutoff", 480.0f}, {"flt_res", 0.36f}, {"flt_drive", 0.56f},
            {"env1_attack", 0.003f}, {"env1_decay", 0.42f}, {"env1_sustain", 0.64f}, {"env1_release", 0.16f},
            {"mod4_amt", 0.60f}
        });
    pushPreset(list, Model_GrandM, "Bass", "Dub 905 Spring Bass",
        "Deep reggae/dub Moog Grandmother triangle+square bass dipping into the real built-in 905 Accutronics 3-spring tank!",
        { "904A CUT", "905 SPR", "CP3", "ENV AMT" }, {
            {"poly_mode", 1.0f}, {"glide_time", 0.045f}, {"osca_wt", 0.0f}, {"osca_oct", -1.0f}, {"osca_level", 0.86f},
            {"oscb_wt", 2.0f}, {"oscb_oct", -1.0f}, {"oscb_level", 0.58f}, {"osca_width", 0.34f},
            {"flt_mode", 0.0f}, {"flt_cutoff", 460.0f}, {"flt_res", 0.24f}, {"flt_drive", 0.32f},
            {"env1_attack", 0.004f}, {"env1_decay", 0.46f}, {"env1_sustain", 0.60f}, {"env1_release", 0.20f},
            {"mod4_amt", 0.46f}
        });
    pushPreset(list, Model_GrandM, "Bass", "Audio-Rate FM Modular Bass",
        "Barking industrial Moog Grandmother bass patching Modulation Osc at audio rate into 904A cutoff (Quick-Patch 1)!",
        { "904A CUT", "MOD RATE", "MOD AMT", "CP3" }, {
            {"poly_mode", 1.0f}, {"osca_wt", 1.0f}, {"osca_oct", -1.0f}, {"osca_level", 0.84f},
            {"oscb_wt", 3.0f}, {"oscb_oct", -1.0f}, {"oscb_level", 0.66f}, {"osca_width", 0.08f},
            {"flt_mode", 1.0f}, {"flt_cutoff", 640.0f}, {"flt_res", 0.40f}, {"flt_drive", 0.48f},
            {"lfo1_rate", 22.0f}, {"mod2_amt", 0.34f}, {"mod4_amt", 0.58f},
            {"env1_attack", 0.002f}, {"env1_decay", 0.36f}, {"env1_sustain", 0.52f}, {"env1_release", 0.14f}
        });
    pushPreset(list, Model_GrandM, "Bass", "Snappy 911 Acid Pluck",
        "Bouncy acid-techno Grandmother bass with high 904A resonance, razor-fast 911 decay & punchy spring tail.",
        { "904A CUT", "RES", "911 DEC", "905 SPR" }, {
            {"poly_mode", 1.0f}, {"glide_time", 0.04f}, {"osca_wt", 1.0f}, {"osca_oct", -1.0f}, {"osca_level", 0.82f},
            {"oscb_wt", 1.0f}, {"oscb_oct", -1.0f}, {"oscb_fine", 5.0f}, {"oscb_level", 0.54f}, {"osca_width", 0.18f},
            {"flt_mode", 0.0f}, {"flt_cutoff", 420.0f}, {"flt_res", 0.62f}, {"flt_drive", 0.46f},
            {"env1_attack", 0.002f}, {"env1_decay", 0.26f}, {"env1_sustain", 0.24f}, {"env1_release", 0.14f},
            {"mod4_amt", 0.72f}
        });
    // --- KEYS (5) ---
    pushPreset(list, Model_GrandM, "Keys", "Vintage Spring Paraphonic",
        "Nostalgic indie/psychedelic Moog Grandmother velocity-patched keys (Patch 6: KB VEL -> CUTOFF) bathed in 905 3-spring reverb.",
        { "904A CUT", "905 SPR", "PWM", "CP3" }, {
            {"poly_mode", 0.0f}, {"osca_wt", 3.0f}, {"osca_wt_pos", 0.34f}, {"osca_level", 0.74f},
            {"oscb_wt", 1.0f}, {"oscb_fine", 10.0f}, {"oscb_level", 0.62f}, {"osca_width", 0.44f},
            {"flt_mode", 6.0f}, {"flt_cutoff", 1550.0f}, {"flt_res", 0.24f}, {"flt_drive", 0.28f},
            {"env1_attack", 0.012f}, {"env1_decay", 0.78f}, {"env1_sustain", 0.52f}, {"env1_release", 0.48f},
            {"mod3_amt", 0.26f}, {"mod4_amt", 0.44f}
        });
    pushPreset(list, Model_GrandM, "Keys", "905 Spring Pre-Filter Keys",
        "Haunting Grandmother patch-bay classic (Quick-Patch 5: Spring Reverb BEFORE 904A Filter!) for lo-fi analog organ keys.",
        { "904A CUT", "905 PRE", "RES", "CP3" }, {
            {"poly_mode", 0.0f}, {"osca_wt", 0.0f}, {"osca_level", 0.76f},
            {"oscb_wt", 2.0f}, {"oscb_oct", 1.0f}, {"oscb_level", 0.46f}, {"osca_width", 0.48f},
            {"flt_mode", 5.0f}, {"flt_cutoff", 1950.0f}, {"flt_res", 0.30f}, {"flt_drive", 0.30f},
            {"env1_attack", 0.016f}, {"env1_decay", 0.85f}, {"env1_sustain", 0.68f}, {"env1_release", 0.54f},
            {"mod4_amt", 0.38f}
        });
    pushPreset(list, Model_GrandM, "Keys", "Warm Analog Organ 8'+4'",
        "Creamy 1970s Krautrock/indie Grandmother organ stacking 8' triangle + 4' pulse through warm 904A & spring reverb.",
        { "904A CUT", "905 SPR", "CP3", "HPF" }, {
            {"poly_mode", 0.0f}, {"osca_wt", 0.0f}, {"osca_level", 0.78f},
            {"oscb_wt", 3.0f}, {"oscb_oct", 1.0f}, {"oscb_level", 0.54f}, {"osca_width", 0.36f},
            {"flt_mode", 0.0f}, {"flt_cutoff", 2400.0f}, {"flt_res", 0.18f}, {"flt_drive", 0.26f}, {"flt2_cutoff", 70.0f},
            {"env1_attack", 0.008f}, {"env1_decay", 0.65f}, {"env1_sustain", 0.84f}, {"env1_release", 0.36f},
            {"mod4_amt", 0.26f}
        });
    pushPreset(list, Model_GrandM, "Keys", "S&H Sampled Spring Chimes",
        "Playful modular Grandmother bell-keys using Quick-Patch 3 (Sample & Hold -> 904A Cutoff) + splashing 905 spring.",
        { "904A CUT", "S&H RATE", "S&H AMT", "905 SPR" }, {
            {"poly_mode", 0.0f}, {"osca_wt", 0.0f}, {"osca_level", 0.78f},
            {"oscb_wt", 0.0f}, {"oscb_semi", 12.0f}, {"oscb_level", 0.44f}, {"osca_width", 0.46f},
            {"flt_mode", 3.0f}, {"flt_cutoff", 1800.0f}, {"flt_res", 0.36f}, {"flt_drive", 0.22f},
            {"lfo1_shape", 4.0f}, {"lfo1_rate", 6.2f}, {"mod2_amt", 0.36f}, {"mod4_amt", 0.42f},
            {"env1_attack", 0.004f}, {"env1_decay", 0.68f}, {"env1_sustain", 0.22f}, {"env1_release", 0.52f}
        });
    pushPreset(list, Model_GrandM, "Keys", "Tame Impala Lo-Fi Pad",
        "Dreamy hazy psych-pop Grandmother chords with gentle pitch-mod wobble, dark 904A warmth & lush 905 spring tank.",
        { "904A CUT", "WOBBLE", "905 SPR", "CP3" }, {
            {"poly_mode", 0.0f}, {"osca_wt", 1.0f}, {"osca_level", 0.72f},
            {"oscb_wt", 2.0f}, {"oscb_fine", 12.0f}, {"oscb_level", 0.58f}, {"osca_width", 0.52f},
            {"flt_mode", 0.0f}, {"flt_cutoff", 1350.0f}, {"flt_res", 0.26f}, {"flt_drive", 0.32f},
            {"lfo1_rate", 1.6f}, {"mod1_amt", 0.06f}, {"mod2_amt", 0.16f}, {"mod4_amt", 0.36f},
            {"env1_attack", 0.085f}, {"env1_decay", 1.15f}, {"env1_sustain", 0.76f}, {"env1_release", 0.85f}
        });
    // --- LEAD (5) ---
    pushPreset(list, Model_GrandM, "Lead", "Red-Button Hard Sync Lead",
        "Iconic Moog Grandmother screaming Hard-Sync solo (Red SYNC button ON + Quick-Patch 4: 911 Env -> OSC 2 Pitch)!",
        { "904A CUT", "ENV->OSC2", "CP3", "905 SPR" }, {
            {"poly_mode", 2.0f}, {"glide_time", 0.048f}, {"osca_wt", 1.0f}, {"osca_warp_mode", 1.0f}, {"osca_level", 0.82f},
            {"oscb_wt", 1.0f}, {"oscb_semi", 7.0f}, {"oscb_level", 0.68f}, {"osca_width", 0.24f},
            {"flt_mode", 4.0f}, {"flt_cutoff", 2200.0f}, {"flt_res", 0.34f}, {"flt_drive", 0.44f},
            {"env1_attack", 0.005f}, {"env1_decay", 0.55f}, {"env1_sustain", 0.84f}, {"env1_release", 0.32f},
            {"mod4_amt", 0.56f}
        });
    pushPreset(list, Model_GrandM, "Lead", "Surf-Noir Spring Solo",
        "Smoky spaghetti-western Moog Grandmother pulse lead bathed in dripping 905 Accutronics 3-spring tank reverb.",
        { "904A CUT", "905 SPR", "GLIDE", "VIBRATO" }, {
            {"poly_mode", 2.0f}, {"glide_time", 0.06f}, {"osca_wt", 3.0f}, {"osca_wt_pos", 0.28f}, {"osca_level", 0.78f},
            {"oscb_wt", 0.0f}, {"oscb_level", 0.52f}, {"osca_width", 0.48f},
            {"flt_mode", 0.0f}, {"flt_cutoff", 1950.0f}, {"flt_res", 0.28f}, {"flt_drive", 0.34f},
            {"lfo1_rate", 5.2f}, {"mod1_amt", 0.04f}, {"mod4_amt", 0.46f},
            {"env1_attack", 0.008f}, {"env1_decay", 0.62f}, {"env1_sustain", 0.82f}, {"env1_release", 0.36f}
        });
    pushPreset(list, Model_GrandM, "Lead", "CP3 Screaming Blues Lead",
        "Thick, vocal overdriven Moog Grandmother solo pushing CP3 mixer crunch & warm 904A resonance for guitar-like sustain.",
        { "904A CUT", "CP3 DRV", "RES", "905 SPR" }, {
            {"poly_mode", 2.0f}, {"glide_time", 0.052f}, {"osca_wt", 1.0f}, {"osca_level", 0.90f},
            {"oscb_wt", 2.0f}, {"oscb_fine", 9.0f}, {"oscb_level", 0.76f}, {"osca_width", 0.26f},
            {"flt_mode", 2.0f}, {"flt_cutoff", 1650.0f}, {"flt_res", 0.38f}, {"flt_drive", 0.58f},
            {"env1_attack", 0.006f}, {"env1_decay", 0.58f}, {"env1_sustain", 0.86f}, {"env1_release", 0.30f},
            {"mod4_amt", 0.54f}
        });
    pushPreset(list, Model_GrandM, "Lead", "Singing Ladder Whistle",
        "Pure singing Moog 904A high-resonance flute/theremin lead with creamy portamento & glowing spring tail.",
        { "904A CUT", "RES", "GLIDE", "905 SPR" }, {
            {"poly_mode", 2.0f}, {"glide_time", 0.085f}, {"osca_wt", 0.0f}, {"osca_level", 0.76f},
            {"oscb_wt", 0.0f}, {"oscb_oct", 1.0f}, {"oscb_level", 0.36f}, {"osca_width", 0.36f},
            {"flt_mode", 0.0f}, {"flt_cutoff", 2200.0f}, {"flt_res", 0.58f}, {"flt_drive", 0.24f},
            {"lfo1_rate", 5.4f}, {"mod1_amt", 0.045f}, {"mod4_amt", 0.36f},
            {"env1_attack", 0.018f}, {"env1_decay", 0.65f}, {"env1_sustain", 0.88f}, {"env1_release", 0.40f}
        });
    pushPreset(list, Model_GrandM, "Lead", "Modular FM Sci-Fi Lead",
        "Experimental Grandmother lead with 1V/Oct keyboard-tracked Audio-Rate Modulation Osc Linear FM (KB->RATE + WAVE->LIN FM) & 905 spring.",
        { "MOD FM", "904A CUT", "RES", "905 SPR" }, {
            {"poly_mode", 2.0f}, {"glide_time", 0.045f}, {"osca_wt", 1.0f}, {"osca_level", 0.80f},
            {"oscb_wt", 2.0f}, {"oscb_semi", 7.0f}, {"oscb_level", 0.58f}, {"osca_width", 0.34f},
            {"flt_mode", 1.0f}, {"sub_direct", 1.0f}, {"flt_cutoff", 2100.0f}, {"flt_res", 0.44f}, {"flt_drive", 0.42f},
            {"lfo1_rate", 14.0f}, {"mod2_amt", 0.32f}, {"mod4_amt", 0.52f},
            {"env1_attack", 0.005f}, {"env1_decay", 0.55f}, {"env1_sustain", 0.84f}, {"env1_release", 0.34f}
        });

    // =========================================================================
    // 27. BRUTE 12 (2024 Arturia PolyBrute 12 — Steiner-Parker + 24dB Ladder + Metalizer + Brute Factor!)
    //     5 Bass + 5 Keys + 5 Lead
    // =========================================================================
    // --- BASS (5) ---
    pushPreset(list, Model_Brute12, "Bass", "Brute Factor Ladder Bass",
        "Colossal Arturia PolyBrute 12 bass cranking authentic Brute Factor feedback into the 24dB Ladder + -1 oct sub!",
        { "LADDER", "BRUTE FCT", "METALIZE", "SUB" }, {
            {"poly_mode", 1.0f}, {"glide_time", 0.03f}, {"osca_wt_pos", 0.14f}, {"osca_oct", -1.0f},
            {"osca_warp_amt", 0.24f}, {"oscb_wt_pos", 0.10f}, {"oscb_oct", -1.0f}, {"sub_on", 1.0f}, {"sub_level", 0.58f},
            {"flt_cutoff", 740.0f}, {"flt_res", 0.28f}, {"flt_drive", 0.56f}, {"flt_mix", 0.28f},
            {"flt2_cutoff", 560.0f}, {"flt2_res", 0.30f}, {"flt2_drive", 0.42f},
            {"env1_attack", 0.003f}, {"env1_decay", 0.42f}, {"env1_sustain", 0.64f}, {"env1_release", 0.16f},
            {"env2_attack", 0.002f}, {"env2_decay", 0.24f}, {"env2_sustain", 0.12f}, {"mod1_amt", 0.62f},
            {"fx_chorus_on", 0.0f}, {"fx_reverb_on", 0.0f}
        });
    pushPreset(list, Model_Brute12, "Bass", "Metalizer Wavefold Bass",
        "Snarling Arturia bass folding VCO 1 through Level All-Waves Metalizer + VCO2->VCF1 Filter FM into Steiner-Parker 12dB!",
        { "METALIZE", "STEINER", "BRUTE FCT", "SUB" }, {
            {"poly_mode", 1.0f}, {"glide_time", 0.028f}, {"osca_wt_pos", 0.32f}, {"osca_oct", -1.0f},
            {"osca_warp_amt", 0.72f}, {"sub_direct", 1.0f}, {"mod4_amt", 0.24f}, {"oscb_wt_pos", 0.20f}, {"oscb_oct", -1.0f}, {"sub_on", 1.0f}, {"sub_level", 0.60f},
            {"flt_cutoff", 880.0f}, {"flt_res", 0.42f}, {"flt_drive", 0.48f}, {"flt_mix", 0.45f}, {"oscb_blend", 0.0f},
            {"flt2_cutoff", 680.0f}, {"flt2_res", 0.22f},
            {"env1_attack", 0.002f}, {"env1_decay", 0.38f}, {"env1_sustain", 0.56f}, {"env1_release", 0.15f},
            {"env2_attack", 0.002f}, {"env2_decay", 0.22f}, {"env2_sustain", 0.10f}, {"mod1_amt", 0.60f},
            {"fx_chorus_on", 0.0f}, {"fx_reverb_on", 0.0f}
        });
    pushPreset(list, Model_Brute12, "Bass", "Dual-Filter Acid Bass",
        "Squidgy parallel Steiner-Parker + 24dB Ladder acid bass with resonant twin filter bite & tight mono punch.",
        { "STEINER", "LADDER", "RES", "MORPH" }, {
            {"poly_mode", 1.0f}, {"glide_time", 0.04f}, {"osca_wt_pos", 0.08f}, {"osca_oct", -1.0f},
            {"osca_warp_amt", 0.16f}, {"oscb_wt_pos", 0.90f}, {"oscb_oct", -1.0f}, {"sub_on", 1.0f}, {"sub_level", 0.50f},
            {"flt_cutoff", 520.0f}, {"flt_res", 0.56f}, {"flt_drive", 0.44f}, {"flt_mix", 0.72f},
            {"flt2_cutoff", 480.0f}, {"flt2_res", 0.48f}, {"flt2_drive", 0.34f},
            {"env1_attack", 0.002f}, {"env1_decay", 0.34f}, {"env1_sustain", 0.48f}, {"env1_release", 0.14f},
            {"env2_attack", 0.002f}, {"env2_decay", 0.20f}, {"env2_sustain", 0.08f}, {"mod1_amt", 0.66f},
            {"fx_chorus_on", 0.0f}, {"fx_reverb_on", 0.0f}
        });
    pushPreset(list, Model_Brute12, "Bass", "Morphing Neuro Reese",
        "Cinematic PolyBrute 12 stereo Reese bass morphing Steiner Notch (L) against 24dB Ladder (R) with deep sub.",
        { "MORPH", "ST MODE", "BRUTE FCT", "WIDTH" }, {
            {"poly_mode", 2.0f}, {"glide_time", 0.085f}, {"osca_wt_pos", 0.18f}, {"osca_oct", -1.0f},
            {"osca_warp_amt", 0.34f}, {"osca_blend", 0.46f}, {"osca_width", 0.78f}, {"oscb_fine", 15.0f}, {"oscb_oct", -1.0f},
            {"sub_on", 1.0f}, {"sub_level", 0.62f}, {"oscb_blend", 0.34f},
            {"flt_cutoff", 920.0f}, {"flt_res", 0.36f}, {"flt_drive", 0.46f}, {"flt_mix", 0.85f},
            {"flt2_cutoff", 620.0f}, {"flt2_res", 0.26f},
            {"env1_attack", 0.006f}, {"env1_decay", 0.72f}, {"env1_sustain", 0.84f}, {"env1_release", 0.22f},
            {"env2_attack", 0.012f}, {"env2_decay", 0.42f}, {"env2_sustain", 0.26f}, {"mod1_amt", 0.46f},
            {"fx_chorus_on", 1.0f}, {"fx_chorus_mix", 0.22f}, {"fx_reverb_on", 0.0f}
        });
    pushPreset(list, Model_Brute12, "Bass", "FM Brute Punch Sub",
        "Tight dark electronic bass using analog VCO 2 -> VCO 1 FM, snappy ladder pluck & clean sub-octave foundation.",
        { "VCO FM", "LADDER", "BRUTE FCT", "SUB" }, {
            {"poly_mode", 1.0f}, {"osca_wt_pos", 0.32f}, {"osca_oct", -1.0f}, {"oscb_warp_amt", 0.36f},
            {"oscb_oct", -1.0f}, {"sub_on", 1.0f}, {"sub_level", 0.60f},
            {"flt_cutoff", 760.0f}, {"flt_res", 0.26f}, {"flt_drive", 0.40f}, {"flt_mix", 0.32f},
            {"flt2_cutoff", 580.0f}, {"flt2_res", 0.24f},
            {"env1_attack", 0.002f}, {"env1_decay", 0.36f}, {"env1_sustain", 0.52f}, {"env1_release", 0.14f},
            {"env2_attack", 0.002f}, {"env2_decay", 0.20f}, {"env2_sustain", 0.10f}, {"mod1_amt", 0.58f},
            {"fx_chorus_on", 0.0f}, {"fx_reverb_on", 0.0f}
        });
    // --- KEYS (5) ---
    pushPreset(list, Model_Brute12, "Keys", "FullTouch Morphing Pad",
        "THE flagship Arturia PolyBrute 12 pad: 12-voice parallel Steiner L / Ladder R stereo spread, Metalizer & Morph A<->B!",
        { "MORPH", "METALIZE", "STEINER", "HALL" }, {
            {"poly_mode", 0.0f}, {"osca_wt_pos", 0.28f}, {"osca_warp_amt", 0.22f}, {"osca_blend", 0.32f}, {"osca_width", 0.80f},
            {"oscb_wt_pos", 0.18f}, {"flt_cutoff", 2600.0f}, {"flt_res", 0.24f}, {"flt_drive", 0.22f}, {"flt_mix", 0.72f},
            {"flt2_cutoff", 1950.0f}, {"flt2_res", 0.22f}, {"flt_fat", 0.72f},
            {"env1_attack", 0.095f}, {"env1_decay", 1.25f}, {"env1_sustain", 0.84f}, {"env1_release", 1.25f},
            {"env2_attack", 0.14f}, {"env2_decay", 1.10f}, {"env2_sustain", 0.42f}, {"mod1_amt", 0.52f},
            {"fx_chorus_on", 1.0f}, {"fx_chorus_mix", 0.28f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.82f}, {"fx_reverb_mix", 0.32f}
        });
    pushPreset(list, Model_Brute12, "Keys", "Cinematic CS-Brute Brass",
        "Heroic French modern-analog PolyBrute 12 brass with FullTouch aftertouch filter expression & lush dual-filter warmth.",
        { "CUTOFF", "BRUTE FCT", "FULLTOUCH", "HALL" }, {
            {"poly_mode", 0.0f}, {"osca_wt_pos", 0.10f}, {"osca_warp_amt", 0.14f}, {"osca_blend", 0.20f}, {"osca_width", 0.76f},
            {"oscb_wt_pos", 0.12f}, {"oscb_fine", 9.0f}, {"sub_on", 1.0f}, {"sub_level", 0.32f},
            {"flt_cutoff", 2100.0f}, {"flt_res", 0.24f}, {"flt_drive", 0.30f}, {"flt_mix", 0.62f},
            {"flt2_cutoff", 1650.0f}, {"flt2_res", 0.20f}, {"flt_fat", 0.78f},
            {"env1_attack", 0.028f}, {"env1_decay", 0.90f}, {"env1_sustain", 0.84f}, {"env1_release", 0.72f},
            {"env2_attack", 0.048f}, {"env2_decay", 0.72f}, {"env2_sustain", 0.40f}, {"mod1_amt", 0.54f},
            {"fx_chorus_on", 1.0f}, {"fx_chorus_mix", 0.24f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.28f}
        });
    pushPreset(list, Model_Brute12, "Keys", "Metalizer Glass Electric Keys",
        "Sparkling folded-triangle PolyBrute 12 electric piano keys with MOD ENV shaping Metalizer bite & stereo delay.",
        { "METALIZE", "CUTOFF", "DELAY", "HALL" }, {
            {"poly_mode", 0.0f}, {"osca_wt_pos", 0.52f}, {"osca_warp_amt", 0.36f}, {"osca_blend", 0.26f}, {"osca_width", 0.72f},
            {"oscb_wt_pos", 0.50f}, {"oscb_semi", 12.0f}, {"oscb_level", 0.48f}, {"sub_on", 0.0f},
            {"flt_cutoff", 3400.0f}, {"flt_res", 0.20f}, {"flt_drive", 0.18f}, {"flt_mix", 0.68f},
            {"flt2_cutoff", 2800.0f}, {"flt2_res", 0.16f}, {"mod3_amt", 0.46f},
            {"env1_attack", 0.004f}, {"env1_decay", 1.25f}, {"env1_sustain", 0.28f}, {"env1_release", 0.85f},
            {"env2_attack", 0.004f}, {"env2_decay", 0.52f}, {"env2_sustain", 0.18f}, {"mod1_amt", 0.46f},
            {"fx_chorus_on", 1.0f}, {"fx_chorus_mix", 0.24f}, {"fx_delay_on", 1.0f}, {"fx_delay_mix", 0.24f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.30f}
        });
    pushPreset(list, Model_Brute12, "Keys", "Steiner-Ladder Lush Strings",
        "Silky 12-voice analog string ensemble panning Steiner-Parker Bandpass shimmer against warm 24dB Ladder body.",
        { "ST MODE", "LADDER", "CHORUS", "HALL" }, {
            {"poly_mode", 0.0f}, {"osca_wt_pos", 0.16f}, {"osca_warp_amt", 0.12f}, {"oscb_blend", 0.82f}, {"osca_width", 0.86f},
            {"oscb_wt_pos", 0.20f}, {"oscb_fine", 10.0f},
            {"flt_cutoff", 2900.0f}, {"flt_res", 0.26f}, {"flt_drive", 0.16f}, {"flt_mix", 0.84f},
            {"flt2_cutoff", 2100.0f}, {"flt2_res", 0.18f},
            {"env1_attack", 0.12f}, {"env1_decay", 1.45f}, {"env1_sustain", 0.86f}, {"env1_release", 1.35f},
            {"env2_attack", 0.18f}, {"env2_decay", 1.25f}, {"env2_sustain", 0.48f}, {"mod1_amt", 0.40f},
            {"fx_chorus_on", 1.0f}, {"fx_chorus_mix", 0.34f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.36f}
        });
    pushPreset(list, Model_Brute12, "Keys", "Morphee Pluck Poly Keys",
        "Crisp rhythmic Arturia PolyBrute 12 analog pluck ready for Morphee 3D wooden touch-pad morphing & echo.",
        { "MORPH", "CUTOFF", "DELAY", "HALL" }, {
            {"poly_mode", 0.0f}, {"osca_wt_pos", 0.78f}, {"osca_warp_amt", 0.22f}, {"osca_blend", 0.38f}, {"osca_width", 0.68f},
            {"oscb_wt_pos", 0.24f}, {"sub_on", 0.0f},
            {"flt_cutoff", 1600.0f}, {"flt_res", 0.28f}, {"flt_drive", 0.24f}, {"flt_mix", 0.60f},
            {"flt2_cutoff", 1250.0f}, {"flt2_res", 0.24f},
            {"env1_attack", 0.003f}, {"env1_decay", 0.58f}, {"env1_sustain", 0.16f}, {"env1_release", 0.42f},
            {"env2_attack", 0.002f}, {"env2_decay", 0.30f}, {"env2_sustain", 0.10f}, {"mod1_amt", 0.58f},
            {"fx_delay_on", 1.0f}, {"fx_delay_mix", 0.26f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.26f}
        });
    // --- LEAD (5) ---
    pushPreset(list, Model_Brute12, "Lead", "Brute Continuous Sync Lead",
        "Screaming Arturia PolyBrute 12 continuous Sync 2>1 solo (VCO 1 +7st locked to VCO 2) with Brute Factor & Steiner bite.",
        { "SYNC 2>1", "BRUTE FCT", "STEINER", "DELAY" }, {
            {"poly_mode", 2.0f}, {"glide_time", 0.048f}, {"osca_wt_pos", 0.12f}, {"osca_detune", 0.78f},
            {"osca_semi", 7.0f}, {"oscb_wt_pos", 0.18f}, {"oscb_semi", 0.0f}, {"osca_width", 0.54f},
            {"flt_cutoff", 2800.0f}, {"flt_res", 0.36f}, {"flt_drive", 0.48f}, {"flt_mix", 0.52f},
            {"flt2_cutoff", 2200.0f}, {"flt2_res", 0.24f},
            {"env1_attack", 0.005f}, {"env1_decay", 0.58f}, {"env1_sustain", 0.84f}, {"env1_release", 0.36f},
            {"env2_attack", 0.008f}, {"env2_decay", 0.44f}, {"env2_sustain", 0.40f}, {"mod1_amt", 0.54f},
            {"fx_delay_on", 1.0f}, {"fx_delay_mix", 0.24f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.24f}
        });
    pushPreset(list, Model_Brute12, "Lead", "Metalizer Saw-Fold Solo",
        "Aggressive wavefolded PolyBrute 12 solo lead pairing Triangle Metalizer harmonics with 24dB Ladder warmth.",
        { "METALIZE", "LADDER", "BRUTE FCT", "DELAY" }, {
            {"poly_mode", 2.0f}, {"glide_time", 0.045f}, {"osca_wt_pos", 0.48f}, {"osca_warp_amt", 0.64f},
            {"oscb_wt_pos", 0.16f}, {"oscb_fine", 8.0f}, {"osca_width", 0.62f},
            {"flt_cutoff", 2600.0f}, {"flt_res", 0.32f}, {"flt_drive", 0.44f}, {"flt_mix", 0.48f},
            {"flt2_cutoff", 2100.0f}, {"flt2_res", 0.28f}, {"mod3_amt", 0.38f},
            {"env1_attack", 0.006f}, {"env1_decay", 0.62f}, {"env1_sustain", 0.86f}, {"env1_release", 0.38f},
            {"env2_attack", 0.010f}, {"env2_decay", 0.46f}, {"env2_sustain", 0.42f}, {"mod1_amt", 0.50f},
            {"fx_delay_on", 1.0f}, {"fx_delay_mix", 0.24f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.26f}
        });
    pushPreset(list, Model_Brute12, "Lead", "FullTouch Expressive Violin",
        "Hyper-expressive PolyBrute 12 FullTouch+Z legato solo crafted for poly-pressure swell, MPE Y-slide & silky dual-filter tone.",
        { "FULLTOUCH", "MORPH", "CUTOFF", "HALL" }, {
            {"poly_mode", 2.0f}, {"glide_time", 0.058f}, {"osca_wt_pos", 0.34f}, {"osca_warp_amt", 0.20f},
            {"oscb_wt_pos", 0.46f}, {"osca_width", 0.66f}, {"flt_fat", 0.88f}, {"flt2_mode", 2.0f}, {"mpe_enabled", 1.0f},
            {"flt_cutoff", 2400.0f}, {"flt_res", 0.28f}, {"flt_drive", 0.24f}, {"flt_mix", 0.68f},
            {"flt2_cutoff", 1950.0f}, {"flt2_res", 0.22f},
            {"env1_attack", 0.022f}, {"env1_decay", 0.72f}, {"env1_sustain", 0.88f}, {"env1_release", 0.48f},
            {"env2_attack", 0.032f}, {"env2_decay", 0.58f}, {"env2_sustain", 0.48f}, {"mod1_amt", 0.42f},
            {"fx_chorus_on", 1.0f}, {"fx_chorus_mix", 0.22f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.34f}
        });
    pushPreset(list, Model_Brute12, "Lead", "Analog FM Cyber Solo",
        "Cutting metallic VCO 2 -> VCO 1 linear FM lead through series Steiner->Ladder saturation & ping-pong echo.",
        { "VCO FM", "CUTOFF", "BRUTE FCT", "DELAY" }, {
            {"poly_mode", 2.0f}, {"glide_time", 0.04f}, {"osca_wt_pos", 0.24f}, {"oscb_warp_amt", 0.44f},
            {"oscb_wt_pos", 0.32f}, {"oscb_semi", 12.0f}, {"osca_width", 0.58f},
            {"flt_cutoff", 3100.0f}, {"flt_res", 0.32f}, {"flt_drive", 0.42f}, {"flt_mix", 0.35f},
            {"flt2_cutoff", 2400.0f}, {"flt2_res", 0.26f},
            {"env1_attack", 0.005f}, {"env1_decay", 0.56f}, {"env1_sustain", 0.84f}, {"env1_release", 0.36f},
            {"env2_attack", 0.008f}, {"env2_decay", 0.42f}, {"env2_sustain", 0.40f}, {"mod1_amt", 0.48f},
            {"fx_delay_on", 1.0f}, {"fx_delay_mix", 0.26f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.26f}
        });
    pushPreset(list, Model_Brute12, "Lead", "French Touch Stereo Lead",
        "Daft Punk / Justice-ready wide stereo Arturia PolyBrute 12 saw/pulse lead with creamy Ladder crunch & chorus.",
        { "CUTOFF", "BRUTE FCT", "CHORUS", "DELAY" }, {
            {"poly_mode", 0.0f}, {"osca_wt_pos", 0.06f}, {"osca_warp_amt", 0.16f}, {"oscb_wt_pos", 0.86f},
            {"oscb_fine", 11.0f}, {"osca_width", 0.78f}, {"sub_on", 1.0f}, {"sub_level", 0.34f},
            {"flt_cutoff", 3400.0f}, {"flt_res", 0.26f}, {"flt_drive", 0.40f}, {"flt_mix", 0.65f},
            {"flt2_cutoff", 2600.0f}, {"flt2_res", 0.22f},
            {"env1_attack", 0.006f}, {"env1_decay", 0.65f}, {"env1_sustain", 0.86f}, {"env1_release", 0.38f},
            {"env2_attack", 0.010f}, {"env2_decay", 0.48f}, {"env2_sustain", 0.46f}, {"mod1_amt", 0.46f},
            {"fx_chorus_on", 1.0f}, {"fx_chorus_mix", 0.30f}, {"fx_delay_on", 1.0f}, {"fx_delay_mix", 0.22f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.24f}
        });

    // =========================================================================
    // 28. MAGNE OM-1 (2023 Onde Magnetique OM-1 Aluminum Cassette Synth + AM/FM Radio)
    //     Keep macro1 (FSVC FSR Pressure) >= 0.78 and env1_attack <= 0.12f!
    //     5 Bass + 5 Keys + 5 Lead
    // =========================================================================
    // --- BASS (5) ---
    pushPreset(list, Model_MagneOM1, "Bass", "Tape 03 Cello Bass Drone",
        "Warm lo-fi ferric cassette bowed cello bass (Sound Tape 03, -12st half-speed capstan) with authentic wow & oxide warmth.",
        { "FSVC PAD", "WOW/FLT", "OXIDE", "HEAD TONE" }, {
            {"poly_mode", 1.0f}, {"glide_time", 0.055f}, {"osca_wt", 2.0f}, {"osca_semi", -12.0f},
            {"osca_detune", 0.26f}, {"osca_blend", 0.0f}, {"osca_level", 0.90f}, {"macro1", 0.92f},
            {"flt_cutoff", 4200.0f}, {"flt_res", 0.22f}, {"flt_drive", 0.38f}, {"noise_level", 0.06f},
            {"env1_attack", 0.025f}, {"env1_decay", 0.65f}, {"env1_sustain", 0.88f}, {"env1_release", 0.32f},
            {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.56f}, {"fx_reverb_mix", 0.16f}
        });
    pushPreset(list, Model_MagneOM1, "Bass", "Half-Speed Organ Sub Tape",
        "Deep Boards of Canada half-speed OM-1 cassette organ sub (Sound Tape 04 pitched -12st) with ferric head-bump.",
        { "FSVC PAD", "WOW/FLT", "HEAD BUMP", "OXIDE" }, {
            {"poly_mode", 1.0f}, {"glide_time", 0.045f}, {"osca_wt", 3.0f}, {"osca_semi", -12.0f},
            {"osca_detune", 0.30f}, {"osca_blend", 0.0f}, {"osca_level", 0.90f}, {"macro1", 0.92f},
            {"flt_cutoff", 3400.0f}, {"flt_res", 0.26f}, {"flt_drive", 0.42f}, {"noise_level", 0.07f},
            {"env1_attack", 0.014f}, {"env1_decay", 0.58f}, {"env1_sustain", 0.86f}, {"env1_release", 0.28f},
            {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.50f}, {"fx_reverb_mix", 0.14f}
        });
    pushPreset(list, Model_MagneOM1, "Bass", "Analog Saw Tape 06 Bass",
        "Gritty saturated cassette synth bass (Sound Tape 06 pitched -12st) pushing Type-I IEC ferric tape into warm crunch.",
        { "FSVC PAD", "OXIDE DRV", "HEAD TONE", "WOW" }, {
            {"poly_mode", 1.0f}, {"glide_time", 0.04f}, {"osca_wt", 5.0f}, {"osca_semi", -12.0f},
            {"osca_detune", 0.22f}, {"osca_blend", 0.0f}, {"osca_level", 0.92f}, {"macro1", 0.92f},
            {"flt_cutoff", 3800.0f}, {"flt_res", 0.24f}, {"flt_drive", 0.52f}, {"noise_level", 0.06f},
            {"env1_attack", 0.008f}, {"env1_decay", 0.48f}, {"env1_sustain", 0.80f}, {"env1_release", 0.22f},
            {"fx_reverb_on", 0.0f}
        });
    pushPreset(list, Model_MagneOM1, "Bass", "Radio Static Sub Ghost",
        "Experimental OM-1 bass blending -12st cassette synth tape with ghostly AM radio heterodyne dust (#13 crossfade).",
        { "TAPE/RAD", "RADIO DIAL", "OXIDE", "WOW" }, {
            {"poly_mode", 1.0f}, {"glide_time", 0.05f}, {"osca_wt", 5.0f}, {"osca_semi", -12.0f},
            {"osca_detune", 0.28f}, {"osca_blend", 0.24f}, {"oscb_wt_pos", 0.34f}, {"flt2_on", 0.0f},
            {"osca_level", 0.90f}, {"macro1", 0.90f}, {"flt_cutoff", 3200.0f}, {"flt_drive", 0.44f},
            {"env1_attack", 0.012f}, {"env1_decay", 0.55f}, {"env1_sustain", 0.82f}, {"env1_release", 0.26f},
            {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.62f}, {"fx_reverb_mix", 0.16f}
        });
    pushPreset(list, Model_MagneOM1, "Bass", "Staccato Brass Tape Bass",
        "Punchy retro film-score bass using OM-1 Sound Tape 02 Brass in Staccato FSVC mode with tight capstan inertia.",
        { "FSVC PAD", "HEAD TONE", "OXIDE", "WOW" }, {
            {"poly_mode", 1.0f}, {"glide_time", 0.03f}, {"osca_wt", 1.0f}, {"osca_semi", -12.0f},
            {"osca_detune", 0.20f}, {"osca_blend", 0.0f}, {"flt_mode", 0.0f}, {"osca_level", 0.90f}, {"macro1", 0.92f},
            {"flt_cutoff", 4600.0f}, {"flt_res", 0.20f}, {"flt_drive", 0.38f}, {"noise_level", 0.05f},
            {"env1_attack", 0.006f}, {"env1_decay", 0.42f}, {"env1_sustain", 0.68f}, {"env1_release", 0.18f},
            {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.48f}, {"fx_reverb_mix", 0.12f}
        });
    // --- KEYS (5) ---
    pushPreset(list, Model_MagneOM1, "Keys", "Sound Tape 01 Flute Keys",
        "THE flagship 2023 Onde Magnetique OM-1 cassette sound: nostalgic Mellotron-like Sound Tape 01 Flute with wow & flutter!",
        { "FSVC PAD", "WOW/FLT", "OXIDE", "HALL" }, {
            {"poly_mode", 0.0f}, {"glide_time", 0.065f}, {"osca_wt", 0.0f}, {"osca_semi", 0.0f},
            {"osca_detune", 0.24f}, {"osca_blend", 0.0f}, {"osca_level", 0.88f}, {"macro1", 0.88f},
            {"flt_cutoff", 8800.0f}, {"flt_res", 0.14f}, {"flt_drive", 0.26f}, {"noise_level", 0.08f},
            {"env1_attack", 0.042f}, {"env1_decay", 0.65f}, {"env1_sustain", 0.88f}, {"env1_release", 0.52f},
            {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.78f}, {"fx_reverb_mix", 0.28f}
        });
    pushPreset(list, Model_MagneOM1, "Keys", "Nostalgia Choir Tape 05",
        "Haunting lo-fi magnetic tape vocal choir (Sound Tape 05) drifting through aged Type-I ferric cassette hiss & hall.",
        { "FSVC PAD", "WOW/FLT", "HISS", "HALL" }, {
            {"poly_mode", 0.0f}, {"glide_time", 0.075f}, {"osca_wt", 4.0f}, {"osca_semi", 0.0f},
            {"osca_detune", 0.34f}, {"osca_blend", 0.0f}, {"osca_level", 0.88f}, {"macro1", 0.88f},
            {"flt_cutoff", 6800.0f}, {"flt_res", 0.16f}, {"flt_drive", 0.32f}, {"noise_level", 0.10f},
            {"env1_attack", 0.085f}, {"env1_decay", 0.90f}, {"env1_sustain", 0.88f}, {"env1_release", 0.82f},
            {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.84f}, {"fx_reverb_mix", 0.36f}
        });
    pushPreset(list, Model_MagneOM1, "Keys", "Boards Cassette Organ 04",
        "Warped vintage reed organ cassette loop (Sound Tape 04) with heavy pinch-roller flutter & dreamy tape saturation.",
        { "FSVC PAD", "WOW/FLT", "OXIDE", "HALL" }, {
            {"poly_mode", 0.0f}, {"glide_time", 0.055f}, {"osca_wt", 3.0f}, {"osca_semi", 0.0f},
            {"osca_detune", 0.42f}, {"osca_blend", 0.0f}, {"osca_level", 0.88f}, {"macro1", 0.88f},
            {"flt_cutoff", 6400.0f}, {"flt_res", 0.18f}, {"flt_drive", 0.36f}, {"noise_level", 0.09f},
            {"env1_attack", 0.025f}, {"env1_decay", 0.72f}, {"env1_sustain", 0.88f}, {"env1_release", 0.58f},
            {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.76f}, {"fx_reverb_mix", 0.30f}
        });
    pushPreset(list, Model_MagneOM1, "Keys", "Tape 07 Electric Piano",
        "Warm indie-bedroom cassette electric keys (Sound Tape 07) with soft azimuth rolloff and intimate room ambiance.",
        { "FSVC PAD", "WOW/FLT", "HEAD TONE", "ROOM" }, {
            {"poly_mode", 0.0f}, {"glide_time", 0.04f}, {"osca_wt", 6.0f}, {"osca_semi", 0.0f},
            {"osca_detune", 0.28f}, {"osca_blend", 0.0f}, {"osca_level", 0.88f}, {"macro1", 0.90f},
            {"flt_cutoff", 7200.0f}, {"flt_res", 0.14f}, {"flt_drive", 0.28f}, {"noise_level", 0.08f},
            {"env1_attack", 0.008f}, {"env1_decay", 0.95f}, {"env1_sustain", 0.62f}, {"env1_release", 0.56f},
            {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.68f}, {"fx_reverb_mix", 0.26f}
        });
    pushPreset(list, Model_MagneOM1, "Keys", "FM Phantom Radio Keys",
        "Experimental OM-1 texture crossfading Sound Tape 08 Shimmer with the built-in stereo FM radio tuner!",
        { "TAPE/RAD", "FM DIAL", "WOW/FLT", "HALL" }, {
            {"poly_mode", 0.0f}, {"glide_time", 0.06f}, {"osca_wt", 7.0f}, {"osca_semi", 0.0f},
            {"osca_detune", 0.30f}, {"osca_blend", 0.32f}, {"oscb_wt_pos", 0.62f}, {"flt2_on", 1.0f},
            {"osca_level", 0.88f}, {"macro1", 0.88f}, {"flt_cutoff", 8200.0f}, {"flt_drive", 0.28f},
            {"env1_attack", 0.065f}, {"env1_decay", 0.95f}, {"env1_sustain", 0.86f}, {"env1_release", 0.78f},
            {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.86f}, {"fx_reverb_mix", 0.38f}
        });
    // --- LEAD (5) ---
    pushPreset(list, Model_MagneOM1, "Lead", "Ribbon Glide Flute Lead",
        "Expressive monophonic OM-1 Sound Tape 01 Flute with smooth DC capstan motor pitch-inertia & 8\" pitch ribbon.",
        { "FSVC PAD", "RIBBON", "WOW/FLT", "HALL" }, {
            {"poly_mode", 2.0f}, {"glide_time", 0.085f}, {"osca_wt", 0.0f}, {"osca_semi", 0.0f},
            {"osca_detune", 0.24f}, {"osca_blend", 0.0f}, {"osca_level", 0.90f}, {"macro1", 0.90f},
            {"flt_cutoff", 9400.0f}, {"flt_res", 0.16f}, {"flt_drive", 0.26f}, {"noise_level", 0.07f},
            {"env1_attack", 0.028f}, {"env1_decay", 0.62f}, {"env1_sustain", 0.88f}, {"env1_release", 0.48f},
            {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.80f}, {"fx_reverb_mix", 0.32f}
        });
    pushPreset(list, Model_MagneOM1, "Lead", "Tape 03 Expressive Cello",
        "Soulful cinematic OM-1 bowed cello tape solo (Sound Tape 03) glowing with warm ferric oxide saturation.",
        { "FSVC PAD", "WOW/FLT", "OXIDE", "HALL" }, {
            {"poly_mode", 2.0f}, {"glide_time", 0.075f}, {"osca_wt", 2.0f}, {"osca_semi", 0.0f},
            {"osca_detune", 0.26f}, {"osca_blend", 0.0f}, {"osca_level", 0.90f}, {"macro1", 0.90f},
            {"flt_cutoff", 7800.0f}, {"flt_res", 0.18f}, {"flt_drive", 0.32f}, {"noise_level", 0.07f},
            {"env1_attack", 0.036f}, {"env1_decay", 0.68f}, {"env1_sustain", 0.88f}, {"env1_release", 0.52f},
            {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.82f}, {"fx_reverb_mix", 0.34f}
        });
    pushPreset(list, Model_MagneOM1, "Lead", "Double-Speed Brass Lead",
        "Crisp bright +12st high-speed capstan brass solo (Sound Tape 02) slicing through indie & dream-pop arrangements.",
        { "FSVC PAD", "OXIDE", "HEAD TONE", "HALL" }, {
            {"poly_mode", 2.0f}, {"glide_time", 0.055f}, {"osca_wt", 1.0f}, {"osca_semi", 12.0f},
            {"osca_detune", 0.22f}, {"osca_blend", 0.0f}, {"osca_level", 0.88f}, {"macro1", 0.90f},
            {"flt_cutoff", 9800.0f}, {"flt_res", 0.16f}, {"flt_drive", 0.34f}, {"noise_level", 0.06f},
            {"env1_attack", 0.018f}, {"env1_decay", 0.58f}, {"env1_sustain", 0.86f}, {"env1_release", 0.42f},
            {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.74f}, {"fx_reverb_mix", 0.28f}
        });
    pushPreset(list, Model_MagneOM1, "Lead", "Tape 06 Saturated Synth Solo",
        "Warped lo-fi analog synth cassette lead (Sound Tape 06) with pronounced capstan wobble and hot ferric drive.",
        { "FSVC PAD", "WOW/FLT", "OXIDE", "DELAY" }, {
            {"poly_mode", 2.0f}, {"glide_time", 0.068f}, {"osca_wt", 5.0f}, {"osca_semi", 0.0f},
            {"osca_detune", 0.38f}, {"osca_blend", 0.0f}, {"osca_level", 0.90f}, {"macro1", 0.90f},
            {"flt_cutoff", 6800.0f}, {"flt_res", 0.20f}, {"flt_drive", 0.46f}, {"noise_level", 0.08f},
            {"env1_attack", 0.014f}, {"env1_decay", 0.58f}, {"env1_sustain", 0.86f}, {"env1_release", 0.40f},
            {"fx_delay_on", 1.0f}, {"fx_delay_mix", 0.24f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.28f}
        });
    pushPreset(list, Model_MagneOM1, "Lead", "AM Shortwave Whistle Lead",
        "Avant-garde Onde Magnetique solo blending Sound Tape 08 with vintage gritty AM shortwave radio tuning!",
        { "TAPE/RAD", "AM DIAL", "WOW/FLT", "HALL" }, {
            {"poly_mode", 2.0f}, {"glide_time", 0.08f}, {"osca_wt", 7.0f}, {"osca_semi", 0.0f},
            {"osca_detune", 0.32f}, {"osca_blend", 0.28f}, {"oscb_wt_pos", 0.48f}, {"flt2_on", 0.0f},
            {"osca_level", 0.88f}, {"macro1", 0.90f}, {"flt_cutoff", 5600.0f}, {"flt_drive", 0.36f},
            {"env1_attack", 0.024f}, {"env1_decay", 0.65f}, {"env1_sustain", 0.86f}, {"env1_release", 0.52f},
            {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.84f}, {"fx_reverb_mix", 0.34f}
        });

    // =========================================================================
    // 29. SUB STATION II (Novation Bass Station II Swifty — Classic + Acid Diode + AFX!)
    //     5 Bass + 5 Keys + 5 Lead
    // =========================================================================
    // --- BASS (5) ---
    pushPreset(list, Model_SubStationII, "Bass", "Swifty UK Sub-Bass",
        "THE flagship Novation Bass Station II Swifty punchy UK club bass: dual DCO saw/square + Sine Sub + Pre-Overdrive!",
        { "CUTOFF", "OVERDRV", "SUB OSC", "MOD ENV" }, {
            {"poly_mode", 1.0f}, {"glide_time", 0.032f}, {"osca_wt", 2.0f}, {"osca_oct", -1.0f},
            {"oscb_wt", 3.0f}, {"oscb_oct", -1.0f}, {"oscb_fine", 9.0f}, {"sub_on", 1.0f}, {"sub_shape", 0.0f}, {"sub_level", 0.74f},
            {"flt_mode", 1.0f}, {"flt_cutoff", 540.0f}, {"flt_res", 0.28f}, {"flt_drive", 0.36f}, {"flt_fat", 0.18f},
            {"env1_attack", 0.002f}, {"env1_decay", 0.42f}, {"env1_sustain", 0.76f}, {"env1_release", 0.14f},
            {"env2_attack", 0.002f}, {"env2_decay", 0.26f}, {"env2_sustain", 0.14f}, {"mod1_amt", 0.64f}
        });
    pushPreset(list, Model_SubStationII, "Bass", "Acid 24dB Diode Squelch",
        "Screaming Novation BSII 24dB Acid Diode Ladder bass (flt_mode=6) with v4.14 Glide Divergence, Distortion & VCA Limiter!",
        { "ACID CUT", "RES", "DISTORT", "MOD ENV" }, {
            {"poly_mode", 2.0f}, {"glide_time", 0.068f}, {"osca_detune", 0.36f}, {"osca_wt", 2.0f}, {"osca_oct", -1.0f},
            {"oscb_wt", 2.0f}, {"oscb_oct", -1.0f}, {"oscb_level", 0.38f}, {"sub_on", 1.0f}, {"sub_shape", 0.0f}, {"sub_level", 0.48f},
            {"flt_mode", 6.0f}, {"flt_cutoff", 360.0f}, {"flt_res", 0.68f}, {"flt_drive", 0.42f}, {"flt_fat", 0.42f}, {"flt2_drive", 0.25f},
            {"env1_attack", 0.002f}, {"env1_decay", 0.30f}, {"env1_sustain", 0.42f}, {"env1_release", 0.12f},
            {"env2_attack", 0.002f}, {"env2_decay", 0.22f}, {"env2_sustain", 0.08f}, {"mod1_amt", 0.72f}
        });
    pushPreset(list, Model_SubStationII, "Bass", "AFX Per-Key Glitch Bass",
        "Signature Firmware v4.14 Aphex Twin AFX Mode bass (sub_direct=1) + Envelope Retrigger Loop (r-1) for evolving per-key grit!",
        { "CUTOFF", "AFX MOD", "OSC FM", "DISTORT" }, {
            {"poly_mode", 1.0f}, {"lfo3_mode", 1.0f}, {"glide_time", 0.02f}, {"osca_wt", 3.0f}, {"osca_oct", -1.0f},
            {"oscb_wt", 2.0f}, {"oscb_oct", -1.0f}, {"oscb_warp_amt", 0.24f}, {"sub_on", 1.0f}, {"sub_direct", 1.0f}, {"sub_level", 0.66f},
            {"flt_mode", 1.0f}, {"flt_cutoff", 620.0f}, {"flt_res", 0.44f}, {"flt_drive", 0.46f}, {"flt_fat", 0.34f},
            {"env1_attack", 0.002f}, {"env1_decay", 0.34f}, {"env1_sustain", 0.56f}, {"env1_release", 0.14f},
            {"env2_attack", 0.002f}, {"env2_decay", 0.20f}, {"env2_sustain", 0.10f}, {"mod1_amt", 0.66f}
        });
    pushPreset(list, Model_SubStationII, "Bass", "Osc Filter-Mod Wobble",
        "Heavy UK dubstep/DnB Bass Station II growl driving audio-rate OSC 2 -> Filter FM + LFO 2 wobble + Sine Sub.",
        { "CUTOFF", "LFO2->FLT", "OSC FM", "OVERDRV" }, {
            {"poly_mode", 1.0f}, {"glide_time", 0.045f}, {"osca_wt", 2.0f}, {"osca_oct", -1.0f},
            {"oscb_wt", 3.0f}, {"oscb_oct", -1.0f}, {"oscb_warp_amt", 0.38f}, {"sub_on", 1.0f}, {"sub_shape", 0.0f}, {"sub_level", 0.72f},
            {"flt_mode", 1.0f}, {"flt_cutoff", 480.0f}, {"flt_res", 0.40f}, {"flt_drive", 0.54f}, {"flt_fat", 0.38f},
            {"lfo2_rate", 3.6f}, {"mod2_amt", 0.46f}, {"mod1_amt", 0.32f},
            {"env1_attack", 0.003f}, {"env1_decay", 0.55f}, {"env1_sustain", 0.84f}, {"env1_release", 0.16f}
        });
    pushPreset(list, Model_SubStationII, "Bass", "Classic 12dB Funk Pluck",
        "Punchy 1993 original Bass Station 12dB Classic Lowpass funk bass with snappy resonant bite and zero mud.",
        { "LP12 CUT", "RES", "MOD ENV", "SUB" }, {
            {"poly_mode", 1.0f}, {"osca_wt", 2.0f}, {"osca_oct", -1.0f}, {"oscb_wt", 1.0f}, {"oscb_oct", -1.0f},
            {"sub_on", 1.0f}, {"sub_shape", 0.0f}, {"sub_level", 0.58f},
            {"flt_mode", 0.0f}, {"flt_cutoff", 620.0f}, {"flt_res", 0.38f}, {"flt_drive", 0.30f}, {"flt_fat", 0.12f},
            {"env1_attack", 0.002f}, {"env1_decay", 0.32f}, {"env1_sustain", 0.38f}, {"env1_release", 0.12f},
            {"env2_attack", 0.002f}, {"env2_decay", 0.18f}, {"env2_sustain", 0.08f}, {"mod1_amt", 0.68f}
        });
    // --- KEYS (5) ---
    pushPreset(list, Model_SubStationII, "Keys", "Swifty Paraphonic Chords",
        "Warm modern UK electronica Bass Station II poly/paraphonic saw/pulse chords with Classic 12dB filter & subtle chorus.",
        { "LP12 CUT", "PW", "OVERDRV", "CHORUS" }, {
            {"poly_mode", 0.0f}, {"osca_wt", 2.0f}, {"osca_oct", 0.0f}, {"oscb_wt", 3.0f}, {"oscb_oct", 0.0f},
            {"oscb_fine", 11.0f}, {"sub_on", 0.0f},
            {"flt_mode", 0.0f}, {"flt_cutoff", 1650.0f}, {"flt_res", 0.24f}, {"flt_drive", 0.26f}, {"flt_fat", 0.10f},
            {"env1_attack", 0.008f}, {"env1_decay", 0.72f}, {"env1_sustain", 0.62f}, {"env1_release", 0.44f},
            {"env2_attack", 0.008f}, {"env2_decay", 0.42f}, {"env2_sustain", 0.24f}, {"mod1_amt", 0.48f},
            {"fx_chorus_on", 1.0f}, {"fx_chorus_mix", 0.26f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.24f}
        });
    pushPreset(list, Model_SubStationII, "Keys", "Warm Analog Organ BSII",
        "Soulful UK house & garage Bass Station II organ chords layering Sine + Triangle + +12st Pulse with crisp decay.",
        { "CUTOFF", "OVERDRV", "CHORUS", "HALL" }, {
            {"poly_mode", 0.0f}, {"osca_wt", 1.0f}, {"osca_oct", 0.0f}, {"oscb_wt", 3.0f}, {"oscb_oct", 1.0f},
            {"oscb_level", 0.44f}, {"sub_on", 1.0f}, {"sub_shape", 0.0f}, {"sub_level", 0.42f},
            {"flt_mode", 1.0f}, {"flt_cutoff", 2200.0f}, {"flt_res", 0.18f}, {"flt_drive", 0.28f},
            {"env1_attack", 0.004f}, {"env1_decay", 0.65f}, {"env1_sustain", 0.76f}, {"env1_release", 0.30f},
            {"env2_attack", 0.003f}, {"env2_decay", 0.32f}, {"env2_sustain", 0.32f}, {"mod1_amt", 0.34f},
            {"fx_chorus_on", 1.0f}, {"fx_chorus_mix", 0.24f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.22f}
        });
    pushPreset(list, Model_SubStationII, "Keys", "Ring-Mod Glass Pluck",
        "Sparkling IDM/Aphex-inspired Bass Station II metallic bell keys using Mixer Ring Mod (OSC 1 x OSC 2) & echo.",
        { "RING MOD", "CUTOFF", "DELAY", "HALL" }, {
            {"poly_mode", 0.0f}, {"osca_wt", 0.0f}, {"osca_oct", 0.0f}, {"oscb_wt", 1.0f}, {"oscb_oct", 0.0f},
            {"oscb_semi", 7.0f}, {"osca_warp_amt", 0.62f}, {"sub_on", 0.0f},
            {"flt_mode", 0.0f}, {"flt_cutoff", 3200.0f}, {"flt_res", 0.22f}, {"flt_drive", 0.20f},
            {"env1_attack", 0.003f}, {"env1_decay", 0.85f}, {"env1_sustain", 0.14f}, {"env1_release", 0.65f},
            {"env2_attack", 0.002f}, {"env2_decay", 0.38f}, {"env2_sustain", 0.10f}, {"mod1_amt", 0.44f},
            {"fx_delay_on", 1.0f}, {"fx_delay_mix", 0.26f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.30f}
        });
    pushPreset(list, Model_SubStationII, "Keys", "Acid Techno Stab Chords",
        "Warehouse rave 24dB Acid Diode chord stabs with snappy Mod Env filter punch & dub stereo delay.",
        { "ACID CUT", "RES", "MOD ENV", "DELAY" }, {
            {"poly_mode", 0.0f}, {"osca_wt", 2.0f}, {"osca_oct", 0.0f}, {"oscb_wt", 2.0f}, {"oscb_oct", 0.0f},
            {"oscb_semi", 7.0f}, {"sub_on", 0.0f},
            {"flt_mode", 6.0f}, {"flt_cutoff", 820.0f}, {"flt_res", 0.54f}, {"flt_drive", 0.40f}, {"flt_fat", 0.28f},
            {"env1_attack", 0.003f}, {"env1_decay", 0.38f}, {"env1_sustain", 0.22f}, {"env1_release", 0.26f},
            {"env2_attack", 0.002f}, {"env2_decay", 0.24f}, {"env2_sustain", 0.08f}, {"mod1_amt", 0.66f},
            {"fx_delay_on", 1.0f}, {"fx_delay_mix", 0.28f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.20f}
        });
    pushPreset(list, Model_SubStationII, "Keys", "Bandpass Lo-Fi Poly Pad",
        "Creamy analog 12dB Bandpass pad (flt_mode=2) with slow LFO 2 cutoff drift and lush stereo chorus/reverb.",
        { "BP CUT", "RES", "LFO2", "HALL" }, {
            {"poly_mode", 0.0f}, {"osca_wt", 2.0f}, {"osca_oct", 0.0f}, {"oscb_wt", 3.0f}, {"oscb_oct", 0.0f},
            {"oscb_fine", 12.0f}, {"sub_on", 0.0f},
            {"flt_mode", 2.0f}, {"flt_cutoff", 1450.0f}, {"flt_res", 0.34f}, {"flt_drive", 0.24f},
            {"lfo2_rate", 0.45f}, {"mod2_amt", 0.28f}, {"mod1_amt", 0.34f},
            {"env1_attack", 0.095f}, {"env1_decay", 1.25f}, {"env1_sustain", 0.82f}, {"env1_release", 1.05f},
            {"fx_chorus_on", 1.0f}, {"fx_chorus_mix", 0.32f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.34f}
        });
    // --- LEAD (5) ---
    pushPreset(list, Model_SubStationII, "Lead", "Hard Sync 1-2 Screamer",
        "Cutting Novation Bass Station II Hard-Sync (SYNC 1-2) lead with Mod Env -> Pitch sweep & gritty analog distortion!",
        { "CUTOFF", "ENV->PTCH", "OVERDRV", "DISTORT" }, {
            {"poly_mode", 2.0f}, {"glide_time", 0.048f}, {"osca_wt", 2.0f}, {"osca_oct", 0.0f}, {"osca_warp_mode", 1.0f},
            {"oscb_wt", 2.0f}, {"oscb_oct", 0.0f}, {"oscb_semi", 7.0f}, {"sub_on", 0.0f},
            {"flt_mode", 1.0f}, {"flt_cutoff", 2600.0f}, {"flt_res", 0.34f}, {"flt_drive", 0.44f}, {"flt_fat", 0.36f},
            {"env1_attack", 0.004f}, {"env1_decay", 0.58f}, {"env1_sustain", 0.86f}, {"env1_release", 0.30f},
            {"env2_attack", 0.006f}, {"env2_decay", 0.38f}, {"env2_sustain", 0.24f}, {"mod1_amt", 0.48f}, {"mod4_amt", 0.36f},
            {"fx_delay_on", 1.0f}, {"fx_delay_mix", 0.22f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.20f}
        });
    pushPreset(list, Model_SubStationII, "Lead", "Swifty Acid 303 Lead",
        "High-register 24dB Acid Diode solo line with slippery legato glide, biting resonance & dub stereo echo.",
        { "ACID CUT", "RES", "DISTORT", "DELAY" }, {
            {"poly_mode", 2.0f}, {"glide_time", 0.065f}, {"osca_wt", 2.0f}, {"osca_oct", 0.0f},
            {"oscb_wt", 3.0f}, {"oscb_oct", 0.0f}, {"oscb_level", 0.42f}, {"sub_on", 0.0f},
            {"flt_mode", 6.0f}, {"flt_cutoff", 1250.0f}, {"flt_res", 0.62f}, {"flt_drive", 0.40f}, {"flt_fat", 0.34f},
            {"env1_attack", 0.003f}, {"env1_decay", 0.48f}, {"env1_sustain", 0.78f}, {"env1_release", 0.26f},
            {"env2_attack", 0.003f}, {"env2_decay", 0.30f}, {"env2_sustain", 0.16f}, {"mod1_amt", 0.64f},
            {"fx_delay_on", 1.0f}, {"fx_delay_mix", 0.26f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.22f}
        });
    pushPreset(list, Model_SubStationII, "Lead", "UK Garage Square Lead",
        "Crisp classic 2-step & UK bassline BSII hollow square+triangle lead with snappy glide and warm Classic 24dB.",
        { "CUTOFF", "PW", "GLIDE", "DELAY" }, {
            {"poly_mode", 2.0f}, {"glide_time", 0.055f}, {"osca_wt", 3.0f}, {"osca_oct", 0.0f}, {"osca_wt_pos", 0.46f},
            {"oscb_wt", 1.0f}, {"oscb_oct", 0.0f}, {"oscb_level", 0.56f}, {"sub_on", 1.0f}, {"sub_level", 0.34f},
            {"flt_mode", 1.0f}, {"flt_cutoff", 2200.0f}, {"flt_res", 0.26f}, {"flt_drive", 0.32f}, {"flt_fat", 0.14f},
            {"env1_attack", 0.004f}, {"env1_decay", 0.52f}, {"env1_sustain", 0.84f}, {"env1_release", 0.26f},
            {"env2_attack", 0.004f}, {"env2_decay", 0.34f}, {"env2_sustain", 0.30f}, {"mod1_amt", 0.44f},
            {"fx_delay_on", 1.0f}, {"fx_delay_mix", 0.22f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.20f}
        });
    pushPreset(list, Model_SubStationII, "Lead", "Distorted Cyber Ring Lead",
        "Gritty cyberpunk Novation BSII lead combining Mixer Ring Mod, Audio-Rate Osc Filter Mod & hot post Distortion.",
        { "RING MOD", "OSC FM", "DISTORT", "CUTOFF" }, {
            {"poly_mode", 2.0f}, {"glide_time", 0.042f}, {"osca_wt", 2.0f}, {"osca_oct", 0.0f}, {"osca_warp_amt", 0.48f},
            {"oscb_wt", 3.0f}, {"oscb_oct", 0.0f}, {"oscb_semi", 7.0f}, {"oscb_warp_amt", 0.30f}, {"sub_on", 0.0f},
            {"flt_mode", 1.0f}, {"flt_cutoff", 2400.0f}, {"flt_res", 0.38f}, {"flt_drive", 0.48f}, {"flt_fat", 0.46f},
            {"env1_attack", 0.004f}, {"env1_decay", 0.55f}, {"env1_sustain", 0.84f}, {"env1_release", 0.28f},
            {"env2_attack", 0.006f}, {"env2_decay", 0.36f}, {"env2_sustain", 0.28f}, {"mod1_amt", 0.50f},
            {"fx_delay_on", 1.0f}, {"fx_delay_mix", 0.22f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.22f}
        });
    pushPreset(list, Model_SubStationII, "Lead", "AFX Melodic Sequence Lead",
        "Playful evolving Aphex Twin AFX-Mode solo lead where every pitch unlocks a slightly different filter/drive nuance!",
        { "CUTOFF", "AFX MOD", "RES", "DELAY" }, {
            {"poly_mode", 2.0f}, {"glide_time", 0.045f}, {"osca_wt", 2.0f}, {"osca_oct", 0.0f},
            {"oscb_wt", 3.0f}, {"oscb_oct", 0.0f}, {"oscb_fine", 10.0f}, {"sub_on", 1.0f}, {"sub_direct", 1.0f}, {"sub_level", 0.30f},
            {"flt_mode", 0.0f}, {"flt_cutoff", 1950.0f}, {"flt_res", 0.42f}, {"flt_drive", 0.34f}, {"flt_fat", 0.22f},
            {"env1_attack", 0.004f}, {"env1_decay", 0.52f}, {"env1_sustain", 0.80f}, {"env1_release", 0.28f},
            {"env2_attack", 0.004f}, {"env2_decay", 0.34f}, {"env2_sustain", 0.24f}, {"mod1_amt", 0.52f},
            {"fx_delay_on", 1.0f}, {"fx_delay_mix", 0.26f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.24f}
        });

    // =========================================================================
    // 30. PUTNEY VCS3 (1969 EMS VCS 3 — 16x16 Matrix + 18dB/24dB Diode Ladder + Trapezoid + Spring!)
    //     5 Bass + 5 Keys + 5 Lead
    // =========================================================================
    // --- BASS (5) ---
    pushPreset(list, Model_PutneyVCS3, "Bass", "On The Run Putney Bass",
        "Iconic 1973 Pink Floyd Dark Side of the Moon EMS VCS 3 18dB Mk1 diode-ladder bass with crisp Trapezoid bite!",
        { "DIODE CUT", "RESPONSE", "TRAP->FLT", "SPRING" }, {
            {"poly_mode", 1.0f}, {"osca_wt", 0.0f}, {"osca_oct", -1.0f}, {"oscb_oct", -1.0f}, {"sub_oct", -1.0f},
            {"osca_blend", 0.84f}, {"osca_level", 0.88f}, {"oscb_level", 0.72f}, {"sub_direct", 0.0f}, {"sub_level", 0.56f},
            {"flt2_on", 0.0f}, {"flt_cutoff", 680.0f}, {"flt_res", 0.52f}, {"flt_drive", 0.48f}, {"flt_fat", 0.14f},
            {"env1_attack", 0.004f}, {"env1_decay", 0.36f}, {"env1_sustain", 0.58f}, {"env1_release", 0.18f},
            {"mod1_amt", 0.68f}
        });
    pushPreset(list, Model_PutneyVCS3, "Bass", "Mk2 24dB Diode Sub Bass",
        "Deep British analog sub bass engaging the tighter 24dB Mk2 4-Pole Diode Ladder (flt2_on=1) & 3-VCO stack.",
        { "MK2 CUT", "RESPONSE", "DRIVE", "CH1 TONE" }, {
            {"poly_mode", 1.0f}, {"osca_wt", 0.0f}, {"osca_oct", -1.0f}, {"oscb_oct", -1.0f}, {"sub_oct", -1.0f},
            {"osca_blend", 0.74f}, {"osca_level", 0.88f}, {"oscb_level", 0.70f}, {"sub_direct", 0.0f}, {"sub_level", 0.64f},
            {"flt2_on", 1.0f}, {"flt_cutoff", 560.0f}, {"flt_res", 0.42f}, {"flt_drive", 0.52f}, {"flt_fat", 0.10f},
            {"env1_attack", 0.003f}, {"env1_decay", 0.42f}, {"env1_sustain", 0.66f}, {"env1_release", 0.18f},
            {"mod1_amt", 0.64f}
        });
    pushPreset(list, Model_PutneyVCS3, "Bass", "Ring-Mod Industrial Bass",
        "Snarling 1970s Krautrock/industrial EMS VCS 3 bass patching OSC 1 x OSC 2 into the 4-quadrant Diode Ring Modulator!",
        { "RING MOD", "DIODE CUT", "RESPONSE", "DRIVE" }, {
            {"poly_mode", 1.0f}, {"osca_wt", 2.0f}, {"osca_oct", -1.0f}, {"oscb_oct", -1.0f}, {"oscb_semi", 0.0f},
            {"osca_warp_amt", 0.62f}, {"osca_level", 0.84f}, {"oscb_level", 0.74f}, {"sub_direct", 0.0f}, {"sub_level", 0.54f},
            {"flt2_on", 0.0f}, {"flt_cutoff", 780.0f}, {"flt_res", 0.50f}, {"flt_drive", 0.56f}, {"flt_fat", 0.16f},
            {"env1_attack", 0.004f}, {"env1_decay", 0.38f}, {"env1_sustain", 0.60f}, {"env1_release", 0.18f},
            {"mod1_amt", 0.62f}
        });
    pushPreset(list, Model_PutneyVCS3, "Bass", "Spring Dub Putney Bass",
        "Psych-dub EMS VCS 3 low-end saw/triangle bass splashing into the built-in Putney 3-Spring Reverberation tank.",
        { "DIODE CUT", "SPRING", "RESPONSE", "DRIVE" }, {
            {"poly_mode", 1.0f}, {"osca_wt", 0.0f}, {"osca_oct", -1.0f}, {"oscb_oct", -1.0f}, {"sub_oct", -1.0f},
            {"osca_blend", 0.66f}, {"osca_level", 0.86f}, {"oscb_level", 0.66f}, {"sub_direct", 0.0f}, {"sub_level", 0.60f},
            {"flt2_on", 0.0f}, {"flt_cutoff", 620.0f}, {"flt_res", 0.44f}, {"flt_drive", 0.46f}, {"flt_fat", 0.42f},
            {"env1_attack", 0.005f}, {"env1_decay", 0.44f}, {"env1_sustain", 0.64f}, {"env1_release", 0.22f},
            {"mod1_amt", 0.56f}
        });
    pushPreset(list, Model_PutneyVCS3, "Bass", "Cyclic Trapezoid Pulse Bass",
        "Self-pulsing 1971 BBC Radiophonic VCS 3 bass engaging auto-repeating Cyclic Trapezoid Shaper (flt2_parallel=1)!",
        { "DIODE CUT", "TRAP DEC", "RESPONSE", "SPRING" }, {
            {"poly_mode", 1.0f}, {"osca_wt", 1.0f}, {"osca_oct", -1.0f}, {"oscb_oct", -1.0f}, {"sub_oct", -1.0f},
            {"osca_blend", 0.82f}, {"osca_level", 0.88f}, {"oscb_level", 0.68f}, {"sub_direct", 0.0f}, {"sub_level", 0.58f},
            {"flt2_on", 0.0f}, {"flt2_parallel", 1.0f}, {"flt_cutoff", 720.0f}, {"flt_res", 0.56f}, {"flt_drive", 0.48f}, {"flt_fat", 0.22f},
            {"env1_attack", 0.004f}, {"env1_decay", 0.24f}, {"env1_sustain", 0.42f}, {"env1_release", 0.20f},
            {"mod1_amt", 0.70f}
        });
    // --- KEYS (5) ---
    pushPreset(list, Model_PutneyVCS3, "Keys", "Oxygene Putney Spring Pad",
        "Jean-Michel Jarre 1976 Oxygene-inspired polyphonic EMS VCS 3 diode-ladder chords drenched in warm spring reverb.",
        { "DIODE CUT", "SPRING", "STICK Y", "OSC3 LFO" }, {
            {"poly_mode", 0.0f}, {"osca_wt", 0.0f}, {"osca_blend", 0.72f}, {"osca_level", 0.80f},
            {"oscb_level", 0.68f}, {"oscb_fine", 12.0f}, {"sub_direct", 1.0f}, {"lfo1_rate", 0.55f}, {"mod2_amt", 0.24f},
            {"flt2_on", 0.0f}, {"flt_cutoff", 1650.0f}, {"flt_res", 0.40f}, {"flt_drive", 0.34f}, {"flt_fat", 0.48f},
            {"env1_attack", 0.085f}, {"env1_decay", 1.10f}, {"env1_sustain", 0.84f}, {"env1_release", 0.95f},
            {"mod1_amt", 0.46f}
        });
    pushPreset(list, Model_PutneyVCS3, "Keys", "Radiophonic Ring Chimes",
        "Delia Derbyshire / BBC Radiophonic Workshop glass bell keys via VCS 3 Diode Ring Modulator & splashing spring tank.",
        { "RING MOD", "DIODE CUT", "SPRING", "STICK Y" }, {
            {"poly_mode", 0.0f}, {"osca_wt", 2.0f}, {"osca_blend", 0.35f}, {"osca_warp_amt", 0.68f},
            {"osca_level", 0.82f}, {"oscb_semi", 7.0f}, {"oscb_level", 0.72f}, {"sub_direct", 0.0f}, {"sub_level", 0.24f},
            {"flt2_on", 0.0f}, {"flt_cutoff", 2600.0f}, {"flt_res", 0.36f}, {"flt_drive", 0.30f}, {"flt_fat", 0.52f},
            {"env1_attack", 0.004f}, {"env1_decay", 0.82f}, {"env1_sustain", 0.18f}, {"env1_release", 0.72f},
            {"mod1_amt", 0.48f}
        });
    pushPreset(list, Model_PutneyVCS3, "Keys", "Won't Get Fooled Organ",
        "1971 The Who-inspired vintage British organ-pad routed through Putney Mk1 diode ladder & stereo CH1/CH2 output tilt.",
        { "DIODE CUT", "CH1 TONE", "CH2 TONE", "SPRING" }, {
            {"poly_mode", 0.0f}, {"osca_wt", 0.0f}, {"osca_blend", 0.58f}, {"osca_level", 0.84f},
            {"oscb_semi", 12.0f}, {"oscb_level", 0.54f}, {"sub_direct", 0.0f}, {"sub_level", 0.44f},
            {"flt2_on", 0.0f}, {"flt_cutoff", 2200.0f}, {"flt_res", 0.34f}, {"flt_drive", 0.42f}, {"flt_fat", 0.34f},
            {"env1_attack", 0.008f}, {"env1_decay", 0.65f}, {"env1_sustain", 0.86f}, {"env1_release", 0.38f},
            {"mod1_amt", 0.34f}
        });
    pushPreset(list, Model_PutneyVCS3, "Keys", "X-Fade Stereo Matrix Keys",
        "Authentic 1970 EMS Manual Specimen Route #1 (X-FADE: Inverted Trapezoid -> Out Ch.2) for living stereo keys!",
        { "DIODE CUT", "X-FADE", "SPRING", "RESPONSE" }, {
            {"poly_mode", 0.0f}, {"osca_wt", 3.0f}, {"flt_mode", 1.0f}, {"osca_blend", 0.68f}, {"osca_level", 0.82f},
            {"oscb_level", 0.70f}, {"oscb_fine", 9.0f}, {"sub_direct", 0.0f}, {"sub_level", 0.36f},
            {"flt2_on", 0.0f}, {"flt_cutoff", 1950.0f}, {"flt_res", 0.38f}, {"flt_drive", 0.36f}, {"flt_fat", 0.42f},
            {"env1_attack", 0.014f}, {"env1_decay", 0.88f}, {"env1_sustain", 0.68f}, {"env1_release", 0.64f},
            {"mod1_amt", 0.50f}
        });
    pushPreset(list, Model_PutneyVCS3, "Keys", "Staircase Modular Pluck",
        "Playful retro British modular keys using EMS Specimen Route #4 (Osc2+3 Staircase CV) & warm diode squelch.",
        { "DIODE CUT", "STAIRS", "RESPONSE", "SPRING" }, {
            {"poly_mode", 0.0f}, {"osca_wt", 4.0f}, {"flt_mode", 4.0f}, {"osca_blend", 0.74f}, {"osca_level", 0.82f},
            {"oscb_level", 0.64f}, {"sub_direct", 1.0f}, {"lfo1_rate", 5.8f}, {"mod2_amt", 0.34f},
            {"flt2_on", 0.0f}, {"flt_cutoff", 1650.0f}, {"flt_res", 0.48f}, {"flt_drive", 0.38f}, {"flt_fat", 0.38f},
            {"env1_attack", 0.005f}, {"env1_decay", 0.62f}, {"env1_sustain", 0.34f}, {"env1_release", 0.48f},
            {"mod1_amt", 0.54f}
        });
    // --- LEAD (5) ---
    pushPreset(list, Model_PutneyVCS3, "Lead", "Brian Eno Putney Lead",
        "Classic 1973 Roxy Music / Brian Eno screaming EMS VCS 3 vernier-oscillator lead with 18dB diode resonance & spring.",
        { "DIODE CUT", "RESPONSE", "SPRING", "STICK Y" }, {
            {"poly_mode", 1.0f}, {"osca_wt", 0.0f}, {"osca_blend", 0.86f}, {"osca_level", 0.86f},
            {"oscb_level", 0.72f}, {"oscb_fine", 10.0f}, {"sub_direct", 0.0f}, {"sub_level", 0.48f},
            {"flt2_on", 0.0f}, {"flt_cutoff", 1850.0f}, {"flt_res", 0.54f}, {"flt_drive", 0.48f}, {"flt_fat", 0.32f},
            {"env1_attack", 0.008f}, {"env1_decay", 0.58f}, {"env1_sustain", 0.84f}, {"env1_release", 0.36f},
            {"mod1_amt", 0.60f}
        });
    pushPreset(list, Model_PutneyVCS3, "Lead", "Oxygene Singing Theremin",
        "Ethereal high-resonance self-singing Putney diode-ladder solo with OSC 3 vibrato and cavernous 3-spring tank.",
        { "DIODE CUT", "RESPONSE", "VIBRATO", "SPRING" }, {
            {"poly_mode", 2.0f}, {"glide_time", 0.08f}, {"osca_wt", 0.0f}, {"osca_blend", 0.36f}, {"osca_level", 0.82f},
            {"oscb_level", 0.46f}, {"sub_direct", 1.0f}, {"lfo1_rate", 5.4f}, {"mod3_amt", 0.16f},
            {"flt2_on", 0.0f}, {"flt_cutoff", 2200.0f}, {"flt_res", 0.68f}, {"flt_drive", 0.32f}, {"flt_fat", 0.52f},
            {"env1_attack", 0.022f}, {"env1_decay", 0.65f}, {"env1_sustain", 0.88f}, {"env1_release", 0.48f},
            {"mod1_amt", 0.42f}
        });
    pushPreset(list, Model_PutneyVCS3, "Lead", "OSC 2 -> OSC 1 Matrix FM",
        "Cutting British modular FM lead pinning OSC 2 audio-rate FM into OSC 1 (mod4) through warm 24dB Mk2 diode ladder!",
        { "OSC2 FM", "MK2 CUT", "RESPONSE", "SPRING" }, {
            {"poly_mode", 1.0f}, {"osca_wt", 5.0f}, {"osca_blend", 0.78f}, {"osca_level", 0.86f},
            {"oscb_semi", 7.0f}, {"oscb_level", 0.66f}, {"mod4_amt", 0.44f}, {"sub_direct", 0.0f}, {"sub_level", 0.36f},
            {"flt2_on", 1.0f}, {"flt_cutoff", 2400.0f}, {"flt_res", 0.48f}, {"flt_drive", 0.46f}, {"flt_fat", 0.30f},
            {"env1_attack", 0.006f}, {"env1_decay", 0.54f}, {"env1_sustain", 0.84f}, {"env1_release", 0.34f},
            {"mod1_amt", 0.56f}
        });
    pushPreset(list, Model_PutneyVCS3, "Lead", "Joystick Sci-Fi Siren Lead",
        "Expressive EMS VCS 3 joystick-controlled experimental lead with Bow Ring Mod & lush Putney spring shimmer.",
        { "STICK X", "STICK Y", "RING MOD", "SPRING" }, {
            {"poly_mode", 2.0f}, {"glide_time", 0.06f}, {"osca_wt", 6.0f}, {"flt_mode", 3.0f}, {"osca_warp_amt", 0.48f},
            {"osca_level", 0.84f}, {"oscb_level", 0.70f}, {"sub_direct", 1.0f}, {"lfo1_rate", 4.6f}, {"mod2_amt", 0.20f},
            {"flt2_on", 0.0f}, {"flt_cutoff", 2100.0f}, {"flt_res", 0.52f}, {"flt_drive", 0.44f}, {"flt_fat", 0.44f},
            {"env1_attack", 0.012f}, {"env1_decay", 0.60f}, {"env1_sustain", 0.86f}, {"env1_release", 0.42f},
            {"mod1_amt", 0.52f}
        });
    pushPreset(list, Model_PutneyVCS3, "Lead", "Noise-FM Gritty Modular Solo",
        "Raw psychedelic VCS 3 lead pinning White Noise into Filter Cutoff FM (mod5) for vintage analog grit & edge.",
        { "NOISE FM", "DIODE CUT", "RESPONSE", "SPRING" }, {
            {"poly_mode", 1.0f}, {"osca_wt", 7.0f}, {"osca_blend", 0.88f}, {"osca_level", 0.86f},
            {"oscb_level", 0.70f}, {"noise_level", 0.14f}, {"mod5_amt", 0.34f}, {"sub_direct", 0.0f}, {"sub_level", 0.42f},
            {"flt2_on", 0.0f}, {"flt_cutoff", 1950.0f}, {"flt_res", 0.50f}, {"flt_drive", 0.54f}, {"flt_fat", 0.28f},
            {"env1_attack", 0.005f}, {"env1_decay", 0.52f}, {"env1_sustain", 0.84f}, {"env1_release", 0.32f},
            {"mod1_amt", 0.58f}
        });

    // =========================================================================
    // 31. CHROMA PLANE (KOMA Elektronik x Passepartout Duo — 10-Coil Electromagnetic Synth!)
    //     Keep osca_level >= 0.72, env1_attack <= 0.12f, pickups near active coils!
    //     5 Bass + 5 Keys + 5 Lead
    // =========================================================================
    // --- BASS (5) ---
    pushPreset(list, Model_ChromaPlane, "Bass", "Row-1 Electromagnetic Sub",
        "Deep KOMA Chromaplane bass hovering Pickup A & B directly over Row-1 Bass Coils (-1 oct) with warm 24dB VCF.",
        { "PICKUP X", "PICKUP Y", "4P VCF", "PT2399" }, {
            {"poly_mode", 1.0f}, {"osca_wt", 0.0f}, {"osca_oct", -1.0f}, {"oscb_oct", -1.0f}, {"sub_oct", 0.0f},
            {"osca_level", 0.80f}, {"osca_detune", 0.14f}, {"osca_blend", 0.10f},
            {"macro1", 0.16f}, {"macro2", 0.76f}, {"macro3", 0.42f}, {"macro4", 0.76f},
            {"flt_cutoff", 980.0f}, {"flt_res", 0.22f}, {"flt_drive", 0.20f}, {"flt_fat", 0.18f},
            {"env1_attack", 0.018f}, {"env1_decay", 0.65f}, {"env1_sustain", 0.86f}, {"env1_release", 0.32f}
        });
    pushPreset(list, Model_ChromaPlane, "Bass", "Auto-Wah Magnetic Bass",
        "Funky experimental Chromaplane bass patching ENV. Follower -> 4-Pole VCF (Auto-Wah mode) over Dark Minor 9 Row 1!",
        { "PICKUP X", "4P VCF", "CV AMT", "PT2399" }, {
            {"poly_mode", 1.0f}, {"osca_wt", 6.0f}, {"osca_oct", -1.0f}, {"oscb_oct", -1.0f}, {"sub_oct", 0.0f},
            {"osca_level", 0.82f}, {"osca_detune", 0.16f}, {"flt_mode", 1.0f},
            {"macro1", 0.18f}, {"macro2", 0.76f}, {"macro3", 0.44f}, {"macro4", 0.74f},
            {"flt_cutoff", 760.0f}, {"flt_res", 0.42f}, {"flt_drive", 0.48f}, {"flt_fat", 0.22f},
            {"env1_attack", 0.012f}, {"env1_decay", 0.52f}, {"env1_sustain", 0.76f}, {"env1_release", 0.26f}
        });
    pushPreset(list, Model_ChromaPlane, "Bass", "Just-Intonation Sub Drone",
        "Hypnotic pure Just-Intonation C-drone electromagnetic bass with subtle PT2399 lo-fi analog echo warmth.",
        { "FIELD SPD", "4P VCF", "PT2399", "FEEDBACK" }, {
            {"poly_mode", 1.0f}, {"osca_wt", 4.0f}, {"osca_oct", -1.0f}, {"oscb_oct", -1.0f}, {"sub_oct", 0.0f},
            {"osca_level", 0.78f}, {"osca_detune", 0.22f}, {"osca_blend", 0.16f},
            {"macro1", 0.16f}, {"macro2", 0.76f}, {"macro3", 0.68f}, {"macro4", 0.76f},
            {"flt_cutoff", 1150.0f}, {"flt_res", 0.24f}, {"flt_drive", 0.18f}, {"flt_fat", 0.34f},
            {"fx_delay_time_l", 0.22f}, {"fx_delay_fb", 0.24f},
            {"env1_attack", 0.028f}, {"env1_decay", 0.75f}, {"env1_sustain", 0.88f}, {"env1_release", 0.42f}
        });
    pushPreset(list, Model_ChromaPlane, "Bass", "Filter-Feedback Grit Bass",
        "Raw industrial KOMA Chromaplane bass engaging EXT. Field Filter Feedback (flt2_mode=2) & hot +25dB pickup gain!",
        { "PREAMP", "4P VCF", "RES", "PT2399" }, {
            {"poly_mode", 1.0f}, {"osca_wt", 6.0f}, {"osca_oct", -1.0f}, {"oscb_oct", -1.0f}, {"sub_oct", 0.0f},
            {"osca_level", 0.86f}, {"osca_detune", 0.18f}, {"flt2_mode", 2.0f},
            {"macro1", 0.16f}, {"macro2", 0.76f}, {"macro3", 0.28f}, {"macro4", 0.50f},
            {"flt_cutoff", 1050.0f}, {"flt_res", 0.36f}, {"flt_drive", 0.30f}, {"flt_fat", 0.24f},
            {"env1_attack", 0.010f}, {"env1_decay", 0.55f}, {"env1_sustain", 0.80f}, {"env1_release", 0.24f}
        });
    pushPreset(list, Model_ChromaPlane, "Bass", "Quintal Fifths Dub Sub",
        "Wide electromagnetic fifths bass hovering over Quintal Harmony Row-1 coils into warm PT2399 dub delay.",
        { "PICKUP X", "4P VCF", "PT2399", "FB" }, {
            {"poly_mode", 1.0f}, {"osca_wt", 3.0f}, {"osca_oct", -1.0f}, {"oscb_oct", -1.0f}, {"sub_oct", 0.0f},
            {"osca_level", 0.80f}, {"osca_detune", 0.20f}, {"osca_blend", 0.22f},
            {"macro1", 0.16f}, {"macro2", 0.76f}, {"macro3", 0.42f}, {"macro4", 0.76f},
            {"flt_cutoff", 1250.0f}, {"flt_res", 0.26f}, {"flt_drive", 0.18f}, {"flt_fat", 0.40f},
            {"fx_delay_time_l", 0.24f}, {"fx_delay_fb", 0.26f},
            {"env1_attack", 0.020f}, {"env1_decay", 0.65f}, {"env1_sustain", 0.84f}, {"env1_release", 0.34f}
        });
    // --- KEYS (5) ---
    pushPreset(list, Model_ChromaPlane, "Keys", "Pentatonic Field Cloud",
        "THE flagship KOMA Chromaplane sound (Official Manual Basic Setup): Pentatonic 10-coil field + 4-Pole VCF + PT2399!",
        { "PICKUP A", "PICKUP B", "4P VCF", "PT2399" }, {
            {"poly_mode", 0.0f}, {"osca_wt", 0.0f}, {"osca_oct", 0.0f}, {"oscb_oct", 0.0f}, {"sub_oct", 0.0f},
            {"osca_level", 0.76f}, {"osca_detune", 0.22f}, {"osca_blend", 0.16f},
            {"macro1", 0.28f}, {"macro2", 0.54f}, {"macro3", 0.66f}, {"macro4", 0.38f},
            {"flt_cutoff", 3400.0f}, {"flt_res", 0.18f}, {"flt_drive", 0.14f}, {"flt_fat", 0.44f},
            {"fx_delay_time_l", 0.19f}, {"fx_delay_fb", 0.22f},
            {"env1_attack", 0.055f}, {"env1_decay", 0.85f}, {"env1_sustain", 0.84f}, {"env1_release", 0.52f}
        });
    pushPreset(list, Model_ChromaPlane, "Keys", "Miyako-bushi Glass Pad",
        "Official Manual Tuning #2 (Miyako-bushi Japanese pentatonic) with crystalline hover swells and sighing PT2399 delay!",
        { "SIGH DLY", "4P VCF", "FIELD", "PT2399" }, {
            {"poly_mode", 0.0f}, {"osca_wt", 1.0f}, {"osca_oct", 0.0f}, {"oscb_oct", 0.0f}, {"sub_oct", 0.0f},
            {"osca_level", 0.76f}, {"osca_detune", 0.26f}, {"osca_blend", 0.24f}, {"flt_mode", 2.0f},
            {"macro1", 0.26f}, {"macro2", 0.49f}, {"macro3", 0.62f}, {"macro4", 0.22f},
            {"flt_cutoff", 3800.0f}, {"flt_res", 0.22f}, {"flt_drive", 0.24f}, {"flt_fat", 0.52f},
            {"fx_delay_time_l", 0.24f}, {"fx_delay_fb", 0.28f},
            {"env1_attack", 0.075f}, {"env1_decay", 0.95f}, {"env1_sustain", 0.86f}, {"env1_release", 0.72f}
        });
    pushPreset(list, Model_ChromaPlane, "Keys", "Lydian Pendulum Cloud",
        "Dreamy F-Lydian ambient keys with autonomous swinging Pendulum Pickups (flt2_parallel=1) & warm PT2399 halo!",
        { "PENDULUM", "FIELD", "4P VCF", "PT2399" }, {
            {"poly_mode", 0.0f}, {"osca_wt", 5.0f}, {"osca_oct", 0.0f}, {"oscb_oct", 0.0f}, {"sub_oct", 0.0f},
            {"osca_level", 0.78f}, {"osca_detune", 0.30f}, {"osca_blend", 0.20f}, {"flt2_parallel", 1.0f},
            {"macro1", 0.32f}, {"macro2", 0.48f}, {"macro3", 0.72f}, {"macro4", 0.34f},
            {"flt_cutoff", 3200.0f}, {"flt_res", 0.20f}, {"flt_drive", 0.16f}, {"flt_fat", 0.50f},
            {"fx_delay_time_l", 0.26f}, {"fx_delay_fb", 0.26f},
            {"env1_attack", 0.085f}, {"env1_decay", 1.10f}, {"env1_sustain", 0.86f}, {"env1_release", 0.80f}
        });
    pushPreset(list, Model_ChromaPlane, "Keys", "Quintal Harmony Organ",
        "Shimmering open-fifth electromagnetic organ keys (Official Manual Tuning #4) with warm double-note polarity.",
        { "POLARITY", "4P VCF", "PT2399", "FB" }, {
            {"poly_mode", 0.0f}, {"osca_wt", 3.0f}, {"osca_oct", 0.0f}, {"oscb_oct", 0.0f}, {"sub_oct", 0.0f},
            {"osca_level", 0.78f}, {"osca_detune", 0.24f}, {"osca_blend", 0.48f},
            {"macro1", 0.26f}, {"macro2", 0.49f}, {"macro3", 0.52f}, {"macro4", 0.49f},
            {"flt_cutoff", 3600.0f}, {"flt_res", 0.16f}, {"flt_drive", 0.14f}, {"flt_fat", 0.38f},
            {"fx_delay_time_l", 0.18f}, {"fx_delay_fb", 0.20f},
            {"env1_attack", 0.025f}, {"env1_decay", 0.80f}, {"env1_sustain", 0.88f}, {"env1_release", 0.56f}
        });
    pushPreset(list, Model_ChromaPlane, "Keys", "Microtonal Passepartout Halo",
        "Eerie Passepartout Duo detuned spectral shimmer pad with wide adjacent-coil field spill & lo-fi PT2399 wash.",
        { "FIELD", "4P VCF", "PT2399", "FB" }, {
            {"poly_mode", 0.0f}, {"osca_wt", 7.0f}, {"osca_oct", 0.0f}, {"oscb_oct", 0.0f}, {"sub_oct", 0.0f},
            {"osca_level", 0.76f}, {"osca_detune", 0.42f}, {"osca_blend", 0.32f},
            {"macro1", 0.30f}, {"macro2", 0.50f}, {"macro3", 0.68f}, {"macro4", 0.26f},
            {"flt_cutoff", 3400.0f}, {"flt_res", 0.24f}, {"flt_drive", 0.18f}, {"flt_fat", 0.54f},
            {"fx_delay_time_l", 0.28f}, {"fx_delay_fb", 0.30f},
            {"env1_attack", 0.090f}, {"env1_decay", 1.15f}, {"env1_sustain", 0.86f}, {"env1_release", 0.85f}
        });
    // --- LEAD (5) ---
    pushPreset(list, Model_ChromaPlane, "Lead", "Electromagnetic Bow Lead",
        "Expressive monophonic Chromaplane hover-bow lead gliding effortlessly over Row-2/3 coils with warm PT2399 tail.",
        { "PICKUP A", "4P VCF", "PT2399", "GLIDE" }, {
            {"poly_mode", 2.0f}, {"glide_time", 0.065f}, {"osca_wt", 0.0f}, {"osca_oct", 0.0f}, {"oscb_oct", 0.0f}, {"sub_oct", 0.0f},
            {"osca_level", 0.82f}, {"osca_detune", 0.12f}, {"osca_blend", 0.14f},
            {"macro1", 0.52f}, {"macro2", 0.49f}, {"macro3", 0.39f}, {"macro4", 0.22f},
            {"flt_cutoff", 3800.0f}, {"flt_res", 0.24f}, {"flt_drive", 0.18f}, {"flt_fat", 0.42f},
            {"fx_delay_time_l", 0.20f}, {"fx_delay_fb", 0.24f},
            {"env1_attack", 0.032f}, {"env1_decay", 0.72f}, {"env1_sustain", 0.88f}, {"env1_release", 0.48f}
        });
    pushPreset(list, Model_ChromaPlane, "Lead", "Sighing Delay Tape Lead",
        "Signature KOMA Chromaplane pitch-warping 'Sighing Delays' lead (ENV->Delay Time, flt_mode=2) over Mode Mixing!",
        { "SIGH AMT", "PT2399", "4P VCF", "GLIDE" }, {
            {"poly_mode", 2.0f}, {"glide_time", 0.055f}, {"osca_wt", 2.0f}, {"osca_oct", 0.0f}, {"oscb_oct", 0.0f}, {"sub_oct", 0.0f},
            {"osca_level", 0.80f}, {"osca_detune", 0.16f}, {"flt_mode", 2.0f},
            {"macro1", 0.52f}, {"macro2", 0.49f}, {"macro3", 0.62f}, {"macro4", 0.22f},
            {"flt_cutoff", 4200.0f}, {"flt_res", 0.26f}, {"flt_drive", 0.34f}, {"flt_fat", 0.54f},
            {"fx_delay_time_l", 0.25f}, {"fx_delay_fb", 0.30f},
            {"env1_attack", 0.025f}, {"env1_decay", 0.68f}, {"env1_sustain", 0.86f}, {"env1_release", 0.54f}
        });
    pushPreset(list, Model_ChromaPlane, "Lead", "Cell-Phone RFI Glitch Lead",
        "Experimental KOMA Chromaplane solo injecting EXT. Field Cell-Phone RFI pulse artifacts (flt2_mode=3) into VCF!",
        { "RFI EDGE", "4P VCF", "RES", "PT2399" }, {
            {"poly_mode", 2.0f}, {"glide_time", 0.045f}, {"osca_wt", 6.0f}, {"osca_oct", 0.0f}, {"oscb_oct", 0.0f}, {"sub_oct", 0.0f},
            {"osca_level", 0.84f}, {"osca_detune", 0.14f}, {"flt2_mode", 3.0f},
            {"macro1", 0.16f}, {"macro2", 0.76f}, {"macro3", 0.52f}, {"macro4", 0.49f},
            {"flt_cutoff", 3200.0f}, {"flt_res", 0.38f}, {"flt_drive", 0.28f}, {"flt_fat", 0.36f},
            {"fx_delay_time_l", 0.17f}, {"fx_delay_fb", 0.22f},
            {"env1_attack", 0.015f}, {"env1_decay", 0.62f}, {"env1_sustain", 0.84f}, {"env1_release", 0.40f}
        });
    pushPreset(list, Model_ChromaPlane, "Lead", "Double-Note Parallel Lead",
        "Shimmering parallel-polarity electromagnetic lead creating rich harmonic double-stops across Row-3 high coils!",
        { "POLARITY", "4P VCF", "PT2399", "GLIDE" }, {
            {"poly_mode", 2.0f}, {"glide_time", 0.06f}, {"osca_wt", 5.0f}, {"osca_oct", 0.0f}, {"oscb_oct", 0.0f}, {"sub_oct", 0.0f},
            {"osca_level", 0.80f}, {"osca_detune", 0.18f}, {"osca_blend", 0.76f},
            {"macro1", 0.39f}, {"macro2", 0.22f}, {"macro3", 0.62f}, {"macro4", 0.22f},
            {"flt_cutoff", 4400.0f}, {"flt_res", 0.20f}, {"flt_drive", 0.16f}, {"flt_fat", 0.44f},
            {"fx_delay_time_l", 0.21f}, {"fx_delay_fb", 0.24f},
            {"env1_attack", 0.024f}, {"env1_decay", 0.68f}, {"env1_sustain", 0.86f}, {"env1_release", 0.48f}
        });
    pushPreset(list, Model_ChromaPlane, "Lead", "Resonant Magnetic Theremin",
        "Singing, hypnotic electromagnetic theremin lead driven by Auto-Wah filter contour & dreamy PT2399 lo-fi echoes.",
        { "4P VCF", "RES", "CV AMT", "PT2399" }, {
            {"poly_mode", 2.0f}, {"glide_time", 0.09f}, {"osca_wt", 4.0f}, {"osca_oct", 0.0f}, {"oscb_oct", 0.0f}, {"sub_oct", 0.0f},
            {"osca_level", 0.82f}, {"osca_detune", 0.14f}, {"flt_mode", 1.0f},
            {"macro1", 0.52f}, {"macro2", 0.49f}, {"macro3", 0.78f}, {"macro4", 0.49f},
            {"flt_cutoff", 2600.0f}, {"flt_res", 0.50f}, {"flt_drive", 0.36f}, {"flt_fat", 0.48f},
            {"fx_delay_time_l", 0.23f}, {"fx_delay_fb", 0.28f},
            {"env1_attack", 0.028f}, {"env1_decay", 0.70f}, {"env1_sustain", 0.88f}, {"env1_release", 0.54f}
        });

    // =========================================================================
    // 32. NORDIC LEAD (1995/1996 Clavia Nord Lead v2.x — Swedish Virtual Analog!)
    //     5 Bass + 5 Keys + 5 Lead (inspired by Official 1996 Factory Programs & Performances!)
    // =========================================================================
    // --- BASS (5) ---
    pushPreset(list, Model_NordicLead, "Bass", "15 Attack Techno Bass",
        "Punchy 1996 Clavia Nord Lead #15 Attack Bass: razor dual-sawtooth mono stack with snappy 24dB filter envelope!",
        { "FREQ", "ENV AMT", "RESO", "GAIN" }, {
            {"poly_mode", 1.0f}, {"glide_time", 0.022f}, {"osca_wt", 1.0f}, {"osca_oct", -1.0f},
            {"oscb_wt", 1.0f}, {"oscb_fine", 7.0f}, {"osca_blend", 0.48f},
            {"flt_mode", 1.0f}, {"flt_cutoff", 420.0f}, {"flt_res", 0.28f}, {"mod1_amt", 0.72f},
            {"env1_attack", 0.002f}, {"env1_decay", 0.36f}, {"env1_sustain", 0.62f}, {"env1_release", 0.14f},
            {"env2_attack", 0.002f}, {"env2_decay", 0.20f}, {"env2_sustain", 0.10f}
        });
    pushPreset(list, Model_NordicLead, "Bass", "66 Acid 1 (12dB Squelch)",
        "Official 1996 Manual p.81 TB-303 style Nord Lead acid line using the bright, buzzy 12dB LP filter + legato glide!",
        { "12dB CUT", "RESO", "ENV AMT", "PORTA" }, {
            {"poly_mode", 2.0f}, {"glide_time", 0.062f}, {"flt2_on", 1.0f}, {"osca_wt", 1.0f}, {"osca_oct", -1.0f},
            {"oscb_wt", 2.0f}, {"osca_wt_pos", 0.38f}, {"osca_blend", 0.34f},
            {"flt_mode", 0.0f}, {"flt_cutoff", 360.0f}, {"flt_res", 0.72f}, {"mod1_amt", 0.78f},
            {"env1_attack", 0.002f}, {"env1_decay", 0.30f}, {"env1_sustain", 0.44f}, {"env1_release", 0.12f},
            {"env2_attack", 0.002f}, {"env2_decay", 0.19f}, {"env2_sustain", 0.08f}
        });
    pushPreset(list, Model_NordicLead, "Bass", "65 FM Morph Bass",
        "Aggressive 1996 Nord Lead #65 FM Morph Bass pairing Deep Linear FM (Osc2->Osc1) + AD Mod Env attack bite + Morph!",
        { "FM AMT", "FREQ", "MORPH", "MOD ENV" }, {
            {"poly_mode", 1.0f}, {"glide_time", 0.03f}, {"osca_wt", 0.0f}, {"osca_oct", -1.0f},
            {"oscb_wt", 0.0f}, {"oscb_semi", 12.0f}, {"osca_warp_amt", 0.44f}, {"osca_blend", 0.18f},
            {"lfo3_mode", 1.0f}, {"mod4_amt", 0.48f}, {"env3_attack", 0.002f}, {"env3_decay", 0.16f},
            {"flt_mode", 1.0f}, {"flt_cutoff", 680.0f}, {"flt_res", 0.30f}, {"flt_drive", 0.32f}, {"mod1_amt", 0.58f},
            {"env1_attack", 0.002f}, {"env1_decay", 0.38f}, {"env1_sustain", 0.68f}, {"env1_release", 0.16f}
        });
    pushPreset(list, Model_NordicLead, "Bass", "09 Weather Bass",
        "Iconic Nord Lead #09 Weather Bass: singing resonant fretless pulse/triangle bass with smooth velocity filter opening.",
        { "FREQ", "RESO", "PW", "PORTA" }, {
            {"poly_mode", 2.0f}, {"glide_time", 0.048f}, {"osca_wt", 2.0f}, {"osca_oct", -1.0f}, {"osca_wt_pos", 0.44f},
            {"oscb_wt", 0.0f}, {"osca_blend", 0.46f},
            {"flt_mode", 1.0f}, {"flt_cutoff", 520.0f}, {"flt_res", 0.46f}, {"mod1_amt", 0.54f},
            {"env1_attack", 0.005f}, {"env1_decay", 0.48f}, {"env1_sustain", 0.72f}, {"env1_release", 0.22f},
            {"env2_attack", 0.012f}, {"env2_decay", 0.28f}, {"env2_sustain", 0.22f}
        });
    pushPreset(list, Model_NordicLead, "Bass", "68 Legato Sub Mono",
        "Deep club-ready Nord Lead #68/#70 hollow square + triangle sub bass with Auto-Portamento & stereo Unison warmth.",
        { "FREQ", "UNISON", "PORTA", "ENV AMT" }, {
            {"poly_mode", 2.0f}, {"glide_time", 0.055f}, {"flt2_on", 1.0f}, {"osca_wt", 0.0f}, {"osca_oct", -1.0f},
            {"oscb_wt", 2.0f}, {"osca_wt_pos", 0.04f}, {"osca_blend", 0.42f}, {"osca_unison", 2.0f}, {"osca_detune", 0.16f},
            {"flt_mode", 1.0f}, {"flt_cutoff", 460.0f}, {"flt_res", 0.18f}, {"mod1_amt", 0.44f},
            {"env1_attack", 0.003f}, {"env1_decay", 0.50f}, {"env1_sustain", 0.84f}, {"env1_release", 0.18f}
        });

    // --- KEYS (5) ---
    pushPreset(list, Model_NordicLead, "Keys", "01 Sawbrass (Classic NL1)",
        "THE signature Program #01 of the 1996 Clavia Nord Lead: bold, punchy dual-sawtooth virtual analog poly brass!",
        { "FREQ", "ENV AMT", "UNISON", "HALL" }, {
            {"poly_mode", 0.0f}, {"osca_wt", 1.0f}, {"oscb_wt", 1.0f}, {"oscb_fine", 9.0f}, {"osca_blend", 0.50f},
            {"flt_mode", 1.0f}, {"flt_cutoff", 1650.0f}, {"flt_res", 0.20f}, {"flt_fat", 0.45f}, {"mod1_amt", 0.56f},
            {"env1_attack", 0.014f}, {"env1_decay", 0.56f}, {"env1_sustain", 0.84f}, {"env1_release", 0.42f},
            {"env2_attack", 0.022f}, {"env2_decay", 0.40f}, {"env2_sustain", 0.36f},
            {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.22f}
        });
    pushPreset(list, Model_NordicLead, "Keys", "22 FM Clavinet",
        "Funky 1996 Nord Lead #22 FM Clavinet driving crisp Triangle-on-Triangle linear FM & percussive AD Mod Env transient!",
        { "FM AMT", "MOD ENV", "FREQ", "DELAY" }, {
            {"poly_mode", 0.0f}, {"osca_wt", 0.0f}, {"oscb_wt", 0.0f}, {"oscb_semi", 12.0f},
            {"osca_warp_amt", 0.48f}, {"osca_blend", 0.14f},
            {"lfo3_mode", 1.0f}, {"mod4_amt", 0.55f}, {"env3_attack", 0.002f}, {"env3_decay", 0.12f},
            {"flt_mode", 0.0f}, {"flt_cutoff", 2600.0f}, {"flt_res", 0.24f}, {"mod1_amt", 0.48f},
            {"env1_attack", 0.002f}, {"env1_decay", 0.42f}, {"env1_sustain", 0.20f}, {"env1_release", 0.18f},
            {"fx_delay_on", 1.0f}, {"fx_delay_mix", 0.16f}
        });
    pushPreset(list, Model_NordicLead, "Keys", "23 Soft Strings (Notch+LP)",
        "Lush Nord Lead #23 Soft Strings using the iconic Notch+LP 12dB filter (Manual p.44), LFO 1 PWM & Auto-Stereo Unison!",
        { "NOTCH+LP", "PWM", "UNISON", "HALL" }, {
            {"poly_mode", 0.0f}, {"osca_wt", 2.0f}, {"oscb_wt", 2.0f}, {"osca_wt_pos", 0.36f}, {"osca_blend", 0.50f},
            {"osca_unison", 2.0f}, {"osca_detune", 0.26f},
            {"lfo1_rate", 1.3f}, {"lfo1_shape", 0.0f}, {"lfo2_shape", 3.0f}, {"mod2_amt", 0.58f},
            {"flt_mode", 4.0f}, {"flt_cutoff", 1900.0f}, {"flt_res", 0.18f}, {"mod1_amt", 0.28f},
            {"env1_attack", 0.36f}, {"env1_decay", 0.85f}, {"env1_sustain", 0.86f}, {"env1_release", 1.15f},
            {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.78f}, {"fx_reverb_mix", 0.30f}
        });
    pushPreset(list, Model_NordicLead, "Keys", "29 Electric Piano 1",
        "Glassy 1996 Nord Lead #29 Electric Piano: warm Triangle carrier + +12st Triangle linear FM bell tine & LFO 2 tremolo.",
        { "FM TINE", "TREMOLO", "FREQ", "CHORUS" }, {
            {"poly_mode", 0.0f}, {"osca_wt", 0.0f}, {"oscb_wt", 0.0f}, {"oscb_semi", 12.0f}, {"oscb_fine", 4.0f},
            {"osca_warp_amt", 0.28f}, {"osca_blend", 0.12f},
            {"lfo3_mode", 1.0f}, {"mod4_amt", 0.42f}, {"env3_attack", 0.002f}, {"env3_decay", 0.18f},
            {"lfo2_rate", 4.4f}, {"lfo2_mode", 1.0f}, {"mod3_amt", 0.34f},
            {"flt_mode", 1.0f}, {"flt_cutoff", 3200.0f}, {"flt_res", 0.10f}, {"mod1_amt", 0.36f},
            {"env1_attack", 0.003f}, {"env1_decay", 0.92f}, {"env1_sustain", 0.28f}, {"env1_release", 0.46f},
            {"fx_chorus_on", 1.0f}, {"fx_chorus_mix", 0.24f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.22f}
        });
    pushPreset(list, Model_NordicLead, "Keys", "G7 Shade of Pale Organ",
        "Classic 1996 Nord Lead Performance G7 Drawbar Organ: hollow triangle/pulse tonewheel harmonics + LFO 2 rotary spin!",
        { "ROTOR", "DRAWBAR", "FREQ", "HALL" }, {
            {"poly_mode", 0.0f}, {"osca_wt", 0.0f}, {"oscb_wt", 2.0f}, {"oscb_semi", 12.0f}, {"osca_wt_pos", 0.12f},
            {"osca_blend", 0.42f}, {"osca_unison", 2.0f}, {"osca_detune", 0.12f},
            {"lfo2_rate", 5.8f}, {"lfo2_mode", 1.0f}, {"mod3_amt", 0.42f},
            {"flt_mode", 4.0f}, {"flt_cutoff", 2800.0f}, {"flt_res", 0.14f}, {"mod1_amt", 0.12f},
            {"env1_attack", 0.004f}, {"env1_decay", 0.45f}, {"env1_sustain", 0.94f}, {"env1_release", 0.14f},
            {"fx_chorus_on", 1.0f}, {"fx_chorus_mix", 0.30f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.26f}
        });

    // --- LEAD (5) ---
    pushPreset(list, Model_NordicLead, "Lead", "47 Sync Sweep Lead",
        "THE legendary 1996 Clavia Nord Lead #47 Sync Sweep: OSC 1->OSC 2 Hard Sync swept by Bipolar AD Mod Env + Stereo Unison!",
        { "SYNC ENV", "OSC2 PIT", "UNISON", "DELAY" }, {
            {"poly_mode", 2.0f}, {"glide_time", 0.048f}, {"osca_wt", 1.0f}, {"oscb_wt", 1.0f},
            {"osca_warp_mode", 1.0f}, {"oscb_semi", 12.0f}, {"osca_blend", 0.72f}, {"osca_unison", 2.0f}, {"osca_detune", 0.22f},
            {"lfo3_mode", 2.0f}, {"mod4_amt", 0.76f}, {"env3_attack", 0.008f}, {"env3_decay", 0.46f},
            {"flt_mode", 1.0f}, {"flt_cutoff", 3400.0f}, {"flt_res", 0.26f}, {"mod1_amt", 0.44f},
            {"env1_attack", 0.005f}, {"env1_decay", 0.56f}, {"env1_sustain", 0.86f}, {"env1_release", 0.34f},
            {"fx_delay_on", 1.0f}, {"fx_delay_mix", 0.24f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.22f}
        });
    pushPreset(list, Model_NordicLead, "Lead", "10 Lead Saw Solo",
        "Soaring 1996 Swedish trance & rave anthem lead (#10 Lead Saw Solo) with wide Auto-Stereo Unison & expressive legato!",
        { "FREQ", "UNISON", "PORTA", "DELAY" }, {
            {"poly_mode", 2.0f}, {"glide_time", 0.052f}, {"osca_wt", 1.0f}, {"oscb_wt", 1.0f},
            {"oscb_fine", 12.0f}, {"osca_blend", 0.50f}, {"osca_unison", 2.0f}, {"osca_detune", 0.36f},
            {"flt_mode", 1.0f}, {"flt_cutoff", 2600.0f}, {"flt_res", 0.24f}, {"mod1_amt", 0.52f},
            {"env1_attack", 0.006f}, {"env1_decay", 0.58f}, {"env1_sustain", 0.88f}, {"env1_release", 0.36f},
            {"fx_delay_on", 1.0f}, {"fx_delay_mix", 0.26f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.24f}
        });
    pushPreset(list, Model_NordicLead, "Lead", "14 FM Metallic Lead",
        "Cutting 1996 IDM / Autechre-style #14 FM Metallic solo with Deep Linear FM & OSC 2 KBD-OFF inharmonic shimmer!",
        { "FM AMT", "MOD ENV", "FREQ", "DELAY" }, {
            {"poly_mode", 2.0f}, {"glide_time", 0.042f}, {"osca_wt", 0.0f}, {"oscb_wt", 0.0f},
            {"oscb_semi", 7.0f}, {"flt2_parallel", 1.0f}, {"osca_warp_amt", 0.64f}, {"osca_blend", 0.22f},
            {"lfo3_mode", 1.0f}, {"mod4_amt", 0.48f}, {"env3_attack", 0.004f}, {"env3_decay", 0.24f},
            {"flt_mode", 0.0f}, {"flt_cutoff", 3800.0f}, {"flt_res", 0.28f}, {"mod1_amt", 0.42f},
            {"env1_attack", 0.004f}, {"env1_decay", 0.52f}, {"env1_sustain", 0.78f}, {"env1_release", 0.32f},
            {"fx_delay_on", 1.0f}, {"fx_delay_mix", 0.24f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.22f}
        });
    pushPreset(list, Model_NordicLead, "Lead", "06 Portamento Quints",
        "Iconic 1996 Nord Lead #06 Portamento Quints: +7st fifth-tuned dual-saw glide lead made for 90s house & techno hooks!",
        { "FREQ", "PORTA", "UNISON", "DELAY" }, {
            {"poly_mode", 2.0f}, {"glide_time", 0.088f}, {"osca_wt", 1.0f}, {"oscb_wt", 1.0f},
            {"oscb_semi", 7.0f}, {"osca_blend", 0.48f}, {"osca_unison", 2.0f}, {"osca_detune", 0.20f},
            {"flt_mode", 1.0f}, {"flt_cutoff", 2200.0f}, {"flt_res", 0.26f}, {"mod1_amt", 0.48f},
            {"env1_attack", 0.006f}, {"env1_decay", 0.54f}, {"env1_sustain", 0.84f}, {"env1_release", 0.30f},
            {"fx_delay_on", 1.0f}, {"fx_delay_mix", 0.24f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.20f}
        });
    pushPreset(list, Model_NordicLead, "Lead", "40 Pulse Solo (PWM)",
        "Expressive Nord Lead #40 Pulse Solo pairing thin variable-PW pulse + LFO 1 PWM chorus shimmer & stereo echo!",
        { "PW", "LFO1->PW", "FREQ", "DELAY" }, {
            {"poly_mode", 2.0f}, {"glide_time", 0.045f}, {"osca_wt", 2.0f}, {"oscb_wt", 2.0f},
            {"osca_wt_pos", 0.42f}, {"oscb_fine", 8.0f}, {"osca_blend", 0.48f},
            {"lfo1_rate", 2.2f}, {"lfo1_shape", 0.0f}, {"lfo2_shape", 3.0f}, {"mod2_amt", 0.54f},
            {"flt_mode", 1.0f}, {"flt_cutoff", 2400.0f}, {"flt_res", 0.30f}, {"mod1_amt", 0.46f},
            {"env1_attack", 0.005f}, {"env1_decay", 0.55f}, {"env1_sustain", 0.82f}, {"env1_release", 0.32f},
            {"fx_delay_on", 1.0f}, {"fx_delay_mix", 0.25f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.22f}
        });

    // =========================================================================
    // 33. SUBHARMONIX (2020 Moog Subharmonicon — Semi-Modular Analog Polyrhythmic Synth!)
    //     Official Moog Subharmonicon Manual Presets (pp.44-49) + 2022 Patch Book!
    //     5 Bass + 5 Keys + 5 Lead
    // =========================================================================
    // --- BASS (5) ---
    pushPreset(list, Model_Subharmonix, "Bass", "Bateria Analog Kick",
        "Official Manual p.47 BATERIA: Self-oscillating 24dB Moog Ladder kick drum & polyrhythmic sub-bass pulse (Patch #6)!",
        { "CUTOFF", "VCF DEC", "VCF EG", "TEMPO" }, {
            {"poly_mode", 1.0f}, {"osca_wt", 0.0f}, {"oscb_wt", 0.0f}, {"osca_oct", -1.0f},
            {"osca_semi", -12.0f}, {"oscb_semi", -12.0f}, {"osca_warp_amt", 0.93f}, {"osca_wt_pos", 0.80f},
            {"osca_level", 0.42f}, {"osca_blend", 0.48f}, {"osca_detune", 0.25f}, {"oscb_level", 0.34f}, {"oscb_blend", 0.30f}, {"oscb_detune", 0.15f},
            {"flt_mode", 1.0f}, {"flt_cutoff", 95.0f}, {"flt_res", 0.86f}, {"mod1_amt", 0.82f}, {"sub_level", 0.90f},
            {"env1_attack", 0.002f}, {"env1_decay", 0.28f}, {"env1_release", 0.14f},
            {"env2_attack", 0.002f}, {"env2_decay", 0.14f},
            {"mod2_amt", 0.0f}, {"mod3_amt", 0.0f}, {"mod4_amt", 0.25f}, {"mod5_amt", -0.17f},
            {"osca_width", 0.87f}, {"oscb_width", 0.80f}, {"lfo1_shape", 1.0f}, {"lfo2_shape", 2.0f}, {"lfo3_shape", 0.0f}, {"sub_shape", 0.0f},
            {"lfo1_rate", 14.0f}, {"sub_direct", 1.0f}, {"flt2_on", 1.0f}, {"flt2_mode", 6.0f}
        });
    pushPreset(list, Model_Subharmonix, "Bass", "Poly Rock Drums & Bass",
        "Official Manual p.49 POLY ROCK: Patch #1 CLOCK->VCA Drums tight 3-vs-4 driving subharmonic analog bass groove!",
        { "CUTOFF", "RHYTHM 1", "RHYTHM 2", "TEMPO" }, {
            {"poly_mode", 1.0f}, {"osca_wt", 2.0f}, {"oscb_wt", 0.0f}, {"osca_oct", -1.0f},
            {"osca_semi", -12.0f}, {"oscb_semi", -5.0f}, {"osca_warp_amt", 0.93f}, {"osca_wt_pos", 0.87f},
            {"osca_level", 0.86f}, {"osca_blend", 0.74f}, {"osca_detune", 0.56f}, {"oscb_level", 0.72f}, {"oscb_blend", 0.62f}, {"oscb_detune", 0.44f},
            {"flt_mode", 1.0f}, {"flt_cutoff", 620.0f}, {"flt_res", 0.42f}, {"mod1_amt", 0.68f}, {"sub_level", 0.88f},
            {"env1_attack", 0.002f}, {"env1_decay", 0.24f}, {"env1_release", 0.12f},
            {"env2_attack", 0.003f}, {"env2_decay", 0.19f},
            {"mod2_amt", 0.0f}, {"mod3_amt", 0.42f}, {"mod4_amt", 0.25f}, {"mod5_amt", -0.25f},
            {"mod6_amt", 0.0f}, {"mod7_amt", 0.25f}, {"mod8_amt", 0.58f}, {"osca_pan", 0.0f},
            {"osca_width", 0.87f}, {"oscb_width", 0.80f}, {"flt_fat", 0.73f},
            {"lfo1_shape", 1.0f}, {"lfo2_shape", 2.0f}, {"lfo3_shape", 3.0f}, {"sub_shape", 0.0f},
            {"lfo1_rate", 16.0f}, {"sub_direct", 1.0f}, {"flt2_on", 1.0f}, {"flt2_mode", 1.0f}
        });
    pushPreset(list, Model_Subharmonix, "Bass", "Undertone 3-vs-4 Bass",
        "Deep hollow square Mixtur-Trautonium undertone bass (/2 & /4 subharmonics) quantized in pure 8-JI Just Intonation!",
        { "CUTOFF", "SUB 1", "VCF EG", "TEMPO" }, {
            {"poly_mode", 1.0f}, {"osca_wt", 0.0f}, {"oscb_wt", 0.0f}, {"osca_oct", -1.0f},
            {"osca_semi", -12.0f}, {"oscb_semi", -12.0f}, {"osca_warp_amt", 0.93f}, {"osca_wt_pos", 0.80f},
            {"osca_level", 0.84f}, {"osca_blend", 0.82f}, {"osca_detune", 0.66f}, {"oscb_level", 0.64f}, {"oscb_blend", 0.58f}, {"oscb_detune", 0.40f},
            {"flt_mode", 4.0f}, {"flt_cutoff", 480.0f}, {"flt_res", 0.36f}, {"mod1_amt", 0.62f}, {"sub_level", 0.88f},
            {"env1_attack", 0.003f}, {"env1_decay", 0.32f}, {"env1_release", 0.14f},
            {"env2_attack", 0.004f}, {"env2_decay", 0.24f},
            {"mod2_amt", 0.0f}, {"mod3_amt", 0.28f}, {"mod4_amt", 0.57f}, {"mod5_amt", 0.14f},
            {"mod6_amt", 0.0f}, {"mod7_amt", -0.28f}, {"mod8_amt", 0.43f}, {"osca_pan", 0.0f},
            {"osca_width", 0.87f}, {"oscb_width", 0.80f}, {"lfo1_shape", 1.0f}, {"lfo2_shape", 2.0f}, {"lfo3_shape", 0.0f}, {"sub_shape", 0.0f},
            {"lfo1_rate", 13.0f}, {"sub_direct", 1.0f}, {"flt2_on", 1.0f}, {"flt2_mode", 0.0f}
        });
    pushPreset(list, Model_Subharmonix, "Bass", "XOR Syncopated Acid",
        "Funky Manual CC 113 XOR polyrhythm bass with Patch #4 SUB2->CUTOFF audio-rate filter FM growl!",
        { "CUTOFF", "RESO", "XOR RHY", "TEMPO" }, {
            {"poly_mode", 1.0f}, {"osca_wt", 2.0f}, {"oscb_wt", 1.0f}, {"osca_oct", -1.0f},
            {"osca_semi", -12.0f}, {"oscb_semi", -12.0f}, {"osca_warp_amt", 0.87f}, {"osca_wt_pos", 0.73f},
            {"osca_level", 0.82f}, {"osca_blend", 0.68f}, {"osca_detune", 0.62f}, {"oscb_level", 0.74f}, {"oscb_blend", 0.50f}, {"oscb_detune", 0.42f},
            {"flt_mode", 1.0f}, {"flt_cutoff", 420.0f}, {"flt_res", 0.64f}, {"mod1_amt", 0.76f}, {"sub_level", 0.86f},
            {"env1_attack", 0.002f}, {"env1_decay", 0.25f}, {"env1_release", 0.12f},
            {"env2_attack", 0.002f}, {"env2_decay", 0.18f},
            {"mod2_amt", 0.0f}, {"mod3_amt", 0.58f}, {"mod4_amt", -0.25f}, {"mod5_amt", 0.33f},
            {"mod6_amt", 0.0f}, {"mod7_amt", 0.25f}, {"mod8_amt", -0.42f}, {"osca_pan", 0.50f},
            {"osca_width", 0.93f}, {"oscb_width", 0.87f}, {"flt_fat", 0.80f},
            {"lfo1_shape", 1.0f}, {"lfo2_shape", 1.0f}, {"lfo3_shape", 2.0f}, {"sub_shape", 0.0f},
            {"lfo1_rate", 16.0f}, {"sub_direct", 1.0f}, {"flt2_on", 1.0f}, {"flt2_parallel", 1.0f}, {"flt2_mode", 4.0f}
        });
    pushPreset(list, Model_Subharmonix, "Bass", "Trautonium Sub Pulse",
        "Direct playable (PLAY=OFF) monumental 6-oscillator Moog Subharmonicon bass hit with audio-rate Sub1->PWM warmth!",
        { "CUTOFF", "RESO", "VCA DEC", "VCF EG" }, {
            {"poly_mode", 1.0f}, {"osca_wt", 1.0f}, {"oscb_wt", 2.0f}, {"osca_oct", -1.0f},
            {"osca_semi", -12.0f}, {"oscb_semi", -12.0f}, {"osca_warp_amt", 0.93f}, {"osca_wt_pos", 0.87f},
            {"osca_level", 0.88f}, {"osca_blend", 0.78f}, {"osca_detune", 0.58f}, {"oscb_level", 0.80f}, {"oscb_blend", 0.64f}, {"oscb_detune", 0.44f},
            {"flt_mode", 1.0f}, {"flt_cutoff", 560.0f}, {"flt_res", 0.34f}, {"mod1_amt", 0.68f}, {"sub_level", 0.88f},
            {"env1_attack", 0.003f}, {"env1_decay", 0.78f}, {"env1_release", 0.18f},
            {"env2_attack", 0.004f}, {"env2_decay", 0.36f},
            {"sub_direct", 0.0f}, {"flt2_on", 1.0f}, {"flt2_mode", 0.0f}
        });

    // --- KEYS (5) ---
    pushPreset(list, Model_Subharmonix, "Keys", "Aquatic Chords",
        "Official Manual p.45 AQUATIC CHORDS: Signature 3-vs-4 polyrhythmic Just-Intonation subharmonic chord cascade!",
        { "CUTOFF", "TEMPO", "VCA DEC", "REVERB" }, {
            {"poly_mode", 0.0f}, {"osca_wt", 2.0f}, {"oscb_wt", 1.0f}, {"osca_oct", -1.0f},
            {"osca_semi", 0.0f}, {"oscb_semi", 7.0f}, {"osca_warp_amt", 0.87f}, {"osca_wt_pos", 0.80f},
            {"oscb_warp_amt", 0.80f}, {"oscb_wt_pos", 0.73f},
            {"osca_level", 0.76f}, {"osca_blend", 0.68f}, {"osca_detune", 0.56f}, {"oscb_level", 0.70f}, {"oscb_blend", 0.62f}, {"oscb_detune", 0.52f},
            {"flt_mode", 4.0f}, {"flt_cutoff", 1050.0f}, {"flt_res", 0.32f}, {"mod1_amt", 0.54f}, {"sub_level", 0.84f},
            {"env1_attack", 0.006f}, {"env1_decay", 0.42f}, {"env1_release", 0.24f},
            {"env2_attack", 0.008f}, {"env2_decay", 0.32f},
            {"mod2_amt", 0.0f}, {"mod3_amt", 0.42f}, {"mod4_amt", 0.25f}, {"mod5_amt", 0.67f},
            {"mod6_amt", 0.0f}, {"mod7_amt", -0.25f}, {"mod8_amt", 0.50f}, {"osca_pan", 0.17f},
            {"osca_width", 0.87f}, {"oscb_width", 0.80f}, {"flt_fat", 0.73f},
            {"lfo1_shape", 1.0f}, {"lfo2_shape", 2.0f}, {"lfo3_shape", 1.0f}, {"sub_shape", 0.0f},
            {"lfo1_rate", 13.0f}, {"sub_direct", 1.0f}, {"flt2_on", 1.0f}, {"flt2_mode", 0.0f},
            {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.28f}, {"fx_delay_on", 1.0f}, {"fx_delay_mix", 0.18f}
        });
    pushPreset(list, Model_Subharmonix, "Keys", "Mellow Harmonies",
        "Official Manual p.45 MELLOW HARMONIES: Velvet 8-JI Just-Intonation subharmonic chords with gentle Ladder swell!",
        { "CUTOFF", "VCF ATK", "VCA DEC", "REVERB" }, {
            {"poly_mode", 0.0f}, {"osca_wt", 0.0f}, {"oscb_wt", 1.0f}, {"osca_oct", -1.0f},
            {"osca_semi", 0.0f}, {"oscb_semi", 4.0f}, {"osca_warp_amt", 0.87f}, {"osca_wt_pos", 0.73f},
            {"oscb_warp_amt", 0.80f}, {"oscb_wt_pos", 0.67f},
            {"osca_level", 0.72f}, {"osca_blend", 0.66f}, {"osca_detune", 0.58f}, {"oscb_level", 0.68f}, {"oscb_blend", 0.60f}, {"oscb_detune", 0.54f},
            {"flt_mode", 4.0f}, {"flt_cutoff", 820.0f}, {"flt_res", 0.22f}, {"mod1_amt", 0.42f}, {"sub_level", 0.84f},
            {"env1_attack", 0.035f}, {"env1_decay", 0.56f}, {"env1_release", 0.30f},
            {"env2_attack", 0.048f}, {"env2_decay", 0.46f},
            {"mod2_amt", 0.0f}, {"mod3_amt", 0.28f}, {"mod4_amt", 0.57f}, {"mod5_amt", 0.43f},
            {"mod6_amt", 0.0f}, {"mod7_amt", 0.14f}, {"mod8_amt", -0.14f}, {"osca_pan", 0.28f},
            {"osca_width", 0.80f}, {"oscb_width", 0.67f}, {"lfo1_shape", 1.0f}, {"lfo2_shape", 2.0f}, {"lfo3_shape", 0.0f}, {"sub_shape", 0.0f},
            {"lfo1_rate", 11.0f}, {"sub_direct", 1.0f}, {"flt2_on", 1.0f}, {"flt2_mode", 0.0f},
            {"fx_chorus_on", 1.0f}, {"fx_chorus_mix", 0.22f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.30f}
        });
    pushPreset(list, Model_Subharmonix, "Keys", "Three Hands on the Wheel",
        "Official Manual p.46 THREE HANDS ON THE WHEEL: Hypnotic 3-vs-5-vs-7 overlapping polyrhythmic chord web!",
        { "CUTOFF", "RHY 1-3", "TEMPO", "DELAY" }, {
            {"poly_mode", 0.0f}, {"osca_wt", 1.0f}, {"oscb_wt", 1.0f}, {"osca_oct", -1.0f},
            {"osca_semi", 0.0f}, {"oscb_semi", 5.0f}, {"osca_warp_amt", 0.87f}, {"osca_wt_pos", 0.67f},
            {"oscb_warp_amt", 0.80f}, {"oscb_wt_pos", 0.60f}, {"osca_warp_mode", 3.0f}, {"oscb_warp_mode", 5.0f},
            {"osca_level", 0.72f}, {"osca_blend", 0.64f}, {"osca_detune", 0.56f}, {"oscb_level", 0.70f}, {"oscb_blend", 0.62f}, {"oscb_detune", 0.52f},
            {"flt_mode", 3.0f}, {"flt_cutoff", 1180.0f}, {"flt_res", 0.36f}, {"mod1_amt", 0.50f}, {"sub_level", 0.82f},
            {"env1_attack", 0.012f}, {"env1_decay", 0.44f}, {"env1_release", 0.26f},
            {"env2_attack", 0.016f}, {"env2_decay", 0.34f},
            {"mod2_amt", 0.0f}, {"mod3_amt", 0.33f}, {"mod4_amt", 0.58f}, {"mod5_amt", -0.17f},
            {"mod6_amt", 0.25f}, {"mod7_amt", -0.25f}, {"mod8_amt", 0.42f}, {"osca_pan", 0.0f},
            {"osca_width", 0.87f}, {"oscb_width", 0.73f}, {"flt_fat", 0.60f},
            {"lfo1_shape", 1.0f}, {"lfo2_shape", 2.0f}, {"lfo3_shape", 3.0f}, {"sub_shape", 0.0f},
            {"lfo1_rate", 14.0f}, {"sub_direct", 1.0f}, {"flt2_on", 1.0f}, {"flt2_mode", 7.0f},
            {"fx_delay_on", 1.0f}, {"fx_delay_mix", 0.24f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.28f}
        });
    pushPreset(list, Model_Subharmonix, "Keys", "Cloud Path Ambient",
        "Official Manual p.49 CLOUD PATH: EG=HELD lush polyphonic subharmonic drone chords with slowly drifting undertones!",
        { "CUTOFF", "SUB 1", "SUB 2", "REVERB" }, {
            {"poly_mode", 0.0f}, {"osca_wt", 1.0f}, {"oscb_wt", 1.0f}, {"osca_oct", -1.0f},
            {"osca_semi", 0.0f}, {"oscb_semi", 7.0f}, {"osca_warp_amt", 0.80f}, {"osca_wt_pos", 0.67f},
            {"oscb_warp_amt", 0.73f}, {"oscb_wt_pos", 0.53f}, {"osca_warp_mode", 2.0f}, {"oscb_warp_mode", 4.0f},
            {"osca_level", 0.68f}, {"osca_blend", 0.66f}, {"osca_detune", 0.62f}, {"oscb_level", 0.64f}, {"oscb_blend", 0.62f}, {"oscb_detune", 0.58f},
            {"flt_mode", 4.0f}, {"flt_cutoff", 1450.0f}, {"flt_res", 0.24f}, {"mod1_amt", 0.28f}, {"sub_level", 0.80f},
            {"env1_attack", 0.14f}, {"env1_decay", 0.90f}, {"env1_release", 0.38f},
            {"env2_attack", 0.22f}, {"env2_decay", 0.85f},
            {"mod2_amt", 0.0f}, {"mod3_amt", 0.25f}, {"mod4_amt", 0.50f}, {"mod5_amt", -0.25f},
            {"mod6_amt", 0.0f}, {"mod7_amt", 0.33f}, {"mod8_amt", -0.17f}, {"osca_pan", 0.50f},
            {"osca_width", 0.67f}, {"oscb_width", 0.53f}, {"lfo1_shape", 1.0f}, {"lfo2_shape", 2.0f}, {"lfo3_shape", 0.0f}, {"sub_shape", 0.0f},
            {"lfo1_rate", 9.0f}, {"sub_direct", 1.0f}, {"flt2_on", 0.0f}, {"flt2_mode", 0.0f},
            {"fx_chorus_on", 1.0f}, {"fx_chorus_mix", 0.26f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.36f}
        });
    pushPreset(list, Model_Subharmonix, "Keys", "Schillinger Wood Marimba",
        "Organic woody percussive mallet keys using Square waves + Patch #3 VCA EG->VCO2 Pitch transient drop in 8-ET!",
        { "CUTOFF", "VCA DEC", "TEMPO", "REVERB" }, {
            {"poly_mode", 0.0f}, {"osca_wt", 0.0f}, {"oscb_wt", 0.0f}, {"osca_oct", -1.0f},
            {"osca_semi", 0.0f}, {"oscb_semi", 12.0f}, {"osca_warp_amt", 0.93f}, {"osca_wt_pos", 0.80f},
            {"osca_level", 0.82f}, {"osca_blend", 0.54f}, {"osca_detune", 0.32f}, {"oscb_level", 0.58f}, {"oscb_blend", 0.36f}, {"oscb_detune", 0.20f},
            {"flt_mode", 2.0f}, {"flt_cutoff", 940.0f}, {"flt_res", 0.44f}, {"mod1_amt", 0.66f}, {"sub_level", 0.86f},
            {"env1_attack", 0.002f}, {"env1_decay", 0.22f}, {"env1_release", 0.16f},
            {"env2_attack", 0.002f}, {"env2_decay", 0.14f},
            {"mod2_amt", 0.0f}, {"mod3_amt", 0.28f}, {"mod4_amt", 0.57f}, {"mod5_amt", 0.85f},
            {"mod6_amt", 0.0f}, {"mod7_amt", 0.43f}, {"mod8_amt", 0.14f}, {"osca_pan", 0.71f},
            {"osca_width", 0.87f}, {"oscb_width", 0.73f}, {"lfo1_shape", 1.0f}, {"lfo2_shape", 2.0f}, {"lfo3_shape", 0.0f}, {"sub_shape", 0.0f},
            {"lfo1_rate", 14.0f}, {"sub_direct", 1.0f}, {"flt2_on", 1.0f}, {"flt2_mode", 3.0f},
            {"fx_delay_on", 1.0f}, {"fx_delay_mix", 0.20f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.22f}
        });

    // --- LEAD (5) ---
    pushPreset(list, Model_Subharmonix, "Lead", "Spiral Ways Lead",
        "Official Manual p.48 SPIRAL WAYS: Cascading /3 Fifth & /5 Major-3rd subharmonic polyrhythm with swelling VCF attack!",
        { "VCF ATK", "CUTOFF", "TEMPO", "DELAY" }, {
            {"poly_mode", 1.0f}, {"osca_wt", 2.0f}, {"oscb_wt", 2.0f}, {"osca_oct", 0.0f},
            {"osca_semi", 0.0f}, {"oscb_semi", 7.0f}, {"osca_warp_amt", 0.87f}, {"osca_wt_pos", 0.73f},
            {"oscb_warp_amt", 0.80f}, {"oscb_wt_pos", 0.73f},
            {"osca_level", 0.80f}, {"osca_blend", 0.64f}, {"osca_detune", 0.52f}, {"oscb_level", 0.76f}, {"oscb_blend", 0.58f}, {"oscb_detune", 0.48f},
            {"flt_mode", 2.0f}, {"flt_cutoff", 980.0f}, {"flt_res", 0.42f}, {"mod1_amt", 0.68f}, {"sub_level", 0.86f},
            {"env1_attack", 0.014f}, {"env1_decay", 0.36f}, {"env1_release", 0.18f},
            {"env2_attack", 0.068f}, {"env2_decay", 0.32f},
            {"mod2_amt", 0.0f}, {"mod3_amt", 0.28f}, {"mod4_amt", 0.43f}, {"mod5_amt", 0.71f},
            {"mod6_amt", 0.14f}, {"mod7_amt", 0.57f}, {"mod8_amt", 0.28f}, {"osca_pan", 0.85f},
            {"osca_width", 0.87f}, {"oscb_width", 0.80f}, {"flt_fat", 0.67f},
            {"lfo1_shape", 1.0f}, {"lfo2_shape", 2.0f}, {"lfo3_shape", 1.0f}, {"sub_shape", 0.0f},
            {"lfo1_rate", 15.0f}, {"sub_direct", 1.0f}, {"flt2_on", 1.0f}, {"flt2_mode", 0.0f},
            {"fx_delay_on", 1.0f}, {"fx_delay_mix", 0.26f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.24f}
        });
    pushPreset(list, Model_Subharmonix, "Lead", "Star-Gate Cosmic Arp",
        "Official Manual p.48 STAR-GATE: Percolating high-octave (+/-2) 2-vs-3-vs-5 universal cosmic polyrhythmic cluster!",
        { "CUTOFF", "VCA DEC", "RHY 2-4", "DELAY" }, {
            {"poly_mode", 1.0f}, {"osca_wt", 1.0f}, {"oscb_wt", 2.0f}, {"osca_oct", 0.0f},
            {"osca_semi", 12.0f}, {"oscb_semi", 7.0f}, {"osca_warp_amt", 0.87f}, {"osca_wt_pos", 0.73f},
            {"oscb_warp_amt", 0.80f}, {"oscb_wt_pos", 0.67f},
            {"osca_level", 0.76f}, {"osca_blend", 0.56f}, {"osca_detune", 0.44f}, {"oscb_level", 0.74f}, {"oscb_blend", 0.52f}, {"oscb_detune", 0.42f},
            {"flt_mode", 4.0f}, {"flt_cutoff", 1350.0f}, {"flt_res", 0.46f}, {"mod1_amt", 0.62f}, {"sub_level", 0.84f},
            {"env1_attack", 0.002f}, {"env1_decay", 0.24f}, {"env1_release", 0.16f},
            {"env2_attack", 0.003f}, {"env2_decay", 0.18f},
            {"mod2_amt", 0.0f}, {"mod3_amt", 0.50f}, {"mod4_amt", 0.25f}, {"mod5_amt", 0.75f},
            {"mod6_amt", 0.33f}, {"mod7_amt", -0.17f}, {"mod8_amt", 0.67f}, {"osca_pan", 0.17f},
            {"osca_width", 0.93f}, {"oscb_width", 0.87f}, {"flt_fat", 0.73f}, {"flt_drive", 0.60f},
            {"lfo1_shape", 1.0f}, {"lfo2_shape", 2.0f}, {"lfo3_shape", 2.0f}, {"sub_shape", 2.0f},
            {"lfo1_rate", 18.0f}, {"sub_direct", 1.0f}, {"flt2_on", 1.0f}, {"flt2_mode", 0.0f},
            {"fx_delay_on", 1.0f}, {"fx_delay_mix", 0.28f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.26f}
        });
    pushPreset(list, Model_Subharmonix, "Lead", "Slip & Fall Pluck",
        "Official Manual p.46 SLIP & FALL: Inverted negative VCF EG AMT (-0.64) reverse-blooming polyrhythmic pluck!",
        { "VCF EG-", "CUTOFF", "TEMPO", "DELAY" }, {
            {"poly_mode", 1.0f}, {"osca_wt", 2.0f}, {"oscb_wt", 1.0f}, {"osca_oct", -1.0f},
            {"osca_semi", 0.0f}, {"oscb_semi", 5.0f}, {"osca_warp_amt", 0.87f}, {"osca_wt_pos", 0.80f},
            {"osca_level", 0.78f}, {"osca_blend", 0.62f}, {"osca_detune", 0.48f}, {"oscb_level", 0.72f}, {"oscb_blend", 0.54f}, {"oscb_detune", 0.42f},
            {"flt_mode", 1.0f}, {"flt_cutoff", 3600.0f}, {"flt_res", 0.44f}, {"mod1_amt", -0.64f}, {"sub_level", 0.86f},
            {"env1_attack", 0.004f}, {"env1_decay", 0.38f}, {"env1_release", 0.16f},
            {"env2_attack", 0.008f}, {"env2_decay", 0.32f},
            {"mod2_amt", 0.50f}, {"mod3_amt", 0.25f}, {"mod4_amt", 0.0f}, {"mod5_amt", -0.25f},
            {"mod6_amt", 0.42f}, {"mod7_amt", 0.17f}, {"mod8_amt", -0.17f}, {"osca_pan", 0.0f},
            {"osca_width", 0.87f}, {"oscb_width", 0.80f}, {"lfo1_shape", 1.0f}, {"lfo2_shape", 2.0f}, {"lfo3_shape", 0.0f}, {"sub_shape", 0.0f},
            {"lfo1_rate", 14.0f}, {"sub_direct", 1.0f}, {"flt2_on", 1.0f}, {"flt2_mode", 0.0f},
            {"fx_delay_on", 1.0f}, {"fx_delay_mix", 0.24f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.22f}
        });
    pushPreset(list, Model_Subharmonix, "Lead", "Point Zero Bell Sync",
        "Official Manual p.46 POINT ZERO: Patch #2 VCF EG->VCO1 PWM + shimmering unison subharmonic polyrhythm lead!",
        { "CUTOFF", "VCF->PWM", "TEMPO", "REVERB" }, {
            {"poly_mode", 1.0f}, {"osca_wt", 0.0f}, {"oscb_wt", 1.0f}, {"osca_oct", -1.0f},
            {"osca_semi", 0.0f}, {"oscb_semi", 12.0f}, {"osca_warp_amt", 0.87f}, {"osca_wt_pos", 0.67f},
            {"osca_level", 0.80f}, {"osca_blend", 0.58f}, {"osca_detune", 0.46f}, {"oscb_level", 0.72f}, {"oscb_blend", 0.50f}, {"oscb_detune", 0.38f},
            {"flt_mode", 3.0f}, {"flt_cutoff", 1650.0f}, {"flt_res", 0.48f}, {"mod1_amt", 0.64f}, {"sub_level", 0.84f},
            {"env1_attack", 0.003f}, {"env1_decay", 0.32f}, {"env1_release", 0.16f},
            {"env2_attack", 0.012f}, {"env2_decay", 0.28f},
            {"mod2_amt", 0.0f}, {"mod3_amt", 0.58f}, {"mod4_amt", 0.33f}, {"mod5_amt", 0.83f},
            {"mod6_amt", 0.0f}, {"mod7_amt", 0.25f}, {"mod8_amt", 0.58f}, {"osca_pan", 0.33f},
            {"osca_width", 0.87f}, {"oscb_width", 0.73f}, {"lfo1_shape", 1.0f}, {"lfo2_shape", 2.0f}, {"lfo3_shape", 0.0f}, {"sub_shape", 0.0f},
            {"lfo1_rate", 15.0f}, {"sub_direct", 1.0f}, {"flt2_on", 1.0f}, {"flt2_mode", 2.0f},
            {"fx_delay_on", 1.0f}, {"fx_delay_mix", 0.22f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.26f}
        });
    pushPreset(list, Model_Subharmonix, "Lead", "Rhythmicon Direct Lead",
        "Direct playable (PLAY=OFF) soaring 6-oscillator Moog Saw + Audio-Rate Sub1->PWM solo lead with Ladder bite!",
        { "CUTOFF", "RESO", "VCO2 FREQ", "DELAY" }, {
            {"poly_mode", 1.0f}, {"osca_wt", 1.0f}, {"oscb_wt", 2.0f}, {"osca_oct", -1.0f},
            {"osca_semi", 0.0f}, {"oscb_semi", 7.0f}, {"oscb_fine", 6.0f}, {"osca_warp_amt", 0.93f}, {"osca_wt_pos", 0.87f},
            {"osca_level", 0.86f}, {"osca_blend", 0.62f}, {"osca_detune", 0.44f}, {"oscb_level", 0.74f}, {"oscb_blend", 0.52f}, {"oscb_detune", 0.34f},
            {"flt_mode", 1.0f}, {"flt_cutoff", 1850.0f}, {"flt_res", 0.42f}, {"mod1_amt", 0.58f}, {"sub_level", 0.86f},
            {"env1_attack", 0.004f}, {"env1_decay", 0.95f}, {"env1_release", 0.22f},
            {"env2_attack", 0.006f}, {"env2_decay", 0.48f},
            {"sub_direct", 0.0f}, {"flt2_on", 0.0f}, {"flt2_mode", 5.0f},
            {"fx_delay_on", 1.0f}, {"fx_delay_mix", 0.24f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.22f}
        });

    // =========================================================================
    // 34. MELLO MICRO (Mellotron M4000D Micro — Dual-Bank Master-Tape Keyboard!)
    //     Official Sound Card 01 (16 Iconic Mellotron MkI/MkII/M300/M400 & Chamberlin Tapes!)
    //     5 Bass + 5 Keys + 5 Lead
    // =========================================================================
    // --- BASS (5) ---
    pushPreset(list, Model_MelloMicro, "Bass", "M400 Deep Cello Bass",
        "Deep woody M400 Cello blended with M300 Strings B Low (-1 oct LOW) through warm 1963 MkII tube preamp!",
        { "TONE", "A/B MIX", "FLUTTER", "AGE" }, {
            {"poly_mode", 0.0f}, {"osca_wt_pos", 3.0f / 15.0f}, {"oscb_wt_pos", 4.0f / 15.0f}, {"osca_blend", 0.35f},
            {"osca_oct", -1.0f}, {"mod1_amt", 0.0f}, {"sub_level", 0.88f}, {"flt_cutoff", 3200.0f},
            {"flt_mode", 0.0f}, {"osca_warp_mode", 1.0f}, {"flt_drive", 0.26f}, {"flt_fat", 0.30f}, {"sub_direct", 1.0f},
            {"env1_attack", 0.018f}, {"env1_decay", 0.50f}, {"env1_sustain", 0.96f}, {"env1_release", 0.24f}
        });
    pushPreset(list, Model_MelloMicro, "Bass", "Half-Speed Strings Sub",
        "Haunting M4000D Half-Speed (1/2x varispeed!) M300 Strings B Low + M400 Cello cinematic dark tape sub-bass!",
        { "TONE", "SPEED", "FLUTTER", "REVERB" }, {
            {"poly_mode", 0.0f}, {"osca_wt_pos", 4.0f / 15.0f}, {"oscb_wt_pos", 3.0f / 15.0f}, {"osca_blend", 0.40f},
            {"osca_oct", 0.0f}, {"mod1_amt", 0.0f}, {"sub_level", 0.90f}, {"flt_cutoff", 2600.0f},
            {"flt_mode", 1.0f}, {"osca_warp_mode", 1.0f}, {"flt_drive", 0.36f}, {"flt_fat", 0.42f}, {"sub_direct", 1.0f},
            {"env1_attack", 0.025f}, {"env1_decay", 0.55f}, {"env1_sustain", 0.96f}, {"env1_release", 0.28f},
            {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.18f}
        });
    pushPreset(list, Model_MelloMicro, "Bass", "Chamberlin Bowed Bass",
        "Dusty 1950s Harry Chamberlin M-Series Cello + M400 2 Brass through lo-fi Chamberlin magnetic tape head!",
        { "TONE", "A/B MIX", "AGE", "FLUTTER" }, {
            {"poly_mode", 0.0f}, {"osca_wt_pos", 15.0f / 15.0f}, {"oscb_wt_pos", 9.0f / 15.0f}, {"osca_blend", 0.28f},
            {"osca_oct", -1.0f}, {"mod1_amt", 0.0f}, {"sub_level", 0.88f}, {"flt_cutoff", 2900.0f},
            {"flt_mode", 0.0f}, {"osca_warp_mode", 2.0f}, {"flt_drive", 0.38f}, {"flt_fat", 0.52f}, {"sub_direct", 1.0f},
            {"env1_attack", 0.016f}, {"env1_decay", 0.50f}, {"env1_sustain", 0.95f}, {"env1_release", 0.22f}
        });
    pushPreset(list, Model_MelloMicro, "Bass", "Cathedral Pedal Organ",
        "Monumental M400 Pipe Organ + M400 Cello in LOW octave delivering rich 16-foot church pedal tape bass!",
        { "TONE", "A/B MIX", "AGE", "REVERB" }, {
            {"poly_mode", 0.0f}, {"osca_wt_pos", 11.0f / 15.0f}, {"oscb_wt_pos", 3.0f / 15.0f}, {"osca_blend", 0.32f},
            {"osca_oct", -1.0f}, {"mod1_amt", 0.0f}, {"sub_level", 0.86f}, {"flt_cutoff", 4200.0f},
            {"flt_mode", 0.0f}, {"osca_warp_mode", 0.0f}, {"flt_drive", 0.18f}, {"flt_fat", 0.24f}, {"sub_direct", 1.0f},
            {"env1_attack", 0.015f}, {"env1_decay", 0.45f}, {"env1_sustain", 0.96f}, {"env1_release", 0.28f},
            {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.24f}
        });
    pushPreset(list, Model_MelloMicro, "Bass", "MkII Half-Speed Brass",
        "Brooding Half-Speed (1/2x) 1963 MkII Brass + M400 2 Brass tape horn bass with warm vintage grit!",
        { "TONE", "A/B MIX", "FLUTTER", "AGE" }, {
            {"poly_mode", 0.0f}, {"osca_wt_pos", 8.0f / 15.0f}, {"oscb_wt_pos", 9.0f / 15.0f}, {"osca_blend", 0.45f},
            {"osca_oct", 0.0f}, {"mod1_amt", 0.0f}, {"sub_level", 0.86f}, {"flt_cutoff", 3100.0f},
            {"flt_mode", 1.0f}, {"osca_warp_mode", 1.0f}, {"flt_drive", 0.32f}, {"flt_fat", 0.38f}, {"sub_direct", 1.0f},
            {"env1_attack", 0.012f}, {"env1_decay", 0.48f}, {"env1_sustain", 0.95f}, {"env1_release", 0.22f}
        });

    // --- KEYS (5) ---
    pushPreset(list, Model_MelloMicro, "Keys", "M400 3 Violins Classic",
        "THE legendary prog-rock Mellotron sound: M400 3 Violins blended with M400 16 Violins & silky hall reverb!",
        { "A/B MIX", "TONE", "FLUTTER", "REVERB" }, {
            {"poly_mode", 0.0f}, {"osca_wt_pos", 1.0f / 15.0f}, {"oscb_wt_pos", 5.0f / 15.0f}, {"osca_blend", 0.30f},
            {"osca_oct", 0.0f}, {"mod1_amt", 0.0f}, {"sub_level", 0.86f}, {"flt_cutoff", 6400.0f},
            {"flt_mode", 0.0f}, {"osca_warp_mode", 0.0f}, {"flt_drive", 0.28f}, {"flt_fat", 0.26f}, {"sub_direct", 1.0f},
            {"env1_attack", 0.032f}, {"env1_decay", 0.55f}, {"env1_sustain", 0.96f}, {"env1_release", 0.34f},
            {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.28f}
        });
    pushPreset(list, Model_MelloMicro, "Keys", "8 Voice Prog Choir",
        "Iconic M400 8 Voice Choir layered with M400 4V Female Choir for haunting 1970s symphonic tape vocals!",
        { "A/B MIX", "TONE", "FLUTTER", "REVERB" }, {
            {"poly_mode", 0.0f}, {"osca_wt_pos", 2.0f / 15.0f}, {"oscb_wt_pos", 6.0f / 15.0f}, {"osca_blend", 0.36f},
            {"osca_oct", 0.0f}, {"mod1_amt", 0.0f}, {"sub_level", 0.86f}, {"flt_cutoff", 5600.0f},
            {"flt_mode", 0.0f}, {"osca_warp_mode", 0.0f}, {"flt_drive", 0.30f}, {"flt_fat", 0.28f}, {"sub_direct", 1.0f},
            {"env1_attack", 0.045f}, {"env1_decay", 0.60f}, {"env1_sustain", 0.96f}, {"env1_release", 0.38f},
            {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.32f}
        });
    pushPreset(list, Model_MelloMicro, "Keys", "Rev Organ & M300 Strings",
        "Official M4000D Micro signature dual-TFT pairing: Bank A MkI Rev Organ Loop + Bank B M300 Strings B Low!",
        { "A/B MIX", "TONE", "FLUTTER", "REVERB" }, {
            {"poly_mode", 0.0f}, {"osca_wt_pos", 10.0f / 15.0f}, {"oscb_wt_pos", 4.0f / 15.0f}, {"osca_blend", 0.50f},
            {"osca_oct", 0.0f}, {"mod1_amt", 0.0f}, {"sub_level", 0.86f}, {"flt_cutoff", 5800.0f},
            {"flt_mode", 0.0f}, {"osca_warp_mode", 1.0f}, {"flt_drive", 0.24f}, {"flt_fat", 0.28f}, {"sub_direct", 1.0f},
            {"env1_attack", 0.016f}, {"env1_decay", 0.50f}, {"env1_sustain", 0.96f}, {"env1_release", 0.30f},
            {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.26f}
        });
    pushPreset(list, Model_MelloMicro, "Keys", "M400 '66 Celeste & Boys",
        "Magical music-box nostalgia pairing delicate M400 '66 Celeste chime with ethereal M400 Boys Choir!",
        { "A/B MIX", "TONE", "DELAY", "REVERB" }, {
            {"poly_mode", 0.0f}, {"osca_wt_pos", 12.0f / 15.0f}, {"oscb_wt_pos", 7.0f / 15.0f}, {"osca_blend", 0.44f},
            {"osca_oct", 0.0f}, {"mod1_amt", 0.0f}, {"sub_level", 0.88f}, {"flt_cutoff", 7600.0f},
            {"flt_mode", 0.0f}, {"osca_warp_mode", 0.0f}, {"flt_drive", 0.22f}, {"flt_fat", 0.22f}, {"sub_direct", 1.0f},
            {"env1_attack", 0.006f}, {"env1_decay", 0.70f}, {"env1_sustain", 0.85f}, {"env1_release", 0.36f},
            {"fx_delay_on", 1.0f}, {"fx_delay_mix", 0.20f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.30f}
        });
    pushPreset(list, Model_MelloMicro, "Keys", "Half-Speed Ghost Choir",
        "Dreamy Radiohead/Boards-of-Canada Half-Speed (1/2x) 8 Voice Choir + 3 Violins w/ rich capstan flutter & age!",
        { "FLUTTER", "AGE", "TONE", "REVERB" }, {
            {"poly_mode", 0.0f}, {"osca_wt_pos", 2.0f / 15.0f}, {"oscb_wt_pos", 1.0f / 15.0f}, {"osca_blend", 0.42f},
            {"osca_oct", 1.0f}, {"mod1_amt", 0.0f}, {"sub_level", 0.88f}, {"flt_cutoff", 4200.0f},
            {"flt_mode", 1.0f}, {"osca_warp_mode", 2.0f}, {"flt_drive", 0.56f}, {"flt_fat", 0.54f}, {"sub_direct", 1.0f},
            {"env1_attack", 0.065f}, {"env1_decay", 0.65f}, {"env1_sustain", 0.96f}, {"env1_release", 0.42f},
            {"fx_chorus_on", 1.0f}, {"fx_chorus_mix", 0.20f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.34f}
        });

    // --- LEAD (5) ---
    pushPreset(list, Model_MelloMicro, "Lead", "Strawberry MkII Flute",
        "The immortal 1967 MkII Flute lead with breathy chiff attack, 5.3 Hz tape vibrato & warm British tube preamp!",
        { "TONE", "FLUTTER", "PITCH", "REVERB" }, {
            {"poly_mode", 0.0f}, {"osca_wt_pos", 0.0f}, {"oscb_wt_pos", 14.0f / 15.0f}, {"osca_blend", 0.14f},
            {"osca_oct", 0.0f}, {"mod1_amt", 0.0f}, {"sub_level", 0.88f}, {"flt_cutoff", 6200.0f},
            {"flt_mode", 0.0f}, {"osca_warp_mode", 1.0f}, {"flt_drive", 0.32f}, {"flt_fat", 0.30f}, {"sub_direct", 1.0f},
            {"env1_attack", 0.012f}, {"env1_decay", 0.48f}, {"env1_sustain", 0.96f}, {"env1_release", 0.24f},
            {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.24f}
        });
    pushPreset(list, Model_MelloMicro, "Lead", "Chamberlin 500 Solo Flute",
        "Intimate 1950s Harry Chamberlin Music Master 500 wooden flute soaked in lo-fi magnetic tape warmth & hiss!",
        { "TONE", "AGE", "FLUTTER", "DELAY" }, {
            {"poly_mode", 0.0f}, {"osca_wt_pos", 14.0f / 15.0f}, {"oscb_wt_pos", 0.0f}, {"osca_blend", 0.12f},
            {"osca_oct", 0.0f}, {"mod1_amt", 0.0f}, {"sub_level", 0.88f}, {"flt_cutoff", 4800.0f},
            {"flt_mode", 0.0f}, {"osca_warp_mode", 2.0f}, {"flt_drive", 0.44f}, {"flt_fat", 0.56f}, {"sub_direct", 1.0f},
            {"env1_attack", 0.014f}, {"env1_decay", 0.50f}, {"env1_sustain", 0.95f}, {"env1_release", 0.26f},
            {"fx_delay_on", 1.0f}, {"fx_delay_mix", 0.22f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.24f}
        });
    pushPreset(list, Model_MelloMicro, "Lead", "MkII Big-Band Brass Lead",
        "Punchy 1963 British MkII Brass + M400 2 Brass tape horn lead with raw analog tape saturation!",
        { "TONE", "A/B MIX", "AGE", "REVERB" }, {
            {"poly_mode", 0.0f}, {"osca_wt_pos", 8.0f / 15.0f}, {"oscb_wt_pos", 9.0f / 15.0f}, {"osca_blend", 0.25f},
            {"osca_oct", 0.0f}, {"mod1_amt", 0.0f}, {"sub_level", 0.86f}, {"flt_cutoff", 6800.0f},
            {"flt_mode", 0.0f}, {"osca_warp_mode", 1.0f}, {"flt_drive", 0.24f}, {"flt_fat", 0.34f}, {"sub_direct", 1.0f},
            {"env1_attack", 0.010f}, {"env1_decay", 0.46f}, {"env1_sustain", 0.95f}, {"env1_release", 0.22f},
            {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.22f}
        });
    pushPreset(list, Model_MelloMicro, "Lead", "M400 Motor Vibes Solo",
        "Warm M400 Vibraphone with authentic 5.7 Hz motor tremolo gently kissed by MkII Flute air shimmer!",
        { "A/B MIX", "TONE", "DELAY", "REVERB" }, {
            {"poly_mode", 0.0f}, {"osca_wt_pos", 13.0f / 15.0f}, {"oscb_wt_pos", 0.0f}, {"osca_blend", 0.22f},
            {"osca_oct", 0.0f}, {"mod1_amt", 0.0f}, {"sub_level", 0.88f}, {"flt_cutoff", 6500.0f},
            {"flt_mode", 0.0f}, {"osca_warp_mode", 0.0f}, {"flt_drive", 0.22f}, {"flt_fat", 0.24f}, {"sub_direct", 1.0f},
            {"env1_attack", 0.005f}, {"env1_decay", 0.75f}, {"env1_sustain", 0.86f}, {"env1_release", 0.32f},
            {"fx_delay_on", 1.0f}, {"fx_delay_mix", 0.22f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.26f}
        });
    pushPreset(list, Model_MelloMicro, "Lead", "Crimson Cello & Flute",
        "Iconic 1970s progressive rock lead crossfading MkII Flute (Bank A) with gritty M400 Cello (Bank B)!",
        { "A/B MIX", "TONE", "FLUTTER", "REVERB" }, {
            {"poly_mode", 0.0f}, {"osca_wt_pos", 0.0f}, {"oscb_wt_pos", 3.0f / 15.0f}, {"osca_blend", 0.46f},
            {"osca_oct", 0.0f}, {"mod1_amt", 0.0f}, {"sub_level", 0.86f}, {"flt_cutoff", 5400.0f},
            {"flt_mode", 0.0f}, {"osca_warp_mode", 1.0f}, {"flt_drive", 0.34f}, {"flt_fat", 0.34f}, {"sub_direct", 1.0f},
            {"env1_attack", 0.018f}, {"env1_decay", 0.52f}, {"env1_sustain", 0.96f}, {"env1_release", 0.30f},
            {"fx_delay_on", 1.0f}, {"fx_delay_mix", 0.18f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.28f}
        });

    // =========================================================================
    // 35. MATRIX II — 15 ICONIC ANALOG 16x16 MATRIX MODULAR PRESETS (5 Bass / 5 Keys / 5 Lead)
    // =========================================================================
    pushPreset(list, Model_MatrixII, "Bass", "Berlin Matrix Acid",
        "Pounding Berlin dark-techno analog bassline with Sharkfin Osc 1, Super-Saw Osc 2, gritty 24dB LPF & BBD slap delay!",
        { "LPF", "RES", "DRIVE", "BBD FX" }, {
            {"poly_mode", 1.0f}, {"osca_wt", 0.0f}, {"osca_oct", -1.0f}, {"oscb_oct", -1.0f}, {"oscb_fine", 6.0f},
            {"osca_wt_pos", 0.72f}, {"osca_level", 0.76f}, {"osca_blend", 0.62f}, {"oscb_wt_pos", 0.55f}, {"oscb_level", 0.32f}, {"oscb_blend", 0.70f},
            {"flt2_cutoff", 22.0f}, {"flt_cutoff", 560.0f}, {"flt_res", 0.56f}, {"flt_drive", 0.54f}, {"flt_mode", 2.0f}, {"flt_keytrack", 0.45f},
            {"mod1_amt", 0.64f}, {"env1_attack", 0.006f}, {"env1_sustain", 0.52f}, {"env1_decay", 0.28f}, {"env1_release", 0.16f},
            {"flt2_on", 0.0f}, {"flt2_mode", 1.0f}, {"fx_delay_time_l", 0.22f}, {"fx_delay_fb", 0.32f}, {"flt_fat", 0.18f},
            {"osca_width", 0.88f}, {"osca_pan", 0.42f}, {"oscb_pan", 0.58f}, {"flt2_res", 0.40f}, {"sub_on", 0.0f}
        });
    pushPreset(list, Model_MatrixII, "Bass", "Sharkfin Sub Pulse",
        "Massive sub-octave Osc 1 Inverted Sharkfin Sine + narrow PWM Pulse driven through warm low-tilt analog output!",
        { "SHAPE", "LPF", "TILT", "SUB" }, {
            {"poly_mode", 1.0f}, {"osca_wt", 0.0f}, {"osca_oct", -1.0f}, {"oscb_oct", -1.0f},
            {"osca_wt_pos", 0.24f}, {"osca_level", 0.58f}, {"osca_blend", 0.90f}, {"oscb_level", 0.18f}, {"oscb_blend", 0.28f},
            {"sub_direct", 1.0f}, {"sub_level", 0.52f},
            {"flt2_cutoff", 20.0f}, {"flt_cutoff", 420.0f}, {"flt_res", 0.28f}, {"flt_drive", 0.44f}, {"flt_mode", 2.0f}, {"flt_keytrack", 0.50f},
            {"mod1_amt", 0.42f}, {"env1_attack", 0.006f}, {"env1_sustain", 0.78f}, {"env1_decay", 0.36f}, {"env1_release", 0.18f},
            {"flt_fat", 0.06f}, {"osca_width", 0.90f}, {"osca_pan", 0.46f}, {"oscb_pan", 0.54f}, {"flt2_res", 0.26f}, {"sub_on", 0.0f}
        });
    pushPreset(list, Model_MatrixII, "Bass", "Super-Saw Sync Bass",
        "Aggressive OSC 2 -> OSC 1 Hard Sync + Dual Super-Saw industrial bass with punchy Trapezoid filter bark!",
        { "SYNC", "LPF", "DRIVE", "DELAY" }, {
            {"poly_mode", 1.0f}, {"osca_wt", 5.0f}, {"osca_oct", -1.0f}, {"oscb_oct", -1.0f}, {"oscb_semi", 5.0f},
            {"osca_warp_mode", 1.0f}, {"osca_wt_pos", 0.65f}, {"osca_level", 0.62f}, {"osca_blend", 0.42f},
            {"oscb_wt_pos", 0.88f}, {"oscb_level", 0.30f}, {"oscb_blend", 0.85f}, {"mod5_amt", 0.22f},
            {"flt2_cutoff", 24.0f}, {"flt_cutoff", 780.0f}, {"flt_res", 0.42f}, {"flt_drive", 0.62f}, {"flt_mode", 2.0f},
            {"mod1_amt", 0.62f}, {"env1_attack", 0.006f}, {"env1_sustain", 0.58f}, {"env1_decay", 0.30f}, {"env1_release", 0.16f},
            {"flt2_on", 0.0f}, {"flt2_mode", 0.0f}, {"fx_delay_time_l", 0.18f}, {"fx_delay_fb", 0.28f}, {"flt_fat", 0.16f},
            {"osca_width", 0.86f}, {"osca_pan", 0.40f}, {"oscb_pan", 0.60f}, {"flt2_res", 0.45f}, {"sub_on", 0.0f}
        });
    pushPreset(list, Model_MatrixII, "Bass", "BBD Dub Ring Bass",
        "Deep subterranean dub-techno bass accented by subtle 4-quadrant Ring Mod grit & dark BBD echo tails!",
        { "RING", "LPF", "BBD TIME", "FDBK" }, {
            {"poly_mode", 1.0f}, {"osca_wt", 3.0f}, {"oscb_wt", 0.0f}, {"osca_oct", -1.0f}, {"oscb_oct", -1.0f}, {"oscb_semi", 7.0f},
            {"osca_wt_pos", 0.55f}, {"osca_level", 0.68f}, {"osca_blend", 0.68f}, {"oscb_blend", 0.48f}, {"osca_warp_amt", 0.32f},
            {"flt2_cutoff", 24.0f}, {"flt_cutoff", 480.0f}, {"flt_res", 0.46f}, {"flt_drive", 0.46f}, {"flt_mode", 2.0f},
            {"mod1_amt", 0.55f}, {"env1_attack", 0.006f}, {"env1_sustain", 0.38f}, {"env1_decay", 0.26f}, {"env1_release", 0.22f},
            {"flt2_on", 0.0f}, {"flt2_mode", 1.0f}, {"fx_delay_time_l", 0.38f}, {"fx_delay_fb", 0.56f}, {"flt_fat", 0.36f},
            {"osca_width", 0.88f}, {"osca_pan", 0.35f}, {"oscb_pan", 0.65f}, {"flt2_res", 0.38f}, {"sub_on", 0.0f}
        });
    pushPreset(list, Model_MatrixII, "Bass", "Self-Osc 808 Sub",
        "Pure sinewave self-oscillating multimode filter (RES >= 7) tuned via KEYC for booming modular 808 bass!",
        { "LPF", "RES", "DECAY", "DRIVE" }, {
            {"poly_mode", 1.0f}, {"osca_wt", 7.0f}, {"osca_oct", -1.0f},
            {"osca_wt_pos", 0.50f}, {"osca_level", 0.24f}, {"osca_blend", 0.72f}, {"oscb_level", 0.0f}, {"oscb_blend", 0.14f},
            {"flt2_cutoff", 20.0f}, {"flt_cutoff", 210.0f}, {"flt_res", 0.76f}, {"flt_drive", 0.42f}, {"flt_mode", 2.0f}, {"flt_keytrack", 1.0f},
            {"mod1_amt", 0.38f}, {"env1_attack", 0.006f}, {"env1_sustain", 0.62f}, {"env1_decay", 0.52f}, {"env1_release", 0.24f},
            {"flt_fat", 0.08f}, {"osca_width", 0.88f}, {"osca_pan", 0.48f}, {"oscb_pan", 0.52f}, {"flt2_res", 0.32f}, {"sub_on", 0.0f}
        });

    // 5 Keys
    pushPreset(list, Model_MatrixII, "Keys", "112dB Tape Drone Pad",
        "Lush Baltic analog polysynth pad floating on high-feedback Tape Reverb drone wash & slow Osc 3 waveshape drift!",
        { "LPF", "SHP MOD", "REV TIME", "REV FB" }, {
            {"poly_mode", 0.0f}, {"osca_wt", 1.0f}, {"osca_oct", 0.0f}, {"oscb_oct", 0.0f}, {"oscb_fine", 10.0f},
            {"osca_wt_pos", 0.62f}, {"osca_level", 0.56f}, {"osca_blend", 0.68f}, {"oscb_wt_pos", 0.74f}, {"oscb_level", 0.38f}, {"oscb_blend", 0.68f},
            {"lfo1_rate", 1.2f}, {"sub_level", 0.42f}, {"mod2_amt", 0.24f}, {"mod4_amt", 0.42f},
            {"flt2_cutoff", 90.0f}, {"flt_cutoff", 2100.0f}, {"flt_res", 0.28f}, {"flt_drive", 0.26f}, {"flt_mode", 2.0f}, {"flt_keytrack", 0.55f},
            {"mod1_amt", 0.34f}, {"env1_attack", 0.32f}, {"env1_sustain", 0.88f}, {"env1_decay", 0.90f}, {"env1_release", 0.85f},
            {"flt2_on", 1.0f}, {"flt2_mode", 0.0f}, {"fx_delay_time_l", 0.68f}, {"fx_delay_fb", 0.78f}, {"flt_fat", 0.56f},
            {"osca_width", 0.84f}, {"osca_pan", 0.22f}, {"oscb_pan", 0.78f}, {"flt2_res", 0.54f}, {"sub_on", 0.0f}
        });
    pushPreset(list, Model_MatrixII, "Keys", "Input 2 Invert Autopan",
        "Official Manual p.22 patch: Scope Out normalled to Input 2 Invert driving opposite Ch1/Ch2 stereo autopanning!",
        { "PAN RATE", "LPF", "RES", "REVERB" }, {
            {"poly_mode", 0.0f}, {"osca_wt", 2.0f}, {"sub_on", 1.0f}, {"osca_oct", 0.0f}, {"oscb_oct", 0.0f}, {"oscb_fine", 6.0f},
            {"osca_wt_pos", 0.58f}, {"osca_level", 0.68f}, {"osca_blend", 0.54f}, {"oscb_wt_pos", 0.48f}, {"oscb_blend", 0.58f},
            {"lfo1_rate", 3.6f}, {"sub_level", 0.62f}, {"mod8_amt", 0.78f}, {"mod2_amt", 0.16f},
            {"flt2_cutoff", 60.0f}, {"flt_cutoff", 2600.0f}, {"flt_res", 0.30f}, {"flt_drive", 0.28f}, {"flt_mode", 2.0f},
            {"mod1_amt", 0.42f}, {"env1_attack", 0.045f}, {"env1_sustain", 0.82f}, {"env1_decay", 0.62f}, {"env1_release", 0.58f},
            {"flt2_on", 1.0f}, {"flt2_mode", 0.0f}, {"fx_delay_time_l", 0.52f}, {"fx_delay_fb", 0.58f}, {"flt_fat", 0.40f},
            {"osca_width", 0.86f}, {"osca_pan", 0.06f}, {"oscb_pan", 0.94f}, {"flt2_res", 0.52f}
        });
    pushPreset(list, Model_MatrixII, "Keys", "4-Quad Metallic Bells",
        "Shimmering 4-quadrant Ring Modulator (Osc1 x Osc2 +19st) crystalline modular keys with Stereo Tape Delay!",
        { "RING LVL", "LPF", "DELAY", "DECAY" }, {
            {"poly_mode", 0.0f}, {"osca_wt", 3.0f}, {"oscb_wt", 0.0f}, {"osca_oct", 0.0f}, {"oscb_oct", 1.0f}, {"oscb_semi", 7.0f},
            {"osca_wt_pos", 0.50f}, {"osca_level", 0.28f}, {"osca_blend", 0.78f}, {"oscb_level", 0.20f}, {"oscb_blend", 0.62f},
            {"osca_warp_amt", 0.76f},
            {"flt2_cutoff", 160.0f}, {"flt_cutoff", 5200.0f}, {"flt_res", 0.24f}, {"flt_drive", 0.22f}, {"flt_mode", 2.0f}, {"flt_keytrack", 0.65f},
            {"mod1_amt", 0.46f}, {"env1_attack", 0.006f}, {"env1_sustain", 0.22f}, {"env1_decay", 0.68f}, {"env1_release", 0.72f},
            {"flt2_on", 0.0f}, {"flt2_mode", 0.0f}, {"fx_delay_time_l", 0.36f}, {"fx_delay_fb", 0.48f}, {"flt_fat", 0.42f},
            {"osca_width", 0.86f}, {"osca_pan", 0.24f}, {"oscb_pan", 0.76f}, {"flt2_res", 0.62f}, {"sub_on", 0.0f}
        });
    pushPreset(list, Model_MatrixII, "Keys", "Bandpass Velvet Keys",
        "Unique serial HPF + LPF tuned as a sweeping resonant Bandpass (CV:BOTH) for warm, vocal analog keys!",
        { "HPF", "LPF", "RES", "REVERB" }, {
            {"poly_mode", 0.0f}, {"osca_wt", 0.0f}, {"osca_oct", 0.0f}, {"oscb_oct", 0.0f}, {"oscb_fine", 5.0f},
            {"osca_wt_pos", 0.66f}, {"osca_level", 0.68f}, {"osca_blend", 0.56f}, {"oscb_wt_pos", 0.42f}, {"oscb_blend", 0.62f},
            {"flt2_cutoff", 280.0f}, {"flt_cutoff", 2400.0f}, {"flt_res", 0.46f}, {"flt_drive", 0.30f}, {"flt_mode", 0.0f}, {"flt_keytrack", 0.60f},
            {"mod1_amt", 0.44f}, {"env1_attack", 0.012f}, {"env1_sustain", 0.62f}, {"env1_decay", 0.54f}, {"env1_release", 0.46f},
            {"flt2_on", 1.0f}, {"flt2_mode", 0.0f}, {"fx_delay_time_l", 0.48f}, {"fx_delay_fb", 0.54f}, {"flt_fat", 0.36f},
            {"osca_width", 0.86f}, {"osca_pan", 0.30f}, {"oscb_pan", 0.70f}, {"flt2_res", 0.54f}, {"sub_on", 0.0f}
        });
    pushPreset(list, Model_MatrixII, "Keys", "Looping Trapezoid Chords",
        "Auto-cycling Trapezoid EG pulsing polyphonic analog chords with Osc 3 VC-Decay & spacious BBD echo!",
        { "DECAY", "ON", "LPF", "BBD FX" }, {
            {"poly_mode", 0.0f}, {"osca_wt", 6.0f}, {"flt2_parallel", 1.0f}, {"osca_oct", 0.0f}, {"oscb_oct", 0.0f}, {"oscb_fine", 8.0f},
            {"osca_wt_pos", 0.60f}, {"osca_level", 0.66f}, {"osca_blend", 0.52f}, {"oscb_wt_pos", 0.66f}, {"oscb_blend", 0.66f},
            {"lfo1_rate", 2.1f}, {"sub_level", 0.38f}, {"mod8_amt", 0.45f},
            {"flt2_cutoff", 80.0f}, {"flt_cutoff", 1600.0f}, {"flt_res", 0.36f}, {"flt_drive", 0.30f}, {"flt_mode", 2.0f},
            {"mod1_amt", 0.58f}, {"env1_attack", 0.014f}, {"env1_sustain", 0.14f}, {"env1_decay", 0.24f}, {"env1_release", 0.18f},
            {"flt2_on", 0.0f}, {"flt2_mode", 1.0f}, {"fx_delay_time_l", 0.34f}, {"fx_delay_fb", 0.46f}, {"flt_fat", 0.38f},
            {"osca_width", 0.90f}, {"osca_pan", 0.26f}, {"oscb_pan", 0.74f}, {"flt2_res", 0.52f}, {"sub_on", 0.0f}
        });

    // 5 Lead
    pushPreset(list, Model_MatrixII, "Lead", "Hard Sync Matrix Lead",
        "Cutting Baltic mono lead with OSC 2 Hard-Synced to OSC 1 (+7st), Sharkfin edge & Tape Delay trails!",
        { "SYNC PITCH", "LPF", "RES", "DELAY" }, {
            {"poly_mode", 2.0f}, {"glide_time", 0.08f}, {"osca_wt", 0.0f}, {"osca_warp_mode", 1.0f},
            {"osca_oct", 0.0f}, {"oscb_oct", 0.0f}, {"oscb_semi", 7.0f},
            {"osca_wt_pos", 0.78f}, {"osca_level", 0.64f}, {"osca_blend", 0.48f}, {"oscb_wt_pos", 0.64f}, {"oscb_level", 0.40f}, {"oscb_blend", 0.80f},
            {"flt2_cutoff", 65.0f}, {"flt_cutoff", 2200.0f}, {"flt_res", 0.42f}, {"flt_drive", 0.48f}, {"flt_mode", 2.0f}, {"flt_keytrack", 0.65f},
            {"mod1_amt", 0.56f}, {"env1_attack", 0.008f}, {"env1_sustain", 0.82f}, {"env1_decay", 0.42f}, {"env1_release", 0.28f},
            {"flt2_on", 0.0f}, {"flt2_mode", 0.0f}, {"fx_delay_time_l", 0.30f}, {"fx_delay_fb", 0.44f}, {"flt_fat", 0.34f},
            {"osca_width", 0.88f}, {"osca_pan", 0.36f}, {"oscb_pan", 0.64f}, {"flt2_res", 0.58f}, {"sub_on", 0.0f}
        });
    pushPreset(list, Model_MatrixII, "Lead", "S&H Bitcrush Acid Lead",
        "Official Manual p.9 trick: high-rate Sample & Hold clocked into audio range for raw analogue bitcrush lead!",
        { "S&H RATE", "RND LVL", "LPF", "BBD FX" }, {
            {"poly_mode", 1.0f}, {"osca_wt", 4.0f}, {"sub_shape", 1.0f}, {"lfo2_rate", 22.0f}, {"oscb_detune", 0.72f},
            {"osca_oct", 0.0f}, {"oscb_oct", 0.0f}, {"oscb_fine", 8.0f},
            {"osca_wt_pos", 0.68f}, {"osca_level", 0.72f}, {"osca_blend", 0.44f}, {"oscb_wt_pos", 0.70f}, {"oscb_blend", 0.66f},
            {"flt2_cutoff", 95.0f}, {"flt_cutoff", 3200.0f}, {"flt_res", 0.48f}, {"flt_drive", 0.52f}, {"flt_mode", 2.0f},
            {"mod1_amt", 0.52f}, {"mod2_amt", 0.22f}, {"env1_attack", 0.006f}, {"env1_sustain", 0.74f}, {"env1_decay", 0.34f}, {"env1_release", 0.22f},
            {"flt2_on", 0.0f}, {"flt2_mode", 1.0f}, {"fx_delay_time_l", 0.24f}, {"fx_delay_fb", 0.42f}, {"flt_fat", 0.28f},
            {"osca_width", 0.88f}, {"osca_pan", 0.38f}, {"oscb_pan", 0.62f}, {"flt2_res", 0.58f}, {"sub_on", 0.0f}
        });
    pushPreset(list, Model_MatrixII, "Lead", "Dual Super-Saw Rave",
        "Colossal OSC 2 Dual Super-Saw + OSC 1 Sharkfin stack with soaring Tape Reverb for modern electronic leads!",
        { "SHAPE", "LPF", "DRIVE", "REVERB" }, {
            {"poly_mode", 0.0f}, {"osca_wt", 0.0f}, {"osca_oct", 0.0f}, {"oscb_oct", 0.0f}, {"oscb_fine", 12.0f},
            {"osca_wt_pos", 0.82f}, {"osca_level", 0.74f}, {"osca_blend", 0.52f}, {"oscb_wt_pos", 0.96f}, {"oscb_level", 0.44f}, {"oscb_blend", 0.88f},
            {"flt2_cutoff", 110.0f}, {"flt_cutoff", 4200.0f}, {"flt_res", 0.26f}, {"flt_drive", 0.42f}, {"flt_mode", 2.0f}, {"flt_keytrack", 0.60f},
            {"mod1_amt", 0.44f}, {"env1_attack", 0.008f}, {"env1_sustain", 0.84f}, {"env1_decay", 0.48f}, {"env1_release", 0.36f},
            {"flt2_on", 1.0f}, {"flt2_mode", 0.0f}, {"fx_delay_time_l", 0.54f}, {"fx_delay_fb", 0.56f}, {"flt_fat", 0.38f},
            {"osca_width", 0.86f}, {"osca_pan", 0.24f}, {"oscb_pan", 0.76f}, {"flt2_res", 0.60f}, {"sub_on", 0.0f}
        });
    pushPreset(list, Model_MatrixII, "Lead", "Joystick FM Sci-Fi",
        "Cross-FM (Osc2 -> Osc1) + Joystick X/Y morphing shapes & filter frequency with eerie Reverb echo!",
        { "JOY X", "JOY Y", "O2->FM", "REVERB" }, {
            {"poly_mode", 2.0f}, {"glide_time", 0.14f}, {"osca_wt", 5.0f}, {"osca_oct", 0.0f}, {"oscb_oct", 1.0f}, {"oscb_semi", 5.0f},
            {"osca_wt_pos", 0.56f}, {"osca_level", 0.52f}, {"osca_blend", 0.74f}, {"oscb_wt_pos", 0.50f}, {"oscb_blend", 0.62f},
            {"mod5_amt", 0.56f}, {"mod6_amt", 0.68f}, {"mod7_amt", 0.72f}, {"macro1", 0.58f}, {"macro2", 0.60f}, {"macro3", 0.80f}, {"macro4", 0.80f},
            {"flt2_cutoff", 140.0f}, {"flt_cutoff", 2800.0f}, {"flt_res", 0.52f}, {"flt_drive", 0.36f}, {"flt_mode", 2.0f},
            {"mod1_amt", 0.48f}, {"env1_attack", 0.022f}, {"env1_sustain", 0.80f}, {"env1_decay", 0.56f}, {"env1_release", 0.48f},
            {"flt2_on", 1.0f}, {"flt2_mode", 0.0f}, {"fx_delay_time_l", 0.62f}, {"fx_delay_fb", 0.68f}, {"flt_fat", 0.46f},
            {"osca_width", 0.86f}, {"osca_pan", 0.28f}, {"oscb_pan", 0.72f}, {"flt2_res", 0.58f}, {"sub_on", 0.0f}
        });
    pushPreset(list, Model_MatrixII, "Lead", "Pure Sine Self-Osc Whistle",
        "Theremin-like singing self-oscillating filter lead (RES=7.8, KEYC=100%) gliding smoothly over Tape Delay!",
        { "LPF", "RES", "GLIDE", "DELAY" }, {
            {"poly_mode", 2.0f}, {"glide_time", 0.18f}, {"osca_wt", 7.0f}, {"osca_oct", 0.0f},
            {"osca_wt_pos", 0.50f}, {"osca_level", 0.10f}, {"osca_blend", 0.42f}, {"oscb_level", 0.0f}, {"oscb_blend", 0.08f},
            {"lfo1_rate", 5.2f}, {"sub_level", 0.22f}, {"mod3_amt", 0.08f},
            {"flt2_cutoff", 120.0f}, {"flt_cutoff", 880.0f}, {"flt_res", 0.78f}, {"flt_drive", 0.28f}, {"flt_mode", 2.0f}, {"flt_keytrack", 1.0f},
            {"mod1_amt", 0.12f}, {"env1_attack", 0.030f}, {"env1_sustain", 0.90f}, {"env1_decay", 0.52f}, {"env1_release", 0.42f},
            {"flt2_on", 0.0f}, {"flt2_mode", 0.0f}, {"fx_delay_time_l", 0.38f}, {"fx_delay_fb", 0.54f}, {"flt_fat", 0.44f},
            {"osca_width", 0.86f}, {"osca_pan", 0.34f}, {"oscb_pan", 0.66f}, {"flt2_res", 0.56f}, {"sub_on", 0.0f}
        });

    // =========================================================================
    // 36. COSMOGRAPH (u-Tonal Expressive 5-Oscillator West Coast Synth & Dual-Reel Looper)
    //     5 Bass + 5 Keys + 5 Lead
    // =========================================================================
    // --- BASS (5) ---
    pushPreset(list, Model_Cosmograph, "Bass", "West Coast Fold Bass",
        "Punchy monophonic Buchla-style wavefolded sine + sub bass with snappy LPG filter strike and zero mud!",
        { "FOLD", "FILTER", "SUB AMP", "SIZE" }, {
            {"poly_mode", 1.0f}, {"glide_time", 0.03f}, {"osca_wt", 0.0f}, {"osca_oct", -1.0f},
            {"osca_wt_pos", 0.38f}, {"osca_blend", 0.58f}, {"osca_warp_amt", 0.68f}, {"osca_level", 0.86f},
            {"oscb_level", 0.14f}, {"osca_semi", -12.0f}, {"oscb_semi", 7.0f},
            {"sub_shape", 0.0f}, {"sub_oct", -1.0f}, {"sub_level", 0.66f},
            {"flt_mode", 0.0f}, {"flt_cutoff", 620.0f}, {"flt_res", 0.32f}, {"mod2_amt", 0.64f},
            {"env1_attack", 0.004f}, {"env1_release", 0.22f}, {"flt2_parallel", 0.0f},
            {"flt_fat", 0.08f}, {"flt_drive", 0.12f}, {"flt2_mode", 0.0f}, {"flt2_on", 0.0f}, {"sub_on", 0.0f}
        });
    pushPreset(list, Model_Cosmograph, "Bass", "Buchla Vactrol Pluck Bass",
        "Organic Vactrol Staccato low-pass-gate pluck bass excited through short Karplus-Strong comb resonance!",
        { "SIZE", "FOLD", "DELTA T", "FILTER" }, {
            {"poly_mode", 1.0f}, {"osca_wt", 0.0f}, {"osca_oct", -1.0f},
            {"osca_wt_pos", 0.54f}, {"osca_blend", 0.44f}, {"osca_warp_amt", 0.58f}, {"osca_level", 0.86f},
            {"oscb_level", 0.18f}, {"sub_shape", 2.0f}, {"sub_oct", -1.0f}, {"sub_level", 0.52f},
            {"flt_mode", 0.0f}, {"flt_cutoff", 780.0f}, {"flt_res", 0.28f}, {"mod2_amt", 0.72f},
            {"env1_attack", 0.002f}, {"env1_release", 0.34f}, {"flt2_parallel", 1.0f},
            {"fx_delay_time_l", 0.14f}, {"fx_delay_fb", 0.44f}, {"flt_fat", 0.32f},
            {"flt_drive", 0.14f}, {"flt2_mode", 0.0f}, {"flt2_on", 0.0f}, {"sub_on", 0.0f}
        });
    pushPreset(list, Model_Cosmograph, "Bass", "Hijaz Quarter-Tone Sub",
        "Hypnotic Maqam Hijaz microtonal bass blending asymmetric TILT formant skew with audio-rate FM growl!",
        { "TILT", "MOD AMT", "SUB AMP", "FILTER" }, {
            {"poly_mode", 1.0f}, {"glide_time", 0.045f}, {"osca_wt", 2.0f}, {"osca_oct", -1.0f},
            {"osca_wt_pos", 0.46f}, {"osca_blend", 0.74f}, {"osca_warp_amt", 0.42f}, {"osca_level", 0.84f},
            {"oscb_level", 0.20f}, {"sub_shape", 1.0f}, {"sub_oct", -1.0f}, {"sub_level", 0.58f},
            {"lfo1_rate", 2.4f}, {"lfo1_shape", 0.0f}, {"oscb_wt", 1.0f}, {"mod1_amt", 0.26f}, {"sub_direct", 0.0f},
            {"flt_mode", 0.0f}, {"flt_cutoff", 740.0f}, {"flt_res", 0.34f}, {"mod2_amt", 0.58f},
            {"env1_attack", 0.006f}, {"env1_release", 0.28f}, {"flt2_parallel", 0.0f},
            {"flt_fat", 0.14f}, {"flt_drive", 0.18f}, {"flt2_mode", 4.0f}, {"flt2_on", 0.0f}, {"sub_on", 0.0f}
        });
    pushPreset(list, Model_Cosmograph, "Bass", "Karplus Comb Resonator Bass",
        "Metallic experimental bass running DELTA T <= 25% Karplus-Strong comb resonator with resonant feedback!",
        { "DELTA T", "REGEN", "DLY MIX", "SIZE" }, {
            {"poly_mode", 1.0f}, {"osca_wt", 0.0f}, {"osca_oct", -1.0f},
            {"osca_wt_pos", 0.64f}, {"osca_blend", 0.36f}, {"osca_warp_amt", 0.52f}, {"osca_level", 0.82f},
            {"oscb_level", 0.22f}, {"sub_shape", 0.0f}, {"sub_oct", -1.0f}, {"sub_level", 0.48f},
            {"flt_mode", 0.0f}, {"flt_cutoff", 1100.0f}, {"flt_res", 0.36f}, {"mod2_amt", 0.54f},
            {"env1_attack", 0.003f}, {"env1_release", 0.26f}, {"flt2_parallel", 0.0f},
            {"fx_delay_time_l", 0.18f}, {"fx_delay_fb", 0.68f}, {"osca_detune", 0.18f}, {"flt_fat", 0.54f},
            {"flt_drive", 0.16f}, {"flt2_mode", 4.0f}, {"flt2_on", 0.0f}, {"sub_on", 0.0f}
        });
    pushPreset(list, Model_Cosmograph, "Bass", "Dark Diffuse Alias Bass",
        "Brooding sub-octave harmonic-alias bass (F1=-12, F2=-5) soaked in Dark Diffuse cavern reverb!",
        { "ALIAS", "DIFFUSE", "FILTER", "FOLD" }, {
            {"poly_mode", 1.0f}, {"glide_time", 0.04f}, {"osca_wt", 0.0f}, {"osca_oct", -1.0f},
            {"osca_wt_pos", 0.32f}, {"osca_blend", 0.46f}, {"osca_warp_amt", 0.48f}, {"osca_level", 0.82f},
            {"oscb_level", 0.52f}, {"osca_semi", -12.0f}, {"oscb_semi", -5.0f},
            {"sub_shape", 0.0f}, {"sub_oct", -1.0f}, {"sub_level", 0.56f},
            {"flt_mode", 0.0f}, {"flt_cutoff", 680.0f}, {"flt_res", 0.24f}, {"mod2_amt", 0.48f},
            {"env1_attack", 0.012f}, {"env1_release", 0.36f}, {"flt2_parallel", 0.0f},
            {"flt_fat", 0.12f}, {"flt_drive", 0.36f}, {"flt2_mode", 4.0f}, {"flt2_on", 0.0f}, {"sub_on", 0.0f}
        });

    // --- KEYS (5) ---
    pushPreset(list, Model_Cosmograph, "Keys", "Bliss Shimmer Glass Harp",
        "Crystalline phase-distorted harmonic alias chords (F1=+7, F2=+12) floating in Bliss octave-shimmer reverb!",
        { "SIZE", "ALIAS", "DIFFUSE", "FOLD" }, {
            {"poly_mode", 0.0f}, {"osca_wt", 0.0f}, {"osca_oct", 0.0f},
            {"osca_wt_pos", 0.62f}, {"osca_blend", 0.54f}, {"osca_warp_amt", 0.44f}, {"osca_level", 0.82f},
            {"oscb_level", 0.48f}, {"osca_semi", 7.0f}, {"oscb_semi", 12.0f},
            {"sub_shape", 0.0f}, {"sub_oct", -1.0f}, {"sub_level", 0.22f},
            {"flt_mode", 0.0f}, {"flt_cutoff", 3600.0f}, {"flt_res", 0.18f}, {"mod2_amt", 0.36f},
            {"env1_attack", 0.045f}, {"env1_release", 0.88f}, {"flt2_parallel", 0.0f},
            {"fx_delay_time_l", 0.58f}, {"fx_delay_fb", 0.42f}, {"osca_detune", 0.32f}, {"flt_fat", 0.28f},
            {"flt_drive", 0.62f}, {"flt2_mode", 1.0f}, {"flt2_on", 0.0f}, {"sub_on", 0.0f}
        });
    pushPreset(list, Model_Cosmograph, "Keys", "Hirajoshi Microtonal Bells",
        "Japanese Hirajoshi scale Vactrol Staccato bells with 5th-Osc AM ring chimes & vast Space reverb tail!",
        { "SIZE", "MOD AMT", "DIFFUSE", "FILTER" }, {
            {"poly_mode", 0.0f}, {"osca_wt", 3.0f}, {"osca_oct", 0.0f},
            {"osca_wt_pos", 0.76f}, {"osca_blend", 0.68f}, {"osca_warp_amt", 0.36f}, {"osca_level", 0.84f},
            {"oscb_level", 0.38f}, {"osca_semi", 7.0f}, {"oscb_semi", 12.0f},
            {"sub_shape", 0.0f}, {"sub_oct", -1.0f}, {"sub_level", 0.14f},
            {"lfo1_rate", 4.6f}, {"lfo1_shape", 0.0f}, {"oscb_wt", 0.0f}, {"mod1_amt", 0.42f}, {"sub_direct", 0.0f},
            {"flt_mode", 0.0f}, {"flt_cutoff", 4800.0f}, {"flt_res", 0.22f}, {"mod2_amt", 0.44f},
            {"env1_attack", 0.004f}, {"env1_release", 0.76f}, {"flt2_parallel", 1.0f},
            {"fx_delay_time_l", 0.52f}, {"fx_delay_fb", 0.38f}, {"flt_fat", 0.26f},
            {"flt_drive", 0.56f}, {"flt2_mode", 5.0f}, {"flt2_on", 0.0f}, {"sub_on", 0.0f}
        });
    pushPreset(list, Model_Cosmograph, "Keys", "Pelog Gamelan Poly Keys",
        "Balinese Pelog microtonal percussive metallophone keys using Karplus-Strong comb resonance & Ducked verb!",
        { "DELTA T", "ALIAS", "SIZE", "DIFFUSE" }, {
            {"poly_mode", 0.0f}, {"osca_wt", 4.0f}, {"osca_oct", 0.0f},
            {"osca_wt_pos", 0.68f}, {"osca_blend", 0.60f}, {"osca_warp_amt", 0.48f}, {"osca_level", 0.80f},
            {"oscb_level", 0.60f}, {"osca_semi", 7.0f}, {"oscb_semi", 12.0f},
            {"sub_shape", 0.0f}, {"sub_oct", -1.0f}, {"sub_level", 0.16f},
            {"flt_mode", 0.0f}, {"flt_cutoff", 4200.0f}, {"flt_res", 0.24f}, {"mod2_amt", 0.48f},
            {"env1_attack", 0.003f}, {"env1_release", 0.62f}, {"flt2_parallel", 1.0f},
            {"fx_delay_time_l", 0.12f}, {"fx_delay_fb", 0.64f}, {"osca_detune", 0.28f}, {"flt_fat", 0.48f},
            {"flt_drive", 0.48f}, {"flt2_mode", 2.0f}, {"flt2_on", 0.0f}, {"sub_on", 0.0f}
        });
    pushPreset(list, Model_Cosmograph, "Keys", "Space Frippertronics Pad",
        "Lush 5-Limit Just Intonation ambient pad with slow LFO stereo auto-pan, synced delay & infinite Space verb!",
        { "DIFFUSE", "DLY MIX", "LFO AMT", "FOLD" }, {
            {"poly_mode", 0.0f}, {"osca_wt", 1.0f}, {"osca_oct", 0.0f},
            {"osca_wt_pos", 0.38f}, {"osca_blend", 0.48f}, {"osca_warp_amt", 0.36f}, {"osca_level", 0.80f},
            {"oscb_level", 0.34f}, {"osca_semi", 7.0f}, {"oscb_semi", 12.0f},
            {"sub_shape", 0.0f}, {"sub_oct", -1.0f}, {"sub_level", 0.30f},
            {"lfo2_shape", 0.0f}, {"lfo2_rate", 0.65f}, {"mod3_amt", 0.56f}, {"lfo3_shape", 0.0f},
            {"flt_mode", 0.0f}, {"flt_cutoff", 2400.0f}, {"flt_res", 0.18f}, {"mod2_amt", 0.32f},
            {"env1_attack", 0.18f}, {"env1_release", 1.15f}, {"flt2_parallel", 0.0f},
            {"fx_delay_time_l", 0.66f}, {"fx_delay_fb", 0.56f}, {"osca_detune", 0.40f}, {"flt_fat", 0.42f},
            {"flt_drive", 0.72f}, {"flt2_mode", 5.0f}, {"flt2_on", 0.0f}, {"sub_on", 0.0f}
        });
    pushPreset(list, Model_Cosmograph, "Keys", "Gated West Coast Clav",
        "Razor-sharp asymmetric TILT + SIZE phase-distorted West Coast clavinet with punchy Gated Diffuse tail!",
        { "SIZE", "TILT", "FOLD", "DIFFUSE" }, {
            {"poly_mode", 0.0f}, {"osca_wt", 0.0f}, {"osca_oct", 0.0f},
            {"osca_wt_pos", 0.80f}, {"osca_blend", 0.82f}, {"osca_warp_amt", 0.62f}, {"osca_level", 0.84f},
            {"oscb_level", 0.24f}, {"osca_semi", 12.0f}, {"oscb_semi", 7.0f},
            {"sub_shape", 1.0f}, {"sub_oct", -1.0f}, {"sub_level", 0.20f},
            {"flt_mode", 0.0f}, {"flt_cutoff", 3200.0f}, {"flt_res", 0.26f}, {"mod2_amt", 0.56f},
            {"env1_attack", 0.002f}, {"env1_release", 0.38f}, {"flt2_parallel", 1.0f},
            {"fx_delay_time_l", 0.44f}, {"fx_delay_fb", 0.28f}, {"flt_fat", 0.16f},
            {"flt_drive", 0.44f}, {"flt2_mode", 3.0f}, {"flt2_on", 0.0f}, {"sub_on", 0.0f}
        });

    // --- LEAD (5) ---
    pushPreset(list, Model_Cosmograph, "Lead", "Astral Wavefolder Lead",
        "Expressive legato West Coast Buchla-folded lead with 5th-Osc TILT animation, stereo Shift delay & Bliss halo!",
        { "FOLD", "MOD AMT", "FILTER", "DIFFUSE" }, {
            {"poly_mode", 2.0f}, {"glide_time", 0.09f}, {"osca_wt", 0.0f}, {"osca_oct", 0.0f},
            {"osca_wt_pos", 0.46f}, {"osca_blend", 0.52f}, {"osca_warp_amt", 0.78f}, {"osca_level", 0.86f},
            {"oscb_level", 0.26f}, {"osca_semi", 7.0f}, {"oscb_semi", 12.0f},
            {"sub_shape", 0.0f}, {"sub_oct", -1.0f}, {"sub_level", 0.28f},
            {"lfo1_rate", 1.8f}, {"lfo1_shape", 0.0f}, {"oscb_wt", 3.0f}, {"mod1_amt", 0.46f}, {"sub_direct", 0.0f},
            {"flt_mode", 0.0f}, {"flt_cutoff", 2600.0f}, {"flt_res", 0.30f}, {"mod2_amt", 0.48f},
            {"env1_attack", 0.014f}, {"env1_release", 0.46f}, {"flt2_parallel", 0.0f},
            {"fx_delay_time_l", 0.54f}, {"fx_delay_fb", 0.46f}, {"osca_detune", 0.36f}, {"flt_fat", 0.34f},
            {"flt_drive", 0.42f}, {"flt2_mode", 1.0f}, {"flt2_on", 0.0f}, {"sub_on", 0.0f}
        });
    pushPreset(list, Model_Cosmograph, "Lead", "Audio-Rate FM Siren Lead",
        "Cutting key-tracked 5th-Oscillator FM solo sculpted through resonant Bandpass LPG filter & Space echo!",
        { "MOD SPD", "MOD AMT", "FILTER", "RES" }, {
            {"poly_mode", 2.0f}, {"glide_time", 0.11f}, {"osca_wt", 0.0f}, {"osca_oct", 0.0f},
            {"osca_wt_pos", 0.40f}, {"osca_blend", 0.50f}, {"osca_warp_amt", 0.46f}, {"osca_level", 0.86f},
            {"oscb_level", 0.22f}, {"sub_shape", 0.0f}, {"sub_oct", -1.0f}, {"sub_level", 0.26f},
            {"lfo1_rate", 4.2f}, {"lfo1_shape", 0.0f}, {"oscb_wt", 1.0f}, {"mod1_amt", 0.42f}, {"sub_direct", 0.0f},
            {"flt_mode", 2.0f}, {"flt_cutoff", 1650.0f}, {"flt_res", 0.46f}, {"mod2_amt", 0.44f},
            {"env1_attack", 0.018f}, {"env1_release", 0.52f}, {"flt2_parallel", 0.0f},
            {"fx_delay_time_l", 0.62f}, {"fx_delay_fb", 0.48f}, {"osca_detune", 0.30f}, {"flt_fat", 0.36f},
            {"flt_drive", 0.48f}, {"flt2_mode", 5.0f}, {"flt2_on", 0.0f}, {"sub_on", 0.0f}
        });
    pushPreset(list, Model_Cosmograph, "Lead", "Harmonic Alias Fifth Lead",
        "Bold singing parallel-fifth & octave Alias lead (F1=+7, F2=+12) with LFO vibrato & Ducked stereo ambience!",
        { "ALIAS", "SIZE", "LFO AMT", "DIFFUSE" }, {
            {"poly_mode", 2.0f}, {"glide_time", 0.07f}, {"osca_wt", 0.0f}, {"osca_oct", 0.0f},
            {"osca_wt_pos", 0.58f}, {"osca_blend", 0.32f}, {"osca_warp_amt", 0.54f}, {"osca_level", 0.84f},
            {"oscb_level", 0.68f}, {"osca_semi", 7.0f}, {"oscb_semi", 12.0f},
            {"sub_shape", 0.0f}, {"sub_oct", -1.0f}, {"sub_level", 0.24f},
            {"lfo2_shape", 0.0f}, {"lfo2_rate", 5.4f}, {"mod3_amt", 0.22f}, {"lfo3_shape", 4.0f},
            {"flt_mode", 0.0f}, {"flt_cutoff", 3100.0f}, {"flt_res", 0.24f}, {"mod2_amt", 0.42f},
            {"env1_attack", 0.012f}, {"env1_release", 0.44f}, {"flt2_parallel", 0.0f},
            {"fx_delay_time_l", 0.50f}, {"fx_delay_fb", 0.42f}, {"osca_detune", 0.24f}, {"flt_fat", 0.32f},
            {"flt_drive", 0.46f}, {"flt2_mode", 2.0f}, {"flt2_on", 0.0f}, {"sub_on", 0.0f}
        });
    pushPreset(list, Model_Cosmograph, "Lead", "Slendro Bowed Flute Lead",
        "Intimate Indonesian Slendro 5-TET expressive flute-like lead with warm glissando & subtle synced echoes!",
        { "GLISS", "TILT", "FILTER", "DLY MIX" }, {
            {"poly_mode", 2.0f}, {"glide_time", 0.14f}, {"osca_wt", 5.0f}, {"osca_oct", 0.0f},
            {"osca_wt_pos", 0.22f}, {"osca_blend", 0.62f}, {"osca_warp_amt", 0.28f}, {"osca_level", 0.86f},
            {"oscb_level", 0.14f}, {"sub_shape", 0.0f}, {"sub_oct", -1.0f}, {"sub_level", 0.18f},
            {"lfo2_shape", 0.0f}, {"lfo2_rate", 4.8f}, {"mod3_amt", 0.14f}, {"lfo3_shape", 4.0f},
            {"flt_mode", 0.0f}, {"flt_cutoff", 2800.0f}, {"flt_res", 0.20f}, {"mod2_amt", 0.34f},
            {"env1_attack", 0.055f}, {"env1_release", 0.54f}, {"flt2_parallel", 0.0f},
            {"fx_delay_time_l", 0.56f}, {"fx_delay_fb", 0.44f}, {"osca_detune", 0.22f}, {"flt_fat", 0.38f},
            {"flt_drive", 0.38f}, {"flt2_mode", 0.0f}, {"flt2_on", 0.0f}, {"sub_on", 0.0f}
        });
    pushPreset(list, Model_Cosmograph, "Lead", "19-TET Xenoharmonic Solo",
        "Adventurous 19-TET xenoharmonic lead with 5th-Osc wavefold modulation, Karplus shimmer & Dark cavern verb!",
        { "FOLD", "MOD AMT", "DELTA T", "DIFFUSE" }, {
            {"poly_mode", 2.0f}, {"glide_time", 0.08f}, {"osca_wt", 7.0f}, {"osca_oct", 0.0f},
            {"osca_wt_pos", 0.66f}, {"osca_blend", 0.42f}, {"osca_warp_amt", 0.72f}, {"osca_level", 0.84f},
            {"oscb_level", 0.36f}, {"osca_semi", 5.0f}, {"oscb_semi", 12.0f},
            {"sub_shape", 0.0f}, {"sub_oct", -1.0f}, {"sub_level", 0.22f},
            {"lfo1_rate", 3.4f}, {"lfo1_shape", 1.0f}, {"oscb_wt", 4.0f}, {"mod1_amt", 0.48f}, {"sub_direct", 0.0f},
            {"flt_mode", 0.0f}, {"flt_cutoff", 3400.0f}, {"flt_res", 0.32f}, {"mod2_amt", 0.46f},
            {"env1_attack", 0.010f}, {"env1_release", 0.48f}, {"flt2_parallel", 0.0f},
            {"fx_delay_time_l", 0.16f}, {"fx_delay_fb", 0.56f}, {"osca_detune", 0.24f}, {"flt_fat", 0.40f},
            {"flt_drive", 0.46f}, {"flt2_mode", 4.0f}, {"flt2_on", 0.0f}, {"sub_on", 0.0f}
        });

    // =========================================================================
    // 37. LEVIATHAN 8 (8-Voice Wavemorphing + 8 Mutants + Dual Series/Parallel Filters!)
    //     5 Bass + 5 Keys + 5 Lead
    // =========================================================================
    // --- BASS (5) ---
    pushPreset(list, Model_Leviathan8, "Bass", "Fat24 WavStack Sub Bass",
        "Colossal bass-compensated LP Fat24 ladder sub bass with 5-copy WavStack unison, Warm Mode & Osc 3 sine!",
        { "CUTOFF", "WAVSTACK", "DRIVE", "OSC 3" }, {
            {"poly_mode", 1.0f}, {"glide_time", 0.03f}, {"osca_wt", 0.0f}, {"osca_wt_pos", 0.48f}, {"osca_oct", -1.0f},
            {"osca_warp_mode", 1.0f}, {"osca_warp_amt", 0.42f}, {"osca_blend", 0.72f}, {"osca_level", 0.86f},
            {"oscb_wt", 4.0f}, {"oscb_wt_pos", 0.30f}, {"oscb_oct", -1.0f}, {"oscb_fine", 6.0f},
            {"oscb_warp_mode", 3.0f}, {"oscb_warp_amt", 0.24f}, {"oscb_blend", 0.50f}, {"oscb_level", 0.62f},
            {"sub_shape", 0.0f}, {"sub_oct", -1.0f}, {"sub_level", 0.68f}, {"sub_direct", 1.0f},
            {"flt_mode", 1.0f}, {"flt_cutoff", 520.0f}, {"flt_res", 0.38f}, {"flt_drive", 0.34f},
            {"flt2_on", 0.0f}, {"mod1_amt", 0.68f}, {"mod2_amt", 0.04f},
            {"env1_attack", 0.004f}, {"env1_decay", 0.46f}, {"env1_sustain", 0.74f}, {"env1_release", 0.18f},
            {"env2_attack", 0.003f}, {"env2_decay", 0.26f}, {"env2_sustain", 0.16f},
            {"fx_chorus_on", 0.0f}, {"fx_delay_on", 0.0f}, {"fx_reverb_on", 0.0f}
        });
    pushPreset(list, Model_Leviathan8, "Bass", "PW-Sqeez Acid Morph Bass",
        "Aggressive Scorpio WaveScan acid bass twisted by time-compressed PW-Sqeez Mutant & gritty LP MS20 Sallen-Key!",
        { "MS20 CUT", "PW-SQEEZ", "RES", "DRIVE" }, {
            {"poly_mode", 2.0f}, {"glide_time", 0.055f}, {"osca_wt", 4.0f}, {"osca_wt_pos", 0.54f}, {"osca_oct", -1.0f},
            {"osca_warp_mode", 4.0f}, {"osca_warp_amt", 0.64f}, {"osca_blend", 0.80f}, {"osca_level", 0.88f},
            {"oscb_wt", 0.0f}, {"oscb_wt_pos", 0.44f}, {"oscb_oct", -1.0f}, {"oscb_level", 0.54f},
            {"sub_shape", 2.0f}, {"sub_oct", -1.0f}, {"sub_level", 0.46f}, {"sub_direct", 0.0f},
            {"flt_mode", 3.0f}, {"flt_cutoff", 620.0f}, {"flt_res", 0.54f}, {"flt_drive", 0.46f},
            {"flt2_on", 0.0f}, {"mod1_amt", 0.72f}, {"mod5_amt", 0.32f},
            {"env1_attack", 0.003f}, {"env1_decay", 0.38f}, {"env1_sustain", 0.64f}, {"env1_release", 0.16f},
            {"env2_attack", 0.003f}, {"env2_decay", 0.22f}, {"env2_sustain", 0.12f},
            {"fx_chorus_on", 0.0f}, {"fx_delay_on", 1.0f}, {"fx_delay_mix", 0.16f}, {"fx_reverb_on", 0.0f}
        });
    pushPreset(list, Model_Leviathan8, "Bass", "FM-Lin Neuro Growl Bass",
        "Talking modern neuro-bass combining Tronic FM-Lin Mutant, Vowel Formant Filter 1 & Parallel SEM Notch Filter 2!",
        { "VOWEL", "FM-LIN", "F2 NOTCH", "SCAN" }, {
            {"poly_mode", 1.0f}, {"glide_time", 0.04f}, {"osca_wt", 6.0f}, {"osca_wt_pos", 0.58f}, {"osca_oct", -1.0f},
            {"osca_warp_mode", 0.0f}, {"osca_warp_amt", 0.58f}, {"osca_blend", 0.78f}, {"osca_level", 0.86f},
            {"oscb_wt", 4.0f}, {"oscb_wt_pos", 0.46f}, {"oscb_oct", -1.0f}, {"oscb_level", 0.66f},
            {"sub_shape", 0.0f}, {"sub_oct", -1.0f}, {"sub_level", 0.56f}, {"sub_direct", 1.0f},
            {"flt_mode", 7.0f}, {"flt_cutoff", 980.0f}, {"flt_res", 0.52f}, {"flt_drive", 0.48f},
            {"flt2_on", 1.0f}, {"flt2_parallel", 1.0f}, {"flt2_mode", 1.0f}, {"flt2_drive", 0.50f}, {"flt2_cutoff", 1100.0f}, {"flt2_res", 0.46f},
            {"mod1_amt", 0.56f}, {"mod3_amt", -0.44f}, {"mod6_amt", 0.36f}, {"lfo2_rate", 2.4f},
            {"env1_attack", 0.004f}, {"env1_decay", 0.52f}, {"env1_sustain", 0.78f}, {"env1_release", 0.20f},
            {"fx_chorus_on", 1.0f}, {"fx_chorus_mix", 0.18f}, {"fx_delay_on", 0.0f}, {"fx_reverb_on", 0.0f}
        });
    pushPreset(list, Model_Leviathan8, "Bass", "BitRedux Cyberpunk Bass",
        "Gritty pixelated oscillator BitRedux + PhazDiff phase-difference Mutant slammed into steep 48dB LP 8-Pole!",
        { "BITRDX", "PHAZDIFF", "8-POLE", "DRIVE" }, {
            {"poly_mode", 1.0f}, {"glide_time", 0.025f}, {"osca_wt", 0.0f}, {"osca_wt_pos", 0.56f}, {"osca_oct", -1.0f},
            {"osca_warp_mode", 7.0f}, {"osca_warp_amt", 0.62f}, {"osca_blend", 0.72f}, {"osca_detune", 0.52f}, {"osca_level", 0.86f},
            {"oscb_wt", 6.0f}, {"oscb_wt_pos", 0.38f}, {"oscb_oct", -1.0f}, {"oscb_level", 0.60f},
            {"sub_shape", 3.0f}, {"sub_oct", -1.0f}, {"sub_level", 0.54f}, {"sub_direct", 1.0f},
            {"flt_mode", 6.0f}, {"flt_cutoff", 820.0f}, {"flt_res", 0.34f}, {"flt_drive", 0.44f},
            {"flt2_on", 0.0f}, {"mod1_amt", 0.66f},
            {"env1_attack", 0.003f}, {"env1_decay", 0.42f}, {"env1_sustain", 0.72f}, {"env1_release", 0.18f},
            {"env2_attack", 0.003f}, {"env2_decay", 0.24f}, {"env2_sustain", 0.18f},
            {"fx_chorus_on", 0.0f}, {"fx_delay_on", 0.0f}, {"fx_reverb_on", 0.0f}
        });
    pushPreset(list, Model_Leviathan8, "Bass", "Harmonic Ring Sub Bass",
        "Dark modern techno bass fusing Harmonic Sweep Mutant, OSC 1 x OSC 2 Ring Mod & resonant LP Ldr24 punch!",
        { "HARMONIC", "RING MOD", "CUTOFF", "OSC 3" }, {
            {"poly_mode", 1.0f}, {"osca_wt", 7.0f}, {"osca_wt_pos", 0.36f}, {"osca_oct", -1.0f},
            {"osca_warp_mode", 6.0f}, {"osca_warp_amt", 0.54f}, {"osca_blend", 0.74f}, {"osca_level", 0.82f},
            {"oscb_wt", 3.0f}, {"oscb_wt_pos", 0.42f}, {"oscb_oct", -1.0f}, {"oscb_semi", 7.0f}, {"oscb_detune", 0.42f}, {"oscb_level", 0.52f},
            {"sub_shape", 0.0f}, {"sub_oct", -1.0f}, {"sub_level", 0.66f}, {"sub_direct", 1.0f},
            {"flt_mode", 0.0f}, {"flt_cutoff", 640.0f}, {"flt_res", 0.36f}, {"flt_drive", 0.38f},
            {"flt2_on", 0.0f}, {"mod1_amt", 0.62f},
            {"env1_attack", 0.003f}, {"env1_decay", 0.44f}, {"env1_sustain", 0.68f}, {"env1_release", 0.18f},
            {"env2_attack", 0.003f}, {"env2_decay", 0.28f}, {"env2_sustain", 0.14f},
            {"fx_chorus_on", 0.0f}, {"fx_delay_on", 0.0f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.12f}
        });

    // --- KEYS (5) ---
    pushPreset(list, Model_Leviathan8, "Keys", "Polymorph WaveScan Pad",
        "THE flagship 8-voice Wavemorph pad: evolving Classic+SpectGlass WaveScan, 5-copy WavStack, Warm Mode & Cloud!",
        { "M1 SCAN", "M2 MUT", "CUTOFF", "CLOUD" }, {
            {"poly_mode", 0.0f}, {"osca_wt", 0.0f}, {"osca_wt_pos", 0.42f}, {"osca_warp_mode", 1.0f}, {"osca_warp_amt", 0.46f}, {"osca_blend", 0.70f},
            {"oscb_wt", 1.0f}, {"oscb_wt_pos", 0.36f}, {"oscb_fine", 8.0f}, {"oscb_warp_mode", 0.0f}, {"oscb_warp_amt", 0.24f}, {"oscb_blend", 0.56f},
            {"sub_shape", 0.0f}, {"sub_oct", -1.0f}, {"sub_level", 0.32f}, {"sub_direct", 1.0f}, {"osca_width", 0.82f},
            {"flt_mode", 1.0f}, {"flt_cutoff", 2200.0f}, {"flt_res", 0.20f}, {"flt_drive", 0.20f},
            {"flt2_on", 1.0f}, {"flt2_mode", 0.0f}, {"flt2_drive", 0.14f}, {"flt2_cutoff", 5600.0f}, {"flt2_res", 0.16f},
            {"mod1_amt", 0.44f}, {"mod5_amt", 0.34f}, {"mod6_amt", 0.32f}, {"lfo2_rate", 0.38f},
            {"env1_attack", 0.18f}, {"env1_decay", 1.15f}, {"env1_sustain", 0.86f}, {"env1_release", 1.05f},
            {"fx_chorus_on", 1.0f}, {"fx_chorus_mix", 0.30f}, {"fx_delay_on", 1.0f}, {"fx_delay_mix", 0.22f},
            {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.84f}, {"fx_reverb_mix", 0.36f}
        });
    pushPreset(list, Model_Leviathan8, "Keys", "Vokz Choir Morph Keys",
        "Ethereal VokzForm vocal wavetable keys sculpted by Vowel Formant Filter 1 + Parallel SEM Bandpass & Cloud!",
        { "VOWEL", "VOKZ SCAN", "F2 BP", "CLOUD" }, {
            {"poly_mode", 0.0f}, {"osca_wt", 2.0f}, {"osca_wt_pos", 0.44f}, {"osca_warp_mode", 1.0f}, {"osca_warp_amt", 0.38f}, {"osca_blend", 0.64f},
            {"oscb_wt", 5.0f}, {"oscb_wt_pos", 0.52f}, {"oscb_fine", 9.0f}, {"oscb_warp_mode", 7.0f}, {"oscb_warp_amt", 0.28f}, {"oscb_blend", 0.54f},
            {"sub_level", 0.24f}, {"sub_direct", 1.0f}, {"osca_width", 0.86f},
            {"flt_mode", 7.0f}, {"flt_cutoff", 1650.0f}, {"flt_res", 0.40f}, {"flt_drive", 0.18f},
            {"flt2_on", 1.0f}, {"flt2_parallel", 1.0f}, {"flt2_mode", 0.0f}, {"flt2_drive", 0.46f}, {"flt2_cutoff", 2400.0f}, {"flt2_res", 0.26f},
            {"mod1_amt", 0.38f}, {"mod6_amt", 0.34f}, {"lfo2_rate", 0.32f},
            {"env1_attack", 0.12f}, {"env1_decay", 1.10f}, {"env1_sustain", 0.86f}, {"env1_release", 0.92f},
            {"fx_chorus_on", 1.0f}, {"fx_chorus_mix", 0.28f}, {"fx_delay_on", 1.0f}, {"fx_delay_mix", 0.20f},
            {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.86f}, {"fx_reverb_mix", 0.38f}
        });
    pushPreset(list, Model_Leviathan8, "Keys", "Klangor Glass Electric Piano",
        "Sparkling crystalline electric piano combining Klangor + SpectGlass FM-Lin bell tines & organic LP Gate!",
        { "FM TINE", "LP GATE", "CHORUS", "DELAY" }, {
            {"poly_mode", 0.0f}, {"osca_wt", 1.0f}, {"osca_wt_pos", 0.28f}, {"osca_warp_mode", 0.0f}, {"osca_warp_amt", 0.44f}, {"osca_blend", 0.62f},
            {"oscb_wt", 3.0f}, {"oscb_wt_pos", 0.34f}, {"oscb_oct", 1.0f}, {"oscb_warp_mode", 0.0f}, {"oscb_warp_amt", 0.26f}, {"oscb_level", 0.46f},
            {"sub_shape", 0.0f}, {"sub_oct", 0.0f}, {"sub_level", 0.38f}, {"sub_direct", 1.0f},
            {"flt_mode", 5.0f}, {"flt_cutoff", 3200.0f}, {"flt_res", 0.16f}, {"flt_drive", 0.16f},
            {"flt2_on", 0.0f}, {"mod1_amt", 0.42f}, {"mod5_amt", 0.30f},
            {"env1_attack", 0.004f}, {"env1_decay", 0.95f}, {"env1_sustain", 0.30f}, {"env1_release", 0.56f},
            {"env3_attack", 0.002f}, {"env3_decay", 0.24f}, {"env3_sustain", 0.08f},
            {"fx_chorus_on", 1.0f}, {"fx_chorus_mix", 0.26f}, {"fx_delay_on", 1.0f}, {"fx_delay_mix", 0.22f},
            {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.26f}
        });
    pushPreset(list, Model_Leviathan8, "Keys", "Horizon Cinematic Strings",
        "Widescreen orchestral synth strings stacking Horizon WaveList, WavStack 5-copy & slow PW-Orig warmth!",
        { "CUTOFF", "WAVSTACK", "WIDTH", "CLOUD" }, {
            {"poly_mode", 0.0f}, {"osca_wt", 5.0f}, {"osca_wt_pos", 0.46f}, {"osca_warp_mode", 1.0f}, {"osca_warp_amt", 0.54f}, {"osca_blend", 0.74f},
            {"oscb_wt", 0.0f}, {"oscb_wt_pos", 0.62f}, {"oscb_fine", 11.0f}, {"oscb_warp_mode", 3.0f}, {"oscb_warp_amt", 0.46f}, {"oscb_blend", 0.68f},
            {"sub_shape", 1.0f}, {"sub_oct", -1.0f}, {"sub_level", 0.28f}, {"sub_direct", 1.0f}, {"osca_width", 0.90f},
            {"flt_mode", 2.0f}, {"flt_cutoff", 2800.0f}, {"flt_res", 0.14f}, {"flt_drive", 0.18f},
            {"flt2_on", 1.0f}, {"flt2_mode", 0.0f}, {"flt2_drive", 0.08f}, {"flt2_cutoff", 7200.0f},
            {"mod1_amt", 0.34f}, {"mod6_amt", 0.28f}, {"lfo2_rate", 0.44f},
            {"env1_attack", 0.24f}, {"env1_decay", 1.25f}, {"env1_sustain", 0.88f}, {"env1_release", 1.15f},
            {"fx_chorus_on", 1.0f}, {"fx_chorus_mix", 0.34f}, {"fx_delay_on", 0.0f},
            {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.86f}, {"fx_reverb_mix", 0.34f}
        });
    pushPreset(list, Model_Leviathan8, "Keys", "PW-Warp Digital Clav Keys",
        "Snappy funky modern keys sculpted by the signature 8-segment PW-Warp Mutant & crisp 12dB Ladder bite!",
        { "PW-WARP", "CUTOFF", "ENV 1", "CHORUS" }, {
            {"poly_mode", 0.0f}, {"osca_wt", 0.0f}, {"osca_wt_pos", 0.52f}, {"osca_warp_mode", 5.0f}, {"osca_warp_amt", 0.68f}, {"osca_blend", 0.82f},
            {"oscb_wt", 6.0f}, {"oscb_wt_pos", 0.36f}, {"oscb_warp_mode", 6.0f}, {"oscb_warp_amt", 0.36f}, {"oscb_level", 0.58f},
            {"sub_level", 0.20f}, {"sub_direct", 0.0f},
            {"flt_mode", 2.0f}, {"flt_cutoff", 2400.0f}, {"flt_res", 0.28f}, {"flt_drive", 0.28f},
            {"flt2_on", 0.0f}, {"mod1_amt", 0.56f},
            {"env1_attack", 0.003f}, {"env1_decay", 0.46f}, {"env1_sustain", 0.24f}, {"env1_release", 0.22f},
            {"env2_attack", 0.002f}, {"env2_decay", 0.28f}, {"env2_sustain", 0.14f},
            {"fx_chorus_on", 1.0f}, {"fx_chorus_mix", 0.22f}, {"fx_delay_on", 1.0f}, {"fx_delay_mix", 0.18f},
            {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.18f}
        });

    // --- LEAD (5) ---
    pushPreset(list, Model_Leviathan8, "Lead", "OSC Sync Hann Screamer",
        "Soaring legato solo lead driving OSC Sync Mutant (w/ smooth Hann window) into gritty LP MS20 & stereo delay!",
        { "OSC SYNC", "MS20 CUT", "DRIVE", "DELAY" }, {
            {"poly_mode", 2.0f}, {"glide_time", 0.075f}, {"osca_wt", 0.0f}, {"osca_wt_pos", 0.46f},
            {"osca_warp_mode", 2.0f}, {"osca_warp_amt", 0.72f}, {"osca_blend", 0.86f}, {"osca_level", 0.88f},
            {"oscb_wt", 4.0f}, {"oscb_wt_pos", 0.50f}, {"oscb_fine", 8.0f}, {"oscb_level", 0.60f},
            {"sub_level", 0.24f}, {"sub_direct", 1.0f},
            {"flt_mode", 3.0f}, {"flt_cutoff", 2400.0f}, {"flt_res", 0.36f}, {"flt_drive", 0.42f},
            {"flt2_on", 0.0f}, {"mod1_amt", 0.52f}, {"mod5_amt", 0.42f}, {"mod7_amt", 0.14f},
            {"env1_attack", 0.008f}, {"env1_decay", 0.62f}, {"env1_sustain", 0.86f}, {"env1_release", 0.36f},
            {"fx_chorus_on", 1.0f}, {"fx_chorus_mix", 0.22f}, {"fx_delay_on", 1.0f}, {"fx_delay_mix", 0.26f},
            {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.24f}
        });
    pushPreset(list, Model_Leviathan8, "Lead", "PhazDiff Blade Runner Lead",
        "Expressive cinematic ribbon solo lead with PhazDiff Mutant shimmer, LP Fat24 warmth & cavernous Cloud tail!",
        { "PHAZDIFF", "FAT24", "FEEL", "CLOUD" }, {
            {"poly_mode", 2.0f}, {"glide_time", 0.11f}, {"vintage_drift", 0.28f}, {"osca_wt", 0.0f}, {"osca_wt_pos", 0.38f},
            {"osca_warp_mode", 7.0f}, {"osca_warp_amt", 0.58f}, {"osca_blend", 0.72f}, {"osca_level", 0.86f},
            {"oscb_wt", 5.0f}, {"oscb_wt_pos", 0.44f}, {"oscb_fine", 9.0f}, {"oscb_level", 0.68f},
            {"sub_level", 0.28f}, {"sub_direct", 1.0f},
            {"flt_mode", 1.0f}, {"flt_cutoff", 1950.0f}, {"flt_res", 0.28f}, {"flt_drive", 0.30f},
            {"flt2_on", 0.0f}, {"mod1_amt", 0.48f}, {"mod7_amt", 0.18f},
            {"env1_attack", 0.042f}, {"env1_decay", 0.75f}, {"env1_sustain", 0.88f}, {"env1_release", 0.68f},
            {"fx_chorus_on", 1.0f}, {"fx_chorus_mix", 0.26f}, {"fx_delay_on", 1.0f}, {"fx_delay_mix", 0.24f},
            {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.88f}, {"fx_reverb_mix", 0.38f}
        });
    pushPreset(list, Model_Leviathan8, "Lead", "Harmonic Sweep Cyber Lead",
        "Razor futuristic Tronic lead with Harmonic Sweep Mutant, Parallel SEM Notch Filter 2 & stereo echo trails!",
        { "HARMONIC", "F2 NOTCH", "CUTOFF", "DELAY" }, {
            {"poly_mode", 2.0f}, {"glide_time", 0.055f}, {"osca_wt", 6.0f}, {"osca_wt_pos", 0.56f},
            {"osca_warp_mode", 6.0f}, {"osca_warp_amt", 0.66f}, {"osca_blend", 0.82f}, {"osca_level", 0.86f},
            {"oscb_wt", 7.0f}, {"oscb_wt_pos", 0.42f}, {"oscb_semi", 12.0f}, {"oscb_level", 0.44f},
            {"sub_level", 0.22f}, {"sub_direct", 0.0f},
            {"flt_mode", 0.0f}, {"flt_cutoff", 3200.0f}, {"flt_res", 0.32f}, {"flt_drive", 0.34f},
            {"flt2_on", 1.0f}, {"flt2_parallel", 1.0f}, {"flt2_mode", 1.0f}, {"flt2_drive", 0.50f}, {"flt2_cutoff", 1800.0f}, {"flt2_res", 0.44f},
            {"mod1_amt", 0.46f}, {"mod4_amt", 0.42f}, {"lfo1_rate", 2.6f},
            {"env1_attack", 0.006f}, {"env1_decay", 0.58f}, {"env1_sustain", 0.84f}, {"env1_release", 0.34f},
            {"fx_chorus_on", 1.0f}, {"fx_chorus_mix", 0.20f}, {"fx_delay_on", 1.0f}, {"fx_delay_mix", 0.28f},
            {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.22f}
        });
    pushPreset(list, Model_Leviathan8, "Lead", "Klangor Metallic FM Solo",
        "Cutting glassy FM-Lin + Ring Mod Klangor lead that leaps through dense modern electronic & prog mixes!",
        { "FM-LIN", "RING MOD", "CUTOFF", "DELAY" }, {
            {"poly_mode", 2.0f}, {"glide_time", 0.06f}, {"osca_wt", 3.0f}, {"osca_wt_pos", 0.48f},
            {"osca_warp_mode", 0.0f}, {"osca_warp_amt", 0.62f}, {"osca_blend", 0.78f}, {"osca_level", 0.84f},
            {"oscb_wt", 1.0f}, {"oscb_wt_pos", 0.52f}, {"oscb_semi", 7.0f}, {"oscb_detune", 0.36f}, {"oscb_level", 0.56f},
            {"sub_level", 0.20f}, {"sub_direct", 0.0f},
            {"flt_mode", 0.0f}, {"flt_cutoff", 3600.0f}, {"flt_res", 0.28f}, {"flt_drive", 0.32f},
            {"flt2_on", 0.0f}, {"mod1_amt", 0.44f}, {"mod7_amt", 0.16f},
            {"env1_attack", 0.006f}, {"env1_decay", 0.56f}, {"env1_sustain", 0.82f}, {"env1_release", 0.38f},
            {"fx_chorus_on", 0.0f}, {"fx_delay_on", 1.0f}, {"fx_delay_mix", 0.26f},
            {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.26f}
        });
    pushPreset(list, Model_Leviathan8, "Lead", "8-Pole Warm Analog Lead",
        "Thick silky legato lead pairing WavStack 5-copy sawtooths with the steep 48dB LP 8-Pole filter & Warm Mode!",
        { "8-POLE", "WAVSTACK", "DRIVE", "DELAY" }, {
            {"poly_mode", 2.0f}, {"glide_time", 0.08f}, {"osca_wt", 0.0f}, {"osca_wt_pos", 0.40f},
            {"osca_warp_mode", 1.0f}, {"osca_warp_amt", 0.52f}, {"osca_blend", 0.76f}, {"osca_level", 0.88f},
            {"oscb_wt", 0.0f}, {"oscb_wt_pos", 0.58f}, {"oscb_fine", 10.0f}, {"oscb_level", 0.68f},
            {"sub_shape", 2.0f}, {"sub_oct", -1.0f}, {"sub_level", 0.34f}, {"sub_direct", 1.0f},
            {"flt_mode", 6.0f}, {"flt_cutoff", 2200.0f}, {"flt_res", 0.30f}, {"flt_drive", 0.34f},
            {"flt2_on", 0.0f}, {"mod1_amt", 0.54f}, {"mod7_amt", 0.14f},
            {"env1_attack", 0.010f}, {"env1_decay", 0.60f}, {"env1_sustain", 0.86f}, {"env1_release", 0.40f},
            {"fx_chorus_on", 1.0f}, {"fx_chorus_mix", 0.24f}, {"fx_delay_on", 1.0f}, {"fx_delay_mix", 0.24f},
            {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.24f}
        });

    // =========================================================================
    // 38. OPBOX II (16-Voice Multi-Machine Digital FM Synth — OS 1.12!)
    //     5 Bass + 5 Keys + 5 Lead spanning FM Tone, FM Drum, Wavetone & Swarmer!
    // =========================================================================
    // --- BASS (5) ---
    pushPreset(list, Model_OpBoxII, "Bass", "FM Tone Techno Sub",
        "Punchy Scandinavian 4-Op FM Tone bass (Algo 5 dual 2-op stacks + Lowpass 4 24dB filter + warm Pre-Filter Overdrive)!",
        { "HARM", "FDBK", "LP4 FREQ", "OVER" }, {
            {"poly_mode", 1.0f}, {"glide_time", 0.02f}, {"osca_wt", 0.0f}, {"osca_warp_mode", 4.0f}, {"osca_oct", -1.0f},
            {"osca_semi", 0.0f}, {"oscb_semi", 12.0f}, {"osca_wt_pos", 0.64f}, {"osca_warp_amt", 0.34f}, {"osca_blend", 0.26f},
            {"osca_level", 0.86f}, {"oscb_level", 0.64f}, {"osca_detune", 0.10f},
            {"flt_mode", 1.0f}, {"flt_cutoff", 560.0f}, {"flt_res", 0.28f}, {"flt_drive", 0.38f}, {"flt2_parallel", 0.0f},
            {"mod1_amt", 0.64f}, {"env1_attack", 0.002f}, {"env1_decay", 0.42f}, {"env1_sustain", 0.62f}, {"env1_release", 0.16f},
            {"env2_attack", 0.002f}, {"env2_decay", 0.22f}, {"env2_sustain", 0.12f},
            {"fx_chorus_on", 0.0f}, {"fx_delay_on", 0.0f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.12f}
        });
    pushPreset(list, Model_OpBoxII, "Bass", "FM Drum 808 Wavefold Bass",
        "Seismic sub-bass from the FM Drum machine with tight exponential pitch sweep (STIM/SDEP), Body Wavefolder & LP4!",
        { "SDEP", "FOLD", "OVER", "LP4 FREQ" }, {
            {"poly_mode", 1.0f}, {"glide_time", 0.035f}, {"osca_wt", 1.0f}, {"osca_oct", -1.0f},
            {"osca_semi", 0.0f}, {"oscb_semi", 7.0f}, {"osca_wt_pos", 0.56f}, {"osca_detune", 0.16f}, {"osca_warp_amt", 0.44f},
            {"osca_blend", 0.52f}, {"osca_level", 0.72f}, {"oscb_level", 0.42f}, {"noise_level", 0.08f},
            {"flt_mode", 1.0f}, {"flt_cutoff", 480.0f}, {"flt_res", 0.22f}, {"flt_drive", 0.46f}, {"flt2_parallel", 0.0f},
            {"mod1_amt", 0.54f}, {"env1_attack", 0.002f}, {"env1_decay", 0.58f}, {"env1_sustain", 0.56f}, {"env1_release", 0.20f},
            {"env2_attack", 0.002f}, {"env2_decay", 0.16f}, {"env2_sustain", 0.06f},
            {"fx_chorus_on", 0.0f}, {"fx_delay_on", 0.0f}, {"fx_reverb_on", 0.0f}
        });
    pushPreset(list, Model_OpBoxII, "Bass", "Wavetone Ring-Mod Acid",
        "Gritty modern electro bass pairing Wavetone Dual-PD Oscillators, Ring Mod, Post-Filter Bit Reduction & Multi-Mode!",
        { "PD 1", "RING", "BIT RED", "FREQ" }, {
            {"poly_mode", 2.0f}, {"glide_time", 0.045f}, {"osca_wt", 2.0f}, {"osca_warp_mode", 1.0f}, {"osca_oct", -1.0f},
            {"osca_wt_pos", 0.66f}, {"osca_warp_amt", 0.58f}, {"osca_blend", 0.42f}, {"osca_level", 0.84f},
            {"oscb_wt_pos", 0.48f}, {"oscb_semi", 7.0f}, {"oscb_level", 0.68f},
            {"flt_mode", 0.0f}, {"flt_cutoff", 620.0f}, {"flt_res", 0.54f}, {"flt2_drive", 0.08f},
            {"flt_drive", 0.36f}, {"oscb_detune", 0.34f}, {"flt2_parallel", 1.0f}, {"mod1_amt", 0.68f},
            {"env1_attack", 0.002f}, {"env1_decay", 0.34f}, {"env1_sustain", 0.52f}, {"env1_release", 0.14f},
            {"env2_attack", 0.002f}, {"env2_decay", 0.18f}, {"env2_sustain", 0.08f},
            {"fx_chorus_on", 0.0f}, {"fx_delay_on", 1.0f}, {"fx_delay_mix", 0.14f}, {"fx_reverb_on", 0.0f}
        });
    pushPreset(list, Model_OpBoxII, "Bass", "Swarmer Reese Detune Sub",
        "Massive neuro/DnB Reese bass powered by Swarmer 1+6 oscillators (M.OCT -1 + ANIM + N.MOD) into Equalizer mid-bite!",
        { "DETUNE", "ANIM", "EQ PEAK", "OVER" }, {
            {"poly_mode", 2.0f}, {"glide_time", 0.065f}, {"osca_wt", 3.0f}, {"osca_oct", -1.0f}, {"sub_oct", -1.0f},
            {"osca_wt_pos", 0.68f}, {"oscb_wt_pos", 0.72f}, {"osca_detune", 0.46f}, {"osca_warp_amt", 0.58f},
            {"osca_level", 0.88f}, {"oscb_level", 0.82f}, {"noise_level", 0.14f},
            {"flt_mode", 5.0f}, {"flt_cutoff", 920.0f}, {"flt_res", 0.76f}, {"flt2_drive", 0.58f},
            {"flt2_res", 0.64f}, {"flt_drive", 0.42f}, {"mod1_amt", 0.42f}, {"mod2_amt", 0.24f}, {"lfo1_rate", 1.8f},
            {"env1_attack", 0.008f}, {"env1_decay", 0.52f}, {"env1_sustain", 0.84f}, {"env1_release", 0.24f},
            {"fx_chorus_on", 1.0f}, {"fx_chorus_mix", 0.24f}, {"fx_delay_on", 0.0f}, {"fx_reverb_on", 0.0f}
        });
    pushPreset(list, Model_OpBoxII, "Bass", "Comb- Hollow Dub Bass",
        "Hypnotic Berlin dub-techno bass sculpting FM Tone through the Comb- negative-feedback hollow tube resonator!",
        { "COMB-", "FDBK", "BASE", "DELAY" }, {
            {"poly_mode", 1.0f}, {"glide_time", 0.025f}, {"osca_wt", 0.0f}, {"osca_warp_mode", 0.0f}, {"osca_oct", -1.0f},
            {"osca_semi", 12.0f}, {"oscb_semi", 0.0f}, {"osca_wt_pos", 0.34f}, {"osca_warp_amt", 0.28f}, {"osca_blend", 0.30f},
            {"osca_level", 0.82f}, {"oscb_level", 0.54f},
            {"flt_mode", 3.0f}, {"flt_cutoff", 220.0f}, {"flt_res", 0.62f}, {"flt2_drive", 0.48f}, {"flt2_res", 0.74f},
            {"flt_drive", 0.28f}, {"mod1_amt", 0.32f},
            {"env1_attack", 0.003f}, {"env1_decay", 0.44f}, {"env1_sustain", 0.58f}, {"env1_release", 0.22f},
            {"fx_chorus_on", 0.0f}, {"fx_delay_on", 1.0f}, {"fx_delay_mix", 0.24f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.16f}
        });

    // --- KEYS (5) ---
    pushPreset(list, Model_OpBoxII, "Keys", "Psychime FM Glass Keys",
        "Crystalline signature OpBox II chime piano (FM Tone Algo 3 + bipolar HARM sparkle + Panoramic Chorus + Supervoid)!",
        { "HARM", "X/Y MIX", "CHORUS", "SUPERVOID" }, {
            {"poly_mode", 0.0f}, {"osca_wt", 0.0f}, {"osca_warp_mode", 2.0f}, {"osca_oct", 0.0f},
            {"osca_semi", 12.0f}, {"oscb_oct", 1.0f}, {"oscb_semi", 7.0f}, {"osca_wt_pos", 0.68f}, {"osca_warp_amt", 0.22f}, {"osca_blend", 0.42f},
            {"osca_detune", 0.22f}, {"osca_level", 0.76f}, {"oscb_level", 0.64f},
            {"flt_mode", 0.0f}, {"flt_cutoff", 4400.0f}, {"flt_res", 0.16f}, {"flt2_drive", 0.0f}, {"flt_drive", 0.10f},
            {"mod1_amt", 0.36f}, {"env1_attack", 0.004f}, {"env1_decay", 0.92f}, {"env1_sustain", 0.34f}, {"env1_release", 0.68f},
            {"env2_attack", 0.002f}, {"env2_decay", 0.38f}, {"env2_sustain", 0.14f},
            {"fx_chorus_on", 1.0f}, {"fx_chorus_mix", 0.30f}, {"fx_delay_on", 1.0f}, {"fx_delay_mix", 0.24f},
            {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.84f}, {"fx_reverb_mix", 0.34f}
        });
    pushPreset(list, Model_OpBoxII, "Keys", "Swarmer Nordic Cloud Pad",
        "Lush widescreen Scandinavian ambient chord pad stacking Swarmer 1+6 oscillators, paired ANIM drift & Supervoid!",
        { "DETUNE", "ANIM", "FREQ", "SUPERVOID" }, {
            {"poly_mode", 0.0f}, {"osca_wt", 3.0f}, {"osca_oct", 0.0f}, {"sub_oct", -1.0f},
            {"osca_wt_pos", 0.32f}, {"oscb_wt_pos", 0.54f}, {"osca_detune", 0.42f}, {"osca_warp_amt", 0.68f},
            {"osca_blend", 0.24f}, {"osca_level", 0.74f}, {"oscb_level", 0.86f},
            {"flt_mode", 1.0f}, {"flt_cutoff", 2200.0f}, {"flt_res", 0.18f}, {"flt2_cutoff", 95.0f}, {"flt_drive", 0.14f},
            {"mod1_amt", 0.34f}, {"mod3_amt", 0.22f}, {"lfo2_rate", 0.42f},
            {"env1_attack", 0.28f}, {"env1_decay", 1.25f}, {"env1_sustain", 0.86f}, {"env1_release", 1.25f},
            {"fx_chorus_on", 1.0f}, {"fx_chorus_mix", 0.36f}, {"fx_delay_on", 1.0f}, {"fx_delay_mix", 0.22f},
            {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.90f}, {"fx_reverb_mix", 0.40f}
        });
    pushPreset(list, Model_OpBoxII, "Keys", "Comb+ Plucked Harpsichord",
        "Physical-modeling string keys exciting the Comb+ positive-feedback resonator with crisp FM Tone attack transients!",
        { "COMB+", "DAMP", "HARM", "SUPERVOID" }, {
            {"poly_mode", 0.0f}, {"osca_wt", 0.0f}, {"osca_warp_mode", 4.0f}, {"osca_oct", 0.0f},
            {"osca_semi", 12.0f}, {"oscb_semi", 7.0f}, {"osca_wt_pos", 0.24f}, {"osca_warp_amt", 0.32f}, {"osca_blend", 0.38f},
            {"osca_level", 0.78f}, {"oscb_level", 0.56f},
            {"flt_mode", 4.0f}, {"flt_cutoff", 880.0f}, {"flt_res", 0.72f}, {"flt2_drive", 0.36f}, {"flt_keytrack", 1.0f},
            {"flt_drive", 0.12f}, {"mod1_amt", 0.12f},
            {"env1_attack", 0.002f}, {"env1_decay", 0.78f}, {"env1_sustain", 0.22f}, {"env1_release", 0.48f},
            {"env2_attack", 0.002f}, {"env2_decay", 0.14f}, {"env2_sustain", 0.06f},
            {"fx_chorus_on", 1.0f}, {"fx_chorus_mix", 0.18f}, {"fx_delay_on", 1.0f}, {"fx_delay_mix", 0.22f},
            {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.30f}
        });
    pushPreset(list, Model_OpBoxII, "Keys", "Wavetone Lo-Fi Tape Keys",
        "Nostalgic Boards-of-Canada / IDM keys blending Wavetone PD oscillators, subtle SRR decimation & Base-Width warmth!",
        { "WAV1", "SRR", "WIDTH", "DELAY" }, {
            {"poly_mode", 0.0f}, {"vintage_drift", 0.18f}, {"osca_wt", 2.0f}, {"osca_warp_mode", 0.0f}, {"osca_oct", 0.0f},
            {"osca_wt_pos", 0.26f}, {"osca_warp_amt", 0.34f}, {"osca_blend", 0.28f}, {"osca_level", 0.80f},
            {"oscb_wt_pos", 0.44f}, {"oscb_semi", 0.0f}, {"oscb_fine", 9.0f}, {"oscb_level", 0.66f}, {"noise_level", 0.08f},
            {"flt_mode", 2.0f}, {"flt_cutoff", 2600.0f}, {"flt_res", 0.14f}, {"flt2_drive", 0.0f},
            {"flt2_cutoff", 140.0f}, {"flt2_res", 0.72f}, {"flt_fat", 0.26f}, {"flt_drive", 0.18f}, {"flt2_parallel", 1.0f},
            {"mod4_amt", 0.28f}, {"lfo3_rate", 0.9f},
            {"env1_attack", 0.018f}, {"env1_decay", 0.86f}, {"env1_sustain", 0.64f}, {"env1_release", 0.56f},
            {"fx_chorus_on", 1.0f}, {"fx_chorus_mix", 0.34f}, {"fx_delay_on", 1.0f}, {"fx_delay_mix", 0.26f},
            {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.28f}
        });
    pushPreset(list, Model_OpBoxII, "Keys", "FM Drum Kalimba Mallet",
        "Woody melodic percussion keys built on FM Drum tuned marimba harmonics, crisp click transient & Saturator Delay!",
        { "FOLD", "NOISE", "FREQ", "DELAY" }, {
            {"poly_mode", 0.0f}, {"osca_wt", 1.0f}, {"osca_oct", 0.0f},
            {"osca_semi", 7.0f}, {"oscb_oct", 1.0f}, {"oscb_semi", 12.0f}, {"osca_wt_pos", 0.72f}, {"osca_detune", 0.08f}, {"osca_warp_amt", 0.14f},
            {"osca_blend", 0.24f}, {"osca_level", 0.68f}, {"oscb_level", 0.52f}, {"noise_level", 0.18f}, {"noise_pitch", 0.72f},
            {"flt_mode", 0.0f}, {"flt_cutoff", 3800.0f}, {"flt_res", 0.22f}, {"flt2_drive", 0.08f}, {"flt_drive", 0.16f},
            {"mod1_amt", 0.38f}, {"env1_attack", 0.002f}, {"env1_decay", 0.54f}, {"env1_sustain", 0.08f}, {"env1_release", 0.34f},
            {"env2_attack", 0.002f}, {"env2_decay", 0.18f}, {"env2_sustain", 0.04f},
            {"fx_chorus_on", 0.0f}, {"fx_delay_on", 1.0f}, {"fx_delay_mix", 0.28f},
            {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.28f}
        });

    // --- LEAD (5) ---
    pushPreset(list, Model_OpBoxII, "Lead", "Wavetone Hard-Sync Lead",
        "Razor cutting groovebox solo using Wavetone Hard Sync (Osc1->Osc2), Multi-Mode Filter sweep & Saturator Delay!",
        { "SYNC PD", "TUN 2", "OVER", "DELAY" }, {
            {"poly_mode", 2.0f}, {"glide_time", 0.055f}, {"osca_wt", 2.0f}, {"osca_warp_mode", 3.0f}, {"osca_oct", 0.0f},
            {"osca_wt_pos", 0.64f}, {"osca_warp_amt", 0.62f}, {"osca_blend", 0.54f}, {"osca_level", 0.78f},
            {"oscb_wt_pos", 0.76f}, {"oscb_semi", 12.0f}, {"oscb_fine", 8.0f}, {"oscb_level", 0.84f},
            {"flt_mode", 0.0f}, {"flt_cutoff", 2600.0f}, {"flt_res", 0.32f}, {"flt2_drive", 0.04f}, {"flt_drive", 0.36f},
            {"mod1_amt", 0.52f}, {"mod3_amt", 0.28f}, {"mod4_amt", 0.18f},
            {"env1_attack", 0.006f}, {"env1_decay", 0.56f}, {"env1_sustain", 0.86f}, {"env1_release", 0.34f},
            {"fx_chorus_on", 1.0f}, {"fx_chorus_mix", 0.20f}, {"fx_delay_on", 1.0f}, {"fx_delay_mix", 0.28f},
            {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.22f}
        });
    pushPreset(list, Model_OpBoxII, "Lead", "FM Tone Metallic Acid Lead",
        "Aggressive Autechre / Aphex 4-Op FM Tone lead (Algo 1 stack + high FDBK + Bit Reduction + Lowpass 4 squelch)!",
        { "FDBK", "HARM", "BR", "LP4 FREQ" }, {
            {"poly_mode", 2.0f}, {"glide_time", 0.042f}, {"osca_wt", 0.0f}, {"osca_warp_mode", 0.0f}, {"osca_oct", 0.0f},
            {"osca_semi", 7.0f}, {"oscb_oct", 1.0f}, {"oscb_semi", 7.0f}, {"osca_wt_pos", 0.82f}, {"osca_warp_amt", 0.68f}, {"osca_blend", 0.22f},
            {"osca_detune", 0.24f}, {"osca_level", 0.84f}, {"oscb_level", 0.72f},
            {"flt_mode", 1.0f}, {"flt_cutoff", 1850.0f}, {"flt_res", 0.44f}, {"flt_drive", 0.42f}, {"oscb_detune", 0.28f},
            {"mod1_amt", 0.58f}, {"env1_attack", 0.004f}, {"env1_decay", 0.48f}, {"env1_sustain", 0.78f}, {"env1_release", 0.26f},
            {"fx_chorus_on", 0.0f}, {"fx_delay_on", 1.0f}, {"fx_delay_mix", 0.26f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.20f}
        });
    pushPreset(list, Model_OpBoxII, "Lead", "Swarmer Anthem Supersaw",
        "Euphoric stadium trance & melodic-techno Swarmer lead with 6 animated stereo oscillators & cavernous Supervoid!",
        { "DETUNE", "ANIM", "FREQ", "SUPERVOID" }, {
            {"poly_mode", 2.0f}, {"glide_time", 0.068f}, {"osca_wt", 3.0f}, {"osca_oct", 0.0f}, {"sub_oct", -1.0f},
            {"osca_wt_pos", 0.66f}, {"oscb_wt_pos", 0.70f}, {"osca_detune", 0.52f}, {"osca_warp_amt", 0.54f},
            {"osca_level", 0.86f}, {"oscb_level", 0.88f},
            {"flt_mode", 1.0f}, {"flt_cutoff", 2800.0f}, {"flt_res", 0.24f}, {"flt_drive", 0.26f}, {"mod1_amt", 0.48f},
            {"env1_attack", 0.008f}, {"env1_decay", 0.62f}, {"env1_sustain", 0.88f}, {"env1_release", 0.44f},
            {"fx_chorus_on", 1.0f}, {"fx_chorus_mix", 0.28f}, {"fx_delay_on", 1.0f}, {"fx_delay_mix", 0.28f},
            {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.86f}, {"fx_reverb_mix", 0.32f}
        });
    pushPreset(list, Model_OpBoxII, "Lead", "Comb+ Cyber Bowed Lead",
        "Expressive physical-FM solo pushing Wavetone Ring-Fixed harmonics into a singing high-feedback Comb+ resonator!",
        { "COMB+", "RING FIX", "OVER", "DELAY" }, {
            {"poly_mode", 2.0f}, {"glide_time", 0.08f}, {"osca_wt", 2.0f}, {"osca_warp_mode", 2.0f}, {"osca_oct", 0.0f},
            {"osca_wt_pos", 0.52f}, {"osca_warp_amt", 0.46f}, {"osca_blend", 0.36f}, {"osca_level", 0.82f},
            {"oscb_semi", 5.0f}, {"oscb_level", 0.62f},
            {"flt_mode", 4.0f}, {"flt_cutoff", 660.0f}, {"flt_res", 0.68f}, {"flt2_drive", 0.32f}, {"flt_keytrack", 1.0f},
            {"flt_drive", 0.34f}, {"mod4_amt", 0.22f},
            {"env1_attack", 0.024f}, {"env1_decay", 0.68f}, {"env1_sustain", 0.86f}, {"env1_release", 0.46f},
            {"fx_chorus_on", 1.0f}, {"fx_chorus_mix", 0.22f}, {"fx_delay_on", 1.0f}, {"fx_delay_mix", 0.26f},
            {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.28f}
        });
    pushPreset(list, Model_OpBoxII, "Lead", "FM Tone 8-Bit Chiptune Solo",
        "Sparkling retro-digital arcade lead combining FM Tone Algo 8 self-feedback, heavy BR + SRR crunch & fast vibrato!",
        { "BR", "SRR", "FDBK", "DELAY" }, {
            {"poly_mode", 2.0f}, {"glide_time", 0.025f}, {"osca_wt", 0.0f}, {"osca_warp_mode", 7.0f}, {"osca_oct", 0.0f},
            {"osca_semi", 12.0f}, {"oscb_semi", 7.0f}, {"osca_wt_pos", 0.16f}, {"osca_warp_amt", 0.56f}, {"osca_blend", 0.48f},
            {"osca_level", 0.82f}, {"oscb_level", 0.66f},
            {"flt_mode", 5.0f}, {"flt_cutoff", 2400.0f}, {"flt_res", 0.72f}, {"flt2_drive", 0.52f},
            {"oscb_detune", 0.54f}, {"flt_fat", 0.42f}, {"flt2_parallel", 1.0f}, {"mod4_amt", 0.28f}, {"lfo3_rate", 6.2f},
            {"env1_attack", 0.002f}, {"env1_decay", 0.44f}, {"env1_sustain", 0.82f}, {"env1_release", 0.22f},
            {"fx_chorus_on", 0.0f}, {"fx_delay_on", 1.0f}, {"fx_delay_mix", 0.24f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.18f}
        });

    // =========================================================================
    // 39. SLAP (3D Real-Time Physical Modeling Organic Electric & Slap Bass -
    //     28-Mode Dual-Polarization FTM String + Finite-Aperture Pickups + Clean 18V Preamp!)
    //     5 Bass + 5 Keys + 5 Lead
    // =========================================================================
    // --- BASS (5) ---
    pushPreset(list, Model_Slap, "Bass", "1964 Vintage P-Bass Finger",
        "Tight, warm, woody Motown fingerstyle electric bass (zero distortion, zero noise) with Neck split-coil punch & flatwound decay!",
        { "FORCE", "AGE", "TONE", "WOOD" }, {
            {"poly_mode", 1.0f}, {"osca_wt", 0.0f}, {"osca_oct", -1.0f}, {"osca_level", 0.74f}, {"flt_drive", 0.0f},
            {"osca_wt_pos", 0.30f}, {"osca_detune", 0.16f}, {"oscb_detune", 0.52f}, {"env1_decay", 1.35f}, {"env1_release", 0.12f},
            {"osca_blend", 0.14f}, {"flt_cutoff", 2400.0f}, {"flt_res", 0.14f}, {"oscb_level", 0.46f}, {"sub_level", 0.44f},
            {"flt_fat", 0.28f}, {"flt2_drive", 0.0f}, {"sub_on", 0.0f}, {"noise_on", 0.0f}, {"flt2_on", 1.0f}, {"flt_on", 0.0f}, {"sub_direct", 1.0f}
        });
    pushPreset(list, Model_Slap, "Bass", "70s Studio Jazz Bass Finger",
        "Tight, crystal-clear organic dual-pickup J-Bass fingerstyle with articulate bridge growl & controlled studio pocket decay!",
        { "PICKUP", "TONE", "WOOD", "COMP" }, {
            {"poly_mode", 0.0f}, {"osca_wt", 0.0f}, {"osca_oct", -1.0f}, {"osca_level", 0.76f}, {"flt_drive", 0.04f},
            {"osca_wt_pos", 0.24f}, {"osca_detune", 0.28f}, {"oscb_detune", 0.22f}, {"env1_decay", 1.50f}, {"env1_release", 0.12f},
            {"osca_blend", 0.54f}, {"flt_cutoff", 4200.0f}, {"flt_res", 0.22f}, {"oscb_level", 0.40f}, {"sub_level", 0.36f},
            {"flt_fat", 0.32f}, {"flt2_drive", 0.0f}, {"sub_on", 0.0f}, {"noise_on", 0.0f}, {"flt2_on", 1.0f}, {"flt_on", 0.0f}, {"sub_direct", 0.0f}
        });
    pushPreset(list, Model_Slap, "Bass", "Marcus 77 J-Bass Slap",
        "Authentic 1977 Jazz Bass thumb-slap & velocity-pop with crisp double-impact 20th-fret clack, mid-scoop & glassy roundwounds!",
        { "SLAP FORCE", "FRET CLANK", "PICKUP", "BASS EQ" }, {
            {"poly_mode", 0.0f}, {"osca_wt", 1.0f}, {"osca_oct", -1.0f}, {"osca_level", 0.86f}, {"flt_drive", 0.64f},
            {"osca_wt_pos", 0.22f}, {"osca_detune", 0.42f}, {"oscb_detune", 0.06f}, {"env1_decay", 1.15f}, {"env1_release", 0.10f},
            {"osca_blend", 0.50f}, {"flt_cutoff", 6200.0f}, {"flt_res", 0.28f}, {"oscb_level", 0.34f}, {"sub_level", 0.52f},
            {"flt_fat", 0.48f}, {"flt2_drive", 0.0f}, {"sub_on", 1.0f}, {"noise_on", 1.0f}, {"flt2_on", 1.0f}, {"flt_on", 0.0f}, {"sub_direct", 0.0f}
        });
    pushPreset(list, Model_Slap, "Bass", "StingRay Active Funk Finger",
        "Articulate bridge-humbucker modern funk electric bass with tight rhythmic pocket, 18V sheen & surgical optical glue!",
        { "BRIDGE PK", "TONE", "COIL Q", "COMP" }, {
            {"poly_mode", 0.0f}, {"osca_wt", 1.0f}, {"osca_oct", -1.0f}, {"osca_level", 0.78f}, {"flt_drive", 0.26f},
            {"osca_wt_pos", 0.20f}, {"osca_detune", 0.36f}, {"oscb_detune", 0.16f}, {"env1_decay", 1.20f}, {"env1_release", 0.10f},
            {"osca_blend", 0.84f}, {"flt_cutoff", 4600.0f}, {"flt_res", 0.30f}, {"oscb_level", 0.34f}, {"sub_level", 0.44f},
            {"flt_fat", 0.46f}, {"flt2_drive", 0.0f}, {"sub_on", 1.0f}, {"noise_on", 1.0f}, {"flt2_on", 1.0f}, {"flt_on", 0.0f}, {"sub_direct", 0.0f}
        });
    pushPreset(list, Model_Slap, "Bass", "Jaco Fretless Bridge Sing",
        "Warm, singing, organic bridge-pickup jazz electric bass with smooth legato glide, natural decay & zero fuzz!",
        { "BRIDGE PK", "WOOD", "TONE", "SUSTAIN" }, {
            {"poly_mode", 2.0f}, {"glide_time", 0.042f}, {"osca_wt", 0.0f}, {"osca_oct", -1.0f}, {"osca_level", 0.72f}, {"flt_drive", 0.0f},
            {"osca_wt_pos", 0.20f}, {"osca_detune", 0.22f}, {"oscb_detune", 0.34f}, {"env1_decay", 2.15f}, {"env1_release", 0.18f},
            {"osca_blend", 0.90f}, {"flt_cutoff", 3200.0f}, {"flt_res", 0.34f}, {"oscb_level", 0.50f}, {"sub_level", 0.34f},
            {"flt_fat", 0.28f}, {"flt2_drive", 0.0f}, {"sub_on", 0.0f}, {"noise_on", 0.0f}, {"flt2_on", 1.0f}, {"flt_on", 0.0f}, {"sub_direct", 1.0f},
            {"fx_chorus_on", 1.0f}, {"fx_chorus_mix", 0.20f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.16f}
        });

    // --- KEYS (5) ---
    pushPreset(list, Model_Slap, "Keys", "Neo-Soul Warm Bass Chords",
        "Silky, pure polyphonic fingerstyle electric bass chords with warm woody body & smooth studio room - zero distortion!",
        { "PICKUP", "TONE", "WOOD", "REVERB" }, {
            {"poly_mode", 0.0f}, {"osca_wt", 0.0f}, {"osca_oct", 0.0f}, {"osca_level", 0.70f}, {"flt_drive", 0.0f},
            {"osca_wt_pos", 0.28f}, {"osca_detune", 0.22f}, {"oscb_detune", 0.34f}, {"env1_decay", 1.95f}, {"env1_release", 0.24f},
            {"osca_blend", 0.36f}, {"flt_cutoff", 3400.0f}, {"flt_res", 0.16f}, {"oscb_level", 0.46f}, {"sub_level", 0.28f},
            {"flt_fat", 0.26f}, {"flt2_drive", 0.0f}, {"sub_on", 0.0f}, {"noise_on", 0.0f}, {"flt2_on", 1.0f}, {"flt_on", 0.0f}, {"sub_direct", 1.0f},
            {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.22f}
        });
    pushPreset(list, Model_Slap, "Keys", "Jaco 12th-Fret Harmonics",
        "Pure crystalline bass harmonics & lyric polyphonic chords bathed in lush 1976 stereo chorus and studio concert hall!",
        { "BRIDGE PK", "STIFF", "CHORUS", "REVERB" }, {
            {"poly_mode", 0.0f}, {"osca_wt", 0.0f}, {"osca_oct", 0.0f}, {"osca_level", 0.72f}, {"flt_drive", 0.0f},
            {"osca_wt_pos", 0.16f}, {"osca_detune", 0.42f}, {"oscb_detune", 0.12f}, {"env1_decay", 2.30f}, {"env1_release", 0.30f},
            {"osca_blend", 0.88f}, {"flt_cutoff", 5000.0f}, {"flt_res", 0.30f}, {"oscb_level", 0.42f}, {"sub_level", 0.22f},
            {"flt_fat", 0.26f}, {"flt2_drive", 0.0f}, {"sub_on", 0.0f}, {"noise_on", 1.0f}, {"flt2_on", 1.0f}, {"flt_on", 0.0f}, {"sub_direct", 0.0f},
            {"fx_chorus_on", 1.0f}, {"fx_chorus_mix", 0.36f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.28f}
        });
    pushPreset(list, Model_Slap, "Keys", "Wooten Two-Hand Tap Chords",
        "Crystal-clear polyphonic two-hand bass tapping chords with clean roundwound shimmer, tight envelope & airy hall!",
        { "STIFF", "PICKUP", "CHORUS", "REVERB" }, {
            {"poly_mode", 0.0f}, {"osca_wt", 1.0f}, {"osca_oct", 0.0f}, {"osca_level", 0.74f}, {"flt_drive", 0.20f},
            {"osca_wt_pos", 0.20f}, {"osca_detune", 0.38f}, {"oscb_detune", 0.14f}, {"env1_decay", 1.85f}, {"env1_release", 0.22f},
            {"osca_blend", 0.62f}, {"flt_cutoff", 5200.0f}, {"flt_res", 0.24f}, {"oscb_level", 0.40f}, {"sub_level", 0.26f},
            {"flt_fat", 0.34f}, {"flt2_drive", 0.0f}, {"sub_on", 1.0f}, {"noise_on", 1.0f}, {"flt2_on", 1.0f}, {"flt_on", 0.0f}, {"sub_direct", 0.0f},
            {"fx_chorus_on", 1.0f}, {"fx_chorus_mix", 0.28f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.22f}
        });
    pushPreset(list, Model_Slap, "Keys", "80s LA Studio Chorus Bass",
        "Polished 1984 studio DI + BBD stereo chorus electric bass with tight groove decay for city-pop & R&B!",
        { "PICKUP", "TONE", "CHORUS", "DELAY" }, {
            {"poly_mode", 0.0f}, {"osca_wt", 0.0f}, {"osca_oct", 0.0f}, {"osca_level", 0.74f}, {"flt_drive", 0.08f},
            {"osca_wt_pos", 0.22f}, {"osca_detune", 0.32f}, {"oscb_detune", 0.16f}, {"env1_decay", 1.65f}, {"env1_release", 0.18f},
            {"osca_blend", 0.62f}, {"flt_cutoff", 4800.0f}, {"flt_res", 0.24f}, {"oscb_level", 0.38f}, {"sub_level", 0.32f},
            {"flt_fat", 0.36f}, {"flt2_drive", 0.0f}, {"sub_on", 1.0f}, {"noise_on", 1.0f}, {"flt2_on", 1.0f}, {"flt_on", 0.0f}, {"sub_direct", 0.0f},
            {"fx_chorus_on", 1.0f}, {"fx_chorus_mix", 0.34f}, {"fx_delay_on", 1.0f}, {"fx_delay_mix", 0.16f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.18f}
        });
    pushPreset(list, Model_Slap, "Keys", "Palm-Mute Disco Pocket",
        "Clean, tight, woody palm-muted finger/pick bass pocket with crisp attack & short percussive decay for disco and funk!",
        { "FORCE", "AGE", "SUSTAIN", "COMP" }, {
            {"poly_mode", 0.0f}, {"osca_wt", 4.0f}, {"osca_oct", -1.0f}, {"osca_level", 0.78f}, {"flt_drive", 0.12f},
            {"osca_wt_pos", 0.26f}, {"osca_detune", 0.24f}, {"oscb_detune", 0.42f}, {"env1_decay", 0.65f}, {"env1_release", 0.10f},
            {"osca_blend", 0.38f}, {"flt_cutoff", 3200.0f}, {"flt_res", 0.18f}, {"oscb_level", 0.44f}, {"sub_level", 0.42f},
            {"flt_fat", 0.38f}, {"flt2_drive", 0.0f}, {"sub_on", 0.0f}, {"noise_on", 0.0f}, {"flt2_on", 1.0f}, {"flt_on", 0.0f}, {"sub_direct", 1.0f}
        });

    // --- LEAD (5) ---
    pushPreset(list, Model_Slap, "Lead", "Larry Graham Thumb Slap",
        "Iconic 1970s funk thumb-slap groove with deep chest-thumping neck punch, crisp double-impact fret snap & tight pocket!",
        { "THUMB", "FRET CLANK", "PICKUP", "BASS" }, {
            {"poly_mode", 1.0f}, {"osca_wt", 2.0f}, {"osca_oct", -1.0f}, {"osca_level", 0.88f}, {"flt_drive", 0.68f},
            {"osca_wt_pos", 0.24f}, {"osca_detune", 0.38f}, {"oscb_detune", 0.08f}, {"env1_decay", 0.98f}, {"env1_release", 0.09f},
            {"osca_blend", 0.40f}, {"flt_cutoff", 5400.0f}, {"flt_res", 0.26f}, {"oscb_level", 0.40f}, {"sub_level", 0.58f},
            {"flt_fat", 0.50f}, {"flt2_drive", 0.0f}, {"sub_on", 1.0f}, {"noise_on", 1.0f}, {"flt2_on", 1.0f}, {"flt_on", 0.0f}, {"sub_direct", 1.0f}
        });
    pushPreset(list, Model_Slap, "Lead", "Seinfeld Studio Pop Lead",
        "Explosive, glassy, ultra-clean index-finger popped funk bass with +58c tension snap, double-impact clack & zero hiss!",
        { "POP FORCE", "FRET CLANK", "STIFF", "COMP" }, {
            {"poly_mode", 1.0f}, {"glide_time", 0.015f}, {"osca_wt", 3.0f}, {"osca_oct", -1.0f}, {"osca_level", 0.88f}, {"flt_drive", 0.72f},
            {"osca_wt_pos", 0.18f}, {"osca_detune", 0.48f}, {"oscb_detune", 0.04f}, {"env1_decay", 0.95f}, {"env1_release", 0.09f},
            {"osca_blend", 0.64f}, {"flt_cutoff", 6800.0f}, {"flt_res", 0.30f}, {"oscb_level", 0.34f}, {"sub_level", 0.46f},
            {"flt_fat", 0.52f}, {"flt2_drive", 0.0f}, {"sub_on", 1.0f}, {"noise_on", 1.0f}, {"flt2_on", 1.0f}, {"flt_on", 0.0f}, {"sub_direct", 0.0f},
            {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.12f}
        });
    pushPreset(list, Model_Slap, "Lead", "Stanley Clarke Piccolo Solo",
        "Singing octave-up electric piccolo bass melodic solo with articulate bridge-coil warmth & studio stereo echo!",
        { "FORCE", "BRIDGE PK", "WOOD", "DELAY" }, {
            {"poly_mode", 2.0f}, {"glide_time", 0.032f}, {"osca_wt", 0.0f}, {"osca_oct", 0.0f}, {"osca_level", 0.76f}, {"flt_drive", 0.16f},
            {"osca_wt_pos", 0.18f}, {"osca_detune", 0.40f}, {"oscb_detune", 0.12f}, {"env1_decay", 2.90f}, {"env1_release", 0.26f},
            {"osca_blend", 0.84f}, {"flt_cutoff", 5200.0f}, {"flt_res", 0.30f}, {"oscb_level", 0.46f}, {"sub_level", 0.30f},
            {"flt_fat", 0.34f}, {"flt2_drive", 0.0f}, {"sub_on", 0.0f}, {"noise_on", 1.0f}, {"flt2_on", 1.0f}, {"flt_on", 0.0f}, {"sub_direct", 0.0f},
            {"fx_delay_on", 1.0f}, {"fx_delay_mix", 0.22f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.20f}
        });
    pushPreset(list, Model_Slap, "Lead", "Bootsy Mu-Tron Funk Bass",
        "Tight organic electric bass driving the juicy vocal Mu-Tron envelope auto-filter for authentic P-Funk grooves!",
        { "FORCE", "TONE", "COIL Q", "BASS" }, {
            {"poly_mode", 1.0f}, {"osca_wt", 1.0f}, {"osca_oct", -1.0f}, {"osca_level", 0.82f}, {"flt_drive", 0.26f},
            {"osca_wt_pos", 0.24f}, {"osca_detune", 0.28f}, {"oscb_detune", 0.18f}, {"env1_decay", 1.15f}, {"env1_release", 0.11f},
            {"osca_blend", 0.50f}, {"flt_cutoff", 4200.0f}, {"flt_res", 0.30f}, {"oscb_level", 0.40f}, {"sub_level", 0.50f},
            {"flt_fat", 0.38f}, {"flt2_drive", 0.0f}, {"sub_on", 0.0f}, {"noise_on", 1.0f}, {"flt2_on", 1.0f}, {"flt_on", 1.0f}, {"sub_direct", 1.0f}
        });
    pushPreset(list, Model_Slap, "Lead", "SVT Tube Pick Rock Bass",
        "Tight plectrum-picked rock electric bass with warm SVT tube punch, controlled decay & zero harsh fizz!",
        { "PICK FORCE", "DRIVE", "PICKUP", "BASS" }, {
            {"poly_mode", 1.0f}, {"osca_wt", 4.0f}, {"osca_oct", -1.0f}, {"osca_level", 0.82f}, {"flt_drive", 0.18f},
            {"osca_wt_pos", 0.20f}, {"osca_detune", 0.34f}, {"oscb_detune", 0.18f}, {"env1_decay", 1.10f}, {"env1_release", 0.10f},
            {"osca_blend", 0.64f}, {"flt_cutoff", 4400.0f}, {"flt_res", 0.26f}, {"oscb_level", 0.38f}, {"sub_level", 0.46f},
            {"flt_fat", 0.40f}, {"flt2_drive", 0.28f}, {"sub_on", 0.0f}, {"noise_on", 1.0f}, {"flt2_on", 1.0f}, {"flt_on", 0.0f}, {"sub_direct", 1.0f}
        });

    // =========================================================================
    // 40. BRATTY (BR-1 - Modern Physical Modeling Brass & Woodwind Workstation)
    //     12 Acoustic Instruments: 6 Brass + 6 Woodwind | 15 Iconic Presets!
    // =========================================================================
    // --- BASS (5) ---
    pushPreset(list, Model_Bratty, "Bass", "Concert Tuba Orchestral Sub",
        "Massive wide-conical Concert Tuba brass bass with deep chesty lip-reed weight and scoring-stage room air.",
        { "BREATH", "BRATTY", "ROOM", "HALL" }, {
            {"poly_mode", 1.0f}, {"glide_time", 0.030f}, {"oscb_on", 0.0f}, {"osca_wt", 4.0f}, {"osca_oct", 0.0f},
            {"osca_wt_pos", 0.72f}, {"osca_warp_amt", 0.42f}, {"osca_detune", 0.34f}, {"noise_level", 0.10f},
            {"osca_blend", 0.0f}, {"flt_drive", 0.50f}, {"oscb_wt_pos", 0.14f}, {"lfo1_rate", 4.6f},
            {"flt_mode", 0.0f}, {"flt_cutoff", 3200.0f}, {"flt_res", 0.36f}, {"oscb_detune", 0.0f},
            {"env1_attack", 0.035f}, {"env1_release", 0.20f}, {"sub_level", 0.42f},
            {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.78f}, {"fx_reverb_mix", 0.24f}
        });
    pushPreset(list, Model_Bratty, "Bass", "Funky Tenor Trombone Bass",
        "Punchy cylindrical slide Tenor Trombone with crisp brassy shockwave bite, subtle growl and legato slide.",
        { "BREATH", "BITE", "GROWL", "SLIDE" }, {
            {"poly_mode", 2.0f}, {"glide_time", 0.068f}, {"oscb_on", 0.0f}, {"osca_wt", 2.0f}, {"osca_oct", 0.0f},
            {"osca_wt_pos", 0.78f}, {"osca_warp_amt", 0.72f}, {"osca_detune", 0.52f}, {"noise_level", 0.12f},
            {"osca_blend", 0.18f}, {"flt_drive", 0.74f}, {"oscb_wt_pos", 0.18f}, {"lfo1_rate", 5.2f},
            {"flt_mode", 0.0f}, {"flt_cutoff", 6200.0f}, {"flt_res", 0.34f}, {"oscb_detune", 0.0f},
            {"env1_attack", 0.016f}, {"env1_release", 0.13f}, {"sub_level", 0.28f},
            {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.58f}, {"fx_reverb_mix", 0.16f}
        });
    pushPreset(list, Model_Bratty, "Bass", "Smoky Tenor Sax Subtone Bass",
        "Late-night jazz club Tenor Saxophone in warm Subtone chamber mode with breathy reed air and husky growl.",
        { "BREATH", "SUBTONE", "AIR", "GROWL" }, {
            {"poly_mode", 2.0f}, {"glide_time", 0.044f}, {"oscb_on", 1.0f}, {"osca_wt", 1.0f}, {"osca_oct", 0.0f},
            {"osca_wt_pos", 0.72f}, {"osca_warp_amt", 0.58f}, {"osca_detune", 0.48f}, {"noise_level", 0.34f},
            {"osca_blend", 0.12f}, {"flt_drive", 0.44f}, {"oscb_wt_pos", 0.34f}, {"lfo1_rate", 5.1f},
            {"flt_mode", 2.0f}, {"flt_cutoff", 6200.0f}, {"flt_res", 0.34f}, {"oscb_detune", 0.0f},
            {"env1_attack", 0.024f}, {"env1_release", 0.18f}, {"sub_level", 0.40f},
            {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.68f}, {"fx_reverb_mix", 0.24f}
        });
    pushPreset(list, Model_Bratty, "Bass", "Chalumeau Dark Clarinet Low",
        "Rich woody grenadilla Bb Clarinet in its iconic hollow odd-harmonic Chalumeau low register.",
        { "BREATH", "ODD BITE", "EMBOUCHURE", "ROOM" }, {
            {"poly_mode", 2.0f}, {"glide_time", 0.034f}, {"oscb_on", 1.0f}, {"osca_wt", 2.0f}, {"osca_oct", -1.0f},
            {"osca_wt_pos", 0.68f}, {"osca_warp_amt", 0.54f}, {"osca_detune", 0.42f}, {"noise_level", 0.22f},
            {"osca_blend", 0.0f}, {"flt_drive", 0.42f}, {"oscb_wt_pos", 0.22f}, {"lfo1_rate", 5.0f},
            {"flt_mode", 0.0f}, {"flt_cutoff", 5200.0f}, {"flt_res", 0.30f}, {"oscb_detune", 0.0f},
            {"env1_attack", 0.030f}, {"env1_release", 0.18f}, {"sub_level", 0.42f},
            {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.74f}, {"fx_reverb_mix", 0.26f}
        });
    pushPreset(list, Model_Bratty, "Bass", "Cinematic Low Brass Pedals",
        "Epic film-score ensemble low brass stacking coiled French Horn warmth with brassy fortissimo power.",
        { "BREATH", "BRATTY", "ENSEMBLE", "HALL" }, {
            {"poly_mode", 0.0f}, {"glide_time", 0.020f}, {"oscb_on", 0.0f}, {"osca_wt", 3.0f}, {"osca_oct", -1.0f},
            {"osca_wt_pos", 0.80f}, {"osca_warp_amt", 0.68f}, {"osca_detune", 0.42f}, {"noise_level", 0.10f},
            {"osca_blend", 0.0f}, {"flt_drive", 0.40f}, {"oscb_wt_pos", 0.12f}, {"lfo1_rate", 4.8f},
            {"flt_mode", 0.0f}, {"flt_cutoff", 3800.0f}, {"flt_res", 0.34f}, {"oscb_detune", 0.62f},
            {"env1_attack", 0.065f}, {"env1_release", 0.32f}, {"sub_level", 0.48f},
            {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.88f}, {"fx_reverb_mix", 0.34f}
        });

    // --- KEYS (5) ---
    pushPreset(list, Model_Bratty, "Keys", "Hollywood Brass Section Swell",
        "Widescreen studio Brass Section ensemble blending Trumpet, Horn and Trombone players in stereo.",
        { "BREATH", "BRATTY", "ENSEMBLE", "HALL" }, {
            {"poly_mode", 0.0f}, {"glide_time", 0.015f}, {"oscb_on", 0.0f}, {"osca_wt", 5.0f}, {"osca_oct", 0.0f},
            {"osca_wt_pos", 0.76f}, {"osca_warp_amt", 0.64f}, {"osca_detune", 0.50f}, {"noise_level", 0.12f},
            {"osca_blend", 0.0f}, {"flt_drive", 0.58f}, {"oscb_wt_pos", 0.16f}, {"lfo1_rate", 5.3f},
            {"flt_mode", 0.0f}, {"flt_cutoff", 8800.0f}, {"flt_res", 0.32f}, {"oscb_detune", 0.74f},
            {"env1_attack", 0.048f}, {"env1_release", 0.24f}, {"sub_level", 0.44f},
            {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.84f}, {"fx_reverb_mix", 0.30f}
        });
    pushPreset(list, Model_Bratty, "Keys", "Noble French Horn Choir",
        "Lush polyphonic orchestral French Horn choir with warm hand-in-bell conical depth and cathedral hall.",
        { "BREATH", "TONE", "ENSEMBLE", "HALL" }, {
            {"poly_mode", 0.0f}, {"glide_time", 0.018f}, {"oscb_on", 0.0f}, {"osca_wt", 3.0f}, {"osca_oct", 0.0f},
            {"osca_wt_pos", 0.66f}, {"osca_warp_amt", 0.44f}, {"osca_detune", 0.40f}, {"noise_level", 0.10f},
            {"osca_blend", 0.0f}, {"flt_drive", 0.32f}, {"oscb_wt_pos", 0.18f}, {"lfo1_rate", 4.9f},
            {"flt_mode", 0.0f}, {"flt_cutoff", 3600.0f}, {"flt_res", 0.36f}, {"oscb_detune", 0.58f},
            {"env1_attack", 0.085f}, {"env1_release", 0.36f}, {"sub_level", 0.48f},
            {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.88f}, {"fx_reverb_mix", 0.34f}
        });
    pushPreset(list, Model_Bratty, "Keys", "Velvet Flugelhorn Jazz Chords",
        "Warm rose-gold conical Flugelhorn ballad voicings in Cup Mute velvet mode with silky intimate room.",
        { "BREATH", "CUP MUTE", "VIBRATO", "ROOM" }, {
            {"poly_mode", 0.0f}, {"glide_time", 0.022f}, {"oscb_on", 0.0f}, {"osca_wt", 1.0f}, {"osca_oct", 0.0f},
            {"osca_wt_pos", 0.60f}, {"osca_warp_amt", 0.34f}, {"osca_detune", 0.42f}, {"noise_level", 0.14f},
            {"osca_blend", 0.0f}, {"flt_drive", 0.30f}, {"oscb_wt_pos", 0.24f}, {"lfo1_rate", 5.1f},
            {"flt_mode", 3.0f}, {"flt_cutoff", 4400.0f}, {"flt_res", 0.28f}, {"oscb_detune", 0.32f},
            {"env1_attack", 0.055f}, {"env1_release", 0.26f}, {"sub_level", 0.40f},
            {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.72f}, {"fx_reverb_mix", 0.26f}
        });
    pushPreset(list, Model_Bratty, "Keys", "Woodwind Chamber Clarinet",
        "Warm polyphonic Bb Clarinet woodwind ensemble with authentic cylindrical odd-harmonic clarity.",
        { "BREATH", "CLARITY", "ENSEMBLE", "HALL" }, {
            {"poly_mode", 0.0f}, {"glide_time", 0.014f}, {"oscb_on", 1.0f}, {"osca_wt", 2.0f}, {"osca_oct", 0.0f},
            {"osca_wt_pos", 0.66f}, {"osca_warp_amt", 0.48f}, {"osca_detune", 0.46f}, {"noise_level", 0.20f},
            {"osca_blend", 0.0f}, {"flt_drive", 0.40f}, {"oscb_wt_pos", 0.22f}, {"lfo1_rate", 5.2f},
            {"flt_mode", 0.0f}, {"flt_cutoff", 6200.0f}, {"flt_res", 0.30f}, {"oscb_detune", 0.46f},
            {"env1_attack", 0.044f}, {"env1_release", 0.24f}, {"sub_level", 0.44f},
            {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.80f}, {"fx_reverb_mix", 0.28f}
        });
    pushPreset(list, Model_Bratty, "Keys", "Breathless Concert Flute Pad",
        "Expressive silver Concert Flute with Verge-Fabre octave-chiff attack, warm H2 shimmer and shimmering hall.",
        { "BREATH", "AIR CHIFF", "ENSEMBLE", "HALL" }, {
            {"poly_mode", 0.0f}, {"glide_time", 0.022f}, {"oscb_on", 1.0f}, {"osca_wt", 4.0f}, {"osca_oct", 0.0f},
            {"osca_wt_pos", 0.68f}, {"osca_warp_amt", 0.44f}, {"osca_detune", 0.54f}, {"noise_level", 0.46f},
            {"osca_blend", 0.0f}, {"flt_drive", 0.42f}, {"oscb_wt_pos", 0.30f}, {"lfo1_rate", 5.2f},
            {"flt_mode", 0.0f}, {"flt_cutoff", 9200.0f}, {"flt_res", 0.26f}, {"oscb_detune", 0.36f},
            {"env1_attack", 0.048f}, {"env1_release", 0.34f}, {"sub_level", 0.46f},
            {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.86f}, {"fx_reverb_mix", 0.32f}
        });

    // --- LEAD (5) ---
    pushPreset(list, Model_Bratty, "Lead", "Golden Bb Trumpet Solo",
        "Expressive solo Bb Trumpet with authentic lip-reed shockwave brassiness, crisp tongue and natural vibrato.",
        { "BREATH", "BRATTY", "TONGUE", "VIBRATO" }, {
            {"poly_mode", 2.0f}, {"glide_time", 0.024f}, {"oscb_on", 0.0f}, {"osca_wt", 0.0f}, {"osca_oct", 0.0f},
            {"osca_wt_pos", 0.74f}, {"osca_warp_amt", 0.66f}, {"osca_detune", 0.54f}, {"noise_level", 0.14f},
            {"osca_blend", 0.0f}, {"flt_drive", 0.64f}, {"oscb_wt_pos", 0.28f}, {"lfo1_rate", 5.6f},
            {"flt_mode", 0.0f}, {"flt_cutoff", 9800.0f}, {"flt_res", 0.34f}, {"oscb_detune", 0.0f},
            {"env1_attack", 0.018f}, {"env1_release", 0.14f}, {"sub_level", 0.34f},
            {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.74f}, {"fx_reverb_mix", 0.24f}
        });
    pushPreset(list, Model_Bratty, "Lead", "Miles Harmon Jazz Trumpet",
        "Iconic stem-out Harmon Mute jazz Bb Trumpet with intimate metallic buzz resonance and smoky club air.",
        { "BREATH", "HARMON", "VIBRATO", "ROOM" }, {
            {"poly_mode", 2.0f}, {"glide_time", 0.036f}, {"oscb_on", 0.0f}, {"osca_wt", 0.0f}, {"osca_oct", 0.0f},
            {"osca_wt_pos", 0.66f}, {"osca_warp_amt", 0.58f}, {"osca_detune", 0.56f}, {"noise_level", 0.18f},
            {"osca_blend", 0.0f}, {"flt_drive", 0.48f}, {"oscb_wt_pos", 0.22f}, {"lfo1_rate", 5.2f},
            {"flt_mode", 2.0f}, {"flt_cutoff", 8400.0f}, {"flt_res", 0.36f}, {"oscb_detune", 0.0f},
            {"env1_attack", 0.026f}, {"env1_release", 0.16f}, {"sub_level", 0.36f},
            {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.68f}, {"fx_reverb_mix", 0.26f}
        });
    pushPreset(list, Model_Bratty, "Lead", "Soulful Alto Saxophone Lead",
        "Singing conical single-reed Alto Saxophone solo with rich vocal formants, expressive growl and jazz vibrato!",
        { "BREATH", "GROWL", "VIBRATO", "HALL" }, {
            {"poly_mode", 2.0f}, {"glide_time", 0.042f}, {"oscb_on", 1.0f}, {"osca_wt", 0.0f}, {"osca_oct", 0.0f},
            {"osca_wt_pos", 0.74f}, {"osca_warp_amt", 0.62f}, {"osca_detune", 0.52f}, {"noise_level", 0.28f},
            {"osca_blend", 0.18f}, {"flt_drive", 0.52f}, {"oscb_wt_pos", 0.38f}, {"lfo1_rate", 5.4f},
            {"flt_mode", 0.0f}, {"flt_cutoff", 7400.0f}, {"flt_res", 0.34f}, {"oscb_detune", 0.0f},
            {"env1_attack", 0.020f}, {"env1_release", 0.16f}, {"sub_level", 0.38f},
            {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.72f}, {"fx_reverb_mix", 0.24f}
        });
    pushPreset(list, Model_Bratty, "Lead", "Pastoral Concert Oboe Solo",
        "Expressive double-reed Concert Oboe solo with signature twin pastoral nasal formants and lyrical vibrato.",
        { "BREATH", "NASAL Q", "VIBRATO", "HALL" }, {
            {"poly_mode", 2.0f}, {"glide_time", 0.022f}, {"oscb_on", 1.0f}, {"osca_wt", 3.0f}, {"osca_oct", 0.0f},
            {"osca_wt_pos", 0.70f}, {"osca_warp_amt", 0.54f}, {"osca_detune", 0.52f}, {"noise_level", 0.16f},
            {"osca_blend", 0.0f}, {"flt_drive", 0.44f}, {"oscb_wt_pos", 0.34f}, {"lfo1_rate", 5.6f},
            {"flt_mode", 0.0f}, {"flt_cutoff", 8200.0f}, {"flt_res", 0.44f}, {"oscb_detune", 0.0f},
            {"env1_attack", 0.030f}, {"env1_release", 0.18f}, {"sub_level", 0.44f},
            {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.82f}, {"fx_reverb_mix", 0.28f}
        });
    pushPreset(list, Model_Bratty, "Lead", "Sparkling Piccolo Flute Solo",
        "Crisp +1 octave orchestral Piccolo solo with delicate silver-headjoint air-jet chiff and bright brilliance.",
        { "BREATH", "AIR CHIFF", "VIBRATO", "HALL" }, {
            {"poly_mode", 2.0f}, {"glide_time", 0.016f}, {"oscb_on", 1.0f}, {"osca_wt", 5.0f}, {"osca_oct", 0.0f},
            {"osca_wt_pos", 0.66f}, {"osca_warp_amt", 0.44f}, {"osca_detune", 0.52f}, {"noise_level", 0.46f},
            {"osca_blend", 0.0f}, {"flt_drive", 0.58f}, {"oscb_wt_pos", 0.28f}, {"lfo1_rate", 5.8f},
            {"flt_mode", 0.0f}, {"flt_cutoff", 13500.0f}, {"flt_res", 0.26f}, {"oscb_detune", 0.0f},
            {"env1_attack", 0.016f}, {"env1_release", 0.16f}, {"sub_level", 0.38f},
            {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.80f}, {"fx_reverb_mix", 0.26f}
        });
}

} // namespace larus::preset_bank
