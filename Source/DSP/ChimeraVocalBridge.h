#pragma once
#include <juce_core/juce_core.h>
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <cmath>
#include <algorithm>

extern "C"
{
    struct ChimeraParamsC
    {
        int32_t mode;          // 0=Play, 1=Sing, 2=Speak, 3=Beatbox, 4=Creatures
        int32_t body;          // 0=Male, 1=Female, 2=Child
        int32_t creature_idx;  // 0=Songbird, 1=Seal, 2=Alligator, 3=Elephant, 4=Cat, 5=SpermWhale
        int32_t lang;          // 0=TR, 1=EN, 2=ES, 3=FI
        float   tongue_x;      // 0..1
        float   tongue_y;      // 0..1
        float   jaw_open;      // 0..1
        float   lip_round;     // 0..1
        float   tension;       // 0..1
        float   breathiness;   // 0..1
        float   brightness;    // 0..1
        float   nasality;      // 0..1
        float   roughness;     // 0..1
        float   larynx;        // 0..1
        float   vibrato_rate;  // Hz
        float   vibrato_depth; // cents
        float   glide;         // seconds
        int32_t voiced;        // 1=Voiced, 0=Whisper
    };

    struct ChimeraLipStateC
    {
        float   jaw_open;
        float   lip_ap;
        float   lip_width;
        float   lip_prot;
        float   tongue_x;
        float   tongue_y;
        float   velum_port;
        float   f0_hz;
        float   voicing;
        float   out_rms;
        float   gate;
        int32_t active_voices;
        int32_t beat_step;
        int32_t is_creature;
        uint8_t active_label[32];
    };

    struct ChimeraVisualFrameC
    {
        float outer_x[64], outer_y[64];             int32_t n_outer;
        float inner_x[64], inner_y[64];             int32_t n_inner;
        float tongue_x[64], tongue_y[64];           int32_t n_tongue;
        float velum_x[32], velum_y[32];             int32_t n_velum;
        float nasal_x[48], nasal_y[48];             int32_t n_nasal;
        float upper_lip_x[24], upper_lip_y[24];     int32_t n_upper_lip;
        float lower_lip_x[24], lower_lip_y[24];     int32_t n_lower_lip;
        float upper_teeth_x[16], upper_teeth_y[16]; int32_t n_upper_teeth;
        float lower_teeth_x[16], lower_teeth_y[16]; int32_t n_lower_teeth;
        float jaw_x[24], jaw_y[24];                 int32_t n_jaw;
        float epiglottis_x[16], epiglottis_y[16];   int32_t n_epiglottis;

        float grid_in_x[64], grid_in_y[64];
        float grid_out_x[64], grid_out_y[64];
        float grid_press[64];                       int32_t n_grid;

        float   glottis_x, glottis_y;
        float   tb_x, tb_y;
        float   tongue_cx, tongue_cy, tongue_r;
        float   tip_x, tip_y;
        float   jaw_cm, larynx_cm;
        float   body_scale, body_pharynx;
        float   velum_port;
        float   f0_hz;
        float   voicing;
        float   out_rms;
        float   gate;
        int32_t active_voices;
        int32_t beat_step;
        int32_t is_creature;

        float   creature_press[64];
        float   creature_areas[64];
        int32_t n_creature_tubes;

        uint8_t active_label[32];
    };

    void*   chimera_ffi_create(double sample_rate);
    void    chimera_ffi_destroy(void* handle);
    void    chimera_ffi_reset(void* handle);
    void    chimera_ffi_set_lyrics(void* handle, const uint8_t* utf8_ptr, size_t utf8_len, int32_t lang_id);
    void    chimera_ffi_set_params(void* handle, const ChimeraParamsC* params_ptr);
    void    chimera_ffi_set_pitch_bend(void* handle, double ratio);
    void    chimera_ffi_speak_now(void* handle, double pitch_ratio);
    void    chimera_ffi_beat_hit(void* handle, const uint8_t* sound_id_ptr, size_t sound_id_len, int32_t midi_note);
    void    chimera_ffi_beat_set_preset(void* handle, int32_t preset_idx, double bpm, double swing);
    void    chimera_ffi_beat_set_playing(void* handle, int32_t playing);
    void    chimera_ffi_creature_call(void* handle, int32_t call_idx, double pitch_ratio);
    void    chimera_ffi_note_on(void* handle, int32_t midi_note, float velocity_01, int32_t channel);
    void    chimera_ffi_note_off(void* handle, int32_t midi_note, int32_t channel);
    int32_t chimera_ffi_render(void* handle, float* out_l, float* out_r, size_t num_samples);
    int32_t chimera_ffi_fill_lip_state(void* handle, ChimeraLipStateC* out_ptr);
    int32_t chimera_ffi_get_visual_frame(void* handle, ChimeraVisualFrameC* out_ptr);
}

namespace larus
{

// Thread-safe, lazy-initialized RAII bridge to the full CHIMERA Rust physical-modeling vocal engine (MIT).
// Uses ZERO memory and 0% CPU until Model V is actually selected!
class ChimeraVocalBridge
{
public:
    ChimeraVocalBridge() = default;

    ~ChimeraVocalBridge()
    {
        const juce::GenericScopedLock<juce::SpinLock> sl(handleLock);
        if (handle != nullptr)
        {
            chimera_ffi_destroy(handle);
            handle = nullptr;
        }
    }

    ChimeraVocalBridge(const ChimeraVocalBridge&) = delete;
    ChimeraVocalBridge& operator=(const ChimeraVocalBridge&) = delete;

    void prepare(double sr)
    {
        const double clampedSr = std::max(32000.0, sr);
        const juce::GenericScopedLock<juce::SpinLock> sl(handleLock);
        if (handle != nullptr && std::abs(clampedSr - preparedSr) > 1.0)
        {
            chimera_ffi_destroy(handle);
            handle = chimera_ffi_create(clampedSr);
            preparedSr = clampedSr;
            hasLastParams = false;
            lastPitchBend = 1.0;
            if (handle != nullptr)
            {
                applyLyricsLocked();
                chimera_ffi_beat_set_preset(handle, beatPresetIdx.load(std::memory_order_relaxed), -1.0, -1.0);
                chimera_ffi_beat_set_playing(handle, beatPlaying.load(std::memory_order_relaxed) ? 1 : 0);
            }
        }
        else
        {
            preparedSr = clampedSr;
        }
    }

    void ensureInitialized()
    {
        if (initialized.load(std::memory_order_acquire))
            return;
        const juce::GenericScopedLock<juce::SpinLock> sl(handleLock);
        if (handle == nullptr)
        {
            handle = chimera_ffi_create(std::max(32000.0, preparedSr));
            applyLyricsLocked();
            initialized.store(handle != nullptr, std::memory_order_release);
        }
    }

    bool isInitialized() const noexcept { return initialized.load(std::memory_order_acquire); }

    void reset()
    {
        if (!initialized.load(std::memory_order_acquire)) return;
        const juce::GenericScopedTryLock<juce::SpinLock> tl(handleLock);
        if (tl.isLocked() && handle != nullptr)
        {
            pendingMidiHead.store(0, std::memory_order_relaxed);
            pendingMidiTail.store(0, std::memory_order_relaxed);
            pendingResetFlag.store(false, std::memory_order_relaxed);
            chimera_ffi_reset(handle);
            beatPlaying.store(false, std::memory_order_relaxed);
        }
        else
        {
            pendingResetFlag.store(true, std::memory_order_release);
        }
    }

    void setLyrics(const juce::String& utf8Text, int langId)
    {
        const juce::GenericScopedLock<juce::SpinLock> sl(handleLock);
        currentLyrics = utf8Text.trim().isNotEmpty() ? utf8Text.trim() : juce::String("merhaba larus la ah oh");
        currentLang.store(juce::jlimit(0, 3, langId), std::memory_order_relaxed);
        if (handle != nullptr)
            applyLyricsLocked();
    }

    juce::String getLyrics() const
    {
        const juce::GenericScopedLock<juce::SpinLock> sl(handleLock);
        return currentLyrics;
    }

    int getLang() const noexcept
    {
        return currentLang.load(std::memory_order_relaxed);
    }

    void setCreatureIndex(int idx) noexcept { creatureIdx.store(juce::jlimit(0, 5, idx), std::memory_order_relaxed); }
    int  getCreatureIndex() const noexcept  { return creatureIdx.load(std::memory_order_relaxed); }

    void speakNow(double pitchRatio = 1.0)
    {
        ensureInitialized();
        const juce::GenericScopedLock<juce::SpinLock> sl(handleLock);
        if (handle != nullptr)
            chimera_ffi_speak_now(handle, pitchRatio);
    }

    void triggerBeatHit(const juce::String& soundId, int midiNote = 43)
    {
        ensureInitialized();
        const juce::GenericScopedLock<juce::SpinLock> sl(handleLock);
        if (handle != nullptr && soundId.isNotEmpty())
        {
            auto utf8 = soundId.toRawUTF8();
            chimera_ffi_beat_hit(handle, reinterpret_cast<const uint8_t*>(utf8), std::strlen(utf8), midiNote);
        }
    }

    void setBeatPreset(int presetIdx, double bpm = -1.0, double swing = -1.0)
    {
        ensureInitialized();
        const juce::GenericScopedLock<juce::SpinLock> sl(handleLock);
        const int clamped = juce::jlimit(0, 6, presetIdx);
        beatPresetIdx.store(clamped, std::memory_order_relaxed);
        if (handle != nullptr)
            chimera_ffi_beat_set_preset(handle, clamped, bpm, swing);
    }

    int getBeatPreset() const noexcept { return beatPresetIdx.load(std::memory_order_relaxed); }

    void setBeatPlaying(bool playing)
    {
        ensureInitialized();
        const juce::GenericScopedLock<juce::SpinLock> sl(handleLock);
        beatPlaying.store(playing, std::memory_order_relaxed);
        if (handle != nullptr)
            chimera_ffi_beat_set_playing(handle, playing ? 1 : 0);
    }

    bool isBeatPlaying() const noexcept { return beatPlaying.load(std::memory_order_relaxed); }

    void triggerCreatureCall(int callIdx, double pitchRatio = 1.0)
    {
        ensureInitialized();
        const juce::GenericScopedLock<juce::SpinLock> sl(handleLock);
        if (handle != nullptr)
            chimera_ffi_creature_call(handle, callIdx, pitchRatio);
    }

    // 100% LOCK-FREE read for UI thread (ZERO SpinLock contention with audio thread, ZERO compute_new allocations!)
    ChimeraLipStateC getLipStateLockFree() const noexcept
    {
        const int idx = lipReadIdx.load(std::memory_order_acquire) & 1;
        return lipDoubleBuf[idx];
    }

    bool copyVisualFrame(ChimeraVisualFrameC& outFrame)
    {
        ensureInitialized();
        const juce::GenericScopedTryLock<juce::SpinLock> tl(handleLock);
        if (!tl.isLocked() || handle == nullptr)
            return false;
        return chimera_ffi_get_visual_frame(handle, &outFrame) != 0;
    }

    void setParamsRT(const ChimeraParamsC& p) noexcept
    {
        if (!initialized.load(std::memory_order_acquire)) return;
        // Fast C++-side change detection: NEVER even touch SpinLock when no knob moved!
        if (hasLastParams && std::memcmp(&p, &lastParams, sizeof(ChimeraParamsC)) == 0)
            return;
        const juce::GenericScopedTryLock<juce::SpinLock> tl(handleLock);
        if (tl.isLocked() && handle != nullptr)
        {
            lastParams = p;
            hasLastParams = true;
            chimera_ffi_set_params(handle, &p);
            publishLipStateLocked();
        }
    }

    void setPitchBendRT(double ratio) noexcept
    {
        if (!initialized.load(std::memory_order_acquire)) return;
        if (std::abs(ratio - lastPitchBend) < 1.0e-5)
            return;
        const juce::GenericScopedTryLock<juce::SpinLock> tl(handleLock);
        if (tl.isLocked() && handle != nullptr)
        {
            lastPitchBend = ratio;
            chimera_ffi_set_pitch_bend(handle, ratio);
        }
    }

    void noteOnRT(int midiNote, float velocity01, int channel) noexcept
    {
        if (!initialized.load(std::memory_order_acquire))
            return;
        const juce::GenericScopedTryLock<juce::SpinLock> tl(handleLock);
        if (tl.isLocked() && handle != nullptr)
        {
            flushPendingEventsLocked();
            chimera_ffi_note_on(handle, midiNote, velocity01, channel);
            lipPublishCounter = 0;
        }
        else
        {
            enqueuePendingMidi(true, midiNote, velocity01, channel);
        }
    }

    void noteOffRT(int midiNote, int channel) noexcept
    {
        if (!initialized.load(std::memory_order_acquire)) return;
        const juce::GenericScopedTryLock<juce::SpinLock> tl(handleLock);
        if (tl.isLocked() && handle != nullptr)
        {
            flushPendingEventsLocked();
            chimera_ffi_note_off(handle, midiNote, channel);
        }
        else
        {
            enqueuePendingMidi(false, midiNote, 0.0f, channel);
        }
    }

    int renderRT(float* outL, float* outR, int numSamples) noexcept
    {
        if (!initialized.load(std::memory_order_acquire) || numSamples <= 0)
            return 0;
        const juce::GenericScopedTryLock<juce::SpinLock> tl(handleLock);
        if (!tl.isLocked() || handle == nullptr)
            return 0;
        flushPendingEventsLocked();
        const int active = chimera_ffi_render(handle, outL, outR, static_cast<size_t>(numSamples));
        // Publish lightweight lock-free lip state every ~3 audio blocks (~90-120 Hz) while active, or once on voice-sleep!
        if (active > 0)
        {
            if ((lipPublishCounter++ & 3) == 0)
                publishLipStateLocked();
            wasActiveOnLastBlock = true;
        }
        else if (wasActiveOnLastBlock)
        {
            publishLipStateLocked();
            wasActiveOnLastBlock = false;
        }
        return active;
    }

private:
    void publishLipStateLocked() noexcept
    {
        if (handle == nullptr) return;
        const int writeIdx = 1 - (lipReadIdx.load(std::memory_order_relaxed) & 1);
        chimera_ffi_fill_lip_state(handle, &lipDoubleBuf[writeIdx]);
        lipReadIdx.store(writeIdx, std::memory_order_release);
    }

    void applyLyricsLocked()
    {
        if (handle == nullptr) return;
        auto utf8 = currentLyrics.toRawUTF8();
        const size_t len = std::strlen(utf8);
        if (len > 0)
            chimera_ffi_set_lyrics(handle, reinterpret_cast<const uint8_t*>(utf8), len, currentLang);
    }

    struct PendingMidiEv { bool isNoteOn = false; int note = 0; float vel = 0.0f; int ch = 1; };
    static constexpr uint32_t kPendingMask = 63u;

    void enqueuePendingMidi(bool isNoteOn, int note, float vel, int ch) noexcept
    {
        const uint32_t tail = pendingMidiTail.load(std::memory_order_relaxed);
        const uint32_t next = (tail + 1u) & kPendingMask;
        if (next == pendingMidiHead.load(std::memory_order_acquire))
            return; // Full (63 queued events during single lock window)
        pendingMidiRing[tail] = { isNoteOn, note, vel, ch };
        pendingMidiTail.store(next, std::memory_order_release);
    }

    void flushPendingEventsLocked() noexcept
    {
        if (handle == nullptr) return;
        if (pendingResetFlag.exchange(false, std::memory_order_acq_rel))
        {
            pendingMidiHead.store(pendingMidiTail.load(std::memory_order_acquire), std::memory_order_release);
            chimera_ffi_reset(handle);
            beatPlaying.store(false, std::memory_order_relaxed);
            return;
        }
        uint32_t head = pendingMidiHead.load(std::memory_order_relaxed);
        const uint32_t tail = pendingMidiTail.load(std::memory_order_acquire);
        while (head != tail)
        {
            const auto& ev = pendingMidiRing[head];
            if (ev.isNoteOn)
            {
                chimera_ffi_note_on(handle, ev.note, ev.vel, ev.ch);
                lipPublishCounter = 0;
            }
            else
            {
                chimera_ffi_note_off(handle, ev.note, ev.ch);
            }
            head = (head + 1u) & kPendingMask;
        }
        pendingMidiHead.store(head, std::memory_order_release);
    }

    std::array<PendingMidiEv, 64> pendingMidiRing {};
    std::atomic<uint32_t> pendingMidiHead { 0 };
    std::atomic<uint32_t> pendingMidiTail { 0 };
    std::atomic<bool>     pendingResetFlag { false };

    mutable juce::SpinLock handleLock;
    void* handle = nullptr;
    std::atomic<bool> initialized { false };
    std::atomic<int> creatureIdx { 0 };
    std::atomic<bool> beatPlaying { false };
    std::atomic<int> beatPresetIdx { 0 };
    double preparedSr = 44100.0;
    juce::String currentLyrics = "merhaba larus, sesin harika geliyor";

    ChimeraParamsC lastParams {};
    bool hasLastParams = false;
    double lastPitchBend = 1.0;
    ChimeraLipStateC lipDoubleBuf[2] {};
    std::atomic<int> lipReadIdx { 0 };
    uint32_t lipPublishCounter = 0;
    bool wasActiveOnLastBlock = false;
    std::atomic<int> currentLang { 0 }; // 0=TR, 1=EN, 2=ES, 3=FI
};

} // namespace larus
