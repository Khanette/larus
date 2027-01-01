# LARUS — 40-Synth AI Studio Suite (585 Presets · VST3 / VSTi / Standalone)

**Larus** is an open-source C++20 / JUCE 8 multi-instrument synthesizer suite housing **40 studio synthesizers** (**39 active instruments + Vektor 7 UI preserved while its DX7 DSP undergoes a ground-up rewrite**) organized across **6 categories** (**Iconic Synths**, **Modern Synths**, **Vocal Synths**, **Physical Modeling Synths**, **Experimental Synths**, and **Percussive Synths**) with **585 curated studio factory presets** (`39 active synths × 15: 5 Bass / 5 Keys / 5 Lead each`) inside an **Analog Patch Vault** browser, plus a **built-in 16-Step Melodic Sequencer & Arpeggiator** with per-step **Gate, Pitch (-12..+12), Accent & Slide/Tie** natively designed by **Google Gemini AI**.

Every synthesizer features **photorealistic 3D desktop hardware UIs** combining **Blender 4.3 Cycles (OptiX GPU) ray-traced 3D hardware sprites** (**56 ray-traced 3D buttons**, **11 rotary knob families × 31-frame 270° filmstrips**, **9 sculpted concave faders**, **8 chrome-bezel jewel dome LEDs**, **3D Phillips chassis screws**, and **Switchcraft / Eurorack patchbay jacks**) with **photogrammetry PBR hardwood, brushed aluminum, powder-coat steel & pebbled Tolex textures** at **0% idle UI CPU**. Every instrument's DSP is verified against its **official hardware owner's / service manual** and natively integrated with **Google Gemini AI** (automatic instrument selection, authentic per-synth init baselines, **unified AI Synth + 16-Step Sequence Design**, closed-loop acoustic auditioning & DAW drag-and-drop **Audio-to-Synth**).

![Larus Lowline — Real-Time Physical Modeling Electric Bass & 1980s Macro Fretboard CRT](docs/screenshots/slap.png)

---

## Download (Windows x64)

Grab the latest one-click Windows installer from [**GitHub Releases**](../../releases/latest):

- **`Larus-v1.4.0-Windows-Setup.exe`** — Installs **VST3** (`C:\Program Files\Common Files\VST3`), **VST2 / VSTi** (`Larus.dll`), and **Standalone** (`Larus.exe`) with Start Menu & Desktop shortcuts.

---

## Analog Patch Vault — 585 Iconic Presets (5 Bass / 5 Keys / 5 Lead per Synth)

Click the top **OLED Patch Display** to open the **Analog Patch Vault** — browse all **585 iconic presets** grouped by instrument rack & category, filter by **Bass / Keys / Lead**, or search instantly across all 39 active synthesizers:

![Larus Analog Patch Vault Browser](docs/screenshots/patch_vault_browser.png)

---

## 40 Synthesizers Across 6 Categories

Describe any sound — or any **synth + 16-step sequence** — in **English, Turkish, or any language** and Gemini AI automatically picks the single best-matching synthesizer from the library (`0..39`), applies its exact official-manual parameter map, optionally composes a custom 16-step melodic sequence (`active`, `semi`, `vel`, `accent`, `slide`), and transforms both the DSP engine and photorealistic 3D desktop hardware UI in real time:

| # | Instrument | Category | Dedicated Official-Manual DSP & 3D Hardware Architecture |
|:-:|:---|:---|:---|
| 0 | **Larus Default** | Modern Synths | Flagship 6-Engine Hybrid: Analog VA (PolyBLEP/PolyBLAMP), Mipmapped Wavetable, 2-Op FM, Karplus-Strong Pluck, 16-Harmonic Additive, Signalsmith Granular |
| 1 | **Oracle V** | Iconic Synths | Prophet-5 Rev 1–4: Dual CEM3340 VCOs, Poly-Mod, Rev 1/2 `SSI2140` & Rev 3 `CEM3320` 24dB VCF, Vintage calibration + PBR Walnut & 3-Digit Programmer |
| 2 | **Helios 8** | Iconic Synths | Roland Jupiter-8: 8-Voice Dual-VCO Cross-Mod + Hard Sync, 12/24dB VCF, Dual Split/Whole + Brushed Gunmetal, Concave Faders & Live Patch LCD |
| 3 | **Solstice 80** | Iconic Synths | Yamaha CS-80: Dual-Path Poly, Authentic Ring Modulator, 12dB IG00156 HPF+LPF, Poly-Aftertouch + 40 3D Faders, Acrylic Tone Keys & Touch Ribbon |
| 4 | **Aurelia 106** | Iconic Synths | Roland Juno-60/106: 6-Voice DCO + Sub + Cubic-Hermite Dual-BBD `MN3009` Chorus I/II + PBR Walnut Cheeks, Blue-Slate Steel & 2-Digit Red LED |
| 5 | **Titan Xa** | Iconic Synths | Oberheim OB-Xa: 8-Voice Wide-Pan Dual-CEM3340 Poly, 12/24dB `CEM3320` VCF, Split/Double + Matte Black Steel, Blue Pinstripes & 12-Button Programmer |
| 6 | **Monolith D** | Iconic Synths | Minimoog Model D: Triple-VCO, Audio-Rate Osc 3 Filter/Pitch Mod, CP3 Overdrive, 2×-OS ZDF 24dB Transistor Ladder + PBR Walnut & Carling Rockers |
| 7 | **Patchwerk 2600** | Iconic Synths | ARP 2600: Duophonic Semi-Modular 3-VCO Console, 4012 24dB Ladder, Balanced Ring Mod, Spring Tank + Pebbled Tolex, 3D Buttons, Sliders & Patchbay |
| 8 | **Viper 20** | Iconic Synths | Korg MS-20: Dual-Peak Screaming 2×-OS Korg-35 Sallen-Key HPF + 12dB LPF + ESP Signal Processor + 35 Korg Knobs & Switchcraft Patchbay |
| 9 | **Acidline 303** | Iconic Synths | Roland TB-303: 2×-OS ZDF 18dB Diode-Ladder w/ C20 Bass-Preserving HPF, Slide & Accent Capacitor Bite + Brushed Silver Chassis & Ribbed Knobs |
| 10 | **Pulse 101** | Iconic Synths | Roland SH-101: Snappy VCO + Phase-Locked CMOS Sub-Divider, VCA Gate/Env, Noise/LFO Mod + Battleship-Grey Chassis & 3D Inlay Faders |
| 11 | **Model V** | Vocal Synths | **CHIMERA Vocal V** (Rust FDTD Physical Airway): **PLAY / SING / SPEAK / BEATBOX / CREATURES**, TR/EN/ES/FI lyrics & TTS + Live Interactive Studio Lips |
| 12 | **Nomad II** | Iconic Synths | ARP Odyssey Mk3: Duophonic Analog Lead, Hard Sync, Ring Mod, S&H Mixer, 4075/4023 VCF + Black & Orange Panel, 3D Orange Buttons & PPC Pads |
| 13 | **Vektor 7** | Iconic Synths | *(UI preserved — 32-Alg Chart, Embossed Membranes & Green LCD; DX7 FM DSP temporarily shelved for full ground-up rewrite)* |
| 14 | **Clavier II** | Iconic Synths | NED Synclavier II: 24-Harmonic Additive + Pure-Sine FM 4-Partial Engine, Inverted Dynamic Velocity & Stereo Pan Orbit + Mahogany Cabinet & ORK Keys |
| 15 | **Hexa 6** | Iconic Synths | Korg Polysix: 6-Voice `SSM2044` 24dB OTA Filter + `SSM2056` EG/Gate + `MN3004` 3-Phase BBD Ensemble + PBR Walnut, Prussian Navy Panel & Cream Knobs |
| 16 | **Page IIx** | Iconic Synths | Fairlight CMI IIx: Variable-Rate 8-Bit Sampler (`8.5..30.2 kHz`) + 32H Time-Spectral Engine + Stereo `SSM2045` VCF + Interactive 3D Green CRT |
| 17 | **Linear 50** | Iconic Synths | Roland D-50: Linear Arithmetic Synthesis (7 Structures, 8 Band-Limited PCM Attack ROMs, 24dB Digital TVF, Post-TVF Ring Mod) + Interactive XY Joystick |
| 18 | **Meridian M1** | Iconic Synths | Korg M1: 16-Voice Dual-Osc AI Synthesis PCM Workstation, 12dB VDF, `PCM54HP` 32 kHz Vintage DAC + Glowing LED Plungers & Joystick |
| 19 | **Virtuoso VL1** | Iconic Synths | Yamaha VL1: 8 Physical Waveguide Bore/String Models (Sax, Clarinet, Trumpet, Flute, Shakuhachi, Violin, Horn, Nylon) w/ Breath, Scream, Growl & Harm Enh |
| 20 | **Colossus 55** | Iconic Synths | Moog System 55: Triple 921B VCO, 904A/B/C Filter Coupler (LP/HP/BP/Notch), CP3A Mixer, 914 12-Band FFB, 902 Exp/Lin VCA & 960 8-Stage Sequencer |
| 21 | **Cobalt 2.2** | Iconic Synths | PPG Wave 2.2: 8×64 8-Bit Wavetables + Official Upper Waves (UW) Super-Wave into 2×-OS `SSM2044` 24dB VCF + Cobalt Blue Steel & Ivory/Cyan Keypad |
| 22 | **Phase Z1** | Iconic Synths | Casio CZ-101: Authentic 8-Wave Phase Distortion (`SAW..RS3`), 33-Wave First+Second Cycle Alt, DCW/DCO/DCA Env, 4-Mode Dual Line, Ring/Noise & 14-Bit DAC |
| 23 | **Hyper Twin** | Modern Synths | UDO Super Gemini: 20-Voice Dual-Layer Binaural FPGA 7-Core Super-Wave + Cross-Mod/Sync/Ring + Dual 2×-OS ZDF `SSI2144` VCF + Satin Silver UI & Ribbon |
| 24 | **Clav** | Physical Modeling | 1971 Hohner Clavinet D6: Dual-Polarization Waveguide String + A/B/C/D Pickups + 4 Parallel Rocker EQ + Yarn Mute Bar + Mu-Tron III Auto-Wah & Twin Amp |
| 25 | **Titan X8** | Modern Synths | Oberheim OB-X8 (OS v2.0): 8-Voice Flagship Discrete Analog Poly w/ All 7 Filters (`OB-X SEM` + `CEM3320` + `Xa4+` Bass Comp), Instant Binaural, MPE & OLED |
| 26 | **Grand M** | Modern Synths | Moog Grandmother (v2): Bauhaus Semi-Modular Mono w/ 921B VCOs, CP3 Mixer, 904A 24dB Ladder, 8 Semi-Modular Patches, 1V/Oct Mod Rate & 905 Spring Tank |
| 27 | **Brute 12** | Modern Synths | Arturia PolyBrute 12 (v3.1.0): True Sync 2→1, Hardwired Filter FM, Metalizer All-Waves, Steiner-Parker 12dB + Self-Osc 24dB Ladder, 3D Morphée & MPE |
| 28 | **Magne OM-1** | Experimental Synths | Onde Magnétique OM-1 Aluminum Cassette Synth: 8 Stereo 65k Sound Tapes, DC Capstan Inertia, Wow/Flutter, 120µs Oxide, AM/FM Radio, FSR Pad & 8" Ribbon |
| 29 | **Sub Station II** | Modern Synths | Novation Bass Station II Swifty Edition (v4.14): Dual DCO + Sync + Sub + Ring Mod, Classic/Acid 24dB Self-Osc VCF, Env Loop (`r-1`), Fixed Sustain (`d-1`), 9 Micro-Tunings & AFX Mode |
| 30 | **Putney VCS3** | Iconic Synths | 1969 EMS VCS 3 "The Putney": 3 Classic VCOs (Audio/LFO Osc 3), 4-Quad Ring Mod, Colored Noise, 18/24dB Diode-Ladder, Cyclic Trapezoid, 16×16 Pin Matrix, Joystick & Spring Tank |
| 31 | **Chroma Plane** | Experimental Synths | KOMA Elektronik × Passepartout Duo Chromaplane: 10 Electromagnetic Coil Fields, Eddy-Current Pickup Physics, Dual 3D Pickups, +25dB Preamp, Env Follower, 4-Pole LPF, PT2399 Lo-Fi Delay & RFI EXT |
| 32 | **Nordic Lead** | Iconic Synths | 1995/1996 Clavia Nord Lead (OS v2.x): Dual Band-Limited VA Oscs + Noise w/ Colour, Deep Linear FM, Hard Sync, 5-Mode ZDF VCF (`LP12/LP24/HP24/BP24/NOTCH+LP12`), Bipolar Mod Env, Auto-Stereo Unison & Crimson Steel + Mahogany UI |
| 33 | **Subharmonix** | Percussive Synths | 2020 Moog Subharmonicon: 2 VCOs + 4 Mixtur-Trautonium Subharmonics (`/1..16`), Audio-Rate `SUB 1→PWM`, Dual 4-Step Quantized Sequencers (`OFF/12-ET/8-ET/12-JI/8-JI`), 4 Polyrhythm Generators (`OR/XOR`), 2×-OS ZDF Self-Osc 24dB Ladder, Dual Non-Interruptible AD EGs & 32-Point Patchbay |
| 34 | **Velotron D4** | Iconic Synths | Compact White & Brushed Silver Swedish Dual-Bank Master-Tape Replay Module (Mellotron M4000D Micro inspired): 16 Classic Master Tapes (MkII Flute, 3 Violins, 8 Voice Choir, M400 Cello, M300 Strings, Chamberlin), A/B Mix, Varispeed & Half/Quarter-Speed, Analog Tone, 3 Preamp Characters & Dual 3D OLEDs |
| 35 | **Matrix II** | Modern Synths | Baltic 16×16 Analog Matrix Modular (Erica Synths SYNTRX II inspired): Sharkfin OSC 1 + Hard Sync OSC 2 + Audio/LFO OSC 3, 4-Quad Ring Mod, Input-2 Invert Stereo Autopan, Self-Osc 4-Pole VCF, Looping Trapezoid, S&H Bitcrush, 112dB-Style Tape Delay & Drone Reverb + Interactive 16×16 LED Matrix & Joystick |
| 36 | **Cosmograph** | Experimental Synths | Microtonal 5-Oscillator West Coast Expressive Synth (CLANK Uranograph inspired): 8 Microtonal Scales (Maqam Hijaz, Hirajoshi, Pelog, Slendro, 24-TET, 19-TET), Phase-Distortion SIZE/TILT + Buchla Wavefolder, Harmonic Alias Voices, Dynamic LPG/Vactrol, Karplus-Strong / Synced Delay, 6-Mode Diffuse Shimmer Reverb, Dual-Reel Looper & 12 Playable Touch Plates |
| 37 | **Leviathan 8** | Modern Synths | 8-Voice Advanced Wavemorphing Synthesizer (ASM Hydrasynth Keyboard v2.2.0 inspired): Dual 8×8 WaveScan ROMs + ALL 8 Mutants (`FM-Lin`, `WavStack`, `OSC Sync`, `PW-Orig`, `PW-Sqeez`, `PW-Warp`, `Harmonic`, `PhazDiff`), BitRedux, Ring Mod, Dual Series/Parallel Filters (8 Filter 1 Models + SEM Morph Filter 2), 4-Window Macro OLED Strip & 4-Octave Ribbon |
| 38 | **OpBox II** | Modern Synths | 16-Voice Multi-Machine Digital FM Groovebox (Elektron Digitone II OS 1.12 inspired): All 4 SYN Machines (`FM Tone` 4-op 8-algo + Bipolar HARM, `FM Drum` w/ Pitch Sweep & Wavefolder, `Wavetone` Dual PD + Ring/Sync, `Swarmer` 1+6 Animated Stereo Cluster), All 6 Filter Machines (`Multi-Mode`, `Lowpass 4`, `Legacy LP/HP`, `Comb-`, `Comb+`, `Equalizer`) + Base-Width, Pre/Post Overdrive/BR/SRR, Monochrome `128×64` OLED & 16 Playable Backlit Trig Keys |
| 39 | **Lowline** | Physical Modeling | Real-Time Physical Modeling Electric Bass (`LL-4`): 28-Mode Dual-Polarization FTM String (`E1–G2`), Dual Alnico V Pickups w/ Finite-Aperture Comb & Continuous Blend, 4-Mode Alder/Ash Body, 2×-OS Rank-Kubin Fret Barrier & Clack, 18V Active Preamp & Envelope Auto-Wah, 5 Articulations (`Finger`, `Pick`, `Thumb Slap`, `Pop`, `Palm Mute`), Legato/Fretless Mwah, 3D Die-Cast Chrome Badge & Center 1980s Macro 20-Fret Vector CRT |

---

### 3D Hardware UI Gallery (All 40 Instruments)

| Lowline (Real-Time Physical Modeling Electric Bass) | OpBox II (16-Voice Multi-Machine FM Groovebox) |
|---|---|
| ![Lowline](docs/screenshots/slap.png) | ![OpBox II](docs/screenshots/opbox_ii.png) |

| Leviathan 8 (8-Voice WaveScan + 8-Mutant Synth) | Cosmograph (u-Tonal West Coast Expressive Synth) |
|---|---|
| ![Leviathan 8](docs/screenshots/leviathan_8.png) | ![Cosmograph](docs/screenshots/cosmograph.png) |

| Matrix II (16×16 Analog Matrix Modular) | Velotron D4 (Dual-Bank Master-Tape Module) |
|---|---|
| ![Matrix II](docs/screenshots/matrix_ii.png) | ![Velotron D4](docs/screenshots/velotron_d4.png) |

| Subharmonix (Moog Subharmonicon Polyrhythmic) | Nordic Lead (1996 Clavia Crimson Steel VA) |
|---|---|
| ![Subharmonix](docs/screenshots/subharmonix.png) | ![Nordic Lead](docs/screenshots/nordic_lead.png) |

| Chroma Plane (Electromagnetic 10-Coil Field) | Putney VCS3 (1969 EMS Pin Matrix Modular) |
|---|---|
| ![Chroma Plane](docs/screenshots/chroma_plane.png) | ![Putney VCS3](docs/screenshots/putney_vcs3.png) |

| Sub Station II (Swifty Edition v4.14 Mono/Para) | Magne OM-1 (Aluminum Cassette & AM/FM Radio) |
|---|---|
| ![Sub Station II](docs/screenshots/sub_station_ii.png) | ![Magne OM-1](docs/screenshots/magne_om1.png) |

| Brute 12 (12-Voice Analog Morph + 3D Morphée) | Grand M (Bauhaus Semi-Modular + 905 Spring) |
|---|---|
| ![Brute 12](docs/screenshots/brute_12.png) | ![Grand M](docs/screenshots/grand_m.png) |

| Titan X8 (OB-X8 OS v2.0 SEM + CEM3320) | Clav (Hohner Clavinet D6 + Mu-Tron III) |
|---|---|
| ![Titan X8](docs/screenshots/titan_x8.png) | ![Clav](docs/screenshots/clav.png) |

| Hyper Twin (20-Voice Binaural Super-Wave) | Phase Z1 (1984 Phase Distortion Digital) |
|---|---|
| ![Hyper Twin](docs/screenshots/hyper_twin.png) | ![Phase Z1](docs/screenshots/phase_z1.png) |

| Colossus 55 (Modular System 55) | Cobalt 2.2 (PPG Hybrid 8-Bit Wavetable) |
|---|---|
| ![Colossus 55](docs/screenshots/colossus_55.png) | ![Cobalt 2.2](docs/screenshots/cobalt_22.png) |

| Meridian M1 (16-Bit PCM Workstation) | Virtuoso VL1 (Virtual Acoustic Waveguide) |
|---|---|
| ![Meridian M1](docs/screenshots/meridian_m1.png) | ![Virtuoso VL1](docs/screenshots/virtuoso_vl1.png) |

| Oracle V (5-Voice Analog Poly) | Helios 8 (8-Voice Japanese Poly) |
|---|---|
| ![Oracle V](docs/screenshots/oracle_v.png) | ![Helios 8](docs/screenshots/helios_8.png) |

| Solstice 80 (Expressive Ribbon Poly) | Acidline 303 (Silver Acid Bassline) |
|---|---|
| ![Solstice 80](docs/screenshots/solstice_80.png) | ![Acidline 303](docs/screenshots/acidline_303.png) |

| Viper 20 (Dual-Peak Semi-Modular) | Patchwerk 2600 (Tolex Semi-Modular) |
|---|---|
| ![Viper 20](docs/screenshots/viper_20.png) | ![Patchwerk 2600](docs/screenshots/patchwerk_2600.png) |

| Clavier II (Mahogany ORK + CNC Wheel) | Hexa 6 (Prussian Navy SSM2044 Poly) |
|---|---|
| ![Clavier II](docs/screenshots/clavier_ii.png) | ![Hexa 6](docs/screenshots/hexa_6.png) |

| Vektor 7 (6-Op Digital FM UI + 32-Alg Chart) | Linear 50 (LA Synthesis + XY Joystick) |
|---|---|
| ![Vektor 7](docs/screenshots/vektor_7.png) | ![Linear 50](docs/screenshots/linear_50.png) |

| Aurelia 106 (DCO + Dual-BBD Chorus) | Titan Xa (Wide-Pan Brass Poly) |
|---|---|
| ![Aurelia 106](docs/screenshots/aurelia_106.png) | ![Titan Xa](docs/screenshots/titan_xa.png) |

| Monolith D (Walnut 24dB Ladder Mono) | Pulse 101 (Battleship-Grey Mono) |
|---|---|
| ![Monolith D](docs/screenshots/monolith_d.png) | ![Pulse 101](docs/screenshots/pulse_101.png) |

| Nomad II (Black & Orange Duophonic) | Page IIx (3D Green CRT & Light Pen) |
|---|---|
| ![Nomad II](docs/screenshots/nomad_ii.png) | ![Page IIx](docs/screenshots/page_iix.png) |

| Model V (CHIMERA Vocal V + Studio Lips) | Larus Default (Obsidian Dark 6-Engine) |
|---|---|
| ![Model V](docs/screenshots/model_v.png) | ![Larus Default](docs/screenshots/larus_default.png) |

---

## Key Features

### What's New in `v1.4.0` (40-Synth Major Expansion · 585 Presets · Lowline Physical Bass · AI 16-Step Sequencer)
- **Unified AI Sequence Design + Upgraded 16-Step Melodic Sequencer (`ARP / SEQ`)**:
  - Whenever you request a **sequence, arpeggio, bassline, ostinato, Berlin School, or 303 pattern** in your main AI prompt (English or Turkish, e.g. *"dark acid 303 bass sequence"* or *"karanlık techno sekans"*), Gemini AI now designs **both the synthesizer patch AND a custom 16-step melodic sequence** (`active`, `semi -12..+12`, `vel`, `accent`, `slide`) in one shot and automatically activates `ARP / SEQ [ON]`!
  - Added authentic **per-step Slide/Tie (`S`)** overlapping legato portamento, clickable **`A` (Accent) & `S` (Slide)** step controls in `ARP / SEQ`, **`BERLIN 8`** & **`TECHNO FM`** instant presets, and full **DAW project state persistence** for all 16 sequence steps.
- **10 Brand-New Dedicated Synthesizers Across Physical Modeling, Modern, Iconic, Experimental & Percussive Categories**:
  - **`Lowline`** *(Physical Modeling Synths)* — Real-Time Physical Modeling Electric Bass (`LL-4`): 28-mode dual-polarization Functional Transformation Method (FTM) stiff string (`E1–G2`), dual Alnico V pickups with finite-aperture spatial comb & continuous neck/bridge blend, 4-mode Alder/Ash body resonator, 2×-oversampled Rank-Kubin nonlinear fret barrier & clack, 18V active preamp + envelope auto-wah, 5 articulations (`Finger`, `Pick`, `Thumb Slap`, `Pop`, `Palm Mute`), hammer-on legato & fretless mwah, 3D die-cast chrome `LOWLINE` badge, and center **1980s Macro 20-Fret Vector CRT** with real-time vibrating string telemetry & draggable pluck/pickup spot.
  - **`OpBox II`** *(Modern Synths)* — 16-Voice Scandinavian Multi-Machine Digital FM Groovebox (OS 1.12): `FM Tone`, `FM Drum`, `Wavetone`, `Swarmer`, 6 Filter Machines (`Multi-Mode`, `Lowpass 4`, `Legacy LP/HP`, `Comb-`, `Comb+`, `Equalizer`), Base-Width Filter, Pre/Post `OVER / BR / SRR`, `128×64` Monochrome OLED & 16 Playable Backlit Trig Keys.
  - **`Leviathan 8`** *(Modern Synths)* — 8-Voice Wavemorphing Synthesizer (v2.2.0): Dual 8×8 WaveScan ROMs, ALL 8 Mutants, BitRedux, Dual Series/Parallel Filters (`LP Fat24`, `MS20`, `LP 8-Pole`, `Vowel` + SEM Morph), 4-Window Macro OLED Strip & 4-Octave Ribbon.
  - **`Cosmograph`** *(Experimental Synths)* — Microtonal 5-Oscillator West Coast Expressive Synth: 8 Microtonal Scales, Phase Distortion + Buchla Wavefolder, Harmonic Alias Voices, Karplus-Strong / Synced Delay, 6-Mode Diffuse Shimmer Reverb, Dual-Reel Looper & 12 Touch Plates.
  - **`Matrix II`** *(Modern Synths)* — Baltic 16×16 Analog Matrix Modular: Sharkfin OSC 1 + Hard Sync OSC 2 + OSC 3, 4-Quad Ring Mod, Input-2 Invert Autopan, Self-Osc 4-Pole VCF, Looping Trapezoid, 112dB Tape Delay & Drone Reverb + Interactive Matrix & Joystick.
  - **`Velotron D4`** *(Iconic Synths)* — Compact white & brushed silver Swedish dual-bank master-tape replay module (Mellotron M4000D Micro inspired): 16 authentic master tapes (`MkII Flute`, `3 Violins`, `8 Voice Choir`, `M400 Cello`, `M300 Strings B Low`, `16 Violins`, `Boys Choir`, `Chamberlin MM500`), A/B mix crossfade, varispeed & `1/2x` / `1/4x` tape speed, passive analog Tone, 3 preamp characters (`M400`, `MkII Tube`, `Chamberlin`) & dual 3D OLED tape displays.
  - **`Subharmonix`** *(Percussive Synths)* — **2020 Moog Subharmonicon**: 2 Analog VCOs + 4 Mixtur-Trautonium `/1..16` Subharmonics, audio-rate `SUB 1 → VCO PWM` (middle switch), dual 4-step quantized sequencers (`OFF / 12-ET / 8-ET / 12-JI / 8-JI`, `±1 / ±2 / ±5 Oct`), 4 Schillinger/Rhythmicon polyrhythm generators with `OR / XOR` logic, 2×-OS ZDF self-oscillating 4-pole Moog Ladder filter (`Bateria` kicks), dual non-interruptible-attack AD envelopes, and interactive 32-point 3.5mm Eurorack patchbay with 8 live braided cable routings.
  - **`Nordic Lead`** *(Iconic Synths)* — **1995/1996 Clavia Nord Lead (OS v2.x)**: Dual band-limited VA oscillators + Noise w/ Colour, Deep Linear FM (`OSC 2 → OSC 1`), sub-sample Hard Sync, 5-mode 2×-OS ZDF filter (`LP12 / LP24 / HP24 / BP24 / NOTCH+LP12`), bipolar AD Mod Env, Auto-Stereo Unison, Velocity/Wheel Morph & iconic crimson steel + mahogany + wooden Pitch Stick UI.
  - **`Chroma Plane`** *(Experimental Synths)* — **KOMA Elektronik × Passepartout Duo Chromaplane**: 10 continuously-running electromagnetic square-wave coil fields, eddy-current aluminum & inductive pickup physics, interactive dual 3D handheld pickups, +25dB preamp, 250ms envelope follower, 4-pole self-modulating LPF, PT2399 lo-fi VC delay (`Sighing Delays`) & RFI/EXT feedback.
  - **`Putney VCS3`** *(Iconic Synths)* — **1969 EMS VCS 3 "The Putney"**: 3 classic EMS VCOs (Audio / LFO Osc 3), 4-quadrant Ring Mod, colored noise, 18/24dB diode-ladder filter/oscillator, cyclic Trapezoid envelope shaper, 16×16 pin matrix, interactive 2-axis joystick & VC spring reverb.
- **Analog Patch Vault & Complete 585-Preset Library**:
  - Rebuilt and expanded the entire factory library: **585 iconic presets** (`39 active synths × 15: 5 Bass / 5 Keys / 5 Lead each`) organized by synthesizer inside a dedicated, enlarged **Analog Patch Vault** browser overlay with instant Bass/Keys/Lead filtering & search.
- **Official Hardware Manual & Service Manual DSP Overhaul Across the Entire Suite**:
  - Re-engineered and verified every vintage & modern synth against its official hardware manual (`Prophet-5`, `Jupiter-8`, `CS-80`, `Juno-60`, `OB-Xa`, `Minimoog Model D`, `ARP 2600`, `MS-20`, `TB-303`, `SH-101`, `ARP Odyssey`, `Synclavier II`, `Polysix`, `Fairlight CMI IIx`, `Roland D-50`, `Korg M1`, `Yamaha VL1`, `Moog System 55`, `PPG Wave 2.2`, `Casio CZ-101`, `UDO Super Gemini`, `OB-X8 OS v2.0`, `Moog Grandmother v2`, `PolyBrute 12 v3.1.0`, `Bass Station II v4.14`).
- **Photogrammetry PBR Wood & Metal Materials + 3D Button Upgrades**:
  - Upgraded wood cheeks and metal chassis across all instruments with high-resolution photogrammetry PBR scans (`walnut`, `birch/beech`, `brushed aluminum`, `powder-coat steel`, `vintage pebbled Tolex`) and converted flat buttons on `Patchwerk 2600` & `Nomad II` to ray-traced 3D sprites.
- **Gemini AI Reliability & DAW Crash Hotfix + Stuck-Note MIDI Immunity**:
  - Fixed a critical `sysInst` use-after-free double-delete across Gemini API fallback retries that caused HTTP 400 errors and DAW crashes on retry; moved async `ThreadPool` jobs to `std::shared_ptr<SharedState>`, added UI re-entrancy locking, filtered incompatible non-chat models (`transcribe`, `omni`, `argon`, `customtools`, `gemma`, `lyria`), added `thinkingLevel: "LOW"` + self-healing HTTP 400 no-thinking fallback, real Google API error reporting, and 100% pure ASCII prompt sanitization.
  - Hardened MIDI voice lifecycle against duplicate Note-On, velocity-0 Note-Off, CC123, sustain re-strikes & same-block staccato.
  - Upgraded Gemini AI with official-manual DSP blueprints for every synth (`0..39`), authentic per-synth init baselines for `AI DESIGN`, **unified Synth + 16-Step Sequence Design**, and full classic-panel serialization for `EVOLVE`.
- **Verified by 302 Automated Forensic Tests (`302/302 PASS, 0 failed, 0 compiler warnings`)**:
  - All 585 presets pass chord + bend/mod/aftertouch release audit (`0` hard-clips, `0` NaNs, clean silence after release), `0` overlapping / out-of-bounds controls across all **40 hardware UIs**, exact tuning (`< 1.5 cents`), **44.1 / 96 / 192 kHz** sample-rate invariance, Gate 76–82 Gemini HTTP 400, AI Sequencer, Lowline physical-modeling & new synth verification, and low single-core CPU (`~2.0 MB/track` RAM).

### Model V — Full CHIMERA Physical-Modeling Vocal Synth
- **5 Complete CHIMERA Modes**: `PLAY` (vowel/tract anatomy), `SING` (TR/EN/ES/FI lyrics), `SPEAK` (multi-language TTS), `BEATBOX` (10 mouth-drum pads + 7 presets), and `CREATURES` (`Songbird, Seal, Alligator, Elephant, Cat, Sperm Whale`).
- **Photorealistic Interactive Live Lip-Sync Studio Lips**: Lock-free double-buffered telemetry with **0% idle UI CPU**, powered by a custom-tuned 1× 32 kHz FDTD vocal engine (**~2.4% AVG CPU** @ 48 kHz / 128 buffers).

### Pro Studio DSP & 9 MIT / BSD-3 Open-Source Libraries
- **Custom C++20 Synth Engines**: All dedicated synthesizer DSP engines are hand-crafted in C++20 inside `Source/DSP/`.
- **9 Integrated MIT / BSD-3 Libraries**: `Signalsmith DSP & Stretch` (FFT & Shimmer), `Airwindows` (`PurestDrive` & `ToTape6`), `RTNeural` (12AX7 triode tube), `Voxengo r8brain-free-src` (24-bit resampler), `Cycfi Q` (BACF pitch detector), `CHIMERA Vocal Synth` (Rust FDTD airway engine), `Sudara melatonin_blur` & `FigBug Gin` (CPU-accelerated UI depth with `JUCE_DIRECT2D=0`).
- **Studio Specs**: **585 studio factory presets** across **39 active synthesizers**, full **MPE**, Mod Wheel expression, **16-Step Melodic Sequencer (Gate/Pitch/Accent/Slide) & Arpeggiator + AI Sequence Design**, Chord/Strum/Scale Lock, 10-pedal FX rack, 24-bit WAV Resampler, Undo/Redo, A/B Compare, XY Morph & MIDI Learn.

---

## Building From Source (Windows / CMake + Rust)

### Requirements
- **Windows 10 / 11 (x64)**, **CMake 3.22+**, **Visual Studio 2019 / 2022** (C++20), **Rust / Cargo** (for `third_party/chimera_ffi`).
- *(JUCE 8.0.6 and all C++ MIT/BSD-3 third-party libraries are automatically fetched via CMake `FetchContent` if not present locally in `third_party/`.)*
- *(Pre-rendered Blender 4.3 Cycles sprites and PBR textures are committed in `Assets/`; regenerate sprites anytime with `scripts/render_arturia_buttons.py` & `scripts/render_arturia_hardware.py`.)*

### Build Commands
```powershell
# 1. Build the CHIMERA Rust staticlib (uses MSVC static CRT to match Larus /MT)
$env:RUSTFLAGS = "-C target-feature=+crt-static,+sse4.2,+avx"
cargo build --manifest-path third_party/chimera_ffi/Cargo.toml --release

# 2. Configure, build & verify all 302 automated forensic tests
cmake -S . -B build
cmake --build build --config Release --target Larus_VST3 Larus_VST Larus_Standalone LarusTests
.\build\Release\LarusTests.exe
```

To build the self-contained Windows Setup `.exe` installer:
```powershell
cmake -E chdir dist cmake -E tar c ../build/LarusPayload.zip --format=zip VST3 VSTi Standalone
cmake -S . -B build
cmake --build build --config Release --target LarusSetup
```

---

## License & Trademarks

Released under the [MIT License](LICENSE). All integrated third-party DSP & UI libraries (`Signalsmith DSP/Stretch`, `Airwindows`, `RTNeural`, `Gin`, `r8brain-free-src`, `Cycfi Q`, `melatonin_blur`, `CHIMERA Vocal Synth`) are permissive **MIT / BSD-3** licensed. *(JUCE 8 is licensed separately under its own open-source/commercial terms. All instrument names in Larus are original code names; Larus is an independent open-source project not affiliated with or endorsed by any hardware manufacturer.)*
