#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <array>
#include <vector>

namespace larus
{

namespace ParamID
{
    inline constexpr const char* masterGain     = "master_gain";
    inline constexpr const char* polyMode       = "poly_mode";
    inline constexpr const char* glideTime      = "glide_time";
    inline constexpr const char* vintageDrift   = "vintage_drift";
    inline constexpr const char* pbRange        = "pb_range";
    inline constexpr const char* mpeEnabled     = "mpe_enabled";
    inline constexpr const char* synthModel     = "synth_model";

    // Oscillator A
    inline constexpr const char* oscAOn         = "osca_on";
    inline constexpr const char* oscAEngine     = "osca_engine";
    inline constexpr const char* oscAWt         = "osca_wt";
    inline constexpr const char* oscAWtPos      = "osca_wt_pos";
    inline constexpr const char* oscAUnison     = "osca_unison";
    inline constexpr const char* oscAUnisonMode = "osca_unison_mode";
    inline constexpr const char* oscADetune     = "osca_detune";
    inline constexpr const char* oscABlend      = "osca_blend";
    inline constexpr const char* oscAWidth      = "osca_width";
    inline constexpr const char* oscAWarpMode   = "osca_warp_mode";
    inline constexpr const char* oscAWarpAmt    = "osca_warp_amt";
    inline constexpr const char* oscAOct        = "osca_oct";
    inline constexpr const char* oscASemi       = "osca_semi";
    inline constexpr const char* oscAFine       = "osca_fine";
    inline constexpr const char* oscALevel      = "osca_level";
    inline constexpr const char* oscAPan        = "osca_pan";
    inline constexpr const char* oscARandPhase  = "osca_rand_phase";

    // Oscillator B
    inline constexpr const char* oscBOn         = "oscb_on";
    inline constexpr const char* oscBEngine     = "oscb_engine";
    inline constexpr const char* oscBWt         = "oscb_wt";
    inline constexpr const char* oscBWtPos      = "oscb_wt_pos";
    inline constexpr const char* oscBUnison     = "oscb_unison";
    inline constexpr const char* oscBUnisonMode = "oscb_unison_mode";
    inline constexpr const char* oscBDetune     = "oscb_detune";
    inline constexpr const char* oscBBlend      = "oscb_blend";
    inline constexpr const char* oscBWidth      = "oscb_width";
    inline constexpr const char* oscBWarpMode   = "oscb_warp_mode";
    inline constexpr const char* oscBWarpAmt    = "oscb_warp_amt";
    inline constexpr const char* oscBOct        = "oscb_oct";
    inline constexpr const char* oscBSemi       = "oscb_semi";
    inline constexpr const char* oscBFine       = "oscb_fine";
    inline constexpr const char* oscBLevel      = "oscb_level";
    inline constexpr const char* oscBPan        = "oscb_pan";
    inline constexpr const char* oscBRandPhase  = "oscb_rand_phase";

    // Sub & Noise
    inline constexpr const char* subOn          = "sub_on";
    inline constexpr const char* subShape       = "sub_shape";
    inline constexpr const char* subOct         = "sub_oct";
    inline constexpr const char* subLevel       = "sub_level";
    inline constexpr const char* subDirect      = "sub_direct";

    inline constexpr const char* noiseOn        = "noise_on";
    inline constexpr const char* noiseType      = "noise_type";
    inline constexpr const char* noiseLevel     = "noise_level";
    inline constexpr const char* noisePitch     = "noise_pitch";

    // Filter 1
    inline constexpr const char* fltOn          = "flt_on";
    inline constexpr const char* fltMode        = "flt_mode";
    inline constexpr const char* fltCutoff      = "flt_cutoff";
    inline constexpr const char* fltRes         = "flt_res";
    inline constexpr const char* fltDrive       = "flt_drive";
    inline constexpr const char* fltFat         = "flt_fat";
    inline constexpr const char* fltKeytrack    = "flt_keytrack";
    inline constexpr const char* fltMix         = "flt_mix";
    inline constexpr const char* fltRouteA      = "flt_route_a";
    inline constexpr const char* fltRouteB      = "flt_route_b";
    inline constexpr const char* fltRouteSub    = "flt_route_sub";
    inline constexpr const char* fltRouteNoise  = "flt_route_noise";

    // Filter 2 (Dual Serial / Parallel Filter)
    inline constexpr const char* flt2On         = "flt2_on";
    inline constexpr const char* flt2Mode       = "flt2_mode";
    inline constexpr const char* flt2Cutoff     = "flt2_cutoff";
    inline constexpr const char* flt2Res        = "flt2_res";
    inline constexpr const char* flt2Drive      = "flt2_drive";
    inline constexpr const char* flt2Mix        = "flt2_mix";
    inline constexpr const char* flt2Parallel   = "flt2_parallel";

    // Envelopes 1..3
    inline juce::String envAttack(int idx)  { return "env" + juce::String(idx) + "_attack"; }
    inline juce::String envDecay(int idx)   { return "env" + juce::String(idx) + "_decay"; }
    inline juce::String envSustain(int idx) { return "env" + juce::String(idx) + "_sustain"; }
    inline juce::String envRelease(int idx) { return "env" + juce::String(idx) + "_release"; }

    // LFOs 1..3
    inline juce::String lfoShape(int idx)   { return "lfo" + juce::String(idx) + "_shape"; }
    inline juce::String lfoRate(int idx)    { return "lfo" + juce::String(idx) + "_rate"; }
    inline juce::String lfoSync(int idx)    { return "lfo" + juce::String(idx) + "_sync"; }
    inline juce::String lfoSyncDiv(int idx) { return "lfo" + juce::String(idx) + "_sync_div"; }
    inline juce::String lfoMode(int idx)    { return "lfo" + juce::String(idx) + "_mode"; }

    // Macros 1..4
    inline juce::String macro(int idx)      { return "macro" + juce::String(idx); }

    // Mod Matrix 1..8
    inline juce::String modSrc(int idx)     { return "mod" + juce::String(idx) + "_src"; }
    inline juce::String modDst(int idx)     { return "mod" + juce::String(idx) + "_dst"; }
    inline juce::String modAmt(int idx)     { return "mod" + juce::String(idx) + "_amt"; }

    // Arpeggiator & Chord / Scale Lock
    inline constexpr const char* arpOn          = "arp_on";
    inline constexpr const char* arpMode        = "arp_mode";
    inline constexpr const char* arpRate        = "arp_rate";
    inline constexpr const char* arpOctaves     = "arp_octaves";
    inline constexpr const char* arpGate        = "arp_gate";
    inline constexpr const char* arpSwing       = "arp_swing";
    inline constexpr const char* chordMode      = "chord_mode";
    inline constexpr const char* chordStrum     = "chord_strum";
    inline constexpr const char* arpHumanize    = "arp_humanize";
    inline constexpr const char* scaleLock      = "scale_lock";
    inline constexpr const char* scaleRoot      = "scale_root";

    // FX Rack (8 Studio Pedals!)
    inline constexpr const char* fxChorusOn     = "fx_chorus_on";
    inline constexpr const char* fxChorusRate   = "fx_chorus_rate";
    inline constexpr const char* fxChorusDepth  = "fx_chorus_depth";
    inline constexpr const char* fxChorusMix    = "fx_chorus_mix";

    inline constexpr const char* fxDistOn       = "fx_dist_on";
    inline constexpr const char* fxDistType     = "fx_dist_type";
    inline constexpr const char* fxDistDrive    = "fx_dist_drive";
    inline constexpr const char* fxDistMix      = "fx_dist_mix";

    inline constexpr const char* fxPhaserOn     = "fx_phaser_on";
    inline constexpr const char* fxPhaserRate   = "fx_phaser_rate";
    inline constexpr const char* fxPhaserDepth  = "fx_phaser_depth";
    inline constexpr const char* fxPhaserFb     = "fx_phaser_fb";
    inline constexpr const char* fxPhaserMix    = "fx_phaser_mix";

    inline constexpr const char* fxDelayOn      = "fx_delay_on";
    inline constexpr const char* fxDelayTimeL   = "fx_delay_time_l";
    inline constexpr const char* fxDelayTimeR   = "fx_delay_time_r";
    inline constexpr const char* fxDelayFb      = "fx_delay_fb";
    inline constexpr const char* fxDelayTone    = "fx_delay_tone";
    inline constexpr const char* fxDelayMix     = "fx_delay_mix";

    inline constexpr const char* fxReverbOn     = "fx_reverb_on";
    inline constexpr const char* fxReverbSize   = "fx_reverb_size";
    inline constexpr const char* fxReverbDamp   = "fx_reverb_damp";
    inline constexpr const char* fxReverbWidth  = "fx_reverb_width";
    inline constexpr const char* fxReverbMix    = "fx_reverb_mix";

    inline constexpr const char* fxEqOn         = "fx_eq_on";
    inline constexpr const char* fxEqLow        = "fx_eq_low";
    inline constexpr const char* fxEqMid        = "fx_eq_mid";
    inline constexpr const char* fxEqHigh       = "fx_eq_high";

    // NEW: VHS Tape Machine (Wow, Flutter, Age/Warmth)
    inline constexpr const char* fxVhsOn        = "fx_vhs_on";
    inline constexpr const char* fxVhsWow       = "fx_vhs_wow";
    inline constexpr const char* fxVhsFlutter   = "fx_vhs_flutter";
    inline constexpr const char* fxVhsAge       = "fx_vhs_age";
    inline constexpr const char* fxVhsMix       = "fx_vhs_mix";

    // NEW: OTT 3-Band Multiband Compressor
    inline constexpr const char* fxOttOn        = "fx_ott_on";
    inline constexpr const char* fxOttDepth     = "fx_ott_depth";
    inline constexpr const char* fxOttTime      = "fx_ott_time";
    inline constexpr const char* fxOttMix       = "fx_ott_mix";

    // NEW v3.0: Shimmer Reverb (+1 Oct Crystalline Diffusion) & Tempo-Synced Sidechain Pump
    inline constexpr const char* fxShimmerOn    = "fx_shimmer_on";
    inline constexpr const char* fxShimmerAmt   = "fx_shimmer_amt";
    inline constexpr const char* fxShimmerTone  = "fx_shimmer_tone";
    inline constexpr const char* fxShimmerMix   = "fx_shimmer_mix";

    inline constexpr const char* fxPumpOn       = "fx_pump_on";
    inline constexpr const char* fxPumpDepth    = "fx_pump_depth";
    inline constexpr const char* fxPumpRate     = "fx_pump_rate";
    inline constexpr const char* fxPumpShape    = "fx_pump_shape";
}

enum SynthModelId
{
    Model_LarusDefault = 0, // Flagship 6-Engine Hybrid Synthesizer
    Model_OracleV,          // Classic 5-Voice Poly Analog (Prophet-5 inspired)
    Model_Helios8,          // Classic 8-Voice Japanese Poly (Jupiter-8 inspired)
    Model_Solstice80,       // Expressive Poly Brass & Ribbon Console (CS-80 inspired)
    Model_Aurelia106,       // DCO + BBD Chorus Analog Poly (Juno-60 / 106 inspired)
    Model_TitanXa,          // Wide Poly Brass Analog (OB-Xa inspired)
    Model_MonolithD,        // 3-Osc Ladder Mono Bass/Lead (Minimoog Model D inspired)
    Model_Patchwerk2600,    // Semi-Modular Studio Console (ARP 2600 inspired)
    Model_Viper20,          // Dual Peak Filter Semi-Modular Mono (MS-20 inspired)
    Model_Acidline303,      // Silver Acid Bassline Machine (TB-303 inspired)
    Model_Pulse101,         // Snappy Sub-Osc Mono Synth (SH-101 inspired)
    Model_ModelV,           // CHIMERA Physical Airway Vocal & Singing Synth (MIT Rust Core)
    Model_NomadII,          // Duophonic Analog Lead & S&H Synth (ARP Odyssey Mk3 inspired)
    Model_Vektor7,          // 6-Operator Digital FM Synthesizer (Yamaha DX7 inspired)
    Model_ClavierII,        // 24-Harmonic Additive + FM Partial Timbre Synth (Synclavier II inspired)
    Model_Hexa6,            // 6-Voice SSM2044 Analog Poly + MN3004 BBD Ensemble (Korg Polysix inspired)
    Model_PageIIx,          // 8-Voice 8-Bit Variable-Rate Sampler + 32H Time-Spectral CRT Synth (Fairlight CMI IIx inspired)
    Model_Linear50,         // 8-Voice Linear Arithmetic PCM+Synth+RingMod Workstation (Roland D-50 inspired)
    Model_MeridianM1,       // 16-Voice AI Synthesis PCM Music Workstation (Korg M1 inspired)
    Model_VirtuosoVL1,      // Virtual Acoustic Physical-Modeling Waveguide Synth (Yamaha VL1 inspired)
    Model_Colossus55,       // 1973 Modular System 55: 921A/B VCO Bank, CP3A Mixer, 904A/B/C Coupler, 914 12-Band FFB & 960 Seq (Moog System 55 inspired)
    Model_Cobalt22,         // 1982 German Cobalt-Blue Hybrid 8-Bit 64-Wave Wavetable + Analog SSM2044 24dB LPF Synth (PPG Wave 2.2 inspired)
    Model_PhaseZ1,          // 1984 Japanese Phase Distortion Digital Synthesizer: 8 PD Waves, Dual-Wave Alt, DCW/DCA/DCO Env, 4-Mode Dual Line, Ring/Noise Mod (Casio CZ-101 inspired)
    Model_HyperTwin,        // Modern 20-Voice Dual-Layer Binaural FPGA Super-Wave + Dual SSI2144 Analog-Hybrid Synthesizer (UDO Super Gemini inspired)
    Model_Clav,             // 1971 Electro-Mechanical Clavinet D6 Physical-Modeling Waveguide String + Dual Pickup A/B/C/D + 4-Rocker EQ + Yarn Mute + Mu-Tron III Auto-Wah
    Model_TitanX8,          // 2022 Modern 8-Voice Flagship Analog Poly: Discrete OB-X SEM 12dB (LP/HP/BP/Notch) + OB-Xa/8 CEM3320 (12/24dB) + X-Mod + Vintage + Bi-Timbral Double/Split (Oberheim OB-X8 inspired)
    Model_GrandM,           // 2018 Modern Semi-Modular Analog Synthesizer: Minimoog/921B Dual VCO + Audio-Rate Mod + CP3 Asymmetric Mixer + 904A 24dB Ladder + 911 ADSR + 905 Accutronics Spring Reverb (Moog Grandmother inspired)
    Model_Brute12,          // 2024 Modern 12-Voice Flagship Analog Morphing Synth: Dual Brute VCO + Metalizer + Steiner-Parker 12dB + 24dB Ladder + Brute Factor + Morph A/B + 3D Morphee + FullTouch MPE (Arturia PolyBrute 12 inspired)
    Model_MagneOM1,         // 2023 Experimental Cassette Tape Synthesizer: 8 Authentic Varispeed Sound Tapes + DC Capstan Motor Inertia + Wow/Flutter + Built-In AM/FM Radio + 2x-OS Ferric Oxide Head + FSVC Pad & 8" Pitch Ribbon (Onde Magnetique OM-1 Aluminum inspired)
    Model_SubStationII,     // Modern Analog Mono/Paraphonic Synth (Swifty Edition): Dual Analog DCO + Sync + Sub Osc + Ring Mod + Dual Classic (12/24dB LP/BP/HP) & Acid 24dB Diode Filter + Pre-Filter Overdrive + Post-Filter Distortion + Osc Filter Mod + AFX Mode (Novation Bass Station II Swifty Edition inspired)
    Model_PutneyVCS3,       // 1969 Iconic British Matrix Modular Synth: 3 Classic EMS VCOs (Sine/Saw/Sqr/Tri + LFO Osc 3) + 4-Quadrant Ring Mod + Colored Noise + 2x-OS ZDF EMS 18dB/24dB Diode-Ladder Filter/Oscillator + Cyclic Trapezoid Envelope Shaper + 16x16 Pin Matrix + 2-Axis Joystick + VC Spring Reverb (EMS VCS 3 "The Putney" inspired)
    Model_ChromaPlane,      // Experimental Analog Electromagnetic Synthesizer: 10 Continuously-Running Square-Wave Electromagnetic Coil Fields + Aluminum Eddy-Current & Inductive Pickup Physics + Dual 3D Handheld Pickups + +25dB Preamp + 250ms Envelope Follower + 2x-OS ZDF 4-Pole Self-Modulating LPF + PT2399 Lo-Fi VC Delay + Feedback/RFI EXT Field (KOMA Elektronik & Passepartout Duo Chromaplane inspired)
    Model_NordicLead,       // 1995/1996 Iconic Swedish Virtual Analog Synthesizer (Software v2.x): Dual Band-Limited VA Oscillators (Tri/Saw/Var-PW Pulse + Noise w/ Colour) + Deep Linear FM (Osc2->Osc1) + Hard Sync + 5-Mode ZDF Filter (LP12/LP24/HP24/BP24/Notch+LP12) + Bipolar AD Mod Env + Dual LFO/Arp/Echo + Auto-Stereo Unison + Velocity/Wheel Morph + Wooden Pitch Stick (Clavia Nord Lead 1996 inspired)
    Model_Subharmonix,      // 2020 Semi-Modular Analog Polyrhythmic Synthesizer (Moog Subharmonicon inspired): 2 Analog VCOs + 4 Mixtur-Trautonium Subharmonic Oscillators (/1..16) + Audio-Rate Sub1->PWM + CP3 Mixer + 24dB Self-Oscillating Moog Ladder Filter + Dual Non-Interruptible-Attack AD EGs + Dual 4-Step Quantized Sequencers (OFF/12-ET/8-ET/12-JI/8-JI, +/-1/2/5 Oct) + 4 Schillinger/Rhythmicon Polyrhythm Generators (OR/XOR) + 32-Point Patchbay
    Model_MelloMicro,       // Modern Swedish Compact Digital Master-Tape Keyboard (Mellotron M4000D Micro inspired): Dual-Bank A/B 24-Bit First-Generation Mellotron (MkI/MkII/M300/M400) & Chamberlin Tape Engine (16 Iconic Tape Voices), Seamless A/MIX/B Crossfade, +/-7st Varispeed Pitch, 1x / 1/2x / 1/4x Half-Speed Playback, M400/MkII/Chamberlin Character, Passive Analog Tone, Capstan Flutter, 8-Second Non-Looping Tape Strip & Dual Color TFT Displays
    Model_MatrixII,         // Modern Baltic Analog Matrix Modular Synthesizer (16x16 3-Level Attenuated Digitally-Controlled Analog Patch Matrix): Dual Stable VCOs (Osc1 Pulse+Sine/Sharkfin, Osc2 Pulse+Saw/Dual-SuperSaw + Hard Sync), Osc3 Audio/LFO + Random S&H/Bitcrush, Zener Colored Noise, 2x-OS ZDF Serial HPF+LPF Self-Oscillating Multimode Filter, 4-Quadrant Ring Modulator (6-Way Source B), Looping Trapezoid EG/VCA, Built-In Tape/BBD Delay & Drone-Looping Reverb, Dual Output VCAs w/ Input-2 Invert Stereo Autopan, Output Tilt EQ, Analog Scope Meter & Interactive 2-Axis Joystick
    Model_Cosmograph,       // Experimental Microtonal Multi-Expressive Phase-Distortion & West-Coast Wavefolding Synthesizer: 5-Osc Core (Sine->Size/Tilt/Fold + 2 Harmonic Alias/Poly Voices w/ F1/F2 Intervals + Sub Osc + 0.001Hz-3kHz Complex Modulator targeting AM/FM/Size/Tilt/Fold/Mix), LP/HP/BP Dynamic LPG Filter, Complex LFO, 8 Microtonal Scales, Interactive 12-Plate Stainless Touch Keyboard, Karplus-Strong / Synced Stereo Morphing Delay (DeltaT/Regen/Shift), 6-Mode Diffuse Reverb (Normal/Bliss/Ducked/Gated/Dark/Space) & Dual-Reel Frippertronics Tape Looper
    Model_Leviathan8,       // Modern 8-Voice Advanced Wavemorphing Synthesizer: Dual 8-Slot WaveScan Oscillators + Osc 3 + BitRedux + 8 Signature Mutant Processors (FM-Lin / WavStack 5-Copy / OSC Sync w/ Hann Window / PW-Orig / PW-Sqeez / PW-Warp / Harmonic / PhazDiff) + Ring Mod & Colored Noise + Dual Series/Parallel Filters (Filter 1: 8 Models incl. Compensated/Uncompensated Ladder, MS20 LP/HP, LPG, 8-Pole, Vowel Formant; Filter 2: SEM 12dB Continuous Morph LP-BP/Notch-HP) + Analog Feel & Warm Mode + 8-Encoder OLED Macro Strip + 4-Octave Expressive Ribbon Controller
    Model_OpBoxII,          // Modern 16-Voice Multi-Machine Digital FM Synthesizer: 4 Swappable SYN Machines (FM Tone 4-Op 8-Algo w/ Bipolar HARM & X/Y Mix, FM Drum w/ Pitch Sweep & Wavefolder, Wavetone Dual PD/Ring/Sync, Swarmer 1+6 Detuned Animated Super-Cluster) + 6 Filter Machines (Multi-Mode, Lowpass 4, Legacy LP/HP, Comb-, Comb+, Equalizer) + Base-Width Filter + Per-Voice Pre/Post Overdrive, Bit Reduction & SRR + 3 Assignable LFOs + Panoramic Chorus, Saturator Delay & Supervoid Reverb
    Model_Slap,             // Lowline (LL-4): Real-Time Physical Modeling Electric Bass Synthesizer (28-Mode Coupled FTM + Dual Pickups + 1980s Macro Fretboard CRT)
    Model_Bratty,           // Bratty (BR-1): Modern Physical Modeling Brass & Woodwind Synthesizer (12 Acoustic Instruments: Trumpet, Flugelhorn, Trombone, French Horn, Tuba, Brass Section, Alto/Tenor Sax, Clarinet, Oboe, Flute, Piccolo + 3D OLED Display)
    Model_Count
};

inline juce::StringArray getSynthModelNames()
{
    return {
        "Larus Default",
        "Oracle V",
        "Helios 8",
        "Solstice 80",
        "Aurelia 106",
        "Titan Xa",
        "Monolith D",
        "Patchwerk 2600",
        "Viper 20",
        "Acidline 303",
        "Pulse 101",
        "Model V",
        "Nomad II",
        "Vektor 7",
        "Clavier II",
        "Hexa 6",
        "Page IIx",
        "Linear 50",
        "Meridian M1",
        "Virtuoso VL1",
        "Colossus 55",
        "Cobalt 2.2",
        "Phase Z1",
        "Hyper Twin",
        "Clav",
        "Titan X8",
        "Grand M",
        "Brute 12",
        "Magne OM-1",
        "Sub Station II",
        "Putney VCS3",
        "Chroma Plane",
        "Nordic Lead",
        "Subharmonix",
        "Velotron D4",
        "Matrix II",
        "Cosmograph",
        "Leviathan 8",
        "OpBox II",
        "Lowline",
        "Bratty"
    };
}

enum OscEngineType
{
    Engine_Analog = 0,
    Engine_Wavetable,
    Engine_FM,
    Engine_Physical,
    Engine_Additive,
    Engine_Granular
};

inline juce::StringArray getOscEngineNames()
{
    return { "Analog VA", "Wavetable", "FM Synth", "Physical Pluck", "Additive / Organ", "Granular Sampler" };
}

inline juce::StringArray getWavetableNames()
{
    return {
        "Basic / Ratio 1:1",
        "Analog / Ratio 2:1",
        "SuperSaw / Ratio 3:1",
        "FM Bell / Ratio 3.5:1",
        "Formant / Ratio 1.41",
        "Reese / Ratio 0.5:1",
        "Chiptune / Ratio 4:1",
        "Glass / Ratio 7:1",
        "AI Custom A",
        "AI Custom B"
    };
}

inline juce::StringArray getWarpModeNames()
{
    return { "Off", "Sync", "Bend+", "Bend-", "PWM", "Cross FM", "Soft Fold", "Mirror" };
}

inline juce::StringArray getSubShapeNames()
{
    return { "Sine", "Triangle", "Saw", "Square" };
}

inline juce::StringArray getNoiseTypeNames()
{
    return { "White", "Pink", "Tape Hiss", "Vinyl", "Airy Shimmer" };
}

inline juce::StringArray getFilterModeNames()
{
    return { "LP 12dB", "LP 24dB", "HP 12dB", "HP 24dB", "BP 12dB", "Notch", "Comb", "Formant" };
}

inline juce::StringArray getLfoShapeNames()
{
    return { "Sine", "Triangle", "Saw Up", "Saw Down", "Square", "S&H", "Pluck", "Synthwave Pump", "Custom Draw (MSEG)" };
}

inline juce::StringArray getLfoSyncDivNames()
{
    return { "4/1", "2/1", "1/1", "1/2", "1/4", "1/8", "1/16", "1/4T", "1/8T", "1/8D" };
}

inline juce::StringArray getLfoModeNames()
{
    return { "Free", "Trig", "Env" };
}

inline juce::StringArray getPolyModeNames()
{
    return { "Poly", "Mono", "Legato" };
}

inline juce::StringArray getPbRangeNames()
{
    return { "+/-2 st", "+/-7 st", "+/-12 st", "+/-24 st", "+/-48 st" };
}

inline juce::StringArray getUnisonModeNames()
{
    return { "Detune", "Octave", "5th", "Power", "Minor", "Major" };
}

inline juce::StringArray getPumpRateNames()
{
    return { "1/4", "1/8", "1/16", "1/2" };
}

inline juce::StringArray getDistTypeNames()
{
    return { "Neural Tube (RTN)", "Tape (Airwindows)", "Soft Clip", "Lo-Fi Crush" };
}

inline juce::StringArray getArpModeNames()
{
    return { "Up", "Down", "Up-Down", "Random", "Chord", "Step Seq" };
}

inline juce::StringArray getArpRateNames()
{
    return { "1/4", "1/8", "1/16", "1/8T", "1/16T", "1/32" };
}

inline juce::StringArray getChordModeNames()
{
    return { "Off", "Power 5th", "Minor", "Major", "Minor 7", "Major 7", "Minor 9", "Sus2", "Synthwave Oct+5" };
}

inline juce::StringArray getScaleLockNames()
{
    return { "Off", "Minor (Aeolian)", "Major", "Dorian", "Phrygian", "Pentatonic Min", "Harmonic Min" };
}

inline juce::StringArray getNoteRootNames()
{
    return { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
}

inline juce::StringArray getModSourceNames()
{
    return {
        "Off",
        "ENV 1", "ENV 2", "ENV 3",
        "LFO 1", "LFO 2", "LFO 3",
        "Velocity", "ModWheel",
        "Macro 1", "Macro 2", "Macro 3", "Macro 4",
        "Aftertouch", "MPE Slide"
    };
}

inline juce::StringArray getModDestNames()
{
    return {
        "None",
        "Osc A Pos/Idx", "Osc A Warp", "Osc A Pitch", "Osc A Level", "Osc A Detune",
        "Osc B Pos/Idx", "Osc B Warp", "Osc B Pitch", "Osc B Level", "Osc B Detune",
        "Filter Cutoff", "Filter Res", "Filter Drive",
        "Sub Level", "Noise Level",
        "Master Pan", "Reverb Mix", "Delay Mix", "Filter 2 Cutoff"
    };
}

enum ModSource
{
    ModSrc_Off = 0,
    ModSrc_Env1, ModSrc_Env2, ModSrc_Env3,
    ModSrc_Lfo1, ModSrc_Lfo2, ModSrc_Lfo3,
    ModSrc_Velocity, ModSrc_ModWheel,
    ModSrc_Macro1, ModSrc_Macro2, ModSrc_Macro3, ModSrc_Macro4,
    ModSrc_Aftertouch,
    ModSrc_Slide
};

enum ModDest
{
    ModDst_None = 0,
    ModDst_OscAWtPos, ModDst_OscAWarp, ModDst_OscAPitch, ModDst_OscALevel, ModDst_OscADetune,
    ModDst_OscBWtPos, ModDst_OscBWarp, ModDst_OscBPitch, ModDst_OscBLevel, ModDst_OscBDetune,
    ModDst_FltCutoff, ModDst_FltRes, ModDst_FltDrive,
    ModDst_SubLevel, ModDst_NoiseLevel,
    ModDst_MasterPan, ModDst_ReverbMix, ModDst_DelayMix,
    ModDst_Flt2Cutoff,
    ModDst_Count
};

// Map parameter ID -> ModDest for Drag & Drop modulation!
inline int paramIdToModDest(const juce::String& id)
{
    if (id == ParamID::oscAWtPos)   return ModDst_OscAWtPos;
    if (id == ParamID::oscAWarpAmt) return ModDst_OscAWarp;
    if (id == ParamID::oscALevel)   return ModDst_OscALevel;
    if (id == ParamID::oscADetune)  return ModDst_OscADetune;
    if (id == ParamID::oscBWtPos)   return ModDst_OscBWtPos;
    if (id == ParamID::oscBWarpAmt) return ModDst_OscBWarp;
    if (id == ParamID::oscBLevel)   return ModDst_OscBLevel;
    if (id == ParamID::oscBDetune)  return ModDst_OscBDetune;
    if (id == ParamID::fltCutoff)   return ModDst_FltCutoff;
    if (id == ParamID::fltRes)      return ModDst_FltRes;
    if (id == ParamID::fltDrive)    return ModDst_FltDrive;
    if (id == ParamID::flt2Cutoff)  return ModDst_Flt2Cutoff;
    if (id == ParamID::subLevel)    return ModDst_SubLevel;
    if (id == ParamID::noiseLevel)  return ModDst_NoiseLevel;
    if (id == ParamID::fxReverbMix) return ModDst_ReverbMix;
    if (id == ParamID::fxDelayMix)  return ModDst_DelayMix;
    return ModDst_None;
}

inline juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> p;

    auto addFloat = [&](const juce::String& id, const juce::String& name,
                        float minV, float maxV, float defV, float skew = 1.0f)
    {
        juce::NormalisableRange<float> range(minV, maxV, 0.0f, skew);
        p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID(id, 1), name, range, defV));
    };

    auto addInt = [&](const juce::String& id, const juce::String& name, int minV, int maxV, int defV)
    {
        p.push_back(std::make_unique<juce::AudioParameterInt>(juce::ParameterID(id, 1), name, minV, maxV, defV));
    };

    auto addBool = [&](const juce::String& id, const juce::String& name, bool defV)
    {
        p.push_back(std::make_unique<juce::AudioParameterBool>(juce::ParameterID(id, 1), name, defV));
    };

    auto addChoice = [&](const juce::String& id, const juce::String& name, const juce::StringArray& choices, int defIdx)
    {
        p.push_back(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID(id, 1), name, choices, defIdx));
    };

    // Master & Voicing
    addFloat (ParamID::masterGain,   "Master Gain",   0.0f, 1.0f, 0.75f);
    addChoice(ParamID::polyMode,     "Poly Mode",     getPolyModeNames(), 0);
    addFloat (ParamID::glideTime,    "Glide",         0.0f, 1.0f, 0.0f, 0.4f);
    addFloat (ParamID::vintageDrift, "Vintage Drift", 0.0f, 1.0f, 0.0f);
    addChoice(ParamID::pbRange,      "Pitch Bend",    getPbRangeNames(), 0);
    addBool  (ParamID::mpeEnabled,   "MPE Mode",      false);
    addChoice(ParamID::synthModel,   "Synth Model",   getSynthModelNames(), 0);

    // Oscillator A
    addBool  (ParamID::oscAOn,         "Osc A On",        true);
    addChoice(ParamID::oscAEngine,     "Osc A Engine",    getOscEngineNames(), 0);
    addChoice(ParamID::oscAWt,         "Osc A Bank",      getWavetableNames(), 0);
    addFloat (ParamID::oscAWtPos,      "Osc A Pos/Idx",   0.0f, 1.0f, 0.50f);
    addInt   (ParamID::oscAUnison,     "Osc A Unison",    1, 8, 1);
    addChoice(ParamID::oscAUnisonMode, "Osc A Uni Mode",  getUnisonModeNames(), 0);
    addFloat (ParamID::oscADetune,   "Osc A Detune",    0.0f, 1.0f, 0.15f);
    addFloat (ParamID::oscABlend,    "Osc A Blend",     0.0f, 1.0f, 0.70f);
    addFloat (ParamID::oscAWidth,    "Osc A Width",     0.0f, 1.0f, 0.75f);
    addChoice(ParamID::oscAWarpMode, "Osc A Warp Mode", getWarpModeNames(), 0);
    addFloat (ParamID::oscAWarpAmt,  "Osc A Warp Amt",  0.0f, 1.0f, 0.0f);
    addInt   (ParamID::oscAOct,      "Osc A Octave",    -3, 3, 0);
    addInt   (ParamID::oscASemi,     "Osc A Semi",      -12, 12, 0);
    addFloat (ParamID::oscAFine,     "Osc A Fine",      -100.0f, 100.0f, 0.0f);
    addFloat (ParamID::oscALevel,    "Osc A Level",     0.0f, 1.0f, 0.70f);
    addFloat (ParamID::oscAPan,      "Osc A Pan",       -1.0f, 1.0f, 0.0f);
    addFloat (ParamID::oscARandPhase,"Osc A Rand Phase",0.0f, 1.0f, 0.25f);

    // Oscillator B
    addBool  (ParamID::oscBOn,       "Osc B On",        false);
    addChoice(ParamID::oscBEngine,   "Osc B Engine",    getOscEngineNames(), 1);
    addChoice(ParamID::oscBWt,       "Osc B Bank",      getWavetableNames(), 1);
    addFloat (ParamID::oscBWtPos,    "Osc B Pos/Idx",   0.0f, 1.0f, 0.35f);
    addInt   (ParamID::oscBUnison,     "Osc B Unison",    1, 8, 1);
    addChoice(ParamID::oscBUnisonMode, "Osc B Uni Mode",  getUnisonModeNames(), 0);
    addFloat (ParamID::oscBDetune,   "Osc B Detune",    0.0f, 1.0f, 0.15f);
    addFloat (ParamID::oscBBlend,    "Osc B Blend",     0.0f, 1.0f, 0.70f);
    addFloat (ParamID::oscBWidth,    "Osc B Width",     0.0f, 1.0f, 0.75f);
    addChoice(ParamID::oscBWarpMode, "Osc B Warp Mode", getWarpModeNames(), 0);
    addFloat (ParamID::oscBWarpAmt,  "Osc B Warp Amt",  0.0f, 1.0f, 0.0f);
    addInt   (ParamID::oscBOct,      "Osc B Octave",    -3, 3, 0);
    addInt   (ParamID::oscBSemi,     "Osc B Semi",      -12, 12, 0);
    addFloat (ParamID::oscBFine,     "Osc B Fine",      -100.0f, 100.0f, 0.0f);
    addFloat (ParamID::oscBLevel,    "Osc B Level",     0.0f, 1.0f, 0.50f);
    addFloat (ParamID::oscBPan,      "Osc B Pan",       -1.0f, 1.0f, 0.0f);
    addFloat (ParamID::oscBRandPhase,"Osc B Rand Phase",0.0f, 1.0f, 0.25f);

    // Sub & Noise
    addBool  (ParamID::subOn,      "Sub On",      false);
    addChoice(ParamID::subShape,   "Sub Shape",   getSubShapeNames(), 0);
    addInt   (ParamID::subOct,     "Sub Octave",  -2, 0, -1);
    addFloat (ParamID::subLevel,   "Sub Level",   0.0f, 1.0f, 0.30f);
    addBool  (ParamID::subDirect,  "Sub Direct",  false);

    addBool  (ParamID::noiseOn,    "Noise On",    false);
    addChoice(ParamID::noiseType,  "Noise Type",  getNoiseTypeNames(), 1);
    addFloat (ParamID::noiseLevel, "Noise Level", 0.0f, 1.0f, 0.08f);
    addFloat (ParamID::noisePitch, "Noise Pitch", 0.0f, 1.0f, 0.5f);

    // Filter 1
    addBool  (ParamID::fltOn,         "Filter On",       true);
    addChoice(ParamID::fltMode,       "Filter Mode",     getFilterModeNames(), 0);
    addFloat (ParamID::fltCutoff,     "Filter Cutoff",   20.0f, 20000.0f, 14000.0f, 0.25f);
    addFloat (ParamID::fltRes,        "Filter Res",      0.0f, 0.90f, 0.05f);
    addFloat (ParamID::fltDrive,      "Filter Drive",    0.0f, 1.0f, 0.0f);
    addFloat (ParamID::fltFat,        "Filter Fat",      0.0f, 1.0f, 0.0f);
    addFloat (ParamID::fltKeytrack,   "Filter Keytrack", 0.0f, 1.0f, 0.25f);
    addFloat (ParamID::fltMix,        "Filter Mix",      0.0f, 1.0f, 1.0f);
    addBool  (ParamID::fltRouteA,     "Filter Route A",  true);
    addBool  (ParamID::fltRouteB,     "Filter Route B",  true);
    addBool  (ParamID::fltRouteSub,   "Filter Route Sub",true);
    addBool  (ParamID::fltRouteNoise, "Filter Route Nz", true);

    // Filter 2
    addBool  (ParamID::flt2On,        "Filter 2 On",      false);
    addChoice(ParamID::flt2Mode,      "Filter 2 Mode",    getFilterModeNames(), 2); // HP 12dB
    addFloat (ParamID::flt2Cutoff,    "Filter 2 Cutoff",  20.0f, 20000.0f, 120.0f, 0.25f);
    addFloat (ParamID::flt2Res,       "Filter 2 Res",     0.0f, 0.90f, 0.08f);
    addFloat (ParamID::flt2Drive,     "Filter 2 Drive",   0.0f, 1.0f, 0.0f);
    addFloat (ParamID::flt2Mix,       "Filter 2 Mix",     0.0f, 1.0f, 1.0f);
    addBool  (ParamID::flt2Parallel,  "Filter 2 Parallel",false);

    // Envelopes 1..3
    for (int i = 1; i <= 3; ++i)
    {
        float defA = 0.008f, defD = 0.45f, defS = (i == 1) ? 0.80f : 0.20f, defR = 0.35f;
        addFloat(ParamID::envAttack(i),  "ENV " + juce::String(i) + " Attack",  0.001f, 5.0f, defA, 0.3f);
        addFloat(ParamID::envDecay(i),   "ENV " + juce::String(i) + " Decay",   0.005f, 6.0f, defD, 0.3f);
        addFloat(ParamID::envSustain(i), "ENV " + juce::String(i) + " Sustain", 0.0f,   1.0f, defS);
        addFloat(ParamID::envRelease(i), "ENV " + juce::String(i) + " Release", 0.005f, 8.0f, defR, 0.3f);
    }

    // LFOs 1..3
    for (int i = 1; i <= 3; ++i)
    {
        addChoice(ParamID::lfoShape(i),   "LFO " + juce::String(i) + " Shape",    getLfoShapeNames(), 0);
        addFloat (ParamID::lfoRate(i),    "LFO " + juce::String(i) + " Rate",     0.05f, 25.0f, 1.0f, 0.3f);
        addBool  (ParamID::lfoSync(i),    "LFO " + juce::String(i) + " Sync",     false);
        addChoice(ParamID::lfoSyncDiv(i), "LFO " + juce::String(i) + " Sync Div", getLfoSyncDivNames(), 4);
        addChoice(ParamID::lfoMode(i),    "LFO " + juce::String(i) + " Mode",     getLfoModeNames(), 0);
    }

    // 4 Macros
    for (int i = 1; i <= 4; ++i)
        addFloat(ParamID::macro(i), "Macro " + juce::String(i), 0.0f, 1.0f, 0.0f);

    // 8 Mod Matrix Slots
    for (int i = 1; i <= 8; ++i)
    {
        addChoice(ParamID::modSrc(i), "Mod " + juce::String(i) + " Src", getModSourceNames(), ModSrc_Off);
        addChoice(ParamID::modDst(i), "Mod " + juce::String(i) + " Dst", getModDestNames(),   ModDst_None);
        addFloat (ParamID::modAmt(i), "Mod " + juce::String(i) + " Amt", -1.0f, 1.0f, 0.0f);
    }

    // Arpeggiator & Chord / Scale Lock
    addBool  (ParamID::arpOn,      "Arp On",      false);
    addChoice(ParamID::arpMode,    "Arp Mode",    getArpModeNames(), 0);
    addChoice(ParamID::arpRate,    "Arp Rate",    getArpRateNames(), 2); // 1/16
    addInt   (ParamID::arpOctaves, "Arp Octaves", 1, 4, 2);
    addFloat (ParamID::arpGate,    "Arp Gate",    0.10f, 0.98f, 0.65f);
    addFloat (ParamID::arpSwing,   "Arp Swing",   0.0f, 0.50f, 0.0f);
    addChoice(ParamID::chordMode,   "Chord Mode",  getChordModeNames(), 0);
    addFloat (ParamID::chordStrum,  "Chord Strum", 0.0f, 80.0f, 0.0f);
    addFloat (ParamID::arpHumanize, "Humanize",    0.0f, 1.0f, 0.0f);
    addChoice(ParamID::scaleLock,   "Scale Lock",  getScaleLockNames(), 0);
    addChoice(ParamID::scaleRoot,  "Scale Root",  getNoteRootNames(), 0);

    // FX Rack (8 Studio Pedals)
    addBool  (ParamID::fxChorusOn,    "Chorus On",    false);
    addFloat (ParamID::fxChorusRate,  "Chorus Rate",  0.05f, 5.0f, 0.50f, 0.4f);
    addFloat (ParamID::fxChorusDepth, "Chorus Depth", 0.0f, 1.0f, 0.35f);
    addFloat (ParamID::fxChorusMix,   "Chorus Mix",   0.0f, 1.0f, 0.25f);

    addBool  (ParamID::fxDistOn,      "Dist On",      false);
    addChoice(ParamID::fxDistType,    "Dist Type",    getDistTypeNames(), 1);
    addFloat (ParamID::fxDistDrive,   "Dist Drive",   0.0f, 1.0f, 0.20f);
    addFloat (ParamID::fxDistMix,     "Dist Mix",     0.0f, 1.0f, 0.30f);

    addBool  (ParamID::fxPhaserOn,    "Phaser On",    false);
    addFloat (ParamID::fxPhaserRate,  "Phaser Rate",  0.05f, 5.0f, 0.35f, 0.4f);
    addFloat (ParamID::fxPhaserDepth, "Phaser Depth", 0.0f, 1.0f, 0.45f);
    addFloat (ParamID::fxPhaserFb,    "Phaser FB",    0.0f, 0.80f, 0.25f);
    addFloat (ParamID::fxPhaserMix,   "Phaser Mix",   0.0f, 1.0f, 0.30f);

    addBool  (ParamID::fxDelayOn,     "Delay On",     false);
    addFloat (ParamID::fxDelayTimeL,  "Delay Time L", 0.05f, 1.2f, 0.375f);
    addFloat (ParamID::fxDelayTimeR,  "Delay Time R", 0.05f, 1.2f, 0.250f);
    addFloat (ParamID::fxDelayFb,     "Delay FB",     0.0f, 0.82f, 0.32f);
    addFloat (ParamID::fxDelayTone,   "Delay Tone",   0.0f, 1.0f, 0.60f);
    addFloat (ParamID::fxDelayMix,    "Delay Mix",    0.0f, 1.0f, 0.22f);

    addBool  (ParamID::fxReverbOn,    "Reverb On",    false);
    addFloat (ParamID::fxReverbSize,  "Reverb Size",  0.0f, 1.0f, 0.60f);
    addFloat (ParamID::fxReverbDamp,  "Reverb Damp",  0.0f, 1.0f, 0.40f);
    addFloat (ParamID::fxReverbWidth, "Reverb Width", 0.0f, 1.0f, 0.85f);
    addFloat (ParamID::fxReverbMix,   "Reverb Mix",   0.0f, 1.0f, 0.25f);

    addBool  (ParamID::fxEqOn,        "EQ On",        false);
    addFloat (ParamID::fxEqLow,       "EQ Low",       -12.0f, 12.0f, 0.0f);
    addFloat (ParamID::fxEqMid,       "EQ Mid",       -12.0f, 12.0f, 0.0f);
    addFloat (ParamID::fxEqHigh,      "EQ High",      -12.0f, 12.0f, 0.0f);

    addBool  (ParamID::fxVhsOn,       "VHS On",       false);
    addFloat (ParamID::fxVhsWow,      "VHS Wow",      0.0f, 1.0f, 0.35f);
    addFloat (ParamID::fxVhsFlutter,  "VHS Flutter",  0.0f, 1.0f, 0.25f);
    addFloat (ParamID::fxVhsAge,      "VHS Age",      0.0f, 1.0f, 0.35f);
    addFloat (ParamID::fxVhsMix,      "VHS Mix",      0.0f, 1.0f, 0.55f);

    addBool  (ParamID::fxOttOn,       "OTT On",       false);
    addFloat (ParamID::fxOttDepth,    "OTT Depth",    0.0f, 1.0f, 0.45f);
    addFloat (ParamID::fxOttTime,     "OTT Time",     0.0f, 1.0f, 0.40f);
    addFloat (ParamID::fxOttMix,      "OTT Mix",      0.0f, 1.0f, 0.50f);

    addBool  (ParamID::fxShimmerOn,   "Shimmer On",   false);
    addFloat (ParamID::fxShimmerAmt,  "Shimmer Amt",  0.0f, 1.0f, 0.55f);
    addFloat (ParamID::fxShimmerTone, "Shimmer Tone", 0.0f, 1.0f, 0.65f);
    addFloat (ParamID::fxShimmerMix,  "Shimmer Mix",  0.0f, 1.0f, 0.35f);

    addBool  (ParamID::fxPumpOn,      "Pump On",      false);
    addFloat (ParamID::fxPumpDepth,   "Pump Depth",   0.0f, 1.0f, 0.65f);
    addChoice(ParamID::fxPumpRate,    "Pump Rate",    getPumpRateNames(), 0); // 1/4
    addFloat (ParamID::fxPumpShape,   "Pump Shape",   0.0f, 1.0f, 0.45f);

    return { p.begin(), p.end() };
}

} // namespace larus
