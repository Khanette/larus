# LARUS — 22-Synth AI Studio Suite (VST3 / VSTi / Standalone)

**Larus** is an open-source C++20 / JUCE 8 multi-instrument synthesizer suite combining a flagship **6-Engine Hybrid Synthesizer (Larus Default)**, **20 dedicated vintage analog, digital & physical-modeling hardware emulations**, and **Model V (CHIMERA Vocal V)** physical-modeling vocal, singing, TTS speech, beatbox & creature synthesizer.

Every single synthesizer features **studio-lit 3D desktop hardware UIs** powered by **real Blender 4.3 Cycles (OptiX GPU) ray-traced 3D hardware assets** — including **56 ray-traced 3D button sprites**, **11 rotary knob families rendered as 31-frame 270° vertical filmstrips (341 ray-traced frames)** with CNC lathe-turned radial anisotropic aluminum caps, **9 sculpted concave fader caps**, **8 chrome-bezel glass jewel dome LEDs**, **3D Phillips chassis screws**, and **Switchcraft / Moog 1/4" patchbay jacks** — paired with cached procedural PBR wood/metal/Tolex panels at **0% idle UI CPU**. All **22 instruments** are natively powered by **Google Gemini AI** with automatic instrument selection, closed-loop acoustic auditioning, DAW drag-and-drop **Audio-to-Synth**, and **9 MIT / BSD-3 pro audio DSP & UI libraries**.

![Larus Colossus 55 — Modular System 55 with Blender 4.3 Cycles 3D Hardware Controls](docs/screenshots/colossus_55.png)

---

## Download (Windows x64)

Grab the latest one-click Windows installer from [**GitHub Releases**](../../releases/latest):

- **`Larus-v1.2.1-Windows-Setup.exe`** — Installs **VST3** (`C:\Program Files\Common Files\VST3`), **VST2 / VSTi** (`Larus.dll`), and **Standalone** (`Larus.exe`) with Start Menu & Desktop shortcuts.

---

## 22 Synthesizers in One Desk Suite

Describe any sound in **English, Turkish, or any language** and Gemini AI automatically picks the best-matching synthesizer from the **22-instrument library** and transforms both the DSP engine and photorealistic 3D desktop hardware UI in real time:

| # | Instrument | Era / Inspired By | Dedicated DSP & Blender 4.3 Cycles 3D Hardware Architecture |
|:-:|:---|:---|:---|
| 0 | **Larus Default** | Flagship 6-Engine Hybrid | Analog VA, Mipmapped Wavetable, 2-Op FM, Karplus-Strong Physical Pluck, 16-Harmonic Additive, Signalsmith Granular |
| 1 | **Oracle V** | Classic 5-Voice Poly Analog | 5-Voice Warm Analog Poly, Poly-Mod & 24dB Lowpass + Oiled Walnut, Charcoal/Pearl Prophet Knobs, Jewel LEDs & 3-Digit Programmer |
| 2 | **Helios 8** | Classic 8-Voice Japanese Poly | 8-Voice Dual-VCO Cross-Mod Poly, 12/24dB Switchable VCF + Brushed Gunmetal, Rainbow LEDs, Concave Faders & 6-Color Backlit Chiclets |
| 3 | **Solstice 80** | Classic Expressive Ribbon Poly | Dual-Path Expressive Ribbon Poly with Authentic Ring Modulator, 12dB HPF+LPF, 40 3D Concave Faders, Incandescent Acrylic Tone Keys & Ribbon |
| 4 | **Aurelia 106** | Classic 6-Voice DCO + BBD Poly | 6-Voice DCO Analog + Authentic Dual-BBD `MN3009` Chorus I/II + Walnut Cheeks, Blue-Slate Steel & 2-Digit Red LED |
| 5 | **Titan Xa** | Classic Wide-Pan Brass Poly | 8-Voice Wide-Pan Brass Poly with 12dB SEM / 24dB Curtis Filter + Matte Black Steel, Electric-Blue Pinstripes & 12-Button Programmer |
| 6 | **Monolith D** | Classic 3-Osc Ladder Mono | 3-Oscillator 24dB Nonlinear ZDF Transistor Ladder + CP3 Overdrive + Cathedral-Grain Walnut Cabinet, Moog Knobs & Carling Rockers |
| 7 | **Patchwerk 2600** | Classic Semi-Modular Console | 2-Voice Duophonic Semi-Modular 3-VCO Console, Ring Mod, 4012 VCF + Pebbled Tolex, 3D Horizontal/Vertical Sliders & Chrome Patchbay |
| 8 | **Viper 20** | Classic Dual-Peak Semi-Modular | Dual-Peak Screaming Korg-35 Sallen-Key HPF + 12dB LPF + 35 Korg Knobs, 3D Chrome Toggles & Switchcraft Hex-Nut Patchbay w/ Draped Cables |
| 9 | **Acidline 303** | Classic 18dB Diode Acid Machine | 2×-OS ZDF 18dB Diode-Ladder Acid Machine + Brushed Silver Chassis, 3D Ribbed Aluminum Knobs, Sculpted Diagonal Wing-Bar Selectors & Sequencer |
| 10 | **Pulse 101** | Classic Sub-Divider Monosynth | Snappy VCO + Phase-Locked CMOS Sub-Divider + Battleship-Grey ABS, 3D Orange/Green Inlay Faders, Slide Switches & Sequencer Chiclets |
| 11 | **Model V** | **CHIMERA Vocal V** (Rust FDTD) | Physical Airway Vocal Synth (**PLAY / SING / SPEAK / BEATBOX / CREATURES**), TR/EN/ES/FI lyrics & TTS + Live Interactive Studio Lips UI |
| 12 | **Nomad II** | Classic 70s Duophonic Lead | 2-Voice Duophonic Analog Lead, Hard Sync, Ring Mod, S&H -> VCF, 4075/4023 VCF + Black & Orange Panel, PPC Pads & Magenta Power Switch |
| 13 | **Vektor 7** | Classic 1983 6-Op Digital FM | Dedicated 6-Operator Phase-Modulation FM Engine, 8 Classic Algorithms, YM21280 Op6 Feedback + 32-Alg Chart, Embossed Membranes & Green LCD |
| 14 | **Clavier II** | Classic 1980 24H Additive+FM | 6-Mip Band-Limited 24-Harmonic Additive + Pure-Sine FM 4-Partial Engine + Mahogany Cabinet, CNC Spun-Silver Data Wheel & Backlit Ruby ORK Keys |
| 15 | **Hexa 6** | Classic 1981 6-Voice SSM Poly | Dedicated 2×-OS ±5V `SSM2044` 4-Pole OTA Filter + `MN3004` 3-Phase BBD Ensemble + Walnut Cheeks, Prussian Navy Panel & Cream-Cap Knobs |
| 16 | **Page IIx** | Classic 1983 3D Green-CRT Sampler | 8-Voice 32-Harmonic Time-Spectral Engine + Companded 8-Bit DAC + `SSM2045` Tracking Filter + Photorealistic 3D Green CRT & Light Pen |
| 17 | **Linear 50** | Classic 1987 LA Digital Workstation | Linear Arithmetic Synthesis (7 Structures, 8 Band-Limited PCM Attack ROMs, 2×-OS 24dB Digital TVF, Post-TVF Ring Mod) + Interactive XY Joystick |
| 18 | **Meridian M1** | Classic 1988 16-Bit PCM Workstation | 16-Voice Dual-Osc AI Synthesis PCM Engine, 2×-OS 12dB VDF, Burr-Brown `PCM54HP` 16-Bit DAC + Round Glowing LED Plungers, Cursor Pills & Stick |
| 19 | **Virtuoso VL1** | Classic 1994 Virtual Acoustic VA | 8 Physical Waveguide Bore/String Models (Sax, Clarinet, Trumpet, Flute, Shakuhachi, Violin, Horn, Nylon) with Breath, Scream, Growl & Thiran F0 |
| 20 | **Colossus 55** | Classic 1974 Modular System 55 | Triple 921B VCO, 904A/B/C Filter Coupler (LP/HP/BP/Notch), CP3A Mixer, 914 12-Band Fixed Filter Bank & Live 960 8-Stage Analog CV Sequencer |
| 21 | **Cobalt 2.2** | Classic 1982 Hybrid 8-Bit Wavetable | 8×64 Authentic 8-Bit PPG Wavetables (Zero-Order-Hold & Quantized Scan) into Analog 2×-OS `SSM2044` 24dB VCF + Cobalt Blue Steel & Ivory/Cyan Keypad |

---

### Blender 4.3 Cycles 3D Hardware UI Gallery (All 22 Instruments)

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

| Vektor 7 (6-Op Digital FM + 32-Alg Chart) | Linear 50 (LA Synthesis + XY Joystick) |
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

### Latest Update (`v1.2.1` — 22-Synth Expansion + True Blender 4.3 Cycles 3D Hardware Pipeline)
- **True Arturia V-Collection 3D Hardware Pipeline (Blender 4.3 Cycles OptiX GPU)**:
  - Replaced all procedural 2D vector buttons, knobs, faders, LEDs, screws, and patch jacks across **all 22 instruments** and the top console bridge with real **Blender 4.3 Cycles ray-traced 3D PNG assets** (`Assets/Buttons` & `Assets/Hardware`, embedded via JUCE `BinaryData`):
    - **56 Ray-Traced 3D Hardware Button Sprites**: Prophet-5 square keys, Jupiter-8 6-color backlit chiclets, CS-80 incandescent acrylic tone keys, Moog Carling rockers, 6-sided chrome Switchcraft toggles, TB-303 brushed aluminum keys, SH-101 chiclets & 3-ribbed slide switches, DX7 embossed membranes, Synclavier ORK ruby keys, M1 round LED plungers & cursor pills, PPG ivory/cyan keypad, and 3-slice wide console switches.
    - **11 Rotary Knob Families × 31-Frame 270° Filmstrips (341 Ray-Traced Frames)**: Studio softbox lighting stays fixed while fluted bakelite skirts, CNC lathe-turned radial anisotropic aluminum caps, diagonal TB-303 wing-bars, and the Synclavier II concave finger-spinner wheel rotate naturally in real 3D.
    - **9 Sculpted 3D Fader Caps + 8 Chrome-Bezel Glass Jewel LEDs + 3D Phillips Screws & Switchcraft / Moog 1/4" Patch Jacks**.
- **4 New Dedicated Classic Synthesizers (Now 22 Instruments / 95 Factory Presets)**:
  - **`Meridian M1`** (16-voice 16-bit PCM Workstation w/ 2×-OS 12dB VDF & Burr-Brown `PCM54HP` DAC).
  - **`Virtuoso VL1`** (8 Virtual Acoustic physical-modeling waveguides w/ Breath Pressure, Scream/Overblow, Growl & Thiran F0 tuning).
  - **`Colossus 55`** (Moog System 55 modular cabinet w/ Triple 921B VCO, 904A/B/C Coupler, CP3A Mixer, 914 12-band Fixed Filter Bank & live 960 8-stage sequencer).
  - **`Cobalt 2.2`** (8×64 8-bit PPG wavetable hybrid into analog 2×-OS `SSM2044` 24dB VCF).
- **Hardware Authenticity & Sample-Rate Invariance Forensic Audit (`Gate 29`, 116/116 Tests)**:
  - Fixed Pitch Bend response across all dedicated synth engines.
  - Added authentic **CS-80 Ring Modulator**, authentic **2-voice Duophonic** architecture on `Patchwerk 2600` & `Nomad II`, authentic **MS-20 12dB LPF** voice init, and removed double-distortion on `Vektor 7` & `Clavier II`.
  - Achieved **0.008–1.28 dB** sample-rate invariance across **44.1 / 96 / 192 kHz** for all 22 synthesizers & FX modules, with **zero audio-thread heap allocations**, **0 hard-clips**, and **2.00 MB RAM per extra track**.

### Model V — Full CHIMERA Physical-Modeling Vocal Synth
- **5 Complete CHIMERA Modes**: `PLAY` (vowel/tract anatomy), `SING` (TR/EN/ES/FI lyrics), `SPEAK` (multi-language TTS), `BEATBOX` (10 mouth-drum pads + 7 presets), and `CREATURES` (`Songbird, Seal, Alligator, Elephant, Cat, Sperm Whale`).
- **Photorealistic Interactive Live Lip-Sync Studio Lips**: Lock-free double-buffered telemetry with **0% idle UI CPU**, powered by a custom-tuned 1× 32 kHz FDTD vocal engine (**~2.4% AVG CPU** @ 48 kHz / 128 buffers).

### Gemini AI Sound Designer
- **Auto-Model Discovery & Automatic Fallback**: Fetches the latest Gemini models on API key entry, defaults to the newest **Flash-Lite**, and falls back automatically on HTTP `429` / `503` / overload.
- **Closed-Loop Acoustic Audition**: Offline ~4 ms stereo audition via **Cycfi Q BACF** + **Signalsmith FFT** with automatic Pass 2 self-critique.
- **Audio-to-Synth (DAW Drag & Drop)**: Drop `.wav`, `.aiff`, `.mp3`, `.flac`, or `.ogg` clips directly onto Larus to extract 16 harmonics, ADSR, cutoff & pitch and resynthesize a playable patch.
- **EVOLVE, 4x Variations, Smart Macros & One-Click Polish Chips**: `WARMER`, `BRIGHTER`, `WIDER`, `PUNCHIER`, `80s VHS`, `CLEANER`.

### Pro Studio DSP & 9 MIT / BSD-3 Open-Source Libraries
- **Custom C++20 Synth Engines**: All 21 native synthesizer DSP engines are hand-crafted in C++20 inside `Source/DSP/`.
- **9 Integrated MIT / BSD-3 Libraries**: `Signalsmith DSP & Stretch` (FFT & Shimmer), `Airwindows` (`PurestDrive` & `ToTape6`), `RTNeural` (12AX7 triode tube), `Voxengo r8brain-free-src` (24-bit resampler), `Cycfi Q` (BACF pitch detector), `CHIMERA Vocal Synth` (Rust FDTD airway engine), `Sudara melatonin_blur` & `FigBug Gin` (CPU-accelerated UI depth with `JUCE_DIRECT2D=0`).
- **Studio Specs**: **95 studio factory presets** across **22 synthesizers**, full **MPE**, Mod Wheel expression, 16-step Arp/Chord/Strum/Scale Lock, 10-pedal FX rack, 24-bit WAV Resampler, Undo/Redo, A/B Compare, XY Morph & MIDI Learn.
- **Verified Performance**: **~1.1%–6.9% single-core CPU** @ 48 kHz / 128 buffers, **~2.00 MB RAM per track** (zero audio-thread heap allocations), **0 hard-clipped samples**, verified by an automated **116-test** C++ verification & torture suite.

---

## Building From Source (Windows / CMake + Rust)

### Requirements
- **Windows 10 / 11 (x64)**, **CMake 3.22+**, **Visual Studio 2019 / 2022** (C++20), **Rust / Cargo** (for `third_party/chimera_ffi`).
- *(JUCE 8.0.6 and all C++ MIT/BSD-3 third-party libraries are automatically fetched via CMake `FetchContent` if not present locally in `third_party/`.)*
- *(Pre-rendered Blender 4.3 Cycles sprites are committed in `Assets/Buttons` and `Assets/Hardware`; regenerate anytime with `scripts/render_arturia_buttons.py` & `scripts/render_arturia_hardware.py`.)*

### Build Commands
```powershell
# 1. Build the CHIMERA Rust staticlib (uses MSVC static CRT to match Larus /MT)
$env:RUSTFLAGS = "-C target-feature=+crt-static,+sse4.2,+avx"
cargo build --manifest-path third_party/chimera_ffi/Cargo.toml --release

# 2. Configure, build & verify all 116 automated tests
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
