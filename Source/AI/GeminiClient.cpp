#include "GeminiClient.h"
#include "../DSP/Parameters.h"
#include "../DSP/LarusSynthEngine.h"
#include "../Presets/FactoryPresets.h"
#include <juce_audio_formats/juce_audio_formats.h>
#include <algorithm>
#include <regex>

#if JUCE_WINDOWS
  #ifndef NOMINMAX
    #define NOMINMAX
  #endif
  #include <windows.h>
  #include <winhttp.h>
#endif

namespace larus
{

GeminiClient::GeminiClient()
{
    loadConfig();
}

GeminiClient::~GeminiClient()
{
    alive.store(false);
    threadPool.removeAllJobs(true, 3000);
}

void GeminiClient::setApiKey(const juce::String& key)
{
    const juce::ScopedLock sl(lock);
    apiKey = key.trim();
}

juce::String GeminiClient::getApiKey() const
{
    const juce::ScopedLock sl(lock);
    return apiKey;
}

void GeminiClient::setSelectedModel(const juce::String& modelId)
{
    const juce::ScopedLock sl(lock);
    selectedModel = modelId.trim();
}

juce::String GeminiClient::getSelectedModel() const
{
    const juce::ScopedLock sl(lock);
    return selectedModel;
}

std::vector<GeminiModelInfo> GeminiClient::getAvailableModels() const
{
    const juce::ScopedLock sl(lock);
    return models;
}

juce::File GeminiClient::getConfigFile()
{
    auto dir = juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory).getChildFile("Larus");
    dir.createDirectory();
    return dir.getChildFile("config.json");
}

void GeminiClient::saveConfig() const
{
    const juce::ScopedLock sl(lock);
    auto* obj = new juce::DynamicObject();
    obj->setProperty("geminiApiKey", apiKey);
    obj->setProperty("selectedModel", selectedModel);
    auto file = getConfigFile();
    file.replaceWithText(juce::JSON::toString(juce::var(obj), true));
}

void GeminiClient::loadConfig()
{
    auto file = getConfigFile();
    if (!file.existsAsFile()) return;
    auto parsed = juce::JSON::parse(file.loadFileAsString());
    if (parsed.isObject())
    {
        const juce::ScopedLock sl(lock);
        apiKey = parsed.getProperty("geminiApiKey", "").toString().trim();
        selectedModel = parsed.getProperty("selectedModel", "").toString().trim();
    }
}

HttpResponse GeminiClient::httpRequest(const juce::String& method,
                                       const juce::String& host,
                                       const juce::String& path,
                                       const juce::String& apiKey,
                                       const juce::String& jsonBody,
                                       int timeoutMs)
{
    HttpResponse res;

#if JUCE_WINDOWS
    HINTERNET hSession = WinHttpOpen(L"LarusSynth/1.0",
                                     WINHTTP_ACCESS_TYPE_DEFAULT_PROXY,
                                     WINHTTP_NO_PROXY_NAME,
                                     WINHTTP_NO_PROXY_BYPASS, 0);
    if (!hSession)
    {
        res.networkError = "WinHttpOpen failed";
        return res;
    }

    WinHttpSetTimeouts(hSession, timeoutMs, timeoutMs, timeoutMs, timeoutMs);

    std::wstring wHost = host.toWideCharPointer();
    std::wstring wPath = path.toWideCharPointer();
    std::wstring wMethod = method.toWideCharPointer();

    HINTERNET hConnect = WinHttpConnect(hSession, wHost.c_str(), INTERNET_DEFAULT_HTTPS_PORT, 0);
    if (!hConnect)
    {
        res.networkError = "WinHttpConnect failed";
        WinHttpCloseHandle(hSession);
        return res;
    }

    HINTERNET hRequest = WinHttpOpenRequest(hConnect, wMethod.c_str(), wPath.c_str(),
                                            nullptr, WINHTTP_NO_REFERER,
                                            WINHTTP_DEFAULT_ACCEPT_TYPES,
                                            WINHTTP_FLAG_SECURE);
    if (!hRequest)
    {
        res.networkError = "WinHttpOpenRequest failed";
        WinHttpCloseHandle(hConnect);
        WinHttpCloseHandle(hSession);
        return res;
    }

    std::wstring headers = L"Content-Type: application/json\r\n";
    if (apiKey.isNotEmpty())
        headers += L"x-goog-api-key: " + std::wstring(apiKey.toWideCharPointer()) + L"\r\n";

    std::string utf8Body = jsonBody.toStdString();
    LPVOID bodyPtr = utf8Body.empty() ? WINHTTP_NO_REQUEST_DATA : static_cast<LPVOID>(const_cast<char*>(utf8Body.data()));
    DWORD bodyLen = static_cast<DWORD>(utf8Body.size());

    BOOL sent = WinHttpSendRequest(hRequest,
                                   headers.c_str(), static_cast<DWORD>(headers.size()),
                                   bodyPtr, bodyLen, bodyLen, 0);
    if (!sent)
    {
        DWORD err = GetLastError();
        res.networkError = "HTTP send error (Win32=" + juce::String((int)err) + ")";
        WinHttpCloseHandle(hRequest);
        WinHttpCloseHandle(hConnect);
        WinHttpCloseHandle(hSession);
        return res;
    }

    if (!WinHttpReceiveResponse(hRequest, nullptr))
    {
        DWORD err = GetLastError();
        res.networkError = "HTTP timeout/receive error (Win32=" + juce::String((int)err) + ")";
        WinHttpCloseHandle(hRequest);
        WinHttpCloseHandle(hConnect);
        WinHttpCloseHandle(hSession);
        return res;
    }

    DWORD statusCode = 0;
    DWORD statusSize = sizeof(statusCode);
    WinHttpQueryHeaders(hRequest,
                        WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
                        WINHTTP_HEADER_NAME_BY_INDEX,
                        &statusCode, &statusSize, WINHTTP_NO_HEADER_INDEX);
    res.statusCode = static_cast<int>(statusCode);

    std::string responseBytes;
    DWORD available = 0;
    while (WinHttpQueryDataAvailable(hRequest, &available) && available > 0)
    {
        std::vector<char> chunk(available);
        DWORD readCount = 0;
        if (WinHttpReadData(hRequest, chunk.data(), available, &readCount) && readCount > 0)
            responseBytes.append(chunk.data(), readCount);
        else
            break;
    }
    res.body = juce::String::fromUTF8(responseBytes.data(), static_cast<int>(responseBytes.size()));

    WinHttpCloseHandle(hRequest);
    WinHttpCloseHandle(hConnect);
    WinHttpCloseHandle(hSession);
#else
    juce::ignoreUnused(method, host, path, apiKey, jsonBody, timeoutMs);
    res.networkError = "WinHTTP only available on Windows";
#endif

    return res;
}

static bool isExcludedModelId(const juce::String& lowerId)
{
    if (!lowerId.contains("gemini"))
        return true;

    static const char* excludedTokens[] = {
        "embedding", "imagen", "veo", "aqa", "tts", "audio",
        "robotics", "computer-use", "deep-research", "nano-banana",
        "image-generation", "image-preview", "image", "vision",
        "bisociative", "learnlm", "bison", "gecko", "tuning", "thinking-exp-01-21"
    };
    for (const char* tok : excludedTokens)
    {
        if (lowerId.contains(tok))
            return true;
    }
    return false;
}

std::vector<GeminiModelInfo> GeminiClient::parseAndRankModels(const juce::String& jsonResponse)
{
    std::vector<GeminiModelInfo> out;
    juce::var root = juce::JSON::parse(jsonResponse);
    if (!root.isObject())
        return out;

    juce::var modelsArr = root.getProperty("models", juce::var());
    if (!modelsArr.isArray())
        return out;

    std::regex verRegex(R"(gemini-(\d+)(?:\.(\d+))?(?:\.(\d+))?)");

    for (int i = 0; i < modelsArr.size(); ++i)
    {
        juce::var m = modelsArr[i];
        if (!m.isObject()) continue;

        // Must support generateContent
        juce::var methods = m.getProperty("supportedGenerationMethods", juce::var());
        bool supportsGen = false;
        if (methods.isArray())
        {
            for (int k = 0; k < methods.size(); ++k)
            {
                if (methods[k].toString() == "generateContent")
                {
                    supportsGen = true;
                    break;
                }
            }
        }
        if (!supportsGen) continue;

        juce::String fullName = m.getProperty("name", "").toString();
        juce::String id = fullName.startsWith("models/") ? fullName.substring(7) : fullName;
        juce::String lower = id.toLowerCase();

        if (isExcludedModelId(lower))
            continue;

        // Skip legacy 1.0 / 1.5 deprecated models if newer exist, still keep in list at lower priority
        GeminiModelInfo info;
        info.id = id;
        info.displayName = m.getProperty("displayName", id).toString();
        info.isPreview = lower.contains("preview");
        info.isExperimental = lower.contains("exp");
        info.isLatestAlias = lower.endsWith("-latest");

        if (lower.contains("flash-lite") || lower.contains("flash_lite") || lower.contains("fast-lite"))
            info.tier = 0;
        else if (lower.contains("flash"))
            info.tier = 1;
        else if (lower.contains("pro"))
            info.tier = 2;
        else
            info.tier = 3;

        std::string stdLower = lower.toStdString();
        std::smatch match;
        if (std::regex_search(stdLower, match, verRegex))
        {
            info.majorVer = std::stoi(match[1].str());
            if (match[2].matched) info.minorVer = std::stoi(match[2].str());
            if (match[3].matched) info.patchVer = std::stoi(match[3].str());
        }

        // Deduplicate by id
        bool dup = false;
        for (const auto& existing : out)
            if (existing.id == info.id) { dup = true; break; }
        if (!dup)
            out.push_back(info);
    }

    // Sort:
    // 1. Tier ascending: 0 (flash-lite) -> 1 (flash) -> 2 (pro) -> 3 (other)
    // 2. Semantic version descending: (major, minor, patch) - newest version FIRST!
    // 3. For equal version: stable > latest alias > preview > experimental
    // 4. Shorter base name preferred (e.g. "gemini-2.5-flash-lite" over "gemini-2.5-flash-lite-preview-06-17")
    std::sort(out.begin(), out.end(), [](const GeminiModelInfo& a, const GeminiModelInfo& b)
    {
        if (a.tier != b.tier) return a.tier < b.tier;

        auto effMajor = [](const GeminiModelInfo& x) { return (x.majorVer == 0 && x.isLatestAlias) ? 0 : x.majorVer; };
        if (effMajor(a) != effMajor(b)) return effMajor(a) > effMajor(b);
        if (a.minorVer != b.minorVer) return a.minorVer > b.minorVer;
        if (a.patchVer != b.patchVer) return a.patchVer > b.patchVer;

        auto stabilityRank = [](const GeminiModelInfo& x) -> int
        {
            if (!x.isPreview && !x.isExperimental && !x.isLatestAlias) return 0; // GA stable
            if (x.isLatestAlias) return 1;
            if (x.isPreview && !x.isExperimental) return 2;
            return 3; // exp
        };
        int sa = stabilityRank(a), sb = stabilityRank(b);
        if (sa != sb) return sa < sb;

        if (a.id.length() != b.id.length()) return a.id.length() < b.id.length();
        return a.id > b.id;
    });

    return out;
}

juce::String GeminiClient::pickDefaultFlashLiteModel(const std::vector<GeminiModelInfo>& rankedModels)
{
    if (rankedModels.empty())
        return {};
    // Ranked list already places newest flash-lite (tier 0) first!
    return rankedModels.front().id;
}

std::vector<juce::String> GeminiClient::buildFallbackOrder(const std::vector<GeminiModelInfo>& rankedModels,
                                                           const juce::String& preferredModel)
{
    std::vector<juce::String> order;
    if (preferredModel.isNotEmpty())
        order.push_back(preferredModel);

    for (const auto& m : rankedModels)
    {
        if (std::find(order.begin(), order.end(), m.id) == order.end())
            order.push_back(m.id);
    }

    // Safety hardcoded fallback chain if user hasn't fetched models yet
    if (order.empty())
    {
        order = {
            "gemini-2.5-flash-lite",
            "gemini-2.5-flash",
            "gemini-2.0-flash-lite",
            "gemini-2.0-flash"
        };
    }
    return order;
}

bool GeminiClient::isOverloadOrFallbackError(int httpStatus,
                                             const juce::String& responseBody,
                                             const juce::String& networkError)
{
    // Hard auth failure: do NOT keep retrying other models with an invalid key
    if (httpStatus == 401 || httpStatus == 403)
    {
        juce::String low = responseBody.toLowerCase();
        if (low.contains("api_key_invalid") || low.contains("invalid api key") || low.contains("permission_denied"))
            return false;
    }

    // Heavy load / rate limit / server overloaded / timeout / model unavailable -> FALLBACK!
    if (httpStatus == 0 || httpStatus == 429 || httpStatus == 500 ||
        httpStatus == 502 || httpStatus == 503 || httpStatus == 504 || httpStatus == 404)
        return true;

    juce::String low = (responseBody + " " + networkError).toLowerCase();
    static const char* overloadHints[] = {
        "overloaded", "resource_exhausted", "unavailable", "rate limit",
        "quota", "high demand", "capacity", "too many requests",
        "try again", "deadline_exceeded", "timeout", "temporarily"
    };
    for (const char* hint : overloadHints)
    {
        if (low.contains(hint))
            return true;
    }
    return false;
}

juce::String GeminiClient::extractJsonFromText(const juce::String& text)
{
    juce::String trimmed = text.trim();
    // Strip markdown code fences if present
    if (trimmed.startsWith("```"))
    {
        int nl = trimmed.indexOfChar('\n');
        if (nl >= 0) trimmed = trimmed.substring(nl + 1);
        int endFence = trimmed.lastIndexOf("```");
        if (endFence >= 0) trimmed = trimmed.substring(0, endFence);
        trimmed = trimmed.trim();
    }
    int firstBrace = trimmed.indexOfChar('{');
    int lastBrace  = trimmed.lastIndexOfChar('}');
    if (firstBrace >= 0 && lastBrace > firstBrace)
        return trimmed.substring(firstBrace, lastBrace + 1);
    return trimmed;
}

juce::String GeminiClient::buildSystemPrompt()
{
    juce::String p = R"LARUS_P1(You are LARUS AI Principal Sound Designer — a boutique commercial synthesizer sound designer (at the level of Serum, Diva, Prophet-6, Omnisphere, Arturia V-Collection & Splice flagship preset packs).
Users may write in English, Turkish, or any language. Translate their EXACT artistic, genre, and emotional vision 1-to-1 into a RICH, ALIVE, RECORD-READY, COMMERCIAL-GRADE Larus patch!

NEVER make lazy, generic, flat 1-oscillator presets ("Analog Saw + static LP + generic Reverb")!
Every parameter you omit resets to clean neutral defaults (omitted modules are OFF), so ALWAYS explicitly program every oscillator, filter, envelope, LFO, modulation route, and FX pedal that creates your signature sound.

Return ONLY valid JSON following this EXACT key order (ALWAYS architect the sound in 'soundDesignPlan' and choose the SINGLE BEST 'synth_model' from 0..29 BEFORE choosing parameter numbers):
{
  "soundDesignPlan": "2 concise sentences: FIRST explain WHICH of the 18 Larus Lab synthesizers (0..17) best matches the sound, THEN design a pro multi-layer architecture (Osc A+B, Filter 1+2, ENV/LFO motion, velocity, curated FX).",
  "synth_model": 0,
  "name": "Evocative boutique preset name (2-4 words)",
  "description": "Short user-facing sound note in the SAME language as the user's prompt",
  "lyrics": "optional lyrics string when synth_model=11 (Model V Sing/Speak mode, supports TR/EN/ES/FI!)",
  "lang": 0,
  "creature_idx": 0,
  "beat_preset": 0,
  "macroNames": ["TONE", "BITE", "MOTION", "SPACE"],
  "params": { "synth_model": 0, ...parameter_id: numeric_value... },
  "customHarmonicsAStart": [optional 8-32 floats in -1..1 -> sets osca_engine=1 & osca_wt=8 (AI Custom A)],
  "customHarmonicsAEnd":   [optional 8-32 floats in -1..1 -> morph end for AI Custom A],
  "customHarmonicsBStart": [optional 8-32 floats in -1..1 -> enables oscb_on=1, oscb_engine=1 & oscb_wt=9],
  "customHarmonicsBEnd":   [optional 8-32 floats in -1..1 -> morph end for AI Custom B],
  "customLfo1": [optional 4-32 floats in 0..1 -> draws bespoke MSEG shape & sets lfo1_shape=8],
  "customLfo2": [optional 4-32 floats in 0..1 -> draws bespoke MSEG shape & sets lfo2_shape=8],
  "customLfo3": [optional 4-32 floats in 0..1 -> draws bespoke MSEG shape & sets lfo3_shape=8]
}

=== 1. AUTOMATIC SYNTHESIZER SELECTION (synth_model: 0..29) — LIKE ARTURIA ANALOG LAB! ===
Larus houses 30 distinct studio instruments! IGNORE whichever synth the user currently has open — ALWAYS actively choose the single best "synth_model" (put it BOTH at JSON root AND inside "params") that authentically matches the user's requested sound (the hardware UI will automatically transform on the studio desk to that instrument!):
- 0 = Larus Default (Flagship 6-Engine Hybrid: BEST FOR modern Serum EDM, Dubstep, Future Bass, Physical Acoustic Guitar/Harp/Baglama/Kalimba, Additive Organ/Flute, Granular Ambient, Hyperpop, Neuro Cross-FM!)
- 1 = Oracle V (5-Voice Warm Analog Poly: BEST FOR Prophet-5 warm brass, vintage poly keys, sync leads, dreamy 70s/80s analog pads!)
- 2 = Helios 8 (8-Voice Japanese Dual-VCO Poly: BEST FOR Jupiter-8 lush stereo synthwave strings, glossy 80s pop leads, cross-mod poly stabs!)
- 3 = Solstice 80 (Expressive Ribbon Poly Console: BEST FOR Yamaha CS-80 Blade Runner Vangelis cinematic brass swells, emotional poly-aftertouch film pads!)
- 4 = Aurelia 106 (6-Voice DCO + BBD Chorus Poly: BEST FOR Roland Juno-60/106 chorus pads, warm 80s synthwave chords, dreamy lo-fi keys, clean DCO sub-bass!)
- 5 = Titan Xa (8-Voice Wide-Pan Analog Poly: BEST FOR Oberheim OB-Xa Van Halen stadium brass, ultra-wide lush stereo poly pads!)
- 6 = Monolith D (3-Osc 24dB Ladder Monosynth: BEST FOR Minimoog Model D fat sub/analog bass, singing glide funk/prog leads!)
- 7 = Patchwerk 2600 (Semi-Modular 3-VCO Console: BEST FOR ARP 2600 punchy electro bass, sci-fi ring-mod leads, modular FX & experimental mono!)
- 8 = Viper 20 (Dual-Peak Screaming Semi-Modular: BEST FOR Korg MS-20 aggressive gritty techno/industrial bass, screaming HPF+LPF resonant leads!)
- 9 = Acidline 303 (18dB Diode-Ladder Acid Machine: BEST FOR Roland TB-303 squelchy acid house/techno basslines & 16-step acid sequences!)
- 10 = Pulse 101 (Snappy Sub-Divider Monosynth: BEST FOR Roland SH-101 electro/rave mono bass, tight sub-octave plucks, classic acid/techno leads!)
- 11 = Model V (CHIMERA Physical-Modeling Airway Vocal, Singing, Speaking, Beatbox & Creature Synth! BEST FOR human singing voice, choir, vocal pad, speaking/TTS, beatbox, whisper, opera, throat/formant voice, lyrics singing [Turkish/English/Spanish/Finnish], songbird/seal/alligator/elephant/cat/whale vocalizations!
   * Root JSON fields for Model V: "lyrics" (custom phrase to sing/speak in user's language!), "lang" (0=Turkish, 1=English, 2=Spanish, 3=Finnish), "creature_idx" (0=Songbird, 1=Seal, 2=Alligator, 3=Elephant, 4=Cat, 5=SpermWhale), "beat_preset" (0..6 beatbox groove).
   * Exact APVTS params for Model V: osca_wt (0=Play Anatomy, 1=Sing Lyrics, 2=Speak TTS, 3=Beatbox, 4=Creatures), oscb_wt (0=Male, 1=Female, 2=Child), oscb_on (1=Voiced, 0=Whisper), osca_wt_pos (TongueX 0..1: 0.15=OO/UH back, 0.50=AH mid, 0.85=EE front), osca_warp_amt (TongueY 0..1: high=EE/OO, low=AH), osca_detune (JawOpen 0..1: 0.2=closed, 0.8=wide open AH), osca_blend (LipRound 0..1: 0.1=spread EE, 0.85=rounded OO), oscb_wt_pos (Vocal Fold Tension 0..1), oscb_warp_amt (Breathiness 0..1), oscb_detune (Singer's Formant Ring/Brightness 0..1), oscb_blend (Nasality/Velum 0..1), flt_res (Larynx Height 0..1), flt_drive (Roughness/Vocal Fry 0..1), lfo1_rate (Vibrato Hz 3..8), mod1_amt (Vibrato Depth 0..1), glide_time (Portamento 0..0.4); pair with fx_chorus_on, fx_reverb_on, fx_shimmer_on!)
- 12 = Nomad II (ARP Odyssey Mk3 Duophonic Analog Lead & S&H Synth! BEST FOR 70s/80s funk/prog duophonic leads, aggressive hard-sync screaming leads, ring-mod sci-fi leads, Sample & Hold bubbling modular FX, punchy dual-VCO analog bass with HPF + 4075/4023 LPF!
   * Exact APVTS params for Nomad II: poly_mode (0=Duophonic 2-voice, 1=Mono, 2=Legato), osca_oct (-2..2), osca_wt_pos (VCO1 Wave: 0.66=Saw, 0.96=Pulse), oscb_semi (-12..12), oscb_fine (-100..100), oscb_wt_pos (VCO2 Wave), osca_warp_mode (1=VCO2 Hard Sync, 5=Ring Mod/Cross-FM), osca_warp_amt (Sync/Ring Mod depth 0..1), lfo1_shape=5 (S&H), lfo1_rate (S&H Clock 0.5..18 Hz), mod2_src=4 & mod2_dst=11 & mod2_amt (S&H -> VCF sweep!), osca_level, oscb_level, noise_on/noise_level, flt2_on=1 & flt2_mode=2 & flt2_cutoff (Odyssey HPF 20..2000 Hz), flt_mode (1=4075 24dB Ladder, 0=4023 12dB), flt_cutoff, flt_res, flt_drive, mod1_src=2 & mod1_dst=11 & mod1_amt (ENV2 -> VCF), env1_* (ADSR), env2_* (AR/Filter EG), vintage_drift (0.20..0.38)!)
- 13 = Vektor 7 (Yamaha DX7 6-Operator Phase-Modulation FM Synthesizer! BEST FOR iconic 1980s DX7 E.Piano 1 / Rhodes tines, FM Tubular Bells, Crystal Chimes, Solid/Lately FM Slap Bass, 80s FM Brass, Marimba/Vibraphone, Glassy FM Pads, Hammond-style 6-Op Organs, metallic percussion!
   * Exact APVTS params for Vektor 7 (DEDICATED 6-OPERATOR FM DSP ENGINE!):
     - osca_wt (0..7 = 8 Classic DX7 Algorithms): 0=DX7#1 (Brass/Lead 2-stack), 1=DX7#5 (3x2 E.Piano 1 Classic Tine!), 2=DX7#16 (Y-Branch Solid/Lately Slap Bass & Marimba), 3=DX7#7 (Tubular Bells & Metallic Chimes), 4=DX7#19 (1->2 FM Brass/Strings), 5=DX7#22 (1->3 Lush FM Pad/Strings), 6=DX7#3 (Dual 3-Op Hammond/Reed Organ), 7=DX7#32 (6-Op Additive Sine/Organ)
     - osca_wt_pos (0..1 = Modulator Ratio Coarse mapped to {0.5, 1, 2, 3, 4, 5, 7, 14}: 0.05=0.5x sub, 0.18=1x warm, 0.32=2x bass/brass, 0.46=3x clarinet/wood, 0.60=4x bright, 0.74=5x chime, 0.88=7x glassy, 0.96=14x bell!)
     - oscb_wt_pos (0..1 = Tine / Carrier 2 Ratio mapped to {0.5, 1, 2, 3, 4, 5, 7, 14}: 0.96=14:1 iconic DX7 E.Piano 1 crystal tine!, 0.74=5:1 bell, 0.18=1:1 thick!)
     - osca_warp_amt (0..1 = FM Index / Brilliance: 0.25=soft warm, 0.55=classic EP1/brass, 0.85=bright slap bass/tubular bell!)
     - flt_drive (0..1 = Op 6 YM21280 2-Sample Averaged Self-Feedback: 0.15=subtle warmth, 0.42=brass/slap bite, 0.70=gritty metallic!)
     - osca_blend (0..1 = Tine / Bell Harmonic Balance vs warm body carrier)
     - oscb_warp_amt (0..1 = Inharmonic Bell Shift: 0.0=pure harmonic EP/bass/brass, 0.45..0.95=inharmonic tubular bell/gong!)
     - osca_detune (0..1 = Stereo Operator Detune width)
     - mod2_amt (0..1 = Velocity -> FM Index expression: 0.55..0.85 for expressive EP1!)
     - env2_attack/decay/sustain/release (Modulator & Tine EG: fast 0.002s attack + 0.35..0.9s decay for EP1/Slap Bass/Bells; slower 0.12s attack for FM Brass!)
     - env1_attack/decay/sustain/release (Carrier Amp ADSR), flt_cutoff (DAC Output Tone 2000..18000 Hz), fx_chorus_on (80s DX7 Chorus!), fx_reverb_on, fx_shimmer_on!)
- 14 = Clavier II (Synclavier II 24-Harmonic Additive + FM 4-Partial Timbre Workstation! BEST FOR iconic 1980s Hollywood digital synthesis: Beat It metallic gong, shimmering crystalline glass harp, 24-harmonic additive+FM brass, hollow digital flute, cathedral additive pipe organ, ghostly digital choir, glossy 80s cinema strings & custom 24-harmonic timbres!
   * Exact APVTS params for Clavier II (DEDICATED 24-HARMONIC ADDITIVE + FM 4-PARTIAL ENGINE!):
     - osca_wt (0..7 = 8 24-Harmonic Additive Timbre Banks): 0=BeatIt Metallic Gong, 1=Glass Harp, 2=Synclavier 80s Poly Brass, 3=Hollow Digital Flute, 4=Cathedral Pipe Organ, 5=Digital Vocal Choir, 6=Silk Hollywood Strings, 7=AI Custom 24-Harmonics (directly uses customHarmonicsAStart[24] -> customHarmonicsAEnd[24]!)
     - osca_wt_pos (0..1 = 24-Harmonic Brightness / Timbre Frame Morph)
     - osca_warp_amt (0..1 = FM Index modulating the 24-harmonic additive carrier!)
     - oscb_wt_pos (0..1 = NED FM Ratio across {0.50, 1.00, 1.414, 2.00, 2.756, 3.142, 5.00, 7.00}: 0.15=1.00 harmonic brass/organ, 0.30=1.414 Beat It gong, 0.58=2.756 glassy bell/harp, 0.72=3.142 cinematic metallic!)
     - oscb_warp_amt (0..1 = FM Fine / Inharmonic Shimmer Shift)
     - osca_detune (0..1 = 4-Partial Stereo Detune Spread)
     - osca_blend (0..1 = Partial 3-4 Upper Layer Mix)
     - oscb_semi (-12..12 = Partial 3-4 Pitch Offset: 0 thick, +7 fifth, +12 octave shimmer!)
     - flt_drive (0..1 = Silky Synclavier Console Air Sheen & Warmth — zero bitcrush noise!)
     - env2_attack/decay/sustain/release (Harmonic Envelope HE: dynamically sweeps BOTH FM Index AND 24-harmonic brightness!)
     - env1_attack/decay/sustain/release (Volume Envelope VE), flt_cutoff (Output DAC Tone), mod2_amt (Velocity -> Harmonic/FM Expression), fx_chorus_on, fx_reverb_on, fx_shimmer_on!)
)LARUS_P1";

    p += R"LARUS_P1A(- 15 = Hexa 6 (Korg Polysix 1981 6-Voice SSM2044 Analog Poly + MN3004 3-Phase BBD Ensemble Synth! BEST FOR lush 1980s swirling BBD ensemble strings, creamy watery SSM2044 analog pads, thick unison fat bass with -1/-2 octave square sub, chord-memory house/italo/synthwave stabs, liquid 6-stage analog phaser keys & dreamy analog arpeggios!
   * Exact APVTS params for Hexa 6 (DEDICATED SSM2044 4-POLE OTA FILTER + MN3004 3-PHASE BBD ENSEMBLE ENGINE!):
     - osca_oct (-2..2: 16'/8'/4'), osca_wt_pos (0.0..0.45=Rich Sawtooth, 0.45..0.80=Variable Pulse, 0.80..1.0=PWM), osca_warp_amt (0..1=Dedicated PWM Depth), lfo2_rate (0.05..10 Hz=Dedicated PWM Speed), sub_on (0/1), sub_oct (-1 or -2 octave Square Sub!), sub_level (0..0.60)
     - flt_cutoff (28..18500 Hz SSM2044), flt_res (0..0.90 creamy watery bass-preserving SSM2044 resonance!), flt_drive (0..0.65 +/-5V OTA warmth), flt_keytrack (0..1), mod1_src=2 & mod1_dst=11 & mod1_amt (-1..+1 bipolar EG -> VCF)
     - env1_attack/decay/sustain/release (SSM2056 Amp ADSR), env2_* (SSM2056 Filter EG), lfo1_rate (MG Freq), mod2_src=4 & mod2_dst=3 or 11 & mod2_amt (MG Depth)
     - oscb_wt (0=BBD FX OFF, 1=MN3004 BBD CHORUS, 2=6-STAGE LIQUID PHASER, 3=3-PHASE 0/120/240 BBD ENSEMBLE!), oscb_wt_pos (0..1=BBD FX Speed/Intensity), oscb_blend (0..1=BBD FX Depth/Mix)
     - poly_mode (0=6-Voice Poly, 1=Fat Analog Unison Mono!), chord_mode (0=Off, 2..6=Polysix Chord Memory!), arp_on (0/1=Built-in Polysix Arpeggiator!), vintage_drift (0.18..0.40), fx_reverb_on/mix!)
- 16 = Page IIx (Fairlight CMI Series IIx 1983 8-Voice 3D Green-CRT Digital Sampling & 32-Harmonic Time-Spectral Workstation! BEST FOR iconic 1980s Fairlight ARR1 breath-choir "aah" (Kate Bush / Tears for Fears), ORCH5 Stravinsky orchestra hit (Art of Noise / Michael Jackson), SARARR haunting lo-fi loop strings, Peter Gabriel shakuhachi/breath flute, bowed cello, glassy 8-bit CRT chimes, retro 8-bit/24kHz digital samples smoothed by the analog SSM2045 filter!
   * Exact APVTS params for Page IIx (DEDICATED 32-HARMONIC TIME-SPECTRAL + VARIABLE-RATE 8-BIT + SSM2045 ENGINE!):
     - osca_wt (0..7 = 8 Fairlight 8" Floppy Disk Voices): 0=ARR1.VC (Iconic Breath-Choir), 1=ORCH5.VC (Orchestra Hit), 2=SARARR.VC (Haunting Loop Strings), 3=FLUTE.VC (Breath/Shakuhachi Flute), 4=CELLO.VC (Bowed Cello), 5=GLASS.VC (Crystal Bell), 6=BRASS.VC (80s Pop Brass), 7=AI32H.VC (Custom 32-Harmonic Light-Pen/AI Timbre via customHarmonicsAStart[32] -> customHarmonicsAEnd[32]!)
     - osca_wt_pos (0..1 = Page D Time-Spectral Morph / Loop Position), osca_warp_amt (0..1 = Variable Sample Clock: 0.35=14kHz vintage crunch, 0.74=24.5kHz classic CMI IIx, 1.0=36kHz clean!), flt_drive (0..1 = Musical Companded 8-Bit DAC Grit: 0.25..0.55), oscb_wt_pos (0..1 = Expressive Breath / Flute Chiff / Bow Attack!), osca_detune (0..1 = 8-Voice Stereo Spread)
     - flt_cutoff (180..18000 Hz = Analog SSM2045 4-Pole Tracking Filter), flt_res (0..0.85), flt_keytrack (0..1), env1_* (Amp ADSR), env2_* (Time-Spectral Waterfall Sweep Envelope!), fx_chorus_on, fx_reverb_on!)
- 17 = Linear 50 (Roland D-50 1987 Linear Arithmetic [LA] Synthesizer! BEST FOR legendary late-80s glistening bell+pad hybrids [Fantasia I-11], majestic fifth-tuned Soundtrack vocal-pad swells [I-12], Staccato Heaven crystalline glass/ring-mod shimmer [I-13], Pizzagogo woody plucked mallets [I-14], Digital Native Dance rhythmic breath/marimba textures, lush New Age / Enya / Jean-Michel Jarre / Michael Jackson 1987-1991 cinematic digital pads, breathy PCM attacks over warm resonant TVF synth pads, and built-in Stereo Chorus + Hall Reverb + Chase Play!)
   * Exact APVTS params for Linear 50 (DEDICATED LINEAR ARITHMETIC PCM-ATTACK + SYNTH-TVF + RING MOD ENGINE!):
     - osca_wt (0..6 = 7 Classic Roland D-50 LA Structures): 0=S1+S2 (Dual Synth VA), 1=S1+S2+Ring, 2=P1+S2 (ICONIC LA: PCM Attack + TVF Synth Pad — Fantasia/Soundtrack!), 3=P1+S2+Ring (Staccato Heaven crystalline sparkle!), 4=S1+P2+Ring, 5=P1+P2 (Dual PCM — Pizzagogo/Marimba!), 6=P1+P2+Ring!
     - oscb_wt (0..7 = 8 LA PCM Attack/Loop ROM Waveforms): 0=FANTASIA BELL (Sparkling Tine Bell), 1=BREATH VOX (Airy Choir Breath), 2=PIZZAGOGO (Woody Pizzicato Pluck), 3=BOWED GLASS (Crystalline Glass), 4=MARIMBA ATK (Wood Mallet), 5=BRASS BITE (Punchy Horn Transient), 6=PIPE ORGAN (Cathedral Pipe), 7=STEEL PLUCK (Metallic Harp/Guitar)!
     - osca_blend (0..1 = XY Joystick X-Axis Partial Balance: 0.0=Pure PCM/P1, 0.50=Balanced LA Hybrid, 1.0=Pure Synth/P2!), flt_cutoff (20..20000 Hz = XY Joystick Y-Axis 24dB Digital TVF Cutoff — filters ONLY Synth partials so PCM attacks stay crystal-clear!), flt_res (0..0.90 = Digital TVF Resonance)
     - osca_wt_pos (0..1 = PCM Attack Decay / Presence), osca_warp_amt (0..1 = Hardware Ring Modulator Depth for Structures 1,3,4,6), oscb_wt_pos (0..1 = Synth WG Saw <-> Square/PWM), oscb_warp_amt (0..1 = Synth WG PWM Depth), osca_detune (0..1 = Dual-Tone Stereo Detune), oscb_semi (-12..12 = Partial 2 Pitch Offset: +7 for Soundtrack fifths, +12 for octave shimmer!), flt_drive (0..1 = 1987 16-bit DAC Warmth)
     - env1_* (TVA Amp Envelope), env2_* (TVF Filter Sweep Envelope), fx_chorus_on (Built-in D-50 Stereo Chorus), fx_reverb_on (Built-in Digital Hall), fx_delay_on (D-50 CHASE Play echo!)!)
- 18 = Meridian M1 (Korg M1 1988 16-Voice AI Synthesis PCM Music Workstation! BEST FOR legendary late-80s / 90s House Piano 16' stabs [Madonna Vogue / 90s House/Eurodance], iconic Organ 2 percussive house organ bass & chords [Robin S Show Me Love], lush Universe choir+shimmer ambient pad [Program I00], mysterious Lore glassy bell/chiff pad [Program I08], punchy 1988 Slap Bass, airy Andean Pan Flute, warm M1 Strings & Pop Brass, and Burr-Brown PCM54HP 16-bit 32kHz workstation punch!)
   * Exact APVTS params for Meridian M1 (DEDICATED KORG M1 AI SYNTHESIS SINGLE/DOUBLE PCM + 12dB DIGITAL VDF + PCM54HP DAC ENGINE!):
     - osca_wt (0..7 = OSC 1 PCM Multisound ROM): 0=PIANO 16' (Iconic 90s House Piano!), 1=ORGAN 2 (Robin S House Organ Bass/Stab!), 2=UNIVERSE (Ethereal Voice Choir Pad!), 3=LORE BELL (Glassy Bamboo/Bottle Bell!), 4=SLAP BASS (Funky 80s Electric Slap Bass!), 5=PAN FLUTE (Breathy Andean Pan-Pipe!), 6=M1 STRINGS (Orchestral Workstation Strings!), 7=M1 BRASS (Punchy 80s Synth/Pop Brass!)
     - oscb_on (0=Single 16-Voice Mode, 1=Double Dual-Multisound Mode!), oscb_wt (0..7 = OSC 2 PCM Multisound ROM!), osca_blend (0..1 = OSC 1 <-> OSC 2 Mix Balance: 0.0=Pure OSC 1, 0.45..0.55=Lush Double Layer!), oscb_semi (-24..24 = OSC 2 Pitch Offset: +12 octave shimmer for Universe/Strings, 0 unison for Piano/Brass!), oscb_warp_amt (0..1 = OSC 2 Start Delay 0..250 ms for staggered Universe choir swells!)
     - osca_wt_pos (0..1 = PCM Attack Hammer/Key-Click/Chiff Presence: 0.85+ for Piano 16'/Organ 2/Slap Bass!), osca_warp_amt (0..1 = Pitch Attack EG Snap: 0.30..0.46 for Piano hammer / Organ bite / Slap pop!), osca_detune (0..1 = Double-Mode Stereo Detune)
     - flt_cutoff (45..15200 Hz = Authentic 12dB/oct Non-Resonant Korg M1 Digital VDF Cutoff!), flt_res (0..0.85 = VDF Digital Coloration: 0.0=pure flat 1988 M1 VDF, 0.10..0.25=subtle presence!), flt_drive (0..1 = Burr-Brown PCM54HP 16-Bit/32kHz DAC Punch & Midrange Presence: 0.24..0.50!)
     - env1_* (VDA Amp Envelope), env2_* (VDF Filter Envelope via mod1_amt!), fx_chorus_on, fx_reverb_on (M1 Hall!), fx_delay_on!)
- 19 = Virtuoso VL1 (Yamaha VL1 1994 Virtual Acoustic [VA] Physical-Modeling Digital Waveguide Synthesizer! BEST FOR breathtaking expressive acoustic solo instruments — Breathy Tenor Saxophone, Concert Clarinet, Solo Jazz Trumpet, Concert Flute, Japanese Shakuhachi bamboo flute, Stick-Slip Bowed Solo Violin, Warm French Horn, Nylon Acoustic Guitar/Harp, expressive breath-controller solos, throat growl, lip overblow scream, and living acoustic waveguide physics!)
   * Exact APVTS params for Virtuoso VL1 (DEDICATED PHYSICAL WAVEGUIDE + NONLINEAR REED/LIP/JET/BOW + THROAT FORMANT ENGINE!):
     - osca_wt (0..7 = 8 Virtual Acoustic Physical Models): 0=BREATHY TENOR SAX (Conical Single-Reed), 1=CONCERT CLARINET (Cylindrical Odd-Harmonic Single-Reed), 2=SOLO JAZZ TRUMPET (Brass Lip-Reed + Bell Flare), 3=CONCERT FLUTE (Air-Jet Delay + Edge-Tone), 4=SHAKUHACHI (Bamboo Air-Jet + Deep Chiff), 5=SOLO VIOLIN (Stick-Slip Bow Friction + Cremona Spruce Body), 6=FRENCH HORN (Deep Warm Conical Brass), 7=NYLON GUITAR/HARP (Plucked Waveguide + Soundboard)!
     - osca_wt_pos (0.1..1.0 = CS1 Breath Pressure / Bow Velocity), osca_warp_amt (0.05..0.98 = CS2 Embouchure: Reed Stiffness / Lip Tension / Jet Offset / Bow Pressure), oscb_wt_pos (0..1 = Throat Growl 28 Hz flutter!), oscb_warp_amt (0..1 = Breath / Rosin Air Turbulence!), osca_blend (0.05..0.98 = Bore Damping / Brightness), osca_detune (0..1 = Body/Bore Size: 0.5=neutral, >0.5=larger deeper body, <0.5=smaller brighter!)
     - flt_cutoff (400..8500 Hz = Throat / Body Formant Center!), flt_res (0..0.75 = Formant Resonance Q!), flt_drive (0..1 = Scream / Overblow Nonlinearity!), poly_mode (2=Expressive Solo Legato with glide_time 0.03..0.08, 0=Polyphonic for Strings/Horn/Harp!), fx_reverb_on (Studio Hall!)!)
)LARUS_P1A";

    p += R"LARUS_P1A2(
- 20 = Colossus 55 (1973 Moog System 55 Giant Two-Tier American Walnut Modular Synthesizer! BEST FOR monumental Keith Emerson modular leads/brass, Wendy Carlos Switched-On Bach / Clockwork Orange 914 Fixed Filter Bank strings/cello, Tangerine Dream / Klaus Schulze Berlin-School 960 Sequential Controller 8-step analog sequences, massive CP3A discrete-transistor overdriven modular basses, 904A/904B/904C series-bandpass & notch modular sweeps, and VCO3 audio-rate modular FM!)
   * Exact APVTS params for Colossus 55 (DEDICATED 921A/B TRIPLE-VCO + CP3A ASYMMETRICAL MIXER + 2x-OS 904A/B/C COUPLER + 914 12-BAND FIXED FILTER BANK + 960 SEQUENCER ENGINE!):
     - osca_wt (0..3 = 921B Triple VCO Waveform Combo): 0=3x SAW, 1=SAW+SQ+SUB, 2=PULSE+TRI+SAW, 3=HOLLOW TRI/SINE
     - osca_wt_pos (0..1 = 921B Pulse Width / Symmetry), osca_warp_amt (0..1 = 921A Clamping Hard-Sync Bite!), osca_detune (0..1 = 3-VCO Analog Detune), oscb_semi (-24..24 = VCO2 Interval, e.g. 0 or +7 fifth!), oscb_level (0..1 = VCO2 Mixer Level), sub_level (0..1 = VCO3 Sub Level), oscb_warp_amt (0..1 = VCO3 -> VCO1/904A Audio-Rate Modular FM!)
     - flt_drive (0..1 = CP3A Discrete Transistor Mixer Asymmetrical Overdrive: 0.35..0.75 = legendary thick Moog CP3A warmth!), flt_cutoff (28..18500 Hz = 904A 24dB Ladder LPF), flt_res (0..0.94 = 904A Regeneration), flt_fat (0..1 = 904A Low-End Comp), flt_mode (0..3 = 904C Filter Coupler: 0=904A LP, 1=904C Series BP, 2=904C Parallel Notch, 3=904B HP), flt2_cutoff (24..14000 Hz = 904B 24dB HPF!)
     - oscb_wt (0..7 = 914 12-Band Fixed Filter Bank 125Hz..5.6kHz Voicing: 0=Bypass, 1=Carlos Cello, 2=Berlin Pulse, 3=Vocal Formant, 4=Emerson Brass, 5=Hollow Wood, 6=Cosmic Shimmer, 7=Deep Sub Wall!), osca_blend (0..1 = 914 Fixed Filter Bank Mix!), oscb_wt_pos (0..1 = 914 Spectral Tilt 125Hz<->5.6kHz!)
     - arp_on (0/1 = 960 Sequential Controller RUN with live Row-B 904A filter CV modulation!), poly_mode (1=Mono Modular, 0=6-Voice Polyphonic Modular!), fx_delay_on (Berlin Tape Echo!), fx_reverb_on!)
- 21 = Cobalt 2.2 (1982 PPG Wave 2.2 German Cobalt-Blue Hybrid 8-Bit 64-Wave Wavetable + Analog SSM2044 24dB LPF Synthesizer! BEST FOR icy-warm 80s hybrid wavetable sweeps, frosted metallic PPG glass choirs, Tears for Fears / Trevor Horn / Depeche Mode / Ultravox / Thomas Dolby 8-bit digital bells & strings, stepped wavetable pads, metallic clavinet/slap bass, and gritty digital waveforms melted through a creamy analog SSM2044 filter!)
   * Exact APVTS params for Cobalt 2.2 (DEDICATED DUAL 8-BIT 64-WAVE WAVETABLE + STEPPED QUANTIZER + TRUE STEREO 2x-OS SSM2044 24dB ANALOG LPF!):
     - osca_wt (0..7 = 8 PPG Wave 2.2 Wavetables): 0=RES SWEEP (sweeping digital resonant peak), 1=GLASS CHOIR (iconic frosted PPG choir), 2=METALLIC BELL (8-bit German steel chime), 3=ANALOG BRASS, 4=PPG STRINGS (80s synth-pop hybrid strings), 5=DIGITAL ORGAN, 6=SLAP / CLAV, 7=FORMANT VOX (Ooh->Aah->Eeh)!
     - osca_wt_pos (0..1 = Starting Wave 00..63), osca_warp_amt (0..1 = Waves Env [ENV2 -> Wavetable Scan Depth!]), osca_blend (0..1 = LFO -> Wavetable Sweep Depth!), oscb_warp_amt (0..1 = TRUE PPG 8-Bit Stepped Quantization & Digital Sparkle: 0.45..0.75 = unmistakable PPG grit!), osca_detune (0..1 = Dual-Osc Stereo Detune), oscb_semi (-24..24 = OSC B Interval: +12 octave shimmer or 0 unison), oscb_level (0..1), sub_level (0..1)!
     - flt_cutoff (28..17800 Hz = Analog SSM2044 24dB Lowpass!), flt_res (0..0.92 = SSM2044 Emphasis!), flt_drive (0..1 = Warm SSM2044 Analog OTA Drive!), flt_keytrack (0..1 = KF Keyfollow!), env1_* (VCA Env), env2_* (VCF + Waves Env!), fx_chorus_on, fx_reverb_on, fx_delay_on!)
- 22 = Phase Z1 (1984 Casio CZ-101 Japanese Phase Distortion Digital Synthesizer! BEST FOR iconic 80s Phase Distortion brass ensembles, crystalline CZ electric pianos, shimmering Ring-Modulated Fairy Tale glass bells & chimes, punchy resonant electro/house CZ slap & acid basses without an analog filter, lo-fi digital noise percussion/breath, and quirky retro 1984 Japanese digital synth-pop!)
   * Exact APVTS params for Phase Z1 (DEDICATED NEC uPD933G 8-WAVEFORM PHASE DISTORTION + DUAL-WAVE ALTERNATION + 4-MODE DUAL LINE + RING/NOISE MOD + 14-BIT DAC!):
     - osca_wt (0..7 = DCO 1 Wave 1) & oscb_wt (0..7 = DCO 2 / Alternating Wave 2): 0=SAW, 1=SQR, 2=PLS (Pulse), 3=DBL (Double Sine), 4=S-P (Saw-Pulse), 5=RS1 (Resonance I Saw Window), 6=RS2 (Resonance II Tri Window), 7=RS3 (Resonance III Trapezoid Window)!
     - osca_wt_pos (0..1 = DCW 1 Base Phase Distortion Depth: 0=pure sine, 1=max harmonic edge/resonant sweep!), osca_warp_amt (0..1 = DCW Envelope Amount [ENV2 -> PD brightness!]), oscb_wt_pos (0..1 = DCW 2 Depth), flt_keytrack (0..1 = CZ DCW Key Follow!), osca_blend (0..1 = DCO Pitch Transient Envelope [ENV3]!)
     - flt_mode (0..3 = CZ LINE SELECT): 0=LINE 1 (solo 8-voice), 1=LINE 1+1' (detuned dual-line ensemble thickness!), 2=LINE 1+2' (dual independent lines!), 3=LINE 2!
     - osca_detune (0..1 = Line 1'/Line 2 Detune 0..32 cents), oscb_semi (-24..24 = Line 2 Interval: e.g. +12 octave, +19 bell fifth, -12 sub!), oscb_level (0..1 = Line 2 Level)
     - flt2_on (0/1 = Authentic CZ-101 RING MODULATION for metallic Fairy Tale bells/chimes!), noise_on (0/1) + noise_level (0..1 = Clocked Digital LFSR NOISE MODULATION!), flt_drive (0..1 = NEC uPD933 14-bit DAC sheen!), lfo1_shape (0=Tri, 1=SawUp, 2=SawDown, 3=Sqr), lfo1_rate & mod1_amt (CZ Vibrato!), env1_* (DCA Env), env2_* (DCW Env), env3_* (DCO Pitch Env), poly_mode (0=Poly, 1=SOLO Mono), glide_time (Portamento), fx_chorus_on, fx_reverb_on, fx_delay_on!)
- 23 = Hyper Twin (Modern Flagship UDO Super Gemini 20-Voice Dual-Layer Binaural FPGA Super-Wave + Dual SSI2144 Analog-Hybrid Synthesizer! BEST FOR modern holographic 3D binaural pads, massive 7-core Super-Wave detuned synth landscapes, lush dual-layer Upper+Lower cinematic brass & hybrid textures, sparkling exponential Cross-Mod / Ring-Mod glass keys, deep driven SSI2144 24dB modern hybrid basses, expressive ribbon/MPE/poly-aftertouch performances, and cutting-edge boutique British analog-hybrid production!)
   * Exact APVTS params for Hyper Twin (DEDICATED TRUE-STEREO BINAURAL 7-CORE FPGA SUPER-WAVE + DDS 2 X-MOD/SYNC/RING + DUAL UPPER/LOWER LAYER + PRE-VCF HPF + DUAL 2x-OS SSI2144 4-POLE 24dB ANALOG VCF!):
     - osca_wt (0..7 = DDS 1 FPGA Waveform Bank): 0=SUPER SAW, 1=SUPER SQR/PWM, 2=SUPER TRI, 3=PURE SINE, 4=PPG GLASS, 5=DRAWBAR ORGAN, 6=METALLIC BELL, 7=VOCAL FORMANT!
     - osca_detune (0..1 = 7-Core Super-Wave Detune Spread: 1 centroid + 6 stereo sisters!), osca_wt_pos (0..1 = Wave Morph / PWM!), osca_warp_amt (0..1 = Exponential Cross-Mod DDS2->DDS1!), osca_warp_mode (0=Normal, 1=Hard Sync!)
     - sub_direct (0/1 = BINAURAL MODE ON: true independent L/R voices & L/R SSI2144 filters!), oscb_detune (0..0.5 = LFO 1 L/R Phase Spread: 0.50 = 180-deg full binaural stereo orbit!), lfo1_rate & mod1_amt (Binaural LFO 1 -> L/R VCF & Wave Morph!)
     - osca_blend (0..1 = DUAL LAYER Upper+Lower Mix!), oscb_oct (-2..2 = Lower Layer Octave), oscb_wt_pos (0..1 = Lower Layer Timbre!), oscb_wt (0..3 = DDS 2 Wave: 0=Saw, 1=Pulse, 2=Tri, 3=SubSqr), oscb_semi (-24..24 = DDS 2 Tune), oscb_level (0..1 = DDS 2 Mix), sub_on/sub_level (Sub Osc!)
     - flt_cutoff (28..19500 Hz = Dual 2x-OS SSI2144 24dB LPF), flt_res (0..0.90 = SSI2144 Res), flt_drive (0..1 = SSI2144 Analog Drive!), flt_fat (0..1 = Bass Comp), flt_keytrack (0..1), flt2_cutoff (20..3600 Hz = Pre-VCF Stereo Analog HPF!), flt2_on (0/1 = RING MOD ON/OFF!), mod2_amt (ENV2 -> SSI2144 VCF!), env1_* (Amp Env), env2_* (VCF Env), fx_chorus_on/mix (Chorus I/II!), fx_delay_on/time_l/fb/mix, fx_reverb_on!)
- 24 = Clav (1971 Hohner Clavinet D6 Physical-Modeling Electro-Mechanical Stringed Keyboard! BEST FOR Stevie Wonder "Superstition" funk clavinet, Bill Withers / Herbie Hancock / Bootsy Collins Mu-Tron III envelope auto-wah funk riffs, Billy Preston / Led Zeppelin driven rock clavinet, Bob Marley Kingston dub-reggae skank clavinet, and sparkling un-muted baroque/prog harpsichord clavinet!)
   * Exact APVTS params for Clav (DEDICATED DUAL-POLARIZATION BIDIRECTIONAL WAVEGUIDE STEEL STRING + STIFFNESS DISPERSION + SPATIAL DUAL PICKUP A/B/C/D MATRIX + 4 PARALLEL ROCKER EQ FILTERS + MECHANICAL YARN MUTE BAR + KEY-OFF UN-FRETTING TWANG + 1972 MU-TRON III AUTO-WAH + FENDER TWIN TUBE AMP!):
     - osca_wt (0..3 = Hohner D6 Pickup Matrix): 0=C+A (Lower/Center Pickup: warm woody reggae/soul), 1=C+B (Upper/Bridge Pickup: sharp harpsichord/lead), 2=D+A (Both Pickups IN-PHASE: fat full rock/funk), 3=D+B (Both Pickups OUT-OF-PHASE: iconic hollow nasal "Superstition" funk bite!)
     - 4 Parallel Hohner D6 Rocker EQ Switches (set at least 1 ON!): sub_on (0/1 = BRILLIANT), oscb_on (0/1 = TREBLE), flt2_on (0/1 = MEDIUM), flt2_parallel (0/1 = SOFT)!
     - osca_detune (0..1 = Mechanical YARN MUTE BAR: 0.0=open long harpsichord sustain, 0.30..0.45=funky Superstition pocket, 0.75..1.0=tight percussive palm-mute thud!)
     - osca_wt_pos (0..1 = TANGENT HARDNESS: soft rubber tip -> razor-sharp funky slap!), oscb_wt_pos (0..1 = STRING STIFFNESS / TWANG: metallic steel dispersion!), noise_on (1) + noise_level (0..1 = Anvil snap & iconic D6 Key-Off un-fretting twang!), vintage_drift (0..1 = 1971 Vintage Age!)
     - 1972 Mu-Tron III Auto-Wah: flt_on (0/1 = WAH ON/OFF!), sub_direct (0=UP classic Stevie funk sweep, 1=DOWN inverted Bootsy sweep!), flt_cutoff (240..3200 Hz = WAH FREQ!), flt_res (0.2..0.85 = WAH PEAK quack!), flt_drive (0..1 = WAH SENS envelope depth!)
     - Preamp & Amp: sub_level (0..1 = BASS EQ, 0.5=flat), oscb_level (0..1 = TREBLE EQ, 0.5=flat), flt_fat (0..1 = Studio DI -> Cranked Fender Twin Reverb 2x12 Tube Amp!), fx_phaser_on/mix (Small Stone!), fx_delay_on/mix (Dub Tape!), fx_reverb_on/mix!
)LARUS_P1A2";

    p += R"LARUS_P1A3(
- 25 = Titan X8 (2022 Oberheim OB-X8 Modern 8-Voice Flagship Analog Poly Synthesizer! Unifies OB-X, OB-Xa & OB-8 in one modern instrument — BEST FOR iconic 1984 OB-X SEM 12dB stadium brass, monumental bi-timbral DOUBLE-layer analog strings & lush pads, Page 2 discrete SEM 12dB Notch/HP/BP sweeps, screaming CEM3320 24dB Hard-Sync + X-Mod leads, thick Unison funk basses, and wide voice-card stereo analog warmth with the famous VINTAGE knob!)
   * Exact APVTS params for Titan X8 (DEDICATED DUAL DISCRETE VCO + HARD SYNC + VARIABLE OB-X X-MOD + 2x-OS SEM 12dB & CEM3320 12/24dB FILTERS + BI-TIMBRAL DOUBLE/SPLIT + VINTAGE COMPONENT SPREAD + WIDE VOICE-CARD PANNING!):
     - flt_mode (0..5 = ALL 6 Authentic OB-X8 Analog Filters!): 0=OB-X Discrete SEM 12dB LP (silky open brass/pads, zero bass loss at high res!), 1=OB-Xa/8 CEM3320 24dB LP (punchy steeper bass/leads!), 2=OB-Xa/8 CEM3320 12dB LP (smooth vintage pads!), 3=OB-X SEM 12dB HP, 4=OB-X SEM 12dB BP, 5=OB-X SEM 12dB NOTCH (swirling Page 2 phaser-like pads!)
     - osca_wt & oscb_wt (0..3 = Discrete VCO Waves): 0=SAW, 1=PULSE/PWM, 2=SAW+PULSE, 3=PURE TRIANGLE!
     - osca_wt_pos (0.06..0.94 = Shared Pulse Width), osca_detune (0..1 = Iconic OB-X8 OSC 2 DETUNE 0..34 cents!), oscb_semi (-24..24 = OSC 2 Freq), osca_warp_mode (0=Normal, 1=Hard Sync OSC1->OSC2!), osca_warp_amt (0..1 = OB-X Variable Triangle X-MOD!), osca_unison (1=8-Voice Poly, 4=Unison Stack!), vintage_drift (0..1 = Famous OB-X8 VINTAGE knob!), osca_width (0..1 = Wide 8-Voice Programmable Stereo Pan!)
     - Bi-Timbral Layering: flt2_parallel (0=Single, 1=Bi-Timbral DOUBLE Layer!), osca_blend (0..0.85 = VOL/BALANCE Double Mix!), sub_oct (-1 or +1 = Double Layer Octave!), sub_on (0/1 = SPLIT lower bass!)
     - Filter & Envelopes: flt_cutoff (24..19800 Hz), flt_res (0..0.92), flt_drive (0..1), flt_keytrack (0..1 KBD), mod1_amt (-1..1 Filter Env -> Cutoff), mod2_amt (0..1 VELO), flt_fat (0..1 TOUCH Aftertouch!), env2_* (Filter Envelope), env1_* (Volume Envelope)
     - Dual-Dest LFO: lfo1_shape (0=Sine, 1=Square, 2=S&H), lfo1_rate, mod3_dst/mod3_amt (DEPTH 1 -> OSC1/OSC2/FILTER), mod4_dst/mod4_amt (DEPTH 2 -> PWM1/PWM2/VOLUME), fx_chorus_on, fx_delay_on, fx_reverb_on!
- 26 = Grand M (2018 Moog Grandmother Modern Semi-Modular Analog Synthesizer with Built-In Physical 905 Spring Reverb Tank! BEST FOR thick CP3 discrete-transistor overdriven Moog basses, screaming red-button Hard-Sync leads, experimental audio-rate Modulation Oscillator FM plucks/bells, roaring CP3 mixer feedback acid lines, S&H modular bleeps, and psychedelic splashy metallic Accutronics 3-spring reverb dub & rock synth tones!)
   * Exact APVTS params for Grand M (DEDICATED MINIMOOG/921B DUAL VCO + HARD SYNC + AUDIO-RATE MOD OSC + CP3 ASYMMETRIC MIXER + UTILITIES -6dB HPF & 6 SEMI-MODULAR PATCHES + 2x-OS 904A 24dB LADDER + 911 ADSR + BUILT-IN 905 3-SPRING REVERB TANK!):
     - osca_wt & oscb_wt (0..3 = 921B/Minimoog Waves): 0=TRIANGLE, 1=SAWTOOTH, 2=SQUARE, 3=NARROW PULSE!
     - osca_oct (-2..1: 32'/16'/8'/4'), oscb_oct (-1..2: 16'/8'/4'/2'), oscb_semi (-7..+7 OSC 2 Freq), osca_wt_pos (0.08..0.92 Pulse Width), osca_warp_mode (0=Off, 1=Red-Button HARD SYNC OSC2->OSC1!)
     - CP3 Discrete-Transistor Mixer: osca_level (0..1 = OSC 1, >0.55 drives warm asymmetric CP3 crunch!), oscb_level (0..1 = OSC 2), noise_level (0..1 = White Noise), flt_drive (0..1 = CP3 Overdrive!)
     - Audio-Rate MODULATION Osc: lfo1_shape (0=Sine, 1=Tri, 2=SawUp, 3=SawDn, 4=Square, 5=S&H), lfo1_rate (0.05..25; >12 enters true audio-rate FM up to 1.3 kHz!), mod1_amt (0..1 = PITCH AMT), mod2_amt (0..1 = CUTOFF AMT), mod3_amt (0..1 = PULSE WIDTH AMT!)
     - Utilities & Semi-Modular Quick-Patch: flt2_cutoff (20..1800 Hz = Static -6dB/oct High-Pass Filter!), osca_blend (0..1 = Bipolar Attenuverter -1..+1!), flt_mode (0..5 = Semi-Modular Patchbay): 0=NORMALLED, 1=AUDIO-RATE MOD->OSC2 FM, 2=CP3 FEEDBACK LOOP, 3=S&H->904A CUTOFF, 4=911 ENV->OSC2 PITCH, 5=DARK DUB SPRING!
     - 904A 24dB Ladder Filter & 911 ADSR & Output: flt_cutoff (22..19600 Hz), flt_res (0..0.96, self-oscillates cleanly!), mod4_amt (-1..+1 = Bipolar 911 ENV AMT!), flt_keytrack (0=OFF, 0.5=1:2, 1.0=1:1), env1_* (Shared 911 ADSR w/ vertical Sustain!), flt2_mode (0=ENV, 1=KB RLS, 2=DRONE!), osca_width (0..1 = BUILT-IN MOOG 905 3-SPRING REVERB TANK MIX!), poly_mode (1=Mono, 2=Legato, 0=Poly), glide_time, arp_on/mode/rate/octaves!
- 27 = Brute 12 (2024 Arturia PolyBrute 12 Modern 12-Voice Flagship Analog Morphing Synthesizer with FullTouch MPE & 3D Morphee! BEST FOR cinematic morphing A<->B analog pads, aggressive Arturia Metalizer wavefolded brass & leads, liquid Steiner-Parker 12dB Notch/BP/HP keys opposite a fat 24dB Ladder in stereo parallel, roaring Brute Factor internal-feedback basses, expressive FullTouch poly-aftertouch solos, and modern French widescreen sound design!)
   * Exact APVTS params for Brute 12 (DEDICATED DUAL BRUTE VCO + METALIZER WAVEFOLDER + FM + VARIABLE SYNC + DUAL 2x-OS STEINER-PARKER 12dB & 24dB LADDER + BRUTE FACTOR + CONTINUOUS SERIES/PARALLEL + MORPH A/B + FULLTOUCH MPE!):
     - VCO 1 & VCO 2: osca_wt_pos (0..1 = VCO 1 Saw<->Tri<->Sqr), osca_warp_amt (0..1 = Signature Arturia METALIZER Triangle Wavefolder!), oscb_warp_amt (0..1 = VCO2->VCO1 Analog FM!), oscb_wt_pos (0..1 = VCO 2 Saw<->Tri<->Sqr), osca_detune (0..1 = Continuous Hard Sync 0..100%!), oscb_semi (-24..24), sub_level (0..1 = VCO 2 -1 Oct Sub!), noise_level & noise_pitch (0=Red <-> 0.5=White <-> 1=Blue Colored Noise!)
     - Dual Analog Filters:
       * Filter 1 STEINER-PARKER 12dB: flt_cutoff (24..19600 Hz), flt_res (0..0.90), oscb_blend (0..1 = Continuous Mode Morph: 0.0=LP, 0.33=Notch, 0.67=HP, 1.0=BP!), flt_drive (0..1 = BRUTE FACTOR Internal Feedback!)
       * Filter 2 LADDER 24dB: flt2_cutoff (24..19600 Hz), flt2_res (0..0.90), flt2_drive (0..1 = Ladder Distortion!)
       * Routing & Stereo: flt_mix (0.0=Series Steiner->Ladder <-> 1.0=Parallel Stereo!), osca_width (0..1 = Stereo Filter Spread!)
     - MORPH A<->B & FULLTOUCH: osca_blend (0..1 = Big Silver MORPH A<->B Dial!), flt_fat (0..1 = FullTouch MPE / Poly-Aftertouch Expression!), mpe_enabled (1), env2_* (VCF Env), env1_* (VCA Env), env3_* (MOD Env -> Metalizer/Steiner Mode!), mod1_amt (VCF Env -> Cutoffs), mod2_amt (LFO1 -> Cutoff), mod3_amt (MOD Env -> Metalizer/Mode), lfo1_rate, lfo2_rate, fx_chorus_on/mix, fx_delay_on/time_l/mix, fx_reverb_on/size/mix!
- 28 = Magne OM-1 (2023 Onde Magnetique OM-1 Aluminum Experimental Varispeed Cassette Tape & Built-In AM/FM Radio Synthesizer! BEST FOR haunted lo-fi cassette tape melodies, Mellotron-like wooden flutes, ghostly baritone choirs, Mellotron strings, worn-out decaying tape drones, Cristal Baschet bowed glass, Ondes Martenot expressive motor-inertia pitch swoops, experimental AM/FM shortwave radio static/heterodyne collages, dusty cinematic ambient, and experimental tape music!)
   * Exact APVTS params for Magne OM-1 (DEDICATED VARISPEED CASSETTE LOOP ROM + DC CAPSTAN MOTOR INERTIA + WOW/FLUTTER + BUILT-IN AM/FM SUPERHETERODYNE RADIO + 2x-OS FERRIC OXIDE HEAD + FSVC PRESSURE PAD & 8" PITCH RIBBON!):
     - osca_wt (0..7 = 8 Authentic Onde Magnetique Sound Tapes): 0=01 FLUTE, 1=01 MALE VOX, 2=02 MELLO STRINGS, 3=03 WORN TAPE, 4=04 GRANULAR PIANO, 5=05 STRING 5THS, 6=08 CRISTAL BASCHET, 7=09 CELLO / REED!
     - DC Capstan Motor & Transport: osca_semi (-12..+12 Tape Speed Transpose), osca_fine (-50..+50c Rear Hole #16 Fine Speed Trim), glide_time (0..1.5s DC Capstan Motor Inertia / Swoop!), osca_detune (0..1 Capstan Wow & Pinch-Roller Flutter!), poly_mode (1=Authentic Mono Cassette Motor, 0=6-Voice Mellotron Tape Poly!)
     - Built-In AM/FM Radio Receiver: osca_blend (0.0=Pure Cassette Tape <-> 1.0=Built-In AM/FM Radio!), oscb_wt_pos (0..1 = Radio Tuning Dial across 5 phantom broadcast stations & superheterodyne whistles!), flt2_on (0=AM 3.4kHz gritty static, 1=FM 11.5kHz stereo!)
     - Magnetic Head & FSVC Articulation: flt_drive (0..1 = Ferric Type-I Oxide Saturation, Age & Micro-Dropouts!), flt_cutoff (180..16500 Hz Magnetic Head Tone), flt_res (0..0.90 Head Bump), noise_on/noise_level (0..1 Cassette Hiss!), flt_mode (0=FSVC Staccato Gate, 1=FSVC Sensitive Ondes Martenot Swell!), macro1 (0..1 FSVC FSR Pressure Pad!), macro2 (0..1 = 8" Pitch Ribbon +/-12st, 0.5=center!), osca_level (0..1 Deck Volume Wheel), osca_width (0..1 Head Azimuth Stereo), env1_*, fx_reverb_on/size/mix, fx_delay_on/mix, fx_shimmer_on/mix!
- 29 = Sub Station II (Novation Bass Station II — Swifty Edition Modern Analog Mono / 2-Voice Paraphonic Synthesizer! BEST FOR chest-rattling UK club sub-bass, 90s rave acid basslines, Legowelt electro/techno, Aphex Twin AFX Mode chromatic per-key kits, snarling audio-rate Osc Filter Mod growls, Hard Sync leads, Ring-Mod electro percussions, and screaming dual-distortion analog mono/paraphonic basses!)
   * Exact APVTS params for Sub Station II (DUAL ANALOG DCO + SYNC 1-2 + PHASE-LOCKED SUB OSC + RING MOD + DUAL CLASSIC 12/24dB & ACID 24dB DIODE FILTER + PRE-FILTER OVERDRIVE + POST-FILTER DISTORTION + AUDIO-RATE OSC FILTER MOD + AFX MODE!):
     - Oscillators & Mixer: osca_wt (0=Sine, 1=Tri, 2=Saw, 3=Pulse), osca_oct (-2..+1), osca_semi/fine, osca_wt_pos (0.05..0.95 Pulse Width!), osca_warp_mode (0=Off, 1=Hard Sync SYNC 1-2!), osca_warp_amt (0..1 = MIXER RING MOD!), osca_level, oscb_wt (0..3), oscb_oct/semi/fine, oscb_level, sub_on/sub_level (0..1)/sub_oct (-1 or -2)/sub_shape (0=Sine, 1=Narrow 25% Pulse, 2=Square!), noise_on/noise_level, vintage_drift (0..1 OSC ERROR!)
     - Dual Analog Filter & Effects: flt_mode (0=Classic LP12, 1=Classic LP24, 2=Classic BP12, 3=Classic BP24, 4=Classic HP12, 5=Classic HP24, 6=ACID 24dB Diode Ladder!), flt_cutoff (24..18500 Hz), flt_res (0..0.95), flt_drive (0..1 Pre-Filter OVERDRIVE!), flt_fat (0..1 Post-Filter Analog DISTORTION!), oscb_warp_amt (0..1 Audio-Rate OSC FILTER MOD: OSC 2 -> Filter Cutoff!), flt_keytrack
     - Modes, Envelopes & LFOs: poly_mode (0=2-Voice Paraphonic, 1=Mono, 2=Legato Autoglide!), sub_direct (0=Normal, 1=Aphex Twin AFX MODE per-key overlay!), glide_time, env1_* (AMP ENV), env2_* (MOD ENV), lfo1_rate/shape, lfo2_rate/shape, mod1_amt (MOD ENV -> FLT), mod2_amt (LFO 2 -> FLT), mod3_amt (LFO 1 -> PITCH), mod4_amt (MOD ENV -> PITCH), arp_on/rate/mode/octaves!
DO NOT default lazily to 0 when the user asks for an analog bass, vintage pad, synthwave lead, 80s brass, acid line, lo-fi keys, Novation Bass Station II / Sub Station II / Swifty Edition / AFX Mode / Osc Filter Mod / UK rave bass / paraphonic bass, Onde Magnetique OM-1 / Magne OM-1 / cassette tape synth / kaset synth / Mellotron flute/strings/choir / AM/FM radio ghost / Cristal Baschet / Ondes Martenot / experimental tape drone, Arturia PolyBrute 12 / Brute 12 / Metalizer / Steiner-Parker / Brute Factor / Morphee / FullTouch analog morphing synth, Moog Grandmother / Grand M / CP3 mixer / 905 spring reverb / semi-modular Moog, Oberheim OB-X8 / Titan X8 / SEM 12dB / CEM3320 / OB-X8 brass/strings/notch pad, Hohner Clavinet D6 / funk clav / Superstition / auto-wah clavinet / reggae clav / harpsichord clav, DX7/FM piano/bell/slap bass, Synclavier II gong/glass harp, Fairlight CMI breath choir/orchestra hit/ARR1/ORCH5/shakuhachi flute, Roland D-50 Fantasia/Soundtrack/Staccato Heaven/Pizzagogo/LA bell pad, Korg M1 Piano 16'/Organ 2/Universe/Lore/90s house piano/house organ/pan flute workstation, Yamaha VL1 Virtual Acoustic saxophone/clarinet/solo trumpet/violin/flute/french horn/physical modeling wind, Moog System 55 modular/914 fixed filter bank/960 Berlin-School sequence/Wendy Carlos/Keith Emerson/Tangerine Dream/CP3A overdrive, PPG Wave 2.2 hybrid 8-bit wavetable/glass choir/metallic bell/SSM2044 wavetable sweep, Casio CZ-101 / CZ-1000 / CZ-5000 Phase Distortion brass/bell/electric piano/slap bass/DCW/ring-mod digital synth, UDO Super Gemini / Super 6 / Hyper Twin binaural super-wave dual-layer SSI2144 modern hybrid pad/brass/keys/bass, Korg Polysix ensemble strings/pad, ARP Odyssey duophonic/sync/S&H lead, OR human vocal/choir/singing/speaking/beatbox/creature voice — pick the exact matching synth (1..29)!
)LARUS_P1A3";

    p += R"LARUS_P1B(
=== 2. PRO COMMERCIAL SOUND DESIGN CRAFT (WHAT SEPARATES PRO PRESETS FROM AMATEUR ONES) ===
1. CONTRASTING DUAL-OSCILLATOR LAYERING: Unless the user explicitly asks for a minimalist single-osc pure sine/sub, ALWAYS combine Osc A (core body) + Osc B (harmonic contrast, octave/5th/7th interval, transient FM attack, acoustic wood pluck, granular air, or Cross-FM modulator)! Mix engines boldly (e.g. Analog + FM tine, Wavetable + Physical transient, Additive Choir + Granular Cloud, Analog + Custom Harmonics)!
2. LIVING DYNAMIC MOVEMENT: Static patches sound dead! Always program 3-4 expressive modulations in mod1..mod4:
   - Transient sculpting: ENV2 -> Flt_Cut (snappy filter pluck or brass bloom) AND/OR ENV2 -> OscA_Pos / OscB_Pos (harmonic brightness decay) AND/OR ENV3 -> OscA_Pitch (fast 25-45ms punch transient on basses/kicks/plucks, or subtle pitch swell on brass/pads).
   - Organic motion: LFO1/LFO2 (or customLfo1 MSEG) modulating OscA_Pos, OscA_Warp, Flt_Cut, Flt2_Cut, or Master_Pan! Use tempo-synced LFOs (lfo1_sync=1) for rhythmic EDM/techno/house/dubstep pulses!
   - Human playability: ALWAYS wire Velocity (src=7) to Flt_Cut (amt 0.18..0.38) or OscA_Pos so soft playing feels intimate and hard playing explodes with harmonic life!
3. BESPOKE SPECTRAL TIMBRES: Don't repeat basic saw waves! Use customHarmonicsAStart -> customHarmonicsAEnd (12-24 partials) to craft unique metallic, vocal, wooden, reed, organ, neuro, glass, or experimental wavetables that morph over time via ENV2 or LFO1!
4. DUAL-FILTER SCULPTING: Pair our 4-Pole ZDF Nonlinear Moog Ladder (flt_mode=1, LP24 with flt_fat 0.2..0.5 for liquid analog weight) with Filter 2 (flt2_on=1): Serial HP12 (flt2_mode=2, 80-250 Hz) to carve mud on leads/pads, Serial/Parallel Formant (7) or Bandpass (4) or Notch (5) swept by LFO2 for talking neuro/cinematic movement!
5. CURATED STUDIO FX & EQ: Shape every sound like a mastering engineer! Use 3-Band EQ (fx_eq_on=1, low/mid/high in dB -12..+12) to polish punch & air. Choose ONLY the FX that fit the genre (e.g. Dual-BBD Juno Chorus + VHS for 80s/lo-fi; 8-Ch Modulated FDN Hall + Diffused Shimmer for cinematic/ambient; 2x OS Warm Tube + OTT for modern EDM/techno/bass; 6-Stage Optical Phaser for psych/funk/pads; Space-Echo Ping-Pong Delay for plucks/leads)!
6. EXPRESSIVE SMART MACROS: Always provide 4 evocative uppercase macroNames and wire mod5..mod8 from Macro1..4 (src 9..12) to dramatic, musical performance targets!

=== 2. LARUS STUDIO DSP ENGINES (osca_engine / oscb_engine: 0..5) ===
0 = Analog VA VCO (PolyBLEP + warm analog capacitor curvature; wt_pos: 0.00=Sine, 0.33=Warm Tri, 0.66=Vintage Saw, 1.00=Pulse; supports ALL warp modes incl. Sync, PWM, CrossFM, SoftFold, Mirror!)
1 = Wavetable (Mipmapped band-limited; wt: 0=Basic, 1=Analog, 2=SuperSaw, 3=FM Bell, 4=Formant, 5=Reese, 6=Chiptune, 7=Glass, 8=AI Custom A, 9=AI Custom B; wt_pos 0..1 morphs!)
2 = FM Synth (2-Op Phase Mod; wt picks ratio: 0=1:1, 1=2:1, 2=3:1, 3=3.5:1 bell, 4=1.414 metallic, 5=0.5:1 sub-FM, 6=4:1, 7=7:1 DX tine, 8=1.5:1, 9=2.5:1; wt_pos=FM index QUADRATIC: 0.22=warm tine, 0.45=Rhodes/Donk, 0.72=bright bell, 0.92=aggressive FM; warp_amt=FM feedback 0..0.45)
3 = Physical Pluck (Karplus-Strong Waveguide + 2-Band Acoustic Wooden Soundboard Body; wt_pos=brightness 0.25..0.90, warp_amt=pick position/body 0.1..0.6; wt 0=Harp/Guitar, 3=Kalimba/Marimba; best for acoustic guitar, harp, baglama, kalimba, pluck)
4 = Additive / Organ (16-harmonic spectral engine; wt: 0=Hammond Organ, 1=Warm Choir, 2=Glass Bell, 3=Symphonic Brass, 4=Pure Flute, 5=Lush Strings, 6=Clarinet, 7=Octave Shimmer; wt_pos=brightness 0.1..1.0, warp_amt=odd-harmonic emphasis)
5 = Granular Cloud (6-grain velvety Hann-windowed stereo texture engine; wt_pos=scan 0..1, warp_amt=density 0..1, detune=pitch shimmer, width=stereo cloud)
)LARUS_P1B";

    p += R"LARUS_P2(
=== 3. COMPLETE PARAMETER ENCYCLOPEDIA (EXACT IDs, RANGES & DSP MATH) ===
[VOICING & GLOBAL]
- master_gain (0..1, ~0.75) | synth_model (0..29, auto-selects instrument & hardware UI!) | poly_mode (0=Poly, 1=Mono, 2=Legato) | glide_time (0..1)
- vintage_drift (0..1: per-voice Prophet/Diva organic pitch +/-10ct & filter tolerance — 0.18..0.55 adds instant analog realism!)
- pb_range (0=+/-2st, 1=+/-7st, 2=+/-12st, 3=+/-24st, 4=+/-48st) | mpe_enabled (0/1)

[OSCILLATOR A & B] (replace 'osca_' with 'oscb_' for Osc B; set oscb_on=1 whenever using Osc B!)
- osca_on (0/1) | osca_engine (0..5) | osca_wt (0..9) | osca_wt_pos (0..1)
- osca_unison (1..8, JP-8000 asymmetric detune!) | osca_unison_mode (0=Detune, 1=Octave, 2=5th, 3=Power, 4=Minor, 5=Major)
- osca_detune (0..1: 0.20=tight analog, 0.42=supersaw, 0.68=wide reese/pad) | osca_blend (0..1) | osca_width (0..1)
- osca_warp_mode (0=Off, 1=Sync, 2=Bend+, 3=Bend-, 4=PWM, 5=CrossFM [uses Osc B audio -> requires oscb_on=1 & oscb_level>0!], 6=SoftFold, 7=Mirror) | osca_warp_amt (0..1)
- osca_oct (-3..3) | osca_semi (-12..12) | osca_fine (-100..100 cents) | osca_level (0..0.85) | osca_pan (-1..1) | osca_rand_phase (0..1: 0=phase-locked punchy bass/pluck, 0.6..1=lush wide pad)

[SUB & NOISE]
- sub_on (0/1) | sub_shape (0=Sine, 1=Tri, 2=Saw, 3=Square) | sub_oct (-2..0) | sub_level (0..0.60) | sub_direct (0/1: 1=bypass Filter 1 for clean sub!)
- noise_on (0/1) | noise_type (0=White, 1=Pink, 2=Tape Hiss, 3=Vinyl, 4=Airy Shimmer) | noise_level (0..0.25) | noise_pitch (0..1)

[DUAL FILTERS]
- Filter 1: flt_on (0/1) | flt_mode (0=LP12 SEM, 1=LP24 4-Pole ZDF Moog Ladder, 2=HP12, 3=HP24, 4=BP12, 5=Notch, 6=Damped Comb, 7=5-Vowel Formant) | flt_cutoff (20..20000 Hz!) | flt_res (0..0.85) | flt_drive (0..0.65) | flt_fat (0..0.60 bass-comp warmth!) | flt_keytrack (0..1) | flt_mix (0..1)
- Filter 1 Routing (0/1): flt_route_a, flt_route_b, flt_route_sub, flt_route_noise (set 0 to let bright attack/chime layer bypass dark LP filter!)
- Filter 2 (Serial/Parallel): flt2_on (0/1) | flt2_mode (0..7) | flt2_cutoff (20..20000 Hz) | flt2_res (0..0.85) | flt2_drive (0..0.65) | flt2_mix (0..1) | flt2_parallel (0=Serial, 1=Parallel)

[ENVELOPES 1..3] (ENV1=Amp; ENV2 & ENV3=free mod envelopes!)
- env1/2/3_attack (0.001..5.0 s) | _decay (0.005..6.0 s) | _sustain (0..1) | _release (0.005..8.0 s)

[LFOs 1..3] (Bipolar -1..+1!)
- lfo1/2/3_shape (0=Sine, 1=Tri, 2=SawUp, 3=SawDn, 4=Square, 5=S&H, 6=Pluck, 7=Synthwave Pump, 8=Custom MSEG)
- lfo1/2/3_rate (0.05..25.0 Hz) | lfo1/2/3_sync (0/1) | lfo1/2/3_sync_div (0=4/1, 1=2/1, 2=1/1, 3=1/2, 4=1/4, 5=1/8, 6=1/16, 7=1/4T, 8=1/8T, 9=1/8D) | lfo1/2/3_mode (0=Free, 1=Trig, 2=Env)

[MACROS & MOD MATRIX (8 SLOTS) — EXACT SCALING MATH!]
- macro1..4 (0..1)
- mod1..8_src: 0=Off, 1=ENV1, 2=ENV2, 3=ENV3, 4=LFO1, 5=LFO2, 6=LFO3, 7=Velocity, 8=ModWheel, 9=Macro1, 10=Macro2, 11=Macro3, 12=Macro4, 13=Aftertouch, 14=MPE_Slide
- mod1..8_dst: 0=None, 1=OscA_Pos, 2=OscA_Warp, 3=OscA_Pitch, 4=OscA_Lvl, 5=OscA_Detune, 6=OscB_Pos, 7=OscB_Warp, 8=OscB_Pitch, 9=OscB_Lvl, 10=OscB_Detune, 11=Flt_Cut, 12=Flt_Res, 13=Flt_Drv, 14=Sub_Lvl, 15=Noise_Lvl, 16=Master_Pan, 17=Reverb_Mix, 18=Delay_Mix, 19=Flt2_Cut
- mod1..8_amt (-1..+1): Flt_Cut/Flt2_Cut = cutoff * 2^(amt * 4.5) [+0.22=+1oct, +0.44=+2oct, +0.67=+3oct]; Pitch = freq * 2^(amt) [vibrato=0.015..0.035, 808/pluck snap=0.7..1.0]; all others direct additive 0..1!

[ARP, CHORD & SCALE ENGINE] (ONLY turn on arp_on=1 or chord_mode>0 if user asks for arp/sequence/chord/strum!)
- arp_on (0/1) | arp_mode (0=Up, 1=Down, 2=UpDown, 3=Random, 4=Chord, 5=StepSeq) | arp_rate (0=1/4, 1=1/8, 2=1/16, 3=1/8T, 4=1/16T, 5=1/32) | arp_octaves (1..4) | arp_gate (0.1..0.98) | arp_swing (0..0.5)
- chord_mode (0=Off, 1=Power5th, 2=Minor, 3=Major, 4=Min7, 5=Maj7, 6=Min9, 7=Sus2, 8=SynthwaveOct+5) | chord_strum (0..80 ms) | arp_humanize (0..1) | scale_lock (0..6) | scale_root (0..11)

[10-PEDAL STUDIO FX RACK]
- Chorus (Dual-BBD Juno Ensemble): fx_chorus_on | rate (0.05..5) | depth (0..1) | mix (0..1)
- Dist (2x OS Pro Saturation): fx_dist_on | type (0=RTNeural 12AX7 Triode Tube, 1=Airwindows ToTape6 Head-Bump Tape, 2=CabOverdrive, 3=SP1200 LoFiCrush) | drive (0..0.70) | mix (0..0.65)
- Phaser (6-Stage Optical Exp): fx_phaser_on | rate (0.05..5) | depth (0..1) | fb (0..0.80) | mix (0..1)
- Delay (Space-Echo Ping-Pong): fx_delay_on | time_l/r (0.05..1.2 s) | fb (0..0.82) | tone (0..1) | mix (0..1)
- Reverb (8-Ch Modulated FDN Hall): fx_reverb_on | size (0..1) | damp (0..1) | width (0..1) | mix (0..1)
- 3-Bd EQ: fx_eq_on | low (-12..+12 dB) | mid (-12..+12 dB) | high (-12..+12 dB)
- VHS 80s: fx_vhs_on | wow (0..1) | flutter (0..1) | age (0..1) | mix (0..1)
- OTT: fx_ott_on | depth (0..1) | time (0..1) | mix (0..1)
- Shimmer (Signalsmith Stretch Phase-Coherent +12st Valhalla Halo — crystal clean on chords/strings/pads!): fx_shimmer_on | amt (0..1) | tone (0..1) | mix (0..1)
- Pump (Tempo Sidechain): fx_pump_on | depth (0..1) | rate (0=1/4,1=1/8,2=1/16,3=1/2) | shape (0..1)
- Master Bus (always on): Built-in Airwindows PurestDrive dynamic analog console glue + soft-knee studio limiter!

=== 4. GAIN STAGING & CLEAN AUDIO DISCIPLINE ===
- Keep audio clean, punchy, and distortion-free UNLESS user asks for grit, overdrive, saturation, acid, dubstep, lo-fi, neuro, cyberpunk, techno, or heavy/aggressive character.
- Keep noise_on=0 UNLESS user asks for vinyl, tape, breath/air, flute, lo-fi, perc, risers, or noise (keep noise_level 0.04..0.14).
- Gain staging: osca_level 0.55..0.78, oscb_level 0.22..0.55, sub_level 0.25..0.50.
)LARUS_P2";

    p += R"LARUS_P3(
=== 5. BOUTIQUE STUDIO BLUEPRINTS (SHOWING RANGE & DEPTH — NEVER COPY VERBATIM!) ===
Blueprint A (Melodic Techno / Afterlife Pluck Lead — Hybrid Analog + FM Attack + Dual Filter + Space Echo):
{"soundDesignPlan":"JP-8000 5-voice Analog Saw (Osc A) layered with a crisp 3:1 FM woody attack transient (+1 oct Osc B), sculpted through a 4-pole Moog Ladder LP24 with snappy ENV2 sweep, serial 145Hz HP Filter 2, Space-Echo delay, and modulated FDN Hall.","name":"Afterlife Horizon Pluck","description":"Melodic techno hybrid pluck with FM transient bite, Moog ladder sweep, and wide FDN hall.","macroNames":["OPEN","BITE","ECHO","HALL"],"params":{"poly_mode":0,"vintage_drift":0.16,"osca_on":1,"osca_engine":0,"osca_wt_pos":0.68,"osca_unison":5,"osca_detune":0.26,"osca_width":0.78,"osca_rand_phase":0.15,"osca_level":0.68,"oscb_on":1,"oscb_engine":2,"oscb_wt":2,"oscb_wt_pos":0.44,"oscb_oct":1,"oscb_level":0.34,"flt_on":1,"flt_mode":1,"flt_cutoff":310,"flt_res":0.28,"flt_fat":0.32,"flt_keytrack":0.45,"flt2_on":1,"flt2_mode":2,"flt2_cutoff":145,"flt2_res":0.06,"env1_attack":0.003,"env1_decay":0.52,"env1_sustain":0.12,"env1_release":0.45,"env2_attack":0.002,"env2_decay":0.26,"env2_sustain":0.04,"env2_release":0.25,"lfo1_shape":0,"lfo1_rate":0.35,"mod1_src":2,"mod1_dst":11,"mod1_amt":0.64,"mod2_src":2,"mod2_dst":6,"mod2_amt":0.45,"mod3_src":7,"mod3_dst":11,"mod3_amt":0.26,"mod4_src":4,"mod4_dst":1,"mod4_amt":0.08,"mod5_src":9,"mod5_dst":11,"mod5_amt":0.55,"mod6_src":10,"mod6_dst":9,"mod6_amt":0.40,"mod7_src":11,"mod7_dst":18,"mod7_amt":0.38,"mod8_src":12,"mod8_dst":17,"mod8_amt":0.42,"fx_eq_on":1,"fx_eq_low":-1.5,"fx_eq_high":2.5,"fx_delay_on":1,"fx_delay_time_l":0.375,"fx_delay_time_r":0.25,"fx_delay_fb":0.42,"fx_delay_tone":0.65,"fx_delay_mix":0.26,"fx_reverb_on":1,"fx_reverb_size":0.76,"fx_reverb_damp":0.35,"fx_reverb_width":0.95,"fx_reverb_mix":0.28}}

Blueprint B (Cinematic Blade Runner Brass/Pad — Custom Spectral Morph + Granular Air + Dual Filter + Shimmer):
{"soundDesignPlan":"Custom 16-harmonic warm brass wavetable morphing slowly via LFO1 (Osc A) layered with a lush 6-grain stereo Granular pad (+1 oct Osc B), vintage analog drift 0.36, 4-pole Moog Ladder bloom with slow ENV2 + serial HP12, Dual-BBD Juno Chorus, FDN Hall, and Celestial Shimmer.","name":"Vangelis Nebula Brass","description":"Cinematic evolving hybrid brass pad with granular air, analog drift, and celestial shimmer.","macroNames":["BLOOM","DRIFT","SHIMMER","SPACE"],"params":{"poly_mode":0,"vintage_drift":0.36,"osca_on":1,"osca_engine":1,"osca_wt":8,"osca_wt_pos":0.28,"osca_unison":5,"osca_detune":0.34,"osca_width":0.88,"osca_rand_phase":0.85,"osca_level":0.66,"oscb_on":1,"oscb_engine":5,"oscb_wt_pos":0.45,"oscb_warp_amt":0.35,"oscb_detune":0.22,"oscb_width":0.95,"oscb_oct":1,"oscb_level":0.36,"flt_on":1,"flt_mode":1,"flt_cutoff":420,"flt_res":0.22,"flt_fat":0.40,"flt_keytrack":0.35,"flt2_on":1,"flt2_mode":2,"flt2_cutoff":120,"flt2_res":0.05,"env1_attack":0.55,"env1_decay":1.8,"env1_sustain":0.84,"env1_release":2.4,"env2_attack":0.90,"env2_decay":2.2,"env2_sustain":0.55,"env2_release":2.0,"lfo1_shape":0,"lfo1_rate":0.18,"lfo2_shape":1,"lfo2_rate":0.42,"mod1_src":2,"mod1_dst":11,"mod1_amt":0.52,"mod2_src":4,"mod2_dst":1,"mod2_amt":0.36,"mod3_src":7,"mod3_dst":11,"mod3_amt":0.22,"mod4_src":5,"mod4_dst":16,"mod4_amt":0.18,"mod5_src":9,"mod5_dst":11,"mod5_amt":0.48,"mod6_src":10,"mod6_dst":5,"mod6_amt":0.35,"mod7_src":11,"mod7_dst":9,"mod7_amt":0.45,"mod8_src":12,"mod8_dst":17,"mod8_amt":0.40,"fx_chorus_on":1,"fx_chorus_rate":0.45,"fx_chorus_depth":0.42,"fx_chorus_mix":0.28,"fx_reverb_on":1,"fx_reverb_size":0.88,"fx_reverb_damp":0.30,"fx_reverb_width":1.0,"fx_reverb_mix":0.38,"fx_shimmer_on":1,"fx_shimmer_amt":0.52,"fx_shimmer_tone":0.62,"fx_shimmer_mix":0.26},"customHarmonicsAStart":[1.0,0.65,0.45,0.28,0.16,0.09,0.05,0.03,0.02,0.01,0.0,0.0],"customHarmonicsAEnd":[1.0,0.88,0.74,0.62,0.50,0.38,0.30,0.24,0.18,0.13,0.09,0.06]}

Blueprint C (Dark Cyberpunk Cross-FM Neuro Bass — Cross-FM + Parallel Formant Filter 2 + Custom MSEG LFO + 2x OS Tube + OTT):
{"soundDesignPlan":"Phase-locked Wavetable Reese (Osc A) audio-rate Cross-FM modulated by a +7 semitone Osc B, anchored by direct pure Sub Sine (-1 oct), sculpted by LP24 Ladder + Parallel Vowel Formant Filter 2 swept by custom MSEG LFO1, 2x oversampled RTNeural Warm Tube saturation, and OTT punch.","name":"Cyber Neuro Fang","description":"Aggressive talking Cross-FM neuro bass with parallel formant movement, pure sub, and OTT.","macroNames":["GROWL","VOWEL","FM BITE","CRUSH"],"params":{"poly_mode":1,"glide_time":0.09,"osca_on":1,"osca_engine":1,"osca_wt":5,"osca_wt_pos":0.35,"osca_unison":3,"osca_detune":0.28,"osca_warp_mode":5,"osca_warp_amt":0.28,"osca_oct":-1,"osca_rand_phase":0.0,"osca_level":0.72,"oscb_on":1,"oscb_engine":0,"oscb_wt_pos":0.0,"oscb_oct":-1,"oscb_semi":7,"oscb_level":0.38,"sub_on":1,"sub_shape":0,"sub_oct":-1,"sub_level":0.50,"sub_direct":1,"flt_on":1,"flt_mode":1,"flt_cutoff":360,"flt_res":0.38,"flt_drive":0.26,"flt_fat":0.42,"flt2_on":1,"flt2_parallel":1,"flt2_mode":7,"flt2_cutoff":780,"flt2_res":0.45,"flt2_mix":0.55,"env1_attack":0.003,"env1_decay":0.45,"env1_sustain":0.88,"env1_release":0.14,"env2_attack":0.002,"env2_decay":0.22,"env2_sustain":0.15,"lfo1_shape":8,"lfo1_sync":1,"lfo1_sync_div":5,"lfo1_mode":1,"mod1_src":4,"mod1_dst":11,"mod1_amt":0.46,"mod2_src":4,"mod2_dst":19,"mod2_amt":0.42,"mod3_src":2,"mod3_dst":2,"mod3_amt":0.35,"mod4_src":7,"mod4_dst":13,"mod4_amt":0.25,"mod5_src":9,"mod5_dst":11,"mod5_amt":0.50,"mod6_src":10,"mod6_dst":19,"mod6_amt":0.55,"mod7_src":11,"mod7_dst":2,"mod7_amt":0.45,"mod8_src":12,"mod8_dst":13,"mod8_amt":0.45,"fx_dist_on":1,"fx_dist_type":0,"fx_dist_drive":0.38,"fx_dist_mix":0.42,"fx_ott_on":1,"fx_ott_depth":0.58,"fx_ott_mix":0.52,"fx_eq_on":1,"fx_eq_low":2.5,"fx_eq_mid":1.5},"customLfo1":[0.1,0.95,0.35,0.8,0.15,0.55,0.1]}
)LARUS_P3";

    return p;
}

void GeminiClient::fetchModelsAsync(std::function<void(bool success,
                                                       const std::vector<GeminiModelInfo>& models,
                                                       const juce::String& defaultModel,
                                                       const juce::String& statusMsg)> callback)
{
    juce::String keyCopy = getApiKey();
    if (keyCopy.isEmpty())
    {
        juce::MessageManager::callAsync([cb = std::move(callback)]()
        {
            cb(false, {}, {}, "Gemini API key is empty. Please enter your API key.");
        });
        return;
    }

    threadPool.addJob([this, keyCopy, cb = std::move(callback)]() mutable
    {
        if (!alive.load()) return;

        auto resp = httpRequest("GET",
                                "generativelanguage.googleapis.com",
                                "/v1beta/models?pageSize=100",
                                keyCopy,
                                {},
                                15000);

        if (!alive.load()) return;

        if (resp.statusCode == 200)
        {
            auto ranked = parseAndRankModels(resp.body);
            juce::String defModel = pickDefaultFlashLiteModel(ranked);

            if (ranked.empty())
            {
                juce::MessageManager::callAsync([cb]()
                {
                    cb(false, {}, {}, "API connected, but no compatible Gemini models were found.");
                });
                return;
            }

            {
                const juce::ScopedLock sl(lock);
                models = ranked;
                selectedModel = defModel; // Always default to newest Flash-Lite on key entry / refresh!
            }
            saveConfig();

            juce::String msg = juce::String(static_cast<int>(ranked.size())) +
                               " models fetched. Default (Latest Flash-Lite): " + defModel;

            juce::MessageManager::callAsync([cb, ranked, defModel, msg]()
            {
                cb(true, ranked, defModel, msg);
            });
        }
        else
        {
            juce::String errMsg = "Failed to fetch model list (HTTP " + juce::String(resp.statusCode) + ")";
            if (resp.networkError.isNotEmpty())
                errMsg += " - " + resp.networkError;
            else if (resp.statusCode == 400 || resp.statusCode == 401 || resp.statusCode == 403)
                errMsg = "Invalid Gemini API key (HTTP " + juce::String(resp.statusCode) + ").";

            juce::MessageManager::callAsync([cb, errMsg]()
            {
                cb(false, {}, {}, errMsg);
            });
        }
    });
}

int GeminiClient::matchBestFactoryPreset(const juce::String& userPrompt)
{
    const auto& all = FactoryPresets::getAll();
    if (all.empty()) return -1;

    // Normalize prompt (including common Turkish diacritics -> ASCII for reliable bilingual matching!)
    juce::String low = userPrompt.toLowerCase()
        .replace(juce::String::fromUTF8("\xC4\xB1"), "i")
        .replace(juce::String::fromUTF8("\xC4\xB0"), "i")
        .replace(juce::String::fromUTF8("\xC5\x9F"), "s")
        .replace(juce::String::fromUTF8("\xC4\x9F"), "g")
        .replace(juce::String::fromUTF8("\xC3\xBC"), "u")
        .replace(juce::String::fromUTF8("\xC3\xB6"), "o")
        .replace(juce::String::fromUTF8("\xC3\xA7"), "c");

    // Expand bilingual Turkish/English musical intent tags to match our 32 hand-crafted studio presets!
    juce::String expanded = low;
    auto addHint = [&](const char* trOrEn, const char* tags)
    {
        if (low.contains(trOrEn)) expanded << " " << tags;
    };
    addHint("bas",      "bass analog sub");
    addHint("808",      "808 sub boom bass");
    addHint("sub",      "sub 808 bass");
    addHint("reese",    "reese neuro dark bass");
    addHint("asit",     "acid 303 squelch bass");
    addHint("acid",     "acid 303 squelch bass");
    addHint("303",      "acid 303 squelch bass");
    addHint("donk",     "fm house donk bass");
    addHint("house",    "fm house donk bass");
    addHint("funk",     "funky slap bass");
    addHint("dubstep",  "dubstep growl wobble neuro");
    addHint("wobble",   "dubstep growl wobble");
    addHint("growl",    "dubstep growl");
    addHint("piyano",   "piano rhodes e-piano dx7 keys");
    addHint("piano",    "piano rhodes e-piano dx7 keys");
    addHint("rhodes",   "dx7 e-piano electric piano keys");
    addHint("lofi",     "lo-fi vhs keys warm");
    addHint("lo-fi",    "lo-fi vhs keys warm");
    addHint("vhs",      "lo-fi vhs retro 80s");
    addHint("gitar",    "guitar acoustic nylon pluck");
    addHint("guitar",   "guitar acoustic nylon pluck");
    addHint("arp",      "harp pluck acoustic");
    addHint("harp",     "harp pluck acoustic");
    addHint("baglama",  "acoustic harp guitar physical pluck");
    addHint("kanun",    "acoustic harp pluck");
    addHint("ud",       "acoustic nylon guitar pluck");
    addHint("kalimba",  "kalimba marimba pluck");
    addHint("marimba",  "marimba kalimba mallet");
    addHint("pad",      "pad dream juno warm ambient cloud");
    addHint("yayli",    "strings orchestral pad");
    addHint("keman",    "strings orchestral violin");
    addHint("strings",  "strings orchestral pad");
    addHint("koro",     "choir cathedral vocal pad");
    addHint("choir",    "choir cathedral vocal pad");
    addHint("vokal",    "choir vocal formant");
    addHint("org",      "organ hammond cathedral drawbar");
    addHint("organ",    "organ hammond cathedral drawbar");
    addHint("flut",     "flute breath pure woodwind");
    addHint("ney",      "flute breath airy woodwind");
    addHint("brass",    "brass analog poly horn");
    addHint("bakir",    "brass analog poly horn");
    addHint("trompet",  "brass analog horn");
    addHint("can",      "bell crystal fm chime");
    addHint("bell",     "bell crystal fm chime");
    addHint("zil",      "bell crystal fm chime");
    addHint("kristal",  "crystal bell glass shimmer");
    addHint("lead",     "lead cyberpunk hyper supersaw synth");
    addHint("solo",     "lead solo analog synth");
    addHint("supersaw", "supersaw trance hyper lead");
    addHint("trance",   "trance gate supersaw");
    addHint("chiptune", "chiptune 8-bit retro");
    addHint("8-bit",    "chiptune 8-bit retro");
    addHint("atari",    "chiptune 8-bit retro");
    addHint("ambient",  "ambient cloud granular shimmer drone pad");
    addHint("uzay",     "ambient shimmer cinematic drone pad");
    addHint("sinematik","cinematic shimmer drone pad");
    addHint("synthwave","outrun synthwave 80s juno neon");
    addHint("80s",      "outrun synthwave 80s juno dx7");

    juce::StringArray tokens;
    tokens.addTokens(expanded, " ,.-_/()!?:;'\"", "");
    tokens.removeEmptyStrings();

    int bestIdx = 0;
    int bestScore = -1;
    for (int i = 0; i < static_cast<int>(all.size()); ++i)
    {
        if (i == 11) continue; // Skip blank Init Clean Analog as RAG template
        const auto& p = all[static_cast<size_t>(i)];
        juce::String hayName = p.name.toLowerCase();
        juce::String hayCat  = p.category.toLowerCase();
        juce::String hayDesc = p.description.toLowerCase();

        int score = 0;
        for (const auto& tok : tokens)
        {
            if (tok.length() < 2) continue;
            if (hayName.contains(tok)) score += 6;
            if (hayCat.contains(tok))  score += 5;
            if (hayDesc.contains(tok)) score += 2;
        }
        if (score > bestScore)
        {
            bestScore = score;
            bestIdx = i;
        }
    }
    return bestScore > 0 ? bestIdx : -1;
}

juce::var GeminiClient::mergePatchOverlay(const juce::var& basePatch, const juce::var& aiOverlay)
{
    if (!basePatch.isObject()) return aiOverlay;
    if (!aiOverlay.isObject()) return basePatch;

    auto* outRoot = new juce::DynamicObject();
    auto* baseObj = basePatch.getDynamicObject();
    auto* ovObj   = aiOverlay.getDynamicObject();

    for (const auto& kv : baseObj->getProperties())
        outRoot->setProperty(kv.name, kv.value);
    for (const auto& kv : ovObj->getProperties())
        if (kv.name.toString() != "params")
            outRoot->setProperty(kv.name, kv.value);

    auto* mergedParams = new juce::DynamicObject();
    if (auto* bp = baseObj->getProperty("params").getDynamicObject())
        for (const auto& kv : bp->getProperties())
            mergedParams->setProperty(kv.name, kv.value);
    if (auto* op = ovObj->getProperty("params").getDynamicObject())
        for (const auto& kv : op->getProperties())
            mergedParams->setProperty(kv.name, kv.value);

    outRoot->setProperty("params", juce::var(mergedParams));
    return juce::var(outRoot);
}

static juce::String normalizeBilingualText(const juce::String& s)
{
    return s.toLowerCase()
        .replace(juce::String::fromUTF8("\xC4\xB1"), "i")
        .replace(juce::String::fromUTF8("\xC4\xB0"), "i")
        .replace(juce::String::fromUTF8("\xC5\x9F"), "s")
        .replace(juce::String::fromUTF8("\xC5\x9E"), "s")
        .replace(juce::String::fromUTF8("\xC4\x9F"), "g")
        .replace(juce::String::fromUTF8("\xC4\x9E"), "g")
        .replace(juce::String::fromUTF8("\xC3\xBC"), "u")
        .replace(juce::String::fromUTF8("\xC3\x9C"), "u")
        .replace(juce::String::fromUTF8("\xC3\xB6"), "o")
        .replace(juce::String::fromUTF8("\xC3\x96"), "o")
        .replace(juce::String::fromUTF8("\xC3\xA7"), "c")
        .replace(juce::String::fromUTF8("\xC3\x87"), "c");
}

static int parseAiSynthModelValue(const juce::var& v)
{
    if (v.isInt() || v.isInt64() || v.isDouble())
    {
        int id = static_cast<int>(std::round(static_cast<double>(v)));
        if (id >= 0 && id < static_cast<int>(Model_Count)) return id;
    }
    else if (v.isString())
    {
        juce::String low = normalizeBilingualText(v.toString()).removeCharacters(" _-");
        if (low.contains("oracle") || low.contains("prophet")) return Model_OracleV;
        if (low.contains("helios") || low.contains("jupiter") || low.contains("jp8")) return Model_Helios8;
        if (low.contains("solstice") || low.contains("cs80")) return Model_Solstice80;
        if (low.contains("aurelia") || low.contains("juno") || low.contains("106")) return Model_Aurelia106;
        if (low.contains("titanx8") || low.contains("obx8") || low.contains("oberheimx8") || low.contains("cem3320")) return Model_TitanX8;
        if (low.contains("titan") || low.contains("obxa") || low.contains("oberheim")) return Model_TitanXa;
        if (low.contains("grandmother") || low.contains("grandm") || low.contains("grandmodular") || low.contains("905spring")) return Model_GrandM;
        if (low.contains("polybrute") || low.contains("brute12") || low.contains("morphee") || low.contains("metalizer") || low.contains("steinerparker") || low.contains("fulltouch")) return Model_Brute12;
        if (low.contains("magneom1") || low.contains("ondemagnetique") || low == "om1" || low.contains("om1cassette") || low.contains("cassettesynth") || low.contains("kasetsynth")) return Model_MagneOM1;
        if (low.contains("substation") || low.contains("bassstation") || low.contains("novation") || low.contains("swifty") || low.contains("afxstation") || low.contains("afxmode") || low == "bs2" || low == "bsii") return Model_SubStationII;
        if (low.contains("colossus") || low.contains("system55") || low.contains("moogmodular") || low.contains("modular55") || low.contains("914ffb") || low.contains("960seq")) return Model_Colossus55;
        if (low.contains("monolith") || low.contains("minimoog") || low.contains("moog") || low.contains("modeld")) return Model_MonolithD;
        if (low.contains("patchwerk") || low.contains("2600")) return Model_Patchwerk2600;
        if (low.contains("hexa") || low.contains("polysix") || low.contains("poly6") || low.contains("ps6")) return Model_Hexa6;
        if (low.contains("meridian") || low.contains("korgm1") || low == "m1" || low.contains("m1workstation") || low.contains("piano16") || low.contains("organ2")) return Model_MeridianM1;
        if (low.contains("viper") || low.contains("ms20") || low.contains("korg")) return Model_Viper20;
        if (low.contains("acidline") || low.contains("303")) return Model_Acidline303;
        if (low.contains("hypertwin") || low.contains("supergemini") || low.contains("super6") || low.contains("super8") || low.contains("udo") || low.contains("binaural") || low.contains("ssi2144")) return Model_HyperTwin;
        if (low.contains("phasez1") || low.contains("cz101") || low.contains("cz1000") || low.contains("cz5000") || low.contains("casio") || low.contains("phasedistortion")) return Model_PhaseZ1;
        if (low.contains("pulse101") || low.contains("sh101") || low.contains("101")) return Model_Pulse101;
        if (low.contains("modelv") || low.contains("chimera") || low.contains("vocal")) return Model_ModelV;
        if (low.contains("nomad") || low.contains("odyssey")) return Model_NomadII;
        if (low.contains("vektor") || low.contains("dx7") || low.contains("yamahadx")) return Model_Vektor7;
        if (low.contains("clavier") || low.contains("synclavier") || low.contains("ned")) return Model_ClavierII;
        if (low.contains("pageiix") || low.contains("fairlight") || low.contains("cmi")) return Model_PageIIx;
        if (low.contains("linear50") || low.contains("d50") || low.contains("fantasia") || low.contains("pizzagogo")) return Model_Linear50;
        if (low.contains("virtuoso") || low.contains("vl1") || low.contains("yamahavl") || low.contains("virtualacoustic")) return Model_VirtuosoVL1;
        if (low.contains("cobalt") || low.contains("ppg") || low.contains("wave22") || low.contains("wave2.2") || low.contains("wolfgangpalm")) return Model_Cobalt22;
        if (low.contains("clavinet") || low.contains("hohner") || low == "clav" || low.contains("clavd6") || low.contains("superstition")) return Model_Clav;
        if (low.contains("larus") || low.contains("default")) return Model_LarusDefault;
    }
    return -1;
}

int GeminiClient::selectBestSynthModelForPrompt(const juce::String& userPrompt, const juce::var& patchJson)
{
    const juce::String low = normalizeBilingualText(userPrompt);
    const juce::String compact = low.removeCharacters(" _-");

    // 1. Direct explicit synth / iconic hardware match in user prompt (always wins!)
    if (compact.contains("clavinet") || low.contains("klavinet") || low.contains("hohner") || compact.contains("clavd6")
        || low.contains("clav d6") || low.contains("superstition") || low.contains("funk clav") || low.contains("auto wah clav")
        || low.contains("autowah clav") || low.contains("mutron clav") || low.contains("mu-tron clav")
        || low == "clav" || low.startsWith("clav ") || low.endsWith(" clav") || low.contains(" clav "))
        return Model_Clav;
    if (compact.contains("hypertwin") || low.contains("hyper twin") || compact.contains("supergemini") || low.contains("super gemini")
        || compact.contains("super6") || compact.contains("super8") || low.contains("udo ") || low.endsWith(" udo") || low == "udo"
        || low.contains("binaural") || low.contains("super-wave") || low.contains("superwave") || low.contains("ssi2144")
        || low.contains("george hearn"))
        return Model_HyperTwin;
    if (compact.contains("cz101") || compact.contains("cz1000") || compact.contains("cz3000") || compact.contains("cz5000")
        || low.contains("casio") || low.contains("phase z1") || compact.contains("phasez1")
        || low.contains("phase distortion") || low.contains("faz bozma") || low.contains("dcw ")
        || low.contains("fairy tale bell") || low.contains("cz brass"))
        return Model_PhaseZ1;
    if (compact.contains("bassstation") || compact.contains("substation") || low.contains("novation")
        || low.contains("swifty") || compact.contains("afxstation") || low.contains("afx mode") || low.contains("afx mod")
        || low.contains("aphex twin bass") || low.contains("osc filter mod") || low.contains("paraphonic bass")
        || low == "bs2" || low.startsWith("bs2 ") || low.endsWith(" bs2") || low.contains(" bs2 ")
        || low == "bsii" || low.contains(" bsii"))
        return Model_SubStationII;
    if (compact.contains("sh101") || low.contains("pulse 101") || compact.contains("pulse101"))
        return Model_Pulse101;
    if (compact.contains("tb303") || low.contains("303") || low.contains("acidline") || low.contains("acid") || low.contains("asit") || low.contains("squelch"))
        return Model_Acidline303;
    if (compact.contains("ppgwave") || low.contains("ppg ") || low.endsWith(" ppg") || low == "ppg"
        || compact.contains("wave22") || low.contains("wave 2.2") || low.contains("cobalt 2.2") || compact.contains("cobalt22")
        || low.contains("wolfgang palm") || low.contains("8-bit wavetable") || low.contains("8 bit wavetable")
        || low.contains("glass choir") || low.contains("tears for fears") || low.contains("thomas dolby"))
        return Model_Cobalt22;
    if (compact.contains("polybrute") || compact.contains("brute12") || low.contains("brute 12")
        || low.contains("arturia poly") || low.contains("morphee") || low.contains("metalizer")
        || low.contains("brute factor") || low.contains("steiner parker") || low.contains("steiner-parker")
        || low.contains("fulltouch") || low.contains("full touch"))
        return Model_Brute12;
    if (compact.contains("ondemagnetique") || compact.contains("magneom1") || low.contains("magne om")
        || low.contains("om-1") || low == "om1" || low.startsWith("om1 ") || low.endsWith(" om1") || low.contains(" om1 ")
        || low.contains("cassette synth") || low.contains("kaset synth") || low.contains("kasetli") || low.contains("cassette tape")
        || low.contains("tape loop") || low.contains("kaset") || low.contains("mellotron") || low.contains("ondes martenot")
        || low.contains("cristal baschet") || low.contains("am radio") || low.contains("am radyo")
        || low.contains("worn tape") || low.contains("haunted tape") || low.contains("experimental tape") || low.contains("deneysel kaset"))
        return Model_MagneOM1;
    if (compact.contains("grandmother") || compact.contains("grandm") || low.contains("grand m")
        || compact.contains("grandmodular") || low.contains("grand modular") || low.contains("905 spring")
        || low.contains("spring reverb moog") || low.contains("moog spring") || low.contains("semi-modular moog")
        || low.contains("semi modular moog") || low.contains("cp3 mixer") || low.contains("cp3 feedback"))
        return Model_GrandM;
    if (compact.contains("system55") || low.contains("system 55") || low.contains("colossus 55") || compact.contains("colossus55")
        || low.contains("moog modular") || low.contains("modular moog") || low.contains("moduler moog")
        || low.contains("fixed filter bank") || low.contains("914 ") || low.contains("904a") || low.contains("904c")
        || low.contains("960 seq") || low.contains("960 sequenc") || low.contains("cp3a")
        || low.contains("berlin school") || low.contains("tangerine dream") || low.contains("klaus schulze")
        || low.contains("wendy carlos") || low.contains("switched on") || low.contains("keith emerson")
        || low.contains("clockwork orange"))
        return Model_Colossus55;
    if (low.contains("minimoog") || low.contains("moog") || low.contains("model d") || low.contains("monolith"))
        return Model_MonolithD;
    if (low.contains("juno") || low.contains("aurelia"))
        return Model_Aurelia106;
    if (compact.contains("cs80") || low.contains("solstice") || low.contains("vangelis") || low.contains("blade runner") || low.contains("bladerunner"))
        return Model_Solstice80;
    if (low.contains("jupiter") || compact.contains("jp8") || low.contains("helios"))
        return Model_Helios8;
    if (low.contains("prophet") || low.contains("sequential") || low.contains("oracle"))
        return Model_OracleV;
    if (compact.contains("obx8") || low.contains("ob-x8") || low.contains("ob x8") || compact.contains("titanx8")
        || low.contains("titan x8") || low.contains("oberheim x8") || low.contains("sem 12db") || low.contains("sem notch")
        || low.contains("cem3320") || low.contains("page 2 oberheim"))
        return Model_TitanX8;
    if (low.contains("oberheim") || compact.contains("obxa") || low.contains("titan") || low.contains("van halen"))
        return Model_TitanXa;
    if (compact.contains("polysix") || low.contains("poly six") || low.contains("poly 6")
        || low.contains("hexa 6") || compact.contains("hexa6") || low.contains("ssm2044")
        || low.contains("bbd ensemble") || low.contains("ensemble string") || low.contains("solina"))
        return Model_Hexa6;
    if (compact.contains("korgm1") || low.contains("korg m1") || low.contains("meridian m1")
        || compact.contains("meridianm1") || low.contains(" m1 ") || low.startsWith("m1 ") || low.endsWith(" m1")
        || low.contains("piano 16") || low.contains("house piano") || low.contains("90s house")
        || low.contains("organ 2") || low.contains("house organ") || low.contains("robin s")
        || low.contains("show me love") || low.contains("m1 universe") || low.contains("m1 lore")
        || low.contains("pan flute") || low.contains("pan flut"))
        return Model_MeridianM1;
    if (compact.contains("ms20") || low.contains("korg") || low.contains("viper"))
        return Model_Viper20;
    if (low.contains("2600") || low.contains("patchwerk"))
        return Model_Patchwerk2600;
    if (compact.contains("sh101") || low.contains("101") || low.contains("pulse 101"))
        return Model_Pulse101;
    if (low.contains("odyssey") || low.contains("nomad") || low.contains("duophonic") || low.contains("duofonik"))
        return Model_NomadII;
    if (low.contains("synclavier") || low.contains("clavier") || low.contains("beat it")
        || low.contains("gong") || low.contains("glass harp") || low.contains("cam arp")
        || low.contains("24-harmonic") || low.contains("24 harmonic") || low.contains("partial timbre")
        || low.contains("additive fm"))
        return Model_ClavierII;
    // Explicit Yamaha VL1 hardware requests MUST precede Fairlight's generic "shakuhachi" trigger!
    if (compact.contains("vl1") || low.contains("virtuoso") || low.contains("virtual acoustic")
        || low.contains("yamaha vl") || low.contains("breath controller") || low.contains("waveguide"))
        return Model_VirtuosoVL1;
    if (low.contains("fairlight") || compact.contains("pageiix") || low.contains("page iix")
        || low.contains("cmi") || low.contains("orch5") || low.contains("orchestra hit")
        || low.contains("orkestra hit") || low.contains("arr1") || low.contains("sararr")
        || low.contains("shakuhachi") || low.contains("kate bush") || low.contains("art of noise"))
        return Model_PageIIx;
    if (low.contains("saxophone") || low.contains("saksafon")
        || low.contains("tenor sax") || low.contains("alto sax") || low.contains("clarinet") || low.contains("klarnet")
        || low.contains("solo trumpet") || low.contains("jazz trumpet") || low.contains("trompet")
        || low.contains("french horn") || low.contains("korno") || low.contains("solo violin")
        || low.contains("bowed violin") || low.contains("keman") || low.contains("concert flute")
        || low.contains("ney ") || low.endsWith(" ney"))
        return Model_VirtuosoVL1;
    if (compact.contains("d50") || compact.contains("linear50") || low.contains("linear 50")
        || low.contains("roland d-50") || low.contains("roland d50") || low.contains("la synth")
        || low.contains("linear arithmetic") || low.contains("fantasia") || low.contains("pizzagogo")
        || low.contains("staccato heaven") || low.contains("digital native") || low.contains("soundtrack pad")
        || low.contains("bell pad") || low.contains("canli bell pad") || low.contains("enya"))
        return Model_Linear50;
    if (compact.contains("dx7") || low.contains("vektor") || low.contains("yamaha dx")
        || low.contains("tubular bell") || low.contains("lately bass") || low.contains("solid bass")
        || low.contains("fm piano") || low.contains("fm piyano") || low.contains("fm brass")
        || low.contains("fm bass") || low.contains("fm bas") || low.contains("fm bell")
        || low.contains("epiano") || low.contains("e-piano") || low.contains("electric piano")
        || low.contains("elektrik piyano") || low.contains("rhodes"))
        return Model_Vektor7;
    if (compact.contains("modelv") || low.contains("model v") || low.contains("chimera")
        || low.contains("singing") || low.contains("sarki") || low.contains("insan sesi")
        || low.contains("konusan") || low.contains("speak") || low.contains("tts")
        || low.contains("beatbox") || low.contains("whisper") || low.contains("fisilti") || low.contains("opera")
        || low.contains("songbird") || low.contains("whale") || low.contains("balina")
        || low.contains("alligator") || low.contains("elephant") || low.contains("seal ")
        || low.contains("vocal synth") || low.contains("vokal synth"))
        return Model_ModelV;
    if (low.contains("larus default") || low.contains("serum"))
        return Model_LarusDefault;

    // 2. Check if Gemini explicitly selected a specific classic synth (1..10) in root OR params!
    int aiChoice = -1;
    int engA = Engine_Analog;
    int polyMode = 0;
    bool hasChorus = false;
    bool hasDist = false;
    double fltRes = 0.0;
    if (auto* rootObj = patchJson.getDynamicObject())
    {
        for (const char* k : { "synth_model", "synthModel", "synth", "instrument" })
            if (rootObj->hasProperty(k)) { aiChoice = parseAiSynthModelValue(rootObj->getProperty(k)); if (aiChoice >= 0) break; }

        if (auto* params = rootObj->getProperty("params").getDynamicObject())
        {
            if (params->hasProperty("synth_model"))
            {
                int pChoice = parseAiSynthModelValue(params->getProperty("synth_model"));
                if (pChoice >= 0) aiChoice = pChoice;
            }
            if (params->hasProperty("osca_engine"))
                engA = static_cast<int>(std::round(static_cast<double>(params->getProperty("osca_engine"))));
            if (params->hasProperty("poly_mode"))
                polyMode = static_cast<int>(std::round(static_cast<double>(params->getProperty("poly_mode"))));
            if (params->hasProperty("fx_chorus_on"))
                hasChorus = static_cast<double>(params->getProperty("fx_chorus_on")) >= 0.5;
            if (params->hasProperty("fx_dist_on"))
                hasDist = static_cast<double>(params->getProperty("fx_dist_on")) >= 0.5;
            if (params->hasProperty("flt_res"))
                fltRes = static_cast<double>(params->getProperty("flt_res"));
        }
    }

    // If Gemini already deliberately chose one of the 10 classic synths, trust Gemini!
    if (aiChoice > 0 && aiChoice < static_cast<int>(Model_Count))
        return aiChoice;

    // Vocal / Choir / Singing / Voice prompts route to Model V (CHIMERA Physical Vocal Synth)!
    if ((low.contains("choir") || low.contains("koro") || low.contains("vocal") || low.contains("vokal")
         || low.contains("voice") || low.contains("singer") || low.contains("soprano") || low.contains("tenor"))
        && !low.contains("granular") && !low.contains("additive"))
        return Model_ModelV;

    // Classic FM Bell / Chime / Marimba / Slap Bass / Tine Keys -> Vektor 7 (6-Op DX7)!
    if (low.contains("bell") || low.contains("can ") || low.endsWith(" can") || low.contains("chime")
        || low.contains("marimba") || low.contains("vibraphone") || low.contains("slap bass")
        || low.contains("slap bas") || low.contains("tine"))
        return Model_Vektor7;

    // Sample & Hold / Hard Sync Lead -> Nomad II (ARP Odyssey Mk3)!
    if (low.contains("sample and hold") || low.contains("sample & hold") || low.contains("s&h")
        || low.contains("hard sync") || low.contains("sync lead"))
        return Model_NomadII;

    // 3. Strong modern/multi-engine prompts belong on Larus Default (6-Engine Flagship)!
    const bool wantsModernMultiEngine =
           low.contains("dubstep") || low.contains("riddim") || low.contains("wobble") || low.contains("growl")
        || low.contains("neuro") || low.contains("future bass") || low.contains("hyperpop") || low.contains("edm")
        || low.contains("wavetable") || low.contains("piyano") || low.contains("piano")
        || low.contains("kalimba") || low.contains("gitar") || low.contains("guitar") || low.contains("harp")
        || low.contains("baglama") || low.contains("kanun") || low.contains("ud ") || low.contains("sitar")
        || low.contains("organ") || low.contains("org ") || low.contains("flute") || low.contains("flut") || low.contains("ney")
        || low.contains("granular") || low.contains("chiptune") || low.contains("8-bit") || low.contains("atari")
        || low.contains("donk") || low.contains("reese") || low.contains("808") || low.contains("trap")
        || low.contains("supersaw") || low.contains("trance");
    if (wantsModernMultiEngine)
        return Model_LarusDefault;

    // If Gemini chose a specialized Larus engine (FM / Physical / Additive / Granular), keep Larus Default!
    if (engA == Engine_FM || engA == Engine_Physical || engA == Engine_Additive || engA == Engine_Granular)
        return Model_LarusDefault;

    // 4. Smart Musical/Genre Auto-Routing to the Best Classic Analog Hardware Synth!
    const bool wantsBass = low.contains("bass") || low.contains(" bas ") || low.startsWith("bas ") || low.endsWith(" bas") || low.contains("sub");
    const bool wantsPad  = low.contains("pad") || low.contains("strings") || low.contains("yayli") || low.contains("ambient") || low.contains("atmosfer");
    const bool wantsBrass= low.contains("brass") || low.contains("bakir") || low.contains("horn") || low.contains("trompet");
    const bool wantsLead = low.contains("lead") || low.contains("solo");

    if (low.contains("industrial") || low.contains("screaming") || low.contains("agresif") || low.contains("aggress")
        || low.contains("kirli") || low.contains("dirty") || low.contains("gritty") || low.contains("ebm")
        || (low.contains("techno") && (wantsBass || hasDist || fltRes > 0.55)))
        return Model_Viper20;

    if (low.contains("modular") || low.contains("moduler") || low.contains("ring mod") || low.contains("sci-fi")
        || low.contains("scifi") || low.contains("uzay") || low.contains("laser") || low.contains("experimental") || low.contains("deneysel"))
        return Model_Patchwerk2600;

    if (low.contains("electro") || low.contains("rave") || low.contains("house bass") || low.contains("snappy bass")
        || (wantsBass && low.contains("pluck")))
        return Model_Pulse101;

    if ((wantsBrass || wantsPad) && (low.contains("cinematic") || low.contains("sinematik") || low.contains("epic")
        || low.contains("film") || low.contains("emotional") || low.contains("duygusal") || low.contains("swell")))
        return Model_Solstice80;

    if (wantsBrass && (low.contains("wide") || low.contains("genis") || low.contains("stadium") || low.contains("big") || low.contains("rock") || low.contains("80s")))
        return Model_TitanXa;

    if (low.contains("lofi") || low.contains("lo-fi") || low.contains("vhs") || low.contains("chorus")
        || low.contains("dreamy") || low.contains("ruya") || low.contains("nostalg") || low.contains("chill")
        || (wantsPad && (low.contains("warm") || low.contains("sicak") || low.contains("soft") || low.contains("yumusak") || hasChorus)))
        return Model_Aurelia106;

    if (low.contains("synthwave") || low.contains("outrun") || low.contains("retrowave") || low.contains("italo")
        || low.contains("disco") || low.contains("80s") || low.contains("80ler") || low.contains("pop"))
        return (wantsBass && !wantsPad) ? Model_Pulse101 : Model_Helios8;

    if (wantsBass || (wantsLead && (polyMode >= 1 || low.contains("funk") || low.contains("glide") || low.contains("mono") || low.contains("fat") || low.contains("kalin"))))
        return Model_MonolithD;

    if (wantsBrass || wantsPad || low.contains("analog") || low.contains("vintage") || low.contains("70s") || low.contains("sync") || low.contains("poly"))
        return Model_OracleV;

    return Model_LarusDefault;
}

int GeminiClient::selectBestSynthModelForAudio(const AudioAnalysisReport& rep, const juce::String& extraHint, const juce::var& patchJson)
{
    if (extraHint.trim().isNotEmpty())
    {
        int hinted = selectBestSynthModelForPrompt(extraHint, patchJson);
        if (hinted > 0) return hinted;
    }

    // Check if Gemini already chose a specific classic synth (1..10)
    if (auto* rootObj = patchJson.getDynamicObject())
    {
        if (rootObj->hasProperty("synth_model"))
        {
            int c = parseAiSynthModelValue(rootObj->getProperty("synth_model"));
            if (c > 0) return c;
        }
        if (auto* params = rootObj->getProperty("params").getDynamicObject())
        {
            if (params->hasProperty("synth_model"))
            {
                int c = parseAiSynthModelValue(params->getProperty("synth_model"));
                if (c > 0) return c;
            }
        }
    }

    if (!rep.valid) return Model_LarusDefault;
    // Metallic / Inharmonic / Bell -> Vektor 7 (6-Op DX7 FM Engine)! Plucked Acoustic -> Larus Default (Physical)
    if (rep.inharmonicity > 0.25f || rep.soundFamily.containsIgnoreCase("Bell"))
        return Model_Vektor7;
    if (rep.soundFamily.containsIgnoreCase("Pluck"))
        return Model_LarusDefault;
    // Warm/Dark harmonic mono bass -> Minimoog Monolith D (or Acidline 303 if bright/percussive squelch)
    if (rep.isBass())
        return (rep.isPercussive && rep.estimatedCutoffHz > 1400.0f) ? Model_Acidline303 : Model_MonolithD;
    // Lush wide stereo slow-attack analog pad -> Aurelia 106 (Juno chorus pad) or Helios 8 (brighter strings)
    if (rep.soundFamily == "Pad / Strings")
        return (rep.estimatedCutoffHz < 2200.0f) ? Model_Aurelia106 : Model_Helios8;
    // Warm analog poly keys / brass -> Oracle V
    if (rep.inharmonicity < 0.22f && rep.estimatedCutoffHz < 3800.0f)
        return Model_OracleV;
    return Model_LarusDefault;
}

void GeminiClient::enforceTextPromptGuardrails(juce::var& patchJson, const juce::String& userPrompt)
{
    if (!patchJson.isObject()) return;
    auto* rootObj = patchJson.getDynamicObject();
    if (!rootObj) return;
    auto* params = rootObj->getProperty("params").getDynamicObject();
    if (!params) return;

    // Auto-route to the SINGLE BEST synthesizer in the 14-synth Larus Lab library for this prompt!
    const int bestModel = selectBestSynthModelForPrompt(userPrompt, patchJson);
    rootObj->setProperty("synth_model", bestModel);
    params->setProperty("synth_model", bestModel);

    juce::String low = normalizeBilingualText(userPrompt);

    auto getNum = [&](const char* k, double fb) -> double
    {
        if (!params->hasProperty(k)) return fb;
        auto v = params->getProperty(k);
        if (v.isDouble() || v.isInt() || v.isInt64()) return static_cast<double>(v);
        if (v.isBool()) return static_cast<bool>(v) ? 1.0 : 0.0;
        return fb;
    };

    const bool wantsDist = low.contains("dist") || low.contains("overdrive") || low.contains("grit")
                        || low.contains("agresif") || low.contains("aggress") || low.contains("sert")
                        || low.contains("kirli") || low.contains("dirty") || low.contains("acid")
                        || low.contains("asit") || low.contains("dubstep") || low.contains("growl")
                        || low.contains("industrial") || low.contains("heavy") || low.contains("metal")
                        || low.contains("fuzz") || low.contains("crush") || low.contains("reese")
                        || low.contains("crunch") || low.contains("saturat") || low.contains("tube")
                        || low.contains("tape") || low.contains("lofi") || low.contains("lo-fi")
                        || low.contains("cyberpunk") || low.contains("techno") || low.contains("phonk")
                        || low.contains("neuro") || low.contains("braam") || low.contains("8-bit")
                        || low.contains("chiptune") || low.contains("rock") || low.contains("guitar");
    if (!wantsDist)
    {
        params->setProperty("fx_dist_on", 0);
        // Preserve flt_drive on Vektor 7 (Op6 FM Feedback), Clavier II (Air Sheen), Hexa 6 (SSM2044 OTA), Page IIx (8-Bit DAC), Linear 50 (1987 DAC Warmth), Meridian M1 (PCM54HP DAC Punch), Virtuoso VL1 (Scream/Overblow), Colossus 55 (CP3A Discrete Mixer Overdrive), Cobalt 2.2 (SSM2044 OTA Drive), Phase Z1 (NEC uPD933 14-Bit DAC), Hyper Twin (SSI2144 Analog Drive), Clav (Mu-Tron Wah Sens), and Model V (Vocal Fry)!
        if (bestModel != Model_Vektor7 && bestModel != Model_ClavierII && bestModel != Model_Hexa6 && bestModel != Model_PageIIx && bestModel != Model_Linear50 && bestModel != Model_MeridianM1 && bestModel != Model_VirtuosoVL1 && bestModel != Model_Colossus55 && bestModel != Model_Cobalt22 && bestModel != Model_PhaseZ1 && bestModel != Model_HyperTwin && bestModel != Model_Clav && bestModel != Model_ModelV && getNum("flt_drive", 0.0) > 0.25)
            params->setProperty("flt_drive", 0.12);
    }

    const bool wantsNoise = low.contains("noise") || low.contains("gurultu") || low.contains("vinyl")
                         || low.contains("plak") || low.contains("tape") || low.contains("vhs")
                         || low.contains("lofi") || low.contains("lo-fi") || low.contains("flut")
                         || low.contains("ney") || low.contains("breath") || low.contains("wind")
                         || low.contains("ruzgar") || low.contains("air") || low.contains("hihat")
                         || low.contains("snare") || low.contains("perc") || low.contains("fx")
                         || low.contains("riser") || low.contains("sweep") || low.contains("chime")
                         || low.contains("ocean") || low.contains("rain") || low.contains("dust");
    if (!wantsNoise && bestModel != Model_Clav)
        params->setProperty("noise_on", 0);

    // Protect bass register without forcing unwanted sub onto acoustic/upright/slap bass
    const bool wantsBass = low.contains("bass") || low.contains(" bas ") || low.startsWith("bas ") || low.endsWith(" bas")
                        || low.contains("808") || low.contains("sub") || low.contains("reese");
    const bool wantsSub  = low.contains("sub") || low.contains("808");
    if (wantsBass && !low.contains("bell") && !low.contains("pad"))
    {
        if (getNum("osca_oct", 0.0) > 0.0)
            params->setProperty("osca_oct", -1);
        if (wantsSub && getNum("sub_on", 0.0) < 0.5)
        {
            params->setProperty("sub_on", 1);
            params->setProperty("sub_shape", 0);
            params->setProperty("sub_oct", -1);
            params->setProperty("sub_level", 0.44);
            params->setProperty("sub_direct", 1);
        }
    }

    // Never allow a dead-silent patch where all sound sources are off
    if (getNum("osca_on", 1.0) < 0.5 && getNum("oscb_on", 0.0) < 0.5
        && getNum("sub_on", 0.0) < 0.5 && getNum("noise_on", 0.0) < 0.5)
    {
        params->setProperty("osca_on", 1);
    }
}

juce::String GeminiClient::summarizePatchSignature(const juce::var& patchJson)
{
    if (!patchJson.isObject()) return {};
    auto* root = patchJson.getDynamicObject();
    auto* params = root ? root->getProperty("params").getDynamicObject() : nullptr;
    if (!params) return {};

    auto getI = [&](const char* k, int fb) -> int
    {
        if (!params->hasProperty(k)) return fb;
        return static_cast<int>(std::round(static_cast<double>(params->getProperty(k))));
    };
    static const char* kEngNames[6] = { "Analog", "Wavetable", "FM", "Physical", "Additive", "Granular" };
    static const char* kFltNames[8] = { "LP12", "LP24", "HP12", "HP24", "BP12", "Notch", "Comb", "Formant" };

    juce::String name = patchJson.getProperty("name", "Patch").toString();
    int sm = juce::jlimit(0, static_cast<int>(Model_Count) - 1, getI("synth_model", 0));
    int eA = juce::jlimit(0, 5, getI("osca_engine", 0));
    int eB = juce::jlimit(0, 5, getI("oscb_engine", 1));
    bool bOn = getI("oscb_on", 0) != 0;
    int fm = juce::jlimit(0, 7, getI("flt_mode", 0));
    juce::StringArray fxList;
    if (getI("fx_chorus_on", 0))  fxList.add("Chorus");
    if (getI("fx_dist_on", 0))    fxList.add("Dist");
    if (getI("fx_phaser_on", 0))  fxList.add("Phaser");
    if (getI("fx_delay_on", 0))   fxList.add("Delay");
    if (getI("fx_reverb_on", 0))  fxList.add("Reverb");
    if (getI("fx_vhs_on", 0))     fxList.add("VHS");
    if (getI("fx_ott_on", 0))     fxList.add("OTT");
    if (getI("fx_shimmer_on", 0)) fxList.add("Shimmer");
    if (getI("fx_pump_on", 0))    fxList.add("Pump");

    juce::String sig = name + " [" + getSynthModelProfile(sm).name + " | OscA=" + kEngNames[eA];
    if (bOn) sig += "+OscB=" + juce::String(kEngNames[eB]);
    sig += ", Flt=" + juce::String(kFltNames[fm]);
    if (fxList.size() > 0) sig += ", FX=" + fxList.joinIntoString("+");
    sig += "]";
    return sig;
}

void GeminiClient::recordRecentDesign(const juce::var& patchJson)
{
    juce::String sig = summarizePatchSignature(patchJson);
    if (sig.isEmpty()) return;
    const juce::ScopedLock sl(lock);
    recentDesigns.push_back(sig);
    if (recentDesigns.size() > 6)
        recentDesigns.erase(recentDesigns.begin());
}

juce::String GeminiClient::buildAntiRepetitionHint() const
{
    const juce::ScopedLock sl(lock);
    if (recentDesigns.empty()) return {};
    juce::String out = "RECENTLY GENERATED IN THIS SESSION (DO NOT repeat these same names or exact engine/filter/FX clichés — innovate with a genuinely fresh synthesis approach!):\n";
    for (const auto& s : recentDesigns)
        out += "- " + s + "\n";
    return out;
}

void GeminiClient::enhanceProfessionalPatchQuality(juce::var& patchJson, const juce::String& /*userPrompt*/)
{
    if (!patchJson.isObject()) return;
    auto* root = patchJson.getDynamicObject();
    if (!root) return;
    auto* params = root->getProperty("params").getDynamicObject();
    if (!params) return;

    auto getNum = [&](const char* k, double fb) -> double
    {
        if (!params->hasProperty(k)) return fb;
        auto v = params->getProperty(k);
        if (v.isDouble() || v.isInt() || v.isInt64()) return static_cast<double>(v);
        if (v.isBool()) return static_cast<bool>(v) ? 1.0 : 0.0;
        return fb;
    };

    auto isModSlotUsed = [&](int slot) -> bool
    {
        juce::String sk = "mod" + juce::String(slot) + "_src";
        juce::String dk = "mod" + juce::String(slot) + "_dst";
        return params->hasProperty(sk) && static_cast<int>(std::round(getNum(sk.toRawUTF8(), 0.0))) > 0
            && params->hasProperty(dk) && static_cast<int>(std::round(getNum(dk.toRawUTF8(), 0.0))) > 0;
    };

    // 1. Guarantee Velocity expressiveness if AI left Velocity completely unwired (makes keyboard playing immediately alive!)
    bool hasVelocityMod = false;
    bool hasMacroWired[4] = { false, false, false, false };
    for (int m = 1; m <= 8; ++m)
    {
        juce::String sk = "mod" + juce::String(m) + "_src";
        int src = static_cast<int>(std::round(getNum(sk.toRawUTF8(), 0.0)));
        if (src == ModSrc_Velocity) hasVelocityMod = true;
        if (src >= ModSrc_Macro1 && src <= ModSrc_Macro4)
            hasMacroWired[src - ModSrc_Macro1] = true;
    }

    if (!hasVelocityMod && getNum("flt_on", 1.0) >= 0.5)
    {
        for (int m = 1; m <= 4; ++m)
        {
            if (!isModSlotUsed(m))
            {
                params->setProperty("mod" + juce::String(m) + "_src", static_cast<int>(ModSrc_Velocity));
                params->setProperty("mod" + juce::String(m) + "_dst", static_cast<int>(ModDst_FltCutoff));
                params->setProperty("mod" + juce::String(m) + "_amt", 0.22);
                break;
            }
        }
    }

    // 2. Guarantee all 4 Smart Performance Macros (mod5..mod8) actually sculpt the sound if AI forgot to wire any!
    const bool isPhysicalA = (static_cast<int>(std::round(getNum("osca_engine", 0.0))) == Engine_Physical);
    const int kDefaultMacroDst[4] = {
        isPhysicalA ? ModDst_OscAWtPos : ModDst_FltCutoff,
        isPhysicalA ? ModDst_OscAWarp  : ModDst_OscAWtPos,
        isPhysicalA ? ModDst_OscADetune : ModDst_FltRes,
        ModDst_ReverbMix
    };
    static constexpr double kDefaultMacroAmt[4] = { 0.48, 0.42, 0.40, 0.42 };
    for (int k = 0; k < 4; ++k)
    {
        if (hasMacroWired[k]) continue;
        int slot = 5 + k;
        if (!isModSlotUsed(slot))
        {
            params->setProperty("mod" + juce::String(slot) + "_src", static_cast<int>(ModSrc_Macro1 + k));
            params->setProperty("mod" + juce::String(slot) + "_dst", kDefaultMacroDst[k]);
            params->setProperty("mod" + juce::String(slot) + "_amt", kDefaultMacroAmt[k]);
        }
    }

    // Ensure macroNames always exists with 4 expressive labels
    if (!root->hasProperty("macroNames") || !root->getProperty("macroNames").isArray())
    {
        juce::Array<juce::var> defNames;
        defNames.add("TONE"); defNames.add("MORPH"); defNames.add("RES"); defNames.add("SPACE");
        root->setProperty("macroNames", defNames);
    }
}

namespace
{
// Minimal zero-UI headless AudioProcessor used ONLY for ~4ms offline acoustic audition of AI patches!
class HeadlessAuditionProcessor : public juce::AudioProcessor
{
public:
    HeadlessAuditionProcessor()
        : juce::AudioProcessor(BusesProperties().withOutput("Output", juce::AudioChannelSet::stereo(), true))
    {}
    const juce::String getName() const override { return "LarusAudition"; }
    void prepareToPlay(double, int) override {}
    void releaseResources() override {}
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override {}
    juce::AudioProcessorEditor* createEditor() override { return nullptr; }
    bool hasEditor() const override { return false; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}
    void getStateInformation(juce::MemoryBlock&) override {}
    void setStateInformation(const void*, int) override {}
};
} // namespace

AuditionCritique GeminiClient::auditionAndCritiquePatch(const juce::var& patchJson, const juce::String& userPrompt)
{
    AuditionCritique c;
    if (!patchJson.isObject())
    {
        c.passed = false;
        c.flaws.add("Invalid JSON object.");
        return c;
    }

    juce::String low = userPrompt.toLowerCase()
        .replace(juce::String::fromUTF8("\xC4\xB1"), "i")
        .replace(juce::String::fromUTF8("\xC5\x9F"), "s")
        .replace(juce::String::fromUTF8("\xC4\x9F"), "g")
        .replace(juce::String::fromUTF8("\xC3\xBC"), "u")
        .replace(juce::String::fromUTF8("\xC3\xB6"), "o")
        .replace(juce::String::fromUTF8("\xC3\xA7"), "c");

    const bool wantsBass   = low.contains("bass") || low.contains(" bas ") || low.startsWith("bas ") || low.endsWith(" bas")
                          || low.contains("808") || low.contains("sub") || low.contains("reese") || low.contains("acid");
    const bool wantsPad    = low.contains("pad") || low.contains("ambient") || low.contains("yayli") || low.contains("strings")
                          || low.contains("choir") || low.contains("koro") || low.contains("cinematic") || low.contains("atmosfer")
                          || low.contains("brass") || low.contains("drone");
    const bool wantsPluck  = low.contains("pluck") || low.contains("gitar") || low.contains("guitar") || low.contains("harp")
                          || low.contains("kalimba") || low.contains("marimba") || low.contains("baglama") || low.contains("kanun")
                          || low.contains("staccato") || low.contains("perc");
    const bool wantsBright = low.contains("bright") || low.contains("parlak") || low.contains("supersaw") || low.contains("trance")
                          || low.contains("bell") || low.contains("can") || low.contains("crystal") || low.contains("kristal")
                          || low.contains("aggressive") || low.contains("agresif") || low.contains("hyper") || low.contains("modern")
                          || low.contains("cyberpunk") || low.contains("shimmer") || low.contains("sparkl");
    const bool wantsDark   = low.contains("dark") || low.contains("karanlik") || low.contains("warm") || low.contains("sicak")
                          || low.contains("mellow") || low.contains("lofi") || low.contains("lo-fi") || low.contains("deep")
                          || low.contains("derin") || low.contains("soft") || low.contains("yumusak");
    const bool wantsWide   = wantsPad || low.contains("wide") || low.contains("genis") || low.contains("lush")
                          || low.contains("stereo") || low.contains("supersaw") || low.contains("chorus") || low.contains("epic");

    // Lightweight offline 22.05 kHz stereo audition render (~4 ms!) — heap-allocated to stay safe on ThreadPool stacks!
    auto dummyProc = std::make_unique<HeadlessAuditionProcessor>();
    auto apvts     = std::make_unique<juce::AudioProcessorValueTreeState>(*dummyProc, nullptr, "AUDITION", createParameterLayout());
    auto engine    = std::make_unique<LarusSynthEngine>();
    const double sr = 22050.0;
    constexpr int blockSize = 256;
    engine->prepare(sr, blockSize);

    juce::String tmpName, tmpDesc;
    if (!FactoryPresets::applyFromJson(patchJson, *apvts, engine->getWavetableBank(), tmpName, tmpDesc, false))
    {
        c.passed = false;
        c.flaws.add("Patch had no valid parameters.");
        return c;
    }

    const int auditionModel = static_cast<int>(std::round(apvts->getRawParameterValue(ParamID::synthModel)->load()));
    if (auditionModel == Model_ModelV)
    {
        engine->getChimeraVocal().ensureInitialized();
        juce::String lyr = patchJson.getProperty("lyrics", "").toString().trim();
        int lg = static_cast<int>(std::round(static_cast<double>(patchJson.getProperty("lang", 0))));
        if (lyr.isNotEmpty()) engine->getChimeraVocal().setLyrics(lyr, juce::jlimit(0, 3, lg));
        if (patchJson.hasProperty("creature_idx"))
            engine->getChimeraVocal().setCreatureIndex(static_cast<int>(std::round(static_cast<double>(patchJson.getProperty("creature_idx", 0)))));
    }

    // Also load any customLfo1..3 MSEG curves into the audition engine
    for (int l = 0; l < 3; ++l)
    {
        juce::var lfoArr = patchJson.getProperty("customLfo" + juce::String(l + 1), juce::var());
        if (lfoArr.isArray() && lfoArr.size() >= 2)
        {
            const int n = std::min(32, lfoArr.size());
            std::vector<CustomLfoCurve::Point> pts;
            for (int i = 0; i < n; ++i)
                pts.push_back({ static_cast<float>(i) / static_cast<float>(n - 1),
                                juce::jlimit(0.0f, 1.0f, static_cast<float>(static_cast<double>(lfoArr[i]))) });
            engine->getCustomLfoCurve(l).setPoints(std::move(pts));
            if (auto* sp = apvts->getParameter(ParamID::lfoShape(l + 1)))
                sp->setValueNotifyingHost(sp->convertTo0to1(8.0f));
        }
    }

    const int numBlocks = wantsPad ? 76 : 48; // 0.88s for slow-bloom pads, 0.55s for bass/lead/pluck
    const int noteOffBlock = wantsPluck ? 14 : (wantsPad ? 62 : 34);
    juce::AudioBuffer<float> fullBuf(2, numBlocks * blockSize);
    juce::AudioBuffer<float> blk(2, blockSize);

    double sumSq = 0.0;
    float peak = 0.0f;

    for (int b = 0; b < numBlocks; ++b)
    {
        juce::MidiBuffer midi;
        if (b == 0)
        {
            if (wantsBass && !wantsPad)
                midi.addEvent(juce::MidiMessage::noteOn(1, 36, 0.90f), 0); // C2 Bass
            else if (wantsPad)
            {
                midi.addEvent(juce::MidiMessage::noteOn(1, 48, 0.85f), 0); // C3 minor chord
                midi.addEvent(juce::MidiMessage::noteOn(1, 51, 0.82f), 0);
                midi.addEvent(juce::MidiMessage::noteOn(1, 55, 0.82f), 0);
            }
            else
                midi.addEvent(juce::MidiMessage::noteOn(1, 60, 0.90f), 0); // C4 Lead/Pluck/Keys
        }
        else if (b == noteOffBlock)
        {
            if (wantsBass && !wantsPad)
                midi.addEvent(juce::MidiMessage::noteOff(1, 36), 0);
            else if (wantsPad)
            {
                midi.addEvent(juce::MidiMessage::noteOff(1, 48), 0);
                midi.addEvent(juce::MidiMessage::noteOff(1, 51), 0);
                midi.addEvent(juce::MidiMessage::noteOff(1, 55), 0);
            }
            else
                midi.addEvent(juce::MidiMessage::noteOff(1, 60), 0);
        }

        engine->renderBlock(blk, midi, *apvts, 124.0, 0.0, false);
        fullBuf.copyFrom(0, b * blockSize, blk, 0, 0, blockSize);
        fullBuf.copyFrom(1, b * blockSize, blk, 1, 0, blockSize);

        const float* L = blk.getReadPointer(0);
        const float* R = blk.getReadPointer(1);
        for (int i = 0; i < blockSize; ++i)
        {
            float a = std::max(std::abs(L[i]), std::abs(R[i]));
            if (a > peak) peak = a;
            sumSq += 0.5 * (static_cast<double>(L[i]) * L[i] + static_cast<double>(R[i]) * R[i]);
        }
    }

    const float rms = static_cast<float>(std::sqrt(sumSq / static_cast<double>(numBlocks * blockSize)));
    AudioAnalysisReport rep = AudioAnalyzer::analyzeBuffer(fullBuf, sr);

    c.peak         = peak;
    c.rms          = rms;
    c.cutoffHz     = rep.valid ? rep.estimatedCutoffHz : 0.0f;
    c.subBassRatio = rep.valid ? rep.subBassRatio : 0.0f;
    c.stereoWidth  = rep.valid ? rep.stereoWidth : 0.0f;
    c.attackSec    = rep.valid ? rep.attackSec : 0.0f;
    c.sustainLevel = rep.valid ? rep.sustainLevel : 0.0f;

    // Evaluate objective studio acoustic flaws vs. user prompt
    if (peak < 0.08f || rms < 0.010f)
        c.flaws.add("Rendered sound is TOO QUIET/WEAK (peak=" + juce::String(peak, 2) + ", rms=" + juce::String(rms, 3)
                    + "). Raise osca_level (0.68..0.78), oscb_level (0.35..0.55), check filter cutoff is not closed too low, and ensure ENV1/Filter routing passes strong audio!");

    if (wantsBass && !wantsPad && rep.valid && rep.subBassRatio < 0.22f)
        c.flaws.add("Bass sound lacks sub-bass weight (only " + juce::String(static_cast<int>(rep.subBassRatio * 100.0f))
                    + "% energy in 20-180 Hz). Set osca_oct=-1, enable sub_on=1 (sub_shape=0, sub_oct=-1, sub_direct=1, sub_level=0.48), and check HP filter is not cutting lows!");

    if (wantsBright && !wantsDark && rep.valid && rep.estimatedCutoffHz < 520.0f && (rep.highMidRatio + rep.airRatio) < 0.12f)
        c.flaws.add("Bright/modern sound rendered TOO MUFFLED (measured rolloff ~" + juce::String(static_cast<int>(rep.estimatedCutoffHz))
                    + " Hz). Open flt_cutoff higher, increase ENV2 -> Flt_Cut depth, boost fx_eq_high (+2..+4 dB), or add brighter harmonics on Osc A/B!");

    if (wantsDark && !wantsBright && rep.valid && rep.estimatedCutoffHz > 7800.0f)
        c.flaws.add("Warm/dark sound rendered TOO BRIGHT/HARSH (measured cutoff ~" + juce::String(static_cast<int>(rep.estimatedCutoffHz))
                    + " Hz). Lower flt_cutoff to 450..2400 Hz with LP24 Ladder (flt_mode=1) for creamy analog warmth!");

    if (wantsWide && rep.valid && rep.stereoWidth < 0.12f)
        c.flaws.add("Wide/lush sound rendered TOO NARROW/MONO (stereoWidth=" + juce::String(rep.stereoWidth, 2)
                    + "). Increase osca_unison (4-7) + osca_width (0.85), pan Osc A/B slightly, or enable Dual-BBD Chorus / 8-Ch FDN Hall Reverb!");

    if (wantsPluck && rep.valid && (rep.attackSec > 0.045f || rep.sustainLevel > 0.58f))
        c.flaws.add("Pluck/percussive sound rendered TOO SLUGGISH/SUSTAINED (attack=" + juce::String(static_cast<int>(rep.attackSec * 1000.0f))
                    + "ms, sustain=" + juce::String(static_cast<int>(rep.sustainLevel * 100.0f))
                    + "%). Set env1_attack=0.002..0.005, env1_sustain=0.0..0.15, and snappy ENV2 -> Flt_Cut!");

    c.passed = c.flaws.isEmpty();
    c.summary = "Peak=" + juce::String(peak, 2)
              + " | Cutoff~" + juce::String(static_cast<int>(c.cutoffHz)) + "Hz"
              + " | Sub=" + juce::String(static_cast<int>(c.subBassRatio * 100.0f)) + "%"
              + " | Stereo=" + juce::String(c.stereoWidth, 2)
              + (c.passed ? " | VERIFIED PASS" : (" | " + juce::String(c.flaws.size()) + " flaw(s) detected"));
    return c;
}

void GeminiClient::generateSynthPatchAsync(const juce::String& userPrompt,
                                           const juce::String& currentStateJsonOrEmpty,
                                           std::function<void(const juce::String& liveStatus)> onStatusUpdate,
                                           std::function<void(const GeminiGenerateResult& result)> onComplete)
{
    juce::String keyCopy;
    juce::String preferred;
    std::vector<GeminiModelInfo> modelsCopy;
    {
        const juce::ScopedLock sl(lock);
        keyCopy = apiKey;
        preferred = selectedModel;
        modelsCopy = models;
    }

    if (keyCopy.isEmpty())
    {
        GeminiGenerateResult r;
        r.success = false;
        r.errorMessage = "Please enter your Gemini API key first.";
        juce::MessageManager::callAsync([onComplete, r]() { onComplete(r); });
        return;
    }

    threadPool.addJob([this, keyCopy, preferred, modelsCopy, userPrompt, currentStateJsonOrEmpty,
                       onStatusUpdate = std::move(onStatusUpdate),
                       onComplete = std::move(onComplete)]() mutable
    {
        if (!alive.load()) return;

        // If models haven't been fetched yet, fetch them automatically first!
        if (modelsCopy.empty())
        {
            juce::MessageManager::callAsync([onStatusUpdate]()
            {
                if (onStatusUpdate) onStatusUpdate("Fetching latest Gemini models...");
            });
            auto mResp = httpRequest("GET", "generativelanguage.googleapis.com",
                                     "/v1beta/models?pageSize=100", keyCopy, {}, 12000);
            if (mResp.statusCode == 200)
            {
                modelsCopy = parseAndRankModels(mResp.body);
                if (!modelsCopy.empty())
                {
                    if (preferred.isEmpty())
                        preferred = pickDefaultFlashLiteModel(modelsCopy);
                    const juce::ScopedLock sl(lock);
                    models = modelsCopy;
                    selectedModel = preferred;
                }
            }
        }

        auto fallbackQueue = buildFallbackOrder(modelsCopy, preferred);
        const int maxAttempts = std::min<int>(static_cast<int>(fallbackQueue.size()), 6);

        // Clean creative synthesis (ZERO factory preset JSON copy-pasting!) + Anti-Repetition session memory!
        const bool isEvolve = currentStateJsonOrEmpty.isNotEmpty();
        const bool isSpecialSchema = userPrompt.contains("\"variations\"") || userPrompt.contains("\"arp_mode\"");
        uint32_t creativeTicket = 0;
        {
            const juce::ScopedLock sl(lock);
            creativeTicket = ++designCounter;
        }
        juce::String antiRep = (!isEvolve && !isSpecialSchema) ? buildAntiRepetitionHint() : juce::String();
        juce::String fullPrompt;

        if (isEvolve)
        {
            fullPrompt = "EVOLVE / REFINE MODE: Modify the user's current Larus synth patch according to their request.\n"
                         "Return JSON with 'soundDesignPlan', 'name', 'description', optional 'macroNames', and 'params' containing ONLY the parameters you want to add or change (all other parameters are preserved automatically; set any module's '_on': 0 if you want to turn it off!).\n"
                         "USER REQUEST: " + userPrompt + "\n\nCURRENT ACTIVE PATCH JSON:\n" + currentStateJsonOrEmpty;
        }
        else if (isSpecialSchema)
        {
            fullPrompt = userPrompt;
        }
        else
        {
            static const char* kCreativeAngles[6] = {
                "Focus on contrasting hybrid layering (e.g. combining two different engines or custom spectral harmonics with Filter 2 sculpting).",
                "Focus on tactile transient & envelope expression (snappy ENV2/ENV3 shaping, velocity dynamics, and stereo space).",
                "Focus on bespoke harmonic color (customHarmonicsAStart -> customHarmonicsAEnd morphing or FM/Cross-FM harmonic depth).",
                "Focus on organic analog hardware warmth (vintage_drift, 4-pole ZDF Moog Ladder LP24 + FAT, Dual-BBD Chorus or VHS character).",
                "Focus on evolving stereo movement (tempo-synced or slow asynchronous LFO1/LFO2 / customLfo1 MSEG + dual filters).",
                "Focus on modern studio polish (3-Band EQ sculpting, purposeful space/dimension FX, and bold performance macros)."
            };
            const char* angle = kCreativeAngles[creativeTicket % 6];

            fullPrompt = "USER SOUND DESIGN REQUEST (any language): " + userPrompt + "\n\n"
                         + antiRep
                         + "DESIGN DIRECTION #" + juce::String(creativeTicket) + ": " + angle + "\n"
                         "INSTRUCTIONS:\n"
                         "1. FIRST choose the SINGLE BEST synthesizer from the 17 Larus Lab instruments (synth_model: 0..16) that authentically fits this sound — IGNORE whichever synth is currently open! Output 'synth_model' in BOTH root JSON and inside 'params'.\n"
                         "2. Design a genuinely ORIGINAL, COMMERCIAL-GRADE, multi-layered Larus patch from a clean neutral slate (never settle for a generic 1-oscillator saw + reverb!).\n"
                         "3. Write a sharp 'soundDesignPlan' FIRST, then output EVERY active oscillator, filter, envelope, LFO, modulation slot, customHarmonics/customLfo (when helpful), macroNames, and FX pedal.\n"
                         "4. Return ONLY valid Larus JSON.";
        }

        auto* sysPart = new juce::DynamicObject();
        sysPart->setProperty("text", buildSystemPrompt());
        juce::Array<juce::var> sysParts;
        sysParts.add(juce::var(sysPart));
        auto* sysInst = new juce::DynamicObject();
        sysInst->setProperty("parts", sysParts);

        auto* userPart = new juce::DynamicObject();
        userPart->setProperty("text", fullPrompt);
        juce::Array<juce::var> userParts;
        userParts.add(juce::var(userPart));
        auto* contentObj = new juce::DynamicObject();
        contentObj->setProperty("role", "user");
        contentObj->setProperty("parts", userParts);
        juce::Array<juce::var> contentsArr;
        contentsArr.add(juce::var(contentObj));

        auto* genCfg = new juce::DynamicObject();
        genCfg->setProperty("responseMimeType", "application/json");
        genCfg->setProperty("temperature", isEvolve ? 0.40 : (isSpecialSchema ? 0.86 : 0.74));
        genCfg->setProperty("topP", isEvolve ? 0.90 : 0.94);

        auto* reqBody = new juce::DynamicObject();
        reqBody->setProperty("system_instruction", juce::var(sysInst));
        reqBody->setProperty("contents", contentsArr);
        reqBody->setProperty("generationConfig", juce::var(genCfg));

        juce::String payloadStr = juce::JSON::toString(juce::var(reqBody));

        GeminiGenerateResult finalRes;
        finalRes.initialModel = fallbackQueue.empty() ? preferred : fallbackQueue[0];
        juce::StringArray historyLines;

        for (int attempt = 0; attempt < maxAttempts; ++attempt)
        {
            if (!alive.load()) return;

            const juce::String& modelId = fallbackQueue[static_cast<size_t>(attempt)];
            juce::String statusMsg = (attempt == 0)
                ? ("Pro AI Designing (" + modelId + ")...")
                : ("High load - switched to fallback model -> " + modelId + "...");

            juce::MessageManager::callAsync([onStatusUpdate, statusMsg]()
            {
                if (onStatusUpdate) onStatusUpdate(statusMsg);
            });

            juce::String endpoint = "/v1beta/models/" + modelId + ":generateContent";
            auto resp = httpRequest("POST", "generativelanguage.googleapis.com",
                                    endpoint, keyCopy, payloadStr, 25000);

            if (!alive.load()) return;

            if (resp.statusCode == 200)
            {
                juce::var root = juce::JSON::parse(resp.body);
                juce::String generatedText;
                if (root.isObject())
                {
                    auto candidates = root.getProperty("candidates", juce::var());
                    if (candidates.isArray() && candidates.size() > 0)
                    {
                        auto content = candidates[0].getProperty("content", juce::var());
                        auto parts = content.getProperty("parts", juce::var());
                        if (parts.isArray() && parts.size() > 0)
                            generatedText = parts[0].getProperty("text", "").toString();
                    }
                }

                juce::String cleanJson = extractJsonFromText(generatedText);
                juce::var parsedPatch = juce::JSON::parse(cleanJson);
                if (parsedPatch.isObject())
                {
                    if (!isEvolve && !isSpecialSchema)
                    {
                        enforceTextPromptGuardrails(parsedPatch, userPrompt);
                        enhanceProfessionalPatchQuality(parsedPatch, userPrompt);

                        // CLOSED-LOOP ACOUSTIC AUDITION & SELF-CRITIQUE (~4ms offline stereo render + FFT check!)
                        auto crit1 = auditionAndCritiquePatch(parsedPatch, userPrompt);
                        if (!crit1.passed && alive.load())
                        {
                            juce::String refStatus = "Acoustic Audition caught flaw -> AI Mastering Pass 2 (" + modelId + ")...";
                            juce::MessageManager::callAsync([onStatusUpdate, refStatus]()
                            {
                                if (onStatusUpdate) onStatusUpdate(refStatus);
                            });

                            juce::String refineUserText =
                                "CLOSED-LOOP AUDIO SELF-CRITIQUE (PASS 2 REFINEMENT):\n"
                                "Original User Request: " + userPrompt + "\n\n"
                                "I rendered your Pass 1 patch inside Larus and measured its REAL stereo audio:\n"
                                "Measured Audio: " + crit1.summary + "\n"
                                "DETECTED ACOUSTIC FLAWS TO FIX:\n- " + crit1.flaws.joinIntoString("\n- ") + "\n\n"
                                "YOUR PASS 1 JSON:\n" + juce::JSON::toString(parsedPatch, false) + "\n\n"
                                "Return a COMPLETE, UPGRADED Larus JSON patch that fixes EVERY detected flaw above while keeping your creative vision bold, lush, and studio-ready!";

                            auto* rSysPart = new juce::DynamicObject(); rSysPart->setProperty("text", buildSystemPrompt());
                            juce::Array<juce::var> rSysParts; rSysParts.add(juce::var(rSysPart));
                            auto* rSysInst = new juce::DynamicObject(); rSysInst->setProperty("parts", rSysParts);

                            auto* rUsrPart = new juce::DynamicObject(); rUsrPart->setProperty("text", refineUserText);
                            juce::Array<juce::var> rUsrParts; rUsrParts.add(juce::var(rUsrPart));
                            auto* rContent = new juce::DynamicObject(); rContent->setProperty("role", "user"); rContent->setProperty("parts", rUsrParts);
                            juce::Array<juce::var> rContents; rContents.add(juce::var(rContent));

                            auto* rGenCfg = new juce::DynamicObject();
                            rGenCfg->setProperty("responseMimeType", "application/json");
                            rGenCfg->setProperty("temperature", 0.45);

                            auto* rReq = new juce::DynamicObject();
                            rReq->setProperty("system_instruction", juce::var(rSysInst));
                            rReq->setProperty("contents", rContents);
                            rReq->setProperty("generationConfig", juce::var(rGenCfg));

                            auto resp2 = httpRequest("POST", "generativelanguage.googleapis.com",
                                                     endpoint, keyCopy, juce::JSON::toString(juce::var(rReq)), 22000);
                            if (resp2.statusCode == 200)
                            {
                                juce::var root2 = juce::JSON::parse(resp2.body);
                                juce::String text2;
                                if (root2.isObject())
                                {
                                    auto c2 = root2.getProperty("candidates", juce::var());
                                    if (c2.isArray() && c2.size() > 0)
                                    {
                                        auto p2 = c2[0].getProperty("content", juce::var()).getProperty("parts", juce::var());
                                        if (p2.isArray() && p2.size() > 0) text2 = p2[0].getProperty("text", "").toString();
                                    }
                                }
                                juce::var patch2 = juce::JSON::parse(extractJsonFromText(text2));
                                if (patch2.isObject())
                                {
                                    enforceTextPromptGuardrails(patch2, userPrompt);
                                    enhanceProfessionalPatchQuality(patch2, userPrompt);
                                    auto crit2 = auditionAndCritiquePatch(patch2, userPrompt);
                                    if (crit2.flaws.size() <= crit1.flaws.size() && crit2.peak > 0.08f)
                                    {
                                        parsedPatch = patch2;
                                        crit1 = crit2;
                                        crit1.summary = "[Pass 2 Refined] " + crit2.summary;
                                    }
                                }
                            }
                        }

                        if (auto* po = parsedPatch.getDynamicObject())
                            po->setProperty("auditionSummary", crit1.summary);
                        recordRecentDesign(parsedPatch);
                    }

                    finalRes.success = true;
                    finalRes.usedModel = modelId;
                    finalRes.didFallback = (attempt > 0);
                    finalRes.fallbackHistory = historyLines.joinIntoString(" | ");
                    finalRes.parsedJson = parsedPatch;
                    finalRes.rawText = cleanJson;

                    // Update active model if fallback succeeded
                    if (finalRes.didFallback)
                    {
                        const juce::ScopedLock sl(lock);
                        selectedModel = modelId;
                    }

                    juce::MessageManager::callAsync([onComplete, finalRes]() { onComplete(finalRes); });
                    return;
                }
                else
                {
                    historyLines.add(modelId + ": JSON parse error");
                    // Try next model on malformed output
                    continue;
                }
            }
            else
            {
                juce::String reason = resp.networkError.isNotEmpty()
                    ? resp.networkError
                    : ("HTTP " + juce::String(resp.statusCode));
                historyLines.add(modelId + " (" + reason + ")");

                if (isOverloadOrFallbackError(resp.statusCode, resp.body, resp.networkError)
                    && attempt + 1 < maxAttempts)
                {
                    const juce::String& nextModel = fallbackQueue[static_cast<size_t>(attempt + 1)];
                    juce::String fbMsg = modelId + " busy/unavailable (" + reason + ") -> trying fallback " + nextModel + "...";
                    juce::MessageManager::callAsync([onStatusUpdate, fbMsg]()
                    {
                        if (onStatusUpdate) onStatusUpdate(fbMsg);
                    });
                    continue;
                }
                else
                {
                    finalRes.success = false;
                    finalRes.errorMessage = "Gemini API error (" + reason + ").";
                    if (resp.statusCode == 401 || resp.statusCode == 403)
                        finalRes.errorMessage = "Invalid or unauthorized API key (HTTP " + juce::String(resp.statusCode) + ").";
                    finalRes.fallbackHistory = historyLines.joinIntoString(" | ");
                    juce::MessageManager::callAsync([onComplete, finalRes]() { onComplete(finalRes); });
                    return;
                }
            }
        }

        finalRes.success = false;
        finalRes.fallbackHistory = historyLines.joinIntoString(" | ");
        finalRes.errorMessage = "All models were busy or unresponsive: " + finalRes.fallbackHistory;
        juce::MessageManager::callAsync([onComplete, finalRes]() { onComplete(finalRes); });
    });
}

std::vector<juce::String> GeminiClient::buildAudioFallbackOrder(const std::vector<GeminiModelInfo>& rankedModels,
                                                                const juce::String& preferredModel)
{
    // For Audio-to-Synth, full Flash (tier 1) and Pro (tier 2) have FAR stronger audio pitch/timbre perception than Flash-Lite!
    std::vector<juce::String> order;
    auto pushUnique = [&](const juce::String& id)
    {
        if (id.isNotEmpty() && std::find(order.begin(), order.end(), id) == order.end())
            order.push_back(id);
    };

    // 1. Newest Flash (tier 1) models first
    for (const auto& m : rankedModels)
        if (m.tier == 1) pushUnique(m.id);
    // 2. Pro (tier 2) models next
    for (const auto& m : rankedModels)
        if (m.tier == 2) pushUnique(m.id);
    // 3. User-selected preferred model (e.g. if user chose flash-lite) & remaining ranked models
    pushUnique(preferredModel);
    for (const auto& m : rankedModels)
        pushUnique(m.id);

    if (order.empty())
    {
        order.push_back("gemini-2.5-flash");
        order.push_back("gemini-2.5-flash-lite");
        order.push_back("gemini-2.0-flash");
    }
    return order;
}

void GeminiClient::enforceAcousticGuardrails(juce::var& patchJson, const AudioAnalysisReport& rep)
{
    if (!rep.valid || !patchJson.isObject()) return;
    auto* rootObj = patchJson.getDynamicObject();
    if (!rootObj) return;

    auto paramsVar = rootObj->getProperty("params");
    auto* params = paramsVar.getDynamicObject();
    if (!params) return;

    auto getNum = [&](const char* k, double fallback) -> double
    {
        if (!params->hasProperty(k)) return fallback;
        auto v = params->getProperty(k);
        if (v.isDouble() || v.isInt() || v.isInt64()) return static_cast<double>(v);
        if (v.isBool()) return static_cast<bool>(v) ? 1.0 : 0.0;
        return fallback;
    };

    // 1. BASS / SUB-BASS GUARDRAIL (Impossible to turn a bass into a high bell!)
    if (rep.isBass())
    {
        int engA = static_cast<int>(std::round(getNum("osca_engine", 0.0)));
        // If AI hallucinated FM Bell or Physical Pluck for a clearly harmonic bass, switch to Analog VA!
        if ((engA == Engine_FM || engA == Engine_Physical) && rep.inharmonicity < 0.28f)
        {
            params->setProperty("osca_engine", static_cast<int>(Engine_Analog));
            params->setProperty("osca_wt_pos", rep.oddEvenRatio > 2.0f ? 0.92 : (rep.fundamentalDominance > 0.78f ? 0.08 : 0.66));
        }

        int octA = static_cast<int>(std::round(getNum("osca_oct", 0.0)));
        if (octA > 0)
            params->setProperty("osca_oct", rep.fundamentalHz < 95.0f ? -1 : 0);

        int octB = static_cast<int>(std::round(getNum("oscb_oct", 0.0)));
        if (octB > 1)
            params->setProperty("oscb_oct", 0);

        // Ensure real sub weight when input has strong sub-bass energy
        if (rep.subBassRatio > 0.26f)
        {
            params->setProperty("sub_on", 1);
            params->setProperty("sub_shape", 0); // Pure sine sub
            params->setProperty("sub_oct", -1);
            if (getNum("sub_level", 0.0) < 0.35)
                params->setProperty("sub_level", 0.48);
            params->setProperty("sub_direct", 1);
        }

        // Prevent overly bright filter cutoff on a clearly dark/warm bass
        double aiCut = getNum("flt_cutoff", 2000.0);
        if (rep.estimatedCutoffHz < 850.0f && aiCut > static_cast<double>(rep.estimatedCutoffHz) * 3.2)
        {
            double clampedCut = juce::jlimit(180.0, 1800.0, static_cast<double>(rep.estimatedCutoffHz) * 1.55);
            params->setProperty("flt_cutoff", clampedCut);
            params->setProperty("flt_on", 1);
            params->setProperty("flt_mode", 1); // LP 24dB warm bass filter
        }

        // Keep tight mono bass mono unless input was wide stereo
        if (rep.stereoWidth < 0.20f)
            params->setProperty("poly_mode", 1);
    }

    // 2. PAD / STRINGS GUARDRAIL (Never turn a lush pad into a snappy percussive pluck!)
    if (rep.soundFamily == "Pad / Strings" && rep.attackSec >= 0.09f)
    {
        params->setProperty("poly_mode", 0);
        double aiAtk = getNum("env1_attack", 0.01);
        if (aiAtk < static_cast<double>(rep.attackSec) * 0.45)
            params->setProperty("env1_attack", juce::jlimit(0.08, 2.5, static_cast<double>(rep.attackSec) * 0.80));
        if (getNum("env1_sustain", 0.5) < 0.45)
            params->setProperty("env1_sustain", static_cast<double>(juce::jlimit(0.55f, 0.92f, rep.sustainLevel)));
    }

    // 3. PERCUSSIVE ATTACK GUARDRAIL (Tight transients stay snappy!)
    if (rep.isPercussive && rep.attackSec < 0.022f)
    {
        if (getNum("env1_attack", 0.01) > 0.045)
            params->setProperty("env1_attack", static_cast<double>(juce::jlimit(0.002f, 0.020f, rep.attackSec)));
    }

    // 4. Inject real FFT-extracted 16 harmonics into customHarmonicsAStart/End if missing!
    if (!rep.harmonicsAttack.empty() && !rep.harmonicsBody.empty()
        && !rootObj->hasProperty("customHarmonicsAStart"))
    {
        juce::Array<juce::var> hStart, hEnd;
        for (float v : rep.harmonicsAttack) hStart.add(static_cast<double>(v));
        for (float v : rep.harmonicsBody)   hEnd.add(static_cast<double>(v));
        rootObj->setProperty("customHarmonicsAStart", hStart);
        rootObj->setProperty("customHarmonicsAEnd",   hEnd);
    }

    // 5. Auto-select the best matching synthesizer in Larus Lab for this analyzed audio clip!
    const int bestAudioModel = selectBestSynthModelForAudio(rep, {}, patchJson);
    rootObj->setProperty("synth_model", bestAudioModel);
    params->setProperty("synth_model", bestAudioModel);
}

void GeminiClient::analyzeAudioToPatchAsync(const juce::File& audioFile,
                                            const juce::String& extraHint,
                                            std::function<void(const juce::String& liveStatus)> onStatusUpdate,
                                            std::function<void(const GeminiGenerateResult& result)> onComplete)
{
    juce::String keyCopy = getApiKey();
    if (keyCopy.isEmpty())
    {
        GeminiGenerateResult r;
        r.errorMessage = "Please enter your Gemini API key first.";
        juce::MessageManager::callAsync([onComplete, r]() { onComplete(r); });
        return;
    }
    if (!audioFile.existsAsFile())
    {
        GeminiGenerateResult r;
        r.errorMessage = "Audio file not found.";
        juce::MessageManager::callAsync([onComplete, r]() { onComplete(r); });
        return;
    }

    juce::String preferred = getSelectedModel();
    auto modelsCopy = getAvailableModels();

    threadPool.addJob([this, keyCopy, preferred, modelsCopy, audioFile, extraHint,
                       onStatusUpdate = std::move(onStatusUpdate),
                       onComplete = std::move(onComplete)]() mutable
    {
        if (!alive.load()) return;

        // STEP 1: Run exact C++ DSP Acoustic Fingerprinting & Direct DSP Base Patch Resynthesis (< 15 ms!)
        AudioAnalysisReport dspReport = AudioAnalyzer::analyzeFile(audioFile);
        juce::var dspBasePatch;
        if (dspReport.valid)
        {
            dspBasePatch = AudioAnalyzer::synthesizeDirectBasePatch(dspReport);
            juce::String dspLine = "[DSP ANALYSIS] " + dspReport.toShortSummary();
            juce::MessageManager::callAsync([onStatusUpdate, dspLine]() { if (onStatusUpdate) onStatusUpdate(dspLine); });
        }

        juce::String ext = audioFile.getFileExtension().toLowerCase();
        juce::String mime = "audio/wav";
        if (ext == ".mp3") mime = "audio/mpeg";
        else if (ext == ".ogg") mime = "audio/ogg";
        else if (ext == ".flac") mime = "audio/flac";
        else if (ext == ".m4a") mime = "audio/mp4";

        juce::MemoryBlock audioBytes;
        const bool needsTranscode = (ext == ".aif" || ext == ".aiff" || audioFile.getSize() > 3200000);

        if (needsTranscode)
        {
            // Automatically trim leading silence + box-averaged anti-aliased condense to compact 6s 22.05kHz 16-bit mono WAV (~260 KB)!
            juce::AudioFormatManager fm;
            fm.registerBasicFormats();
            if (auto reader = std::unique_ptr<juce::AudioFormatReader>(fm.createReaderFor(audioFile)))
            {
                const double srcSr = std::max(8000.0, reader->sampleRate);
                const int maxSrcSamples = static_cast<int>(std::min<int64_t>(reader->lengthInSamples, static_cast<int64_t>(srcSr * 7.0)));
                if (maxSrcSamples > 64)
                {
                    const int srcCh = static_cast<int>(std::min<unsigned int>(2u, std::max<unsigned int>(1u, reader->numChannels)));
                    juce::AudioBuffer<float> srcBuf(srcCh, maxSrcSamples);
                    reader->read(&srcBuf, 0, maxSrcSamples, 0, true, true);

                    const float* sL = srcBuf.getReadPointer(0);
                    const float* sR = (srcCh > 1) ? srcBuf.getReadPointer(1) : sL;

                    // Trim leading silence so Gemini hears the sound immediately from sample 0!
                    int trimStart = 0;
                    while (trimStart < maxSrcSamples - 256 && std::max(std::abs(sL[trimStart]), std::abs(sR[trimStart])) < 0.005f)
                        ++trimStart;
                    trimStart = std::max(0, trimStart - static_cast<int>(srcSr * 0.01));
                    const int activeSrc = std::min(maxSrcSamples - trimStart, static_cast<int>(srcSr * 6.0));

                    const double dstSr = 22050.0;
                    const double ratio = std::max(1.0, srcSr / dstSr);
                    const int dstSamples = std::max(64, static_cast<int>(static_cast<double>(activeSrc) / ratio));
                    juce::AudioBuffer<float> monoBuf(1, dstSamples);
                    float* dstPtr = monoBuf.getWritePointer(0);

                    // Box-averaged anti-aliased decimation (prevents high-freq aliasing artifacts!)
                    for (int i = 0; i < dstSamples; ++i)
                    {
                        int i0 = trimStart + static_cast<int>(static_cast<double>(i) * ratio);
                        int i1 = std::min(trimStart + activeSrc, trimStart + static_cast<int>(static_cast<double>(i + 1) * ratio));
                        if (i1 <= i0) i1 = std::min(maxSrcSamples, i0 + 1);
                        float acc = 0.0f;
                        for (int k = i0; k < i1; ++k)
                            acc += 0.5f * (sL[k] + sR[k]);
                        dstPtr[i] = acc / static_cast<float>(std::max(1, i1 - i0));
                    }

                    juce::WavAudioFormat wavFmt;
                    auto* memStream = new juce::MemoryOutputStream(audioBytes, false);
                    if (auto writer = std::unique_ptr<juce::AudioFormatWriter>(
                            wavFmt.createWriterFor(memStream, dstSr, 1, 16, {}, 0)))
                    {
                        writer->writeFromAudioSampleBuffer(monoBuf, 0, dstSamples);
                        writer->flush();
                        mime = "audio/wav";
                    }
                    else
                    {
                        delete memStream;
                    }
                }
            }
        }

        if (audioBytes.getSize() == 0)
        {
            if (!audioFile.loadFileAsData(audioBytes) || audioBytes.getSize() == 0)
            {
                GeminiGenerateResult r;
                r.errorMessage = "Failed to read audio file.";
                juce::MessageManager::callAsync([onComplete, r]() { onComplete(r); });
                return;
            }
            if (audioBytes.getSize() > 4 * 1024 * 1024)
            {
                GeminiGenerateResult r;
                r.errorMessage = "Audio file is too large (>4 MB) and could not be auto-condensed. Drop a WAV/AIFF/MP3/FLAC/OGG clip.";
                juce::MessageManager::callAsync([onComplete, r]() { onComplete(r); });
                return;
            }
        }

        juce::String b64 = juce::Base64::toBase64(audioBytes.getData(), audioBytes.getSize());
        // STEP 2: Use Flash-first audio model queue (much higher audio pitch/timbre accuracy than flash-lite!)
        auto fallbackQueue = buildAudioFallbackOrder(modelsCopy, preferred);
        const int maxAttempts = std::min<int>(static_cast<int>(fallbackQueue.size()), 6);

        // Build multimodal audio + exact DSP fingerprint JSON payload
        auto* sysPart = new juce::DynamicObject();
        sysPart->setProperty("text", buildSystemPrompt());
        juce::Array<juce::var> sysParts; sysParts.add(juce::var(sysPart));
        auto* sysInst = new juce::DynamicObject(); sysInst->setProperty("parts", sysParts);

        auto* inlineData = new juce::DynamicObject();
        inlineData->setProperty("mime_type", mime);
        inlineData->setProperty("data", b64);
        auto* audioPart = new juce::DynamicObject();
        audioPart->setProperty("inline_data", juce::var(inlineData));

        juce::String promptText = "TASK: Refine our mathematically pre-fitted Larus synth patch so it matches this reference audio clip as closely as humanly possible!\n"
                                  "We already analyzed the waveform in C++ DSP and pre-fitted the exact pitch octave, ADSR envelope, filter cutoff, 16-harmonic wavetable, and stereo width into DSP_BASE_PATCH below.\n"
                                  "Listen carefully to the audio clip, keep the measured acoustic truth intact, and refine the musical details (layering Osc B, subtle warp/resonance/analog drift, chorus/VHS/delay/reverb, macroNames, and accurate name/description):\n\n";
        if (dspReport.valid)
        {
            promptText += dspReport.toPromptReport() + "\n";
            promptText += "DSP_BASE_PATCH (pre-fitted starting point - keep its sound family, octave, and brightness accurate!):\n"
                        + juce::JSON::toString(dspBasePatch, false) + "\n\n";
        }
        if (extraHint.trim().isNotEmpty())
            promptText += "User hint: " + extraHint.trim() + "\n";
        promptText += "Return ONLY the refined valid Larus JSON patch object.";

        auto* textPart = new juce::DynamicObject();
        textPart->setProperty("text", promptText);

        juce::Array<juce::var> userParts;
        userParts.add(juce::var(audioPart));
        userParts.add(juce::var(textPart));

        auto* contentObj = new juce::DynamicObject();
        contentObj->setProperty("role", "user");
        contentObj->setProperty("parts", userParts);
        juce::Array<juce::var> contentsArr; contentsArr.add(juce::var(contentObj));

        auto* genCfg = new juce::DynamicObject();
        genCfg->setProperty("responseMimeType", "application/json");
        genCfg->setProperty("temperature", 0.20); // Ultra-faithful acoustic refinement!

        auto* reqBody = new juce::DynamicObject();
        reqBody->setProperty("system_instruction", juce::var(sysInst));
        reqBody->setProperty("contents", contentsArr);
        reqBody->setProperty("generationConfig", juce::var(genCfg));

        juce::String payloadStr = juce::JSON::toString(juce::var(reqBody));

        GeminiGenerateResult finalRes;
        finalRes.initialModel = fallbackQueue.empty() ? preferred : fallbackQueue[0];
        juce::StringArray historyLines;

        for (int attempt = 0; attempt < maxAttempts; ++attempt)
        {
            if (!alive.load()) return;
            const juce::String& modelId = fallbackQueue[static_cast<size_t>(attempt)];
            juce::String statusMsg = (attempt == 0)
                ? ((dspReport.valid ? ("DSP: " + dspReport.soundFamily + " (" + dspReport.noteName + ") -> ") : "") + juce::String("Gemini Flash (") + modelId + ")...")
                : ("Audio fallback -> " + modelId + "...");
            juce::MessageManager::callAsync([onStatusUpdate, statusMsg]() { if (onStatusUpdate) onStatusUpdate(statusMsg); });

            auto resp = httpRequest("POST", "generativelanguage.googleapis.com",
                                    "/v1beta/models/" + modelId + ":generateContent", keyCopy, payloadStr, 35000);
            if (!alive.load()) return;

            if (resp.statusCode == 200)
            {
                juce::var root = juce::JSON::parse(resp.body);
                juce::String generatedText;
                if (root.isObject())
                {
                    auto cands = root.getProperty("candidates", juce::var());
                    if (cands.isArray() && cands.size() > 0)
                    {
                        auto parts = cands[0].getProperty("content", juce::var()).getProperty("parts", juce::var());
                        if (parts.isArray() && parts.size() > 0)
                            generatedText = parts[0].getProperty("text", "").toString();
                    }
                }
                juce::var parsedPatch = juce::JSON::parse(extractJsonFromText(generatedText));
                if (parsedPatch.isObject())
                {
                    // STEP 3: Merge Gemini's musical refinement ON TOP OF DSP_BASE_PATCH + enforce acoustic guardrails!
                    juce::var merged = dspBasePatch.isObject() ? mergePatchOverlay(dspBasePatch, parsedPatch) : parsedPatch;
                    enforceAcousticGuardrails(merged, dspReport);
                    if (extraHint.trim().isNotEmpty())
                    {
                        int hintedModel = selectBestSynthModelForAudio(dspReport, extraHint, merged);
                        if (auto* mo = merged.getDynamicObject())
                        {
                            mo->setProperty("synth_model", hintedModel);
                            if (auto* mp = mo->getProperty("params").getDynamicObject())
                                mp->setProperty("synth_model", hintedModel);
                        }
                    }
                    finalRes.success = true;
                    finalRes.usedModel = modelId;
                    finalRes.didFallback = (attempt > 0);
                    finalRes.fallbackHistory = historyLines.joinIntoString(" | ");
                    finalRes.parsedJson = merged;
                    juce::MessageManager::callAsync([onComplete, finalRes]() { onComplete(finalRes); });
                    return;
                }
            }
            else
            {
                juce::String reason = resp.networkError.isNotEmpty() ? resp.networkError : ("HTTP " + juce::String(resp.statusCode));
                historyLines.add(modelId + " (" + reason + ")");
                if (isOverloadOrFallbackError(resp.statusCode, resp.body, resp.networkError) && attempt + 1 < maxAttempts)
                    continue;
                if (dspBasePatch.isObject())
                {
                    // Graceful Local DSP Fallback: deliver the exact C++ DSP Resynthesized Patch if API fails!
                    finalRes.success = true;
                    finalRes.usedModel = "Larus Local DSP Resynth";
                    finalRes.didFallback = true;
                    finalRes.parsedJson = dspBasePatch;
                    juce::MessageManager::callAsync([onComplete, finalRes]() { onComplete(finalRes); });
                    return;
                }
                finalRes.errorMessage = "Audio-to-Synth error (" + reason + ").";
                juce::MessageManager::callAsync([onComplete, finalRes]() { onComplete(finalRes); });
                return;
            }
        }
        if (dspBasePatch.isObject())
        {
            finalRes.success = true;
            finalRes.usedModel = "Larus Local DSP Resynth";
            finalRes.didFallback = true;
            finalRes.parsedJson = dspBasePatch;
            juce::MessageManager::callAsync([onComplete, finalRes]() { onComplete(finalRes); });
            return;
        }
        finalRes.errorMessage = "Audio analysis failed: " + historyLines.joinIntoString(" | ");
        juce::MessageManager::callAsync([onComplete, finalRes]() { onComplete(finalRes); });
    });
}

void GeminiClient::generateVariationsAsync(const juce::String& userPrompt,
                                           std::function<void(const juce::String& liveStatus)> onStatusUpdate,
                                           std::function<void(const GeminiGenerateResult& result)> onComplete)
{
    juce::String prompt =
        "Generate 4 DRAMATICALLY DIFFERENT, boutique commercial-grade Larus synth variations for this concept: \"" + userPrompt + "\".\n"
        "Each variation MUST use a DIFFERENT Larus Lab synthesizer ('synth_model': 0..29) AND contrasting synthesis architecture:\n"
        "- Variation 1: Classic Vintage Analog Hardware (choose best classic synth: e.g. Colossus 55 Moog System 55 [synth_model=20], Monolith D, Oracle V, Aurelia 106, Hexa 6 Polysix [synth_model=15], Helios 8, Solstice 80, Nomad II, Acidline 303, Viper 20)\n"
        "- Variation 2: Digital FM / Phase Distortion / Hybrid Wavetable / PCM Workstation (choose Phase Z1 Casio CZ-101 [22], Cobalt 2.2 PPG Wave 2.2 [21], Vektor 7 DX7 [13], Clavier II Synclavier [14], Page IIx Fairlight CMI [16], Linear 50 Roland D-50 [17], Meridian M1 Korg M1 [18], OR Larus Default [0])\n"
        "- Variation 3: Modern Flagship Analog/Morphing/Binaural / Deep Cinematic Atmospheric (choose Sub Station II Novation Bass Station II Swifty [synth_model=29], Brute 12 Arturia PolyBrute 12 [synth_model=27], Grand M Moog Grandmother [synth_model=26], Titan X8 Oberheim OB-X8 [synth_model=25], Hyper Twin UDO Super Gemini [synth_model=23], Clavier II / Solstice 80 / Helios 8 / Titan Xa / Model V Vocal [synth_model=11] / Larus Default Granular + FDN Hall + Shimmer)\n"
        "- Variation 4: Experimental / Physical Modeling / Electro-Mechanical (Magne OM-1 Onde Magnetique Cassette & AM/FM Radio [synth_model=28] / Clav Hohner D6 Funk/Wah [synth_model=24] / Virtuoso VL1 Physical Modeling [synth_model=19] / Nomad II S&H/Sync [synth_model=12] / Patchwerk 2600 / Viper 20 / Model V / Larus Default Physical Pluck)\n"
        "Return ONLY valid JSON with exact root key \"variations\": [ patchObj1, patchObj2, patchObj3, patchObj4 ], "
        "where each patchObj has {\"soundDesignPlan\", \"synth_model\", \"name\", \"description\", \"macroNames\", \"params\": {\"synth_model\": ..., ...}}!";
    generateSynthPatchAsync(prompt, {}, std::move(onStatusUpdate), std::move(onComplete));
}

void GeminiClient::generateArpPatternAsync(const juce::String& userPrompt,
                                           std::function<void(const juce::String& liveStatus)> onStatusUpdate,
                                           std::function<void(const GeminiGenerateResult& result)> onComplete)
{
    juce::String prompt =
        "Design a musical 16-step arpeggiator / step sequence pattern for this request: \"" + userPrompt + "\".\n"
        "Return ONLY valid JSON with this EXACT schema (do not put synth oscillator params):\n"
        "{\n"
        "  \"name\": \"Pattern name\",\n"
        "  \"arp_mode\": 5, // 0=Up, 1=Down, 2=UpDown, 3=Random, 4=Chord, 5=StepSeq\n"
        "  \"arp_rate\": 2, // 0=1/4, 1=1/8, 2=1/16, 3=1/8T, 4=1/16T, 5=1/32\n"
        "  \"arp_octaves\": 2, // 1..4\n"
        "  \"arp_gate\": 0.65, // 0.1..0.95\n"
        "  \"arp_swing\": 0.08, // 0..0.4\n"
        "  \"steps\": [ 16 objects, each {\"active\": true/false, \"semi\": -12..12, \"vel\": 0.3..1.0, \"accent\": true/false} ]\n"
        "}";
    generateSynthPatchAsync(prompt, {}, std::move(onStatusUpdate), std::move(onComplete));
}

} // namespace larus
