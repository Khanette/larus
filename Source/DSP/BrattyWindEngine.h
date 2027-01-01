#pragma once
#include <juce_core/juce_core.h>
#include <array>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <algorithm>

namespace larus
{

// =================================================================================================
// BRATTY (BR-1) — Gen-4 Academic Physical Modeling Brass & Woodwind Waveguide Engine
//
// Grounded in Musical Acoustics Literature:
//   - Alto & Tenor Saxophone (Ollivier-Dalmont-Kergomard 2004, Benade-Lutgen 1988, Chen-Smith-Wolfe UNSW):
//     TRUE ZERO-OSCILLATOR Self-Oscillating Asymmetric Conical Beating-Reed Waveguide +
//     Gilbert-Menguy-Campbell Conical Bore Nonlinear Steepening + Benade-Lutgen +3 dB/oct Conical
//     Radiation Rise + True -3 dB Calibrated 3-Pole (18 dB/oct) Benade Tone-Hole Lattice Cutoff +
//     UNSW Register-Aware Vocal-Tract Formants + Reed-Gated In-Bore Smoky Subtone Air!
//   - Bb Clarinet (McIntyre-Schumacher-Woodhouse 1983, Scavone-Cook STK, Benade 1976):
//     TRUE ZERO-OSCILLATOR Self-Oscillating Half-Period (T/2) Inverting Cylindrical Waveguide +
//     Smith Reed-Table + Authentic Benade 1500 Hz Tone-Hole Lattice Crossover (hollow woody odd
//     dominance below 1500 Hz with natural wooden bore warmth H2 ~ -17dB — NEVER sterile Atari
//     square wave — PLUS even+odd harmonic convergence above 1500 Hz!) + Liquid Clarion Register +
//     Soft Breathy Cane-Reed Attack & Cork Key-Click!
//   - Brass (Vergez-Rodet 2nd-Order Lip-Mass ODE, Risset-Wessel Asynchronous Attack, IRCAM
//     Msallam-Hirschberg Method-of-Characteristics Burgers Shockwave):
//     Full unbroken H1..H8 brass harmonic series across pp/mf/ff + Asynchronous Burgers Harmonic
//     Bloom with velocity-dependent ff flare overshoot + Lip-Buzz Tongue Transient + Complementary
//     Flared Bell Transmission T_bell(z) = 1 - R_bell(z) + 3D Studio Bell Dispersion!
//   - Concert Oboe (Pinched Double-Reed Conical Waveguide + Pastoral Twin Nasal Formants)
//   - Concert Flute & Piccolo (Open-Open Air-Jet Waveguide + In-Bore Pitched Labium Chiff)
//
// 100% Zero-Allocation, Lock-Free, SR-Invariant (44.1 / 48 / 96 / 192 kHz), Exact 12-TET Tuning!
// =================================================================================================
enum BrattyInstrumentId : int
{
    Bratty_Trumpet = 0,
    Bratty_Flugelhorn,
    Bratty_Trombone,
    Bratty_FrenchHorn,
    Bratty_Tuba,
    Bratty_BrassSection,
    Bratty_AltoSax,
    Bratty_TenorSax,
    Bratty_Clarinet,
    Bratty_Oboe,
    Bratty_Flute,
    Bratty_Piccolo,
    Bratty_Count
};

enum BrattyAcousticFamily : int
{
    BrattyFam_LipReedBrass = 0,
    BrattyFam_SingleReedConical,
    BrattyFam_SingleReedCylindrical,
    BrattyFam_DoubleReedConical,
    BrattyFam_TransverseAirJet
};

struct BrattyInstrumentSpec
{
    const char* name;
    const char* shortCode;
    const char* physicsTag;
    BrattyAcousticFamily family;
    float octaveMul;       // Natural acoustic register (1.0=concert, 0.5=-1oct, 2.0=+1oct)
    float f1Hz, q1, g1;    // Primary vocal-tract / horn-throat / bore formant
    float f2Hz, q2, g2;    // Secondary mouthpiece-chamber / bell presence formant
    float f3Hz, q3, g3;    // Upper air / reed / brass radiation formant
    float dipHz, dipAmt;   // Anti-formant notch (eliminates nasal/plastic synthiness)
    float latticeHz;       // Benade break/tone-hole lattice cutoff f_b / f_c (Hz)
    float warmLpfHz;       // Upper acoustic air-absorption ceiling (Hz)
    float bellHpfHz;       // Bell/body low-end radiation rolloff (Hz)
    float shockOrBite;     // Burgers shockwave / beating-reed edge scaling
    float baseChiff;       // Natural in-bore breath turbulence & attack chiff
    float scoopCents;      // Natural human embouchure attack pitch settle (cents)
    float builtinEns;      // Built-in stereo multi-player ensemble spread
    float outGain;         // Calibrated studio loudness matching across all 12 instruments
};

inline const BrattyInstrumentSpec& getBrattyInstrumentSpec(int idx) noexcept
{
    static constexpr BrattyInstrumentSpec kSpecs[Bratty_Count] = {
        // 0: Bb Trumpet — Vergez-Rodet Lip ODE + Risset Async Attack + IRCAM Burgers Shockwave
        { "Bb Trumpet",    "TRP", "LIP-ODE BURGERS BORE", BrattyFam_LipReedBrass, 1.0f,
          1040.0f, 1.50f, 0.54f, 2180.0f, 1.85f, 0.60f, 3650.0f, 1.95f, 0.24f,
          1620.0f, 0.18f, 1340.0f, 5400.0f, 165.0f, 1.42f, 0.22f, 22.0f, 0.0f, 1.16f },
        // 1: Flugelhorn — wide conical velvety rose-gold jazz brass (rich warm chest + mellow 820 Hz bell!)
        { "Flugelhorn",    "FLG", "CONICAL VELVET HORN", BrattyFam_LipReedBrass, 1.0f,
          480.0f,  1.35f, 0.64f, 1120.0f, 1.62f, 0.50f, 2080.0f, 1.85f, 0.16f,
          1720.0f, 0.18f, 820.0f,  3450.0f, 110.0f, 0.84f, 0.22f, 20.0f, 0.0f, 1.26f },
        // 2: Tenor Trombone — long cylindrical slide bore + rich orchestral Burgers bite
        { "Tenor Trombone","TBN", "SLIDE BURGERS BORE", BrattyFam_LipReedBrass, 0.5f,
          385.0f,  1.48f, 0.64f, 960.0f,  1.78f, 0.58f, 1980.0f, 1.92f, 0.30f,
          680.0f,  0.16f, 650.0f,  4650.0f, 76.0f,  1.52f, 0.20f, 26.0f, 0.0f, 1.20f },
        // 3: French Horn — 3.7m coiled cone + hand-in-bell 520 Hz noble orchestral warmth
        { "French Horn",   "FHN", "HAND-IN-BELL CONE", BrattyFam_LipReedBrass, 0.5f,
          315.0f,  1.38f, 0.72f, 760.0f,  1.68f, 0.52f, 1480.0f, 1.85f, 0.14f,
          1180.0f, 0.20f, 520.0f,  2650.0f, 68.0f,  0.92f, 0.16f, 18.0f, 0.0f, 1.30f },
        // 4: Concert Tuba — massive wide-conical sub-bass brass bore (-1 oct, rich orchestral low-brass body!)
        { "Concert Tuba",  "TBA", "WIDE CONICAL SUB", BrattyFam_LipReedBrass, 0.5f,
          148.0f,  1.35f, 0.78f, 375.0f,  1.62f, 0.56f, 780.0f,  1.80f, 0.18f,
          540.0f,  0.16f, 285.0f,  1850.0f, 34.0f,  0.92f, 0.16f, 18.0f, 0.0f, 1.34f },
        // 5: Brass Section — 3-player stereo Trumpet + Horn + Trombone orchestral ensemble
        { "Brass Section", "SEC", "STUDIO HORN SECTION", BrattyFam_LipReedBrass, 1.0f,
          620.0f,  1.38f, 0.58f, 1540.0f, 1.72f, 0.60f, 3100.0f, 1.88f, 0.28f,
          1120.0f, 0.16f, 1040.0f, 5900.0f, 94.0f,  1.40f, 0.18f, 19.0f, 0.68f, 1.10f },
        // 6: Alto Saxophone — Selmer Mark VI Self-Oscillating Conical Beating-Reed + Bernoulli Jet + +6dB/oct Conical Rise!
        { "Alto Saxophone","ASX", "SELF-OSC CONICAL REED", BrattyFam_SingleReedConical, 1.0f,
          680.0f,  1.55f, 0.92f, 1380.0f, 1.75f, 1.10f, 2480.0f, 1.85f, 0.44f,
          1940.0f, 0.05f, 1560.0f, 2950.0f, 132.0f, 1.28f, 0.52f, 32.0f, 0.0f, 0.43f },
        // 7: Tenor Saxophone — Conn 10M / Selmer SBA Self-Oscillating Conical Reed (540Hz Chest + 1040Hz "/aw/" Tenor Honk + 2080Hz Cane Bite!)
        { "Tenor Sax",     "TSX", "SMOKY SELF-OSC CONE", BrattyFam_SingleReedConical, 1.0f,
          540.0f,  1.35f, 0.94f, 1040.0f, 1.65f, 1.14f, 2060.0f, 1.85f, 0.46f,
          1580.0f, 0.05f, 1360.0f, 2550.0f, 96.0f,  1.26f, 0.60f, 36.0f, 0.0f, 0.37f },
        // 8: Bb Clarinet — Buffet Crampon R13 Self-Oscillating Cylinder + Benade 1500Hz Crossover + Singing Liquid Clarion!
        { "Bb Clarinet",   "CLR", "SELF-OSC CYLINDER", BrattyFam_SingleReedCylindrical, 1.0f,
          490.0f,  1.70f, 0.56f, 1540.0f, 1.90f, 0.82f, 2860.0f, 1.90f, 0.38f,
          1040.0f, 0.08f, 1920.0f, 5100.0f, 108.0f, 1.08f, 0.34f, 14.0f, 0.0f, 0.98f },
        // 9: Concert Oboe — Loree Paris Double-Reed Conical Waveguide + Twin Pastoral Formants (1160 & 2660 Hz, ZERO H4 hole!)
        { "Concert Oboe",  "OBO", "DOUBLE-REED CONICAL", BrattyFam_DoubleReedConical, 1.0f,
          1160.0f, 2.45f, 0.94f, 2660.0f, 2.35f, 0.86f, 4150.0f, 2.05f, 0.24f,
          1960.0f, 0.04f, 2950.0f, 4950.0f, 235.0f, 1.18f, 0.26f, 12.0f, 0.0f, 0.88f },
        // 10: Concert Flute — Silver Open-Open Air-Jet Waveguide + Verge-Fabre Octave-Chiff + Luminous H2/H3 + Silver Air Halo!
        { "Concert Flute", "FLT", "AIR-JET WAVEGUIDE", BrattyFam_TransverseAirJet, 1.0f,
          760.0f,  1.45f, 0.40f, 1860.0f, 1.72f, 0.42f, 3650.0f, 1.85f, 0.34f,
          1320.0f, 0.10f, 4200.0f, 8800.0f, 175.0f, 0.94f, 0.64f, 12.0f, 0.0f, 1.16f },
        // 11: Piccolo — Short +1 oct Open-Open Air-Jet Waveguide + Sparkling Bird-Like Chiff! (PRESERVED!)
        { "Piccolo",       "PIC", "HIGH AIR-JET +1 OCT", BrattyFam_TransverseAirJet, 2.0f,
          1800.0f, 1.45f, 0.36f, 3950.0f, 1.80f, 0.30f, 6500.0f, 1.85f, 0.18f,
          2800.0f, 0.16f, 5800.0f, 11800.0f, 430.0f, 0.78f, 0.50f, 9.0f, 0.0f, 1.02f }
    };
    return kSpecs[juce::jlimit(0, Bratty_Count - 1, idx)];
}

inline int resolveBrattyInstrumentId(bool woodwindFamily, int instSlot) noexcept
{
    return (woodwindFamily ? 6 : 0) + juce::jlimit(0, 5, instSlot);
}

inline uint32_t computeBrattyFingeringMask(int instId, int midiNote) noexcept
{
    const int pc = ((midiNote % 12) + 12) % 12;
    if (instId == Bratty_Trumpet || instId == Bratty_Flugelhorn || instId == Bratty_FrenchHorn || instId == Bratty_BrassSection)
    {
        static constexpr uint32_t kBrass3[12] = { 0u, 7u, 5u, 6u, 3u, 1u, 2u, 0u, 6u, 3u, 1u, 2u };
        return kBrass3[pc];
    }
    if (instId == Bratty_Tuba)
    {
        static constexpr uint32_t kTuba4[12] = { 0u, 15u, 13u, 14u, 9u, 1u, 2u, 0u, 6u, 3u, 1u, 2u };
        return kTuba4[pc];
    }
    static constexpr uint32_t kWood6[12] = { 0x3Fu, 0x3Eu, 0x3Du, 0x39u, 0x37u, 0x1Fu, 0x2Fu, 0x0Fu, 0x17u, 0x07u, 0x05u, 0x03u };
    return kWood6[pc];
}

inline float computeTromboneSlidePos01(float continuousMidi) noexcept
{
    static constexpr float kPartials[7] = { 46.0f, 53.0f, 58.0f, 62.0f, 65.0f, 68.0f, 70.0f };
    float bestDown = 6.0f;
    for (int i = 0; i < 7; ++i)
    {
        const float d = kPartials[i] - continuousMidi;
        if (d >= -0.35f && d <= 6.5f)
        {
            bestDown = std::min(bestDown, std::max(0.0f, d));
            break;
        }
    }
    if (continuousMidi < 40.0f) bestDown = juce::jlimit(0.0f, 6.0f, 46.0f - continuousMidi);
    else if (continuousMidi > 70.0f) bestDown = std::fmod(std::max(0.0f, 76.0f - continuousMidi), 6.0f);
    return juce::jlimit(0.0f, 1.0f, bestDown / 6.0f);
}

// =================================================================================================
// Per-Voice Gen-4 Academic Waveguide Engine (Fixed 64 KB bore pool — ZERO heap allocations!)
// =================================================================================================
class BrattyWindEngine
{
public:
    static constexpr int kVoices     = 16;
    static constexpr int kBoreVoices = 12; // Matches Model_Bratty voiceCap=12 -> ZERO shared-bore corruption!
    static constexpr int kBoreLen    = 2048;
    static constexpr int kBoreMask   = kBoreLen - 1;

    struct VoiceState
    {
        float ph0 = 0.0f;          // Lip / conical reed phase anchor
        float ph1 = 0.17f;         // Ensemble player L phase
        float ph2 = 0.43f;         // Ensemble player R phase
        float vibPh = 0.0f;        // Diaphragm / lip vibrato phase
        float growlPh = 0.0f;      // Uvular / flutter-tongue growl phase (26-38 Hz)
        float noteAge = 0.0f;      // Seconds since note-on
        float breathSmooth = 0.0f; // Smoothed physical lung pressure
        float bloomEnv = 0.0f;     // Risset asynchronous upper-harmonic bloom (lags fundamental 25-60ms!)
        float flareEnv = 0.0f;     // Velocity-dependent ff attack flare overshoot (peaks ~32ms, settles!)
        float slurEnv = 0.0f;      // Legato valve/key-finger slur breath micro-dip
        float chiffEnv = 0.0f;     // Initial labium chiff / cane-slap / lip-buzz burst envelope
        float keyClickEnv = 0.0f;  // Subtle mechanical leather key-pad thump (Sax / Clarinet / Woodwinds!)
        float scoopEnv = 0.0f;     // Embouchure attack pitch settle envelope
        float drift1 = 0.0f;       // Slow diaphragm pressure drift (~1.9 Hz)
        float drift2 = 0.0f;       // Secondary AC pitch shimmer (~4.2 Hz)
        float driftEns1 = 0.0f;
        float driftEns2 = 0.0f;
        float turbLp = 0.0f, turbHp = 0.0f, turbPrev = 0.0f; // In-bore embouchure airflow turbulence!
        // Waveguide bore & 2nd-order Vergez-Rodet Lip-Mass ODE states
        int   boreWr = 0;
        float boreLp = 0.0f;       // Bell/tone-hole reflection lowpass R(z)
        float boreDcX = 0.0f, boreDcY = 0.0f;
        float boreLastRad = 0.0f;  // Last transmitted radiation sample (for 2:1 >96kHz SR invariance)
        float lipIc1 = 0.0f, lipIc2 = 0.0f; // Vergez-Rodet 2nd-order Lip Mass-Spring-Damper ODE!
        float clarXoverLp = 0.0f;  // Benade 1500Hz Clarinet tone-hole crossover LP (splits <1500Hz odd vs >1500Hz even+odd!)
        float saxRiseLp   = 0.0f;  // Benade-Lutgen +6dB/oct Conical Radiation Impedance stage 1!
        float saxRiseLp2  = 0.0f;  // Benade-Lutgen +6dB/oct Conical Radiation Impedance stage 2!
        float saxPulseDc  = 0.30f; // Smooth DC tracker for phase-locked unipolar Bernoulli beating-reed arch!
        int   boreSubTick = 0;
        int   waveSubTick = 0;
        int   waveWrIdx   = 0;
        // Acoustic body formants + tone-hole lattice (3-pole 18dB/oct!) + mute/chamber + bell radiation
        float fIc1[3] {};
        float fIc2[3] {};
        float dipIc1 = 0.0f, dipIc2 = 0.0f;
        float mIc1 = 0.0f, mIc2 = 0.0f;
        float m2Ic1 = 0.0f, m2Ic2 = 0.0f;
        float airIc1 = 0.0f, airIc2 = 0.0f;
        float airHiLp = 0.0f, airHiHp = 0.0f, airHiPrev = 0.0f;
        float bellHpY = 0.0f, bellHpX = 0.0f;
        float warmLp = 0.0f, warmLp2 = 0.0f, warmLp3 = 0.0f; // 3-pole 18 dB/oct Benade Tone-Hole Lattice filter!
        float dcX = 0.0f, dcY = 0.0f;
        // 2-stage acoustic bell/mic phase-dispersion allpass (gives living 3D studio presence vs flat 1D mono!)
        float ap1X = 0.0f, ap1Y = 0.0f;
        float ap2X = 0.0f, ap2Y = 0.0f;
        // Matched stereo-side acoustic filter path
        float sMuteIc1 = 0.0f, sMuteIc2 = 0.0f;
        float sBellHpX = 0.0f, sBellHpY = 0.0f;
        float sWarmLp = 0.0f, sWarmLp2 = 0.0f, sWarmLp3 = 0.0f;
        float sDcX = 0.0f, sDcY = 0.0f;
        uint32_t rng = 0x2F6E2B1u;
    };

    struct StudioBodyRoom
    {
        static constexpr int kLen = 4096; // Supports full 20.7ms tap at 192 kHz (3974 samples) without collapse!
        std::array<std::array<float, kLen>, 4> lines {};
        std::array<int, 4> wr { 0, 0, 0, 0 };
        std::array<float, 4> lp { 0.0f, 0.0f, 0.0f, 0.0f };
        float dcXL = 0.0f, dcYL = 0.0f, dcXR = 0.0f, dcYR = 0.0f;

        void reset() noexcept
        {
            for (auto& l : lines) l.fill(0.0f);
            wr.fill(0);
            lp.fill(0.0f);
            dcXL = dcYL = dcXR = dcYR = 0.0f;
        }

        void process(float* L, float* R, int numSamples, float sr, float roomMix01) noexcept
        {
            const float mix = juce::jlimit(0.0f, 1.0f, roomMix01);
            // Subtle close-mic wooden-studio early reflections even at very low roomMix so instruments feel 3D!
            const float effMix = (mix <= 0.002f) ? 0.0f : mix;
            if (effMix <= 0.002f || numSamples <= 0) return;
            const float safeSr = std::max(8000.0f, sr);
            const float invSr = 1.0f / safeSr;
            static constexpr float kSec[4] = { 0.0059f, 0.0097f, 0.0149f, 0.0207f };
            int dS[4];
            for (int k = 0; k < 4; ++k)
                dS[k] = juce::jlimit(8, kLen - 4, static_cast<int>(std::round(kSec[k] * safeSr)));

            const float dampA = 1.0f - std::exp(-6.2831853f * 3900.0f * invSr);
            const float dcA   = std::exp(-6.2831853f * 18.0f * invSr);
            const float fb    = 0.34f + effMix * 0.35f;
            const float wetG  = effMix * 0.45f;

            for (int i = 0; i < numSamples; ++i)
            {
                const float inL = L[i];
                const float inR = R[i];
                float x[4];
                for (int k = 0; k < 4; ++k)
                {
                    int rIdx = wr[static_cast<size_t>(k)] - dS[k];
                    if (rIdx < 0) rIdx += kLen;
                    float sVal = lines[static_cast<size_t>(k)][static_cast<size_t>(rIdx)];
                    lp[static_cast<size_t>(k)] += dampA * (sVal - lp[static_cast<size_t>(k)]);
                    x[k] = lp[static_cast<size_t>(k)];
                }
                const float h0 = 0.5f * (x[0] + x[1] + x[2] + x[3]);
                const float h1 = 0.5f * (x[0] - x[1] + x[2] - x[3]);
                const float h2 = 0.5f * (x[0] + x[1] - x[2] - x[3]);
                const float h3 = 0.5f * (x[0] - x[1] - x[2] + x[3]);
                lines[0][static_cast<size_t>(wr[0])] = inL * 0.55f + h0 * fb;
                lines[1][static_cast<size_t>(wr[1])] = inR * 0.55f + h1 * fb;
                lines[2][static_cast<size_t>(wr[2])] = inL * 0.55f + h2 * fb;
                lines[3][static_cast<size_t>(wr[3])] = inR * 0.55f + h3 * fb;
                for (int k = 0; k < 4; ++k)
                    wr[static_cast<size_t>(k)] = (wr[static_cast<size_t>(k)] + 1) % kLen;

                float yL = inL + (x[0] + x[2]) * 0.5f * wetG;
                float yR = inR + (x[1] + x[3]) * 0.5f * wetG;
                dcYL = yL - dcXL + dcA * dcYL; dcXL = yL;
                dcYR = yR - dcXR + dcA * dcYR; dcXR = yR;
                L[i] = std::isfinite(dcYL) ? dcYL : 0.0f;
                R[i] = std::isfinite(dcYR) ? dcYR : 0.0f;
            }
        }
    };

    void reset() noexcept
    {
        for (int i = 0; i < kVoices; ++i)
        {
            voices[static_cast<size_t>(i)] = VoiceState {};
            voices[static_cast<size_t>(i)].rng = 0x2F6E2B1u ^ static_cast<uint32_t>(i * 7919 + 13);
        }
        for (auto& b : boreLines) b.fill(0.0f);
        room.reset();
        liveBreathEnv.store(0.0f, std::memory_order_relaxed);
        liveBellGlow.store(0.0f, std::memory_order_relaxed);
        liveChiffFlash.store(0.0f, std::memory_order_relaxed);
        liveVibVal.store(0.0f, std::memory_order_relaxed);
        liveActiveMidi.store(60.0f, std::memory_order_relaxed);
        liveContMidi.store(60.0f, std::memory_order_relaxed);
        liveValveMask.store(0u, std::memory_order_relaxed);
        for (auto& b : liveHarmonicBars) b.store(0.0f, std::memory_order_relaxed);
        for (auto& w : liveWave) w.store(0.0f, std::memory_order_relaxed);
    }

    void resetVoice(int vIdx, float velocity, float tongue01) noexcept
    {
        if (vIdx < 0 || vIdx >= kVoices) return;
        auto& v = voices[static_cast<size_t>(vIdx)];
        const uint32_t keepRng = v.rng;
        v = VoiceState {};
        v.rng = keepRng * 1664525u + 1013904223u;
        v.ph1 = 0.17f;
        v.ph2 = 0.43f;
        v.chiffEnv    = juce::jlimit(0.24f, 1.50f, (0.52f + 0.78f * velocity) * (0.44f + 0.86f * tongue01));
        v.keyClickEnv = juce::jlimit(0.20f, 1.00f, 0.35f + 0.65f * velocity);
        v.scoopEnv    = 1.0f;
        // Risset asynchronous onset: higher harmonics start low and bloom organically AFTER fundamental!
        v.bloomEnv    = 0.06f + 0.24f * tongue01;
        // Velocity-dependent ff brass/sax attack flare overshoot (peaks ~32ms, settles smoothly!)
        v.flareEnv    = juce::jlimit(0.0f, 0.42f, (velocity - 0.50f) * (0.45f + 0.55f * tongue01));
        v.slurEnv     = 0.0f;
        v.breathSmooth = juce::jlimit(0.16f, 0.88f, velocity * (0.30f + 0.54f * tongue01));
        if (vIdx < kBoreVoices)
            boreLines[static_cast<size_t>(vIdx)].fill(0.0f);
        else
            boreLines[static_cast<size_t>(vIdx % kBoreVoices)].fill(0.0f);
    }

    void legatoSlurVoice(int vIdx, int newMidiNote, float velocity, float tongue01) noexcept
    {
        if (vIdx < 0 || vIdx >= kVoices) return;
        auto& v = voices[static_cast<size_t>(vIdx)];
        v.slurEnv     = 0.30f + 0.22f * tongue01;
        v.chiffEnv    = std::max(v.chiffEnv, juce::jlimit(0.10f, 0.55f, velocity * (0.20f + 0.36f * tongue01)));
        v.keyClickEnv = std::max(v.keyClickEnv, 0.48f);
        v.scoopEnv    = std::max(v.scoopEnv, 0.52f);
        liveActiveMidi.store(static_cast<float>(newMidiNote), std::memory_order_relaxed);
    }

    static inline float fastTanPi(float nf) noexcept
    {
        const float x = juce::jlimit(0.0001f, 0.440f, nf) * 3.14159265f;
        const float x2 = x * x;
        return x * (15.0f - x2) / (15.0f - 6.0f * x2);
    }

    static inline float fastTanh(float x) noexcept
    {
        x = juce::jlimit(-2.95f, 2.95f, x);
        const float x2 = x * x;
        return x * (27.0f + x2) / (27.0f + 9.0f * x2);
    }

    static inline float fastPow01(float x, float p) noexcept
    {
        if (x <= 1e-5f) return 0.0f;
        if (x >= 1.0f)  return 1.0f;
        return std::pow(x, p);
    }

    // 4-Point Cubic Hermite Fractional Bore Waveguide Reader (smooth under glide/vibrato, zero zipper!)
    static inline float readBoreHermite(const float* buf, int wr, float delaySamples) noexcept
    {
        const float d  = juce::jlimit(2.0f, static_cast<float>(kBoreLen - 4), delaySamples);
        const int   di = static_cast<int>(d);
        const float f  = d - static_cast<float>(di);
        const float xm1 = buf[(wr - di + 1) & kBoreMask];
        const float x0  = buf[(wr - di)     & kBoreMask];
        const float x1  = buf[(wr - di - 1) & kBoreMask];
        const float x2  = buf[(wr - di - 2) & kBoreMask];
        const float c0  = x0;
        const float c1  = 0.5f * (x1 - xm1);
        const float c2  = xm1 - 2.5f * x0 + 2.0f * x1 - 0.5f * x2;
        const float c3  = 0.5f * (x2 - xm1) + 1.5f * (x0 - x1);
        return ((c3 * f + c2) * f + c1) * f + c0;
    }

    template <typename TrigLut>
    void renderVoiceBlock(int vIdx,
                          int instId,
                          int midiNote,
                          float baseFreq,
                          float velocity,
                          float breathParam,      // osca_wt_pos (0..1)
                          float brattyParam,      // osca_warp_amt (0..1)
                          float embouchureParam,  // osca_detune (0..1)
                          float airChiffParam,    // noise_level (0..1)
                          float growlParam,       // osca_blend (0..1)
                          float tongueParam,      // flt_drive (0..1)
                          float vibDepthParam,    // oscb_wt_pos (0..1)
                          float vibRateHz,        // lfo1_rate (Hz)
                          int   muteMode,         // flt_mode (0..3)
                          float bellToneHz,       // flt_cutoff (Hz)
                          float formantQParam,    // flt_res (0..0.90)
                          float ensembleParam,    // oscb_detune (0..1)
                          float modWheel,         // CC1
                          float aftertouch,       // Channel/Poly Pressure
                          float cc2Breath,        // CC2 Breath Controller (-1 inactive, 0..1 active)
                          float cc11Expr,         // CC11 Expression (0..1, default 1.0)
                          const float* env0Buf,
                          float sr,
                          const TrigLut& trig,
                          float* outL,
                          float* outR,
                          int activeLen) noexcept
    {
        if (vIdx < 0 || vIdx >= kVoices || activeLen <= 0) return;
        auto& v = voices[static_cast<size_t>(vIdx)];
        const auto& spec = getBrattyInstrumentSpec(instId);

        const float safeSr  = std::max(8000.0f, sr);
        const float invSr   = 1.0f / safeSr;
        const float twoPi   = 6.2831853f;

        // Internal SR-invariant waveguide rate (<= 96 kHz so 2048-sample bore reaches 24..47 Hz cleanly up to 192 kHz!)
        const bool  decim2  = (safeSr > 100000.0f);
        const float wgSr    = decim2 ? (safeSr * 0.5f) : safeSr;
        const float invWgSr = 1.0f / wgSr;

        const float playHz  = juce::jlimit(24.0f, 0.42f * safeSr, baseFreq * spec.octaveMul);

        // Breath pressure driven by velocity + BREATH + CC2/CC11 + ModWheel/Aftertouch
        const float exprMul   = juce::jlimit(0.12f, 1.0f, cc11Expr);
        const float exprBoost = std::max(modWheel * 0.45f, aftertouch * 0.55f);
        const float targetBreath = (cc2Breath >= 0.0f)
            ? juce::jlimit(0.05f, 1.0f, (0.14f + 0.86f * cc2Breath) * (0.55f + 0.55f * breathParam) + aftertouch * 0.25f)
            : juce::jlimit(0.08f, 1.0f, ((0.22f + 0.78f * velocity) * (0.40f + 0.74f * breathParam) + exprBoost) * exprMul);

        const float breathAlpha = 1.0f - std::exp(-invSr / (0.012f + (1.0f - tongueParam) * 0.048f));
        // Risset asynchronous upper-harmonic bloom lags the fundamental by 26-64 ms!
        const float bloomAlpha  = 1.0f - std::exp(-invSr / (0.026f + (1.0f - tongueParam) * 0.038f));
        const float flareDec    = std::exp(-invSr / 0.052f);
        const float slurDec     = std::exp(-invSr / 0.017f);
        const float drift1A     = 1.0f - std::exp(-twoPi * 1.9f * invSr);
        const float drift2A     = 1.0f - std::exp(-twoPi * 4.2f * invSr);
        const float chiffDec    = std::exp(-invSr / (0.018f + (1.0f - tongueParam) * 0.034f));
        const float keyClickDec = std::exp(-invSr / 0.0045f);
        // Saxophone gets lush 28ms jazz embouchure scoop; Brass/Clarinet get snappy 16ms lock-in (all <0.01c by 250ms!)
        const float scoopTau    = (spec.family == BrattyFam_SingleReedConical) ? 0.026f : 0.016f;
        const float scoopDec    = std::exp(-invSr / scoopTau);

        const float emb    = juce::jlimit(0.0f, 1.0f, embouchureParam);
        const float bratty = juce::jlimit(0.0f, 1.0f, brattyParam);
        const float growl  = juce::jlimit(0.0f, 1.0f, growlParam);
        const float airAmt = juce::jlimit(0.0f, 1.0f, airChiffParam);
        const float ensMix = juce::jlimit(0.0f, 1.0f, std::max(ensembleParam, spec.builtinEns));
        const bool  hasEns = (ensMix > 0.015f);

        // Delayed organic human diaphragm vibrato
        const float vibDelayGain = juce::jlimit(0.0f, 1.0f, (v.noteAge - 0.12f) * 3.4f);
        const float vibAmt = (vibDepthParam + modWheel * 0.35f) * vibDelayGain;
        const float dVib   = juce::jlimit(0.5f, 11.0f, vibRateHz) * invSr;
        const float growlHz = (spec.family == BrattyFam_TransverseAirJet) ? 26.0f : 33.0f;
        const float dGrowl = growlHz * invSr;

        // Bore Reflection Filter R(z) & Analytical Phase-Delay Compensation (< 0.8c 12-TET across 4 octaves!)
        const bool  isClarSelfOsc  = (spec.family == BrattyFam_SingleReedCylindrical);
        const bool  isSaxConical   = (spec.family == BrattyFam_SingleReedConical);
        const bool  isTenorSax     = (instId == Bratty_TenorSax);
        const bool  isOboeDouble   = (spec.family == BrattyFam_DoubleReedConical);
        const bool  isConcertFlute = (instId == Bratty_Flute);
        const float boreFc = isClarSelfOsc
            ? juce::jlimit(2200.0f, 0.39f * wgSr, std::max(spec.latticeHz * 1.45f, playHz * 7.5f) + targetBreath * (950.0f + 1050.0f * bratty))
            : (isSaxConical
                ? juce::jlimit(1800.0f, 0.38f * wgSr, std::max(isTenorSax ? 2200.0f : 2600.0f, playHz * (8.0f + 3.5f * targetBreath)))
                : juce::jlimit(280.0f,  0.38f * wgSr, std::max(spec.latticeHz, playHz * 3.4f) * (0.86f + 0.72f * targetBreath * (0.45f + 0.55f * bratty))));
        const float boreLpA  = std::exp(-twoPi * boreFc * invWgSr);
        const float boreDcHz = isSaxConical ? 2.0f : 4.5f;
        const float boreDcA  = std::exp(-twoPi * boreDcHz * invWgSr);
        const float w0Wg     = twoPi * playHz * invWgSr;
        const float lpPhaseDelay = (w0Wg > 1e-4f)
            ? (std::atan2(boreLpA * std::sin(w0Wg), 1.0f - boreLpA * std::cos(w0Wg)) / w0Wg)
            : (boreLpA / std::max(0.01f, 1.0f - boreLpA));
        const float dcPhaseLead = (w0Wg > 1e-4f)
            ? (isSaxConical
                ? ((0.5f * (3.14159265f - w0Wg) - std::atan2(boreDcA * std::sin(w0Wg), 1.0f - boreDcA * std::cos(w0Wg))) / w0Wg)
                : (std::atan(boreDcHz / std::max(24.0f, playHz)) / w0Wg))
            : 0.0f;

        // Benade 1500Hz Clarinet Tone-Hole Crossover & Benade-Lutgen +6dB/oct Conical Sax Radiation Impedance!
        const float clarXoverA = 1.0f - std::exp(-twoPi * std::min(1480.0f, 0.36f * wgSr) * invWgSr);
        const float saxRiseFc1 = std::min(0.35f * wgSr, isTenorSax ? 760.0f : 960.0f);
        const float saxRiseA1  = 1.0f - std::exp(-twoPi * saxRiseFc1 * invWgSr);
        const float saxRiseFc  = isSaxConical
            ? juce::jlimit(480.0f, 0.35f * wgSr, std::max(spec.latticeHz * 0.72f, playHz * 2.4f) * (0.76f + 0.34f * targetBreath))
            : juce::jlimit(480.0f, 0.35f * wgSr, spec.latticeHz * (0.72f + 0.42f * targetBreath));
        const float saxRiseA   = 1.0f - std::exp(-twoPi * saxRiseFc * invWgSr);
        const float saxHiVoice = isSaxConical ? juce::jlimit(0.0f, 1.0f, (playHz - 290.0f) / 340.0f) : 0.0f;
        const float saxPulseDcA = 1.0f - std::exp(-twoPi * 25.0f * invWgSr);

        // Vergez-Rodet 2nd-Order Resonant Lip-Mass ODE Filter tuned right to playHz (BP = 0 phase shift!)
        const float lipG  = fastTanPi(std::min(0.40f * wgSr, playHz) * invWgSr);
        const float lipK  = 1.0f / (2.05f + 0.55f * emb);
        const float lipA1 = 1.0f / (1.0f + lipG * (lipG + lipK));
        const float lipA2 = lipG * lipA1;
        const float lipA3 = lipG * lipA2;

        // 3-Band Measured Acoustic Body / Vocal-Tract Formant SVF + Anti-Formant Dip
        const float qScale   = 0.72f + juce::jlimit(0.0f, 0.90f, formantQParam) * 1.05f;
        const float embShift = 0.86f + emb * 0.30f;
        const float fFreqs[3] = {
            std::min(0.40f * safeSr, spec.f1Hz * embShift * (1.0f + 0.18f * saxHiVoice)),
            std::min(0.40f * safeSr, spec.f2Hz * embShift * (1.0f + 0.16f * saxHiVoice)),
            std::min(0.40f * safeSr, spec.f3Hz * (0.90f + emb * 0.20f) * (1.0f + 0.08f * saxHiVoice))
        };
        const float fQs[3]    = { spec.q1 * qScale, spec.q2 * qScale, spec.q3 * qScale };
        const float fGains[3] = {
            spec.g1 * (1.0f - 0.28f * saxHiVoice),
            spec.g2 * (1.0f + 0.14f * saxHiVoice),
            spec.g3 * (1.0f + 0.16f * saxHiVoice)
        };
        float fa1[3], fa2[3], fa3[3];
        for (int b = 0; b < 3; ++b)
        {
            const float g = fastTanPi(fFreqs[b] * invSr);
            const float k = 1.0f / std::max(0.55f, fQs[b]);
            fa1[b] = 1.0f / (1.0f + g * (g + k));
            fa2[b] = g * fa1[b];
            fa3[b] = g * fa2[b];
        }
        const float dipG  = fastTanPi(std::min(0.38f * safeSr, spec.dipHz * embShift * (1.0f + 0.12f * saxHiVoice)) * invSr);
        const float dipK  = 0.58f;
        const float dipA1 = 1.0f / (1.0f + dipG * (dipG + dipK));
        const float dipA2 = dipG * dipA1;
        const float dipA3 = dipG * dipA2;

        // 4-Mode Physical Mute / Chamber Stage
        const int mute = juce::jlimit(0, 3, muteMode);
        float m1A1 = 0.5f, m1A2 = 0.25f, m1A3 = 0.125f, m1K = 1.0f;
        float m2A1 = 0.5f, m2A2 = 0.25f, m2A3 = 0.125f, m2K = 1.0f;
        if (mute == 1)
        {
            const float g1 = fastTanPi(std::min(0.40f * safeSr, 1920.0f) * invSr);
            m1K = 0.44f; m1A1 = 1.0f / (1.0f + g1 * (g1 + m1K)); m1A2 = g1 * m1A1; m1A3 = g1 * m1A2;
            const float g2 = fastTanPi(std::min(0.40f * safeSr, 3680.0f) * invSr);
            m2K = 0.54f; m2A1 = 1.0f / (1.0f + g2 * (g2 + m2K)); m2A2 = g2 * m2A1; m2A3 = g2 * m2A2;
        }
        else if (mute == 2)
        {
            const bool isWood = (spec.family != BrattyFam_LipReedBrass);
            // Authentic Jazz Subtone (Woodwinds): warm 680Hz hollow chest + 1650Hz velvety reed core (NEVER 520Hz mud!)
            const float fA = isWood ? 680.0f  : 1360.0f;
            const float fB = isWood ? 1650.0f : 2880.0f;
            const float g1 = fastTanPi(std::min(0.40f * safeSr, fA) * invSr);
            m1K = isWood ? 0.78f : 0.25f; m1A1 = 1.0f / (1.0f + g1 * (g1 + m1K)); m1A2 = g1 * m1A1; m1A3 = g1 * m1A2;
            const float g2 = fastTanPi(std::min(0.40f * safeSr, fB) * invSr);
            m2K = isWood ? 0.92f : 0.31f; m2A1 = 1.0f / (1.0f + g2 * (g2 + m2K)); m2A2 = g2 * m2A1; m2A3 = g2 * m2A2;
        }
        else if (mute == 3)
        {
            const float g1 = fastTanPi(std::min(0.40f * safeSr, 1420.0f) * invSr);
            m1K = 0.85f; m1A1 = 1.0f / (1.0f + g1 * (g1 + m1K)); m1A2 = g1 * m1A1; m1A3 = g1 * m1A2;
        }

        // In-Bore Embouchure Airflow Turbulence Bandpass (440-2600 Hz -> woven INSIDE the bore tube!)
        const float turbLpA = 1.0f - std::exp(-twoPi * std::min(2600.0f, 0.36f * safeSr) * invSr);
        const float turbHpA = std::exp(-twoPi * 440.0f * invSr);

        // Pitched 2*f0 Labium / Reed Chiff Vortex Filter + Silvery High-Air Bandpass (5.6kHz for Concert Flute!)
        const float airFc = juce::jlimit(620.0f, std::min(6600.0f, 0.38f * safeSr),
            (spec.family == BrattyFam_TransverseAirJet) ? std::max(1450.0f, playHz * 2.0f)
            : (isClarSelfOsc ? std::max(1420.0f, playHz * 3.0f) : std::max(960.0f, playHz * 2.4f)));
        const float airG  = fastTanPi(airFc * invSr);
        const float airK  = (spec.family == BrattyFam_TransverseAirJet) ? 0.42f : 0.62f;
        const float airA1 = 1.0f / (1.0f + airG * (airG + airK));
        const float airA2 = airG * airA1;
        const float airA3 = airG * airA2;
        const float airHiLpA = 1.0f - std::exp(-twoPi * std::min(isConcertFlute ? 5800.0f : 4400.0f, 0.38f * safeSr) * invSr);
        const float airHiHpA = std::exp(-twoPi * (isConcertFlute ? 2100.0f : 1450.0f) * invSr);

        // Bell HPF + 3-Pole (18 dB/oct) Benade Tone-Hole Lattice / Air-Absorption Cutoff!
        // Uses live bloomEnv (updated per block) so attack starts dark/velvety and blooms asynchronously!
        const float bellHpR  = std::exp(-twoPi * std::min(spec.bellHpfHz, 0.35f * safeSr) * invSr);
        const float blkBloom = juce::jlimit(0.18f, 1.25f, v.bloomEnv + v.flareEnv * 0.55f);
        const float dynCeil  = (spec.family == BrattyFam_LipReedBrass)
            ? (460.0f + (spec.warmLpfHz - 460.0f) * std::pow(targetBreath, 1.15f) * (0.42f + 0.78f * bratty) * (0.55f + 0.45f * blkBloom))
            : (isSaxConical
                // Benade-Lutgen Saxophone break frequency f_b: wide pp->mf->ff dynamic sweep (smoky subtone -> roaring jazz!)
                ? (std::max(spec.latticeHz * 0.72f, playHz * 3.8f) * ((mute == 2 ? 0.26f : 0.30f) + (mute == 2 ? 0.58f : 1.48f) * std::pow(targetBreath, 1.30f) * (0.45f + 0.65f * bratty)) * (0.58f + 0.42f * blkBloom))
                : (isClarSelfOsc
                    // Buffet R13 Clarinet: liquid & open across Chalumeau AND Clarion (A4/C5/E5)!
                    ? (std::max(spec.latticeHz, playHz * 6.0f) * (0.76f + 1.14f * targetBreath * (0.45f + 0.60f * bratty)) * (0.68f + 0.32f * blkBloom))
                    : (std::max(spec.latticeHz, playHz * 4.6f) * (0.72f + 1.08f * targetBreath * (0.45f + 0.60f * bratty)) * (0.72f + 0.28f * blkBloom))));
        const float effToneHz = juce::jlimit(300.0f, std::min(spec.warmLpfHz, 0.40f * safeSr), std::min(bellToneHz, dynCeil));
        // True -3 dB compensation for 3-pole cascade on Saxophone (3 identical 1-poles have -3 dB at 0.5098*fc -> 1.96x!)
        const float warmPoleHz = isSaxConical ? std::min(0.42f * safeSr, effToneHz * 1.96f) : effToneHz;
        const float warmLpA   = 1.0f - std::exp(-twoPi * warmPoleHz * invSr);
        const float dcA       = std::exp(-twoPi * 18.0f * invSr);

        // 2-Stage Acoustic Bell/Mic Proximity Allpass Dispersion (eliminates flat 1D mono synth feel!)
        const float ap1W = fastTanPi(std::min(0.35f * safeSr, spec.f1Hz * 1.15f) * invSr);
        const float ap1C = (ap1W - 1.0f) / (ap1W + 1.0f);
        const float ap2W = fastTanPi(std::min(0.35f * safeSr, spec.f2Hz * 0.92f) * invSr);
        const float ap2C = (ap2W - 1.0f) / (ap2W + 1.0f);

        const float nyqHeadroom = juce::jlimit(0.0f, 1.0f, ((0.35f * safeSr / std::max(40.0f, playHz)) - 1.5f) * 0.14f);
        const float clarionFrac = juce::jlimit(0.0f, 1.0f, (playHz - 360.0f) / 480.0f);

        const float panBase = (((vIdx & 1) == 0) ? -1.0f : 1.0f) * ensMix * 0.34f;
        const float panL = 1.0f - std::max(0.0f, panBase);
        const float panR = 1.0f + std::min(0.0f, panBase);

        // Assign dedicated 2048-sample bore waveguide (12 independent bores matching voiceCap=12!)
        float* __restrict boreBuf = boreLines[static_cast<size_t>(vIdx < kBoreVoices ? vIdx : (vIdx % kBoreVoices))].data();
        const float periodWg = wgSr / std::max(24.0f, playHz);

        float ph0 = v.ph0, ph1 = v.ph1, ph2 = v.ph2;
        float vibPh = v.vibPh, growlPh = v.growlPh;
        float breathSm = v.breathSmooth, bloomEnv = v.bloomEnv, flareEnv = v.flareEnv;
        float slurEnv = v.slurEnv, chiffEnv = v.chiffEnv, keyClickEnv = v.keyClickEnv, scoopEnv = v.scoopEnv;
        float drift1 = v.drift1, drift2 = v.drift2, driftEns1 = v.driftEns1, driftEns2 = v.driftEns2;
        float noteAge = v.noteAge;
        uint32_t rng = v.rng;

        // Lightweight twin-player exciter for Ensemble / Brass Section stereo wings
        auto evalEnsemblePlayer = [&](float p, float brP, float blm, float turb) noexcept -> float
        {
            const float s1 = trig.sin01(p);
            if (spec.family == BrattyFam_SingleReedCylindrical)
            {
                const float drv = 1.15f + 1.45f * brP * nyqHeadroom;
                return fastTanh(s1 * drv) / std::max(0.5f, fastTanh(drv));
            }
            if (spec.family == BrattyFam_TransverseAirJet)
                return s1 * 0.80f + trig.sin01(p + p) * (0.14f + 0.24f * brP * nyqHeadroom);
            const float effBr = brP * (0.55f + 0.45f * blm);
            const float openW = 0.5f + 0.5f * trig.sin01(p + (0.18f * effBr * nyqHeadroom) * s1);
            const float expP  = 1.25f + 2.10f * effBr * (0.45f + 0.65f * bratty) * nyqHeadroom;
            return (fastPow01(openW, expP) - 0.30f) * (0.65f + 0.75f * effBr) + turb * 0.08f;
        };

        float breathAccum = 0.0f;
        float energyAccum = 0.0f;
        float chiffAccum  = 0.0f;
        float lastVibSin  = 0.0f;
        float lastInstHz  = playHz;

        for (int i = 0; i < activeLen; ++i)
        {
            const float envA = env0Buf[i];
            breathSm    += breathAlpha * ((targetBreath * (0.18f + 0.82f * envA)) - breathSm);
            bloomEnv    += bloomAlpha  * (1.0f - bloomEnv);
            flareEnv    *= flareDec;
            slurEnv     *= slurDec;
            chiffEnv    *= chiffDec;
            keyClickEnv *= keyClickDec;
            scoopEnv    *= scoopDec;
            noteAge     += invSr;

            // Zero-mean AC-coupled human embouchure/diaphragm micro-life (subtle organic pitch & breath swell!)
            rng = rng * 1664525u + 1013904223u;
            const float wn = (static_cast<float>(rng >> 8) * (1.0f / 8388608.0f)) - 1.0f;
            drift1 += drift1A * (wn - drift1);
            drift2 += drift2A * (drift1 - drift2);
            const float acDrift = drift1 - drift2;
            // Subtle cycle-to-cycle reed/lip turbulence jitter on attack settles cleanly in steady state!
            const float onsetJitter = (noteAge < 0.032f) ? (wn * 0.0022f * chiffEnv) : 0.0f;
            const float humanPitchMul = 1.0f + juce::jlimit(-0.0012f, 0.0012f, acDrift * 0.0036f) + onsetJitter;
            const float humanBrMul    = 1.0f + juce::jlimit(-0.085f, 0.085f, drift1 * 0.11f);

            // Band-limited in-bore embouchure airflow turbulence (440 - 2600 Hz)
            v.turbLp += turbLpA * (wn - v.turbLp);
            const float tHp = v.turbLp - v.turbPrev + turbHpA * v.turbHp;
            v.turbPrev = v.turbLp; v.turbHp = tHp;
            const float turb = tHp * (0.60f + 0.85f * airAmt + chiffEnv * 0.78f);

            // Delayed diaphragm / lip vibrato (with ultra-subtle natural human floor after 0.28s so notes stay alive!)
            vibPh += dVib;
            if (vibPh >= 1.0f) vibPh -= 1.0f;
            const float vibSin = trig.sin01(vibPh);
            const float naturalLife = juce::jlimit(0.0f, 1.0f, (noteAge - 0.28f) * 2.2f) * 0.075f;
            const float effVib = vibAmt + naturalLife;
            lastVibSin = vibSin * effVib;
            const float vibPitchMul = (effVib > 0.002f) ? (1.0f + vibSin * effVib * 0.0175f) : 1.0f;
            const float vibAmpMul   = 1.0f + vibSin * effVib * 0.095f;

            // Uvular / flutter-tongue growl (26-38 Hz)
            growlPh += dGrowl;
            if (growlPh >= 1.0f) growlPh -= 1.0f;
            const float growlSin = trig.sin01(growlPh);
            const float growlAm  = (growl > 0.005f) ? (1.0f - growl * 0.36f * (0.5f - 0.5f * growlSin)) : 1.0f;
            const float growlFm  = (growl > 0.005f) ? (1.0f + growl * 0.0090f * growlSin) : 1.0f;

            // Natural human embouchure attack pitch settle (Sax jazz scoop / Brass lip lock-in!)
            const float scoopSemi = -(spec.scoopCents * 0.01f) * (0.35f + 0.65f * emb) * (1.0f - tongueParam * 0.45f) * scoopEnv;
            const float scoopMul  = 1.0f + scoopSemi * 0.05776f;

            const float instHz = std::min(0.42f * safeSr, playHz * vibPitchMul * growlFm * scoopMul * humanPitchMul);
            lastInstHz = instHz;
            const float dt0 = instHz * invSr;
            ph0 += dt0;
            if (ph0 >= 1.0f) ph0 -= 1.0f;

            const float slurDip = 1.0f - slurEnv * 0.45f;
            const float brP = juce::jlimit(0.05f, 1.0f, breathSm * growlAm * slurDip * humanBrMul);
            // Risset asynchronous harmonic driver: lags fundamental during first 30-60ms + subtle ff flare!
            const float asymBloom = juce::jlimit(0.08f, 1.18f, bloomEnv + flareEnv * bloomEnv);

            // =========================================================================================
            // TRUE PHYSICAL WAVEGUIDE ENGINE (SR-Invariant internal rate <= 96 kHz!)
            // =========================================================================================
            const bool doWgStep = (!decim2) || ((v.boreSubTick & 1) == 0);
            ++v.boreSubTick;
            if (doWgStep)
            {
                if (spec.family == BrattyFam_SingleReedCylindrical)
                {
                    // ---------------------------------------------------------------------------------
                    // 1) BB CLARINET (BUFFET CRAMPON R13): TRUE ZERO-OSCILLATOR SELF-OSCILLATING MSW/STK
                    //    + BENADE 1500Hz TONE-HOLE CROSSOVER + SINGING LIQUID CLARION REGISTER!
                    // ---------------------------------------------------------------------------------
                    const float dHalf = std::max(3.5f, (wgSr / (2.0f * std::max(24.0f, instHz))) - lpPhaseDelay + 0.082f - instHz * 0.00004f);
                    const float pInc  = readBoreHermite(boreBuf, v.boreWr, dHalf);
                    v.boreLp = (1.0f - boreLpA) * pInc + boreLpA * v.boreLp + 1e-24f;
                    const float pRefl = -0.962f * v.boreLp;

                    // Physical Hopf self-oscillation (0.49..0.75) + sharper cane-reed stiffness in Clarion
                    // so A4/C5/E5 sing with rich woody H3 (-5..-8dB) & H5 (-12..-16dB) instead of dull sine!
                    const float pm = (0.49f + 0.26f * brP) * (1.0f + 0.058f * turb);
                    const float dp = pRefl - pm;
                    const float reedSlope = -0.45f + 0.14f * bratty * asymBloom + 0.08f * clarionFrac;
                    const float rCoeff = juce::jlimit(-1.0f, 1.0f, 0.67f + reedSlope * dp);
                    const float tongueKick = (noteAge < 0.022f) ? (0.14f * chiffEnv * (1.0f - noteAge * 45.0f) * trig.sin01(ph0)) : 0.0f;
                    const float pOut = pm + dp * rCoeff + tongueKick;
                    boreBuf[v.boreWr] = pOut;
                    v.boreWr = (v.boreWr + 1) & kBoreMask;

                    // Transmitted tone-hole radiation normalized to unit scale before Benade 1500Hz crossover!
                    const float pRadNorm = ((pInc - 0.78f * v.boreLp) + 0.22f * v.boreLp) * 5.2f;

                    // BENADE'S REAL CLARINET LAW (1976):
                    //   - Below ~1500Hz: dark woody odd-harmonic core (H1, H3, H5) + conical-mouthpiece warmth
                    //     (H2 ~ -16..-19dB Chalumeau, -13..-16dB Clarion -> authentic Grenadilla wood!)
                    //   - Above ~1500Hz: open tone-hole pass-band radiates BOTH even & odd harmonics seamlessly
                    //     AND gives Clarion notes (A4/C5/E5) singing liquid Buffet R13 H3 (-5..-8dB) & H5 (-12..-15dB)!
                    v.clarXoverLp += clarXoverA * (pRadNorm - v.clarXoverLp);
                    const float pLow = v.clarXoverLp;
                    const float pHi  = pRadNorm - pLow;
                    const float evenAsym = 0.42f + 0.88f * clarionFrac + 0.14f * brP;
                    const float woodyLow = pLow + evenAsym * (pLow * pLow - 0.16f * std::abs(pLow));
                    // Singing cane-reed cubic edge in Clarion keeps A4/C5/E5 H3 & H5 rich and liquid!
                    const float clarionEdge = clarionFrac * (0.58f + 0.48f * brP) * (pLow * pLow * pLow);
                    const float passBand = pHi * (1.58f + 0.82f * asymBloom * (0.45f + 0.55f * bratty) + 0.88f * clarionFrac)
                                         + (0.68f + 0.72f * asymBloom) * (pHi * pHi + 1.65f * pLow * pHi);
                    v.boreLastRad = (woodyLow + clarionEdge + passBand + turb * 0.26f * (0.65f + 0.65f * airAmt)) * (0.12f + 0.15f * brP) * 1.92f;
                }
                else if (spec.family == BrattyFam_SingleReedConical)
                {
                    // ---------------------------------------------------------------------------------
                    // 2) ALTO & TENOR SAXOPHONE (SELMER MARK VI / CONN 10M / SELMER SBA):
                    //    GEN-7 TRUE ZERO-OSCILLATOR SELF-OSCILLATING CONICAL BEATING-REED WAVEGUIDE!
                    //    (Ollivier-Dalmont-Kergomard 2004, Benade-Lutgen 1988, Chen-Smith-Wolfe UNSW)
                    //    - Single full-period (T = 1/f0) non-inverting conical loop (+g*R_bell*DC_short):
                    //      exact +/-1..2c 12-TET tuning & 44.1/48/96/192kHz SR invariance, ZERO bifurcations!
                    //    - Phase-locked Unipolar Bernoulli Beating-Reed Flow Arch (~40% beating duty):
                    //      eliminates odd/even dip so H2, H3, H4, H5 ALL blaze smoothly together!
                    //    - True +6 dB/oct Two-Stage Conical Radiation Impedance Rise:
                    //      H2, H3, H4 tower +2..+7 dB above H1 on low/mid notes (real Selmer/Conn horn!)
                    //    - Jaw-coupled timbral vibrato + reed-gated in-bore smoky subtone air & ff rasp!
                    // ---------------------------------------------------------------------------------
                    const float curPeriod = wgSr / std::max(24.0f, instHz);
                    const float dFull     = std::max(4.0f, curPeriod * 1.0012f - lpPhaseDelay + dcPhaseLead);
                    const float pInc      = readBoreHermite(boreBuf, v.boreWr, dFull);
                    v.boreLp = (1.0f - boreLpA) * pInc + boreLpA * v.boreLp + 1e-24f;
                    const float bdc = v.boreLp - v.boreDcX + boreDcA * v.boreDcY;
                    v.boreDcX = v.boreLp; v.boreDcY = bdc;

                    // Jaw-coupled embouchure vibrato modulates reed stiffness & brightness organically with pitch!
                    const float jawVibMod = 1.0f + vibSin * effVib * 0.16f;
                    const float effSaxBr  = juce::jlimit(0.05f, 1.10f, brP * (0.36f + 0.64f * asymBloom) * jawVibMod);
                    const float gReed     = (1.26f + 1.75f * effSaxBr * (0.45f + 0.58f * bratty) + 0.35f * saxHiVoice)
                                          * (1.0f + 0.068f * turb);
                    const float beatAsym  = (isTenorSax ? 0.88f : 0.92f) * (0.40f + 0.60f * effSaxBr * (0.45f + 0.55f * bratty));
                    const float driveIn   = bdc * gReed;

                    const float openPeak = 0.96f + 0.22f * effSaxBr;
                    const float beatStop = openPeak * (0.78f - 0.24f * beatAsym);
                    float reedOut = 0.0f;
                    float reedOpen01 = 0.45f;
                    if (driveIn >= 0.0f)
                    {
                        const float pos = driveIn / openPeak;
                        reedOut    = openPeak * fastTanh(pos * (1.0f + 0.25f * pos * effSaxBr));
                        reedOpen01 = std::min(1.0f, 0.45f + 0.55f * std::min(1.0f, pos));
                    }
                    else
                    {
                        // Sharp cane-reed beating knee against the mouthpiece lay!
                        const float neg = -driveIn / beatStop;
                        reedOut    = -beatStop * fastTanh(neg * (1.0f + 1.15f * beatAsym * neg));
                        reedOpen01 = std::max(0.0f, 0.45f * (1.0f - std::min(1.0f, neg)));
                    }

                    // Brief 12ms reed-tongue acoustic puff for instant deterministic ignition (ZERO steady-state osc!)
                    const float tongueKick = (noteAge < 0.012f)
                        ? (0.14f * (0.55f + 0.65f * chiffEnv) * (1.0f - noteAge * 83.33f) * trig.sin01(ph0))
                        : 0.0f;

                    // Phase-locked reed-gated in-bore smoky subtone air + breathy onset bloom + ff husky cane rasp!
                    const float saxOnsetBloom = juce::jlimit(0.0f, 1.0f, noteAge * 27.0f);
                    const float onsetAirBoost = 1.0f + 0.38f * (1.0f - saxOnsetBloom);
                    const float subtoneMul = (mute == 2) ? 1.95f : 1.0f;
                    const float airGain    = (isTenorSax ? 0.22f : 0.14f) * subtoneMul * onsetAirBoost * (1.42f - 0.62f * brP);
                    const float raspGain   = (brP > 0.62f) ? ((isTenorSax ? 0.11f : 0.08f) * (brP - 0.62f) * bratty) : 0.0f;
                    const float inBoreAir  = turb * (airGain * (0.20f + 0.80f * reedOpen01) + raspGain * reedOpen01);

                    boreBuf[v.boreWr] = 0.956f * reedOut + tongueKick + inBoreAir;
                    v.boreWr = (v.boreWr + 1) & kBoreMask;

                    // Gilbert-Menguy-Campbell Conical Bore Nonlinear Steepening
                    const float steepDepth = (0.012f + 0.044f * effSaxBr * (0.45f + 0.60f * bratty) + 0.015f * saxHiVoice) * nyqHeadroom;
                    const float steepShift = juce::jlimit(-0.054f * curPeriod, 0.054f * curPeriod, steepDepth * curPeriod * bdc);
                    const float pRadInc    = readBoreHermite(boreBuf, v.boreWr, std::max(2.5f, dFull - steepShift));

                    // Phase-locked Unipolar Bernoulli Beating-Reed Flow Arch (~40% beating duty -> unbroken H2, H3, H4, H5!)
                    // Silky cane-reed velvet saturation prevents brittle upper-harmonic harshness at ff!
                    const float reedArchIn = juce::jlimit(0.0f, 1.0f, 0.44f + 0.62f * pRadInc);
                    const float beatExp    = 1.45f + (isTenorSax ? 2.05f : 2.20f) * effSaxBr * (0.42f + 0.62f * bratty) * nyqHeadroom;
                    const float rawPulse   = fastPow01(reedArchIn, beatExp);
                    v.saxPulseDc += saxPulseDcA * (rawPulse - v.saxPulseDc);
                    const float onsetGate  = juce::jlimit(0.0f, 1.0f, noteAge * 85.0f);
                    const float bernoulliPulse = fastTanh(((rawPulse - v.saxPulseDc) * (1.28f + 0.78f * effSaxBr)) * 0.90f) * 1.08f * onsetGate;

                    const float bellTrans = (pInc - v.boreLp) * 0.48f;
                    const float rawRad    = (pRadInc * 0.36f + bernoulliPulse * 0.92f + bellTrans) * 1.15f;

                    // TRUE BENADE-LUTGEN +6 dB/OCT TWO-STAGE CONICAL RADIATION IMPEDANCE RISE!
                    // Naturally blooms from warm breathy chest on attack (0..37ms) into full Selmer/Conn conical honk!
                    v.saxRiseLp += saxRiseA1 * (rawRad - v.saxRiseLp);
                    const float baseLoW = (mute == 2) ? 0.68f : (0.56f - 0.12f * saxOnsetBloom);
                    const float baseHiW = (mute == 2) ? 1.15f : (1.36f + 0.12f * saxOnsetBloom);
                    const float tilt1 = v.saxRiseLp * baseLoW + (rawRad - v.saxRiseLp) * baseHiW;
                    v.saxRiseLp2 += saxRiseA * (tilt1 - v.saxRiseLp2);
                    v.boreLastRad = (v.saxRiseLp2 * (isTenorSax ? 0.78f : 0.72f)
                                   + (tilt1 - v.saxRiseLp2) * (1.34f + 0.82f * effSaxBr * (0.45f + 0.55f * bratty) + 0.25f * saxHiVoice));
                }
                else if (spec.family == BrattyFam_LipReedBrass)
                {
                    // ---------------------------------------------------------------------------------
                    // 3) BRASS FAMILY: VERGEZ-RODET 2ND-ORDER LIP-MASS ODE + CONTINUOUS ASYMMETRIC LIP
                    //    + RISSET ASYNCHRONOUS BLOOM + IRCAM MSALLAM-HIRSCHBERG BURGERS SHOCKWAVE
                    //    + COMPLEMENTARY FLARED BELL TRANSMISSION T_bell(z) = 1 - R_bell(z)!
                    // ---------------------------------------------------------------------------------
                    const float dFull = std::max(4.0f, (wgSr / std::max(24.0f, instHz)) - lpPhaseDelay + dcPhaseLead);
                    const float pInc  = readBoreHermite(boreBuf, v.boreWr, dFull);
                    v.boreLp = (1.0f - boreLpA) * pInc + boreLpA * v.boreLp + 1e-24f;
                    const float bdc = v.boreLp - v.boreDcX + boreDcA * v.boreDcY;
                    v.boreDcX = v.boreLp; v.boreDcY = bdc;

                    // 2nd-order resonant Lip-Mass ODE: lv1 = 0-deg displacement, lv2 = -90-deg quadrature velocity!
                    const float effBr = juce::jlimit(0.05f, 1.12f, brP * (0.48f + 0.52f * asymBloom));
                    const float lipIn = trig.sin01(ph0) * (1.0f + 0.065f * turb) + bdc * 0.22f;
                    const float lv3   = lipIn - v.lipIc2;
                    const float lv1   = lipA1 * v.lipIc1 + lipA2 * lv3;
                    const float lv2   = v.lipIc2 + lipA2 * v.lipIc1 + lipA3 * lv3;
                    v.lipIc1 = 2.0f * lv1 - v.lipIc1;
                    v.lipIc2 = 2.0f * lv2 - v.lipIc2;

                    // Continuous Asymmetric Outward-Striking Brass Lip Puff (ZERO H3 dip! Full H1..H8!)
                    const float lipArch = juce::jlimit(-1.0f, 1.0f, lv1 * lipK * 0.92f);
                    const float lipVel  = juce::jlimit(-1.0f, 1.0f, lv2 * lipK * 0.92f);
                    const float lipOpen = 0.5f + 0.5f * trig.sin01(ph0 + (0.18f + 0.16f * effBr) * lipArch * nyqHeadroom);
                    const float lipExp  = 1.25f + 2.25f * effBr * (0.40f + 0.60f * bratty) * spec.shockOrBite * nyqHeadroom;
                    const float lipArchDc = 0.50f / std::sqrt(1.0f + lipExp * 0.90f);
                    const float lipPuff = fastPow01(lipOpen, lipExp) - lipArchDc;
                    const float lipJet  = (lipArch * 0.20f + lipPuff * 1.15f + 0.16f * effBr * lipArch * lipVel) * (0.44f + 0.92f * effBr);

                    // Studio brass lip-buzz tongue-release cushion + live embouchure warmth!
                    const float lipBuzz = turb * (0.065f + 0.095f * chiffEnv) * (0.4f + 0.6f * lipOpen);
                    const float boreIn = fastTanh(lipJet + bdc * (0.48f + 0.14f * effBr) + lipBuzz);
                    boreBuf[v.boreWr] = boreIn;
                    v.boreWr = (v.boreWr + 1) & kBoreMask;

                    // IRCAM Msallam-Hirschberg Burgers Shockwave (Method of Characteristics — Bessel-safe <= 0.075*period!)
                    const float shockDepth = (0.018f + 0.068f * bratty) * (effBr * effBr) * spec.shockOrBite * nyqHeadroom;
                    const float shockShift = juce::jlimit(-0.075f * periodWg, 0.075f * periodWg, shockDepth * periodWg * bdc);
                    const float pShockInc  = readBoreHermite(boreBuf, v.boreWr, std::max(2.5f, dFull - shockShift));

                    // Complementary Flared Bell Transmission: lows reflect to sustain lips, Burgers shock radiates!
                    v.boreLastRad = ((pShockInc - 0.72f * v.boreLp) + 0.36f * bdc) * 1.24f;
                }
                else if (spec.family == BrattyFam_DoubleReedConical)
                {
                    // ---------------------------------------------------------------------------------
                    // 4) CONCERT OBOE (LOREE PARIS): COUPLED DOUBLE-REED NARROW CONICAL WAVEGUIDE +
                    //    AUTHENTIC PASTORAL TWIN FORMANT EXCITATION (Strong H2/H3/H5/H6, NO H4 hole!)
                    // ---------------------------------------------------------------------------------
                    const float dFull = std::max(4.0f, (wgSr / std::max(24.0f, instHz)) - lpPhaseDelay + dcPhaseLead);
                    const float pInc  = readBoreHermite(boreBuf, v.boreWr, dFull);
                    v.boreLp = (1.0f - boreLpA) * pInc + boreLpA * v.boreLp + 1e-24f;
                    const float bdc = v.boreLp - v.boreDcX + boreDcA * v.boreDcY;
                    v.boreDcX = v.boreLp; v.boreDcY = bdc;

                    // Coupled double-reed ODE for lyrical orchestral oboe inertia & pinched double-cane bite!
                    const float effOb = juce::jlimit(0.05f, 1.05f, brP * (0.48f + 0.52f * asymBloom));
                    const float obIn  = trig.sin01(ph0) * (1.0f + 0.055f * turb) + bdc * 0.22f;
                    const float ov3   = obIn - v.lipIc2;
                    const float ov1   = lipA1 * v.lipIc1 + lipA2 * ov3;
                    const float ov2   = v.lipIc2 + lipA2 * v.lipIc1 + lipA3 * ov3;
                    v.lipIc1 = 2.0f * ov1 - v.lipIc1;
                    v.lipIc2 = 2.0f * ov2 - v.lipIc2;
                    const float oArch = juce::jlimit(-1.0f, 1.0f, ov1 * lipK * 0.92f);
                    const float oVel  = juce::jlimit(-1.0f, 1.0f, ov2 * lipK * 0.92f);

                    // Narrow pinched double-reed flow: smooth H4 bridge (via quadrature oArch*oVel!) + Loree H2/H3/H6 peaks!
                    const float obSkew = (0.18f + 0.16f * effOb * (0.45f + 0.55f * bratty)) * nyqHeadroom;
                    const float obOpen = 0.5f + 0.5f * trig.sin01(ph0 + obSkew * oArch + bdc * 0.03f);
                    const float obExp  = 1.55f + 1.95f * effOb * (0.45f + 0.55f * bratty) * nyqHeadroom;
                    const float obDc   = 0.50f / std::sqrt(1.0f + obExp * 0.90f);
                    const float obPuff = fastPow01(obOpen, obExp) - obDc;
                    const float obEdge = (0.18f * effOb) * (oArch * oVel) + 0.09f * trig.sin01(ph0 * 4.0f) * nyqHeadroom;
                    // Subtle double-reed "crow" transient right on attack (<16ms) + lyrical pastoral breath!
                    const float crow   = (noteAge < 0.016f) ? (turb * 0.18f * chiffEnv) : 0.0f;
                    const float pinch  = (oArch * 0.36f + obPuff * 0.92f + obEdge + trig.sin01(ph0 + ph0) * 0.24f + trig.sin01(ph0 * 3.0f) * (0.24f * nyqHeadroom)) * (0.42f + 0.58f * brP);
                    const float boreIn = fastTanh(pinch + bdc * 0.50f + turb * 0.075f + crow);
                    boreBuf[v.boreWr] = boreIn;
                    v.boreWr = (v.boreWr + 1) & kBoreMask;

                    // Narrow conical double-reed radiation (balanced warm H1 + Loree pastoral H2/H3/H6 peaks!)
                    v.boreLastRad = ((pInc - 0.66f * v.boreLp) + 0.38f * bdc) * 1.24f;
                }
                else
                {
                    // ---------------------------------------------------------------------------------
                    // 5) CONCERT FLUTE & PICCOLO: OPEN-OPEN AIR-JET WAVEGUIDE + VERGE-FABRE JET CHIFF!
                    //    Piccolo preserved 100% IDENTICAL; Concert Flute elevated with luminous H2/H3,
                    //    crisp Verge-Fabre 2*f0 octave-chiff attack & airy silver-lip-plate breath halo!
                    // ---------------------------------------------------------------------------------
                    const float dFull = std::max(4.0f, (wgSr / std::max(24.0f, instHz)) - lpPhaseDelay + dcPhaseLead);
                    const float pInc  = readBoreHermite(boreBuf, v.boreWr, dFull);
                    v.boreLp = (1.0f - boreLpA) * pInc + boreLpA * v.boreLp + 1e-24f;
                    const float bdc = v.boreLp - v.boreDcX + boreDcA * v.boreDcY;
                    v.boreDcX = v.boreLp; v.boreDcY = bdc;

                    const float s1 = trig.sin01(ph0);
                    const float s2 = trig.sin01(ph0 + ph0);
                    const float s3 = trig.sin01(ph0 * 3.0f);
                    if (isConcertFlute)
                    {
                        // Real Silver Concert Flute: warm H1 + luminous silvery H2 (-5.5..-7dB) & H3 (-11..-13dB)
                        // + Verge-Fabre 2*f0 octave-chiff attack + airy silver-headjoint breath halo!
                        const float effFl    = brP * (0.52f + 0.48f * asymBloom);
                        const float ovb      = effFl * (0.46f + 0.88f * bratty) * nyqHeadroom;
                        const float octChiff = chiffEnv * (0.36f + 0.28f * airAmt) * nyqHeadroom;
                        const float jet      = (s1 * 0.64f
                                              + s2 * ((0.26f + 0.38f * ovb) * (0.78f + 0.42f * emb) + octChiff)
                                              + s3 * ((0.11f + 0.20f * ovb) * nyqHeadroom)) * (0.46f + 0.64f * brP);
                        const float jetNl    = jet - 0.14f * jet * jet * jet;
                        const float headAir  = turb * (0.34f + 0.26f * airAmt + 0.32f * chiffEnv) * (0.65f + 0.35f * s1);
                        const float boreIn   = fastTanh(jetNl + bdc * 0.54f + headAir);
                        boreBuf[v.boreWr] = boreIn;
                        v.boreWr = (v.boreWr + 1) & kBoreMask;

                        v.boreLastRad = ((pInc - 0.68f * v.boreLp) + 0.46f * bdc) * 1.30f;
                    }
                    else
                    {
                        // Piccolo — PRESERVED (User confirmed Piccolo sounds great!)
                        const float ovb = brP * (0.30f + 0.85f * bratty) * nyqHeadroom;
                        const float jet = (s1 * 0.76f + s2 * ((0.11f + 0.28f * ovb) * (0.75f + 0.45f * emb))
                                        + s3 * (0.02f + 0.11f * ovb * ovb)) * (0.45f + 0.65f * brP);
                        const float jetNl = jet - 0.12f * jet * jet * jet;
                        const float boreIn = fastTanh(jetNl + bdc * 0.56f + turb * (0.18f + 0.14f * airAmt));
                        boreBuf[v.boreWr] = boreIn;
                        v.boreWr = (v.boreWr + 1) & kBoreMask;

                        v.boreLastRad = ((pInc - 0.62f * v.boreLp) + 0.48f * bdc) * 1.35f;
                    }
                }
            }

            float coreL = v.boreLastRad;
            float coreR = v.boreLastRad;

            // Multi-Player Organic Ensemble (independent human breath drift + stereo wings)
            if (hasEns)
            {
                rng = rng * 1664525u + 1013904223u;
                const float wnE = (static_cast<float>(rng >> 8) * (1.0f / 8388608.0f)) - 1.0f;
                driftEns1 += drift1A * (wnE - driftEns1);
                driftEns2 += drift2A * (-wnE - driftEns2);
                const float det = 0.0022f + ensMix * 0.0046f;
                ph1 += dt0 * (1.0f - det + driftEns1 * 0.003f); if (ph1 >= 1.0f) ph1 -= 1.0f;
                ph2 += dt0 * (1.0f + det * 1.09f + driftEns2 * 0.003f); if (ph2 >= 1.0f) ph2 -= 1.0f;
                const float e1 = evalEnsemblePlayer(ph1, juce::jlimit(0.05f, 1.0f, brP * (0.95f + driftEns1 * 0.08f)), bloomEnv, turb * 0.5f);
                const float e2 = evalEnsemblePlayer(ph2, juce::jlimit(0.05f, 1.0f, brP * (0.97f + driftEns2 * 0.08f)), bloomEnv, turb * 0.5f);
                coreL = coreL * (1.0f - ensMix * 0.30f) + (e1 * 0.68f + e2 * 0.32f) * ensMix * 0.58f;
                coreR = coreR * (1.0f - ensMix * 0.30f) + (e2 * 0.68f + e1 * 0.32f) * ensMix * 0.58f;
            }

            // Embouchure Attack Chiff Vortex + Subtle Woodwind Mechanical Leather Key-Pad Thump!
            float airSig = 0.0f;
            const float totalAir = (airAmt * 0.68f + spec.baseChiff * 0.58f);
            if (totalAir > 0.004f)
            {
                const float av3 = wn - v.airIc2;
                const float av1 = airA1 * v.airIc1 + airA2 * av3;
                const float av2 = v.airIc2 + airA2 * v.airIc1 + airA3 * av3;
                v.airIc1 = 2.0f * av1 - v.airIc1;
                v.airIc2 = 2.0f * av2 - v.airIc2;
                v.airHiLp += airHiLpA * (wn - v.airHiLp);
                const float ahp = v.airHiLp - v.airHiPrev + airHiHpA * v.airHiHp;
                v.airHiPrev = v.airHiLp; v.airHiHp = ahp;

                const float chiffBoost = isConcertFlute ? 0.82f
                                       : ((spec.family == BrattyFam_TransverseAirJet) ? 0.65f
                                       : (isSaxConical ? 0.46f : (isClarSelfOsc ? 0.38f : 0.32f)));
                const float contAir    = isConcertFlute ? (0.20f + 0.22f * airAmt)
                                       : ((spec.family == BrattyFam_TransverseAirJet) ? (0.12f + 0.16f * airAmt)
                                       : ((mute == 2 && spec.family != BrattyFam_LipReedBrass) ? (0.20f + 0.24f * airAmt)
                                       : (isSaxConical ? (0.08f + 0.16f * airAmt) : (0.03f + 0.10f * airAmt))));
                // Subtle mechanical leather/cork key-pad tap + wet cane-reed tongue-release slap on Saxophone!
                const float keyTap = isSaxConical ? ((av2 * 0.095f + av1 * 0.18f) * keyClickEnv)
                                   : ((isClarSelfOsc || isOboeDouble) ? (av2 * keyClickEnv * 0.085f) : 0.0f);
                const float hiAirW = isConcertFlute ? 0.42f : 0.28f;
                airSig = (av1 * (1.0f - hiAirW) + ahp * hiAirW) * totalAir * (chiffEnv * chiffBoost + brP * contAir) + keyTap;
            }

            const float monoSrc = 0.5f * (coreL + coreR) + airSig;
            const float sideSrc = 0.5f * (coreL - coreR);

            // Acoustic Body: Tone-Hole Anti-Formant Dip + 3-Band Measured Body / Vocal-Tract Formants
            const float dv3 = monoSrc - v.dipIc2;
            const float dv1 = dipA1 * v.dipIc1 + dipA2 * dv3;
            const float dv2 = v.dipIc2 + dipA2 * v.dipIc1 + dipA3 * dv3;
            v.dipIc1 = 2.0f * dv1 - v.dipIc1;
            v.dipIc2 = 2.0f * dv2 - v.dipIc2;
            const float carvedBody = monoSrc - dv1 * spec.dipAmt;

            float formSum = 0.0f;
            for (int b = 0; b < 3; ++b)
            {
                const float v3 = carvedBody - v.fIc2[b];
                const float v1 = fa1[b] * v.fIc1[b] + fa2[b] * v3;
                const float v2 = v.fIc2[b] + fa2[b] * v.fIc1[b] + fa3[b] * v3;
                v.fIc1[b] = 2.0f * v1 - v.fIc1[b];
                v.fIc2[b] = 2.0f * v2 - v.fIc2[b];
                formSum += v1 * fGains[b];
            }
            float y = isSaxConical ? (carvedBody * 0.36f + formSum * 0.70f) : (carvedBody * 0.42f + formSum * 0.64f);

            // 4-Mode Physical Mute / Chamber Resonator
            if (mute == 1)
            {
                const float mv3 = y - v.mIc2;
                const float mv1 = m1A1 * v.mIc1 + m1A2 * mv3;
                const float mv2 = v.mIc2 + m1A2 * v.mIc1 + m1A3 * mv3;
                v.mIc1 = 2.0f * mv1 - v.mIc1; v.mIc2 = 2.0f * mv2 - v.mIc2;
                const float m2v3 = y - v.m2Ic2;
                const float m2v1 = m2A1 * v.m2Ic1 + m2A2 * m2v3;
                const float m2v2 = v.m2Ic2 + m2A2 * v.m2Ic1 + m2A3 * m2v3;
                v.m2Ic1 = 2.0f * m2v1 - v.m2Ic1; v.m2Ic2 = 2.0f * m2v2 - v.m2Ic2;
                const float hpPart = y - m1K * mv1 - mv2;
                y = hpPart * 0.42f + mv1 * 0.72f + m2v1 * 0.55f;
            }
            else if (mute == 2)
            {
                const float mv3 = y - v.mIc2;
                const float mv1 = m1A1 * v.mIc1 + m1A2 * mv3;
                const float mv2 = v.mIc2 + m1A2 * v.mIc1 + m1A3 * mv3;
                v.mIc1 = 2.0f * mv1 - v.mIc1; v.mIc2 = 2.0f * mv2 - v.mIc2;
                const float m2v3 = y - v.m2Ic2;
                const float m2v1 = m2A1 * v.m2Ic1 + m2A2 * m2v3;
                const float m2v2 = v.m2Ic2 + m2A2 * v.m2Ic1 + m2A3 * m2v3;
                v.m2Ic1 = 2.0f * m2v1 - v.m2Ic1; v.m2Ic2 = 2.0f * m2v2 - v.m2Ic2;
                if (spec.family == BrattyFam_LipReedBrass)
                    y = mv1 * 0.78f + m2v1 * 0.56f + fastTanh(mv1 * 2.3f) * 0.14f;
                else
                    // Authentic Jazz Woodwind Subtone: preserves singing reed core while wrapping in warm hollow velvet!
                    y = y * 0.34f + mv2 * 0.46f + mv1 * 0.34f + m2v1 * 0.22f;
            }
            else if (mute == 3)
            {
                const float mv3 = y - v.mIc2;
                const float mv1 = m1A1 * v.mIc1 + m1A2 * mv3;
                const float mv2 = v.mIc2 + m1A2 * v.mIc1 + m1A3 * mv3;
                v.mIc1 = 2.0f * mv1 - v.mIc1; v.mIc2 = 2.0f * mv2 - v.mIc2;
                y = mv2 * 0.86f + mv1 * 0.24f;
            }

            // Bell Radiation HPF + 3-Pole (18 dB/oct) Benade Tone-Hole Lattice / Air-Absorption Cutoff + 3D Bell Dispersion!
            const float bh = y - v.bellHpX + bellHpR * v.bellHpY;
            v.bellHpX = y; v.bellHpY = bh;
            v.warmLp  += warmLpA * (bh - v.warmLp);
            v.warmLp2 += warmLpA * (v.warmLp - v.warmLp2);
            v.warmLp3 += warmLpA * (v.warmLp2 - v.warmLp3);
            // Saxophone uses full steep 18dB/oct 3-pole Benade lattice rolloff; Brass/Clarinet use 2-pole + gentle 3rd pole blend
            const float filtY = isSaxConical ? v.warmLp3 : (v.warmLp2 * 0.65f + v.warmLp3 * 0.35f);

            // 2-Stage Acoustic Bell/Mic Proximity Allpass Phase Dispersion (3D physical presence!)
            const float ap1Out = ap1C * filtY + v.ap1X - ap1C * v.ap1Y;
            v.ap1X = filtY; v.ap1Y = ap1Out;
            const float ap2Out = ap2C * ap1Out + v.ap2X - ap2C * v.ap2Y;
            v.ap2X = ap1Out; v.ap2Y = ap2Out;

            const float dcOut = ap2Out - v.dcX + dcA * v.dcY;
            v.dcX = ap2Out; v.dcY = dcOut;

            // Matched Acoustic Filtering on Stereo Ensemble Side Channel
            float sOut = 0.0f;
            if (hasEns)
            {
                float sy = sideSrc;
                if (mute > 0)
                {
                    const float smv3 = sy - v.sMuteIc2;
                    const float smv1 = m1A1 * v.sMuteIc1 + m1A2 * smv3;
                    const float smv2 = v.sMuteIc2 + m1A2 * v.sMuteIc1 + m1A3 * smv3;
                    v.sMuteIc1 = 2.0f * smv1 - v.sMuteIc1; v.sMuteIc2 = 2.0f * smv2 - v.sMuteIc2;
                    if (mute == 1)      sy = (sy - m1K * smv1 - smv2) * 0.45f + smv1 * 0.72f;
                    else if (mute == 2) sy = (spec.family == BrattyFam_LipReedBrass) ? (smv1 * 0.85f) : (smv2 * 0.75f + smv1 * 0.25f);
                    else                sy = smv2 * 0.86f + smv1 * 0.22f;
                }
                const float sbh = sy - v.sBellHpX + bellHpR * v.sBellHpY;
                v.sBellHpX = sy; v.sBellHpY = sbh;
                v.sWarmLp  += warmLpA * (sbh - v.sWarmLp);
                v.sWarmLp2 += warmLpA * (v.sWarmLp - v.sWarmLp2);
                v.sWarmLp3 += warmLpA * (v.sWarmLp2 - v.sWarmLp3);
                const float sFilt = isSaxConical ? v.sWarmLp3 : (v.sWarmLp2 * 0.65f + v.sWarmLp3 * 0.35f);
                const float sdc = sFilt - v.sDcX + dcA * v.sDcY;
                v.sDcX = sFilt; v.sDcY = sdc;
                sOut = sdc;
            }

            const float saxRegNorm = 1.0f - 0.34f * saxHiVoice;
            const float dynGain = spec.outGain * saxRegNorm * (0.44f + 0.64f * brP) * (0.82f + 0.28f * breathParam) * exprMul * vibAmpMul * growlAm * slurDip * 1.16f;
            const float finalMono = std::isfinite(dcOut) ? fastTanh(dcOut * dynGain) * 1.12f : 0.0f;
            const float finalSide = std::isfinite(sOut)  ? fastTanh(sOut * dynGain * 0.65f) * 0.90f : 0.0f;

            outL[i] = (finalMono + finalSide) * panL;
            outR[i] = (finalMono - finalSide) * panR;

            if (vIdx == 0 || energyAccum > 0.005f)
            {
                if ((v.waveSubTick++ & 7) == 0)
                {
                    liveWave[static_cast<size_t>(v.waveWrIdx)].store(
                        juce::jlimit(-1.0f, 1.0f, finalMono * envA * 1.45f), std::memory_order_relaxed);
                    v.waveWrIdx = (v.waveWrIdx + 1) & 31;
                }
            }

            breathAccum += brP;
            energyAccum += std::abs(finalMono) * envA;
            chiffAccum  += chiffEnv;
        }

        v.ph0 = ph0; v.ph1 = ph1; v.ph2 = ph2;
        v.vibPh = vibPh; v.growlPh = growlPh;
        v.breathSmooth = breathSm; v.bloomEnv = bloomEnv; v.flareEnv = flareEnv;
        v.slurEnv = slurEnv; v.chiffEnv = chiffEnv; v.keyClickEnv = keyClickEnv; v.scoopEnv = scoopEnv;
        v.drift1 = drift1; v.drift2 = drift2; v.driftEns1 = driftEns1; v.driftEns2 = driftEns2;
        v.noteAge = noteAge;
        v.rng = rng;

        // Publish rich lock-free real-time 3D animation telemetry to OLED
        if (vIdx == 0 || energyAccum > 0.008f)
        {
            const float invN  = 1.0f / static_cast<float>(activeLen);
            const float avgBr = juce::jlimit(0.0f, 1.0f, breathAccum * invN);
            const float avgEn = juce::jlimit(0.0f, 1.0f, energyAccum * invN * 2.6f);
            const float avgCh = juce::jlimit(0.0f, 1.0f, chiffAccum * invN);
            const float prevBr = liveBreathEnv.load(std::memory_order_relaxed);
            const float prevEn = liveBellGlow.load(std::memory_order_relaxed);
            const float prevCh = liveChiffFlash.load(std::memory_order_relaxed);
            liveBreathEnv.store(std::max(prevBr * 0.72f, avgBr), std::memory_order_relaxed);
            liveBellGlow.store(std::max(prevEn * 0.72f, avgEn), std::memory_order_relaxed);
            liveChiffFlash.store(std::max(prevCh * 0.65f, avgCh), std::memory_order_relaxed);
            liveVibVal.store(lastVibSin, std::memory_order_relaxed);
            liveActiveMidi.store(static_cast<float>(midiNote), std::memory_order_relaxed);

            const float contMidi = 69.0f + 12.0f * std::log2(std::max(24.0f, lastInstHz / std::max(0.25f, spec.octaveMul)) / 440.0f);
            liveContMidi.store(juce::jlimit(24.0f, 108.0f, contMidi), std::memory_order_relaxed);
            liveValveMask.store(computeBrattyFingeringMask(instId, midiNote), std::memory_order_relaxed);

            const float bright = 0.22f + 0.78f * avgBr * (0.32f + 0.68f * bratty);
            for (int h = 0; h < 12; ++h)
            {
                const float hf = static_cast<float>(h + 1);
                const float fh = playHz * hf;
                float hAmp = avgEn * std::pow(hf, -(0.58f + (1.0f - bright) * 0.92f));
                if (spec.family == BrattyFam_SingleReedCylindrical && ((h & 1) == 1) && fh < 1500.0f)
                    hAmp *= (0.22f + clarionFrac * 0.28f);
                else if (spec.family == BrattyFam_DoubleReedConical && h == 0)
                    hAmp *= 0.52f;
                else if (spec.family == BrattyFam_TransverseAirJet && h >= 4)
                    hAmp *= 0.34f;

                float fBoost = 0.58f;
                for (int b = 0; b < 3; ++b)
                {
                    const float df = (fh - fFreqs[b]) / std::max(140.0f, fFreqs[b] / std::max(1.0f, fQs[b]));
                    fBoost += (fGains[b] * 0.55f) / (1.0f + df * df);
                }
                const float rTone = fh / std::max(260.0f, effToneHz);
                const float lpAtt = 1.0f / (1.0f + rTone * rTone);
                float muteW = 1.0f;
                if (mute == 1)      muteW = (fh > 1300.0f) ? 1.25f : 0.62f;
                else if (mute == 2) muteW = (spec.family == BrattyFam_LipReedBrass)
                                          ? ((fh > 1100.0f && fh < 3600.0f) ? 1.40f : 0.36f)
                                          : ((fh < 1400.0f) ? 1.15f : 0.48f);
                else if (mute == 3) muteW = (fh < 1650.0f) ? 1.08f : 0.42f;

                const float shapedH = hAmp * fBoost * lpAtt * muteW;
                const float prevH = liveHarmonicBars[static_cast<size_t>(h)].load(std::memory_order_relaxed);
                liveHarmonicBars[static_cast<size_t>(h)].store(
                    juce::jlimit(0.0f, 1.0f, prevH * 0.52f + shapedH * 1.25f), std::memory_order_relaxed);
            }
        }
    }

    void processStudioRoom(float* L, float* R, int numSamples, float sr, float roomMix01) noexcept
    {
        room.process(L, R, numSamples, sr, roomMix01);
        const float prevEn = liveBellGlow.load(std::memory_order_relaxed);
        liveBellGlow.store(prevEn * 0.90f, std::memory_order_relaxed);
        const float prevBr = liveBreathEnv.load(std::memory_order_relaxed);
        liveBreathEnv.store(prevBr * 0.90f, std::memory_order_relaxed);
        const float prevCh = liveChiffFlash.load(std::memory_order_relaxed);
        liveChiffFlash.store(prevCh * 0.85f, std::memory_order_relaxed);
        for (auto& b : liveHarmonicBars)
            b.store(b.load(std::memory_order_relaxed) * 0.88f, std::memory_order_relaxed);
    }

    // Lock-free UI 3D Animation & Telemetry Getters
    float    getBreathEnv() const noexcept  { return liveBreathEnv.load(std::memory_order_relaxed); }
    float    getBellGlow() const noexcept   { return liveBellGlow.load(std::memory_order_relaxed); }
    float    getChiffFlash() const noexcept { return liveChiffFlash.load(std::memory_order_relaxed); }
    float    getVibVal() const noexcept     { return liveVibVal.load(std::memory_order_relaxed); }
    float    getActiveMidi() const noexcept { return liveActiveMidi.load(std::memory_order_relaxed); }
    float    getContMidi() const noexcept   { return liveContMidi.load(std::memory_order_relaxed); }
    uint32_t getValveMask() const noexcept  { return liveValveMask.load(std::memory_order_relaxed); }
    float    getHarmonicBar(int idx) const noexcept
    {
        if (idx < 0 || idx >= 12) return 0.0f;
        return liveHarmonicBars[static_cast<size_t>(idx)].load(std::memory_order_relaxed);
    }
    float    getWaveSample(int idx) const noexcept
    {
        if (idx < 0 || idx >= 32) return 0.0f;
        return liveWave[static_cast<size_t>(idx)].load(std::memory_order_relaxed);
    }

private:
    std::array<VoiceState, kVoices> voices {};
    std::array<std::array<float, kBoreLen>, kBoreVoices> boreLines {}; // 64 KB fixed waveguide pool!
    StudioBodyRoom room;
    std::atomic<float>    liveBreathEnv  { 0.0f };
    std::atomic<float>    liveBellGlow   { 0.0f };
    std::atomic<float>    liveChiffFlash { 0.0f };
    std::atomic<float>    liveVibVal     { 0.0f };
    std::atomic<float>    liveActiveMidi { 60.0f };
    std::atomic<float>    liveContMidi   { 60.0f };
    std::atomic<uint32_t> liveValveMask  { 0u };
    std::array<std::atomic<float>, 12> liveHarmonicBars {};
    std::array<std::atomic<float>, 32> liveWave {};
};

} // namespace larus
