# LARUS — 41-Synth AI Studio Suite (600 Presets · VST3 / VSTi / Standalone)

**Larus** is an open-source C++20 / JUCE 8 multi-instrument synthesizer workstation housing **41 dedicated studio synthesizers** (**40 active instruments + Vektor 7 UI preserved while its 6-op FM DSP undergoes a ground-up rewrite**) organized across **6 categories** (**Physical Modeling Synths**, **Modern Synths**, **Iconic Synths**, **Vocal Synths**, **Experimental Synths**, and **Percussive Synths**), shipping with **600 curated studio factory presets** (`40 active synths × 15: 5 Bass / 5 Keys / 5 Lead each`) inside an **Analog Patch Vault** browser, plus a **built-in 16-Step Melodic Sequencer & Arpeggiator** with per-step **Gate, Pitch (-12..+12), Velocity, Accent & Slide/Tie** natively controlled by **Google Gemini AI**.

Every synthesizer combines **Blender 4.3 Cycles (OptiX GPU) ray-traced 3D hardware sprites**, **photogrammetry PBR wood & machined metal textures**, and **real-time interactive 3D/OLED/CRT instruments** at **0% idle UI CPU**. Every DSP engine is engineered from acoustic literature and official hardware specifications, verified by **311 automated forensic tests (`311/311 PASS, 0 compiler warnings`)**, and deeply integrated with **Google Gemini AI** (automatic instrument routing, per-synth init baselines, unified **AI Synth + 16-Step Sequence Design**, closed-loop acoustic auditioning, 4× multi-synth variations, and drag-and-drop **Audio-to-Synth**).

![Larus Bratty — Real-Time Physical Modeling Brass & Woodwind Workstation](docs/screenshots/bratty.png)

---

## Download (Windows x64)

Grab the latest one-click Windows installer from [**GitHub Releases**](../../releases/latest):

- **`Larus-v1.4.0-Windows-Setup.exe`** — Installs **VST3** (`C:\Program Files\Common Files\VST3`), **VST2 / VSTi** (`Larus.dll`), and **Standalone** (`Larus.exe`) with Start Menu & Desktop shortcuts.

---

## How to Get a Google Gemini API Key & Use AI Inside Larus

Larus includes a full **Google Gemini AI Sound Designer** built directly into the top command bar and the `AI STUDIO & PRESETS` tab. You bring your own free or paid Google AI Studio key — Larus communicates directly with Google's official `generativelanguage.googleapis.com` endpoint and stores your key strictly locally on your machine.

![Larus AI Studio & Command Console](docs/screenshots/ai_studio.png)

### Step 1 — Create Your Gemini API Key (2 Minutes)
1. Open **[Google AI Studio — API Keys](https://aistudio.google.com/apikey)** in your browser and sign in with your Google account.
2. Click **"Create API key"** (if prompted, select or create a Google Cloud project).
3. Copy the generated key — it begins with `AIza...`.
   - *Tip: Google AI Studio offers a free tier with generous daily requests for trying out Flash / Flash-Lite models. If you design heavily or want higher rate limits and Gemini Pro access, you can enable pay-as-you-go billing on that same Google Cloud project anytime.*

### Step 2 — Connect Your API Key Inside Larus
1. Load **Larus** in your DAW (Ableton Live, FL Studio, Cubase, Reaper, Studio One, Logic via bridge) or open the **Larus Standalone** app.
2. In the top **AI Command Console** right below the main toolbar, click the **`API KEY`** button on the far right.
3. Paste your `AIza...` key into the dialog and click **Save**.
4. Larus immediately verifies the key against Google's API, discovers the latest supported Gemini models for your account, and saves the key locally in `%APPDATA%\Larus\gemini_config.json` (never uploaded to any third-party server).

### Step 3 — Choose Your AI Model & Start Designing
- **Model Selector (`[AUTO LITE]` dropdown next to `API KEY`)**:
  - Leave it on **`[AUTO LITE]`** for fast, quota-friendly sound design with **automatic heavy-load fallback** (`Flash-Lite → Flash → Pro`), or manually pick **`gemini-2.5-flash`** / **`gemini-2.5-pro`** for maximum creative depth.
- **`AI DESIGN` (Prompt-to-Synth in Any Language)**:
  - Type any musical description in **English, Turkish, or any language** into the top text box and press **Enter** or click **`AI DESIGN`**:
    - *"Smoky late-night jazz tenor saxophone solo with subtle growl"* → automatically switches to **Bratty (Tenor Sax)** in Subtone mode.
    - *"Dark squelchy 303 acid bass sequence at 136 bpm"* → switches to **Acidline 303**, dials the diode ladder & accent, AND writes a 16-step sequence with slides/accents!
    - *"Warm 1982 Blade Runner emotional brass pad"* → switches to **Solstice 80** with dual channels & lush hall reverb.
    - *"Funky 70s thumb-slap electric bass"* → switches to **Lowline** with active thumb-slap physics & macro CRT neck.
  - Larus renders your new patch internally at `44.1 kHz`, checks its real stereo FFT spectrum & peak level (**Closed-Loop Acoustic Audition**), and runs an automatic Pass-2 mastering refinement if any acoustic flaw is detected.
- **`EVOLVE` & One-Click Polish Chips**:
  - Already close to the sound you want? Type a refinement (e.g. *"make the filter darker and add tape wobble"*) and click **`EVOLVE`** to modify the current synth without starting over — or click **`WARMER`**, **`BRIGHTER`**, **`WIDER`**, **`PUNCHIER`**, **`80s VHS`**, or **`CLEANER`** for instant studio polish.
- **Unified AI 16-Step Sequencer**:
  - Include words like **`sequence`**, **`sekans`**, **`arp`**, **`bassline`**, **`ostinato`**, or **`Berlin School`** in your prompt and Gemini designs **both the synth sound and a custom 16-step melodic pattern** (gate, semitone pitch `-12..+12`, velocity, accent, slide/tie) and switches **`ARP / SEQ [ON]`** automatically.
- **4× Multi-Synth Variations & Drag-and-Drop `Audio-to-Synth`**:
  - Switch to the **`AI STUDIO & PRESETS`** tab to generate **4 contrasting interpretations across 4 different Larus synths** at once, or drag any short **WAV / MP3 / FLAC / OGG / AIFF** clip straight from your DAW onto the AI bar so Larus analyzes its pitch, envelope & harmonic spectrum in C++ DSP and asks Gemini Flash to sculpt a matching playable synth patch.

---

## Analog Patch Vault — 600 Curated Presets (5 Bass · 5 Keys · 5 Lead per Synth)

Click the top **OLED Patch Display** to launch the **Analog Patch Vault** — browse all **600 studio presets** grouped by instrument rack and category, filter instantly by **Bass / Keys / Lead**, or live-search across all 40 active synthesizers:

![Larus Analog Patch Vault Browser](docs/screenshots/patch_vault_browser.png)

---

## Complete Synthesizer Showcase (All 41 Instruments)

Every synthesizer below is presented with its live desktop hardware UI screenshot followed directly by an in-depth breakdown of its **DSP engine, interactive hardware controls, and signature sonic character**.

---

### Physical Modeling Synths (3 Instruments)

#### 1. Bratty (BR-1) — 12-Instrument Physical Modeling Brass & Woodwind Workstation
![Bratty — Brass Mode](docs/screenshots/bratty.png)
![Bratty — Woodwind Mode](docs/screenshots/bratty_woodwind.png)

**Bratty** is Larus's flagship real-time physical modeling wind workstation containing **12 distinct acoustic instruments** across **Brass** (*Bb Trumpet, Flugelhorn, Tenor Trombone, French Horn, Concert Tuba, Brass Section*) and **Woodwind** (*Alto Saxophone, Tenor Saxophone, Bb Clarinet, Concert Oboe, Concert Flute, Piccolo*). Rather than static wavetables or samples, every instrument runs a dedicated acoustic waveguide family: **Vergez–Rodet 2nd-order lip-mass ODE + IRCAM Msallam–Hirschberg Burgers shockwave** for brass flare and fortissimo brassiness; a **zero-oscillator self-oscillating asymmetric conical beating-reed waveguide with unipolar Bernoulli flow, `+6 dB/oct` Benade–Lutgen conical radiation, and UNSW register-aware vocal-tract formants** for Selmer/Conn Alto & Tenor Saxophones; a **zero-oscillator self-oscillating half-period cylindrical bore with Benade 1500 Hz tone-hole crossover** for hollow woody Bb Clarinet; **coupled double-reed pastoral twin formants** for Concert Oboe; and an **open-open air-jet waveguide with Verge–Fabre octave chiff** for Concert Flute and Piccolo. The center **3D OLED Showcase** animates every instrument in real time as you play — sliding split-layer 3D Trumpet/Flugelhorn pistons, 7-position Trombone slide motion, rotary paddles, woodwind key-cups, directional bell wavefronts, live bore oscilloscope, and 12-harmonic spectrum bars — backed by 4 mute/chamber modes (`OPEN / STRAIGHT / HARMON-SUBTONE / CUP`), flutter-tongue growl, jaw-coupled vibrato, multi-player stereo ensemble, CC2 Breath / CC11 Expression / Poly Aftertouch support, and an integrated 4-line Hadamard studio room.

---

#### 2. Lowline (LL-4) — Real-Time Physical Modeling Electric Bass
![Lowline — Physical Modeling Electric Bass & 1980s Vector CRT](docs/screenshots/slap.png)

**Lowline** models a complete 4-string solid-body electric bass (`E1–G2`) in real time using a **28-mode dual-polarization Functional Transformation Method (FTM)** stiff-string physics engine. Instead of looped bass samples, every pluck, pick, palm mute, thumb slap, or pop physically excites horizontal and vertical string polarizations across realistic scale lengths, interacting with a **2×-oversampled Rank–Kubin nonlinear fret barrier** for authentic fingerboard buzz and percussive slap clack, a **4-mode Alder/Ash wooden body resonator**, and **dual Alnico V magnetic pickups** with finite-aperture spatial comb filtering and continuous Neck↔Bridge blending. Post-pickup tone shaping includes an **18V active 3-band EQ preamp**, selectable **Mu-Tron-inspired envelope Auto-Wah**, fretless *mwah* & hammer-on legato slide physics, and 5 playing articulations (`Finger, Pick, Thumb Slap, Pop, Palm Mute`). Its 1980s brushed-gunmetal & oiled-walnut chassis houses a die-cast 3D chrome badge and a center **1980s Macro 20-Fret Vector Phosphor CRT** displaying live modal string vibration, fretted hand position, pickup flux, and an interactive draggable strike-position cursor.

---

#### 3. Clav — Dual-Polarization Electromechanical Clavinet D6
![Clav — Electromechanical Clavinet D6 Physical Model](docs/screenshots/clav.png)

**Clav** recreates the unmistakable 1971 funky electromechanical struck-string keyboard (*inspired by the Hohner Clavinet D6*) through a **dual-polarization physical waveguide string** struck by a rubber-tipped tangent hammer. Every key release models the authentic **key-off damper snap and yarn mute bar**, while two electromagnetic pickups can be switched in **A / B / C / D** phase-cancellation combinations and routed through the **4 parallel rocker-switch tone filters** (`Brilliance, Treble, Medium, Soft`). Built-in studio stompboxes include a juicy **Mu-Tron III-style optical envelope Auto-Wah** and a warm **Twin combo tube amp** stage, delivering everything from Stevie Wonder "Superstition" clav funk to muted disco pockets and silky neo-soul keys.

---

### Modern Synths (10 Instruments)

#### 4. Larus Default — Flagship 6-Engine Hybrid Synthesizer
![Larus Default — 6-Engine Flagship Hybrid Synthesizer](docs/screenshots/larus_default.png)

**Larus Default** is the suite's modern flagship hybrid powerhouse uniting **6 switchable synthesis engines per oscillator** (**PolyBLEP/PolyBLAMP Analog VA**, **64-Frame Mipmapped Wavetable** with custom AI/user harmonic morph slots, **2-Operator FM**, **Karplus-Strong Physical Pluck** with wooden soundboard body, **16-Harmonic Additive**, and **Signalsmith Granular Cloud**). It pairs dual independent oscillators (up to 8-voice JP-8000-style asymmetric Unison + 7 real-time Warp modes including Cross-FM, Sync, SoftFold & Mirror), dedicated Sub & Noise layers, **Dual Series/Parallel Filters** (SEM LP12, 4-pole ZDF Moog Ladder, HP/BP/Notch, Damped Comb & 5-Vowel Formant), 3 ADSR envelopes, 3 MSEG/LFOs with drag-and-drop modulation rings, a 16-slot Mod Matrix, and a **10-pedal studio FX rack** (`Airwindows PurestDrive`, `ToTape6`, `RTNeural 12AX7 Tube`, Chorus, Phaser, Stereo Delay, FDN Hall, Shimmer, OTT Multiband, Sidechain Pump & 3-Band EQ).

---

#### 5. OpBox II — 16-Voice Scandinavian Multi-Machine Digital FM Groovebox
![OpBox II — 16-Voice Multi-Machine Digital FM Groovebox](docs/screenshots/opbox_ii.png)

**OpBox II** (*inspired by the Elektron Digitone II OS 1.12*) packs **4 selectable digital synthesis machines** into a sleek dark-steel desktop groovebox with a crisp **128×64 monochrome OLED** and **16 playable backlit step/trig keys**: **FM Tone** (4-operator, 8-algorithm FM with bipolar `HARM` harmonic shaping, detune, feedback & dual ratio offsets), **FM Drum** (transient-sculpted pitch-sweep FM percussion with wavefolder and noise body), **Wavetone** (dual phase-distortion wavetable oscillators with Ring Mod & Hard Sync), and **Swarmer** (1 main + 6 animated stereo detuned cluster voices). Every voice flows through **6 dedicated Filter Machines** (`Multi-Mode, Lowpass 4, Legacy LP/HP, Comb-, Comb+, Equalizer`), an independent **Base-Width high/low-pass filter**, and pre/post **Overdrive, Bit Reduction & Sample-Rate Reduction**, making it an instant powerhouse for modern techno, IDM, percussive FM bass, and crystalline digital leads.

---

#### 6. Leviathan 8 — 8-Voice Advanced Wavemorphing Synthesizer
![Leviathan 8 — 8-Voice WaveScan + 8-Mutant Synthesizer](docs/screenshots/leviathan_8.png)

**Leviathan 8** (*inspired by the ASM Hydrasynth Keyboard v2.2.0*) is a deep modern wavemorphing engine built around **dual 8×8 WaveScan oscillators** (morphing smoothly across 219 single-cycle waveforms) fed into **4 independent Mutant processors** offering all **8 signature Mutant modes**: `FM-Lin`, `WavStack` (5-copy detuned stack), `OSC Sync` (Hann-windowed), `PW-Orig`, `PW-Sqeez`, `PW-Warp` (8-segment phase warp), `Harmonic` sweep, and `PhazDiff`. A third sub/harmonic oscillator, balanced Ring Modulator, colored noise generator, and **BitRedux** feed **Dual Series/Parallel Filters** — Filter 1 offering 8 models (`LP Ldr24, LP Fat24, LP Ldr12, LP MS20, HP MS20, LP Gate, LP 8-Pole 48dB, Vowel`) and Filter 2 delivering a continuous **SEM 12dB LP↔BP/Notch↔HP morph**. The hardware interface features a live **4-Window Macro OLED Strip**, waveform monitor, Warm/Analog Feel voicing, full MPE/Poly Aftertouch expressiveness, and a **4-octave playable ribbon**.

---

#### 7. Matrix II — Baltic 16×16 Analog Matrix Modular
![Matrix II — 16x16 Interactive LED Matrix Modular](docs/screenshots/matrix_ii.png)

**Matrix II** (*inspired by the Erica Synths SYNTRX II*) reimagines classic pin-matrix modular synthesis with a modern **clickable 16×16 illuminated LED routing matrix** and **2-axis performance joystick**. Three richly contrasting analog oscillators — **OSC 1** with continuous Sharkfin wavefolding, **OSC 2** with sub-sample Hard Sync to OSC 1, and **OSC 3** switching cleanly between audio-rate FM/Cross-Mod and low-frequency modulation — combine with a 4-quadrant **Ring Modulator**, colored Noise, **Gate/Free Sample & Hold** (with audio-rate bitcrush mode), a **self-oscillating 4-pole resonant VCF**, and a **looping Trapezoid envelope** (Attack/On/Decay/Off). Its output stage adds authentic **Input-2 Invert stereo autopan**, a lush **112dB-style analog tape delay**, and a cavernous **Drone Reverb**, ideal for industrial bass, West/East-Coast modular leads, and dark cinematic soundscapes.

---

#### 8. Velotron D4 — Swedish Dual-Bank Master-Tape Replay Module
![Velotron D4 — Dual-Bank Master-Tape Replay Module](docs/screenshots/velotron_d4.png)

**Velotron D4** (*inspired by the Mellotron M4000D Micro*) captures the fragile, nostalgic soul of 1960s/70s analog magnetic master-tape keyboards inside a compact white-and-brushed-silver desktop console with **dual live 3D OLED tape displays**. Load any of **16 classic master tapes** across **Bank A and Bank B** — including *MkII Flute, 3 Violins, 8 Voice Choir, M400 Cello, M300 Strings, 16 Violins, Boys Choir, MkII Brass, Drawbar Organs, Vibraphone, Celeste, and Chamberlin tapes* — and crossfade smoothly with the **A/B Mix** knob. Dedicated physical tape controls include **Varispeed pitch**, **Half-Speed (`1/2×`) & Quarter-Speed (`1/4×`)** lo-fi pitch/bandwidth modes, organic capstan **wow & flutter**, passive analog **Tone** rolloff, and **3 vintage preamp characters** (`M400 Solid-State, MkII Tube, Chamberlin`), perfect for psychedelic rock, indie film scores, boom-bap, and dream-pop keys.

---

#### 9. Hyper Twin — 20-Voice Dual-Layer Binaural FPGA Super-Wave Synth
![Hyper Twin — 20-Voice Binaural FPGA Super-Wave Synthesizer](docs/screenshots/hyper_twin.png)

**Hyper Twin** (*inspired by the UDO Super Gemini*) delivers breathtaking wide-screen stereo depth via a **True Binaural 20-Voice Dual-Layer signal path**, where Left and Right channels run matched, slightly offset analog-hybrid oscillators, filters, and modulation phases. Its flagship **FPGA 7-Core Super-Wave** oscillator blends ultra-clean phase-shifted detuned saws, cross-modulation, hard sync, ring mod, and wave-morphing into **dual 2×-oversampled ZDF `SSI2144`-style 24dB/12dB resonant filters** with selectable overdrive and binaural chorus. Wrapped in a satin-silver machined chassis with color-coded tactile sliders, LED step meters, and an interactive **expressive touch ribbon**, Hyper Twin excels at colossal stereo pads, shimmering trance/synthwave supersaws, and futuristic sci-fi brass.

---

#### 10. Titan X8 — 8-Voice Flagship Discrete Analog Poly (7-Filter Architecture)
![Titan X8 — 8-Voice Flagship Discrete Analog Poly](docs/screenshots/titan_x8.png)

**Titan X8** (*inspired by the Oberheim OB-X8 OS v2.0*) unites the entire lineage of iconic American discrete analog poly-synths in a single modern flagship engine. Every voice runs dual wide-range discrete VCOs with Cross-Mod, Sync, Triangle/Saw/Pulse mixing, and **Page-2 voice pan spread**, feeding **ALL 7 authentic vintage filter topologies**: classic **12dB OB-X SEM** (`LP, HP, BP, Notch`) plus **24dB `CEM3320` OB-Xa / OB-8** (`LP24` and bass-compensated `Xa4+`). Instant **Binaural** mode, vintage component calibration drift, MPE expressiveness, and a high-contrast modern **OLED Page-2 telemetry screen** make Titan X8 unbeatable for monumental 80s rock brass, creamy wide-pan pads, and punchy modern pop chords.

---

#### 11. Grand M — Bauhaus Semi-Modular Analog Mono + 905 Spring Tank
![Grand M — Bauhaus Semi-Modular Analog Mono](docs/screenshots/grand_m.png)

**Grand M** (*inspired by the Moog Grandmother v2*) pairs vintage 1970s modular circuit warmth with an approachable, color-blocked Bauhaus front panel. Dual **921B-inspired analog VCOs** with hard sync and audio-rate modulation drive an overdrive-hungry **CP3-style transistor mixer** into a **2×-oversampled ZDF 904A 24dB Transistor Ladder filter** (with self-oscillation and tracking). A dedicated **1V/Oct Modulation oscillator** runs from slow LFO sweeps well into audio-rate FM, **8 interactive semi-modular patch routings** rewire the signal flow with a click, and the output splashes through an authentic **905 Spring Reverb tank** — built for thick funk basses, gritty krautrock leads, and dubby spring-drenched arpeggios.

---

#### 12. Brute 12 — 12-Voice Analog Morphing Polysynth + 3D Morphée Pad
![Brute 12 — 12-Voice Analog Morphing Poly + 3D Morphee](docs/screenshots/brute_12.png)

**Brute 12** (*inspired by the Arturia PolyBrute 12 v3.1.0*) is an expressive analog sound-design canvas built around continuous **A ↔ B Patch Morphing** and an interactive **3D Walnut Morphée XYZ Touchpad** (drag X to morph timbre, drag Y for filter expression, press Z for FullTouch pressure & Brute Factor swell). Dual analog VCOs feature **True Hard Sync (2→1)**, **Metalizer wavefolding on every waveform**, and **hardwired audio-rate Filter FM**, routed into **dual contrasting analog filters**: a screaming **12dB Steiner-Parker** filter (continuous LP→BP→HP) and a thick **self-oscillating 24dB Ladder** filter in series or parallel, complete with **Brute Factor feedback**, Stereo Spread, MPE FullTouch, and an animated OLED modulation matrix.

---

#### 13. Sub Station II — Acid & Classic Dual-Filter Mono/Paraphonic Bass Synth
![Sub Station II — Swifty Edition Mono/Paraphonic Bass Synth](docs/screenshots/sub_station_ii.png)

**Sub Station II** (*inspired by the Novation Bass Station II v4.14 Swifty Edition*) is a razor-sharp British analog bass & lead weapon featuring **dual DCOs with Hard Sync**, a **dedicated Sub oscillator**, **Ring Modulator**, and **audio-rate Oscillator Filter Mod**. Switch effortlessly between the warm **Classic 12/24dB multimode filter** and the squelching **24dB Acid Diode-Ladder filter** with pre-filter overdrive and post-filter Distortion. Modern v4.14 firmware features include **looping Envelope (`r-1`)**, **Fixed-Duration envelopes (`d-1`)**, **Paraphonic dual-pitch play**, **9 Micro-Tuning scales**, and **AFX Mode** (per-key subtle filter/timbre variation), making it a go-to workhorse for club basslines, acid techno, electro, and edgy funk leads.

---

### Iconic Synths (22 Instruments)

#### 14. Oracle V — 5-Voice Circuit-Accurate Analog Polysynth (Rev 1–4)
![Oracle V — 5-Voice Analog Polysynth](docs/screenshots/oracle_v.png)

**Oracle V** (*inspired by the Sequential Prophet-5 Rev 1–4*) models the unmistakable warmth, punch, and raw instability of the world's first programmable analog polysynth. Dual `CEM3340`-modeled VCOs with simultaneous additive waveforms (`Saw + Pulse`), sub-sample Hard Sync, and **per-voice audio-rate Poly-Mod** (`Filter Env` & `Osc B → Freq A / PW A / Filter`) feed a switchable dual-revision filter core: **Rev 1/2 `SSI2140`/`SSM2040`** (creamy, asymmetric saturation & rounder SSM2050 envelopes) or **Rev 3 `CEM3320`** (tight, punchy 24dB precision & snappy CEM3310 envelopes). A continuous **Vintage calibration** knob dials per-voice oscillator, filter, and envelope tolerances from modern Rev 4 stability to wild 1978 Rev 1 organic drift, framed in photogrammetry American walnut cheeks and a 3-digit red LED programmer.

---

#### 15. Helios 8 — 8-Voice Dual-Layer Japanese Analog Polysynth
![Helios 8 — 8-Voice Dual-Layer Analog Polysynth](docs/screenshots/helios_8.png)

**Helios 8** (*inspired by the Roland Jupiter-8*) delivers the glossy, wide-screen 1980s Japanese analog sheen heard on countless pop, synthwave, and film classics. Eight dual-VCO voices offer **audio-rate Cross-Mod (`VCO-2 → VCO-1`)**, Hard Sync, **VCO-2 Low-Freq** sub-audio modulation, an independent **6dB/oct pre-VCF High-Pass Filter**, and a switchable **12dB / 24dB `IR3109`-modeled VCF** with 3 vintage voicing calibrations (`JP8-1 Crisp, JP8-2 Warm Aged, MKS-80 Gloss`) and `BA662` VCA warmth. Features **Dual Stereo Layering**, ENV-1 polarity invert, IR3R01 envelope key-follow, and a brushed gunmetal console with sculpted concave faders and a live patch LCD.

---

#### 16. Solstice 80 — Dual-Channel Expressive Ribbon Analog Console
![Solstice 80 — Dual-Channel Expressive Ribbon Console](docs/screenshots/solstice_80.png)

**Solstice 80** (*inspired by the 1977 Yamaha CS-80*) is built for monumental, tear-jerking cinematic expression. Each voice runs **two completely independent parallel synthesizer channels (I & II)** with additive Saw + Pulse oscillators, independent **12dB `IG00156`-style resonant High-Pass + Low-Pass filters** in series, dedicated velocity/poly-aftertouch response, and an authentic **enveloped Ring Modulator** for haunting metallic bells and sci-fi swells. Its grand 40-fader 3D console includes color-coded acrylic tone selector keys and a full-width **interactive pitch touch ribbon**, making it unmatched for *Blade Runner*-style brass swells, lush symphonic strings, and emotional film-score pads.

---

#### 17. Aurelia 106 — 6-Voice DCO Polysynth + Dual-BBD Analog Chorus
![Aurelia 106 — 6-Voice DCO Polysynth with Dual-BBD Chorus](docs/screenshots/aurelia_106.png)

**Aurelia 106** (*inspired by the Roland Juno-60 / Juno-106*) celebrates pure, effortless analog sweet-spot magic. Six crystal-stable **DCOs** combining simultaneous **Sawtooth, PWM Pulse, and Square Sub-Oscillator** feed a **bass-boosted pre-VCF High-Pass Filter** and a silky **24dB `IR3109` self-oscillating Low-Pass Filter** before blooming through Larus's crown jewel: a **cubic-Hermite interpolated Dual-BBD (`MN3009`) Stereo Chorus** with authentic **Mode I (lush slow shimmer), Mode II (deep wide swirl), and Mode I+II (iconic rotary vibrato)** with subtle analog BBD warmth. Dressed in PBR walnut end-cheeks, blue-slate steel, and a 2-digit red LED display, Aurelia 106 nails instant synthwave pads, warm house chords, and punchy 80s arpeggios in seconds.

---

#### 18. Titan Xa — 8-Voice Wide-Pan Analog Brass Polysynth
![Titan Xa — 8-Voice Wide-Pan Analog Brass Polysynth](docs/screenshots/titan_xa.png)

**Titan Xa** (*inspired by the Oberheim OB-Xa*) captures the huge, unapologetic, wide-panned stadium rock and funk brass sound of 1981. Dual `CEM3340` VCOs per voice with hard sync and pulse-width modulation drive a switchable **12dB (2-pole airy) / 24dB (4-pole thick) `CEM3320` VCF**, enhanced by authentic **per-voice stereo pan spread**, **Split / Double** bi-timbral layering, and a punchy unison stack. Styled in iconic matte-black steel with crisp blue pinstripes and a 12-button programmer strip, Titan Xa is pure *"Jump"* brass, lush 80s funk stabs, and towering analog leads.

---

#### 19. Monolith D — Triple-VCO 24dB Transistor Ladder Mono
![Monolith D — Triple-VCO 24dB Transistor Ladder Mono](docs/screenshots/monolith_d.png)

**Monolith D** (*inspired by the Minimoog Model D*) distills the most famous monophonic analog synthesizer in history into a punchy, organic C++20 circuit model. **Three discrete VCOs** (including **Osc 3 switching to Low-Freq / KBD-OFF for audio-rate Filter & Pitch FM**) sum into an authentic **CP3-style asymmetric overdrive mixer** — plus classic **headphone-to-Ext-Input feedback overload** — before slamming into a **2×-oversampled Zero-Delay Feedback (ZDF) 24dB Transistor Ladder Filter** with classic bass-thinning resonance and snappy 3-stage ADS contours. Presented in oiled walnut woodgrain with Carling rocker switches, Monolith D is the ultimate foundation for sub-shaking hip-hop/funk basses and screaming progressive rock leads.

---

#### 20. Patchwerk 2600 — Semi-Modular 3-VCO Duophonic Console
![Patchwerk 2600 — Semi-Modular 3-VCO Duophonic Console](docs/screenshots/patchwerk_2600.png)

**Patchwerk 2600** (*inspired by the ARP 2600*) brings the legendary studio semi-modular laboratory onto your desk in authentic pebbled black Tolex with ray-traced 3D buttons, precision vertical faders, and an interactive **Switchcraft patchbay**. Three versatile VCOs (supporting **duophonic split play**), a **balanced Ring Modulator**, Sample & Hold, Noise generator, and **Preamp overdrive** route into a warm **4012-style 24dB Ladder VCF** and an integrated **stereo Spring Reverb tank**. Ideal for R2-D2 sci-fi effects, biting funky electro basses, psychedelic modular leads, and experimental sound design.

---

#### 21. Viper 20 — Screaming Dual-Peak Semi-Modular Analog Mono
![Viper 20 — Dual-Peak Semi-Modular Analog Mono](docs/screenshots/viper_20.png)

**Viper 20** (*inspired by the Korg MS-20*) is pure, untamed Japanese punk-analog aggression. Dual gritty VCOs (including Ring Mod & variable pulse width) slam into the iconic **Dual-Peak 2×-oversampled Korg-35 Sallen-Key Filter pair** — a **6dB/oct screaming resonant High-Pass Filter** cascaded directly into a **12dB/oct diode-clipping Low-Pass Filter** — letting you boost earth-shaking sub-bass with HPF resonance while carving razor-sharp lead harmonics up top. Complete with a blinking **MG Pilot LED**, live **ESP Peak LED & External Signal Processor** drive, 35 vintage Korg knobs, and a Switchcraft patchbay, Viper 20 tears through techno basses, industrial screeches, and Daft Punk-era electro leads.

---

#### 22. Acidline 303 — Squelching 18dB Diode-Ladder Acid Bassline
![Acidline 303 — 18dB Diode-Ladder Acid Bassline](docs/screenshots/acidline_303.png)

**Acidline 303** (*inspired by the Roland TB-303*) models the quirky acoustic magic that invented Acid House and Techno. A single raw **Sawtooth / asymmetric hollow Square** VCO feeds a **2×-oversampled ZDF 18dB Diode-Ladder Filter** with the authentic **`C20` bass-preserving high-pass feedback cap** so high resonance squelches wildly without killing your low end. Authentic **Accent capacitor bite** (simultaneously spiking volume, filter envelope depth, and shortening decay) and **exponential Slide/Portamento** pair seamlessly with Larus's 16-step sequencer and a clickable front-panel step strip on a brushed silver chassis.

---

#### 23. Pulse 101 — Snappy CMOS Sub-Divider Analog Mono
![Pulse 101 — Snappy CMOS Sub-Divider Analog Mono](docs/screenshots/pulse_101.png)

**Pulse 101** (*inspired by the Roland SH-101*) delivers the ultra-tight, punchy, rubbery monophonic groove loved by Boards of Canada, Aphex Twin, and classic house/techno producers. A crisp single VCO blends **Sawtooth, PWM Pulse, and a phase-locked CMOS Sub-Oscillator (`-1 oct Square / -2 oct Square / -2 oct 25% Pulse`)** with White Noise into a clean, liquid **24dB `CEM3340`/`IR3109`-inspired resonant VCF**, **VCA Gate/Env switching**, and rapid LFO/Noise modulation — laid out cleanly on a classic battleship-grey chassis with 3D inlay faders.

---

#### 24. Nomad II — Duophonic Black & Orange Analog Lead Machine
![Nomad II — Duophonic Black & Orange Analog Lead Machine](docs/screenshots/nomad_ii.png)

**Nomad II** (*inspired by the ARP Odyssey Mk3*) is a razor-sharp duophonic soloing powerhouse clad in iconic **black-and-orange livery with ray-traced 3D orange buttons and PPC pitch-bend pads**. Dual VCOs with **Hard Sync**, **XOR Ring Modulation**, **Sample & Hold Mixer**, and **Dual Envelopes (ADSR + AR)** feed a switchable **4075 (24dB warm) / 4023 (12dB biting) VCF** plus pre-VCF High-Pass Filter. Built for Herbie Hancock jazz-funk fusion leads, biting synth-rock solos, and rubbery duophonic basslines.

---

#### 25. Nordic Lead — 1995/1996 Swedish Crimson-Steel Virtual Analog
![Nordic Lead — 1996 Swedish Crimson-Steel Virtual Analog](docs/screenshots/nordic_lead.png)

**Nordic Lead** (*inspired by the 1995/1996 Clavia Nord Lead OS v2.x*) captures the bold, cutting Scandinavian virtual-analog revolution in fiery crimson powder-coated steel with mahogany cheeks and a wooden Pitch Stick motif. Dual band-limited VA oscillators (Triangle, Sawtooth, Pulse + Noise with **Colour** filter) support **Deep Linear FM (`OSC 2 → OSC 1`)** and **sub-sample Hard Sync**, feeding a **5-mode 2×-oversampled ZDF Filter** including the legendary **`NOTCH + LP12`** string/organ mode alongside `LP12 / LP24 / HP24 / BP24`. A **Bipolar AD Mod Envelope**, **Auto-Stereo Unison**, and Velocity/Mod-Wheel Morph deliver iconic 90s trance leads, FM clavs, sync sweeps, and punchy club basses.

---

#### 26. Putney VCS3 — 1969 British 16×16 Pin-Matrix Modular
![Putney VCS3 — 1969 British 16x16 Pin-Matrix Modular](docs/screenshots/putney_vcs3.png)

**Putney VCS3** (*inspired by the 1969 EMS VCS 3 "The Putney"*) recreates the eccentric, deeply musical British laboratory synth behind Pink Floyd's *"On The Run"*, The Who, Brian Eno, and the BBC Radiophonic Workshop. Three vernier-tuned classic VCOs (with Osc 3 doubling as audio oscillator or LFO), **4-quadrant Diode Ring Modulator**, colored Noise, and a switchable **Mk1 18dB / Mk2 24dB Diode-Ladder Filter** (capable of singing sine self-oscillation) are shaped by an authentic **Cyclic Trapezoid envelope** and splashed through a **3-spring reverberation tank**. Its slanted walnut cabinet features a live **clickable 16×16 color-coded Pin Matrix**, a gimbal **2-axis Joystick**, VU meter, and momentary Attack button.

---

#### 27. Clavier II — 24-Harmonic Additive + Pure-Sine FM Mahogany Console
![Clavier II — 24-Harmonic Additive + Pure-Sine FM Console](docs/screenshots/clavier_ii.png)

**Clavier II** (*inspired by the New England Digital Synclavier II*) revives the $100,000 1980s studio titan in rich mahogany with crimson ORK selector buttons and a CNC-machined silver data wheel. Each voice combines **24-Harmonic Timbre Frame Additive Synthesis** (with smooth 2-frame and 4-frame harmonic crossfading) with **pure-sine FM modulation** across 4 partials, **inverted dynamic velocity**, **8-bit ABLE DAC character**, and lush **stereo pan-orbit animation**. Iconic for Michael Jackson *"Beat It"* gongs, crystalline digital bells, rich film-score brass, and shimmering additive choirs.

---

#### 28. Hexa 6 — 6-Voice `SSM2044` Analog Poly + 3-Phase BBD Ensemble
![Hexa 6 — 6-Voice SSM2044 Analog Poly + BBD Ensemble](docs/screenshots/hexa_6.png)

**Hexa 6** (*inspired by the Korg Polysix*) pairs single-VCO fatness with one of the warmest analog filters and ensemble circuits ever made. Six thick VCO + Sub voices drive an authentic **`SSM2044` 24dB OTA Low-Pass Filter** with creamy low-mid heft and **`SSM2056` EG/Gate** dynamics, then bloom through a **3-phase `MN3004` BBD Stereo Ensemble / Chorus / Phaser** section. Styled in oiled walnut, deep Prussian navy steel, and vintage cream chicken-head/skirted knobs, Hexa 6 is pure dreamy string-machine pads, thick analog bass, and swirling retro keys.

---

#### 29. Page IIx — Variable-Rate 8-Bit Sampler & 3D Green CRT Workstation
![Page IIx — Variable-Rate 8-Bit Sampler & Interactive 3D Green CRT](docs/screenshots/page_iix.png)

**Page IIx** (*inspired by the Fairlight CMI IIx*) brings the pioneering 1982 Australian digital sampling workstation to life complete with an **interactive 3D Green Phosphor CRT** (`Page D` 3D isometric harmonic waterfall, `Page 6` waveform monitor, and `Page 4` clickable 32-harmonic Light-Pen editor!). Its **variable-rate 8-bit sampling engine (`8.5–30.2 kHz` authentic aliasing clock)** combines classic Fairlight vocal/orchestral/percussion wavetables (`ARR1` breathy sararr choir, Orch5 hit, cello, glass, pan flute) with a **32-harmonic time-spectral morphing engine** and stereo **`SSM2045` analog smoothing filters** — pure 80s art-pop, Peter Gabriel, Kate Bush, and vintage lo-fi sampling magic.

---

#### 30. Linear 50 — Linear Arithmetic PCM-Attack + Digital TVF Synthesizer
![Linear 50 — Linear Arithmetic Synthesis + Interactive XY Joystick](docs/screenshots/linear_50.png)

**Linear 50** (*inspired by the Roland D-50*) recreates the lush 1987 **Linear Arithmetic (LA) Synthesis** breakthrough that defined late-80s digital dreamscapes. Choose from all **7 authentic LA Partial Structures** pairing **8 band-limited PCM Attack Transient ROMs** (breath chiff, marimba mallet, bowed attack, glass chime, brass chiff, pizzicato, choir breath, bell strike) with warm digital Saw/PWM sustain partials, **24dB digital Time-Variant Filters (TVF)**, **post-TVF Ring Modulation**, built-in stereo chorus, and airy digital hall — all steered live with the front-panel **3D recessed XY Partial Balance / Brilliance Joystick**.

---

#### 31. Meridian M1 — 16-Voice Dual-Osc AI PCM Workstation
![Meridian M1 — 16-Voice Dual-Osc AI PCM Workstation](docs/screenshots/meridian_m1.png)

**Meridian M1** (*inspired by the Korg M1*) captures the best-selling 1988 digital workstation that shaped 90s house, rave, pop, and soundtrack production. Sixteen **Dual-Oscillator AI Synthesis** voices layer iconic multisamples (*House Piano, Organ 2, Universe Pad, Lore, Pan Flute, Slap Bass, Choir, Brass, Strings*) through dual **12dB Variable Digital Filters (VDF)**, velocity-sculpted pitch/filter envelopes, and an authentic **`PCM54HP` 32 kHz vintage 16-bit DAC** sheen, housed in a sleek dark console with glowing LED plungers, live program LCD, and a vector joystick.

---

#### 32. Virtuoso VL1 — Virtual Acoustic Waveguide Modeling Console
![Virtuoso VL1 — Virtual Acoustic Waveguide Console](docs/screenshots/virtuoso_vl1.png)

**Virtuoso VL1** (*inspired by the 1994 Yamaha VL1*) pays tribute to the first commercial physical-modeling synthesizer. Eight dedicated **Virtual Acoustic waveguide bore & string models** (*Sax, Clarinet, Trumpet, Flute, Shakuhachi, Bowed Violin, Horn, Nylon Guitar*) respond organically to real-time **Breath Pressure, Embouchure, Scream feedback, Growl, Throat Formant, and Harmonic Enhancer**, complete with live interactive Pitch/Mod wheels and a champagne-and-mahogany studio chassis.

---

#### 33. Colossus 55 — Giant Modular System 55 + 960 8-Stage Sequencer
![Colossus 55 — Modular System 55 + 960 8-Stage Sequencer](docs/screenshots/colossus_55.png)

**Colossus 55** (*inspired by the Moog Modular System 55*) condenses a wall-sized 1973 modular cabinet into a playable studio rack. **Triple 921B VCOs** with a master 921A driver sum through a **CP3A overdrive mixer** into the complete **904A (24dB Low-Pass) + 904B (High-Pass) + 904C Filter Coupler** (`LP / HP / BP / Notch`), sculpted further by a **914 12-Band Fixed Filter Bank**, **902 Exponential/Linear VCA**, and a live **960 8-Stage Analog Sequencer** for Berlin School Tangerine Dream sequences, colossal modular basses, and resonant filter-bank textures.

---

#### 34. Cobalt 2.2 — Hybrid 8-Bit Wavetable + `SSM2044` Analog Filter Poly
![Cobalt 2.2 — Hybrid 8-Bit Wavetable + SSM2044 Analog Filter](docs/screenshots/cobalt_22.png)

**Cobalt 2.2** (*inspired by the PPG Wave 2.2*) marries icy German **8-bit digital wavetables** (`8×64` stepped/interpolated waves plus official **Upper Waves (UW) Super-Wave** layering) with a **2×-oversampled `SSM2044` 24dB analog Low-Pass Filter** for that inimitable glassy-yet-warm 1982 hybrid contrast. Framed in unmistakable cobalt-blue powder-coated steel with ivory/cyan keypad switches, Cobalt 2.2 excels at crystalline sci-fi pads, shimmering bell keys, and metallic wavetable basslines.

---

#### 35. Phase Z1 — 1984 8-Wave Phase Distortion Digital Synthesizer
![Phase Z1 — 1984 8-Wave Phase Distortion Digital Synth](docs/screenshots/phase_z1.png)

**Phase Z1** (*inspired by the Casio CZ-101*) implements authentic **Phase Distortion (PD) synthesis** — warping a linear phase ramp through **all 8 classic PD waveforms (`SAW, SQR, PLS, DBL-SINE, SAW-PLS, RES1, RES2, RES3`)** plus **33 alternating First+Second Cycle combinations**, sculpted by **DCW (Timbre), DCO (Pitch), and DCA (Amp)** envelopes across **4 Dual-Line configurations (`1, 2, 1+1', 1+2'`)** with Ring Mod, Noise, and **14-bit vintage DAC quantization**. Pure 1980s synth-pop bass, glassy digital keys, and sharp resonant leads.

---

#### 36. Vektor 7 *(UI Preserved — DSP Shelved for Ground-Up Rewrite)*
![Vektor 7 — 6-Operator Digital FM Hardware UI](docs/screenshots/vektor_7.png)

**Vektor 7** preserves the museum-grade 3D desktop hardware UI (32-algorithm chart, embossed membrane buttons, and backlit green LCD) while its 6-operator FM DSP engine is intentionally shelved and muted pending a dedicated ground-up research & chip-level rewrite. *(Excluded from active menus, factory presets, and AI auto-routing until the new engine lands.)*

---

### Vocal Synths (1 Instrument)

#### 37. Model V — CHIMERA Physical-Modeling Vocal & Creature Airway Synth
![Model V — CHIMERA FDTD Physical-Modeling Vocal Synth](docs/screenshots/model_v.png)

**Model V** integrates the Rust-powered **CHIMERA 1D FDTD Physical Airway Vocal Engine** directly into Larus with **5 full vocal synthesis modes**: **`PLAY`** (real-time vowel & vocal-tract anatomy sculpture with glottal pulse, tongue, velum & jaw controls), **`SING`** (polyphonic singing synthesizer with custom editable lyrics in **Turkish, English, Spanish & Finnish**!), **`SPEAK`** (expressive multi-language TTS speech synthesis), **`BEATBOX`** (10 playable vocal-percussion pads + 7 groove presets), and **`CREATURES`** (*Songbird, Seal, Alligator, Elephant, Cat, Sperm Whale*). On the left side of the console sits a **photorealistic interactive Live Lip-Sync Studio Lips & Vocal-Tract CRT** driven by lock-free double-buffered FDTD telemetry at ~2.4% CPU.

---

### Experimental Synths (3 Instruments)

#### 38. Cosmograph — Microtonal 5-Oscillator West Coast Expressive Synth
![Cosmograph — Microtonal 5-Oscillator West Coast Expressive Synth](docs/screenshots/cosmograph.png)

**Cosmograph** (*inspired by the CLANK Uranograph*) is a deeply tactile West Coast microtonal instrument featuring **5 oscillators** (Phase-Distortion `SIZE/TILT` main core + **Buchla-style Wavefolder**, dual Harmonic Alias voices, Sub oscillator, and Complex audio-rate Modulator) tuned across **8 selectable microtonal & world scales** (*12-TET, Maqam Hijaz, Hirajoshi, Balinese Pelog, Slendro, 24-TET Quarter-Tone, 19-TET, and Just Intonation*). Voices flow through a **Dynamic Vactrol Low-Pass Gate (LPG)** with Staccato pluck mode, a **Karplus-Strong / Synced Stereo Delay**, a **6-Mode Diffuse Shimmer Reverb**, and a **Dual-Reel Frippertronics Tape Looper** (`Loop A & B` with Reverse & Stereo Drift), all playable directly from **12 illuminated capacitive touch plates** on the front panel.

---

#### 39. Chroma Plane — 10-Coil Electromagnetic Field Synthesizer
![Chroma Plane — 10-Coil Electromagnetic Field Synthesizer](docs/screenshots/chroma_plane.png)

**Chroma Plane** (*inspired by the KOMA Elektronik × Passepartout Duo Chromaplane*) simulates **10 continuously running electromagnetic square-wave coil oscillators** embedded beneath an anodized aluminum plate. Drag the **dual interactive 3D handheld magnetic pickups (Pickup A & B)** across the glowing coil field (with real inverse-square eddy-current & inductive proximity physics and Pendulum auto-swing mode) into a **+25dB pickup preamp**, **250ms Envelope Follower**, **4-Pole self-modulating LPF** (Auto-Wah / Filter Feedback), **PT2399 Lo-Fi Voltage-Controlled Delay** (famous for pitch-warping *"Sighing Delays"*), and **Cell-Phone RFI** experimental interference — an endless playground for ambient drones, hover-bow leads, and electro-acoustic textures.

---

#### 40. Magne OM-1 — Aluminum Cassette Tape & AM/FM Radio Synth
![Magne OM-1 — Aluminum Cassette Tape & AM/FM Radio Synth](docs/screenshots/magne_om1.png)

**Magne OM-1** (*inspired by the Onde Magnétique OM-1*) puts a handcrafted brushed-aluminum **portable cassette synthesizer** on your desktop complete with a live spinning cassette shell, **2×4 circular momentary performance keys**, an **Interlink FSR pressure pad**, and an **8-inch Ondes Martenot pitch ribbon (`±12 st`)**. Load **8 custom stereo sound tapes** with physical **DC capstan motor inertia**, authentic **wow & flutter**, **120µs ferric oxide tape saturation**, and a tunable **AM/FM radio static receiver** — instant warm lo-fi nostalgia, Boards of Canada tape warbles, and eerie haunted-radio pads.

---

### Percussive Synths (1 Instrument)

#### 41. Subharmonix — Mixtur-Trautonium Polyrhythmic Subharmonic Synth
![Subharmonix — Polyrhythmic Subharmonic Synthesizer](docs/screenshots/subharmonix.png)

**Subharmonix** (*inspired by the 2020 Moog Subharmonicon*) fuses 1930s **Mixtur-Trautonium subharmonic acoustics** with **Joseph Schillinger's Rhythmicon polyrhythms**. **Two analog VCOs** each drive **two integer-divided Subharmonic oscillators (`/1..16`)** creating rich 6-oscillator Just-Intonation chords, with audio-rate `SUB 1 → VCO PWM`, **dual 4-step quantized sequencers** (`OFF / 12-ET / 8-ET / 12-JI / 8-JI` across `±1 / ±2 / ±5 Oct`), and **4 Polyrhythm Generators** with `OR / XOR` trigger logic. Everything sums into a **2×-oversampled ZDF self-oscillating 24dB Moog Ladder Filter** (capable of punchy *Bateria* analog kicks), **dual non-interruptible-attack AD envelopes**, and a **32-point 3.5mm Eurorack patchbay** with 8 live braided cable routings.

---

## Pro Studio Architecture & Open-Source DSP Libraries

- **41 Dedicated Synthesizers / 600 Factory Presets**: Every active instrument (`40 × 15 presets`: 5 Bass, 5 Keys, 5 Lead) is verified free of NaNs, hard-clips, DC offsets, and stuck notes across `44.1 / 48 / 96 / 192 kHz`.
- **9 Integrated Permissive MIT / BSD-3 Libraries**: `Signalsmith DSP & Stretch` (FFT & Shimmer), `Airwindows` (`PurestDrive` & `ToTape6`), `RTNeural` (12AX7 triode tube), `Voxengo r8brain-free-src` (24-bit resampler), `Cycfi Q` (BACF pitch detector), `CHIMERA Vocal Synth` (Rust FDTD airway engine), `Sudara melatonin_blur`, and `FigBug Gin` (`JUCE_DIRECT2D=0` CPU-accelerated rendering).
- **Full Expressive Performance Engine**: **MPE** (per-note Pitch Bend, Slide CC #74, Channel & Polyphonic Key Aftertouch), CC #2 Breath Controller, CC #11 Expression, 16-Step Melodic Sequencer (`Gate / Pitch / Vel / Accent / Slide`) & Arpeggiator, Chord/Strum/Scale Lock, 10-Pedal FX Rack, Built-in 24-bit WAV Recorder & DAW Drag-Out, Undo/Redo, A/B Compare, XY Morph & MIDI Learn.
- **Verified Quality (`311/311 Automated Forensic Tests PASS`)**: 0 compiler warnings, exact 12-TET tuning (`< 2 cents`), `44.1 / 96 / 192 kHz` sample-rate invariance, zero audio-thread locks/allocations, `< 5%` 4-voice CPU, and `~2.1 MB/track` RAM.

---

## Building From Source (Windows / CMake + Rust)

### Requirements
- **Windows 10 / 11 (x64)**, **CMake 3.22+**, **Visual Studio 2019 / 2022** (C++20), **Rust / Cargo** (for `third_party/chimera_ffi`).
- *(JUCE 8.0.6 and all C++ MIT/BSD-3 third-party libraries are automatically fetched via CMake `FetchContent` if not present locally in `third_party/`.)*
- *(Pre-rendered Blender 4.3 Cycles sprites and PBR textures are committed in `Assets/`; regenerate anytime via `scripts/render_arturia_buttons.py` & `scripts/render_arturia_hardware.py`.)*

### Build Commands
```powershell
# 1. Build the CHIMERA Rust staticlib (uses MSVC static CRT to match Larus /MT)
$env:RUSTFLAGS = "-C target-feature=+crt-static,+sse4.2,+avx"
cargo build --manifest-path third_party/chimera_ffi/Cargo.toml --release

# 2. Configure, build & verify all 311 automated forensic tests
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
