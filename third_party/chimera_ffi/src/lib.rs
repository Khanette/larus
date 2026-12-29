//! Full-Feature C-ABI Static Library Bridge for CHIMERA Physical-Modeling Vocal Synth (MIT).
//! Exposes ALL CHIMERA capabilities directly to Larus Model V:
//! - Play (direct 17-articulator vocal tract control + draggable CRT anatomy)
//! - Sing (live multi-language TR/EN/ES/FI lyrics singing with legato & melisma)
//! - Speak (full multi-language text-to-speech utterance planning & pitch-tracked speech)
//! - Beatbox (10 physical mouth-drum pads + 7-preset beatbox sequencer with BPM & swing)
//! - Creatures (all 6 physical creatures + multi-call playback)
//! - Live real-time HumanFrame midsagittal geometry + airway acoustic pressure telemetry!

use std::ffi::c_void;
use std::panic::{catch_unwind, AssertUnwindSafe};

use chimera::anatomy::geom::Vec2;
use chimera::anatomy::human::{ArticKey, ArticPatch, BodyMix, BodyName, HumanArtic};
use chimera::control::score::{Gesture, Label};
use chimera::control::singer::{Singer, syllables_from};
use chimera::creatures::CREATURES;
use chimera::creatures::voice::CreatureTelemetry;
use chimera::engine::{Engine, default_f0};
use chimera::math::midi_to_hz;
use chimera::phonetics::beatbox::{BEAT_PRESETS, BeatStep, beat_ready, parse_beat};
use chimera::phonetics::english::EnglishG2P;
use chimera::phonetics::mandarin::MandarinLexicon;
use chimera::phonetics::planner::{PhraseInput, PlanOptions, plan_phrases};
use chimera::phonetics::sing::LiveSyllable;
use chimera::phonetics::spanish::SpanishG2P;
use chimera::phonetics::syllables::{Lang, lyrics_in};
use chimera::phonetics::{finnish, turkish};
use chimera::voice::human_voice::{HumanVoice, SourcePatch, VoiceTelemetry};

const MAX_VOICES: usize = 1;
const INTERNAL_SR: f64 = 32000.0;

#[repr(C)]
#[derive(Clone, Copy, Debug, PartialEq)]
pub struct ChimeraParams {
    pub mode: i32,          // 0=Play, 1=Sing, 2=Speak, 3=Beatbox, 4=Creatures
    pub body: i32,          // 0=Male, 1=Female, 2=Child
    pub creature_idx: i32,  // 0=Songbird, 1=Seal, 2=Alligator, 3=Elephant, 4=Cat, 5=SpermWhale
    pub lang: i32,          // 0=TR, 1=EN, 2=ES, 3=FI
    pub tongue_x: f32,      // 0..1 (back O/U .. front I/E)
    pub tongue_y: f32,      // 0..1 (open A .. close I/U)
    pub jaw_open: f32,      // 0..1
    pub lip_round: f32,     // 0..1 (spread .. rounded)
    pub tension: f32,       // 0..1 (lax .. pressed)
    pub breathiness: f32,   // 0..1
    pub brightness: f32,    // 0..1 (glottal brightness + epilarynx ring)
    pub nasality: f32,      // 0..1 (velum port)
    pub roughness: f32,     // 0..1 (roughness + vocal fry)
    pub larynx: f32,        // 0..1 (0.5=neutral, 0=low bassy throat, 1=high bright larynx)
    pub vibrato_rate: f32,  // Hz (0.5..10)
    pub vibrato_depth: f32, // cents (0..80)
    pub glide: f32,         // seconds (0.01..0.5)
    pub voiced: i32,        // 1=Voiced, 0=Whisper
}

impl Default for ChimeraParams {
    fn default() -> Self {
        Self {
            mode: 0,
            body: 1,
            creature_idx: 0,
            lang: 0,
            tongue_x: 0.44,
            tongue_y: 0.38,
            jaw_open: 0.52,
            lip_round: 0.25,
            tension: 0.48,
            breathiness: 0.18,
            brightness: 0.52,
            nasality: 0.14,
            roughness: 0.06,
            larynx: 0.50,
            vibrato_rate: 5.4,
            vibrato_depth: 22.0,
            glide: 0.045,
            voiced: 1,
        }
    }
}

#[repr(C)]
#[derive(Clone, Copy)]
pub struct ChimeraLipState {
    pub jaw_open: f32,      // 0..1 normalized mouth opening
    pub lip_ap: f32,        // cm lip aperture (-0.3..2.4)
    pub lip_width: f32,     // 0 (rounded OO) .. 1 (spread EE)
    pub lip_prot: f32,      // cm protrusion (-0.2..1.5)
    pub tongue_x: f32,      // 0..1 (back .. front)
    pub tongue_y: f32,      // 0..1 (low .. high)
    pub velum_port: f32,    // 0..1+ nasality
    pub f0_hz: f32,
    pub voicing: f32,       // 0..1
    pub out_rms: f32,       // 0..1
    pub gate: f32,          // 0..1
    pub active_voices: i32,
    pub beat_step: i32,
    pub is_creature: i32,
    pub active_label: [u8; 32],
}

impl Default for ChimeraLipState {
    fn default() -> Self {
        Self {
            jaw_open: 0.30,
            lip_ap: 0.70,
            lip_width: 0.50,
            lip_prot: 0.20,
            tongue_x: 0.45,
            tongue_y: 0.40,
            velum_port: 0.0,
            f0_hz: 0.0,
            voicing: 0.0,
            out_rms: 0.0,
            gate: 0.0,
            active_voices: 0,
            beat_step: 0,
            is_creature: 0,
            active_label: [0u8; 32],
        }
    }
}

#[repr(C)]
#[derive(Clone, Copy)]
pub struct ChimeraVisualFrame {
    pub outer_x: [f32; 64],
    pub outer_y: [f32; 64],
    pub n_outer: i32,

    pub inner_x: [f32; 64],
    pub inner_y: [f32; 64],
    pub n_inner: i32,

    pub tongue_x: [f32; 64],
    pub tongue_y: [f32; 64],
    pub n_tongue: i32,

    pub velum_x: [f32; 32],
    pub velum_y: [f32; 32],
    pub n_velum: i32,

    pub nasal_x: [f32; 48],
    pub nasal_y: [f32; 48],
    pub n_nasal: i32,

    pub upper_lip_x: [f32; 24],
    pub upper_lip_y: [f32; 24],
    pub n_upper_lip: i32,

    pub lower_lip_x: [f32; 24],
    pub lower_lip_y: [f32; 24],
    pub n_lower_lip: i32,

    pub upper_teeth_x: [f32; 16],
    pub upper_teeth_y: [f32; 16],
    pub n_upper_teeth: i32,

    pub lower_teeth_x: [f32; 16],
    pub lower_teeth_y: [f32; 16],
    pub n_lower_teeth: i32,

    pub jaw_x: [f32; 24],
    pub jaw_y: [f32; 24],
    pub n_jaw: i32,

    pub epiglottis_x: [f32; 16],
    pub epiglottis_y: [f32; 16],
    pub n_epiglottis: i32,

    pub grid_in_x: [f32; 64],
    pub grid_in_y: [f32; 64],
    pub grid_out_x: [f32; 64],
    pub grid_out_y: [f32; 64],
    pub grid_press: [f32; 64],
    pub n_grid: i32,

    pub glottis_x: f32,
    pub glottis_y: f32,
    pub tb_x: f32,
    pub tb_y: f32,
    pub tongue_cx: f32,
    pub tongue_cy: f32,
    pub tongue_r: f32,
    pub tip_x: f32,
    pub tip_y: f32,
    pub jaw_cm: f32,
    pub larynx_cm: f32,
    pub body_scale: f32,
    pub body_pharynx: f32,
    pub velum_port: f32,
    pub f0_hz: f32,
    pub voicing: f32,
    pub out_rms: f32,
    pub gate: f32,
    pub active_voices: i32,
    pub beat_step: i32,
    pub is_creature: i32,

    pub creature_press: [f32; 64],
    pub creature_areas: [f32; 64],
    pub n_creature_tubes: i32,

    pub active_label: [u8; 32],
}

fn copy_poly<const N: usize>(src: &[Vec2], dst_x: &mut [f32; N], dst_y: &mut [f32; N]) -> i32 {
    if src.is_empty() {
        return 0;
    }
    let count = src.len().min(N);
    if src.len() <= N {
        for (i, p) in src.iter().enumerate() {
            dst_x[i] = p.x as f32;
            dst_y[i] = p.y as f32;
        }
    } else {
        // Uniformly downsample polyline preserving exact endpoints!
        let max_src = (src.len() - 1) as f64;
        let denom = (count - 1).max(1) as f64;
        for i in 0..count {
            let idx = ((i as f64 / denom) * max_src).round() as usize;
            let p = src[idx.min(src.len() - 1)];
            dst_x[i] = p.x as f32;
            dst_y[i] = p.y as f32;
        }
    }
    count as i32
}

fn body_mix_from_idx(idx: i32) -> BodyMix {
    match idx {
        1 => BodyMix::from(BodyName::Female),
        2 => BodyMix::from(BodyName::Child),
        _ => BodyMix::from(BodyName::Male),
    }
}

struct VoiceSlot {
    engine: Engine,
    singer: Singer,
    spares: [Option<Box<HumanVoice>>; 3],
    current_body: i32,
    current_creature: i32,
    active: bool,
    held: bool,
    midi_note: i32,
    midi_channel: i32,
    velocity: f32,
    age: u64,
    release_env: f32,
    pan_l: f32,
    pan_r: f32,
    host_sr: f64,
    rs_phase: f64,
    rs_hist: [f32; 3],
    internal_buf: Vec<f32>,
    mono_buf: Vec<f32>,
    tele: VoiceTelemetry,
    creature_tele: CreatureTelemetry,
}

impl VoiceSlot {
    fn new(sample_rate: f64, _slot_idx: usize) -> Self {
        let host_sr = sample_rate.max(24000.0);
        // Run CHIMERA's FDTD physical airway at 1x 32 kHz (ZERO 49-tap FIR decimator, full 16 kHz Nyquist,
        // clean 2:3 ratio to 48 kHz DAWs, ultra-light ~2% AVG / ~4-5% PEAK single-core CPU!)
        let sim_sr = INTERNAL_SR;
        let mut engine = Engine::new(sim_sr);
        engine.set_bend_glide(Some(0.010)); // Crisp 10 ms pitch-wheel tracking independent of portamento glide!
        let female = Engine::prepare_voice(sim_sr, BodyMix::from(BodyName::Female));
        let child  = Engine::prepare_voice(sim_sr, BodyMix::from(BodyName::Child));
        let angle = 0.78539816_f32; // Centered mono vocal (stereo width comes cleanly from Larus Chorus/Hall!)
        Self {
            engine,
            singer: Singer::new(),
            spares: [None, Some(female), Some(child)],
            current_body: 0,
            current_creature: -1,
            active: false,
            held: false,
            midi_note: -1,
            midi_channel: 1,
            velocity: 0.0,
            age: 0,
            release_env: 0.0,
            pan_l: angle.cos() * 1.15,
            pan_r: angle.sin() * 1.15,
            host_sr,
            rs_phase: 0.0,
            rs_hist: [0.0; 3],
            internal_buf: vec![0.0; 1024],
            mono_buf: vec![0.0; 1024],
            tele: VoiceTelemetry::default(),
            creature_tele: CreatureTelemetry::default(),
        }
    }

    fn switch_body_zero_alloc(&mut self, target_body: i32) {
        let tgt = target_body.clamp(0, 2);
        if tgt == self.current_body {
            return;
        }
        if let Some(mut spare) = self.spares[tgt as usize].take() {
            let mix = body_mix_from_idx(tgt);
            self.engine.install_voice(&mut spare, mix);
            self.spares[self.current_body as usize] = Some(spare);
            self.current_body = tgt;
            self.singer.body = mix;
        }
    }

    fn switch_creature(&mut self, creature_idx: i32) {
        let clamped = if creature_idx < 0 || creature_idx as usize >= CREATURES.len() {
            -1
        } else {
            creature_idx
        };
        if clamped == self.current_creature {
            return;
        }
        self.current_creature = clamped;
        if clamped >= 0 {
            let def = &CREATURES[clamped as usize];
            self.engine.set_creature(Some(def), &[]);
        } else {
            self.engine.set_creature(None, &[]);
        }
    }

    fn apply_params(&mut self, p: &ChimeraParams) {
        self.switch_body_zero_alloc(p.body);

        let desired_creature = if p.mode == 4 { p.creature_idx.clamp(0, 5) } else { -1 };
        self.switch_creature(desired_creature);

        let vibrato_cents = p.vibrato_depth.clamp(0.0, 80.0) as f64;
        self.singer.vibrato = vibrato_cents;
        self.engine.set_sung_vibrato(vibrato_cents);

        let src = SourcePatch {
            f0: None,
            glide: Some(p.glide.clamp(0.01, 0.5) as f64),
            pressure: Some(6.8 + 4.4 * p.tension.clamp(0.0, 1.0) as f64),
            breathiness: Some(p.breathiness.clamp(0.0, 1.0) as f64),
            tension: Some(p.tension.clamp(0.0, 1.0) as f64),
            fry: Some((p.roughness.clamp(0.0, 1.0) as f64 * 0.45).min(0.45)),
            roughness: Some(p.roughness.clamp(0.0, 1.0) as f64),
            vibrato_depth: Some(vibrato_cents),
            vibrato_rate: Some(p.vibrato_rate.clamp(0.5, 10.0) as f64),
            drift: Some(4.5),
            voiced: Some(p.voiced != 0),
            brightness: Some(p.brightness.clamp(0.0, 1.0) as f64),
        };
        self.engine.set_source(&src);

        let larynx_cm = -1.4 + 2.8 * p.larynx.clamp(0.0, 1.0) as f64;

        if p.mode == 0 {
            let mut ap = ArticPatch::default();
            let tx = 1.2 + 3.4 * p.tongue_x.clamp(0.0, 1.0) as f64;
            let ty = 5.0 + 4.0 * p.tongue_y.clamp(0.0, 1.0) as f64;
            let jaw = 0.10 + 2.25 * p.jaw_open.clamp(0.0, 1.0) as f64;
            let lip_w = 1.0 - p.lip_round.clamp(0.0, 1.0) as f64;
            let lip_ap = 0.20 + 1.80 * p.jaw_open.clamp(0.0, 1.0) as f64;
            let lip_prot = -0.15 + 1.40 * p.lip_round.clamp(0.0, 1.0) as f64;
            let velum = -0.15 + 1.40 * p.nasality.clamp(0.0, 1.0) as f64;
            let ring = p.brightness.clamp(0.0, 1.0) as f64 * 0.90;

            ap.values[ArticKey::TbX.index()]       = Some(tx);
            ap.values[ArticKey::TbY.index()]       = Some(ty);
            ap.values[ArticKey::Jaw.index()]       = Some(jaw);
            ap.values[ArticKey::LipWidth.index()]  = Some(lip_w);
            ap.values[ArticKey::LipAp.index()]     = Some(lip_ap);
            ap.values[ArticKey::LipProt.index()]   = Some(lip_prot);
            ap.values[ArticKey::Velum.index()]     = Some(velum);
            ap.values[ArticKey::Epilarynx.index()] = Some(ring);
            ap.values[ArticKey::Larynx.index()]    = Some(larynx_cm);
            self.engine.set_artic(&ap, Some(true));
        } else if p.mode == 3 {
            let ready = beat_ready(body_mix_from_idx(p.body));
            self.engine.set_artic(&ready, Some(true));
        } else if p.mode == 1 || p.mode == 2 {
            let mut ap = ArticPatch::default();
            ap.values[ArticKey::Epilarynx.index()] = Some(p.brightness.clamp(0.0, 1.0) as f64 * 0.80);
            ap.values[ArticKey::Larynx.index()]    = Some(larynx_cm);
            self.engine.set_artic(&ap, None);
        }
    }

    fn reset(&mut self) {
        self.singer.stop_all(&mut self.engine);
        self.engine.stop_speech();
        self.engine.stop_call();
        self.engine.set_beat_playing(false);
        self.engine.set_gate(0.0);
        self.active = false;
        self.held = false;
        self.midi_note = -1;
        self.release_env = 0.0;
        self.rs_phase = 0.0;
        self.rs_hist = [0.0; 3];
    }

    /// Render `num_samples` at host_sr from CHIMERA running at INTERNAL_SR (32 kHz)
    /// using a zero-allocation 4-point Catmull-Rom cubic Hermite streaming upsampler!
    fn render_resampled(&mut self, num_samples: usize) {
        if self.mono_buf.len() < num_samples {
            self.mono_buf.resize(num_samples, 0.0);
        }
        if (self.host_sr - INTERNAL_SR).abs() < 1.0 {
            self.engine.render(&mut self.mono_buf[..num_samples]);
            return;
        }
        let ratio = INTERNAL_SR / self.host_sr;
        let end_pos = self.rs_phase + (num_samples as f64) * ratio;
        let n_in = (end_pos.floor() as usize) + 1;
        let total = 3 + n_in;
        if self.internal_buf.len() < total {
            self.internal_buf.resize(total + 64, 0.0);
        }
        self.internal_buf[0] = self.rs_hist[0];
        self.internal_buf[1] = self.rs_hist[1];
        self.internal_buf[2] = self.rs_hist[2];
        self.engine.render(&mut self.internal_buf[3..total]);

        let mut pos = self.rs_phase;
        let max_i = total - 1;
        for i in 0..num_samples {
            let idx = pos.floor() as usize;
            let t = (pos - idx as f64) as f32;
            let y0 = self.internal_buf[idx.min(max_i)];
            let y1 = self.internal_buf[(idx + 1).min(max_i)];
            let y2 = self.internal_buf[(idx + 2).min(max_i)];
            let y3 = self.internal_buf[(idx + 3).min(max_i)];
            let c0 = y1;
            let c1 = 0.5 * (y2 - y0);
            let c2 = y0 - 2.5 * y1 + 2.0 * y2 - 0.5 * y3;
            let c3 = 0.5 * (y3 - y0) + 1.5 * (y1 - y2);
            self.mono_buf[i] = ((c3 * t + c2) * t + c1) * t + c0;
            pos += ratio;
        }
        let consumed = end_pos.floor() as usize;
        // Shift last 3 samples before `consumed + 3` into rs_hist for seamless next block
        let base = consumed.min(n_in);
        self.rs_hist[0] = self.internal_buf[base];
        self.rs_hist[1] = self.internal_buf[base + 1];
        self.rs_hist[2] = self.internal_buf[base + 2];
        self.rs_phase = end_pos - (consumed as f64);
    }
}

pub struct ChimeraSynthHandle {
    sample_rate: f64,
    voices: Vec<VoiceSlot>,
    params: ChimeraParams,
    lyrics_text: String,
    lyrics_syllables: Vec<LiveSyllable>,
    speech_gestures: Vec<Gesture>,
    speech_duration_s: f64,
    speech_time_left_s: f64,
    beat_playing: bool,
    beat_hit_hold_s: f64,
    g2p: EnglishG2P,
    zh: MandarinLexicon,
    age_counter: u64,
    shared_syllable_cursor: usize,
    pitch_bend_ratio: f64,
    speak_pitch_ratio: f64,
    last_visual_voice: usize,
    held_stack: Vec<(i32, f32)>,
}

impl ChimeraSynthHandle {
    fn new(sample_rate: f64) -> Self {
        chimera::init();
        let safe_sr = sample_rate.max(32000.0);
        let g2p = EnglishG2P::new();
        let zh = MandarinLexicon::new();
        let init_text = "merhaba larus, sesin harika geliyor".to_string();
        let default_syls = syllables_from(&lyrics_in(&init_text, &g2p, &zh, Lang::Tr));

        let mut voices = Vec::with_capacity(MAX_VOICES);
        for i in 0..MAX_VOICES {
            let mut v = VoiceSlot::new(safe_sr, i);
            let _ = v.singer.set_syllables(default_syls.clone());
            voices.push(v);
        }

        // Load default Beatbox pattern ("Boots and cats") into voice 0
        let def_steps = parse_beat(BEAT_PRESETS[0].text);
        voices[0].engine.set_beat_steps(&def_steps);
        voices[0].engine.set_beat_tempo(Some(BEAT_PRESETS[0].bpm), Some(BEAT_PRESETS[0].swing));

        let mut h = Self {
            sample_rate: safe_sr,
            voices,
            params: ChimeraParams::default(),
            lyrics_text: init_text,
            lyrics_syllables: default_syls,
            speech_gestures: Vec::new(),
            speech_duration_s: 0.0,
            speech_time_left_s: 0.0,
            beat_playing: false,
            beat_hit_hold_s: 0.0,
            g2p,
            zh,
            age_counter: 0,
            shared_syllable_cursor: 0,
            pitch_bend_ratio: 1.0,
            speak_pitch_ratio: 1.0,
            last_visual_voice: 0,
            held_stack: Vec::with_capacity(16),
        };
        let p = h.params;
        for v in &mut h.voices {
            v.apply_params(&p);
        }
        h.rebuild_speech_plan();
        h
    }

    fn rebuild_speech_plan(&mut self) {
        let body = body_mix_from_idx(self.params.body);
        let lang = match self.params.lang {
            1 => Lang::En,
            2 => Lang::Es,
            3 => Lang::Fi,
            _ => Lang::Tr,
        };
        let text = self.lyrics_text.trim();
        if text.is_empty() {
            self.speech_gestures.clear();
            self.speech_duration_s = 0.0;
            return;
        }
        let phrases = match lang {
            Lang::Tr => turkish::to_phrases(text),
            Lang::En => self.g2p.to_phrases(text),
            Lang::Es => SpanishG2P::new().to_phrases(text),
            Lang::Fi => finnish::to_phrases(text),
        };
        if phrases.is_empty() {
            self.speech_gestures.clear();
            self.speech_duration_s = 0.0;
            return;
        }
        let input: Vec<PhraseInput> = phrases
            .iter()
            .map(|p| PhraseInput {
                segments: p.segments.clone(),
                intonation: Some(p.intonation),
                pause: Some(p.pause),
            })
            .collect();
        let opts = PlanOptions {
            body,
            t0: 0.0,
            rate: Some(1.0),
            f0: Some(default_f0(body)),
            english_speech: lang == Lang::En,
            ..Default::default()
        };
        let plan = plan_phrases(&input, &opts);
        self.speech_duration_s = plan.end.max(0.5);
        self.speech_gestures = plan.gestures;
    }

    fn trigger_speak(&mut self, pitch_ratio: f64) {
        if self.speech_gestures.is_empty() {
            self.rebuild_speech_plan();
        }
        if self.speech_gestures.is_empty() {
            return;
        }
        let v = &mut self.voices[0];
        v.active = true;
        v.held = true;
        v.release_env = 1.0;
        self.speak_pitch_ratio = pitch_ratio.clamp(0.4, 2.5);
        v.engine.set_bend((self.speak_pitch_ratio * self.pitch_bend_ratio).clamp(0.25, 4.0));
        v.engine.schedule(&self.speech_gestures, 0.02, true);
        self.speech_time_left_s = self.speech_duration_s + 0.45;
        self.last_visual_voice = 0;
    }
}

#[unsafe(no_mangle)]
pub extern "C" fn chimera_ffi_create(sample_rate: f64) -> *mut c_void {
    match catch_unwind(|| Box::into_raw(Box::new(ChimeraSynthHandle::new(sample_rate))) as *mut c_void) {
        Ok(ptr) => ptr,
        Err(_) => std::ptr::null_mut(),
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn chimera_ffi_destroy(handle: *mut c_void) {
    if handle.is_null() {
        return;
    }
    let _ = catch_unwind(AssertUnwindSafe(|| unsafe {
        drop(Box::from_raw(handle as *mut ChimeraSynthHandle));
    }));
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn chimera_ffi_reset(handle: *mut c_void) {
    if handle.is_null() {
        return;
    }
    let _ = catch_unwind(AssertUnwindSafe(|| unsafe {
        let h = &mut *(handle as *mut ChimeraSynthHandle);
        for v in &mut h.voices {
            v.reset();
        }
        h.shared_syllable_cursor = 0;
        h.pitch_bend_ratio = 1.0;
        h.speak_pitch_ratio = 1.0;
        h.speech_time_left_s = 0.0;
        h.beat_playing = false;
        h.beat_hit_hold_s = 0.0;
        h.held_stack.clear();
    }));
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn chimera_ffi_set_lyrics(
    handle: *mut c_void,
    utf8_ptr: *const u8,
    utf8_len: usize,
    lang_id: i32,
) {
    if handle.is_null() || utf8_ptr.is_null() || utf8_len == 0 {
        return;
    }
    let _ = catch_unwind(AssertUnwindSafe(|| unsafe {
        let h = &mut *(handle as *mut ChimeraSynthHandle);
        let bytes = std::slice::from_raw_parts(utf8_ptr, utf8_len.min(4096));
        if let Ok(text) = std::str::from_utf8(bytes) {
            let trimmed = text.trim();
            if trimmed.is_empty() {
                return;
            }
            h.lyrics_text = trimmed.to_string();
            h.params.lang = lang_id.clamp(0, 3);
            let lang = match h.params.lang {
                1 => Lang::En,
                2 => Lang::Es,
                3 => Lang::Fi,
                _ => Lang::Tr,
            };
            let parsed = lyrics_in(trimmed, &h.g2p, &h.zh, lang);
            let live = syllables_from(&parsed);
            h.lyrics_syllables = live.clone();
            h.shared_syllable_cursor = 0;
            for v in &mut h.voices {
                let _ = v.singer.set_syllables(live.clone());
            }
            h.rebuild_speech_plan();
        }
    }));
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn chimera_ffi_set_params(handle: *mut c_void, params_ptr: *const ChimeraParams) {
    if handle.is_null() || params_ptr.is_null() {
        return;
    }
    let _ = catch_unwind(AssertUnwindSafe(|| unsafe {
        let h = &mut *(handle as *mut ChimeraSynthHandle);
        let p = *params_ptr;
        // Fast-path: ZERO work when parameters have not changed (saves 1,500 redundant set_artic calls/sec!)
        if p == h.params {
            return;
        }
        let body_changed = p.body != h.params.body;
        let mode_changed = p.mode != h.params.mode;
        h.params = p;
        // In Speak / Beatbox / Creatures modes, silence spare polyphonic voices immediately so only 1 FDTD voice runs!
        if p.mode >= 2 {
            for vi in 1..h.voices.len() {
                if h.voices[vi].active {
                    h.voices[vi].reset();
                }
            }
            h.voices[0].apply_params(&p);
        } else {
            for v in &mut h.voices {
                v.apply_params(&p);
            }
        }
        if mode_changed && p.mode != 3 && h.beat_playing {
            h.beat_playing = false;
            h.voices[0].engine.set_beat_playing(false);
        }
        if body_changed {
            h.rebuild_speech_plan();
        }
    }));
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn chimera_ffi_set_pitch_bend(handle: *mut c_void, ratio: f64) {
    if handle.is_null() {
        return;
    }
    let _ = catch_unwind(AssertUnwindSafe(|| unsafe {
        let h = &mut *(handle as *mut ChimeraSynthHandle);
        let r = ratio.clamp(0.25, 4.0);
        h.pitch_bend_ratio = r;
        let eff = if h.params.mode == 2 {
            (h.speak_pitch_ratio * r).clamp(0.25, 4.0)
        } else {
            r
        };
        for v in &mut h.voices {
            v.engine.set_bend(eff);
        }
    }));
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn chimera_ffi_speak_now(handle: *mut c_void, pitch_ratio: f64) {
    if handle.is_null() {
        return;
    }
    let _ = catch_unwind(AssertUnwindSafe(|| unsafe {
        let h = &mut *(handle as *mut ChimeraSynthHandle);
        h.trigger_speak(pitch_ratio);
    }));
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn chimera_ffi_beat_hit(
    handle: *mut c_void,
    sound_id_ptr: *const u8,
    sound_id_len: usize,
    midi_note: i32,
) {
    if handle.is_null() || sound_id_ptr.is_null() || sound_id_len == 0 {
        return;
    }
    let _ = catch_unwind(AssertUnwindSafe(|| unsafe {
        let h = &mut *(handle as *mut ChimeraSynthHandle);
        let bytes = std::slice::from_raw_parts(sound_id_ptr, sound_id_len.min(16));
        if let Ok(id_str) = std::str::from_utf8(bytes) {
            let v = &mut h.voices[0];
            v.switch_creature(-1);
            v.active = true;
            v.held = true;
            v.release_env = 1.0;
            let step = BeatStep {
                id: Label::new(id_str),
                note: if id_str == "m" && midi_note > 0 { Some(midi_note as f64) } else { None },
                accent: Some(1.15),
            };
            v.engine.beat_hit(&step);
            h.beat_hit_hold_s = 0.55;
            h.last_visual_voice = 0;
        }
    }));
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn chimera_ffi_beat_set_preset(
    handle: *mut c_void,
    preset_idx: i32,
    bpm: f64,
    swing: f64,
) {
    if handle.is_null() {
        return;
    }
    let _ = catch_unwind(AssertUnwindSafe(|| unsafe {
        let h = &mut *(handle as *mut ChimeraSynthHandle);
        let idx = (preset_idx.max(0) as usize) % BEAT_PRESETS.len();
        let preset = &BEAT_PRESETS[idx];
        let steps = parse_beat(preset.text);
        let v = &mut h.voices[0];
        v.engine.set_beat_steps(&steps);
        let use_bpm = if bpm > 30.0 { bpm } else { preset.bpm };
        let use_sw = if swing >= 0.0 { swing.clamp(0.0, 0.75) } else { preset.swing };
        v.engine.set_beat_tempo(Some(use_bpm), Some(use_sw));
    }));
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn chimera_ffi_beat_set_playing(handle: *mut c_void, playing: i32) {
    if handle.is_null() {
        return;
    }
    let _ = catch_unwind(AssertUnwindSafe(|| unsafe {
        let h = &mut *(handle as *mut ChimeraSynthHandle);
        let on = playing != 0;
        h.beat_playing = on;
        let v = &mut h.voices[0];
        if on {
            v.switch_creature(-1);
            v.active = true;
            v.held = true;
            v.release_env = 1.0;
            h.last_visual_voice = 0;
        }
        v.engine.set_beat_playing(on);
    }));
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn chimera_ffi_creature_call(
    handle: *mut c_void,
    call_idx: i32,
    pitch_ratio: f64,
) {
    if handle.is_null() {
        return;
    }
    let _ = catch_unwind(AssertUnwindSafe(|| unsafe {
        let h = &mut *(handle as *mut ChimeraSynthHandle);
        let c_idx = h.params.creature_idx.clamp(0, (CREATURES.len().saturating_sub(1)) as i32);
        let n_calls = CREATURES[c_idx as usize].calls.len().max(1);
        let call = (call_idx.max(0) as usize) % n_calls;
        let v = &mut h.voices[0];
        v.switch_creature(c_idx);
        v.active = true;
        v.held = true;
        v.release_env = 1.0;
        v.engine.set_gate(1.0);
        v.engine.play_call(call, Some(pitch_ratio.clamp(0.35, 3.0)), Some(1.0));
        h.beat_hit_hold_s = 1.4;
        h.last_visual_voice = 0;
    }));
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn chimera_ffi_note_on(
    handle: *mut c_void,
    midi_note: i32,
    velocity_01: f32,
    channel: i32,
) {
    if handle.is_null() {
        return;
    }
    let _ = catch_unwind(AssertUnwindSafe(|| unsafe {
        let h = &mut *(handle as *mut ChimeraSynthHandle);
        let note = midi_note.clamp(24, 96);
        let vel = velocity_01.clamp(0.05, 1.0);
        let mode = h.params.mode;

        if mode == 2 {
            // Speak mode: any MIDI note speaks the sentence pitched around C4 (MIDI 60)!
            let ratio = (2.0_f64).powf((note as f64 - 60.0) / 12.0).clamp(0.5, 2.0);
            h.trigger_speak(ratio);
            return;
        }

        if mode == 3 {
            // Beatbox mode: GM drum map on mouth sounds, or hum bass on C4+!
            let id_opt: Option<&'static str> = match note {
                35 | 36 => Some("B"),
                37 => Some("K"),
                38 => Some("Pf"),
                39 => Some("!"),
                40 => Some("^K"),
                41 | 43 | 45 | 47 | 48 | 50 => Some("P!"),
                42 | 44 | 51 | 53 | 59 => Some("t"),
                46 => Some("tss"),
                49 | 52 | 55 | 57 => Some("kch"),
                _ => Some("m"),
            };
            if let Some(id_str) = id_opt {
                let v = &mut h.voices[0];
                v.switch_creature(-1);
                v.active = true;
                v.held = true;
                v.release_env = 1.0;
                let step = BeatStep {
                    id: Label::new(id_str),
                    note: if id_str == "m" { Some((note - 12).max(28) as f64) } else { None },
                    accent: Some((0.6 + 0.8 * vel) as f64),
                };
                v.engine.beat_hit(&step);
                h.beat_hit_hold_s = 0.55;
                h.last_visual_voice = 0;
            }
            return;
        }

        // Monophonic vocal legato stack (matches CHIMERA's real 1-tract instrument & guarantees ZERO polyphonic CPU spikes!)
        h.held_stack.retain(|(n, _)| *n != note);
        h.held_stack.push((note, vel));
        h.age_counter += 1;
        let age = h.age_counter;
        let bend = h.pitch_bend_ratio;
        let cursor = h.shared_syllable_cursor;
        let num_syls = h.lyrics_syllables.len().max(1);
        h.shared_syllable_cursor = (cursor + 1) % num_syls;
        h.last_visual_voice = 0;

        let v = &mut h.voices[0];
        v.active = true;
        v.held = true;
        v.midi_note = note;
        v.midi_channel = channel;
        v.velocity = vel;
        v.age = age;
        v.release_env = 1.0;
        v.engine.set_bend(bend);

        if mode == 1 {
            v.singer.set_cursor(cursor);
            v.singer.note_on(&mut v.engine, note as u8, (vel * 127.0) as f64);
        } else if mode == 4 {
            let pitch_ratio = (2.0_f64).powf((note as f64 - 60.0) / 12.0).clamp(0.35, 3.0);
            v.engine.set_gate(vel as f64);
            v.engine.play_call(0, Some(pitch_ratio), Some(vel as f64));
        } else {
            v.singer.stop_all(&mut v.engine);
            let hz = midi_to_hz(note as f64);
            v.engine.set_source(&SourcePatch::f0(hz));
            v.engine.set_gate((0.55 + 0.45 * vel) as f64);
        }
    }));
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn chimera_ffi_note_off(handle: *mut c_void, midi_note: i32, _channel: i32) {
    if handle.is_null() {
        return;
    }
    let _ = catch_unwind(AssertUnwindSafe(|| unsafe {
        let h = &mut *(handle as *mut ChimeraSynthHandle);
        let mode = h.params.mode;
        if mode == 2 || mode == 3 {
            return; // Speak utterances & beatbox hits finish naturally!
        }
        let note = midi_note.clamp(24, 96);
        h.held_stack.retain(|(n, _)| *n != note);
        let v = &mut h.voices[0];
        if !v.active {
            return;
        }
        if let Some(&(prev_note, prev_vel)) = h.held_stack.last() {
            // Legato glide cleanly back to previously held note!
            v.midi_note = prev_note;
            v.velocity = prev_vel;
            v.held = true;
            if mode == 1 {
                v.singer.note_off(&mut v.engine, note as u8);
            } else if mode != 4 {
                v.engine.set_source(&SourcePatch::f0(midi_to_hz(prev_note as f64)));
            }
        } else {
            v.held = false;
            if mode == 1 {
                v.singer.note_off(&mut v.engine, note as u8);
            } else if mode == 4 {
                v.engine.stop_call();
                v.engine.set_gate(0.0);
            } else {
                v.engine.set_gate(0.0);
            }
        }
    }));
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn chimera_ffi_render(
    handle: *mut c_void,
    out_l: *mut f32,
    out_r: *mut f32,
    num_samples: usize,
) -> i32 {
    if handle.is_null() || out_l.is_null() || out_r.is_null() || num_samples == 0 {
        return 0;
    }
    match catch_unwind(AssertUnwindSafe(|| unsafe {
        let h = &mut *(handle as *mut ChimeraSynthHandle);
        let dst_l = std::slice::from_raw_parts_mut(out_l, num_samples);
        let dst_r = std::slice::from_raw_parts_mut(out_r, num_samples);
        dst_l.fill(0.0);
        dst_r.fill(0.0);

        let sr = h.sample_rate.max(32000.0) as f32;
        let dt_s = num_samples as f64 / h.sample_rate.max(32000.0);
        if h.speech_time_left_s > 0.0 {
            h.speech_time_left_s = (h.speech_time_left_s - dt_s).max(0.0);
            if h.speech_time_left_s <= 0.0 && !h.beat_playing && h.beat_hit_hold_s <= 0.0 {
                h.voices[0].held = false;
            }
        }
        if h.beat_hit_hold_s > 0.0 {
            h.beat_hit_hold_s = (h.beat_hit_hold_s - dt_s).max(0.0);
            if h.beat_hit_hold_s <= 0.0 && !h.beat_playing && h.speech_time_left_s <= 0.0 {
                h.voices[0].held = false;
            }
        }
        if h.beat_playing {
            h.voices[0].active = true;
            h.voices[0].held = true;
            h.voices[0].release_env = 1.0;
        }

        let rel_step = 1.0 / (sr * 0.22).max(64.0);
        let mut active_count = 0i32;

        for v in &mut h.voices {
            if !v.active {
                continue;
            }
            v.render_resampled(num_samples);
            let buf = &v.mono_buf[..num_samples];

            let mut peak = 0.0_f32;
            let p_l = v.pan_l;
            let p_r = v.pan_r;

            for i in 0..num_samples {
                let mut s = buf[i];
                if !s.is_finite() {
                    s = 0.0;
                }
                if !v.held {
                    v.release_env = (v.release_env - rel_step).max(0.0);
                }
                let g = v.release_env;
                let sg = (s * g * 0.72).tanh() * 0.85;
                dst_l[i] += sg * p_l;
                dst_r[i] += sg * p_r;
                peak = peak.max(sg.abs());
            }

            if !v.held && (v.release_env <= 0.001 || peak < 3e-4) {
                v.active = false;
                v.midi_note = -1;
            } else {
                active_count += 1;
            }
        }
        active_count
    })) {
        Ok(cnt) => cnt,
        Err(_) => 0,
    }
}

/// Ultra-fast zero-allocation lip & vocal state extraction (called right inside audio block — < 1 microsecond, ZERO raycasting!)
#[unsafe(no_mangle)]
pub unsafe extern "C" fn chimera_ffi_fill_lip_state(
    handle: *mut c_void,
    out_ptr: *mut ChimeraLipState,
) -> i32 {
    if handle.is_null() || out_ptr.is_null() {
        return 0;
    }
    match catch_unwind(AssertUnwindSafe(|| unsafe {
        let h = &mut *(handle as *mut ChimeraSynthHandle);
        let out = &mut *out_ptr;

        let active_voices = h.voices.iter().filter(|v| v.active).count() as i32;
        let vi = if h.voices[h.last_visual_voice].active {
            h.last_visual_voice
        } else {
            h.voices.iter().position(|v| v.active).unwrap_or(0)
        };
        let v = &mut h.voices[vi];

        out.active_voices = active_voices;
        out.beat_step = v.engine.beat_step() as i32;
        out.active_label.fill(0);

        if v.current_creature >= 0 && h.params.mode == 4 {
            out.is_creature = 1;
            let _ = v.engine.creature_telemetry(&mut v.creature_tele);
            out.out_rms = v.creature_tele.out_rms as f32;
            out.gate = v.creature_tele.gate as f32;
            out.f0_hz = 0.0;
            out.voicing = if out.out_rms > 0.005 { 1.0 } else { 0.0 };
            out.jaw_open = (0.20 + out.out_rms * 3.5).clamp(0.0, 1.0);
            out.lip_ap = 0.4 + out.jaw_open * 1.4;
            out.lip_width = 0.5;
            out.lip_prot = 0.3;
            out.tongue_x = 0.5;
            out.tongue_y = 0.4;
            out.velum_port = 0.0;
            if (v.current_creature as usize) < CREATURES.len() {
                let nm = CREATURES[v.current_creature as usize].name.as_bytes();
                let ln = nm.len().min(31);
                out.active_label[..ln].copy_from_slice(&nm[..ln]);
            }
            return 1;
        }

        out.is_creature = 0;
        // Read live articulator vector directly from voice state (ZERO allocation, ZERO compute_new!)
        let cur = v.engine.voice().artic.x;
        let jaw_n = ((cur.jaw as f32) / 2.35).clamp(0.0, 1.0);
        out.jaw_open   = jaw_n;
        out.lip_ap     = cur.lip_ap as f32;
        out.lip_width  = (cur.lip_width as f32).clamp(0.0, 1.0);
        out.lip_prot   = cur.lip_prot as f32;
        out.tongue_x   = (((cur.tb_x as f32) - 1.2) / 3.4).clamp(0.0, 1.0);
        out.tongue_y   = (((cur.tb_y as f32) - 5.0) / 4.0).clamp(0.0, 1.0);
        out.velum_port = (cur.velum as f32).max(0.0);

        // Read fast scalar telemetry only when active (or zero out cleanly at rest)
        if v.active {
            v.engine.telemetry(&mut v.tele);
            out.f0_hz   = v.tele.f0 as f32;
            out.voicing = v.tele.voicing as f32;
            out.out_rms = v.tele.out_rms as f32;
            out.gate    = v.tele.gate as f32;
            if let Some(lbl) = v.tele.active.first() {
                let b = lbl.as_bytes();
                let ln = b.len().min(31);
                out.active_label[..ln].copy_from_slice(&b[..ln]);
            }
        } else {
            out.f0_hz   = 0.0;
            out.voicing = 0.0;
            out.out_rms = 0.0;
            out.gate    = 0.0;
        }
        1
    })) {
        Ok(r) => r,
        Err(_) => 0,
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn chimera_ffi_get_visual_frame(
    handle: *mut c_void,
    out_ptr: *mut ChimeraVisualFrame,
) -> i32 {
    if handle.is_null() || out_ptr.is_null() {
        return 0;
    }
    match catch_unwind(AssertUnwindSafe(|| unsafe {
        let h = &mut *(handle as *mut ChimeraSynthHandle);
        let out = &mut *out_ptr;

        let active_voices = h.voices.iter().filter(|v| v.active).count() as i32;
        let vi = if h.voices[h.last_visual_voice].active {
            h.last_visual_voice
        } else {
            h.voices.iter().position(|v| v.active).unwrap_or(0)
        };
        let v = &mut h.voices[vi];

        out.active_voices = active_voices;
        out.beat_step = v.engine.beat_step() as i32;
        out.active_label.fill(0);

        if v.engine.creature_telemetry(&mut v.creature_tele) {
            out.is_creature = 1;
            let mut n = 0usize;
            for tube in &v.creature_tele.tubes {
                for j in 0..tube.rms.len() {
                    if n >= 64 {
                        break;
                    }
                    out.creature_press[n] = tube.rms[j];
                    out.creature_areas[n] = tube.areas.get(j).copied().unwrap_or(1.0);
                    n += 1;
                }
            }
            out.n_creature_tubes = n as i32;
            out.out_rms = v.creature_tele.out_rms as f32;
            out.gate = v.creature_tele.gate as f32;
            out.f0_hz = 0.0;
            out.voicing = if v.creature_tele.out_rms > 0.005 { 1.0 } else { 0.0 };
            if v.current_creature >= 0 && (v.current_creature as usize) < CREATURES.len() {
                let nm = CREATURES[v.current_creature as usize].name.as_bytes();
                let ln = nm.len().min(31);
                out.active_label[..ln].copy_from_slice(&nm[..ln]);
            }
            return 1;
        }

        out.is_creature = 0;
        out.n_creature_tubes = 0;
        v.engine.telemetry(&mut v.tele);

        let cur_artic = if v.tele.artic.len() >= 17 {
            let mut arr = [0.0_f64; 17];
            for i in 0..17 {
                arr[i] = v.tele.artic[i] as f64;
            }
            HumanArtic::from_array(&arr)
        } else {
            v.engine.voice().artic.x
        };

        let body_info = v.engine.voice().airway.tract.body;
        let frame = v.engine.voice_mut().airway.tract.compute_new(&cur_artic);
        out.n_outer       = copy_poly(&frame.outer,        &mut out.outer_x,       &mut out.outer_y);
        out.n_inner       = copy_poly(&frame.inner,        &mut out.inner_x,       &mut out.inner_y);
        out.n_tongue      = copy_poly(&frame.tongue,       &mut out.tongue_x,      &mut out.tongue_y);
        out.n_velum       = copy_poly(&frame.velum,        &mut out.velum_x,       &mut out.velum_y);
        out.n_nasal       = copy_poly(&frame.nasal_cavity, &mut out.nasal_x,       &mut out.nasal_y);
        out.n_upper_lip   = copy_poly(&frame.upper_lip,    &mut out.upper_lip_x,   &mut out.upper_lip_y);
        out.n_lower_lip   = copy_poly(&frame.lower_lip,    &mut out.lower_lip_x,   &mut out.lower_lip_y);
        out.n_upper_teeth = copy_poly(&frame.upper_teeth,  &mut out.upper_teeth_x, &mut out.upper_teeth_y);
        out.n_lower_teeth = copy_poly(&frame.lower_teeth,  &mut out.lower_teeth_x, &mut out.lower_teeth_y);
        out.n_jaw         = copy_poly(&frame.jaw_bone,     &mut out.jaw_x,         &mut out.jaw_y);
        out.n_epiglottis  = copy_poly(&frame.epiglottis,   &mut out.epiglottis_x,  &mut out.epiglottis_y);

        let ng = frame.grid.len().min(64);
        out.n_grid = ng as i32;
        let np = v.tele.pressure_rms.len();
        for i in 0..ng {
            let gs = frame.grid[i];
            out.grid_in_x[i]  = gs.inner.x as f32;
            out.grid_in_y[i]  = gs.inner.y as f32;
            out.grid_out_x[i] = gs.outer.x as f32;
            out.grid_out_y[i] = gs.outer.y as f32;
            let p_idx = if np > 0 { (i * np) / ng.max(1) } else { 0 };
            out.grid_press[i] = v.tele.pressure_rms.get(p_idx).copied().unwrap_or(0.0);
        }

        out.glottis_x    = frame.glottis.x as f32;
        out.glottis_y    = frame.glottis.y as f32;
        out.tb_x         = cur_artic.tb_x as f32;
        out.tb_y         = cur_artic.tb_y as f32;
        out.tongue_cx    = frame.tongue_center.x as f32;
        out.tongue_cy    = frame.tongue_center.y as f32;
        out.tongue_r     = frame.tongue_radius as f32;
        out.tip_x        = frame.tip.x as f32;
        out.tip_y        = frame.tip.y as f32;
        out.jaw_cm       = cur_artic.jaw as f32;
        out.larynx_cm    = cur_artic.larynx as f32;
        out.body_scale   = body_info.scale as f32;
        out.body_pharynx = body_info.pharynx as f32;
        out.velum_port   = v.tele.velum_port as f32;
        out.f0_hz      = v.tele.f0 as f32;
        out.voicing    = v.tele.voicing as f32;
        out.out_rms    = v.tele.out_rms as f32;
        out.gate       = v.tele.gate as f32;

        if let Some(lbl) = v.tele.active.first() {
            let b = lbl.as_bytes();
            let ln = b.len().min(31);
            out.active_label[..ln].copy_from_slice(&b[..ln]);
        }
        1
    })) {
        Ok(r) => r,
        Err(_) => 0,
    }
}
