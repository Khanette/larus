#pragma once
#include "PresetBankPart1.h"

namespace larus::preset_bank
{

inline void appendPart3(std::vector<PresetData>& list)
{
    // =========================================================================
    // 17. LINEAR 50 (1987 Roland D-50 LA-32 — PCM Attack + Synth TVF + 2-Band EQ)
    //     5 Bass + 5 Keys + 5 Lead
    // =========================================================================
    // --- BASS (5) ---
    pushPreset(list, Model_Linear50, "Bass", "D-50 Bass Marimba Pluck",
        "Classic 1987 Roland D-50 percussive LA-32 bass combining woody PCM mallet transient with resonant Synth LP24 body.",
        { "PCM ATK", "TVF CUT", "EQ DEPTH", "CHORUS" }, {
            {"poly_mode", 1.0f}, {"osca_wt", 2.0f}, {"oscb_wt", 3.0f}, {"osca_blend", 0.42f}, {"osca_wt_pos", 0.68f},
            {"osca_oct", -1.0f}, {"oscb_semi", 0.0f}, {"oscb_wt_pos", 0.26f}, {"oscb_warp_amt", 0.18f},
            {"flt_cutoff", 920.0f}, {"flt_res", 0.26f}, {"flt_drive", 0.22f}, {"flt_fat", 0.52f},
            {"env1_attack", 0.003f}, {"env1_decay", 0.42f}, {"env1_sustain", 0.45f}, {"env1_release", 0.18f},
            {"env2_attack", 0.002f}, {"env2_decay", 0.26f}, {"env2_sustain", 0.12f}, {"mod1_amt", 0.56f},
            {"fx_chorus_on", 0.0f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.10f}
        });
    pushPreset(list, Model_Linear50, "Bass", "LA-32 Slap Pop Bass",
        "Iconic 1980s R&B/pop Roland D-50 slap bass pairing metallic PCM thumb pop with tight LA-32 pulse-width saw bottom.",
        { "SLAP POP", "TVF CUT", "RES", "EQ" }, {
            {"poly_mode", 1.0f}, {"osca_wt", 2.0f}, {"oscb_wt", 5.0f}, {"osca_blend", 0.50f}, {"osca_wt_pos", 0.78f},
            {"osca_oct", -1.0f}, {"oscb_wt_pos", 0.48f}, {"oscb_warp_amt", 0.30f},
            {"flt_cutoff", 1280.0f}, {"flt_res", 0.32f}, {"flt_drive", 0.26f}, {"flt_fat", 0.58f},
            {"env1_attack", 0.002f}, {"env1_decay", 0.34f}, {"env1_sustain", 0.32f}, {"env1_release", 0.14f},
            {"env2_attack", 0.002f}, {"env2_decay", 0.18f}, {"env2_sustain", 0.10f}, {"mod1_amt", 0.62f},
            {"fx_chorus_on", 1.0f}, {"fx_chorus_mix", 0.16f}, {"fx_reverb_on", 0.0f}
        });
    pushPreset(list, Model_Linear50, "Bass", "Digital Fretless Sub",
        "Smooth late-80s fretless LA bass using D-50 Structure 1 dual-synth partials, silky chorus & vocal mid bump.",
        { "GLIDE", "TVF CUT", "CHORUS", "EQ" }, {
            {"poly_mode", 2.0f}, {"glide_time", 0.075f}, {"osca_wt", 0.0f}, {"oscb_wt", 1.0f}, {"osca_blend", 0.58f},
            {"osca_oct", -1.0f}, {"oscb_wt_pos", 0.18f}, {"oscb_warp_amt", 0.28f},
            {"flt_cutoff", 780.0f}, {"flt_res", 0.36f}, {"flt_drive", 0.18f}, {"flt_fat", 0.48f},
            {"env1_attack", 0.008f}, {"env1_decay", 0.58f}, {"env1_sustain", 0.66f}, {"env1_release", 0.24f},
            {"env2_attack", 0.015f}, {"env2_decay", 0.32f}, {"env2_sustain", 0.24f}, {"mod1_amt", 0.44f},
            {"fx_chorus_on", 1.0f}, {"fx_chorus_mix", 0.28f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.14f}
        });
    pushPreset(list, Model_Linear50, "Bass", "New Jack Ring-Mod Bass",
        "Aggressive 1988 New Jack Swing D-50 Structure 4 ring-modulated synth bass with punchy pitch transient.",
        { "RING MOD", "TVF CUT", "P-ENV", "DRIVE" }, {
            {"poly_mode", 1.0f}, {"osca_wt", 3.0f}, {"oscb_wt", 5.0f}, {"osca_blend", 0.46f}, {"osca_warp_amt", 0.48f},
            {"osca_oct", -1.0f}, {"oscb_semi", 12.0f}, {"oscb_wt_pos", 0.36f},
            {"flt_cutoff", 980.0f}, {"flt_res", 0.28f}, {"flt_drive", 0.30f}, {"flt_fat", 0.54f},
            {"env1_attack", 0.002f}, {"env1_decay", 0.36f}, {"env1_sustain", 0.48f}, {"env1_release", 0.14f},
            {"env2_attack", 0.002f}, {"env2_decay", 0.22f}, {"env2_sustain", 0.12f}, {"mod1_amt", 0.58f},
            {"mod3_amt", 0.18f}, {"fx_chorus_on", 0.0f}, {"fx_reverb_on", 0.0f}
        });
    pushPreset(list, Model_Linear50, "Bass", "Miami Vice Pulse Bass",
        "Tight 1987 neon soundtrack D-50 PWM sawtooth bass with crisp 2-band tone EQ and stereo 1/8 delay.",
        { "TVF CUT", "PWM", "EQ", "DELAY" }, {
            {"poly_mode", 1.0f}, {"osca_wt", 2.0f}, {"oscb_wt", 1.0f}, {"osca_blend", 0.62f}, {"osca_wt_pos", 0.44f},
            {"osca_oct", -1.0f}, {"oscb_wt_pos", 0.52f}, {"oscb_warp_amt", 0.46f},
            {"flt_cutoff", 740.0f}, {"flt_res", 0.24f}, {"flt_drive", 0.20f}, {"flt_fat", 0.46f},
            {"env1_attack", 0.003f}, {"env1_decay", 0.38f}, {"env1_sustain", 0.54f}, {"env1_release", 0.16f},
            {"env2_attack", 0.002f}, {"env2_decay", 0.20f}, {"env2_sustain", 0.10f}, {"mod1_amt", 0.54f},
            {"fx_chorus_on", 1.0f}, {"fx_chorus_mix", 0.18f}, {"fx_delay_on", 1.0f}, {"fx_delay_mix", 0.16f}, {"fx_reverb_on", 0.0f}
        });
    // --- KEYS (5) ---
    pushPreset(list, Model_Linear50, "Keys", "I-11 Fantasia Bell Pad",
        "THE legendary 1987 Roland D-50 preset #11: sparkling PCM crystal bell attack blooming over warm LA-32 string pad.",
        { "PCM BELL", "TVF PAD", "CHORUS", "HALL" }, {
            {"poly_mode", 0.0f}, {"osca_wt", 2.0f}, {"oscb_wt", 0.0f}, {"osca_blend", 0.48f}, {"osca_wt_pos", 0.66f},
            {"osca_detune", 0.36f}, {"oscb_wt_pos", 0.24f}, {"oscb_warp_amt", 0.38f},
            {"flt_cutoff", 2750.0f}, {"flt_res", 0.20f}, {"flt_fat", 0.46f},
            {"env1_attack", 0.008f}, {"env1_decay", 1.85f}, {"env1_sustain", 0.82f}, {"env1_release", 1.45f},
            {"env2_attack", 0.26f}, {"env2_decay", 1.40f}, {"env2_sustain", 0.44f}, {"mod1_amt", 0.36f},
            {"fx_chorus_on", 1.0f}, {"fx_chorus_mix", 0.42f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.38f}
        });
    pushPreset(list, Model_Linear50, "Keys", "I-31 Pizzagogo Pluck",
        "Enya & late-80s pop classic D-50 Pizzagogo: plucked pizzicato PCM transient fused with bright metallic mallet ring.",
        { "PIZZ ATK", "TVF CUT", "DELAY", "HALL" }, {
            {"poly_mode", 0.0f}, {"osca_wt", 2.0f}, {"oscb_wt", 1.0f}, {"osca_blend", 0.38f}, {"osca_wt_pos", 0.78f},
            {"osca_detune", 0.28f}, {"oscb_wt_pos", 0.38f}, {"oscb_warp_amt", 0.22f},
            {"flt_cutoff", 3400.0f}, {"flt_res", 0.16f}, {"flt_fat", 0.48f},
            {"env1_attack", 0.003f}, {"env1_decay", 0.72f}, {"env1_sustain", 0.12f}, {"env1_release", 0.52f},
            {"env2_attack", 0.002f}, {"env2_decay", 0.38f}, {"env2_sustain", 0.08f}, {"mod1_amt", 0.46f},
            {"fx_chorus_on", 1.0f}, {"fx_chorus_mix", 0.26f}, {"fx_delay_on", 1.0f}, {"fx_delay_mix", 0.24f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.30f}
        });
    pushPreset(list, Model_Linear50, "Keys", "I-21 Digital Native Dance",
        "Iconic Roland D-50 Digital Native Dance: airy breath-chiff PCM percussion layered over sweeping LA-32 choir pad.",
        { "CHIFF", "TVF CUT", "CHORUS", "SPACE" }, {
            {"poly_mode", 0.0f}, {"osca_wt", 2.0f}, {"oscb_wt", 2.0f}, {"osca_blend", 0.44f}, {"osca_wt_pos", 0.74f},
            {"osca_detune", 0.38f}, {"oscb_wt_pos", 0.46f}, {"oscb_warp_amt", 0.42f},
            {"flt_cutoff", 2950.0f}, {"flt_res", 0.26f}, {"flt_fat", 0.52f},
            {"env1_attack", 0.010f}, {"env1_decay", 1.55f}, {"env1_sustain", 0.76f}, {"env1_release", 1.25f},
            {"env2_attack", 0.14f}, {"env2_decay", 1.15f}, {"env2_sustain", 0.42f}, {"mod1_amt", 0.42f},
            {"fx_chorus_on", 1.0f}, {"fx_chorus_mix", 0.40f}, {"fx_delay_on", 1.0f}, {"fx_delay_mix", 0.22f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.36f}
        });
    pushPreset(list, Model_Linear50, "Keys", "I-51 Soundtrack Fifths",
        "Famous Roland D-50 Soundtrack: stacked +7 semitone fifths with slow cinematic TVF swell & shimmering 1987 hall.",
        { "5TH MIX", "TVF SWELL", "CHORUS", "HALL" }, {
            {"poly_mode", 0.0f}, {"osca_wt", 2.0f}, {"oscb_wt", 6.0f}, {"osca_blend", 0.52f}, {"osca_wt_pos", 0.58f},
            {"osca_detune", 0.40f}, {"oscb_semi", 7.0f}, {"oscb_wt_pos", 0.22f}, {"oscb_warp_amt", 0.34f},
            {"flt_cutoff", 2150.0f}, {"flt_res", 0.20f}, {"flt_fat", 0.44f},
            {"env1_attack", 0.12f}, {"env1_decay", 1.90f}, {"env1_sustain", 0.86f}, {"env1_release", 1.65f},
            {"env2_attack", 0.28f}, {"env2_decay", 1.50f}, {"env2_sustain", 0.46f}, {"mod1_amt", 0.40f},
            {"fx_chorus_on", 1.0f}, {"fx_chorus_mix", 0.44f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.42f}
        });
    pushPreset(list, Model_Linear50, "Keys", "Staccato Heaven Bells",
        "Crystalline D-50 Staccato Heaven combining glassy chime PCM transient with feathery stereo chorus & lush tail.",
        { "CHIME", "TVF CUT", "DELAY", "HALL" }, {
            {"poly_mode", 0.0f}, {"osca_wt", 2.0f}, {"oscb_wt", 0.0f}, {"osca_blend", 0.36f}, {"osca_wt_pos", 0.82f},
            {"osca_detune", 0.32f}, {"oscb_semi", 12.0f}, {"oscb_wt_pos", 0.30f},
            {"flt_cutoff", 4200.0f}, {"flt_res", 0.18f}, {"flt_fat", 0.50f},
            {"env1_attack", 0.004f}, {"env1_decay", 1.25f}, {"env1_sustain", 0.34f}, {"env1_release", 1.20f},
            {"env2_attack", 0.006f}, {"env2_decay", 0.68f}, {"env2_sustain", 0.22f}, {"mod1_amt", 0.42f},
            {"fx_chorus_on", 1.0f}, {"fx_chorus_mix", 0.38f}, {"fx_delay_on", 1.0f}, {"fx_delay_mix", 0.24f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.38f}
        });
    // --- LEAD (5) ---
    pushPreset(list, Model_Linear50, "Lead", "I-13 Living Calliope Lead",
        "Iconic 1987 Roland D-50 Living Calliope: breathy wooden pan-pipe attack melting into soaring LA-32 synth lead.",
        { "BREATH", "TVF CUT", "VIBRATO", "HALL" }, {
            {"poly_mode", 2.0f}, {"glide_time", 0.045f}, {"osca_wt", 2.0f}, {"oscb_wt", 2.0f}, {"osca_blend", 0.46f},
            {"osca_wt_pos", 0.72f}, {"oscb_wt_pos", 0.28f}, {"oscb_warp_amt", 0.26f},
            {"flt_cutoff", 3600.0f}, {"flt_res", 0.22f}, {"flt_fat", 0.46f},
            {"env1_attack", 0.012f}, {"env1_decay", 0.65f}, {"env1_sustain", 0.86f}, {"env1_release", 0.48f},
            {"env2_attack", 0.025f}, {"env2_decay", 0.55f}, {"env2_sustain", 0.52f}, {"mod1_amt", 0.34f},
            {"mod2_amt", 0.045f}, {"fx_chorus_on", 1.0f}, {"fx_chorus_mix", 0.28f}, {"fx_delay_on", 1.0f}, {"fx_delay_mix", 0.20f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.30f}
        });
    pushPreset(list, Model_Linear50, "Lead", "Bottle Blow Shakuhachi",
        "Enigma-era D-50 Bottle Blow lead with woody PCM chiff burst, expressive glide & cavernous stereo echo.",
        { "CHIFF", "TVF CUT", "DELAY", "HALL" }, {
            {"poly_mode", 2.0f}, {"glide_time", 0.06f}, {"osca_wt", 2.0f}, {"oscb_wt", 2.0f}, {"osca_blend", 0.34f},
            {"osca_wt_pos", 0.84f}, {"oscb_wt_pos", 0.14f}, {"oscb_warp_amt", 0.18f},
            {"flt_cutoff", 3200.0f}, {"flt_res", 0.28f}, {"flt_fat", 0.42f},
            {"env1_attack", 0.016f}, {"env1_decay", 0.72f}, {"env1_sustain", 0.78f}, {"env1_release", 0.55f},
            {"env2_attack", 0.020f}, {"env2_decay", 0.48f}, {"env2_sustain", 0.45f}, {"mod1_amt", 0.38f},
            {"mod2_amt", 0.04f}, {"fx_delay_on", 1.0f}, {"fx_delay_mix", 0.28f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.36f}
        });
    pushPreset(list, Model_Linear50, "Lead", "Horn Section LA Lead",
        "Bold 1987 pop-ballad D-50 brass solo with punchy horn PCM attack, bright TVF contour & stadium reverb.",
        { "HORN ATK", "TVF CUT", "EQ", "HALL" }, {
            {"poly_mode", 0.0f}, {"osca_wt", 2.0f}, {"oscb_wt", 7.0f}, {"osca_blend", 0.52f}, {"osca_wt_pos", 0.68f},
            {"osca_detune", 0.28f}, {"oscb_wt_pos", 0.22f}, {"oscb_warp_amt", 0.32f},
            {"flt_cutoff", 2600.0f}, {"flt_res", 0.22f}, {"flt_drive", 0.24f}, {"flt_fat", 0.52f},
            {"env1_attack", 0.015f}, {"env1_decay", 0.65f}, {"env1_sustain", 0.84f}, {"env1_release", 0.38f},
            {"env2_attack", 0.028f}, {"env2_decay", 0.52f}, {"env2_sustain", 0.48f}, {"mod1_amt", 0.46f},
            {"fx_chorus_on", 1.0f}, {"fx_chorus_mix", 0.24f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.28f}
        });
    pushPreset(list, Model_Linear50, "Lead", "Metal Harp Sync Lead",
        "Cutting D-50 Structure 4 ring-modulated glass-metal solo lead with biting upper harmonics and stereo delay.",
        { "RING MOD", "TVF CUT", "DELAY", "HALL" }, {
            {"poly_mode", 2.0f}, {"glide_time", 0.04f}, {"osca_wt", 3.0f}, {"oscb_wt", 5.0f}, {"osca_blend", 0.50f},
            {"osca_warp_amt", 0.52f}, {"oscb_semi", 7.0f}, {"oscb_wt_pos", 0.40f},
            {"flt_cutoff", 4100.0f}, {"flt_res", 0.30f}, {"flt_drive", 0.26f}, {"flt_fat", 0.48f},
            {"env1_attack", 0.005f}, {"env1_decay", 0.55f}, {"env1_sustain", 0.82f}, {"env1_release", 0.36f},
            {"env2_attack", 0.006f}, {"env2_decay", 0.42f}, {"env2_sustain", 0.40f}, {"mod1_amt", 0.44f},
            {"fx_delay_on", 1.0f}, {"fx_delay_mix", 0.24f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.26f}
        });
    pushPreset(list, Model_Linear50, "Lead", "Jean-Michel Glass Solo",
        "Revolutions-era Jarre D-50 crystalline lead blending PCM glass attack, silky LA-32 PWM & sweeping cosmic echo.",
        { "GLASS", "TVF CUT", "CHORUS", "ECHO" }, {
            {"poly_mode", 2.0f}, {"glide_time", 0.055f}, {"osca_wt", 2.0f}, {"oscb_wt", 0.0f}, {"osca_blend", 0.44f},
            {"osca_wt_pos", 0.72f}, {"oscb_wt_pos", 0.34f}, {"oscb_warp_amt", 0.42f},
            {"flt_cutoff", 3850.0f}, {"flt_res", 0.24f}, {"flt_fat", 0.46f},
            {"env1_attack", 0.008f}, {"env1_decay", 0.78f}, {"env1_sustain", 0.84f}, {"env1_release", 0.55f},
            {"env2_attack", 0.015f}, {"env2_decay", 0.62f}, {"env2_sustain", 0.46f}, {"mod1_amt", 0.38f},
            {"mod2_amt", 0.04f}, {"fx_chorus_on", 1.0f}, {"fx_chorus_mix", 0.34f}, {"fx_delay_on", 1.0f}, {"fx_delay_mix", 0.26f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.34f}
        });

    // =========================================================================
    // 18. MERIDIAN M1 (1988 Korg M1 — Dual MB87404 VDF + 32kHz PCM54HP DAC!)
    //     5 Bass + 5 Keys + 5 Lead
    // =========================================================================
    // --- BASS (5) ---
    pushPreset(list, Model_MeridianM1, "Bass", "M1 Organ 2 House Bass",
        "THE legendary 1990s club anthem Korg M1 Organ 2 bass ('Show Me Love'): woody 32kHz PCM percussive organ sub.",
        { "CLICK", "VDF CUT", "DAC PUNCH", "ROOM" }, {
            {"poly_mode", 0.0f}, {"osca_wt", 1.0f}, {"oscb_wt", 1.0f}, {"osca_blend", 0.22f}, {"osca_wt_pos", 0.72f},
            {"osca_oct", -1.0f}, {"oscb_semi", 0.0f}, {"osca_warp_amt", 0.12f}, {"osca_detune", 0.10f},
            {"flt_cutoff", 1650.0f}, {"flt2_cutoff", 2400.0f}, {"flt_res", 0.08f}, {"flt_drive", 0.34f},
            {"env1_attack", 0.002f}, {"env1_decay", 0.34f}, {"env1_sustain", 0.24f}, {"env1_release", 0.14f},
            {"env2_attack", 0.002f}, {"env2_decay", 0.18f}, {"env2_sustain", 0.12f}, {"mod1_amt", 0.44f},
            {"fx_chorus_on", 0.0f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.42f}, {"fx_reverb_mix", 0.10f}
        });
    pushPreset(list, Model_MeridianM1, "Bass", "M1 Slap Bass 1988",
        "Sitcom & late-80s pop Korg M1 Slap Bass with biting 16-bit/32kHz PCM54HP DAC snap and tight VDF punch.",
        { "SLAP ATK", "VDF CUT", "DAC GRIT", "CHORUS" }, {
            {"poly_mode", 1.0f}, {"osca_wt", 7.0f}, {"oscb_wt", 4.0f}, {"osca_blend", 0.28f}, {"osca_wt_pos", 0.80f},
            {"osca_oct", -1.0f}, {"oscb_semi", 0.0f}, {"osca_warp_amt", 0.18f}, {"osca_detune", 0.12f},
            {"flt_cutoff", 1950.0f}, {"flt2_cutoff", 3200.0f}, {"flt_res", 0.12f}, {"flt_drive", 0.32f},
            {"env1_attack", 0.002f}, {"env1_decay", 0.38f}, {"env1_sustain", 0.32f}, {"env1_release", 0.14f},
            {"env2_attack", 0.002f}, {"env2_decay", 0.20f}, {"env2_sustain", 0.14f}, {"mod1_amt", 0.48f},
            {"fx_chorus_on", 0.0f}, {"fx_reverb_on", 0.0f}
        });
    pushPreset(list, Model_MeridianM1, "Bass", "M1 Synth Bass 04",
        "Punchy Eurodance Korg M1 double-oscillator synth bass with octave detune and crisp NJM5532S analog warmth.",
        { "DOUBLE", "VDF CUT", "DETUNE", "PUNCH" }, {
            {"poly_mode", 1.0f}, {"osca_wt", 7.0f}, {"oscb_wt", 5.0f}, {"osca_blend", 0.42f}, {"osca_wt_pos", 0.62f},
            {"osca_oct", -1.0f}, {"oscb_semi", 0.0f}, {"osca_detune", 0.24f},
            {"flt_cutoff", 1150.0f}, {"flt2_cutoff", 1800.0f}, {"flt_res", 0.14f}, {"flt_drive", 0.30f},
            {"env1_attack", 0.003f}, {"env1_decay", 0.42f}, {"env1_sustain", 0.56f}, {"env1_release", 0.16f},
            {"env2_attack", 0.002f}, {"env2_decay", 0.24f}, {"env2_sustain", 0.14f}, {"mod1_amt", 0.52f},
            {"fx_chorus_on", 1.0f}, {"fx_chorus_mix", 0.16f}, {"fx_reverb_on", 0.0f}
        });
    pushPreset(list, Model_MeridianM1, "Bass", "M1 Acoustic Jazz Upright",
        "Warm woody Korg M1 upright bass with finger pluck transient, mellow 12dB MB87404 VDF & subtle studio room.",
        { "PLUCK", "VDF CUT", "WARMTH", "ROOM" }, {
            {"poly_mode", 1.0f}, {"osca_wt", 7.0f}, {"oscb_wt", 6.0f}, {"osca_blend", 0.18f}, {"osca_wt_pos", 0.52f},
            {"osca_oct", -1.0f}, {"oscb_semi", 0.0f}, {"osca_detune", 0.06f},
            {"flt_cutoff", 920.0f}, {"flt2_cutoff", 1400.0f}, {"flt_res", 0.06f}, {"flt_drive", 0.22f},
            {"env1_attack", 0.005f}, {"env1_decay", 0.62f}, {"env1_sustain", 0.36f}, {"env1_release", 0.24f},
            {"env2_attack", 0.003f}, {"env2_decay", 0.28f}, {"env2_sustain", 0.18f}, {"mod1_amt", 0.32f},
            {"fx_chorus_on", 0.0f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.45f}, {"fx_reverb_mix", 0.14f}
        });
    pushPreset(list, Model_MeridianM1, "Bass", "M1 Deep Rave Sub Organ",
        "Dark 1992 UK hardcore/jungle M1 sub organ blending Organ 2 fundamental with low-passed Lore bottom weight.",
        { "SUB MIX", "VDF CUT", "DAC", "SPACE" }, {
            {"poly_mode", 1.0f}, {"osca_wt", 1.0f}, {"oscb_wt", 7.0f}, {"osca_blend", 0.45f}, {"osca_wt_pos", 0.54f},
            {"osca_oct", -1.0f}, {"oscb_semi", 0.0f}, {"osca_detune", 0.18f},
            {"flt_cutoff", 820.0f}, {"flt2_cutoff", 1200.0f}, {"flt_res", 0.10f}, {"flt_drive", 0.36f},
            {"env1_attack", 0.003f}, {"env1_decay", 0.48f}, {"env1_sustain", 0.48f}, {"env1_release", 0.18f},
            {"env2_attack", 0.002f}, {"env2_decay", 0.22f}, {"env2_sustain", 0.12f}, {"mod1_amt", 0.42f},
            {"fx_chorus_on", 0.0f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.50f}, {"fx_reverb_mix", 0.12f}
        });
    // --- KEYS (5) ---
    pushPreset(list, Model_MeridianM1, "Keys", "M1 Piano 16' House",
        "THE immortal 1990s house piano (Korg M1 Program 01 Piano 16'): bright, cutting 32kHz PCM attack that slices every mix.",
        { "HAMMER", "VDF CUT", "DAC PUNCH", "HALL" }, {
            {"poly_mode", 0.0f}, {"osca_wt", 0.0f}, {"oscb_wt", 0.0f}, {"osca_blend", 0.32f}, {"osca_wt_pos", 0.78f},
            {"oscb_semi", 0.0f}, {"oscb_warp_amt", 0.0f}, {"osca_detune", 0.18f},
            {"flt_cutoff", 5400.0f}, {"flt2_cutoff", 6800.0f}, {"flt_res", 0.06f}, {"flt_drive", 0.30f},
            {"env1_attack", 0.002f}, {"env1_decay", 1.35f}, {"env1_sustain", 0.26f}, {"env1_release", 0.45f},
            {"env2_attack", 0.002f}, {"env2_decay", 0.72f}, {"env2_sustain", 0.22f}, {"mod1_amt", 0.36f},
            {"fx_chorus_on", 1.0f}, {"fx_chorus_mix", 0.18f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.68f}, {"fx_reverb_mix", 0.24f}
        });
    pushPreset(list, Model_MeridianM1, "Keys", "M1 Program 00 Universe",
        "THE signature Korg M1 factory preset #00 Universe: staggered Choir + +12st Lore Bell shimmer in cavernous 1988 hall.",
        { "LORE MIX", "VDF CUT", "CHORUS", "HALL" }, {
            {"poly_mode", 0.0f}, {"osca_wt", 2.0f}, {"oscb_wt", 3.0f}, {"osca_blend", 0.46f}, {"osca_wt_pos", 0.64f},
            {"oscb_semi", 12.0f}, {"oscb_warp_amt", 0.28f}, {"osca_detune", 0.34f},
            {"flt_cutoff", 3800.0f}, {"flt2_cutoff", 7400.0f}, {"flt_res", 0.06f}, {"flt_drive", 0.24f},
            {"env1_attack", 0.12f}, {"env1_decay", 1.90f}, {"env1_sustain", 0.84f}, {"env1_release", 1.65f},
            {"env2_attack", 0.20f}, {"env2_decay", 1.50f}, {"env2_sustain", 0.45f}, {"mod1_amt", 0.36f},
            {"fx_chorus_on", 1.0f}, {"fx_chorus_mix", 0.34f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.40f}
        });
    pushPreset(list, Model_MeridianM1, "Keys", "M1 Organ 2 Club Chords",
        "Classic 90s piano-house & UK garage Korg M1 Organ 2 played polyphonically in mid-register stabs with crisp chorus.",
        { "CLICK", "VDF CUT", "CHORUS", "HALL" }, {
            {"poly_mode", 0.0f}, {"osca_wt", 1.0f}, {"oscb_wt", 1.0f}, {"osca_blend", 0.34f}, {"osca_wt_pos", 0.74f},
            {"oscb_semi", 0.0f}, {"oscb_warp_amt", 0.0f}, {"osca_detune", 0.20f},
            {"flt_cutoff", 3800.0f}, {"flt2_cutoff", 4800.0f}, {"flt_res", 0.06f}, {"flt_drive", 0.28f},
            {"env1_attack", 0.002f}, {"env1_decay", 0.65f}, {"env1_sustain", 0.68f}, {"env1_release", 0.24f},
            {"env2_attack", 0.002f}, {"env2_decay", 0.38f}, {"env2_sustain", 0.36f}, {"mod1_amt", 0.28f},
            {"fx_chorus_on", 1.0f}, {"fx_chorus_mix", 0.28f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.24f}
        });
    pushPreset(list, Model_MeridianM1, "Keys", "M1 Choir & Lore Cathedral",
        "Lush 1988 workstation angelic choir pad with Double-Mode stereo detune and glowing MB87404 digital sheen.",
        { "CHOIR", "VDF CUT", "CHORUS", "HALL" }, {
            {"poly_mode", 0.0f}, {"osca_wt", 2.0f}, {"oscb_wt", 2.0f}, {"osca_blend", 0.50f}, {"osca_wt_pos", 0.56f},
            {"oscb_semi", 0.0f}, {"oscb_warp_amt", 0.14f}, {"osca_detune", 0.38f},
            {"flt_cutoff", 3200.0f}, {"flt2_cutoff", 4400.0f}, {"flt_res", 0.06f}, {"flt_drive", 0.22f},
            {"env1_attack", 0.14f}, {"env1_decay", 1.80f}, {"env1_sustain", 0.88f}, {"env1_release", 1.50f},
            {"env2_attack", 0.18f}, {"env2_decay", 1.40f}, {"env2_sustain", 0.52f}, {"mod1_amt", 0.30f},
            {"fx_chorus_on", 1.0f}, {"fx_chorus_mix", 0.38f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.44f}
        });
    pushPreset(list, Model_MeridianM1, "Keys", "M1 80s Symphonic Strings",
        "Warm lush Korg M1 workstation string ensemble layering bowed strings with subtle Lore air shimmer.",
        { "STRINGS", "VDF CUT", "CHORUS", "HALL" }, {
            {"poly_mode", 0.0f}, {"osca_wt", 4.0f}, {"oscb_wt", 3.0f}, {"osca_blend", 0.32f}, {"osca_wt_pos", 0.52f},
            {"oscb_semi", 12.0f}, {"oscb_warp_amt", 0.12f}, {"osca_detune", 0.34f},
            {"flt_cutoff", 3400.0f}, {"flt2_cutoff", 5600.0f}, {"flt_res", 0.05f}, {"flt_drive", 0.22f},
            {"env1_attack", 0.12f}, {"env1_decay", 1.65f}, {"env1_sustain", 0.86f}, {"env1_release", 1.35f},
            {"env2_attack", 0.18f}, {"env2_decay", 1.25f}, {"env2_sustain", 0.50f}, {"mod1_amt", 0.28f},
            {"fx_chorus_on", 1.0f}, {"fx_chorus_mix", 0.36f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.38f}
        });
    // --- LEAD (5) ---
    pushPreset(list, Model_MeridianM1, "Lead", "M1 Pan Flute Mystique",
        "Iconic 1990s Enigma/new-age Korg M1 Pan Flute lead with breathy 32kHz chiff attack and haunting echo.",
        { "CHIFF", "VDF CUT", "DELAY", "HALL" }, {
            {"poly_mode", 2.0f}, {"glide_time", 0.045f}, {"osca_wt", 6.0f}, {"oscb_wt", 3.0f}, {"osca_blend", 0.26f},
            {"osca_wt_pos", 0.76f}, {"oscb_semi", 0.0f}, {"oscb_warp_amt", 0.0f}, {"osca_detune", 0.16f},
            {"flt_cutoff", 4200.0f}, {"flt2_cutoff", 6200.0f}, {"flt_res", 0.08f}, {"flt_drive", 0.24f},
            {"env1_attack", 0.015f}, {"env1_decay", 0.65f}, {"env1_sustain", 0.84f}, {"env1_release", 0.45f},
            {"env2_attack", 0.020f}, {"env2_decay", 0.45f}, {"env2_sustain", 0.52f}, {"mod1_amt", 0.28f},
            {"fx_chorus_on", 1.0f}, {"fx_chorus_mix", 0.22f}, {"fx_delay_on", 1.0f}, {"fx_delay_mix", 0.26f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.34f}
        });
    pushPreset(list, Model_MeridianM1, "Lead", "M1 Lore Shimmer Lead",
        "Sparkling Korg M1 Program 07 Lore played as a soaring crystalline synthwave lead with +12st sparkle.",
        { "LORE", "VDF CUT", "DELAY", "HALL" }, {
            {"poly_mode", 2.0f}, {"glide_time", 0.04f}, {"osca_wt", 3.0f}, {"oscb_wt", 2.0f}, {"osca_blend", 0.38f},
            {"osca_wt_pos", 0.74f}, {"oscb_semi", 12.0f}, {"oscb_warp_amt", 0.08f}, {"osca_detune", 0.26f},
            {"flt_cutoff", 5200.0f}, {"flt2_cutoff", 7800.0f}, {"flt_res", 0.08f}, {"flt_drive", 0.26f},
            {"env1_attack", 0.008f}, {"env1_decay", 0.75f}, {"env1_sustain", 0.82f}, {"env1_release", 0.58f},
            {"env2_attack", 0.012f}, {"env2_decay", 0.55f}, {"env2_sustain", 0.48f}, {"mod1_amt", 0.34f},
            {"fx_chorus_on", 1.0f}, {"fx_chorus_mix", 0.30f}, {"fx_delay_on", 1.0f}, {"fx_delay_mix", 0.24f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.34f}
        });
    pushPreset(list, Model_MeridianM1, "Lead", "M1 Brass Power Lead",
        "Bold 1988 arena-rock & pop Korg M1 Brass 1 solo with punchy pitch-snap attack and bright stereo double.",
        { "SNAP", "VDF CUT", "DOUBLE", "HALL" }, {
            {"poly_mode", 0.0f}, {"osca_wt", 5.0f}, {"oscb_wt", 5.0f}, {"osca_blend", 0.44f}, {"osca_wt_pos", 0.72f},
            {"oscb_semi", 0.0f}, {"osca_warp_amt", 0.18f}, {"osca_detune", 0.28f},
            {"flt_cutoff", 3600.0f}, {"flt2_cutoff", 4800.0f}, {"flt_res", 0.10f}, {"flt_drive", 0.30f},
            {"env1_attack", 0.010f}, {"env1_decay", 0.60f}, {"env1_sustain", 0.86f}, {"env1_release", 0.34f},
            {"env2_attack", 0.018f}, {"env2_decay", 0.48f}, {"env2_sustain", 0.52f}, {"mod1_amt", 0.42f},
            {"fx_chorus_on", 1.0f}, {"fx_chorus_mix", 0.26f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.26f}
        });
    pushPreset(list, Model_MeridianM1, "Lead", "M1 Eurodance Synth Lead",
        "Classic 1990s Snap!/2 Unlimited Korg M1 rave anthem hook blending Piano 16' transient with Brass power.",
        { "ATTACK", "VDF CUT", "DAC", "DELAY" }, {
            {"poly_mode", 0.0f}, {"osca_wt", 5.0f}, {"oscb_wt", 0.0f}, {"osca_blend", 0.40f}, {"osca_wt_pos", 0.76f},
            {"oscb_semi", 0.0f}, {"osca_detune", 0.26f},
            {"flt_cutoff", 4600.0f}, {"flt2_cutoff", 6400.0f}, {"flt_res", 0.10f}, {"flt_drive", 0.34f},
            {"env1_attack", 0.003f}, {"env1_decay", 0.48f}, {"env1_sustain", 0.74f}, {"env1_release", 0.28f},
            {"env2_attack", 0.004f}, {"env2_decay", 0.34f}, {"env2_sustain", 0.42f}, {"mod1_amt", 0.40f},
            {"fx_chorus_on", 1.0f}, {"fx_chorus_mix", 0.28f}, {"fx_delay_on", 1.0f}, {"fx_delay_mix", 0.22f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.24f}
        });
    pushPreset(list, Model_MeridianM1, "Lead", "M1 Fifths Workstation Solo",
        "Soaring progressive-rock Korg M1 double-oscillator fifths lead with smooth glide and cathedral reverb.",
        { "5TH MIX", "VDF CUT", "DELAY", "HALL" }, {
            {"poly_mode", 2.0f}, {"glide_time", 0.042f}, {"osca_wt", 5.0f}, {"oscb_wt", 3.0f}, {"osca_blend", 0.42f},
            {"osca_wt_pos", 0.68f}, {"oscb_semi", 7.0f}, {"osca_detune", 0.24f},
            {"flt_cutoff", 4100.0f}, {"flt2_cutoff", 6200.0f}, {"flt_res", 0.10f}, {"flt_drive", 0.28f},
            {"env1_attack", 0.008f}, {"env1_decay", 0.68f}, {"env1_sustain", 0.84f}, {"env1_release", 0.44f},
            {"env2_attack", 0.014f}, {"env2_decay", 0.52f}, {"env2_sustain", 0.48f}, {"mod1_amt", 0.36f},
            {"fx_chorus_on", 1.0f}, {"fx_chorus_mix", 0.26f}, {"fx_delay_on", 1.0f}, {"fx_delay_mix", 0.22f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.30f}
        });

    // =========================================================================
    // 19. VIRTUOSO VL1 (1994 Yamaha VL1 Virtual Acoustic Physical Modeling)
    //     5 Bass + 5 Keys + 5 Lead
    // =========================================================================
    // --- BASS (5) ---
    pushPreset(list, Model_VirtuosoVL1, "Bass", "VL1 Baritone Sax Bass",
        "Deep growling 1994 Yamaha VL1 physical-modeled baritone sax bass with throaty single-reed flutter & body resonance.",
        { "BREATH", "EMBOUCH", "GROWL", "BODY" }, {
            {"poly_mode", 2.0f}, {"glide_time", 0.035f}, {"osca_wt", 0.0f}, {"osca_oct", -1.0f},
            {"osca_wt_pos", 0.76f}, {"osca_warp_amt", 0.44f}, {"osca_blend", 0.38f}, {"osca_detune", 0.72f},
            {"oscb_wt_pos", 0.26f}, {"oscb_warp_amt", 0.24f}, {"flt_cutoff", 1650.0f}, {"flt_res", 0.34f}, {"flt_drive", 0.28f},
            {"env1_attack", 0.025f}, {"env1_decay", 0.55f}, {"env1_sustain", 0.86f}, {"env1_release", 0.22f},
            {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.58f}, {"fx_reverb_mix", 0.18f}
        });
    pushPreset(list, Model_VirtuosoVL1, "Bass", "VL1 Bass Clarinet Wood",
        "Hollow cylindrical odd-harmonic Yamaha VL1 bass clarinet with dark woody bore damping & intimate hall.",
        { "BREATH", "REED", "BORE", "ROOM" }, {
            {"poly_mode", 2.0f}, {"glide_time", 0.03f}, {"osca_wt", 1.0f}, {"osca_oct", -1.0f},
            {"osca_wt_pos", 0.70f}, {"osca_warp_amt", 0.48f}, {"osca_blend", 0.32f}, {"osca_detune", 0.68f},
            {"oscb_wt_pos", 0.08f}, {"oscb_warp_amt", 0.22f}, {"flt_cutoff", 1450.0f}, {"flt_res", 0.28f}, {"flt_drive", 0.16f},
            {"flt2_mode", 2.0f}, {"env1_attack", 0.028f}, {"env1_decay", 0.55f}, {"env1_sustain", 0.86f}, {"env1_release", 0.24f},
            {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.62f}, {"fx_reverb_mix", 0.22f}
        });
    pushPreset(list, Model_VirtuosoVL1, "Bass", "VL1 Brass Tuba Sub",
        "Rich lip-reed physical-modeled Yamaha VL1 tuba & bass trombone with warm brass flare and sub-octave body.",
        { "BREATH", "LIP", "FLARE", "HALL" }, {
            {"poly_mode", 1.0f}, {"glide_time", 0.028f}, {"osca_wt", 5.0f}, {"osca_oct", -1.0f},
            {"osca_wt_pos", 0.78f}, {"osca_warp_amt", 0.42f}, {"osca_blend", 0.40f}, {"osca_detune", 0.78f},
            {"oscb_wt_pos", 0.12f}, {"oscb_warp_amt", 0.18f}, {"flt_cutoff", 1350.0f}, {"flt_res", 0.32f}, {"flt_drive", 0.24f},
            {"env1_attack", 0.032f}, {"env1_decay", 0.58f}, {"env1_sustain", 0.88f}, {"env1_release", 0.26f},
            {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.68f}, {"fx_reverb_mix", 0.22f}
        });
    pushPreset(list, Model_VirtuosoVL1, "Bass", "VL1 Bowed Contrabass",
        "Expressive bowed upright double-bass waveguide with rosin friction air, deep wood resonator & orchestral warmth.",
        { "BOW VEL", "PRESSURE", "ROSIN", "WOOD" }, {
            {"poly_mode", 2.0f}, {"glide_time", 0.045f}, {"osca_wt", 4.0f}, {"osca_oct", -1.0f},
            {"osca_wt_pos", 0.72f}, {"osca_warp_amt", 0.50f}, {"osca_blend", 0.34f}, {"osca_detune", 0.76f},
            {"oscb_wt_pos", 0.06f}, {"oscb_warp_amt", 0.32f}, {"flt_cutoff", 1550.0f}, {"flt_res", 0.30f}, {"flt_drive", 0.18f},
            {"flt2_mode", 2.0f}, {"env1_attack", 0.045f}, {"env1_decay", 0.65f}, {"env1_sustain", 0.88f}, {"env1_release", 0.30f},
            {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.70f}, {"fx_reverb_mix", 0.24f}
        });
    pushPreset(list, Model_VirtuosoVL1, "Bass", "VL1 Contrabassoon Drone",
        "Dark double-reed Yamaha VL1 bassoon bass with biting reed harmonics and cinematic woodwind chamber ambiance.",
        { "BREATH", "REED", "BORE", "HALL" }, {
            {"poly_mode", 1.0f}, {"glide_time", 0.03f}, {"osca_wt", 6.0f}, {"osca_oct", -1.0f},
            {"osca_wt_pos", 0.74f}, {"osca_warp_amt", 0.56f}, {"osca_blend", 0.42f}, {"osca_detune", 0.70f},
            {"oscb_wt_pos", 0.16f}, {"oscb_warp_amt", 0.22f}, {"flt_cutoff", 1750.0f}, {"flt_res", 0.36f}, {"flt_drive", 0.22f},
            {"env1_attack", 0.030f}, {"env1_decay", 0.55f}, {"env1_sustain", 0.86f}, {"env1_release", 0.24f},
            {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.66f}, {"fx_reverb_mix", 0.22f}
        });
    // --- KEYS (5) ---
    pushPreset(list, Model_VirtuosoVL1, "Keys", "VL1 Poly String Quartet",
        "Warm physical-modeled Yamaha VL1 bowed chamber strings with realistic rosin transient & wooden body resonator.",
        { "BOW", "PRESSURE", "WOOD", "HALL" }, {
            {"poly_mode", 0.0f}, {"osca_wt", 4.0f}, {"osca_wt_pos", 0.68f}, {"osca_warp_amt", 0.48f},
            {"osca_blend", 0.50f}, {"osca_detune", 0.52f}, {"oscb_wt_pos", 0.04f}, {"oscb_warp_amt", 0.26f},
            {"flt_cutoff", 2850.0f}, {"flt_res", 0.26f}, {"flt_drive", 0.14f}, {"flt2_mode", 2.0f},
            {"env1_attack", 0.095f}, {"env1_decay", 0.85f}, {"env1_sustain", 0.88f}, {"env1_release", 0.65f},
            {"fx_chorus_on", 1.0f}, {"fx_chorus_mix", 0.22f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.82f}, {"fx_reverb_mix", 0.34f}
        });
    pushPreset(list, Model_VirtuosoVL1, "Keys", "VL1 Celtic Flute Choir",
        "Airy polyphonic Yamaha VL1 wooden flutes with silky jet-edge breath turbulence and shimmering cathedral hall.",
        { "BREATH", "JET EDGE", "AIR", "HALL" }, {
            {"poly_mode", 0.0f}, {"osca_wt", 3.0f}, {"osca_wt_pos", 0.66f}, {"osca_warp_amt", 0.46f},
            {"osca_blend", 0.56f}, {"osca_detune", 0.48f}, {"oscb_wt_pos", 0.04f}, {"oscb_warp_amt", 0.36f},
            {"flt_cutoff", 3400.0f}, {"flt_res", 0.22f}, {"flt_drive", 0.12f},
            {"env1_attack", 0.065f}, {"env1_decay", 0.80f}, {"env1_sustain", 0.86f}, {"env1_release", 0.68f},
            {"fx_chorus_on", 1.0f}, {"fx_chorus_mix", 0.24f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.84f}, {"fx_reverb_mix", 0.38f}
        });
    pushPreset(list, Model_VirtuosoVL1, "Keys", "VL1 Plucked Glass Koto",
        "Expressive physical-modeled VL1 plucked string-resonator keys with impulse expander shimmer and stereo echo.",
        { "PLUCK", "DAMP", "IMPULSE", "DELAY" }, {
            {"poly_mode", 0.0f}, {"osca_wt", 7.0f}, {"osca_wt_pos", 0.72f}, {"osca_warp_amt", 0.58f},
            {"osca_blend", 0.64f}, {"osca_detune", 0.46f}, {"oscb_wt_pos", 0.06f}, {"oscb_warp_amt", 0.22f},
            {"flt_cutoff", 4200.0f}, {"flt_res", 0.24f}, {"flt_drive", 0.18f}, {"flt2_mode", 1.0f},
            {"env1_attack", 0.004f}, {"env1_decay", 0.95f}, {"env1_sustain", 0.18f}, {"env1_release", 0.75f},
            {"fx_delay_on", 1.0f}, {"fx_delay_mix", 0.24f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.76f}, {"fx_reverb_mix", 0.32f}
        });
    pushPreset(list, Model_VirtuosoVL1, "Keys", "VL1 Jazz Brass Ensemble",
        "Warm muted Yamaha VL1 brass chord section with authentic lip-reed swell and subtle Harmonic Enhancer sheen.",
        { "BREATH", "LIP", "ENHANCE", "HALL" }, {
            {"poly_mode", 0.0f}, {"osca_wt", 2.0f}, {"osca_wt_pos", 0.70f}, {"osca_warp_amt", 0.52f},
            {"osca_blend", 0.54f}, {"osca_detune", 0.50f}, {"sub_direct", 1.0f}, {"oscb_warp_amt", 0.20f},
            {"flt_cutoff", 2650.0f}, {"flt_res", 0.28f}, {"flt_drive", 0.20f},
            {"env1_attack", 0.045f}, {"env1_decay", 0.72f}, {"env1_sustain", 0.84f}, {"env1_release", 0.42f},
            {"fx_chorus_on", 1.0f}, {"fx_chorus_mix", 0.20f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.74f}, {"fx_reverb_mix", 0.28f}
        });
    pushPreset(list, Model_VirtuosoVL1, "Keys", "VL1 Wooden Reed Organ",
        "Intimate chamber harmonium & wooden reed keys modeled via VL1 clarinet bore + subtle 3-point tap timbre.",
        { "BELLOWS", "REED", "TAP POS", "ROOM" }, {
            {"poly_mode", 0.0f}, {"osca_wt", 1.0f}, {"osca_wt_pos", 0.64f}, {"osca_warp_amt", 0.50f},
            {"osca_blend", 0.46f}, {"flt_fat", 0.35f}, {"oscb_warp_amt", 0.22f},
            {"flt_cutoff", 2450.0f}, {"flt_res", 0.24f}, {"flt_drive", 0.14f}, {"flt2_mode", 2.0f},
            {"env1_attack", 0.032f}, {"env1_decay", 0.65f}, {"env1_sustain", 0.88f}, {"env1_release", 0.38f},
            {"fx_chorus_on", 1.0f}, {"fx_chorus_mix", 0.18f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.68f}, {"fx_reverb_mix", 0.26f}
        });
    // --- LEAD (5) ---
    pushPreset(list, Model_VirtuosoVL1, "Lead", "VL1 Breathy Tenor Sax",
        "THE flagship 1994 Yamaha VL1 preset: hyper-expressive conical single-reed tenor sax with throat growl & air.",
        { "BREATH", "EMBOUCH", "GROWL", "HALL" }, {
            {"poly_mode", 2.0f}, {"glide_time", 0.045f}, {"osca_wt", 0.0f}, {"osca_wt_pos", 0.70f},
            {"osca_warp_amt", 0.52f}, {"osca_blend", 0.48f}, {"oscb_wt_pos", 0.16f}, {"oscb_warp_amt", 0.28f},
            {"flt_cutoff", 2650.0f}, {"flt_res", 0.32f}, {"flt_drive", 0.24f},
            {"env1_attack", 0.038f}, {"env1_decay", 0.55f}, {"env1_sustain", 0.88f}, {"env1_release", 0.26f},
            {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.76f}, {"fx_reverb_mix", 0.30f}
        });
    pushPreset(list, Model_VirtuosoVL1, "Lead", "VL1 Miles Muted Trumpet",
        "Smoky jazz-club Harmon-muted Yamaha VL1 solo trumpet with biting lip-reed edge and intimate room decay.",
        { "BREATH", "LIP", "SCREAM", "ROOM" }, {
            {"poly_mode", 2.0f}, {"glide_time", 0.038f}, {"osca_wt", 2.0f}, {"osca_wt_pos", 0.74f},
            {"osca_warp_amt", 0.62f}, {"osca_blend", 0.62f}, {"oscb_wt_pos", 0.12f}, {"oscb_warp_amt", 0.18f},
            {"flt_cutoff", 3100.0f}, {"flt_res", 0.40f}, {"flt_drive", 0.26f}, {"sub_direct", 1.0f},
            {"env1_attack", 0.024f}, {"env1_decay", 0.48f}, {"env1_sustain", 0.86f}, {"env1_release", 0.24f},
            {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.68f}, {"fx_reverb_mix", 0.26f}
        });
    pushPreset(list, Model_VirtuosoVL1, "Lead", "VL1 Zen Shakuhachi",
        "Iconic bamboo shakuhachi flute solo with overblown jet chiff, breathy air noise & sweeping temple echo.",
        { "BREATH", "JET", "AIR", "DELAY" }, {
            {"poly_mode", 2.0f}, {"glide_time", 0.055f}, {"osca_wt", 3.0f}, {"osca_wt_pos", 0.72f},
            {"osca_warp_amt", 0.56f}, {"osca_blend", 0.58f}, {"oscb_wt_pos", 0.08f}, {"oscb_warp_amt", 0.44f},
            {"flt_cutoff", 3500.0f}, {"flt_res", 0.28f}, {"flt_drive", 0.22f},
            {"env1_attack", 0.042f}, {"env1_decay", 0.60f}, {"env1_sustain", 0.84f}, {"env1_release", 0.36f},
            {"fx_delay_on", 1.0f}, {"fx_delay_mix", 0.24f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.82f}, {"fx_reverb_mix", 0.34f}
        });
    pushPreset(list, Model_VirtuosoVL1, "Lead", "VL1 Expressive Solo Violin",
        "Virtuosic bowed violin waveguide with warm spruce wood resonator, expressive vibrato & concert hall.",
        { "BOW", "PRESSURE", "ROSIN", "HALL" }, {
            {"poly_mode", 2.0f}, {"glide_time", 0.042f}, {"osca_wt", 4.0f}, {"osca_wt_pos", 0.72f},
            {"osca_warp_amt", 0.54f}, {"osca_blend", 0.58f}, {"oscb_wt_pos", 0.06f}, {"oscb_warp_amt", 0.30f},
            {"flt_cutoff", 3600.0f}, {"flt_res", 0.32f}, {"flt_drive", 0.20f}, {"flt2_mode", 2.0f},
            {"env1_attack", 0.048f}, {"env1_decay", 0.62f}, {"env1_sustain", 0.88f}, {"env1_release", 0.34f},
            {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.80f}, {"fx_reverb_mix", 0.32f}
        });
    pushPreset(list, Model_VirtuosoVL1, "Lead", "VL1 Exotic Duduk / Oboe",
        "Haunting cinematic double-reed acoustic lead inspired by film scores, rich with woody nasal formants.",
        { "BREATH", "REED", "FORMANT", "HALL" }, {
            {"poly_mode", 2.0f}, {"glide_time", 0.052f}, {"osca_wt", 6.0f}, {"osca_wt_pos", 0.68f},
            {"osca_warp_amt", 0.52f}, {"osca_blend", 0.44f}, {"oscb_wt_pos", 0.10f}, {"oscb_warp_amt", 0.26f},
            {"flt_cutoff", 2250.0f}, {"flt_res", 0.38f}, {"flt_drive", 0.20f}, {"flt2_mode", 2.0f},
            {"env1_attack", 0.055f}, {"env1_decay", 0.65f}, {"env1_sustain", 0.86f}, {"env1_release", 0.38f},
            {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.84f}, {"fx_reverb_mix", 0.36f}
        });

    // =========================================================================
    // 20. COLOSSUS 55 (1973 Moog System 55 — 3x 921B + CP3A + 904A/B/C + 914 FFB)
    //     5 Bass + 5 Keys + 5 Lead
    // =========================================================================
    // --- BASS (5) ---
    pushPreset(list, Model_Colossus55, "Bass", "921B Triple Sub Wall",
        "Seismic 1973 Moog System 55 bass stacking three 921B VCOs through asymmetrical CP3A drive, 904A Ladder & 914 Deep Sub.",
        { "904A CUT", "CP3A DRV", "914 FFB", "SUB 921B" }, {
            {"poly_mode", 1.0f}, {"glide_time", 0.03f}, {"osca_wt", 1.0f}, {"osca_oct", -1.0f}, {"osca_detune", 0.22f},
            {"osca_blend", 0.36f}, {"oscb_wt", 7.0f}, {"oscb_wt_pos", 0.42f}, {"sub_on", 1.0f}, {"sub_level", 0.72f},
            {"flt_mode", 0.0f}, {"flt_cutoff", 620.0f}, {"flt_res", 0.26f}, {"flt_drive", 0.48f}, {"flt_fat", 0.52f},
            {"env1_attack", 0.003f}, {"env1_decay", 0.48f}, {"env1_sustain", 0.76f}, {"env1_release", 0.22f},
            {"env2_attack", 0.004f}, {"env2_decay", 0.30f}, {"env2_sustain", 0.14f}, {"mod1_amt", 0.58f},
            {"fx_reverb_on", 0.0f}
        });
    pushPreset(list, Model_Colossus55, "Bass", "Tangerine 960 Sequence Bass",
        "Classic Berlin-School Tangerine Dream / Klaus Schulze System 55 bass sculpted by 914 Berlin Pulse & tape delay.",
        { "904A CUT", "914 PULSE", "RES", "DELAY" }, {
            {"poly_mode", 1.0f}, {"glide_time", 0.015f}, {"osca_wt", 0.0f}, {"osca_oct", -1.0f}, {"osca_detune", 0.26f},
            {"osca_blend", 0.44f}, {"oscb_wt", 2.0f}, {"oscb_wt_pos", 0.54f}, {"sub_on", 1.0f}, {"sub_level", 0.58f},
            {"flt_mode", 0.0f}, {"flt_cutoff", 780.0f}, {"flt_res", 0.42f}, {"flt_drive", 0.44f},
            {"env1_attack", 0.003f}, {"env1_decay", 0.32f}, {"env1_sustain", 0.42f}, {"env1_release", 0.16f},
            {"env2_attack", 0.003f}, {"env2_decay", 0.22f}, {"env2_sustain", 0.10f}, {"mod1_amt", 0.62f},
            {"fx_delay_on", 1.0f}, {"fx_delay_mix", 0.24f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.14f}
        });
    pushPreset(list, Model_Colossus55, "Bass", "CP3A Overdrive Acid Modular",
        "Searing overdriven System 55 modular bass pushing CP3A mixer transistors into resonant 904A ladder self-bite.",
        { "904A CUT", "RES", "CP3A DRV", "CLAMP" }, {
            {"poly_mode", 1.0f}, {"glide_time", 0.04f}, {"osca_wt", 1.0f}, {"osca_oct", -1.0f}, {"osca_warp_amt", 0.38f},
            {"osca_blend", 0.24f}, {"oscb_wt", 0.0f}, {"sub_on", 1.0f}, {"sub_level", 0.60f},
            {"flt_mode", 0.0f}, {"flt_cutoff", 540.0f}, {"flt_res", 0.56f}, {"flt_drive", 0.62f},
            {"env1_attack", 0.002f}, {"env1_decay", 0.38f}, {"env1_sustain", 0.62f}, {"env1_release", 0.16f},
            {"env2_attack", 0.002f}, {"env2_decay", 0.24f}, {"env2_sustain", 0.12f}, {"mod1_amt", 0.66f},
            {"fx_reverb_on", 0.0f}
        });
    pushPreset(list, Model_Colossus55, "Bass", "Switched-On Bass Cello",
        "Wendy Carlos-inspired Moog modular bass cello with 914 Fixed Filter Bank woody body formants & velvety 904A warmth.",
        { "904A CUT", "914 BODY", "TILT", "HALL" }, {
            {"poly_mode", 1.0f}, {"glide_time", 0.035f}, {"osca_wt", 2.0f}, {"osca_oct", -1.0f}, {"osca_detune", 0.20f},
            {"osca_blend", 0.56f}, {"oscb_wt", 1.0f}, {"oscb_wt_pos", 0.44f}, {"sub_on", 1.0f}, {"sub_level", 0.54f},
            {"flt_mode", 0.0f}, {"flt_cutoff", 1080.0f}, {"flt_res", 0.22f}, {"flt_drive", 0.32f},
            {"env1_attack", 0.014f}, {"env1_decay", 0.58f}, {"env1_sustain", 0.78f}, {"env1_release", 0.28f},
            {"env2_attack", 0.018f}, {"env2_decay", 0.42f}, {"env2_sustain", 0.30f}, {"mod1_amt", 0.42f},
            {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.68f}, {"fx_reverb_mix", 0.20f}
        });
    pushPreset(list, Model_Colossus55, "Bass", "904C Bandpass Hollow Bass",
        "Experimental Moog System 55 bass routed through 904C Filter Coupler Series Bandpass (904A+904B) & Hollow Wood 914.",
        { "904A CUT", "904B HP", "914 WOOD", "CP3A" }, {
            {"poly_mode", 1.0f}, {"glide_time", 0.025f}, {"osca_wt", 2.0f}, {"osca_oct", -1.0f}, {"osca_detune", 0.18f},
            {"osca_blend", 0.48f}, {"oscb_wt", 5.0f}, {"oscb_wt_pos", 0.48f}, {"sub_on", 1.0f}, {"sub_level", 0.62f},
            {"flt_mode", 1.0f}, {"flt_cutoff", 980.0f}, {"flt_res", 0.38f}, {"flt2_cutoff", 65.0f}, {"flt_drive", 0.46f},
            {"env1_attack", 0.004f}, {"env1_decay", 0.42f}, {"env1_sustain", 0.64f}, {"env1_release", 0.18f},
            {"env2_attack", 0.004f}, {"env2_decay", 0.28f}, {"env2_sustain", 0.18f}, {"mod1_amt", 0.56f},
            {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.14f}
        });
    // --- KEYS (5) ---
    pushPreset(list, Model_Colossus55, "Keys", "Switched-On Harpsichord",
        "Iconic 1968 Wendy Carlos Moog modular harpsichord: narrow 921B pulse, snappy 911 decay & 914 bright chamber sheen.",
        { "904A CUT", "PULSE W", "914 FFB", "HALL" }, {
            {"poly_mode", 0.0f}, {"osca_wt", 2.0f}, {"osca_wt_pos", 0.20f}, {"osca_detune", 0.16f},
            {"osca_blend", 0.46f}, {"oscb_wt", 1.0f}, {"oscb_wt_pos", 0.68f}, {"sub_on", 0.0f},
            {"flt_mode", 0.0f}, {"flt_cutoff", 3200.0f}, {"flt_res", 0.18f}, {"flt_drive", 0.28f},
            {"env1_attack", 0.002f}, {"env1_decay", 0.58f}, {"env1_sustain", 0.12f}, {"env1_release", 0.32f},
            {"env2_attack", 0.002f}, {"env2_decay", 0.36f}, {"env2_sustain", 0.08f}, {"mod1_amt", 0.44f},
            {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.72f}, {"fx_reverb_mix", 0.26f}
        });
    pushPreset(list, Model_Colossus55, "Keys", "Clockwork Vocal Formant",
        "Haunting Moog 914 Fixed Filter Bank vocal choir keys modeled on Wendy Carlos's A Clockwork Orange modular palette.",
        { "904A CUT", "914 VOX", "TILT", "HALL" }, {
            {"poly_mode", 0.0f}, {"osca_wt", 0.0f}, {"osca_detune", 0.32f}, {"osca_blend", 0.68f},
            {"oscb_wt", 3.0f}, {"oscb_wt_pos", 0.52f}, {"sub_on", 1.0f}, {"sub_level", 0.36f},
            {"flt_mode", 0.0f}, {"flt_cutoff", 2400.0f}, {"flt_res", 0.24f}, {"flt_drive", 0.30f},
            {"env1_attack", 0.10f}, {"env1_decay", 1.45f}, {"env1_sustain", 0.86f}, {"env1_release", 1.15f},
            {"env2_attack", 0.14f}, {"env2_decay", 1.10f}, {"env2_sustain", 0.48f}, {"mod1_amt", 0.34f},
            {"fx_chorus_on", 1.0f}, {"fx_chorus_mix", 0.28f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.86f}, {"fx_reverb_mix", 0.38f}
        });
    pushPreset(list, Model_Colossus55, "Keys", "Emerson Cathedral Organ",
        "Monumental ELP Moog System 55 polyphonic pipe organ combining 3x 921B harmonic intervals & 914 Emerson Brass FFB.",
        { "904A CUT", "914 FFB", "CP3A", "HALL" }, {
            {"poly_mode", 0.0f}, {"osca_wt", 1.0f}, {"osca_detune", 0.24f}, {"oscb_semi", 12.0f},
            {"osca_blend", 0.52f}, {"oscb_wt", 4.0f}, {"oscb_wt_pos", 0.58f}, {"sub_on", 1.0f}, {"sub_level", 0.48f},
            {"flt_mode", 0.0f}, {"flt_cutoff", 3100.0f}, {"flt_res", 0.20f}, {"flt_drive", 0.38f},
            {"env1_attack", 0.012f}, {"env1_decay", 0.80f}, {"env1_sustain", 0.88f}, {"env1_release", 0.52f},
            {"env2_attack", 0.015f}, {"env2_decay", 0.55f}, {"env2_sustain", 0.56f}, {"mod1_amt", 0.30f},
            {"fx_chorus_on", 1.0f}, {"fx_chorus_mix", 0.24f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.84f}, {"fx_reverb_mix", 0.34f}
        });
    pushPreset(list, Model_Colossus55, "Keys", "Cosmic 914 Shimmer Pad",
        "Lush analog modular space pad using 914 Cosmic Shimmer (125Hz sub + 1.4-5.6kHz halo), 904A warmth & stereo echo.",
        { "904A CUT", "914 HALO", "DELAY", "HALL" }, {
            {"poly_mode", 0.0f}, {"osca_wt", 0.0f}, {"osca_detune", 0.36f}, {"osca_blend", 0.62f},
            {"oscb_wt", 6.0f}, {"oscb_wt_pos", 0.58f}, {"sub_on", 1.0f}, {"sub_level", 0.38f},
            {"flt_mode", 0.0f}, {"flt_cutoff", 2200.0f}, {"flt_res", 0.26f}, {"flt_drive", 0.28f},
            {"env1_attack", 0.14f}, {"env1_decay", 1.65f}, {"env1_sustain", 0.86f}, {"env1_release", 1.45f},
            {"env2_attack", 0.22f}, {"env2_decay", 1.35f}, {"env2_sustain", 0.44f}, {"mod1_amt", 0.38f},
            {"fx_chorus_on", 1.0f}, {"fx_chorus_mix", 0.32f}, {"fx_delay_on", 1.0f}, {"fx_delay_mix", 0.24f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.40f}
        });
    pushPreset(list, Model_Colossus55, "Keys", "Hollow Modular Marimba",
        "Percussive analog mallet keys sculpted by 914 Hollow Wood comb filter and clean 921B triangle/sine blend.",
        { "904A CUT", "914 WOOD", "DECAY", "DELAY" }, {
            {"poly_mode", 0.0f}, {"osca_wt", 3.0f}, {"osca_detune", 0.14f}, {"osca_blend", 0.58f},
            {"oscb_wt", 5.0f}, {"oscb_wt_pos", 0.56f}, {"sub_on", 0.0f},
            {"flt_mode", 0.0f}, {"flt_cutoff", 2400.0f}, {"flt_res", 0.30f}, {"flt_drive", 0.24f},
            {"env1_attack", 0.003f}, {"env1_decay", 0.52f}, {"env1_sustain", 0.10f}, {"env1_release", 0.42f},
            {"env2_attack", 0.002f}, {"env2_decay", 0.26f}, {"env2_sustain", 0.06f}, {"mod1_amt", 0.48f},
            {"fx_delay_on", 1.0f}, {"fx_delay_mix", 0.24f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.28f}
        });
    // --- LEAD (5) ---
    pushPreset(list, Model_Colossus55, "Lead", "Lucky Man Modular Lead",
        "THE immortal 1970 Keith Emerson Moog modular solo: massive 3x 921B detuned saws, creamy portamento & 904A bite.",
        { "904A CUT", "GLIDE", "CP3A", "HALL" }, {
            {"poly_mode", 1.0f}, {"glide_time", 0.085f}, {"osca_wt", 0.0f}, {"osca_detune", 0.28f},
            {"osca_blend", 0.34f}, {"oscb_wt", 4.0f}, {"oscb_wt_pos", 0.56f}, {"sub_on", 1.0f}, {"sub_level", 0.54f},
            {"flt_mode", 0.0f}, {"flt_cutoff", 1850.0f}, {"flt_res", 0.34f}, {"flt_drive", 0.46f},
            {"env1_attack", 0.008f}, {"env1_decay", 0.68f}, {"env1_sustain", 0.88f}, {"env1_release", 0.38f},
            {"env2_attack", 0.012f}, {"env2_decay", 0.52f}, {"env2_sustain", 0.44f}, {"mod1_amt", 0.48f},
            {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.78f}, {"fx_reverb_mix", 0.28f}
        });
    pushPreset(list, Model_Colossus55, "Lead", "921A Clamping Sync Lead",
        "Screaming Moog System 55 hard-synced lead using 921A clamping modulation & resonant 904A ladder sweep.",
        { "CLAMP", "904A CUT", "RES", "DELAY" }, {
            {"poly_mode", 2.0f}, {"glide_time", 0.045f}, {"osca_wt", 1.0f}, {"osca_warp_amt", 0.64f}, {"osca_detune", 0.20f},
            {"osca_blend", 0.26f}, {"oscb_wt", 4.0f}, {"oscb_semi", 7.0f}, {"sub_on", 1.0f}, {"sub_level", 0.38f},
            {"flt_mode", 0.0f}, {"flt_cutoff", 2200.0f}, {"flt_res", 0.44f}, {"flt_drive", 0.52f},
            {"env1_attack", 0.005f}, {"env1_decay", 0.60f}, {"env1_sustain", 0.84f}, {"env1_release", 0.34f},
            {"env2_attack", 0.008f}, {"env2_decay", 0.44f}, {"env2_sustain", 0.38f}, {"mod1_amt", 0.54f},
            {"fx_delay_on", 1.0f}, {"fx_delay_mix", 0.22f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.24f}
        });
    pushPreset(list, Model_Colossus55, "Lead", "921B Audio-Rate FM Solo",
        "Aggressive modular FM solo patching 921B #3 into VCO 1 & 904A cutoff for metallic progressive-rock edge.",
        { "MOD FM", "904A CUT", "CP3A", "DELAY" }, {
            {"poly_mode", 2.0f}, {"glide_time", 0.04f}, {"osca_wt", 1.0f}, {"oscb_warp_amt", 0.42f}, {"osca_detune", 0.18f},
            {"osca_blend", 0.30f}, {"oscb_wt", 2.0f}, {"sub_on", 1.0f}, {"sub_level", 0.44f},
            {"flt_mode", 0.0f}, {"flt_cutoff", 2400.0f}, {"flt_res", 0.38f}, {"flt_drive", 0.50f},
            {"env1_attack", 0.004f}, {"env1_decay", 0.55f}, {"env1_sustain", 0.84f}, {"env1_release", 0.32f},
            {"env2_attack", 0.006f}, {"env2_decay", 0.40f}, {"env2_sustain", 0.36f}, {"mod1_amt", 0.52f},
            {"fx_delay_on", 1.0f}, {"fx_delay_mix", 0.24f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.24f}
        });
    pushPreset(list, Model_Colossus55, "Lead", "Switched-On Singing Flute",
        "Pure singing Moog 921B triangle/pulse lead shaped by 914 Carlos Cello FFB & warm legato portamento.",
        { "904A CUT", "914 FFB", "GLIDE", "HALL" }, {
            {"poly_mode", 2.0f}, {"glide_time", 0.055f}, {"osca_wt", 3.0f}, {"osca_detune", 0.14f},
            {"osca_blend", 0.48f}, {"oscb_wt", 1.0f}, {"oscb_wt_pos", 0.56f}, {"sub_on", 0.0f},
            {"flt_mode", 0.0f}, {"flt_cutoff", 2600.0f}, {"flt_res", 0.24f}, {"flt_drive", 0.28f},
            {"env1_attack", 0.018f}, {"env1_decay", 0.65f}, {"env1_sustain", 0.86f}, {"env1_release", 0.38f},
            {"env2_attack", 0.024f}, {"env2_decay", 0.48f}, {"env2_sustain", 0.48f}, {"mod1_amt", 0.34f},
            {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.78f}, {"fx_reverb_mix", 0.30f}
        });
    pushPreset(list, Model_Colossus55, "Lead", "Berlin Cosmic Horn Lead",
        "Wide stereo Krautrock modular lead with 904A/B warmth, sweeping 914 Cosmic Shimmer & ping-pong tape delay.",
        { "904A CUT", "914 HALO", "DELAY", "HALL" }, {
            {"poly_mode", 2.0f}, {"glide_time", 0.06f}, {"osca_wt", 0.0f}, {"osca_detune", 0.30f},
            {"osca_blend", 0.42f}, {"oscb_wt", 6.0f}, {"oscb_wt_pos", 0.56f}, {"sub_on", 1.0f}, {"sub_level", 0.42f},
            {"flt_mode", 0.0f}, {"flt_cutoff", 2100.0f}, {"flt_res", 0.32f}, {"flt_drive", 0.40f},
            {"env1_attack", 0.012f}, {"env1_decay", 0.70f}, {"env1_sustain", 0.86f}, {"env1_release", 0.48f},
            {"env2_attack", 0.020f}, {"env2_decay", 0.56f}, {"env2_sustain", 0.46f}, {"mod1_amt", 0.46f},
            {"fx_delay_on", 1.0f}, {"fx_delay_mix", 0.28f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.32f}
        });

    // =========================================================================
    // 21. COBALT 2.2 (1982 PPG Wave 2.2 — 8-Bit 64-Wave + Analog SSM2044 24dB!)
    //     5 Bass + 5 Keys + 5 Lead
    // =========================================================================
    // --- BASS (5) ---
    pushPreset(list, Model_Cobalt22, "Bass", "PPG Wave 6 Slap Bass",
        "Iconic 1982 German electro-funk PPG Wave 2.2 slap bass (WT 06) slammed through liquid analog SSM2044 24dB LPF.",
        { "WAVE POS", "WAVES ENV", "SSM2044", "8-BIT" }, {
            {"poly_mode", 1.0f}, {"osca_wt", 6.0f}, {"oscb_wt", 6.0f}, {"osca_oct", -1.0f}, {"osca_wt_pos", 0.22f},
            {"osca_warp_amt", 0.64f}, {"osca_detune", 0.16f}, {"oscb_semi", 0.0f}, {"oscb_warp_amt", 0.58f},
            {"flt_cutoff", 980.0f}, {"flt_res", 0.32f}, {"flt_drive", 0.32f},
            {"env1_attack", 0.002f}, {"env1_decay", 0.38f}, {"env1_sustain", 0.46f}, {"env1_release", 0.16f},
            {"env2_attack", 0.002f}, {"env2_decay", 0.22f}, {"env2_sustain", 0.12f}, {"mod1_amt", 0.56f},
            {"fx_chorus_on", 0.0f}, {"fx_reverb_on", 0.0f}
        });
    pushPreset(list, Model_Cobalt22, "Bass", "Trevor Horn Hybrid Sub",
        "Punchy 1983 ZTT/Frankie Goes To Hollywood PPG Wave 2.2 bass combining WT 03 Analog Brass with warm SSM2044 fatness.",
        { "WAVE POS", "SSM2044", "DRIVE", "CHORUS" }, {
            {"poly_mode", 1.0f}, {"osca_wt", 3.0f}, {"oscb_wt", 0.0f}, {"osca_oct", -1.0f}, {"osca_wt_pos", 0.32f},
            {"osca_warp_amt", 0.52f}, {"osca_detune", 0.22f}, {"oscb_semi", 0.0f}, {"oscb_warp_amt", 0.44f},
            {"flt_cutoff", 740.0f}, {"flt_res", 0.28f}, {"flt_drive", 0.34f}, {"flt_fat", 0.42f},
            {"env1_attack", 0.003f}, {"env1_decay", 0.44f}, {"env1_sustain", 0.64f}, {"env1_release", 0.18f},
            {"env2_attack", 0.002f}, {"env2_decay", 0.24f}, {"env2_sustain", 0.14f}, {"mod1_amt", 0.54f},
            {"fx_chorus_on", 1.0f}, {"fx_chorus_mix", 0.18f}, {"fx_reverb_on", 0.0f}
        });
    pushPreset(list, Model_Cobalt22, "Bass", "8-Bit Resonant Sweep Bass",
        "Stepped 8-bit wavetable bass scanning WT 00 Resonant Sweep with liquid analog SSM2044 filter contour.",
        { "RES SCAN", "SSM2044", "8-BIT", "DELAY" }, {
            {"poly_mode", 1.0f}, {"osca_wt", 0.0f}, {"oscb_wt", 0.0f}, {"osca_oct", -1.0f}, {"osca_wt_pos", 0.18f},
            {"osca_warp_amt", 0.68f}, {"osca_detune", 0.18f}, {"oscb_semi", 0.0f}, {"oscb_warp_amt", 0.66f},
            {"flt_cutoff", 880.0f}, {"flt_res", 0.38f}, {"flt_drive", 0.30f},
            {"env1_attack", 0.003f}, {"env1_decay", 0.38f}, {"env1_sustain", 0.52f}, {"env1_release", 0.16f},
            {"env2_attack", 0.002f}, {"env2_decay", 0.24f}, {"env2_sustain", 0.10f}, {"mod1_amt", 0.58f},
            {"fx_chorus_on", 0.0f}, {"fx_delay_on", 1.0f}, {"fx_delay_mix", 0.16f}, {"fx_reverb_on", 0.0f}
        });
    pushPreset(list, Model_Cobalt22, "Bass", "Depeche Digital Organ Sub",
        "Dark Basildon synth-pop PPG WT 05 Digital Organ bass with hollow 8-bit edge and punchy SSM2044 sub weight.",
        { "WAVE POS", "SSM2044", "8-BIT", "ROOM" }, {
            {"poly_mode", 1.0f}, {"osca_wt", 5.0f}, {"oscb_wt", 5.0f}, {"osca_oct", -1.0f}, {"osca_wt_pos", 0.28f},
            {"osca_warp_amt", 0.48f}, {"osca_detune", 0.20f}, {"oscb_semi", 0.0f}, {"oscb_warp_amt", 0.54f},
            {"flt_cutoff", 780.0f}, {"flt_res", 0.24f}, {"flt_drive", 0.32f},
            {"env1_attack", 0.003f}, {"env1_decay", 0.42f}, {"env1_sustain", 0.58f}, {"env1_release", 0.18f},
            {"env2_attack", 0.003f}, {"env2_decay", 0.22f}, {"env2_sustain", 0.12f}, {"mod1_amt", 0.48f},
            {"fx_chorus_on", 0.0f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.46f}, {"fx_reverb_mix", 0.12f}
        });
    pushPreset(list, Model_Cobalt22, "Bass", "Hamburg Electro Pulse Bass",
        "Crisp PPG Wave 2.2 Wave 61-63 analog-tail pulse/saw bass with 8-bit sparkle & tight SSM2044 snap.",
        { "WAVE 60+", "SSM2044", "RES", "DRIVE" }, {
            {"poly_mode", 1.0f}, {"osca_wt", 3.0f}, {"oscb_wt", 3.0f}, {"osca_oct", -1.0f}, {"osca_wt_pos", 0.95f},
            {"osca_warp_amt", 0.20f}, {"osca_detune", 0.18f}, {"oscb_semi", 0.0f}, {"oscb_warp_amt", 0.48f},
            {"flt_cutoff", 680.0f}, {"flt_res", 0.36f}, {"flt_drive", 0.34f},
            {"env1_attack", 0.002f}, {"env1_decay", 0.36f}, {"env1_sustain", 0.54f}, {"env1_release", 0.16f},
            {"env2_attack", 0.002f}, {"env2_decay", 0.20f}, {"env2_sustain", 0.10f}, {"mod1_amt", 0.56f},
            {"fx_chorus_on", 0.0f}, {"fx_reverb_on", 0.0f}
        });
    // --- KEYS (5) ---
    pushPreset(list, Model_Cobalt22, "Keys", "PPG Glass Choir 01",
        "THE signature 1982 PPG Wave 2.2 Glass Choir (WT 01): icy 8-bit metallic vocal harmonics melted by analog SSM2044.",
        { "WAVES ENV", "SSM2044", "8-BIT", "HALL" }, {
            {"poly_mode", 0.0f}, {"osca_wt", 1.0f}, {"oscb_wt", 1.0f}, {"osca_wt_pos", 0.28f}, {"osca_warp_amt", 0.58f},
            {"osca_detune", 0.30f}, {"oscb_semi", 12.0f}, {"oscb_warp_amt", 0.54f},
            {"flt_cutoff", 3100.0f}, {"flt_res", 0.24f}, {"flt_drive", 0.24f},
            {"env1_attack", 0.085f}, {"env1_decay", 1.45f}, {"env1_sustain", 0.84f}, {"env1_release", 1.25f},
            {"env2_attack", 0.12f}, {"env2_decay", 1.65f}, {"env2_sustain", 0.44f}, {"mod1_amt", 0.44f},
            {"fx_chorus_on", 1.0f}, {"fx_chorus_mix", 0.34f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.36f}
        });
    pushPreset(list, Model_Cobalt22, "Keys", "Wolfgang Steel Bells",
        "Crystalline PPG Wave 2.2 WT 02 Metallic Bell chimes with 8-bit aliasing shimmer and cavernous stereo delay.",
        { "BELL POS", "SSM2044", "8-BIT", "DELAY" }, {
            {"poly_mode", 0.0f}, {"osca_wt", 2.0f}, {"oscb_wt", 2.0f}, {"osca_wt_pos", 0.34f}, {"osca_warp_amt", 0.62f},
            {"osca_detune", 0.24f}, {"oscb_semi", 12.0f}, {"oscb_warp_amt", 0.62f},
            {"flt_cutoff", 4800.0f}, {"flt_res", 0.20f}, {"flt_drive", 0.20f},
            {"env1_attack", 0.003f}, {"env1_decay", 1.45f}, {"env1_sustain", 0.14f}, {"env1_release", 1.20f},
            {"env2_attack", 0.003f}, {"env2_decay", 0.65f}, {"env2_sustain", 0.12f}, {"mod1_amt", 0.48f},
            {"fx_chorus_on", 1.0f}, {"fx_chorus_mix", 0.28f}, {"fx_delay_on", 1.0f}, {"fx_delay_mix", 0.26f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.38f}
        });
    pushPreset(list, Model_Cobalt22, "Keys", "A-ha Icy PPG Strings",
        "1985 Scandinavian synth-pop shimmering PPG WT 04 Strings with slow LFO wavetable drift & lush stereo chorus.",
        { "STR SCAN", "SSM2044", "CHORUS", "HALL" }, {
            {"poly_mode", 0.0f}, {"osca_wt", 4.0f}, {"oscb_wt", 4.0f}, {"osca_wt_pos", 0.32f}, {"osca_warp_amt", 0.44f},
            {"osca_blend", 0.46f}, {"osca_detune", 0.32f}, {"oscb_semi", 0.0f}, {"oscb_warp_amt", 0.46f},
            {"flt_cutoff", 3400.0f}, {"flt_res", 0.22f}, {"flt_drive", 0.22f},
            {"env1_attack", 0.095f}, {"env1_decay", 1.55f}, {"env1_sustain", 0.86f}, {"env1_release", 1.30f},
            {"env2_attack", 0.14f}, {"env2_decay", 1.40f}, {"env2_sustain", 0.48f}, {"mod1_amt", 0.38f},
            {"fx_chorus_on", 1.0f}, {"fx_chorus_mix", 0.38f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.38f}
        });
    pushPreset(list, Model_Cobalt22, "Keys", "Upper Waves Metallic Clav",
        "Dramatic PPG Wave 2.2 WT 08 Upper Waves (UW=1) glassy metallic keys with snappy percussive SSM2044 pluck.",
        { "UW SCAN", "SSM2044", "8-BIT", "DELAY" }, {
            {"poly_mode", 0.0f}, {"sub_direct", 1.0f}, {"osca_wt", 7.0f}, {"oscb_wt", 6.0f}, {"osca_wt_pos", 0.24f}, {"osca_warp_amt", 0.66f},
            {"osca_detune", 0.22f}, {"oscb_semi", 0.0f}, {"oscb_warp_amt", 0.64f},
            {"flt_cutoff", 3600.0f}, {"flt_res", 0.26f}, {"flt_drive", 0.26f},
            {"env1_attack", 0.003f}, {"env1_decay", 0.72f}, {"env1_sustain", 0.22f}, {"env1_release", 0.48f},
            {"env2_attack", 0.003f}, {"env2_decay", 0.36f}, {"env2_sustain", 0.14f}, {"mod1_amt", 0.52f},
            {"fx_delay_on", 1.0f}, {"fx_delay_mix", 0.22f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.26f}
        });
    pushPreset(list, Model_Cobalt22, "Keys", "Propaganda Hybrid Brass",
        "Bold 1984 German synth-pop PPG WT 03 Analog Brass chords with punchy SSM2044 swell & warm OTA drive.",
        { "BRASS POS", "SSM2044", "DRIVE", "HALL" }, {
            {"poly_mode", 0.0f}, {"osca_wt", 3.0f}, {"oscb_wt", 3.0f}, {"osca_wt_pos", 0.38f}, {"osca_warp_amt", 0.54f},
            {"osca_detune", 0.28f}, {"oscb_semi", 0.0f}, {"oscb_warp_amt", 0.42f},
            {"flt_cutoff", 2200.0f}, {"flt_res", 0.26f}, {"flt_drive", 0.30f},
            {"env1_attack", 0.018f}, {"env1_decay", 0.85f}, {"env1_sustain", 0.82f}, {"env1_release", 0.55f},
            {"env2_attack", 0.032f}, {"env2_decay", 0.62f}, {"env2_sustain", 0.38f}, {"mod1_amt", 0.52f},
            {"fx_chorus_on", 1.0f}, {"fx_chorus_mix", 0.28f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.28f}
        });
    // --- LEAD (5) ---
    pushPreset(list, Model_Cobalt22, "Lead", "Formant Vox Solo 07",
        "Singing PPG Wave 2.2 WT 07 Formant Vox lead morphing Ooh->Aah->Eeh through warm SSM2044 filter & delay.",
        { "VOX POS", "WAVES ENV", "SSM2044", "DELAY" }, {
            {"poly_mode", 2.0f}, {"glide_time", 0.048f}, {"osca_wt", 7.0f}, {"oscb_wt", 7.0f}, {"osca_wt_pos", 0.26f},
            {"osca_warp_amt", 0.62f}, {"osca_detune", 0.22f}, {"oscb_semi", 0.0f}, {"oscb_warp_amt", 0.54f},
            {"flt_cutoff", 3200.0f}, {"flt_res", 0.30f}, {"flt_drive", 0.28f},
            {"env1_attack", 0.010f}, {"env1_decay", 0.68f}, {"env1_sustain", 0.84f}, {"env1_release", 0.42f},
            {"env2_attack", 0.018f}, {"env2_decay", 0.52f}, {"env2_sustain", 0.46f}, {"mod1_amt", 0.44f},
            {"fx_delay_on", 1.0f}, {"fx_delay_mix", 0.24f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.30f}
        });
    pushPreset(list, Model_Cobalt22, "Lead", "Tangerine Glass Lead",
        "Crystalline Berlin-School PPG WT 01/02 hybrid lead soaring over ping-pong stereo echo and lush hall.",
        { "GLASS", "SSM2044", "8-BIT", "DELAY" }, {
            {"poly_mode", 2.0f}, {"glide_time", 0.05f}, {"osca_wt", 2.0f}, {"oscb_wt", 1.0f}, {"osca_wt_pos", 0.36f},
            {"osca_warp_amt", 0.56f}, {"osca_detune", 0.24f}, {"oscb_semi", 12.0f}, {"oscb_warp_amt", 0.56f},
            {"flt_cutoff", 3800.0f}, {"flt_res", 0.26f}, {"flt_drive", 0.24f},
            {"env1_attack", 0.008f}, {"env1_decay", 0.72f}, {"env1_sustain", 0.84f}, {"env1_release", 0.52f},
            {"env2_attack", 0.014f}, {"env2_decay", 0.58f}, {"env2_sustain", 0.44f}, {"mod1_amt", 0.42f},
            {"fx_delay_on", 1.0f}, {"fx_delay_mix", 0.28f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.34f}
        });
    pushPreset(list, Model_Cobalt22, "Lead", "Upper Waves Laser Lead",
        "Cutting futuristic 1982 sci-fi solo using WT 08 Upper Waves sweeping metallic partials & resonant SSM2044.",
        { "UW POS", "WAVES ENV", "SSM2044", "8-BIT" }, {
            {"poly_mode", 2.0f}, {"glide_time", 0.042f}, {"sub_direct", 1.0f}, {"osca_wt", 7.0f}, {"oscb_wt", 0.0f}, {"osca_wt_pos", 0.30f},
            {"osca_warp_amt", 0.68f}, {"osca_detune", 0.22f}, {"oscb_semi", 0.0f}, {"oscb_warp_amt", 0.66f},
            {"flt_cutoff", 3400.0f}, {"flt_res", 0.36f}, {"flt_drive", 0.32f},
            {"env1_attack", 0.005f}, {"env1_decay", 0.60f}, {"env1_sustain", 0.84f}, {"env1_release", 0.38f},
            {"env2_attack", 0.008f}, {"env2_decay", 0.44f}, {"env2_sustain", 0.40f}, {"mod1_amt", 0.48f},
            {"fx_delay_on", 1.0f}, {"fx_delay_mix", 0.24f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.28f}
        });
    pushPreset(list, Model_Cobalt22, "Lead", "Resonant Sweep Mono Solo",
        "Liquid digital-meets-analog solo scanning WT 00 Resonant Sweep with creamy SSM2044 saturation.",
        { "RES SCAN", "SSM2044", "RES", "DELAY" }, {
            {"poly_mode", 2.0f}, {"glide_time", 0.052f}, {"osca_wt", 0.0f}, {"oscb_wt", 3.0f}, {"osca_wt_pos", 0.24f},
            {"osca_warp_amt", 0.64f}, {"osca_detune", 0.20f}, {"oscb_semi", 0.0f}, {"oscb_warp_amt", 0.50f},
            {"flt_cutoff", 2600.0f}, {"flt_res", 0.40f}, {"flt_drive", 0.30f},
            {"env1_attack", 0.006f}, {"env1_decay", 0.62f}, {"env1_sustain", 0.84f}, {"env1_release", 0.36f},
            {"env2_attack", 0.010f}, {"env2_decay", 0.48f}, {"env2_sustain", 0.38f}, {"mod1_amt", 0.50f},
            {"fx_delay_on", 1.0f}, {"fx_delay_mix", 0.22f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.26f}
        });
    pushPreset(list, Model_Cobalt22, "Lead", "Ultravox Wave Brass Solo",
        "Anthemic 1980s European new-wave PPG WT 03 Brass lead with +7 fifth shimmer & lush chorus/reverb.",
        { "BRASS", "SSM2044", "CHORUS", "HALL" }, {
            {"poly_mode", 0.0f}, {"osca_wt", 3.0f}, {"oscb_wt", 3.0f}, {"osca_wt_pos", 0.42f}, {"osca_warp_amt", 0.52f},
            {"osca_detune", 0.28f}, {"oscb_semi", 7.0f}, {"oscb_warp_amt", 0.44f},
            {"flt_cutoff", 2800.0f}, {"flt_res", 0.26f}, {"flt_drive", 0.30f},
            {"env1_attack", 0.010f}, {"env1_decay", 0.68f}, {"env1_sustain", 0.84f}, {"env1_release", 0.46f},
            {"env2_attack", 0.016f}, {"env2_decay", 0.50f}, {"env2_sustain", 0.44f}, {"mod1_amt", 0.46f},
            {"fx_chorus_on", 1.0f}, {"fx_chorus_mix", 0.32f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.32f}
        });

    // =========================================================================
    // 22. PHASE Z1 (1984 Casio CZ-101 Phase Distortion — uPD933 Dual-Line PD)
    //     5 Bass + 5 Keys + 5 Lead
    // =========================================================================
    // --- BASS (5) ---
    pushPreset(list, Model_PhaseZ1, "Bass", "CZ-101 Synth Bass 05",
        "Iconic 1984 Casio CZ-101 punchy Phase Distortion bass: SAW + RES I dual-line with snappy DCW envelope & tight sub.",
        { "DCW BASE", "DCW ENV", "DETUNE", "14-BIT" }, {
            {"poly_mode", 1.0f}, {"osca_wt", 0.0f}, {"oscb_wt", 5.0f}, {"osca_oct", -1.0f},
            {"osca_wt_pos", 0.24f}, {"osca_warp_amt", 0.72f}, {"osca_detune", 0.16f}, {"flt_mode", 1.0f}, {"flt_drive", 0.24f},
            {"env1_attack", 0.002f}, {"env1_decay", 0.38f}, {"env1_sustain", 0.52f}, {"env1_release", 0.16f},
            {"env2_attack", 0.002f}, {"env2_decay", 0.20f}, {"env2_sustain", 0.12f},
            {"fx_chorus_on", 0.0f}, {"fx_reverb_on", 0.0f}
        });
    pushPreset(list, Model_PhaseZ1, "Bass", "Detroit Electro Hollow Bass",
        "Classic Juan Atkins/Cybotron CZ-101 hollow square/double-sine PD bass with crisp percussive DCW snap.",
        { "DCW BASE", "DCW ENV", "LINE 2", "CHORUS" }, {
            {"poly_mode", 1.0f}, {"osca_wt", 1.0f}, {"oscb_wt", 3.0f}, {"osca_oct", -1.0f},
            {"osca_wt_pos", 0.22f}, {"osca_warp_amt", 0.68f}, {"osca_detune", 0.18f}, {"flt_mode", 2.0f}, {"oscb_semi", 0.0f},
            {"env1_attack", 0.002f}, {"env1_decay", 0.34f}, {"env1_sustain", 0.44f}, {"env1_release", 0.14f},
            {"env2_attack", 0.002f}, {"env2_decay", 0.18f}, {"env2_sustain", 0.10f},
            {"fx_chorus_on", 1.0f}, {"fx_chorus_mix", 0.16f}, {"fx_reverb_on", 0.0f}
        });
    pushPreset(list, Model_PhaseZ1, "Bass", "Casio Slap Funk PD Bass",
        "Snappy 1985 slap-pop CZ-101 bass using RES II harmonic resonance wave + rapid DCO pitch-pluck transient.",
        { "DCW RES", "DCW ENV", "PITCH ATK", "14-BIT" }, {
            {"poly_mode", 1.0f}, {"osca_wt", 6.0f}, {"oscb_wt", 4.0f}, {"osca_oct", -1.0f},
            {"osca_wt_pos", 0.26f}, {"osca_warp_amt", 0.78f}, {"osca_blend", 0.24f}, {"flt_mode", 2.0f}, {"flt_drive", 0.26f},
            {"env1_attack", 0.002f}, {"env1_decay", 0.32f}, {"env1_sustain", 0.34f}, {"env1_release", 0.14f},
            {"env2_attack", 0.002f}, {"env2_decay", 0.16f}, {"env2_sustain", 0.08f},
            {"fx_chorus_on", 0.0f}, {"fx_reverb_on", 0.0f}
        });
    pushPreset(list, Model_PhaseZ1, "Bass", "PD Sub-Sine Organ Bass",
        "Deep club-ready Casio CZ-101 pure-sine-to-pulse PD bass that sits rock-solid in house and garage mixes.",
        { "DCW BASE", "DCW ENV", "DETUNE", "ROOM" }, {
            {"poly_mode", 1.0f}, {"osca_wt", 2.0f}, {"oscb_wt", 0.0f}, {"osca_oct", -1.0f},
            {"osca_wt_pos", 0.14f}, {"osca_warp_amt", 0.56f}, {"osca_detune", 0.12f}, {"flt_mode", 1.0f}, {"flt_drive", 0.22f},
            {"env1_attack", 0.002f}, {"env1_decay", 0.42f}, {"env1_sustain", 0.54f}, {"env1_release", 0.16f},
            {"env2_attack", 0.002f}, {"env2_decay", 0.18f}, {"env2_sustain", 0.08f},
            {"fx_chorus_on", 0.0f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.40f}, {"fx_reverb_mix", 0.10f}
        });
    pushPreset(list, Model_PhaseZ1, "Bass", "CZ Ring-Mod Acid Bass",
        "Metallic industrial CZ-101 bass engaging authentic NEC uPD933 Ring Modulation across Saw-Pulse & RES III.",
        { "DCW BASE", "DCW ENV", "RING MOD", "14-BIT" }, {
            {"poly_mode", 1.0f}, {"osca_wt", 4.0f}, {"oscb_wt", 7.0f}, {"osca_oct", -1.0f},
            {"osca_wt_pos", 0.30f}, {"osca_warp_amt", 0.70f}, {"flt_mode", 2.0f}, {"flt2_on", 1.0f}, {"flt_drive", 0.28f},
            {"env1_attack", 0.002f}, {"env1_decay", 0.36f}, {"env1_sustain", 0.48f}, {"env1_release", 0.14f},
            {"env2_attack", 0.002f}, {"env2_decay", 0.20f}, {"env2_sustain", 0.12f},
            {"fx_chorus_on", 0.0f}, {"fx_reverb_on", 0.0f}
        });
    // --- KEYS (5) ---
    pushPreset(list, Model_PhaseZ1, "Keys", "CZ #01 Brass Ensemble",
        "THE flagship Casio CZ-101 factory preset #01: Saw + Resonance I Phase Distortion brass with LINE 1+1' stereo detune.",
        { "DCW BASE", "DCW ENV", "DETUNE", "CHORUS" }, {
            {"poly_mode", 0.0f}, {"osca_wt", 0.0f}, {"oscb_wt", 5.0f}, {"osca_wt_pos", 0.34f}, {"osca_warp_amt", 0.62f},
            {"osca_detune", 0.26f}, {"flt_mode", 1.0f},
            {"env1_attack", 0.032f}, {"env1_decay", 0.65f}, {"env1_sustain", 0.84f}, {"env1_release", 0.34f},
            {"env2_attack", 0.068f}, {"env2_decay", 0.82f}, {"env2_sustain", 0.56f},
            {"fx_chorus_on", 1.0f}, {"fx_chorus_mix", 0.24f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.26f}
        });
    pushPreset(list, Model_PhaseZ1, "Keys", "CZ #04 Electric Piano",
        "Sparkling 1984 Casio CZ-101 Electric Piano: silky Double-Sine + Pulse PD tine attack melting into warm sine sustain.",
        { "TINE DCW", "DCW ENV", "CHORUS", "HALL" }, {
            {"poly_mode", 0.0f}, {"osca_wt", 3.0f}, {"oscb_wt", 2.0f}, {"osca_wt_pos", 0.16f}, {"osca_warp_amt", 0.68f},
            {"osca_detune", 0.20f}, {"flt_mode", 2.0f}, {"oscb_semi", 12.0f}, {"oscb_level", 0.42f},
            {"env1_attack", 0.002f}, {"env1_decay", 1.45f}, {"env1_sustain", 0.26f}, {"env1_release", 0.58f},
            {"env2_attack", 0.002f}, {"env2_decay", 0.36f}, {"env2_sustain", 0.10f},
            {"fx_chorus_on", 1.0f}, {"fx_chorus_mix", 0.30f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.28f}
        });
    pushPreset(list, Model_PhaseZ1, "Keys", "CZ #07 Fairy Tale Bells",
        "Glassy Casio CZ-101 Fairy Tale chimes using Ring Modulation + RES III harmonics and shimmering 80s echo.",
        { "RING BELL", "DCW ENV", "DELAY", "HALL" }, {
            {"poly_mode", 0.0f}, {"osca_wt", 7.0f}, {"oscb_wt", 3.0f}, {"osca_wt_pos", 0.24f}, {"osca_warp_amt", 0.66f},
            {"osca_detune", 0.22f}, {"flt_mode", 2.0f}, {"flt2_on", 1.0f}, {"oscb_semi", 12.0f},
            {"env1_attack", 0.002f}, {"env1_decay", 1.40f}, {"env1_sustain", 0.12f}, {"env1_release", 1.10f},
            {"env2_attack", 0.002f}, {"env2_decay", 0.55f}, {"env2_sustain", 0.10f},
            {"fx_chorus_on", 1.0f}, {"fx_chorus_mix", 0.26f}, {"fx_delay_on", 1.0f}, {"fx_delay_mix", 0.24f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.36f}
        });
    pushPreset(list, Model_PhaseZ1, "Keys", "CZ #03 Synth Strings",
        "Silky digital-analog Casio CZ-101 strings combining Saw + Saw-Pulse LINE 1+1' detune and lush chorus.",
        { "DCW BASE", "DCW ENV", "CHORUS", "HALL" }, {
            {"poly_mode", 0.0f}, {"osca_wt", 0.0f}, {"oscb_wt", 4.0f}, {"osca_wt_pos", 0.42f}, {"osca_warp_amt", 0.46f},
            {"osca_detune", 0.34f}, {"flt_mode", 1.0f},
            {"env1_attack", 0.10f}, {"env1_decay", 1.50f}, {"env1_sustain", 0.86f}, {"env1_release", 1.20f},
            {"env2_attack", 0.14f}, {"env2_decay", 1.20f}, {"env2_sustain", 0.52f},
            {"fx_chorus_on", 1.0f}, {"fx_chorus_mix", 0.36f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.36f}
        });
    pushPreset(list, Model_PhaseZ1, "Keys", "CZ #11 Pipe Organ PD",
        "Bright hollow Casio CZ-101 pipe organ pairing Square + Double-Sine LINE 1+2' octave pipes & cathedral reverb.",
        { "DCW BASE", "OCTAVE", "CHORUS", "HALL" }, {
            {"poly_mode", 0.0f}, {"osca_wt", 1.0f}, {"oscb_wt", 3.0f}, {"osca_wt_pos", 0.54f}, {"osca_warp_amt", 0.24f},
            {"osca_detune", 0.18f}, {"flt_mode", 2.0f}, {"oscb_semi", 12.0f}, {"oscb_level", 0.58f},
            {"env1_attack", 0.008f}, {"env1_decay", 0.65f}, {"env1_sustain", 0.90f}, {"env1_release", 0.34f},
            {"env2_attack", 0.010f}, {"env2_decay", 0.45f}, {"env2_sustain", 0.68f},
            {"fx_chorus_on", 1.0f}, {"fx_chorus_mix", 0.24f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.34f}
        });
    // --- LEAD (5) ---
    pushPreset(list, Model_PhaseZ1, "Lead", "CZ Resonance Sweep Lead",
        "Classic 1984 Casio CZ-101 solo using RES I + RES II synthetic filter-resonance waveforms without an analog VCF!",
        { "RES BASE", "DCW ENV", "VIBRATO", "DELAY" }, {
            {"poly_mode", 2.0f}, {"glide_time", 0.045f}, {"osca_wt", 5.0f}, {"oscb_wt", 6.0f},
            {"osca_wt_pos", 0.32f}, {"osca_warp_amt", 0.68f}, {"osca_detune", 0.22f}, {"flt_mode", 2.0f},
            {"env1_attack", 0.006f}, {"env1_decay", 0.62f}, {"env1_sustain", 0.84f}, {"env1_release", 0.36f},
            {"env2_attack", 0.012f}, {"env2_decay", 0.48f}, {"env2_sustain", 0.42f}, {"mod1_amt", 0.05f},
            {"fx_delay_on", 1.0f}, {"fx_delay_mix", 0.24f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.26f}
        });
    pushPreset(list, Model_PhaseZ1, "Lead", "Chiptune 80s Square Lead",
        "Nostalgic Japanese 80s video-game & synth-pop CZ-101 crisp Square+Pulse PD lead with rapid vibrato & echo.",
        { "DCW EDGE", "DCW ENV", "VIBRATO", "DELAY" }, {
            {"poly_mode", 2.0f}, {"glide_time", 0.032f}, {"osca_wt", 1.0f}, {"oscb_wt", 2.0f},
            {"osca_wt_pos", 0.48f}, {"osca_warp_amt", 0.46f}, {"osca_detune", 0.16f}, {"flt_mode", 1.0f},
            {"env1_attack", 0.003f}, {"env1_decay", 0.48f}, {"env1_sustain", 0.82f}, {"env1_release", 0.24f},
            {"env2_attack", 0.004f}, {"env2_decay", 0.32f}, {"env2_sustain", 0.48f}, {"mod1_amt", 0.045f},
            {"fx_chorus_on", 0.0f}, {"fx_delay_on", 1.0f}, {"fx_delay_mix", 0.22f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.20f}
        });
    pushPreset(list, Model_PhaseZ1, "Lead", "Vince Clarke Synth-Pop Lead",
        "Erasure-style 1986 Casio CZ-101 cutting Saw-Pulse lead with bright DCW contour and tight stereo chorus.",
        { "DCW BASE", "DCW ENV", "CHORUS", "DELAY" }, {
            {"poly_mode", 1.0f}, {"glide_time", 0.04f}, {"osca_wt", 4.0f}, {"oscb_wt", 0.0f},
            {"osca_wt_pos", 0.38f}, {"osca_warp_amt", 0.58f}, {"osca_detune", 0.24f}, {"flt_mode", 1.0f},
            {"env1_attack", 0.004f}, {"env1_decay", 0.52f}, {"env1_sustain", 0.80f}, {"env1_release", 0.28f},
            {"env2_attack", 0.006f}, {"env2_decay", 0.38f}, {"env2_sustain", 0.38f},
            {"fx_chorus_on", 1.0f}, {"fx_chorus_mix", 0.28f}, {"fx_delay_on", 1.0f}, {"fx_delay_mix", 0.20f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.22f}
        });
    pushPreset(list, Model_PhaseZ1, "Lead", "CZ Ring-Mod Cyber Lead",
        "Sharp metallic Phase Distortion lead engaging uPD933 Ring Mod on +7 semitone Line 2 for futuristic hooks.",
        { "RING MOD", "DCW ENV", "DETUNE", "DELAY" }, {
            {"poly_mode", 2.0f}, {"glide_time", 0.04f}, {"osca_wt", 0.0f}, {"oscb_wt", 7.0f},
            {"osca_wt_pos", 0.36f}, {"osca_warp_amt", 0.62f}, {"oscb_semi", 7.0f}, {"flt_mode", 2.0f}, {"flt2_on", 1.0f},
            {"env1_attack", 0.005f}, {"env1_decay", 0.56f}, {"env1_sustain", 0.82f}, {"env1_release", 0.34f},
            {"env2_attack", 0.008f}, {"env2_decay", 0.42f}, {"env2_sustain", 0.36f},
            {"fx_delay_on", 1.0f}, {"fx_delay_mix", 0.24f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.26f}
        });
    pushPreset(list, Model_PhaseZ1, "Lead", "CZ Silk Flute Solo",
        "Pure warm singing Casio CZ-101 flute using low-DCW Double-Sine + soft pitch-breath onset & gentle vibrato.",
        { "BREATH", "DCW", "VIBRATO", "HALL" }, {
            {"poly_mode", 2.0f}, {"glide_time", 0.052f}, {"osca_wt", 3.0f}, {"oscb_wt", 1.0f},
            {"osca_wt_pos", 0.22f}, {"osca_warp_amt", 0.32f}, {"osca_blend", 0.16f}, {"flt_mode", 1.0f},
            {"env1_attack", 0.018f}, {"env1_decay", 0.65f}, {"env1_sustain", 0.86f}, {"env1_release", 0.42f},
            {"env2_attack", 0.024f}, {"env2_decay", 0.48f}, {"env2_sustain", 0.42f}, {"mod1_amt", 0.055f},
            {"fx_chorus_on", 1.0f}, {"fx_chorus_mix", 0.20f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.32f}
        });

    // =========================================================================
    // 23. HYPER TWIN (UDO Super Gemini — 20-Voice Dual-Layer Binaural FPGA Hybrid)
    //     5 Bass + 5 Keys + 5 Lead
    // =========================================================================
    // --- BASS (5) ---
    pushPreset(list, Model_HyperTwin, "Bass", "Gemini Binaural Super Bass",
        "Wide yet phase-locked UDO Super Gemini bass pairing FPGA Super-Saw, pure Sine Sub & 3-stage SSI2144 Hot Drive.",
        { "SUPER DET", "SSI2144", "DRIVE", "SUB" }, {
            {"poly_mode", 1.0f}, {"glide_time", 0.032f}, {"noise_on", 0.0f}, {"osca_wt", 0.0f}, {"osca_oct", -1.0f},
            {"osca_detune", 0.36f}, {"osca_wt_pos", 0.38f}, {"osca_blend", 0.28f}, {"oscb_wt", 1.0f}, {"oscb_level", 0.48f},
            {"sub_on", 1.0f}, {"sub_shape", 0.0f}, {"sub_level", 0.54f}, {"sub_direct", 1.0f}, {"flt2_mode", 0.0f},
            {"flt_cutoff", 620.0f}, {"flt_res", 0.26f}, {"flt_drive", 0.62f}, {"flt2_cutoff", 28.0f},
            {"env1_attack", 0.003f}, {"env1_decay", 0.42f}, {"env1_sustain", 0.64f}, {"env1_release", 0.16f},
            {"env2_attack", 0.002f}, {"env2_decay", 0.24f}, {"env2_sustain", 0.12f}, {"mod2_amt", 0.62f},
            {"fx_chorus_on", 0.0f}, {"fx_delay_on", 0.0f}, {"fx_reverb_on", 0.0f}
        });
    pushPreset(list, Model_HyperTwin, "Bass", "DDS2 Filter-FM Techno Bass",
        "Gritty Bristol modern techno bass driving audio-rate exponential DDS2->SSI2144 Filter FM over W9 Bass Sub.",
        { "VCF FM", "SSI2144", "RES", "DRIVE" }, {
            {"poly_mode", 1.0f}, {"glide_time", 0.025f}, {"noise_on", 1.0f}, {"osca_wt", 0.0f}, {"osca_oct", -1.0f},
            {"osca_detune", 0.22f}, {"osca_wt_pos", 0.42f}, {"oscb_wt", 0.0f}, {"oscb_warp_amt", 0.42f}, {"oscb_level", 0.52f},
            {"sub_on", 1.0f}, {"sub_shape", 0.0f}, {"sub_level", 0.56f}, {"sub_direct", 1.0f}, {"flt2_mode", 0.0f},
            {"flt_cutoff", 540.0f}, {"flt_res", 0.44f}, {"flt_drive", 0.72f}, {"flt2_cutoff", 26.0f},
            {"env1_attack", 0.002f}, {"env1_decay", 0.36f}, {"env1_sustain", 0.56f}, {"env1_release", 0.14f},
            {"env2_attack", 0.002f}, {"env2_decay", 0.20f}, {"env2_sustain", 0.10f}, {"mod2_amt", 0.66f},
            {"fx_chorus_on", 0.0f}, {"fx_delay_on", 1.0f}, {"fx_delay_mix", 0.16f}, {"fx_reverb_on", 0.0f}
        });
    pushPreset(list, Model_HyperTwin, "Bass", "Looping ENV2 Arp Bass",
        "Hypnotic UDO Super Gemini cycling ENV 2 Loop bass (Manual p.59) pulsing SSI2144 over FPGA Bank B W11 Harp Pluck.",
        { "LOOP DEC", "SSI2144", "RES", "DELAY" }, {
            {"poly_mode", 1.0f}, {"noise_on", 1.0f}, {"osca_wt", 2.0f}, {"osca_oct", -1.0f}, {"osca_detune", 0.26f},
            {"osca_wt_pos", 0.48f}, {"sub_on", 1.0f}, {"sub_shape", 0.0f}, {"sub_level", 0.54f}, {"sub_direct", 1.0f},
            {"flt2_parallel", 1.0f}, {"flt_cutoff", 680.0f}, {"flt_res", 0.46f}, {"flt_drive", 0.46f}, {"flt2_cutoff", 30.0f},
            {"env1_attack", 0.003f}, {"env1_decay", 0.85f}, {"env1_sustain", 0.72f}, {"env1_release", 0.22f},
            {"env2_attack", 0.008f}, {"env2_decay", 0.22f}, {"env2_sustain", 0.08f}, {"mod2_amt", 0.68f},
            {"fx_chorus_on", 0.0f}, {"fx_delay_on", 1.0f}, {"fx_delay_mix", 0.20f}, {"fx_reverb_on", 0.0f}
        });
    pushPreset(list, Model_HyperTwin, "Bass", "Dual-Layer Sub + Growl",
        "Massive UDO DUAL-layer bass: clean sub-foundation on Upper Layer paired with detuned Lower Layer growl.",
        { "DUAL MIX", "SSI2144", "LWR DET", "DRIVE" }, {
            {"poly_mode", 1.0f}, {"glide_time", 0.04f}, {"noise_on", 0.0f}, {"osca_wt", 1.0f}, {"osca_oct", -1.0f},
            {"osca_detune", 0.34f}, {"osca_blend", 0.48f}, {"flt2_mode", 1.0f}, {"oscb_oct", 0.0f}, {"oscb_wt_pos", 0.56f},
            {"sub_on", 1.0f}, {"sub_shape", 0.0f}, {"sub_level", 0.58f}, {"sub_direct", 1.0f},
            {"flt_cutoff", 680.0f}, {"flt_res", 0.32f}, {"flt_drive", 0.58f}, {"flt2_cutoff", 28.0f},
            {"env1_attack", 0.003f}, {"env1_decay", 0.48f}, {"env1_sustain", 0.70f}, {"env1_release", 0.18f},
            {"env2_attack", 0.003f}, {"env2_decay", 0.26f}, {"env2_sustain", 0.14f}, {"mod2_amt", 0.58f},
            {"fx_chorus_on", 1.0f}, {"fx_chorus_mix", 0.18f}, {"fx_delay_on", 0.0f}, {"fx_reverb_on", 0.0f}
        });
    pushPreset(list, Model_HyperTwin, "Bass", "X-Mod Metallic Reese",
        "Modern neuro/electronic binaural Reese bass with DDS2->DDS1 Exponential Cross-Mod and Chorus I stereo width.",
        { "X-MOD", "SUPER DET", "SSI2144", "CHORUS" }, {
            {"poly_mode", 2.0f}, {"glide_time", 0.085f}, {"noise_on", 0.0f}, {"osca_wt", 0.0f}, {"osca_oct", -1.0f},
            {"osca_detune", 0.56f}, {"osca_warp_amt", 0.36f}, {"oscb_wt", 1.0f}, {"oscb_level", 0.54f},
            {"sub_on", 1.0f}, {"sub_shape", 0.0f}, {"sub_level", 0.58f}, {"sub_direct", 1.0f},
            {"flt_cutoff", 760.0f}, {"flt_res", 0.36f}, {"flt_drive", 0.64f}, {"flt2_cutoff", 26.0f},
            {"env1_attack", 0.006f}, {"env1_decay", 0.75f}, {"env1_sustain", 0.84f}, {"env1_release", 0.22f},
            {"env2_attack", 0.010f}, {"env2_decay", 0.42f}, {"env2_sustain", 0.28f}, {"mod2_amt", 0.44f},
            {"fx_chorus_on", 1.0f}, {"fx_chorus_mix", 0.26f}, {"fx_delay_on", 0.0f}, {"fx_reverb_on", 0.0f}
        });
    // --- KEYS (5) ---
    pushPreset(list, Model_HyperTwin, "Keys", "Binaural Super-Wave Pad",
        "THE signature UDO Super Gemini sound: 20-voice 7-core FPGA Super-Saw orbiting 180 deg in true binaural stereo!",
        { "SUPER DET", "SSI2144", "L/R PHASE", "CHORUS" }, {
            {"poly_mode", 0.0f}, {"noise_on", 0.0f}, {"osca_wt", 0.0f}, {"osca_detune", 0.52f}, {"osca_wt_pos", 0.38f},
            {"osca_blend", 0.46f}, {"flt2_mode", 1.0f}, {"oscb_detune", 0.50f}, {"sub_direct", 1.0f},
            {"flt_cutoff", 2750.0f}, {"flt_res", 0.24f}, {"flt_drive", 0.28f}, {"flt2_cutoff", 95.0f},
            {"env1_attack", 0.14f}, {"env1_decay", 1.55f}, {"env1_sustain", 0.84f}, {"env1_release", 1.65f},
            {"env2_attack", 0.22f}, {"env2_decay", 1.80f}, {"env2_sustain", 0.44f}, {"mod2_amt", 0.48f},
            {"fx_chorus_on", 1.0f}, {"fx_chorus_mix", 0.38f}, {"fx_delay_on", 1.0f}, {"fx_delay_mix", 0.26f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.32f}
        });
    pushPreset(list, Model_HyperTwin, "Keys", "Bank B Organ Bell Keys",
        "Crystalline UDO Bank B W10 Organ Bell layered with warm analog Lower Layer pad & stackable Chorus I+II.",
        { "WAVE POS", "DUAL MIX", "SSI2144", "DELAY" }, {
            {"poly_mode", 0.0f}, {"noise_on", 1.0f}, {"osca_wt", 1.0f}, {"osca_detune", 0.34f}, {"osca_wt_pos", 0.46f},
            {"osca_blend", 0.42f}, {"flt2_mode", 1.0f}, {"sub_direct", 1.0f},
            {"flt_cutoff", 4200.0f}, {"flt_res", 0.18f}, {"flt_drive", 0.22f}, {"flt2_cutoff", 110.0f},
            {"env1_attack", 0.004f}, {"env1_decay", 1.45f}, {"env1_sustain", 0.32f}, {"env1_release", 1.10f},
            {"env2_attack", 0.006f}, {"env2_decay", 0.65f}, {"env2_sustain", 0.22f}, {"mod2_amt", 0.42f},
            {"fx_chorus_on", 1.0f}, {"fx_chorus_mix", 0.36f}, {"fx_delay_on", 1.0f}, {"fx_delay_mix", 0.26f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.34f}
        });
    pushPreset(list, Model_HyperTwin, "Keys", "Dual-Layer CS Brass Swell",
        "Vangelis-inspired UDO Super Gemini DUAL-layer polyphonic brass with expressive velocity & lush binaural shimmer.",
        { "DUAL MIX", "SSI2144", "DRIVE", "HALL" }, {
            {"poly_mode", 0.0f}, {"noise_on", 0.0f}, {"osca_wt", 0.0f}, {"osca_detune", 0.42f}, {"osca_blend", 0.50f},
            {"flt2_mode", 1.0f}, {"oscb_oct", -1.0f}, {"oscb_wt_pos", 0.52f}, {"sub_direct", 1.0f},
            {"flt_cutoff", 1850.0f}, {"flt_res", 0.22f}, {"flt_drive", 0.38f}, {"flt2_cutoff", 70.0f},
            {"env1_attack", 0.045f}, {"env1_decay", 1.25f}, {"env1_sustain", 0.84f}, {"env1_release", 1.15f},
            {"env2_attack", 0.085f}, {"env2_decay", 0.95f}, {"env2_sustain", 0.46f}, {"mod2_amt", 0.52f},
            {"fx_chorus_on", 1.0f}, {"fx_chorus_mix", 0.34f}, {"fx_delay_on", 1.0f}, {"fx_delay_mix", 0.22f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.36f}
        });
    pushPreset(list, Model_HyperTwin, "Keys", "Glass Vocal Choir W13",
        "Ethereal FPGA Bank B W13 Glass Choir floating through 2x-OS SSI2144 filter, binaural LFO orbit & reverb.",
        { "CHOIR", "SSI2144", "L/R PHASE", "HALL" }, {
            {"poly_mode", 0.0f}, {"noise_on", 1.0f}, {"osca_wt", 4.0f}, {"osca_detune", 0.44f}, {"osca_wt_pos", 0.50f},
            {"osca_blend", 0.48f}, {"flt2_mode", 1.0f}, {"oscb_detune", 0.54f}, {"sub_direct", 1.0f},
            {"flt_cutoff", 3200.0f}, {"flt_res", 0.20f}, {"flt_drive", 0.20f}, {"flt2_cutoff", 120.0f},
            {"env1_attack", 0.14f}, {"env1_decay", 1.65f}, {"env1_sustain", 0.86f}, {"env1_release", 1.65f},
            {"env2_attack", 0.20f}, {"env2_decay", 1.50f}, {"env2_sustain", 0.48f}, {"mod2_amt", 0.38f},
            {"fx_chorus_on", 1.0f}, {"fx_chorus_mix", 0.42f}, {"fx_delay_on", 1.0f}, {"fx_delay_mix", 0.24f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.40f}
        });
    pushPreset(list, Model_HyperTwin, "Keys", "Looping Harp Pluck Keys",
        "Signature UDO Super Gemini rhythmic ENV 2 Loop harp keys over Bank B W11 Harp Pluck + pure Sine Sub.",
        { "LOOP DEC", "SSI2144", "RES", "DELAY" }, {
            {"poly_mode", 0.0f}, {"noise_on", 1.0f}, {"osca_wt", 2.0f}, {"osca_detune", 0.32f}, {"osca_wt_pos", 0.52f},
            {"sub_on", 1.0f}, {"sub_shape", 0.0f}, {"sub_level", 0.38f}, {"sub_direct", 1.0f}, {"flt2_parallel", 1.0f},
            {"flt_cutoff", 1250.0f}, {"flt_res", 0.44f}, {"flt_drive", 0.30f}, {"flt2_cutoff", 80.0f},
            {"env1_attack", 0.005f}, {"env1_decay", 1.40f}, {"env1_sustain", 0.58f}, {"env1_release", 1.05f},
            {"env2_attack", 0.012f}, {"env2_decay", 0.24f}, {"env2_sustain", 0.08f}, {"mod2_amt", 0.68f},
            {"fx_chorus_on", 1.0f}, {"fx_chorus_mix", 0.28f}, {"fx_delay_on", 1.0f}, {"fx_delay_mix", 0.34f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.28f}
        });
    // --- LEAD (5) ---
    pushPreset(list, Model_HyperTwin, "Lead", "Ribbon Expressive Super Lead",
        "Soaring UDO Super Gemini mono/legato Super-Saw lead built for expressive 4-triangle ribbon glissando & vibrato.",
        { "SUPER DET", "SSI2144", "DRIVE", "DELAY" }, {
            {"poly_mode", 2.0f}, {"glide_time", 0.055f}, {"noise_on", 0.0f}, {"osca_wt", 0.0f}, {"osca_detune", 0.44f},
            {"osca_wt_pos", 0.42f}, {"osca_blend", 0.36f}, {"oscb_wt", 0.0f}, {"oscb_level", 0.52f}, {"sub_direct", 1.0f},
            {"flt_cutoff", 3100.0f}, {"flt_res", 0.28f}, {"flt_drive", 0.48f}, {"flt2_cutoff", 60.0f},
            {"env1_attack", 0.008f}, {"env1_decay", 0.65f}, {"env1_sustain", 0.86f}, {"env1_release", 0.45f},
            {"env2_attack", 0.014f}, {"env2_decay", 0.50f}, {"env2_sustain", 0.46f}, {"mod2_amt", 0.46f},
            {"fx_chorus_on", 1.0f}, {"fx_chorus_mix", 0.26f}, {"fx_delay_on", 1.0f}, {"fx_delay_mix", 0.26f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.28f}
        });
    pushPreset(list, Model_HyperTwin, "Lead", "Hard-Sync Binary Lead",
        "Searing modern hybrid hard-sync lead locking DDS 1 to DDS 2 with hot SSI2144 analog drive & stereo delay.",
        { "SYNC", "DDS2 TUNE", "SSI2144", "DELAY" }, {
            {"poly_mode", 2.0f}, {"glide_time", 0.045f}, {"noise_on", 0.0f}, {"osca_wt", 0.0f}, {"osca_warp_mode", 1.0f},
            {"osca_detune", 0.28f}, {"oscb_semi", 7.0f}, {"oscb_level", 0.58f}, {"sub_direct", 1.0f},
            {"flt_cutoff", 3400.0f}, {"flt_res", 0.32f}, {"flt_drive", 0.60f}, {"flt2_cutoff", 70.0f},
            {"env1_attack", 0.004f}, {"env1_decay", 0.58f}, {"env1_sustain", 0.84f}, {"env1_release", 0.36f},
            {"env2_attack", 0.008f}, {"env2_decay", 0.42f}, {"env2_sustain", 0.40f}, {"mod2_amt", 0.50f},
            {"fx_chorus_on", 1.0f}, {"fx_chorus_mix", 0.22f}, {"fx_delay_on", 1.0f}, {"fx_delay_mix", 0.24f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.24f}
        });
    pushPreset(list, Model_HyperTwin, "Lead", "LFO 1 HF Audio-Rate Solo",
        "Wild futuristic UDO Super Gemini audio-rate LFO 1 HF TRK FM lead with crystalline harmonics & binaural space.",
        { "HF FM", "SSI2144", "X-MOD", "DELAY" }, {
            {"poly_mode", 2.0f}, {"glide_time", 0.042f}, {"noise_on", 0.0f}, {"osca_wt", 2.0f}, {"osca_detune", 0.32f},
            {"osca_warp_amt", 0.34f}, {"lfo1_rate", 14.0f}, {"sub_direct", 1.0f},
            {"flt_cutoff", 3600.0f}, {"flt_res", 0.34f}, {"flt_drive", 0.44f}, {"flt2_cutoff", 85.0f},
            {"env1_attack", 0.006f}, {"env1_decay", 0.62f}, {"env1_sustain", 0.84f}, {"env1_release", 0.42f},
            {"env2_attack", 0.010f}, {"env2_decay", 0.46f}, {"env2_sustain", 0.42f}, {"mod2_amt", 0.44f},
            {"fx_chorus_on", 1.0f}, {"fx_chorus_mix", 0.28f}, {"fx_delay_on", 1.0f}, {"fx_delay_mix", 0.28f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.28f}
        });
    pushPreset(list, Model_HyperTwin, "Lead", "Ring-Mod Cyber Lead",
        "Cutting metallic UDO Super Gemini Ring Modulator solo over FPGA Bank B W15 Metallic FM & warm SSI2144.",
        { "RING MOD", "WAVE POS", "SSI2144", "DELAY" }, {
            {"poly_mode", 2.0f}, {"glide_time", 0.04f}, {"noise_on", 1.0f}, {"osca_wt", 6.0f}, {"osca_detune", 0.26f},
            {"oscb_semi", 7.0f}, {"flt2_on", 1.0f}, {"sub_direct", 1.0f},
            {"flt_cutoff", 3800.0f}, {"flt_res", 0.30f}, {"flt_drive", 0.46f}, {"flt2_cutoff", 80.0f},
            {"env1_attack", 0.005f}, {"env1_decay", 0.56f}, {"env1_sustain", 0.82f}, {"env1_release", 0.38f},
            {"env2_attack", 0.008f}, {"env2_decay", 0.40f}, {"env2_sustain", 0.38f}, {"mod2_amt", 0.48f},
            {"fx_delay_on", 1.0f}, {"fx_delay_mix", 0.26f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.26f}
        });
    pushPreset(list, Model_HyperTwin, "Lead", "Binaural Singing Flute Lead",
        "Silky organic UDO Super Gemini W4 Triangle/Sine lead floating in wide 180 deg stereo chorus and delay.",
        { "WAVE", "SSI2144", "L/R PHASE", "HALL" }, {
            {"poly_mode", 2.0f}, {"glide_time", 0.055f}, {"noise_on", 0.0f}, {"osca_wt", 3.0f}, {"osca_detune", 0.30f},
            {"osca_wt_pos", 0.34f}, {"oscb_detune", 0.50f}, {"sub_direct", 1.0f},
            {"flt_cutoff", 2900.0f}, {"flt_res", 0.20f}, {"flt_drive", 0.22f}, {"flt2_cutoff", 95.0f},
            {"env1_attack", 0.018f}, {"env1_decay", 0.72f}, {"env1_sustain", 0.86f}, {"env1_release", 0.52f},
            {"env2_attack", 0.024f}, {"env2_decay", 0.55f}, {"env2_sustain", 0.48f}, {"mod2_amt", 0.34f},
            {"fx_chorus_on", 1.0f}, {"fx_chorus_mix", 0.34f}, {"fx_delay_on", 1.0f}, {"fx_delay_mix", 0.26f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.34f}
        });

    // =========================================================================
    // 24. CLAV (1971 Hohner Clavinet D6 — Physical Steel-Wire + Mu-Tron III!)
    //     NOTE: Keep at least 1 rocker EQ switch (sub_on/oscb_on/flt2_on/flt2_parallel) ON!
    //     5 Bass + 5 Keys + 5 Lead
    // =========================================================================
    // --- BASS (5) ---
    pushPreset(list, Model_Clav, "Bass", "Stevie Funk Bass Pocket",
        "Tight muted Hohner Clavinet D6 bass riff (C+A Lower Pickup, Soft+Medium rockers, heavy Yarn Mute & Twin tube weight).",
        { "MUTE BAR", "TANGENT", "TWIN AMP", "BASS EQ" }, {
            {"poly_mode", 1.0f}, {"osca_wt", 0.0f}, {"osca_oct", -1.0f}, {"osca_wt_pos", 0.66f}, {"oscb_wt_pos", 0.44f},
            {"osca_detune", 0.54f}, {"sub_on", 0.0f}, {"oscb_on", 0.0f}, {"flt2_on", 1.0f}, {"flt2_parallel", 1.0f},
            {"flt_on", 0.0f}, {"flt_fat", 0.44f}, {"sub_level", 0.72f}, {"oscb_level", 0.42f}, {"noise_level", 0.44f},
            {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.30f}, {"fx_reverb_mix", 0.08f}
        });
    pushPreset(list, Model_Clav, "Bass", "Mu-Tron III Auto-Wah Bass",
        "Squishy 1974 Bootsy/Bernie Worrell Clavinet D6 bass driving the built-in Mu-Tron III Up-Sweep envelope filter!",
        { "WAH FREQ", "WAH PEAK", "WAH SENS", "MUTE" }, {
            {"poly_mode", 1.0f}, {"osca_wt", 2.0f}, {"osca_oct", -1.0f}, {"osca_wt_pos", 0.70f}, {"oscb_wt_pos", 0.52f},
            {"osca_detune", 0.42f}, {"sub_on", 0.0f}, {"oscb_on", 1.0f}, {"flt2_on", 1.0f}, {"flt2_parallel", 0.0f},
            {"flt_on", 1.0f}, {"sub_direct", 0.0f}, {"flt_cutoff", 420.0f}, {"flt_res", 0.66f}, {"flt_drive", 0.76f},
            {"flt_fat", 0.48f}, {"sub_level", 0.68f}, {"oscb_level", 0.52f}, {"noise_level", 0.48f},
            {"fx_reverb_on", 0.0f}
        });
    pushPreset(list, Model_Clav, "Bass", "Down-Sweep Funk Bass",
        "Deep liquid reverse-wah Clavinet D6 bass with Mu-Tron III Down-Sweep & warm Fender Twin low-end punch.",
        { "WAH FREQ", "PEAK", "TWIN AMP", "MUTE" }, {
            {"poly_mode", 1.0f}, {"osca_wt", 0.0f}, {"osca_oct", -1.0f}, {"osca_wt_pos", 0.62f}, {"oscb_wt_pos", 0.46f},
            {"osca_detune", 0.48f}, {"sub_on", 0.0f}, {"oscb_on", 0.0f}, {"flt2_on", 1.0f}, {"flt2_parallel", 1.0f},
            {"flt_on", 1.0f}, {"sub_direct", 1.0f}, {"flt_cutoff", 780.0f}, {"flt_res", 0.60f}, {"flt_drive", 0.72f},
            {"flt_fat", 0.46f}, {"sub_level", 0.74f}, {"oscb_level", 0.48f},
            {"fx_reverb_on", 0.0f}
        });
    pushPreset(list, Model_Clav, "Bass", "Headhunters Slap Wire Bass",
        "Herbie Hancock-era dry DI Clavinet D6 low-register bass: Both In-Phase (D+A), punchy steel wire & zero mud.",
        { "TWANG", "MUTE BAR", "BASS EQ", "TREBLE" }, {
            {"poly_mode", 1.0f}, {"osca_wt", 2.0f}, {"osca_oct", -1.0f}, {"osca_wt_pos", 0.74f}, {"oscb_wt_pos", 0.58f},
            {"osca_detune", 0.36f}, {"sub_on", 1.0f}, {"oscb_on", 0.0f}, {"flt2_on", 1.0f}, {"flt2_parallel", 0.0f},
            {"flt_on", 0.0f}, {"flt_fat", 0.28f}, {"sub_level", 0.66f}, {"oscb_level", 0.54f}, {"noise_level", 0.50f},
            {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.06f}
        });
    pushPreset(list, Model_Clav, "Bass", "Overdriven Rock Clav Bass",
        "Gritty Led Zeppelin / Bill Withers driven Clavinet bass pushing Fender Twin Reverb tubes into gritty growl.",
        { "TWIN DRV", "MUTE BAR", "BASS EQ", "SNAP" }, {
            {"poly_mode", 1.0f}, {"osca_wt", 2.0f}, {"osca_oct", -1.0f}, {"osca_wt_pos", 0.76f}, {"oscb_wt_pos", 0.54f},
            {"osca_detune", 0.38f}, {"sub_on", 0.0f}, {"oscb_on", 1.0f}, {"flt2_on", 1.0f}, {"flt2_parallel", 1.0f},
            {"flt_on", 0.0f}, {"flt_fat", 0.78f}, {"sub_level", 0.70f}, {"oscb_level", 0.56f}, {"noise_level", 0.52f},
            {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.38f}, {"fx_reverb_mix", 0.12f}
        });
    // --- KEYS (5) ---
    pushPreset(list, Model_Clav, "Keys", "1972 Superstition D+B",
        "THE immortal Stevie Wonder Clavinet D6 setup: Both Pickups Out-Of-Phase (D+B), Brilliant+Treble, Yarn Mute 36% & Twin!",
        { "MUTE BAR", "TANGENT", "TWIN AMP", "ANVIL" }, {
            {"poly_mode", 0.0f}, {"osca_wt", 3.0f}, {"osca_wt_pos", 0.64f}, {"oscb_wt_pos", 0.48f}, {"osca_detune", 0.36f},
            {"sub_on", 1.0f}, {"oscb_on", 1.0f}, {"flt2_on", 0.0f}, {"flt2_parallel", 0.0f},
            {"flt_on", 0.0f}, {"flt_fat", 0.34f}, {"sub_level", 0.54f}, {"oscb_level", 0.56f}, {"noise_level", 0.46f},
            {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.36f}, {"fx_reverb_mix", 0.12f}
        });
    pushPreset(list, Model_Clav, "Keys", "Higher Ground Mu-Tron",
        "Classic 1973 Stevie Wonder Higher Ground funk clav drenched in snappy Mu-Tron III Up-Sweep envelope filter!",
        { "WAH FREQ", "WAH PEAK", "WAH SENS", "TWIN" }, {
            {"poly_mode", 0.0f}, {"osca_wt", 3.0f}, {"osca_wt_pos", 0.68f}, {"oscb_wt_pos", 0.52f}, {"osca_detune", 0.32f},
            {"sub_on", 1.0f}, {"oscb_on", 1.0f}, {"flt2_on", 0.0f}, {"flt2_parallel", 0.0f},
            {"flt_on", 1.0f}, {"sub_direct", 0.0f}, {"flt_cutoff", 540.0f}, {"flt_res", 0.62f}, {"flt_drive", 0.72f},
            {"flt_fat", 0.38f}, {"sub_level", 0.52f}, {"oscb_level", 0.58f},
            {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.40f}, {"fx_reverb_mix", 0.14f}
        });
    pushPreset(list, Model_Clav, "Keys", "70s Phased Soul Clav",
        "Silky Small-Stone style phaser swirling over warm D+A In-Phase Clavinet D6 chords with Medium+Soft rockers.",
        { "PHASER", "MUTE BAR", "TWIN AMP", "ROOM" }, {
            {"poly_mode", 0.0f}, {"osca_wt", 2.0f}, {"osca_wt_pos", 0.56f}, {"oscb_wt_pos", 0.44f}, {"osca_detune", 0.24f},
            {"sub_on", 0.0f}, {"oscb_on", 1.0f}, {"flt2_on", 1.0f}, {"flt2_parallel", 0.0f},
            {"flt_on", 0.0f}, {"flt_fat", 0.36f}, {"sub_level", 0.58f}, {"oscb_level", 0.52f},
            {"fx_phaser_on", 1.0f}, {"fx_phaser_rate", 0.38f}, {"fx_phaser_depth", 0.64f}, {"fx_phaser_mix", 0.44f},
            {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.48f}, {"fx_reverb_mix", 0.18f}
        });
    pushPreset(list, Model_Clav, "Keys", "Open Harpsichord Baroque",
        "Zero-mute Hohner Clavinet D6 singing with full steel-wire sustain, crisp Upper Pickup (C+B) & chamber hall.",
        { "TANGENT", "TWANG", "TREBLE", "HALL" }, {
            {"poly_mode", 0.0f}, {"osca_wt", 1.0f}, {"osca_wt_pos", 0.72f}, {"oscb_wt_pos", 0.56f}, {"osca_detune", 0.04f},
            {"sub_on", 1.0f}, {"oscb_on", 1.0f}, {"flt2_on", 0.0f}, {"flt2_parallel", 0.0f},
            {"flt_on", 0.0f}, {"flt_fat", 0.14f}, {"sub_level", 0.46f}, {"oscb_level", 0.64f}, {"noise_level", 0.38f},
            {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.68f}, {"fx_reverb_mix", 0.26f}
        });
    pushPreset(list, Model_Clav, "Keys", "Dub Reggae Skank Clav",
        "Kingston roots-dub Clavinet skank chords with tight Yarn Mute, stereo tape delay echoes & spring-style verb.",
        { "MUTE BAR", "DELAY", "TWIN AMP", "REVERB" }, {
            {"poly_mode", 0.0f}, {"osca_wt", 3.0f}, {"osca_wt_pos", 0.66f}, {"oscb_wt_pos", 0.50f}, {"osca_detune", 0.52f},
            {"sub_on", 1.0f}, {"oscb_on", 0.0f}, {"flt2_on", 1.0f}, {"flt2_parallel", 0.0f},
            {"flt_on", 0.0f}, {"flt_fat", 0.42f}, {"sub_level", 0.52f}, {"oscb_level", 0.56f},
            {"fx_delay_on", 1.0f}, {"fx_delay_fb", 0.46f}, {"fx_delay_mix", 0.32f},
            {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.64f}, {"fx_reverb_mix", 0.24f}
        });
    // --- LEAD (5) ---
    pushPreset(list, Model_Clav, "Lead", "Trampled Under Foot Crunch",
        "Cranked 1975 rock Clavinet lead driving Fender Twin Reverb tubes hard for snarling guitar-like single-note riffs!",
        { "TWIN DRV", "TANGENT", "TWANG", "ROOM" }, {
            {"poly_mode", 0.0f}, {"osca_wt", 2.0f}, {"osca_wt_pos", 0.80f}, {"oscb_wt_pos", 0.60f}, {"osca_detune", 0.14f},
            {"sub_on", 1.0f}, {"oscb_on", 1.0f}, {"flt2_on", 1.0f}, {"flt2_parallel", 0.0f},
            {"flt_on", 0.0f}, {"flt_fat", 0.84f}, {"sub_level", 0.56f}, {"oscb_level", 0.64f}, {"noise_level", 0.52f},
            {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.44f}, {"fx_reverb_mix", 0.16f}
        });
    pushPreset(list, Model_Clav, "Lead", "Auto-Wah Funk Solo",
        "Expressive Clavinet D6 solo cutting through funk mixes with resonant Mu-Tron III Up-Sweep & tube warmth.",
        { "WAH FREQ", "PEAK", "TWIN DRV", "DELAY" }, {
            {"poly_mode", 0.0f}, {"osca_wt", 3.0f}, {"osca_wt_pos", 0.74f}, {"oscb_wt_pos", 0.56f}, {"osca_detune", 0.18f},
            {"sub_on", 1.0f}, {"oscb_on", 1.0f}, {"flt2_on", 0.0f}, {"flt2_parallel", 0.0f},
            {"flt_on", 1.0f}, {"sub_direct", 0.0f}, {"flt_cutoff", 620.0f}, {"flt_res", 0.68f}, {"flt_drive", 0.78f},
            {"flt_fat", 0.58f}, {"sub_level", 0.52f}, {"oscb_level", 0.62f},
            {"fx_delay_on", 1.0f}, {"fx_delay_mix", 0.18f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.16f}
        });
    pushPreset(list, Model_Clav, "Lead", "Phased Electric Sitar Lead",
        "Psychedelic late-70s Clavinet solo with high string stiffness twang, swirling phaser & cavernous stereo echo.",
        { "TWANG", "PHASER", "DELAY", "HALL" }, {
            {"poly_mode", 0.0f}, {"osca_wt", 3.0f}, {"osca_wt_pos", 0.76f}, {"oscb_wt_pos", 0.78f}, {"osca_detune", 0.08f},
            {"sub_on", 1.0f}, {"oscb_on", 1.0f}, {"flt2_on", 0.0f}, {"flt2_parallel", 0.0f},
            {"flt_on", 0.0f}, {"flt_fat", 0.44f}, {"sub_level", 0.46f}, {"oscb_level", 0.66f},
            {"fx_phaser_on", 1.0f}, {"fx_phaser_rate", 0.55f}, {"fx_phaser_depth", 0.70f}, {"fx_phaser_mix", 0.48f},
            {"fx_delay_on", 1.0f}, {"fx_delay_mix", 0.26f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.28f}
        });
    pushPreset(list, Model_Clav, "Lead", "Clean Tele Twang Lead",
        "Sparkling DI+Twin hybrid Clavinet D6 single-note lead with Upper Pickup bite & slapback studio echo.",
        { "TANGENT", "TWANG", "TWIN AMP", "SLAPBACK" }, {
            {"poly_mode", 0.0f}, {"osca_wt", 1.0f}, {"osca_wt_pos", 0.78f}, {"oscb_wt_pos", 0.62f}, {"osca_detune", 0.16f},
            {"sub_on", 1.0f}, {"oscb_on", 1.0f}, {"flt2_on", 0.0f}, {"flt2_parallel", 0.0f},
            {"flt_on", 0.0f}, {"flt_fat", 0.38f}, {"sub_level", 0.48f}, {"oscb_level", 0.62f},
            {"fx_delay_on", 1.0f}, {"fx_delay_time_l", 0.12f}, {"fx_delay_time_r", 0.14f}, {"fx_delay_fb", 0.18f}, {"fx_delay_mix", 0.22f},
            {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.42f}, {"fx_reverb_mix", 0.16f}
        });
    pushPreset(list, Model_Clav, "Lead", "Cosmic Stereo Chorus Clav",
        "Lush fusion-jazz Clavinet D6 solo with wide stereo chorus, warm Medium+Treble tone & smooth reverb.",
        { "CHORUS", "TANGENT", "TWIN AMP", "HALL" }, {
            {"poly_mode", 0.0f}, {"osca_wt", 2.0f}, {"osca_wt_pos", 0.68f}, {"oscb_wt_pos", 0.50f}, {"osca_detune", 0.12f},
            {"sub_on", 0.0f}, {"oscb_on", 1.0f}, {"flt2_on", 1.0f}, {"flt2_parallel", 0.0f},
            {"flt_on", 0.0f}, {"flt_fat", 0.46f}, {"sub_level", 0.54f}, {"oscb_level", 0.58f},
            {"fx_chorus_on", 1.0f}, {"fx_chorus_mix", 0.42f}, {"fx_delay_on", 1.0f}, {"fx_delay_mix", 0.20f},
            {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.66f}, {"fx_reverb_mix", 0.24f}
        });
}

} // namespace larus::preset_bank
