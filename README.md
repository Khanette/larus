# LARUS — 12-Synth AI Studio Suite (VST3 / VSTi / Standalone)

**Larus** is an open-source C++20 / JUCE 8 multi-instrument synthesizer suite combining a flagship **6-Engine Hybrid Synthesizer (Larus Default)**, **10 classic analog hardware emulations**, and the new **Model V (CHIMERA Vocal V)** physical-modeling vocal, singing, TTS speech, beatbox & creature synthesizer — all powered by **Google Gemini AI** with automatic instrument selection, closed-loop acoustic auditioning, DAW drag-and-drop **Audio-to-Synth**, and **9 MIT / BSD-3 pro audio DSP & UI libraries**.

![Larus Model V — CHIMERA Physical Airway Vocal & Singing Synth](docs/screenshots/model_v.png)

---

## Download (Windows x64)

Grab the latest one-click Windows installer from [**GitHub Releases**](../../releases/latest):

- **`Larus-v1.1.0-Windows-Setup.exe`** — Installs **VST3** (`C:\Program Files\Common Files\VST3`), **VST2 / VSTi** (`Larus.dll`), and **Standalone** (`Larus.exe`) with Start Menu & Desktop shortcuts.

---

## 12 Synthesizers in One Desk Suite

Describe any sound in **English, Turkish, or any language** and Gemini AI automatically selects the best-matching synthesizer from the 12-instrument library and transforms the desktop hardware UI in real time:

| # | Instrument | Inspiration / Engine | Architecture |
|:-:|:---|:---|:---|
| 0 | **Larus Default** | Flagship 6-Engine Hybrid | Analog VA, Mipmapped Wavetable, 2-Op FM, Karplus-Strong Physical Pluck, 16-Harmonic Additive, Signalsmith Granular |
| 1 | **Oracle V** | Prophet-5 | 5-Voice Warm Analog Poly, Poly-Mod & 24dB Lowpass |
| 2 | **Helios 8** | Jupiter-8 | 8-Voice Dual-VCO Cross-Mod Poly, 12/24dB Switchable VCF & Ensemble |
| 3 | **Solstice 80** | Yamaha CS-80 | Dual-Path Expressive Ribbon Poly Console with 12dB HPF + LPF & Hall |
| 4 | **Aurelia 106** | Roland Juno-60 / 106 | 6-Voice DCO Analog + Iconic Dual-BBD Stereo Chorus I / II |
| 5 | **Titan Xa** | Oberheim OB-Xa | 8-Voice Wide-Pan Brass Poly with 12dB SEM / 24dB Curtis Filter |
| 6 | **Monolith D** | Minimoog Model D | 3-Oscillator 24dB Nonlinear ZDF Transistor Ladder Monosynth |
| 7 | **Patchwerk 2600** | ARP 2600 | Semi-Modular 3-VCO Console with Ring-Mod, 4012 VCF & 3.5mm Patchbay |
| 8 | **Viper 20** | Korg MS-20 | Dual-Peak Screaming HPF + LPF Semi-Modular Monosynth with Korg-35 Grit |
| 9 | **Acidline 303** | Roland TB-303 | 18dB Diode-Ladder Acid Bassline Machine + Interactive 16-Step Sequencer |
| 10 | **Pulse 101** | Roland SH-101 | Snappy VCO + Sub-Divider Monosynth for Electro & Techno |
| 11 | **Model V** | **CHIMERA Vocal V** (Rust FDTD) | Physical Airway Vocal Synth (**PLAY / SING / SPEAK / BEATBOX / CREATURES**), 3 Bodies (Male/Female/Child), TR/EN/ES/FI lyrics & TTS + Live Interactive Studio Lips UI |

### Hardware UI Gallery

| Larus Default (Obsidian Dark) | Model V (CHIMERA Vocal V) |
|---|---|
| ![Larus Default](docs/screenshots/larus_default.png) | ![Model V](docs/screenshots/model_v.png) |

| Monolith D (Model D) | Helios 8 (Jupiter-8) |
|---|---|
| ![Monolith D](docs/screenshots/monolith_d.png) | ![Helios 8](docs/screenshots/helios_8.png) |

| Titan Xa (OB-Xa) | Acidline 303 (TB-303) |
|---|---|
| ![Titan Xa](docs/screenshots/titan_xa.png) | ![Acidline 303](docs/screenshots/acidline_303.png) |

| Viper 20 (MS-20) | AI Studio & XY Vector Morph Bay |
|---|---|
| ![Viper 20](docs/screenshots/viper_20.png) | ![AI Studio](docs/screenshots/ai_studio.png) |

---

## Key Features

### Model V — Full CHIMERA Physical-Modeling Vocal Synth
- **5 Complete CHIMERA Modes** inside an analog studio hardware console:
  - **`PLAY`**: Direct vocal tract & vowel control (`EE / EH / AH / OH / OO / UH`) + smooth legato vocal glide.
  - **`SING`**: Multi-language singing (`TR / EN / ES / FI`) with live lyrics box, legato & melisma.
  - **`SPEAK`**: Full multi-language text-to-speech (`SPEAK NOW` button or MIDI pitch-tracked speech).
  - **`BEATBOX`**: 10 live physical mouth-drum pads (`B, K, Pf, !, ^K, P!, t, tss, kch, m`) + 7 built-in beat presets + `RUN BEAT` sequencer.
  - **`CREATURES`**: All 6 physical creatures (`Songbird, Seal, Alligator, Elephant, Cat, Sperm Whale`) + `CALL 1/2/3` triggers.
- **3 Pre-Warmed Bodies** (`Male`, `Female`, `Child` — zero-alloc switching) + `VOICED` (whisper toggle) + 12 analog vocal tract/glottis/space controls (`JAW, LIP RND, TENSION, BREATH, RING/BRT, NASAL, LARYNX, ROUGH/FRY, VIB RATE, VIB DPTH, HALL MIX, SHIMMER`).
- **Photorealistic Interactive Live Lip-Sync Studio Lips**: Drag horizontally (`OO ↔ EE` spread/round + tongue front/back) or vertically (mouth open/close) directly on the lips; 100% lock-free double-buffered telemetry with **0% idle UI CPU**.
- **Ultra-Optimized FDTD Vocal Engine**: Custom-tuned 1× 32 kHz FDTD (16 kHz vocal bandwidth, zero FIR decimator overhead, precomputed wall/node constants, fast Padé acoustic branch solver, single-pass geometry raycast) — **~2.32% AVG / 5.93% PEAK single-core CPU** @ 48 kHz / 128-sample buffers (~10× faster than baseline). Lazy-initialized so other instruments pay **0 bytes RAM & 0% CPU**.

### Gemini AI Sound Designer
- **Auto-Model Discovery & Automatic Fallback**: Enter your Gemini API key once — Larus fetches the newest models, defaults to the latest **Flash-Lite**, and automatically falls back across the ranked model queue on HTTP `429` / `503` / overload errors.
- **Automatic 12-Instrument Routing**: AI analyzes your prompt (in English, Turkish, or any language) and switches both the DSP engine and hardware faceplate to the ideal synthesizer (including Model V lyrics & vocal mode!).
- **Closed-Loop Acoustic Audition**: Every AI draft is rendered offline inside Larus (~4 ms), analyzed via **Cycfi Q BACF pitch detection** + **Signalsmith FFT** + RMS/stereo-width metering, and automatically refined in Pass 2 if acoustic flaws are detected.
- **Audio-to-Synth (DAW Drag & Drop)**: Drag any `.wav`, `.aiff`, `.mp3`, `.flac`, or `.ogg` audio clip straight from Ableton Live or your OS onto Larus to extract 16 harmonics + ADSR + cutoff + pitch (55 Hz bass detected at 54.9996 Hz!) and resynthesize a playable patch.
- **EVOLVE, 4x Variations, Smart Macros & One-Click Polish Chips**: Refine existing patches with `EVOLVE`, audition 4 distinct architectural variations, or tap `WARMER`, `BRIGHTER`, `WIDER`, `PUNCHIER`, `80s VHS`, `CLEANER`.

### Pro Studio DSP & 9 MIT / BSD-3 Open-Source Libraries
- **Signalsmith DSP & Stretch** (MIT): High-precision FFT spectral analysis & studio-grade polyphonic pitch/time stretching in Granular Sampler.
- **Airwindows** (MIT): Genuine `PurestDrive` dynamic analog saturation & `ToTape6` reel-to-reel magnetic tape warmth in the 10-Pedal FX Rack.
- **RTNeural** (BSD-3): Real-time 12AX7 Triode vacuum-tube neural saturation stage.
- **Voxengo r8brain-free-src** (MIT): 24-bit audiophile zero-aliasing sample rate conversion for sample import & analysis.
- **Cycfi Q** (MIT): Bitstream Autocorrelation (BACF) sub-cent fundamental pitch detector for Audio-to-Synth.
- **CHIMERA Vocal Synth** (MIT): Full Rust physical-modeling airway engine bridged via `third_party/chimera_ffi`.
- **Sudara melatonin_blur** (MIT) & **FigBug Gin** (BSD-3): SIMD CPU hardware shadows (`MELATONIN_BLUR_USE_DIRECT2D=0`) & studio vignette depth with zero Direct2D RAM overhead.
- **Studio Architecture**: 6 synthesis engines, 32-harmonic custom wavetable editor, drawable MSEG LFOs, true 4-pole ZDF Moog ladder, dual serial/parallel filters, 10-pedal FX rack (incl. 8-Ch Hadamard FDN Concert Hall, Dual-BBD Chorus, Shimmer, VHS Tape, OTT, Sidechain Pump), **55 studio factory presets**, full **MPE**, Mod Wheel expression, 16-step Arp/Chord/Strum/Scale Lock, built-in 24-bit WAV Resampler, Undo/Redo, A/B Compare, XY Morph & MIDI Learn.
- **Verified Performance**: **~1.7%–6.0% single-core CPU** across lush Strings/Choir/Pad/Vocal presets @ 48 kHz / 128 buffers, **~1.27 MB RAM per track**, **zero hard-clipped samples**, verified by an automated **68-test** C++ verification suite.

---

## Building From Source (Windows / CMake + Rust)

### Requirements
- **Windows 10 / 11 (x64)**
- **CMake 3.22+**
- **Visual Studio 2019 / 2022** (Desktop development with C++)
- **Rust / Cargo** (to compile `third_party/chimera_ffi` staticlib for Model V)
- *(JUCE 8.0.6 and all C++ MIT/BSD-3 third-party libraries are automatically fetched via CMake `FetchContent` if not present locally in `third_party/`.)*

### Build Commands
```powershell
# 1. Build the CHIMERA Rust staticlib (uses MSVC static CRT to match Larus /MT)
$env:RUSTFLAGS = "-C target-feature=+crt-static,+sse4.2,+avx"
cargo build --manifest-path third_party/chimera_ffi/Cargo.toml --release

# 2. Configure, build & verify all 68 automated tests
cmake -S . -B build
cmake --build build --config Release --target Larus_VST3 Larus_VST Larus_Standalone LarusTests
.\build\Release\LarusTests.exe
```

To build the self-contained Windows Setup `.exe` installer:
```powershell
cmake -E chdir dist cmake -E tar c build/LarusPayload.zip --format=zip VST3 VSTi Standalone
cmake -S . -B build
cmake --build build --config Release --target LarusSetup
```

---

## License

Released under the [MIT License](LICENSE). All integrated third-party DSP & UI libraries (`Signalsmith DSP/Stretch`, `Airwindows`, `RTNeural`, `Gin`, `r8brain-free-src`, `Cycfi Q`, `melatonin_blur`, `CHIMERA Vocal Synth`) are permissive **MIT / BSD-3** licensed. *(JUCE 8 is licensed separately under its own open-source/commercial terms.)*
