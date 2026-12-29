#include "FactoryPresets.h"
#include "../DSP/Parameters.h"

namespace larus
{

const std::vector<PresetData>& FactoryPresets::getAll()
{
    static const std::vector<PresetData> presets = []()
    {
        std::vector<PresetData> list;

        // 1. Clean Neon Outrun Bass (Analog VA)
        {
            PresetData p;
            p.name = "Neon Outrun Bass";
            p.category = "Analog Bass";
            p.description = "Clean, punchy 80s analog saw/pulse bass with tight filter pluck & pure sine sub.";
            p.params = {
                {"poly_mode", 1.0f}, {"glide_time", 0.03f},
                {"osca_on", 1.0f}, {"osca_engine", 0.0f}, {"osca_wt_pos", 0.66f}, {"osca_unison", 3.0f}, {"osca_detune", 0.16f}, {"osca_oct", -1.0f}, {"osca_level", 0.72f},
                {"oscb_on", 1.0f}, {"oscb_engine", 0.0f}, {"oscb_wt_pos", 0.92f}, {"oscb_unison", 1.0f}, {"oscb_oct", -1.0f}, {"oscb_level", 0.40f},
                {"sub_on", 1.0f}, {"sub_shape", 0.0f}, {"sub_oct", -1.0f}, {"sub_level", 0.45f}, {"sub_direct", 1.0f},
                {"flt_on", 1.0f}, {"flt_mode", 1.0f}, {"flt_cutoff", 360.0f}, {"flt_res", 0.18f}, {"flt_drive", 0.08f}, {"flt_fat", 0.25f}, {"flt_keytrack", 0.35f},
                {"env1_attack", 0.004f}, {"env1_decay", 0.34f}, {"env1_sustain", 0.68f}, {"env1_release", 0.18f},
                {"env2_attack", 0.003f}, {"env2_decay", 0.22f}, {"env2_sustain", 0.10f}, {"env2_release", 0.14f},
                {"mod1_src", 2.0f}, {"mod1_dst", 11.0f}, {"mod1_amt", 0.56f},
                {"fx_chorus_on", 1.0f}, {"fx_chorus_rate", 0.45f}, {"fx_chorus_depth", 0.28f}, {"fx_chorus_mix", 0.18f},
                {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.32f}, {"fx_reverb_mix", 0.08f},
                {"fx_eq_on", 1.0f}, {"fx_eq_low", 2.5f}, {"fx_eq_mid", -0.5f}, {"fx_eq_high", 1.5f}
            };
            list.push_back(p);
        }

        // 2. DX7 Neon Electric Piano (FM Synth)
        {
            PresetData p;
            p.name = "DX7 Neon E-Piano";
            p.category = "FM Keys";
            p.description = "Crystal-clear 80s FM tine electric piano with silky bell attack and lush stereo chorus.";
            p.params = {
                {"poly_mode", 0.0f},
                {"osca_on", 1.0f}, {"osca_engine", 2.0f}, {"osca_wt", 0.0f}, {"osca_wt_pos", 0.24f}, {"osca_unison", 1.0f}, {"osca_level", 0.72f},
                {"oscb_on", 1.0f}, {"oscb_engine", 2.0f}, {"oscb_wt", 7.0f}, {"oscb_wt_pos", 0.18f}, {"oscb_unison", 2.0f}, {"oscb_detune", 0.08f}, {"oscb_oct", 1.0f}, {"oscb_level", 0.24f},
                {"flt_on", 1.0f}, {"flt_mode", 0.0f}, {"flt_cutoff", 6200.0f}, {"flt_res", 0.05f}, {"flt_drive", 0.0f},
                {"env1_attack", 0.003f}, {"env1_decay", 1.65f}, {"env1_sustain", 0.22f}, {"env1_release", 0.65f},
                {"env2_attack", 0.002f}, {"env2_decay", 0.32f}, {"env2_sustain", 0.05f}, {"env2_release", 0.30f},
                {"mod1_src", 2.0f}, {"mod1_dst", 1.0f}, {"mod1_amt", 0.42f},
                {"mod2_src", 7.0f}, {"mod2_dst", 1.0f}, {"mod2_amt", 0.22f},
                {"fx_chorus_on", 1.0f}, {"fx_chorus_rate", 0.55f}, {"fx_chorus_depth", 0.40f}, {"fx_chorus_mix", 0.30f},
                {"fx_delay_on", 1.0f}, {"fx_delay_time_l", 0.36f}, {"fx_delay_time_r", 0.24f}, {"fx_delay_fb", 0.28f}, {"fx_delay_mix", 0.15f},
                {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.64f}, {"fx_reverb_damp", 0.42f}, {"fx_reverb_mix", 0.26f}
            };
            list.push_back(p);
        }

        // 3. Midnight Acoustic Harp (Physical Pluck)
        {
            PresetData p;
            p.name = "Midnight Acoustic Harp";
            p.category = "Physical";
            p.description = "Natural Karplus-Strong physical modeled harp & acoustic string pluck with warm hall reverb.";
            p.params = {
                {"poly_mode", 0.0f},
                {"osca_on", 1.0f}, {"osca_engine", 3.0f}, {"osca_wt", 0.0f}, {"osca_wt_pos", 0.72f}, {"osca_warp_amt", 0.28f}, {"osca_level", 0.80f},
                {"oscb_on", 1.0f}, {"oscb_engine", 0.0f}, {"oscb_wt_pos", 0.0f}, {"oscb_unison", 2.0f}, {"oscb_detune", 0.08f}, {"oscb_level", 0.16f},
                {"flt_on", 1.0f}, {"flt_mode", 0.0f}, {"flt_cutoff", 9500.0f}, {"flt_res", 0.05f}, {"flt_drive", 0.0f},
                {"env1_attack", 0.002f}, {"env1_decay", 2.40f}, {"env1_sustain", 0.0f}, {"env1_release", 1.40f},
                {"fx_chorus_on", 1.0f}, {"fx_chorus_rate", 0.35f}, {"fx_chorus_depth", 0.25f}, {"fx_chorus_mix", 0.16f},
                {"fx_delay_on", 1.0f}, {"fx_delay_time_l", 0.38f}, {"fx_delay_time_r", 0.26f}, {"fx_delay_fb", 0.34f}, {"fx_delay_mix", 0.22f},
                {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.78f}, {"fx_reverb_damp", 0.35f}, {"fx_reverb_mix", 0.36f}
            };
            list.push_back(p);
        }

        // 4. Juno Warm Dream Pad (Analog VA)
        {
            PresetData p;
            p.name = "Juno Warm Dream Pad";
            p.category = "Analog Pad";
            p.description = "Silky Vangelis/Juno-106 analog synthwave pad with gentle PWM drift and wide cosmic reverb.";
            p.params = {
                {"poly_mode", 0.0f},
                {"osca_on", 1.0f}, {"osca_engine", 0.0f}, {"osca_wt_pos", 0.70f}, {"osca_unison", 5.0f}, {"osca_detune", 0.26f}, {"osca_width", 0.90f}, {"osca_level", 0.62f},
                {"oscb_on", 1.0f}, {"oscb_engine", 0.0f}, {"oscb_wt_pos", 0.98f}, {"oscb_warp_mode", 4.0f}, {"oscb_warp_amt", 0.38f}, {"oscb_unison", 3.0f}, {"oscb_detune", 0.22f}, {"oscb_oct", 1.0f}, {"oscb_level", 0.32f},
                {"flt_on", 1.0f}, {"flt_mode", 1.0f}, {"flt_cutoff", 980.0f}, {"flt_res", 0.14f}, {"flt_drive", 0.0f}, {"flt_fat", 0.20f},
                {"env1_attack", 0.75f}, {"env1_decay", 1.50f}, {"env1_sustain", 0.82f}, {"env1_release", 2.20f},
                {"env2_attack", 0.95f}, {"env2_decay", 1.80f}, {"env2_sustain", 0.50f}, {"env2_release", 1.80f},
                {"lfo1_shape", 0.0f}, {"lfo1_rate", 0.35f},
                {"mod1_src", 2.0f}, {"mod1_dst", 11.0f}, {"mod1_amt", 0.42f},
                {"mod2_src", 4.0f}, {"mod2_dst", 7.0f}, {"mod2_amt", 0.30f},
                {"fx_chorus_on", 1.0f}, {"fx_chorus_rate", 0.38f}, {"fx_chorus_depth", 0.55f}, {"fx_chorus_mix", 0.45f},
                {"fx_delay_on", 1.0f}, {"fx_delay_time_l", 0.45f}, {"fx_delay_time_r", 0.32f}, {"fx_delay_fb", 0.36f}, {"fx_delay_mix", 0.20f},
                {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.86f}, {"fx_reverb_damp", 0.32f}, {"fx_reverb_mix", 0.45f}
            };
            list.push_back(p);
        }

        // 5. Cathedral Neon Organ (Additive / Organ)
        {
            PresetData p;
            p.name = "Cathedral Neon Organ";
            p.category = "Additive";
            p.description = "Warm additive drawbar organ with rotary-like chorus shimmer and smooth hall acoustics.";
            p.params = {
                {"poly_mode", 0.0f},
                {"osca_on", 1.0f}, {"osca_engine", 4.0f}, {"osca_wt", 0.0f}, {"osca_wt_pos", 0.68f}, {"osca_unison", 2.0f}, {"osca_detune", 0.10f}, {"osca_level", 0.72f},
                {"oscb_on", 1.0f}, {"oscb_engine", 4.0f}, {"oscb_wt", 7.0f}, {"oscb_wt_pos", 0.45f}, {"oscb_oct", 1.0f}, {"oscb_level", 0.25f},
                {"flt_on", 1.0f}, {"flt_mode", 0.0f}, {"flt_cutoff", 5400.0f}, {"flt_res", 0.08f},
                {"env1_attack", 0.012f}, {"env1_decay", 0.25f}, {"env1_sustain", 0.90f}, {"env1_release", 0.22f},
                {"fx_chorus_on", 1.0f}, {"fx_chorus_rate", 1.40f}, {"fx_chorus_depth", 0.35f}, {"fx_chorus_mix", 0.35f},
                {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.72f}, {"fx_reverb_mix", 0.30f}
            };
            list.push_back(p);
        }

        // 6. Hyperwave Super Lead (Wavetable)
        {
            PresetData p;
            p.name = "Hyperwave Super Lead";
            p.category = "Wavetable Lead";
            p.description = "Crystal-clean band-limited supersaw wavetable lead with stereo ping-pong delay.";
            p.params = {
                {"poly_mode", 0.0f}, {"glide_time", 0.05f},
                {"osca_on", 1.0f}, {"osca_engine", 1.0f}, {"osca_wt", 2.0f}, {"osca_wt_pos", 0.48f}, {"osca_unison", 6.0f}, {"osca_detune", 0.26f}, {"osca_width", 0.85f}, {"osca_level", 0.72f},
                {"oscb_on", 1.0f}, {"oscb_engine", 1.0f}, {"oscb_wt", 1.0f}, {"oscb_wt_pos", 0.30f}, {"oscb_unison", 2.0f}, {"oscb_detune", 0.14f}, {"oscb_oct", 1.0f}, {"oscb_level", 0.32f},
                {"flt_on", 1.0f}, {"flt_mode", 0.0f}, {"flt_cutoff", 5600.0f}, {"flt_res", 0.14f}, {"flt_drive", 0.06f},
                {"env1_attack", 0.008f}, {"env1_decay", 0.35f}, {"env1_sustain", 0.85f}, {"env1_release", 0.40f},
                {"lfo1_shape", 0.0f}, {"lfo1_rate", 5.0f},
                {"mod1_src", 4.0f}, {"mod1_dst", 3.0f}, {"mod1_amt", 0.012f},
                {"fx_chorus_on", 1.0f}, {"fx_chorus_mix", 0.25f},
                {"fx_delay_on", 1.0f}, {"fx_delay_time_l", 0.375f}, {"fx_delay_time_r", 0.25f}, {"fx_delay_fb", 0.36f}, {"fx_delay_mix", 0.26f},
                {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.68f}, {"fx_reverb_mix", 0.26f}
            };
            list.push_back(p);
        }

        // 7. Solaris Crystal Bell (FM Synth)
        {
            PresetData p;
            p.name = "Solaris Crystal Bell";
            p.category = "FM Bell";
            p.description = "Sparkling clean FM glass bells with shimmer overtones and dreamy echo.";
            p.params = {
                {"poly_mode", 0.0f},
                {"osca_on", 1.0f}, {"osca_engine", 2.0f}, {"osca_wt", 3.0f}, {"osca_wt_pos", 0.42f}, {"osca_unison", 2.0f}, {"osca_detune", 0.10f}, {"osca_level", 0.68f},
                {"oscb_on", 1.0f}, {"oscb_engine", 4.0f}, {"oscb_wt", 2.0f}, {"oscb_wt_pos", 0.72f}, {"oscb_oct", 1.0f}, {"oscb_level", 0.32f},
                {"flt_on", 1.0f}, {"flt_mode", 0.0f}, {"flt_cutoff", 9000.0f}, {"flt_res", 0.06f},
                {"env1_attack", 0.002f}, {"env1_decay", 1.80f}, {"env1_sustain", 0.05f}, {"env1_release", 1.50f},
                {"env2_attack", 0.002f}, {"env2_decay", 0.45f}, {"env2_sustain", 0.0f}, {"env2_release", 0.50f},
                {"mod1_src", 2.0f}, {"mod1_dst", 1.0f}, {"mod1_amt", 0.35f},
                {"fx_chorus_on", 1.0f}, {"fx_chorus_mix", 0.28f},
                {"fx_delay_on", 1.0f}, {"fx_delay_time_l", 0.42f}, {"fx_delay_time_r", 0.28f}, {"fx_delay_fb", 0.42f}, {"fx_delay_mix", 0.28f},
                {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.82f}, {"fx_reverb_mix", 0.42f}
            };
            list.push_back(p);
        }

        // 8. Celestial Choir & Flute (Additive)
        {
            PresetData p;
            p.name = "Celestial Choir Flute";
            p.category = "Additive Pad";
            p.description = "Ethereal additive vocal choir blended with soft flute harmonics & airy breath.";
            p.params = {
                {"poly_mode", 0.0f},
                {"osca_on", 1.0f}, {"osca_engine", 4.0f}, {"osca_wt", 1.0f}, {"osca_wt_pos", 0.62f}, {"osca_unison", 4.0f}, {"osca_detune", 0.20f}, {"osca_level", 0.65f},
                {"oscb_on", 1.0f}, {"oscb_engine", 4.0f}, {"oscb_wt", 4.0f}, {"oscb_wt_pos", 0.70f}, {"oscb_oct", 1.0f}, {"oscb_level", 0.30f},
                {"noise_on", 1.0f}, {"noise_type", 4.0f}, {"noise_level", 0.08f}, {"noise_pitch", 0.60f},
                {"flt_on", 1.0f}, {"flt_mode", 0.0f}, {"flt_cutoff", 3200.0f}, {"flt_res", 0.10f},
                {"env1_attack", 0.45f}, {"env1_decay", 1.20f}, {"env1_sustain", 0.85f}, {"env1_release", 1.60f},
                {"fx_chorus_on", 1.0f}, {"fx_chorus_mix", 0.35f},
                {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.88f}, {"fx_reverb_mix", 0.48f}
            };
            list.push_back(p);
        }

        // 9. Laser Kalimba Pluck (Physical + FM Hybrid)
        {
            PresetData p;
            p.name = "Laser Kalimba Pluck";
            p.category = "Hybrid Pluck";
            p.description = "Physical waveguide kalimba layered with crisp FM mallet transient for melodic arps.";
            p.params = {
                {"poly_mode", 0.0f},
                {"osca_on", 1.0f}, {"osca_engine", 3.0f}, {"osca_wt", 3.0f}, {"osca_wt_pos", 0.58f}, {"osca_warp_amt", 0.18f}, {"osca_level", 0.74f},
                {"oscb_on", 1.0f}, {"oscb_engine", 2.0f}, {"oscb_wt", 2.0f}, {"oscb_wt_pos", 0.25f}, {"oscb_level", 0.34f},
                {"flt_on", 1.0f}, {"flt_mode", 0.0f}, {"flt_cutoff", 4200.0f}, {"flt_res", 0.12f},
                {"env1_attack", 0.002f}, {"env1_decay", 0.55f}, {"env1_sustain", 0.0f}, {"env1_release", 0.45f},
                {"env2_attack", 0.001f}, {"env2_decay", 0.15f}, {"env2_sustain", 0.0f}, {"env2_release", 0.15f},
                {"mod1_src", 2.0f}, {"mod1_dst", 11.0f}, {"mod1_amt", 0.40f},
                {"fx_delay_on", 1.0f}, {"fx_delay_time_l", 0.30f}, {"fx_delay_time_r", 0.20f}, {"fx_delay_fb", 0.40f}, {"fx_delay_mix", 0.30f},
                {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.65f}, {"fx_reverb_mix", 0.28f}
            };
            list.push_back(p);
        }

        // 10. Cyberpunk Reese (Wavetable Bass)
        {
            PresetData p;
            p.name = "Cyberpunk Reese";
            p.category = "Wavetable Bass";
            p.description = "Controlled, rich moving neuro Reese bass with warm tape saturation & clean sub.";
            p.params = {
                {"poly_mode", 2.0f}, {"glide_time", 0.12f},
                {"osca_on", 1.0f}, {"osca_engine", 1.0f}, {"osca_wt", 5.0f}, {"osca_wt_pos", 0.38f}, {"osca_unison", 5.0f}, {"osca_detune", 0.36f}, {"osca_oct", -1.0f}, {"osca_level", 0.72f},
                {"oscb_on", 1.0f}, {"oscb_engine", 1.0f}, {"oscb_wt", 4.0f}, {"oscb_wt_pos", 0.28f}, {"oscb_unison", 3.0f}, {"oscb_detune", 0.25f}, {"oscb_oct", -1.0f}, {"oscb_level", 0.42f},
                {"sub_on", 1.0f}, {"sub_shape", 0.0f}, {"sub_oct", -1.0f}, {"sub_level", 0.48f}, {"sub_direct", 1.0f},
                {"flt_on", 1.0f}, {"flt_mode", 1.0f}, {"flt_cutoff", 680.0f}, {"flt_res", 0.30f}, {"flt_drive", 0.24f}, {"flt_fat", 0.35f},
                {"env1_attack", 0.015f}, {"env1_decay", 0.50f}, {"env1_sustain", 0.88f}, {"env1_release", 0.25f},
                {"lfo1_shape", 0.0f}, {"lfo1_rate", 0.45f},
                {"mod1_src", 4.0f}, {"mod1_dst", 1.0f}, {"mod1_amt", 0.38f},
                {"mod2_src", 4.0f}, {"mod2_dst", 11.0f}, {"mod2_amt", 0.22f},
                {"fx_dist_on", 1.0f}, {"fx_dist_type", 1.0f}, {"fx_dist_drive", 0.32f}, {"fx_dist_mix", 0.35f},
                {"fx_chorus_on", 1.0f}, {"fx_chorus_mix", 0.24f},
                {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.40f}, {"fx_reverb_mix", 0.12f}
            };
            list.push_back(p);
        }

        // 11. Acid Neon 303 (Analog VA)
        {
            PresetData p;
            p.name = "Acid Neon 303";
            p.category = "Acid";
            p.description = "Classic resonant TB-303 squelchy analog acid bass line with glide & tempo delay.";
            p.params = {
                {"poly_mode", 2.0f}, {"glide_time", 0.08f},
                {"osca_on", 1.0f}, {"osca_engine", 0.0f}, {"osca_wt_pos", 0.66f}, {"osca_unison", 1.0f}, {"osca_oct", -1.0f}, {"osca_level", 0.78f},
                {"flt_on", 1.0f}, {"flt_mode", 1.0f}, {"flt_cutoff", 240.0f}, {"flt_res", 0.72f}, {"flt_drive", 0.28f}, {"flt_fat", 0.30f},
                {"env1_attack", 0.002f}, {"env1_decay", 0.24f}, {"env1_sustain", 0.22f}, {"env1_release", 0.12f},
                {"env2_attack", 0.002f}, {"env2_decay", 0.20f}, {"env2_sustain", 0.05f}, {"env2_release", 0.10f},
                {"mod1_src", 2.0f}, {"mod1_dst", 11.0f}, {"mod1_amt", 0.66f},
                {"fx_dist_on", 1.0f}, {"fx_dist_type", 0.0f}, {"fx_dist_drive", 0.30f}, {"fx_dist_mix", 0.32f},
                {"fx_delay_on", 1.0f}, {"fx_delay_time_l", 0.25f}, {"fx_delay_time_r", 0.375f}, {"fx_delay_fb", 0.42f}, {"fx_delay_mix", 0.26f}
            };
            list.push_back(p);
        }

        // 12. Init Clean Analog (kept at index 11!)
        {
            PresetData p;
            p.name = "Init Clean Analog";
            p.category = "Init";
            p.description = "Crystal-clean single analog saw oscillator with zero FX for starting from scratch.";
            p.params = {
                {"poly_mode", 0.0f}, {"glide_time", 0.0f},
                {"osca_on", 1.0f}, {"osca_engine", 0.0f}, {"osca_wt_pos", 0.66f}, {"osca_unison", 1.0f}, {"osca_level", 0.70f},
                {"flt_on", 1.0f}, {"flt_mode", 0.0f}, {"flt_cutoff", 16000.0f}, {"flt_res", 0.0f}, {"flt_drive", 0.0f},
                {"env1_attack", 0.005f}, {"env1_decay", 0.30f}, {"env1_sustain", 0.85f}, {"env1_release", 0.25f}
            };
            list.push_back(p);
        }

        // 13. Blade Runner Shimmer Brass (Analog + Shimmer + Vintage Drift)
        {
            PresetData p;
            p.name = "Blade Runner CS-80";
            p.category = "Cinematic Brass";
            p.description = "Iconic sweeping Vangelis CS-80 analog brass with vintage drift & +1 oct shimmer reverb.";
            p.macroNames = { "BRASS", "DRIFT", "SHIMMER", "SPACE" };
            p.params = {
                {"poly_mode", 0.0f}, {"vintage_drift", 0.45f},
                {"osca_on", 1.0f}, {"osca_engine", 0.0f}, {"osca_wt_pos", 0.66f}, {"osca_unison", 4.0f}, {"osca_detune", 0.24f}, {"osca_level", 0.68f},
                {"oscb_on", 1.0f}, {"oscb_engine", 0.0f}, {"oscb_wt_pos", 0.68f}, {"oscb_unison", 2.0f}, {"oscb_oct", -1.0f}, {"oscb_level", 0.36f},
                {"flt_on", 1.0f}, {"flt_mode", 1.0f}, {"flt_cutoff", 720.0f}, {"flt_res", 0.16f}, {"flt_keytrack", 0.40f},
                {"env1_attack", 0.28f}, {"env1_decay", 1.40f}, {"env1_sustain", 0.84f}, {"env1_release", 2.10f},
                {"env2_attack", 0.45f}, {"env2_decay", 1.60f}, {"env2_sustain", 0.48f}, {"env2_release", 1.50f},
                {"mod1_src", 2.0f}, {"mod1_dst", 11.0f}, {"mod1_amt", 0.52f},
                {"mod5_src", 9.0f}, {"mod5_dst", 11.0f}, {"mod5_amt", 0.45f},
                {"fx_chorus_on", 1.0f}, {"fx_chorus_mix", 0.32f},
                {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.88f}, {"fx_reverb_mix", 0.42f},
                {"fx_shimmer_on", 1.0f}, {"fx_shimmer_amt", 0.55f}, {"fx_shimmer_tone", 0.62f}, {"fx_shimmer_mix", 0.30f}
            };
            list.push_back(p);
        }

        // 14. Sunset VHS Lo-Fi Keys (FM + VHS Tape 1984)
        {
            PresetData p;
            p.name = "VHS 1984 Lo-Fi Keys";
            p.category = "Lo-Fi VHS";
            p.description = "Warm nostalgic Rhodes keys drenched in 1984 VHS tape wow, flutter, and gentle drift.";
            p.macroNames = { "TINE", "WOW", "FILTER", "ROOM" };
            p.params = {
                {"poly_mode", 0.0f}, {"vintage_drift", 0.55f},
                {"osca_on", 1.0f}, {"osca_engine", 2.0f}, {"osca_wt", 0.0f}, {"osca_wt_pos", 0.22f}, {"osca_level", 0.72f},
                {"oscb_on", 1.0f}, {"oscb_engine", 0.0f}, {"oscb_wt_pos", 0.30f}, {"oscb_level", 0.24f},
                {"flt_on", 1.0f}, {"flt_mode", 0.0f}, {"flt_cutoff", 3200.0f}, {"flt_res", 0.08f},
                {"env1_attack", 0.008f}, {"env1_decay", 1.45f}, {"env1_sustain", 0.32f}, {"env1_release", 0.75f},
                {"fx_vhs_on", 1.0f}, {"fx_vhs_wow", 0.55f}, {"fx_vhs_flutter", 0.38f}, {"fx_vhs_age", 0.48f}, {"fx_vhs_mix", 0.72f},
                {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.56f}, {"fx_reverb_mix", 0.26f}
            };
            list.push_back(p);
        }

        // 15. Granular Aurora Cloud (Engine 5 Granular + Shimmer)
        {
            PresetData p;
            p.name = "Granular Aurora Cloud";
            p.category = "Granular Ambient";
            p.description = "Ethereal crystalline granular texture cloud floating through +1 octave shimmer space.";
            p.macroNames = { "SCAN", "GRAIN", "CUTOFF", "SHIMMER" };
            p.params = {
                {"poly_mode", 0.0f}, {"vintage_drift", 0.25f},
                {"osca_on", 1.0f}, {"osca_engine", 5.0f}, {"osca_wt_pos", 0.35f}, {"osca_detune", 0.32f}, {"osca_width", 0.95f}, {"osca_warp_amt", 0.35f}, {"osca_level", 0.74f},
                {"oscb_on", 1.0f}, {"oscb_engine", 5.0f}, {"oscb_wt_pos", 0.65f}, {"oscb_detune", 0.28f}, {"oscb_oct", 1.0f}, {"oscb_level", 0.38f},
                {"flt_on", 1.0f}, {"flt_mode", 0.0f}, {"flt_cutoff", 5200.0f}, {"flt_res", 0.10f},
                {"env1_attack", 1.10f}, {"env1_decay", 2.00f}, {"env1_sustain", 0.85f}, {"env1_release", 2.80f},
                {"lfo1_shape", 0.0f}, {"lfo1_rate", 0.18f},
                {"mod1_src", 4.0f}, {"mod1_dst", 1.0f}, {"mod1_amt", 0.38f},
                {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.90f}, {"fx_reverb_mix", 0.45f},
                {"fx_shimmer_on", 1.0f}, {"fx_shimmer_amt", 0.65f}, {"fx_shimmer_tone", 0.70f}, {"fx_shimmer_mix", 0.42f}
            };
            list.push_back(p);
        }

        // 16. Synthwave Sidechain Chords (Chord Unison + Sidechain Pump!)
        {
            PresetData p;
            p.name = "Neon Pump Chords";
            p.category = "Synthwave";
            p.description = "Tempo-synced 1/4 sidechain-pumping minor chord stack with crisp OTT & Juno chorus.";
            p.macroNames = { "BRIGHT", "PUMP", "WIDTH", "VERB" };
            p.params = {
                {"poly_mode", 0.0f}, {"vintage_drift", 0.22f},
                {"osca_on", 1.0f}, {"osca_engine", 0.0f}, {"osca_wt_pos", 0.68f}, {"osca_unison", 5.0f}, {"osca_unison_mode", 4.0f}, {"osca_detune", 0.22f}, {"osca_width", 0.92f}, {"osca_level", 0.68f},
                {"flt_on", 1.0f}, {"flt_mode", 1.0f}, {"flt_cutoff", 3600.0f}, {"flt_res", 0.14f},
                {"env1_attack", 0.015f}, {"env1_decay", 0.60f}, {"env1_sustain", 0.82f}, {"env1_release", 0.55f},
                {"fx_chorus_on", 1.0f}, {"fx_chorus_mix", 0.32f},
                {"fx_ott_on", 1.0f}, {"fx_ott_depth", 0.35f}, {"fx_ott_mix", 0.30f},
                {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.68f}, {"fx_reverb_mix", 0.28f},
                {"fx_pump_on", 1.0f}, {"fx_pump_depth", 0.72f}, {"fx_pump_rate", 0.0f}, {"fx_pump_shape", 0.48f}
            };
            list.push_back(p);
        }

        // 17. Power Fifth Rave Stack (Chord Unison Power + OTT)
        {
            PresetData p;
            p.name = "Cyber Rave 5th Stack";
            p.category = "Wavetable Lead";
            p.description = "Massive 1-finger power-chord unison supersaw stack with OTT punch and delay.";
            p.params = {
                {"poly_mode", 0.0f},
                {"osca_on", 1.0f}, {"osca_engine", 1.0f}, {"osca_wt", 2.0f}, {"osca_wt_pos", 0.55f}, {"osca_unison", 6.0f}, {"osca_unison_mode", 3.0f}, {"osca_detune", 0.28f}, {"osca_width", 0.95f}, {"osca_level", 0.68f},
                {"flt_on", 1.0f}, {"flt_mode", 0.0f}, {"flt_cutoff", 7800.0f}, {"flt_res", 0.12f},
                {"env1_attack", 0.004f}, {"env1_decay", 0.45f}, {"env1_sustain", 0.75f}, {"env1_release", 0.32f},
                {"fx_ott_on", 1.0f}, {"fx_ott_depth", 0.45f}, {"fx_ott_mix", 0.38f},
                {"fx_delay_on", 1.0f}, {"fx_delay_time_l", 0.25f}, {"fx_delay_time_r", 0.375f}, {"fx_delay_mix", 0.22f},
                {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.64f}, {"fx_reverb_mix", 0.25f}
            };
            list.push_back(p);
        }

        // 18. Prophet-5 Warm Poly (Analog VA + Vintage Drift)
        {
            PresetData p;
            p.name = "Prophet-5 Vintage Poly";
            p.category = "Analog Keys";
            p.description = "Authentic 1978 dual-oscillator analog poly synth with organic per-voice vintage drift.";
            p.params = {
                {"poly_mode", 0.0f}, {"vintage_drift", 0.60f},
                {"osca_on", 1.0f}, {"osca_engine", 0.0f}, {"osca_wt_pos", 0.66f}, {"osca_unison", 2.0f}, {"osca_detune", 0.14f}, {"osca_level", 0.65f},
                {"oscb_on", 1.0f}, {"oscb_engine", 0.0f}, {"oscb_wt_pos", 0.92f}, {"oscb_fine", 6.0f}, {"oscb_level", 0.42f},
                {"flt_on", 1.0f}, {"flt_mode", 1.0f}, {"flt_cutoff", 1450.0f}, {"flt_res", 0.20f}, {"flt_keytrack", 0.45f},
                {"env1_attack", 0.012f}, {"env1_decay", 0.85f}, {"env1_sustain", 0.62f}, {"env1_release", 0.65f},
                {"env2_attack", 0.010f}, {"env2_decay", 0.55f}, {"env2_sustain", 0.18f}, {"env2_release", 0.45f},
                {"mod1_src", 2.0f}, {"mod1_dst", 11.0f}, {"mod1_amt", 0.44f},
                {"fx_chorus_on", 1.0f}, {"fx_chorus_mix", 0.28f},
                {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.58f}, {"fx_reverb_mix", 0.22f}
            };
            list.push_back(p);
        }

        // 19. Subterranean Moog Bass (Analog VA)
        {
            PresetData p;
            p.name = "Minimoog Sub Fat Bass";
            p.category = "Analog Bass";
            p.description = "Deep, rounded 3-oscillator style Moog bass with clean sine sub & zero buzz.";
            p.params = {
                {"poly_mode", 1.0f}, {"glide_time", 0.04f}, {"vintage_drift", 0.30f},
                {"osca_on", 1.0f}, {"osca_engine", 0.0f}, {"osca_wt_pos", 0.52f}, {"osca_unison", 2.0f}, {"osca_detune", 0.12f}, {"osca_oct", -1.0f}, {"osca_level", 0.70f},
                {"oscb_on", 1.0f}, {"oscb_engine", 0.0f}, {"oscb_wt_pos", 0.66f}, {"oscb_oct", -2.0f}, {"oscb_level", 0.42f},
                {"sub_on", 1.0f}, {"sub_shape", 0.0f}, {"sub_oct", -1.0f}, {"sub_level", 0.50f}, {"sub_direct", 1.0f},
                {"flt_on", 1.0f}, {"flt_mode", 1.0f}, {"flt_cutoff", 290.0f}, {"flt_res", 0.22f}, {"flt_fat", 0.35f},
                {"env1_attack", 0.004f}, {"env1_decay", 0.42f}, {"env1_sustain", 0.72f}, {"env1_release", 0.16f},
                {"env2_attack", 0.003f}, {"env2_decay", 0.26f}, {"env2_sustain", 0.06f},
                {"mod1_src", 2.0f}, {"mod1_dst", 11.0f}, {"mod1_amt", 0.48f}
            };
            list.push_back(p);
        }

        // 20. Tokyo FM Bell Pluck (FM Synth)
        {
            PresetData p;
            p.name = "Tokyo Glass FM Bell";
            p.category = "FM Keys";
            p.description = "Sparkling 3.5:1 ratio Japanese FM bell keys with crystal delay & shimmer tail.";
            p.params = {
                {"poly_mode", 0.0f},
                {"osca_on", 1.0f}, {"osca_engine", 2.0f}, {"osca_wt", 3.0f}, {"osca_wt_pos", 0.36f}, {"osca_level", 0.70f},
                {"oscb_on", 1.0f}, {"oscb_engine", 2.0f}, {"oscb_wt", 7.0f}, {"oscb_wt_pos", 0.20f}, {"oscb_oct", 1.0f}, {"oscb_level", 0.26f},
                {"flt_on", 1.0f}, {"flt_mode", 0.0f}, {"flt_cutoff", 10500.0f}, {"flt_res", 0.04f},
                {"env1_attack", 0.002f}, {"env1_decay", 2.20f}, {"env1_sustain", 0.05f}, {"env1_release", 1.60f},
                {"env2_attack", 0.002f}, {"env2_decay", 0.45f}, {"env2_sustain", 0.02f},
                {"mod1_src", 2.0f}, {"mod1_dst", 1.0f}, {"mod1_amt", 0.45f},
                {"fx_delay_on", 1.0f}, {"fx_delay_time_l", 0.375f}, {"fx_delay_time_r", 0.25f}, {"fx_delay_mix", 0.24f},
                {"fx_shimmer_on", 1.0f}, {"fx_shimmer_amt", 0.48f}, {"fx_shimmer_mix", 0.28f}
            };
            list.push_back(p);
        }

        // 21. Acoustic Nylon Guitar (Physical Pluck)
        {
            PresetData p;
            p.name = "Acoustic Nylon Guitar";
            p.category = "Physical";
            p.description = "Warm plucked nylon-string guitar via Karplus-Strong waveguide with body EQ & hall.";
            p.params = {
                {"poly_mode", 0.0f}, {"chord_strum", 24.0f},
                {"osca_on", 1.0f}, {"osca_engine", 3.0f}, {"osca_wt", 0.0f}, {"osca_wt_pos", 0.58f}, {"osca_warp_amt", 0.36f}, {"osca_level", 0.80f},
                {"flt_on", 1.0f}, {"flt_mode", 0.0f}, {"flt_cutoff", 5200.0f}, {"flt_res", 0.06f},
                {"env1_attack", 0.002f}, {"env1_decay", 1.90f}, {"env1_sustain", 0.0f}, {"env1_release", 1.10f},
                {"fx_eq_on", 1.0f}, {"fx_eq_low", 2.0f}, {"fx_eq_mid", 1.0f}, {"fx_eq_high", -1.0f},
                {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.55f}, {"fx_reverb_mix", 0.24f}
            };
            list.push_back(p);
        }

        // 22. Afro Kalimba Thumb Piano (Physical Pluck)
        {
            PresetData p;
            p.name = "Sunset Kalimba Pluck";
            p.category = "Physical";
            p.description = "Percussive wooden kalimba mallet pluck with ping-pong stereo echo.";
            p.params = {
                {"poly_mode", 0.0f},
                {"osca_on", 1.0f}, {"osca_engine", 3.0f}, {"osca_wt", 3.0f}, {"osca_wt_pos", 0.45f}, {"osca_warp_amt", 0.42f}, {"osca_level", 0.78f},
                {"oscb_on", 1.0f}, {"oscb_engine", 2.0f}, {"oscb_wt", 1.0f}, {"oscb_wt_pos", 0.14f}, {"oscb_level", 0.22f},
                {"flt_on", 1.0f}, {"flt_mode", 0.0f}, {"flt_cutoff", 4800.0f}, {"flt_res", 0.05f},
                {"env1_attack", 0.002f}, {"env1_decay", 0.75f}, {"env1_sustain", 0.0f}, {"env1_release", 0.55f},
                {"fx_delay_on", 1.0f}, {"fx_delay_time_l", 0.30f}, {"fx_delay_time_r", 0.20f}, {"fx_delay_mix", 0.22f},
                {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.52f}, {"fx_reverb_mix", 0.22f}
            };
            list.push_back(p);
        }

        // 23. Celestial Angel Choir (Additive Choir + Shimmer)
        {
            PresetData p;
            p.name = "Celestial Angel Choir";
            p.category = "Additive";
            p.description = "Lush 12-harmonic vocal formant choir floating in wide stereo chorus & shimmer.";
            p.params = {
                {"poly_mode", 0.0f}, {"vintage_drift", 0.25f},
                {"osca_on", 1.0f}, {"osca_engine", 4.0f}, {"osca_wt", 1.0f}, {"osca_wt_pos", 0.62f}, {"osca_unison", 4.0f}, {"osca_detune", 0.20f}, {"osca_width", 0.90f}, {"osca_level", 0.68f},
                {"oscb_on", 1.0f}, {"oscb_engine", 4.0f}, {"oscb_wt", 7.0f}, {"oscb_wt_pos", 0.48f}, {"oscb_oct", 1.0f}, {"oscb_level", 0.24f},
                {"flt_on", 1.0f}, {"flt_mode", 0.0f}, {"flt_cutoff", 4200.0f}, {"flt_res", 0.08f},
                {"env1_attack", 0.85f}, {"env1_decay", 1.50f}, {"env1_sustain", 0.88f}, {"env1_release", 2.40f},
                {"fx_chorus_on", 1.0f}, {"fx_chorus_mix", 0.40f},
                {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.86f}, {"fx_reverb_mix", 0.44f},
                {"fx_shimmer_on", 1.0f}, {"fx_shimmer_amt", 0.52f}, {"fx_shimmer_mix", 0.30f}
            };
            list.push_back(p);
        }

        // 24. Breath of Kyoto Flute (Additive Flute + Air)
        {
            PresetData p;
            p.name = "Breath of Kyoto Flute";
            p.category = "Additive";
            p.description = "Expressive pure harmonic bamboo flute with delicate airy shimmer breath & legato glide.";
            p.params = {
                {"poly_mode", 2.0f}, {"glide_time", 0.08f},
                {"osca_on", 1.0f}, {"osca_engine", 4.0f}, {"osca_wt", 4.0f}, {"osca_wt_pos", 0.55f}, {"osca_level", 0.74f},
                {"noise_on", 1.0f}, {"noise_type", 4.0f}, {"noise_level", 0.06f}, {"noise_pitch", 0.68f},
                {"flt_on", 1.0f}, {"flt_mode", 0.0f}, {"flt_cutoff", 5600.0f}, {"flt_res", 0.06f},
                {"env1_attack", 0.14f}, {"env1_decay", 0.60f}, {"env1_sustain", 0.84f}, {"env1_release", 0.45f},
                {"lfo1_shape", 0.0f}, {"lfo1_rate", 5.2f},
                {"mod1_src", 4.0f}, {"mod1_dst", 3.0f}, {"mod1_amt", 0.025f},
                {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.72f}, {"fx_reverb_mix", 0.32f}
            };
            list.push_back(p);
        }

        // 25. Retro 8-Bit Arcade Lead (Wavetable Chiptune)
        {
            PresetData p;
            p.name = "8-Bit Arcade Chiptune";
            p.category = "Chiptune";
            p.description = "Crisp NES/GameBoy pulse & chiptune wavetable lead with tight slap delay.";
            p.params = {
                {"poly_mode", 1.0f}, {"glide_time", 0.02f},
                {"osca_on", 1.0f}, {"osca_engine", 1.0f}, {"osca_wt", 6.0f}, {"osca_wt_pos", 0.42f}, {"osca_level", 0.70f},
                {"flt_on", 1.0f}, {"flt_mode", 0.0f}, {"flt_cutoff", 11000.0f}, {"flt_res", 0.05f},
                {"env1_attack", 0.002f}, {"env1_decay", 0.25f}, {"env1_sustain", 0.78f}, {"env1_release", 0.12f},
                {"fx_delay_on", 1.0f}, {"fx_delay_time_l", 0.18f}, {"fx_delay_time_r", 0.24f}, {"fx_delay_mix", 0.18f}
            };
            list.push_back(p);
        }

        // 26. Deep House FM Donk Bass (FM Synth)
        {
            PresetData p;
            p.name = "Deep House FM Bass";
            p.category = "FM Bass";
            p.description = "Punchy UK garage / deep house 2:1 FM woody bass pluck with tight low end.";
            p.params = {
                {"poly_mode", 1.0f}, {"glide_time", 0.03f},
                {"osca_on", 1.0f}, {"osca_engine", 2.0f}, {"osca_wt", 1.0f}, {"osca_wt_pos", 0.18f}, {"osca_oct", -1.0f}, {"osca_level", 0.76f},
                {"sub_on", 1.0f}, {"sub_shape", 0.0f}, {"sub_oct", -1.0f}, {"sub_level", 0.42f}, {"sub_direct", 1.0f},
                {"flt_on", 1.0f}, {"flt_mode", 1.0f}, {"flt_cutoff", 1200.0f}, {"flt_res", 0.12f},
                {"env1_attack", 0.002f}, {"env1_decay", 0.34f}, {"env1_sustain", 0.12f}, {"env1_release", 0.14f},
                {"env2_attack", 0.002f}, {"env2_decay", 0.16f}, {"env2_sustain", 0.0f},
                {"mod1_src", 2.0f}, {"mod1_dst", 1.0f}, {"mod1_amt", 0.55f},
                {"fx_ott_on", 1.0f}, {"fx_ott_depth", 0.35f}, {"fx_ott_mix", 0.28f}
            };
            list.push_back(p);
        }

        // 27. Phaser Jean-Michel Strings (Analog + Neon Phaser)
        {
            PresetData p;
            p.name = "Oxygene Phaser Strings";
            p.category = "Analog Pad";
            p.description = "Classic 70s/80s Solina string ensemble sweeping through lush 4-stage stereo phaser.";
            p.params = {
                {"poly_mode", 0.0f}, {"vintage_drift", 0.35f},
                {"osca_on", 1.0f}, {"osca_engine", 4.0f}, {"osca_wt", 5.0f}, {"osca_wt_pos", 0.78f}, {"osca_unison", 4.0f}, {"osca_detune", 0.20f}, {"osca_level", 0.65f},
                {"oscb_on", 1.0f}, {"oscb_engine", 0.0f}, {"oscb_wt_pos", 0.66f}, {"oscb_oct", 1.0f}, {"oscb_unison", 2.0f}, {"oscb_level", 0.30f},
                {"flt_on", 1.0f}, {"flt_mode", 0.0f}, {"flt_cutoff", 4800.0f}, {"flt_res", 0.10f},
                {"env1_attack", 0.45f}, {"env1_decay", 1.20f}, {"env1_sustain", 0.88f}, {"env1_release", 1.60f},
                {"fx_phaser_on", 1.0f}, {"fx_phaser_rate", 0.22f}, {"fx_phaser_depth", 0.65f}, {"fx_phaser_fb", 0.45f}, {"fx_phaser_mix", 0.55f},
                {"fx_chorus_on", 1.0f}, {"fx_chorus_mix", 0.35f},
                {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.78f}, {"fx_reverb_mix", 0.35f}
            };
            list.push_back(p);
        }

        // 28. Dual-Filter Formant Talker (Wavetable + Dual Parallel Filter)
        {
            PresetData p;
            p.name = "Cyber Formant Talker";
            p.category = "Wavetable Lead";
            p.description = "Expressive dual-filter formant vocal synth with LFO vowel sweep & stereo delay.";
            p.params = {
                {"poly_mode", 0.0f},
                {"osca_on", 1.0f}, {"osca_engine", 1.0f}, {"osca_wt", 4.0f}, {"osca_wt_pos", 0.45f}, {"osca_unison", 3.0f}, {"osca_detune", 0.18f}, {"osca_level", 0.70f},
                {"flt_on", 1.0f}, {"flt_mode", 7.0f}, {"flt_cutoff", 950.0f}, {"flt_res", 0.38f},
                {"flt2_on", 1.0f}, {"flt2_parallel", 1.0f}, {"flt2_mode", 0.0f}, {"flt2_cutoff", 2600.0f}, {"flt2_res", 0.15f},
                {"env1_attack", 0.02f}, {"env1_decay", 0.60f}, {"env1_sustain", 0.80f}, {"env1_release", 0.50f},
                {"lfo1_shape", 0.0f}, {"lfo1_rate", 0.65f},
                {"mod1_src", 4.0f}, {"mod1_dst", 11.0f}, {"mod1_amt", 0.36f},
                {"mod2_src", 4.0f}, {"mod2_dst", 1.0f}, {"mod2_amt", 0.32f},
                {"fx_delay_on", 1.0f}, {"fx_delay_mix", 0.24f}, {"fx_reverb_on", 1.0f}, {"fx_reverb_mix", 0.26f}
            };
            list.push_back(p);
        }

        // 29. Midnight Drive Pluck (Analog VA Synthwave Arp Pluck)
        {
            PresetData p;
            p.name = "Midnight Drive Pluck";
            p.category = "Synthwave";
            p.description = "Snappy 80s Kavinsky/Timecop1983 arpeggio pluck ready for the 16-step sequencer.";
            p.params = {
                {"poly_mode", 0.0f}, {"vintage_drift", 0.20f},
                {"osca_on", 1.0f}, {"osca_engine", 0.0f}, {"osca_wt_pos", 0.66f}, {"osca_unison", 3.0f}, {"osca_detune", 0.16f}, {"osca_level", 0.72f},
                {"oscb_on", 1.0f}, {"oscb_engine", 0.0f}, {"oscb_wt_pos", 0.94f}, {"oscb_oct", 1.0f}, {"oscb_level", 0.32f},
                {"flt_on", 1.0f}, {"flt_mode", 1.0f}, {"flt_cutoff", 420.0f}, {"flt_res", 0.22f},
                {"env1_attack", 0.002f}, {"env1_decay", 0.28f}, {"env1_sustain", 0.08f}, {"env1_release", 0.22f},
                {"env2_attack", 0.002f}, {"env2_decay", 0.19f}, {"env2_sustain", 0.04f},
                {"mod1_src", 2.0f}, {"mod1_dst", 11.0f}, {"mod1_amt", 0.62f},
                {"fx_chorus_on", 1.0f}, {"fx_chorus_mix", 0.24f},
                {"fx_delay_on", 1.0f}, {"fx_delay_time_l", 0.375f}, {"fx_delay_time_r", 0.25f}, {"fx_delay_mix", 0.28f},
                {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.62f}, {"fx_reverb_mix", 0.24f}
            };
            list.push_back(p);
        }

        // 30. Dusty VHS Tape Pad (Analog + VHS + Shimmer)
        {
            PresetData p;
            p.name = "Dusty Boards of Tape";
            p.category = "Lo-Fi VHS";
            p.description = "Boards-of-Canada inspired warbly detuned analog pad with VHS age & soft tape drift.";
            p.params = {
                {"poly_mode", 0.0f}, {"vintage_drift", 0.75f},
                {"osca_on", 1.0f}, {"osca_engine", 0.0f}, {"osca_wt_pos", 0.38f}, {"osca_unison", 3.0f}, {"osca_detune", 0.25f}, {"osca_level", 0.64f},
                {"oscb_on", 1.0f}, {"oscb_engine", 0.0f}, {"oscb_wt_pos", 0.64f}, {"oscb_oct", -1.0f}, {"oscb_level", 0.34f},
                {"flt_on", 1.0f}, {"flt_mode", 1.0f}, {"flt_cutoff", 1150.0f}, {"flt_res", 0.18f},
                {"env1_attack", 0.65f}, {"env1_decay", 1.50f}, {"env1_sustain", 0.82f}, {"env1_release", 2.10f},
                {"fx_vhs_on", 1.0f}, {"fx_vhs_wow", 0.72f}, {"fx_vhs_flutter", 0.45f}, {"fx_vhs_age", 0.62f}, {"fx_vhs_mix", 0.80f},
                {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.80f}, {"fx_reverb_mix", 0.36f}
            };
            list.push_back(p);
        }

        // 31. Dark Techno Rumble Bass (Analog + Dual Filter + Pump)
        {
            PresetData p;
            p.name = "Berlin Techno Pulse";
            p.category = "Analog Bass";
            p.description = "Driving Berlin warehouse synth bass with sidechain pump & subtle tube drive.";
            p.params = {
                {"poly_mode", 1.0f}, {"glide_time", 0.03f},
                {"osca_on", 1.0f}, {"osca_engine", 0.0f}, {"osca_wt_pos", 0.72f}, {"osca_unison", 3.0f}, {"osca_detune", 0.20f}, {"osca_oct", -1.0f}, {"osca_level", 0.72f},
                {"sub_on", 1.0f}, {"sub_shape", 0.0f}, {"sub_oct", -1.0f}, {"sub_level", 0.48f}, {"sub_direct", 1.0f},
                {"flt_on", 1.0f}, {"flt_mode", 1.0f}, {"flt_cutoff", 340.0f}, {"flt_res", 0.28f}, {"flt_drive", 0.18f},
                {"env1_attack", 0.004f}, {"env1_decay", 0.35f}, {"env1_sustain", 0.78f}, {"env1_release", 0.15f},
                {"fx_pump_on", 1.0f}, {"fx_pump_depth", 0.65f}, {"fx_pump_rate", 0.0f}, {"fx_pump_shape", 0.55f},
                {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.45f}, {"fx_reverb_mix", 0.12f}
            };
            list.push_back(p);
        }

        // 32. Granular Vocal Shimmer (Engine 5 Granular Choir + Shimmer)
        {
            PresetData p;
            p.name = "Granular Choir Horizon";
            p.category = "Granular Ambient";
            p.description = "Warm stereo granular choir clouds evolving into endless cosmic shimmer reverb.";
            p.params = {
                {"poly_mode", 0.0f}, {"vintage_drift", 0.20f},
                {"osca_on", 1.0f}, {"osca_engine", 5.0f}, {"osca_wt_pos", 0.45f}, {"osca_detune", 0.26f}, {"osca_width", 0.90f}, {"osca_level", 0.70f},
                {"oscb_on", 1.0f}, {"oscb_engine", 5.0f}, {"oscb_wt_pos", 0.25f}, {"oscb_detune", 0.22f}, {"oscb_width", 0.90f}, {"oscb_level", 0.52f},
                {"flt_on", 1.0f}, {"flt_mode", 0.0f}, {"flt_cutoff", 4400.0f}, {"flt_res", 0.08f},
                {"env1_attack", 1.35f}, {"env1_decay", 2.20f}, {"env1_sustain", 0.86f}, {"env1_release", 3.20f},
                {"fx_chorus_on", 1.0f}, {"fx_chorus_mix", 0.32f},
                {"fx_reverb_on", 1.0f}, {"fx_reverb_size", 0.92f}, {"fx_reverb_mix", 0.46f},
                {"fx_shimmer_on", 1.0f}, {"fx_shimmer_amt", 0.60f}, {"fx_shimmer_mix", 0.38f}
            };
            list.push_back(p);
        }

        // === CLASSIC HARDWARE EMULATION PRESETS (33..52: 2 Iconic Signature Patches per Legend!) ===
        // 33. Oracle V (Prophet-5): Warm Prophet Poly Brass
        {
            PresetData p;
            p.name = "Oracle Poly Brass"; p.category = "Oracle V";
            p.description = "Classic 5-voice analog poly brass with creamy SSM/Curtis filter sweep and vintage drift.";
            p.params = getClassicInitParams(Model_OracleV);
            list.push_back(p);
        }
        // 34. Oracle V: Poly-Mod Sync Lead
        {
            PresetData p;
            p.name = "Oracle Sync Lead"; p.category = "Oracle V";
            p.description = "Expressive hard-sync analog lead with warm 24dB resonance and tape delay.";
            p.params = getClassicInitParams(Model_OracleV);
            p.params["poly_mode"] = 1.0f; p.params["glide_time"] = 0.08f;
            p.params["osca_warp_mode"] = 1.0f; p.params["osca_warp_amt"] = 0.42f;
            p.params["flt_cutoff"] = 2200.0f; p.params["flt_res"] = 0.32f;
            p.params["fx_delay_on"] = 1.0f; p.params["fx_delay_mix"] = 0.24f;
            list.push_back(p);
        }
        // 35. Helios 8 (Jupiter-8): Neon 8-Voice Strings
        {
            PresetData p;
            p.name = "Helios 8 Neon Strings"; p.category = "Helios 8";
            p.description = "Lush 8-voice Japanese dual-VCO stereo poly strings with airy chorus and hall.";
            p.params = getClassicInitParams(Model_Helios8);
            list.push_back(p);
        }
        // 36. Helios 8: Cross-Mod Synthwave Stab
        {
            PresetData p;
            p.name = "Helios Cross-Mod Stab"; p.category = "Helios 8";
            p.description = "Punchy Japanese cross-mod poly synth stab with snappy envelope and wide stereo image.";
            p.params = getClassicInitParams(Model_Helios8);
            p.params["osca_warp_mode"] = 5.0f; p.params["osca_warp_amt"] = 0.22f;
            p.params["env1_attack"] = 0.004f; p.params["env1_decay"] = 0.45f; p.params["env1_sustain"] = 0.25f;
            p.params["flt_cutoff"] = 1200.0f; p.params["mod1_amt"] = 0.58f;
            list.push_back(p);
        }
        // 37. Solstice 80 (CS-80): Blade Horizon Brass
        {
            PresetData p;
            p.name = "Solstice Blade Brass"; p.category = "Solstice 80";
            p.description = "Iconic cinematic dual-12dB filter brass swell with expressive aftertouch and giant FDN hall.";
            p.params = getClassicInitParams(Model_Solstice80);
            list.push_back(p);
        }
        // 38. Solstice 80: Celestial Ribbon Pad
        {
            PresetData p;
            p.name = "Solstice Ribbon Pad"; p.category = "Solstice 80";
            p.description = "Slow-blooming dreamy console pad with vintage drift, shimmer halo, and ribbon expression.";
            p.params = getClassicInitParams(Model_Solstice80);
            p.params["env1_attack"] = 0.85f; p.params["env1_release"] = 2.8f;
            p.params["fx_shimmer_on"] = 1.0f; p.params["fx_shimmer_mix"] = 0.32f;
            list.push_back(p);
        }
        // 39. Aurelia 106 (Juno-60 / 106): Chorus II Dream Pad
        {
            PresetData p;
            p.name = "Aurelia Chorus II Pad"; p.category = "Aurelia 106";
            p.description = "Authentic 80s DCO pulse/saw + square sub soaked in lush Roland BBD Stereo Chorus II.";
            p.params = getClassicInitParams(Model_Aurelia106);
            list.push_back(p);
        }
        // 40. Aurelia 106: Sub-Pulse Synth Bass
        {
            PresetData p;
            p.name = "Aurelia 106 Bass"; p.category = "Aurelia 106";
            p.description = "Tight phase-locked DCO + square sub bass with warm 24dB VCF pluck and subtle Chorus I.";
            p.params = getClassicInitParams(Model_Aurelia106);
            p.params["poly_mode"] = 1.0f; p.params["osca_oct"] = -1.0f;
            p.params["env1_attack"] = 0.003f; p.params["env1_decay"] = 0.35f; p.params["env1_sustain"] = 0.45f;
            p.params["flt_cutoff"] = 480.0f; p.params["mod1_amt"] = 0.56f;
            p.params["fx_chorus_mix"] = 0.24f; p.params["fx_reverb_on"] = 0.0f;
            list.push_back(p);
        }
        // 41. Titan Xa (OB-Xa): Jump Stadium Brass
        {
            PresetData p;
            p.name = "Titan Stadium Brass"; p.category = "Titan Xa";
            p.description = "Massive 1984 wide-pan Oberheim 12dB SEM poly brass with huge alternating stereo spread.";
            p.params = getClassicInitParams(Model_TitanXa);
            list.push_back(p);
        }
        // 42. Titan Xa: Wide Curtis Pad
        {
            PresetData p;
            p.name = "Titan Wide Curtis Pad"; p.category = "Titan Xa";
            p.description = "Lush 24dB Curtis analog pad fanned wide across the stereo field with slow filter swell.";
            p.params = getClassicInitParams(Model_TitanXa);
            p.params["flt_mode"] = 1.0f; p.params["flt_cutoff"] = 980.0f;
            p.params["env1_attack"] = 0.55f; p.params["env1_release"] = 1.9f;
            p.params["fx_reverb_size"] = 0.86f; p.params["fx_reverb_mix"] = 0.36f;
            list.push_back(p);
        }
        // 43. Monolith D (Minimoog Model D): 3-Osc Fat Sub Bass
        {
            PresetData p;
            p.name = "Monolith 3-Osc Bass"; p.category = "Monolith D";
            p.description = "Legendary 3-oscillator 24dB Moog ladder mono bass with fat bass-compensated emphasis.";
            p.params = getClassicInitParams(Model_MonolithD);
            list.push_back(p);
        }
        // 44. Monolith D: Singing Glide Lead
        {
            PresetData p;
            p.name = "Monolith Glide Lead"; p.category = "Monolith D";
            p.description = "Classic soaring 3-oscillator ladder mono lead with silky portamento and warm overload.";
            p.params = getClassicInitParams(Model_MonolithD);
            p.params["osca_oct"] = 0.0f; p.params["oscb_oct"] = 0.0f; p.params["sub_oct"] = -1.0f;
            p.params["glide_time"] = 0.18f; p.params["flt_cutoff"] = 1950.0f; p.params["flt_res"] = 0.34f;
            p.params["fx_delay_on"] = 1.0f; p.params["fx_delay_mix"] = 0.22f;
            p.params["fx_reverb_on"] = 1.0f; p.params["fx_reverb_mix"] = 0.24f;
            list.push_back(p);
        }
        // 45. Patchwerk 2600 (ARP 2600): Semi-Modular Electro Bass
        {
            PresetData p;
            p.name = "Patchwerk Electro Bass"; p.category = "Patchwerk 2600";
            p.description = "Punchy semi-modular 3-VCO studio console bass with ring-mod grit and spring ambience.";
            p.params = getClassicInitParams(Model_Patchwerk2600);
            list.push_back(p);
        }
        // 46. Patchwerk 2600: Sci-Fi Ring Lead
        {
            PresetData p;
            p.name = "Patchwerk Ring Lead"; p.category = "Patchwerk 2600";
            p.description = "Expressive patched Cross-FM ring-mod lead with sample-and-hold sparkle and spring hall.";
            p.params = getClassicInitParams(Model_Patchwerk2600);
            p.params["osca_warp_mode"] = 5.0f; p.params["osca_warp_amt"] = 0.38f;
            p.params["flt_cutoff"] = 2400.0f; p.params["flt_res"] = 0.44f;
            list.push_back(p);
        }
        // 47. Viper 20 (Korg MS-20): Dual-Peak Screamer
        {
            PresetData p;
            p.name = "Viper Dual-Peak Bass"; p.category = "Viper 20";
            p.description = "Raw Korg-35 dual resonant HPF + LPF bass with sub-boosting highpass peak and gritty drive.";
            p.params = getClassicInitParams(Model_Viper20);
            list.push_back(p);
        }
        // 48. Viper 20: Industrial Acid Lead
        {
            PresetData p;
            p.name = "Viper Industrial Lead"; p.category = "Viper 20";
            p.description = "Aggressive screaming semi-modular mono lead with dual filter peaks and cabinet overdrive.";
            p.params = getClassicInitParams(Model_Viper20);
            p.params["osca_oct"] = 0.0f; p.params["flt_cutoff"] = 1650.0f; p.params["flt_res"] = 0.66f;
            p.params["fx_delay_on"] = 1.0f; p.params["fx_delay_mix"] = 0.22f;
            list.push_back(p);
        }
        // 49. Acidline 303 (Roland TB-303): Classic Squelch 303
        {
            PresetData p;
            p.name = "Acidline 303 Squelch"; p.category = "Acidline 303";
            p.description = "Iconic silver-box sawtooth acid bassline with resonant diode-ladder bite and slide.";
            p.params = getClassicInitParams(Model_Acidline303);
            list.push_back(p);
        }
        // 50. Acidline 303: Phuture Hollow Square
        {
            PresetData p;
            p.name = "Acidline Hollow Square"; p.category = "Acidline 303";
            p.description = "Deep hypnotic square-wave acid line with high resonance and crisp accented decay.";
            p.params = getClassicInitParams(Model_Acidline303);
            p.params["osca_wt_pos"] = 1.0f; p.params["flt_cutoff"] = 310.0f; p.params["flt_res"] = 0.74f;
            list.push_back(p);
        }
        // 51. Pulse 101 (Roland SH-101): Sub-Divider Mono Bass
        {
            PresetData p;
            p.name = "Pulse 101 Sub Bass"; p.category = "Pulse 101";
            p.description = "Ultra-tight phase-locked mono bass with Roland square sub-divider and liquid 24dB sweep.";
            p.params = getClassicInitParams(Model_Pulse101);
            list.push_back(p);
        }
        // 52. Pulse 101: Rave Electro Lead
        {
            PresetData p;
            p.name = "Pulse 101 Rave Lead"; p.category = "Pulse 101";
            p.description = "Snappy classic electro/rave mono lead with PWM pulse bite, sub weight, and stereo delay.";
            p.params = getClassicInitParams(Model_Pulse101);
            p.params["osca_oct"] = 0.0f; p.params["flt_cutoff"] = 1850.0f; p.params["flt_res"] = 0.42f;
            p.params["fx_delay_on"] = 1.0f; p.params["fx_delay_mix"] = 0.24f;
            list.push_back(p);
        }
        // 53. Model V (CHIMERA): Angelic Ethereal Choir
        {
            PresetData p;
            p.name = "Model V Angelic Choir"; p.category = "Model V";
            p.description = "CHIMERA physical airway female vocal choir floating in Juno chorus, FDN Hall, and Signalsmith shimmer.";
            p.macroNames = { "VOWEL X", "VOWEL Y", "BREATH", "SHIMMER" };
            p.params = getClassicInitParams(Model_ModelV);
            list.push_back(p);
        }
        // 54. Model V (CHIMERA): Turkish / English Lyric Singer
        {
            PresetData p;
            p.name = "Model V Lyric Singer"; p.category = "Model V";
            p.description = "CHIMERA physical singing voice — type Turkish or English lyrics and play melodies on the keyboard!";
            p.macroNames = { "RING", "TENSION", "BREATH", "HALL" };
            p.params = getClassicInitParams(Model_ModelV);
            p.params["osca_wt"] = 1.0f; // Sing (Lyrics) mode!
            p.params["oscb_wt"] = 0.0f; // Warm Male tenor voice
            p.params["oscb_detune"] = 0.65f; // Singer's formant ring
            p.params["fx_reverb_mix"] = 0.28f;
            p.params["fx_shimmer_on"] = 0.0f;
            list.push_back(p);
        }
        // 55. Model V (CHIMERA): Ethereal Songbird Forest
        {
            PresetData p;
            p.name = "Model V Songbird"; p.category = "Model V";
            p.description = "CHIMERA physical syrinx songbird vocalizer with ping-pong delay and spacious hall.";
            p.macroNames = { "PITCH", "BREATH", "ECHO", "HALL" };
            p.params = getClassicInitParams(Model_ModelV);
            p.params["osca_wt"] = 4.0f; // Creatures mode (default 0 = Songbird)!
            p.params["fx_delay_on"] = 1.0f; p.params["fx_delay_mix"] = 0.28f;
            p.params["fx_reverb_mix"] = 0.36f;
            list.push_back(p);
        }

        // === NOMAD II (ARP Odyssey Mk3) SIGNATURE PRESETS (56..59) ===
        // 56. Nomad II: Duophonic Hard-Sync Screamer
        {
            PresetData p;
            p.name = "Nomad II Sync Screamer"; p.category = "Nomad II";
            p.description = "Iconic 70s ARP Odyssey Mk3 duophonic hard-sync lead tearing through the 4075 24dB filter.";
            p.macroNames = { "SYNC", "CUTOFF", "RES", "HALL" };
            p.params = getClassicInitParams(Model_NomadII);
            p.params["osca_warp_mode"] = 1.0f; p.params["osca_warp_amt"] = 0.62f;
            p.params["flt_cutoff"] = 2400.0f; p.params["flt_res"] = 0.34f;
            p.params["mod1_src"] = 2.0f; p.params["mod1_dst"] = 11.0f; p.params["mod1_amt"] = 0.48f;
            p.params["fx_delay_on"] = 1.0f; p.params["fx_delay_mix"] = 0.22f;
            list.push_back(p);
        }
        // 57. Nomad II: Funky Odyssey Bass
        {
            PresetData p;
            p.name = "Nomad II Funk Bass"; p.category = "Nomad II";
            p.description = "Snappy Herbie-Hancock-inspired ARP Odyssey Mk3 mono funk bass with tight 4075 punch.";
            p.macroNames = { "BITE", "ENV", "HPF", "DRIVE" };
            p.params = getClassicInitParams(Model_NomadII);
            p.params["poly_mode"] = 1.0f; p.params["osca_oct"] = -1.0f; p.params["oscb_semi"] = 0.0f;
            p.params["oscb_fine"] = 9.0f; p.params["osca_warp_mode"] = 0.0f; p.params["osca_warp_amt"] = 0.0f;
            p.params["flt_cutoff"] = 420.0f; p.params["flt_res"] = 0.38f; p.params["flt_drive"] = 0.24f;
            p.params["flt2_cutoff"] = 35.0f;
            p.params["env1_decay"] = 0.42f; p.params["env1_sustain"] = 0.65f;
            p.params["env2_decay"] = 0.22f; p.params["env2_sustain"] = 0.08f;
            p.params["mod1_src"] = 2.0f; p.params["mod1_dst"] = 11.0f; p.params["mod1_amt"] = 0.66f;
            p.params["fx_reverb_on"] = 0.0f;
            list.push_back(p);
        }
        // 58. Nomad II: Sample & Hold Sci-Fi Bubbler
        {
            PresetData p;
            p.name = "Nomad II S&H Sci-Fi"; p.category = "Nomad II";
            p.description = "Classic Odyssey Sample & Hold stepped-random VCF modulation with 4023 12dB resonance.";
            p.macroNames = { "S&H RATE", "S&H DEPTH", "CUTOFF", "ECHO" };
            p.params = getClassicInitParams(Model_NomadII);
            p.params["flt_mode"] = 0.0f; p.params["flt_cutoff"] = 1100.0f; p.params["flt_res"] = 0.56f;
            p.params["lfo1_shape"] = 5.0f; p.params["lfo1_rate"] = 7.5f;
            p.params["mod2_src"] = 4.0f; p.params["mod2_dst"] = 11.0f; p.params["mod2_amt"] = 0.55f;
            p.params["fx_delay_on"] = 1.0f; p.params["fx_delay_mix"] = 0.32f;
            p.params["fx_reverb_on"] = 1.0f; p.params["fx_reverb_mix"] = 0.26f;
            list.push_back(p);
        }
        // 59. Nomad II: Ring Mod Space Lead
        {
            PresetData p;
            p.name = "Nomad II Ring Lead"; p.category = "Nomad II";
            p.description = "Metallic ARP Odyssey Ring-Modulator duophonic lead with stereo echo & lush hall.";
            p.macroNames = { "RING", "DETUNE", "CUTOFF", "HALL" };
            p.params = getClassicInitParams(Model_NomadII);
            p.params["osca_warp_mode"] = 5.0f; p.params["osca_warp_amt"] = 0.45f;
            p.params["oscb_semi"] = 7.0f; p.params["flt_cutoff"] = 3200.0f; p.params["flt_res"] = 0.28f;
            p.params["fx_reverb_on"] = 1.0f; p.params["fx_reverb_mix"] = 0.28f;
            list.push_back(p);
        }

        // === VEKTOR 7 (Yamaha DX7 6-Op FM) SIGNATURE PRESETS (60..63) ===
        // 60. Vektor 7: Classic 1983 E.Piano 1
        {
            PresetData p;
            p.name = "Vektor 7 E.Piano 1"; p.category = "Vektor 7";
            p.description = "Authentic 6-Operator Algorithm 5 DX7 E.Piano 1 with crystalline 14:1 tine & 80s chorus.";
            p.macroNames = { "TINE", "FM INDEX", "CHORUS", "HALL" };
            p.params = getClassicInitParams(Model_Vektor7);
            list.push_back(p);
        }
        // 61. Vektor 7: Cathedral Tubular Bells
        {
            PresetData p;
            p.name = "Vektor 7 Tubular Bells"; p.category = "Vektor 7";
            p.description = "Shimmering 6-Operator Algorithm 7 DX7 metallic tubular bells with inharmonic bell shift.";
            p.macroNames = { "INDEX", "BELL", "FDBK", "SHIMMER" };
            p.params = getClassicInitParams(Model_Vektor7);
            p.params["osca_wt"] = 3.0f;       // ALG 4 (DX7#7 Tubular Bells)
            p.params["osca_wt_pos"] = 0.62f;  // 4:1 ratio
            p.params["oscb_wt_pos"] = 0.88f;  // 7:1 shimmer
            p.params["osca_warp_amt"] = 0.72f;
            p.params["oscb_warp_amt"] = 0.58f;// Inharmonic bell shift!
            p.params["osca_blend"] = 0.72f;
            p.params["flt_drive"] = 0.24f;
            p.params["env1_decay"] = 3.2f; p.params["env1_sustain"] = 0.10f; p.params["env1_release"] = 2.6f;
            p.params["env2_decay"] = 1.4f; p.params["env2_sustain"] = 0.14f;
            p.params["fx_reverb_on"] = 1.0f; p.params["fx_reverb_size"] = 0.86f; p.params["fx_reverb_mix"] = 0.36f;
            p.params["fx_shimmer_on"] = 1.0f; p.params["fx_shimmer_mix"] = 0.24f;
            list.push_back(p);
        }
        // 62. Vektor 7: Solid Slap FM Bass
        {
            PresetData p;
            p.name = "Vektor 7 Solid Slap Bass"; p.category = "Vektor 7";
            p.description = "Punchy 1980s/90s DX7 Algorithm 16 Solid/Lately FM bass with snappy slap transient.";
            p.macroNames = { "SLAP", "FDBK", "DECAY", "TONE" };
            p.params = getClassicInitParams(Model_Vektor7);
            p.params["poly_mode"] = 1.0f;
            p.params["osca_oct"] = -1.0f;
            p.params["osca_wt"] = 2.0f;       // ALG 3 (DX7#16 Y-Bass)
            p.params["osca_wt_pos"] = 0.32f;  // 2:1 bass ratio
            p.params["oscb_wt_pos"] = 0.18f;  // 1:1 woody punch
            p.params["osca_warp_amt"] = 0.78f;
            p.params["oscb_warp_amt"] = 0.0f;
            p.params["osca_blend"] = 0.55f;
            p.params["flt_drive"] = 0.44f;    // Op6 feedback slap bite!
            p.params["flt_cutoff"] = 8500.0f;
            p.params["env1_decay"] = 0.55f; p.params["env1_sustain"] = 0.22f; p.params["env1_release"] = 0.16f;
            p.params["env2_decay"] = 0.19f; p.params["env2_sustain"] = 0.04f;
            p.params["fx_chorus_on"] = 0.0f; p.params["fx_reverb_on"] = 0.0f;
            list.push_back(p);
        }
        // 63. Vektor 7: 1984 FM Poly Brass
        {
            PresetData p;
            p.name = "Vektor 7 80s FM Brass"; p.category = "Vektor 7";
            p.description = "Bright 6-Operator Algorithm 19 DX7 pop brass swell with YM21280 Op6 feedback bloom.";
            p.macroNames = { "BRASS", "FDBK", "CHORUS", "HALL" };
            p.params = getClassicInitParams(Model_Vektor7);
            p.params["osca_wt"] = 4.0f;       // ALG 5 (DX7#19 FM Brass)
            p.params["osca_wt_pos"] = 0.18f;  // 1:1 warm brass
            p.params["oscb_wt_pos"] = 0.32f;  // 2:1 harmonic sheen
            p.params["osca_warp_amt"] = 0.66f;
            p.params["oscb_warp_amt"] = 0.0f;
            p.params["osca_blend"] = 0.64f;
            p.params["osca_detune"] = 0.36f;
            p.params["flt_drive"] = 0.54f;    // Iconic DX7 saw-brass Op6 feedback!
            p.params["env1_attack"] = 0.04f; p.params["env1_decay"] = 0.80f; p.params["env1_sustain"] = 0.76f; p.params["env1_release"] = 0.55f;
            p.params["env2_attack"] = 0.09f; p.params["env2_decay"] = 0.65f; p.params["env2_sustain"] = 0.45f;
            p.params["fx_chorus_on"] = 1.0f; p.params["fx_chorus_mix"] = 0.36f;
            p.params["fx_reverb_on"] = 1.0f; p.params["fx_reverb_mix"] = 0.28f;
            list.push_back(p);
        }

        // === CLAVIER II (Synclavier II 24-Harmonic Additive + FM) SIGNATURE PRESETS (64..67) ===
        // 64. Clavier II: Beat It Metallic Gong
        {
            PresetData p;
            p.name = "Clavier II Beat It Gong"; p.category = "Clavier II";
            p.description = "Clean, dramatic 1982 Synclavier II metallic 24-harmonic + 1.414 FM gong hit.";
            p.macroNames = { "FM INDEX", "24H MORPH", "AIR", "HALL" };
            p.params = getClassicInitParams(Model_ClavierII);
            p.params["osca_wt"] = 0.0f;       // Bank 0: Beat It Gong!
            p.params["osca_wt_pos"] = 0.80f;
            p.params["osca_warp_amt"] = 0.68f;
            p.params["oscb_wt_pos"] = 0.30f;  // 1.414 irrational FM ratio
            p.params["oscb_warp_amt"] = 0.08f;
            p.params["osca_blend"] = 0.64f;
            p.params["oscb_semi"] = 7.0f;
            p.params["flt_cutoff"] = 9200.0f;
            p.params["flt_drive"] = 0.25f;
            p.params["env1_attack"] = 0.004f; p.params["env1_decay"] = 3.60f; p.params["env1_sustain"] = 0.06f; p.params["env1_release"] = 2.40f;
            p.params["env2_attack"] = 0.002f; p.params["env2_decay"] = 1.15f; p.params["env2_sustain"] = 0.10f;
            p.params["fx_reverb_on"] = 1.0f; p.params["fx_reverb_size"] = 0.88f; p.params["fx_reverb_mix"] = 0.36f;
            p.params["fx_shimmer_on"] = 0.0f;
            list.push_back(p);
        }
        // 65. Clavier II: Crystalline Glass Harp
        {
            PresetData p;
            p.name = "Clavier II Glass Harp"; p.category = "Clavier II";
            p.description = "Silky, crystal-clear 4-partial 24-harmonic additive glass harp with 2.756 FM sparkle.";
            p.macroNames = { "SPARKLE", "24H MORPH", "PARTIALS", "HALL" };
            p.params = getClassicInitParams(Model_ClavierII);
            list.push_back(p);
        }
        // 66. Clavier II: 80s Hollywood Poly Brass
        {
            PresetData p;
            p.name = "Clavier II Hollywood Brass"; p.category = "Clavier II";
            p.description = "Warm, expensive 1980s film-score 24-harmonic additive + 1:1 FM brass with Harmonic Envelope.";
            p.macroNames = { "BRASS", "HE BLOOM", "STEREO", "HALL" };
            p.params = getClassicInitParams(Model_ClavierII);
            p.params["osca_wt"] = 2.0f;       // Bank 2: Synclavier Brass
            p.params["osca_wt_pos"] = 0.78f;
            p.params["osca_warp_amt"] = 0.44f;
            p.params["oscb_wt_pos"] = 0.15f;  // 1.00 harmonic ratio
            p.params["oscb_warp_amt"] = 0.01f;
            p.params["osca_blend"] = 0.58f;
            p.params["oscb_semi"] = 0.0f;
            p.params["flt_cutoff"] = 7200.0f;
            p.params["flt_drive"] = 0.24f;
            p.params["env1_attack"] = 0.045f; p.params["env1_decay"] = 0.85f; p.params["env1_sustain"] = 0.82f; p.params["env1_release"] = 0.52f;
            p.params["env2_attack"] = 0.080f; p.params["env2_decay"] = 0.65f; p.params["env2_sustain"] = 0.45f;
            p.params["fx_shimmer_on"] = 0.0f;
            list.push_back(p);
        }
        // 67. Clavier II: Cathedral Digital Choir
        {
            PresetData p;
            p.name = "Clavier II Cathedral Choir"; p.category = "Clavier II";
            p.description = "Velvety 4-partial formant-weighted 24-harmonic digital choir soaring into celestial shimmer.";
            p.macroNames = { "AIR", "FORMANT", "CHORUS", "SHIMMER" };
            p.params = getClassicInitParams(Model_ClavierII);
            p.params["osca_wt"] = 5.0f;       // Bank 5: Digital Vocal Choir
            p.params["osca_wt_pos"] = 0.68f;
            p.params["osca_warp_amt"] = 0.20f;
            p.params["oscb_wt_pos"] = 0.43f;  // 2.00 harmonic sheen
            p.params["oscb_warp_amt"] = 0.02f;
            p.params["osca_detune"] = 0.40f;
            p.params["osca_blend"] = 0.62f;
            p.params["oscb_semi"] = 12.0f;
            p.params["flt_cutoff"] = 6800.0f;
            p.params["flt_drive"] = 0.16f;
            p.params["env1_attack"] = 0.35f; p.params["env1_decay"] = 1.40f; p.params["env1_sustain"] = 0.86f; p.params["env1_release"] = 1.65f;
            p.params["env2_attack"] = 0.45f; p.params["env2_decay"] = 1.20f; p.params["env2_sustain"] = 0.55f;
            p.params["fx_reverb_size"] = 0.90f; p.params["fx_reverb_mix"] = 0.40f;
            p.params["fx_shimmer_on"] = 1.0f; p.params["fx_shimmer_mix"] = 0.24f;
            list.push_back(p);
        }

        // === HEXA 6 (Korg Polysix 1981 SSM2044 + MN3004 BBD Ensemble) SIGNATURE PRESETS (68..71) ===
        // 68. Hexa 6: 1981 BBD Ensemble Strings
        {
            PresetData p;
            p.name = "Hexa 6 Ensemble Strings"; p.category = "Hexa 6";
            p.description = "Iconic 1981 Korg Polysix SSM2044 strings swirling through the 3-phase MN3004 BBD Ensemble.";
            p.macroNames = { "CUTOFF", "ENSEMBLE", "PWM", "HALL" };
            p.params = getClassicInitParams(Model_Hexa6);
            list.push_back(p);
        }
        // 69. Hexa 6: Fat Unison Sub Bass
        {
            PresetData p;
            p.name = "Hexa 6 Unison Fat Bass"; p.category = "Hexa 6";
            p.description = "Thick Polysix Unison mono bass with -1 oct square sub & creamy +/-5V SSM2044 resonance.";
            p.macroNames = { "CUTOFF", "RESON", "SUB", "OTA DRV" };
            p.params = getClassicInitParams(Model_Hexa6);
            p.params["poly_mode"] = 1.0f;     // Unison Fat Mono!
            p.params["osca_oct"] = -1.0f;
            p.params["osca_wt_pos"] = 0.18f;  // Rich Sawtooth
            p.params["sub_on"] = 1.0f; p.params["sub_oct"] = -1.0f; p.params["sub_level"] = 0.48f;
            p.params["oscb_wt"] = 0.0f;       // Clean mono bass (BBD FX Off!)
            p.params["flt_cutoff"] = 360.0f; p.params["flt_res"] = 0.44f; p.params["flt_drive"] = 0.36f;
            p.params["mod1_amt"] = 0.64f;
            p.params["env1_attack"] = 0.004f; p.params["env1_decay"] = 0.45f; p.params["env1_sustain"] = 0.72f; p.params["env1_release"] = 0.18f;
            p.params["env2_attack"] = 0.003f; p.params["env2_decay"] = 0.28f; p.params["env2_sustain"] = 0.12f;
            p.params["fx_reverb_on"] = 0.0f;
            list.push_back(p);
        }
        // 70. Hexa 6: Liquid BBD Phaser Keys
        {
            PresetData p;
            p.name = "Hexa 6 Liquid Phaser Pad"; p.category = "Hexa 6";
            p.description = "Creamy PWM poly pad drenched in the Polysix 6-stage liquid analog phaser & hall.";
            p.macroNames = { "CUTOFF", "PHASER", "PWM", "HALL" };
            p.params = getClassicInitParams(Model_Hexa6);
            p.params["osca_wt_pos"] = 0.72f;  // Variable Pulse + PWM!
            p.params["osca_warp_amt"] = 0.62f;
            p.params["lfo2_rate"] = 0.62f;
            p.params["oscb_wt"] = 2.0f;       // Liquid 6-Stage Analog Phaser!
            p.params["oscb_wt_pos"] = 0.38f;
            p.params["oscb_blend"] = 0.78f;
            p.params["flt_cutoff"] = 1950.0f; p.params["flt_res"] = 0.36f;
            p.params["env1_attack"] = 0.06f; p.params["env1_decay"] = 1.40f; p.params["env1_sustain"] = 0.76f; p.params["env1_release"] = 1.10f;
            list.push_back(p);
        }
        // 71. Hexa 6: Midnight Synthwave Brass
        {
            PresetData p;
            p.name = "Hexa 6 Synthwave Brass"; p.category = "Hexa 6";
            p.description = "Warm 1981 Polysix brass stabs with SSM2044 liquid swell, MN3004 BBD Chorus & space.";
            p.macroNames = { "BLOOM", "CHORUS", "DRIVE", "HALL" };
            p.params = getClassicInitParams(Model_Hexa6);
            p.params["osca_wt_pos"] = 0.22f;
            p.params["sub_level"] = 0.26f;
            p.params["oscb_wt"] = 1.0f;       // MN3004 Stereo BBD Chorus!
            p.params["oscb_wt_pos"] = 0.48f;
            p.params["oscb_blend"] = 0.68f;
            p.params["flt_cutoff"] = 880.0f; p.params["flt_res"] = 0.32f; p.params["flt_drive"] = 0.28f;
            p.params["mod1_amt"] = 0.56f;
            p.params["env1_attack"] = 0.032f; p.params["env1_decay"] = 0.78f; p.params["env1_sustain"] = 0.80f; p.params["env1_release"] = 0.58f;
            p.params["env2_attack"] = 0.065f; p.params["env2_decay"] = 0.58f; p.params["env2_sustain"] = 0.35f;
            list.push_back(p);
        }

        // === PAGE IIx (Fairlight CMI Series IIx 1983 3D Green-CRT Workstation) SIGNATURE PRESETS (72..75) ===
        // 72. Page IIx: ARR1 Iconic Breath Choir ("Aah")
        {
            PresetData p;
            p.name = "Page IIx ARR1 Choir"; p.category = "Page IIx";
            p.description = "Legendary 1983 Fairlight CMI ARR1 breathy vocal choir smoothed by the analog SSM2045 filter.";
            p.macroNames = { "SSM CUT", "CLK kHz", "8-BIT", "HALL" };
            p.params = getClassicInitParams(Model_PageIIx);
            list.push_back(p);
        }
        // 73. Page IIx: ORCH5 Orchestra Hit Stab
        {
            PresetData p;
            p.name = "Page IIx ORCH5 Hit"; p.category = "Page IIx";
            p.description = "Iconic 8-bit Fairlight CMI ORCH5 orchestral chord stab with punchy vintage 16 kHz crunch.";
            p.macroNames = { "SSM CUT", "CLK kHz", "8-BIT", "HALL" };
            p.params = getClassicInitParams(Model_PageIIx);
            p.params["osca_wt"] = 1.0f;       // ORCH5.VC!
            p.params["osca_wt_pos"] = 0.20f;
            p.params["osca_warp_amt"] = 0.52f;// ~16.6 kHz classic crunchy ORCH5 sample clock!
            p.params["flt_drive"] = 0.48f;    // Iconic 8-bit punch!
            p.params["flt_cutoff"] = 7800.0f;
            p.params["env1_attack"] = 0.003f; p.params["env1_decay"] = 0.72f; p.params["env1_sustain"] = 0.08f; p.params["env1_release"] = 0.38f;
            p.params["env2_attack"] = 0.002f; p.params["env2_decay"] = 0.45f; p.params["env2_sustain"] = 0.05f;
            p.params["fx_reverb_size"] = 0.78f; p.params["fx_reverb_mix"] = 0.32f;
            list.push_back(p);
        }
        // 74. Page IIx: SARARR Haunting Loop Strings
        {
            PresetData p;
            p.name = "Page IIx SARARR Strings"; p.category = "Page IIx";
            p.description = "Eerie, glassy 1983 Fairlight CMI SARARR string ensemble with lush 3D CRT spectral drift.";
            p.macroNames = { "SSM CUT", "LOOP", "AIR", "HALL" };
            p.params = getClassicInitParams(Model_PageIIx);
            p.params["osca_wt"] = 2.0f;       // SARARR.VC!
            p.params["osca_wt_pos"] = 0.55f;
            p.params["osca_warp_amt"] = 0.70f;
            p.params["oscb_wt_pos"] = 0.35f;
            p.params["flt_drive"] = 0.28f;
            p.params["flt_cutoff"] = 5800.0f;
            p.params["env1_attack"] = 0.24f; p.params["env1_decay"] = 1.60f; p.params["env1_sustain"] = 0.86f; p.params["env1_release"] = 1.45f;
            p.params["fx_chorus_on"] = 1.0f; p.params["fx_chorus_mix"] = 0.32f;
            p.params["fx_reverb_size"] = 0.88f; p.params["fx_reverb_mix"] = 0.38f;
            list.push_back(p);
        }
        // 75. Page IIx: Shakuhachi Breath Flute
        {
            PresetData p;
            p.name = "Page IIx Breath Flute"; p.category = "Page IIx";
            p.description = "Expressive 80s Fairlight CMI shakuhachi breath flute with airy chiff onset & warm hall.";
            p.macroNames = { "AIR", "SSM CUT", "CLK kHz", "HALL" };
            p.params = getClassicInitParams(Model_PageIIx);
            p.params["osca_wt"] = 3.0f;       // FLUTE.VC!
            p.params["osca_wt_pos"] = 0.38f;
            p.params["osca_warp_amt"] = 0.78f;
            p.params["oscb_wt_pos"] = 0.76f;  // Expressive breathy chiff attack!
            p.params["flt_drive"] = 0.24f;
            p.params["flt_cutoff"] = 6800.0f;
            p.params["env1_attack"] = 0.028f; p.params["env1_decay"] = 1.10f; p.params["env1_sustain"] = 0.80f; p.params["env1_release"] = 0.65f;
            p.params["env2_attack"] = 0.010f; p.params["env2_decay"] = 0.28f; p.params["env2_sustain"] = 0.20f;
            p.params["fx_reverb_size"] = 0.82f; p.params["fx_reverb_mix"] = 0.34f;
            list.push_back(p);
        }

        // === LINEAR 50 (Roland D-50 1987 Linear Arithmetic Synthesizer) SIGNATURE PRESETS (76..79) ===
        // 76. Linear 50: I-11 Fantasia (Iconic Bell-Attack + Warm Pad)
        {
            PresetData p;
            p.name = "Linear 50 I-11 Fantasia"; p.category = "Linear 50";
            p.description = "Legendary 1987 Roland D-50 I-11 Fantasia: shimmering LA PCM bell transient melting into a warm stereo TVF pad.";
            p.macroNames = { "PARTIAL XY", "TVF CUT", "RING", "HALL" };
            p.params = getClassicInitParams(Model_Linear50);
            list.push_back(p);
        }
        // 77. Linear 50: I-12 Soundtrack (Fifths Breath Vox + Warm Swell Pad)
        {
            PresetData p;
            p.name = "Linear 50 I-12 Soundtrack"; p.category = "Linear 50";
            p.description = "Iconic 80s D-50 I-12 Soundtrack: airy PCM breath-vox attack layered with a majestic fifth-tuned analog TVF pad.";
            p.macroNames = { "PARTIAL XY", "TVF CUT", "DECAY", "HALL" };
            p.params = getClassicInitParams(Model_Linear50);
            p.params["osca_wt"] = 2.0f;       // Struct 3: P + S
            p.params["oscb_wt"] = 1.0f;       // PCM 2: BREATH VOX
            p.params["osca_blend"] = 0.56f;   // Rich warm synth pad balance
            p.params["osca_wt_pos"] = 0.68f;  // Sustained breath shimmer
            p.params["osca_warp_amt"] = 0.0f;
            p.params["oscb_wt_pos"] = 0.28f;  // Warm saw synth WG
            p.params["oscb_semi"] = 7.0f;     // Classic Soundtrack fifth harmonic!
            p.params["osca_detune"] = 0.44f;
            p.params["flt_cutoff"] = 2600.0f;
            p.params["flt_res"] = 0.24f;
            p.params["env1_attack"] = 0.34f; p.params["env1_decay"] = 1.80f; p.params["env1_sustain"] = 0.88f; p.params["env1_release"] = 1.75f;
            p.params["env2_attack"] = 0.30f; p.params["env2_decay"] = 1.40f; p.params["env2_sustain"] = 0.55f;
            p.params["fx_chorus_on"] = 1.0f; p.params["fx_chorus_mix"] = 0.38f;
            p.params["fx_reverb_size"] = 0.90f; p.params["fx_reverb_mix"] = 0.44f;
            list.push_back(p);
        }
        // 78. Linear 50: I-13 Staccato Heaven (Bowed Glass + Ring Mod + Shimmer)
        {
            PresetData p;
            p.name = "Linear 50 I-13 Staccato Heaven"; p.category = "Linear 50";
            p.description = "Crystalline 1987 D-50 Staccato Heaven: bowed glass PCM, ring-modulated sparkle & ethereal octave synth shimmer.";
            p.macroNames = { "PARTIAL XY", "RING MOD", "TVF CUT", "CHASE" };
            p.params = getClassicInitParams(Model_Linear50);
            p.params["osca_wt"] = 3.0f;       // Struct 4: P + S + Ring!
            p.params["oscb_wt"] = 3.0f;       // PCM 4: BOWED GLASS
            p.params["osca_blend"] = 0.42f;
            p.params["osca_wt_pos"] = 0.52f;
            p.params["osca_warp_amt"] = 0.34f;// Crystalline ring mod sparkle
            p.params["oscb_wt_pos"] = 0.48f;
            p.params["oscb_semi"] = 12.0f;    // Octave sparkle
            p.params["osca_detune"] = 0.38f;
            p.params["flt_cutoff"] = 4800.0f;
            p.params["flt_res"] = 0.26f;
            p.params["env1_attack"] = 0.004f; p.params["env1_decay"] = 0.95f; p.params["env1_sustain"] = 0.48f; p.params["env1_release"] = 1.35f;
            p.params["env2_attack"] = 0.004f; p.params["env2_decay"] = 0.65f; p.params["env2_sustain"] = 0.28f;
            p.params["fx_chorus_on"] = 1.0f; p.params["fx_chorus_mix"] = 0.36f;
            p.params["fx_reverb_size"] = 0.88f; p.params["fx_reverb_mix"] = 0.42f;
            list.push_back(p);
        }
        // 79. Linear 50: I-14 Pizzagogo (Dual PCM Woody Pluck)
        {
            PresetData p;
            p.name = "Linear 50 I-14 Pizzagogo"; p.category = "Linear 50";
            p.description = "Famous 1987 D-50 I-14 Pizzagogo: snappy dual-PCM pizzicato mallet pluck with tight stereo chorus and studio hall.";
            p.macroNames = { "PCM BAL", "ATK DECAY", "DAC WARM", "HALL" };
            p.params = getClassicInitParams(Model_Linear50);
            p.params["osca_wt"] = 5.0f;       // Struct 6: P + P (Dual PCM!)
            p.params["oscb_wt"] = 2.0f;       // PCM 3: PIZZAGOGO
            p.params["osca_blend"] = 0.48f;
            p.params["osca_wt_pos"] = 0.28f;  // Tight snappy pluck transient
            p.params["osca_warp_amt"] = 0.0f;
            p.params["oscb_semi"] = 0.0f;
            p.params["osca_detune"] = 0.26f;
            p.params["flt_cutoff"] = 9200.0f;
            p.params["flt_res"] = 0.14f;
            p.params["flt_drive"] = 0.26f;
            p.params["env1_attack"] = 0.002f; p.params["env1_decay"] = 0.42f; p.params["env1_sustain"] = 0.14f; p.params["env1_release"] = 0.48f;
            p.params["env2_attack"] = 0.002f; p.params["env2_decay"] = 0.30f; p.params["env2_sustain"] = 0.10f;
            p.params["fx_chorus_on"] = 1.0f; p.params["fx_chorus_mix"] = 0.32f;
            p.params["fx_reverb_size"] = 0.74f; p.params["fx_reverb_mix"] = 0.30f;
            list.push_back(p);
        }

        // === MERIDIAN M1 (Korg M1 1988 AI Synthesis Music Workstation) SIGNATURE PRESETS (80..83) ===
        // 80. Meridian M1: I00 Universe (Iconic Double-Mode Choir + Lore Shimmer Pad)
        {
            PresetData p;
            p.name = "Meridian M1 00 Universe"; p.category = "Meridian M1";
            p.description = "Legendary 1988 Korg M1 Program I00 Universe: ethereal AI Synthesis choir layered with delayed octave Lore shimmer, silky 12dB VDF & cavernous Hall.";
            p.macroNames = { "OSC MIX", "VDF CUT", "DAC P54", "HALL" };
            p.params = getClassicInitParams(Model_MeridianM1);
            list.push_back(p);
        }
        // 81. Meridian M1: I01 Piano 16' (Iconic 90s House Acoustic Piano!)
        {
            PresetData p;
            p.name = "Meridian M1 Piano 16'"; p.category = "Meridian M1";
            p.description = "World-famous 90s House Korg M1 Piano 16': bright, punchy compressed PCM hammer bite with Burr-Brown PCM54HP midrange cut and studio hall.";
            p.macroNames = { "HAMMER", "VDF CUT", "DAC P54", "HALL" };
            p.params = getClassicInitParams(Model_MeridianM1);
            p.params["osca_wt"] = 0.0f;       // PIANO 16'
            p.params["oscb_wt"] = 0.0f;
            p.params["oscb_on"] = 1.0f;
            p.params["osca_blend"] = 0.26f;   // Subtle doubled stereo shimmer
            p.params["oscb_semi"] = 0.0f;
            p.params["oscb_warp_amt"] = 0.0f;
            p.params["osca_wt_pos"] = 0.86f;  // Bright crisp hammer strike!
            p.params["osca_warp_amt"] = 0.34f;// Snappy hammer pitch transient
            p.params["osca_detune"] = 0.16f;
            p.params["flt_cutoff"] = 9400.0f;
            p.params["flt_res"] = 0.10f;
            p.params["flt_drive"] = 0.42f;    // Signature PCM54HP mix-cutting punch!
            p.params["env1_attack"] = 0.002f; p.params["env1_decay"] = 1.35f; p.params["env1_sustain"] = 0.18f; p.params["env1_release"] = 0.42f;
            p.params["env2_attack"] = 0.002f; p.params["env2_decay"] = 0.55f; p.params["env2_sustain"] = 0.25f;
            p.params["fx_chorus_on"] = 1.0f; p.params["fx_chorus_mix"] = 0.18f;
            p.params["fx_reverb_size"] = 0.72f; p.params["fx_reverb_mix"] = 0.24f;
            list.push_back(p);
        }
        // 82. Meridian M1: I17 Organ 2 (Legendary Robin S "Show Me Love" House Organ!)
        {
            PresetData p;
            p.name = "Meridian M1 Organ 2"; p.category = "Meridian M1";
            p.description = "Iconic 90s club anthem Korg M1 Organ 2: percussive 2-2/3' drawbar key-click bass & chord stab with tight VDA punch and PCM54HP bite.";
            p.macroNames = { "CLICK", "VDF CUT", "DAC P54", "SPACE" };
            p.params = getClassicInitParams(Model_MeridianM1);
            p.params["osca_wt"] = 1.0f;       // ORGAN 2
            p.params["oscb_on"] = 0.0f;       // Punchy Single-Oscillator 16-voice clarity!
            p.params["osca_blend"] = 0.0f;
            p.params["oscb_warp_amt"] = 0.0f;
            p.params["osca_wt_pos"] = 0.92f;  // Crisp percussive 3rd-harmonic click!
            p.params["osca_warp_amt"] = 0.42f;// Tight percussive transient snap
            p.params["osca_detune"] = 0.14f;
            p.params["flt_cutoff"] = 7600.0f;
            p.params["flt_res"] = 0.14f;
            p.params["flt_drive"] = 0.48f;
            p.params["env1_attack"] = 0.002f; p.params["env1_decay"] = 0.38f; p.params["env1_sustain"] = 0.34f; p.params["env1_release"] = 0.16f;
            p.params["env2_attack"] = 0.002f; p.params["env2_decay"] = 0.24f; p.params["env2_sustain"] = 0.18f;
            p.params["fx_chorus_on"] = 1.0f; p.params["fx_chorus_mix"] = 0.22f;
            p.params["fx_reverb_size"] = 0.56f; p.params["fx_reverb_mix"] = 0.18f;
            list.push_back(p);
        }
        // 83. Meridian M1: I08 Lore (Cinematic Bamboo Bell + Pan Flute Atmospheric Hybrid!)
        {
            PresetData p;
            p.name = "Meridian M1 08 Lore"; p.category = "Meridian M1";
            p.description = "Classic 1988 Korg M1 Program I08 Lore: mysterious glassy bamboo-bell attack layered with breathy Andean Pan Flute, stereo echo & deep hall.";
            p.macroNames = { "OSC MIX", "CHIFF", "VDF CUT", "SPACE" };
            p.params = getClassicInitParams(Model_MeridianM1);
            p.params["osca_wt"] = 3.0f;       // LORE / BELL
            p.params["oscb_wt"] = 5.0f;       // PAN FLUTE
            p.params["oscb_on"] = 1.0f;
            p.params["osca_blend"] = 0.48f;
            p.params["oscb_semi"] = 0.0f;
            p.params["oscb_warp_amt"] = 0.22f;// Subtle delayed flute swell behind bell attack!
            p.params["osca_wt_pos"] = 0.78f;
            p.params["osca_warp_amt"] = 0.12f;
            p.params["osca_detune"] = 0.28f;
            p.params["flt_cutoff"] = 5200.0f;
            p.params["flt_res"] = 0.08f;
            p.params["flt_drive"] = 0.26f;
            p.params["env1_attack"] = 0.015f; p.params["env1_decay"] = 1.65f; p.params["env1_sustain"] = 0.66f; p.params["env1_release"] = 1.55f;
            p.params["env2_attack"] = 0.018f; p.params["env2_decay"] = 1.15f; p.params["env2_sustain"] = 0.40f;
            p.params["fx_chorus_on"] = 1.0f; p.params["fx_chorus_mix"] = 0.28f;
            p.params["fx_delay_on"] = 1.0f;  p.params["fx_delay_mix"] = 0.24f;
            p.params["fx_reverb_size"] = 0.88f; p.params["fx_reverb_mix"] = 0.42f;
            list.push_back(p);
        }

        // === VIRTUOSO VL1 (Yamaha VL1 1994 Virtual Acoustic Physical-Modeling Synth) SIGNATURE PRESETS (84..87) ===
        // 84. Virtuoso VL1: Breathy Tenor Sax (Conical Single-Reed Waveguide + Growl!)
        {
            PresetData p;
            p.name = "Virtuoso VL1 Breathy Sax"; p.category = "Virtuoso VL1";
            p.description = "Iconic 1994 Yamaha VL1 Virtual Acoustic Breathy Tenor Saxophone: conical single-reed waveguide, throat formant, jazz growl & studio hall.";
            p.macroNames = { "BREATH", "EMBOUCH", "GROWL", "HALL" };
            p.params = getClassicInitParams(Model_VirtuosoVL1);
            list.push_back(p);
        }
        // 85. Virtuoso VL1: Solo Jazz Trumpet (Brass Lip-Reed Waveguide + Overblow Flare!)
        {
            PresetData p;
            p.name = "Virtuoso VL1 Jazz Trumpet"; p.category = "Virtuoso VL1";
            p.description = "Expressive VL1 Solo Jazz Trumpet: dynamic brass lip-reed waveguide with bright bell radiation, lip tension flare & expressive solo legato.";
            p.macroNames = { "BREATH", "LIP TENS", "SCREAM", "HALL" };
            p.params = getClassicInitParams(Model_VirtuosoVL1);
            p.params["osca_wt"] = 2.0f;       // SOLO JAZZ TRUMPET
            p.params["osca_wt_pos"] = 0.78f;  // Strong breath pressure
            p.params["osca_warp_amt"] = 0.66f;// Tight brass lip embouchure
            p.params["oscb_wt_pos"] = 0.08f;
            p.params["oscb_warp_amt"] = 0.14f;
            p.params["osca_blend"] = 0.72f;   // Bright open brass bore
            p.params["osca_detune"] = 0.44f;
            p.params["flt_cutoff"] = 3600.0f;
            p.params["flt_res"] = 0.36f;
            p.params["flt_drive"] = 0.34f;
            p.params["env1_attack"] = 0.024f; p.params["env1_release"] = 0.20f;
            p.params["fx_reverb_size"] = 0.72f; p.params["fx_reverb_mix"] = 0.28f;
            list.push_back(p);
        }
        // 86. Virtuoso VL1: Shakuhachi Bamboo (Air-Jet Delay + Edge-Tone Chiff!)
        {
            PresetData p;
            p.name = "Virtuoso VL1 Shakuhachi"; p.category = "Virtuoso VL1";
            p.description = "Haunting VL1 Japanese Shakuhachi bamboo flute: air-jet edge-tone waveguide with rich breath chiff, throat formant & cathedral reverb.";
            p.macroNames = { "BREATH", "CHIFF", "THROAT", "HALL" };
            p.params = getClassicInitParams(Model_VirtuosoVL1);
            p.params["osca_wt"] = 4.0f;       // SHAKUHACHI
            p.params["osca_wt_pos"] = 0.72f;
            p.params["osca_warp_amt"] = 0.58f;
            p.params["oscb_wt_pos"] = 0.18f;
            p.params["oscb_warp_amt"] = 0.68f;// Lush bamboo breath chiff!
            p.params["osca_blend"] = 0.52f;
            p.params["osca_detune"] = 0.56f;
            p.params["flt_cutoff"] = 2400.0f;
            p.params["flt_res"] = 0.38f;
            p.params["flt_drive"] = 0.20f;
            p.params["env1_attack"] = 0.048f; p.params["env1_release"] = 0.45f;
            p.params["fx_reverb_size"] = 0.88f; p.params["fx_reverb_mix"] = 0.40f;
            list.push_back(p);
        }
        // 87. Virtuoso VL1: Solo Violin (Stick-Slip Bowed String + Cremona Body!)
        {
            PresetData p;
            p.name = "Virtuoso VL1 Solo Violin"; p.category = "Virtuoso VL1";
            p.description = "Expressive VL1 Stick-Slip Bowed Solo Violin: physical bow-string friction waveguide coupled with Cremona spruce wooden body formants.";
            p.macroNames = { "BOW VEL", "BOW PRS", "BODY", "HALL" };
            p.params = getClassicInitParams(Model_VirtuosoVL1);
            p.params["poly_mode"] = 0.0f;     // Polyphonic / double-stop strings!
            p.params["osca_wt"] = 5.0f;       // SOLO VIOLIN
            p.params["osca_wt_pos"] = 0.70f;
            p.params["osca_warp_amt"] = 0.56f;
            p.params["oscb_wt_pos"] = 0.0f;
            p.params["oscb_warp_amt"] = 0.24f;// Rosin bow texture
            p.params["osca_blend"] = 0.64f;
            p.params["osca_detune"] = 0.48f;
            p.params["flt_cutoff"] = 2900.0f;
            p.params["flt_res"] = 0.44f;
            p.params["flt_drive"] = 0.16f;
            p.params["env1_attack"] = 0.120f; p.params["env1_release"] = 0.48f;
            p.params["fx_reverb_size"] = 0.84f; p.params["fx_reverb_mix"] = 0.36f;
            list.push_back(p);
        }

        // === COLOSSUS 55 (1973 Moog System 55 Modular Wall) SIGNATURE PRESETS (88..91) ===
        // 88. Colossus 55: Modular Lead (Keith Emerson 3x 921B + CP3A Overdrive + 904A Ladder + 914 Brass!)
        {
            PresetData p;
            p.name = "Colossus 55 Modular Lead"; p.category = "Colossus 55";
            p.description = "Monumental 1973 Moog System 55 modular lead: triple 921B oscillators with 921A clamping bite, asymmetrical CP3A transistor saturation, 24dB 904A ladder & 914 Fixed Filter Bank.";
            p.macroNames = { "904A CUT", "CP3A DRV", "914 FFB", "HALL" };
            p.params = getClassicInitParams(Model_Colossus55);
            list.push_back(p);
        }
        // 89. Colossus 55: Berlin 960 (Tangerine Dream / Klaus Schulze 8-Stage 960 Sequential Controller Pulse!)
        {
            PresetData p;
            p.name = "Colossus 55 Berlin 960"; p.category = "Colossus 55";
            p.description = "Hypnotic 1974 Berlin-School System 55 modular sequence: live 960 Sequential Controller pitch & Row-B 904A filter CV, 914 Berlin Pulse formant bank & ping-pong tape delay.";
            p.macroNames = { "904A CUT", "904A REG", "914 TILT", "TAPE DLY" };
            p.params = getClassicInitParams(Model_Colossus55);
            p.params["poly_mode"] = 1.0f;
            p.params["osca_wt"] = 0.0f;       // Triple Saw 921B
            p.params["oscb_wt"] = 2.0f;       // 914: BERLIN PULSE
            p.params["osca_blend"] = 0.46f;
            p.params["osca_warp_amt"] = 0.28f;
            p.params["flt_cutoff"] = 920.0f;
            p.params["flt_res"] = 0.44f;
            p.params["flt_drive"] = 0.48f;
            p.params["env1_attack"] = 0.002f; p.params["env1_decay"] = 0.24f; p.params["env1_sustain"] = 0.22f; p.params["env1_release"] = 0.18f;
            p.params["env2_attack"] = 0.002f; p.params["env2_decay"] = 0.22f; p.params["env2_sustain"] = 0.14f;
            p.params["mod1_amt"] = 0.62f;
            p.params["arp_on"] = 1.0f; p.params["arp_mode"] = 5.0f; p.params["arp_rate"] = 2.0f; p.params["arp_gate"] = 0.58f;
            p.params["fx_delay_on"] = 1.0f; p.params["fx_delay_time_l"] = 0.375f; p.params["fx_delay_time_r"] = 0.25f; p.params["fx_delay_fb"] = 0.44f; p.params["fx_delay_mix"] = 0.32f;
            p.params["fx_reverb_size"] = 0.84f; p.params["fx_reverb_mix"] = 0.30f;
            list.push_back(p);
        }
        // 90. Colossus 55: Carlos Cello (Wendy Carlos Switched-On Bach 914 Fixed Filter Bank Wooden Strings!)
        {
            PresetData p;
            p.name = "Colossus 55 Carlos Cello"; p.category = "Colossus 55";
            p.description = "Iconic Wendy Carlos Switched-On Baroque modular cello/strings: polyphonic 921B Pulse+Tri sculpted through the 914 12-band Fixed Filter Bank wooden body formants.";
            p.macroNames = { "904A CUT", "914 MIX", "914 TILT", "HALL" };
            p.params = getClassicInitParams(Model_Colossus55);
            p.params["poly_mode"] = 0.0f;     // 6-Voice Polyphonic Modular!
            p.params["osca_wt"] = 2.0f;       // Pulse + Tri + Saw
            p.params["osca_wt_pos"] = 0.34f;  // Woody narrow pulse
            p.params["osca_warp_amt"] = 0.08f;
            p.params["osca_detune"] = 0.30f;
            p.params["oscb_wt"] = 1.0f;       // 914: CARLOS CELLO!
            p.params["osca_blend"] = 0.64f;
            p.params["oscb_wt_pos"] = 0.46f;
            p.params["oscb_warp_amt"] = 0.02f;
            p.params["flt_cutoff"] = 1950.0f;
            p.params["flt_res"] = 0.16f;
            p.params["flt_drive"] = 0.30f;
            p.params["env1_attack"] = 0.065f; p.params["env1_decay"] = 0.90f; p.params["env1_sustain"] = 0.86f; p.params["env1_release"] = 0.48f;
            p.params["env2_attack"] = 0.090f; p.params["env2_decay"] = 0.85f; p.params["env2_sustain"] = 0.55f;
            p.params["fx_reverb_size"] = 0.86f; p.params["fx_reverb_mix"] = 0.34f;
            list.push_back(p);
        }
        // 91. Colossus 55: 904C Sub Wall (Seismic CP3A Overdrive + 904A Ladder + 914 Deep Sub Modular Bass!)
        {
            PresetData p;
            p.name = "Colossus 55 904C Sub Wall"; p.category = "Colossus 55";
            p.description = "Earth-shaking 1973 System 55 modular bass: triple-detuned 921B oscillators slammed into the CP3A discrete transistor mixer, 904A 24dB ladder & 914 125/175/250 Hz sub wall.";
            p.macroNames = { "904A CUT", "CP3A DRV", "VCO3 FM", "914 SUB" };
            p.params = getClassicInitParams(Model_Colossus55);
            p.params["poly_mode"] = 1.0f;
            p.params["osca_oct"] = -1.0f;
            p.params["osca_wt"] = 1.0f;       // Saw + Sq + Sub
            p.params["oscb_wt"] = 7.0f;       // 914: DEEP SUB WALL!
            p.params["osca_blend"] = 0.48f;
            p.params["oscb_wt_pos"] = 0.32f;  // Warm low-band tilt
            p.params["oscb_warp_amt"] = 0.16f;// Subtle VCO3 audio-rate growl
            p.params["sub_level"] = 0.82f;
            p.params["flt_cutoff"] = 680.0f;
            p.params["flt_res"] = 0.32f;
            p.params["flt_drive"] = 0.68f;    // Heavy CP3A asymmetrical transistor warmth!
            p.params["flt_fat"] = 0.72f;
            p.params["env1_attack"] = 0.002f; p.params["env1_decay"] = 0.52f; p.params["env1_sustain"] = 0.78f; p.params["env1_release"] = 0.22f;
            p.params["env2_attack"] = 0.004f; p.params["env2_decay"] = 0.38f; p.params["env2_sustain"] = 0.18f;
            p.params["mod1_amt"] = 0.56f;
            p.params["fx_reverb_on"] = 0.0f;
            list.push_back(p);
        }

        // === COBALT 2.2 (1982 PPG Wave 2.2 Hybrid 8-Bit Wavetable + SSM2044) SIGNATURE PRESETS (92..95) ===
        // 92. Cobalt 2.2: Glass Choir (Iconic 1982 PPG Wave 2.2 Ethereal Metallic Vocal Choir!)
        {
            PresetData p;
            p.name = "Cobalt 2.2 Glass Choir"; p.category = "Cobalt 2.2";
            p.description = "Legendary 1982 PPG Wave 2.2 Glass Choir: 8-bit stepped 64-wave metallic choir scanned by Waves Env and warmed through the liquid analog SSM2044 24dB lowpass filter.";
            p.macroNames = { "WT POS", "8-BIT", "SSM CUT", "HALL" };
            p.params = getClassicInitParams(Model_Cobalt22);
            list.push_back(p);
        }
        // 93. Cobalt 2.2: Metallic Bell (Crystalline German 8-Bit PPG Tubular/Steel Chime!)
        {
            PresetData p;
            p.name = "Cobalt 2.2 Metallic Bell"; p.category = "Cobalt 2.2";
            p.description = "Frosty, crystalline 1982 PPG Wave 2.2 metallic bell: 8-bit stepped WT 02 chime partials with snappy Waves Env scan, octave shimmer, SSM2044 glow & stereo delay.";
            p.macroNames = { "WT POS", "8-BIT", "SSM CUT", "DELAY" };
            p.params = getClassicInitParams(Model_Cobalt22);
            p.params["osca_wt"] = 2.0f;       // WT 02: METALLIC BELL
            p.params["oscb_wt"] = 2.0f;
            p.params["osca_wt_pos"] = 0.18f;
            p.params["osca_warp_amt"] = 0.78f;// Fast downward Waves Env scan!
            p.params["oscb_warp_amt"] = 0.68f;// Crisp PPG 8-bit sparkle!
            p.params["oscb_semi"] = 12.0f;
            p.params["flt_cutoff"] = 6200.0f;
            p.params["flt_res"] = 0.22f;
            p.params["env1_attack"] = 0.002f; p.params["env1_decay"] = 1.65f; p.params["env1_sustain"] = 0.24f; p.params["env1_release"] = 1.55f;
            p.params["env2_attack"] = 0.002f; p.params["env2_decay"] = 0.62f; p.params["env2_sustain"] = 0.12f;
            p.params["fx_delay_on"] = 1.0f; p.params["fx_delay_mix"] = 0.26f;
            p.params["fx_reverb_size"] = 0.90f; p.params["fx_reverb_mix"] = 0.42f;
            list.push_back(p);
        }
        // 94. Cobalt 2.2: Analog Sweep (Iconic PPG WT 00 Resonant Digital Sweep into Juicy SSM2044!)
        {
            PresetData p;
            p.name = "Cobalt 2.2 Analog Sweep"; p.category = "Cobalt 2.2";
            p.description = "Classic German hybrid PPG Wave 2.2 wavetable sweep: WT 00 stepped resonant digital harmonics animated by LFO & Waves Env through high-emphasis SSM2044 analog filtering.";
            p.macroNames = { "WT POS", "LFO->WT", "SSM CUT", "EMPHASIS" };
            p.params = getClassicInitParams(Model_Cobalt22);
            p.params["osca_wt"] = 0.0f;       // WT 00: RESONANT SWEEP
            p.params["oscb_wt"] = 0.0f;
            p.params["osca_wt_pos"] = 0.22f;
            p.params["osca_warp_amt"] = 0.70f;
            p.params["osca_blend"] = 0.56f;   // Lush LFO wavetable motion!
            p.params["oscb_warp_amt"] = 0.62f;
            p.params["oscb_semi"] = 0.0f;
            p.params["osca_detune"] = 0.34f;
            p.params["flt_cutoff"] = 1750.0f;
            p.params["flt_res"] = 0.46f;
            p.params["flt_drive"] = 0.34f;
            p.params["env1_attack"] = 0.14f; p.params["env1_release"] = 1.40f;
            p.params["env2_attack"] = 0.28f; p.params["env2_decay"] = 1.80f; p.params["env2_sustain"] = 0.48f;
            p.params["fx_chorus_mix"] = 0.40f;
            p.params["fx_reverb_size"] = 0.88f; p.params["fx_reverb_mix"] = 0.36f;
            list.push_back(p);
        }
        // 95. Cobalt 2.2: PPG Strings (80s Synth-Pop / Tears for Fears / Ultravox Icy-Warm Hybrid Strings!)
        {
            PresetData p;
            p.name = "Cobalt 2.2 PPG Strings"; p.category = "Cobalt 2.2";
            p.description = "Signature 1982 80s synth-pop PPG Wave 2.2 hybrid string ensemble: icy 8-bit WT 04 digital shimmer softened by creamy analog SSM2044 warmth and wide stereo chorus.";
            p.macroNames = { "WT POS", "8-BIT", "SSM CUT", "CHORUS" };
            p.params = getClassicInitParams(Model_Cobalt22);
            p.params["osca_wt"] = 4.0f;       // WT 04: PPG STRINGS
            p.params["oscb_wt"] = 4.0f;
            p.params["osca_wt_pos"] = 0.42f;
            p.params["osca_warp_amt"] = 0.42f;
            p.params["osca_blend"] = 0.32f;
            p.params["oscb_warp_amt"] = 0.44f;
            p.params["oscb_semi"] = 12.0f;
            p.params["oscb_level"] = 0.48f;
            p.params["osca_detune"] = 0.38f;
            p.params["flt_cutoff"] = 3400.0f;
            p.params["flt_res"] = 0.18f;
            p.params["flt_drive"] = 0.26f;
            p.params["env1_attack"] = 0.26f; p.params["env1_sustain"] = 0.90f; p.params["env1_release"] = 1.55f;
            p.params["fx_chorus_mix"] = 0.46f;
            p.params["fx_reverb_size"] = 0.86f; p.params["fx_reverb_mix"] = 0.38f;
            list.push_back(p);
        }

        // === PHASE Z1 (1984 Casio CZ-101 Phase Distortion Digital Synthesizer) SIGNATURE PRESETS (96..99) ===
        // 96. Phase Z1: CZ Brass Ensemble (Iconic 1984 Casio CZ-101 Patch #01 Warm PD Brass!)
        {
            PresetData p;
            p.name = "Phase Z1 CZ Brass"; p.category = "Phase Z1";
            p.description = "Legendary 1984 Casio CZ-101 Patch #01 Brass Ensemble: Phase Distortion Sawtooth + Resonance I alternating waves in LINE 1+1' detuned mode with expressive DCW brass swell.";
            p.macroNames = { "DCW", "DCW ENV", "DETUNE", "HALL" };
            p.params = getClassicInitParams(Model_PhaseZ1);
            list.push_back(p);
        }
        // 97. Phase Z1: CZ Electric Piano (Crystalline 80s Phase Distortion Tine Rhodes / DX Rival!)
        {
            PresetData p;
            p.name = "Phase Z1 Electric Piano"; p.category = "Phase Z1";
            p.description = "Iconic 1984 Casio CZ-101 Electric Piano: Double-Sine + Saw-Pulse Phase Distortion in LINE 1+2' mode with sparkling crystalline DCW tine decay and lush stereo chorus.";
            p.macroNames = { "DCW", "DCW ENV", "DETUNE", "CHORUS" };
            p.params = getClassicInitParams(Model_PhaseZ1);
            p.params["osca_wt"] = 3.0f;       // DBL (Double Sine)
            p.params["oscb_wt"] = 4.0f;       // S-P (Saw-Pulse)
            p.params["flt_mode"] = 2.0f;      // LINE 1+2'
            p.params["osca_wt_pos"] = 0.14f;
            p.params["oscb_wt_pos"] = 0.24f;
            p.params["osca_warp_amt"] = 0.72f;
            p.params["osca_blend"] = 0.0f;
            p.params["osca_detune"] = 0.22f;
            p.params["oscb_semi"] = 12.0f;
            p.params["oscb_level"] = 0.42f;
            p.params["env1_attack"] = 0.002f; p.params["env1_decay"] = 2.20f; p.params["env1_sustain"] = 0.16f; p.params["env1_release"] = 0.65f;
            p.params["env2_attack"] = 0.002f; p.params["env2_decay"] = 0.48f; p.params["env2_sustain"] = 0.08f; p.params["env2_release"] = 0.30f;
            p.params["fx_chorus_mix"] = 0.36f;
            p.params["fx_reverb_size"] = 0.78f; p.params["fx_reverb_mix"] = 0.30f;
            list.push_back(p);
        }
        // 98. Phase Z1: CZ Fairy Tale Bell (Classic Casio CZ-101 Ring-Modulated Glass Chime & Pad!)
        {
            PresetData p;
            p.name = "Phase Z1 Fairy Tale Bell"; p.category = "Phase Z1";
            p.description = "Signature 1984 Casio CZ-101 Fairy Tale bell-chime: Resonance II Triangle + Double-Sine through authentic LINE 1+2' Ring Modulation with shimmering octave/fifth metallic sidebands.";
            p.macroNames = { "DCW", "RING", "DETUNE", "DELAY" };
            p.params = getClassicInitParams(Model_PhaseZ1);
            p.params["osca_wt"] = 6.0f;       // RS2 (Resonance II Triangle)
            p.params["oscb_wt"] = 3.0f;       // DBL (Double Sine)
            p.params["flt_mode"] = 2.0f;      // LINE 1+2'
            p.params["flt2_on"] = 1.0f;       // RING MODULATION ON!
            p.params["osca_wt_pos"] = 0.26f;
            p.params["oscb_wt_pos"] = 0.48f;
            p.params["osca_warp_amt"] = 0.76f;
            p.params["oscb_semi"] = 19.0f;    // Octave + Fifth metallic bell ratio!
            p.params["oscb_level"] = 0.74f;
            p.params["osca_detune"] = 0.16f;
            p.params["env1_attack"] = 0.002f; p.params["env1_decay"] = 1.85f; p.params["env1_sustain"] = 0.26f; p.params["env1_release"] = 1.60f;
            p.params["env2_attack"] = 0.002f; p.params["env2_decay"] = 0.72f; p.params["env2_sustain"] = 0.16f;
            p.params["fx_delay_on"] = 1.0f; p.params["fx_delay_mix"] = 0.26f;
            p.params["fx_reverb_size"] = 0.88f; p.params["fx_reverb_mix"] = 0.40f;
            list.push_back(p);
        }
        // 99. Phase Z1: CZ Synth Slap Bass (Classic 80s Electro/House Resonant PD Slap Bass!)
        {
            PresetData p;
            p.name = "Phase Z1 Synth Slap Bass"; p.category = "Phase Z1";
            p.description = "Punchy 1984 Casio CZ-101 electro/house bass: Resonance I Sawtooth + Square in LINE 1+2' mode with ultra-snappy DCW resonant pluck, sub-octave weight & DCO pitch snap.";
            p.macroNames = { "DCW", "DCW ENV", "SNAP", "DRIVE" };
            p.params = getClassicInitParams(Model_PhaseZ1);
            p.params["poly_mode"] = 1.0f;     // SOLO Mono!
            p.params["osca_wt"] = 5.0f;       // RS1 (Resonance I Saw!)
            p.params["oscb_wt"] = 1.0f;       // SQR (Square!)
            p.params["flt_mode"] = 2.0f;      // LINE 1+2'
            p.params["osca_oct"] = -1.0f;
            p.params["osca_wt_pos"] = 0.16f;
            p.params["oscb_wt_pos"] = 0.46f;
            p.params["osca_warp_amt"] = 0.84f;// Punchy resonant DCW pluck!
            p.params["osca_blend"] = 0.22f;   // Snappy DCO pitch transient!
            p.params["oscb_semi"] = -12.0f;   // Tight sub octave!
            p.params["oscb_level"] = 0.54f;
            p.params["osca_detune"] = 0.10f;
            p.params["env1_attack"] = 0.002f; p.params["env1_decay"] = 0.36f; p.params["env1_sustain"] = 0.34f; p.params["env1_release"] = 0.12f;
            p.params["env2_attack"] = 0.002f; p.params["env2_decay"] = 0.18f; p.params["env2_sustain"] = 0.06f; p.params["env2_release"] = 0.08f;
            p.params["fx_chorus_on"] = 0.0f;
            p.params["fx_reverb_mix"] = 0.12f;
            list.push_back(p);
        }

        // === HYPER TWIN (Modern UDO Super Gemini 20-Voice Dual-Layer Binaural FPGA + SSI2144 Hybrid) SIGNATURE PRESETS (100..103) ===
        // 100. Hyper Twin: Binaural SuperPad (Iconic 7-Core Super-Wave + 180-deg L/R Phase Binaural SSI2144 Pad!)
        {
            PresetData p;
            p.name = "Hyper Twin Binaural SuperPad"; p.category = "Hyper Twin";
            p.description = "Signature modern UDO Super Gemini 20-voice binaural hybrid pad: 7-core FPGA Super-Wave detune, 180-deg L/R phase-offset LFO, dual Upper+Lower layer & dual 2x-OS SSI2144 analog filters.";
            p.macroNames = { "SUPER", "LR PHS", "LPF CUT", "DELAY" };
            p.params = getClassicInitParams(Model_HyperTwin);
            list.push_back(p);
        }
        // 101. Hyper Twin: Celestial Dual Brass (Monumental Bi-Timbral Upper+Lower Analog-Hybrid Brass!)
        {
            PresetData p;
            p.name = "Hyper Twin Celestial Brass"; p.category = "Hyper Twin";
            p.description = "Huge dual-layer modern polyphonic brass: Upper 7-core FPGA Super-Saw layered with Lower octave warm analog layer through driven stereo SSI2144 24dB ladders & Chorus I.";
            p.macroNames = { "LYR MIX", "LPF CUT", "DRIVE", "HALL" };
            p.params = getClassicInitParams(Model_HyperTwin);
            p.params["osca_wt"] = 0.0f;       // SUPER SAW
            p.params["osca_detune"] = 0.36f;
            p.params["osca_wt_pos"] = 0.48f;
            p.params["osca_blend"] = 0.65f;   // Rich Lower Layer weight!
            p.params["oscb_oct"] = -1.0f;     // Lower Layer -1 octave brass foundation!
            p.params["oscb_wt_pos"] = 0.72f;
            p.params["flt_cutoff"] = 1450.0f;
            p.params["flt_res"] = 0.28f;
            p.params["flt_drive"] = 0.42f;
            p.params["mod2_amt"] = 0.66f;
            p.params["env1_attack"] = 0.035f; p.params["env1_decay"] = 0.90f; p.params["env1_sustain"] = 0.86f; p.params["env1_release"] = 0.65f;
            p.params["env2_attack"] = 0.065f; p.params["env2_decay"] = 0.85f; p.params["env2_sustain"] = 0.34f; p.params["env2_release"] = 0.50f;
            p.params["fx_delay_mix"] = 0.18f;
            p.params["fx_reverb_size"] = 0.82f; p.params["fx_reverb_mix"] = 0.28f;
            list.push_back(p);
        }
        // 102. Hyper Twin: Glass Cross-Mod Keys (PPG Glass FPGA Wave + Exponential DDS2->DDS1 Cross-Mod Bell!)
        {
            PresetData p;
            p.name = "Hyper Twin Glass Cross-Mod"; p.category = "Hyper Twin";
            p.description = "Shimmering modern binaural digital-analog hybrid keys: FPGA PPG Glass wavetable with DDS 2 exponential Cross-Mod, 180-deg binaural LFO wave morph, Chorus II & stereo ping-pong echo.";
            p.macroNames = { "X-MOD", "WAVE", "LR PHS", "DELAY" };
            p.params = getClassicInitParams(Model_HyperTwin);
            p.params["osca_wt"] = 4.0f;       // PPG GLASS
            p.params["osca_detune"] = 0.28f;
            p.params["osca_wt_pos"] = 0.58f;
            p.params["osca_warp_amt"] = 0.46f;// Exponential Cross-Mod sparkle!
            p.params["oscb_semi"] = 12.0f;
            p.params["oscb_level"] = 0.62f;
            p.params["oscb_detune"] = 0.50f;  // 180-deg Binaural L/R Phase!
            p.params["flt_cutoff"] = 4800.0f;
            p.params["flt_res"] = 0.18f;
            p.params["env1_attack"] = 0.008f; p.params["env1_decay"] = 1.95f; p.params["env1_sustain"] = 0.34f; p.params["env1_release"] = 1.80f;
            p.params["env2_attack"] = 0.006f; p.params["env2_decay"] = 1.10f; p.params["env2_sustain"] = 0.24f;
            p.params["fx_chorus_mix"] = 0.54f;
            p.params["fx_delay_on"] = 1.0f; p.params["fx_delay_mix"] = 0.34f;
            p.params["fx_reverb_size"] = 0.90f; p.params["fx_reverb_mix"] = 0.40f;
            list.push_back(p);
        }
        // 103. Hyper Twin: Deep Dual Analog Bass (Driven SSI2144 24dB Ladder + Sub Osc + Dual Layer Punch!)
        {
            PresetData p;
            p.name = "Hyper Twin Deep Dual Bass"; p.category = "Hyper Twin";
            p.description = "Monumental modern hybrid mono bass: Pulse/PWM Super-Wave + Sub Oscillator + Lower Layer analog body pushed into driven SSI2144 4-pole ladder resonance with bass-preserving fatness.";
            p.macroNames = { "LPF CUT", "RES", "DRIVE", "SUB" };
            p.params = getClassicInitParams(Model_HyperTwin);
            p.params["poly_mode"] = 1.0f;     // Punchy Mono Bass!
            p.params["osca_wt"] = 1.0f;       // SUPER SQR / PWM
            p.params["osca_oct"] = -1.0f;
            p.params["osca_detune"] = 0.22f;
            p.params["osca_wt_pos"] = 0.32f;
            p.params["osca_blend"] = 0.58f;
            p.params["sub_on"] = 1.0f; p.params["sub_level"] = 0.54f;
            p.params["flt_cutoff"] = 780.0f;
            p.params["flt_res"] = 0.38f;
            p.params["flt_drive"] = 0.52f;
            p.params["flt_fat"] = 0.58f;
            p.params["mod2_amt"] = 0.64f;
            p.params["env1_attack"] = 0.004f; p.params["env1_decay"] = 0.45f; p.params["env1_sustain"] = 0.56f; p.params["env1_release"] = 0.16f;
            p.params["env2_attack"] = 0.003f; p.params["env2_decay"] = 0.26f; p.params["env2_sustain"] = 0.12f; p.params["env2_release"] = 0.12f;
            p.params["fx_chorus_on"] = 0.0f;
            p.params["fx_delay_on"] = 0.0f;
            p.params["fx_reverb_mix"] = 0.10f;
            list.push_back(p);
        }

        // === CLAV (1971 Hohner Clavinet D6 Physical-Modeling Waveguide String) SIGNATURE PRESETS (104..108) ===
        // 104. Clav: 72 Superstition Funk (Iconic D+B Out-Of-Phase + Brilliant/Treble + Yarn Mute!)
        {
            PresetData p;
            p.name = "Clav 72 Superstition Funk"; p.category = "Clav";
            p.description = "Iconic 1972 Hohner Clavinet D6 funk pocket: D+B out-of-phase dual pickup bite, Brilliant + Treble parallel rocker EQ, mechanical cotton-yarn mute & subtle Fender Twin warmth.";
            p.macroNames = { "MUTE BAR", "TANGENT", "TWIN AMP", "WAH FREQ" };
            p.params = getClassicInitParams(Model_Clav);
            list.push_back(p);
        }
        // 105. Clav: Mu-Tron Auto-Wah (Juicy 1973 Envelope Filter Funk "Bow-Chicka-Wow"!)
        {
            PresetData p;
            p.name = "Clav Mu-Tron Auto-Wah"; p.category = "Clav";
            p.description = "Classic 1973 Stevie Wonder & Bootsy funk Clavinet D6 through a Mu-Tron III optical envelope auto-wah: D+B out-of-phase quack, snappy velocity-driven filter sweep & funky yarn mute.";
            p.macroNames = { "WAH SENS", "WAH PEAK", "WAH FREQ", "MUTE BAR" };
            p.params = getClassicInitParams(Model_Clav);
            p.params["osca_wt"] = 3.0f;       // D+B Out-Of-Phase
            p.params["sub_on"] = 1.0f; p.params["oscb_on"] = 1.0f; p.params["flt2_on"] = 1.0f; p.params["flt2_parallel"] = 0.0f;
            p.params["osca_detune"] = 0.30f;  // Tight funk mute
            p.params["flt_on"] = 1.0f;        // Mu-Tron III Auto-Wah ON!
            p.params["flt_cutoff"] = 410.0f;
            p.params["flt_res"] = 0.64f;      // Juicy vocal quack!
            p.params["flt_drive"] = 0.78f;    // Expressive envelope sensitivity
            p.params["sub_direct"] = 0.0f;    // UP sweep!
            p.params["flt_fat"] = 0.32f;
            list.push_back(p);
        }
        // 106. Clav: Trampled Rock Amp (D+A In-Phase + Driven Fender Twin 2x12 Tube Overdrive!)
        {
            PresetData p;
            p.name = "Clav Trampled Rock Amp"; p.category = "Clav";
            p.description = "Roaring 1975 rock-funk Clavinet D6 (Led Zeppelin / Billy Preston style): D+A in-phase full dual-pickup power driving a cranked Fender Twin 2x12 tube amplifier.";
            p.macroNames = { "TWIN AMP", "MUTE BAR", "TWANG", "REVERB" };
            p.params = getClassicInitParams(Model_Clav);
            p.params["osca_wt"] = 2.0f;       // D+A Both In-Phase (fat full power!)
            p.params["sub_on"] = 0.0f; p.params["oscb_on"] = 1.0f; p.params["flt2_on"] = 1.0f; p.params["flt2_parallel"] = 0.0f;
            p.params["osca_detune"] = 0.22f;
            p.params["osca_wt_pos"] = 0.72f;  // Hard biting tangent
            p.params["flt_fat"] = 0.82f;      // Cranked Twin tube breakup!
            p.params["sub_level"] = 0.62f;
            p.params["fx_reverb_mix"] = 0.16f;
            list.push_back(p);
        }
        // 107. Clav: Reggae Phaser Dub (C+A Warm Lower Pickup + Small Stone Phaser + Dub Delay!)
        {
            PresetData p;
            p.name = "Clav Reggae Phaser Dub"; p.category = "Clav";
            p.description = "Authentic Kingston 1974 dub-reggae Clavinet D6: warm C+A lower pickup with Medium + Soft parallel rockers, deep liquid Small Stone phaser swirl & syncopated stereo tape dub delay.";
            p.macroNames = { "MUTE BAR", "PHASER", "DELAY", "BASS" };
            p.params = getClassicInitParams(Model_Clav);
            p.params["osca_wt"] = 0.0f;       // C+A Lower Pickup Only (warm woody reggae skank!)
            p.params["sub_on"] = 0.0f; p.params["oscb_on"] = 0.0f; p.params["flt2_on"] = 1.0f; p.params["flt2_parallel"] = 1.0f;
            p.params["osca_detune"] = 0.44f;  // Punchy muted skank
            p.params["flt_fat"] = 0.26f;
            p.params["sub_level"] = 0.66f;
            p.params["fx_phaser_on"] = 1.0f; p.params["fx_phaser_rate"] = 0.34f; p.params["fx_phaser_depth"] = 0.62f; p.params["fx_phaser_fb"] = 0.48f; p.params["fx_phaser_mix"] = 0.40f;
            p.params["fx_delay_on"] = 1.0f; p.params["fx_delay_time_l"] = 0.375f; p.params["fx_delay_time_r"] = 0.50f; p.params["fx_delay_fb"] = 0.44f; p.params["fx_delay_mix"] = 0.28f;
            list.push_back(p);
        }
        // 108. Clav: Baroque Harpsichord (C+B Bright Bridge Pickup + Open 0.0 Mute + Brilliant!)
        {
            PresetData p;
            p.name = "Clav Baroque Harpsichord"; p.category = "Clav";
            p.description = "Sparkling un-muted Hohner Clavinet D6 baroque & prog-rock harpsichord: C+B upper bridge pickup, zero yarn mute for long ringing steel sustain, crisp steel dispersion & studio hall.";
            p.macroNames = { "TWANG", "TANGENT", "CLICK", "REVERB" };
            p.params = getClassicInitParams(Model_Clav);
            p.params["osca_wt"] = 1.0f;       // C+B Upper/Bridge Pickup Only (sparkling harpsichord!)
            p.params["sub_on"] = 1.0f; p.params["oscb_on"] = 0.0f; p.params["flt2_on"] = 0.0f; p.params["flt2_parallel"] = 0.0f;
            p.params["osca_detune"] = 0.0f;   // Completely open mute bar (long ringing strings!)
            p.params["osca_wt_pos"] = 0.74f;
            p.params["oscb_wt_pos"] = 0.64f;  // Crisp metallic harpsichord stiffness!
            p.params["flt_fat"] = 0.12f;      // Clean studio DI clarity
            p.params["fx_reverb_size"] = 0.64f; p.params["fx_reverb_mix"] = 0.24f;
            list.push_back(p);
        }

        // === TITAN X8 (2022 Oberheim OB-X8 — 8-Voice Discrete SEM & CEM3320 Modern Flagship Analog) SIGNATURE PRESETS (109..113) ===
        // 109. Titan X8: 1984 Brass (Iconic OB-X8 Discrete SEM 12dB LP Stadium Brass!)
        {
            PresetData p;
            p.name = "Titan X8 1984 Brass"; p.category = "Titan X8";
            p.description = "Legendary 2022 Oberheim OB-X8 stadium poly brass: dual discrete Saw VCOs with OSC 2 Detune, authentic 2x-OS OB-X SEM 12dB Lowpass shimmer, Vintage component spread & wide stereo voice-card panning.";
            p.macroNames = { "SEM CUT", "VINTAGE", "OSC2 DET", "HALL" };
            p.params = getClassicInitParams(Model_TitanX8);
            list.push_back(p);
        }
        // 110. Titan X8: Lush SEM Strings (Monumental Bi-Timbral DOUBLE Layer OB-X8 String Pad!)
        {
            PresetData p;
            p.name = "Titan X8 Lush SEM Strings"; p.category = "Titan X8";
            p.description = "Monumental bi-timbral DOUBLE-layer Oberheim OB-X8 analog string ensemble: Saw+Pulse PWM shimmer through wide-panned discrete SEM 12dB LP filters, Vintage drift & lush stereo FDN hall.";
            p.macroNames = { "SEM CUT", "BALANCE", "PWM LFO", "HALL" };
            p.params = getClassicInitParams(Model_TitanX8);
            p.params["osca_wt"] = 2.0f;       // SAW + PULSE
            p.params["oscb_wt"] = 0.0f;       // SAW
            p.params["osca_detune"] = 0.34f;
            p.params["flt2_parallel"] = 1.0f; // BI-TIMBRAL DOUBLE LAYER ON!
            p.params["osca_blend"] = 0.62f;
            p.params["sub_oct"] = 1.0f;       // +1 Octave shimmering upper string layer!
            p.params["osca_width"] = 0.92f;
            p.params["flt_cutoff"] = 2500.0f;
            p.params["flt_res"] = 0.18f;
            p.params["mod4_amt"] = 0.32f;     // LFO Depth 2 -> Lush PWM!
            p.params["lfo1_rate"] = 0.52f;
            p.params["env1_attack"] = 0.42f; p.params["env1_sustain"] = 0.90f; p.params["env1_release"] = 1.65f;
            p.params["env2_attack"] = 0.55f; p.params["env2_sustain"] = 0.48f; p.params["env2_release"] = 1.35f;
            p.params["fx_chorus_on"] = 1.0f; p.params["fx_chorus_mix"] = 0.28f;
            p.params["fx_reverb_size"] = 0.86f; p.params["fx_reverb_mix"] = 0.34f;
            list.push_back(p);
        }
        // 111. Titan X8: CEM3320 Sync Lead (Screaming Hard-Sync + X-Mod Lead through 24dB Curtis Ladder!)
        {
            PresetData p;
            p.name = "Titan X8 CEM3320 Sync Lead"; p.category = "Titan X8";
            p.description = "Screaming OB-X8 Unison Hard-Sync lead: OSC 1 locking OSC 2 (+7 st) with subtle OB-X Cross-Mod driven through the 2x-OS Curtis CEM3320 24dB Lowpass filter and stereo echo.";
            p.macroNames = { "CEM CUT", "X-MOD", "RES", "DELAY" };
            p.params = getClassicInitParams(Model_TitanX8);
            p.params["poly_mode"] = 2.0f;     // Expressive Legato!
            p.params["glide_time"] = 0.055f;
            p.params["osca_unison"] = 4.0f;   // Unison Power!
            p.params["osca_warp_mode"] = 1.0f;// HARD SYNC ON!
            p.params["osca_warp_amt"] = 0.16f;
            p.params["oscb_semi"] = 7.0f;     // Fifth sync harmonic bite!
            p.params["flt_mode"] = 1.0f;      // CEM3320 24dB LP!
            p.params["flt_cutoff"] = 1480.0f;
            p.params["flt_res"] = 0.42f;
            p.params["flt_drive"] = 0.40f;
            p.params["mod1_amt"] = 0.68f;
            p.params["env1_attack"] = 0.004f; p.params["env1_sustain"] = 0.88f; p.params["env1_release"] = 0.34f;
            p.params["env2_attack"] = 0.006f; p.params["env2_decay"] = 0.48f; p.params["env2_sustain"] = 0.25f;
            p.params["fx_delay_on"] = 1.0f; p.params["fx_delay_mix"] = 0.24f;
            p.params["fx_reverb_mix"] = 0.22f;
            list.push_back(p);
        }
        // 112. Titan X8: Notch Sweep Pad (Signature Page 2 Discrete SEM 12dB Notch Filter Sweep!)
        {
            PresetData p;
            p.name = "Titan X8 Notch Sweep Pad"; p.category = "Titan X8";
            p.description = "Signature OB-X8 Page 2 discrete SEM 12dB Notch sweeping pad: swirling phaser-like resonant comb motion driven by slow LFO Depth 1, Bi-Timbral Double warmth & wide voice-card panning.";
            p.macroNames = { "NOTCH", "LFO FLT", "RES", "DELAY" };
            p.params = getClassicInitParams(Model_TitanX8);
            p.params["flt_mode"] = 5.0f;      // OB-X SEM 12dB NOTCH!
            p.params["osca_wt"] = 2.0f;       // SAW+PLS
            p.params["oscb_wt"] = 1.0f;       // PULSE
            p.params["flt2_parallel"] = 1.0f; // DOUBLE ON!
            p.params["osca_blend"] = 0.54f;
            p.params["osca_width"] = 0.96f;
            p.params["flt_cutoff"] = 1150.0f;
            p.params["flt_res"] = 0.56f;
            p.params["lfo1_rate"] = 0.32f;
            p.params["mod3_dst"] = 11.0f;     // LFO DEPTH 1 -> FILTER!
            p.params["mod3_amt"] = 0.44f;
            p.params["env1_attack"] = 0.48f; p.params["env1_sustain"] = 0.88f; p.params["env1_release"] = 1.75f;
            p.params["fx_delay_on"] = 1.0f; p.params["fx_delay_mix"] = 0.26f;
            p.params["fx_reverb_size"] = 0.86f; p.params["fx_reverb_mix"] = 0.32f;
            list.push_back(p);
        }
        // 113. Titan X8: X-Mod Funk Bass (Punchy CEM3320 24dB Unison Bass with Triangle Cross-Mod!)
        {
            PresetData p;
            p.name = "Titan X8 X-Mod Funk Bass"; p.category = "Titan X8";
            p.description = "Punchy Oberheim OB-X8 Unison funk & synthwave bass: Triangle X-Mod growl driven into the 2x-OS Curtis CEM3320 24dB Lowpass ladder with snappy filter decay & analog weight.";
            p.macroNames = { "CEM CUT", "X-MOD", "RES", "DRIVE" };
            p.params = getClassicInitParams(Model_TitanX8);
            p.params["poly_mode"] = 1.0f;     // Mono Punch!
            p.params["osca_oct"] = -1.0f;
            p.params["oscb_oct"] = -1.0f;
            p.params["osca_wt"] = 0.0f;       // SAW
            p.params["oscb_wt"] = 1.0f;       // PULSE
            p.params["osca_unison"] = 4.0f;
            p.params["osca_detune"] = 0.16f;
            p.params["osca_warp_amt"] = 0.22f;// Punchy Triangle X-Mod edge!
            p.params["osca_width"] = 0.25f;
            p.params["flt_mode"] = 1.0f;      // CEM3320 24dB LP!
            p.params["flt_cutoff"] = 440.0f;
            p.params["flt_res"] = 0.38f;
            p.params["flt_drive"] = 0.36f;
            p.params["mod1_amt"] = 0.72f;
            p.params["env1_attack"] = 0.002f; p.params["env1_decay"] = 0.42f; p.params["env1_sustain"] = 0.52f; p.params["env1_release"] = 0.18f;
            p.params["env2_attack"] = 0.002f; p.params["env2_decay"] = 0.24f; p.params["env2_sustain"] = 0.08f; p.params["env2_release"] = 0.14f;
            p.params["fx_reverb_on"] = 0.0f;
            list.push_back(p);
        }

        // === GRAND M (2018 MOOG GRANDMOTHER — SEMI-MODULAR ANALOG + CP3 MIXER + 904A LADDER + 905 SPRING REVERB!) ===
        // 114. Grand M: CP3 Spring Bass (Iconic Overdriven CP3 Mixer Bass + 904A 24dB Ladder + Built-In 905 Spring Drip!)
        {
            PresetData p;
            p.name = "Grand M CP3 Spring Bass"; p.category = "Grand M";
            p.description = "Signature 2018 Moog Grandmother semi-modular analog bass: dual 921B/Minimoog oscillators pushed hot into the asymmetric CP3 discrete-transistor mixer, sculpted by the 904A 24dB ladder filter & splashed with the built-in 905 Accutronics 3-spring reverb tank.";
            p.macroNames = { "904A CUT", "RES", "CP3 DRV", "905 SPRG" };
            p.params = getClassicInitParams(Model_GrandM);
            list.push_back(p);
        }
        // 115. Grand M: Hard Sync Spring Lead (Screaming Red-Button SYNC Lead + Spring Splash!)
        {
            PresetData p;
            p.name = "Grand M Hard Sync Lead"; p.category = "Grand M";
            p.description = "Searing Grandmother hard-synced mono lead: OSC 2 hard-synced to OSC 1 with 911 Envelope patched to OSC 2 pitch, screaming through the 904A ladder and drenched in metallic 905 spring reverb.";
            p.macroNames = { "CUTOFF", "SYNC ENV", "RES", "SPRING" };
            p.params = getClassicInitParams(Model_GrandM);
            p.params["poly_mode"] = 2.0f;     // Smooth Legato Glide!
            p.params["glide_time"] = 0.08f;
            p.params["osca_oct"] = 0.0f;
            p.params["oscb_oct"] = 0.0f;
            p.params["osca_wt"] = 1.0f;       // SAW
            p.params["oscb_wt"] = 1.0f;       // SAW
            p.params["oscb_semi"] = 7.0f;     // Fifth sync bite!
            p.params["osca_warp_mode"] = 1.0f;// Iconic Red SYNC Button ON!
            p.params["flt_mode"] = 4.0f;      // Semi-Modular Patch 4: 911 ENV -> OSC 2 Pitch!
            p.params["osca_blend"] = 0.82f;   // Positive Attenuverter depth!
            p.params["osca_level"] = 0.70f;
            p.params["oscb_level"] = 0.86f;
            p.params["flt_cutoff"] = 2200.0f;
            p.params["flt_res"] = 0.36f;
            p.params["flt_drive"] = 0.44f;
            p.params["mod4_amt"] = 0.48f;
            p.params["osca_width"] = 0.46f;   // Rich 905 Spring Reverb splash!
            p.params["env1_attack"] = 0.008f; p.params["env1_decay"] = 0.65f; p.params["env1_sustain"] = 0.68f; p.params["env1_release"] = 0.45f;
            list.push_back(p);
        }
        // 116. Grand M: Audio-Rate FM Pluck (True Audio-Rate Mod Osc -> OSC 2 Linear FM + Spring Tail!)
        {
            PresetData p;
            p.name = "Grand M Audio-Rate FM"; p.category = "Grand M";
            p.description = "Experimental semi-modular Grandmother patch: Modulation Oscillator pushed into audio rate and hard-patched into OSC 2 Linear FM for metallic West-meets-East-Coast bell percussion bathed in 905 Spring Reverb.";
            p.macroNames = { "FM RATE", "ATTEN", "CUTOFF", "SPRING" };
            p.params = getClassicInitParams(Model_GrandM);
            p.params["poly_mode"] = 0.0f;     // Paraphonic/Poly harmonic bells!
            p.params["osca_oct"] = 0.0f;
            p.params["oscb_oct"] = 1.0f;
            p.params["osca_wt"] = 0.0f;       // TRI
            p.params["oscb_wt"] = 0.0f;       // TRI
            p.params["flt_mode"] = 1.0f;      // Semi-Modular Patch 1: Audio-Rate Mod -> OSC 2 FM!
            p.params["osca_blend"] = 0.88f;   // High FM Attenuator!
            p.params["lfo1_rate"] = 18.5f;    // True Audio-Rate Modulation!
            p.params["lfo1_shape"] = 0.0f;    // Sine FM carrier!
            p.params["mod1_amt"] = 0.14f;
            p.params["flt_cutoff"] = 1450.0f;
            p.params["flt_res"] = 0.44f;
            p.params["mod4_amt"] = 0.72f;
            p.params["osca_width"] = 0.62f;   // Lush splashy 905 Spring tank!
            p.params["env1_attack"] = 0.002f; p.params["env1_decay"] = 0.48f; p.params["env1_sustain"] = 0.12f; p.params["env1_release"] = 0.65f;
            list.push_back(p);
        }
        // 117. Grand M: CP3 Feedback Acid (Roaring CP3 Mixer Feedback Loop + Tight -6dB HPF + 904A Squelch!)
        {
            PresetData p;
            p.name = "Grand M CP3 Feedback Acid"; p.category = "Grand M";
            p.description = "Classic Moog headphone-to-mixer feedback trick: Output patched back into CP3 Audio In, tightened by the Utilities -6dB/oct High-Pass filter and snarling through a resonant 904A ladder.";
            p.macroNames = { "904A CUT", "RES", "HPF", "CP3 FB" };
            p.params = getClassicInitParams(Model_GrandM);
            p.params["poly_mode"] = 1.0f;
            p.params["osca_oct"] = -1.0f;
            p.params["oscb_oct"] = -1.0f;
            p.params["osca_wt"] = 1.0f;       // SAW
            p.params["oscb_wt"] = 3.0f;       // NARROW PULSE
            p.params["flt_mode"] = 2.0f;      // Semi-Modular Patch 2: CP3 External Feedback Loop!
            p.params["osca_blend"] = 0.80f;
            p.params["osca_level"] = 0.88f;
            p.params["oscb_level"] = 0.74f;
            p.params["flt2_cutoff"] = 95.0f;  // Utilities -6dB/oct HPF tightens sub rumble!
            p.params["flt_cutoff"] = 580.0f;
            p.params["flt_res"] = 0.72f;
            p.params["flt_drive"] = 0.62f;
            p.params["mod4_amt"] = 0.78f;
            p.params["osca_width"] = 0.16f;
            p.params["env1_attack"] = 0.002f; p.params["env1_decay"] = 0.28f; p.params["env1_sustain"] = 0.22f; p.params["env1_release"] = 0.16f;
            list.push_back(p);
        }
        // 118. Grand M: Dub Spring Wash (Dark 905 Spring Reverb Tank + S&H Filter Modulation + KB RLS!)
        {
            PresetData p;
            p.name = "Grand M Dub Spring Wash"; p.category = "Grand M";
            p.description = "Hypnotic psychedelic analog dub texture: deep Triangle+Pulse foundation, S&H stepped 904A filter movement, KB RLS organ gate and cavernous dark 905 Spring Reverb drips.";
            p.macroNames = { "CUTOFF", "S&H AMT", "RES", "905 SPRG" };
            p.params = getClassicInitParams(Model_GrandM);
            p.params["poly_mode"] = 0.0f;
            p.params["osca_oct"] = 0.0f;
            p.params["oscb_oct"] = -1.0f;
            p.params["osca_wt"] = 3.0f;       // NARROW PULSE
            p.params["oscb_wt"] = 0.0f;       // TRIANGLE SUB
            p.params["flt_mode"] = 5.0f;      // Patch 5: Dark Dubby Spring Tank Voicing!
            p.params["flt2_mode"] = 1.0f;     // VCA MODE = KB RLS (instant gate + release, 911 ADSR sweeps 904A!)
            p.params["lfo1_shape"] = 5.0f;    // True S&H Random (matches Parameters.h LFO index 5!)
            p.params["lfo1_rate"] = 5.8f;
            p.params["mod2_amt"] = 0.28f;     // S&H -> 904A Cutoff!
            p.params["flt_cutoff"] = 920.0f;
            p.params["flt_res"] = 0.56f;
            p.params["mod4_amt"] = 0.55f;
            p.params["osca_width"] = 0.78f;   // Deep cavernous 905 Spring Tank!
            p.params["env1_attack"] = 0.015f; p.params["env1_decay"] = 0.55f; p.params["env1_sustain"] = 0.35f; p.params["env1_release"] = 0.60f;
            list.push_back(p);
        }

        // === BRUTE 12 (2024 ARTURIA POLYBRUTE 12 — 12-VOICE ANALOG MORPHING + STEINER + LADDER + METALIZER + FULLTOUCH!) ===
        // 119. Brute 12: Velvet Morph Pad (Lush Cinematic Dual-Filter A<->B Morphing Pad with Stereo Spread!)
        {
            PresetData p;
            p.name = "Brute 12 Velvet Morph Pad"; p.category = "Brute 12";
            p.description = "Flagship 2024 Arturia PolyBrute 12 12-voice analog morphing pad: parallel Steiner-Parker 12dB & 24dB Ladder panned wide in stereo, Metalizer wavefolder sheen, FullTouch MPE pressure bloom & live 3D Morphee A<->B transformation.";
            p.macroNames = { "MORPH", "STEINER", "METALZR", "BRUTE" };
            p.params = getClassicInitParams(Model_Brute12);
            list.push_back(p);
        }
        // 120. Brute 12: Metalizer Brass (Aggressive French Wavefolded Triangle Brass + Brute Factor Growl!)
        {
            PresetData p;
            p.name = "Brute 12 Metalizer Brass"; p.category = "Brute 12";
            p.description = "Bold PolyBrute 12 analog brass: VCO 1 Triangle pushed through the Arturia Metalizer wavefolder, routed in series through Steiner-Parker LP into the 24dB Ladder with Brute Factor harmonic crunch.";
            p.macroNames = { "METALZR", "BRUTE", "LADDER", "MORPH" };
            p.params = getClassicInitParams(Model_Brute12);
            p.params["osca_wt_pos"] = 0.45f;   // Triangle core for maximum Metalizer fold!
            p.params["osca_warp_amt"] = 0.58f; // Heavy Arturia Metalizer wavefolder!
            p.params["osca_blend"] = 0.35f;
            p.params["flt_mix"] = 0.25f;       // Mostly Series (Steiner -> Ladder)!
            p.params["flt_cutoff"] = 3200.0f;
            p.params["flt_res"] = 0.32f;
            p.params["flt_drive"] = 0.48f;     // Brute Factor warmth!
            p.params["flt2_cutoff"] = 1450.0f;
            p.params["flt2_res"] = 0.28f;
            p.params["mod1_amt"] = 0.68f;
            p.params["env1_attack"] = 0.018f; p.params["env1_decay"] = 0.72f; p.params["env1_sustain"] = 0.76f; p.params["env1_release"] = 0.48f;
            p.params["env2_attack"] = 0.028f; p.params["env2_decay"] = 0.54f; p.params["env2_sustain"] = 0.34f; p.params["env2_release"] = 0.42f;
            list.push_back(p);
        }
        // 121. Brute 12: Steiner Liquid Keys (Expressive FullTouch Notch/BP Steiner Keys + Stereo Delay!)
        {
            PresetData p;
            p.name = "Brute 12 Steiner Liquid Keys"; p.category = "Brute 12";
            p.description = "Liquid expressive FullTouch MPE analog keys: parallel Steiner-Parker continuous Notch/BP filter singing opposite the warm 24dB Ladder, animated by MOD ENV and stereo ping-pong delay.";
            p.macroNames = { "ST MODE", "MORPH", "F.TOUCH", "DELAY" };
            p.params = getClassicInitParams(Model_Brute12);
            p.params["osca_wt_pos"] = 0.62f;   // Tri+Pulse
            p.params["oscb_wt_pos"] = 0.48f;   // Pure Triangle
            p.params["osca_warp_amt"] = 0.26f;
            p.params["oscb_blend"] = 0.36f;    // Steiner Notch/HP liquid sweet spot!
            p.params["flt_mix"] = 0.88f;       // Parallel stereo filters!
            p.params["flt_cutoff"] = 1850.0f;
            p.params["flt_res"] = 0.52f;
            p.params["flt2_cutoff"] = 1150.0f;
            p.params["flt_fat"] = 0.85f;       // Deep FullTouch expression!
            p.params["osca_width"] = 0.90f;
            p.params["env1_attack"] = 0.005f; p.params["env1_decay"] = 0.65f; p.params["env1_sustain"] = 0.32f; p.params["env1_release"] = 0.58f;
            p.params["fx_delay_on"] = 1.0f; p.params["fx_delay_mix"] = 0.28f;
            list.push_back(p);
        }
        // 122. Brute 12: Brute Factor Bass (Sub-Heavy 24dB Ladder + Roaring Internal Feedback Crunch!)
        {
            PresetData p;
            p.name = "Brute 12 Brute Factor Bass"; p.category = "Brute 12";
            p.description = "Monstrous analog mono bass: dual Brute VCOs + -1 octave Sub slammed into the 24dB Transistor Ladder with cranked Brute Factor feedback and tight snappy VCF decay.";
            p.macroNames = { "LADDER", "BRUTE", "SYNC", "SUB" };
            p.params = getClassicInitParams(Model_Brute12);
            p.params["poly_mode"] = 1.0f;
            p.params["osca_oct"] = -1.0f;
            p.params["oscb_oct"] = -1.0f;
            p.params["osca_wt_pos"] = 0.08f;   // Raw Saw
            p.params["oscb_wt_pos"] = 0.82f;   // Fat Square
            p.params["osca_detune"] = 0.35f;   // Partial Hard Sync edge!
            p.params["sub_level"] = 0.65f;
            p.params["flt_mix"] = 0.10f;       // Series Steiner -> 24dB Ladder!
            p.params["flt_cutoff"] = 2400.0f;
            p.params["flt_drive"] = 0.76f;     // Heavy Brute Factor feedback!
            p.params["flt2_cutoff"] = 520.0f;
            p.params["flt2_res"] = 0.42f;
            p.params["flt2_drive"] = 0.55f;
            p.params["mod1_amt"] = 0.74f;
            p.params["env1_attack"] = 0.002f; p.params["env1_decay"] = 0.38f; p.params["env1_sustain"] = 0.54f; p.params["env1_release"] = 0.16f;
            p.params["env2_attack"] = 0.002f; p.params["env2_decay"] = 0.22f; p.params["env2_sustain"] = 0.08f; p.params["env2_release"] = 0.14f;
            p.params["fx_chorus_on"] = 0.0f; p.params["fx_reverb_on"] = 0.0f;
            list.push_back(p);
        }
        // 123. Brute 12: Morphee Cosmic Cinema (State B Crystalline FM + Steiner BP + Lush Hall!)
        {
            PresetData p;
            p.name = "Brute 12 Morphee Cinema"; p.category = "Brute 12";
            p.description = "Evolving widescreen 12-voice PolyBrute 12 cinematic soundscape: State B Morph engages glassy VCO2->VCO1 FM, shimmering Metalizer overtones, sweeping Steiner Bandpass & wide lush hall.";
            p.macroNames = { "MORPH", "FM", "STEINER", "HALL" };
            p.params = getClassicInitParams(Model_Brute12);
            p.params["osca_blend"] = 0.78f;    // Deep into Morph State B!
            p.params["osca_warp_amt"] = 0.44f; // Shimmering Metalizer
            p.params["oscb_warp_amt"] = 0.38f; // Glassy VCO2->VCO1 FM!
            p.params["oscb_semi"] = 7.0f;      // Fifth FM shimmer!
            p.params["oscb_blend"] = 0.72f;    // Steiner HP/BP halo!
            p.params["flt_mix"] = 0.92f;       // Parallel wide stereo!
            p.params["osca_width"] = 0.95f;
            p.params["env1_attack"] = 0.45f; p.params["env1_decay"] = 1.60f; p.params["env1_sustain"] = 0.85f; p.params["env1_release"] = 1.85f;
            p.params["env2_attack"] = 0.55f; p.params["env2_decay"] = 1.80f; p.params["env2_sustain"] = 0.48f; p.params["env2_release"] = 1.40f;
            p.params["fx_reverb_on"] = 1.0f; p.params["fx_reverb_size"] = 0.88f; p.params["fx_reverb_mix"] = 0.42f;
            p.params["fx_delay_on"] = 1.0f;  p.params["fx_delay_mix"] = 0.24f;
            list.push_back(p);
        }

        // === MAGNE OM-1 (2023 ONDE MAGNETIQUE OM-1 ALUMINUM — EXPERIMENTAL CASSETTE TAPE & AM/FM RADIO SYNTH!) ===
        // 124. OM-1: Tape 01 Flute (Signature Sound Tape 01 Wooden Flute + DC Capstan Motor Inertia + Wow/Flutter!)
        {
            PresetData p;
            p.name = "OM-1 Tape 01 Flute"; p.category = "Magne OM-1";
            p.description = "Signature Onde Magnetique OM-1 Aluminum Sound Tape 01 wooden flute: authentic varispeed cassette playback with physical DC capstan motor inertia, gentle wow/flutter, ferric oxide saturation & FSVC swell.";
            p.macroNames = { "FSVC PAD", "RIBBON", "OXIDE", "HALL" };
            p.params = getClassicInitParams(Model_MagneOM1);
            list.push_back(p);
        }
        // 125. OM-1: Haunted Male Vox (Sound Tape 01 Side B Baritone Choir + Slow Ondes Martenot Motor Swoop + Shimmer!)
        {
            PresetData p;
            p.name = "OM-1 Haunted Choir"; p.category = "Magne OM-1";
            p.description = "Melancholic Onde Magnetique OM-1 Tape 01 Side B Male Vox choir: dusty ferric cassette patina, syrupy capstan motor lag, sensitive FSVC swell response & ethereal shimmer halo.";
            p.macroNames = { "FSVC PAD", "RIBBON", "WOW", "SHIMMER" };
            p.params = getClassicInitParams(Model_MagneOM1);
            p.params["osca_wt"] = 1.0f;       // Tape 01 Side B: MALE VOX!
            p.params["glide_time"] = 0.16f;   // Syrupy DC motor pitch swoop!
            p.params["osca_detune"] = 0.42f;  // Nostalgic cassette wow & flutter!
            p.params["flt_drive"] = 0.44f;    // Warm ferric oxide age!
            p.params["flt_cutoff"] = 4800.0f;
            p.params["flt_mode"] = 1.0f;      // Sensitive FSVC Swell!
            p.params["env1_attack"] = 0.24f; p.params["env1_sustain"] = 0.88f; p.params["env1_release"] = 1.25f;
            p.params["fx_reverb_size"] = 0.86f; p.params["fx_reverb_mix"] = 0.36f;
            p.params["fx_shimmer_on"] = 1.0f; p.params["fx_shimmer_amt"] = 0.48f; p.params["fx_shimmer_mix"] = 0.22f;
            list.push_back(p);
        }
        // 126. OM-1: Mello Tape Strings (Sound Tape 02 3-Violin Mellotron Tape Chords in 6-Voice Poly Mode!)
        {
            PresetData p;
            p.name = "OM-1 Mello Strings"; p.category = "Magne OM-1";
            p.description = "Lush 6-voice polyphonic Sound Tape 02 Mello Strings: authentic Mellotron-meets-cassette bowed string section with warm ferric head bump, subtle tape hiss & vintage studio hall.";
            p.macroNames = { "FSVC PAD", "RIBBON", "OXIDE", "HALL" };
            p.params = getClassicInitParams(Model_MagneOM1);
            p.params["poly_mode"] = 0.0f;     // 6-voice lush tape chords!
            p.params["osca_wt"] = 2.0f;       // Tape 02: MELLO STRINGS!
            p.params["osca_detune"] = 0.32f;
            p.params["osca_width"] = 0.72f;
            p.params["flt_drive"] = 0.34f;
            p.params["flt_cutoff"] = 6200.0f;
            p.params["env1_attack"] = 0.32f; p.params["env1_sustain"] = 0.90f; p.params["env1_release"] = 1.15f;
            p.params["fx_reverb_size"] = 0.82f; p.params["fx_reverb_mix"] = 0.32f;
            list.push_back(p);
        }
        // 127. OM-1: AM Radio Ghost (Sound Tape 03 Worn Tape + Built-In AM Superheterodyne Radio Receiver + Delay!)
        {
            PresetData p;
            p.name = "OM-1 AM Radio Ghost"; p.category = "Magne OM-1";
            p.description = "Surreal experimental OM-1 collage blending Sound Tape 03 Worn Tape with the built-in AM Superheterodyne Radio receiver tuned between phantom stations, heterodyne carrier shimmer & tape echo.";
            p.macroNames = { "FSVC PAD", "RADIO", "TAPE/RAD", "DELAY" };
            p.params = getClassicInitParams(Model_MagneOM1);
            p.params["osca_wt"] = 3.0f;       // Tape 03: WORN TAPE!
            p.params["osca_blend"] = 0.48f;   // 50/50 Tape + Built-In AM Radio Ghost blend!
            p.params["oscb_wt_pos"] = 0.34f;  // Tuned near Station #2 with faint heterodyne whistle!
            p.params["flt2_on"] = 0.0f;       // AM Band (gritty 3.4 kHz)!
            p.params["osca_detune"] = 0.56f;  // Warbly aged cassette transport!
            p.params["flt_drive"] = 0.58f;    // Heavy oxide patina + micro-dropouts!
            p.params["flt_cutoff"] = 3600.0f;
            p.params["noise_level"] = 0.24f;
            p.params["fx_delay_on"] = 1.0f; p.params["fx_delay_time_l"] = 0.375f; p.params["fx_delay_time_r"] = 0.50f; p.params["fx_delay_fb"] = 0.46f; p.params["fx_delay_mix"] = 0.30f;
            p.params["fx_reverb_size"] = 0.84f; p.params["fx_reverb_mix"] = 0.34f;
            list.push_back(p);
        }
        // 128. OM-1: Cristal Baschet Bowl (Sound Tape 08 Bowed Glass & Singing Bowl + Ondes Martenot Ribbon Glide!)
        {
            PresetData p;
            p.name = "OM-1 Cristal Baschet"; p.category = "Magne OM-1";
            p.description = "Hypnotic Sound Tape 08 Cristal Baschet bowed glass rods & Tibetan singing bowl: shimmering varispeed glass harmonics, expressive Ondes Martenot pitch ribbon glide, FSVC swell & celestial hall.";
            p.macroNames = { "FSVC PAD", "RIBBON", "LAG", "SHIMMER" };
            p.params = getClassicInitParams(Model_MagneOM1);
            p.params["osca_wt"] = 6.0f;       // Tape 08: CRISTAL BASCHET!
            p.params["poly_mode"] = 0.0f;
            p.params["glide_time"] = 0.22f;   // Expressive glass motor glide!
            p.params["osca_detune"] = 0.20f;
            p.params["osca_width"] = 0.84f;
            p.params["flt_drive"] = 0.22f;
            p.params["flt_cutoff"] = 9800.0f;
            p.params["env1_attack"] = 0.18f; p.params["env1_sustain"] = 0.86f; p.params["env1_release"] = 1.65f;
            p.params["fx_reverb_size"] = 0.90f; p.params["fx_reverb_mix"] = 0.40f;
            p.params["fx_shimmer_on"] = 1.0f; p.params["fx_shimmer_amt"] = 0.54f; p.params["fx_shimmer_mix"] = 0.26f;
            list.push_back(p);
        }

        // === SUB STATION II (NOVATION BASS STATION II SWIFTY EDITION — MODERN ANALOG MONO / PARAPHONIC + ACID/CLASSIC + AFX MODE!) ===
        // 129. Sub Station II: Swifty UK Sub Bass (Signature Punchy 24dB Classic LP + Phase-Locked Sine Sub + Pre-Filter Overdrive!)
        {
            PresetData p;
            p.name = "Swifty UK Sub Bass"; p.category = "Sub Station II";
            p.description = "Signature Novation Bass Station II Swifty Edition UK club sub-bass: dual analog DCOs, phase-locked -1 oct sine sub, creamy Classic 24dB lowpass, pre-filter overdrive & razor-snappy Mod Env.";
            p.macroNames = { "CUTOFF", "OVERDRIVE", "SUB LVL", "DISTORT" };
            p.params = getClassicInitParams(Model_SubStationII);
            list.push_back(p);
        }
        // 130. Sub Station II: Swifty 303 Acid Rave (Screaming Acid 24dB Diode-Ladder + Pre-Filter Overdrive + Post-Filter Distortion!)
        {
            PresetData p;
            p.name = "Swifty 303 Acid Rave"; p.category = "Sub Station II";
            p.description = "Liquid 90s UK rave acid bassline powered by the Bass Station II 24dB Diode-Ladder Acid filter, high resonance, hot pre-filter overdrive, post-filter analog distortion & portamento glide.";
            p.macroNames = { "ACID CUT", "RESO", "DISTORT", "GLIDE" };
            p.params = getClassicInitParams(Model_SubStationII);
            p.params["poly_mode"] = 2.0f;     // Legato Autoglide!
            p.params["glide_time"] = 0.085f;
            p.params["osca_wt"] = 2.0f;       // Saw
            p.params["oscb_wt"] = 2.0f;       // Saw (+5c fat)
            p.params["oscb_fine"] = 5.0f;
            p.params["oscb_level"] = 0.52f;
            p.params["sub_shape"] = 2.0f;     // Square sub!
            p.params["sub_level"] = 0.42f;
            p.params["flt_mode"] = 6.0f;      // ACID 24dB Diode Ladder!
            p.params["flt_cutoff"] = 360.0f;
            p.params["flt_res"] = 0.78f;      // Screaming liquid acid squelch!
            p.params["flt_drive"] = 0.58f;    // Pre-Filter Overdrive!
            p.params["flt_fat"] = 0.48f;      // Post-Filter Analog Distortion!
            p.params["mod1_amt"] = 0.78f;     // Deep snappy Mod Env sweep!
            p.params["env2_decay"] = 0.24f; p.params["env2_sustain"] = 0.08f;
            p.params["fx_delay_on"] = 1.0f; p.params["fx_delay_time_l"] = 0.375f; p.params["fx_delay_time_r"] = 0.25f; p.params["fx_delay_fb"] = 0.38f; p.params["fx_delay_mix"] = 0.18f;
            list.push_back(p);
        }
        // 131. Sub Station II: Swifty AFX Key Kit (Aphex Twin Firmware v4.14 AFX Mode Per-Key Timbral Overlay + Ring Mod!)
        {
            PresetData p;
            p.name = "Swifty AFX Key Kit"; p.category = "Sub Station II";
            p.description = "Aphex Twin v4.14 AFX Mode showcase: every chromatic key dynamically shifts cutoff, resonance, ring-mod & sub balance to turn the Bass Station II into a morphing analog IDM/electro rig.";
            p.macroNames = { "CUTOFF", "RING MOD", "OSC FM", "DISTORT" };
            p.params = getClassicInitParams(Model_SubStationII);
            p.params["sub_direct"] = 1.0f;    // AFX MODE ON!
            p.params["osca_oct"] = 0.0f;
            p.params["oscb_semi"] = 7.0f;     // Fifth ring-mod interval!
            p.params["osca_warp_amt"] = 0.28f;// Ring Mod!
            p.params["oscb_warp_amt"] = 0.24f;// Audio-rate Osc Filter Mod!
            p.params["flt_mode"] = 6.0f;      // Acid filter!
            p.params["flt_cutoff"] = 620.0f;
            p.params["flt_res"] = 0.52f;
            p.params["flt_drive"] = 0.46f;
            p.params["flt_fat"] = 0.36f;
            p.params["mod4_amt"] = 0.18f;     // Snappy analog percussive pitch transient!
            p.params["env1_decay"] = 0.28f; p.params["env1_sustain"] = 0.42f; p.params["env1_release"] = 0.12f;
            p.params["env2_decay"] = 0.16f; p.params["env2_sustain"] = 0.05f;
            list.push_back(p);
        }
        // 132. Sub Station II: Swifty Osc-FM Growl (Audio-Rate OSC FILTER MOD + Hard Sync 1-2 + Heavy Analog Distortion!)
        {
            PresetData p;
            p.name = "Swifty Osc-FM Growl"; p.category = "Sub Station II";
            p.description = "Snarling DnB & neuro-electro lead/bass using audio-rate OSC 2 -> Filter Cutoff FM (OSC FILTER MOD), Hard Sync 1-2, Classic 12dB resonant bite & stacked overdrive/distortion.";
            p.macroNames = { "OSC FM", "CUTOFF", "DISTORT", "SYNC" };
            p.params = getClassicInitParams(Model_SubStationII);
            p.params["osca_wt"] = 2.0f;       // Saw
            p.params["oscb_wt"] = 2.0f;       // Saw
            p.params["oscb_semi"] = 12.0f;    // +1 Oct slave for ripping Sync & Filter FM!
            p.params["osca_warp_mode"] = 1.0f;// SYNC 1-2 ON!
            p.params["oscb_warp_amt"] = 0.68f;// Heavy Audio-Rate OSC FILTER MOD!
            p.params["flt_mode"] = 0.0f;      // Classic 12dB LP (raw aggressive bite!)
            p.params["flt_cutoff"] = 980.0f;
            p.params["flt_res"] = 0.54f;
            p.params["flt_drive"] = 0.62f;
            p.params["flt_fat"] = 0.66f;      // Heavy Post-Filter Analog Distortion!
            p.params["mod1_amt"] = 0.55f;
            p.params["mod2_amt"] = 0.24f;     // LFO 2 rhythmic growl wobble!
            p.params["lfo2_rate"] = 3.2f;
            list.push_back(p);
        }
        // 133. Sub Station II: Swifty Paraphonic Duo (2-Voice Paraphonic Mode + Legowelt 90s Rave Chord Stabs!)
        {
            PresetData p;
            p.name = "Swifty Paraphonic Duo"; p.category = "Sub Station II";
            p.description = "Legowelt-inspired 2-voice Paraphonic Mode rave chord stab & warm analog lead: dual detuned pulse/saw oscillators, Classic 12dB lowpass, gentle LFO PWM, tape echo & hall.";
            p.macroNames = { "CUTOFF", "OVERDRIVE", "PWM", "DELAY" };
            p.params = getClassicInitParams(Model_SubStationII);
            p.params["poly_mode"] = 0.0f;     // 2-Voice Paraphonic Mode!
            p.params["osca_oct"] = 0.0f;
            p.params["osca_wt"] = 3.0f;       // Pulse
            p.params["osca_wt_pos"] = 0.34f;
            p.params["oscb_oct"] = 0.0f;
            p.params["oscb_wt"] = 2.0f;       // Saw
            p.params["oscb_fine"] = 12.0f;
            p.params["sub_level"] = 0.38f;
            p.params["flt_mode"] = 0.0f;      // Classic 12dB LP!
            p.params["flt_cutoff"] = 1250.0f;
            p.params["flt_res"] = 0.36f;
            p.params["flt_drive"] = 0.32f;
            p.params["flt_fat"] = 0.14f;
            p.params["mod1_amt"] = 0.48f;
            p.params["env1_attack"] = 0.004f; p.params["env1_decay"] = 0.65f; p.params["env1_sustain"] = 0.58f; p.params["env1_release"] = 0.38f;
            p.params["fx_delay_on"] = 1.0f; p.params["fx_delay_time_l"] = 0.375f; p.params["fx_delay_time_r"] = 0.50f; p.params["fx_delay_fb"] = 0.42f; p.params["fx_delay_mix"] = 0.24f;
            p.params["fx_reverb_on"] = 1.0f; p.params["fx_reverb_size"] = 0.72f; p.params["fx_reverb_mix"] = 0.22f;
            list.push_back(p);
        }

        return list;
    }();
    return presets;
}

static void resetAllToNeutralDefaults(juce::AudioProcessorValueTreeState& apvts)
{
    for (auto* param : apvts.processor.getParameters())
    {
        if (auto* ranged = dynamic_cast<juce::RangedAudioParameter*>(param))
            ranged->setValueNotifyingHost(ranged->getDefaultValue());
    }
}

void FactoryPresets::applyPreset(const PresetData& preset,
                                 juce::AudioProcessorValueTreeState& apvts,
                                 WavetableBank& bank)
{
    resetAllToNeutralDefaults(apvts);

    for (const auto& kv : preset.params)
    {
        if (auto* p = apvts.getParameter(kv.first))
        {
            float norm = p->convertTo0to1(kv.second);
            p->setValueNotifyingHost(juce::jlimit(0.0f, 1.0f, norm));
        }
    }

    if (!preset.customHarmonicsAStart.empty())
        bank.setCustomHarmonics(0, preset.customHarmonicsAStart,
                                preset.customHarmonicsAEnd.empty() ? preset.customHarmonicsAStart : preset.customHarmonicsAEnd,
                                preset.name + " A");
    if (!preset.customHarmonicsBStart.empty())
        bank.setCustomHarmonics(1, preset.customHarmonicsBStart,
                                preset.customHarmonicsBEnd.empty() ? preset.customHarmonicsBStart : preset.customHarmonicsBEnd,
                                preset.name + " B");
}

juce::var FactoryPresets::serializeCurrentStateToJson(juce::AudioProcessorValueTreeState& apvts,
                                                      const WavetableBank& bank,
                                                      const juce::String& name)
{
    auto* root = new juce::DynamicObject();
    root->setProperty("name", name);

    auto isOn = [&](const char* id) -> bool
    {
        auto* v = apvts.getRawParameterValue(id);
        return v != nullptr && v->load(std::memory_order_relaxed) >= 0.5f;
    };

    // Compact, high-signal serialization: include all active modules & non-default params so AI EVOLVE sees exact sound anatomy without 100 noisy off-module knobs!
    const bool oscBOn   = isOn(ParamID::oscBOn);
    const bool subOn    = isOn(ParamID::subOn);
    const bool noiseOn  = isOn(ParamID::noiseOn);
    const bool flt2On   = isOn(ParamID::flt2On);
    const bool arpOn    = isOn(ParamID::arpOn);
    const bool chorusOn = isOn(ParamID::fxChorusOn);
    const bool distOn   = isOn(ParamID::fxDistOn);
    const bool phaserOn = isOn(ParamID::fxPhaserOn);
    const bool delayOn  = isOn(ParamID::fxDelayOn);
    const bool reverbOn = isOn(ParamID::fxReverbOn);
    const bool eqOn     = isOn(ParamID::fxEqOn);
    const bool vhsOn    = isOn(ParamID::fxVhsOn);
    const bool ottOn    = isOn(ParamID::fxOttOn);
    const bool shimOn   = isOn(ParamID::fxShimmerOn);
    const bool pumpOn   = isOn(ParamID::fxPumpOn);

    auto* paramsObj = new juce::DynamicObject();
    for (auto* param : apvts.processor.getParameters())
    {
        if (auto* ranged = dynamic_cast<juce::RangedAudioParameter*>(param))
        {
            const juce::String id = ranged->getParameterID();
            float norm = ranged->getValue();
            float defNorm = ranged->getDefaultValue();
            float val = ranged->convertFrom0to1(norm);

            // Skip inactive module sub-parameters to keep EVOLVE context razor-sharp
            if (!oscBOn   && id.startsWith("oscb_") && id != "oscb_on") continue;
            if (!subOn    && id.startsWith("sub_")  && id != "sub_on")  continue;
            if (!noiseOn  && id.startsWith("noise_")&& id != "noise_on")continue;
            if (!flt2On   && id.startsWith("flt2_") && id != "flt2_on") continue;
            if (!arpOn    && id.startsWith("arp_")  && id != "arp_on" && id != "arp_humanize") continue;
            if (!chorusOn && id.startsWith("fx_chorus_") && id != "fx_chorus_on") continue;
            if (!distOn   && id.startsWith("fx_dist_")   && id != "fx_dist_on")   continue;
            if (!phaserOn && id.startsWith("fx_phaser_") && id != "fx_phaser_on") continue;
            if (!delayOn  && id.startsWith("fx_delay_")  && id != "fx_delay_on")  continue;
            if (!reverbOn && id.startsWith("fx_reverb_") && id != "fx_reverb_on") continue;
            if (!eqOn     && id.startsWith("fx_eq_")     && id != "fx_eq_on")     continue;
            if (!vhsOn    && id.startsWith("fx_vhs_")    && id != "fx_vhs_on")    continue;
            if (!ottOn    && id.startsWith("fx_ott_")    && id != "fx_ott_on")    continue;
            if (!shimOn   && id.startsWith("fx_shimmer_")&& id != "fx_shimmer_on")continue;
            if (!pumpOn   && id.startsWith("fx_pump_")   && id != "fx_pump_on")   continue;

            // Skip inactive mod slots
            if (id.startsWith("mod") && id.length() >= 8)
            {
                int slotIdx = id.substring(3, 4).getIntValue();
                if (slotIdx >= 1 && slotIdx <= 8)
                {
                    auto* srcV = apvts.getRawParameterValue(ParamID::modSrc(slotIdx));
                    if (srcV && srcV->load(std::memory_order_relaxed) < 0.5f)
                        continue;
                }
            }

            // Always keep core active params & anything differing from default
            const bool isCore = id.startsWith("osca_") || id.startsWith("flt_") || id.startsWith("env1_")
                             || id == "poly_mode" || id == "glide_time" || id == "vintage_drift"
                             || id.endsWith("_on");
            if (!isCore && std::abs(norm - defNorm) < 1e-4f)
                continue;

            paramsObj->setProperty(id, std::round(static_cast<double>(val) * 10000.0) / 10000.0);
        }
    }
    root->setProperty("params", juce::var(paramsObj));

    // Include custom harmonics only when AI Custom A/B wavetable is actually used
    int engA = static_cast<int>(std::round(apvts.getRawParameterValue(ParamID::oscAEngine)->load()));
    int wtA  = static_cast<int>(std::round(apvts.getRawParameterValue(ParamID::oscAWt)->load()));
    auto vecToArray = [](const std::vector<float>& v)
    {
        juce::Array<juce::var> arr;
        for (float f : v) arr.add(std::round(static_cast<double>(f) * 1000.0) / 1000.0);
        return juce::var(arr);
    };
    if (engA == Engine_Wavetable && wtA == 8)
    {
        root->setProperty("customHarmonicsAStart", vecToArray(bank.getCustomHarmonicsStart(0)));
        root->setProperty("customHarmonicsAEnd",   vecToArray(bank.getCustomHarmonicsEnd(0)));
    }
    if (oscBOn)
    {
        int engB = static_cast<int>(std::round(apvts.getRawParameterValue(ParamID::oscBEngine)->load()));
        int wtB  = static_cast<int>(std::round(apvts.getRawParameterValue(ParamID::oscBWt)->load()));
        if (engB == Engine_Wavetable && wtB == 9)
        {
            root->setProperty("customHarmonicsBStart", vecToArray(bank.getCustomHarmonicsStart(1)));
            root->setProperty("customHarmonicsBEnd",   vecToArray(bank.getCustomHarmonicsEnd(1)));
        }
    }

    return juce::var(root);
}

static int parseEngineNameFuzzy(const juce::String& s)
{
    auto low = s.toLowerCase();
    if (low.contains("analog") || low.contains("va")) return Engine_Analog;
    if (low.contains("wave") || low.contains("wt"))   return Engine_Wavetable;
    if (low.contains("fm"))                           return Engine_FM;
    if (low.contains("phys") || low.contains("pluck") || low.contains("string") || low.contains("karplus")) return Engine_Physical;
    if (low.contains("add") || low.contains("organ") || low.contains("choir")) return Engine_Additive;
    if (low.contains("gran") || low.contains("samp") || low.contains("grain")) return Engine_Granular;
    return -1;
}

static int parseModSrcFuzzy(const juce::String& s)
{
    auto low = s.toLowerCase().removeCharacters(" _-");
    if (low == "off" || low == "none") return ModSrc_Off;
    if (low.contains("env1")) return ModSrc_Env1;
    if (low.contains("env2")) return ModSrc_Env2;
    if (low.contains("env3")) return ModSrc_Env3;
    if (low.contains("lfo1")) return ModSrc_Lfo1;
    if (low.contains("lfo2")) return ModSrc_Lfo2;
    if (low.contains("lfo3")) return ModSrc_Lfo3;
    if (low.contains("vel"))  return ModSrc_Velocity;
    if (low.contains("mod") || low == "mw") return ModSrc_ModWheel;
    if (low.contains("macro1") || low == "m1") return ModSrc_Macro1;
    if (low.contains("macro2") || low == "m2") return ModSrc_Macro2;
    if (low.contains("macro3") || low == "m3") return ModSrc_Macro3;
    if (low.contains("macro4") || low == "m4") return ModSrc_Macro4;
    if (low.contains("after") || low == "at" || low.contains("press")) return ModSrc_Aftertouch;
    if (low.contains("slide") || low.contains("mpe") || low.contains("timbre")) return ModSrc_Slide;
    return -1;
}

static int parseModDstFuzzy(const juce::String& s)
{
    auto low = s.toLowerCase().removeCharacters(" _-");
    if (low == "none" || low == "off") return ModDst_None;
    if (low.contains("flt2") || low.contains("filter2")) return ModDst_Flt2Cutoff;
    if (low.contains("cut") || low == "filter" || low == "flt") return ModDst_FltCutoff;
    if (low.contains("res")) return ModDst_FltRes;
    if (low.contains("drv") || low.contains("drive")) return ModDst_FltDrive;
    if (low.contains("osca") && low.contains("pos")) return ModDst_OscAWtPos;
    if (low.contains("osca") && low.contains("warp")) return ModDst_OscAWarp;
    if (low.contains("osca") && low.contains("pitch")) return ModDst_OscAPitch;
    if (low.contains("osca") && (low.contains("lvl") || low.contains("level"))) return ModDst_OscALevel;
    if (low.contains("osca") && low.contains("det")) return ModDst_OscADetune;
    if (low.contains("oscb") && low.contains("pos")) return ModDst_OscBWtPos;
    if (low.contains("oscb") && low.contains("warp")) return ModDst_OscBWarp;
    if (low.contains("oscb") && low.contains("pitch")) return ModDst_OscBPitch;
    if (low.contains("oscb") && (low.contains("lvl") || low.contains("level"))) return ModDst_OscBLevel;
    if (low.contains("oscb") && low.contains("det")) return ModDst_OscBDetune;
    if (low.contains("sub")) return ModDst_SubLevel;
    if (low.contains("noise") || low.contains("nz")) return ModDst_NoiseLevel;
    if (low.contains("pan")) return ModDst_MasterPan;
    if (low.contains("rev")) return ModDst_ReverbMix;
    if (low.contains("del")) return ModDst_DelayMix;
    if (low.contains("pitch")) return ModDst_OscAPitch;
    if (low.contains("pos")) return ModDst_OscAWtPos;
    return -1;
}

static int parseFilterModeFuzzy(const juce::String& s)
{
    auto low = s.toLowerCase().removeCharacters(" _-");
    if (low.contains("lp24") || low.contains("lowpass24") || low == "24db") return 1;
    if (low.contains("lp12") || low.contains("lowpass") || low == "lp") return 0;
    if (low.contains("hp24") || low.contains("highpass24")) return 3;
    if (low.contains("hp") || low.contains("highpass")) return 2;
    if (low.contains("bp") || low.contains("band")) return 4;
    if (low.contains("notch")) return 5;
    if (low.contains("comb")) return 6;
    if (low.contains("formant")) return 7;
    return -1;
}

static int parseSynthModelFuzzy(const juce::String& s)
{
    auto low = s.toLowerCase().removeCharacters(" _-");
    if (low.contains("oracle") || low.contains("prophet")) return Model_OracleV;
    if (low.contains("helios") || low.contains("jupiter") || low.contains("jp8")) return Model_Helios8;
    if (low.contains("solstice") || low.contains("cs80")) return Model_Solstice80;
    if (low.contains("aurelia") || low.contains("juno") || low.contains("106") || low.contains("juno60")) return Model_Aurelia106;
    if (low.contains("titanx8") || low.contains("obx8") || low.contains("oberheimx8") || low.contains("cem3320")) return Model_TitanX8;
    if (low.contains("titan") || low.contains("obxa") || low.contains("oberheim")) return Model_TitanXa;
    if (low.contains("grandm") || low.contains("grandmother") || low.contains("grandmodular") || low.contains("905spring")) return Model_GrandM;
    if (low.contains("brute12") || low.contains("polybrute") || low.contains("arturiapoly") || low.contains("morphee") || low.contains("metalizer") || low.contains("steinerparker") || low.contains("fulltouch")) return Model_Brute12;
    if (low.contains("magneom1") || low.contains("ondemagnetique") || low == "om1" || low.contains("om1cassette") || low.contains("cassettesynth") || low.contains("kasetsynth")) return Model_MagneOM1;
    if (low.contains("substation") || low.contains("bassstation") || low.contains("novation") || low.contains("swifty") || low.contains("afxstation") || low.contains("afxmode") || low == "bs2" || low == "bsii") return Model_SubStationII;
    if (low.contains("colossus") || low.contains("system55") || low.contains("moogmodular") || low.contains("modular55") || low.contains("914ffb") || low.contains("960seq")) return Model_Colossus55;
    if (low.contains("monolith") || low.contains("minimoog") || low.contains("moog") || low.contains("modeld")) return Model_MonolithD;
    if (low.contains("patchwerk") || low.contains("2600") || low.contains("arp2600")) return Model_Patchwerk2600;
    if (low.contains("hexa") || low.contains("polysix") || low.contains("poly6") || low.contains("ps6")) return Model_Hexa6;
    if (low.contains("meridian") || low.contains("korgm1") || low == "m1" || low.contains("m1workstation") || low.contains("piano16") || low.contains("organ2")) return Model_MeridianM1;
    if (low.contains("viper") || low.contains("ms20") || low.contains("korg")) return Model_Viper20;
    if (low.contains("acidline") || low.contains("303") || low.contains("tb303")) return Model_Acidline303;
    if (low.contains("pulse101") || low.contains("sh101") || low.contains("101")) return Model_Pulse101;
    if (low.contains("modelv") || low.contains("chimera") || low.contains("vocal")) return Model_ModelV;
    if (low.contains("nomad") || low.contains("odyssey")) return Model_NomadII;
    if (low.contains("vektor") || low.contains("dx7") || low.contains("yamahadx")) return Model_Vektor7;
    if (low.contains("clavier") || low.contains("synclavier") || low.contains("ned")) return Model_ClavierII;
    if (low.contains("pageiix") || low.contains("fairlight") || low.contains("cmi")) return Model_PageIIx;
    if (low.contains("linear50") || low.contains("d50") || low.contains("fantasia") || low.contains("pizzagogo")) return Model_Linear50;
    if (low.contains("virtuoso") || low.contains("vl1") || low.contains("yamahavl") || low.contains("virtualacoustic")) return Model_VirtuosoVL1;
    if (low.contains("cobalt") || low.contains("ppg") || low.contains("wave22") || low.contains("wave2.2") || low.contains("wolfgangpalm")) return Model_Cobalt22;
    if (low.contains("phasez1") || low.contains("cz101") || low.contains("casio")) return Model_PhaseZ1;
    if (low.contains("hypertwin") || low.contains("supergemini") || low.contains("udo")) return Model_HyperTwin;
    if (low.contains("clavinet") || low.contains("hohner") || low == "clav" || low.contains("clavd6") || low.contains("superstition")) return Model_Clav;
    if (low.contains("larus") || low.contains("default")) return Model_LarusDefault;
    return -1;
}

static juce::String resolveParamAlias(const juce::String& rawKey)
{
    juce::String k = rawKey.trim().toLowerCase();
    if (k == "model" || k == "synth" || k == "instrument" || k == "synthmodel") return ParamID::synthModel;
    if (k == "cutoff" || k == "filter_cutoff" || k == "flt1_cutoff") return ParamID::fltCutoff;
    if (k == "resonance" || k == "res" || k == "filter_res" || k == "flt1_res") return ParamID::fltRes;
    if (k == "filter_mode" || k == "flt1_mode") return ParamID::fltMode;
    if (k == "filter_drive" || k == "flt1_drive") return ParamID::fltDrive;
    if (k == "filter_on" || k == "flt1_on") return ParamID::fltOn;
    if (k == "attack" || k == "amp_attack") return ParamID::envAttack(1);
    if (k == "decay" || k == "amp_decay") return ParamID::envDecay(1);
    if (k == "sustain" || k == "amp_sustain") return ParamID::envSustain(1);
    if (k == "release" || k == "amp_release") return ParamID::envRelease(1);
    if (k == "glide" || k == "portamento") return ParamID::glideTime;
    if (k == "vintage" || k == "analog_drift" || k == "drift") return ParamID::vintageDrift;
    if (k == "mpe") return ParamID::mpeEnabled;
    if (k == "unison") return ParamID::oscAUnison;
    if (k == "detune") return ParamID::oscADetune;
    if (k == "reverb_on") return ParamID::fxReverbOn;
    if (k == "reverb_mix") return ParamID::fxReverbMix;
    if (k == "reverb_size") return ParamID::fxReverbSize;
    if (k == "delay_on") return ParamID::fxDelayOn;
    if (k == "delay_mix") return ParamID::fxDelayMix;
    if (k == "chorus_on") return ParamID::fxChorusOn;
    if (k == "chorus_mix") return ParamID::fxChorusMix;
    if (k == "dist_on" || k == "distortion_on") return ParamID::fxDistOn;
    if (k == "dist_drive" || k == "distortion_drive") return ParamID::fxDistDrive;
    if (k == "dist_mix" || k == "distortion_mix") return ParamID::fxDistMix;
    if (k == "vhs_on") return ParamID::fxVhsOn;
    if (k == "ott_on") return ParamID::fxOttOn;
    if (k == "shimmer_on") return ParamID::fxShimmerOn;
    if (k == "pump_on") return ParamID::fxPumpOn;
    return k;
}

static int parseChoiceFuzzy(const juce::AudioParameterChoice& choice, const juce::String& strVal)
{
    // 1. Exact case-insensitive match
    int exact = choice.choices.indexOf(strVal, true);
    if (exact >= 0) return exact;

    // 2. Normalized substring match (handles "WarmTube" vs "Warm Tube", "1/8", "Min9" vs "Minor 9", "SoftFold" vs "Soft Fold", "Tri" vs "Triangle")
    juce::String needle = strVal.toLowerCase().removeCharacters(" _-");
    if (needle.isEmpty()) return -1;
    for (int i = 0; i < choice.choices.size(); ++i)
    {
        juce::String hay = choice.choices[i].toLowerCase().removeCharacters(" _-");
        if (hay == needle || hay.contains(needle) || (hay.length() >= 3 && needle.contains(hay)))
            return i;
    }
    return -1;
}

bool FactoryPresets::applyFromJson(const juce::var& json,
                                   juce::AudioProcessorValueTreeState& apvts,
                                   WavetableBank& bank,
                                   juce::String& outPresetName,
                                   juce::String& outDescription,
                                   bool preserveExistingState)
{
    if (!json.isObject())
        return false;

    outPresetName  = json.getProperty("name", "AI Synth Patch").toString();
    outDescription = json.getProperty("description", "").toString();

    juce::var paramsVar = json.getProperty("params", juce::var());
    const juce::var& paramSource = paramsVar.isObject() ? paramsVar : json;
    auto* obj = paramSource.getDynamicObject();
    if (!obj) return false;

    // In DESIGN NEW mode, start from a clean neutral slate (or explicit basePresetIndex if caller supplied one).
    // In EVOLVE / Quick Polish Chip mode (preserveExistingState=true), apply as clean delta without wiping existing sound!
    if (!preserveExistingState)
    {
        bool appliedBase = false;
        auto baseIdxVar = json.getProperty("basePresetIndex", juce::var());
        if (baseIdxVar.isInt() || baseIdxVar.isInt64())
        {
            int idx = static_cast<int>(baseIdxVar);
            const auto& all = getAll();
            if (idx >= 0 && idx < static_cast<int>(all.size()))
            {
                applyPreset(all[static_cast<size_t>(idx)], apvts, bank);
                appliedBase = true;
            }
        }
        if (!appliedBase)
            resetAllToNeutralDefaults(apvts);
    }

    // Track explicitly provided canonical keys + parsed values so we can auto-enable any module whose knobs AI sculpted!
    std::map<juce::String, float> provided;
    int appliedCount = 0;

    auto setParamDirect = [&](const juce::String& paramId, float rawVal)
    {
        if (auto* p = apvts.getParameter(paramId))
        {
            float norm = p->convertTo0to1(rawVal);
            p->setValueNotifyingHost(juce::jlimit(0.0f, 1.0f, norm));
        }
    };

    // Also honor root-level "synth_model" / "synthModel" / "synth" / "instrument" / "model" if AI put it next to "name"!
    if (auto* rootObj = json.getDynamicObject())
    {
        static const char* kRootSynthKeys[5] = { "synth_model", "synthModel", "synth", "instrument", "model" };
        for (const char* rk : kRootSynthKeys)
        {
            if (rootObj->hasProperty(rk))
            {
                auto v = rootObj->getProperty(rk);
                float smVal = -1.0f;
                if (v.isInt() || v.isInt64() || v.isDouble())
                    smVal = static_cast<float>(static_cast<double>(v));
                else if (v.isString())
                {
                    int parsed = parseSynthModelFuzzy(v.toString());
                    if (parsed >= 0) smVal = static_cast<float>(parsed);
                }
                if (smVal >= 0.0f && smVal < static_cast<float>(Model_Count))
                {
                    setParamDirect(ParamID::synthModel, smVal);
                    provided[ParamID::synthModel] = smVal;
                    break;
                }
            }
        }
    }

    for (const auto& prop : obj->getProperties())
    {
        juce::String id = resolveParamAlias(prop.name.toString());
        if (auto* p = apvts.getParameter(id))
        {
            float rawVal = 0.0f;
            if (prop.value.isBool())
                rawVal = static_cast<bool>(prop.value) ? 1.0f : 0.0f;
            else if (prop.value.isInt() || prop.value.isInt64() || prop.value.isDouble())
                rawVal = static_cast<float>(static_cast<double>(prop.value));
            else if (prop.value.isString())
            {
                juce::String strVal = prop.value.toString().trim();
                if (id == ParamID::synthModel)
                {
                    int sm = parseSynthModelFuzzy(strVal);
                    rawVal = (sm >= 0) ? static_cast<float>(sm) : strVal.getFloatValue();
                }
                else if (id == ParamID::oscAEngine || id == ParamID::oscBEngine)
                {
                    int eng = parseEngineNameFuzzy(strVal);
                    rawVal = (eng >= 0) ? static_cast<float>(eng) : strVal.getFloatValue();
                }
                else if (id.startsWith("mod") && id.endsWith("_src"))
                {
                    int ms = parseModSrcFuzzy(strVal);
                    rawVal = (ms >= 0) ? static_cast<float>(ms) : strVal.getFloatValue();
                }
                else if (id.startsWith("mod") && id.endsWith("_dst"))
                {
                    int md = parseModDstFuzzy(strVal);
                    rawVal = (md >= 0) ? static_cast<float>(md) : strVal.getFloatValue();
                }
                else if (id == ParamID::fltMode || id == ParamID::flt2Mode)
                {
                    int fm = parseFilterModeFuzzy(strVal);
                    rawVal = (fm >= 0) ? static_cast<float>(fm) : strVal.getFloatValue();
                }
                else if (id == ParamID::polyMode)
                {
                    auto low = strVal.toLowerCase();
                    if (low.contains("mono")) rawVal = 1.0f;
                    else if (low.contains("leg")) rawVal = 2.0f;
                    else if (low.contains("poly")) rawVal = 0.0f;
                    else rawVal = strVal.getFloatValue();
                }
                else if (auto* choice = dynamic_cast<juce::AudioParameterChoice*>(p))
                {
                    int idx = parseChoiceFuzzy(*choice, strVal);
                    rawVal = (idx >= 0) ? static_cast<float>(idx) : strVal.getFloatValue();
                }
                else if (dynamic_cast<juce::AudioParameterBool*>(p) != nullptr)
                {
                    auto low = strVal.toLowerCase();
                    rawVal = (low == "true" || low == "on" || low == "yes" || strVal.getFloatValue() >= 0.5f) ? 1.0f : 0.0f;
                }
                else
                {
                    rawVal = strVal.getFloatValue();
                }
            }

            // Safety Guard 1: If AI accidentally output normalized 0..1 for flt_cutoff / flt2_cutoff instead of Hz, convert log-Hz!
            if ((id == ParamID::fltCutoff || id == ParamID::flt2Cutoff) && rawVal > 0.0f && rawVal <= 1.0f)
                rawVal = 20.0f * std::pow(1000.0f, rawVal);

            // Safety Guard 2: Prevent extreme noisy/self-oscillating values on noise/distortion/resonance
            if (id == ParamID::noiseLevel) rawVal = juce::jlimit(0.0f, 0.35f, rawVal);
            if (id == ParamID::fltRes || id == ParamID::flt2Res) rawVal = juce::jlimit(0.0f, 0.85f, rawVal);
            if (id == ParamID::fltDrive || id == ParamID::flt2Drive) rawVal = juce::jlimit(0.0f, 0.65f, rawVal);
            if (id == ParamID::fxDistDrive) rawVal = juce::jlimit(0.0f, 0.70f, rawVal);
            if (id == ParamID::fxDistMix)   rawVal = juce::jlimit(0.0f, 0.65f, rawVal);
            if (id == ParamID::oscALevel || id == ParamID::oscBLevel)
                rawVal = juce::jlimit(0.0f, 0.85f, rawVal);

            float norm = p->convertTo0to1(rawVal);
            p->setValueNotifyingHost(juce::jlimit(0.0f, 1.0f, norm));
            provided[id] = rawVal;
            ++appliedCount;
        }
    }

    // Smart Auto-Activation: If AI sculpted parameters for a module (e.g. Reverb mix, Osc B, Sub, Filter 2, LFO Sync, Arp)
    // WITHOUT explicitly setting its '_on' switch to 0, automatically enable it so the AI's sonic vision is NEVER silently lost!
    auto wasExplicitlyOff = [&](const juce::String& onId) -> bool
    {
        auto it = provided.find(onId);
        return it != provided.end() && it->second < 0.5f;
    };
    auto hasPositive = [&](const juce::String& id, float thresh = 0.02f) -> bool
    {
        auto it = provided.find(id);
        return it != provided.end() && it->second > thresh;
    };
    auto hasAnyKey = [&](const juce::String& id) -> bool
    {
        return provided.find(id) != provided.end();
    };

    if (!wasExplicitlyOff(ParamID::oscBOn) && (hasPositive(ParamID::oscBLevel, 0.05f) || hasAnyKey(ParamID::oscBEngine)))
        setParamDirect(ParamID::oscBOn, 1.0f);
    if (!wasExplicitlyOff(ParamID::subOn) && hasPositive(ParamID::subLevel, 0.05f))
        setParamDirect(ParamID::subOn, 1.0f);
    const int activeSmForAuto = static_cast<int>(std::round(apvts.getRawParameterValue(ParamID::synthModel)->load()));
    if (activeSmForAuto != Model_HyperTwin && activeSmForAuto != Model_PhaseZ1 && activeSmForAuto != Model_Clav && activeSmForAuto != Model_TitanX8 && activeSmForAuto != Model_GrandM && activeSmForAuto != Model_Brute12
        && !wasExplicitlyOff(ParamID::flt2On) && (hasAnyKey(ParamID::flt2Cutoff) || hasAnyKey(ParamID::flt2Mode)))
        setParamDirect(ParamID::flt2On, 1.0f);
    if (!wasExplicitlyOff(ParamID::fxChorusOn) && hasPositive(ParamID::fxChorusMix))
        setParamDirect(ParamID::fxChorusOn, 1.0f);
    if (!wasExplicitlyOff(ParamID::fxDistOn) && (hasPositive(ParamID::fxDistMix) && hasPositive(ParamID::fxDistDrive, 0.05f)))
        setParamDirect(ParamID::fxDistOn, 1.0f);
    if (!wasExplicitlyOff(ParamID::fxPhaserOn) && hasPositive(ParamID::fxPhaserMix))
        setParamDirect(ParamID::fxPhaserOn, 1.0f);
    if (!wasExplicitlyOff(ParamID::fxDelayOn) && hasPositive(ParamID::fxDelayMix))
        setParamDirect(ParamID::fxDelayOn, 1.0f);
    if (!wasExplicitlyOff(ParamID::fxReverbOn) && hasPositive(ParamID::fxReverbMix))
        setParamDirect(ParamID::fxReverbOn, 1.0f);
    if (!wasExplicitlyOff(ParamID::fxVhsOn) && hasPositive(ParamID::fxVhsMix))
        setParamDirect(ParamID::fxVhsOn, 1.0f);
    if (!wasExplicitlyOff(ParamID::fxOttOn) && hasPositive(ParamID::fxOttMix))
        setParamDirect(ParamID::fxOttOn, 1.0f);
    if (!wasExplicitlyOff(ParamID::fxShimmerOn) && hasPositive(ParamID::fxShimmerMix))
        setParamDirect(ParamID::fxShimmerOn, 1.0f);
    if (!wasExplicitlyOff(ParamID::fxPumpOn) && hasPositive(ParamID::fxPumpDepth, 0.05f))
        setParamDirect(ParamID::fxPumpOn, 1.0f);
    if (!wasExplicitlyOff(ParamID::fxEqOn)
        && ((hasAnyKey(ParamID::fxEqLow)  && std::abs(provided[ParamID::fxEqLow])  > 0.3f)
         || (hasAnyKey(ParamID::fxEqMid)  && std::abs(provided[ParamID::fxEqMid])  > 0.3f)
         || (hasAnyKey(ParamID::fxEqHigh) && std::abs(provided[ParamID::fxEqHigh]) > 0.3f)))
        setParamDirect(ParamID::fxEqOn, 1.0f);
    for (int l = 1; l <= 3; ++l)
    {
        if (!wasExplicitlyOff(ParamID::lfoSync(l)) && hasAnyKey(ParamID::lfoSyncDiv(l)))
            setParamDirect(ParamID::lfoSync(l), 1.0f);
    }
    if (!wasExplicitlyOff(ParamID::arpOn) && (hasAnyKey(ParamID::arpMode) || hasAnyKey(ParamID::arpRate)))
        setParamDirect(ParamID::arpOn, 1.0f);

    auto readFloatArr = [&](const juce::String& key) -> std::vector<float>
    {
        std::vector<float> res;
        juce::var arr = json.getProperty(key, juce::var());
        if (arr.isArray())
        {
            for (int i = 0; i < arr.size() && i < 32; ++i)
                res.push_back(juce::jlimit(-1.0f, 1.0f, static_cast<float>(static_cast<double>(arr[i]))));
        }
        return res;
    };

    auto hA0 = readFloatArr("customHarmonicsAStart");
    auto hA1 = readFloatArr("customHarmonicsAEnd");
    if (!hA0.empty())
    {
        bank.setCustomHarmonics(0, hA0, hA1.empty() ? hA0 : hA1, outPresetName + " A");
        const int curSm = static_cast<int>(std::round(apvts.getRawParameterValue(ParamID::synthModel)->load()));
        if (curSm == Model_ClavierII || curSm == Model_PageIIx)
        {
            setParamDirect(ParamID::oscAWt, 7.0f); // Bank 7 = AI Custom 24H/32H!
        }
        else if (!hasAnyKey(ParamID::oscAEngine) || static_cast<int>(std::round(provided[ParamID::oscAEngine])) == Engine_Wavetable)
        {
            setParamDirect(ParamID::oscAEngine, static_cast<float>(Engine_Wavetable));
            setParamDirect(ParamID::oscAWt, 8.0f);
        }
    }

    auto hB0 = readFloatArr("customHarmonicsBStart");
    auto hB1 = readFloatArr("customHarmonicsBEnd");
    if (!hB0.empty())
    {
        bank.setCustomHarmonics(1, hB0, hB1.empty() ? hB0 : hB1, outPresetName + " B");
        if (!wasExplicitlyOff(ParamID::oscBOn)
            && (!hasAnyKey(ParamID::oscBEngine) || static_cast<int>(std::round(provided[ParamID::oscBEngine])) == Engine_Wavetable))
        {
            setParamDirect(ParamID::oscBOn, 1.0f);
            setParamDirect(ParamID::oscBEngine, static_cast<float>(Engine_Wavetable));
            setParamDirect(ParamID::oscBWt, 9.0f);
        }
    }

    // Final safety guarantee: never leave all 4 sound sources muted simultaneously
    auto isParamOn = [&](const char* pid) { auto* v = apvts.getRawParameterValue(pid); return v && v->load() >= 0.5f; };
    if (!isParamOn(ParamID::oscAOn) && !isParamOn(ParamID::oscBOn) && !isParamOn(ParamID::subOn) && !isParamOn(ParamID::noiseOn))
        setParamDirect(ParamID::oscAOn, 1.0f);

    return appliedCount > 0;
}

} // namespace larus
