# LARUS — 30-Synth AI Studio Suite (VST3 / VSTi / Standalone)

**Larus** is an open-source C++20 / JUCE 8 multi-instrument synthesizer suite housing **30 studio synthesizers** organized across **5 categories** (**Iconic Synths**, **Modern Synths**, **Vocal Synths**, **Physical Modeling Synths**, and **Experimental Synths**) with **133 studio factory presets** — combining a flagship **6-Engine Hybrid Synthesizer (Larus Default)**, **28 dedicated vintage, modern, electro-mechanical & experimental hardware emulations**, and **Model V (CHIMERA Vocal V)** physical-modeling vocal, singing, TTS speech, beatbox & creature synthesizer.

Every synthesizer features **studio-lit 3D desktop hardware UIs** powered by **real Blender 4.3 Cycles (OptiX GPU) ray-traced 3D hardware assets** — **56 ray-traced 3D button sprites**, **11 rotary knob families rendered as 31-frame 270° vertical filmstrips (341 ray-traced frames)** with CNC lathe-turned radial anisotropic aluminum caps, **9 sculpted concave fader caps**, **8 chrome-bezel glass jewel dome LEDs**, **3D Phillips chassis screws**, and **Switchcraft / Moog 1/4" patchbay jacks** — paired with cached procedural PBR wood/metal/aluminum/Tolex panels at **0% idle UI CPU**. All **30 instruments** are natively powered by **Google Gemini AI** with automatic instrument selection, closed-loop acoustic auditioning, DAW drag-and-drop **Audio-to-Synth**, and **9 MIT / BSD-3 pro audio DSP & UI libraries**.

![Larus Sub Station II — Swifty Edition 3D Hardware UI](docs/screenshots/sub_station_ii.png)

---

## Download (Windows x64)

Grab the latest one-click Windows installer from [**GitHub Releases**](../../releases/latest):

- **`Larus-v1.3.0-Windows-Setup.exe`** — Installs **VST3** (`C:\Program Files\Common Files\VST3`), **VST2 / VSTi** (`Larus.dll`), and **Standalone** (`Larus.exe`) with Start Menu & Desktop shortcuts.

---

## 30 Synthesizers Across 5 Categories

Describe any sound in **English, Turkish, or any language** and Gemini AI automatically picks the single best-matching synthesizer from the **30-instrument library** (`0..29`) and transforms both the DSP engine and photorealistic 3D desktop hardware UI in real time:

| # | Instrument | Category | Dedicated DSP & 3D Hardware Architecture |
|:-:|:---|:---|:---|
| 0 | **Larus Default** | Modern Synths | Flagship 6-Engine Hybrid: Analog VA (PolyBLEP/PolyBLAMP), Mipmapped Wavetable, 2-Op FM, Karplus-Strong Pluck, 16-Harmonic Additive, Signalsmith Granular |
| 1 | **Oracle V** | Iconic Synths | 5-Voice Warm Analog Poly, Poly-Mod & 2×-OS ZDF 24dB Lowpass + Oiled Walnut, Charcoal/Pearl Prophet Knobs, Jewel LEDs & 3-Digit Programmer |
| 2 | **Helios 8** | Iconic Synths | 8-Voice Dual-VCO Cross-Mod Poly, 2×-OS 12/24dB Switchable VCF + Brushed Gunmetal, Rainbow LEDs, Concave Faders & 6-Color Backlit Chiclets |
| 3 | **Solstice 80** | Iconic Synths | Dual-Path Expressive Ribbon Poly with Authentic Ring Modulator, 2×-OS 12dB HPF+LPF, 40 3D Concave Faders, Incandescent Acrylic Tone Keys & Ribbon |
| 4 | **Aurelia 106** | Iconic Synths | 6-Voice DCO Analog + Authentic Cubic-Hermite Dual-BBD `MN3009` Chorus I/II + Walnut Cheeks, Blue-Slate Steel & 2-Digit Red LED |
| 5 | **Titan Xa** | Iconic Synths | 8-Voice Wide-Pan Brass Poly with 2×-OS 12dB SEM / 24dB Curtis Filter + Matte Black Steel, Electric-Blue Pinstripes & 12-Button Programmer |
| 6 | **Monolith D** | Iconic Synths | 3-Oscillator 2×-OS ZDF 24dB Nonlinear Transistor Ladder + CP3 Overdrive + Cathedral-Grain Walnut Cabinet, Moog Knobs & Carling Rockers |
| 7 | **Patchwerk 2600** | Iconic Synths | 2-Voice Duophonic Semi-Modular 3-VCO Console, Balanced Ring Mod, 4012 VCF + Pebbled Tolex, 3D Horizontal/Vertical Sliders & Chrome Patchbay |
| 8 | **Viper 20** | Iconic Synths | Dual-Peak Screaming 2×-OS Korg-35 Sallen-Key HPF + 12dB LPF + 35 Korg Knobs, 3D Chrome Toggles & Switchcraft Hex-Nut Patchbay w/ Draped Cables |
| 9 | **Acidline 303** | Iconic Synths | 2×-OS ZDF 18dB Diode-Ladder Acid Machine w/ C20 Bass-Preserving HPF + Brushed Silver Chassis, Ribbed Knobs, Diagonal Wing-Bars & Sequencer |
| 10 | **Pulse 101** | Iconic Synths | Snappy VCO + Phase-Locked CMOS Sub-Divider + Battleship-Grey ABS, 3D Orange/Green Inlay Faders, Slide Switches & Sequencer Chiclets |
| 11 | **Model V** | Vocal Synths | **CHIMERA Vocal V** (Rust FDTD Physical Airway): **PLAY / SING / SPEAK / BEATBOX / CREATURES**, TR/EN/ES/FI lyrics & TTS + Live Interactive Studio Lips |
| 12 | **Nomad II** | Iconic Synths | 2-Voice Duophonic Analog Lead, Band-Limited Hard Sync, Ring Mod, S&H -> VCF, 4075/4023 VCF + Black & Orange Panel, PPC Pads & Magenta Switch |
| 13 | **Vektor 7** | Iconic Synths | Dedicated 6-Operator Phase-Modulation FM Engine, 8 Classic Algorithms, YM21280 Op6 Feedback + 32-Alg Chart, Embossed Membranes & Green LCD |
| 14 | **Clavier II** | Iconic Synths | 6-Mip Band-Limited 24-Harmonic Additive + Pure-Sine FM 4-Partial Engine + Mahogany Cabinet, CNC Spun-Silver Data Wheel & Backlit Ruby ORK Keys |
| 15 | **Hexa 6** | Iconic Synths | Dedicated 2×-OS ±5V `SSM2044` 4-Pole OTA Filter + Cubic-Hermite `MN3004` 3-Phase BBD Ensemble + Walnut Cheeks, Prussian Navy Panel & Cream Knobs |
| 16 | **Page IIx** | Iconic Synths | 8-Voice 32-Harmonic Time-Spectral Engine + Companded 8-Bit DAC + True-Stereo 2×-OS `SSM2045` Filter + Photorealistic 3D Green CRT & Light Pen |
| 17 | **Linear 50** | Iconic Synths | Linear Arithmetic Synthesis (7 Structures, 8 Band-Limited PCM Attack ROMs, 2×-OS 24dB Digital TVF, Post-TVF Ring Mod) + Interactive XY Joystick |
| 18 | **Meridian M1** | Iconic Synths | 16-Voice Dual-Osc AI Synthesis PCM Engine, 2×-OS 12dB VDF, Burr-Brown `PCM54HP` 16-Bit DAC + Round Glowing LED Plungers, Cursor Pills & Stick |
| 19 | **Virtuoso VL1** | Iconic Synths | 8 Physical Waveguide Bore/String Models (Sax, Clarinet, Trumpet, Flute, Shakuhachi, Violin, Horn, Nylon) with Breath, Scream, Growl & Thiran F0 |
| 20 | **Colossus 55** | Iconic Synths | Triple 921B VCO, 904A/B/C Filter Coupler (LP/HP/BP/Notch), CP3A Mixer, 914 12-Band Fixed Filter Bank & Live 960 8-Stage Analog CV Sequencer |
| 21 | **Cobalt 2.2** | Iconic Synths | 8×64 Authentic 8-Bit PPG Wavetables (Zero-Order-Hold & Quantized Scan) into Analog 2×-OS `SSM2044` 24dB VCF + Cobalt Blue Steel & Ivory/Cyan Keypad |
| 22 | **Phase Z1** | Iconic Synths | 1984 Casio CZ-101 Phase Distortion Engine: 8 PD Waveforms (SAW..RS3), Dual-Wave Alt, DCW/DCO/DCA Env, 4-Mode Dual Line, Ring/Noise Mod & 14-Bit DAC |
| 23 | **Hyper Twin** | Modern Synths | 20-Voice Dual-Layer Binaural FPGA 7-Core Super-Wave + Cross-Mod/Sync/Ring + Dual 2×-OS ZDF `SSI2144` VCF + Satin Silver/Vermilion Panel & Touch Ribbon |
| 24 | **Clav** | Physical Modeling | 1971 Hohner Clavinet D6 Dual-Polarization Waveguide String + A/B/C/D Pickups + 4 Parallel Rocker EQ + Yarn Mute Bar + Mu-Tron III Auto-Wah & Twin Amp |
| 25 | **Titan X8** | Modern Synths | 8-Voice Flagship Discrete Analog Poly: 6 Filters (`OB-X SEM` 12dB LP/HP/BP/Notch + `CEM3320` 12/24dB), X-Mod, Bi-Timbral Double, Vintage & Live OLED |
| 26 | **Grand M** | Modern Synths | Semi-Modular Bauhaus Analog Mono: Dual 921B VCO, 2×-OS CP3 Asymmetric Mixer, 2×-OS ZDF 904A 24dB Ladder, 911 ADSR, 6 Quick-Patches & 905 Spring Reverb |
| 27 | **Brute 12** | Modern Synths | 12-Voice Flagship Analog Morphing Synth: ADAA Metalizer Wavefolder, Continuous Steiner-Parker 12dB + 24dB Ladder, Brute Factor, Morph A/B & 3D Morphée |
| 28 | **Magne OM-1** | Experimental Synths | Onde Magnétique OM-1 Aluminum Cassette Synth: 8 Stereo 65k Acoustic Sound Tapes, DC Capstan Inertia, Wow/Flutter, IEC 120µs Oxide, AM/FM Radio, FSR Pad & 8" Ribbon |
| 29 | **Sub Station II** | Modern Synths | Novation Bass Station II Swifty Edition: Dual DCO + Hard Sync + Phase-Locked Sub + Ring Mod, Dual Classic/Acid 24dB Filter, Overdrive/Distortion, Osc FM & AFX Mode |

---

### 3D Hardware UI Gallery (All 30 Instruments)

| Sub Station II (Swifty Edition Analog Mono/Para) | Magne OM-1 (Aluminum Cassette & AM/FM Radio) |
|---|---|
| ![Sub Station II](docs/screenshots/sub_station_ii.png) | ![Magne OM-1](docs/screenshots/magne_om1.png) |

| Brute 12 (12-Voice Analog Morph + 3D Morphée) | Grand M (Bauhaus Semi-Modular + 905 Spring) |
|---|---|
| ![Brute 12](docs/screenshots/brute_12.png) | ![Grand M](docs/screenshots/grand_m.png) |

| Titan X8 (Discrete SEM + CEM3320 Flagship) | Clav (Hohner Clavinet D6 + Mu-Tron III) |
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

### What's New in `v1.3.0` (30-Synth Major Expansion + Full-Suite Acoustic DSP Upgrade)
- **8 Brand-New Dedicated Synthesizers (+38 Presets -> 30 Synths / 133 Studio Presets)**:
  - **`Sub Station II`** *(Modern Synths)*: Novation Bass Station II Swifty Edition — Dual Analog DCOs, Hard Sync, Phase-Locked CMOS Sub, Ring Mod, Dual 2×-OS Classic (`12/24 dB LP/BP/HP`) & Acid (`24 dB Diode Ladder`) filters, Pre-Filter Overdrive, Audio-Rate `OSC FILTER MOD`, Post-Filter Distortion, 2-Voice Paraphonic Mode, and Aphex Twin **v4.14 AFX Mode** + authentic Swifty Grafix silver/cyan/amber-gold 3D UI.
  - **`Magne OM-1`** *(Experimental Synths)*: Onde Magnétique OM-1 Aluminum Cassette Synth — 8 true-stereo 65k-sample acoustic Sound Tapes sculpted through real body/vocal formant banks (`01 Flute`, `01 Male Vox`, `02 Mello Strings`, `03 Worn Tape`, `04 Granular Piano`, `05 String 5ths`, `08 Cristal Baschet`, `09 Cello/Reed`), physical DC capstan motor inertia, wow/flutter, IEC 120µs ferric oxide hysteresis, built-in AM/FM superheterodyne radio receiver, spinning live cassette bay, Interlink FSR pad, 8 playable white faceplate keys & 8" pitch ribbon.
  - **`Brute 12`** *(Modern Synths)*: Arturia PolyBrute 12 — ADAA Metalizer wavefolder, continuous Steiner-Parker 12dB + 24dB Ladder dual filter, Brute Factor, Morph A/B, interactive 3D walnut Morphée pad, FullTouch MPE & 12×8 matrix OLED.
  - **`Grand M`** *(Modern Synths)*: Moog Grandmother — Bauhaus color-blocked semi-modular analog mono with 2×-OS CP3 asymmetric mixer, 2×-OS ZDF 904A 24dB ladder, 6 quick-patch routings & built-in 905 3-spring reverb tank.
  - **`Titan X8`** *(Modern Synths)*: Oberheim OB-X8 — 8-voice flagship discrete analog with all 6 filters (`OB-X SEM` 12dB LP/HP/BP/Notch + `CEM3320` 12/24dB), OB-X X-Mod, bi-timbral Double mode & live programmer OLED.
  - **`Clav`** *(Physical Modeling Synths)*: 1971 Hohner Clavinet D6 — Dual-polarization stiff steel waveguide string, A/B/C/D pickup matrix, 4 parallel Hohner rocker EQ filters, sliding cotton-yarn mute bar, key-off un-fretting twang, built-in Mu-Tron III auto-wah & Fender Twin tube amp.
  - **`Hyper Twin`** *(Modern Synths)*: UDO Super Gemini — 20-voice dual-layer binaural FPGA 7-core Super-Wave + Dual 2×-OS ZDF `SSI2144` VCF + interactive touch ribbon.
  - **`Phase Z1`** *(Iconic Synths)*: 1984 Casio CZ-101 — Authentic 8-wave Phase Distortion engine (`SAW..RS3`), DCW/DCO/DCA envelopes, 4-mode Dual Line, Ring/Noise Mod & 14-bit DAC.
- **Categorized 5-Submenu Instrument Library**: Cleanly organized into **Iconic Synths**, **Modern Synths**, **Vocal Synths**, **Physical Modeling Synths**, and **Experimental Synths** — with synchronized DAW preset recall and full `0..29` Gemini AI auto-routing.
- **Suite-Wide Acoustic Sound Quality Upgrade Across All 30 Synthesizers**:
  - Upgraded classic LP24/SVF filters to **2×-OS ZDF**, added **TB-303 C20 feedback HPF**, **PolyBLAMP** band-limited triangles, **Cubic Hermite** interpolation in Chorus/Delay/BBD, per-sample parameter smoothing across all 16 dedicated engines (zero zipper noise), **ADAA** Metalizer anti-aliasing, **True-Stereo 2×-OS SSM2045** on Page IIx, and **ZDF SSI2144** on Hyper Twin.
- **Verified by 158 Automated Forensic Tests (`158/158 PASS, 0 failed`)**:
  - Exact tuning (`~1.4 cents`), **44.1 / 96 / 192 kHz** sample-rate invariance, **0 hard-clips** across all **133 presets**, **0 overlapping / out-of-bounds controls** across all **30 hardware UIs**, **2.04 MB RAM per extra track**, and **~1.1%–7.8% single-core CPU**.

### Model V — Full CHIMERA Physical-Modeling Vocal Synth
- **5 Complete CHIMERA Modes**: `PLAY` (vowel/tract anatomy), `SING` (TR/EN/ES/FI lyrics), `SPEAK` (multi-language TTS), `BEATBOX` (10 mouth-drum pads + 7 presets), and `CREATURES` (`Songbird, Seal, Alligator, Elephant, Cat, Sperm Whale`).
- **Photorealistic Interactive Live Lip-Sync Studio Lips**: Lock-free double-buffered telemetry with **0% idle UI CPU**, powered by a custom-tuned 1× 32 kHz FDTD vocal engine (**~2.4% AVG CPU** @ 48 kHz / 128 buffers).

### Gemini AI Sound Designer
- **Auto-Model Discovery & Automatic Fallback**: Fetches the latest Gemini models on API key entry, defaults to the newest **Flash-Lite**, and falls back automatically on HTTP `429` / `503` / overload.
- **Closed-Loop Acoustic Audition**: Offline ~4 ms stereo audition via **Cycfi Q BACF** + **Signalsmith FFT** with automatic Pass 2 self-critique.
- **Audio-to-Synth (DAW Drag & Drop)**: Drop `.wav`, `.aiff`, `.mp3`, `.flac`, or `.ogg` clips directly onto Larus to extract 16 harmonics, ADSR, cutoff & pitch and resynthesize a playable patch.
- **EVOLVE, 4x Variations, Smart Macros & One-Click Polish Chips**: `WARMER`, `BRIGHTER`, `WIDER`, `PUNCHIER`, `80s VHS`, `CLEANER`.

### Pro Studio DSP & 9 MIT / BSD-3 Open-Source Libraries
- **Custom C++20 Synth Engines**: All 29 native synthesizer DSP engines are hand-crafted in C++20 inside `Source/DSP/`.
- **9 Integrated MIT / BSD-3 Libraries**: `Signalsmith DSP & Stretch` (FFT & Shimmer), `Airwindows` (`PurestDrive` & `ToTape6`), `RTNeural` (12AX7 triode tube), `Voxengo r8brain-free-src` (24-bit resampler), `Cycfi Q` (BACF pitch detector), `CHIMERA Vocal Synth` (Rust FDTD airway engine), `Sudara melatonin_blur` & `FigBug Gin` (CPU-accelerated UI depth with `JUCE_DIRECT2D=0`).
- **Studio Specs**: **133 studio factory presets** across **30 synthesizers**, full **MPE**, Mod Wheel expression, 16-step Arp/Chord/Strum/Scale Lock, 10-pedal FX rack, 24-bit WAV Resampler, Undo/Redo, A/B Compare, XY Morph & MIDI Learn.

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

# 2. Configure, build & verify all 158 automated tests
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
