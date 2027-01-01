#pragma once
#include "PresetBankPart1.h"

namespace larus::preset_bank
{

inline void appendPart2(std::vector<PresetData>& list)
{
    // =========================================================================
    // 8. VIPER 20 (1978 Korg MS-20 — Korg35 / OTA13600 Dual Peak HPF+LPF + ESP Overdrive + Ring Mod)
    // =========================================================================
    // --- BASS (5) ---
    pushPreset(list, Model_Viper20, "Bass", "Da Funk 95 Acid Bass",
        "Iconic 1995 Daft Punk 'Da Funk' screaming Korg35 MS-20 resonant low-pass + ESP overdriven bass!",
        { "LPF CUT", "LPF PEAK", "ESP DRV", "HPF BUMP" }, {
            {"poly_mode", 1.0f}, {"glide_time", 0.055f}, {"osca_oct", -1.0f}, {"oscb_oct", -1.0f}, {"flt_mode", 0.0f},
            {"flt_cutoff", 520.0f}, {"flt_res", 0.64f}, {"flt2_cutoff", 62.0f}, {"flt2_res", 0.44f}, {"flt_drive", 0.62f},
            {"mod1_amt", 0.68f}, {"env1_attack", 0.002f}, {"env1_decay", 0.34f}, {"env1_sustain", 0.56f}, {"env1_release", 0.12f},
            {"env2_attack", 0.002f}, {"env2_decay", 0.22f}, {"env2_sustain", 0.10f}, {"fx_reverb_on", 0.0f}
        });
    pushPreset(list, Model_Viper20, "Bass", "HPF Self-Osc Sub Thump",
        "Classic Korg MS-20 trick: cranked HPF Peak tuned right at the fundamental for tectonic bass weight!",
        { "HPF FREQ", "HPF PEAK", "LPF CUT", "ESP DRV" }, {
            {"poly_mode", 1.0f}, {"osca_oct", -1.0f}, {"oscb_oct", -1.0f}, {"flt_mode", 0.0f},
            {"flt2_cutoff", 58.0f}, {"flt2_res", 0.78f}, {"flt_cutoff", 420.0f}, {"flt_res", 0.28f}, {"flt_drive", 0.42f},
            {"mod1_amt", 0.54f}, {"env1_attack", 0.002f}, {"env1_decay", 0.44f}, {"env1_sustain", 0.66f}, {"env1_release", 0.15f}, {"fx_reverb_on", 0.0f}
        });
    pushPreset(list, Model_Viper20, "Bass", "Flat Beat 99 Fuzz Bass",
        "Mr. Oizo / French-electro nasty ESP-cranked MS-20 clipped saw+square rubber bass.",
        { "ESP DRV", "LPF CUT", "PEAK", "GLIDE" }, {
            {"poly_mode", 1.0f}, {"glide_time", 0.065f}, {"osca_oct", -1.0f}, {"oscb_oct", -1.0f}, {"oscb_fine", 12.0f},
            {"flt_mode", 0.0f}, {"flt_cutoff", 580.0f}, {"flt_res", 0.52f}, {"flt_drive", 0.84f}, {"mod1_amt", 0.64f},
            {"env1_attack", 0.002f}, {"env1_decay", 0.30f}, {"env1_sustain", 0.52f}, {"env1_release", 0.12f}, {"fx_reverb_on", 0.0f}
        });
    pushPreset(list, Model_Viper20, "Bass", "Industrial Ring-Mod Bass",
        "Nasty Nine Inch Nails / EBM MS-20 VCO-2 Ring Modulator + screaming Korg35 metallic bass.",
        { "RING MOD", "LPF CUT", "ESP DRV", "PEAK" }, {
            {"poly_mode", 1.0f}, {"osca_oct", -1.0f}, {"oscb_oct", -1.0f}, {"oscb_wt_pos", 0.92f}, {"oscb_semi", 7.0f},
            {"flt_mode", 0.0f}, {"flt_cutoff", 680.0f}, {"flt_res", 0.58f}, {"flt_drive", 0.72f}, {"mod1_amt", 0.60f},
            {"env1_attack", 0.002f}, {"env1_decay", 0.34f}, {"env1_sustain", 0.54f}, {"env1_release", 0.12f}, {"fx_reverb_on", 0.0f}
        });
    pushPreset(list, Model_Viper20, "Bass", "OTA Rev2 Smooth Analog Bass",
        "Cleaner, deeper 1980 MS-20 Rev 2 LM13600 OTA filter punchy studio synth bass.",
        { "LPF CUT", "OTA PEAK", "ENV", "HPF" }, {
            {"poly_mode", 1.0f}, {"osca_oct", -1.0f}, {"oscb_oct", -1.0f}, {"flt_mode", 1.0f},
            {"flt_cutoff", 480.0f}, {"flt_res", 0.34f}, {"flt_drive", 0.28f}, {"mod1_amt", 0.62f},
            {"env1_attack", 0.002f}, {"env1_decay", 0.34f}, {"env1_sustain", 0.52f}, {"env1_release", 0.13f}, {"fx_reverb_on", 0.0f}
        });
    // --- KEYS (5) ---
    pushPreset(list, Model_Viper20, "Keys", "Dusty Lo-Fi MS-20 Keys",
        "Warm, gritty Korg35 band-shaped indie/lo-fi analog keys with subtle ESP saturation.",
        { "LPF CUT", "HPF CUT", "ESP DRV", "ROOM" }, {
            {"poly_mode", 0.0f}, {"flt_mode", 0.0f}, {"vintage_drift", 0.38f},
            {"flt2_cutoff", 160.0f}, {"flt2_res", 0.24f}, {"flt_cutoff", 1650.0f}, {"flt_res", 0.28f}, {"flt_drive", 0.32f}, {"mod1_amt", 0.40f},
            {"env1_attack", 0.010f}, {"env1_decay", 1.10f}, {"env1_sustain", 0.44f}, {"env1_release", 0.55f},
            {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.70f}, {"fx_reverb_mix", 0.26f}
        });
    pushPreset(list, Model_Viper20, "Keys", "Ring-Mod Metallic Clavi",
        "Percussive MS-20 VCO-2 Ring-Mod metallic harpsichord/clavi keys with edgy Korg35 bite.",
        { "RING", "LPF CUT", "DECAY", "ECHO" }, {
            {"poly_mode", 0.0f}, {"oscb_wt_pos", 0.92f}, {"oscb_semi", 12.0f}, {"flt_cutoff", 2600.0f}, {"flt_res", 0.32f}, {"mod1_amt", 0.50f},
            {"env1_attack", 0.003f}, {"env1_decay", 0.85f}, {"env1_sustain", 0.18f}, {"env1_release", 0.45f},
            {"fx_delay_on", 1.0f}, {"fx_delay_mix", 0.20f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.22f}
        });
    pushPreset(list, Model_Viper20, "Keys", "Dual-Peak Nasal Organ",
        "Expressive MS-20 formant-like HPF+LPF dual-resonant vintage combo organ.",
        { "HPF PEAK", "LPF PEAK", "DRIVE", "ROOM" }, {
            {"poly_mode", 0.0f}, {"oscb_oct", 1.0f}, {"flt2_cutoff", 340.0f}, {"flt2_res", 0.56f},
            {"flt_cutoff", 2400.0f}, {"flt_res", 0.44f}, {"flt_drive", 0.36f},
            {"env1_attack", 0.010f}, {"env1_decay", 0.45f}, {"env1_sustain", 0.88f}, {"env1_release", 0.34f},
            {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.68f}, {"fx_reverb_mix", 0.24f}
        });
    pushPreset(list, Model_Viper20, "Keys", "Post-Punk Dark Pad Keys",
        "Brooding 1980 Joy Division / Cure atmospheric Korg MS-20 moody analog pad.",
        { "LPF CUT", "HPF", "CHORUS", "HALL" }, {
            {"poly_mode", 0.0f}, {"oscb_fine", 11.0f}, {"flt2_cutoff", 140.0f}, {"flt_cutoff", 1350.0f}, {"flt_res", 0.32f}, {"mod1_amt", 0.34f},
            {"env1_attack", 0.20f}, {"env1_decay", 1.40f}, {"env1_sustain", 0.84f}, {"env1_release", 1.25f},
            {"fx_chorus_on", 1.0f}, {"fx_chorus_mix", 0.32f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.86f}, {"fx_reverb_mix", 0.34f}
        });
    pushPreset(list, Model_Viper20, "Keys", "Filtered Electro Stab Keys",
        "Sharp, gritty MS-20 high-resonance filtered techno/electro chord stabs with dub delay.",
        { "LPF CUT", "PEAK", "ESP DRV", "DELAY" }, {
            {"poly_mode", 0.0f}, {"flt_mode", 0.0f}, {"flt_cutoff", 1150.0f}, {"flt_res", 0.52f}, {"flt_drive", 0.48f}, {"mod1_amt", 0.62f},
            {"env1_attack", 0.003f}, {"env1_decay", 0.42f}, {"env1_sustain", 0.24f}, {"env1_release", 0.28f},
            {"fx_delay_on", 1.0f}, {"fx_delay_fb", 0.46f}, {"fx_delay_mix", 0.28f}
        });
    // --- LEAD (5) ---
    pushPreset(list, Model_Viper20, "Lead", "Korg35 Screaming Lead",
        "Unmistakable 1978 Korg MS-20 Korg35 diode-clipped screaming resonant mono solo lead!",
        { "LPF CUT", "PEAK", "ESP DRV", "GLIDE" }, {
            {"poly_mode", 1.0f}, {"glide_time", 0.065f}, {"flt_mode", 0.0f}, {"flt_cutoff", 2200.0f}, {"flt_res", 0.72f},
            {"flt_drive", 0.64f}, {"mod1_amt", 0.52f}, {"env1_attack", 0.004f}, {"env1_decay", 0.55f}, {"env1_sustain", 0.84f}, {"env1_release", 0.24f},
            {"fx_delay_on", 1.0f}, {"fx_delay_mix", 0.22f}
        });
    pushPreset(list, Model_Viper20, "Lead", "ESP Fuzz Guitar Lead",
        "Searing MS-20 External Signal Processor overdrive fuzz solo built to tear through rock mixes.",
        { "ESP DRV", "LPF CUT", "HPF", "ECHO" }, {
            {"poly_mode", 1.0f}, {"glide_time", 0.055f}, {"oscb_semi", 12.0f}, {"flt_cutoff", 3200.0f}, {"flt_res", 0.36f}, {"flt_drive", 0.90f},
            {"env1_attack", 0.004f}, {"env1_decay", 0.50f}, {"env1_sustain", 0.86f}, {"env1_release", 0.24f},
            {"fx_delay_on", 1.0f}, {"fx_delay_mix", 0.24f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.20f}
        });
    pushPreset(list, Model_Viper20, "Lead", "High-Res Nasal Acid Lead",
        "Dual-peak HPF+LPF singing acid vocal lead with dramatic legato glide.",
        { "HPF PEAK", "LPF CUT", "GLIDE", "DELAY" }, {
            {"poly_mode", 2.0f}, {"glide_time", 0.085f}, {"flt2_cutoff", 420.0f}, {"flt2_res", 0.66f},
            {"flt_cutoff", 1850.0f}, {"flt_res", 0.66f}, {"flt_drive", 0.48f}, {"mod1_amt", 0.48f},
            {"env1_attack", 0.005f}, {"env1_decay", 0.55f}, {"env1_sustain", 0.82f}, {"env1_release", 0.26f},
            {"fx_delay_on", 1.0f}, {"fx_delay_mix", 0.24f}
        });
    pushPreset(list, Model_Viper20, "Lead", "Cyber Siren Glide Lead",
        "Futuristic Cyberpunk Korg MS-20 resonant whistle+saw portamento siren lead.",
        { "LPF CUT", "PEAK", "GLIDE", "HALL" }, {
            {"poly_mode", 2.0f}, {"glide_time", 0.12f}, {"flt_cutoff", 1750.0f}, {"flt_res", 0.78f}, {"flt_drive", 0.44f},
            {"env1_attack", 0.015f}, {"env1_decay", 0.70f}, {"env1_sustain", 0.86f}, {"env1_release", 0.42f},
            {"fx_delay_on", 1.0f}, {"fx_delay_mix", 0.28f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.30f}
        });
    pushPreset(list, Model_Viper20, "Lead", "Ring-Mod Experimental Lead",
        "Wild Korg MS-20 Ring-Modulated sci-fi solo with biting Korg35 resonant sweep.",
        { "RING MOD", "LPF CUT", "ESP DRV", "ECHO" }, {
            {"poly_mode", 1.0f}, {"glide_time", 0.05f}, {"oscb_wt_pos", 0.92f}, {"oscb_semi", 7.0f},
            {"flt_cutoff", 2600.0f}, {"flt_res", 0.56f}, {"flt_drive", 0.58f}, {"mod1_amt", 0.50f},
            {"env1_attack", 0.004f}, {"env1_decay", 0.48f}, {"env1_sustain", 0.76f}, {"env1_release", 0.28f},
            {"fx_delay_on", 1.0f}, {"fx_delay_mix", 0.26f}
        });

    // =========================================================================
    // 9. ACIDLINE 303 (1981 Roland TB-303)
    // =========================================================================
    // --- BASS (5) ---
    pushPreset(list, Model_Acidline303, "Bass", "Phuture 87 Acid Squelch",
        "The birth of Acid House: 1987 Phuture 'Acid Tracks' 18dB diode-ladder squelching sawtooth 303!",
        { "CUTOFF", "RES", "ENV MOD", "ACCENT" }, {
            {"poly_mode", 1.0f}, {"osca_oct", -1.0f}, {"osca_wt_pos", 0.45f}, {"flt_cutoff", 360.0f}, {"flt_res", 0.74f},
            {"mod1_amt", 0.82f}, {"flt_drive", 0.38f}, {"env2_decay", 0.24f}, {"fx_dist_on", 0.0f}, {"fx_reverb_on", 0.0f}
        });
    pushPreset(list, Model_Acidline303, "Bass", "Hollow Square 303 Bass",
        "Iconic Roland TB-303 asymmetric hollow square wave classic Detroit techno & Chicago house bass.",
        { "CUTOFF", "RES", "ENV MOD", "DECAY" }, {
            {"poly_mode", 1.0f}, {"osca_oct", -1.0f}, {"osca_wt_pos", 0.92f}, {"flt_cutoff", 380.0f}, {"flt_res", 0.62f},
            {"mod1_amt", 0.74f}, {"flt_drive", 0.30f}, {"env2_decay", 0.26f}, {"fx_dist_on", 0.0f}, {"fx_reverb_on", 0.0f}
        });
    pushPreset(list, Model_Acidline303, "Bass", "Hardfloor Overdriven Acid",
        "Cranked 1992 German rave TB-303 pushed through screaming analog overdrive for maximum squelch!",
        { "DRIVE", "CUTOFF", "RES", "ENV MOD" }, {
            {"poly_mode", 1.0f}, {"osca_oct", -1.0f}, {"osca_wt_pos", 0.45f}, {"flt_cutoff", 420.0f}, {"flt_res", 0.78f},
            {"mod1_amt", 0.86f}, {"flt_drive", 0.82f}, {"env2_decay", 0.28f},
            {"fx_dist_on", 1.0f}, {"fx_dist_drive", 0.44f}, {"fx_dist_mix", 0.42f}, {"fx_reverb_on", 0.0f}
        });
    pushPreset(list, Model_Acidline303, "Bass", "Liquid Deep Acid Sub",
        "Hypnotic, rounded low-cutoff TB-303 square bass for deep minimal house & dub techno.",
        { "CUTOFF", "RES", "DECAY", "WARMTH" }, {
            {"poly_mode", 1.0f}, {"osca_oct", -1.0f}, {"osca_wt_pos", 0.92f}, {"flt_cutoff", 260.0f}, {"flt_res", 0.48f},
            {"mod1_amt", 0.54f}, {"flt_drive", 0.22f}, {"env2_decay", 0.32f}, {"fx_dist_on", 0.0f}, {"fx_reverb_on", 0.0f}
        });
    pushPreset(list, Model_Acidline303, "Bass", "Rubber Minimal 303 Bass",
        "Tight, snappy ultra-short decay Roland TB-303 rubbery percussive bassline.",
        { "CUTOFF", "DECAY", "RES", "ACCENT" }, {
            {"poly_mode", 1.0f}, {"osca_oct", -1.0f}, {"osca_wt_pos", 0.45f}, {"flt_cutoff", 320.0f}, {"flt_res", 0.68f},
            {"mod1_amt", 0.78f}, {"flt_drive", 0.34f}, {"env1_decay", 0.24f}, {"env2_decay", 0.14f}, {"fx_reverb_on", 0.0f}
        });
    // --- KEYS (5) ---
    pushPreset(list, Model_Acidline303, "Keys", "303 Acid Chord Stabs",
        "Polyphonic TB-303 diode-ladder acid house chord stabs with stereo dub echo!",
        { "CUTOFF", "RES", "ENV MOD", "DELAY" }, {
            {"poly_mode", 0.0f}, {"osca_oct", 0.0f}, {"osca_wt_pos", 0.0f}, {"flt_cutoff", 360.0f}, {"flt_res", 0.34f},
            {"mod1_amt", 0.32f}, {"mod2_amt", 0.12f}, {"flt_drive", 0.10f}, {"env1_attack", 0.012f}, {"env1_decay", 0.42f}, {"env1_sustain", 0.22f}, {"env2_decay", 0.24f},
            {"fx_delay_on", 1.0f}, {"fx_delay_fb", 0.44f}, {"fx_delay_mix", 0.26f}
        });
    pushPreset(list, Model_Acidline303, "Keys", "Warm Diode-Ladder Keys",
        "Surprisingly silky polyphonic TB-303 Q26 hollow-square keys bathed in warm stereo chorus & hall.",
        { "CUTOFF", "CHORUS", "DECAY", "HALL" }, {
            {"poly_mode", 0.0f}, {"osca_oct", 0.0f}, {"osca_wt_pos", 1.0f}, {"flt_cutoff", 540.0f}, {"flt_res", 0.22f},
            {"mod1_amt", 0.26f}, {"mod2_amt", 0.10f}, {"flt_drive", 0.10f}, {"env1_attack", 0.012f}, {"env1_decay", 0.95f}, {"env1_sustain", 0.38f}, {"env1_release", 0.55f},
            {"fx_chorus_on", 1.0f}, {"fx_chorus_mix", 0.32f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.28f}
        });
    pushPreset(list, Model_Acidline303, "Keys", "Dub Techno 303 Chords",
        "Deep Berlin dub-techno diode-filtered chords with dark feedback delay & spacious hall.",
        { "CUTOFF", "RES", "ECHO", "HALL" }, {
            {"poly_mode", 0.0f}, {"osca_oct", 0.0f}, {"osca_wt_pos", 0.0f}, {"flt_cutoff", 340.0f}, {"flt_res", 0.36f},
            {"mod1_amt", 0.34f}, {"mod2_amt", 0.12f}, {"flt_drive", 0.10f}, {"env1_attack", 0.012f}, {"env1_decay", 0.38f}, {"env1_sustain", 0.18f}, {"env1_release", 0.38f},
            {"fx_delay_on", 1.0f}, {"fx_delay_fb", 0.54f}, {"fx_delay_mix", 0.32f},
            {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.84f}, {"fx_reverb_mix", 0.30f}
        });
    pushPreset(list, Model_Acidline303, "Keys", "Liquid Acid Pluck Keys",
        "Sparkling high-resonance TB-303 Q26 square plucked electric keys with bubbling diode chirp.",
        { "CUTOFF", "RES", "DECAY", "SPACE" }, {
            {"poly_mode", 0.0f}, {"osca_oct", 0.0f}, {"osca_wt_pos", 1.0f}, {"flt_cutoff", 480.0f}, {"flt_res", 0.38f},
            {"mod1_amt", 0.32f}, {"mod2_amt", 0.12f}, {"flt_drive", 0.10f}, {"env1_attack", 0.012f}, {"env1_decay", 0.55f}, {"env1_sustain", 0.16f}, {"env2_decay", 0.20f},
            {"fx_delay_on", 1.0f}, {"fx_delay_mix", 0.24f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.22f}
        });
    pushPreset(list, Model_Acidline303, "Keys", "Lo-Fi Square Pad Keys",
        "Dreamy, mellow polyphonic TB-303 Q26 hollow-square ambient pad with lush chorus & reverb.",
        { "CUTOFF", "CHORUS", "ATTACK", "HALL" }, {
            {"poly_mode", 0.0f}, {"osca_oct", 0.0f}, {"osca_wt_pos", 1.0f}, {"flt_cutoff", 520.0f}, {"flt_res", 0.22f},
            {"mod1_amt", 0.22f}, {"mod2_amt", 0.10f}, {"flt_drive", 0.08f}, {"env1_attack", 0.14f}, {"env1_decay", 1.20f}, {"env1_sustain", 0.80f}, {"env1_release", 1.20f},
            {"fx_chorus_on", 1.0f}, {"fx_chorus_mix", 0.38f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.86f}, {"fx_reverb_mix", 0.34f}
        });
    // --- LEAD (5) ---
    pushPreset(list, Model_Acidline303, "Lead", "Screaming 303 Acid Lead",
        "Classic 1990s rave & Goa psytrance screaming high-resonance TB-303 solo lead with glide!",
        { "CUTOFF", "RES", "DRIVE", "DELAY" }, {
            {"poly_mode", 2.0f}, {"glide_time", 0.065f}, {"osca_oct", 0.0f}, {"osca_wt_pos", 0.45f}, {"flt_cutoff", 950.0f}, {"flt_res", 0.82f},
            {"mod1_amt", 0.82f}, {"flt_drive", 0.68f}, {"env1_sustain", 0.72f}, {"env2_decay", 0.30f},
            {"fx_delay_on", 1.0f}, {"fx_delay_mix", 0.26f}
        });
    pushPreset(list, Model_Acidline303, "Lead", "Psytrance Slide Lead",
        "Hypnotic liquid-glide TB-303 sawtooth trance lead with fast snapping diode resonance.",
        { "CUTOFF", "RES", "GLIDE", "ECHO" }, {
            {"poly_mode", 2.0f}, {"glide_time", 0.08f}, {"osca_oct", 0.0f}, {"osca_wt_pos", 0.45f}, {"flt_cutoff", 780.0f}, {"flt_res", 0.76f},
            {"mod1_amt", 0.86f}, {"flt_drive", 0.54f}, {"env1_sustain", 0.68f}, {"env2_decay", 0.20f},
            {"fx_delay_on", 1.0f}, {"fx_delay_fb", 0.48f}, {"fx_delay_mix", 0.28f}
        });
    pushPreset(list, Model_Acidline303, "Lead", "Distorted Rave Acid Lead",
        "Fierce Prodigy / Chemical Brothers overdriven TB-303 distortion-pedal screamer lead.",
        { "DIST", "CUTOFF", "RES", "ACCENT" }, {
            {"poly_mode", 1.0f}, {"glide_time", 0.055f}, {"osca_oct", 0.0f}, {"osca_wt_pos", 0.45f}, {"flt_cutoff", 1100.0f}, {"flt_res", 0.78f},
            {"mod1_amt", 0.78f}, {"flt_drive", 0.90f}, {"env1_sustain", 0.76f},
            {"fx_dist_on", 1.0f}, {"fx_dist_drive", 0.52f}, {"fx_dist_mix", 0.48f}, {"fx_delay_on", 1.0f}, {"fx_delay_mix", 0.20f}
        });
    pushPreset(list, Model_Acidline303, "Lead", "High-Octave Bubbling Lead",
        "Playful, squelchy +1 octave hollow-square TB-303 acid lead dancing over stereo delay.",
        { "CUTOFF", "RES", "ENV MOD", "DELAY" }, {
            {"poly_mode", 1.0f}, {"glide_time", 0.05f}, {"osca_oct", 1.0f}, {"osca_wt_pos", 0.92f}, {"flt_cutoff", 850.0f}, {"flt_res", 0.74f},
            {"mod1_amt", 0.80f}, {"flt_drive", 0.40f}, {"env1_sustain", 0.60f}, {"env2_decay", 0.22f},
            {"fx_delay_on", 1.0f}, {"fx_delay_mix", 0.26f}
        });
    pushPreset(list, Model_Acidline303, "Lead", "Diode Whistle Acid Solo",
        "Singing near-self-oscillating TB-303 legato solo with glassy resonant whistle harmonics.",
        { "CUTOFF", "WHISTLE", "GLIDE", "HALL" }, {
            {"poly_mode", 2.0f}, {"glide_time", 0.095f}, {"osca_oct", 0.0f}, {"osca_wt_pos", 0.92f}, {"flt_cutoff", 1450.0f}, {"flt_res", 0.84f},
            {"mod1_amt", 0.56f}, {"flt_drive", 0.34f}, {"env1_sustain", 0.82f},
            {"fx_delay_on", 1.0f}, {"fx_delay_mix", 0.22f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.24f}
        });

    // =========================================================================
    // 10. PULSE 101 (1982 Roland SH-101)
    // =========================================================================
    // --- BASS (5) ---
    pushPreset(list, Model_Pulse101, "Bass", "SH-101 Sub-2 Oct Electro Bass",
        "Legendary 1982 Roland SH-101 CEM3340 Saw + Pulse + -2 Oct Sub-Oscillator chest-rattling electro bass!",
        { "CUTOFF", "SUB -2", "ENV", "RES" }, {
            {"poly_mode", 1.0f}, {"osca_oct", -1.0f}, {"sub_on", 1.0f}, {"sub_oct", -2.0f}, {"sub_level", 0.72f},
            {"flt_cutoff", 480.0f}, {"flt_res", 0.24f}, {"mod1_amt", 0.66f},
            {"env1_attack", 0.002f}, {"env1_decay", 0.32f}, {"env1_sustain", 0.48f}, {"env1_release", 0.11f}, {"fx_reverb_on", 0.0f}
        });
    pushPreset(list, Model_Pulse101, "Bass", "Boards of Canada Warm Bass",
        "Warm, slightly drifted analog SH-101 pulse + -1 oct sub bass drenched in nostalgic analog character.",
        { "CUTOFF", "DRIFT", "SUB", "WARMTH" }, {
            {"poly_mode", 1.0f}, {"osca_oct", -1.0f}, {"vintage_drift", 0.38f}, {"sub_on", 1.0f}, {"sub_oct", -1.0f}, {"sub_level", 0.64f},
            {"flt_cutoff", 420.0f}, {"flt_res", 0.22f}, {"mod1_amt", 0.52f},
            {"env1_attack", 0.004f}, {"env1_decay", 0.44f}, {"env1_sustain", 0.62f}, {"env1_release", 0.16f}, {"fx_reverb_on", 0.0f}
        });
    pushPreset(list, Model_Pulse101, "Bass", "80s Freestyle Snappy Bass",
        "Razor-snappy 1984 Miami freestyle & electro-funk Roland SH-101 percussive bassline.",
        { "CUTOFF", "SNAP", "SUB", "RES" }, {
            {"poly_mode", 1.0f}, {"osca_oct", -1.0f}, {"sub_on", 1.0f}, {"sub_level", 0.60f},
            {"flt_cutoff", 520.0f}, {"flt_res", 0.32f}, {"mod1_amt", 0.72f},
            {"env1_attack", 0.001f}, {"env1_decay", 0.24f}, {"env1_sustain", 0.32f}, {"env1_release", 0.09f}, {"fx_reverb_on", 0.0f}
        });
    pushPreset(list, Model_Pulse101, "Bass", "Aphex Acid 101 Rubber Bass",
        "Squelchy, rubbery Richard D. James style high-resonance IR3109 Roland SH-101 acid bass.",
        { "CUTOFF", "RES", "ENV", "GLIDE" }, {
            {"poly_mode", 2.0f}, {"glide_time", 0.055f}, {"osca_oct", -1.0f}, {"sub_on", 1.0f}, {"sub_level", 0.54f},
            {"flt_cutoff", 460.0f}, {"flt_res", 0.66f}, {"mod1_amt", 0.76f},
            {"env1_attack", 0.002f}, {"env1_decay", 0.30f}, {"env1_sustain", 0.46f}, {"env1_release", 0.11f}, {"fx_reverb_on", 0.0f}
        });
    pushPreset(list, Model_Pulse101, "Bass", "Tight Funky PWM Bass",
        "Animated pulse-width modulated SH-101 bass with punchy sub-oscillator foundation.",
        { "PWM", "CUTOFF", "SUB", "ENV" }, {
            {"poly_mode", 1.0f}, {"osca_oct", -1.0f}, {"osca_wt_pos", 0.30f}, {"osca_warp_amt", 0.52f}, {"sub_on", 1.0f}, {"sub_level", 0.64f},
            {"flt_cutoff", 540.0f}, {"flt_res", 0.26f}, {"mod1_amt", 0.64f},
            {"env1_attack", 0.002f}, {"env1_decay", 0.32f}, {"env1_sustain", 0.48f}, {"env1_release", 0.11f}, {"fx_reverb_on", 0.0f}
        });
    // --- KEYS (5) ---
    pushPreset(list, Model_Pulse101, "Keys", "Warm Tape Lo-Fi 101 Keys",
        "Dreamy BoC-style polyphonic SH-101 warm filtered keys with gentle VHS flutter & room tail.",
        { "CUTOFF", "VHS", "SUB", "HALL" }, {
            {"poly_mode", 0.0f}, {"vintage_drift", 0.42f}, {"sub_on", 1.0f}, {"sub_level", 0.32f},
            {"flt_cutoff", 1450.0f}, {"flt_res", 0.18f}, {"mod1_amt", 0.38f},
            {"env1_attack", 0.012f}, {"env1_decay", 1.15f}, {"env1_sustain", 0.42f}, {"env1_release", 0.65f},
            {"fx_vhs_on", 1.0f}, {"fx_vhs_wow", 0.38f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.26f}
        });
    pushPreset(list, Model_Pulse101, "Keys", "Classic 80s 101 Poly Stabs",
        "Crisp, punchy Roland SH-101 saw+pulse polyphonic electro/house chord stabs.",
        { "CUTOFF", "ENV", "CHORUS", "DELAY" }, {
            {"poly_mode", 0.0f}, {"sub_on", 1.0f}, {"sub_level", 0.28f}, {"flt_cutoff", 1250.0f}, {"flt_res", 0.28f}, {"mod1_amt", 0.64f},
            {"env1_attack", 0.002f}, {"env1_decay", 0.38f}, {"env1_sustain", 0.22f}, {"env1_release", 0.24f},
            {"fx_chorus_on", 1.0f}, {"fx_chorus_mix", 0.26f}, {"fx_delay_on", 1.0f}, {"fx_delay_mix", 0.22f}
        });
    pushPreset(list, Model_Pulse101, "Keys", "Hollow Square Organ Keys",
        "Clean 1980s synthpop hollow square + sub-oscillator combo organ with chorus shimmer.",
        { "CUTOFF", "SUB", "CHORUS", "ROOM" }, {
            {"poly_mode", 0.0f}, {"osca_wt_pos", 0.50f}, {"sub_on", 1.0f}, {"sub_level", 0.48f},
            {"flt_cutoff", 2800.0f}, {"flt_res", 0.12f}, {"mod1_amt", 0.20f},
            {"env1_attack", 0.008f}, {"env1_decay", 0.45f}, {"env1_sustain", 0.88f}, {"env1_release", 0.32f},
            {"fx_chorus_on", 1.0f}, {"fx_chorus_mix", 0.30f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.22f}
        });
    pushPreset(list, Model_Pulse101, "Keys", "Dreamy Chorus 101 Pad",
        "Lush, wide PWM SH-101 sustained pad softened by IR3109 24dB filter & cavernous hall.",
        { "CUTOFF", "PWM", "CHORUS", "HALL" }, {
            {"poly_mode", 0.0f}, {"osca_warp_amt", 0.52f}, {"sub_on", 1.0f}, {"sub_level", 0.28f},
            {"flt_cutoff", 1550.0f}, {"flt_res", 0.18f}, {"mod1_amt", 0.36f},
            {"env1_attack", 0.22f}, {"env1_decay", 1.40f}, {"env1_sustain", 0.84f}, {"env1_release", 1.35f},
            {"fx_chorus_on", 1.0f}, {"fx_chorus_mix", 0.38f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.86f}, {"fx_reverb_mix", 0.32f}
        });
    pushPreset(list, Model_Pulse101, "Keys", "Soft Vintage Bell Keys",
        "Sweet, nostalgic SH-101 self-oscillation-tinted bell keys with gentle delay echo.",
        { "CUTOFF", "BELL RES", "DECAY", "DELAY" }, {
            {"poly_mode", 0.0f}, {"flt_cutoff", 1950.0f}, {"flt_res", 0.58f}, {"mod1_amt", 0.46f},
            {"env1_attack", 0.003f}, {"env1_decay", 1.10f}, {"env1_sustain", 0.16f}, {"env1_release", 0.62f},
            {"fx_delay_on", 1.0f}, {"fx_delay_mix", 0.24f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.24f}
        });
    // --- LEAD (5) ---
    pushPreset(list, Model_Pulse101, "Lead", "Keytar Funk Solo Lead",
        "Iconic 1983 strap-on Roland SH-101 Mod-Grip funk solo lead with snappy sub punch & glide!",
        { "CUTOFF", "GLIDE", "SUB", "ECHO" }, {
            {"poly_mode", 2.0f}, {"glide_time", 0.065f}, {"sub_on", 1.0f}, {"sub_level", 0.42f},
            {"flt_cutoff", 2800.0f}, {"flt_res", 0.26f}, {"mod1_amt", 0.44f},
            {"env1_attack", 0.004f}, {"env1_decay", 0.50f}, {"env1_sustain", 0.82f}, {"env1_release", 0.24f},
            {"fx_delay_on", 1.0f}, {"fx_delay_mix", 0.20f}
        });
    pushPreset(list, Model_Pulse101, "Lead", "PWM Singing Retro Lead",
        "Lush animated pulse-width SH-101 solo lead with silky chorus & smooth legato portamento.",
        { "PWM", "CUTOFF", "GLIDE", "CHORUS" }, {
            {"poly_mode", 2.0f}, {"glide_time", 0.08f}, {"osca_warp_amt", 0.64f}, {"flt_cutoff", 3200.0f}, {"flt_res", 0.24f},
            {"env1_attack", 0.006f}, {"env1_decay", 0.55f}, {"env1_sustain", 0.84f}, {"env1_release", 0.30f},
            {"fx_chorus_on", 1.0f}, {"fx_chorus_mix", 0.28f}, {"fx_delay_on", 1.0f}, {"fx_delay_mix", 0.22f}
        });
    pushPreset(list, Model_Pulse101, "Lead", "Square-Sub Chiptune Lead",
        "Crisp, nostalgic square+sub SH-101 arcade melody lead with bright open filter.",
        { "CUTOFF", "SUB", "PW", "DELAY" }, {
            {"poly_mode", 1.0f}, {"osca_wt_pos", 0.25f}, {"sub_on", 1.0f}, {"sub_level", 0.46f},
            {"flt_cutoff", 6200.0f}, {"flt_res", 0.14f}, {"mod1_amt", 0.24f},
            {"env1_attack", 0.002f}, {"env1_decay", 0.40f}, {"env1_sustain", 0.78f}, {"env1_release", 0.18f},
            {"fx_delay_on", 1.0f}, {"fx_delay_mix", 0.18f}
        });
    pushPreset(list, Model_Pulse101, "Lead", "Portamento Acid 101 Lead",
        "Liquid Roland SH-101 resonant IR3109 acid solo lead with expressive filter sweep.",
        { "CUTOFF", "RES", "GLIDE", "ECHO" }, {
            {"poly_mode", 2.0f}, {"glide_time", 0.075f}, {"flt_cutoff", 1350.0f}, {"flt_res", 0.66f}, {"mod1_amt", 0.68f},
            {"env1_attack", 0.004f}, {"env1_decay", 0.48f}, {"env1_sustain", 0.76f}, {"env1_release", 0.24f},
            {"fx_delay_on", 1.0f}, {"fx_delay_mix", 0.24f}
        });
    pushPreset(list, Model_Pulse101, "Lead", "S&H Random Step Lead",
        "Playful SH-101 random LFO stepped filter solo inspired by classic IDM & electro records.",
        { "S&H RATE", "CUTOFF", "RES", "DELAY" }, {
            {"poly_mode", 1.0f}, {"lfo1_shape", 3.0f}, {"lfo1_rate", 7.5f}, {"mod2_amt", 0.48f},
            {"flt_cutoff", 1650.0f}, {"flt_res", 0.48f}, {"mod1_amt", 0.40f},
            {"env1_attack", 0.004f}, {"env1_decay", 0.45f}, {"env1_sustain", 0.78f}, {"env1_release", 0.24f},
            {"fx_delay_on", 1.0f}, {"fx_delay_mix", 0.24f}
        });

    // =========================================================================
    // 11. MODEL V (CHIMERA Physical Airway Vocal & Singing Synthesizer)
    // =========================================================================
    // --- BASS (5) ---
    pushPreset(list, Model_ModelV, "Bass", "Throat Singing Sub Bass",
        "Deep Tuvan/Mongolian physical-airway throat-singing male sub bass with rich vocal fry & harmonic ring.",
        { "VOWEL", "FRY", "RING", "HALL" }, {
            {"poly_mode", 1.0f}, {"osca_wt", 0.0f}, {"oscb_wt", 0.0f}, {"osca_oct", -1.0f},
            {"osca_wt_pos", 0.20f}, {"osca_warp_amt", 0.30f}, {"osca_detune", 0.42f}, {"osca_blend", 0.78f},
            {"flt_drive", 0.46f}, {"oscb_detune", 0.54f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.80f}, {"fx_reverb_mix", 0.24f}
        });
    pushPreset(list, Model_ModelV, "Bass", "Cathedral Basso Profundo",
        "Resonant Russian basso profundo male choir bass grounded by deep chest larynx formant.",
        { "VOWEL", "JAW", "LARYNX", "HALL" }, {
            {"poly_mode", 0.0f}, {"osca_wt", 0.0f}, {"oscb_wt", 0.0f}, {"osca_oct", -1.0f},
            {"osca_wt_pos", 0.24f}, {"osca_warp_amt", 0.36f}, {"osca_detune", 0.58f}, {"osca_blend", 0.82f},
            {"flt_res", 0.24f}, {"fx_chorus_on", 1.0f}, {"fx_chorus_mix", 0.26f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.90f}, {"fx_reverb_mix", 0.34f}
        });
    pushPreset(list, Model_ModelV, "Bass", "Dark Vocal Fry Growl Bass",
        "Gritty, hyper-expressive glottal-fry vocal sub bass for dark trap, cinematic & industrial grooves.",
        { "FRY", "VOWEL", "TENSION", "SPACE" }, {
            {"poly_mode", 1.0f}, {"osca_wt", 0.0f}, {"oscb_wt", 0.0f}, {"osca_oct", -1.0f},
            {"osca_wt_pos", 0.48f}, {"osca_detune", 0.66f}, {"flt_drive", 0.78f}, {"oscb_wt_pos", 0.72f},
            {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.55f}, {"fx_reverb_mix", 0.14f}
        });
    pushPreset(list, Model_ModelV, "Bass", "Deep Whale Ocean Sub",
        "Sub-aquatic physical-airway resonant low bass drone with cavernous underwater shimmer.",
        { "DEPTH", "VOWEL", "GLIDE", "OCEAN" }, {
            {"poly_mode", 2.0f}, {"glide_time", 0.18f}, {"osca_wt", 0.0f}, {"oscb_wt", 0.0f}, {"osca_oct", -1.0f},
            {"osca_wt_pos", 0.14f}, {"osca_detune", 0.28f}, {"osca_blend", 0.90f}, {"flt_res", 0.18f},
            {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.94f}, {"fx_reverb_mix", 0.38f}
        });
    pushPreset(list, Model_ModelV, "Bass", "Beatbox Vocal Sub Groove",
        "Punchy physical vocal-tract percussive sub bass with crisp consonant snap & tight room.",
        { "PUNCH", "VOWEL", "BREATH", "ROOM" }, {
            {"poly_mode", 1.0f}, {"osca_wt", 0.0f}, {"oscb_wt", 0.0f}, {"osca_oct", -1.0f},
            {"osca_wt_pos", 0.30f}, {"osca_detune", 0.48f}, {"oscb_warp_amt", 0.28f}, {"flt_drive", 0.32f},
            {"env1_attack", 0.004f}, {"env1_decay", 0.38f}, {"env1_sustain", 0.42f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.12f}
        });
    // --- KEYS (5) ---
    pushPreset(list, Model_ModelV, "Keys", "Angelic Cathedral Choir",
        "Radiant polyphonic female/male physical vocal choir soaring through 8-channel cathedral hall.",
        { "VOWEL", "BREATH", "CHORUS", "HALL" }, {
            {"poly_mode", 0.0f}, {"osca_wt", 0.0f}, {"oscb_wt", 1.0f},
            {"osca_wt_pos", 0.48f}, {"osca_warp_amt", 0.44f}, {"osca_detune", 0.72f}, {"osca_blend", 0.42f},
            {"oscb_warp_amt", 0.28f}, {"oscb_detune", 0.62f}, {"env1_attack", 0.18f}, {"env1_release", 1.20f},
            {"fx_chorus_on", 1.0f}, {"fx_chorus_mix", 0.36f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.92f}, {"fx_reverb_mix", 0.42f}
        });
    pushPreset(list, Model_ModelV, "Keys", "Ethereal Female Vowel Pad",
        "Dreamy, breathy soprano 'Ooh/Aah' physical vocal tract pad with silky vibrato & shimmer.",
        { "TONGUE X", "BREATH", "VIBRATO", "SHIMMER" }, {
            {"poly_mode", 0.0f}, {"osca_wt", 0.0f}, {"oscb_wt", 1.0f},
            {"osca_wt_pos", 0.22f}, {"osca_warp_amt", 0.68f}, {"osca_detune", 0.48f}, {"osca_blend", 0.80f},
            {"oscb_warp_amt", 0.38f}, {"lfo1_rate", 5.2f}, {"mod1_amt", 0.24f},
            {"fx_chorus_on", 1.0f}, {"fx_chorus_mix", 0.32f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.90f}, {"fx_reverb_mix", 0.40f}
        });
    pushPreset(list, Model_ModelV, "Keys", "Singing Lyrics Synth Keys",
        "Polyphonic lyric-singing CHIMERA physical airway synthesizer - play chords to sing custom words!",
        { "TONGUE", "JAW", "VIBRATO", "HALL" }, {
            {"poly_mode", 0.0f}, {"osca_wt", 1.0f}, {"oscb_wt", 1.0f},
            {"osca_wt_pos", 0.52f}, {"osca_detune", 0.64f}, {"lfo1_rate", 5.4f}, {"mod1_amt", 0.22f},
            {"fx_chorus_on", 1.0f}, {"fx_chorus_mix", 0.28f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.82f}, {"fx_reverb_mix", 0.32f}
        });
    pushPreset(list, Model_ModelV, "Keys", "Whisper Breath Formant Keys",
        "Haunting, intimate unvoiced/breathy air-turbulence vocal tract pad for ambient & film scores.",
        { "BREATH", "TONGUE X", "JAW", "HALL" }, {
            {"poly_mode", 0.0f}, {"osca_wt", 0.0f}, {"oscb_wt", 1.0f}, {"oscb_on", 1.0f},
            {"osca_wt_pos", 0.62f}, {"osca_detune", 0.54f}, {"oscb_warp_amt", 0.78f},
            {"fx_chorus_on", 1.0f}, {"fx_chorus_mix", 0.34f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.90f}, {"fx_reverb_mix", 0.40f}
        });
    pushPreset(list, Model_ModelV, "Keys", "Child Choir Celestial Keys",
        "Pure, luminous youth-choir formant ensemble with sparkling singer's-formant ring.",
        { "TONGUE", "RING", "CHORUS", "HALL" }, {
            {"poly_mode", 0.0f}, {"osca_wt", 0.0f}, {"oscb_wt", 2.0f},
            {"osca_wt_pos", 0.56f}, {"osca_warp_amt", 0.52f}, {"osca_detune", 0.66f}, {"oscb_detune", 0.68f},
            {"fx_chorus_on", 1.0f}, {"fx_chorus_mix", 0.36f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.90f}, {"fx_reverb_mix", 0.38f}
        });
    // --- LEAD (5) ---
    pushPreset(list, Model_ModelV, "Lead", "Opera Soprano Solo Lead",
        "Dramatic operatic soprano physical airway solo with ringing 3 kHz singer's formant & lush vibrato!",
        { "RING", "VIBRATO", "JAW", "HALL" }, {
            {"poly_mode", 2.0f}, {"glide_time", 0.075f}, {"osca_wt", 0.0f}, {"oscb_wt", 1.0f},
            {"osca_wt_pos", 0.54f}, {"osca_warp_amt", 0.38f}, {"osca_detune", 0.84f}, {"oscb_detune", 0.88f},
            {"lfo1_rate", 5.8f}, {"mod1_amt", 0.34f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.88f}, {"fx_reverb_mix", 0.36f}
        });
    pushPreset(list, Model_ModelV, "Lead", "Talkbox Funk Vocal Lead",
        "Zapp & Roger / Daft Punk inspired crisp nasal talkbox vocal solo with funky portamento glide!",
        { "VOWEL", "NASAL", "GLIDE", "TENSION" }, {
            {"poly_mode", 2.0f}, {"glide_time", 0.065f}, {"osca_wt", 0.0f}, {"oscb_wt", 0.0f},
            {"osca_wt_pos", 0.78f}, {"osca_warp_amt", 0.72f}, {"osca_detune", 0.62f}, {"oscb_blend", 0.68f}, {"oscb_wt_pos", 0.74f},
            {"fx_delay_on", 1.0f}, {"fx_delay_mix", 0.18f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.16f}
        });
    pushPreset(list, Model_ModelV, "Lead", "Ethereal Whistle Vocal Lead",
        "Pure, floating high-register falsetto vocal lead with airy breath & shimmering delay.",
        { "TONGUE", "BREATH", "GLIDE", "DELAY" }, {
            {"poly_mode", 2.0f}, {"glide_time", 0.09f}, {"osca_wt", 0.0f}, {"oscb_wt", 2.0f},
            {"osca_wt_pos", 0.82f}, {"osca_warp_amt", 0.80f}, {"osca_detune", 0.38f}, {"oscb_warp_amt", 0.42f},
            {"fx_delay_on", 1.0f}, {"fx_delay_mix", 0.26f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.32f}
        });
    pushPreset(list, Model_ModelV, "Lead", "Cybernetic Formant Solo",
        "Bright, futuristic 'Ee/Eh' robotic singing lead with tight tension & rhythmic echo.",
        { "VOWEL", "TENSION", "NASAL", "ECHO" }, {
            {"poly_mode", 1.0f}, {"glide_time", 0.045f}, {"osca_wt", 0.0f}, {"oscb_wt", 0.0f},
            {"osca_wt_pos", 0.86f}, {"osca_warp_amt", 0.78f}, {"osca_detune", 0.56f}, {"oscb_wt_pos", 0.82f}, {"oscb_detune", 0.76f},
            {"fx_delay_on", 1.0f}, {"fx_delay_mix", 0.24f}
        });
    pushPreset(list, Model_ModelV, "Lead", "Soulful Male Tenor Lead",
        "Warm, expressive human male tenor solo with natural breathiness, gentle vibrato & studio hall.",
        { "VOWEL", "BREATH", "VIBRATO", "HALL" }, {
            {"poly_mode", 2.0f}, {"glide_time", 0.07f}, {"osca_wt", 0.0f}, {"oscb_wt", 0.0f},
            {"osca_wt_pos", 0.46f}, {"osca_warp_amt", 0.42f}, {"osca_detune", 0.68f}, {"oscb_warp_amt", 0.32f},
            {"lfo1_rate", 5.4f}, {"mod1_amt", 0.28f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.78f}, {"fx_reverb_mix", 0.28f}
        });

    // =========================================================================
    // 12. NOMAD II (1972-78 ARP Odyssey Rev I/II/III)
    // =========================================================================
    // --- BASS (5) ---
    pushPreset(list, Model_NomadII, "Bass", "Chameleon 73 Funk Bass",
        "Herbie Hancock's iconic 1973 'Chameleon' ARP Odyssey dual-VCO funky rubber bass!",
        { "CUTOFF", "RES", "ADSR", "DRIVE" }, {
            {"poly_mode", 1.0f}, {"osca_oct", -1.0f}, {"oscb_oct", -1.0f}, {"flt_mode", 1.0f},
            {"flt_cutoff", 480.0f}, {"flt_res", 0.34f}, {"flt_drive", 0.32f}, {"mod1_amt", 0.68f},
            {"env1_attack", 0.002f}, {"env1_decay", 0.32f}, {"env1_sustain", 0.48f}, {"env1_release", 0.11f}, {"fx_reverb_on", 0.0f}
        });
    pushPreset(list, Model_NomadII, "Bass", "Rev II 4035 Moog-Style Bass",
        "Thick, saturated 1975 ARP Odyssey Rev II 4035 24dB transistor-ladder fat studio bass.",
        { "CUTOFF", "4035 RES", "DRIVE", "HPF" }, {
            {"poly_mode", 1.0f}, {"osca_oct", -1.0f}, {"oscb_oct", -1.0f}, {"oscb_fine", 9.0f}, {"flt_mode", 2.0f},
            {"flt_cutoff", 440.0f}, {"flt_res", 0.30f}, {"flt_drive", 0.46f}, {"mod1_amt", 0.64f},
            {"env1_attack", 0.003f}, {"env1_decay", 0.38f}, {"env1_sustain", 0.56f}, {"env1_release", 0.13f}, {"fx_reverb_on", 0.0f}
        });
    pushPreset(list, Model_NomadII, "Bass", "Gary Numan Electro Bass",
        "Cold, punchy 1979 UK synthpop ARP Odyssey Rev III 4075 filter driving octave bass.",
        { "CUTOFF", "4075 RES", "OCTAVE", "DRIVE" }, {
            {"poly_mode", 1.0f}, {"osca_oct", -1.0f}, {"oscb_oct", 0.0f}, {"flt_mode", 1.0f},
            {"flt_cutoff", 540.0f}, {"flt_res", 0.28f}, {"flt_drive", 0.36f}, {"mod1_amt", 0.62f},
            {"env1_attack", 0.002f}, {"env1_decay", 0.28f}, {"env1_sustain", 0.44f}, {"env1_release", 0.10f}, {"fx_reverb_on", 0.0f}
        });
    pushPreset(list, Model_NomadII, "Bass", "XOR Ring-Mod Grit Bass",
        "Authentic ARP Odyssey CMOS Exclusive-OR digital ring-mod aggressive electro-industrial bass!",
        { "XOR RING", "CUTOFF", "DRIVE", "RES" }, {
            {"poly_mode", 1.0f}, {"osca_oct", -1.0f}, {"oscb_oct", -1.0f}, {"osca_warp_mode", 5.0f}, {"noise_level", 0.62f},
            {"flt_mode", 0.0f}, {"flt_cutoff", 680.0f}, {"flt_res", 0.36f}, {"flt_drive", 0.52f}, {"mod1_amt", 0.60f},
            {"env1_attack", 0.002f}, {"env1_decay", 0.34f}, {"env1_sustain", 0.52f}, {"env1_release", 0.12f}, {"fx_reverb_on", 0.0f}
        });
    pushPreset(list, Model_NomadII, "Bass", "Rev I 4023 Aggressive Bass",
        "Biting 1972 Whiteface ARP Odyssey Rev I 12dB 4023 Sallen-Key edgy funk/rock bass.",
        { "CUTOFF", "4023 RES", "DRIVE", "PW" }, {
            {"poly_mode", 1.0f}, {"osca_oct", -1.0f}, {"oscb_oct", -1.0f}, {"flt_mode", 0.0f},
            {"flt_cutoff", 560.0f}, {"flt_res", 0.40f}, {"flt_drive", 0.40f}, {"mod1_amt", 0.64f},
            {"env1_attack", 0.002f}, {"env1_decay", 0.30f}, {"env1_sustain", 0.46f}, {"env1_release", 0.11f}, {"fx_reverb_on", 0.0f}
        });
    // --- KEYS (5) ---
    pushPreset(list, Model_NomadII, "Keys", "Duophonic Fifth Keys",
        "Authentic low/high-note ARP Odyssey duophonic interval keys with warm 4075 filter & hall.",
        { "CUTOFF", "DETUNE", "HPF", "HALL" }, {
            {"poly_mode", 0.0f}, {"flt_mode", 1.0f}, {"oscb_fine", 8.0f}, {"flt_cutoff", 1650.0f}, {"flt_res", 0.20f}, {"mod1_amt", 0.44f},
            {"env1_attack", 0.010f}, {"env1_decay", 0.85f}, {"env1_sustain", 0.66f}, {"env1_release", 0.46f},
            {"fx_chorus_on", 1.0f}, {"fx_chorus_mix", 0.24f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.24f}
        });
    pushPreset(list, Model_NomadII, "Keys", "4035 Warm Analog Keys",
        "Creamy Rev II 24dB Odyssey duophonic electric keys with gentle PWM shimmer & tape delay.",
        { "CUTOFF", "PWM", "4035 RES", "DELAY" }, {
            {"poly_mode", 0.0f}, {"flt_mode", 2.0f}, {"osca_wt_pos", 0.34f}, {"osca_warp_amt", 0.42f},
            {"flt_cutoff", 1550.0f}, {"flt_res", 0.22f}, {"mod1_amt", 0.46f},
            {"env1_attack", 0.008f}, {"env1_decay", 1.10f}, {"env1_sustain", 0.36f}, {"env1_release", 0.52f},
            {"fx_delay_on", 1.0f}, {"fx_delay_mix", 0.22f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.22f}
        });
    pushPreset(list, Model_NomadII, "Keys", "S&H Output-Lag Space Keys",
        "Hypnotic ARP Odyssey S&H Mixer smoothed by Output Lag P16 sweeping the 4023 filter!",
        { "S&H AMT", "LAG", "CUTOFF", "ECHO" }, {
            {"poly_mode", 0.0f}, {"flt_mode", 0.0f}, {"flt_fat", 0.58f}, {"vintage_drift", 0.45f}, {"lfo1_rate", 6.5f},
            {"flt_cutoff", 1450.0f}, {"flt_res", 0.44f}, {"env1_attack", 0.024f}, {"env1_sustain", 0.78f}, {"env1_release", 0.65f},
            {"fx_delay_on", 1.0f}, {"fx_delay_mix", 0.26f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.28f}
        });
    pushPreset(list, Model_NomadII, "Keys", "Rev I 12dB Bright Brass",
        "Crisp, cutting 1972 ARP Odyssey Rev I 12dB Sallen-Key duophonic brass stabs.",
        { "CUTOFF", "SWELL", "DRIVE", "HALL" }, {
            {"poly_mode", 0.0f}, {"flt_mode", 0.0f}, {"oscb_fine", 10.0f}, {"flt_cutoff", 1450.0f}, {"flt_res", 0.24f}, {"mod1_amt", 0.58f},
            {"env1_attack", 0.022f}, {"env1_decay", 0.75f}, {"env1_sustain", 0.78f}, {"env1_release", 0.42f},
            {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.72f}, {"fx_reverb_mix", 0.24f}
        });
    pushPreset(list, Model_NomadII, "Keys", "LFO-Repeat Rhythmic Keys",
        "Signature ARP Odyssey LFO Repeat auto-retriggering ADSR pulsing synthwave keys!",
        { "RATE", "CUTOFF", "RES", "DELAY" }, {
            {"poly_mode", 0.0f}, {"flt2_parallel", 1.0f}, {"lfo1_rate", 6.0f}, {"flt_mode", 1.0f},
            {"flt_cutoff", 1350.0f}, {"flt_res", 0.36f}, {"mod1_amt", 0.62f},
            {"env1_attack", 0.004f}, {"env1_decay", 0.24f}, {"env1_sustain", 0.18f}, {"env1_release", 0.28f},
            {"fx_delay_on", 1.0f}, {"fx_delay_mix", 0.26f}
        });
    // --- LEAD (5) ---
    pushPreset(list, Model_NomadII, "Lead", "Chick Corea Sync Screamer",
        "Legendary 1975 Return to Forever tearing VCO-1 -> VCO-2 Hard-Sync ARP Odyssey fusion lead!",
        { "SYNC SWP", "CUTOFF", "DRIVE", "GLIDE" }, {
            {"poly_mode", 1.0f}, {"glide_time", 0.055f}, {"osca_warp_mode", 1.0f}, {"oscb_semi", 7.0f}, {"mod3_amt", 0.72f},
            {"flt_mode", 0.0f}, {"flt_cutoff", 3800.0f}, {"flt_res", 0.28f}, {"flt_drive", 0.44f}, {"mod1_amt", 0.46f},
            {"env1_attack", 0.004f}, {"env1_decay", 0.52f}, {"env1_sustain", 0.84f}, {"env1_release", 0.24f},
            {"fx_delay_on", 1.0f}, {"fx_delay_mix", 0.22f}
        });
    pushPreset(list, Model_NomadII, "Lead", "George Duke Funk Solo",
        "Expressive, vocal-like 4035 ladder ARP Odyssey funk solo lead with snappy PPC bend feel.",
        { "CUTOFF", "RES", "GLIDE", "DRIVE" }, {
            {"poly_mode", 2.0f}, {"glide_time", 0.075f}, {"flt_mode", 2.0f}, {"flt_cutoff", 1650.0f}, {"flt_res", 0.50f},
            {"flt_drive", 0.38f}, {"mod1_amt", 0.52f}, {"env1_attack", 0.005f}, {"env1_decay", 0.55f}, {"env1_sustain", 0.84f}, {"env1_release", 0.24f},
            {"fx_delay_on", 1.0f}, {"fx_delay_mix", 0.20f}
        });
    pushPreset(list, Model_NomadII, "Lead", "Ultravox Vienna Solo Lead",
        "Billy Currie's iconic 1980 New Wave singing sawtooth ARP Odyssey Mk3 portamento lead!",
        { "CUTOFF", "GLIDE", "VIBRATO", "HALL" }, {
            {"poly_mode", 2.0f}, {"glide_time", 0.095f}, {"flt_mode", 1.0f}, {"oscb_fine", 9.0f},
            {"flt_cutoff", 2800.0f}, {"flt_res", 0.24f}, {"mod1_amt", 0.38f}, {"lfo1_rate", 5.5f},
            {"env1_attack", 0.008f}, {"env1_decay", 0.60f}, {"env1_sustain", 0.86f}, {"env1_release", 0.36f},
            {"fx_delay_on", 1.0f}, {"fx_delay_mix", 0.24f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.28f}
        });
    pushPreset(list, Model_NomadII, "Lead", "XOR Metallic Synth Lead",
        "Sharp CMOS XOR Ring-Modulator aggressive Odyssey lead with biting 12dB 4023 resonance.",
        { "XOR RING", "CUTOFF", "DRIVE", "ECHO" }, {
            {"poly_mode", 1.0f}, {"glide_time", 0.05f}, {"osca_warp_mode", 5.0f}, {"noise_level", 0.72f}, {"oscb_semi", 12.0f},
            {"flt_mode", 0.0f}, {"flt_cutoff", 3200.0f}, {"flt_res", 0.42f}, {"flt_drive", 0.48f},
            {"env1_attack", 0.004f}, {"env1_decay", 0.48f}, {"env1_sustain", 0.80f}, {"env1_release", 0.26f},
            {"fx_delay_on", 1.0f}, {"fx_delay_mix", 0.24f}
        });
    pushPreset(list, Model_NomadII, "Lead", "S&H Sci-Fi Bubbler Lead",
        "Classic ARP Odyssey Sample & Hold filter-stepping cosmic solo lead with stereo tape echo.",
        { "S&H AMT", "RATE", "RES", "ECHO" }, {
            {"poly_mode", 1.0f}, {"flt_fat", 0.68f}, {"lfo1_rate", 8.5f}, {"flt_mode", 0.0f},
            {"flt_cutoff", 1950.0f}, {"flt_res", 0.58f}, {"env1_attack", 0.004f}, {"env1_sustain", 0.80f}, {"env1_release", 0.30f},
            {"fx_delay_on", 1.0f}, {"fx_delay_fb", 0.46f}, {"fx_delay_mix", 0.28f}
        });

    // =========================================================================
    // 14. CLAVIER II (1980-84 New England Digital Synclavier II)
    // =========================================================================
    // --- BASS (5) ---
    pushPreset(list, Model_ClavierII, "Bass", "Synclavier Tight FM Bass",
        "Ultra-clean 1982 Hollywood 50 kHz NED Synclavier II punchy additive+FM studio pop bass!",
        { "FM INDEX", "BRIGHT", "TONE", "DECAY" }, {
            {"poly_mode", 1.0f}, {"osca_oct", -1.0f}, {"osca_wt", 2.0f}, {"osca_wt_pos", 0.48f}, {"osca_warp_amt", 0.52f},
            {"oscb_wt_pos", 0.36f}, {"flt_cutoff", 3200.0f},
            {"env1_attack", 0.002f}, {"env1_decay", 0.38f}, {"env1_sustain", 0.48f}, {"env1_release", 0.14f},
            {"env2_attack", 0.002f}, {"env2_decay", 0.18f}, {"env2_sustain", 0.10f}, {"fx_reverb_on", 0.0f}
        });
    pushPreset(list, Model_ClavierII, "Bass", "8-Bit ABLE Crunch Bass",
        "Vintage 1980 ABLE 8-bit digital Timbre-Frame punchy electro-funk synth bass.",
        { "8-BIT", "FM INDEX", "BRIGHT", "TONE" }, {
            {"poly_mode", 1.0f}, {"osca_oct", -1.0f}, {"osca_wt", 0.0f}, {"oscb_wt", 3.0f}, {"osca_warp_amt", 0.44f},
            {"osca_wt_pos", 0.56f}, {"flt_cutoff", 2800.0f},
            {"env1_attack", 0.002f}, {"env1_decay", 0.34f}, {"env1_sustain", 0.52f}, {"env1_release", 0.12f}, {"fx_reverb_on", 0.0f}
        });
    pushPreset(list, Model_ClavierII, "Bass", "24-Harmonic Slap Bass",
        "Biting 24-harmonic additive+FM Synclavier II Michael Jackson / Quincy Jones studio slap bass.",
        { "SLAP FM", "MORPH", "P3-4 MIX", "TONE" }, {
            {"poly_mode", 1.0f}, {"osca_oct", -1.0f}, {"osca_wt", 2.0f}, {"oscb_wt", 1.0f}, {"osca_warp_amt", 0.64f},
            {"oscb_wt_pos", 0.50f}, {"flt_cutoff", 4200.0f},
            {"env1_attack", 0.002f}, {"env1_decay", 0.32f}, {"env1_sustain", 0.34f}, {"env1_release", 0.12f},
            {"env2_attack", 0.001f}, {"env2_decay", 0.14f}, {"env2_sustain", 0.08f}, {"fx_reverb_on", 0.0f}
        });
    pushPreset(list, Model_ClavierII, "Bass", "Hollywood Dark Drone Bass",
        "Monumental 4-partial detuned Synclavier II low orchestral/film-score additive sub drone.",
        { "BRIGHT", "DETUNE", "P3-4", "HALL" }, {
            {"poly_mode", 1.0f}, {"osca_oct", -1.0f}, {"osca_wt", 4.0f}, {"osca_wt_pos", 0.32f}, {"osca_detune", 0.28f},
            {"osca_blend", 0.58f}, {"flt_cutoff", 1800.0f},
            {"env1_attack", 0.045f}, {"env1_decay", 1.20f}, {"env1_sustain", 0.86f}, {"env1_release", 0.85f},
            {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.88f}, {"fx_reverb_mix", 0.26f}
        });
    pushPreset(list, Model_ClavierII, "Bass", "Additive Sub Organ Bass",
        "Deep, solid 24-harmonic fundamental-heavy Synclavier II organ pedal bass.",
        { "BRIGHT", "FM", "TONE", "ROOM" }, {
            {"poly_mode", 1.0f}, {"osca_oct", -1.0f}, {"osca_wt", 4.0f}, {"osca_wt_pos", 0.26f}, {"osca_warp_amt", 0.14f},
            {"flt_cutoff", 1600.0f}, {"env1_attack", 0.006f}, {"env1_decay", 0.55f}, {"env1_sustain", 0.78f}, {"env1_release", 0.22f},
            {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.12f}
        });
    // --- KEYS (5) ---
    pushPreset(list, Model_ClavierII, "Keys", "Beat It Metallic Gong Keys",
        "The immortal 1982 'Beat It' intro: NED Synclavier II 24-harmonic + 3.14 FM metallic gong chime!",
        { "GONG FM", "BRIGHT", "FRAME", "HALL" }, {
            {"poly_mode", 0.0f}, {"osca_wt", 0.0f}, {"oscb_wt", 1.0f}, {"osca_wt_pos", 0.68f}, {"osca_warp_amt", 0.66f},
            {"oscb_wt_pos", 0.72f}, {"flt_cutoff", 11000.0f},
            {"env1_attack", 0.003f}, {"env1_decay", 2.10f}, {"env1_sustain", 0.24f}, {"env1_release", 1.60f},
            {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.90f}, {"fx_reverb_mix", 0.36f}
        });
    pushPreset(list, Model_ClavierII, "Keys", "Crystalline Glass Harp",
        "Shimmering $200,000 Synclavier II 4-partial crystalline glass harp with dynamic stereo orbit.",
        { "GLASS", "FM", "ORBIT", "SHIMMER" }, {
            {"poly_mode", 0.0f}, {"osca_wt", 1.0f}, {"osca_wt_pos", 0.64f}, {"osca_warp_amt", 0.34f}, {"sub_direct", 1.0f},
            {"osca_detune", 0.24f}, {"flt_cutoff", 12500.0f},
            {"env1_attack", 0.006f}, {"env1_decay", 1.85f}, {"env1_sustain", 0.32f}, {"env1_release", 1.45f},
            {"fx_chorus_on", 1.0f}, {"fx_chorus_mix", 0.26f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.90f}, {"fx_reverb_mix", 0.38f}
        });
    pushPreset(list, Model_ClavierII, "Keys", "Hollywood 80s Poly Brass",
        "Lush, expensive 1984 Genesis / Sting Synclavier II 24-harmonic additive+FM poly brass.",
        { "BRIGHT", "FM BITE", "SWELL", "HALL" }, {
            {"poly_mode", 0.0f}, {"osca_wt", 2.0f}, {"osca_wt_pos", 0.62f}, {"osca_warp_amt", 0.36f}, {"osca_detune", 0.26f},
            {"flt_cutoff", 8500.0f}, {"env1_attack", 0.028f}, {"env1_decay", 0.95f}, {"env1_sustain", 0.84f}, {"env1_release", 0.62f},
            {"fx_chorus_on", 1.0f}, {"fx_chorus_mix", 0.28f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.82f}, {"fx_reverb_mix", 0.30f}
        });
    pushPreset(list, Model_ClavierII, "Keys", "Timbre-Frame Silk Choir",
        "Evolving 4-Frame Wave Synclavier II digital vocal choir with staggered Partial 3-4 RTE bloom.",
        { "FRAME", "BRIGHT", "STAGGER", "HALL" }, {
            {"poly_mode", 0.0f}, {"osca_wt", 5.0f}, {"oscb_wt", 2.0f}, {"osca_wt_pos", 0.56f}, {"flt_fat", 0.48f},
            {"sub_direct", 1.0f}, {"osca_detune", 0.30f}, {"flt_cutoff", 9500.0f},
            {"env1_attack", 0.20f}, {"env1_decay", 1.50f}, {"env1_sustain", 0.86f}, {"env1_release", 1.50f},
            {"fx_chorus_on", 1.0f}, {"fx_chorus_mix", 0.34f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.92f}, {"fx_reverb_mix", 0.40f}
        });
    pushPreset(list, Model_ClavierII, "Keys", "Cathedral Pipe Organ",
        "Majestic 24-harmonic additive Synclavier II cathedral pipe organ with fifth partial rank.",
        { "BRIGHT", "FIFTH", "DETUNE", "CATHEDRAL" }, {
            {"poly_mode", 0.0f}, {"osca_wt", 4.0f}, {"osca_wt_pos", 0.66f}, {"oscb_semi", 7.0f}, {"osca_blend", 0.44f},
            {"flt_cutoff", 9800.0f}, {"env1_attack", 0.016f}, {"env1_decay", 0.50f}, {"env1_sustain", 0.92f}, {"env1_release", 0.55f},
            {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.94f}, {"fx_reverb_mix", 0.38f}
        });
    // --- LEAD (5) ---
    pushPreset(list, Model_ClavierII, "Lead", "Synclavier Hollow Flute",
        "Iconic 1980s digital breathy hollow woodwind lead from Synclavier II Bank 4 with silky vibrato.",
        { "BRIGHT", "VIBRATO", "FM", "HALL" }, {
            {"poly_mode", 2.0f}, {"glide_time", 0.065f}, {"osca_wt", 3.0f}, {"osca_wt_pos", 0.54f}, {"osca_warp_amt", 0.16f},
            {"mod1_amt", 0.24f}, {"flt_cutoff", 7800.0f},
            {"env1_attack", 0.035f}, {"env1_decay", 0.65f}, {"env1_sustain", 0.86f}, {"env1_release", 0.45f},
            {"fx_delay_on", 1.0f}, {"fx_delay_mix", 0.22f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.32f}
        });
    pushPreset(list, Model_ClavierII, "Lead", "Zappa Jazz-FM Solo Lead",
        "Frank Zappa's razor-precise Synclavier II 24-harmonic + FM biting lead with dynamic velocity RTE.",
        { "FM BITE", "BRIGHT", "RTE VEL", "DELAY" }, {
            {"poly_mode", 1.0f}, {"glide_time", 0.045f}, {"osca_wt", 2.0f}, {"osca_wt_pos", 0.72f}, {"osca_warp_amt", 0.56f},
            {"mod2_amt", 0.62f}, {"flt_cutoff", 10500.0f},
            {"env1_attack", 0.004f}, {"env1_decay", 0.55f}, {"env1_sustain", 0.80f}, {"env1_release", 0.28f},
            {"fx_delay_on", 1.0f}, {"fx_delay_mix", 0.22f}
        });
    pushPreset(list, Model_ClavierII, "Lead", "4-Partial Shimmer Bell Lead",
        "Sparkling octave-stacked Synclavier II crystalline bell melody lead with stereo orbit.",
        { "FM", "OCTAVE", "ORBIT", "HALL" }, {
            {"poly_mode", 0.0f}, {"osca_wt", 1.0f}, {"osca_wt_pos", 0.74f}, {"osca_warp_amt", 0.46f}, {"oscb_semi", 12.0f},
            {"osca_blend", 0.56f}, {"sub_direct", 1.0f}, {"flt_cutoff", 13000.0f},
            {"env1_attack", 0.003f}, {"env1_decay", 1.40f}, {"env1_sustain", 0.28f}, {"env1_release", 1.05f},
            {"fx_delay_on", 1.0f}, {"fx_delay_mix", 0.24f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.34f}
        });
    pushPreset(list, Model_ClavierII, "Lead", "Silk Violin Solo Lead",
        "Expressive 24-harmonic bowed Hollywood string solo with lush delayed vibrato & concert hall.",
        { "BRIGHT", "VIBRATO", "DETUNE", "HALL" }, {
            {"poly_mode", 2.0f}, {"glide_time", 0.075f}, {"osca_wt", 6.0f}, {"osca_wt_pos", 0.66f}, {"osca_detune", 0.24f},
            {"mod1_amt", 0.28f}, {"flt_cutoff", 9200.0f},
            {"env1_attack", 0.055f}, {"env1_decay", 0.70f}, {"env1_sustain", 0.88f}, {"env1_release", 0.55f},
            {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.88f}, {"fx_reverb_mix", 0.34f}
        });
    pushPreset(list, Model_ClavierII, "Lead", "8-Bit ABLE Digital Lead",
        "Crunchy 1980 8-bit ABLE timbre-frame metallic retro solo cutting through modern synthwave.",
        { "8-BIT", "FM", "BRIGHT", "ECHO" }, {
            {"poly_mode", 1.0f}, {"glide_time", 0.04f}, {"osca_wt", 0.0f}, {"oscb_wt", 3.0f}, {"osca_wt_pos", 0.70f},
            {"osca_warp_amt", 0.42f}, {"flt_cutoff", 9500.0f},
            {"env1_attack", 0.004f}, {"env1_decay", 0.55f}, {"env1_sustain", 0.78f}, {"env1_release", 0.28f},
            {"fx_delay_on", 1.0f}, {"fx_delay_mix", 0.24f}
        });

    // =========================================================================
    // 15. HEXA 6 (1981 Korg Polysix — SSM2044 + KLM-368 3x MN3004 BBD Ensemble)
    // =========================================================================
    // --- BASS (5) ---
    pushPreset(list, Model_Hexa6, "Bass", "Polysix Fat Unison Bass",
        "Legendary 1981 Korg Polysix 6-voice Unison + -1 oct Square Sub driven into KLM-366 SSM2044!",
        { "CUTOFF", "SSM RES", "SUB", "ATTEN" }, {
            {"poly_mode", 1.0f}, {"osca_oct", -1.0f}, {"sub_on", 1.0f}, {"sub_oct", -1.0f}, {"sub_level", 0.56f},
            {"flt_cutoff", 480.0f}, {"flt_res", 0.30f}, {"flt_drive", 0.62f}, {"mod1_amt", 0.66f}, {"sub_shape", 0.0f},
            {"env1_attack", 0.002f}, {"env1_decay", 0.34f}, {"env1_sustain", 0.54f}, {"env1_release", 0.12f}, {"fx_reverb_on", 0.0f}
        });
    pushPreset(list, Model_Hexa6, "Bass", "Sub -2 Oct Dark Synth Bass",
        "Earth-shaking Korg Polysix -2 octave sub-oscillator + creamy SSM2044 24dB low end.",
        { "CUTOFF", "SUB -2", "WARMTH", "RES" }, {
            {"poly_mode", 1.0f}, {"osca_oct", -1.0f}, {"sub_on", 1.0f}, {"sub_oct", -2.0f}, {"sub_level", 0.62f},
            {"flt_cutoff", 360.0f}, {"flt_res", 0.22f}, {"flt_drive", 0.54f}, {"mod1_amt", 0.50f}, {"sub_shape", 0.0f},
            {"env1_attack", 0.003f}, {"env1_decay", 0.48f}, {"env1_sustain", 0.68f}, {"env1_release", 0.16f}, {"fx_reverb_on", 0.0f}
        });
    pushPreset(list, Model_Hexa6, "Bass", "SSM2044 Liquid Funk Bass",
        "Juicy, singing SSM2044 resonant filter envelope bass with snappy PWM movement.",
        { "CUTOFF", "SSM RES", "PWM", "EG INT" }, {
            {"poly_mode", 1.0f}, {"osca_oct", -1.0f}, {"osca_wt_pos", 0.85f}, {"osca_warp_amt", 0.52f}, {"sub_on", 1.0f}, {"sub_level", 0.48f},
            {"flt_cutoff", 520.0f}, {"flt_res", 0.54f}, {"mod1_amt", 0.72f}, {"sub_shape", 0.0f},
            {"env1_attack", 0.002f}, {"env1_decay", 0.30f}, {"env1_sustain", 0.44f}, {"env1_release", 0.11f}, {"fx_reverb_on", 0.0f}
        });
    pushPreset(list, Model_Hexa6, "Bass", "Italo Disco Driving Bass",
        "Classic 1983 European synth-disco Korg Polysix punchy saw+sub Chorus bassline.",
        { "CUTOFF", "CHORUS", "SUB", "DECAY" }, {
            {"poly_mode", 1.0f}, {"osca_oct", -1.0f}, {"osca_wt_pos", 0.22f}, {"sub_on", 1.0f}, {"sub_level", 0.50f},
            {"flt_cutoff", 500.0f}, {"flt_res", 0.28f}, {"mod1_amt", 0.68f}, {"sub_shape", 1.0f},
            {"env1_attack", 0.002f}, {"env1_decay", 0.24f}, {"env1_sustain", 0.32f}, {"env1_release", 0.10f}, {"fx_reverb_on", 0.0f}
        });
    pushPreset(list, Model_Hexa6, "Bass", "BBD Phaser Swept Bass",
        "Hypnotic KLM-368 regenerative BBD Phaser sweeping a fat Polysix saw+sub bass!",
        { "PHASER", "CUTOFF", "SUB", "DRIVE" }, {
            {"poly_mode", 1.0f}, {"osca_oct", -1.0f}, {"sub_on", 1.0f}, {"sub_level", 0.52f}, {"sub_shape", 2.0f},
            {"flt_cutoff", 620.0f}, {"flt_res", 0.32f}, {"flt_drive", 0.66f}, {"mod1_amt", 0.58f},
            {"env1_attack", 0.003f}, {"env1_decay", 0.38f}, {"env1_sustain", 0.58f}, {"env1_release", 0.14f}, {"fx_reverb_on", 0.0f}
        });
    // --- KEYS (5) ---
    pushPreset(list, Model_Hexa6, "Keys", "KLM-368 Ensemble Strings",
        "The signature 1981 Korg Polysix sound: 3-phase MN3004 BBD Ensemble lush swirling analog strings!",
        { "CUTOFF", "ENSEMBLE", "PWM", "HALL" }, {
            {"poly_mode", 0.0f}, {"osca_wt_pos", 0.88f}, {"osca_warp_amt", 0.46f}, {"sub_shape", 3.0f},
            {"flt_cutoff", 2200.0f}, {"flt_res", 0.16f}, {"mod1_amt", 0.30f},
            {"env1_attack", 0.22f}, {"env1_decay", 1.35f}, {"env1_sustain", 0.88f}, {"env1_release", 1.40f},
            {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.86f}, {"fx_reverb_mix", 0.32f}
        });
    pushPreset(list, Model_Hexa6, "Keys", "Lush SSM2044 Dream Pad",
        "Creamy, liquid Polysix Ensemble pad with warm SSM2044 low-pass bloom & cathedral reverb.",
        { "CUTOFF", "SSM RES", "ENSEMBLE", "HALL" }, {
            {"poly_mode", 0.0f}, {"osca_wt_pos", 0.24f}, {"sub_on", 1.0f}, {"sub_level", 0.32f}, {"sub_shape", 3.0f},
            {"flt_cutoff", 1250.0f}, {"flt_res", 0.24f}, {"mod1_amt", 0.44f},
            {"env1_attack", 0.24f}, {"env1_decay", 1.50f}, {"env1_sustain", 0.86f}, {"env1_release", 1.55f},
            {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.90f}, {"fx_reverb_mix", 0.36f}
        });
    pushPreset(list, Model_Hexa6, "Keys", "VCA Gate Vintage Organ",
        "Authentic Korg Polysix VCA GATE mode instant-response vintage combo organ with BBD Chorus.",
        { "CUTOFF", "CHORUS", "SUB", "ROOM" }, {
            {"poly_mode", 0.0f}, {"flt2_parallel", 1.0f}, {"osca_wt_pos", 0.62f}, {"sub_on", 1.0f}, {"sub_level", 0.48f}, {"sub_shape", 1.0f},
            {"flt_cutoff", 3200.0f}, {"flt_res", 0.14f}, {"env1_sustain", 0.92f}, {"env1_release", 0.18f},
            {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.68f}, {"fx_reverb_mix", 0.24f}
        });
    pushPreset(list, Model_Hexa6, "Keys", "Chord-Memory House Stabs",
        "Punchy 1980s/90s Korg Polysix Chord-Memory inspired filtered SSM2044 house stabs.",
        { "CUTOFF", "EG INT", "CHORUS", "DELAY" }, {
            {"poly_mode", 0.0f}, {"osca_wt_pos", 0.25f}, {"sub_on", 1.0f}, {"sub_level", 0.28f}, {"sub_shape", 1.0f},
            {"flt_cutoff", 1150.0f}, {"flt_res", 0.32f}, {"mod1_amt", 0.66f},
            {"env1_attack", 0.003f}, {"env1_decay", 0.40f}, {"env1_sustain", 0.22f}, {"env1_release", 0.28f},
            {"fx_delay_on", 1.0f}, {"fx_delay_mix", 0.24f}
        });
    pushPreset(list, Model_Hexa6, "Keys", "KLM-368 Phaser Electric Keys",
        "Jean-Michel Jarre style swirling KLM-368 BBD Phaser warm Polysix electric keys!",
        { "PHASER", "CUTOFF", "WARMTH", "HALL" }, {
            {"poly_mode", 0.0f}, {"osca_wt_pos", 0.60f}, {"sub_shape", 2.0f}, {"flt_cutoff", 1850.0f}, {"flt_res", 0.20f}, {"mod1_amt", 0.42f},
            {"env1_attack", 0.006f}, {"env1_decay", 1.25f}, {"env1_sustain", 0.38f}, {"env1_release", 0.62f},
            {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.80f}, {"fx_reverb_mix", 0.28f}
        });
    // --- LEAD (5) ---
    pushPreset(list, Model_Hexa6, "Lead", "SSM2044 Singing Self-Osc Lead",
        "Liquid, vocal high-resonance Korg Polysix SSM2044 mono solo with silky portamento.",
        { "CUTOFF", "SSM RES", "GLIDE", "ECHO" }, {
            {"poly_mode", 2.0f}, {"glide_time", 0.08f}, {"osca_wt_pos", 0.24f}, {"sub_shape", 1.0f},
            {"flt_cutoff", 1650.0f}, {"flt_res", 0.66f}, {"mod1_amt", 0.46f},
            {"env1_attack", 0.006f}, {"env1_decay", 0.55f}, {"env1_sustain", 0.84f}, {"env1_release", 0.30f},
            {"fx_delay_on", 1.0f}, {"fx_delay_mix", 0.24f}
        });
    pushPreset(list, Model_Hexa6, "Lead", "Ensemble-Swept Retro Lead",
        "Wide, lush 1982 Korg Polysix MN3004 Ensemble soaring poly/mono synthwave hook lead.",
        { "CUTOFF", "ENSEMBLE", "SUB", "DELAY" }, {
            {"poly_mode", 0.0f}, {"osca_wt_pos", 0.25f}, {"sub_on", 1.0f}, {"sub_level", 0.30f}, {"sub_shape", 3.0f},
            {"flt_cutoff", 3600.0f}, {"flt_res", 0.20f}, {"mod1_amt", 0.38f},
            {"env1_attack", 0.005f}, {"env1_decay", 0.50f}, {"env1_sustain", 0.82f}, {"env1_release", 0.34f},
            {"fx_delay_on", 1.0f}, {"fx_delay_mix", 0.22f}
        });
    pushPreset(list, Model_Hexa6, "Lead", "PWM Analog Hook Lead",
        "Animated independent-LFO PWM Korg Polysix chorus lead cutting cleanly through 80s pop tracks.",
        { "PWM", "CUTOFF", "CHORUS", "DELAY" }, {
            {"poly_mode", 1.0f}, {"glide_time", 0.055f}, {"osca_wt_pos", 0.90f}, {"osca_warp_amt", 0.66f}, {"sub_shape", 1.0f},
            {"flt_cutoff", 3200.0f}, {"flt_res", 0.24f}, {"mod1_amt", 0.36f},
            {"env1_attack", 0.005f}, {"env1_decay", 0.50f}, {"env1_sustain", 0.82f}, {"env1_release", 0.28f},
            {"fx_delay_on", 1.0f}, {"fx_delay_mix", 0.22f}
        });
    pushPreset(list, Model_Hexa6, "Lead", "Phaser-Swirl Space Lead",
        "Psychedelic KLM-368 BBD Phaser + SSM2044 resonant space-rock solo lead.",
        { "PHASER", "CUTOFF", "RES", "ECHO" }, {
            {"poly_mode", 2.0f}, {"glide_time", 0.085f}, {"osca_wt_pos", 0.25f}, {"sub_shape", 2.0f},
            {"flt_cutoff", 2600.0f}, {"flt_res", 0.38f}, {"mod1_amt", 0.42f},
            {"env1_attack", 0.008f}, {"env1_decay", 0.58f}, {"env1_sustain", 0.84f}, {"env1_release", 0.38f},
            {"fx_delay_on", 1.0f}, {"fx_delay_fb", 0.46f}, {"fx_delay_mix", 0.28f}
        });
    pushPreset(list, Model_Hexa6, "Lead", "Snappy Arp Pluck Lead",
        "Crisp, sparkling Korg Polysix short-decay arpeggio pluck with BBD Chorus & stereo delay.",
        { "CUTOFF", "DECAY", "CHORUS", "DELAY" }, {
            {"poly_mode", 0.0f}, {"osca_wt_pos", 0.25f}, {"sub_shape", 1.0f}, {"flt_cutoff", 1450.0f}, {"flt_res", 0.28f}, {"mod1_amt", 0.68f},
            {"env1_attack", 0.002f}, {"env1_decay", 0.34f}, {"env1_sustain", 0.16f}, {"env1_release", 0.30f},
            {"fx_delay_on", 1.0f}, {"fx_delay_mix", 0.26f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.22f}
        });

    // =========================================================================
    // 16. PAGE IIX (1983 Fairlight CMI IIx — 8-Bit Variable-Rate Sampler + SSM2045)
    // =========================================================================
    // --- BASS (5) ---
    pushPreset(list, Model_PageIIx, "Bass", "Fairlight 8-Bit Slap Bass",
        "Punchy 1983 Fairlight CMI IIx clock-tracked 8-bit sampled slap bass with crispy DAC grit!",
        { "8-BIT", "CLK TRK", "SSM2045", "DECAY" }, {
            {"poly_mode", 1.0f}, {"osca_oct", -1.0f}, {"osca_wt", 4.0f}, {"flt_drive", 0.68f}, {"sub_direct", 1.0f},
            {"flt_cutoff", 3800.0f}, {"env1_attack", 0.002f}, {"env1_decay", 0.42f}, {"env1_sustain", 0.36f}, {"env1_release", 0.14f},
            {"fx_reverb_on", 0.0f}
        });
    pushPreset(list, Model_PageIIx, "Bass", "Peter Gabriel Art-Rock Bass",
        "Deep, industrial-gritty 1982 Security / So style Fairlight CMI low sampled bass.",
        { "8-BIT", "CUTOFF", "LOOP", "ROOM" }, {
            {"poly_mode", 1.0f}, {"osca_oct", -1.0f}, {"osca_wt", 3.0f}, {"flt_drive", 0.62f}, {"sub_direct", 1.0f},
            {"flt_cutoff", 2400.0f}, {"env1_attack", 0.004f}, {"env1_decay", 0.65f}, {"env1_sustain", 0.56f}, {"env1_release", 0.22f},
            {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.56f}, {"fx_reverb_mix", 0.14f}
        });
    pushPreset(list, Model_PageIIx, "Bass", "Clock-Aliased Sub Drone",
        "Hypnotic low-pitched Fairlight CMI-01 variable-clock staircase sub bass with SSM2045 smoothing.",
        { "CLK TRK", "SSM2045", "8-BIT", "HALL" }, {
            {"poly_mode", 1.0f}, {"osca_oct", -1.0f}, {"osca_wt", 0.0f}, {"flt_drive", 0.78f}, {"sub_direct", 1.0f},
            {"flt_cutoff", 1600.0f}, {"env1_attack", 0.025f}, {"env1_decay", 1.10f}, {"env1_sustain", 0.84f}, {"env1_release", 0.65f},
            {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.20f}
        });
    pushPreset(list, Model_PageIIx, "Bass", "Ping-Pong Industrial Bass",
        "Menacing Page 7 Ping-Pong looped 8-bit Fairlight bassline for dark synthpop & EBM.",
        { "PINGPONG", "8-BIT", "CUTOFF", "DRIVE" }, {
            {"poly_mode", 1.0f}, {"osca_oct", -1.0f}, {"osca_wt", 5.0f}, {"oscb_wt", 1.0f}, {"flt_drive", 0.74f},
            {"flt_cutoff", 2600.0f}, {"env1_attack", 0.004f}, {"env1_decay", 0.50f}, {"env1_sustain", 0.66f}, {"env1_release", 0.18f},
            {"fx_reverb_on", 0.0f}
        });
    pushPreset(list, Model_PageIIx, "Bass", "Orchestral Low Pizz Bass",
        "Snappy 1-Shot ($7F) Fairlight CMI plucked low orchestral contrabass/cello pizzicato.",
        { "1-SHOT", "8-BIT", "CUTOFF", "HALL" }, {
            {"poly_mode", 1.0f}, {"osca_oct", -1.0f}, {"osca_wt", 3.0f}, {"oscb_wt", 2.0f}, {"flt_drive", 0.52f},
            {"flt_cutoff", 3200.0f}, {"env1_attack", 0.002f}, {"env1_decay", 0.45f}, {"env1_sustain", 0.18f}, {"env1_release", 0.24f},
            {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.64f}, {"fx_reverb_mix", 0.18f}
        });
    // --- KEYS (5) ---
    pushPreset(list, Model_PageIIx, "Keys", "SARARR Iconic Breath Choir",
        "The most famous 8-bit sample in music history: 1983 Fairlight CMI IIx ARR1/SARARR breathy vocal choir!",
        { "8-BIT", "SSM2045", "CHORUS", "HALL" }, {
            {"poly_mode", 0.0f}, {"osca_wt", 0.0f}, {"oscb_wt", 0.0f}, {"flt_drive", 0.62f}, {"sub_direct", 1.0f},
            {"flt_cutoff", 6200.0f}, {"env1_attack", 0.14f}, {"env1_decay", 1.40f}, {"env1_sustain", 0.86f}, {"env1_release", 1.35f},
            {"fx_chorus_on", 1.0f}, {"fx_chorus_mix", 0.28f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.90f}, {"fx_reverb_mix", 0.38f}
        });
    pushPreset(list, Model_PageIIx, "Keys", "ORCH5 1983 Orchestra Hit",
        "Afrika Bambaataa / Yes 'Owner of a Lonely Heart' legendary 8-bit Fairlight ORCH5 staccato hit!",
        { "1-SHOT", "8-BIT", "SSM2045", "HALL" }, {
            {"poly_mode", 0.0f}, {"osca_wt", 1.0f}, {"oscb_wt", 2.0f}, {"flt_drive", 0.68f}, {"sub_direct", 1.0f},
            {"flt_cutoff", 8500.0f}, {"env1_attack", 0.002f}, {"env1_decay", 0.72f}, {"env1_sustain", 0.18f}, {"env1_release", 0.42f},
            {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.78f}, {"fx_reverb_mix", 0.30f}
        });
    pushPreset(list, Model_PageIIx, "Keys", "Fairlight 8-Bit Glass Piano",
        "Shimmering 1980s Kate Bush / Trevor Horn 8-bit sampled crystalline electric keys.",
        { "8-BIT", "SSM2045", "DELAY", "HALL" }, {
            {"poly_mode", 0.0f}, {"osca_wt", 2.0f}, {"oscb_wt", 0.0f}, {"flt_drive", 0.56f}, {"sub_direct", 1.0f},
            {"flt_cutoff", 7400.0f}, {"env1_attack", 0.004f}, {"env1_decay", 1.35f}, {"env1_sustain", 0.28f}, {"env1_release", 0.75f},
            {"fx_delay_on", 1.0f}, {"fx_delay_mix", 0.22f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.30f}
        });
    pushPreset(list, Model_PageIIx, "Keys", "Page 7 Ping-Pong Pad",
        "Hypnotic bi-directional Page 7 Ping-Pong looped Fairlight atmospheric CRT string pad.",
        { "PINGPONG", "SSM2045", "CHORUS", "HALL" }, {
            {"poly_mode", 0.0f}, {"osca_wt", 3.0f}, {"oscb_wt", 1.0f}, {"flt_drive", 0.58f}, {"sub_direct", 1.0f},
            {"flt_cutoff", 5400.0f}, {"env1_attack", 0.22f}, {"env1_decay", 1.50f}, {"env1_sustain", 0.86f}, {"env1_release", 1.45f},
            {"fx_chorus_on", 1.0f}, {"fx_chorus_mix", 0.32f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.90f}, {"fx_reverb_mix", 0.38f}
        });
    pushPreset(list, Model_PageIIx, "Keys", "Art of Noise Cello Keys",
        "Expressive 1984 Art of Noise gritty 8-bit sampled orchestral cello chords.",
        { "8-BIT", "SSM2045", "ATTACK", "HALL" }, {
            {"poly_mode", 0.0f}, {"osca_wt", 3.0f}, {"oscb_wt", 0.0f}, {"flt_drive", 0.64f}, {"sub_direct", 1.0f},
            {"flt_cutoff", 4800.0f}, {"env1_attack", 0.045f}, {"env1_decay", 1.10f}, {"env1_sustain", 0.82f}, {"env1_release", 0.85f},
            {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.84f}, {"fx_reverb_mix", 0.32f}
        });
    // --- LEAD (5) ---
    pushPreset(list, Model_PageIIx, "Lead", "Kate Bush Breath Flute",
        "Haunting 1985 'Hounds of Love' Fairlight CMI breathy 8-bit sampled shakuhachi/flute lead!",
        { "8-BIT", "BREATH", "SSM2045", "HALL" }, {
            {"poly_mode", 2.0f}, {"glide_time", 0.06f}, {"osca_wt", 6.0f}, {"flt_drive", 0.58f}, {"sub_direct", 1.0f},
            {"flt_cutoff", 7200.0f}, {"env1_attack", 0.024f}, {"env1_decay", 0.75f}, {"env1_sustain", 0.84f}, {"env1_release", 0.55f},
            {"fx_delay_on", 1.0f}, {"fx_delay_mix", 0.24f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.86f}, {"fx_reverb_mix", 0.36f}
        });
    pushPreset(list, Model_PageIIx, "Lead", "8-Bit Sampled Marimba Lead",
        "Crisp 1980s Peter Gabriel / Phil Collins wooden 8-bit mallet/marimba Fairlight solo.",
        { "1-SHOT", "8-BIT", "SSM2045", "DELAY" }, {
            {"poly_mode", 0.0f}, {"osca_wt", 5.0f}, {"oscb_wt", 2.0f}, {"flt_drive", 0.56f}, {"sub_direct", 1.0f},
            {"flt_cutoff", 8200.0f}, {"env1_attack", 0.002f}, {"env1_decay", 0.75f}, {"env1_sustain", 0.14f}, {"env1_release", 0.42f},
            {"fx_delay_on", 1.0f}, {"fx_delay_mix", 0.26f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.24f}
        });
    pushPreset(list, Model_PageIIx, "Lead", "Clock-Aliased Retro Lead",
        "Unmistakable gritty 8-bit clock-rate aliasing Fairlight CMI IIx melodic solo lead.",
        { "CLK TRK", "8-BIT", "SSM2045", "ECHO" }, {
            {"poly_mode", 1.0f}, {"glide_time", 0.05f}, {"osca_wt", 7.0f}, {"flt_drive", 0.84f}, {"sub_direct", 1.0f},
            {"flt_cutoff", 6800.0f}, {"env1_attack", 0.004f}, {"env1_decay", 0.65f}, {"env1_sustain", 0.80f}, {"env1_release", 0.34f},
            {"fx_delay_on", 1.0f}, {"fx_delay_mix", 0.24f}
        });
    pushPreset(list, Model_PageIIx, "Lead", "Fairlight Vocal Solo Lead",
        "Iconic SARARR 8-bit choir re-pitched into a soaring 1980s synthpop solo melody line.",
        { "8-BIT", "GLIDE", "SSM2045", "HALL" }, {
            {"poly_mode", 2.0f}, {"glide_time", 0.075f}, {"osca_wt", 0.0f}, {"flt_drive", 0.64f}, {"sub_direct", 1.0f},
            {"flt_cutoff", 6600.0f}, {"env1_attack", 0.018f}, {"env1_decay", 0.80f}, {"env1_sustain", 0.84f}, {"env1_release", 0.65f},
            {"fx_delay_on", 1.0f}, {"fx_delay_mix", 0.22f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.34f}
        });
    pushPreset(list, Model_PageIIx, "Lead", "Metallic Bell 1-Shot Lead",
        "Sparkling Page 7 1-Shot ($7F) Fairlight metallic bell lead with crisp 8-bit shimmer.",
        { "1-SHOT", "8-BIT", "DELAY", "HALL" }, {
            {"poly_mode", 0.0f}, {"osca_wt", 2.0f}, {"oscb_wt", 2.0f}, {"flt_drive", 0.62f}, {"sub_direct", 1.0f},
            {"flt_cutoff", 9500.0f}, {"env1_attack", 0.002f}, {"env1_decay", 1.35f}, {"env1_sustain", 0.16f}, {"env1_release", 0.85f},
            {"fx_delay_on", 1.0f}, {"fx_delay_mix", 0.24f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.32f}
        });
}

} // namespace larus::preset_bank
