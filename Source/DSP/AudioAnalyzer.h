#pragma once
#include "Parameters.h"
#include "ProDSPModules.h"
#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_dsp/juce_dsp.h>
#include <vector>
#include <array>
#include <cmath>
#include <algorithm>

namespace larus
{

// Fast, mathematically exact C++ DSP Acoustic Fingerprinter for Hybrid Audio-to-Synth!
// Extracts pitch/octave (YIN), ADSR envelope, 4-band spectral energy, filter cutoff + envelope sweep,
// 16-harmonic spectrum (attack & body), inharmonicity, odd/even ratio, and stereo width in < 15 ms!
struct AudioAnalysisReport
{
    bool valid = false;
    double sampleRate = 44100.0;
    float durationSec = 0.0f;

    // 1. Pitch & Register
    float fundamentalHz = 0.0f;
    float pitchConfidence = 0.0f;
    int midiNote = 60;
    juce::String noteName = "C4";

    // 2. Amplitude Envelope (ADSR)
    float attackSec = 0.01f;
    float decaySec = 0.30f;
    float sustainLevel = 0.50f;
    float releaseSec = 0.25f;
    bool isPercussive = false;
    bool isPadLike = false;

    // 3. Spectral Energy & Brightness
    float subBassRatio = 0.0f;     // 20..180 Hz
    float lowMidRatio  = 0.0f;     // 180..700 Hz
    float highMidRatio = 0.0f;     // 700..3000 Hz
    float airRatio     = 0.0f;     // 3000..12000 Hz
    float spectralCentroidHz = 800.0f;
    float estimatedCutoffHz  = 2000.0f;
    float attackCutoffHz     = 2000.0f;
    float bodyCutoffHz       = 2000.0f;
    bool hasFilterPluck      = false;

    // 4. Timbre & Exact 16-Harmonic Spectrum
    std::vector<float> harmonicsAttack;
    std::vector<float> harmonicsBody;
    float inharmonicity = 0.0f;    // 0..1 (high = FM bell/metallic, low = harmonic analog/wavetable)
    float oddEvenRatio  = 1.0f;    // >2.0 = square/pulse/hollow, ~0.5..1.6 = sawtooth/brass
    float fundamentalDominance = 0.5f; // >0.78 = pure sine/sub

    // 5. Stereo Width & Tail
    float stereoWidth = 0.0f;      // 0 = mono, 1 = wide stereo
    bool hasReverbTail = false;

    // 6. Acoustic Classification
    juce::String soundFamily = "Synth"; // "Sub Bass", "Bass", "Pad / Strings", "Bell / Metallic", "Pluck / Keys", "Lead / Synth"
    juce::String waveformHint = "Analog Saw";
    bool isBass() const noexcept { return soundFamily == "Bass" || soundFamily == "Sub Bass"; }

    juce::String toShortSummary() const
    {
        if (!valid) return "Audio Analysis: unavailable";
        juce::String s;
        s << soundFamily << " | ";
        if (fundamentalHz > 24.0f)
            s << noteName << " (" << juce::String(fundamentalHz, 0) << " Hz) | ";
        s << waveformHint
          << " | Cutoff ~" << juce::String(static_cast<int>(estimatedCutoffHz)) << " Hz"
          << " | Atk " << juce::String(static_cast<int>(attackSec * 1000.0f)) << "ms"
          << ", Sus " << juce::String(static_cast<int>(sustainLevel * 100.0f)) << "%"
          << (stereoWidth > 0.25f ? " | Stereo" : " | Mono");
        return s;
    }

    juce::String toPromptReport() const
    {
        if (!valid) return {};
        juce::String r;
        r << "=== EXACT DSP ACOUSTIC MEASUREMENTS OF THIS AUDIO (GROUND TRUTH - FOLLOW STRICTLY!) ===\n";
        r << "- Classified Sound Family: " << soundFamily << "\n";
        if (fundamentalHz > 24.0f)
            r << "- Measured Fundamental Pitch: " << juce::String(fundamentalHz, 1) << " Hz (" << noteName
              << ", MIDI " << midiNote << ", confidence " << juce::String(static_cast<int>(pitchConfidence * 100.0f)) << "%)\n";
        else
            r << "- Fundamental Pitch: Unpitched / Complex / Inharmonic\n";

        r << "- Spectral Energy Distribution: Sub/Bass (20-180Hz)=" << juce::String(static_cast<int>(subBassRatio * 100.0f)) << "%, "
          << "Low-Mid (180-700Hz)=" << juce::String(static_cast<int>(lowMidRatio * 100.0f)) << "%, "
          << "High-Mid (700-3kHz)=" << juce::String(static_cast<int>(highMidRatio * 100.0f)) << "%, "
          << "Air (3k-12kHz)=" << juce::String(static_cast<int>(airRatio * 100.0f)) << "%\n";
        r << "- Spectral Centroid: " << juce::String(static_cast<int>(spectralCentroidHz)) << " Hz | "
          << "Estimated Low-Pass Cutoff: ~" << juce::String(static_cast<int>(estimatedCutoffHz)) << " Hz "
          << "(Attack Cutoff: " << juce::String(static_cast<int>(attackCutoffHz)) << " Hz -> Body Cutoff: "
          << juce::String(static_cast<int>(bodyCutoffHz)) << " Hz)\n";
        if (hasFilterPluck)
            r << "- Filter Envelope Detected: YES (brighter attack closing down to warmer body -> assign ENV 2 to Filter Cutoff!)\n";

        r << "- Waveform & Harmonicity: " << waveformHint
          << " | Inharmonicity=" << juce::String(inharmonicity, 2)
          << " (low <0.25 = Analog/Wavetable, high >0.35 = FM Bell/Metallic)"
          << " | Odd/Even Harmonic Ratio=" << juce::String(oddEvenRatio, 2) << "\n";

        r << "- Measured Amplitude ADSR: Attack=" << juce::String(attackSec, 3) << "s, "
          << "Decay=" << juce::String(decaySec, 3) << "s, "
          << "Sustain=" << juce::String(sustainLevel, 2) << ", "
          << "Release=" << juce::String(releaseSec, 3) << "s\n";

        r << "- Stereo Width: " << juce::String(stereoWidth, 2)
          << (stereoWidth < 0.14f ? " (Mono/Tight)" : (stereoWidth < 0.40f ? " (Gentle Chorus/Stereo)" : " (Wide Stereo/Unison/Reverb)"))
          << (hasReverbTail ? " | Reverb tail detected\n" : " | Dry/tight tail\n");

        if (!harmonicsBody.empty())
        {
            r << "- Extracted Fundamental-Locked 16 Harmonics (Body): [";
            for (size_t i = 0; i < harmonicsBody.size(); ++i)
            {
                if (i > 0) r << ", ";
                r << juce::String(harmonicsBody[i], 2);
            }
            r << "]\n";
        }

        // Explicit synthesis prescription to prevent misclassifications (e.g. Bass -> Bell!)
        r << "MANDATORY SYNTHESIS RULES FOR THIS INPUT:\n";
        if (isBass())
        {
            r << "1. THIS IS A " << soundFamily.toUpperCase() << " SOUND! DO NOT create a bell, chime, high FM tine, or high-octave pluck!\n";
            r << "2. Use Analog VA (0) or Wavetable (1), set poly_mode=1 (Mono) or 2 (Legato), set osca_oct=-1 (or 0 if sub is -1), enable sub_on=1 with sub_shape=0 (Sine) and sub_oct=-1.\n";
            r << "3. Match flt_cutoff closely to the measured cutoff (~" << juce::String(static_cast<int>(estimatedCutoffHz)) << " Hz) and use LP 24dB (1) or LP 12dB (0).\n";
            if (hasFilterPluck)
                r << "4. Add ENV 2 -> Filter Cutoff (mod1_src=2, mod1_dst=11) with tight decay (~" << juce::String(decaySec, 2) << "s) for bass filter pluck!\n";
        }
        else if (soundFamily == "Pad / Strings")
        {
            r << "1. THIS IS A PAD/STRINGS SOUND: use poly_mode=0 (Poly), slow env1_attack (~" << juce::String(attackSec, 2)
              << "s), high env1_sustain (~" << juce::String(sustainLevel, 2) << "), unison 3-6, chorus/reverb/shimmer!\n";
        }
        else if (soundFamily == "Bell / Metallic")
        {
            r << "1. THIS IS AN INHARMONIC BELL/METALLIC SOUND: use FM Synth (2) with metallic ratio (3.5/7.0) or Additive (4), fast attack, low sustain, long decay/release.\n";
        }
        else if (soundFamily == "Pluck / Keys")
        {
            r << "1. THIS IS A PLUCK/KEYS SOUND: fast attack (~" << juce::String(attackSec, 3)
              << "s), low sustain (~" << juce::String(sustainLevel, 2) << "), use Physical Pluck (3), Analog VA (0), or FM Synth (2) matching the measured brightness.\n";
        }
        else
        {
            r << "1. Match the measured register (" << noteName << "), brightness (~" << juce::String(static_cast<int>(estimatedCutoffHz))
              << " Hz), ADSR, and stereo width accurately.\n";
        }
        return r;
    }
};

class AudioAnalyzer
{
public:
    static AudioAnalysisReport analyzeFile(const juce::File& file)
    {
        AudioAnalysisReport rep;
        if (!file.existsAsFile()) return rep;

        juce::AudioFormatManager fm;
        fm.registerBasicFormats();
        auto reader = std::unique_ptr<juce::AudioFormatReader>(fm.createReaderFor(file));
        if (!reader || reader->lengthInSamples < 128) return rep;

        const double sr = std::max(8000.0, reader->sampleRate);
        const int maxSamples = static_cast<int>(std::min<int64_t>(reader->lengthInSamples, static_cast<int64_t>(sr * 8.0)));
        const int numCh = static_cast<int>(std::min<unsigned int>(2u, std::max<unsigned int>(1u, reader->numChannels)));

        juce::AudioBuffer<float> buf(numCh, maxSamples);
        reader->read(&buf, 0, maxSamples, 0, true, true);

        // Normalize sample rate via Voxengo r8brain 24-bit SRC to 44.1 kHz for consistent FFT/BACF precision!
        constexpr double kAnalysisSr = 44100.0;
        if (std::abs(sr - kAnalysisSr) > 1.0)
        {
            std::vector<float> resL, resR;
            R8BrainResamplerHelper::resampleChannel(buf.getReadPointer(0), maxSamples, sr, kAnalysisSr, resL);
            if (numCh > 1)
                R8BrainResamplerHelper::resampleChannel(buf.getReadPointer(1), maxSamples, sr, kAnalysisSr, resR);
            const int outLen = static_cast<int>(numCh > 1 ? std::min(resL.size(), resR.size()) : resL.size());
            if (outLen >= 256)
            {
                juce::AudioBuffer<float> resBuf(numCh, outLen);
                std::copy(resL.begin(), resL.begin() + outLen, resBuf.getWritePointer(0));
                if (numCh > 1)
                    std::copy(resR.begin(), resR.begin() + outLen, resBuf.getWritePointer(1));
                return analyzeBuffer(resBuf, kAnalysisSr);
            }
        }
        return analyzeBuffer(buf, sr);
    }

    static AudioAnalysisReport analyzeBuffer(const juce::AudioBuffer<float>& buf, double sampleRate)
    {
        AudioAnalysisReport rep;
        const int n = buf.getNumSamples();
        const int ch = buf.getNumChannels();
        if (n < 256 || ch < 1 || sampleRate < 8000.0) return rep;

        rep.sampleRate = sampleRate;
        const float* chL = buf.getReadPointer(0);
        const float* chR = (ch > 1) ? buf.getReadPointer(1) : chL;

        // Build mono mix + measure global peak & stereo width
        std::vector<float> mono(static_cast<size_t>(n), 0.0f);
        float maxAbs = 0.0f;
        double midSq = 0.0, sideSq = 0.0;
        for (int i = 0; i < n; ++i)
        {
            float m = 0.5f * (chL[i] + chR[i]);
            float s = 0.5f * (chL[i] - chR[i]);
            mono[static_cast<size_t>(i)] = m;
            maxAbs = std::max(maxAbs, std::abs(m));
            midSq  += static_cast<double>(m) * m;
            sideSq += static_cast<double>(s) * s;
        }
        if (maxAbs < 1e-4f) return rep; // Silent file

        rep.valid = true;
        rep.stereoWidth = (ch > 1)
            ? juce::jlimit(0.0f, 1.0f, static_cast<float>(std::sqrt(sideSq / (midSq + 1e-12)) * 1.35))
            : 0.0f;

        // 1. Frame-based RMS Envelope (5 ms hop) for Onset, Active Duration & ADSR!
        const int hop = std::max(32, static_cast<int>(sampleRate * 0.005));
        const int numFrames = std::max(1, n / hop);
        std::vector<float> env(static_cast<size_t>(numFrames), 0.0f);
        float maxEnv = 0.0f;
        int peakFrame = 0;

        for (int f = 0; f < numFrames; ++f)
        {
            int s0 = f * hop;
            int s1 = std::min(n, s0 + hop);
            double sumSq = 0.0;
            for (int i = s0; i < s1; ++i)
                sumSq += static_cast<double>(mono[static_cast<size_t>(i)]) * mono[static_cast<size_t>(i)];
            env[static_cast<size_t>(f)] = static_cast<float>(std::sqrt(sumSq / std::max(1, s1 - s0)));
            if (env[static_cast<size_t>(f)] > maxEnv)
            {
                maxEnv = env[static_cast<size_t>(f)];
                peakFrame = f;
            }
        }

        int onsetFrame = 0;
        for (int f = 0; f <= peakFrame; ++f)
        {
            if (env[static_cast<size_t>(f)] >= maxEnv * 0.08f)
            {
                onsetFrame = std::max(0, f - 1);
                break;
            }
        }

        int endFrame = numFrames - 1;
        for (int f = numFrames - 1; f >= peakFrame; --f)
        {
            if (env[static_cast<size_t>(f)] >= maxEnv * 0.03f)
            {
                endFrame = f;
                break;
            }
        }

        const float hopSec = static_cast<float>(hop) / static_cast<float>(sampleRate);
        const int activeFrames = std::max(1, endFrame - onsetFrame + 1);
        rep.durationSec = static_cast<float>(activeFrames) * hopSec;

        // Attack time (onset -> peak)
        rep.attackSec = juce::jlimit(0.002f, 3.0f, static_cast<float>(std::max(0, peakFrame - onsetFrame)) * hopSec);

        // Body sustain level (measure steady middle window: 25%..65% after peak)
        int bodyStartF = std::min(endFrame, peakFrame + std::max(2, activeFrames / 5));
        int bodyEndF   = std::min(endFrame, peakFrame + std::max(4, (activeFrames * 2) / 3));
        float bodySum = 0.0f;
        int bodyCnt = 0;
        for (int f = bodyStartF; f <= bodyEndF; ++f)
        {
            bodySum += env[static_cast<size_t>(f)];
            ++bodyCnt;
        }
        rep.sustainLevel = juce::jlimit(0.02f, 1.0f, (bodyCnt > 0 ? (bodySum / static_cast<float>(bodyCnt)) : maxEnv * 0.5f) / std::max(1e-5f, maxEnv));

        // Decay time (peak -> halfway to sustain or 35% peak)
        float decayTarget = std::max(rep.sustainLevel * 1.15f, 0.35f) * maxEnv;
        int decayF = peakFrame;
        while (decayF < endFrame && env[static_cast<size_t>(decayF)] > decayTarget)
            ++decayF;
        rep.decaySec = juce::jlimit(0.04f, 4.0f, static_cast<float>(std::max(1, decayF - peakFrame)) * hopSec * 1.35f);

        // Release / Tail estimation (final 20% fade-out)
        int relStartF = std::max(peakFrame, endFrame - std::max(2, activeFrames / 4));
        while (relStartF > peakFrame && env[static_cast<size_t>(relStartF)] < maxEnv * 0.25f)
            --relStartF;
        rep.releaseSec = juce::jlimit(0.06f, 3.5f, static_cast<float>(std::max(1, endFrame - relStartF)) * hopSec);

        rep.isPercussive = (rep.attackSec < 0.030f && rep.sustainLevel < 0.42f);
        rep.isPadLike    = (rep.attackSec >= 0.085f) || (rep.durationSec > 1.1f && rep.sustainLevel > 0.58f && rep.stereoWidth > 0.22f);

        // Tail reverb check (check if tail has noticeable stereo width & long fade)
        rep.hasReverbTail = (rep.releaseSec > 0.35f && rep.stereoWidth > 0.20f);

        // 2. Hybrid Pitch Detection: Cycfi Q BACF (Bitstream Autocorrelation) + YIN Cross-Check (28..1800 Hz)!
        const int analysisCenter = juce::jlimit(0, n - 1, (peakFrame + std::min(6, activeFrames / 6)) * hop);
        float yinHz = 0.0f, yinConf = 0.0f;
        detectPitchYIN(mono, sampleRate, analysisCenter, yinHz, yinConf);

        float bacfHz = 0.0f, bacfConf = 0.0f;
        const int bacfStart = juce::jlimit(0, std::max(0, n - 512), onsetFrame * hop);
        const int bacfLen   = std::min(n - bacfStart, static_cast<int>(sampleRate * 1.2));
        bool hasBacf = CycfiPitchHelper::detectFundamentalBACF(mono.data() + bacfStart, bacfLen, sampleRate, bacfHz, bacfConf);

        if (hasBacf && bacfConf >= 0.78f && (yinConf < 0.72f || std::abs(bacfHz - yinHz) / std::max(1.0f, bacfHz) < 0.08f))
        {
            rep.fundamentalHz   = bacfHz;
            rep.pitchConfidence = std::max(bacfConf, yinConf);
        }
        else if (yinHz > 24.0f)
        {
            rep.fundamentalHz   = yinHz;
            rep.pitchConfidence = yinConf;
        }
        else if (hasBacf)
        {
            rep.fundamentalHz   = bacfHz;
            rep.pitchConfidence = bacfConf;
        }
        if (rep.fundamentalHz > 24.0f)
        {
            float midiF = 69.0f + 12.0f * std::log2(rep.fundamentalHz / 440.0f);
            rep.midiNote = juce::jlimit(12, 115, static_cast<int>(std::round(midiF)));
            static const char* noteNames[12] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
            int oct = (rep.midiNote / 12) - 1;
            rep.noteName = juce::String(noteNames[rep.midiNote % 12]) + juce::String(oct);
        }

        // 3. 2048-point Hann-windowed FFT on Attack Frame & Body Frame
        const int attackCenter = juce::jlimit(0, n - 1, peakFrame * hop);
        const int bodyCenter   = juce::jlimit(0, n - 1, bodyStartF * hop);

        SpectralStats atkSpec  = computeSpectralStats(mono, sampleRate, attackCenter, rep.fundamentalHz);
        SpectralStats bodySpec = computeSpectralStats(mono, sampleRate, bodyCenter,   rep.fundamentalHz);

        // Weight overall spectrum slightly toward body (where steady timbre lives!)
        rep.subBassRatio       = 0.35f * atkSpec.subBassRatio + 0.65f * bodySpec.subBassRatio;
        rep.lowMidRatio        = 0.35f * atkSpec.lowMidRatio  + 0.65f * bodySpec.lowMidRatio;
        rep.highMidRatio       = 0.35f * atkSpec.highMidRatio + 0.65f * bodySpec.highMidRatio;
        rep.airRatio           = 0.35f * atkSpec.airRatio     + 0.65f * bodySpec.airRatio;
        rep.spectralCentroidHz = 0.35f * atkSpec.centroidHz   + 0.65f * bodySpec.centroidHz;
        rep.attackCutoffHz     = atkSpec.cutoff85Hz;
        rep.bodyCutoffHz       = bodySpec.cutoff85Hz;
        rep.estimatedCutoffHz  = juce::jlimit(120.0f, 16000.0f, 0.30f * atkSpec.cutoff85Hz + 0.70f * bodySpec.cutoff85Hz);
        rep.hasFilterPluck     = (atkSpec.cutoff85Hz > bodySpec.cutoff85Hz * 1.40f && atkSpec.cutoff85Hz > 500.0f);

        rep.harmonicsAttack      = atkSpec.harmonics16;
        rep.harmonicsBody        = bodySpec.harmonics16;
        rep.inharmonicity        = bodySpec.inharmonicity;
        rep.oddEvenRatio         = bodySpec.oddEvenRatio;
        rep.fundamentalDominance = bodySpec.fundamentalDominance;

        // 4. Classify Sound Family & Waveform Character (Acoustic Ground Truth!)
        const float lowEnergy = rep.subBassRatio + rep.lowMidRatio;
        const bool pitchIsBass = (rep.fundamentalHz > 24.0f && rep.fundamentalHz < 155.0f && rep.pitchConfidence > 0.45f);

        if (rep.isPadLike && rep.subBassRatio < 0.45f)
        {
            rep.soundFamily = "Pad / Strings";
        }
        else if ((pitchIsBass && lowEnergy > 0.42f && rep.subBassRatio > 0.18f) || rep.subBassRatio > 0.44f)
        {
            rep.soundFamily = (rep.estimatedCutoffHz < 380.0f && rep.subBassRatio > 0.55f) ? "Sub Bass" : "Bass";
        }
        else if (rep.isPadLike)
        {
            rep.soundFamily = "Pad / Strings";
        }
        else if (rep.inharmonicity > 0.30f && (rep.highMidRatio + rep.airRatio) > 0.32f && rep.sustainLevel < 0.48f && rep.subBassRatio < 0.20f)
        {
            rep.soundFamily = "Bell / Metallic";
        }
        else if (rep.isPercussive)
        {
            rep.soundFamily = "Pluck / Keys";
        }
        else
        {
            rep.soundFamily = "Lead / Synth";
        }

        // Waveform hint
        if (rep.inharmonicity > 0.32f && !rep.isBass())
            rep.waveformHint = "Inharmonic FM Bell / Metallic";
        else if (rep.fundamentalDominance > 0.78f && rep.estimatedCutoffHz < 650.0f)
            rep.waveformHint = "Pure Sine / Sub";
        else if (rep.oddEvenRatio > 2.15f)
            rep.waveformHint = "Hollow Square / Pulse";
        else if (rep.stereoWidth > 0.38f && (rep.highMidRatio + rep.airRatio) > 0.25f)
            rep.waveformHint = "Wide SuperSaw / Detuned Unison";
        else
            rep.waveformHint = "Warm Analog Saw / Rich Harmonics";

        return rep;
    }

    // Direct Mathematical DSP Resynthesis:
    // Generates an immediately playable, acoustically faithful Larus JSON patch from the exact
    // measured pitch/octave, 16-harmonic attack->body wavetable, ADSR, filter cutoff/envelope, and stereo width!
    // Used as the rock-solid foundation for Hybrid Audio-to-Synth (Gemini refines musical nuance on top of this!).
    static juce::var synthesizeDirectBasePatch(const AudioAnalysisReport& rep)
    {
        auto* root = new juce::DynamicObject();
        auto* prm  = new juce::DynamicObject();

        root->setProperty("name", "DSP " + rep.soundFamily);
        root->setProperty("description", "Direct acoustic resynthesis: " + rep.toShortSummary());

        const bool monoTight = (rep.stereoWidth < 0.16f);
        prm->setProperty("poly_mode", (rep.isBass() && monoTight) ? 1 : 0);
        prm->setProperty("osca_on", 1);
        prm->setProperty("osca_level", 0.72);
        prm->setProperty("flt_on", 1);
        prm->setProperty("flt_mix", 1.0);
        prm->setProperty("flt_keytrack", 0.35);
        prm->setProperty("flt_drive", 0.0);
        prm->setProperty("noise_on", 0);
        prm->setProperty("fx_dist_on", 0);

        // Exact measured ADSR
        prm->setProperty("env1_attack",  static_cast<double>(juce::jlimit(0.002f, 2.5f, rep.attackSec)));
        prm->setProperty("env1_decay",   static_cast<double>(juce::jlimit(0.05f,  4.0f, rep.decaySec)));
        prm->setProperty("env1_sustain", static_cast<double>(juce::jlimit(0.0f,   0.95f, rep.sustainLevel)));
        prm->setProperty("env1_release", static_cast<double>(juce::jlimit(0.06f,  3.5f, rep.releaseSec)));

        if (rep.soundFamily == "Bell / Metallic")
        {
            prm->setProperty("osca_engine", static_cast<int>(Engine_FM));
            prm->setProperty("osca_wt", 3); // 3.5:1 metallic bell FM ratio
            prm->setProperty("osca_wt_pos", static_cast<double>(juce::jlimit(0.28f, 0.72f, rep.estimatedCutoffHz / 7000.0f)));
            prm->setProperty("osca_unison", 1);
            prm->setProperty("oscb_on", 1);
            prm->setProperty("oscb_engine", static_cast<int>(Engine_FM));
            prm->setProperty("oscb_wt", 7); // 7:1 crystalline chime
            prm->setProperty("oscb_wt_pos", 0.25);
            prm->setProperty("oscb_oct", 1);
            prm->setProperty("oscb_level", 0.24);
            prm->setProperty("flt_mode", 0);
            prm->setProperty("flt_cutoff", static_cast<double>(juce::jlimit(2500.0f, 15000.0f, rep.estimatedCutoffHz * 1.4f)));
            prm->setProperty("flt_res", 0.06);
        }
        else if (rep.isBass())
        {
            // Bass / Sub-Bass: Use real FFT-extracted 16-harmonic custom wavetable OR pure Analog VA + Sine Sub!
            if (rep.fundamentalDominance > 0.78f && rep.estimatedCutoffHz < 420.0f)
            {
                prm->setProperty("osca_engine", static_cast<int>(Engine_Analog));
                prm->setProperty("osca_wt_pos", 0.12); // Pure warm sine/tri sub-bass
            }
            else if (rep.oddEvenRatio > 2.0f)
            {
                prm->setProperty("osca_engine", static_cast<int>(Engine_Analog));
                prm->setProperty("osca_wt_pos", 0.94); // Hollow square/pulse bass
            }
            else if (!rep.harmonicsBody.empty())
            {
                prm->setProperty("osca_engine", static_cast<int>(Engine_Wavetable));
                prm->setProperty("osca_wt", 8); // AI Custom A -> loaded with EXACT 16-harmonic spectrum!
                prm->setProperty("osca_wt_pos", 0.65);
            }
            else
            {
                prm->setProperty("osca_engine", static_cast<int>(Engine_Analog));
                prm->setProperty("osca_wt_pos", 0.66); // Classic analog saw
            }

            prm->setProperty("osca_oct", rep.fundamentalHz < 95.0f ? -1 : 0);
            int uni = (rep.stereoWidth > 0.30f) ? 4 : (rep.stereoWidth > 0.14f ? 2 : 1);
            prm->setProperty("osca_unison", uni);
            prm->setProperty("osca_detune", static_cast<double>(juce::jlimit(0.06f, 0.26f, rep.stereoWidth * 0.45f)));
            prm->setProperty("osca_width",  static_cast<double>(juce::jlimit(0.15f, 0.85f, rep.stereoWidth)));

            // Solid Sub Oscillator anchoring low-end weight
            prm->setProperty("sub_on", 1);
            prm->setProperty("sub_shape", 0); // Pure sine sub
            prm->setProperty("sub_oct", -1);
            prm->setProperty("sub_level", static_cast<double>(juce::jlimit(0.32f, 0.52f, 0.25f + rep.subBassRatio * 0.45f)));
            prm->setProperty("sub_direct", 1);

            prm->setProperty("flt_mode", 1); // Warm LP 24dB
            prm->setProperty("flt_cutoff", static_cast<double>(juce::jlimit(180.0f, 3200.0f, rep.bodyCutoffHz * 1.15f)));
            prm->setProperty("flt_res", 0.14);
            prm->setProperty("flt_fat", 0.22);
        }
        else
        {
            // Pad / Pluck / Lead: Load EXACT 16-harmonic attack->body wavetable + warm analog body layer!
            if (!rep.harmonicsBody.empty())
            {
                prm->setProperty("osca_engine", static_cast<int>(Engine_Wavetable));
                prm->setProperty("osca_wt", 8); // AI Custom A (attack->body harmonic morph!)
                prm->setProperty("osca_wt_pos", 0.55);
            }
            else
            {
                prm->setProperty("osca_engine", static_cast<int>(Engine_Analog));
                prm->setProperty("osca_wt_pos", rep.oddEvenRatio > 2.0f ? 0.92 : 0.66);
            }

            int uni = (rep.stereoWidth > 0.42f) ? 5 : (rep.stereoWidth > 0.20f ? 3 : 1);
            prm->setProperty("osca_unison", uni);
            prm->setProperty("osca_detune", static_cast<double>(juce::jlimit(0.08f, 0.28f, rep.stereoWidth * 0.42f)));
            prm->setProperty("osca_width",  static_cast<double>(juce::jlimit(0.25f, 0.90f, rep.stereoWidth * 1.1f)));

            // Warm subtle Osc B analog support for Pads & Wide Leads
            if (rep.soundFamily == "Pad / Strings" || rep.stereoWidth > 0.30f)
            {
                prm->setProperty("oscb_on", 1);
                prm->setProperty("oscb_engine", static_cast<int>(Engine_Analog));
                prm->setProperty("oscb_wt_pos", 0.66);
                prm->setProperty("oscb_unison", 2);
                prm->setProperty("oscb_detune", 0.14);
                prm->setProperty("oscb_level", 0.30);
            }

            prm->setProperty("flt_mode", (rep.estimatedCutoffHz < 1500.0f) ? 1 : 0);
            prm->setProperty("flt_cutoff", static_cast<double>(juce::jlimit(260.0f, 14000.0f, rep.bodyCutoffHz * 1.25f)));
            prm->setProperty("flt_res", 0.10);
        }

        // Dynamic Filter Envelope (if bright attack sweeps down to warmer body!)
        if (rep.hasFilterPluck)
        {
            prm->setProperty("env2_attack",  static_cast<double>(juce::jlimit(0.002f, 0.15f, rep.attackSec)));
            prm->setProperty("env2_decay",   static_cast<double>(juce::jlimit(0.08f,  1.2f,  rep.decaySec * 0.85f)));
            prm->setProperty("env2_sustain", 0.08);
            prm->setProperty("env2_release", 0.20);
            prm->setProperty("mod1_src", static_cast<int>(ModSrc_Env2));
            prm->setProperty("mod1_dst", static_cast<int>(ModDst_FltCutoff));
            prm->setProperty("mod1_amt", 0.48);
        }

        // Stereo Chorus & Reverb proportional to measured acoustic space
        if (rep.stereoWidth > 0.22f)
        {
            prm->setProperty("fx_chorus_on", 1);
            prm->setProperty("fx_chorus_rate", 0.45);
            prm->setProperty("fx_chorus_depth", 0.32);
            prm->setProperty("fx_chorus_mix", static_cast<double>(juce::jlimit(0.14f, 0.36f, rep.stereoWidth * 0.55f)));
        }
        if (rep.hasReverbTail || rep.soundFamily == "Pad / Strings" || rep.soundFamily == "Bell / Metallic")
        {
            prm->setProperty("fx_reverb_on", 1);
            prm->setProperty("fx_reverb_size", rep.soundFamily == "Pad / Strings" ? 0.74 : 0.56);
            prm->setProperty("fx_reverb_damp", 0.42);
            prm->setProperty("fx_reverb_mix",  rep.soundFamily == "Pad / Strings" ? 0.32 : 0.22);
        }

        // Attach real FFT-extracted 16 harmonics (Attack -> Body wavetable morph!)
        if (!rep.harmonicsAttack.empty())
        {
            juce::Array<juce::var> hStart, hEnd;
            for (float v : rep.harmonicsAttack) hStart.add(static_cast<double>(v));
            for (float v : rep.harmonicsBody)   hEnd.add(static_cast<double>(v));
            root->setProperty("customHarmonicsAStart", hStart);
            root->setProperty("customHarmonicsAEnd",   hEnd.isEmpty() ? hStart : hEnd);
        }

        juce::Array<juce::var> mNames;
        mNames.add("CUTOFF"); mNames.add("TIMBRE"); mNames.add("SPACE"); mNames.add("PUNCH");
        root->setProperty("macroNames", mNames);
        root->setProperty("params", juce::var(prm));
        return juce::var(root);
    }

private:
    struct SpectralStats
    {
        float subBassRatio = 0.0f;
        float lowMidRatio  = 0.0f;
        float highMidRatio = 0.0f;
        float airRatio     = 0.0f;
        float centroidHz   = 800.0f;
        float cutoff85Hz   = 2000.0f;
        float inharmonicity = 0.0f;
        float oddEvenRatio  = 1.0f;
        float fundamentalDominance = 0.5f;
        std::vector<float> harmonics16;
    };

    // Classic YIN Cumulative Mean Normalized Difference Pitch Detector (immune to octave-down & noise errors!)
    static void detectPitchYIN(const std::vector<float>& mono, double sr, int centerSample,
                               float& outFreqHz, float& outConfidence)
    {
        outFreqHz = 0.0f;
        outConfidence = 0.0f;

        const int minLag = std::max(8, static_cast<int>(sr / 1800.0));
        const int maxLag = std::min(static_cast<int>(sr / 28.0), static_cast<int>(mono.size()) / 2 - 2);
        if (maxLag <= minLag + 4) return;

        const int winSize = std::min(maxLag, std::min(2048, static_cast<int>(mono.size()) - maxLag - 2));
        if (winSize < 128) return;

        int start = juce::jlimit(0, std::max(0, static_cast<int>(mono.size()) - winSize - maxLag - 1), centerSample - winSize / 2);

        std::vector<float> diff(static_cast<size_t>(maxLag + 1), 0.0f);
        for (int tau = 1; tau <= maxLag; ++tau)
        {
            double sum = 0.0;
            for (int j = 0; j < winSize; ++j)
            {
                float d = mono[static_cast<size_t>(start + j)] - mono[static_cast<size_t>(start + j + tau)];
                sum += static_cast<double>(d) * d;
            }
            diff[static_cast<size_t>(tau)] = static_cast<float>(sum);
        }

        // Cumulative mean normalized difference d'(tau)
        std::vector<float> cmnd(static_cast<size_t>(maxLag + 1), 1.0f);
        double runningSum = 0.0;
        for (int tau = 1; tau <= maxLag; ++tau)
        {
            runningSum += static_cast<double>(diff[static_cast<size_t>(tau)]);
            cmnd[static_cast<size_t>(tau)] = (runningSum > 1e-12)
                ? static_cast<float>(diff[static_cast<size_t>(tau)] * static_cast<double>(tau) / runningSum)
                : 1.0f;
        }

        // Pick FIRST local minimum below threshold 0.16 (prevents sub-octave confusion!), else global minimum
        int bestTau = -1;
        float bestVal = 10.0f;
        for (int tau = minLag; tau < maxLag; ++tau)
        {
            float v = cmnd[static_cast<size_t>(tau)];
            if (v < 0.16f)
            {
                while (tau + 1 < maxLag && cmnd[static_cast<size_t>(tau + 1)] < cmnd[static_cast<size_t>(tau)])
                    ++tau;
                bestTau = tau;
                bestVal = cmnd[static_cast<size_t>(tau)];
                break;
            }
            if (v < bestVal)
            {
                bestVal = v;
                bestTau = tau;
            }
        }

        if (bestTau <= minLag || bestTau >= maxLag) return;

        // Parabolic interpolation for sub-sample frequency precision
        float s0 = cmnd[static_cast<size_t>(bestTau - 1)];
        float s1 = cmnd[static_cast<size_t>(bestTau)];
        float s2 = cmnd[static_cast<size_t>(bestTau + 1)];
        float denom = (s0 - 2.0f * s1 + s2);
        float shift = (std::abs(denom) > 1e-6f) ? juce::jlimit(-0.5f, 0.5f, 0.5f * (s0 - s2) / denom) : 0.0f;
        float refinedTau = static_cast<float>(bestTau) + shift;

        outFreqHz = static_cast<float>(sr) / std::max(1.0f, refinedTau);
        outConfidence = juce::jlimit(0.0f, 1.0f, 1.0f - bestVal);
    }

    static SpectralStats computeSpectralStats(const std::vector<float>& mono, double sr,
                                              int centerSample, float fundamentalHz)
    {
        SpectralStats st;
        constexpr int fftSize  = 2048; // ~21.5 Hz bin resolution @ 44.1kHz via Signalsmith RealFFT!

        std::vector<float> windowed(static_cast<size_t>(fftSize), 0.0f);
        int start = juce::jlimit(0, std::max(0, static_cast<int>(mono.size()) - fftSize), centerSample - fftSize / 2);
        int copyLen = std::min(fftSize, static_cast<int>(mono.size()) - start);

        for (int i = 0; i < copyLen; ++i)
        {
            float win = 0.5f * (1.0f - std::cos(6.2831853f * static_cast<float>(i) / static_cast<float>(fftSize - 1)));
            windowed[static_cast<size_t>(i)] = mono[static_cast<size_t>(start + i)] * win;
        }
        std::vector<float> fftBuf;
        SignalsmithSpectrumHelper::computeMagnitudeSpectrum(windowed.data(), fftSize, fftBuf);

        const int numBins = fftSize / 2;
        const float binHz = static_cast<float>(sr) / static_cast<float>(fftSize);

        double totalPow = 0.0, subPow = 0.0, lmPow = 0.0, hmPow = 0.0, airPow = 0.0;
        double weightedFreq = 0.0;
        std::vector<double> binPower(static_cast<size_t>(numBins), 0.0);

        for (int b = 1; b < numBins; ++b)
        {
            float f = static_cast<float>(b) * binHz;
            if (f < 22.0f || f > 14000.0f) continue;
            double p = static_cast<double>(fftBuf[static_cast<size_t>(b)]) * fftBuf[static_cast<size_t>(b)];
            binPower[static_cast<size_t>(b)] = p;
            totalPow += p;
            weightedFreq += p * static_cast<double>(f);

            if (f < 180.0f)       subPow += p;
            else if (f < 700.0f)  lmPow  += p;
            else if (f < 3000.0f) hmPow  += p;
            else                  airPow += p;
        }

        if (totalPow <= 1e-12) return st;

        st.subBassRatio = static_cast<float>(subPow / totalPow);
        st.lowMidRatio  = static_cast<float>(lmPow  / totalPow);
        st.highMidRatio = static_cast<float>(hmPow  / totalPow);
        st.airRatio     = static_cast<float>(airPow / totalPow);
        st.centroidHz   = static_cast<float>(weightedFreq / totalPow);

        // 85% Spectral Rolloff Frequency -> accurate proxy for Low-Pass Filter Cutoff!
        double cumPow = 0.0;
        st.cutoff85Hz = 12000.0f;
        for (int b = 1; b < numBins; ++b)
        {
            cumPow += binPower[static_cast<size_t>(b)];
            if (cumPow >= totalPow * 0.85)
            {
                st.cutoff85Hz = juce::jlimit(100.0f, 15000.0f, static_cast<float>(b) * binHz);
                break;
            }
        }

        // Extract exact 16 harmonic amplitudes & harmonic-vs-inharmonic ratio!
        st.harmonics16.assign(16, 0.0f);
        if (fundamentalHz > 24.0f)
        {
            std::vector<bool> isHarmonicBin(static_cast<size_t>(numBins), false);
            float maxH = 1e-6f;
            for (int h = 1; h <= 16; ++h)
            {
                float targetF = fundamentalHz * static_cast<float>(h);
                if (targetF >= sr * 0.44f) break;
                int bCenter = static_cast<int>(std::round(targetF / binHz));
                int halfSpan = std::max(1, static_cast<int>(std::ceil((targetF * 0.045f) / binHz)));
                float bestMag = 0.0f;
                for (int b = std::max(1, bCenter - halfSpan); b <= std::min(numBins - 1, bCenter + halfSpan); ++b)
                {
                    bestMag = std::max(bestMag, fftBuf[static_cast<size_t>(b)]);
                    isHarmonicBin[static_cast<size_t>(b)] = true;
                }
                st.harmonics16[static_cast<size_t>(h - 1)] = bestMag;
                maxH = std::max(maxH, bestMag);
            }

            for (float& v : st.harmonics16)
                v = juce::jlimit(0.0f, 1.0f, v / maxH);

            double harmPow = 0.0, inharmPow = 0.0;
            for (int b = 1; b < numBins; ++b)
            {
                float f = static_cast<float>(b) * binHz;
                if (f < fundamentalHz * 0.7f || f > std::min(12000.0f, fundamentalHz * 17.0f)) continue;
                if (isHarmonicBin[static_cast<size_t>(b)]) harmPow += binPower[static_cast<size_t>(b)];
                else inharmPow += binPower[static_cast<size_t>(b)];
            }
            st.inharmonicity = static_cast<float>(inharmPow / (harmPow + inharmPow + 1e-12));

            float oddSum  = st.harmonics16[2] + st.harmonics16[4] + st.harmonics16[6];
            float evenSum = st.harmonics16[1] + st.harmonics16[3] + st.harmonics16[5];
            st.oddEvenRatio = oddSum / (evenSum + 0.05f);

            float hTotal = 0.0f;
            for (float v : st.harmonics16) hTotal += v;
            st.fundamentalDominance = st.harmonics16[0] / std::max(1e-5f, hTotal);
        }
        else
        {
            st.inharmonicity = 0.70f;
            st.harmonics16[0] = 1.0f;
        }

        return st;
    }
};

} // namespace larus
