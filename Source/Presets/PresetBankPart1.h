#pragma once
#include "FactoryPresets.h"
#include <initializer_list>
#include <utility>

namespace larus::preset_bank
{

inline void pushPreset(std::vector<PresetData>& list,
                       int modelId,
                       const char* soundType,
                       const char* name,
                       const char* desc,
                       std::array<juce::String, 4> macros,
                       std::initializer_list<std::pair<const char*, float>> overrides)
{
    PresetData p;
    p.name        = name;
    p.category    = getSynthModelProfile(modelId).name;
    p.soundType   = soundType;
    p.synthModel  = modelId;
    p.description = desc;
    p.macroNames  = std::move(macros);
    p.params      = getClassicInitParams(modelId);
    p.params["synth_model"] = static_cast<float>(modelId);
    for (const auto& kv : overrides)
        p.params[kv.first] = kv.second;
    list.push_back(std::move(p));
}

inline void appendPart1(std::vector<PresetData>& list)
{
    // =========================================================================
    // 0. LARUS DEFAULT (6-Engine Flagship: Analog / Wavetable / FM / Physical / Additive / Granular)
    //    5 Bass (0..4) + 5 Keys (5..9) + 5 Lead (10..14)
    // =========================================================================
    // --- BASS (5) ---
    pushPreset(list, Model_LarusDefault, "Bass", "Neon Outrun Analog Bass",
        "Punchy 1980s synthwave saw/sub bass with 24dB ZDF Ladder sweep, subtle analog drive & zero mud.",
        { "CUTOFF", "PUNCH", "DRIVE", "SPACE" }, {
            {"poly_mode", 1.0f}, {"glide_time", 0.04f}, {"vintage_drift", 0.14f},
            {"osca_on", 1.0f}, {"osca_engine", 0.0f}, {"osca_wt_pos", 0.68f}, {"osca_unison", 2.0f}, {"osca_detune", 0.16f}, {"osca_oct", -1.0f}, {"osca_level", 0.78f},
            {"oscb_on", 1.0f}, {"oscb_engine", 0.0f}, {"oscb_wt_pos", 0.92f}, {"oscb_oct", -1.0f}, {"oscb_fine", 6.0f}, {"oscb_level", 0.42f},
            {"sub_on", 1.0f}, {"sub_shape", 0.0f}, {"sub_oct", -1.0f}, {"sub_level", 0.48f}, {"sub_direct", 1.0f},
            {"flt_on", 1.0f}, {"flt_mode", 1.0f}, {"flt_cutoff", 520.0f}, {"flt_res", 0.22f}, {"flt_drive", 0.24f}, {"flt_fat", 0.35f},
            {"env1_attack", 0.003f}, {"env1_decay", 0.38f}, {"env1_sustain", 0.56f}, {"env1_release", 0.16f},
            {"env2_attack", 0.002f}, {"env2_decay", 0.22f}, {"env2_sustain", 0.08f}, {"env2_release", 0.14f},
            {"mod1_src", 2.0f}, {"mod1_dst", 11.0f}, {"mod1_amt", 0.64f},
            {"fx_chorus_on", 0.0f}, {"fx_delay_on", 0.0f}, {"fx_reverb_on", 0.0f}
        });
    pushPreset(list, Model_LarusDefault, "Bass", "Deep 808 Sub Boom",
        "Massive club-ready 808 sine/triangle sub with fast pitch-drop transient, clean saturation & tight mono phase.",
        { "BOOM", "DRIVE", "DECAY", "PUNCH" }, {
            {"poly_mode", 1.0f}, {"glide_time", 0.055f},
            {"osca_on", 1.0f}, {"osca_engine", 0.0f}, {"osca_wt_pos", 0.12f}, {"osca_oct", -1.0f}, {"osca_level", 0.85f},
            {"oscb_on", 0.0f}, {"sub_on", 1.0f}, {"sub_shape", 0.0f}, {"sub_oct", -1.0f}, {"sub_level", 0.62f}, {"sub_direct", 1.0f},
            {"flt_on", 1.0f}, {"flt_mode", 1.0f}, {"flt_cutoff", 340.0f}, {"flt_res", 0.12f}, {"flt_drive", 0.30f}, {"flt_fat", 0.45f},
            {"env1_attack", 0.002f}, {"env1_decay", 1.15f}, {"env1_sustain", 0.28f}, {"env1_release", 0.28f},
            {"env2_attack", 0.001f}, {"env2_decay", 0.045f}, {"env2_sustain", 0.0f},
            {"mod1_src", 2.0f}, {"mod1_dst", 3.0f}, {"mod1_amt", 0.42f},
            {"fx_dist_on", 1.0f}, {"fx_dist_type", 0.0f}, {"fx_dist_drive", 0.26f}, {"fx_dist_mix", 0.32f}
        });
    pushPreset(list, Model_LarusDefault, "Bass", "Dark Neuro Reese Bass",
        "Heavy DnB/cinematic detuned wavetable Reese bass with moving notch/LP24 contour, OTT punch & direct sine sub.",
        { "GROWTH", "NOTCH", "OTT", "SUB" }, {
            {"poly_mode", 2.0f}, {"glide_time", 0.09f},
            {"osca_on", 1.0f}, {"osca_engine", 1.0f}, {"osca_wt", 5.0f}, {"osca_wt_pos", 0.42f}, {"osca_unison", 5.0f}, {"osca_detune", 0.34f}, {"osca_width", 0.65f}, {"osca_oct", -1.0f}, {"osca_level", 0.78f},
            {"oscb_on", 1.0f}, {"oscb_engine", 0.0f}, {"oscb_wt_pos", 0.67f}, {"oscb_oct", -1.0f}, {"oscb_fine", 14.0f}, {"oscb_level", 0.44f},
            {"sub_on", 1.0f}, {"sub_shape", 0.0f}, {"sub_oct", -1.0f}, {"sub_level", 0.56f}, {"sub_direct", 1.0f},
            {"flt_on", 1.0f}, {"flt_mode", 1.0f}, {"flt_cutoff", 680.0f}, {"flt_res", 0.34f}, {"flt_drive", 0.46f},
            {"lfo1_shape", 0.0f}, {"lfo1_rate", 0.65f}, {"mod1_src", 4.0f}, {"mod1_dst", 11.0f}, {"mod1_amt", 0.34f},
            {"mod2_src", 4.0f}, {"mod2_dst", 1.0f}, {"mod2_amt", 0.28f},
            {"env1_attack", 0.006f}, {"env1_decay", 0.80f}, {"env1_sustain", 0.85f}, {"env1_release", 0.22f},
            {"fx_ott_on", 1.0f}, {"fx_ott_depth", 0.38f}, {"fx_chorus_on", 1.0f}, {"fx_chorus_mix", 0.22f}
        });
    pushPreset(list, Model_LarusDefault, "Bass", "FM House Donk Bass",
        "Crisp UK/deep-house FM percussive donk bass with snappy 2:1 modulator pluck & clean punchy sub.",
        { "FM BITE", "CUTOFF", "DECAY", "ROOM" }, {
            {"poly_mode", 1.0f}, {"osca_on", 1.0f}, {"osca_engine", 2.0f}, {"osca_wt", 1.0f}, {"osca_wt_pos", 0.52f}, {"osca_warp_amt", 0.42f}, {"osca_oct", -1.0f}, {"osca_level", 0.82f},
            {"oscb_on", 0.0f}, {"sub_on", 1.0f}, {"sub_shape", 0.0f}, {"sub_oct", -1.0f}, {"sub_level", 0.46f}, {"sub_direct", 1.0f},
            {"flt_on", 1.0f}, {"flt_mode", 1.0f}, {"flt_cutoff", 950.0f}, {"flt_res", 0.18f}, {"flt_drive", 0.22f},
            {"env1_attack", 0.002f}, {"env1_decay", 0.28f}, {"env1_sustain", 0.18f}, {"env1_release", 0.12f},
            {"env2_attack", 0.002f}, {"env2_decay", 0.16f}, {"env2_sustain", 0.04f},
            {"mod1_src", 2.0f}, {"mod1_dst", 1.0f}, {"mod1_amt", 0.48f},
            {"mod2_src", 2.0f}, {"mod2_dst", 11.0f}, {"mod2_amt", 0.42f},
            {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.35f}, {"fx_reverb_mix", 0.10f}
        });
    pushPreset(list, Model_LarusDefault, "Bass", "Berlin Techno Pulse Bass",
        "Hypnotic rolling industrial techno bass with built-in sidechain pump, resonant LP24 & dark dub echo.",
        { "CUTOFF", "PUMP", "DRIVE", "ECHO" }, {
            {"poly_mode", 1.0f}, {"osca_on", 1.0f}, {"osca_engine", 0.0f}, {"osca_wt_pos", 0.72f}, {"osca_unison", 3.0f}, {"osca_detune", 0.22f}, {"osca_oct", -1.0f}, {"osca_level", 0.76f},
            {"sub_on", 1.0f}, {"sub_shape", 3.0f}, {"sub_oct", -1.0f}, {"sub_level", 0.40f},
            {"flt_on", 1.0f}, {"flt_mode", 1.0f}, {"flt_cutoff", 480.0f}, {"flt_res", 0.44f}, {"flt_drive", 0.42f},
            {"env1_attack", 0.003f}, {"env1_decay", 0.32f}, {"env1_sustain", 0.62f}, {"env1_release", 0.14f},
            {"env2_attack", 0.002f}, {"env2_decay", 0.18f}, {"env2_sustain", 0.06f},
            {"mod1_src", 2.0f}, {"mod1_dst", 11.0f}, {"mod1_amt", 0.58f},
            {"fx_pump_on", 1.0f}, {"fx_pump_depth", 0.52f}, {"fx_delay_on", 1.0f}, {"fx_delay_mix", 0.18f}
        });

    // --- KEYS (5) ---
    pushPreset(list, Model_LarusDefault, "Keys", "Juno Warm Dream Pad",
        "Lush wide 8-voice analog pad with 5-voice Osc A + 3-voice Osc B unison, dual-BBD chorus & 8-ch FDN hall.",
        { "WARMTH", "CHORUS", "BLOOM", "HALL" }, {
            {"poly_mode", 0.0f}, {"vintage_drift", 0.24f},
            {"osca_on", 1.0f}, {"osca_engine", 0.0f}, {"osca_wt_pos", 0.68f}, {"osca_unison", 5.0f}, {"osca_detune", 0.22f}, {"osca_width", 0.85f}, {"osca_level", 0.66f},
            {"oscb_on", 1.0f}, {"oscb_engine", 0.0f}, {"oscb_wt_pos", 0.90f}, {"oscb_unison", 3.0f}, {"oscb_detune", 0.18f}, {"oscb_width", 0.78f}, {"oscb_oct", 1.0f}, {"oscb_level", 0.32f},
            {"flt_on", 1.0f}, {"flt_mode", 1.0f}, {"flt_cutoff", 1650.0f}, {"flt_res", 0.16f}, {"flt_drive", 0.12f},
            {"env1_attack", 0.22f}, {"env1_decay", 1.40f}, {"env1_sustain", 0.82f}, {"env1_release", 1.45f},
            {"env2_attack", 0.35f}, {"env2_decay", 1.80f}, {"env2_sustain", 0.42f}, {"env2_release", 1.20f},
            {"mod1_src", 2.0f}, {"mod1_dst", 11.0f}, {"mod1_amt", 0.36f},
            {"fx_chorus_on", 1.0f}, {"fx_chorus_mix", 0.38f}, {"fx_delay_on", 1.0f}, {"fx_delay_mix", 0.18f},
            {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.86f}, {"fx_reverb_mix", 0.36f}
        });
    pushPreset(list, Model_LarusDefault, "Keys", "Velvet Electric Piano",
        "Silky FM-tine + warm analog body electric piano with velocity-sensitive bark, stereo tremolo & studio hall.",
        { "TINE", "WARMTH", "TREMOLO", "HALL" }, {
            {"poly_mode", 0.0f}, {"vintage_drift", 0.12f},
            {"osca_on", 1.0f}, {"osca_engine", 2.0f}, {"osca_wt", 3.0f}, {"osca_wt_pos", 0.34f}, {"osca_warp_amt", 0.24f}, {"osca_level", 0.68f},
            {"oscb_on", 1.0f}, {"oscb_engine", 0.0f}, {"oscb_wt_pos", 0.18f}, {"oscb_level", 0.48f},
            {"flt_on", 1.0f}, {"flt_mode", 0.0f}, {"flt_cutoff", 3200.0f}, {"flt_res", 0.10f}, {"flt_drive", 0.14f},
            {"env1_attack", 0.004f}, {"env1_decay", 1.75f}, {"env1_sustain", 0.26f}, {"env1_release", 0.55f},
            {"env2_attack", 0.003f}, {"env2_decay", 0.65f}, {"env2_sustain", 0.10f},
            {"mod1_src", 2.0f}, {"mod1_dst", 1.0f}, {"mod1_amt", 0.32f},
            {"mod2_src", 7.0f}, {"mod2_dst", 11.0f}, {"mod2_amt", 0.34f},
            {"fx_chorus_on", 1.0f}, {"fx_chorus_mix", 0.24f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.64f}, {"fx_reverb_mix", 0.24f}
        });
    pushPreset(list, Model_LarusDefault, "Keys", "Lo-Fi 1984 VHS Keys",
        "Nostalgic Boards-of-Canada tape-warbled poly keys with VHS 1984 wow/flutter, vinyl dust & warm LP24 haze.",
        { "VHS AGE", "CUTOFF", "FLUTTER", "SPACE" }, {
            {"poly_mode", 0.0f}, {"vintage_drift", 0.55f},
            {"osca_on", 1.0f}, {"osca_engine", 0.0f}, {"osca_wt_pos", 0.45f}, {"osca_unison", 3.0f}, {"osca_detune", 0.20f}, {"osca_width", 0.68f}, {"osca_level", 0.72f},
            {"oscb_on", 1.0f}, {"oscb_engine", 1.0f}, {"oscb_wt", 4.0f}, {"oscb_wt_pos", 0.38f}, {"oscb_level", 0.34f},
            {"flt_on", 1.0f}, {"flt_mode", 1.0f}, {"flt_cutoff", 1350.0f}, {"flt_res", 0.18f},
            {"env1_attack", 0.018f}, {"env1_decay", 1.20f}, {"env1_sustain", 0.48f}, {"env1_release", 0.72f},
            {"fx_vhs_on", 1.0f}, {"fx_vhs_wow", 0.48f}, {"fx_vhs_age", 0.42f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.74f}, {"fx_reverb_mix", 0.30f}
        });
    pushPreset(list, Model_LarusDefault, "Keys", "Acoustic Nylon Guitar Pluck",
        "Physical-modeling Karplus-Strong acoustic wood-body guitar/harp pluck with natural stereo shimmer & room tail.",
        { "BODY", "BRIGHT", "DAMP", "ROOM" }, {
            {"poly_mode", 0.0f},
            {"osca_on", 1.0f}, {"osca_engine", 3.0f}, {"osca_wt_pos", 0.52f}, {"osca_warp_amt", 0.34f}, {"osca_unison", 2.0f}, {"osca_detune", 0.08f}, {"osca_width", 0.65f}, {"osca_level", 0.86f},
            {"oscb_on", 0.0f}, {"flt_on", 1.0f}, {"flt_mode", 0.0f}, {"flt_cutoff", 6200.0f}, {"flt_res", 0.08f},
            {"env1_attack", 0.002f}, {"env1_decay", 1.45f}, {"env1_sustain", 0.14f}, {"env1_release", 0.48f},
            {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.58f}, {"fx_reverb_mix", 0.24f}, {"fx_delay_on", 1.0f}, {"fx_delay_mix", 0.14f}
        });
    pushPreset(list, Model_LarusDefault, "Keys", "Cathedral Additive Organ",
        "Rich 6-engine additive drawbar organ layered with shimmering FDN reverb & subtle rotary chorus swell.",
        { "DRAWBAR", "ROTARY", "BRIGHT", "CATHEDRAL" }, {
            {"poly_mode", 0.0f},
            {"osca_on", 1.0f}, {"osca_engine", 4.0f}, {"osca_wt_pos", 0.58f}, {"osca_warp_amt", 0.32f}, {"osca_level", 0.72f},
            {"oscb_on", 1.0f}, {"oscb_engine", 0.0f}, {"oscb_wt_pos", 0.28f}, {"oscb_oct", 1.0f}, {"oscb_level", 0.30f},
            {"flt_on", 1.0f}, {"flt_mode", 0.0f}, {"flt_cutoff", 4800.0f}, {"flt_res", 0.10f},
            {"env1_attack", 0.014f}, {"env1_decay", 0.50f}, {"env1_sustain", 0.92f}, {"env1_release", 0.42f},
            {"fx_chorus_on", 1.0f}, {"fx_chorus_rate", 1.85f}, {"fx_chorus_mix", 0.32f},
            {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.88f}, {"fx_reverb_mix", 0.34f}
        });

    // --- LEAD (5) ---
    pushPreset(list, Model_LarusDefault, "Lead", "Hyper SuperSaw Trance Lead",
        "Anthemic 6+4 unison modern SuperSaw festival lead with wide stereo spread, octave sparkle & crisp delay.",
        { "CUTOFF", "DETUNE", "OTT", "SPACE" }, {
            {"poly_mode", 0.0f},
            {"osca_on", 1.0f}, {"osca_engine", 0.0f}, {"osca_wt_pos", 0.68f}, {"osca_unison", 6.0f}, {"osca_detune", 0.36f}, {"osca_width", 0.90f}, {"osca_level", 0.72f},
            {"oscb_on", 1.0f}, {"oscb_engine", 1.0f}, {"oscb_wt", 2.0f}, {"oscb_wt_pos", 0.72f}, {"oscb_unison", 4.0f}, {"oscb_detune", 0.28f}, {"oscb_width", 0.82f}, {"oscb_oct", 1.0f}, {"oscb_level", 0.38f},
            {"flt_on", 1.0f}, {"flt_mode", 0.0f}, {"flt_cutoff", 8200.0f}, {"flt_res", 0.14f},
            {"env1_attack", 0.004f}, {"env1_decay", 0.55f}, {"env1_sustain", 0.82f}, {"env1_release", 0.36f},
            {"fx_chorus_on", 1.0f}, {"fx_chorus_mix", 0.24f}, {"fx_delay_on", 1.0f}, {"fx_delay_mix", 0.24f},
            {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.76f}, {"fx_reverb_mix", 0.26f}
        });
    pushPreset(list, Model_LarusDefault, "Lead", "Init Clean Analog Lead",
        "Pure, uncolored single-oscillator PolyBLEP sawtooth analog lead — ideal starting point for custom sound design.",
        { "CUTOFF", "RES", "GLIDE", "SPACE" }, {
            {"poly_mode", 0.0f},
            {"osca_on", 1.0f}, {"osca_engine", 0.0f}, {"osca_wt_pos", 0.67f}, {"osca_unison", 1.0f}, {"osca_level", 0.78f},
            {"oscb_on", 0.0f}, {"sub_on", 0.0f}, {"noise_on", 0.0f},
            {"flt_on", 1.0f}, {"flt_mode", 0.0f}, {"flt_cutoff", 12000.0f}, {"flt_res", 0.05f},
            {"env1_attack", 0.004f}, {"env1_decay", 0.45f}, {"env1_sustain", 0.82f}, {"env1_release", 0.22f},
            {"fx_chorus_on", 0.0f}, {"fx_delay_on", 0.0f}, {"fx_reverb_on", 0.0f}
        });
    pushPreset(list, Model_LarusDefault, "Lead", "Cyberpunk Hard-Sync Lead",
        "Tearing mono hard-sync wavetable solo lead with legato glide, 2x-OS overdrive & rhythmic ping-pong delay.",
        { "SYNC", "DRIVE", "GLIDE", "ECHO" }, {
            {"poly_mode", 2.0f}, {"glide_time", 0.085f},
            {"osca_on", 1.0f}, {"osca_engine", 0.0f}, {"osca_wt_pos", 0.70f}, {"osca_warp_mode", 1.0f}, {"osca_warp_amt", 0.56f}, {"osca_unison", 3.0f}, {"osca_detune", 0.18f}, {"osca_level", 0.76f},
            {"oscb_on", 1.0f}, {"oscb_engine", 0.0f}, {"oscb_wt_pos", 0.90f}, {"oscb_level", 0.34f},
            {"flt_on", 1.0f}, {"flt_mode", 1.0f}, {"flt_cutoff", 3600.0f}, {"flt_res", 0.28f}, {"flt_drive", 0.38f},
            {"env1_attack", 0.004f}, {"env1_decay", 0.50f}, {"env1_sustain", 0.80f}, {"env1_release", 0.26f},
            {"env2_attack", 0.005f}, {"env2_decay", 0.42f}, {"env2_sustain", 0.22f},
            {"mod1_src", 2.0f}, {"mod1_dst", 2.0f}, {"mod1_amt", 0.52f},
            {"fx_dist_on", 1.0f}, {"fx_dist_drive", 0.30f}, {"fx_dist_mix", 0.34f}, {"fx_delay_on", 1.0f}, {"fx_delay_mix", 0.26f}
        });
    pushPreset(list, Model_LarusDefault, "Lead", "Crystal Shimmer Bell Lead",
        "Sparkling crystalline FM glass bell solo with octave shimmer reverb & silky stereo delay.",
        { "GLASS", "SHIMMER", "DECAY", "SPACE" }, {
            {"poly_mode", 0.0f},
            {"osca_on", 1.0f}, {"osca_engine", 2.0f}, {"osca_wt", 7.0f}, {"osca_wt_pos", 0.58f}, {"osca_warp_amt", 0.38f}, {"osca_level", 0.72f},
            {"oscb_on", 1.0f}, {"oscb_engine", 1.0f}, {"oscb_wt", 7.0f}, {"oscb_wt_pos", 0.62f}, {"oscb_oct", 1.0f}, {"oscb_level", 0.32f},
            {"flt_on", 1.0f}, {"flt_mode", 0.0f}, {"flt_cutoff", 9500.0f}, {"flt_res", 0.12f},
            {"env1_attack", 0.003f}, {"env1_decay", 1.60f}, {"env1_sustain", 0.24f}, {"env1_release", 1.25f},
            {"fx_shimmer_on", 1.0f}, {"fx_shimmer_mix", 0.30f}, {"fx_delay_on", 1.0f}, {"fx_delay_mix", 0.24f},
            {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.84f}, {"fx_reverb_mix", 0.32f}
        });
    pushPreset(list, Model_LarusDefault, "Lead", "Ethereal Airy Flute Lead",
        "Expressive breathy woodwind lead blending soft triangle/sine harmonics, airy breath noise & lush hall.",
        { "BREATH", "VIBRATO", "WARMTH", "HALL" }, {
            {"poly_mode", 2.0f}, {"glide_time", 0.065f},
            {"osca_on", 1.0f}, {"osca_engine", 0.0f}, {"osca_wt_pos", 0.28f}, {"osca_level", 0.76f},
            {"noise_on", 1.0f}, {"noise_type", 4.0f}, {"noise_level", 0.16f},
            {"flt_on", 1.0f}, {"flt_mode", 0.0f}, {"flt_cutoff", 3400.0f}, {"flt_res", 0.14f},
            {"lfo1_shape", 0.0f}, {"lfo1_rate", 5.4f}, {"mod1_src", 4.0f}, {"mod1_dst", 3.0f}, {"mod1_amt", 0.06f},
            {"env1_attack", 0.065f}, {"env1_decay", 0.55f}, {"env1_sustain", 0.84f}, {"env1_release", 0.42f},
            {"fx_delay_on", 1.0f}, {"fx_delay_mix", 0.22f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.78f}, {"fx_reverb_mix", 0.32f}
        });

    // =========================================================================
    // 1. ORACLE V (1978 Sequential Prophet-5 Rev 2 / Rev 3 / Rev 4)
    // =========================================================================
    // --- BASS (5) ---
    pushPreset(list, Model_OracleV, "Bass", "P5 Unison Growl Bass",
        "Iconic 5-voice stacked Prophet-5 Unison mono bass with CEM3320 24dB punch & vintage voice spread.",
        { "CUTOFF", "ENV", "VINTAGE", "DRIVE" }, {
            {"poly_mode", 1.0f}, {"glide_time", 0.04f}, {"osca_oct", -1.0f}, {"oscb_oct", -1.0f}, {"oscb_fine", 8.0f},
            {"osca_wt", 1.0f}, {"oscb_wt", 5.0f}, {"osca_level", 0.82f}, {"oscb_level", 0.72f}, {"vintage_drift", 0.32f},
            {"flt_cutoff", 480.0f}, {"flt_res", 0.26f}, {"flt_drive", 0.32f}, {"mod1_amt", 0.68f},
            {"env1_attack", 0.003f}, {"env1_decay", 0.36f}, {"env1_sustain", 0.55f}, {"env1_release", 0.14f},
            {"env2_attack", 0.002f}, {"env2_decay", 0.24f}, {"env2_sustain", 0.10f}, {"fx_reverb_on", 0.0f}
        });
    pushPreset(list, Model_OracleV, "Bass", "Thriller 82 Funk Bass",
        "Snappy 1982 Michael Jackson / Greg Phillinganes Prophet-5 Rev 3 octave saw+pulse funk bass.",
        { "CUTOFF", "SNAPPY", "PW", "RES" }, {
            {"poly_mode", 1.0f}, {"osca_oct", -1.0f}, {"oscb_oct", -1.0f}, {"osca_wt", 3.0f}, {"oscb_wt", 1.0f}, {"osca_wt_pos", 0.36f},
            {"osca_level", 0.80f}, {"oscb_level", 0.68f}, {"flt_mode", 1.0f}, {"flt_cutoff", 560.0f}, {"flt_res", 0.22f},
            {"mod1_amt", 0.62f}, {"env1_attack", 0.002f}, {"env1_decay", 0.28f}, {"env1_sustain", 0.42f}, {"env1_release", 0.11f},
            {"env2_attack", 0.002f}, {"env2_decay", 0.18f}, {"env2_sustain", 0.08f}, {"fx_reverb_on", 0.0f}
        });
    pushPreset(list, Model_OracleV, "Bass", "Rev 2 SSM2040 Sub Bass",
        "Creamy, liquid 1978 Rev 2 SSM2040 diode-saturated deep bass with warm triangle+saw body.",
        { "CUTOFF", "SSM RES", "VINTAGE", "SUB" }, {
            {"poly_mode", 1.0f}, {"flt_mode", 0.0f}, {"osca_oct", -1.0f}, {"oscb_oct", -1.0f}, {"osca_wt", 1.0f}, {"oscb_wt", 2.0f},
            {"osca_level", 0.78f}, {"oscb_level", 0.76f}, {"flt_cutoff", 360.0f}, {"flt_res", 0.34f}, {"flt_drive", 0.28f},
            {"mod1_amt", 0.50f}, {"env1_attack", 0.004f}, {"env1_decay", 0.48f}, {"env1_sustain", 0.66f}, {"env1_release", 0.18f},
            {"env2_attack", 0.003f}, {"env2_decay", 0.28f}, {"env2_sustain", 0.14f}, {"fx_reverb_on", 0.0f}
        });
    pushPreset(list, Model_OracleV, "Bass", "Poly-Mod Sync Bass",
        "Aggressive Prophet-5 Poly-Mod Osc B -> Filter & Osc A Freq growling electro-rock bass.",
        { "POLYMOD", "CUTOFF", "SYNC", "DRIVE" }, {
            {"poly_mode", 1.0f}, {"osca_oct", -1.0f}, {"oscb_oct", -1.0f}, {"osca_warp_mode", 1.0f}, {"oscb_semi", 7.0f},
            {"osca_wt", 1.0f}, {"oscb_wt", 1.0f}, {"mod2_amt", 0.44f}, {"mod4_amt", 0.32f},
            {"flt_cutoff", 620.0f}, {"flt_res", 0.32f}, {"flt_drive", 0.38f}, {"mod1_amt", 0.58f},
            {"env1_attack", 0.003f}, {"env1_decay", 0.34f}, {"env1_sustain", 0.50f}, {"env1_release", 0.14f},
            {"env2_attack", 0.002f}, {"env2_decay", 0.22f}, {"env2_sustain", 0.10f}, {"fx_reverb_on", 0.0f}
        });
    pushPreset(list, Model_OracleV, "Bass", "Italo Octave Sequence Bass",
        "Driving 1983 European synth-disco octave bass with tight Filter Env decay & subtle chorus width.",
        { "CUTOFF", "DECAY", "OCTAVE", "CHORUS" }, {
            {"poly_mode", 1.0f}, {"osca_oct", -1.0f}, {"oscb_oct", 0.0f}, {"osca_wt", 3.0f}, {"oscb_wt", 1.0f},
            {"osca_level", 0.84f}, {"oscb_level", 0.46f}, {"flt_cutoff", 440.0f}, {"flt_res", 0.28f}, {"mod1_amt", 0.66f},
            {"env1_attack", 0.002f}, {"env1_decay", 0.26f}, {"env1_sustain", 0.34f}, {"env1_release", 0.10f},
            {"env2_attack", 0.002f}, {"env2_decay", 0.15f}, {"env2_sustain", 0.05f},
            {"fx_chorus_on", 1.0f}, {"fx_chorus_mix", 0.18f}, {"fx_reverb_on", 0.0f}
        });
    // --- KEYS (5) ---
    pushPreset(list, Model_OracleV, "Keys", "Prophet-5 Classic Brass",
        "The definitive 1978 Prophet-5 5-voice sawtooth poly brass with blooming CEM3320 filter swell & vintage drift.",
        { "CUTOFF", "SWELL", "VINTAGE", "HALL" }, {
            {"poly_mode", 0.0f}, {"vintage_drift", 0.34f}, {"osca_wt", 1.0f}, {"oscb_wt", 1.0f}, {"oscb_fine", 9.0f},
            {"osca_level", 0.78f}, {"oscb_level", 0.74f}, {"flt_mode", 1.0f}, {"flt_cutoff", 1150.0f}, {"flt_res", 0.18f},
            {"mod1_amt", 0.62f}, {"env1_attack", 0.025f}, {"env1_decay", 0.85f}, {"env1_sustain", 0.82f}, {"env1_release", 0.48f},
            {"env2_attack", 0.055f}, {"env2_decay", 0.78f}, {"env2_sustain", 0.32f},
            {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.76f}, {"fx_reverb_mix", 0.24f}
        });
    pushPreset(list, Model_OracleV, "Keys", "In The Air Dark Pad",
        "Phil Collins 1981 haunting dark Rev 2 SSM2040 moody Prophet-5 sustained pad with warm slow sweep.",
        { "CUTOFF", "VINTAGE", "BLOOM", "HALL" }, {
            {"poly_mode", 0.0f}, {"flt_mode", 0.0f}, {"vintage_drift", 0.44f}, {"osca_wt", 3.0f}, {"oscb_wt", 2.0f}, {"oscb_fine", 11.0f},
            {"flt_cutoff", 880.0f}, {"flt_res", 0.22f}, {"mod1_amt", 0.34f},
            {"env1_attack", 0.22f}, {"env1_decay", 1.50f}, {"env1_sustain", 0.86f}, {"env1_release", 1.65f},
            {"env2_attack", 0.45f}, {"env2_decay", 1.80f}, {"env2_sustain", 0.38f},
            {"fx_chorus_on", 1.0f}, {"fx_chorus_mix", 0.28f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.88f}, {"fx_reverb_mix", 0.36f}
        });
    pushPreset(list, Model_OracleV, "Keys", "Poly-Mod Metallic Clavi",
        "Iconic Prophet-5 Poly-Mod Osc B -> Filter FM bell-clavi keys inspired by Ryuichi Sakamoto & Japan.",
        { "POLYMOD", "CUTOFF", "DECAY", "SPACE" }, {
            {"poly_mode", 0.0f}, {"osca_wt", 2.0f}, {"oscb_wt", 2.0f}, {"oscb_semi", 12.0f}, {"oscb_level", 0.36f},
            {"mod4_amt", 0.56f}, {"flt_cutoff", 1650.0f}, {"flt_res", 0.30f}, {"mod1_amt", 0.52f},
            {"env1_attack", 0.004f}, {"env1_decay", 1.10f}, {"env1_sustain", 0.22f}, {"env1_release", 0.65f},
            {"env2_attack", 0.003f}, {"env2_decay", 0.48f}, {"env2_sustain", 0.08f},
            {"fx_delay_on", 1.0f}, {"fx_delay_mix", 0.22f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.26f}
        });
    pushPreset(list, Model_OracleV, "Keys", "Warm Vintage Electric Keys",
        "Creamy, softly filtered Prophet-5 Rev 4 hollow pulse+triangle electric piano keys for neo-soul & indie.",
        { "WARMTH", "VINTAGE", "PW", "ROOM" }, {
            {"poly_mode", 0.0f}, {"flt_mode", 0.0f}, {"vintage_drift", 0.38f}, {"osca_wt", 2.0f}, {"osca_wt_pos", 0.30f}, {"oscb_wt", 2.0f},
            {"osca_level", 0.76f}, {"oscb_level", 0.58f}, {"flt_cutoff", 1800.0f}, {"flt_res", 0.14f}, {"mod1_amt", 0.38f},
            {"env1_attack", 0.006f}, {"env1_decay", 1.35f}, {"env1_sustain", 0.34f}, {"env1_release", 0.58f},
            {"env2_attack", 0.005f}, {"env2_decay", 0.62f}, {"env2_sustain", 0.14f},
            {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.62f}, {"fx_reverb_mix", 0.22f}
        });
    pushPreset(list, Model_OracleV, "Keys", "Prophet Fifth Cathedral Organ",
        "Rich 1980s prog/synthpop Prophet-5 fifth-tuned dual-oscillator analog pipe organ with warm chorus.",
        { "FIFTH", "CUTOFF", "CHORUS", "HALL" }, {
            {"poly_mode", 0.0f}, {"osca_wt", 3.0f}, {"oscb_wt", 3.0f}, {"oscb_semi", 7.0f}, {"oscb_level", 0.52f},
            {"flt_cutoff", 3200.0f}, {"flt_res", 0.14f}, {"mod1_amt", 0.18f},
            {"env1_attack", 0.015f}, {"env1_decay", 0.40f}, {"env1_sustain", 0.90f}, {"env1_release", 0.42f},
            {"fx_chorus_on", 1.0f}, {"fx_chorus_mix", 0.30f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.84f}, {"fx_reverb_mix", 0.30f}
        });
    // --- LEAD (5) ---
    pushPreset(list, Model_OracleV, "Lead", "Cars Sync Ripper Lead",
        "Greg Hawkes / The Cars legendary Prophet-5 Osc A -> Osc B Hard-Sync tearing Filter-Env pitch sweep lead!",
        { "SYNC SWP", "CUTOFF", "DRIVE", "ECHO" }, {
            {"poly_mode", 1.0f}, {"glide_time", 0.055f}, {"osca_warp_mode", 1.0f}, {"osca_wt", 1.0f}, {"oscb_wt", 1.0f},
            {"oscb_semi", 7.0f}, {"mod2_amt", 0.68f}, {"flt_cutoff", 4200.0f}, {"flt_res", 0.24f}, {"flt_drive", 0.32f},
            {"env1_attack", 0.004f}, {"env1_decay", 0.50f}, {"env1_sustain", 0.82f}, {"env1_release", 0.24f},
            {"env2_attack", 0.012f}, {"env2_decay", 0.45f}, {"env2_sustain", 0.18f},
            {"fx_delay_on", 1.0f}, {"fx_delay_mix", 0.22f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.18f}
        });
    pushPreset(list, Model_OracleV, "Lead", "Subdivisions Poly Lead",
        "Geddy Lee / Rush iconic Prophet-5 cutting dual-saw polyphonic anthem lead with crisp resonance edge.",
        { "CUTOFF", "VINTAGE", "RES", "HALL" }, {
            {"poly_mode", 0.0f}, {"vintage_drift", 0.28f}, {"osca_wt", 3.0f}, {"oscb_wt", 1.0f}, {"oscb_fine", 10.0f},
            {"flt_cutoff", 3600.0f}, {"flt_res", 0.22f}, {"mod1_amt", 0.42f},
            {"env1_attack", 0.006f}, {"env1_decay", 0.55f}, {"env1_sustain", 0.82f}, {"env1_release", 0.35f},
            {"env2_attack", 0.008f}, {"env2_decay", 0.42f}, {"env2_sustain", 0.32f},
            {"fx_chorus_on", 1.0f}, {"fx_chorus_mix", 0.20f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.24f}
        });
    pushPreset(list, Model_OracleV, "Lead", "Prophet-5 Singing Whistle",
        "Silky, vocal-like high-resonance SSM2040 mono solo lead with smooth portamento & wheel vibrato.",
        { "CUTOFF", "RES", "GLIDE", "SPACE" }, {
            {"poly_mode", 2.0f}, {"glide_time", 0.095f}, {"flt_mode", 0.0f}, {"osca_wt", 2.0f}, {"oscb_wt", 2.0f}, {"oscb_oct", 1.0f}, {"oscb_level", 0.32f},
            {"flt_cutoff", 1650.0f}, {"flt_res", 0.58f}, {"mod1_amt", 0.26f}, {"lfo1_rate", 5.6f}, {"mod3_amt", 0.14f},
            {"env1_attack", 0.022f}, {"env1_decay", 0.60f}, {"env1_sustain", 0.86f}, {"env1_release", 0.38f},
            {"fx_delay_on", 1.0f}, {"fx_delay_mix", 0.24f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.26f}
        });
    pushPreset(list, Model_OracleV, "Lead", "Poly-Mod Sci-Fi FM Lead",
        "Wild audio-rate Poly-Mod Osc B -> Osc A exponential FM solo lead straight from John Carpenter scores.",
        { "FM AMT", "CUTOFF", "GLIDE", "ECHO" }, {
            {"poly_mode", 1.0f}, {"glide_time", 0.06f}, {"osca_wt", 1.0f}, {"oscb_wt", 2.0f}, {"oscb_semi", 12.0f}, {"oscb_level", 0.28f},
            {"mod2_amt", 0.48f}, {"mod4_amt", 0.42f}, {"flt_cutoff", 2800.0f}, {"flt_res", 0.32f}, {"mod1_amt", 0.38f},
            {"env1_attack", 0.005f}, {"env1_decay", 0.55f}, {"env1_sustain", 0.78f}, {"env1_release", 0.32f},
            {"fx_delay_on", 1.0f}, {"fx_delay_fb", 0.46f}, {"fx_delay_mix", 0.28f}
        });
    pushPreset(list, Model_OracleV, "Lead", "Everything In Its Right Lead",
        "Warm, intimate Thom Yorke / Radiohead softly rolled-off Prophet-5 saw+pulse melodic lead with vintage drift.",
        { "CUTOFF", "VINTAGE", "PW", "HALL" }, {
            {"poly_mode", 0.0f}, {"flt_mode", 0.0f}, {"vintage_drift", 0.46f}, {"osca_wt", 3.0f}, {"osca_wt_pos", 0.34f}, {"oscb_wt", 2.0f},
            {"flt_cutoff", 2150.0f}, {"flt_res", 0.16f}, {"mod1_amt", 0.30f},
            {"env1_attack", 0.014f}, {"env1_decay", 0.75f}, {"env1_sustain", 0.74f}, {"env1_release", 0.55f},
            {"fx_delay_on", 1.0f}, {"fx_delay_mix", 0.20f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.80f}, {"fx_reverb_mix", 0.28f}
        });

    // =========================================================================
    // 2. HELIOS 8 (1981 Roland Jupiter-8)
    // =========================================================================
    // --- BASS (5) ---
    pushPreset(list, Model_Helios8, "Bass", "JP-8 Unison Funk Bass",
        "Massive stacked Roland Jupiter-8 dual-VCO unison bass with snappy IR3109 24dB filter envelope.",
        { "CUTOFF", "ENV", "DETUNE", "PUNCH" }, {
            {"poly_mode", 1.0f}, {"glide_time", 0.035f}, {"osca_oct", -1.0f}, {"oscb_oct", -1.0f}, {"oscb_fine", 7.0f},
            {"flt_mode", 1.0f}, {"flt_cutoff", 520.0f}, {"flt_res", 0.24f}, {"flt_drive", 0.28f}, {"mod1_amt", 0.66f},
            {"env1_attack", 0.002f}, {"env1_decay", 0.34f}, {"env1_sustain", 0.52f}, {"env1_release", 0.13f},
            {"env2_attack", 0.002f}, {"env2_decay", 0.20f}, {"env2_sustain", 0.08f}, {"fx_reverb_on", 0.0f}
        });
    pushPreset(list, Model_Helios8, "Bass", "Rio 82 Octave Arpeggio Bass",
        "Nick Rhodes / Duran Duran iconic tight Jupiter-8 octave saw+pulse driving synthpop bass.",
        { "CUTOFF", "DECAY", "OCTAVE", "RES" }, {
            {"poly_mode", 1.0f}, {"osca_oct", -1.0f}, {"oscb_oct", 0.0f}, {"osca_wt", 0.0f}, {"oscb_wt", 1.0f}, {"oscb_level", 0.58f},
            {"flt_mode", 1.0f}, {"flt_cutoff", 580.0f}, {"flt_res", 0.30f}, {"mod1_amt", 0.68f},
            {"env1_attack", 0.002f}, {"env1_decay", 0.26f}, {"env1_sustain", 0.36f}, {"env1_release", 0.10f},
            {"env2_attack", 0.002f}, {"env2_decay", 0.15f}, {"env2_sustain", 0.06f}, {"fx_reverb_on", 0.0f}
        });
    pushPreset(list, Model_Helios8, "Bass", "12dB Punchy Disco Bass",
        "Crisp, open Roland Jupiter-8 12dB/oct filter mode slap-style disco & French-house bass.",
        { "CUTOFF", "12dB RES", "PW", "DRIVE" }, {
            {"poly_mode", 1.0f}, {"flt_mode", 0.0f}, {"osca_oct", -1.0f}, {"oscb_oct", -1.0f}, {"osca_wt", 1.0f}, {"osca_wt_pos", 0.32f},
            {"flt_cutoff", 640.0f}, {"flt_res", 0.28f}, {"flt_drive", 0.26f}, {"mod1_amt", 0.56f},
            {"env1_attack", 0.002f}, {"env1_decay", 0.30f}, {"env1_sustain", 0.44f}, {"env1_release", 0.12f},
            {"env2_attack", 0.002f}, {"env2_decay", 0.19f}, {"env2_sustain", 0.08f}, {"fx_reverb_on", 0.0f}
        });
    pushPreset(list, Model_Helios8, "Bass", "Deep Sub-Triangle JP8 Bass",
        "Rounded, heavyweight Jupiter-8 VCO-1 Saw + VCO-2 Triangle -1 oct studio sub foundation.",
        { "CUTOFF", "SUB", "WARMTH", "FAT" }, {
            {"poly_mode", 1.0f}, {"osca_oct", -1.0f}, {"oscb_oct", -1.0f}, {"osca_wt", 0.0f}, {"oscb_wt", 2.0f},
            {"osca_level", 0.72f}, {"oscb_level", 0.80f}, {"flt_mode", 1.0f}, {"flt_cutoff", 380.0f}, {"flt_res", 0.18f},
            {"flt_fat", 0.40f}, {"mod1_amt", 0.46f}, {"env1_attack", 0.004f}, {"env1_decay", 0.50f}, {"env1_sustain", 0.68f}, {"env1_release", 0.18f},
            {"fx_reverb_on", 0.0f}
        });
    pushPreset(list, Model_Helios8, "Bass", "Cross-Mod Electro Bass",
        "Metallic, biting Jupiter-8 VCO-2 -> VCO-1 Cross-Modulated electro-funk bassline.",
        { "X-MOD", "CUTOFF", "RES", "DRIVE" }, {
            {"poly_mode", 1.0f}, {"osca_oct", -1.0f}, {"oscb_oct", -1.0f}, {"oscb_semi", 7.0f}, {"osca_warp_amt", 0.36f},
            {"flt_mode", 1.0f}, {"flt_cutoff", 620.0f}, {"flt_res", 0.34f}, {"flt_drive", 0.34f}, {"mod1_amt", 0.60f},
            {"env1_attack", 0.002f}, {"env1_decay", 0.30f}, {"env1_sustain", 0.46f}, {"env1_release", 0.12f},
            {"env2_attack", 0.002f}, {"env2_decay", 0.18f}, {"env2_sustain", 0.08f}, {"fx_reverb_on", 0.0f}
        });
    // --- KEYS (5) ---
    pushPreset(list, Model_Helios8, "Keys", "Save A Prayer JP-8 Brass",
        "Signature 1981 Roland Jupiter-8 shimmering wide poly brass with 12dB airy top end & dual-VCO sheen.",
        { "CUTOFF", "SWELL", "CHORUS", "HALL" }, {
            {"poly_mode", 0.0f}, {"flt_mode", 0.0f}, {"osca_wt", 0.0f}, {"oscb_wt", 0.0f}, {"oscb_fine", 8.0f},
            {"flt_cutoff", 1600.0f}, {"flt_res", 0.16f}, {"mod1_amt", 0.56f},
            {"env1_attack", 0.022f}, {"env1_decay", 0.90f}, {"env1_sustain", 0.84f}, {"env1_release", 0.55f},
            {"env2_attack", 0.048f}, {"env2_decay", 0.82f}, {"env2_sustain", 0.36f},
            {"fx_chorus_on", 1.0f}, {"fx_chorus_mix", 0.28f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.78f}, {"fx_reverb_mix", 0.28f}
        });
    pushPreset(list, Model_Helios8, "Keys", "Lush JP-8 Dual Strings",
        "Silky Hollywood 80s Jupiter-8 PWM string ensemble with slow attack bloom & lush stereo chorus.",
        { "CUTOFF", "PWM", "CHORUS", "HALL" }, {
            {"poly_mode", 0.0f}, {"flt_mode", 0.0f}, {"osca_wt", 1.0f}, {"oscb_wt", 0.0f}, {"osca_wt_pos", 0.42f}, {"oscb_fine", 11.0f},
            {"flt_cutoff", 2400.0f}, {"flt_res", 0.14f}, {"mod1_amt", 0.30f},
            {"env1_attack", 0.24f}, {"env1_decay", 1.35f}, {"env1_sustain", 0.86f}, {"env1_release", 1.45f},
            {"fx_chorus_on", 1.0f}, {"fx_chorus_mix", 0.42f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.88f}, {"fx_reverb_mix", 0.34f}
        });
    pushPreset(list, Model_Helios8, "Keys", "80s Pop Glass Poly Keys",
        "Sparkling Michael Jackson / Human Nature style Jupiter-8 crisp plucked poly keys with bright 12dB chime.",
        { "CUTOFF", "DECAY", "X-MOD", "DELAY" }, {
            {"poly_mode", 0.0f}, {"flt_mode", 0.0f}, {"osca_wt", 1.0f}, {"oscb_wt", 2.0f}, {"oscb_oct", 1.0f}, {"osca_warp_amt", 0.18f},
            {"flt_cutoff", 2800.0f}, {"flt_res", 0.20f}, {"mod1_amt", 0.44f},
            {"env1_attack", 0.004f}, {"env1_decay", 1.15f}, {"env1_sustain", 0.28f}, {"env1_release", 0.65f},
            {"env2_attack", 0.003f}, {"env2_decay", 0.42f}, {"env2_sustain", 0.12f},
            {"fx_delay_on", 1.0f}, {"fx_delay_mix", 0.22f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.26f}
        });
    pushPreset(list, Model_Helios8, "Keys", "Warm Dual-Layer Pad",
        "Huge bi-timbral Roland Jupiter-8 octave pad with warm 24dB IR3109 filter & dreamy stereo tail.",
        { "CUTOFF", "DETUNE", "CHORUS", "HALL" }, {
            {"poly_mode", 0.0f}, {"flt_mode", 1.0f}, {"osca_wt", 0.0f}, {"oscb_wt", 1.0f}, {"oscb_oct", -1.0f}, {"oscb_fine", 9.0f},
            {"flt_cutoff", 1450.0f}, {"flt_res", 0.18f}, {"mod1_amt", 0.38f},
            {"env1_attack", 0.22f}, {"env1_decay", 1.60f}, {"env1_sustain", 0.86f}, {"env1_release", 1.55f},
            {"fx_chorus_on", 1.0f}, {"fx_chorus_mix", 0.36f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.90f}, {"fx_reverb_mix", 0.36f}
        });
    pushPreset(list, Model_Helios8, "Keys", "Cross-Mod Bell Piano",
        "Classic Jupiter-8 Cross-Modulation metallic electric piano/bell hybrid with sparkling attack.",
        { "X-MOD", "CUTOFF", "DECAY", "HALL" }, {
            {"poly_mode", 0.0f}, {"flt_mode", 0.0f}, {"osca_wt", 2.0f}, {"oscb_wt", 2.0f}, {"oscb_semi", 12.0f}, {"osca_warp_amt", 0.42f},
            {"flt_cutoff", 3600.0f}, {"flt_res", 0.16f}, {"mod1_amt", 0.40f},
            {"env1_attack", 0.003f}, {"env1_decay", 1.45f}, {"env1_sustain", 0.20f}, {"env1_release", 0.85f},
            {"fx_chorus_on", 1.0f}, {"fx_chorus_mix", 0.26f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.30f}
        });
    // --- LEAD (5) ---
    pushPreset(list, Model_Helios8, "Lead", "JP-8 Dual Saw Anthem Lead",
        "Soaring 1980s stadium synthpop dual-saw Jupiter-8 lead with lush detune & crisp stereo delay.",
        { "CUTOFF", "DETUNE", "DELAY", "HALL" }, {
            {"poly_mode", 0.0f}, {"flt_mode", 0.0f}, {"osca_wt", 0.0f}, {"oscb_wt", 0.0f}, {"oscb_fine", 11.0f},
            {"flt_cutoff", 5200.0f}, {"flt_res", 0.18f}, {"mod1_amt", 0.34f},
            {"env1_attack", 0.005f}, {"env1_decay", 0.55f}, {"env1_sustain", 0.84f}, {"env1_release", 0.36f},
            {"fx_delay_on", 1.0f}, {"fx_delay_mix", 0.24f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.24f}
        });
    pushPreset(list, Model_Helios8, "Lead", "Jupiter Hard-Sync Screamer",
        "Searing Roland Jupiter-8 VCO-1 -> VCO-2 Hard-Sync mono lead with dramatic pitch-envelope tear.",
        { "SYNC", "CUTOFF", "GLIDE", "ECHO" }, {
            {"poly_mode", 1.0f}, {"glide_time", 0.055f}, {"osca_warp_mode", 1.0f}, {"oscb_semi", 7.0f}, {"osca_warp_amt", 0.48f},
            {"flt_mode", 1.0f}, {"flt_cutoff", 4400.0f}, {"flt_res", 0.28f}, {"flt_drive", 0.34f}, {"mod1_amt", 0.46f},
            {"env1_attack", 0.004f}, {"env1_decay", 0.50f}, {"env1_sustain", 0.82f}, {"env1_release", 0.25f},
            {"fx_delay_on", 1.0f}, {"fx_delay_mix", 0.24f}
        });
    pushPreset(list, Model_Helios8, "Lead", "Silky Portamento Solo",
        "Expressive legato square+triangle Jupiter-8 mono solo with smooth glide & musical vibrato.",
        { "CUTOFF", "GLIDE", "VIBRATO", "HALL" }, {
            {"poly_mode", 2.0f}, {"glide_time", 0.09f}, {"osca_wt", 1.0f}, {"oscb_wt", 2.0f}, {"osca_wt_pos", 0.46f},
            {"flt_mode", 1.0f}, {"flt_cutoff", 2400.0f}, {"flt_res", 0.26f}, {"lfo1_rate", 5.5f},
            {"env1_attack", 0.012f}, {"env1_decay", 0.60f}, {"env1_sustain", 0.86f}, {"env1_release", 0.34f},
            {"fx_delay_on", 1.0f}, {"fx_delay_mix", 0.22f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.26f}
        });
    pushPreset(list, Model_Helios8, "Lead", "Cross-Mod Sci-Fi Lead",
        "Bright, metallic Jupiter-8 Cross-Mod lead cutting cleanly through dense electro & film mixes.",
        { "X-MOD", "CUTOFF", "RES", "DELAY" }, {
            {"poly_mode", 1.0f}, {"glide_time", 0.045f}, {"osca_wt", 0.0f}, {"oscb_wt", 2.0f}, {"oscb_semi", 12.0f}, {"osca_warp_amt", 0.56f},
            {"flt_mode", 0.0f}, {"flt_cutoff", 3800.0f}, {"flt_res", 0.32f}, {"mod1_amt", 0.42f},
            {"env1_attack", 0.004f}, {"env1_decay", 0.50f}, {"env1_sustain", 0.78f}, {"env1_release", 0.28f},
            {"fx_delay_on", 1.0f}, {"fx_delay_mix", 0.26f}
        });
    pushPreset(list, Model_Helios8, "Lead", "Arp-Ready Bright Poly Lead",
        "Crisp, glassy 1982 Roland Jupiter-8 short-decay arpeggio/hook lead with punchy 12dB snap.",
        { "CUTOFF", "DECAY", "CHORUS", "DELAY" }, {
            {"poly_mode", 0.0f}, {"flt_mode", 0.0f}, {"osca_wt", 0.0f}, {"oscb_wt", 1.0f}, {"oscb_oct", 1.0f}, {"oscb_level", 0.42f},
            {"flt_cutoff", 2600.0f}, {"flt_res", 0.24f}, {"mod1_amt", 0.58f},
            {"env1_attack", 0.003f}, {"env1_decay", 0.42f}, {"env1_sustain", 0.36f}, {"env1_release", 0.28f},
            {"env2_attack", 0.002f}, {"env2_decay", 0.24f}, {"env2_sustain", 0.10f},
            {"fx_chorus_on", 1.0f}, {"fx_chorus_mix", 0.24f}, {"fx_delay_on", 1.0f}, {"fx_delay_mix", 0.24f}
        });

    // =========================================================================
    // 3. SOLSTICE 80 (1977 Yamaha CS-80)
    // =========================================================================
    // --- BASS (5) ---
    pushPreset(list, Model_Solstice80, "Bass", "Vangelis Deep CS Sub",
        "Monumental 1977 Yamaha CS-80 dual-channel sub foundation with warm 12dB LPF + sine reinforcement.",
        { "BRILL", "HPF", "SUB", "HALL" }, {
            {"poly_mode", 1.0f}, {"osca_oct", -1.0f}, {"oscb_oct", -1.0f}, {"sub_on", 1.0f}, {"sub_level", 0.52f},
            {"flt_cutoff", 460.0f}, {"flt_res", 0.18f}, {"flt2_cutoff", 32.0f}, {"mod1_amt", 0.42f},
            {"env1_attack", 0.010f}, {"env1_decay", 0.65f}, {"env1_sustain", 0.78f}, {"env1_release", 0.32f},
            {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.72f}, {"fx_reverb_mix", 0.14f}
        });
    pushPreset(list, Model_Solstice80, "Bass", "Blade Runner Dark Drone Bass",
        "Brooding cinematic dystopian CS-80 detuned dual-layer bass with resonant HPF/LPF body & cathedral hall.",
        { "BRILL", "RES", "DETUNE", "HALL" }, {
            {"poly_mode", 1.0f}, {"osca_oct", -1.0f}, {"oscb_oct", -1.0f}, {"oscb_fine", 12.0f}, {"vintage_drift", 0.36f},
            {"flt_cutoff", 620.0f}, {"flt_res", 0.32f}, {"flt2_cutoff", 55.0f}, {"mod1_amt", 0.48f},
            {"env1_attack", 0.045f}, {"env1_decay", 1.10f}, {"env1_sustain", 0.86f}, {"env1_release", 0.85f},
            {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.90f}, {"fx_reverb_mix", 0.28f}
        });
    pushPreset(list, Model_Solstice80, "Bass", "Toto 82 CS-80 Funk Bass",
        "Tight, punchy Steve Porcaro / Toto dual-channel CS-80 saw+pulse studio funk bass.",
        { "BRILL", "PUNCH", "RES", "PW" }, {
            {"poly_mode", 1.0f}, {"osca_oct", -1.0f}, {"oscb_oct", -1.0f}, {"osca_wt", 3.0f}, {"oscb_wt", 1.0f},
            {"flt_cutoff", 720.0f}, {"flt_res", 0.26f}, {"flt2_cutoff", 40.0f}, {"mod1_amt", 0.60f},
            {"env1_attack", 0.004f}, {"env1_decay", 0.32f}, {"env1_sustain", 0.48f}, {"env1_release", 0.14f},
            {"env2_attack", 0.003f}, {"env2_decay", 0.20f}, {"env2_sustain", 0.14f}, {"fx_reverb_on", 0.0f}
        });
    pushPreset(list, Model_Solstice80, "Bass", "Resonant Dual-Filter CS Bass",
        "Characterful CS-80 high-pass resonant bump + 12dB low-pass sweep bass for progressive rock & synthwave.",
        { "HPF BUMP", "LPF", "RES", "DRIVE" }, {
            {"poly_mode", 1.0f}, {"osca_oct", -1.0f}, {"oscb_oct", -1.0f}, {"flt2_cutoff", 110.0f}, {"flt2_res", 0.52f},
            {"flt_cutoff", 680.0f}, {"flt_res", 0.36f}, {"flt_drive", 0.28f}, {"mod1_amt", 0.56f},
            {"env1_attack", 0.004f}, {"env1_decay", 0.38f}, {"env1_sustain", 0.56f}, {"env1_release", 0.16f},
            {"fx_reverb_on", 0.0f}
        });
    pushPreset(list, Model_Solstice80, "Bass", "Ring-Mod Cyber CS Bass",
        "Menacing CS-80 built-in Ring Modulator sci-fi cinematic bass with dark low-pass roar.",
        { "RING MOD", "BRILL", "RES", "SPACE" }, {
            {"poly_mode", 1.0f}, {"osca_oct", -1.0f}, {"oscb_oct", -1.0f}, {"flt2_on", 1.0f}, {"osca_warp_amt", 0.44f},
            {"flt_cutoff", 760.0f}, {"flt_res", 0.30f}, {"mod1_amt", 0.52f},
            {"env1_attack", 0.005f}, {"env1_decay", 0.42f}, {"env1_sustain", 0.60f}, {"env1_release", 0.20f},
            {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.72f}, {"fx_reverb_mix", 0.18f}
        });
    // --- KEYS (5) ---
    pushPreset(list, Model_Solstice80, "Keys", "Blade Runner CS Brass",
        "The most legendary synth sound in cinema history: Vangelis 1982 CS-80 swelling dual-channel brass + Lexicon 224 hall.",
        { "BRILL", "SWELL", "DETUNE", "224 HALL" }, {
            {"poly_mode", 0.0f}, {"vintage_drift", 0.38f}, {"osca_wt", 3.0f}, {"oscb_wt", 3.0f}, {"oscb_fine", 12.0f},
            {"flt_cutoff", 1350.0f}, {"flt_res", 0.22f}, {"flt2_cutoff", 85.0f}, {"mod1_amt", 0.64f},
            {"env1_attack", 0.14f}, {"env1_decay", 1.40f}, {"env1_sustain", 0.86f}, {"env1_release", 1.80f},
            {"env2_attack", 0.22f}, {"env2_decay", 1.30f}, {"env2_sustain", 0.42f},
            {"fx_chorus_on", 1.0f}, {"fx_chorus_mix", 0.32f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.94f}, {"fx_reverb_mix", 0.44f}
        });
    pushPreset(list, Model_Solstice80, "Keys", "Vangelis Ethereal Strings",
        "Sweeping, organic Yamaha CS-80 lush dual-channel film strings with warm chorus & expansive hall.",
        { "BRILL", "CHORUS", "ATTACK", "HALL" }, {
            {"poly_mode", 0.0f}, {"vintage_drift", 0.34f}, {"osca_wt", 3.0f}, {"oscb_wt", 1.0f}, {"oscb_oct", 1.0f}, {"oscb_level", 0.42f},
            {"flt_cutoff", 2200.0f}, {"flt_res", 0.16f}, {"mod1_amt", 0.36f},
            {"env1_attack", 0.24f}, {"env1_decay", 1.50f}, {"env1_sustain", 0.88f}, {"env1_release", 1.75f},
            {"fx_chorus_on", 1.0f}, {"fx_chorus_mix", 0.38f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.92f}, {"fx_reverb_mix", 0.40f}
        });
    pushPreset(list, Model_Solstice80, "Keys", "CS-80 Electric Piano",
        "Iconic 1977 Yamaha CS-80 warm preset electric piano with sine-reinforced low end & gentle tremolo.",
        { "BRILL", "TREMOLO", "SINE", "ROOM" }, {
            {"poly_mode", 0.0f}, {"osca_wt", 2.0f}, {"oscb_wt", 2.0f}, {"sub_on", 1.0f}, {"sub_level", 0.42f},
            {"flt_cutoff", 1850.0f}, {"flt_res", 0.14f}, {"mod1_amt", 0.44f},
            {"env1_attack", 0.005f}, {"env1_decay", 1.40f}, {"env1_sustain", 0.28f}, {"env1_release", 0.65f},
            {"env2_attack", 0.004f}, {"env2_decay", 0.55f}, {"env2_sustain", 0.14f},
            {"fx_chorus_on", 1.0f}, {"fx_chorus_mix", 0.22f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.68f}, {"fx_reverb_mix", 0.26f}
        });
    pushPreset(list, Model_Solstice80, "Keys", "Poly-AT Angelic Choir",
        "Expressive CS-80 dual-filter vocal formant pad that blooms under polyphonic aftertouch & ribbon.",
        { "FORMANT", "BRILL", "AT BLOOM", "HALL" }, {
            {"poly_mode", 0.0f}, {"osca_wt", 3.0f}, {"oscb_wt", 2.0f}, {"flt2_cutoff", 320.0f}, {"flt2_res", 0.44f},
            {"flt_cutoff", 1750.0f}, {"flt_res", 0.34f}, {"mod1_amt", 0.32f},
            {"env1_attack", 0.22f}, {"env1_decay", 1.60f}, {"env1_sustain", 0.86f}, {"env1_release", 1.60f},
            {"fx_chorus_on", 1.0f}, {"fx_chorus_mix", 0.34f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.92f}, {"fx_reverb_mix", 0.42f}
        });
    pushPreset(list, Model_Solstice80, "Keys", "Cinema Harp Pluck Keys",
        "Delicate, sparkling Yamaha CS-80 plucked harp/clavichord keys with crisp resonant decay.",
        { "PLUCK", "BRILL", "DELAY", "HALL" }, {
            {"poly_mode", 0.0f}, {"osca_wt", 1.0f}, {"oscb_wt", 2.0f}, {"oscb_oct", 1.0f}, {"oscb_level", 0.46f},
            {"flt_cutoff", 2600.0f}, {"flt_res", 0.24f}, {"mod1_amt", 0.52f},
            {"env1_attack", 0.004f}, {"env1_decay", 1.25f}, {"env1_sustain", 0.16f}, {"env1_release", 0.75f},
            {"env2_attack", 0.003f}, {"env2_decay", 0.42f}, {"env2_sustain", 0.10f},
            {"fx_delay_on", 1.0f}, {"fx_delay_mix", 0.24f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.84f}, {"fx_reverb_mix", 0.34f}
        });
    // --- LEAD (5) ---
    pushPreset(list, Model_Solstice80, "Lead", "Blade Runner Blues Lead",
        "Emotional Vangelis CS-80 weeping mono/poly brass-horn solo with ribbon glide & vast 224 reverb.",
        { "BRILL", "GLIDE", "VIBRATO", "224 HALL" }, {
            {"poly_mode", 2.0f}, {"glide_time", 0.095f}, {"osca_wt", 3.0f}, {"oscb_wt", 1.0f}, {"oscb_fine", 9.0f},
            {"flt_cutoff", 1650.0f}, {"flt_res", 0.26f}, {"mod1_amt", 0.54f}, {"lfo1_rate", 5.2f},
            {"env1_attack", 0.045f}, {"env1_decay", 0.90f}, {"env1_sustain", 0.86f}, {"env1_release", 1.20f},
            {"env2_attack", 0.085f}, {"env2_decay", 0.75f}, {"env2_sustain", 0.38f},
            {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.94f}, {"fx_reverb_mix", 0.42f}
        });
    pushPreset(list, Model_Solstice80, "Lead", "Ring-Mod Alien CS Lead",
        "Iconic Yamaha CS-80 front-panel Ring Modulator sci-fi metallic lead with eerie pitch glide.",
        { "RING MOD", "BRILL", "GLIDE", "ECHO" }, {
            {"poly_mode", 1.0f}, {"glide_time", 0.08f}, {"flt2_on", 1.0f}, {"osca_warp_amt", 0.68f},
            {"flt_cutoff", 2800.0f}, {"flt_res", 0.28f}, {"mod1_amt", 0.44f},
            {"env1_attack", 0.012f}, {"env1_decay", 0.80f}, {"env1_sustain", 0.78f}, {"env1_release", 0.65f},
            {"fx_delay_on", 1.0f}, {"fx_delay_mix", 0.28f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.32f}
        });
    pushPreset(list, Model_Solstice80, "Lead", "Chariots Bright Poly Lead",
        "Triumphant 1981 Vangelis CS-80 soaring polyphonic melody lead with crystal brilliance.",
        { "BRILL", "SWELL", "CHORUS", "HALL" }, {
            {"poly_mode", 0.0f}, {"osca_wt", 3.0f}, {"oscb_wt", 3.0f}, {"oscb_oct", 1.0f}, {"oscb_level", 0.38f},
            {"flt_cutoff", 3200.0f}, {"flt_res", 0.18f}, {"mod1_amt", 0.46f},
            {"env1_attack", 0.018f}, {"env1_decay", 0.75f}, {"env1_sustain", 0.84f}, {"env1_release", 0.65f},
            {"fx_chorus_on", 1.0f}, {"fx_chorus_mix", 0.26f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.86f}, {"fx_reverb_mix", 0.34f}
        });
    pushPreset(list, Model_Solstice80, "Lead", "Expressive Aftertouch Horn",
        "Warm, intimate Yamaha CS-80 French-horn solo lead that sings dramatically with touch & pressure.",
        { "BRILL", "AT SWELL", "WARMTH", "HALL" }, {
            {"poly_mode", 2.0f}, {"glide_time", 0.06f}, {"osca_wt", 1.0f}, {"oscb_wt", 2.0f},
            {"flt_cutoff", 1250.0f}, {"flt_res", 0.24f}, {"mod1_amt", 0.50f},
            {"env1_attack", 0.042f}, {"env1_decay", 0.70f}, {"env1_sustain", 0.86f}, {"env1_release", 0.55f},
            {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.82f}, {"fx_reverb_mix", 0.32f}
        });
    pushPreset(list, Model_Solstice80, "Lead", "Ribbon Glide Synth Violin",
        "Expressive CS-80 bowed saw+narrow-pulse solo string lead built for ribbon pitch-glides.",
        { "BOW", "BRILL", "VIBRATO", "HALL" }, {
            {"poly_mode", 2.0f}, {"glide_time", 0.075f}, {"osca_wt", 2.0f}, {"osca_wt_pos", 0.78f}, {"oscb_wt", 1.0f},
            {"flt_cutoff", 2800.0f}, {"flt_res", 0.22f}, {"flt2_cutoff", 180.0f}, {"lfo1_rate", 5.8f},
            {"env1_attack", 0.055f}, {"env1_decay", 0.65f}, {"env1_sustain", 0.88f}, {"env1_release", 0.52f},
            {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.82f}, {"fx_reverb_mix", 0.32f}
        });

    // =========================================================================
    // 4. AURELIA 106 (1982/84 Roland Juno-60 / 106)
    // =========================================================================
    // --- BASS (5) ---
    pushPreset(list, Model_Aurelia106, "Bass", "Juno Sub-Osc House Bass",
        "Classic 1984 Roland Juno-106 DCO Saw + Square Sub-Oscillator punchy Chicago house bass.",
        { "CUTOFF", "SUB", "ENV", "HPF" }, {
            {"poly_mode", 1.0f}, {"osca_oct", -1.0f}, {"sub_on", 1.0f}, {"sub_level", 0.68f}, {"sub_shape", 0.0f},
            {"flt_cutoff", 480.0f}, {"flt_res", 0.22f}, {"mod1_amt", 0.64f}, {"flt2_cutoff", 24.0f},
            {"env1_attack", 0.002f}, {"env1_decay", 0.34f}, {"env1_sustain", 0.48f}, {"env1_release", 0.12f},
            {"fx_chorus_on", 0.0f}, {"fx_reverb_on", 0.0f}
        });
    pushPreset(list, Model_Aurelia106, "Bass", "80s Synthwave Pluck Bass",
        "Tight, driving Juno-60 16th-note pulse+saw+sub arpeggio bass with Chorus I glue.",
        { "CUTOFF", "DECAY", "SUB", "CHORUS" }, {
            {"poly_mode", 1.0f}, {"osca_oct", -1.0f}, {"osca_wt", 3.0f}, {"sub_on", 1.0f}, {"sub_level", 0.56f}, {"sub_shape", 1.0f},
            {"flt_cutoff", 440.0f}, {"flt_res", 0.26f}, {"mod1_amt", 0.70f},
            {"env1_attack", 0.002f}, {"env1_decay", 0.22f}, {"env1_sustain", 0.26f}, {"env1_release", 0.10f},
            {"fx_reverb_on", 0.0f}
        });
    pushPreset(list, Model_Aurelia106, "Bass", "Deep HPF-Boost Juno Sub",
        "Legendary Roland Juno-106 HPF Position 0 (+4 dB 65 Hz sub boost!) thick rounded analog bass.",
        { "CUTOFF", "SUB BOOST", "RES", "WARMTH" }, {
            {"poly_mode", 1.0f}, {"osca_oct", -1.0f}, {"sub_on", 1.0f}, {"sub_level", 0.78f}, {"sub_shape", 0.0f},
            {"flt2_cutoff", 20.0f}, {"flt_cutoff", 340.0f}, {"flt_res", 0.18f}, {"mod1_amt", 0.48f},
            {"env1_attack", 0.003f}, {"env1_decay", 0.48f}, {"env1_sustain", 0.66f}, {"env1_release", 0.16f},
            {"fx_reverb_on", 0.0f}
        });
    pushPreset(list, Model_Aurelia106, "Bass", "Tight Electro Boogie Bass",
        "Snappy 1983 electro-funk Juno PWM + Sub-Oscillator rubbery bassline.",
        { "CUTOFF", "PWM", "ENV", "SUB" }, {
            {"poly_mode", 1.0f}, {"osca_oct", -1.0f}, {"osca_wt", 2.0f}, {"osca_wt_pos", 0.34f}, {"sub_on", 1.0f}, {"sub_level", 0.62f}, {"sub_shape", 0.0f},
            {"flt_cutoff", 560.0f}, {"flt_res", 0.30f}, {"mod1_amt", 0.68f},
            {"env1_attack", 0.002f}, {"env1_decay", 0.28f}, {"env1_sustain", 0.38f}, {"env1_release", 0.11f},
            {"fx_reverb_on", 0.0f}
        });
    pushPreset(list, Model_Aurelia106, "Bass", "IR3109 Self-Osc 808 Boom",
        "Pure resonant IR3109 24dB filter bass thump inspired by classic Juno-106 sub-kick basslines.",
        { "CUTOFF", "RES BOOM", "DECAY", "SUB" }, {
            {"poly_mode", 1.0f}, {"osca_oct", -1.0f}, {"sub_on", 1.0f}, {"sub_level", 0.64f}, {"sub_shape", 0.0f},
            {"flt_cutoff", 220.0f}, {"flt_res", 0.72f}, {"mod1_amt", 0.52f},
            {"env1_attack", 0.002f}, {"env1_decay", 0.62f}, {"env1_sustain", 0.30f}, {"env1_release", 0.22f},
            {"fx_reverb_on", 0.0f}
        });
    // --- KEYS (5) ---
    pushPreset(list, Model_Aurelia106, "Keys", "Juno-60 Warm Dream Pad",
        "Iconic 1982 Roland Juno-60 lush MN3009 BBD Chorus II warm floating analog dream pad.",
        { "CUTOFF", "CHORUS II", "PWM", "HALL" }, {
            {"poly_mode", 0.0f}, {"osca_wt", 3.0f}, {"sub_on", 1.0f}, {"sub_level", 0.36f}, {"sub_shape", 2.0f},
            {"flt_cutoff", 1450.0f}, {"flt_res", 0.18f}, {"mod1_amt", 0.38f},
            {"env1_attack", 0.22f}, {"env1_decay", 1.40f}, {"env1_sustain", 0.86f}, {"env1_release", 1.45f},
            {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.86f}, {"fx_reverb_mix", 0.32f}
        });
    pushPreset(list, Model_Aurelia106, "Keys", "BBD Chorus I+II Strings",
        "Ultra-lush dual-BBD Juno-60 Chorus I+II swirling vintage string ensemble.",
        { "CUTOFF", "BBD I+II", "PWM", "HALL" }, {
            {"poly_mode", 0.0f}, {"osca_wt", 3.0f}, {"osca_warp_amt", 0.48f}, {"sub_shape", 3.0f}, {"sub_level", 0.24f},
            {"flt_cutoff", 2600.0f}, {"flt_res", 0.14f}, {"mod1_amt", 0.26f},
            {"env1_attack", 0.24f}, {"env1_decay", 1.25f}, {"env1_sustain", 0.88f}, {"env1_release", 1.35f},
            {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.84f}, {"fx_reverb_mix", 0.30f}
        });
    pushPreset(list, Model_Aurelia106, "Keys", "Soft Lo-Fi Juno Keys",
        "Tame Impala / Mac DeMarco iconic warm Chorus I Roland Juno-106 dreamy indie poly keys.",
        { "CUTOFF", "CHORUS I", "WARMTH", "ROOM" }, {
            {"poly_mode", 0.0f}, {"vintage_drift", 0.36f}, {"osca_wt", 2.0f}, {"osca_wt_pos", 0.36f}, {"sub_shape", 1.0f}, {"sub_level", 0.30f},
            {"flt_cutoff", 1650.0f}, {"flt_res", 0.16f}, {"mod1_amt", 0.40f},
            {"env1_attack", 0.008f}, {"env1_decay", 1.15f}, {"env1_sustain", 0.42f}, {"env1_release", 0.62f},
            {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.68f}, {"fx_reverb_mix", 0.24f}
        });
    pushPreset(list, Model_Aurelia106, "Keys", "Juno-60 Classic Poly Brass",
        "Punchy, shimmering 1980s synthpop Juno sawtooth brass with Chorus I width & crisp IR3109 bite.",
        { "CUTOFF", "SWELL", "CHORUS I", "HALL" }, {
            {"poly_mode", 0.0f}, {"osca_wt", 1.0f}, {"sub_on", 1.0f}, {"sub_level", 0.28f}, {"sub_shape", 1.0f},
            {"flt_cutoff", 1350.0f}, {"flt_res", 0.20f}, {"mod1_amt", 0.60f},
            {"env1_attack", 0.024f}, {"env1_decay", 0.78f}, {"env1_sustain", 0.78f}, {"env1_release", 0.45f},
            {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.74f}, {"fx_reverb_mix", 0.24f}
        });
    pushPreset(list, Model_Aurelia106, "Keys", "Glass PWM Electric Piano",
        "Delicate, sparkling Juno-106 narrow-pulse electric piano with soft chorus shimmer.",
        { "CUTOFF", "PW", "CHORUS", "DELAY" }, {
            {"poly_mode", 0.0f}, {"osca_wt", 2.0f}, {"osca_wt_pos", 0.20f}, {"sub_on", 1.0f}, {"sub_level", 0.34f}, {"sub_shape", 1.0f},
            {"flt_cutoff", 2400.0f}, {"flt_res", 0.14f}, {"mod1_amt", 0.44f},
            {"env1_attack", 0.004f}, {"env1_decay", 1.35f}, {"env1_sustain", 0.24f}, {"env1_release", 0.65f},
            {"fx_delay_on", 1.0f}, {"fx_delay_mix", 0.18f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.24f}
        });
    // --- LEAD (5) ---
    pushPreset(list, Model_Aurelia106, "Lead", "A-ha Synthpop Hook Lead",
        "Bright, infectious 1985 Scandinavian synthpop Juno-60 saw+pulse+sub Chorus I melody lead.",
        { "CUTOFF", "CHORUS", "SUB", "DELAY" }, {
            {"poly_mode", 0.0f}, {"osca_wt", 3.0f}, {"sub_on", 1.0f}, {"sub_level", 0.32f}, {"sub_shape", 1.0f},
            {"flt_cutoff", 4200.0f}, {"flt_res", 0.18f}, {"mod1_amt", 0.38f},
            {"env1_attack", 0.004f}, {"env1_decay", 0.48f}, {"env1_sustain", 0.78f}, {"env1_release", 0.32f},
            {"fx_delay_on", 1.0f}, {"fx_delay_mix", 0.22f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.22f}
        });
    pushPreset(list, Model_Aurelia106, "Lead", "PWM Chorus Singing Lead",
        "Thick animated Juno-60 LFO-PWM solo lead drenched in BBD Chorus II & tape delay.",
        { "PWM", "CUTOFF", "CHORUS II", "ECHO" }, {
            {"poly_mode", 2.0f}, {"glide_time", 0.065f}, {"osca_wt", 2.0f}, {"osca_warp_amt", 0.62f}, {"sub_shape", 2.0f},
            {"flt_cutoff", 3200.0f}, {"flt_res", 0.24f}, {"mod1_amt", 0.34f},
            {"env1_attack", 0.008f}, {"env1_decay", 0.55f}, {"env1_sustain", 0.84f}, {"env1_release", 0.36f},
            {"fx_delay_on", 1.0f}, {"fx_delay_mix", 0.24f}
        });
    pushPreset(list, Model_Aurelia106, "Lead", "IR3109 Resonant Solo",
        "Liquid, vocal-like high-resonance Juno-106 mono lead with smooth portamento.",
        { "CUTOFF", "RES", "GLIDE", "SPACE" }, {
            {"poly_mode", 2.0f}, {"glide_time", 0.08f}, {"osca_wt", 1.0f}, {"sub_shape", 1.0f},
            {"flt_cutoff", 1650.0f}, {"flt_res", 0.56f}, {"mod1_amt", 0.42f},
            {"env1_attack", 0.006f}, {"env1_decay", 0.50f}, {"env1_sustain", 0.82f}, {"env1_release", 0.30f},
            {"fx_delay_on", 1.0f}, {"fx_delay_mix", 0.22f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.22f}
        });
    pushPreset(list, Model_Aurelia106, "Lead", "Dreamy Arp Pluck Lead",
        "Crisp, sparkling Stranger Things / synthwave Juno-60 short-decay arpeggio pluck lead.",
        { "CUTOFF", "DECAY", "CHORUS", "DELAY" }, {
            {"poly_mode", 0.0f}, {"osca_wt", 3.0f}, {"sub_shape", 1.0f}, {"flt_cutoff", 1550.0f}, {"flt_res", 0.24f}, {"mod1_amt", 0.64f},
            {"env1_attack", 0.002f}, {"env1_decay", 0.34f}, {"env1_sustain", 0.18f}, {"env1_release", 0.32f},
            {"fx_delay_on", 1.0f}, {"fx_delay_fb", 0.44f}, {"fx_delay_mix", 0.28f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.24f}
        });
    pushPreset(list, Model_Aurelia106, "Lead", "LFO Vibrato Retro Lead",
        "Playful 1984 Juno-106 delayed-vibrato square+sub melody lead with crisp stereo chorus.",
        { "VIBRATO", "CUTOFF", "SUB", "SPACE" }, {
            {"poly_mode", 1.0f}, {"glide_time", 0.04f}, {"osca_wt", 2.0f}, {"osca_wt_pos", 0.50f}, {"sub_on", 1.0f}, {"sub_level", 0.36f}, {"sub_shape", 1.0f},
            {"flt_cutoff", 3600.0f}, {"flt_res", 0.18f}, {"lfo1_rate", 5.6f}, {"mod2_amt", 0.16f},
            {"env1_attack", 0.006f}, {"env1_decay", 0.48f}, {"env1_sustain", 0.80f}, {"env1_release", 0.28f},
            {"fx_delay_on", 1.0f}, {"fx_delay_mix", 0.20f}
        });

    // =========================================================================
    // 5. TITAN XA (1981 Oberheim OB-Xa)
    // =========================================================================
    // --- BASS (5) ---
    pushPreset(list, Model_TitanXa, "Bass", "Prince 1999 Funk Bass",
        "Iconic 1982 Minneapolis sound Oberheim OB-Xa punchy dual-saw 24dB CEM3320 funk bass.",
        { "CUTOFF", "ENV", "DETUNE", "DRIVE" }, {
            {"poly_mode", 1.0f}, {"osca_oct", -1.0f}, {"oscb_oct", -1.0f}, {"oscb_fine", 8.0f},
            {"flt_mode", 1.0f}, {"flt_cutoff", 540.0f}, {"flt_res", 0.24f}, {"flt_drive", 0.30f}, {"mod1_amt", 0.66f},
            {"env1_attack", 0.002f}, {"env1_decay", 0.32f}, {"env1_sustain", 0.50f}, {"env1_release", 0.12f},
            {"env2_attack", 0.002f}, {"env2_decay", 0.18f}, {"env2_sustain", 0.08f}, {"fx_reverb_on", 0.0f}
        });
    pushPreset(list, Model_TitanXa, "Bass", "OB-Xa Fat Unison Bass",
        "Towering stacked Oberheim OB-Xa unison bass with wide stereo voice pan & warm CEM3320 roar.",
        { "CUTOFF", "FAT", "VINTAGE", "DRIVE" }, {
            {"poly_mode", 1.0f}, {"glide_time", 0.045f}, {"osca_oct", -1.0f}, {"oscb_oct", -1.0f}, {"oscb_fine", 12.0f},
            {"vintage_drift", 0.34f}, {"flt_mode", 1.0f}, {"flt_cutoff", 480.0f}, {"flt_res", 0.26f}, {"flt_drive", 0.34f}, {"mod1_amt", 0.62f},
            {"env1_attack", 0.003f}, {"env1_decay", 0.40f}, {"env1_sustain", 0.62f}, {"env1_release", 0.15f}, {"fx_reverb_on", 0.0f}
        });
    pushPreset(list, Model_TitanXa, "Bass", "24dB Deep Arena Sub",
        "Subterranean OB-Xa 4-pole CEM3320 low-end foundation with thick pulse+saw warmth.",
        { "CUTOFF", "SUB", "RES", "WARMTH" }, {
            {"poly_mode", 1.0f}, {"osca_oct", -1.0f}, {"oscb_oct", -1.0f}, {"osca_wt", 2.0f}, {"oscb_wt", 1.0f},
            {"flt_mode", 1.0f}, {"flt_cutoff", 340.0f}, {"flt_res", 0.20f}, {"flt_fat", 0.42f}, {"mod1_amt", 0.48f},
            {"env1_attack", 0.004f}, {"env1_decay", 0.50f}, {"env1_sustain", 0.72f}, {"env1_release", 0.18f}, {"fx_reverb_on", 0.0f}
        });
    pushPreset(list, Model_TitanXa, "Bass", "12dB Punchy Electro Bass",
        "Snappy, buzzy Oberheim 12dB/oct OB-Xa electro-boogie bass with crisp upper harmonics.",
        { "CUTOFF", "12dB RES", "DECAY", "PW" }, {
            {"poly_mode", 1.0f}, {"flt_mode", 0.0f}, {"osca_oct", -1.0f}, {"oscb_oct", -1.0f}, {"osca_wt", 3.0f}, {"osca_wt_pos", 0.32f},
            {"flt_cutoff", 620.0f}, {"flt_res", 0.28f}, {"mod1_amt", 0.58f},
            {"env1_attack", 0.002f}, {"env1_decay", 0.28f}, {"env1_sustain", 0.42f}, {"env1_release", 0.11f}, {"fx_reverb_on", 0.0f}
        });
    pushPreset(list, Model_TitanXa, "Bass", "Detuned Saw Octave Bass",
        "Huge 1980s stadium-rock octave OB-Xa synth bass with wide stereo spread & punchy attack.",
        { "CUTOFF", "OCTAVE", "DETUNE", "DRIVE" }, {
            {"poly_mode", 1.0f}, {"osca_oct", -1.0f}, {"oscb_oct", 0.0f}, {"oscb_fine", 10.0f}, {"oscb_level", 0.60f},
            {"flt_mode", 1.0f}, {"flt_cutoff", 580.0f}, {"flt_res", 0.24f}, {"flt_drive", 0.30f}, {"mod1_amt", 0.62f},
            {"env1_attack", 0.003f}, {"env1_decay", 0.36f}, {"env1_sustain", 0.54f}, {"env1_release", 0.14f}, {"fx_reverb_on", 0.0f}
        });
    // --- KEYS (5) ---
    pushPreset(list, Model_TitanXa, "Keys", "1984 Jump Classic Brass",
        "The immortal Van Halen 'Jump' Oberheim OB-Xa 12dB wide-panned dual-saw poly brass!",
        { "CUTOFF", "DETUNE", "12dB EDGE", "HALL" }, {
            {"poly_mode", 0.0f}, {"flt_mode", 0.0f}, {"vintage_drift", 0.34f}, {"osca_wt", 1.0f}, {"oscb_wt", 1.0f}, {"oscb_fine", 12.0f},
            {"flt_cutoff", 3600.0f}, {"flt_res", 0.14f}, {"mod1_amt", 0.38f},
            {"env1_attack", 0.006f}, {"env1_decay", 0.70f}, {"env1_sustain", 0.86f}, {"env1_release", 0.38f},
            {"fx_chorus_on", 1.0f}, {"fx_chorus_mix", 0.22f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.74f}, {"fx_reverb_mix", 0.24f}
        });
    pushPreset(list, Model_TitanXa, "Keys", "Radio Ga Ga Arena Pad",
        "Epic Queen 1984 Oberheim OB-Xa sweeping wide-stereo stadium pad with lush 24dB warmth.",
        { "CUTOFF", "SWELL", "CHORUS", "HALL" }, {
            {"poly_mode", 0.0f}, {"flt_mode", 1.0f}, {"vintage_drift", 0.38f}, {"osca_wt", 3.0f}, {"oscb_wt", 1.0f}, {"oscb_fine", 13.0f},
            {"flt_cutoff", 1350.0f}, {"flt_res", 0.18f}, {"mod1_amt", 0.44f},
            {"env1_attack", 0.22f}, {"env1_decay", 1.45f}, {"env1_sustain", 0.86f}, {"env1_release", 1.50f},
            {"fx_chorus_on", 1.0f}, {"fx_chorus_mix", 0.34f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.90f}, {"fx_reverb_mix", 0.36f}
        });
    pushPreset(list, Model_TitanXa, "Keys", "OB-Xa Lush Stereo Strings",
        "Breathtaking wide-panned Oberheim OB-Xa 12dB analog string orchestra with silky PWM motion.",
        { "CUTOFF", "PWM", "WIDTH", "HALL" }, {
            {"poly_mode", 0.0f}, {"flt_mode", 0.0f}, {"osca_wt", 2.0f}, {"oscb_wt", 1.0f}, {"osca_wt_pos", 0.38f}, {"oscb_fine", 10.0f},
            {"flt_cutoff", 2400.0f}, {"flt_res", 0.14f}, {"mod1_amt", 0.28f},
            {"env1_attack", 0.24f}, {"env1_decay", 1.30f}, {"env1_sustain", 0.88f}, {"env1_release", 1.40f},
            {"fx_chorus_on", 1.0f}, {"fx_chorus_mix", 0.36f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.88f}, {"fx_reverb_mix", 0.34f}
        });
    pushPreset(list, Model_TitanXa, "Keys", "Warm Double-Mode Poly Keys",
        "Creamy, intimate Oberheim OB-Xa soft analog electric keys with gentle voice pan spread.",
        { "CUTOFF", "VINTAGE", "DECAY", "ROOM" }, {
            {"poly_mode", 0.0f}, {"flt_mode", 1.0f}, {"vintage_drift", 0.36f}, {"osca_wt", 2.0f}, {"oscb_wt", 2.0f}, {"oscb_fine", 7.0f},
            {"flt_cutoff", 1650.0f}, {"flt_res", 0.16f}, {"mod1_amt", 0.42f},
            {"env1_attack", 0.008f}, {"env1_decay", 1.25f}, {"env1_sustain", 0.36f}, {"env1_release", 0.62f},
            {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.68f}, {"fx_reverb_mix", 0.24f}
        });
    pushPreset(list, Model_TitanXa, "Keys", "12dB Bright Funk Comp Keys",
        "Crisp Prince / The Time 1982 bright OB-Xa 12dB percussive funk comping brass stabs.",
        { "CUTOFF", "SNAP", "DETUNE", "ROOM" }, {
            {"poly_mode", 0.0f}, {"flt_mode", 0.0f}, {"osca_wt", 3.0f}, {"oscb_wt", 1.0f}, {"oscb_fine", 9.0f},
            {"flt_cutoff", 2200.0f}, {"flt_res", 0.20f}, {"mod1_amt", 0.56f},
            {"env1_attack", 0.004f}, {"env1_decay", 0.45f}, {"env1_sustain", 0.42f}, {"env1_release", 0.24f},
            {"env2_attack", 0.003f}, {"env2_decay", 0.26f}, {"env2_sustain", 0.16f},
            {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.54f}, {"fx_reverb_mix", 0.18f}
        });
    // --- LEAD (5) ---
    pushPreset(list, Model_TitanXa, "Lead", "1984 Arena Anthem Lead",
        "Blazing dual-saw Oberheim OB-Xa rock lead with fat stereo voice spread & arena delay.",
        { "CUTOFF", "DETUNE", "DRIVE", "ECHO" }, {
            {"poly_mode", 0.0f}, {"flt_mode", 0.0f}, {"osca_wt", 1.0f}, {"oscb_wt", 1.0f}, {"oscb_fine", 12.0f},
            {"flt_cutoff", 4800.0f}, {"flt_res", 0.18f}, {"flt_drive", 0.28f}, {"mod1_amt", 0.34f},
            {"env1_attack", 0.005f}, {"env1_decay", 0.55f}, {"env1_sustain", 0.84f}, {"env1_release", 0.34f},
            {"fx_delay_on", 1.0f}, {"fx_delay_mix", 0.24f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.24f}
        });
    pushPreset(list, Model_TitanXa, "Lead", "Tom Sawyer Filter Sweep Lead",
        "Iconic 1981 Rush resonant filter-swept growling Oberheim lead with fierce LFO/Env bite.",
        { "SWEEP", "RES", "DRIVE", "SPACE" }, {
            {"poly_mode", 1.0f}, {"glide_time", 0.05f}, {"osca_wt", 1.0f}, {"oscb_wt", 1.0f}, {"oscb_fine", 14.0f},
            {"flt_mode", 1.0f}, {"flt_cutoff", 850.0f}, {"flt_res", 0.58f}, {"flt_drive", 0.42f}, {"mod1_amt", 0.72f},
            {"env1_attack", 0.005f}, {"env1_decay", 0.65f}, {"env1_sustain", 0.80f}, {"env1_release", 0.28f},
            {"env2_attack", 0.025f}, {"env2_decay", 0.55f}, {"env2_sustain", 0.22f},
            {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.20f}
        });
    pushPreset(list, Model_TitanXa, "Lead", "OB-Xa Sync Bite Lead",
        "Razor-sharp Oberheim OB-Xa Hard-Sync mono solo lead that slices cleanly through heavy guitars.",
        { "SYNC", "CUTOFF", "DRIVE", "DELAY" }, {
            {"poly_mode", 1.0f}, {"glide_time", 0.055f}, {"osca_warp_mode", 1.0f}, {"oscb_semi", 7.0f}, {"osca_warp_amt", 0.52f},
            {"flt_mode", 0.0f}, {"flt_cutoff", 4200.0f}, {"flt_res", 0.24f}, {"flt_drive", 0.36f}, {"mod1_amt", 0.48f},
            {"env1_attack", 0.004f}, {"env1_decay", 0.50f}, {"env1_sustain", 0.82f}, {"env1_release", 0.24f},
            {"fx_delay_on", 1.0f}, {"fx_delay_mix", 0.22f}
        });
    pushPreset(list, Model_TitanXa, "Lead", "Wide Pan Poly Hook Lead",
        "Shimmering 80s soundtrack wide-panned Oberheim octave lead with silky chorus & echo.",
        { "CUTOFF", "OCTAVE", "CHORUS", "DELAY" }, {
            {"poly_mode", 0.0f}, {"flt_mode", 0.0f}, {"osca_wt", 1.0f}, {"oscb_wt", 2.0f}, {"oscb_oct", 1.0f}, {"oscb_level", 0.44f},
            {"flt_cutoff", 3600.0f}, {"flt_res", 0.16f}, {"mod1_amt", 0.38f},
            {"env1_attack", 0.005f}, {"env1_decay", 0.55f}, {"env1_sustain", 0.76f}, {"env1_release", 0.36f},
            {"fx_chorus_on", 1.0f}, {"fx_chorus_mix", 0.26f}, {"fx_delay_on", 1.0f}, {"fx_delay_mix", 0.24f}
        });
    pushPreset(list, Model_TitanXa, "Lead", "Silky Portamento OB Solo",
        "Warm, buttery 24dB CEM3320 legato solo lead with classic Oberheim pitch glide.",
        { "CUTOFF", "GLIDE", "VIBRATO", "HALL" }, {
            {"poly_mode", 2.0f}, {"glide_time", 0.09f}, {"flt_mode", 1.0f}, {"osca_wt", 2.0f}, {"oscb_wt", 1.0f}, {"osca_wt_pos", 0.44f},
            {"flt_cutoff", 2100.0f}, {"flt_res", 0.26f}, {"mod1_amt", 0.34f}, {"lfo1_rate", 5.4f},
            {"env1_attack", 0.012f}, {"env1_decay", 0.60f}, {"env1_sustain", 0.86f}, {"env1_release", 0.36f},
            {"fx_delay_on", 1.0f}, {"fx_delay_mix", 0.22f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.26f}
        });

    // =========================================================================
    // 6. MONOLITH D (1970 Minimoog Model D)
    // =========================================================================
    // --- BASS (5) ---
    pushPreset(list, Model_MonolithD, "Bass", "Flashlight P-Funk Bass",
        "Bernie Worrell's legendary 1977 Parliament 'Flashlight' Minimoog 3-VCO rubbery funk bass!",
        { "CUTOFF", "EMPHASIS", "CONTOUR", "OVERLOAD" }, {
            {"poly_mode", 1.0f}, {"glide_time", 0.04f}, {"osca_oct", -1.0f}, {"oscb_oct", -1.0f}, {"oscb_fine", 9.0f},
            {"sub_on", 1.0f}, {"sub_level", 0.72f}, {"flt_cutoff", 440.0f}, {"flt_res", 0.36f}, {"flt_drive", 0.42f},
            {"mod1_amt", 0.72f}, {"env1_attack", 0.002f}, {"env1_decay", 0.34f}, {"env1_sustain", 0.52f}, {"env1_release", 0.12f},
            {"env2_attack", 0.002f}, {"env2_decay", 0.22f}, {"env2_sustain", 0.10f}, {"fx_reverb_on", 0.0f}
        });
    pushPreset(list, Model_MonolithD, "Bass", "Thriller Tight Moog Bass",
        "Razor-tight 1982 Minimoog Model D twin-saw + square sub studio pop bass.",
        { "CUTOFF", "CONTOUR", "DRIVE", "DECAY" }, {
            {"poly_mode", 1.0f}, {"osca_oct", -1.0f}, {"oscb_oct", -1.0f}, {"oscb_fine", 5.0f}, {"sub_on", 1.0f}, {"sub_level", 0.58f},
            {"flt_cutoff", 520.0f}, {"flt_res", 0.24f}, {"flt_drive", 0.32f}, {"mod1_amt", 0.66f},
            {"env1_attack", 0.002f}, {"env1_decay", 0.28f}, {"env1_sustain", 0.42f}, {"env1_release", 0.10f},
            {"env2_attack", 0.002f}, {"env2_decay", 0.17f}, {"env2_sustain", 0.08f}, {"fx_reverb_on", 0.0f}
        });
    pushPreset(list, Model_MonolithD, "Bass", "Overload Feedback Acid Bass",
        "Cranked Minimoog Headphones-Out -> Ext-In feedback loop saturating the 24dB transistor ladder!",
        { "OVERLOAD", "CUTOFF", "EMPHASIS", "CONTOUR" }, {
            {"poly_mode", 1.0f}, {"osca_oct", -1.0f}, {"oscb_oct", -1.0f}, {"sub_on", 1.0f}, {"sub_level", 0.64f},
            {"flt_cutoff", 480.0f}, {"flt_res", 0.48f}, {"flt_drive", 0.78f}, {"flt_fat", 0.56f}, {"mod1_amt", 0.70f},
            {"env1_attack", 0.002f}, {"env1_decay", 0.34f}, {"env1_sustain", 0.54f}, {"env1_release", 0.13f},
            {"env2_attack", 0.002f}, {"env2_decay", 0.20f}, {"env2_sustain", 0.08f}, {"fx_reverb_on", 0.0f}
        });
    pushPreset(list, Model_MonolithD, "Bass", "3-VCO Sub-Octave Monster",
        "Colossal 16'+16'+32' triple-oscillator Minimoog earth-shaker sub bass with smooth ladder warmth.",
        { "CUTOFF", "3-VCO SUB", "DRIVE", "SUSTAIN" }, {
            {"poly_mode", 1.0f}, {"osca_oct", -1.0f}, {"oscb_oct", -1.0f}, {"oscb_fine", 11.0f}, {"sub_on", 1.0f}, {"sub_oct", -2.0f}, {"sub_level", 0.76f},
            {"flt_cutoff", 360.0f}, {"flt_res", 0.20f}, {"flt_drive", 0.36f}, {"mod1_amt", 0.50f},
            {"env1_attack", 0.003f}, {"env1_decay", 0.52f}, {"env1_sustain", 0.74f}, {"env1_release", 0.16f}, {"fx_reverb_on", 0.0f}
        });
    pushPreset(list, Model_MonolithD, "Bass", "Kraftwerk Punchy Mono Bass",
        "Clean, hypnotic 1974 Autobahn / Robots style Minimoog crisp saw+square sequencer bass.",
        { "CUTOFF", "CONTOUR", "DECAY", "RES" }, {
            {"poly_mode", 1.0f}, {"osca_oct", -1.0f}, {"oscb_oct", -1.0f}, {"osca_wt", 2.0f}, {"oscb_wt", 3.0f},
            {"flt_cutoff", 420.0f}, {"flt_res", 0.30f}, {"flt_drive", 0.20f}, {"mod1_amt", 0.64f},
            {"env1_attack", 0.002f}, {"env1_decay", 0.24f}, {"env1_sustain", 0.32f}, {"env1_release", 0.09f},
            {"env2_attack", 0.002f}, {"env2_decay", 0.15f}, {"env2_sustain", 0.05f}, {"fx_reverb_on", 0.0f}
        });
    // --- KEYS (5) ---
    pushPreset(list, Model_MonolithD, "Keys", "Moog Warm Poly Chords",
        "Rich, buttery polyphonic Minimoog ladder-filtered analog keys with soft vintage warmth.",
        { "CUTOFF", "WARMTH", "DRIVE", "HALL" }, {
            {"poly_mode", 0.0f}, {"osca_wt", 2.0f}, {"oscb_wt", 3.0f}, {"oscb_fine", 8.0f}, {"sub_on", 1.0f}, {"sub_level", 0.32f},
            {"flt_cutoff", 1450.0f}, {"flt_res", 0.18f}, {"flt_drive", 0.24f}, {"mod1_amt", 0.42f},
            {"env1_attack", 0.012f}, {"env1_decay", 0.95f}, {"env1_sustain", 0.68f}, {"env1_release", 0.52f},
            {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.72f}, {"fx_reverb_mix", 0.24f}
        });
    pushPreset(list, Model_MonolithD, "Keys", "Soft Triangle Electric Keys",
        "Intimate 1970s Stevie Wonder / Chick Corea warm triangle-oscillator Minimoog electric keys.",
        { "CUTOFF", "TRI TONE", "DECAY", "ROOM" }, {
            {"poly_mode", 0.0f}, {"osca_wt", 0.0f}, {"oscb_wt", 1.0f}, {"sub_on", 1.0f}, {"sub_level", 0.28f},
            {"flt_cutoff", 1850.0f}, {"flt_res", 0.14f}, {"flt_drive", 0.18f}, {"mod1_amt", 0.36f},
            {"env1_attack", 0.005f}, {"env1_decay", 1.25f}, {"env1_sustain", 0.30f}, {"env1_release", 0.55f},
            {"fx_chorus_on", 1.0f}, {"fx_chorus_mix", 0.22f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.22f}
        });
    pushPreset(list, Model_MonolithD, "Keys", "3-VCO Vintage Moog Organ",
        "Harmonic 16'+8'+4' triple-oscillator Minimoog jazz/prog organ with warm ladder tone.",
        { "CUTOFF", "DRAWBAR", "DRIVE", "ROOM" }, {
            {"poly_mode", 0.0f}, {"osca_oct", 0.0f}, {"oscb_oct", 1.0f}, {"sub_on", 1.0f}, {"sub_oct", -1.0f}, {"sub_level", 0.52f},
            {"osca_wt", 3.0f}, {"oscb_wt", 0.0f}, {"flt_cutoff", 2600.0f}, {"flt_res", 0.16f}, {"flt_drive", 0.30f},
            {"env1_attack", 0.010f}, {"env1_decay", 0.40f}, {"env1_sustain", 0.90f}, {"env1_release", 0.32f},
            {"fx_chorus_on", 1.0f}, {"fx_chorus_mix", 0.26f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.24f}
        });
    pushPreset(list, Model_MonolithD, "Keys", "Filtered Moog Pluck Keys",
        "Snappy, woody 24dB transistor-ladder percussive pluck keys with tape-style stereo delay.",
        { "CUTOFF", "PLUCK", "EMPHASIS", "DELAY" }, {
            {"poly_mode", 0.0f}, {"osca_wt", 2.0f}, {"oscb_wt", 4.0f}, {"oscb_fine", 6.0f},
            {"flt_cutoff", 980.0f}, {"flt_res", 0.34f}, {"mod1_amt", 0.62f},
            {"env1_attack", 0.003f}, {"env1_decay", 0.65f}, {"env1_sustain", 0.18f}, {"env1_release", 0.36f},
            {"env2_attack", 0.002f}, {"env2_decay", 0.26f}, {"env2_sustain", 0.06f},
            {"fx_delay_on", 1.0f}, {"fx_delay_mix", 0.24f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.20f}
        });
    pushPreset(list, Model_MonolithD, "Keys", "Dark Analog Moog Brass",
        "Fat, stately 1970s prog-rock Minimoog brass chords with creamy CP3 saturation & hall.",
        { "CUTOFF", "SWELL", "OVERLOAD", "HALL" }, {
            {"poly_mode", 0.0f}, {"osca_wt", 2.0f}, {"oscb_wt", 2.0f}, {"oscb_fine", 10.0f}, {"sub_on", 1.0f}, {"sub_level", 0.38f},
            {"flt_cutoff", 1150.0f}, {"flt_res", 0.22f}, {"flt_drive", 0.34f}, {"mod1_amt", 0.56f},
            {"env1_attack", 0.032f}, {"env1_decay", 0.85f}, {"env1_sustain", 0.82f}, {"env1_release", 0.48f},
            {"env2_attack", 0.065f}, {"env2_decay", 0.72f}, {"env2_sustain", 0.30f},
            {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.78f}, {"fx_reverb_mix", 0.26f}
        });
    // --- LEAD (5) ---
    pushPreset(list, Model_MonolithD, "Lead", "Lucky Man Square Lead",
        "Keith Emerson's immortal 1970 ELP 'Lucky Man' 3-VCO fat square/saw Moog solo with heroic glide!",
        { "CUTOFF", "GLIDE", "3-VCO FAT", "HALL" }, {
            {"poly_mode", 1.0f}, {"glide_time", 0.11f}, {"osca_wt", 3.0f}, {"oscb_wt", 3.0f}, {"oscb_fine", 11.0f}, {"sub_on", 1.0f}, {"sub_level", 0.62f},
            {"flt_cutoff", 2200.0f}, {"flt_res", 0.24f}, {"flt_drive", 0.34f}, {"mod1_amt", 0.38f},
            {"env1_attack", 0.008f}, {"env1_decay", 0.65f}, {"env1_sustain", 0.86f}, {"env1_release", 0.32f},
            {"fx_delay_on", 1.0f}, {"fx_delay_mix", 0.22f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.26f}
        });
    pushPreset(list, Model_MonolithD, "Lead", "West Coast G-Funk Whistle",
        "Iconic 1992 Dr. Dre / Chronic soaring high-octave sine/triangle Minimoog portamento whistle lead!",
        { "GLIDE", "CUTOFF", "VIBRATO", "SPACE" }, {
            {"poly_mode", 2.0f}, {"glide_time", 0.125f}, {"osca_oct", 1.0f}, {"osca_wt", 0.0f}, {"oscb_oct", 1.0f}, {"oscb_wt", 0.0f}, {"oscb_level", 0.38f},
            {"sub_on", 0.0f}, {"flt_cutoff", 2800.0f}, {"flt_res", 0.32f}, {"flt_drive", 0.16f}, {"lfo1_rate", 5.8f},
            {"env1_attack", 0.008f}, {"env1_decay", 0.50f}, {"env1_sustain", 0.88f}, {"env1_release", 0.24f},
            {"fx_delay_on", 1.0f}, {"fx_delay_mix", 0.18f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.22f}
        });
    pushPreset(list, Model_MonolithD, "Lead", "Bernie Worrell Funk Lead",
        "Squishy, singing P-Funk Minimoog resonant solo lead with expressive filter contour & CP3 grit.",
        { "CUTOFF", "EMPHASIS", "GLIDE", "DRIVE" }, {
            {"poly_mode", 2.0f}, {"glide_time", 0.075f}, {"osca_wt", 2.0f}, {"oscb_wt", 4.0f}, {"oscb_fine", 8.0f}, {"sub_on", 1.0f}, {"sub_level", 0.44f},
            {"flt_cutoff", 1350.0f}, {"flt_res", 0.54f}, {"flt_drive", 0.46f}, {"mod1_amt", 0.56f},
            {"env1_attack", 0.005f}, {"env1_decay", 0.55f}, {"env1_sustain", 0.82f}, {"env1_release", 0.22f},
            {"env2_attack", 0.006f}, {"env2_decay", 0.32f}, {"env2_sustain", 0.24f}, {"fx_delay_on", 1.0f}, {"fx_delay_mix", 0.18f}
        });
    pushPreset(list, Model_MonolithD, "Lead", "Wakeman Prog Rock Lead",
        "Cutting 1973 Yes / Rick Wakeman triple-sawtooth Minimoog virtuoso solo lead with octave presence.",
        { "CUTOFF", "DETUNE", "DRIVE", "ECHO" }, {
            {"poly_mode", 1.0f}, {"glide_time", 0.045f}, {"osca_wt", 2.0f}, {"oscb_wt", 2.0f}, {"oscb_oct", 1.0f}, {"oscb_fine", 9.0f}, {"sub_on", 1.0f}, {"sub_level", 0.48f},
            {"flt_cutoff", 3600.0f}, {"flt_res", 0.22f}, {"flt_drive", 0.42f}, {"mod1_amt", 0.36f},
            {"env1_attack", 0.004f}, {"env1_decay", 0.50f}, {"env1_sustain", 0.84f}, {"env1_release", 0.24f},
            {"fx_delay_on", 1.0f}, {"fx_delay_mix", 0.22f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.22f}
        });
    pushPreset(list, Model_MonolithD, "Lead", "Screaming Overload Solo",
        "Fierce feedback-saturated Minimoog Model D rock/electro solo burning through the 24dB ladder.",
        { "OVERLOAD", "CUTOFF", "RES", "ECHO" }, {
            {"poly_mode", 1.0f}, {"glide_time", 0.06f}, {"osca_wt", 2.0f}, {"oscb_wt", 3.0f}, {"oscb_fine", 12.0f}, {"sub_on", 1.0f}, {"sub_level", 0.52f},
            {"flt_cutoff", 2600.0f}, {"flt_res", 0.46f}, {"flt_drive", 0.84f}, {"flt_fat", 0.50f}, {"mod1_amt", 0.48f},
            {"env1_attack", 0.004f}, {"env1_decay", 0.55f}, {"env1_sustain", 0.84f}, {"env1_release", 0.26f},
            {"fx_delay_on", 1.0f}, {"fx_delay_mix", 0.24f}
        });

    // =========================================================================
    // 7. PATCHWERK 2600 (1971 ARP 2600)
    // =========================================================================
    // --- BASS (5) ---
    pushPreset(list, Model_Patchwerk2600, "Bass", "Stevie Boogie 2600 Bass",
        "Iconic 1974 Stevie Wonder 'Boogie On Reggae Woman' ARP 2600 4012 ladder bouncing funk bass!",
        { "CUTOFF", "RES", "ENV", "SPRING" }, {
            {"poly_mode", 1.0f}, {"osca_oct", -1.0f}, {"oscb_oct", -1.0f}, {"flt_mode", 0.0f},
            {"flt_cutoff", 460.0f}, {"flt_res", 0.34f}, {"flt_drive", 0.28f}, {"mod1_amt", 0.68f},
            {"env1_attack", 0.002f}, {"env1_decay", 0.32f}, {"env1_sustain", 0.48f}, {"env1_release", 0.12f},
            {"env2_attack", 0.002f}, {"env2_decay", 0.20f}, {"env2_sustain", 0.08f}, {"fx_reverb_mix", 0.06f}
        });
    pushPreset(list, Model_Patchwerk2600, "Bass", "4012 Ladder Fat Mono Bass",
        "Thick 3-VCO ARP 2600 early 4012 diode-ladder warm studio bass with preamp saturation.",
        { "CUTOFF", "PREAMP", "3-VCO", "RES" }, {
            {"poly_mode", 1.0f}, {"osca_oct", -1.0f}, {"oscb_oct", -1.0f}, {"oscb_fine", 10.0f}, {"sub_on", 1.0f}, {"sub_level", 0.64f},
            {"flt_mode", 0.0f}, {"flt_cutoff", 420.0f}, {"flt_res", 0.26f}, {"flt_drive", 0.44f}, {"mod1_amt", 0.58f},
            {"env1_attack", 0.003f}, {"env1_decay", 0.40f}, {"env1_sustain", 0.62f}, {"env1_release", 0.15f}, {"fx_reverb_on", 0.0f}
        });
    pushPreset(list, Model_Patchwerk2600, "Bass", "Ring-Mod Industrial Bass",
        "Harsh, metallic ARP 2600 Ring Modulator + 4072 filter gritty EBM/industrial modular bass.",
        { "RING MOD", "CUTOFF", "PREAMP", "RES" }, {
            {"poly_mode", 1.0f}, {"osca_oct", -1.0f}, {"oscb_oct", -1.0f}, {"oscb_semi", 7.0f}, {"flt2_on", 1.0f},
            {"flt_mode", 1.0f}, {"flt_cutoff", 620.0f}, {"flt_res", 0.36f}, {"flt_drive", 0.54f}, {"mod1_amt", 0.62f},
            {"env1_attack", 0.002f}, {"env1_decay", 0.32f}, {"env1_sustain", 0.50f}, {"env1_release", 0.13f}, {"fx_reverb_on", 0.0f}
        });
    pushPreset(list, Model_Patchwerk2600, "Bass", "Who Sequenced Pulse Bass",
        "Pete Townshend style driving ARP 2600 tight pulse-width modulated rock bassline.",
        { "CUTOFF", "PWM", "ENV", "SPRING" }, {
            {"poly_mode", 1.0f}, {"osca_oct", -1.0f}, {"oscb_oct", -1.0f}, {"osca_wt_pos", 0.32f}, {"osca_warp_amt", 0.42f},
            {"flt_cutoff", 520.0f}, {"flt_res", 0.28f}, {"mod1_amt", 0.66f},
            {"env1_attack", 0.002f}, {"env1_decay", 0.26f}, {"env1_sustain", 0.38f}, {"env1_release", 0.10f}, {"fx_reverb_mix", 0.08f}
        });
    pushPreset(list, Model_Patchwerk2600, "Bass", "Spring-Drive Dub Bass",
        "Deep, dubby ARP 2600 sub bass splashed into the built-in Accutronics mechanical spring tank.",
        { "CUTOFF", "SPRING", "PREAMP", "SUB" }, {
            {"poly_mode", 1.0f}, {"osca_oct", -1.0f}, {"sub_on", 1.0f}, {"sub_level", 0.70f},
            {"flt_cutoff", 380.0f}, {"flt_res", 0.30f}, {"flt_drive", 0.38f}, {"mod1_amt", 0.52f},
            {"env1_attack", 0.004f}, {"env1_decay", 0.46f}, {"env1_sustain", 0.58f}, {"env1_release", 0.20f},
            {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.72f}, {"fx_reverb_mix", 0.24f}
        });
    // --- KEYS (5) ---
    pushPreset(list, Model_Patchwerk2600, "Keys", "Duophonic Interval Keys",
        "Authentic 2-voice duophonic ARP 2600 warm analog keys with built-in mechanical spring glow.",
        { "CUTOFF", "DETUNE", "SPRING", "WARMTH" }, {
            {"poly_mode", 0.0f}, {"oscb_fine", 8.0f}, {"flt_mode", 0.0f}, {"flt_cutoff", 1650.0f}, {"flt_res", 0.20f}, {"mod1_amt", 0.44f},
            {"env1_attack", 0.010f}, {"env1_decay", 0.90f}, {"env1_sustain", 0.68f}, {"env1_release", 0.48f},
            {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.74f}, {"fx_reverb_mix", 0.26f}
        });
    pushPreset(list, Model_Patchwerk2600, "Keys", "4072 Warm Vintage Organ",
        "Smooth, rounded ARP 2600 Rev 3 4072 filter 3-oscillator console organ with subtle spring tank.",
        { "CUTOFF", "3-VCO", "SPRING", "PREAMP" }, {
            {"poly_mode", 0.0f}, {"flt_mode", 1.0f}, {"oscb_oct", 1.0f}, {"sub_on", 1.0f}, {"sub_level", 0.42f},
            {"flt_cutoff", 2400.0f}, {"flt_res", 0.16f}, {"flt_drive", 0.24f},
            {"env1_attack", 0.012f}, {"env1_decay", 0.45f}, {"env1_sustain", 0.88f}, {"env1_release", 0.36f},
            {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.68f}, {"fx_reverb_mix", 0.22f}
        });
    pushPreset(list, Model_Patchwerk2600, "Keys", "Ring-Mod Metallic Chimes",
        "Bell-like ARP 2600 internal Ring Modulator + spring reverb avant-garde electric chimes.",
        { "RING MOD", "CUTOFF", "DECAY", "SPRING" }, {
            {"poly_mode", 0.0f}, {"flt2_on", 1.0f}, {"oscb_semi", 12.0f}, {"oscb_fine", 16.0f},
            {"flt_cutoff", 3200.0f}, {"flt_res", 0.26f}, {"mod1_amt", 0.46f},
            {"env1_attack", 0.004f}, {"env1_decay", 1.35f}, {"env1_sustain", 0.18f}, {"env1_release", 0.82f},
            {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.84f}, {"fx_reverb_mix", 0.34f}
        });
    pushPreset(list, Model_Patchwerk2600, "Keys", "S&H Stepped Space Keys",
        "Classic ARP 2600 Sample & Hold modulating the 4012 filter cutoff for hypnotic 1970s cosmic chords.",
        { "S&H AMT", "RATE", "CUTOFF", "SPRING" }, {
            {"poly_mode", 0.0f}, {"flt_fat", 0.54f}, {"lfo1_rate", 6.2f}, {"flt_cutoff", 1450.0f}, {"flt_res", 0.42f},
            {"env1_attack", 0.025f}, {"env1_decay", 1.10f}, {"env1_sustain", 0.76f}, {"env1_release", 0.75f},
            {"fx_delay_on", 1.0f}, {"fx_delay_mix", 0.24f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.30f}
        });
    pushPreset(list, Model_Patchwerk2600, "Keys", "Vintage Modular Brass Keys",
        "Bold, warm 1973 ARP 2600 dual-saw brass keys with mechanical spring ambience.",
        { "CUTOFF", "SWELL", "PREAMP", "SPRING" }, {
            {"poly_mode", 0.0f}, {"oscb_fine", 10.0f}, {"flt_cutoff", 1250.0f}, {"flt_res", 0.22f}, {"flt_drive", 0.30f}, {"mod1_amt", 0.56f},
            {"env1_attack", 0.028f}, {"env1_decay", 0.80f}, {"env1_sustain", 0.80f}, {"env1_release", 0.48f},
            {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.74f}, {"fx_reverb_mix", 0.26f}
        });
    // --- LEAD (5) ---
    pushPreset(list, Model_Patchwerk2600, "Lead", "Frankenstein 73 Rock Lead",
        "Edgar Winter's iconic 1973 'Frankenstein' ARP 2600 screaming 3-VCO preamp-overdriven solo lead!",
        { "PREAMP", "CUTOFF", "GLIDE", "SPRING" }, {
            {"poly_mode", 1.0f}, {"glide_time", 0.065f}, {"oscb_fine", 10.0f}, {"sub_on", 1.0f}, {"sub_level", 0.52f},
            {"flt_mode", 0.0f}, {"flt_cutoff", 2800.0f}, {"flt_res", 0.34f}, {"flt_drive", 0.62f}, {"mod1_amt", 0.48f},
            {"env1_attack", 0.004f}, {"env1_decay", 0.55f}, {"env1_sustain", 0.84f}, {"env1_release", 0.24f},
            {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.66f}, {"fx_reverb_mix", 0.22f}
        });
    pushPreset(list, Model_Patchwerk2600, "Lead", "Zawinul Weather Report Lead",
        "Joe Zawinul's soulful, vocal-like ARP 2600 jazz-fusion solo lead with singing 4012 resonance.",
        { "CUTOFF", "RES", "GLIDE", "SPRING" }, {
            {"poly_mode", 2.0f}, {"glide_time", 0.085f}, {"flt_mode", 0.0f}, {"flt_cutoff", 1650.0f}, {"flt_res", 0.50f},
            {"flt_drive", 0.26f}, {"mod1_amt", 0.42f}, {"env1_attack", 0.014f}, {"env1_decay", 0.65f}, {"env1_sustain", 0.86f}, {"env1_release", 0.34f},
            {"fx_delay_on", 1.0f}, {"fx_delay_mix", 0.20f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.24f}
        });
    pushPreset(list, Model_Patchwerk2600, "Lead", "R2-D2 S&H Sci-Fi Lead",
        "Ben Burtt Star Wars inspired ARP 2600 Sample & Hold + Ring Mod quirky robotic droid lead!",
        { "S&H AMT", "RATE", "RING", "SPRING" }, {
            {"poly_mode", 1.0f}, {"flt_fat", 0.72f}, {"lfo1_rate", 9.5f}, {"flt2_on", 1.0f},
            {"flt_cutoff", 2200.0f}, {"flt_res", 0.64f}, {"mod1_amt", 0.46f},
            {"env1_attack", 0.004f}, {"env1_decay", 0.42f}, {"env1_sustain", 0.74f}, {"env1_release", 0.24f},
            {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.24f}
        });
    pushPreset(list, Model_Patchwerk2600, "Lead", "Duophonic Sync Screamer",
        "Biting ARP 2600 hard-synced dual-oscillator tearing solo with crisp delay & spring slap.",
        { "SYNC", "CUTOFF", "PREAMP", "ECHO" }, {
            {"poly_mode", 0.0f}, {"osca_warp_mode", 1.0f}, {"oscb_semi", 7.0f}, {"osca_warp_amt", 0.50f},
            {"flt_cutoff", 3600.0f}, {"flt_res", 0.30f}, {"flt_drive", 0.46f}, {"mod1_amt", 0.44f},
            {"env1_attack", 0.004f}, {"env1_decay", 0.50f}, {"env1_sustain", 0.80f}, {"env1_release", 0.26f},
            {"fx_delay_on", 1.0f}, {"fx_delay_mix", 0.22f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.20f}
        });
    pushPreset(list, Model_Patchwerk2600, "Lead", "Spring-Reverb Psych Lead",
        "Trippy 1970s Krautrock / psychedelic ARP 2600 resonant mono lead bathed in spring reverb & delay.",
        { "CUTOFF", "SPRING", "DELAY", "RES" }, {
            {"poly_mode", 2.0f}, {"glide_time", 0.09f}, {"flt_cutoff", 2100.0f}, {"flt_res", 0.46f}, {"flt_drive", 0.32f},
            {"env1_attack", 0.010f}, {"env1_decay", 0.65f}, {"env1_sustain", 0.82f}, {"env1_release", 0.48f},
            {"fx_delay_on", 1.0f}, {"fx_delay_fb", 0.48f}, {"fx_delay_mix", 0.28f},
            {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.86f}, {"fx_reverb_mix", 0.36f}
        });
}

} // namespace larus::preset_bank
