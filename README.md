# LARUS — 18-Synth AI Studio Suite (VST3 / VSTi / Standalone)

**Larus** is an open-source C++20 / JUCE 8 multi-instrument synthesizer suite combining a flagship **6-Engine Hybrid Synthesizer (Larus Default)**, **16 dedicated vintage analog & digital workstation emulations** — all featuring **photo-faithful, PBR-textured 3D desktop hardware UIs** (procedural cathedral-grain hardwoods, brushed anodized aluminum, powder-coated crinkle steel, recessed ambient occlusion, and authentic vintage knobs/faders/switches at **0% idle UI CPU**) — including **Linear 50** (LA Linear Arithmetic 7-structure PCM + Synth workstation with interactive XY Joystick), **Page IIx** (3D Green-Phosphor CRT + Light-Pen digital sampling workstation), **Hexa 6** (SSM2044 + MN3004 3-phase BBD ensemble poly), **Clavier II** (band-limited 24-harmonic Additive+FM 4-partial workstation), **Vektor 7** (6-operator digital FM), and **Nomad II** (duophonic analog lead & S&H) — plus **Model V (CHIMERA Vocal V)** physical-modeling vocal, singing, TTS speech, beatbox & creature synthesizer. All **18 instruments** are natively powered by **Google Gemini AI** with automatic instrument selection, closed-loop acoustic auditioning, DAW drag-and-drop **Audio-to-Synth**, and **9 MIT / BSD-3 pro audio DSP & UI libraries**.

![Larus Linear 50 — LA Linear Arithmetic Synthesizer with Interactive XY Joystick & 7-Structure Engine](docs/screenshots/linear_50.png)

---

## Download (Windows x64)

Grab the latest one-click Windows installer from [**GitHub Releases**](../../releases/latest):

- **`Larus-v1.2.1-Windows-Setup.exe`** — Installs **VST3** (`C:\Program Files\Common Files\VST3`), **VST2 / VSTi** (`Larus.dll`), and **Standalone** (`Larus.exe`) with Start Menu & Desktop shortcuts.

---

## 18 Synthesizers in One Desk Suite

Describe any sound in **English, Turkish, or any language** and Gemini AI automatically picks the best-matching synthesizer from the **18-instrument library** and transforms both the DSP engine and photorealistic 3D desktop hardware UI in real time:

| # | Instrument | Era / Inspired By | Dedicated DSP & Photorealistic 3D Hardware Architecture |
|:-:|:---|:---|:---|
| 0 | **Larus Default** | Flagship 6-Engine Hybrid | Analog VA, Mipmapped Wavetable, 2-Op FM, Karplus-Strong Physical Pluck, 16-Harmonic Additive, Signalsmith Granular |
| 1 | **Oracle V** | Classic 5-Voice Poly Analog | 5-Voice Warm Analog Poly, Poly-Mod & 24dB Lowpass + Oiled Walnut & Powder-Coat Steel Console + Live 3-Digit Programmer |
| 2 | **Helios 8** | Classic 8-Voice Japanese Poly | 8-Voice Dual-VCO Cross-Mod Poly, 12/24dB Switchable VCF + Brushed Gunmetal, Rainbow LED Vents, Multicolor Chiclets & Amber OLED |
| 3 | **Solstice 80** | Classic Expressive Ribbon Poly | Dual-Path Expressive Ribbon Poly Console with 12dB HPF + LPF, 30 Color Paddle Faders, Backlit Tone Matrix & Touch Ribbon |
| 4 | **Aurelia 106** | Classic 6-Voice DCO + BBD Poly | 6-Voice DCO Analog + Authentic Dual-BBD `MN3009` Chorus I/II + Walnut Cheeks, Blue-Slate Steel & 2-Digit Red LED |
| 5 | **Titan Xa** | Classic Wide-Pan Brass Poly | 8-Voice Wide-Pan Brass Poly with 12dB SEM / 24dB Curtis Filter + Matte Black Steel, Electric-Blue Pinstripes & 12-Button Programmer |
| 6 | **Monolith D** | Classic 3-Osc Ladder Mono | 3-Oscillator 24dB Nonlinear ZDF Transistor Ladder + CP3 Overdrive + Cathedral-Grain Walnut Cabinet & Sculpted Carling Rockers |
| 7 | **Patchwerk 2600** | Classic Semi-Modular Console | Semi-Modular 3-VCO Console with Ring-Mod, 4012 VCF + Pebbled Tolex Suitcase, Horizontal/Vertical White Sliders, 22 Patch Jacks & Twin Speakers |
| 8 | **Viper 20** | Classic Dual-Peak Semi-Modular | Dual-Peak Screaming Korg-35 Sallen-Key HPF + LPF + Slanted Charcoal Steel, 7-Column Grid, Right Patchbay w/ Draped Cables & ESP |
| 9 | **Acidline 303** | Classic 18dB Diode Acid Machine | 2×-OS ZDF 18dB Diode-Ladder Acid Machine + Brushed Silver 3-Tier Chassis, Sculpted Wing-Bar Selectors & Interactive 1-Octave Sequencer |
| 10 | **Pulse 101** | Classic Sub-Divider Monosynth | Snappy VCO + Phase-Locked CMOS Sub-Divider + Battleship-Grey ABS, Orange/Green Faders & Grey Sequencer/Arpeggio Chicklets |
| 11 | **Model V** | **CHIMERA Vocal V** (Rust FDTD) | Physical Airway Vocal Synth (**PLAY / SING / SPEAK / BEATBOX / CREATURES**), TR/EN/ES/FI lyrics & TTS + Live Interactive Studio Lips UI |
| 12 | **Nomad II** | Classic 70s Duophonic Lead | 2-Voice Duophonic Analog Lead, Hard Sync, Ring Mod, S&H -> VCF, 4075/4023 VCF + Black & Orange Panel, PPC Pads & Magenta Power Switch |
| 13 | **Vektor 7** | Classic 1983 6-Op Digital FM | Dedicated 6-Operator Phase-Modulation FM Engine, 8 Classic Algorithms, YM21280 Op6 Feedback + 32-Alg Silkscreen Chart, Mint-Teal Membranes & Green LCD |
| 14 | **Clavier II** | Classic 1980 24H Additive+FM | 6-Mip Band-Limited 24-Harmonic Additive + Pure-Sine FM 4-Partial Engine + Mahogany Cabinet, Spun Silver Data Wheel, 24H Monitor & Red ORK Grid |
| 15 | **Hexa 6** | Classic 1981 6-Voice SSM Poly | Dedicated 2×-OS ±5V `SSM2044` 4-Pole OTA Filter + `MN3004` 3-Phase BBD Ensemble + Walnut Cheeks, Prussian Navy Panel & Cream Knobs/Programmer |
| 16 | **Page IIx** | Classic 1983 3D Green-CRT Sampler | 8-Voice 32-Harmonic Time-Spectral Engine + Companded 8-Bit DAC + `SSM2045` Tracking Filter + Photorealistic 3D Green CRT & Light Pen |
| 17 | **Linear 50** | Classic 1987 LA Digital Workstation | Linear Arithmetic Synthesis (7 Structures, 8 Band-Limited PCM Attack ROMs, True Stereo 2×-OS 24dB Digital TVF, Post-TVF Ring Mod) + Interactive XY Joystick & Olive LCD |

---

### Photorealistic 3D Hardware UI Gallery (All 18 Instruments)

| Linear 50 (LA Synthesis + XY Joystick) | Page IIx (3D Green CRT & Light Pen) |
|---|---|
| ![Linear 50](docs/screenshots/linear_50.png) | ![Page IIx](docs/screenshots/page_iix.png) |

| Oracle V (5-Voice Analog Poly) | Helios 8 (8-Voice Japanese Poly) |
|---|---|
| ![Oracle V](docs/screenshots/oracle_v.png) | ![Helios 8](docs/screenshots/helios_8.png) |

| Solstice 80 (Expressive Ribbon Poly) | Aurelia 106 (DCO + Dual-BBD Chorus) |
|---|---|
| ![Solstice 80](docs/screenshots/solstice_80.png) | ![Aurelia 106](docs/screenshots/aurelia_106.png) |

| Titan Xa (Wide-Pan Brass Poly) | Monolith D (Walnut 24dB Ladder Mono) |
|---|---|
| ![Titan Xa](docs/screenshots/titan_xa.png) | ![Monolith D](docs/screenshots/monolith_d.png) |

| Patchwerk 2600 (Tolex Semi-Modular) | Viper 20 (Dual-Peak Semi-Modular) |
|---|---|
| ![Patchwerk 2600](docs/screenshots/patchwerk_2600.png) | ![Viper 20](docs/screenshots/viper_20.png) |

| Acidline 303 (Silver Acid Bassline) | Pulse 101 (Battleship-Grey Mono) |
|---|---|
| ![Acidline 303](docs/screenshots/acidline_303.png) | ![Pulse 101](docs/screenshots/pulse_101.png) |

| Nomad II (Black & Orange Duophonic) | Vektor 7 (6-Op Digital FM + 32-Alg Chart) |
|---|---|
| ![Nomad II](docs/screenshots/nomad_ii.png) | ![Vektor 7](docs/screenshots/vektor_7.png) |

| Clavier II (Mahogany ORK + Silver Wheel) | Hexa 6 (Prussian Navy SSM2044 Poly) |
|---|---|
| ![Clavier II](docs/screenshots/clavier_ii.png) | ![Hexa 6](docs/screenshots/hexa_6.png) |

| Model V (CHIMERA Vocal V + Studio Lips) | Larus Default (Obsidian Dark 6-Engine) |
|---|---|
| ![Model V](docs/screenshots/model_v.png) | ![Larus Default](docs/screenshots/larus_default.png) |

---

## Key Features

### Latest Update (`v1.2.1` — Linear 50 18th Synth, Photorealistic PBR 3D Hardware Overhaul & Circuit-Accuracy)
- **NEW 18th Synthesizer — `Linear 50` (1987 LA Linear Arithmetic Workstation)**:
  - Dedicated **Linear Arithmetic (LA)** synthesis engine with all **7 authentic LA Structures** (`S+S`, `S+S+R`, `P+S`, `P+S+R`, `S+P+R`, `P+P`, `P+P+R`), **8 band-limited PCM attack ROM waves** (`Bell`, `Breath Vox`, `Pizzicato`, `Glass Chime`, `Marimba`, `Brass Bite`, `Organ Click`, `Steel Pluck`), **True Stereo 2×-OS 24 dB Digital TVF** (filtering Synth partials cleanly while PCM bypasses TVF), and **Post-TVF Ring Modulator** with sample-rate-invariant 20 Hz DC blocker (**~3.35% AVG CPU** @ 48 kHz / 128).
  - Full 3D hardware UI with interactive **XY Partial Balance / TVF Joystick** (DAW automation gesture safe), 40×2 backlit olive LCD, clickable 7-Structure schematic diagrams, 2×4 PCM bank selector, RAM memory card, and 4 factory presets (`I-11 Fantasia`, `I-12 Soundtrack`, `I-13 Staccato Heaven`, `I-14 Pizzagogo`), plus full Gemini AI auto-routing.
- **Complete Photorealistic PBR 3D Hardware UI Overhaul Across All 18 Instruments**:
  - Removed the redundant outer general desk frame so every synthesizer spans full-bleed edge-to-edge in its own authentic cabinet.
  - Replaced flat fills with cached per-pixel procedural **PBR material shaders** (domain-warped cathedral-grain oiled walnut/mahogany/rosewood with open pores, brushed anodized aluminum, matte powder-coated crinkle steel, pebbled Tolex, feathered recessed ambient occlusion shadows, and wood joinery seams) at **0.00% live UI CPU**.
  - Rebuilt every classic synthesizer faceplate to match real vintage hardware layouts: sculpted Carling rockers, spun-silver aluminum Moog/Synclavier dials, TB-303 wing-bar selectors & interactive 1-octave keyboard sequencer, SH-101 orange/green faders, ARP 2600 horizontal+vertical sliders & twin monitor speakers, MS-20 7-column grid & draped patchbay cables, DX7 32-algorithm silkscreen chart & mint-teal membrane matrix, Polysix Prussian navy panel & cream-capped knobs/programmer, and Synclavier II red ORK button grids.
- **Authentic Nonlinear Circuit Filter Topologies**:
  - **`Acidline 303`**: True **2×-oversampled ZDF 18 dB/oct 4-stage coupled diode-ladder filter** (`C1 = C/2`) with in-loop asymmetric diode squelch + `ACCENT` knob capacitor bite.
  - **`Viper 20`**: True **2×-oversampled Korg-35 Sallen-Key LPF & HPF** solving asymmetric silicon-diode feedback clipping **inside the resonant loop** via a strictly monotone 2-step Newton solver.
  - **`Monolith D`**: **CP3 discrete asymmetric mixer overdrive** + **2×-oversampled 4-stage per-pole `tanh` transistor ladder** with linear 2× upsampling and Nyquist-null decimation.
  - **Per-Chip Analog Voicings & BBD Chorus**: Dedicated `ProphetOTA` (`Oracle V`), `RolandIR3109` (`Helios 8`, `Aurelia 106`, `Pulse 101`), `YamahaIG00156` (`Solstice 80`), `OberheimCEM` + 8-voice pan map (`Titan Xa`), `Arp4012` + balanced Ring Modulator (`Patchwerk 2600`, `Nomad II`), true **`MN3009` Dual-BBD Chorus I/II** (`Aurelia 106`), and phase-locked CMOS sub-divider (`Pulse 101` / `Aurelia 106`).
- **Playability, Numerical Precision & 87-Test Verification Suite**:
  - Mono/Legato last-note-priority held-note stack, sub-oscillator pitch tracking (Mod Wheel / MPE / Drift), band-limited Hard Sync, Carson-rule anti-aliased FM, full **44.1 / 48 / 96 / 192 kHz** sample-rate invariance, zero audio-thread heap allocations, and full DAW project save/recall — verified by an **87-test** automated C++ verification & torture suite.

### Model V — Full CHIMERA Physical-Modeling Vocal Synth
- **5 Complete CHIMERA Modes**: `PLAY` (vowel/tract anatomy), `SING` (TR/EN/ES/FI lyrics), `SPEAK` (multi-language TTS), `BEATBOX` (10 mouth-drum pads + 7 presets), and `CREATURES` (`Songbird, Seal, Alligator, Elephant, Cat, Sperm Whale`).
- **Photorealistic Interactive Live Lip-Sync Studio Lips**: Lock-free double-buffered telemetry with **0% idle UI CPU**, powered by a custom-tuned 1× 32 kHz FDTD vocal engine (**~2.35% AVG CPU** @ 48 kHz / 128 buffers).

### Gemini AI Sound Designer
- **Auto-Model Discovery & Automatic Fallback**: Fetches the latest Gemini models on API key entry, defaults to the newest **Flash-Lite**, and falls back automatically on HTTP `429` / `503` / overload.
- **Closed-Loop Acoustic Audition**: Offline ~4 ms stereo audition via **Cycfi Q BACF** + **Signalsmith FFT** with automatic Pass 2 self-critique.
- **Audio-to-Synth (DAW Drag & Drop)**: Drop `.wav`, `.aiff`, `.mp3`, `.flac`, or `.ogg` clips directly onto Larus to extract 16 harmonics, ADSR, cutoff & pitch and resynthesize a playable patch.
- **EVOLVE, 4x Variations, Smart Macros & One-Click Polish Chips**: `WARMER`, `BRIGHTER`, `WIDER`, `PUNCHIER`, `80s VHS`, `CLEANER`.

### Pro Studio DSP & 9 MIT / BSD-3 Open-Source Libraries
- **Custom C++20 Synth Engines**: All 17 native synthesizer DSP engines (6-engine flagship, ZDF Moog Ladder, Diode 303, 6-Op FM, 6-mip 24H Additive+FM, SSM2044 + 3-Phase MN3004 BBD Ensemble, 32H Time-Spectral + SSM2045, LA 7-Structure PCM+TVF+RingMod) are hand-crafted in C++20 inside `Source/DSP/`.
- **9 Integrated MIT / BSD-3 Libraries**: `Signalsmith DSP & Stretch` (FFT & Shimmer), `Airwindows` (`PurestDrive` & `ToTape6`), `RTNeural` (12AX7 triode tube), `Voxengo r8brain-free-src` (24-bit resampler), `Cycfi Q` (BACF pitch detector), `CHIMERA Vocal Synth` (Rust FDTD airway engine), `Sudara melatonin_blur` & `FigBug Gin` (CPU-accelerated UI depth with `JUCE_DIRECT2D=0`).
- **Studio Specs**: **79 studio factory presets** across **18 synthesizers**, full **MPE**, Mod Wheel expression, 16-step Arp/Chord/Strum/Scale Lock, 10-pedal FX rack, 24-bit WAV Resampler, Undo/Redo, A/B Compare, XY Morph & MIDI Learn.
- **Verified Performance**: **~1.7%–6.6% single-core CPU** @ 48 kHz / 128 buffers, **~1.92 MB RAM per track** (zero audio-thread heap allocations), **0 hard-clipped samples**, verified by an automated **87-test** C++ verification & torture suite.

---

## Building From Source (Windows / CMake + Rust)

### Requirements
- **Windows 10 / 11 (x64)**, **CMake 3.22+**, **Visual Studio 2019 / 2022** (C++20), **Rust / Cargo** (for `third_party/chimera_ffi`).
- *(JUCE 8.0.6 and all C++ MIT/BSD-3 third-party libraries are automatically fetched via CMake `FetchContent` if not present locally in `third_party/`.)*

### Build Commands
```powershell
# 1. Build the CHIMERA Rust staticlib (uses MSVC static CRT to match Larus /MT)
$env:RUSTFLAGS = "-C target-feature=+crt-static,+sse4.2,+avx"
cargo build --manifest-path third_party/chimera_ffi/Cargo.toml --release

# 2. Configure, build & verify all 87 automated tests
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

Released under the [MIT License](LICENSE). All integrated third-party DSP & UI libraries (`Signalsmith DSP/Stretch`, `Airwindows`, `RTNeural`, `Gin`, `r8brain-free-src`, `Cycfi Q`, `melatonin_blur`, `CHIMERA Vocal Synth`) are permissive **MIT / BSD-3** licensed. *(JUCE 8 is licensed separately under its own open-source/commercial terms. All instrument names in Larus are original code names; Larus is an independent open-source project not affiliated with or endorsed by any vintage hardware manufacturer.)*
