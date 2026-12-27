# LARUS — 11-Synth AI Studio Suite (VST3 / VSTi / Standalone)

**Larus** is an open-source C++17 / JUCE 8 multi-instrument synthesizer suite combining a flagship **6-Engine Hybrid Synthesizer (Larus Default)** with **10 classic analog hardware emulations** — all powered by **Google Gemini AI** with automatic instrument selection, closed-loop acoustic auditioning, and DAW drag-and-drop **Audio-to-Synth** resynthesis.

![Larus Default — Obsidian Dark Hardware](docs/screenshots/larus_default.png)

---

## Download (Windows x64)

Grab the latest one-click Windows installer from [**GitHub Releases**](../../releases/latest):

- **`Larus-v1.0.1-Windows-Setup.exe`** — Installs **VST3** (`C:\Program Files\Common Files\VST3`), **VST2 / VSTi** (`Larus.dll`), and **Standalone** (`Larus.exe`) with Start Menu & Desktop shortcuts.

---

## 11 Synthesizers in One Desk Suite

Describe any sound in **English, Turkish, or any language** and Gemini AI automatically selects the best-matching synthesizer from the 11-instrument library and transforms the desktop hardware UI in real time:

| # | Instrument | Classic Inspiration | Architecture |
|:-:|:---|:---|:---|
| 0 | **Larus Default** | Flagship 6-Engine Hybrid | Analog VA, Mipmapped Wavetable, 2-Op FM, Karplus-Strong Physical Pluck, 16-Harmonic Additive, 6-Grain Granular |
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

### Hardware UI Gallery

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

### Gemini AI Sound Designer
- **Auto-Model Discovery & Automatic Fallback**: Enter your Gemini API key once — Larus fetches the newest models, defaults to the latest **Flash-Lite**, and automatically falls back across the ranked model queue on HTTP `429` / `503` / overload errors.
- **Automatic Instrument Routing**: AI analyzes your prompt (in English, Turkish, or any language) and switches both the DSP engine and hardware faceplate to the ideal synthesizer.
- **Closed-Loop Acoustic Audition**: Every AI draft is rendered offline inside Larus (~4 ms), analyzed via FFT/RMS/stereo-width metering, and automatically refined in Pass 2 if acoustic flaws (muffled cutoff, weak sub, narrow mono, quiet level) are detected.
- **Audio-to-Synth (DAW Drag & Drop)**: Drag any `.wav`, `.aiff`, `.mp3`, `.flac`, or `.ogg` audio clip straight from Ableton Live or your OS onto Larus to extract 16 harmonics + ADSR + cutoff + pitch and resynthesize a playable patch.
- **EVOLVE, 4x Variations, Smart Macros & One-Click Polish Chips**: Refine existing patches with `EVOLVE`, audition 4 distinct architectural variations, or tap `WARMER`, `BRIGHTER`, `WIDER`, `PUNCHIER`, `80s VHS`, `CLEANER`.

### Studio DSP & Performance
- **6 Synthesis Engines** + **32-Harmonic Custom Wavetable Editor** + **Drawable Custom MSEG LFOs**.
- **True 4-Pole Nonlinear ZDF Moog Ladder (`LP 24dB`)**, Dual Serial/Parallel Filters (SEM LP12, HP12/24, BP12, Notch, Damped Comb, 5-Vowel Formant).
- **10-Pedal Studio FX Rack**: Dual-BBD Juno Ensemble Chorus, 2x Oversampled Tube/Tape/Cab/SP-1200 Crush Distortion, 6-Stage Optical Phaser, Space-Echo Ping-Pong Delay, **8-Channel Modulated Hadamard FDN Concert Hall Reverb**, 3-Band EQ, 80s VHS Tape, OTT Multiband, Diffused Shimmer, and Tempo Sidechain Pump.
- **Full MPE Support** (`supportsMPE == true`, per-note ±48 st pitch bend, pressure & CC #74 slide), built-in Mod Wheel expression, 16-Step Arpeggiator + Chord/Strum/Scale Lock, Built-in WAV Resampler (drag straight into Ableton), Undo/Redo, A/B Compare, XY Vector Patch Morphing, and Right-Click MIDI Learn.
- **Ultra-Lightweight**: **~1.7%–5.9% single-core CPU** on lush multi-voice Strings/Choir/Pad presets @ 48 kHz / 128-sample DAW buffers (voice-outer 32-sample block DSP engine), **~1.01 MB RAM per track**, and **zero hard-clipped samples** verified across an automated **67-test** C++ verification suite.

---

## Building From Source (Windows / CMake)

### Requirements
- **Windows 10 / 11 (x64)**
- **CMake 3.22+**
- **Visual Studio 2019 / 2022** (Desktop development with C++)
- *(JUCE 8.0.6 is automatically downloaded by CMake `FetchContent` if `third_party/JUCE` is not present locally.)*

### Build Commands
```powershell
cmake -S . -B build
cmake --build build --config Release --target Larus_VST3 Larus_Standalone LarusTests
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

Released under the [MIT License](LICENSE). *(Note: JUCE 8 is licensed separately under its own open-source/commercial license terms.)*
