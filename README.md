# LARUS — 17-Synth AI Studio Suite (VST3 / VSTi / Standalone)

**Larus** is an open-source C++20 / JUCE 8 multi-instrument synthesizer suite combining a flagship **6-Engine Hybrid Synthesizer (Larus Default)**, **15 dedicated vintage analog & digital workstation emulations** — including the new **Page IIx** (3D Green-Phosphor CRT + Light-Pen digital sampling workstation), **Hexa 6** (SSM2044 + MN3004 3-phase BBD ensemble poly), **Clavier II** (band-limited 24-harmonic Additive+FM 4-partial workstation), **Vektor 7** (6-operator digital FM), and **Nomad II** (duophonic analog lead & S&H) — plus **Model V (CHIMERA Vocal V)** physical-modeling vocal, singing, TTS speech, beatbox & creature synthesizer. All **17 instruments** are natively powered by **Google Gemini AI** with automatic instrument selection, closed-loop acoustic auditioning, DAW drag-and-drop **Audio-to-Synth**, and **9 MIT / BSD-3 pro audio DSP & UI libraries**.

![Larus Page IIx — 3D Green-Phosphor CRT Monitor & Interactive Light-Pen Workstation](docs/screenshots/page_iix.png)

---

## Download (Windows x64)

Grab the latest one-click Windows installer from [**GitHub Releases**](../../releases/latest):

- **`Larus-v1.2.1-Windows-Setup.exe`** — Installs **VST3** (`C:\Program Files\Common Files\VST3`), **VST2 / VSTi** (`Larus.dll`), and **Standalone** (`Larus.exe`) with Start Menu & Desktop shortcuts.

---

## 17 Synthesizers in One Desk Suite

Describe any sound in **English, Turkish, or any language** and Gemini AI automatically picks the best-matching synthesizer from the **17-instrument library** and transforms both the DSP engine and desktop hardware UI in real time:

| # | Instrument | Era / Inspired By | Dedicated DSP & Hardware Architecture |
|:-:|:---|:---|:---|
| 0 | **Larus Default** | Flagship 6-Engine Hybrid | Analog VA, Mipmapped Wavetable, 2-Op FM, Karplus-Strong Physical Pluck, 16-Harmonic Additive, Signalsmith Granular |
| 1 | **Oracle V** | Classic 5-Voice Poly Analog | 5-Voice Warm Analog Poly, Poly-Mod & 24dB Lowpass |
| 2 | **Helios 8** | Classic 8-Voice Japanese Poly | 8-Voice Dual-VCO Cross-Mod Poly, 12/24dB Switchable VCF & Ensemble |
| 3 | **Solstice 80** | Classic Expressive Ribbon Poly | Dual-Path Expressive Ribbon Poly Console with 12dB HPF + LPF & Hall |
| 4 | **Aurelia 106** | Classic 6-Voice DCO + BBD Poly | 6-Voice DCO Analog + Iconic Dual-BBD Stereo Chorus I / II |
| 5 | **Titan Xa** | Classic Wide-Pan Brass Poly | 8-Voice Wide-Pan Brass Poly with 12dB SEM / 24dB Curtis Filter |
| 6 | **Monolith D** | Classic 3-Osc Ladder Mono | 3-Oscillator 24dB Nonlinear ZDF Transistor Ladder Monosynth |
| 7 | **Patchwerk 2600** | Classic Semi-Modular Console | Semi-Modular 3-VCO Console with Ring-Mod, 4012 VCF & 3.5mm Patchbay |
| 8 | **Viper 20** | Classic Dual-Peak Semi-Modular | Dual-Peak Screaming HPF + LPF Semi-Modular Monosynth with Korg-35 Grit |
| 9 | **Acidline 303** | Classic 18dB Diode Acid Machine | 18dB Diode-Ladder Acid Bassline Machine + Interactive 16-Step Sequencer |
| 10 | **Pulse 101** | Classic Sub-Divider Monosynth | Snappy VCO + Sub-Divider Monosynth for Electro & Techno |
| 11 | **Model V** | **CHIMERA Vocal V** (Rust FDTD) | Physical Airway Vocal Synth (**PLAY / SING / SPEAK / BEATBOX / CREATURES**), TR/EN/ES/FI lyrics & TTS + Live Interactive Studio Lips UI |
| 12 | **Nomad II** | Classic 70s Duophonic Lead | 2-Voice Duophonic Analog Lead, Hard Sync, Ring Mod, S&H -> VCF, 4075/4023 VCF + 20 LED Faders |
| 13 | **Vektor 7** | Classic 1983 6-Op Digital FM | Dedicated 6-Operator Phase-Modulation FM Engine, 8 Classic Algorithms, YM21280 Op6 Feedback + Live Green LCD Block Diagram |
| 14 | **Clavier II** | Classic 1980 24H Additive+FM | 6-Mip Band-Limited 24-Harmonic Additive + Key-Scaled Pure-Sine FM 4-Partial Engine + Glowing Red 24H LED Monitor & ORK Bank |
| 15 | **Hexa 6** | Classic 1981 6-Voice SSM Poly | Dedicated 2x-OS ±5V `SSM2044` 4-Pole Liquid OTA Filter + Authentic `MN3004` 3-Phase (0°/120°/240°) Dual-LFO BBD Ensemble / Chorus / Phaser |
| 16 | **Page IIx** | Classic 1983 3D Green-CRT Sampler | 8-Voice 32-Harmonic Time-Spectral Engine + Variable Clock (9.5–36 kHz) + Companded 8-Bit DAC + `SSM2045` Tracking Filter + Photorealistic 3D Green CRT & Light Pen |

### Hardware UI Gallery

| Page IIx (3D Green CRT & Light Pen) | Hexa 6 (SSM2044 + MN3004 BBD Ensemble) |
|---|---|
| ![Page IIx](docs/screenshots/page_iix.png) | ![Hexa 6](docs/screenshots/hexa_6.png) |

| Clavier II (24-Harmonic Additive + FM) | Vektor 7 (6-Op Digital FM + Live LCD) |
|---|---|
| ![Clavier II](docs/screenshots/clavier_ii.png) | ![Vektor 7](docs/screenshots/vektor_7.png) |

| Nomad II (Duophonic 20-LED Fader Lead) | Model V (CHIMERA Vocal V + Studio Lips) |
|---|---|
| ![Nomad II](docs/screenshots/nomad_ii.png) | ![Model V](docs/screenshots/model_v.png) |

| Larus Default (Obsidian Dark) | AI Studio & XY Vector Morph Bay |
|---|---|
| ![Larus Default](docs/screenshots/larus_default.png) | ![AI Studio](docs/screenshots/ai_studio.png) |

| Monolith D | Helios 8 |
|---|---|
| ![Monolith D](docs/screenshots/monolith_d.png) | ![Helios 8](docs/screenshots/helios_8.png) |

| Titan Xa | Acidline 303 |
|---|---|
| ![Titan Xa](docs/screenshots/titan_xa.png) | ![Acidline 303](docs/screenshots/acidline_303.png) |

---

## Key Features

### What's New in v1.2.1 (Circuit-Accuracy, Real-Time Safety & Playability Polish)
- **Authentic Nonlinear Circuit Filter Topologies**:
  - **`Acidline 303`**: True **2×-oversampled ZDF 18 dB/oct 4-stage coupled diode-ladder filter** (`C1 = C/2`) with in-loop asymmetric diode squelch + `ACCENT` knob capacitor bite.
  - **`Viper 20`**: True **2×-oversampled Korg-35 Sallen-Key LPF & HPF** solving asymmetric silicon-diode feedback clipping **inside the resonant loop** via a strictly monotone 2-step Newton solver.
  - **`Monolith D`**: **CP3 discrete asymmetric mixer overdrive** + **2×-oversampled 4-stage per-pole `tanh` transistor ladder** with linear 2× upsampling and Nyquist-null decimation.
  - **Per-Chip Analog Voicings**: Dedicated `ProphetOTA` (`Oracle V`), `RolandIR3109` (`Helios 8`, `Aurelia 106`, `Pulse 101`), `YamahaIG00156` + Poly-Aftertouch Sub-Vibrato (`Solstice 80`), `OberheimCEM` + authentic 8-voice deterministic pan trim map (`Titan Xa`), `Arp4012` + dual-spring tank voicing & true **balanced Ring Modulator** (`Patchwerk 2600` & `Nomad II`), plus active hardware output air/walnut shelf voicing (`highShelfAir`).
- **True `MN3009` Dual-BBD Chorus I/II (`Aurelia 106`) & Phase-Locked CMOS Sub-Divider (`Pulse 101` / `Aurelia 106`)**: Anti-phase triangle-LFO BBD clock modulation, `+5.5 dB` pre-emphasis, 2-pole Butterworth AA/reconstruction filters (`9.6 kHz`), soft MN3009 headroom saturation, Cubic Hermite delay readout, exact de-emphasis, and zero-drift CMOS flip-flop sub-divider.
- **Playability & Numerical Precision Fixes across All 17 Synths**:
  - **Mono / Legato Last-Note-Priority Held-Note Stack** for authentic Minimoog / 303 / MS-20 / SH-101 / ARP trills and slides.
  - **Sub-Oscillator Pitch Tracking** now follows Mod Wheel vibrato, MPE per-note slides, Vintage Drift & aftertouch cleanly.
  - **Band-Limited Hard Sync (`Warp_Sync`)** master-reset PolyBLEP, **Carson-rule anti-aliased FM** (`Larus Default`) & **DX7 Keyboard Level Scaling** (`Vektor 7`), linear 2× OS + Cubic Hermite BBD upgrades (`Hexa 6`, `Page IIx`), per-stage ADSR sample-rate caching, and full **44.1 / 48 / 96 / 192 kHz** sample-rate invariance (including `ToTape6` and `Polysix` 4096-sample BBD buffer).
  - **Zero Audio-Thread Heap Allocations & Full DAW State Recall**: Pre-allocated Comb/Physical/BBD buffers, pre-warmed `Clavier II` & `Page IIx` ROMs, and full DAW project save/recall for **Model V** lyrics, language, creature & beatbox preset — verified by an **80-test** adversarial C++ torture suite (`44.1/96/192 kHz`, variable host buffers `1..1024`, 160-block fuzzing, `-164 dB` silence convergence).

### What's New in v1.2.0
- **`Page IIx` (3D Green-Phosphor CRT Digital Sampling Workstation)**: Full sculpted 1983 cream-putty 3D CRT monitor with dual 8-inch floppy drives, docked aluminum Light Pen, curved P31 green-phosphor glass + scanlines, interactive **Page D 3D Isometric Spectral Waterfall**, **Page 6 Waveform Monitor**, **Page 4 Light-Pen 32-Harmonic Painter**, and 8 clickable `.VC` disk voices (`ARR1`, `ORCH5`, `SARARR`, `FLUTE`, `CELLO`, `GLASS`, `BRASS`, `AI32H`) running through a variable-rate companded 8-bit DAC and 2×-oversampled `SSM2045` analog tracking filter (**~2.43% AVG CPU**).
- **`Hexa 6` (SSM2044 + MN3004 BBD Ensemble 6-Voice Poly)**: Dedicated PolyBLEP VCO + independent PWM LFO + phase-locked `-1/-2 Oct` square sub + thick Unison mode + 2×-oversampled ±5V `SSM2044` 4-pole creamy liquid OTA filter + authentic **0°/120°/240° 3-phase dual-LFO MN3004 BBD String Ensemble**, Stereo Chorus & 6-stage analog Phaser (**~1.85% AVG CPU**).
- **`Clavier II` (Band-Limited 24-Harmonic Additive + FM 4-Partial Workstation)**: 6-octave mipmapped Lanczos-windowed 24-harmonic additive ROM paired with Carson-rule key-scaled pure-sine FM (zero aliasing, zero bitcrush noise across C2–C6!), walnut & crimson-red ORK hardware console with live 24-harmonic LED spectrum monitor.
- **`Vektor 7` (Dedicated 6-Operator Digital FM Synthesizer)**: Genuine 6-operator phase-modulation DSP engine with 8 iconic FM algorithms, YM21280 2-sample averaged Op6 self-feedback, harmonic & inharmonic bell ratios, velocity-to-FM index, charcoal/mint-teal console & live backlit green 16×2 LCD + 6-operator algorithm block diagram.
- **`Nomad II` (Duophonic Analog Lead & S&H Synth)**: 2-voice duophonic / legato architecture with VCO2 hard-sync, ring-mod/cross-FM, Sample & Hold -> VCF, switchable 4075 (24dB) / 4023 (12dB) VCF + HPF, and black-and-orange 20 LED-fader console.
- **Complete 17-Instrument Gemini AI Integration (incl. Full Model V Control)**: Gemini AI now knows every parameter of **all 17 instruments**, routes bilingual prompts automatically (`Nomad II`, `Vektor 7`, `Clavier II`, `Hexa 6`, `Page IIx`, `Model V`), paints custom 24H/32H harmonics straight into `Clavier II` / `Page IIx`, and directly controls **Model V**'s `lyrics`, `lang` (`TR/EN/ES/FI`), `creature_idx` (`0..5`), and `beat_preset` (`0..6`).

### Model V — Full CHIMERA Physical-Modeling Vocal Synth
- **5 Complete CHIMERA Modes**: `PLAY` (vowel/tract anatomy), `SING` (TR/EN/ES/FI lyrics), `SPEAK` (multi-language TTS), `BEATBOX` (10 mouth-drum pads + 7 presets), and `CREATURES` (`Songbird, Seal, Alligator, Elephant, Cat, Sperm Whale`).
- **Photorealistic Interactive Live Lip-Sync Studio Lips**: Lock-free double-buffered telemetry with **0% idle UI CPU**, powered by a custom-tuned 1× 32 kHz FDTD vocal engine (**~2.40% AVG CPU** @ 48 kHz / 128 buffers).

### Gemini AI Sound Designer
- **Auto-Model Discovery & Automatic Fallback**: Fetches the latest Gemini models on API key entry, defaults to the newest **Flash-Lite**, and falls back automatically on HTTP `429` / `503` / overload.
- **Closed-Loop Acoustic Audition**: Offline ~4 ms stereo audition via **Cycfi Q BACF** + **Signalsmith FFT** with automatic Pass 2 self-critique.
- **Audio-to-Synth (DAW Drag & Drop)**: Drop `.wav`, `.aiff`, `.mp3`, `.flac`, or `.ogg` clips directly onto Larus to extract 16 harmonics, ADSR, cutoff & pitch and resynthesize a playable patch.
- **EVOLVE, 4x Variations, Smart Macros & One-Click Polish Chips**: `WARMER`, `BRIGHTER`, `WIDER`, `PUNCHIER`, `80s VHS`, `CLEANER`.

### Pro Studio DSP & 9 MIT / BSD-3 Open-Source Libraries
- **Custom C++20 Synth Engines**: All 16 synthesizer DSP engines (6-engine flagship, ZDF Moog Ladder, Diode 303, 6-Op FM, 6-mip 24H Additive+FM, SSM2044 + 3-Phase MN3004 BBD Ensemble, 32H Time-Spectral + SSM2045) are hand-crafted in C++20 inside `Source/DSP/`.
- **9 Integrated MIT / BSD-3 Libraries**: `Signalsmith DSP & Stretch` (FFT & Shimmer), `Airwindows` (`PurestDrive` & `ToTape6`), `RTNeural` (12AX7 triode tube), `Voxengo r8brain-free-src` (24-bit resampler), `Cycfi Q` (BACF pitch detector), `CHIMERA Vocal Synth` (Rust FDTD airway engine), `Sudara melatonin_blur` & `FigBug Gin` (CPU-accelerated UI depth with `JUCE_DIRECT2D=0`).
- **Studio Specs**: **75 studio factory presets** across **17 synthesizers**, full **MPE**, Mod Wheel expression, 16-step Arp/Chord/Strum/Scale Lock, 10-pedal FX rack, 24-bit WAV Resampler, Undo/Redo, A/B Compare, XY Morph & MIDI Learn.
- **Verified Performance**: **~1.7%–7.1% single-core CPU** @ 48 kHz / 128 buffers, **~1.92 MB RAM per track** (zero audio-thread heap allocations), **0 hard-clipped samples**, verified by an automated **80-test** C++ verification & torture suite.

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

# 2. Configure, build & verify all 69 automated tests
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
