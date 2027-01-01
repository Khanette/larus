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
    state->alive.store(false);
#if JUCE_WINDOWS
    std::vector<void*> handlesToClose;
    {
        const juce::ScopedLock sl(state->lock);
        handlesToClose.swap(state->activeHttpHandles);
    }
    for (void* h : handlesToClose)
        if (h != nullptr)
            WinHttpCloseHandle(static_cast<HINTERNET>(h));
#endif
    threadPool.removeAllJobs(true, 3000);
}

void GeminiClient::setApiKey(const juce::String& key)
{
    const juce::ScopedLock sl(state->lock);
    state->apiKey = key.trim().removeCharacters("\r\n");
}

juce::String GeminiClient::getApiKey() const
{
    const juce::ScopedLock sl(state->lock);
    return state->apiKey;
}

void GeminiClient::setSelectedModel(const juce::String& modelId)
{
    const juce::ScopedLock sl(state->lock);
    state->selectedModel = modelId.trim();
}

juce::String GeminiClient::getSelectedModel() const
{
    const juce::ScopedLock sl(state->lock);
    return state->selectedModel;
}

std::vector<GeminiModelInfo> GeminiClient::getAvailableModels() const
{
    const juce::ScopedLock sl(state->lock);
    return state->models;
}

juce::File GeminiClient::getConfigFile()
{
    auto dir = juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory).getChildFile("Larus");
    dir.createDirectory();
    return dir.getChildFile("config.json");
}

void GeminiClient::saveConfigValues(const juce::String& key, const juce::String& modelId)
{
    auto* obj = new juce::DynamicObject();
    obj->setProperty("geminiApiKey", key);
    obj->setProperty("selectedModel", modelId);
    auto file = getConfigFile();
    file.replaceWithText(juce::JSON::toString(juce::var(obj), true));
}

void GeminiClient::saveConfig() const
{
    juce::String keyCopy, modelCopy;
    {
        const juce::ScopedLock sl(state->lock);
        keyCopy = state->apiKey;
        modelCopy = state->selectedModel;
    }
    saveConfigValues(keyCopy, modelCopy);
}

void GeminiClient::loadConfig()
{
    auto file = getConfigFile();
    if (!file.existsAsFile()) return;
    auto parsed = juce::JSON::parse(file.loadFileAsString());
    if (parsed.isObject())
    {
        const juce::ScopedLock sl(state->lock);
        state->apiKey = parsed.getProperty("geminiApiKey", "").toString().trim().removeCharacters("\r\n");
        juce::String savedModel = parsed.getProperty("selectedModel", "").toString().trim();
        if (savedModel.isNotEmpty() && isExcludedModelId(savedModel.toLowerCase()))
            savedModel = {};
        state->selectedModel = savedModel;
    }
}

HttpResponse GeminiClient::httpRequest(const juce::String& method,
                                       const juce::String& host,
                                       const juce::String& path,
                                       const juce::String& apiKey,
                                       const juce::String& jsonBody,
                                       int timeoutMs,
                                       const std::shared_ptr<SharedState>& cancelState)
{
    HttpResponse res;

#if JUCE_WINDOWS
    if (cancelState && !cancelState->alive.load())
    {
        res.networkError = "Cancelled";
        return res;
    }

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

    auto registerRequestHandle = [&]() -> bool
    {
        if (!cancelState) return true;
        const juce::ScopedLock sl(cancelState->lock);
        if (!cancelState->alive.load()) return false;
        cancelState->activeHttpHandles.push_back(static_cast<void*>(hRequest));
        return true;
    };
    auto closeRequestHandleOnce = [&]()
    {
        bool shouldClose = true;
        if (cancelState)
        {
            const juce::ScopedLock sl(cancelState->lock);
            auto& vec = cancelState->activeHttpHandles;
            auto it = std::find(vec.begin(), vec.end(), static_cast<void*>(hRequest));
            if (it != vec.end())
                vec.erase(it);
            else
                shouldClose = false; // Already closed by ~GeminiClient() to unblock us!
        }
        if (shouldClose)
            WinHttpCloseHandle(hRequest);
    };

    if (!registerRequestHandle())
    {
        res.networkError = "Cancelled";
        WinHttpCloseHandle(hRequest);
        WinHttpCloseHandle(hConnect);
        WinHttpCloseHandle(hSession);
        return res;
    }

    std::wstring headers = L"Content-Type: application/json; charset=utf-8\r\n";
    juce::String cleanKey = apiKey.trim().removeCharacters("\r\n");
    if (cleanKey.isNotEmpty())
        headers += L"x-goog-api-key: " + std::wstring(cleanKey.toWideCharPointer()) + L"\r\n";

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
        closeRequestHandleOnce();
        WinHttpCloseHandle(hConnect);
        WinHttpCloseHandle(hSession);
        return res;
    }

    if (!WinHttpReceiveResponse(hRequest, nullptr))
    {
        DWORD err = GetLastError();
        res.networkError = "HTTP timeout/receive error (Win32=" + juce::String((int)err) + ")";
        closeRequestHandleOnce();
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
        if (cancelState && !cancelState->alive.load()) break;
        std::vector<char> chunk(available);
        DWORD readCount = 0;
        if (WinHttpReadData(hRequest, chunk.data(), available, &readCount) && readCount > 0)
            responseBytes.append(chunk.data(), readCount);
        else
            break;
    }
    res.body = juce::String::fromUTF8(responseBytes.data(), static_cast<int>(responseBytes.size()));

    closeRequestHandleOnce();
    WinHttpCloseHandle(hConnect);
    WinHttpCloseHandle(hSession);
#else
    juce::ignoreUnused(method, host, path, apiKey, jsonBody, timeoutMs);
    res.networkError = "WinHTTP only available on Windows";
#endif

    return res;
}

bool GeminiClient::isExcludedModelId(const juce::String& lowerId)
{
    if (!lowerId.contains("gemini"))
        return true;

    static const char* excludedTokens[] = {
        "embedding", "imagen", "veo", "aqa", "tts", "audio",
        "robotics", "computer-use", "deep-research", "nano-banana",
        "image-generation", "image-preview", "image", "vision",
        "bisociative", "learnlm", "bison", "gecko", "tuning", "thinking-exp-01-21",
        "transcribe", "omni", "live", "lyria", "genie", "gemma",
        "antigravity", "decision", "customtools", "argon"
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
        else if (lower.contains("flash") || lower.contains("helium") || lower.contains("hydrogen"))
            info.tier = 1;
        else if (lower.contains("pro") || lower.contains("neon") || lower.contains("carbon"))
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
        else if (lower.contains("helium") || lower.contains("hydrogen") || lower.contains("neon") || lower.contains("carbon"))
        {
            // 2026 Gemini 4 / Helium named generations without numeric prefix
            info.majorVer = 4;
            info.minorVer = lower.contains("carbon") ? 2 : (lower.contains("neon") || lower.contains("helium") ? 1 : 0);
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
    if (preferredModel.isNotEmpty() && !isExcludedModelId(preferredModel.toLowerCase()))
        order.push_back(preferredModel);

    for (const auto& m : rankedModels)
    {
        if (std::find(order.begin(), order.end(), m.id) == order.end())
            order.push_back(m.id);
    }

    // Safety hardcoded fallback chain (current 2026 Gemini models first!) if user hasn't fetched models yet
    if (order.empty())
    {
        order = {
            "gemini-3.5-flash-lite",
            "gemini-3.1-flash-lite",
            "gemini-flash-lite-latest",
            "gemini-3-flash-preview",
            "gemini-helium"
        };
    }
    return order;
}

juce::String GeminiClient::extractApiErrorMessage(const juce::String& responseBody)
{
    if (responseBody.isEmpty())
        return {};
    juce::var root = juce::JSON::parse(responseBody);
    if (root.isObject())
    {
        juce::var errObj = root.getProperty("error", juce::var());
        if (errObj.isObject())
        {
            juce::String msg = errObj.getProperty("message", "").toString().trim();
            juce::String st  = errObj.getProperty("status", "").toString().trim();
            if (msg.isNotEmpty())
            {
                juce::String clean = msg.replace("\r", " ").replace("\n", " ").trim();
                if (clean.length() > 160) clean = clean.substring(0, 157) + "...";
                return st.isNotEmpty() ? (st + ": " + clean) : clean;
            }
            if (st.isNotEmpty()) return st;
        }
    }
    return {};
}

bool GeminiClient::isOverloadOrFallbackError(int httpStatus,
                                             const juce::String& responseBody,
                                             const juce::String& networkError)
{
    juce::String low = (responseBody + " " + networkError).toLowerCase();

    // Hard auth / invalid API key failure: do NOT keep retrying other models with a broken key
    if (low.contains("api_key_invalid") || low.contains("api key not valid")
        || low.contains("invalid api key") || low.contains("permission_denied"))
        return false;
    if (httpStatus == 401 || httpStatus == 403)
        return false;

    // Heavy load / rate limit / server overloaded / timeout / model unavailable -> FALLBACK!
    if (httpStatus == 0 || httpStatus == 429 || httpStatus == 500 ||
        httpStatus == 502 || httpStatus == 503 || httpStatus == 504 || httpStatus == 404)
        return true;

    // Model-specific HTTP 400 (e.g. unsupported thinkingConfig, developer instruction not enabled, model mismatch) -> FALLBACK!
    if (httpStatus == 400)
    {
        static const char* model400Hints[] = {
            "not enabled for this model", "not supported", "thinking",
            "developer instruction", "system_instruction", "system instruction",
            "invalid_argument", "model", "unsupported", "json mode", "response_mime_type"
        };
        for (const char* hint : model400Hints)
            if (low.contains(hint))
                return true;
    }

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

juce::String GeminiClient::extractTextFromGeminiResponse(const juce::String& responseBody)
{
    juce::var root = juce::JSON::parse(responseBody);
    if (!root.isObject()) return {};
    auto candidates = root.getProperty("candidates", juce::var());
    if (!candidates.isArray() || candidates.size() <= 0) return {};
    auto content = candidates[0].getProperty("content", juce::var());
    auto parts = content.getProperty("parts", juce::var());
    if (!parts.isArray() || parts.size() <= 0) return {};

    // Gemini 2.5 / 3 / 4 thinking models can emit {"thought": true, "text": "..."} parts before the real JSON answer!
    // Always skip thought parts and collect the real answer text (preferring a non-thought part containing '{').
    juce::String answer;
    juce::String fallbackText;
    for (int i = 0; i < parts.size(); ++i)
    {
        auto part = parts[i];
        if (!part.isObject()) continue;
        const bool isThought = static_cast<bool>(part.getProperty("thought", false));
        juce::String txt = part.getProperty("text", "").toString();
        if (txt.isEmpty()) continue;
        if (isThought)
        {
            if (fallbackText.isEmpty()) fallbackText = txt;
            continue;
        }
        if (txt.containsChar('{'))
            answer = txt;
        else if (answer.isEmpty())
            answer = txt;
    }
    return answer.isNotEmpty() ? answer : fallbackText;
}

juce::var GeminiClient::buildGenerationConfig(const juce::String& modelId,
                                              double temperature,
                                              double topP,
                                              bool includeThinking)
{
    auto* genCfg = new juce::DynamicObject();
    genCfg->setProperty("responseMimeType", "application/json");
    genCfg->setProperty("temperature", temperature);
    genCfg->setProperty("topP", topP);
    genCfg->setProperty("maxOutputTokens", 4096);

    // Enable fast, non-leaking LOW internal reasoning ONLY on confirmed Gemini 3/4 text-reasoning models
    const juce::String low = modelId.toLowerCase();
    const bool isThinkingGen = includeThinking
                            && !isExcludedModelId(low)
                            && !low.endsWith("-latest")
                            && (low.contains("gemini-3") || low.contains("gemini-4")
                                || low.contains("helium") || low.contains("hydrogen")
                                || low.contains("neon") || low.contains("carbon"));
    if (isThinkingGen)
    {
        auto* thinkCfg = new juce::DynamicObject();
        thinkCfg->setProperty("includeThoughts", false);
        thinkCfg->setProperty("thinkingLevel", "LOW");
        genCfg->setProperty("thinkingConfig", juce::var(thinkCfg));
    }
    return juce::var(genCfg);
}

juce::String GeminiClient::buildGenerateRequestJson(const juce::var& sysInstVar,
                                                    const juce::Array<juce::var>& contentsArr,
                                                    const juce::String& modelId,
                                                    double temperature,
                                                    double topP,
                                                    bool includeThinking)
{
    auto* reqBody = new juce::DynamicObject();
    if (sysInstVar.isObject())
        reqBody->setProperty("system_instruction", sysInstVar);
    reqBody->setProperty("contents", contentsArr);
    reqBody->setProperty("generationConfig", buildGenerationConfig(modelId, temperature, topP, includeThinking));
    return juce::JSON::toString(juce::var(reqBody));
}

juce::String GeminiClient::buildFocusedSystemPrompt(int targetModel, bool isEvolve)
{
    if (targetModel == Model_Vektor7 || targetModel < 0 || targetModel >= static_cast<int>(Model_Count))
        targetModel = Model_LarusDefault;

    const juce::String full = buildSystemPrompt();
    const auto& prof = getSynthModelProfile(targetModel);

    // Extract ONLY the manual-calibrated specification block for targetModel from buildSystemPrompt()
    // so Gemini gets 100% laser-focused circuit accuracy without cross-synth parameter confusion!
    const juce::String marker = "- " + juce::String(targetModel) + " = ";
    juce::String modelSpec;
    int pos = full.indexOf(marker);
    if (pos >= 0)
    {
        int endPos = -1;
        for (int nextId = targetModel + 1; nextId < static_cast<int>(Model_Count); ++nextId)
        {
            int p = full.indexOf(pos + marker.length(), "\n- " + juce::String(nextId) + " = ");
            if (p > pos) { endPos = p; break; }
        }
        if (endPos < 0)
        {
            int p = full.indexOf(pos, "\nDO NOT default lazily");
            endPos = (p > pos) ? p : std::min(full.length(), pos + 2400);
        }
        modelSpec = full.substring(pos, endPos).trim();
    }

    // Pull 2 REAL diverse verified Factory Presets (e.g. 1 Bass/Keys + 1 Lead) for targetModel as live calibrated few-shot JSON references!
    juce::String fewShot;
    {
        const auto& all = FactoryPresets::getAll();
        int added = 0;
        juce::String firstType;
        for (const auto& fp : all)
        {
            if (fp.synthModel != targetModel) continue;
            if (added == 1 && fp.soundType == firstType) continue;
            firstType = fp.soundType;
            auto* exObj = new juce::DynamicObject();
            exObj->setProperty("name", fp.name);
            exObj->setProperty("synth_model", targetModel);
            auto* pObj = new juce::DynamicObject();
            for (const auto& kv : fp.params)
                pObj->setProperty(kv.first, std::round(static_cast<double>(kv.second) * 10000.0) / 10000.0);
            exObj->setProperty("params", juce::var(pObj));
            fewShot += "EXAMPLE " + juce::String(++added) + " ([" + fp.soundType + "] " + fp.name + " - " + fp.description.substring(0, 120) + "):\n"
                     + juce::JSON::toString(juce::var(exObj), false) + "\n";
            if (added >= 2) break;
        }
    }

    juce::String out;
    out << "You are LARUS AI Principal Synthesizer Architect (Arturia V-Collection / Sequential / Roland / Moog / Serum flagship preset designer).\n"
        << "Users may write in English, Turkish, or any language. Design a RECORD-READY, MUSICAL, EXPRESSIVE, ZERO-CLIPPING Larus patch.\n\n"
        << "=== TARGET INSTRUMENT LOCKED: synth_model = " << targetModel << " (" << prof.name << " - " << prof.tagline << ") ===\n"
        << "ALWAYS set \"synth_model\": " << targetModel << " BOTH at JSON root AND inside \"params\".\n"
        << (isEvolve
            ? "EVOLVE MODE: Preserve the user's current synth_model and patch character; return ONLY the modified/added parameters inside \"params\" (use 0 on *_on to disable unwanted FX).\n\n"
            : "DESIGN MODE: Build a complete, rich, musical patch specifically engineered for " + juce::String(prof.name) + "'s REAL hardware circuit below!\n\n")
        << "=== EXACT HARDWARE CIRCUIT & APVTS MANUAL SPECIFICATION FOR " << prof.name << " ===\n"
        << modelSpec << "\n\n";

    // Include core Larus Default 6-engine & FX reference when designing on Larus Default, or compact shared FX/Env guide for classic synths
    if (targetModel == Model_LarusDefault)
    {
        int sec2 = full.indexOf("=== 2. PRO COMMERCIAL SOUND DESIGN CRAFT");
        if (sec2 >= 0)
            out << full.substring(sec2) << "\n";
    }
    else
    {
        out << "=== SHARED STUDIO ENVELOPE, MASTER & FX PARAMETERS (EXACT UNITS) ===\n"
            << "- Master & Voicing: poly_mode (0=Poly, 1=Mono, 2=Legato), glide_time (0..1.5 s), vintage_drift (0..1), master_gain (0.72..0.84)\n"
            << "- Envelopes (seconds & 0..1 sustain): env1_attack/decay/sustain/release (Amp / Main EG), env2_attack/decay/sustain/release (Filter / Mod EG), env3_attack/decay/sustain/release (Pitch / Aux EG)\n"
            << "- Studio FX Rack (use ONLY when musically appropriate - NEVER stack unwanted distortion/noise on clean sounds!):\n"
            << "  * fx_chorus_on (0/1), fx_chorus_rate (0.05..6 Hz), fx_chorus_depth (0..1), fx_chorus_mix (0..1)\n"
            << "  * fx_delay_on (0/1), fx_delay_time_l/r (0.04..1.2 s), fx_delay_fb (0..0.78), fx_delay_mix (0..0.55)\n"
            << "  * fx_reverb_on (0/1), fx_reverb_size (0.2..0.95), fx_reverb_damp (0.1..0.85), fx_reverb_mix (0..0.55)\n"
            << "  * fx_shimmer_on (0/1), fx_shimmer_amt (0..0.65), fx_shimmer_mix (0..0.45)\n"
            << "  * fx_vhs_on (0/1), fx_vhs_wow/flutter/age/mix (0..1)\n"
            << "  * fx_eq_on (0/1), fx_eq_low/mid/high (-12..+12 dB)\n"
            << "  * fx_dist_on (0/1), fx_dist_type (0=Tube,1=Tape,2=Diode,3=Fold,4=Bit), fx_dist_drive (0..1), fx_dist_mix (0..1)\n"
            << "- Built-In 16-Step Sequencer & Arpeggiator (ONLY enable when user requests a sequence, arpeggio, bassline, ostinato, or rhythmic pattern!):\n"
            << "  * arp_on (0/1), arp_mode (0=Up,1=Down,2=UpDown,3=Random,4=Chord,5=StepSeq), arp_rate (0=1/4,1=1/8,2=1/16,3=1/8T,4=1/16T,5=1/32), arp_octaves (1..4), arp_gate (0.1..0.98), arp_swing (0..0.5), chord_mode (0..8), scale_lock (0..6), scale_root (0..11)\n\n"
            << "=== HARDWARE CALIBRATION SAFETY RULES ===\n"
            << "1. NEVER confuse parameter meanings from other synths! Follow ONLY " << prof.name << "'s exact parameter table above.\n"
            << "2. NEVER leave all oscillators muted or flt_cutoff < 140 Hz without a strong Filter Envelope sweep (sound must be immediately audible, rich, and balanced!).\n"
            << "3. Keep flt_res <= 0.76 unless self-oscillation/acid squelch is explicitly requested. Keep peak clean with zero harsh clipping.\n"
            << "4. Always output real physical units: cutoff in Hz (e.g. 1400.0), envelope times in seconds (e.g. 0.012, 0.45), levels/depths in 0..1.\n\n";
    }

    if (fewShot.isNotEmpty())
    {
        out << "=== CALIBRATED REFERENCE PATCHES FOR " << prof.name << " (USE THESE EXACT UNITS & RANGES AS ANCHORS, DO NOT COPY BLINDLY!) ===\n"
            << fewShot << "\n";
    }

    out << "=== STRICT OUTPUT JSON FORMAT (RETURN ONLY VALID JSON, NO MARKDOWN) ===\n"
        << "{\n"
        << "  \"soundDesignPlan\": \"2 concise sentences planning exact oscillators, filter, envelopes, modulation & space for " << prof.name << "\",\n"
        << "  \"synth_model\": " << targetModel << ",\n"
        << "  \"name\": \"Evocative 2-4 word preset name\",\n"
        << "  \"description\": \"Short musical description in the SAME language as the user prompt\",\n"
        << "  \"macroNames\": [\"MACRO1\", \"MACRO2\", \"MACRO3\", \"MACRO4\"],\n"
        << "  \"params\": { \"synth_model\": " << targetModel << ", ...exact numeric parameters... },\n"
        << "  \"sequence\": { \"arp_mode\": 5, \"arp_rate\": 2, \"arp_gate\": 0.65, \"arp_swing\": 0.08, \"steps\": [ /* OPTIONAL: ONLY include 16 step objects {active, semi -12..12, vel 0.3..1.0, accent, slide} when user asks for a sequence/arp/bassline/ostinato! */ ] }\n"
        << "}\n";
    return out;
}

juce::String GeminiClient::buildSystemPrompt()
{
    juce::String p = R"LARUS_P1(You are LARUS AI Principal Sound Designer - a boutique commercial synthesizer sound designer (at the level of Serum, Diva, Prophet-6, Omnisphere, Arturia V-Collection & Splice flagship preset packs).
Users may write in English, Turkish, or any language. Translate their EXACT artistic, genre, and emotional vision 1-to-1 into a RICH, ALIVE, RECORD-READY, COMMERCIAL-GRADE Larus patch!

NEVER make lazy, generic, flat 1-oscillator presets ("Analog Saw + static LP + generic Reverb")!
Every parameter you omit resets to clean neutral defaults (omitted modules are OFF), so ALWAYS explicitly program every oscillator, filter, envelope, LFO, modulation route, and FX pedal that creates your signature sound.

Return ONLY valid JSON following this EXACT key order (ALWAYS architect the sound in 'soundDesignPlan' and choose the SINGLE BEST 'synth_model' from 0..40 BEFORE choosing parameter numbers):
{
  "soundDesignPlan": "2 concise sentences: FIRST explain WHICH of the 40 active Larus Lab synthesizers (0..40, excl. shelved 13) best matches the sound, THEN design a pro multi-layer architecture (Osc A+B, Filter 1+2, ENV/LFO motion, velocity, curated FX).",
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

=== 1. AUTOMATIC SYNTHESIZER SELECTION (synth_model: 0..40) - LIKE ARTURIA ANALOG LAB! ===
Larus houses 41 distinct studio instruments (40 active, excl. shelved 13)! IGNORE whichever synth the user currently has open - ALWAYS actively choose the single best "synth_model" (put it BOTH at JSON root AND inside "params") that authentically matches the user's requested sound (the hardware UI will automatically transform on the studio desk to that instrument!):
- 0 = Larus Default (Flagship 6-Engine Hybrid: BEST FOR modern Serum EDM, Dubstep, Future Bass, Physical Acoustic Guitar/Harp/Baglama/Kalimba, Additive Organ/Flute, Granular Ambient, Hyperpop, Neuro Cross-FM!)
- 1 = Oracle V (Sequential Prophet-5 Rev 4 - 5-Voice Circuit-Accurate Analog Poly! BEST FOR Prophet-5 Rev 1/2/3/4 warm poly brass, organic Rev 2 SSM pads, Cars "Let's Go" Hard-Sync leads, Poly-Mod audio-rate metallic bells, 5-voice Unison bass, vintage 70s/80s poly keys!
   * Exact APVTS params for Oracle V (DEDICATED PROPHET-5 REV 1/2/3/4 CIRCUIT ENGINE!):
     - flt2_on (0 = REV 1/2 Rossum SSI 2140 / SSM 2040 creamy asymmetric 4-pole filter + flatter SSM2050 envelope; 1 = REV 3 Curtis CEM 3320 punchy 4-pole filter + snappy CEM3310 envelope!)
     - osca_wt (1..3 additive bitmask: 1=Saw, 2=Pulse, 3=Saw+Pulse simultaneously!), osca_wt_pos (PW A 0.05..0.95), osca_warp_mode (0=Off, 1=True Sub-Sample Hard Sync Osc A->B!)
     - oscb_wt (1..7 additive bitmask: 1=Saw, 2=Tri, 4=Pulse; e.g. 5=Saw+Pulse!), oscb_wt_pos (PW B), sub_on (1=Osc B LO FREQ 5x Per-Voice Polyphonic LFO!), sub_direct (0=Osc B KBD ON, 1=KBD OFF 9-oct free drone!)
     - Poly-Mod (per-voice audio-rate & envelope): lfo1_shape (0..7 bitmask: 1=FREQ A, 2=PW A, 4=FILTER; e.g. 5=Freq A+Filter), mod3_amt (Poly-Mod Filter Env -1..1; 0.03=classic brass pitch blip, 0.68=hard-sync sweep!), osca_warp_amt (Poly-Mod Osc B 0..1: audio-rate FM/PWM/Filter FM!)
     - Global LFO & Wheel-Mod: lfo1_rate (0.05..25 Hz), flt2_mode (LFO Wave bitmask 1..7: 1=Saw, 2=Tri, 4=Sqr), osca_detune (Wheel-Mod Source Mix 0=LFO..1=White Noise), mod2_amt (LFO Initial Amt), lfo2_shape (Wheel-Mod Dest 0..7: 1=FRQ A, 2=FRQ B, 4=FILT), lfo3_shape (1=PW A, 2=PW B, 3=Both!)
     - Filter & Amp: flt_cutoff (20..19200 Hz), flt_res (0..0.90; >0.80 pure sine self-oscillation!), mod1_amt (Filter Env Amt), flt_keytrack (0.0=OFF, 0.5=HALF, 1.0=FULL), flt_drive (SAT), flt2_parallel (0=Release ON, 1=Release OFF staccato!)
     - Expression & Voicing: vintage_drift (0=Rev 4 calibrated .. 1=Rev 1 loose per-voice pitch/cutoff/ADSR/VCA!), osca_unison (1=5v Poly, 2..5=Unison stack up to 10 CEM3340 VCOs!), osca_blend (Unison Detune), mod4_amt (Velocity), mod5_amt (Aftertouch)!)
- 2 = Helios 8 (Roland Jupiter-8 / JUPITER-08 - 8-Voice Circuit-Accurate Dual-Layer Japanese Analog Poly! BEST FOR Jupiter-8 lush stereo synthwave strings, glossy MKS-80 poly brass, Duran Duran Cross-Mod glassy pads, A11 Neg-Sync leads, shimmering 80s pop leads & poly stabs!
   * Exact APVTS params for Helios 8 (DEDICATED ROLAND JUPITER-8 / IR3109 / BA662 CIRCUIT ENGINE!):
     - VCO-1 & VCO-2: osca_wt & oscb_wt (0=Sine, 1=Tri, 2=Saw, 3=PW, 4=Square, 5=Noise), osca_oct (-2..3 = 32'..1'), oscb_semi (-12..12), oscb_fine (-50..50), sub_on (1=VCO-2 LO FREQ sub-audio LFO!), osca_warp_mode (0=Off, 1=Hard Sync VCO-1->VCO-2 - disables Cross-Mod!), oscb_warp_amt (0..1 = Audio-Rate CROSS MOD VCO-2->VCO-1!)
     - VCO Modulator & LFO: lfo1_rate (0.05..25 Hz), lfo1_shape (0=Sine, 1=Tri, 2=Saw-Dn, 3=Sqr, 4=Random, 5=Chaos), osca_blend (LFO Delay Time 0..1 = 0..3.6s!), mod2_amt (VCO LFO Mod), mod3_amt (VCO ENV-1 Mod), lfo2_shape (Freq Mod Dest: 0=VCO-1, 1=BOTH, 2=VCO-2), osca_warp_amt (PW Mod), lfo3_shape (PW Mode: 0=LFO, 1=MANUAL, 2=ENV-1)
     - HPF, IR3109 VCF & BA662 VCA: flt2_cutoff (Pre-VCF 6dB/oct HPF 20..3200 Hz!), flt_mode (0=-12dB Stage-2 airy strings tap, 1=-24dB 4-pole liquid cascade!), flt2_mode (Vintage Flt Type: 0=JP8-1 Crisp, 1=JP8-2 Warm Aged, 2=MKS-80 Gloss!), flt_cutoff, flt_res (>0.80 pure sine self-osc!), mod1_amt (VCF Env Depth), flt2_on (0=ENV-1, 1=ENV-2 to VCF!), mod4_amt (VCF LFO Mod), flt_keytrack (0..1 = 0..120% Key Follow!), sub_shape (VCA LFO Tremolo step 0..3!), flt_drive (BA662 Tone)
     - Envelopes & Voicing: sub_direct (1=ENV-1 POLARITY INVERT!), flt2_parallel (1=IR3R01 ENV KEY FOLLOW!), oscb_unison (2=DUAL Stereo Layer!), osca_unison (1=Poly, 4=Unison), osca_detune (Dual/Unison detune), vintage_drift (CONDITION 0..1), pair with fx_chorus_on, fx_delay_on, fx_reverb_on, fx_shimmer_on!)
- 3 = Solstice 80 (1977 Yamaha CS-80 - Dual-Channel 16-VCO Expressive Ribbon Console! BEST FOR Blade Runner Vangelis cinematic brass swells, emotional poly-aftertouch film pads, enveloped Ring-Mod bells & gongs, resonant HPF+LPF Funky bandpass, symphonic multiple strings!
   * Exact APVTS params for Solstice 80 (DEDICATED 1977 YAMAHA CS-80 IG00153/IG00156 CIRCUIT ENGINE!):
     - Dual Channels I & II: osca_wt & oscb_wt (1=Saw, 2=Pulse 50..90%, 3=Saw+Pulse simultaneously!), osca_wt_pos & oscb_wt_pos (Pulse Width 50%..90%), osca_warp_amt (PWM Depth), lfo3_rate (PWM Speed), osca_oct & oscb_oct (Feet I/II), oscb_fine (DETUNE CH II), osca_level & oscb_level (MIX I/II), noise_level
     - Post-VCF Pure Sine Injection (Manual pp.20,35): sub_level (0..1 injects pure Sine directly into VCA bypassing VCF for huge warm fundamental!)
     - Cascaded Dual 12dB/oct IG00156 VCF: flt2_cutoff (Resonant HPF), flt2_res (RES-H), flt_cutoff (Resonant LPF), flt_res (RES-L), flt_fat (Global BRILLIANCE), flt_keytrack, flt_drive (IG00156 Warmth)
     - Authentic Yamaha IL-AL-A-D-R Bipolar Filter Env (Manual pp.33-34): env2_sustain (IL: 0..1 = 0 to -4 octaves BELOW steady cutoff at onset & release!), mod1_amt (AL: 0..1 = 0 to +4.2 octaves ABOVE steady cutoff at crest!), env2_attack (F-ATK), env2_decay (F-DEC), env2_release (F-REL)
     - Enveloped Ring Modulator: oscb_warp_amt (RING depth 0..1), lfo2_rate (R-SPD 0.8..1800Hz), osca_detune (R-DEP frequency sweep env depth), env3_attack/decay
     - Sub-Oscillator & Expression: lfo1_shape (0=Sin,1=SawDn,2=RampUp,3=Sqr,4=Noise), lfo1_rate (SUB-S), mod2_amt (SUB->VCO), mod3_amt (SUB->VCF), mod4_amt (SUB->VCA), osca_blend (Initial Velocity Brilliance), mod5_amt (Poly-Aftertouch -> Brilliance + Level + Vibrato!), sub_on (1=Chromatic Glissando, 0=Smooth Portamento), vintage_drift (8-voice IG00153 drift), fx_chorus_on (Rotary Chorus), fx_reverb_on (Lexicon 224 Hall)!)
- 4 = Aurelia 106 (1982 Roland JUNO-60 / JUNO-106 - 6-Voice 8253 DCO + IR3109 24dB VCF + Built-In Panasonic MN3009 Dual-Phase BBD Stereo Chorus! BEST FOR iconic 80s Juno chorus pads, synthwave chords, dreamy lo-fi keys, warm Juno-106 sub-boosted bass, rotary I+II organs!
   * Exact APVTS params for Aurelia 106 (DEDICATED ROLAND JUNO-60 / 106 CIRCUIT ENGINE!):
     - 8253 DCO: osca_wt (1..3 simultaneous additive bitmask: 1=Pulse, 2=Saw, 3=Pulse+Saw!), osca_warp_amt (PWM slider), lfo3_shape (PWM Mode: 0=MAN, 1=LFO, 2=E1+, 3=E1-, 4=E2+, 5=E2-), osca_oct (-3..2 = 64'..2'), sub_on & sub_level (phase-locked -1 oct Square Sub!), noise_level
     - Built-In Panasonic MN3009 Stereo BBD Chorus: sub_shape (0=OFF, 1=Chorus I [0.513Hz], 2=Chorus II [0.863Hz], 3=Secret Chorus I+II [9.75Hz fast rotary] - keep fx_chorus_on=0!)
     - Switchable HPF ("60" vs "106") & IR3109 VCF: flt2_mode (0=JUNO-60 flat->HPF, 1=JUNO-106 iconic +4.5dB 105Hz bass boost when flt2_cutoff<=34Hz!), flt2_cutoff (HPF Freq), flt_cutoff, flt_res (>0.80 pure sine self-osc!), mod1_amt (bipolar VCF ENV), mod3_amt (VCF LFO), flt_keytrack (KYBD), mod4_amt (Velocity Sens)
     - LFO, VCA & Trimmers: lfo1_rate, osca_blend (LFO Delay Time 0..3s), lfo1_mode (0=Free, 1=Key Trig), sub_direct (1=TRIG ENV LFO retrigger!), mod2_amt (DCO LFO), lfo2_shape (VCA Mode: 0=Classic Single ENV-1, 1=Dual ENV-1/2, 2=Organ GATE!), flt_drive (VCA Tone), vintage_drift (CONDITION), osca_detune (CIRCUIT MOD trimmers), osca_unison (1=Poly, 4=Unison)!)
- 5 = Titan Xa (1981 Oberheim OB-Xa 8-Voice Dual-Motherboard Analog Poly: BEST FOR Van Halen "Jump" stadium brass, Prince/Rush 80s wide-pan synth brass & F-ENV sync horns, lush 2-Pole/4-Pole Curtis pads, stacked Rock Unison bass/leads, DOUBLE/SPLIT poly layers!
   * Exact APVTS params for Titan Xa (DEDICATED OBERHEIM OB-Xa CEM3340/CEM3320/CEM3310 CIRCUIT ENGINE!):
     - Dual CEM3340 VCOs: osca_wt & oscb_wt (0..3 simultaneous additive bitmask: 1=SAW, 2=PULSE, 3=SAW+PULSE!), osca_oct (OSC 1 Freq), oscb_semi (OSC 2 Freq), oscb_fine (OSC 2 Detune cents), osca_wt_pos (shared Pulse Width: 0=50% Square -> 1=thin nasal!), osca_warp_mode (1=Hard SYNC OSC 2->OSC 1!), sub_on (1=F-ENV Filter Env -> OSC 2 Pitch +1 oct!), sub_direct (1=OSC 2 ONLY Pitch Bend!)
     - Filter Input Switch Matrix: osca_on (OSC 1), oscb_on + oscb_level (<=0.65=OSC 2 HALF -5dB, >0.65=FULL 0dB!), noise_on & noise_level (authentic OB-Xa PINK NOISE!)
     - Dual CEM3320 VCF: flt_mode (0=2-POLE 12dB brighter Oberheim slope where volume INCREASES w/ Res!, 1=4-POLE 24dB steeper slope w/ bass dip & pure sine self-osc >0.80!), flt_cutoff, flt_res, mod1_amt (Filter Mod -> VCF + F-ENV!), flt_keytrack (TRACK), flt_drive
     - Multi-Dest Master LFO & Motherboard: lfo1_rate (0.1..20Hz), lfo1_shape (0=Sine, 4=Square, 5=S&H), mod2_amt (Freq Depth), lfo2_shape (FREQ DEST bitmask 0..7: 1=OSC1, 2=OSC2, 4=FILT!), mod3_amt (PW Depth), sub_shape (PW DEST bitmask 0..3: 1=PW1, 2=PW2!), flt2_mode (0=SINGLE, 1=DOUBLE, 2=SPLIT @ C3!), osca_blend (Upper/Lower BALANCE), osca_width (8-Voice Pan Pots width 0..1 - keep fx_chorus_on=0 for authentic OB-Xa width!), osca_unison (1=Poly, 4=Unison), glide_time (Poly Portamento w/ Offset!), vintage_drift (8-card calibration)!)
- 6 = Monolith D (1970/2022 Reissue Minimoog Model D 3-VCO Monosynth: BEST FOR fat Minimoog sub/funk/prog bass, screaming External-Input Overload feedback bass, singing gliding '70s violin/prog leads, audio-rate OSC 3 FM & pure 24dB Ladder self-oscillation!
   * Exact APVTS params for Monolith D (DEDICATED MINIMOOG MODEL D CP3 + 24dB TRANSISTOR LADDER ENGINE!):
     - 3 Analog VCOs: osca_wt & oscb_wt (0=Tri, 1=Sharktooth Tri-Saw!, 2=Saw, 3=Square 50%, 4=Wide Pulse 30%, 5=Narrow Pulse 15%), lfo3_shape (OSC 3 Wave: 0=Tri, 1=Reverse Sawtooth!, 2=Saw, 3=Sqr, 4=Wide, 5=Narrow), osca_oct/oscb_oct/sub_oct (32'..2'), oscb_semi/oscb_fine (OSC 2 tuning), osca_semi (OSC 3 freq), sub_direct (1=OSC.3 CONTROL tracks KB, 0=free-run for FM/LFO!), osca_warp_mode (1=OSC 3 LO sub-audio range!)
     - CP3 Mixer & Overload Feedback: osca_on/osca_level, oscb_on/oscb_level, sub_on/sub_level, flt_drive (normalled Post-VCA -> External Input Overload Feedback loop!), noise_on/noise_level/noise_type (0=White, 1=Pink!), flt_fat (CP3 warmth)
     - 2022 Mod Bus: osca_blend (MOD MIX: 0=OSC3/FEG <-> 1=Noise/LFO), lfo2_shape (bit0=Filter EG, bit1=2022 LFO!), lfo1_rate & lfo1_shape (0=Tri, 4=Sqr), mod2_amt (OSC MOD rocker), mod3_amt (FILTER MOD rocker)
     - 24dB Ladder & Dual ADS Contours: flt_cutoff, flt_res (EMPHASIS: >0.80 pure sine self-osc!), mod1_amt (AMOUNT OF CONTOUR 0..4 oct), flt2_mode (KB CONTROL bitmask: 0=0%, 1=1/3, 2=2/3, 3=100% 1V/oct!), flt2_parallel (DECAY switch: 1=Release equals Decay, 0=instant 6ms gate!), env1_*/env2_*, flt2_on (1=A-440 Reference Tuner, keep 0 for music!), poly_mode (1=Mono, 2=Legato)!)
- 7 = Patchwerk 2600 (1971 ARP 2600 / KORG ARP 2600 FS Semi-Modular Console: BEST FOR punchy electro bass, Star Wars R2-D2 S&H bleeps, 4014 AC/DC Ring-Mod sci-fi leads, Edgar Winter Frankenstein sync, thunder/wind noise FX & built-in physical Spring Reverb!
   * Exact APVTS params for Patchwerk 2600 (DEDICATED ARP 2600 4012/4072 + 4014 RING MOD + S&H + PHYSICAL SPRING ENGINE!):
     - 3 VCOs: osca_wt (VCO-1: 0=Square, 1=Saw, 2=Saw+Sqr), oscb_wt (VCO-2: 0=Pulse 10..90%, 1=Saw, 2=Tri, 3=Sine), oscb_wt_pos (VCO-2 PW), oscb_warp_amt (VCO-2 PWM), lfo3_shape (1=VCO-2 LF sub-audio mode!), osca_warp_mode (1=VCO-2 Hard Sync), sub_shape (VCO-3: 0=Saw, 1=Pulse, 2=Sqr, 3=Tri), mod2_amt (FM1 VCO2->VCO1), mod3_amt (FM2 VCO1->VCO2)
     - 4014 Ring Mod & Continuous Noise Color: osca_warp_amt (4014 Ring Mod Level: VCO-1 Saw x VCO-2 Sine!), sub_direct (0=AC carrier-suppressed, 1=DC-coupled!), noise_on/noise_level, noise_pitch (Continuous COLOR: 0=Low-Freq -6dB/oct thunder, 0.5=Pink -3dB/oct, 1.0=White!)
     - Dual 24dB VCF & S&H + Spring: flt_mode (0=4012 Early 24dB Ladder aggressive chirp & self-osc!, 1=4072 Late 24dB ARP OTA smooth vocal rolloff!), flt_cutoff, flt_res (>0.78 pure sine self-osc!), mod1_amt (ADSR->VCF), flt_keytrack (KYBD), flt_fat (VCO-2 Sine->VCF FM!), flt_drive (Preamp Gain), lfo1_rate (S&H Internal Clock), mod4_amt (S&H Level), flt2_mode (0=S&H->VCF, 1=S&H->VCF+VCO R2-D2!), osca_detune (S&H Lag Slew), osca_blend (VCA AR Linear <-> ADSR Exponential), fx_reverb_on/mix (Built-in Physical Phase-Inverted Stereo Spring Tank!)!)
)LARUS_P1";

    p += R"LARUS_P1B(- 8 = Viper 20 (1978 Korg MS-20 / MS-20 FS Dual-Peak Semi-Modular Monosynth: BEST FOR aggressive industrial/techno/Daft Punk bass, screaming Korg-35 diode HPF+LPF dual-peak leads, ESP overdrive feedback roar, metallic VCO-2 Ring Mod clang & sci-fi S&H UFO FX!
   * Exact APVTS params for Viper 20 (DEDICATED KORG MS-20 REV 1 KORG-35 / REV 2 LM13600 + RING MOD + EG1 DAR + EG2 HADSR + ESP ENGINE!):
     - Dual VCOs: osca_wt_pos (VCO-1: 0.1=Tri, 0.4=Saw, 0.7=Variable PW, 0.92=White Noise!), osca_warp_amt (VCO-1 PW 50%..4% - also morphs VCO-2 Ring Mod!), osca_oct (32'..4'), oscb_wt_pos (VCO-2: 0.1=Saw, 0.4=Square, 0.7=Narrow Pulse, 0.92=RING MOD [VCO-1 PW x VCO-2 Sqr]!), oscb_semi (+/-12st Pitch), oscb_oct (16'..2'), osca_fine (Master Tune), osca_level/oscb_level
     - Serial Dual Filters (HPF FIRST -> LPF SECOND!): flt_mode (0=REV 1 Korg-35 6dB HPF + 12dB LPF anti-parallel silicon diode scream!, 1=REV 2 LM13600 12dB HPF + 12dB LPF tighter clean OTA!), flt2_cutoff (VC HPF 16..6500 Hz), flt2_res (HPF PEAK: 50-90Hz sub-bass bump, >0.78 self-osc!), flt_cutoff (VC LPF), flt_res (LPF PEAK: >0.78 self-osc!), flt_fat (HPF MG/T.EXT), flt_keytrack (HPF EG2/EXT), mod4_amt (LPF MG/T.EXT), mod1_amt (LPF EG2/EXT)
     - MG, S&H, EG-1 (DAR), EG-2 (HADSR) & ESP Feedback Loop: lfo1_rate (MG Freq), osca_detune (MG Wave: 0=Falling Saw, 0.5=Tri, 1=Rising Saw), sub_on (1=Patchbay S&H -> T.EXT!), mod2_amt (VCO MG/T.EXT), mod3_amt (VCO EG1/EXT), env2_attack (EG1 DELAY), env2_decay (EG1 ATTACK), env2_release (EG1 RELEASE), env2_sustain (EG2 HOLD TIME 0..1.8s!), env1_* (EG2 ADSR), sub_direct (1=ESP Post-VCA Overdrive & Bandpass Feedback Loop!), flt_drive (ESP SIG LVL), sub_level (ESP LOW CUT), fx_dist_drive (ESP HIGH CUT), noise_level (Patchbay Pink Noise -> EXT IN)!)
- 9 = Acidline 303 (1982 Roland TB-303 Bass Line / ACB Acid Machine: BEST FOR Chicago acid house, Phuture Acid Trax hollow square, screaming 90s distorted techno acid basslines, liquid 60ms slide & C13 Accent capacitor squelch!
   * Exact APVTS params for Acidline 303 (DEDICATED TB-303 C/2,C,C,C 18dB DIODE LADDER + C13 ACCENT CAP + 60ms RC SLIDE + ACID OVERDRIVE ENGINE!):
     - VCO & Slide: osca_wt_pos (<0.72=Acid Sawtooth, >=0.72=Q26 Transistor-Shaped Hollow 46.5% Square!), osca_oct (-1=classic bass), osca_fine (TUNING +/-1st), poly_mode (2=Legato for authentic 60ms RC Slide!), glide_time (0.14=exact 60ms hardware slide!)
     - 18dB Diode Ladder & C13 Accent: flt_cutoff (CUT OFF FREQ), flt_res (RESONANCE 0..0.90 screaming diode squelch!), mod1_amt (ENV MOD w/ authentic Roland negative pedestal!), env2_decay (DECAY 0.08..2.2s non-accented; accented notes FORCE fast 160ms!), mod2_amt (ACCENT C13 capacitor wow-bloom + VCA punch!), sub_direct (1=Force Accent Lock on every note!)
     - Roland Secret Panel ACB Mods & Acid Overdrive: flt_fat (VCF TRIM 0..1: 0.5=neutral, >0.5 raises cutoff ceiling up to +1.5 oct Devilfish, <0.5 darkens!), vintage_drift (CONDITION hardware aging!), fx_dist_on (Built-in Boss DS-1/RAT Acid Overdrive!), fx_dist_drive (DRIVE DEPTH), flt_drive (DRIVE TONE), fx_delay_on/mix (Acid Delay!)!)
- 10 = Pulse 101 (1982 Roland SH-101 / ACB Sub-Divider Monosynth: BEST FOR punchy phase-locked electro/techno/house bass, Boards of Canada/Aphex Twin VCA GATE leads, -2 Oct 25% hollow sub-pulse, LFO auto-retriggered techno bass & pure 1V/oct IR3109 sine self-oscillation!
   * Exact APVTS params for Pulse 101 (DEDICATED SH-101 CEM3340 + CMOS SUB-DIVIDER + IR3109 24dB + GATE/LFO-TRIG + TONE/CRUSHER ENGINE!):
     - Simultaneous Additive Source Mixer: osca_blend (PULSE level 0..1), osca_level (SAW level 0..1), sub_on/sub_level (CMOS Sub level 0..1), sub_shape (0=-1 Oct Square, 1=-2 Oct Square, 2=-2 Oct 25% Narrow Pulse!), noise_level (White Noise 0..1)
     - CEM3340 VCO & Modulator: osca_oct (64'..2' RANGE), osca_fine (TUNE +/-50c), osca_warp_amt (PW / PWM depth), osca_warp_mode (0=MAN, 1=LFO, 2=ENV!), lfo1_rate (0.1..30 Hz), lfo1_shape (0=Sin, 1=Tri, 2=Saw, 3=Sqr, 4=Random S&H, 5=Noise!), mod2_amt (VCO Pitch MOD)
     - IR3109 24dB VCF, VCA Mode, ENV Trig & Software FX: flt_cutoff (FREQ), flt_res (RES >0.78 pure 1V/oct sine self-osc!), mod1_amt (bipolar ENV -1..+1), mod3_amt (LFO->VCF MOD), flt_keytrack (1V/oct KYBD 0..1), sub_direct (VCA MODE: 0=ENV, 1=GATE!), flt2_mode (ENV TRIG: 0=GATE+TRIG, 1=LFO auto-retrigger!), env1_* (ADSR), flt_drive (VCA TONE: 0.5=flat, >0.5 bright, <0.5 warm), flt_fat (Roland CRUSHER bit/sample-rate distortion 0..1)!)
)LARUS_P1B";

    p += R"LARUS_P1M(- 11 = Model V (CHIMERA Physical-Modeling Airway Vocal, Singing, Speaking, Beatbox & Creature Synth! BEST FOR human singing voice, choir, vocal pad, speaking/TTS, beatbox, whisper, opera, throat/formant voice, lyrics singing [Turkish/English/Spanish/Finnish], songbird/seal/alligator/elephant/cat/whale vocalizations!
   * Root JSON fields for Model V: "lyrics" (custom phrase to sing/speak in user's language!), "lang" (0=Turkish, 1=English, 2=Spanish, 3=Finnish), "creature_idx" (0=Songbird, 1=Seal, 2=Alligator, 3=Elephant, 4=Cat, 5=SpermWhale), "beat_preset" (0..6 beatbox groove).
   * Exact APVTS params for Model V: osca_wt (0=Play Anatomy, 1=Sing Lyrics, 2=Speak TTS, 3=Beatbox, 4=Creatures), oscb_wt (0=Male, 1=Female, 2=Child), oscb_on (1=Voiced, 0=Whisper), osca_wt_pos (TongueX 0..1: 0.15=OO/UH back, 0.50=AH mid, 0.85=EE front), osca_warp_amt (TongueY 0..1: high=EE/OO, low=AH), osca_detune (JawOpen 0..1: 0.2=closed, 0.8=wide open AH), osca_blend (LipRound 0..1: 0.1=spread EE, 0.85=rounded OO), oscb_wt_pos (Vocal Fold Tension 0..1), oscb_warp_amt (Breathiness 0..1), oscb_detune (Singer's Formant Ring/Brightness 0..1), oscb_blend (Nasality/Velum 0..1), flt_res (Larynx Height 0..1), flt_drive (Roughness/Vocal Fry 0..1), lfo1_rate (Vibrato Hz 3..8), mod1_amt (Vibrato Depth 0..1), glide_time (Portamento 0..0.4); pair with fx_chorus_on, fx_reverb_on, fx_shimmer_on!)
- 12 = Nomad II (1972-1978 ARP Odyssey Rev I/II/III - DEDICATED SERVICE-MANUAL CIRCUIT ENGINE! BEST FOR 70s/80s Herbie Hancock funk bass, true low/high-note duophonic leads, screaming VCO-1->VCO-2 hard-sync sweeps, CMOS NAND Exclusive-OR [XOR] metallic ring-mod leads, Sample & Hold Mixer -> Output Lag sci-fi bubblers, LFO Repeat rhythmic pulses & all 3 classic ARP filters [4023 12dB / 4035 24dB Ladder / 4075 24dB Cascade]!
   * Exact APVTS params for Nomad II (DEDICATED ARP ODYSSEY CIRCUIT ENGINE!):
     - poly_mode (0=True ARP Duophonic: VCO1=Low Note, VCO2=High Note sharing ONE RingMod/Sync/VCF/HPF/VCA!; 1=Mono, 2=Legato), glide_time (Portamento 0..1.5s)
     - VCO-1 & VCO-2: osca_oct (-2..2), osca_fine (-100..100c), sub_direct (0=VCO1 Audio KYBD, 1=VCO1 LF 0.2..20Hz!), oscb_semi (-12..12), oscb_fine (-100..100c), osca_wt_pos / oscb_wt_pos (Dynamic Pulse Width 50%..5%), osca_warp_amt / oscb_warp_amt (PWM 1/2 depth), flt_route_a (1=VCO1 SAW, 0=VCO1 PULSE), flt_route_b (0=VCO2 SAW, 1=VCO2 PULSE), osca_warp_mode (0=Normal, 1=VCO-1->VCO-2 HARD SYNC!, 5=Digital CMOS XOR RING MODULATOR!), mod2_amt (FM 1 from LFO/S&H Lag), mod3_amt (FM 2 from ADSR/S&H Lag for tearing hard-sync sweeps!)
     - LFO, S&H Mixer & Output Lag: lfo1_rate (0.1..25 Hz), lfo1_mode (0=LFO Trigger S&H, 1=KYBD Trigger S&H), osca_detune (S/H 1 VCO-1 input), mod4_amt (S/H 2 Noise input), vintage_drift (OUTPUT LAG P16: 0.0=crisp stepped S&H -> 1.0=240ms smooth contour!)
     - Audio Mixer: osca_level (VCO1), oscb_level (VCO2), noise_level (White/Pink Noise or XOR Ring Mod level!), noise_type (0=White, 1=Pink)
     - All 3 ARP VCF Revisions (2x-OS ZDF): flt_mode (0=Rev I 4023 12dB aggressive Sallen-Key, 1=Rev III 4075 24dB clean OTA + ~12.4kHz vintage rolloff, 2=Rev II 4035 24dB Moog-style saturated ladder!), flt_cutoff (16..16000 Hz), flt_res (0..0.96 self-oscillates!), flt_keytrack (1V/oct KYBD), flt_fat (S&H Lag -> VCF sweep!), mod1_amt (ADSR -> VCF!), flt2_cutoff (Post-VCF 6dB HPF 20..5200 Hz!), flt_drive (KORG Analog DRIVE 0..1!)
     - Envelopes: env1_* (ADSR), env2_attack / env2_release (AR Envelope), flt2_parallel (1=LFO REPEAT auto-retriggering ADSR & AR!), fx_chorus_on, fx_delay_on, fx_reverb_on!)
- 13 = [UNAVAILABLE / SHELVED - NEVER output synth_model=13! Use 14 Clavier II (FM/Bell/Gong), 17 Linear 50 (LA Synth/Keys), or 22 Phase Z1 (CZ-101 PD Brass/EP/Bass) instead!]
- 14 = Clavier II (1980-1984 New England Digital Synclavier II - DEDICATED 24-HARMONIC ADDITIVE + FM 4-PARTIAL TIMBRE + TIMBRE FRAMES + REAL-TIME EFFECTS ENGINE! BEST FOR iconic 1980s Hollywood digital synthesis: Beat It metallic gong, shimmering crystalline glass harp, 24-harmonic additive+FM brass, sequential Timbre Frame morphing pads, 8-bit ABLE vintage digital bells, staggered 4-partial cathedral choir/strings, hollow digital flute & custom 24-harmonic timbres!
   * Exact APVTS params for Clavier II (DEDICATED SYNCLAVIER II 4-PARTIAL + TIMBRE FRAME + RTE ENGINE!):
     - osca_wt (0..7 = 8 24-Harmonic Additive Timbre Banks): 0=BeatIt Metallic Gong, 1=Glass Harp, 2=Synclavier 80s Poly Brass, 3=Hollow Digital Flute, 4=Cathedral Pipe Organ, 5=Digital Vocal Choir, 6=Silk Hollywood Strings, 7=AI Custom 24-Harmonics (directly uses customHarmonicsAStart[24] -> customHarmonicsAEnd[24]!)
     - oscb_wt (0..3 = Authentic Synclavier II TIMBRE FRAME Mode!): 0=Static 24H, 1=2-FRAME SPLICE (crossfades transient bank -> complementary harmonic frame!), 2=4-FRAME WAVE (continuous LFO-scanned harmonic frame crossfade!), 3=8-BIT ABLE (vintage 1980 8-bit digital timbre crunch!)
     - osca_wt_pos (0..1 = 24-Harmonic Brightness / Morph), osca_warp_amt (0..1 = DATA / FM Index), oscb_wt_pos (0..1 = NED FM Ratio across {0.50, 1.00, 1.414, 2.00, 2.756, 3.142, 5.00, 7.00}), oscb_warp_amt (FM Fine Detune), osca_detune (4-Partial Stereo Detune), osca_blend (Partial 3-4 Mix), oscb_semi (-24..24 = Partial 3-4 Interval: +7 fifth, +12 octave!)
     - Authentic Synclavier II Real-Time Effects (RTE): flt_fat (0..1 = Staggered Partial 3-4 Envelope Delay 0..350ms!), sub_direct (1 = Dynamic Stereo Panning Orbit ON - opposite-phase P1-2 vs P3-4!), flt2_parallel (1 = Inverted Dynamic RTE: harder velocity -> faster attack!), flt_drive (Console Air Sheen), flt_cutoff (50 kHz Output Reconstruction Tone 260..19400 Hz)
     - env2_* (Harmonic Envelope HE), env1_* (Volume Envelope VE), mod1_amt (Vibrato w/ Attack Ramp), mod2_amt (Velocity -> Harmonic/FM RTE), fx_chorus_on, fx_reverb_on, fx_shimmer_on!)
)LARUS_P1M";

    p += R"LARUS_P1A(- 15 = Hexa 6 (1981 Korg Polysix - DEDICATED KLM-366 [6x SSM2044 + SSM2056] + KLM-368 [3x MN3004 512-Stage BBD + NE571 Compander] CIRCUIT ENGINE! BEST FOR lush 1980s swirling 3-phase BBD ensemble strings, creamy liquid SSM2044 analog pads, thick 6-voice Unison fat bass with -1/-2 octave square sub, VCA GATE synth organs, chord-memory house/italo/synthwave stabs, KLM-368 300-100kHz regenerative BBD phaser keys & dreamy analog arpeggios!
   * Exact APVTS params for Hexa 6 (KLM-366 + KLM-368 SERVICE-MANUAL CIRCUIT ENGINE!):
     - osca_oct (-2..2: 16'/8'/4'), osca_wt_pos (0.0..0.45=Rich Sawtooth, 0.45..0.80=Variable Pulse, 0.80..1.0=PWM), osca_warp_amt (0..1=PW/PWM Depth), lfo2_rate (0.05..20 Hz=Independent PWM Speed!), sub_on (0/1), sub_oct (-1 or -2 octave Square Sub!), sub_level (0..0.64)
     - SSM2044 24dB VCF: flt_cutoff (22..19200 Hz), flt_res (0..0.96 pure singing liquid SSM2044 self-oscillation above 0.78!), flt_keytrack (0..1 = authentic 0~150% KBD TRK!), mod1_amt (-1..+1 bipolar SSM2056 EG INT!)
     - VCA & Global MG: sub_direct (0=SSM2056 EG, 1=VCA MODE GATE organ sustain while EG still sweeps VCF!), flt_drive (0..1 = VCA ATTENUATOR -10dB..+10dB pushing KLM-368 NE571 warmth!), lfo1_rate (MG Freq 0.1..20 Hz), glide_time (REAL MG DELAY TIME 0..3.3s!), mod2_amt (MG Level), flt2_mode (0=MG->VCO, 1=MG->VCF, 2=MG->VCA Tremolo!)
     - KLM-368 3x MN3004 BBD Effects: oscb_wt (0=OFF, 1=CHORUS [120..60kHz 2.1-4.3ms], 2=PHASE [300..100kHz BBD comb + 6-stage liquid phaser!], 3=ENSEMBLE [100..30kHz 2.6-8.5ms 3-phase 0/120/240 14069 dual-LFO swirl!]), oscb_wt_pos (FX Speed), oscb_blend (FX Depth/Mix)
     - env1_attack/decay/sustain/release (Shared SSM2056 ADSR), poly_mode (0=6-Voice Poly, 1=Fat Unison Stack!), chord_mode (0=Off, 2..6=Polysix Chord Memory!), arp_on (0/1=Built-in Arpeggiator!), vintage_drift (0.18..0.40), fx_reverb_on/mix!)
- 16 = Page IIx (1983 Fairlight CMI Series IIx - CMI-01 8x Channel Card + Dual 8-Bit Multiplying DAC + SSM2045 Tracking Filter! BEST FOR iconic 1980s Fairlight ARR1 breath-choir "aah" [Kate Bush / Tears for Fears], ORCH5 Stravinsky orchestra hit [Art of Noise / Michael Jackson], SARARR haunting lo-fi loop strings, Peter Gabriel shakuhachi/breath flute, bowed cello, glassy 8-bit CRT chimes, and pitch-tracked 2.1..30.2 kHz digital sampling!)
   * Exact APVTS params for Page IIx (OFFICIAL CMI-01 CHANNEL CARD + 128-SEGMENT PAGE 7 LOOP + DUAL 8-BIT DAC + SSM2045 ENGINE!):
     - osca_wt (0..7 = 8 Fairlight 8" Floppy Disk Voices): 0=ARR1.VC (Iconic Breath-Choir), 1=ORCH5.VC (Orchestra Hit), 2=SARARR.VC (Haunting Loop Strings), 3=FLUTE.VC (Breath/Shakuhachi Flute), 4=CELLO.VC (Bowed Cello), 5=GLASS.VC (Crystal Bell), 6=BRASS.VC (80s Pop Brass), 7=AI32H.VC (Custom 32-Harmonic Light-Pen/AI Timbre via customHarmonicsAStart[32] -> customHarmonicsAEnd[32]!)
     - oscb_wt (Page 7 128-Segment Loop Mode): 0=FWD LOOP (attack->sustain morph), 1=PING-PONG (continuous Back-Forth spectral sweep!), 2=1-SHOT (plays once to End-of-Sound $7F flag - ideal for ORCH5 hits!)
     - sub_direct (CMI-01 Pitch-Tracked Clock): 0=Fixed Sample Clock, 1=Authentic Pitch-Tracked Variable Sample Clock (2.1..30.2 kHz proportional to note pitch - classic Fairlight low-note glassy aliasing!)
     - osca_wt_pos (0..1 = Page D Time-Spectral Morph / Ping-Pong Speed / 1-Shot Length), osca_warp_amt (0..1 = Base Sample Clock: 8.5..30.2 kHz), flt_drive (0..1 = Authentic CMI-01 8-Bit Linear Waveform DAC + Vref Envelope DAC Grit: 0.25..0.75!), oscb_wt_pos (0..1 = Breath / Flute Chiff / Bow Attack!), osca_detune (0..1 = 8-Voice Stereo Spread)
     - flt_cutoff (80..18500 Hz = Page 7 F=1..15 Analog SSM2045 4-Pole Tracking Filter + Fixed 15.5 kHz Card LPF!), flt_res (0..0.86), flt_keytrack (0..1), env1_* (Amp Vref Envelope DAC), env2_* (Time-Spectral Waterfall Sweep Envelope!), fx_chorus_on, fx_reverb_on!)
- 17 = Linear 50 (1987 Roland D-50 LA-32 Linear Arithmetic Synthesizer! BEST FOR legendary late-80s glistening bell+pad hybrids [I-11 Fantasia], majestic fifth-tuned I-12 Soundtrack vocal-pad swells, I-13 Staccato Heaven crystalline ring-mod shimmer, I-14 Pizzagogo woody plucked mallets, I-15 Digital Native Dance rhythmic breath/ring textures, famous D-50 Sawtooth PWM brass/pads, 2-Band Digital Tone EQ, Stereo Chorus, Hall Reverb & Chase Play!)
   * Exact APVTS params for Linear 50 (OFFICIAL LA-32 SAW-PWM + 7-STRUCTURE RING MOD + P-ENV + 2-BAND TONE EQ ENGINE!):
     - osca_wt (0..6 = 7 Exact Roland D-50 LA Structures): 0=S1+S2 (Dual Synth VA), 1=S1+Ring(S1,S2), 2=P1+S2 (ICONIC LA: PCM Attack + TVF Synth Pad - Fantasia/Soundtrack!), 3=P1+Ring(P1,S2) (Staccato Heaven / Digital Native!), 4=S1+Ring(S1,P2), 5=P1+P2 (Dual PCM - Pizzagogo!), 6=P1+Ring(P1,P2)!
     - oscb_wt (0..7 = 8 LA PCM Attack/Loop ROM Waveforms): 0=FANTASIA BELL, 1=BREATH VOX, 2=PIZZAGOGO, 3=BOWED GLASS, 4=MARIMBA ATK, 5=BRASS BITE, 6=PIPE ORGAN, 7=STEEL PLUCK!
     - osca_blend (0..1 = XY Joystick X-Axis Partial Balance), flt_cutoff (45..18500 Hz = XY Joystick Y-Axis 24dB Digital TVF - filters ONLY Synth 'S' partials so PCM 'P' stays crystal-clear!), flt_res (0..0.88)
     - osca_wt_pos (0..1 = PCM Attack Presence), osca_warp_amt (0..1 = Hardware Ring Modulator Depth for Structures 2,4,5,7), oscb_wt_pos (0..1 = LA-32 WG Waveform: 0=Variable-PW Sawtooth -> 1=50..97% Pulse!), oscb_warp_amt (0..1 = WG PWM Depth - modulates BOTH Sawtooth & Square on D-50!), osca_detune (0..1), oscb_semi (-12..12 = P2 Pitch Offset: +7 for Soundtrack fifths, +12 for shimmer!), flt_drive (0..1 = 32 kHz DAC Warmth)
     - sub_direct (0/1 = Built-In 2-Band Digital Tone EQ ON/OFF: 180Hz Low Shelf + 4.2kHz Presence Bell!) & flt_fat (0..1 = Tone EQ Depth!), mod3_amt (-1..1) + env3_* (Common Pitch Envelope P-ENV +/-2 octaves!)
     - env1_* (TVA Amp Envelope), env2_* (TVF Filter Sweep Envelope), fx_chorus_on, fx_reverb_on, fx_delay_on (D-50 CHASE Play echo!)!)
- 18 = Meridian M1 (1988 Korg M1 KLM-1266/1261 16-Voice AI Synthesis PCM Workstation! BEST FOR legendary 90s House Piano 16' stabs [Madonna Vogue], iconic Organ 2 house organ [Robin S Show Me Love], lush Universe choir+Lore shimmer pad [I00], glassy Lore chimes [I08], punchy 1988 Slap Bass [I31], airy Pan Flute [I44], warm M1 Strings & Brass, Dual MB87404 VDF I/II & 32 kHz Burr-Brown PCM54HP DAC + 24dB NJM5532S analog punch!)
   * Exact APVTS params for Meridian M1 (OFFICIAL KLM-1266 DUAL MB87404 VDF I/II + KLM-1261 32kHz PCM54HP DAC + NJM4558 AFTERTOUCH!):
     - osca_wt (0..7 = OSC 1 PCM Multisound ROM): 0=PIANO 16', 1=ORGAN 2, 2=UNIVERSE, 3=LORE BELL, 4=SLAP BASS, 5=PAN FLUTE, 6=M1 STRINGS, 7=M1 BRASS!
     - oscb_on (0=Single 16-Voice, 1=Double Dual-Multisound!), oscb_wt (0..7 = OSC 2 PCM ROM!), osca_blend (0..1 = OSC 1 <-> OSC 2 Mix Balance), oscb_semi (-24..24 = OSC 2 Pitch Offset), oscb_warp_amt (0..1 = OSC 2 Start Delay 0..250 ms!)
     - osca_wt_pos (0..1 = PCM Attack Hammer/Key-Click/Chiff), osca_warp_amt (0..1 = Pitch Attack EG Snap), osca_detune (0..1)
     - flt_cutoff (45..15200 Hz = MB87404 VDF I 12dB Digital Filter on OSC 1!), flt2_cutoff (45..15200 Hz = Independent MB87404 VDF II on OSC 2!), flt_res (0..0.85 = VDF Coloration)
     - sub_direct (0/1 = KLM-1261 Authentic 32 kHz PCM54HP S/H + 24dB NJM5532S Analog Reconstruction Filter ON!), flt_drive (0..1 = PCM54HP DAC Punch & Midrange Presence!)
     - env1_* (VDA Amp Envelope), env2_* (VDF Filter Envelope via mod1_amt!), fx_chorus_on, fx_reverb_on, fx_delay_on!)
- 19 = Virtuoso VL1 (1994 Yamaha VL1 Virtual Acoustic [VA] Physical-Modeling Digital Waveguide Synthesizer! BEST FOR breathtaking expressive acoustic solo instruments - Breathy Tenor Saxophone, Concert Clarinet, Solo Jazz Trumpet, Concert Flute, Shakuhachi bamboo flute, Stick-Slip Bowed Solo Violin, Warm French Horn, Nylon Acoustic Guitar/Harp, expressive breath/aftertouch solos, VL1 Harmonic Enhancer, Metallic Impulse Expander & Woody Multi-Tap Box Resonator!)
   * Exact APVTS params for Virtuoso VL1 (OFFICIAL VL1 WAVEGUIDE + 3-POINT MIX TAP + HARMONIC ENHANCER + IMPULSE EXPANDER / WOOD RESONATOR!):
     - osca_wt (0..7 = 8 Virtual Acoustic Physical Models): 0=BREATHY TENOR SAX, 1=CONCERT CLARINET, 2=SOLO JAZZ TRUMPET, 3=CONCERT FLUTE, 4=SHAKUHACHI, 5=SOLO VIOLIN, 6=FRENCH HORN, 7=NYLON GUITAR/HARP!
     - osca_wt_pos (0.1..1.0 = CS1 Breath Pressure / Bow Velocity), osca_warp_amt (0.05..0.98 = CS2 Embouchure), oscb_wt_pos (0..1 = Throat Growl), oscb_warp_amt (0..1 = Breath/Rosin Air), osca_blend (0.05..0.98 = Bore Damping), osca_detune (0..1 = Body Size)
     - sub_direct (0/1 = VL1 Modifier #1 Harmonic Enhancer ON/OFF - Carrier x Reed/Flow saturation overtones!), flt2_mode (0=Throat/Body Formant, 1=Metallic Impulse Expander for Sax/Brass, 2=Woody Multi-Tap Box Resonator for Violin/Woodwind/Guitar!), flt_fat (0..1 = 3-Point Mixing Variable Bore/String Tap Location!), flt2_parallel (0/1 = Tap Sign +/-!)
     - flt_cutoff (400..8500 Hz = Throat / Body Formant Center!), flt_res (0..0.75 = Formant Q!), flt_drive (0..1 = Scream / Overblow!), poly_mode (2=Expressive Solo Legato, 0=Poly), fx_reverb_on!)
)LARUS_P1A";

    p += R"LARUS_P1A2(
- 20 = Colossus 55 (1973 Moog System 55 Giant Two-Tier American Walnut Modular Synthesizer! BEST FOR monumental Keith Emerson modular leads/brass, Wendy Carlos Switched-On Bach / Clockwork Orange 914 Fixed Filter Bank strings/cello, Tangerine Dream / Klaus Schulze Berlin-School 960 Sequential Controller 8-step analog sequences, massive CP3A discrete-transistor overdriven modular basses, 904A/904B/904C series-bandpass & notch modular sweeps, singing 904A ladder self-oscillation, and VCO3 audio-rate modular FM!)
   * Exact APVTS params for Colossus 55 (SERVICE-MANUAL 993-042240-001: 921A/B TRIPLE-VCO + 903A WHITE/PINK NOISE + CP3/CP3A ASYMMETRICAL MIXER + 2x-OS 904A RANGE 1/2/3 & C8 SELF-OSC + 904B/C COUPLER + 902 EXP/LIN VCA + 14-SECTION 914 LC FIXED FILTER BANK + 960 SEQUENCER!):
     - osca_wt (0..3 = 921B Triple VCO Waveform Combo): 0=3x SAW, 1=SAW+SQ+SUB, 2=PULSE+TRI+SAW, 3=HOLLOW TRI/SINE
     - osca_wt_pos (0..1 = 921B Pulse Width / Symmetry), osca_warp_amt (0..1 = 921A Clamping Hard-Sync Bite!), osca_detune (0..1 = 3-VCO Analog Detune), oscb_semi (-24..24 = VCO2 Interval, e.g. 0 or +7 fifth!), oscb_level (0..1 = VCO2 Mixer Level), sub_level (0..1 = VCO3 Sub Level), oscb_warp_amt (0..1 = VCO3 -> VCO1/904A Audio-Rate Modular FM!), noise_on/noise_type (0=903A White, 1=903A Pink -3dB/oct RC ladder!)
     - flt_drive (0..1 = CP3/CP3A Discrete 4-Transistor Asymmetrical Overdrive: 0.35..0.75 = legendary thick Moog CP3A warmth!), flt_cutoff (24..19200 Hz = 904A 24dB Ladder LPF), osca_warp_mode (904A Fig. 11 Frequency Range Switch S1: 1=R1 1.2uF -2oct sub, 0=R2 0.3uF nominal, 2=R3 0.075uF +2oct bright!), flt_res (0..0.98 = 904A Regeneration: 0.80..0.96 = pure singing C8 AC-coupled sine self-oscillation!), flt_fat (0..1 = 904A Low-End Comp), flt_mode (0..3 = 904C Filter Coupler: 0=904A LP, 1=904C Series BP, 2=904C Parallel Notch, 3=904B HP), flt2_cutoff (24..14000 Hz = 904B 24dB HPF!)
     - sub_direct (0/1 = 902 VCA Fig. 9 SW1 Control Mode: 0=LIN smooth swells/strings, 1=EXP snappy percussive Berlin-School plucks!)
     - oscb_wt (0..7 = 914 14-Section LC Fixed Filter Bank [LO <125Hz + 12 BP 125Hz..5.6kHz + HI >5.6kHz] Voicing: 0=Bypass, 1=Carlos Cello, 2=Berlin Pulse, 3=Vocal Formant, 4=Emerson Brass, 5=Hollow Wood, 6=Cosmic Shimmer, 7=Deep Sub Wall!), osca_blend (0..1 = 914 Fixed Filter Bank Mix!), oscb_wt_pos (0..1 = 914 Spectral Tilt 125Hz<->5.6kHz!)
     - arp_on (0/1 = 960 Sequential Controller RUN with live Row-B 904A filter CV modulation!), poly_mode (1=Mono Modular, 0=6-Voice Polyphonic Modular!), fx_delay_on (Berlin Tape Echo!), fx_reverb_on!)
- 21 = Cobalt 2.2 (1982 PPG Wave 2.2 German Cobalt-Blue Hybrid 8-Bit 64-Wave Wavetable + Analog SSM2044 24dB LPF Synthesizer! BEST FOR icy-warm 80s hybrid wavetable sweeps, frosted metallic PPG glass choirs, UPPER WAVES cinematic kaleidoscopic pads, Tears for Fears / Trevor Horn / Depeche Mode / Ultravox / Thomas Dolby 8-bit digital bells & brass stabs, stepped wavetable pads, metallic clavinet/slap bass, and gritty digital waveforms melted through a creamy self-oscillating analog SSM2044 filter!)
   * Exact APVTS params for Cobalt 2.2 (OWNER'S MANUAL 1982: DUAL 8-BIT 128-WORD 64-WAVE OSCILLATORS + UPPER WAVES [UW] + WAVES 60..63 TRI/PLS/SQR/SAW + KW KEY-TO-WAVE + SW 0..3 SUB-OSC/ENV3 + TW/TF AFTERTOUCH + TRUE STEREO 2x-OS SSM2044 SELF-OSC LPF!):
     - osca_wt (0..7 = 8 PPG Wave 2.2 Wavetables): 0=RES SWEEP, 1=GLASS CHOIR, 2=METALLIC BELL, 3=ANALOG BRASS, 4=PPG STRINGS, 5=DIGITAL ORGAN, 6=SLAP / CLAV, 7=FORMANT VOX!
     - sub_direct (0/1 = UW UPPER WAVES super-wavetable bank spanning highlights of all wavetables!), flt2_parallel (0/1 = KW Keyboard-to-Wave tracking, 1 wave/semitone!), flt2_mode (0..3 = SW Sub-Osc Mode: 0=Parallel, 1=Fixed Wave, 2=ENV3->SubWave, 3=ENV3->PitchBite brass transient!)
     - osca_wt_pos (0..1 = Starting Wave 00..63; 0.95..1.0 = classic waves 60..63 Tri/Pls/Sqr/Saw!), osca_warp_amt (0..1 = Waves Env [ENV2 -> Wavetable Scan Depth!]), osca_blend (0..1 = LFO -> Wavetable Sweep Depth!), oscb_warp_amt (0..1 = TRUE PPG 8-Bit Stepped Quantization & Digital Sparkle: 0.45..0.75 = unmistakable PPG grit!), osca_detune (0..1 = Dual-Osc Stereo Detune), oscb_semi (-24..24 = OSC B Interval: +12 octave shimmer or 0 unison), oscb_level (0..1), sub_level (0..1)!
     - flt_cutoff (28..17800 Hz = Analog SSM2044 24dB Lowpass!), flt_res (0..0.98 = SSM2044 Emphasis: 0.80..0.96 = pure singing sine self-oscillation!), flt_drive (0..1 = Warm SSM2044 Analog OTA Drive!), flt_keytrack (0..1 = KF Keyfollow!), env1_* (VCA Env), env2_* (VCF + Waves Env!), env3_* (Sub-Osc Wave/Pitch Env!), fx_chorus_on, fx_reverb_on, fx_delay_on!)
- 22 = Phase Z1 (1984 Casio CZ-101 Japanese Phase Distortion Digital Synthesizer! BEST FOR iconic 80s Phase Distortion brass ensembles, lush 33-wave composite strings, crystalline CZ electric pianos, shimmering Ring-Modulated Fairy Tale glass bells & chimes, punchy resonant electro/house CZ slap & acid basses without an analog filter, lo-fi digital noise breath pipes/percussion, and quirky retro 1984 Japanese digital synth-pop!)
   * Exact APVTS params for Phase Z1 (OWNER'S MANUAL & NEC uPD933G: 8 PD WAVEFORMS + 33-WAVE DUAL-CYCLE ALTERNATION [ALT] + 4-MODE LINE SELECT + DETUNE +/- + RING/NOISE MOD + DCW/DCO/DCA ENVELOPES + KEY FOLLOW + 4-WAVE VIBRATO & VIBRATO DELAY + 12/14-BIT RESISTOR-LADDER DAC & 4051 MUX!):
     - osca_wt (0..7 = DCO 1 Wave 1) & oscb_wt (0..7 = DCO 2 / Alternating Wave 2): 0=SAW, 1=SQR, 2=PLS (Pulse), 3=DBL (Double Sine), 4=S-P (Saw-Pulse), 5=RS1 (Resonance I Saw Window), 6=RS2 (Resonance II Tri Window), 7=RS3 (Resonance III Trapezoid Window)!
     - sub_direct (0/1 = ALT: True Casio CZ-101 33-Wave Dual-Cycle W1<->W2 Alternation across ALL Line Modes!), flt2_parallel (0/1 = DET- Detune Sign: 0=+ sharp, 1=- flat!), flt_fat (0..1 = CZ-101 VIBRATO DELAY 0..1.25s!)
     - osca_wt_pos (0..1 = DCW 1 Base Phase Distortion Depth: 0=pure sine, 1=max harmonic edge/resonant sweep!), osca_warp_amt (0..1 = DCW Envelope Amount [ENV2 -> PD brightness!]), oscb_wt_pos (0..1 = DCW 2 Depth), flt_keytrack (0..1 = CZ DCW Key Follow!), osca_blend (0..1 = DCO Pitch Transient Envelope [ENV3]!)
     - flt_mode (0..3 = CZ LINE SELECT): 0=LINE 1 (solo 8-voice), 1=LINE 1+1' (detuned dual-line ensemble thickness!), 2=LINE 1+2' (dual independent lines!), 3=LINE 2!
     - osca_detune (0..1 = Line 1'/Line 2 Detune 0..32 cents), oscb_semi (-24..24 = Line 2 Interval: e.g. +12 octave, +19 bell fifth, -12 sub!), oscb_level (0..1 = Line 2 Level)
     - flt2_on (0/1 = Authentic CZ-101 RING MODULATION for metallic Fairy Tale bells/chimes!), noise_on (0/1) + noise_level (0..1 = Clocked Digital LFSR NOISE MODULATION!), flt_drive (0..1 = NEC uPD933 12/14-bit DAC & 4051 Mux sheen!), lfo1_shape (0=Tri, 1=SawUp, 2=SawDown, 3=Sqr), lfo1_rate & mod1_amt (CZ Vibrato!), env1_* (DCA Env), env2_* (DCW Env), env3_* (DCO Pitch Env), poly_mode (0=Poly, 1=SOLO Mono), glide_time (Portamento), fx_chorus_on, fx_reverb_on, fx_delay_on!)
- 23 = Hyper Twin (Modern Flagship UDO Super Gemini 20-Voice Dual-Layer Binaural FPGA Super-Wave + Dual SSI2144 Analog-Hybrid Synthesizer - Official 136-Page Manual Architecture! BEST FOR modern holographic 3D binaural pads, massive 7-core Super-Wave detuned synth landscapes, lush dual-layer Upper+Lower cinematic brass & SPLIT keyboard performances, LFO 1 HF/HF TRK audio-rate FM & 3rd-osc leads, sparkling Cross-Mod/Ring-Mod/DDS2->VCF Filter FM glass keys, cycling ENV 2 Loop plucks, deep driven SSI2144 24dB modern basses & stacked Chorus I+II string machines!)
   * Exact APVTS params for Hyper Twin (OFFICIAL UDO SUPER GEMINI MANUAL ARCHITECTURE!):
     - 16 FPGA DDS 1 Waveforms: noise_on (0=Bank A W1..W8, 1=Bank B W9..W16!) + osca_wt (0..7):
       * Bank A (noise_on=0): 0=SAW, 1=SQR/PWM, 2=TRI, 3=SINE, 4=PPG GLASS, 5=DRAWBAR ORG, 6=METALLIC BELL, 7=VOCAL FORMANT
       * Bank B (noise_on=1): 0=HOLLOW CLARINET, 1=SYNC BRASS, 2=HARP PLUCK, 3=CHIME FM, 4=DIGITAL CHOIR, 5=RESONANT ACID, 6=FM TINE EP, 7=FPGA NOISE!
     - osca_detune (0..1 = 7-Core Super-Wave Detune Spread), osca_wt_pos (0..1 = Wave Morph / PWM!), osca_warp_amt (0..1 = Exponential Cross-Mod DDS2->DDS1!), osca_warp_mode (0=Normal, 1=Hard Sync!), flt2_on (0/1 = RING MOD!)
     - Dual-Layer Keyboard & Binaural: oscb_warp_mode (0=DUAL stacked, 1=SINGLE upper only, 2=SPLIT <C4 Lower / >=C4 Upper!), sub_direct (1=BINAURAL ON, 0=Mono), osca_blend (0..1 = Lower Layer Mix), oscb_oct (-2..2 = Lower Octave), oscb_fine (-100..100 = Lower Detune +/-7st!), oscb_wt_pos (0..1 = Lower Timbre), oscb_wt (0=Saw, 1=Pulse, 2=Tri, 3=Sqr), oscb_semi (-12..12 = DDS 2 Tune), oscb_level (0..1 = DDS 2 Mix), sub_on (0/1), sub_shape (0=Pure Sine -1oct Sub, 3=Square -1oct Sub!), sub_level (0..1)
     - Binaural LFO 1 & HF Audio-Rate: lfo1_shape (0=Tri, 1=RevSaw, 2=S&H, 3=Sqr, 4=HF Audio-Rate Sine FM, 5=HF TRK Key-Tracked 3rd Osc!), lfo1_rate (0.05..24 Hz), oscb_warp_amt (0..1 = LFO 1 Delay 0..4s!), oscb_detune (0..0.5 = LFO 1 L/R Phase Spread: 0.50 = 180 deg!), mod1_amt (LFO 1 -> VCF/Wave), mod5_amt (LFO 1 -> Pitch), mod6_amt (ENV -> Pitch)
     - Sound Semiconductor SSI2144 VCF & Envelopes: flt2_cutoff (20..3600 Hz = Pre-VCF 6dB Analog HPF!), flt_cutoff (28..19500 Hz = Dual 2x-OS SSI2144 24dB LPF), flt_res (0..0.96 = pure singing self-oscillation above 0.84!), flt_drive (0=OFF, 0.35=DRIVE 1 warm res-comp, 0.75=DRIVE 2 heavy overdrive!), flt_fat (0..1 = Bass Comp), flt_keytrack (0..1), mod2_amt (-1..+1 bipolar ENV2 -> VCF: negative = Inverted Env!), mod3_amt (Velocity Dynamics), mod4_amt (-1..+1 = Audio-Rate DDS 2 -> VCF Filter FM!), flt2_parallel (1 = ENV 2 Cycling LOOP mode!), env1_* (Amp Env), env2_* (VCF Env)
     - Stereo FX: fx_chorus_on + fx_chorus_depth/mix (I: depth 0.42/mix 0.34, II: depth 0.72/mix 0.44, I+II Stacked: depth 0.96/mix 0.64!), fx_delay_on/time_l/fb/mix (fb 0.82 = Delay Freeze!), fx_reverb_on!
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
- 25 = Titan X8 (2022 Oberheim OB-X8 OS v2.0 Modern 8-Voice Flagship Analog Poly Synthesizer! Unifies OB-X, OB-Xa & OB-8 plus OS v2.0 Modified 4-Pole LP, Instant Binaural 4L-4R, 7 simultaneous VCO waves & full 3-axis MPE! BEST FOR iconic 1984 OB-X SEM 12dB stadium brass, colossal OS v2.0 Binaural bi-timbral strings/pads, Page 2 SEM 12dB Notch/HP/BP sweeps, screaming CEM3320 24dB Hard-Sync + F-Env->Osc2 + X-Mod leads, resonant OS v2.0 Xa4+ bass-compensated Unison basses, and wide voice-card stereo warmth with the famous VINTAGE knob!)
   * Exact APVTS params for Titan X8 (OFFICIAL OB-X8 MANUAL V2_2 + OS v2.0 ADDENDUM - DUAL DISCRETE VCO + 7 WAVE COMBOS + HARD SYNC + X-MOD & F-ENV->OSC2 + 7 2x-OS SEM & CEM3320 FILTERS + OB-X/Xa vs OB-8 ERA + 4 PAN MODES / BINAURAL + 5 LFO WAVES + 3-AXIS MPE!):
     - flt_mode (0..6 = ALL 7 Authentic OB-X8 OS v2.0 Analog Filters!): 0=OB-X Discrete SEM 12dB LP (silky open brass/pads!), 1=OB-Xa/8 CEM3320 24dB LP (classic punchy steep LP!), 2=OB-Xa/8 CEM3320 12dB LP (smooth vintage pads!), 3=OB-X SEM 12dB HP, 4=OB-X SEM 12dB BP, 5=OB-X SEM 12dB NOTCH (swirling Page 2 phaser pads!), 6=OS v2.0 MODIFIED 4-POLE LP (Xa4+ with automatic resonance bass-gain compensation for massive resonant basses!)
     - osca_wt & oscb_wt (0..6 = OS v2.0 7 Discrete VCO Wave Combos!): 0=SAW, 1=PULSE/PWM, 2=SAW+PULSE, 3=PURE TRIANGLE, 4=TRI+SAW, 5=TRI+PULSE, 6=TRI+SAW+PULSE!
     - osca_wt_pos (0.06..0.94 = Shared Pulse Width), osca_detune (0..1 = Iconic OB-X8 OSC 2 DETUNE 0..34 cents!), oscb_semi (-24..24 = OSC 2 Freq), osca_warp_mode (0=Normal, 1=Hard Sync OSC1->OSC2!), osca_warp_amt (0..1 = OB-X Cross-Mod X-MOD!), sub_direct (0/1 = F-ENV -> OSC 2 Pitch scaled by Filter MOD knob!), osca_unison (1=8-Voice Poly, 4=Unison Stack!), vintage_drift (0..1 = Famous OB-X8 VINTAGE knob!), flt2_on (0=OB-X/Xa Era exponential env + analog LFO, 1=OB-8 Era linear attack + digital tri/pos-sq LFO + softer pulse!)
     - Bi-Timbral Layering & 4 Pan Modes / OS v2.0 Instant Binaural: flt2_parallel (0=Single, 1=Bi-Timbral DOUBLE Layer!), osca_blend (0..0.85 = VOL/BALANCE Double Mix!), sub_oct (-1 or +1 = Double Layer Octave!), sub_on (0/1 = SPLIT lower bass!), osca_width (0..1 = Pan Depth), sub_shape (0=Spread, 1=4L-4R [OS v2.0 INSTANT BINAURAL when flt2_parallel=1!], 2=PingPong, 3=Splayed!)
     - Filter & Envelopes: flt_cutoff (24..19800 Hz), flt_res (0..0.92, authentic non-self-oscillating OB-X8 calibration), flt_drive (0..1), flt_keytrack (0..1 KBD), mod1_amt (-1..1 Filter Env -> Cutoff & F-Env->Osc2), mod2_amt (0..1 VELO), flt_fat (0..1 TOUCH Aftertouch -> Cutoff, Vibrato & OS v2.0 Aftertouch-to-Volume!), mpe_enabled (0/1 = OS v2.0 3-Axis MPE!), env2_* (Filter Envelope), env1_* (Volume Envelope)
     - Dual-Dest LFO (5 Waves + Dual-Bank 90 deg Phase): lfo1_shape (0=Sine/Tri, 1=Square, 2=S&H, 3=Saw Up, 4=Saw Down!), lfo1_rate, mod3_dst/mod3_amt (DEPTH 1 -> OSC1/OSC2/FILTER), mod4_dst/mod4_amt (DEPTH 2 -> PWM1/PWM2/VOLUME), flt2_mode (0=Voice Vol, 1=Osc 1 Level, 2=Osc 2 Level OS v2.0 LFO Volume Dest!), fx_chorus_on, fx_delay_on, fx_reverb_on!
- 26 = Grand M (2018 Moog Grandmother Modern Semi-Modular Analog Synthesizer - Official Manual v2 & Firmware v1.1.3! Built-In Physical 6" 905 Accutronics 3-Spring Reverb Tank! BEST FOR thick CP3 discrete-transistor overdriven Moog basses, screaming red-button Hard-Sync leads, 1V/Oct audio-rate Modulation Oscillator Linear FM bells/plucks, roaring CP3 mixer feedback acid lines, S&H modular bleeps, velocity-patched expressive keys, audio-rate VCA AM/Ring-Mod textures, and psychedelic splashy 100%-wet spring reverb dub & rock synth tones!)
   * Exact APVTS params for Grand M (OFFICIAL MOOG GRANDMOTHER MANUAL v2: MINIMOOG/921B DUAL VCO + EXTENDED HARD SYNC + 0.07Hz-1.3kHz AUDIO-RATE MOD OSC + 1V/OCT KB->RATE + CP3 ASYMMETRIC MIXER + UTILITIES -6dB HPF & BIPOLAR ATTENUATOR + ALL 8 SEMI-MODULAR PATCHES + 2x-OS 904A 24dB LADDER + 911 ADSR + 100%-WET 905 3-SPRING REVERB TANK!):
     - osca_wt & oscb_wt (0..3 = 921B/Minimoog Waves): 0=TRIANGLE, 1=SAWTOOTH, 2=SQUARE (50%), 3=NARROW PULSE (25%)!
     - osca_oct (-2..1: 32'/16'/8'/4'), oscb_oct (-1..2: 16'/8'/4'/2'), oscb_semi (-7..+7 OSC 2 Freq, extended range when SYNC ON!), osca_wt_pos (0.08..0.92 Pulse Width), osca_warp_mode (0=Off, 1=Red-Button HARD SYNC OSC2->OSC1!)
     - CP3 Discrete-Transistor Mixer: osca_level (0..1 = OSC 1, >0.55 drives warm asymmetric CP3 crunch!), oscb_level (0..1 = OSC 2), noise_level (0..1 = White Noise), flt_drive (0..1 = CP3 Overdrive!)
     - Audio-Rate MODULATION Osc (0.07Hz..1.3kHz): lfo1_shape (0=Sine, 1=Tri, 2=SawUp, 3=Ramp/SawDn, 4=Square, 5=S&H), lfo1_rate (0.05..25; >12 enters audio-rate FM up to 1.3 kHz!), sub_direct (0/1 = Manual p.23 KB OUT -> MOD RATE IN 1 V/Oct keyboard tracking!), mod1_amt (0..1 = PITCH AMT), mod2_amt (0..1 = CUTOFF AMT), mod3_amt (0..1 = PULSE WIDTH AMT!)
     - Utilities & ALL 8 Official Manual Semi-Modular Patches: flt2_cutoff (20..1800 Hz = Static -6dB/oct High-Pass Filter!), osca_blend (0..1 = Bipolar Attenuator -1..+1, <0.42 inverts polarity!), flt_mode (0..7 = Semi-Modular Patchbay): 0=NORMALLED, 1=MOD WAVE->OSC2 LIN FM, 2=CP3 FEEDBACK LOOP, 3=S&H->904A CUTOFF, 4=+ENV->OSC2 PITCH, 5=DARK SPRING PRE-FILTER, 6=KB VEL OUT->CUTOFF IN (velocity-dynamic filter!), 7=MOD WAVE->VCA AMT IN (Tremolo / Audio-Rate AM Ring-Mod!)
     - 904A 24dB Ladder Filter, 911 ADSR & Output: flt_cutoff (16..19800 Hz), flt_res (0..0.96, self-oscillates cleanly as 1V/Oct sine wave!), mod4_amt (-1..+1 = Bipolar 911 ENV AMT!), flt_keytrack (0=OFF, 0.5=1:2, 1.0=1:1 1V/Oct), env1_* (Shared 911 ADSR w/ vertical Sustain fader!), flt2_mode (0=ENV, 1=KB RLS instant gate+release, 2=DRONE!), osca_width (0..1 = BUILT-IN MOOG 905 3-SPRING REVERB MIX: 0=100% Dry .. 1.0=100% Pure Wet Tank!), poly_mode (1=Mono, 2=Legato, 0=Poly), glide_time, arp_on/mode/rate/octaves!
- 27 = Brute 12 (2024 Arturia PolyBrute 12 - Official Manual v3.1.0! 12-Voice Flagship Analog Morphing Synthesizer with FullTouch MPE & 3D Morphee! BEST FOR cinematic morphing A<->B analog pads, aggressive Arturia Metalizer Legacy & All-Waves wavefolded brass/leads, liquid Steiner-Parker 12dB Notch/BP/HP keys opposite a gain-compensated self-oscillating 24dB Ladder in Ladder-L/Steiner-R stereo parallel, hardwired VCO2->VCF1 & Noise->VCF2 Filter FM, roaring Brute Factor feedback basses, expressive FullTouch/FT+Z MPE solos, and modern French widescreen sound design!)
   * Exact APVTS params for Brute 12 (OFFICIAL POLYBRUTE 12 MANUAL v3.1.0: DUAL BRUTE VCO + ADAA METALIZER LEGACY/ALL-WAVES + FM 2>1 + CONTINUOUS SYNC 2>1 + DUAL 2x-OS STEINER-PARKER 12dB & GAIN-COMPENSATED 24dB LADDER + FILTER FM + BRUTE FACTOR + 4 STEREO MODES + 7-WAVE LFO1/2 + MORPH A/B + FULLTOUCH MPE!):
     - VCO 1 & VCO 2: osca_wt_pos (0..1 = VCO 1 Saw<->Tri<->Sqr), osca_warp_amt (0..1 = Signature Arturia METALIZER Wavefolder!), sub_direct (0=Legacy Tri-only Metalizer, 1=Level All-Waves Metalizer folding Saw+Tri+Sqr!), oscb_warp_amt (0..1 = FM 2>1: VCO2+Sub -> VCO1 Analog FM!), oscb_wt_pos (0..1 = VCO 2 Saw<->Tri<->Sqr), osca_detune (0..1 = Continuous Soft->Hard SYNC 2>1 locking VCO 1 to VCO 2! Sweep osca_semi > 0 for synced harmonics!), osca_semi/oscb_semi (-24..24), sub_level (0..1 = VCO 2 -1 Oct Sine Sub!), noise_level & noise_pitch (0=Red <-> 0.5=White <-> 1=Blue Colored Noise!)
     - Dual Analog Filters & Hardwired Filter FM:
       * Filter 1 STEINER-PARKER 12dB: flt_cutoff (24..19600 Hz), flt_res (0..0.90), oscb_blend (0..1 = Continuous Mode Morph: 0.0=LP, 0.33=Notch, 0.67=HP, 1.0=BP!), flt_drive (0..1 = BRUTE FACTOR Internal Feedback!), mod4_amt (0..1 = Hardwired VCO 2 > VCF 1 Audio-Rate Filter FM!)
       * Filter 2 GAIN-COMPENSATED LADDER 24dB: flt2_cutoff (24..19600 Hz), flt2_res (0..0.90, gain-compensated bass & self-oscillates cleanly!), flt2_drive (0..1 = Ladder DISTO!), mod5_amt (0..1 = Hardwired Noise > VCF 2 Filter FM!)
       * Routing & 4 Stereo Modes: flt_mix (0.0=Series Steiner->Ladder <-> 1.0=Parallel Ladder-L / Steiner-R!), osca_width (0..1 = Stereo Spread!), flt_mode (0=Voice+Filter Pan, 1=Voice Pan Only, 2=Distrib Centered, 3=Distrib Gradual!)
     - MORPH A<->B, 7-Wave LFOs & FULLTOUCH MPE: osca_blend (0..1 = Big Silver MORPH A<->B Dial!), flt_fat (0..1 = FullTouch / Poly-Aftertouch Depth!), flt2_mode (0=Poly AT, 1=FullTouch, 2=FullTouch+Z!), mpe_enabled (1), env2_* (VCF Env), env1_* (VCA Env), env3_* (MOD Env -> Metalizer/Steiner Mode!), mod1_amt (VCF Env -> Cutoffs), mod2_amt (LFO1 -> Cutoff), mod3_amt (MOD Env -> Metalizer/Mode), lfo1_rate/lfo1_shape (0..6: Sine/Tri/Sqr/RevSaw/Saw/S&H/Slewed, up to 100 Hz!), lfo2_rate/lfo2_shape (0..6), fx_chorus_on/mix, fx_delay_on/time_l/mix, fx_reverb_on/size/mix!
- 28 = Magne OM-1 (2023 Onde Magnetique OM-1 Aluminum Experimental Varispeed Cassette Tape & Built-In AM/FM Radio Synthesizer! BEST FOR haunted lo-fi cassette tape melodies, Mellotron-like wooden flutes, ghostly baritone choirs, Mellotron strings, worn-out decaying tape drones, Cristal Baschet bowed glass, Ondes Martenot expressive motor-inertia pitch swoops, experimental AM/FM shortwave radio static/heterodyne collages, dusty cinematic ambient, and experimental tape music!)
   * Exact APVTS params for Magne OM-1 (DEDICATED VARISPEED CASSETTE LOOP ROM + DC CAPSTAN MOTOR INERTIA + WOW/FLUTTER + BUILT-IN AM/FM SUPERHETERODYNE RADIO + 2x-OS FERRIC OXIDE HEAD + FSVC PRESSURE PAD & 8" PITCH RIBBON!):
     - osca_wt (0..7 = 8 Authentic Onde Magnetique Sound Tapes): 0=01 FLUTE, 1=01 MALE VOX, 2=02 MELLO STRINGS, 3=03 WORN TAPE, 4=04 GRANULAR PIANO, 5=05 STRING 5THS, 6=08 CRISTAL BASCHET, 7=09 CELLO / REED!
     - DC Capstan Motor & Transport: osca_semi (-12..+12 Tape Speed Transpose), osca_fine (-50..+50c Rear Hole #16 Fine Speed Trim), glide_time (0..1.5s DC Capstan Motor Inertia / Swoop!), osca_detune (0..1 Capstan Wow & Pinch-Roller Flutter!), poly_mode (1=Authentic Mono Cassette Motor, 0=6-Voice Mellotron Tape Poly!)
     - Built-In AM/FM Radio Receiver: osca_blend (0.0=Pure Cassette Tape <-> 1.0=Built-In AM/FM Radio!), oscb_wt_pos (0..1 = Radio Tuning Dial across 5 phantom broadcast stations & superheterodyne whistles!), flt2_on (0=AM 3.4kHz gritty static, 1=FM 11.5kHz stereo!)
     - Magnetic Head & FSVC Articulation: flt_drive (0..1 = Ferric Type-I Oxide Saturation, Age & Micro-Dropouts!), flt_cutoff (180..16500 Hz Magnetic Head Tone), flt_res (0..0.90 Head Bump), noise_on/noise_level (0..1 Cassette Hiss!), flt_mode (0=FSVC Staccato Gate, 1=FSVC Sensitive Ondes Martenot Swell!), macro1 (0..1 FSVC FSR Pressure Pad!), macro2 (0..1 = 8" Pitch Ribbon +/-12st, 0.5=center!), osca_level (0..1 Deck Volume Wheel), osca_width (0..1 Head Azimuth Stereo), env1_*, fx_reverb_on/size/mix, fx_delay_on/mix, fx_shimmer_on/mix!
)LARUS_P1A3";

    p += R"LARUS_P1A4(
- 29 = Sub Station II (Novation Bass Station II - Swifty Edition, Official User Guide v4.14! Analog Mono / 2-Voice Paraphonic Synthesizer! BEST FOR chest-rattling UK club sub-bass, 90s rave self-oscillating Acid 24dB basslines, Legowelt electro/techno, Aphex Twin AFX Mode chromatic per-key kits, diverging-glide liquid slides, looping retrigger-envelope pulses, fixed-duration analog drum hits, microtonal Turkish/Carlos basslines, snarling audio-rate Osc Filter Mod growls, Hard Sync leads, Ring-Mod electro percussions & dual-distortion analog mono/paraphonic basses!)
   * Exact APVTS params for Sub Station II (OFFICIAL BSII v4.14 MANUAL: DUAL ANALOG DCO + SYNC 1-2 + PHASE-LOCKED SUB + RING MOD + 9 MICRO-TUNING TABLES + GLIDE DIVERGENCE + OSC ERROR E-0..E-7 + DUAL CLASSIC/ACID SELF-OSC FILTER + PRE-OVERDRIVE + PRE-VCA DISTORTION + VCA LIMITER + OSC FILTER MOD + 0..190Hz LFOs W/ SLEW + RETRIGGER LOOP / FIXED-DURATION ENV + AFX MODE!):
     - Oscillators & Mixer: osca_wt (0=Sine, 1=Tri, 2=Saw, 3=Pulse), osca_oct (-2..+1), osca_semi/fine, osca_wt_pos (0.05..0.95 Pulse Width!), osca_warp_mode (0=Off, 1=Hard Sync SYNC 1-2!), osca_warp_amt (0..1 = MIXER RING MOD!), osca_level, oscb_wt (0..3), oscb_oct/semi/fine, oscb_level, sub_on/sub_level (0..1)/sub_oct (-1 or -2)/sub_shape (0=Sine, 1=Narrow 25% Pulse, 2=Square!), noise_on/noise_level, vintage_drift (0..1 = v4.14 OSC ERROR E-0..E-7 up to +/-90c per keypress!), osca_detune (0..1 = v4.14 GLIDE DIVERGENCE slowing OSC 2 glide 1x..6x!), lfo3_shape (0..8 = v4.14 Micro-Tuning Tables: 0=12-TET, 1=Prime, 2=Harmonic 432Hz, 3=Indian, 4=Ptolemy, 5=Bianzhong, 6=Turkish 5-Limit, 7=Slendro/Pelog, 8=Carlos Super Just!)
     - Dual Analog Filter & Effects: flt_mode (0=Classic LP12, 1=Classic LP24, 2=Classic BP12, 3=Classic BP24, 4=Classic HP12, 5=Classic HP24, 6=ACID 24dB Self-Oscillating Diode Ladder!), flt_cutoff (24..18500 Hz), flt_res (0..0.95, pure sine self-osc!), flt_drive (0..1 Pre-Filter OVERDRIVE!), flt_fat (0..1 Pre-VCA Post-Filter Analog DISTORTION!), flt2_drive (0..1 = VCA LIMITER!), oscb_warp_amt (0..1 Audio-Rate OSC FILTER MOD: OSC 2 -> Filter Cutoff!), flt_keytrack (0..1 Adjustable Filter Tracking F-0..F-7!)
     - Modes, v4.14 Envelopes & 0..190Hz LFOs: poly_mode (0=2-Voice Paraphonic P-1, 1=Mono, 2=Legato Autoglide!), lfo3_mode (0=Standard ADSR, 1=Envelope Retrigger Loop r-1, 2=Fixed-Duration Sustain d-1 for drums!), sub_direct (0=Normal, 1=Aphex Twin AFX MODE per-key overlay!), glide_time, env1_* (AMP ENV), env2_* (MOD ENV), lfo1_rate/lfo1_shape (0=Tri, 1=Falling Saw, 2=Square, 3=S&H; up to 190 Hz!), lfo2_rate/lfo2_shape, oscb_detune (0..1 = LFO SLEW!), mod1_amt (MOD ENV -> FLT), mod2_amt (LFO 2 -> FLT), mod3_amt (LFO 1 -> PITCH), mod4_amt (MOD ENV -> PITCH), arp_on/rate/mode/octaves!
- 30 = Putney VCS3 (1969 EMS VCS 3 "The Putney" British 16x16 Matrix Modular Synthesizer - Official 1970 EMS Users Manual! BEST FOR Pink Floyd *On The Run* / *Dark Side of the Moon* bubbling sequences, Jean-Michel Jarre *Oxygene* whistling self-oscillating diode-ladder cosmic drones, BBC Radiophonic Workshop & Brian Eno sci-fi ring-mod bells, Specimen Patch 5 "Bounce" VC-Decay pulses, Specimen Patch 3 Inverted-Trapezoid stereo cross-fades, Specimen Patch 4 AC-coupled "Bowed" Ring Mod, Osc 2+3 Staircase arpeggios, experimental cross-FM laser FX, and spring-reverb British modular leads!)
   * Exact APVTS params for Putney VCS3 (3 CLASSIC EMS VCOs + 4-QUADRANT RING MOD W/ >1.5V OVERTONE BREAKTHROUGH & AC-COUPLED BOWING + COLORED NOISE + 2x-OS ZDF EMS 18dB/24dB DIODE-LADDER FILTER/OSCILLATOR + VC-DECAY CYCLIC TRAPEZOID SHAPER + INVERTED-TRAP STEREO X-FADE + 16x16 PIN MATRIX + 2-AXIS JOYSTICK + VC DUAL-SPRING REVERB!):
     - 3 Oscillators: osca_semi/oct/fine (OSC 1 Freq), osca_wt_pos (OSC 1 Sine-only Shape 0..1), osca_blend (0=Sine 3V <-> 1=Saw 4V), osca_level; oscb_semi/oct/fine (OSC 2 Freq), oscb_wt_pos (OSC 2 Square PW & Tri->Saw Tilt), oscb_blend (0=Square 4V <-> 1=Tri/Saw 3..6V), oscb_level; sub_direct (0=Audio 3rd VCO, 1=Free-Run LFO/Mod Osc 3!), lfo1_rate (0.05..25 -> exact Manual 0.025..500 Hz Osc 3 Freq!), osca_detune (Osc 3 Shape), sub_level
     - Ring Mod, Noise & Diode Filter/Oscillator: osca_warp_amt (0..1 = 4-Quadrant Diode RING MODULATOR, >0.55 = >1.5V overtone breakthrough!), noise_pitch (0=Low <-> 0.5=White <-> 1=High Colour!), noise_level, flt_cutoff (24..18000 Hz), flt_res (0..0.94 RESPONSE: >0.70 = Pure Sine Self-Oscillation!), flt_drive (0..1 Filter Input Level/Drive), flt2_on (0=18dB Mk1 3-Pole Diode, 1=24dB Mk2 4-Pole Diode!)
     - Official Manual Specimen Routing & Meter: flt_mode (0=STD, 1=X-FADE Inverted-Trapezoid Out Ch.2 Cross-Fade, 2=BOUNCE VC Decay Time Col L 0.4V/oct, 3=BOW RM AC-Coupled Ring Mod Bowing, 4=STAIRS Osc2+Osc3 Staircase CV!), flt2_mode (0=CONTROL VOLTAGES center-zero DC mA meter, 1=SIGNAL LEVELS left-zero AC mA meter!)
     - Trapezoid Shaper, Spring Reverb, Output Filter & Pin Matrix: env1_attack/sustain(ON)/decay/release(OFF), flt2_parallel (0=Manual Gated, 1=Auto-Repeating CYCLIC Trapezoid!), osca_width (SIGNAL VCA blend), flt_fat (0..1 Built-In Spring Reverb MIX!), oscb_warp_amt (0..1 Spring LEVEL/CV, >0.72 = spring overload warmth!), flt2_cutoff (Ch.1 Tilt), flt2_res (Ch.2 Tilt), osca_pan/oscb_pan, macro1/macro2 (Joystick X/Y 0..1, 0.5=center), macro3/macro4 (Range X/Y), osca_wt (0..7 Pin Matrix Patch Bank), mod1_amt (Trap->Flt), mod2_amt (Osc3->Flt), mod3_amt (Osc3->Pitch), mod4_amt (Osc2->Osc1 Audio FM), mod5_amt (Noise->Flt FM), mod6_amt (StickX->Pitch), mod7_amt (StickY->Flt), mod8_amt (Trap->Spring/Ring CV)!
- 31 = Chroma Plane (KOMA Elektronik x Passepartout Duo Chromaplane - Experimental Analog Electromagnetic Synthesizer! BEST FOR ethereal touchless electromagnetic harmonic clouds, bowed-string/organ-like hovering drones, Passepartout Duo ambient soundscapes, audio-rate Preamp->Filter self-modulation beating, Envelope-Follower Auto-Wah & "Sighing Delays" PT2399 pitch-warping lo-fi echoes, Pendulum Music generative textures, and experimental cell-phone RFI / feedback patches!)
   * Exact APVTS params for Chroma Plane (10 ELECTROMAGNETIC COIL FIELDS + ALUMINUM EDDY-CURRENT LPF & INDUCTIVE PICKUP HPF + +25dB PREAMP + 250ms ENVELOPE FOLLOWER + 2x-OS ZDF 4-POLE SELF-MOD LPF + PT2399 LO-FI VC DELAY!):
     - Tuning, Rows & Pickups: osca_wt (0=Pentatonic, 1=Miyako-bushi, 2=Mode Mixing, 3=Quintal Harmony, 4=Just Drone C, 5=Lydian Cloud, 6=Dark Minor 9, 7=Microtonal Halo!), osca_oct/oscb_oct/sub_oct (-1 or 0 = ROW 1/2/3 Octave Switches!), osca_level (0..1 = +25dB Pickup Preamp Gain!), osca_detune (0..1 = Adjacent Electromagnetic Coil Cloud Spill!), osca_blend (0..1 = Pickup Polarity/Parallel Double-Note Shimmer!), vintage_drift (0..1 = Thermal Warm-Up Drift!)
     - Front-Edge Filter, PT2399 Delay & Patch Modes: flt_mode (0=Default Audio-Rate Preamp->Filter Self-Mod, 1=Auto-Wah ENV->FLT, 2=Sighing Delays ENV->DLY!), flt2_mode (0=EXT Off, 1=Delay Feedback, 2=Filter Feedback, 3=Cell-Phone GSM RFI!), flt2_parallel (0=Manual, 1=Pendulum Music!), flt_drive (0..1 = Filter CV Amount!), flt_cutoff (22..18800 Hz 4-Pole LPF!), flt_res (0..0.95 Resonance, self-oscillates >0.80!), fx_delay_time_l (0.05..1.20 -> 40ms..400ms PT2399 Time!), fx_delay_fb (0..0.82 -> 0..133% PT2399 Feedback!), flt_fat (0..1 = PT2399 Dry/Wet Mix!), macro1..4 (Pickup A/B 2D surface X/Y coordinates!)
- 32 = Nordic Lead (1995/1996 Clavia Nord Lead Software v2.x - Iconic Swedish Crimson-Red Virtual Analog Synthesizer! BEST FOR razor-sharp 90s trance/techno/rave supersaw Unison leads, screaming OSC 1->OSC 2 Hard Sync sweeps, metallic Deep Linear FM basses/clavinets/bells, buzzy 12dB Acid lines, silky Notch+LP 12dB PWM strings, classic #01 Sawbrass, Portamento Quints, drawbar organ performances, and expressive Velocity/Wheel Morph patches!)
   * Exact APVTS params for Nordic Lead (OFFICIAL 1996 NORD LEAD v2.x MANUAL: DUAL BAND-LIMITED VA OSCILLATORS + DEEP LINEAR FM + HARD SYNC + NOISE W/ COLOUR + 5-MODE 2x-OS ZDF FILTER + BIPOLAR AD MOD ENV + LFO 1/2/ARP/ECHO + AUTO-STEREO UNISON + VELOCITY/WHEEL MORPH!):
     - Oscillators, FM & Sync: osca_wt (0=Tri, 1=Saw, 2=Var-PW Pulse), oscb_wt (0=Tri, 1=Saw, 2=Pulse, 3=Noise w/ Noise Colour via oscb_semi!), osca_oct (-2..+2), oscb_semi/fine, osca_wt_pos (0.0=50% Square .. 1.0=5% Thin Pulse!), osca_warp_mode (0=Off, 1=Hard Sync OSC 1->OSC 2!), osca_warp_amt (0..1 = Deep Linear FM OSC 2->OSC 1!), osca_blend (0=OSC 1 .. 0.5=50/50 .. 1=OSC 2!), flt2_parallel (0=OSC 2 KBD TRACK ON, 1=Fixed pitch!), osca_unison (1=Normal 12v, >=2=AUTO-STEREO UNISON!), osca_detune (Unison Detune!), osca_level (Amp Gain!)
     - 5-Mode Filter & Morph: flt_mode (0=LP 12dB, 1=LP 24dB, 2=HP 24dB, 3=BP 12+12dB, 4=Signature NOTCH+LP 12dB!), flt_cutoff (24..18800 Hz), flt_res (0..0.94), mod1_amt (Filter Env Amount!), sub_direct (Filter VELOCITY 0/1!), flt_keytrack (Filter KBD TRACK 0..1!), flt_drive (0..1 Velocity/Wheel MORPH Depth!), flt_fat (0..1 Out Mode Stereo Spread!)
     - Envelopes, LFOs & Mod Wheel: env1_* (Amp ADSR), env2_* (Filter ADSR), env3_attack/decay + lfo3_mode (0=OFF, 1=FM AMT, 2=OSC 2 PITCH) + mod4_amt (-1..+1 Bipolar AD Mod Env!), lfo1_rate/lfo1_shape (0=Tri, 1=Saw, 2=Random S&H) + lfo2_shape (LFO1 Dest: 0=OSC1+2, 1=OSC2, 2=FILTER, 3=P WIDTH) + mod2_amt (LFO1 Amt!), lfo2_rate + lfo2_mode (0=OSC1+2 Vib, 1=AMP Trem, 2=ECHO) + mod3_amt (LFO2 Amt!), lfo3_shape (Mod Wheel Dest: 0=LFO1, 1=OSC2, 2=FM AMT, 3=FILTER, 4=MORPH!), poly_mode (0=Poly, 1=Mono, 2=Legato), glide_time, flt2_on (Portamento AUTO!), arp_on!
- 33 = Subharmonix (2020 Moog Subharmonicon - Semi-Modular Analog Polyrhythmic Percussive Synthesizer! BEST FOR hypnotic 3-against-4 / 5-against-7 Schillinger polyrhythms, Mixtur-Trautonium undertone Just-Intonation subharmonic chords, self-oscillating Moog Ladder kick drums & Bateria percussion, percussive wood marimba/mallet rhythms, XOR syncopated acid basslines, Aquatic Chords, Spiral Ways & Star-Gate cosmic arps!)
   * Exact APVTS params for Subharmonix (OFFICIAL MOOG SUBHARMONICON MANUAL: 2 ANALOG VCOs + 4 SUBHARMONICS /1..16 + AUDIO-RATE SUB1->PWM + 6-CH CP3 MIXER + 24dB SELF-OSC LADDER + DUAL NON-INTERRUPTIBLE AD EGs + DUAL 4-STEP QUANTIZED SEQUENCERS + 4 POLYRHYTHM GENERATORS + 32-PT PATCHBAY!):
     - Oscillators & Subharmonics: osca_wt/oscb_wt (0=Square all, 1=VCO Pulse w/ AUDIO-RATE SUB1 Saw PWM + Saw Subs!, 2=Saw all!), osca_semi/oscb_semi (-12..+12 VCO Freq!), osca_warp_amt/osca_wt_pos (VCO 1 SUB 1/2 Freq 0..1 -> /16..1 CW!), oscb_warp_amt/oscb_wt_pos (VCO 2 SUB 1/2 Freq /16..1!), osca_level/osca_blend/osca_detune (VCO1/S1/S2 Mix!), oscb_level/oscb_blend/oscb_detune (VCO2/S1/S2 Mix!), osca_warp_mode/oscb_warp_mode (SEQ 1/2 ASSIGN bitmask 0..7: bit0=OSC, bit1=SUB1, bit2=SUB2!)
     - Sequencers, Quantize & Polyrhythms: osca_oct (SEQ OCT: -1=+/-1, 0=+/-2, +1=+/-5 Oct!), flt_mode (QUANTIZE: 0=OFF, 1=12-ET, 2=8-ET Diatonic, 3=12-JI, 4=8-JI Pure Just Intonation!), mod2_amt..mod5_amt (SEQ 1 STEP 1..4 bipolar -1..+1!), mod6_amt..mod8_amt + osca_pan (SEQ 2 STEP 1..4 bipolar -1..+1!), osca_width/oscb_width/flt_fat/flt_drive (RHYTHM 1..4 divisors 0..1 -> /16..1 CW!), lfo1_shape/lfo2_shape/lfo3_shape/sub_shape (R1..R4 route: 0=OFF, 1=SEQ1, 2=SEQ2, 3=SEQ1+2!), lfo1_rate (TEMPO 0.33..25 Hz!), sub_direct (PLAY 1=Polyrhythm Running, 0=Direct Single Hit!), flt2_on (EG 1=Percussive Trigger, 0=Held!), flt2_parallel (0=OR, 1=XOR Rhythm Logic!)
     - Moog Ladder, Dual AD EGs & Patchbay: flt_cutoff (22..19000 Hz), flt_res (0..0.90 -> pure self-osc!), mod1_amt (-1..+1 Bipolar VCF EG AMT!), sub_level (Output Volume!), env1_attack/decay (VCA AD EG!), env2_attack/decay (VCF AD EG!), flt2_mode (32-Pt Patchbay: 0=Normalled, 1=CLOCK->VCA Drums, 2=VCF->VCO1 PWM, 3=VCA->VCO2 FM, 4=SUB2->Cutoff Audio-FM, 5=SEQ1->VCO1+2 Unison, 6=Bateria Self-Osc Kick, 7=SEQ2->VCO1 Subs!)
- 34 = Velotron D4 (Compact White & Brushed Silver Swedish Dual-Bank Master-Tape Replay Module - Mellotron M4000D Micro inspired! BEST FOR authentic Strawberry Fields MkII Flute, King Crimson / Radiohead / Opeth M400 3 Violins & 16 Violins, haunting 8 Voice Choir & Boys Choir, brooding M300 Strings B Low & M400 Cello, 1950s dusty Chamberlin Music Master flute/cello, MkI Reverb Organ, '66 Celeste, Motor Vibraphone, and hypnotic Half-Speed / Quarter-Speed lo-fi tape pads!)
   * Exact APVTS params for Velotron D4 (DUAL-BANK 16 CLASSIC MASTER TAPES + A/B MIX + VARISPEED HALF-SPEED + ANALOG TONE + 3 CHARACTER PREAMPS!):
     - Dual Master-Tape Banks & Mix: osca_wt_pos (0..1 -> Bank A Tape 0..15: 0=MkII Flute, 1=3 Violins, 2=8 Voice Choir, 3=M400 Cello, 4=M300 Strings B Low, 5=16 Violins, 6=4V Female Choir, 7=Boys Choir, 8=MkII Brass, 9=M400 2 Brass, 10=MkI Rev Organ Loop, 11=Pipe Organ, 12='66 Celeste, 13=Vibes w/ Vib, 14=Chmb MM500 Flute, 15=Chmb M-Series Cello!), oscb_wt_pos (0..1 -> Bank B Tape 0..15!), osca_blend (0=A .. 0.5=MIX .. 1=B crossfade!)
     - Varispeed, Tone & Tape Transport: osca_oct (-1=LOW, 0=MID, +1=HIGH front toggle!), mod1_amt (-1..+1 -> -7..+7st Varispeed PITCH!), flt_mode (SPEED: 0=1x Normal, 1=1/2x Half-Speed -1 Oct!, 2=1/4x Quarter-Speed -2 Oct!), osca_warp_mode (CHAR: 0=M400 Clean Solid-State, 1=MkII 1963 British Tube, 2=Chamberlin 1950s Lo-Fi Head!), flt_cutoff (Passive Analog TONE 650..11000 Hz!), flt_drive (0..1 Capstan Wow/Flutter & Pinch-Roller Scoop!), flt_fat (0..1 3/8" Tape Age, Oxide Hiss & Key Click!), sub_direct (0=Authentic 8s Tape End, 1=LOOP sustain!), sub_level (VOLUME!), env1_attack/release!
)LARUS_P1A4";

    p += R"LARUS_P1A5(- 35 = Matrix II (Modern Baltic Analog 16x16 Digitally-Controlled Patch Matrix Modular Synthesizer! BEST FOR daunting industrial & Berlin dark-techno basses, Sharkfin + Dual Super-Saw hard-sync leads, unique serial HPF+LPF variable-bandwidth bandpass keys, pure sinewave self-oscillating filter whistles/808s [RES >= 0.70], audio-rate S&H analogue bitcrush textures, 4-quadrant metallic ring-mod bells, Input 2 Invert stereo autopanning pads, looping Trapezoid rhythmic chords & 112dB-style Tape/BBD Delay + infinite-feedback Drone Reverb!)
   * Exact APVTS params for Matrix II (OFFICIAL 16x16 MATRIX MODULAR ARCHITECTURE: DUAL WAVESHAPING VCOs + OSC 3 + S&H BITCRUSH + SERIAL HPF/LPF + 6-SOURCE 4-QUAD RING MOD + LOOPING TRAPEZOID + TAPE/BBD DELAY & DRONE REVERB + JOYSTICK!):
     - 16x16 Matrix Bank & Ringmod: osca_wt (0=Classic Lead/Bass, 1=Filter Mod + Joystick, 2=Input2 Invert Stereo Autopan, 3=4-Quad Ring Mod, 4=S&H Staircase/Bitcrush, 5=Cross-FM + VCF FM, 6=Looping Trapezoid Drone, 7=Self-Osc Filter Perc!), oscb_wt (Ringmod Source B 0..5: 0=OSC2, 1=OSC3, 2=IN1, 3=IN2, 4=NOISE, 5=VCF!), osca_warp_amt (0..1 Ringmod Level!)
     - OSC 1 & OSC 2: osca_oct/semi/fine, osca_wt_pos (0.5=Sine/50%Sq, <0.5=Inv Sharkfin, >0.5=Sharkfin + PWM!), osca_level (Osc1 Pulse), osca_blend (Osc1 Sine/Sharkfin), osca_warp_mode (1=Hard Sync OSC2->OSC1!), lfo2_shape (Osc1 Shape CV: 0=PWM, 1=BOTH, 2=SINE), oscb_oct/semi/fine, oscb_wt_pos (0=Saw -> 1=Dual Super-Saw + PWM!), oscb_level (Osc2 Pulse), oscb_blend (Osc2 Saw/SuperSaw), lfo3_shape (Osc2 Shape CV: 0=PWM, 1=OFF, 2=SAW)
     - OSC 3, S&H & Noise: lfo1_rate (Osc3 Tune 0.05..500Hz Free or KEY FOL!), sub_direct (0=FREE, 1=KEY FOL!), osca_detune (Osc3 Tri/Saw/Ramp Shape), sub_level (Osc3 Tri Level), lfo2_rate (Random S&H Rate 0.2..3500Hz Bitcrush!), sub_shape (0=OSC3 Pulse, 1=S&H Free, 2=S&H Gate), oscb_detune (Random/Osc3 Pulse Level), noise_pitch/noise_level (Zener Colored Noise!)
     - Serial HPF+LPF Filter, Built-In Tape/BBD FX & Trapezoid: flt2_cutoff (HPF 20..12000Hz), flt_cutoff (LPF 24..19500Hz), flt_res (0..0.96, >=0.70 pure sinewave self-osc!), flt_mode (CV Switch: 0=BOTH BP, 1=HPF, 2=LPF!), flt_drive (Filter Level/VELC), flt_keytrack (KEYC!), flt2_on (0=DELAY, 1=REVERB!), flt2_mode (0=TAPE, 1=BBD!), fx_delay_time_l (Time/Room), fx_delay_fb (Feedback/Drone Loop!), flt_fat (FX Wet Level!), osca_pan/oscb_pan (Ch1/Ch2 Pan!), flt2_res (Output Tilt EQ 0.5=Flat!), sub_on (1=Input 2 Invert Stereo Autopan!), env1_* (Trapezoid Attack/ON/Decay/OFF), flt2_parallel (1=Looping Trapezoid!), osca_width (SIGNAL VCA Level!), mod1_amt (Trap->Filter), mod2_amt (Osc3/S&H->Filter), mod4_amt (Shape CV), mod5_amt (Osc2->Osc1 FM), mod6_amt/mod7_amt (Joystick X/Y), macro1..4 (Joystick X/Y & X/Y Level!)
- 36 = Cosmograph (Sculpted Matte-Black CNC Aluminum & Mahogany u-Tonal Expressive 5-Oscillator West Coast Synthesizer & Dual-Reel Frippertronics Looper! BEST FOR Buchla-style wavefolded sine basses & leads, phase-distorted SIZE/TILT glass harps & clavs, Harmonic Alias dual-interval chords, 8 microtonal scales [5-Limit Just, Maqam Hijaz, Hirajoshi, Pelog, Slendro, 24-TET, 19-TET], Vactrol Staccato low-pass-gate plucks, morphing Karplus-Strong comb resonator [DELTA T <= 0.25] / tempo-synced stereo shift delay, 6-mode Diffuse reverb [Normal, Bliss Shimmer, Ducked, Gated, Dark, Space], and expressive Frippertronics ambient textures!)
   * Exact APVTS params for Cosmograph (OFFICIAL 5-OSCILLATOR WEST COAST + KARPLUS/DELAY + 6-MODE DIFFUSE REVERB ARCHITECTURE!):
     - Core Phase-Distortion & Wavefolder: osca_wt_pos (SIZE 0=Pure Sine -> 1=Glassy Spike!), osca_blend (TILT 0.5=Sym, bipolar formant skew!), osca_warp_amt (FOLD: 0..0.25 clean ramp, 0.25..1.0 Buchla multi-stage wavefolder!), osca_level (MAIN VOL!), osca_wt (SCALE 0..7: 0=Chromatic, 1=Just Inton., 2=Maqam Hijaz, 3=Hirajoshi, 4=Pelog, 5=Slendro, 6=24-TET, 7=19-TET!), osca_oct (-2..+2), osca_fine (A440 tune)
     - Harmonic Alias Voices & Sub: oscb_level (ALIAS blend!), osca_semi (F1 -12..+12st), oscb_semi (F2 -12..+12st), sub_shape (0=Sin, 1=Saw, 2=Sqr), sub_oct (0/-1/-2), sub_level (SUB AMP!), macro1/macro2 (ModKeys P1->Sub, P2->Alias!)
     - 5th Complex Modulator & Complex LFO: lfo1_rate (MOD SPD), lfo1_shape (0=Sin, 1=Saw, 2=Rnd), oscb_wt (MOD DEST: 0=AM, 1=FM, 2=SIZE, 3=TILT, 4=FOLD, 5=MIX!), mod1_amt (MOD AMT!), sub_direct (0=KeyTrack, 1=Fixed!), lfo2_shape (LFO WAV 0..5), lfo2_rate (LFO SPD), mod3_amt (LFO AMT), lfo3_shape (LFO DEST: 0=PAN, 1=FLT, 2=TILT, 3=FOLD, 4=PITCH, 5=DIFFUSE!)
     - Dynamic LPG Filter, ASR/Staccato & Built-In Morphing FX: flt_mode (0=LP, 1=HP, 2=BP!), flt_cutoff, flt_res, mod2_amt (ENV->FLT!), osca_pan (PAN!), env1_attack/release, flt2_parallel (0=ASR, 1=Vactrol Staccato!), glide_time (GLISS!), fx_delay_time_l (DELTA T: 0..0.25=Karplus-Strong Comb Resonator, 0.25..1.0=Synced Delay!), fx_delay_fb (REGEN!), osca_detune (SHIFT!), flt_fat (DLY MIX!), flt_drive (DIFFUSE!), flt2_mode (REV MODE: 0=Normal, 1=Bliss Shimmer, 2=Ducked, 3=Gated, 4=Dark, 5=Space!). Keep flt2_on=0 and sub_on=0 in presets (they toggle live Loop A/B recording!).
- 37 = Leviathan 8 (Modern 8-Voice Advanced Wavemorphing Synthesizer w/ Brushed-Aluminum Cheeks, Burnt-Orange OLEDs & 4-Octave Ribbon Controller! BEST FOR evolving WaveScan wavetable pads & glass pianos, 5-copy WavStack lush cinematic strings & supersaw leads, Hann-windowed OSC Sync screams, time-warped PW-Sqeez / 8-segment PW-Warp / PhazDiff / Harmonic Sweep cyber textures, BitRedux retro-futuristic basses, talking Vowel Formant + Parallel SEM Notch neuro basses, steep 48dB LP 8-Pole & bass-compensated LP Fat24 sub basses, and expressive Polytouch / Ribbon solos!)
   * Exact APVTS params for Leviathan 8 (OFFICIAL 3-OSC WAVESCAN + 8 MUTANTS + DUAL SERIES/PARALLEL FILTERS ARCHITECTURE!):
     - OSC 1 & OSC 2 WaveScan + Dual Mutants + BitRedux: osca_wt / oscb_wt (WaveList 0..7: 0=Classic, 1=SpectGlass, 2=VokzForm, 3=Klangor, 4=Scorpio, 5=Horizon, 6=Tronic, 7=Harmon!), osca_wt_pos / oscb_wt_pos (WaveScan 1.0..8.0!), osca_warp_mode / oscb_warp_mode (MUTANT 0..7: 0=FM-Lin, 1=WavStack 5-Copy, 2=OSC Sync Hann, 3=PW-Orig, 4=PW-Sqeez, 5=PW-Warp, 6=Harmonic, 7=PhazDiff!), osca_warp_amt / oscb_warp_amt (Mutant Depth!), osca_blend / oscb_blend (Mutant Dry/Wet & Ratio!), osca_detune (Oscillator BitRedux 0=Off..1=3-bit!), osca_level / oscb_level, osca_width (Stereo Rotate/Alter Width!)
     - OSC 3, Ring Mod, Noise & Warm Mode: sub_shape (0=Sin, 1=Tri, 2=Saw, 3=Sqr, 4=Pulse!), sub_oct (0/-1/-2), sub_level (OSC 3!), oscb_detune (Ring Mod OSC1xOSC2!), noise_pitch / noise_level (Colored Noise!), sub_direct (1=WARM MODE!), vintage_drift (ANALOG FEEL!)
     - Dual Series/Parallel Filters: flt_mode (Filter 1: 0=LP Ldr24, 1=LP Fat24 Bass-Comp, 2=LP Ldr12, 3=LP MS20, 4=HP MS20, 5=LP Gate, 6=LP 8Pole 48dB, 7=Vowel Formant!), flt_cutoff, flt_res, flt_drive, flt2_on (enable Filter 2!), flt2_parallel (0=SERIES, 1=PARALLEL!), flt2_mode (Filter 2 SEM 12dB: 0=LP-BP-HP, 1=LP-NOTCH-HP!), flt2_drive (Filter 2 MORPH 0=LP..0.5=BP/Notch..1=HP!), flt2_cutoff, flt2_res!
     - Mod Routing & FX: mod1_amt (ENV1->F1), mod2_amt (LFO1->F1), mod3_amt (ENV1->F2), mod4_amt (LFO1->F2), mod5_amt (ENV3->WaveScan!), mod6_amt (LFO2->WaveScan/Mutant!), mod7_amt (LFO3->Vibrato!), macro1..4 (M1 Scan, M2 Mutant, M3 Cutoff, M4 FX!), fx_chorus_*, fx_delay_*, fx_reverb_*!
- 38 = OpBox II (Modern 16-Voice Scandinavian Multi-Machine Digital FM Synthesizer Groovebox w/ Monochrome OLED & 16 Backlit Trig Keys! BEST FOR modern techno/IDM 4-op FM Tone basses & metallic leads, crystalline FM glass keys & chimes, punchy FM Drum wavefolded 808 kicks & kalimba mallets, Wavetone dual phase-distortion ring-mod & hard-sync leads, massive Swarmer 1+6 animated supersaw pads & Reese basses, hollow Comb- & plucked Comb+ physical resonator textures, Bit Reduction / Sample Rate Reduction lo-fi crunch, and Panoramic Chorus / Saturator Delay / Supervoid Reverb!)
   * Exact APVTS params for OpBox II (OFFICIAL OS 1.12 4-MACHINE + 6-FILTER + BASE-WIDTH + PER-VOICE FX ARCHITECTURE!):
     - 4 SYN Machines (osca_wt 0..3): 0=FM TONE (4-op C/A/B1/B2, osca_warp_mode=Algo 0..7, osca_wt_pos=bipolar HARM 0.5=Sine, osca_warp_amt=FDBK, osca_blend=X/Y MIX, osca_semi=RatA, oscb_semi=RatB, osca_detune=DTUN, osca_level=LEV A, oscb_level=LEV B!), 1=FM DRUM (osca_detune=Sweep Time STIM, osca_warp_amt=Sweep Depth SDEP, osca_blend=Body Wavefolder FOLD, noise_level/noise_pitch=Transient & Grain Noise!), 2=WAVETONE (Dual Morphing PD Oscs: osca_wt_pos=WAV1, osca_warp_amt=PD1, oscb_wt_pos=WAV2, osca_blend=PD2, osca_warp_mode=0:OFF/1:RING/2:RING-FIX/3:HARD-SYNC, noise_level=Grain Noise!), 3=SWARMER (1 Main Osc sub_oct=0/-1/-2 + 6 Detuned Swarm Oscs: osca_detune=DET, osca_warp_amt=ANIM hidden LFOs, oscb_wt_pos=SWARM WAVE, oscb_level=MIX, noise_level=N.MOD!)
     - 6 Filter Machines (flt_mode 0..5) + Base-Width Filter: 0=MULTI-MODE (12dB continuous LP->BP->HP via flt2_drive), 1=LOWPASS 4 (24dB Ladder), 2=LEGACY LP/HP, 3=COMB- (hollow tube negative-fb comb), 4=COMB+ (plucked string positive-fb comb), 5=EQUALIZER (parametric peak/cut EQ!). flt_cutoff (FREQ), flt_res (RESO/FDBK/GAIN), flt2_drive (TYPE/DAMP/Q), mod1_amt (bipolar FLTR ENV), flt_keytrack, flt2_cutoff (BASE HPF 20..8000 Hz), flt2_res (WIDTH LPF 0..1)!
     - Pre/Post Per-Voice FX & Send FX: flt2_parallel (0=PRE-FILTER, 1=POST-FILTER!), flt_drive (OVER Overdrive!), oscb_detune (BR 8->2 bit Reduction!), flt_fat (SRR Sample Rate Reduction!), sub_level (Track Volume), osca_pan (PAN), mod2_amt (LFO1->Freq), mod3_amt (LFO2->SYN HARM/PD/ANIM), mod4_amt (LFO3->Pitch/Pan), fx_chorus_* (Panoramic Chorus), fx_delay_* (Saturator Delay), fx_reverb_* (Supervoid Reverb)!
- 39 = Lowline (LL-4 Real-Time Physical Modeling Organic Electric & Slap Bass Synthesizer w/ Analog Console Chassis & Center 1980s Macro Fretboard Vector CRT! BEST FOR clean organic Fender Precision / Jazz Bass / MusicMan StingRay fingerstyle electric bass, Motown flatwound bass, Jaco fretless singing bridge bass, Neo-Soul bass chords, Palm-Mute disco pocket, Stanley Clarke piccolo solo, AND crisp Marcus Miller / Larry Graham / Seinfeld / Flea thumb-slap & index-pop funk bass, Bootsy Mu-Tron auto-wah bass, and picked rock bass!)
   * Exact APVTS params for Lowline (28-MODE DUAL-POLARIZATION FTM STRING + FINITE-APERTURE PICKUPS + CLEAN 18V PREAMP!):
     - Articulation & String Physics: osca_wt (0=FINGERSTYLE pure clean organic electric bass, 1=AUTO SLAP velocity-driven finger/slap/pop, 2=THUMB SLAP, 3=INDEX POP, 4=PICK / MUTE!), osca_oct (-1=4-string Bass register, 0=Piccolo/Chords!), osca_level (PLUCK/SLAP FORCE 0..1!), flt_drive (FRET CLANK 0=clean fingerstyle .. 0.60=crisp woody slap clank!), osca_wt_pos (STRIKE POS 0.1..0.48!), osca_detune (STIFFNESS wound-steel inharmonicity 0..1!), oscb_detune (STRING AGE 0=fresh roundwound .. 1=vintage flatwound!), env1_decay (SUSTAIN 0.65..2.9s!), env1_release!
     - Dual Magnetic Pickups, Wood Body & 18V Active Preamp: osca_blend (PICKUP BLEND: 0=Neck P/J warm thump, 0.5=Dual J-Bass Scoop, 1=Bridge StingRay/Jaco bite!), flt_cutoff (COIL TONE 280..12500 Hz!), flt_res (COIL Q resonance!), oscb_level (BODY WOOD 4-mode Ash/Alder FTM resonator!), sub_level (BASS EQ +6.5dB @ 68Hz!), flt_fat (OPT COMP transparent optical leveler!), flt2_drive (AMP DRIVE: KEEP 0.0 for clean studio electric bass, 0.25..0.45 ONLY for rock tube growl!), sub_on (1=MID SCOOP -5.5dB @ 440Hz!), noise_on (1=BRIGHT +4.8dB!), flt2_on (1=AMP CAB!), flt_on (1=ENV FILTER Mu-Tron funk auto-wah!), sub_direct (0=P31 Green CRT, 1=Amber EL CRT!)
)LARUS_P1A5";

    p += R"LARUS_P1A6(
- 40 = Bratty (BR-1 Modern Physical Modeling Brass & Woodwind Workstation w/ 12 Acoustic Instruments & 3D Photorealistic OLED Display! BEST FOR realistic solo Bb Trumpet, Miles Davis Harmon Mute Trumpet, warm Flugelhorn, funky slide Tenor Trombone, orchestral French Horn, Concert Tuba sub bass, Hollywood Brass Section chords, jazz Alto Saxophone, smoky Subtone Tenor Saxophone, woody odd-harmonic Bb Clarinet, pastoral double-reed Concert Oboe, breathy Concert Flute, and sparkling +1 oct Piccolo!)
   * Exact APVTS params for Bratty (ALL 12 BRASS & WOODWIND ACOUSTIC MODELS):
     - Instrument Selector: oscb_on (0=BRASS FAMILY, 1=WOODWIND FAMILY!), osca_wt (0..5 inside active family):
       * BRASS (oscb_on=0): 0=Bb Trumpet, 1=Flugelhorn, 2=Tenor Trombone, 3=French Horn, 4=Concert Tuba, 5=Brass Section!
       * WOODWIND (oscb_on=1): 0=Alto Saxophone, 1=Tenor Saxophone, 2=Bb Clarinet (odd-harmonic cylinder!), 3=Concert Oboe (double-reed!), 4=Concert Flute (air-jet chiff!), 5=Piccolo (+1 oct)!
     - Embouchure & Expression: osca_wt_pos (BREATH PRESSURE 0.3..1.0!), osca_warp_amt (BRATTY / BITE shockwave steepening / reed stiffness 0..1!), osca_detune (EMBOUCHURE formant shift 0..1!), noise_level (AIR / CHIFF 0.08..0.55!), osca_blend (GROWL 26-38 Hz uvular/flutter-tongue 0..0.7!), flt_drive (TONGUE attack crispness 0..1!), oscb_wt_pos (VIB DEPTH 0..0.6!), lfo1_rate (VIB RATE 4.5..6.5 Hz!)
     - Bore, Mute, Ensemble & Stage: flt_mode (MUTE/CHAMBER: 0=OPEN, 1=STRAIGHT/BRIGHT, 2=HARMON MUTE / JAZZ SUBTONE, 3=CUP MUTE / VELVET!), flt_cutoff (BELL TONE 1500..14000 Hz!), flt_res (FORMANT Q 0.2..0.55!), oscb_detune (ENSEMBLE 0=Solo .. 0.75=Multi-Player Section!), sub_level (BODY ROOM scoring-stage early reflections 0.2..0.55!), glide_time (SLIDE trombone/sax portamento!), poly_mode (0=Poly chords, 1=Mono, 2=Legato slide!), fx_reverb_on/mix!
DO NOT default lazily to 0 when the user asks for an analog bass, vintage pad, synthwave lead, 80s brass, acid line, lo-fi keys, Bratty / BR-1 / trumpet / trompet / trombone / trombon / flugelhorn / french horn / korno / tuba / brass section / horn section / saxophone / saksafon / alto sax / tenor sax / clarinet / klarnet / oboe / obua / flute / flut / piccolo / pikolo / harmon mute / woodwind / uflemeli, Lowline / LL-4 / slap bass / thumb slap / index pop / Marcus Miller / Larry Graham / Flea / Victor Wooten / Jaco / Stanley Clarke / Jazz Bass / P-Bass / StingRay / electric bass / funk bass / Mu-Tron bass, OpBox II / OP-16 / Elektron Digitone II / Digitone / FM Tone / FM Drum / Wavetone / Swarmer / Comb- / Comb+ / Supervoid Reverb / Scandinavian FM groovebox, Leviathan 8 / LV-08 / ASM Hydrasynth / Hydrasynth Keyboard / WaveScan / WavStack / PW-Sqeez / PW-ASM / PhazDiff / Mutant wavetable / Polytouch ribbon / LP Fat24 / LP 8-Pole / Vowel filter, Cosmograph / CG-01 / Uranograph / CLANK / u-tonal / microtonal / Maqam Hijaz / Hirajoshi / Pelog / Slendro / West Coast wavefolder / Karplus-Strong delay / Bliss shimmer / Frippertronics looper, Matrix II / MX-II / SYNTRX / SYNTRX II / Erica Synths / 16x16 matrix modular / sharkfin oscillator / looping trapezoid drone / 112dB tape reverb / S&H bitcrush, Velotron D4 / VT-4000 / Mellotron / M4000D / M4000D Micro / Chamberlin / Strawberry Fields flute / 3 Violins / 8 Voice Choir / half-speed tape strings / prog rock choir, Moog Subharmonicon / Subharmonix / polyrhythmic synth / Trautonium / subharmonic chords / Schillinger / Rhythmicon / self-oscillating kick / Bateria / percussive synth, Clavia Nord Lead / Nordic Lead / Nord Rack / Swedish virtual analog / Pitch Stick / Notch+LP / FM Morph / Sync Sweep / Sawbrass / 90s trance lead, KOMA Elektronik Chromaplane / Chroma Plane / Haloplane / Passepartout Duo / electromagnetic synthesizer / pickup coil / elektromanyetik synth / Sighing Delays / PT2399 lo-fi delay drone, EMS VCS 3 / VCS3 / Putney / Synthi AKS / Pink Floyd On The Run / Dark Side of the Moon / Jean-Michel Jarre Oxygene / BBC Radiophonic / pin matrix / trapezoid / ring mod sci-fi modular, Novation Bass Station II / Sub Station II / Swifty Edition / AFX Mode / Osc Filter Mod / UK rave bass / paraphonic bass, Onde Magnetique OM-1 / Magne OM-1 / cassette tape synth / kaset synth / AM/FM radio ghost / Cristal Baschet / Ondes Martenot / experimental tape drone, Arturia PolyBrute 12 / Brute 12 / Metalizer / Steiner-Parker / Brute Factor / Morphee / FullTouch analog morphing synth, Moog Grandmother / Grand M / CP3 mixer / 905 spring reverb / semi-modular Moog, Oberheim OB-X8 / Titan X8 / SEM 12dB / CEM3320 / OB-X8 brass/strings/notch pad, Hohner Clavinet D6 / funk clav / Superstition / auto-wah clavinet / reggae clav / harpsichord clav, DX7/FM piano/bell/slap bass, Synclavier II gong/glass harp, Fairlight CMI breath choir/orchestra hit/ARR1/ORCH5/shakuhachi flute, Roland D-50 Fantasia/Soundtrack/Staccato Heaven/Pizzagogo/LA bell pad, Korg M1 Piano 16'/Organ 2/Universe/Lore/90s house piano/house organ/pan flute workstation, Yamaha VL1 Virtual Acoustic saxophone/clarinet/solo trumpet/violin/flute/french horn/physical modeling wind, Moog System 55 modular/914 fixed filter bank/960 Berlin-School sequence/Wendy Carlos/Keith Emerson/Tangerine Dream/CP3A overdrive, PPG Wave 2.2 hybrid 8-bit wavetable/glass choir/metallic bell/SSM2044 wavetable sweep, Casio CZ-101 / CZ-1000 / CZ-5000 Phase Distortion brass/bell/electric piano/slap bass/DCW/ring-mod digital synth, UDO Super Gemini / Super 6 / Hyper Twin binaural super-wave dual-layer SSI2144 modern hybrid pad/brass/keys/bass, Korg Polysix ensemble strings/pad, ARP Odyssey duophonic/sync/S&H lead, OR human vocal/choir/singing/speaking/beatbox/creature voice - pick the exact matching synth (1..40)!
)LARUS_P1A6";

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
- master_gain (0..1, ~0.75) | synth_model (0..40, auto-selects instrument & hardware UI!) | poly_mode (0=Poly, 1=Mono, 2=Legato) | glide_time (0..1)
- vintage_drift (0..1: per-voice Prophet/Diva organic pitch +/-10ct & filter tolerance - 0.18..0.55 adds instant analog realism!)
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

[MACROS & MOD MATRIX (8 SLOTS) - EXACT SCALING MATH!]
- macro1..4 (0..1)
- mod1..8_src: 0=Off, 1=ENV1, 2=ENV2, 3=ENV3, 4=LFO1, 5=LFO2, 6=LFO3, 7=Velocity, 8=ModWheel, 9=Macro1, 10=Macro2, 11=Macro3, 12=Macro4, 13=Aftertouch, 14=MPE_Slide
- mod1..8_dst: 0=None, 1=OscA_Pos, 2=OscA_Warp, 3=OscA_Pitch, 4=OscA_Lvl, 5=OscA_Detune, 6=OscB_Pos, 7=OscB_Warp, 8=OscB_Pitch, 9=OscB_Lvl, 10=OscB_Detune, 11=Flt_Cut, 12=Flt_Res, 13=Flt_Drv, 14=Sub_Lvl, 15=Noise_Lvl, 16=Master_Pan, 17=Reverb_Mix, 18=Delay_Mix, 19=Flt2_Cut
- mod1..8_amt (-1..+1): Flt_Cut/Flt2_Cut = cutoff * 2^(amt * 4.5) [+0.22=+1oct, +0.44=+2oct, +0.67=+3oct]; Pitch = freq * 2^(amt) [vibrato=0.015..0.035, 808/pluck snap=0.7..1.0]; all others direct additive 0..1!

[ARP, CHORD & SCALE ENGINE] (ONLY turn on arp_on=1 or include root "sequence" when user asks for arp/sequence/bassline/ostinato/chord/strum!)
- arp_on (0/1) | arp_mode (0=Up, 1=Down, 2=UpDown, 3=Random, 4=Chord, 5=StepSeq) | arp_rate (0=1/4, 1=1/8, 2=1/16, 3=1/8T, 4=1/16T, 5=1/32) | arp_octaves (1..4) | arp_gate (0.1..0.98) | arp_swing (0..0.5)
- chord_mode (0=Off, 1=Power5th, 2=Minor, 3=Major, 4=Min7, 5=Maj7, 6=Min9, 7=Sus2, 8=SynthwaveOct+5) | chord_strum (0..80 ms) | arp_humanize (0..1) | scale_lock (0..6) | scale_root (0..11)
- Optional root "sequence": { "arp_mode": 5, "arp_rate": 2, "arp_gate": 0.65, "arp_swing": 0.08, "steps": [ 16 objects {"active":true/false,"semi":-12..12,"vel":0.3..1.0,"accent":true/false,"slide":true/false} ] }

[10-PEDAL STUDIO FX RACK]
- Chorus (Dual-BBD Juno Ensemble): fx_chorus_on | rate (0.05..5) | depth (0..1) | mix (0..1)
- Dist (2x OS Pro Saturation): fx_dist_on | type (0=RTNeural 12AX7 Triode Tube, 1=Airwindows ToTape6 Head-Bump Tape, 2=CabOverdrive, 3=SP1200 LoFiCrush) | drive (0..0.70) | mix (0..0.65)
- Phaser (6-Stage Optical Exp): fx_phaser_on | rate (0.05..5) | depth (0..1) | fb (0..0.80) | mix (0..1)
- Delay (Space-Echo Ping-Pong): fx_delay_on | time_l/r (0.05..1.2 s) | fb (0..0.82) | tone (0..1) | mix (0..1)
- Reverb (8-Ch Modulated FDN Hall): fx_reverb_on | size (0..1) | damp (0..1) | width (0..1) | mix (0..1)
- 3-Bd EQ: fx_eq_on | low (-12..+12 dB) | mid (-12..+12 dB) | high (-12..+12 dB)
- VHS 80s: fx_vhs_on | wow (0..1) | flutter (0..1) | age (0..1) | mix (0..1)
- OTT: fx_ott_on | depth (0..1) | time (0..1) | mix (0..1)
- Shimmer (Signalsmith Stretch Phase-Coherent +12st Valhalla Halo - crystal clean on chords/strings/pads!): fx_shimmer_on | amt (0..1) | tone (0..1) | mix (0..1)
- Pump (Tempo Sidechain): fx_pump_on | depth (0..1) | rate (0=1/4,1=1/8,2=1/16,3=1/2) | shape (0..1)
- Master Bus (always on): Built-in Airwindows PurestDrive dynamic analog console glue + soft-knee studio limiter!

=== 4. GAIN STAGING & CLEAN AUDIO DISCIPLINE ===
- Keep audio clean, punchy, and distortion-free UNLESS user asks for grit, overdrive, saturation, acid, dubstep, lo-fi, neuro, cyberpunk, techno, or heavy/aggressive character.
- Keep noise_on=0 UNLESS user asks for vinyl, tape, breath/air, flute, lo-fi, perc, risers, or noise (keep noise_level 0.04..0.14).
- Gain staging: osca_level 0.55..0.78, oscb_level 0.22..0.55, sub_level 0.25..0.50.
)LARUS_P2";

    p += R"LARUS_P3(
=== 5. BOUTIQUE STUDIO BLUEPRINTS (SHOWING RANGE & DEPTH - NEVER COPY VERBATIM!) ===
Blueprint A (Melodic Techno / Afterlife Pluck Lead - Hybrid Analog + FM Attack + Dual Filter + Space Echo):
{"soundDesignPlan":"JP-8000 5-voice Analog Saw (Osc A) layered with a crisp 3:1 FM woody attack transient (+1 oct Osc B), sculpted through a 4-pole Moog Ladder LP24 with snappy ENV2 sweep, serial 145Hz HP Filter 2, Space-Echo delay, and modulated FDN Hall.","name":"Afterlife Horizon Pluck","description":"Melodic techno hybrid pluck with FM transient bite, Moog ladder sweep, and wide FDN hall.","macroNames":["OPEN","BITE","ECHO","HALL"],"params":{"poly_mode":0,"vintage_drift":0.16,"osca_on":1,"osca_engine":0,"osca_wt_pos":0.68,"osca_unison":5,"osca_detune":0.26,"osca_width":0.78,"osca_rand_phase":0.15,"osca_level":0.68,"oscb_on":1,"oscb_engine":2,"oscb_wt":2,"oscb_wt_pos":0.44,"oscb_oct":1,"oscb_level":0.34,"flt_on":1,"flt_mode":1,"flt_cutoff":310,"flt_res":0.28,"flt_fat":0.32,"flt_keytrack":0.45,"flt2_on":1,"flt2_mode":2,"flt2_cutoff":145,"flt2_res":0.06,"env1_attack":0.003,"env1_decay":0.52,"env1_sustain":0.12,"env1_release":0.45,"env2_attack":0.002,"env2_decay":0.26,"env2_sustain":0.04,"env2_release":0.25,"lfo1_shape":0,"lfo1_rate":0.35,"mod1_src":2,"mod1_dst":11,"mod1_amt":0.64,"mod2_src":2,"mod2_dst":6,"mod2_amt":0.45,"mod3_src":7,"mod3_dst":11,"mod3_amt":0.26,"mod4_src":4,"mod4_dst":1,"mod4_amt":0.08,"mod5_src":9,"mod5_dst":11,"mod5_amt":0.55,"mod6_src":10,"mod6_dst":9,"mod6_amt":0.40,"mod7_src":11,"mod7_dst":18,"mod7_amt":0.38,"mod8_src":12,"mod8_dst":17,"mod8_amt":0.42,"fx_eq_on":1,"fx_eq_low":-1.5,"fx_eq_high":2.5,"fx_delay_on":1,"fx_delay_time_l":0.375,"fx_delay_time_r":0.25,"fx_delay_fb":0.42,"fx_delay_tone":0.65,"fx_delay_mix":0.26,"fx_reverb_on":1,"fx_reverb_size":0.76,"fx_reverb_damp":0.35,"fx_reverb_width":0.95,"fx_reverb_mix":0.28}}

Blueprint B (Cinematic Blade Runner Brass/Pad - Custom Spectral Morph + Granular Air + Dual Filter + Shimmer):
{"soundDesignPlan":"Custom 16-harmonic warm brass wavetable morphing slowly via LFO1 (Osc A) layered with a lush 6-grain stereo Granular pad (+1 oct Osc B), vintage analog drift 0.36, 4-pole Moog Ladder bloom with slow ENV2 + serial HP12, Dual-BBD Juno Chorus, FDN Hall, and Celestial Shimmer.","name":"Vangelis Nebula Brass","description":"Cinematic evolving hybrid brass pad with granular air, analog drift, and celestial shimmer.","macroNames":["BLOOM","DRIFT","SHIMMER","SPACE"],"params":{"poly_mode":0,"vintage_drift":0.36,"osca_on":1,"osca_engine":1,"osca_wt":8,"osca_wt_pos":0.28,"osca_unison":5,"osca_detune":0.34,"osca_width":0.88,"osca_rand_phase":0.85,"osca_level":0.66,"oscb_on":1,"oscb_engine":5,"oscb_wt_pos":0.45,"oscb_warp_amt":0.35,"oscb_detune":0.22,"oscb_width":0.95,"oscb_oct":1,"oscb_level":0.36,"flt_on":1,"flt_mode":1,"flt_cutoff":420,"flt_res":0.22,"flt_fat":0.40,"flt_keytrack":0.35,"flt2_on":1,"flt2_mode":2,"flt2_cutoff":120,"flt2_res":0.05,"env1_attack":0.55,"env1_decay":1.8,"env1_sustain":0.84,"env1_release":2.4,"env2_attack":0.90,"env2_decay":2.2,"env2_sustain":0.55,"env2_release":2.0,"lfo1_shape":0,"lfo1_rate":0.18,"lfo2_shape":1,"lfo2_rate":0.42,"mod1_src":2,"mod1_dst":11,"mod1_amt":0.52,"mod2_src":4,"mod2_dst":1,"mod2_amt":0.36,"mod3_src":7,"mod3_dst":11,"mod3_amt":0.22,"mod4_src":5,"mod4_dst":16,"mod4_amt":0.18,"mod5_src":9,"mod5_dst":11,"mod5_amt":0.48,"mod6_src":10,"mod6_dst":5,"mod6_amt":0.35,"mod7_src":11,"mod7_dst":9,"mod7_amt":0.45,"mod8_src":12,"mod8_dst":17,"mod8_amt":0.40,"fx_chorus_on":1,"fx_chorus_rate":0.45,"fx_chorus_depth":0.42,"fx_chorus_mix":0.28,"fx_reverb_on":1,"fx_reverb_size":0.88,"fx_reverb_damp":0.30,"fx_reverb_width":1.0,"fx_reverb_mix":0.38,"fx_shimmer_on":1,"fx_shimmer_amt":0.52,"fx_shimmer_tone":0.62,"fx_shimmer_mix":0.26},"customHarmonicsAStart":[1.0,0.65,0.45,0.28,0.16,0.09,0.05,0.03,0.02,0.01,0.0,0.0],"customHarmonicsAEnd":[1.0,0.88,0.74,0.62,0.50,0.38,0.30,0.24,0.18,0.13,0.09,0.06]}

Blueprint C (Dark Cyberpunk Cross-FM Neuro Bass - Cross-FM + Parallel Formant Filter 2 + Custom MSEG LFO + 2x OS Tube + OTT):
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

    auto st = state;
    threadPool.addJob([st, keyCopy, cb = std::move(callback)]() mutable
    {
        if (!st->alive.load()) return;

        auto resp = httpRequest("GET",
                                "generativelanguage.googleapis.com",
                                "/v1beta/models?pageSize=100",
                                keyCopy,
                                {},
                                15000,
                                st);

        if (!st->alive.load()) return;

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
                const juce::ScopedLock sl(st->lock);
                st->models = ranked;
                st->selectedModel = defModel; // Always default to newest Flash-Lite on key entry / refresh!
            }
            saveConfigValues(keyCopy, defModel);

            juce::String msg = juce::String(static_cast<int>(ranked.size())) +
                               " models fetched. Default (Latest Flash-Lite): " + defModel;

            juce::MessageManager::callAsync([cb, ranked, defModel, msg]()
            {
                cb(true, ranked, defModel, msg);
            });
        }
        else
        {
            juce::String apiDetail = extractApiErrorMessage(resp.body);
            juce::String errMsg = "Failed to fetch model list (HTTP " + juce::String(resp.statusCode) + ")";
            if (resp.networkError.isNotEmpty())
                errMsg += " - " + resp.networkError;
            else if (apiDetail.isNotEmpty())
                errMsg += ": " + apiDetail;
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
        if (p.synthModel == Model_Vektor7) continue;
        juce::String hayName = p.name.toLowerCase();
        juce::String hayCat  = p.category.toLowerCase();
        juce::String hayType = p.soundType.toLowerCase();
        juce::String hayDesc = p.description.toLowerCase();

        int score = 0;
        for (const auto& tok : tokens)
        {
            if (tok.length() < 2) continue;
            if (hayName.contains(tok)) score += 6;
            if (hayType.contains(tok)) score += 5;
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
        if (low.contains("matrixii") || low.contains("mxii") || low.contains("syntrx") || low.contains("ericasynth") || low.contains("sharkfin") || low.contains("112db") || low.contains("balticmatrix")) return Model_MatrixII;
        if (low.contains("cosmograph") || low.contains("cg01") || low.contains("uranograph") || low.contains("clank") || low.contains("utonal") || low.contains("frippertronics") || low.contains("karplusdelay")) return Model_Cosmograph;
        if (low.contains("leviathan") || low.contains("lv08") || low.contains("hydrasynth") || low.contains("ashun") || low.contains("wavescan") || low.contains("wavstack") || low.contains("phazdiff") || low.contains("pwsqeez") || low.contains("pwasm")) return Model_Leviathan8;
        if (low.contains("opbox") || low.contains("op16") || low.contains("digitone") || (low.contains("elektron") && !low.contains("elektronik")) || low.contains("wavetone") || low.contains("swarmer") || low.contains("fmdrum") || low.contains("supervoid") || low.contains("fmtone")) return Model_OpBoxII;
    if (low == "lowline" || low.contains("lowline") || low.contains("ll4") || low == "slap" || low.contains("slappm1") || low.contains("slapbass") || low.contains("marcusmiller") || low.contains("jbass") || low.contains("jazzbass") || low.contains("pbass") || low.contains("precisionbass") || low.contains("stingray") || low.contains("thumbpop") || low.contains("fretclank")) return Model_Slap;
    if (low == "bratty" || low.contains("bratty") || low == "br1"
        || ((low.contains("trumpet") || low.contains("trompet") || low.contains("trombone") || low.contains("trombon") || low.contains("flugelhorn") || low.contains("frenchhorn") || low.contains("tuba") || low.contains("saxophone") || low.contains("saksafon") || low.contains("altosax") || low.contains("tenorsax") || low.contains("clarinet") || low.contains("klarnet") || low.contains("oboe") || low.contains("obua") || low.contains("flute") || low.contains("flut") || low.contains("piccolo") || low.contains("pikolo") || low.contains("woodwind") || low.contains("brasssection"))
            && !low.contains("vl1") && !low.contains("virtuoso") && !low.contains("mellotron") && !low.contains("velotron") && !low.contains("fairlight"))) return Model_Bratty;
        if (low.contains("putney") || low.contains("vcs3") || low.contains("synthi") || low.contains("ems") || low.contains("zinovieff") || low.contains("pinmatrix") || low.contains("trapezoid")) return Model_PutneyVCS3;
        if (low.contains("chromaplane") || low.contains("haloplane") || low.contains("komaelektronik") || low.contains("passepartout") || low.contains("electromagnetic") || low.contains("pickupcoil") || low.contains("sighingdelay")) return Model_ChromaPlane;
        if (low.contains("nordiclead") || low.contains("nordlead") || low.contains("clavia") || low.contains("nordrack") || low.contains("swedishva") || low.contains("pitchstick")) return Model_NordicLead;
        if (low.contains("subharmonix") || low.contains("subharmonicon") || low.contains("trautonium") || low.contains("schillinger") || low.contains("rhythmicon") || low.contains("polyrhythm") || low.contains("subharmonic")) return Model_Subharmonix;
        if (low.contains("velotron") || low.contains("vt4000") || low.contains("mellomicro") || low.contains("m4000d") || low.contains("mellotron") || low.contains("chamberlin") || low.contains("strawberryfields") || low.contains("3violins") || low.contains("8voicechoir")) return Model_MelloMicro;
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
        if (low.contains("vektor") || low.contains("dx7") || low.contains("yamahadx")) return Model_PhaseZ1; // Shelved DX7 -> Phase Z1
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

bool GeminiClient::promptRequestsSequence(const juce::String& userPrompt)
{
    const juce::String low = normalizeBilingualText(userPrompt);
    if (low.contains("sequence") || low.contains("sequencer") || low.contains("sequenced")
        || low.contains("sekans") || low.contains("arpeggio") || low.contains("arpeggiator")
        || low.contains("arpej") || low.contains("step seq") || low.contains("16-step")
        || low.contains("16 step") || low.contains("step pattern") || low.contains("ostinato")
        || low.contains("berlin school") || low.contains("303 pattern") || low.contains("acid line")
        || low.contains("acid bassline") || low.contains("bassline") || low.contains("melody loop")
        || low.contains("melodi loop") || low.contains("ritmik pattern") || low.contains("step melody"))
        return true;
    if (low == "arp" || low.startsWith("arp ") || low.endsWith(" arp") || low.contains(" arp "))
        return true;
    return false;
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
    if (compact.contains("matrixii") || low.contains("matrix ii") || compact.contains("mxii") || compact.contains("syntrx")
        || low.contains("erica synth") || low.contains("sharkfin") || low.contains("112db") || low.contains("baltic matrix")
        || low.contains("analog patch matrix") || low.contains("analogue patch matrix") || low.contains("bitcrush s&h")
        || low.contains("input 2 invert"))
        return Model_MatrixII;
    if (compact.contains("cosmograph") || compact.contains("cg01") || compact.contains("uranograph") || low.contains("clank")
        || low.contains("u-tonal") || low.contains("utonal") || low.contains("microtonal") || low.contains("mikrotonal")
        || low.contains("frippertronics") || low.contains("karplus delay") || low.contains("bliss shimmer")
        || low.contains("maqam hijaz") || low.contains("hirajoshi") || low.contains("pelog") || low.contains("slendro"))
        return Model_Cosmograph;
    if (compact.contains("leviathan") || compact.contains("lv08") || compact.contains("hydrasynth") || low.contains("ashun")
        || low.contains("wavescan") || low.contains("wavstack") || low.contains("phazdiff") || low.contains("pw-sqeez")
        || low.contains("pw-asm") || low.contains("polytouch") || low.contains("bitredux") || low.contains("lp fat24")
        || low.contains("lp 8-pole") || low.contains("mutant wavetable"))
        return Model_Leviathan8;
    if (compact.contains("opbox") || compact.contains("op16") || compact.contains("digitone") || (low.contains("elektron") && !low.contains("elektronik") && !low.contains("koma"))
        || low.contains("wavetone") || low.contains("swarmer") || low.contains("fm drum") || low.contains("fm tone")
        || low.contains("supervoid") || low.contains("saturator delay") || low.contains("panoramic chorus")
        || low.contains("comb-") || low.contains("comb+"))
        return Model_OpBoxII;
    if (compact.contains("lowline") || compact.contains("ll4") || low.contains("ll-4")
        || compact.contains("slapbass") || low.contains("slap bass") || low.contains("slap bas") || low == "slap"
        || compact.contains("slappm1") || low.contains("marcus miller") || low.contains("larry graham")
        || low.contains("victor wooten") || low.contains("jaco pastorius") || low.contains("stanley clarke")
        || low.contains("seinfeld bass") || low.contains("p-bass") || low.contains("precision bass")
        || low.contains("jazz bass") || low.contains("j-bass") || low.contains("stingray bass")
        || low.contains("electric bass") || low.contains("elektrik bas") || low.contains("bas gitar")
        || low.contains("thumb slap") || low.contains("fret clank") || low.contains("flea bass"))
        return Model_Slap;
    if (compact.contains("bratty") || compact == "br1" || low.contains("br-1")
        || ((low.contains("harmon mute") || low.contains("miles davis trumpet") || low.contains("flugelhorn")
             || low.contains("trombone") || low.contains("trombon") || low.contains("tuba")
             || low.contains("alto sax") || low.contains("tenor sax") || low.contains("oboe") || low.contains("obua")
             || low.contains("piccolo") || low.contains("pikolo") || low.contains("brass section")
             || low.contains("horn section") || low.contains("woodwind") || low.contains("uflemeli")
             || low.contains("trumpet") || low.contains("trompet") || low.contains("saxophone") || low.contains("saksafon")
             || low.contains("clarinet") || low.contains("klarnet") || low.contains("french horn") || low.contains("korno")
             || low.contains("concert flute") || low.contains("yan flut"))
            && !low.contains("vl1") && !low.contains("vl-1") && !low.contains("virtuoso")
            && !low.contains("mellotron") && !low.contains("velotron") && !low.contains("fairlight") && !low.contains("m1")))
        return Model_Bratty;
    if (compact.contains("vcs3") || low.contains("vcs 3") || low.contains("putney") || compact.contains("synthi")
        || low.contains("ems ") || low.endsWith(" ems") || low == "ems" || low.contains("zinovieff")
        || low.contains("pin matrix") || low.contains("trapezoid") || low.contains("on the run")
        || low.contains("dark side of the moon") || low.contains("radiophonic") || low.contains("oxygene")
        || low.contains("brian eno synth"))
        return Model_PutneyVCS3;
    if (compact.contains("chromaplane") || low.contains("chroma plane") || compact.contains("haloplane")
        || low.contains("koma elektronik") || low.contains("passepartout") || low.contains("electromagnetic")
        || low.contains("elektromanyetik") || low.contains("pickup coil") || low.contains("sighing delay")
        || low.contains("pendulum music") || low.contains("pt2399"))
        return Model_ChromaPlane;
    if (compact.contains("nordlead") || compact.contains("nordiclead") || low.contains("nord lead") || low.contains("nordic lead")
        || low.contains("clavia") || compact.contains("nordrack") || low.contains("nord rack")
        || low.contains("pitch stick") || low.contains("sawbrass") || low.contains("notch+lp") || low.contains("fm morph"))
        return Model_NordicLead;
    if (compact.contains("subharmonicon") || compact.contains("subharmonix") || low.contains("subharmonic")
        || low.contains("trautonium") || low.contains("schillinger") || low.contains("rhythmicon")
        || low.contains("polyrhythm") || low.contains("poliritim") || low.contains("aquatic chords") || low.contains("bateria"))
        return Model_Subharmonix;
    if (compact.contains("velotron") || compact.contains("vt4000") || compact.contains("m4000d") || compact.contains("mellomicro") || low.contains("mello micro")
        || low.contains("chamberlin") || low.contains("strawberry fields") || low.contains("3 violins")
        || low.contains("8 voice choir") || low.contains("half-speed tape")
        || (low.contains("mellotron") && !low.contains("kaset") && !low.contains("cassette")))
        return Model_MelloMicro;
    if (compact.contains("sh101") || low.contains("pulse 101") || compact.contains("pulse101") || low.contains("boards of canada") || low.contains("sub-divider") || low.contains("sub divider"))
        return Model_Pulse101;
    if (compact.contains("tb303") || low.contains("303") || low.contains("acidline") || low.contains("acid") || low.contains("asit") || low.contains("squelch")
        || low.contains("devilfish") || low.contains("phuture"))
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
        || low.contains("fixed filter bank") || low.contains("914 ") || low.contains("904a") || low.contains("904b") || low.contains("904c")
        || low.contains("902 vca") || low.contains("921a") || low.contains("921b") || low.contains("960 seq") || low.contains("960 sequenc") || low.contains("cp3a")
        || low.contains("berlin school") || low.contains("tangerine dream") || low.contains("klaus schulze")
        || low.contains("wendy carlos") || low.contains("switched on") || low.contains("keith emerson")
        || low.contains("clockwork orange"))
        return Model_Colossus55;
    if (low.contains("minimoog") || low.contains("moog") || low.contains("model d") || low.contains("monolith"))
        return Model_MonolithD;
    if (low.contains("juno") || low.contains("aurelia") || low.contains("mn3009") || low.contains("8253 dco"))
        return Model_Aurelia106;
    if (compact.contains("cs80") || low.contains("solstice") || low.contains("vangelis") || low.contains("blade runner") || low.contains("bladerunner")
        || low.contains("ig00156") || low.contains("ig00153") || low.contains("ring mod bell") || low.contains("yamaha cs"))
        return Model_Solstice80;
    if (low.contains("jupiter") || compact.contains("jp8") || compact.contains("jp08") || compact.contains("jupiter08")
        || low.contains("helios") || low.contains("ir3109") || low.contains("ba662") || compact.contains("mks80")
        || low.contains("super jupiter") || low.contains("duran duran"))
        return Model_Helios8;
    if (low.contains("prophet") || low.contains("sequential") || low.contains("oracle")
        || low.contains("ssi2140") || low.contains("ssm2040") || low.contains("poly-mod") || low.contains("polymod")
        || low.contains("dave smith"))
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
    if (compact.contains("ms20") || low.contains("korg-35") || low.contains("korg 35") || compact.contains("korg35")
        || low.contains("esp overdrive") || low.contains("korg") || low.contains("viper"))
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
    // Note: Model_Vektor7 (Yamaha DX7) is currently shelved for a full ground-up DSP rewrite - route FM/EP/Bell/Slap prompts cleanly to Clavier II (Synclavier II), Linear 50 (D-50), or Phase Z1 (CZ-101)!
    if (compact.contains("dx7") || low.contains("vektor") || low.contains("yamaha dx")
        || low.contains("epiano") || low.contains("e-piano") || low.contains("electric piano")
        || low.contains("elektrik piyano") || low.contains("rhodes")
        || low.contains("lately bass") || low.contains("solid bass")
        || low.contains("fm bass") || low.contains("fm bas") || low.contains("fm brass"))
        return Model_PhaseZ1;
    if (low.contains("tubular bell") || low.contains("fm piano") || low.contains("fm piyano") || low.contains("fm bell"))
        return Model_ClavierII;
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

    // If Gemini already deliberately chose an active hardware synth (never route to shelved Model_Vektor7!), trust Gemini!
    if (aiChoice > 0 && aiChoice < static_cast<int>(Model_Count) && aiChoice != Model_Vektor7)
        return aiChoice;

    // Vocal / Choir / Singing / Voice prompts route to Model V (CHIMERA Physical Vocal Synth)!
    if ((low.contains("choir") || low.contains("koro") || low.contains("vocal") || low.contains("vokal")
         || low.contains("voice") || low.contains("singer") || low.contains("soprano") || low.contains("tenor"))
        && !low.contains("granular") && !low.contains("additive"))
        return Model_ModelV;

    // Classic Bell / Chime / Marimba / Tine -> Clavier II (Synclavier II 24-Harmonic + FM); Slap Bass -> Phase Z1 (CZ-101)!
    if (low.contains("slap bass") || low.contains("slap bas"))
        return Model_PhaseZ1;
    if (low.contains("bell") || low.contains("can ") || low.endsWith(" can") || low.contains("chime")
        || low.contains("marimba") || low.contains("vibraphone") || low.contains("tine"))
        return Model_ClavierII;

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

    // Check if Gemini already chose an active classic synth (never pick shelved Model_Vektor7!)
    if (auto* rootObj = patchJson.getDynamicObject())
    {
        if (rootObj->hasProperty("synth_model"))
        {
            int c = parseAiSynthModelValue(rootObj->getProperty("synth_model"));
            if (c > 0 && c != Model_Vektor7) return c;
        }
        if (auto* params = rootObj->getProperty("params").getDynamicObject())
        {
            if (params->hasProperty("synth_model"))
            {
                int c = parseAiSynthModelValue(params->getProperty("synth_model"));
                if (c > 0 && c != Model_Vektor7) return c;
            }
        }
    }

    if (!rep.valid) return Model_LarusDefault;
    // Metallic / Inharmonic / Bell -> Clavier II (Synclavier II 24-Harmonic + FM)! Plucked Acoustic -> Larus Default (Physical)
    if (rep.inharmonicity > 0.25f || rep.soundFamily.containsIgnoreCase("Bell"))
        return Model_ClavierII;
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

void GeminiClient::enforceTextPromptGuardrails(juce::var& patchJson, const juce::String& userPrompt, bool preserveSynthModel)
{
    if (!patchJson.isObject()) return;
    auto* rootObj = patchJson.getDynamicObject();
    if (!rootObj) return;
    auto* params = rootObj->getProperty("params").getDynamicObject();
    if (!params) return;

    // Auto-route to the SINGLE BEST synthesizer unless preserveSynthModel is requested (e.g. 4x Variations!)
    int bestModel = -1;
    if (preserveSynthModel)
    {
        if (rootObj->hasProperty("synth_model"))
            bestModel = juce::jlimit(0, static_cast<int>(Model_Count) - 1, static_cast<int>(std::round(static_cast<double>(rootObj->getProperty("synth_model")))));
        else if (params->hasProperty("synth_model"))
            bestModel = juce::jlimit(0, static_cast<int>(Model_Count) - 1, static_cast<int>(std::round(static_cast<double>(params->getProperty("synth_model")))));
        if (bestModel < 0)
            bestModel = selectBestSynthModelForPrompt(userPrompt, patchJson);
        if (bestModel == Model_Vektor7)
            bestModel = Model_PhaseZ1;
    }
    else
    {
        bestModel = selectBestSynthModelForPrompt(userPrompt, patchJson);
    }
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
    // 100% Synth-Model-Aware Guardrails: NEVER corrupt dedicated hardware synth switches (sub_direct/sub_shape/flt_drive/noise_on)!
    const bool isGenericLarus = (bestModel == Model_LarusDefault);
    if (!wantsDist)
    {
        params->setProperty("fx_dist_on", 0);
        // Only clamp generic flt_drive on Larus Default; on dedicated hardware synths (1..31) flt_drive is a real calibrated circuit stage!
        if (isGenericLarus && getNum("flt_drive", 0.0) > 0.25)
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
    // Only strip noise_on on synths where noise_on is genuinely a noise generator (not Clav Brilliant tab, Slap Bright switch, VL1, D-50, M1, Fairlight, PPG, Hyper Twin Bank B)
    const bool noiseIsRealNoise = (bestModel != Model_Clav && bestModel != Model_Slap && bestModel != Model_Bratty && bestModel != Model_ModelV && bestModel != Model_VirtuosoVL1
                                && bestModel != Model_Linear50 && bestModel != Model_MeridianM1 && bestModel != Model_PageIIx
                                && bestModel != Model_Cobalt22 && bestModel != Model_HyperTwin);
    if (!wantsNoise && noiseIsRealNoise)
        params->setProperty("noise_on", 0);

    // Protect bass register cleanly - enable sub_on on synths with a real Sub/3rd Osc, and ONLY touch sub_shape/sub_oct/sub_direct on Model_LarusDefault (never clobber Aurelia BBD Chorus / Phase Z1 ALT / Colossus 902 EXP / VCS3 Osc3 LFO!)
    const bool wantsBass = low.contains("bass") || low.contains(" bas ") || low.startsWith("bas ") || low.endsWith(" bas")
                        || low.contains("808") || low.contains("sub") || low.contains("reese");
    const bool wantsSub  = low.contains("sub") || low.contains("808");
    const bool hasRealSubOsc = (bestModel == Model_LarusDefault || bestModel == Model_Aurelia106 || bestModel == Model_MonolithD
                             || bestModel == Model_Pulse101 || bestModel == Model_SubStationII || bestModel == Model_GrandM);
    if (wantsBass && !low.contains("bell") && !low.contains("pad"))
    {
        if (getNum("osca_oct", 0.0) > 0.0)
            params->setProperty("osca_oct", -1);
        if (wantsSub && hasRealSubOsc && getNum("sub_on", 0.0) < 0.5)
        {
            params->setProperty("sub_on", 1);
            if (getNum("sub_level", 0.0) < 0.25)
                params->setProperty("sub_level", 0.44);
            if (isGenericLarus)
            {
                params->setProperty("sub_shape", 0);
                params->setProperty("sub_oct", -1);
                params->setProperty("sub_direct", 1);
            }
        }
    }

    // Universal anti-silence & safe-headroom calibration across ALL 31 active synths!
    if (getNum("osca_on", 1.0) < 0.5 && getNum("oscb_on", 0.0) < 0.5
        && getNum("sub_on", 0.0) < 0.5 && getNum("noise_on", 0.0) < 0.5)
    {
        params->setProperty("osca_on", 1);
    }
    if (getNum("osca_level", 0.75) < 0.12 && getNum("oscb_level", 0.0) < 0.12 && getNum("sub_level", 0.0) < 0.12)
        params->setProperty("osca_level", 0.75);
    if (bestModel != Model_ModelV && bestModel != Model_PhaseZ1 && bestModel != Model_Clav && bestModel != Model_Slap && bestModel != Model_Bratty
        && getNum("flt_cutoff", 2000.0) < 95.0 && std::abs(getNum("mod1_amt", 0.0)) < 0.15)
    {
        params->setProperty("flt_cutoff", wantsBass ? 420.0 : 1200.0);
    }

    // AI Sequence Guarantee: when the user explicitly asked for a sequence/arp/bassline/ostinato,
    // ensure arp_on=1 AND guarantee a musical 16-step "sequence" object if Gemini omitted steps!
    if (promptRequestsSequence(userPrompt))
    {
        params->setProperty("arp_on", 1);
        if (!params->hasProperty("arp_mode"))
            params->setProperty("arp_mode", 5); // 16-Step Sequencer by default!

        bool hasValidSteps = false;
        auto seqVar = rootObj->getProperty("sequence");
        if (seqVar.isObject())
        {
            auto st = seqVar.getProperty("steps", juce::var());
            if (st.isArray() && st.size() >= 8) hasValidSteps = true;
        }
        else if (rootObj->getProperty("steps").isArray() && rootObj->getProperty("steps").size() >= 8)
        {
            hasValidSteps = true;
        }

        if (!hasValidSteps)
        {
            const bool isAcid    = low.contains("acid") || low.contains("303") || bestModel == Model_Acidline303;
            const bool isBerlin  = low.contains("berlin") || low.contains("tangerine") || low.contains("moog") || low.contains("ambient") || low.contains("cosmic");
            const bool isOutrun  = low.contains("synthwave") || low.contains("outrun") || low.contains("retrowave") || low.contains("80s") || low.contains("kavinsky");
            const bool isMelodic = low.contains("trance") || low.contains("melodic") || low.contains("dream") || low.contains("arpeggio") || low.contains("arpej");

            static constexpr bool kAcidAct[16] = { 1,0,1,1, 0,1,1,0, 1,1,0,1, 1,0,1,1 };
            static constexpr int  kAcidSem[16] = { 0,0,12,0, 0,3,0,0, 7,0,0,10, 12,0,5,3 };
            static constexpr bool kAcidAcc[16] = { 1,0,0,1, 0,0,1,0, 0,1,0,0, 1,0,0,1 };
            static constexpr bool kAcidSld[16] = { 0,0,1,0, 0,1,0,0, 0,1,0,0, 1,0,0,0 };

            static constexpr int  kBerlSem[16] = { 0,7,12,7, 3,7,10,7, 0,7,12,10, 7,5,3,-2 };
            static constexpr int  kOutrSem[16] = { 0,0,12,0, 0,0,10,0, 0,0,12,0, 7,0,10,12 };
            static constexpr int  kMeloSem[16] = { 0,3,7,12, 7,3,10,12, 0,5,7,12, 10,7,5,3 };
            static constexpr bool kTechAct[16] = { 1,0,1,1, 0,1,0,1, 1,0,1,0, 1,1,0,1 };
            static constexpr int  kTechSem[16] = { 0,0,0,3, 0,7,0,0, 0,0,10,0, 7,3,0,-2 };
            static constexpr bool kTechAcc[16] = { 1,0,0,1, 0,0,0,0, 1,0,1,0, 0,0,0,1 };

            auto* seqObj = new juce::DynamicObject();
            seqObj->setProperty("arp_mode", 5);
            seqObj->setProperty("arp_rate", 2); // 1/16
            seqObj->setProperty("arp_octaves", 1);
            seqObj->setProperty("arp_gate", isAcid ? 0.58 : (isBerlin ? 0.72 : 0.65));
            seqObj->setProperty("arp_swing", isAcid ? 0.12 : 0.06);

            juce::Array<juce::var> stepsArr;
            for (int i = 0; i < 16; ++i)
            {
                auto* so = new juce::DynamicObject();
                bool act = true, acc = (i % 4 == 0), sld = false;
                int semi = 0;
                if (isAcid)         { act = kAcidAct[i]; semi = kAcidSem[i]; acc = kAcidAcc[i]; sld = kAcidSld[i]; }
                else if (isBerlin)  { semi = kBerlSem[i]; acc = (i == 0 || i == 8 || i == 11); sld = (i == 2 || i == 10); }
                else if (isOutrun)  { semi = kOutrSem[i]; acc = (i % 4 == 0); }
                else if (isMelodic) { semi = kMeloSem[i]; acc = (i == 0 || i == 8); }
                else                { act = kTechAct[i]; semi = kTechSem[i]; acc = kTechAcc[i]; sld = (i == 2 || i == 12); }

                so->setProperty("active", act);
                so->setProperty("semi", semi);
                so->setProperty("vel", acc ? 0.95 : 0.74);
                so->setProperty("accent", acc);
                so->setProperty("slide", sld);
                stepsArr.add(juce::var(so));
            }
            seqObj->setProperty("steps", stepsArr);
            rootObj->setProperty("sequence", juce::var(seqObj));
        }
    }
    else if (bestModel != Model_Colossus55)
    {
        // Prevent accidental arp_on or hallucinated sequence bleed on normal non-sequence patches!
        params->setProperty("arp_on", 0);
        rootObj->removeProperty("sequence");
        rootObj->removeProperty("arp");
        rootObj->removeProperty("steps");
        rootObj->removeProperty("arpSteps");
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

void GeminiClient::recordRecentDesignInState(SharedState& st, const juce::var& patchJson)
{
    juce::String sig = summarizePatchSignature(patchJson);
    if (sig.isEmpty()) return;
    const juce::ScopedLock sl(st.lock);
    st.recentDesigns.push_back(sig);
    if (st.recentDesigns.size() > 6)
        st.recentDesigns.erase(st.recentDesigns.begin());
}

juce::String GeminiClient::buildAntiRepetitionHintFromState(const SharedState& st)
{
    const juce::ScopedLock sl(st.lock);
    if (st.recentDesigns.empty()) return {};
    juce::String out = "RECENTLY GENERATED IN THIS SESSION (DO NOT repeat these same names or exact engine/filter/FX cliches - innovate with a genuinely fresh synthesis approach!):\n";
    for (const auto& s : st.recentDesigns)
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

    // Ensure macroNames always exists with 4 expressive labels
    if (!root->hasProperty("macroNames") || !root->getProperty("macroNames").isArray())
    {
        juce::Array<juce::var> defNames;
        defNames.add("TONE"); defNames.add("MORPH"); defNames.add("RES"); defNames.add("SPACE");
        root->setProperty("macroNames", defNames);
    }

    // CRITICAL: Only auto-wire generic Larus Default mod1..mod8 (Velocity/Macros) when synth_model == Model_LarusDefault!
    // On dedicated hardware synths (1..31), mod1..mod8 are hardware-specific circuit pins/knobs (VCS3 Pin Matrix, Prophet Poly-Mod, Jupiter LFO, etc.)!
    const int activeSm = static_cast<int>(std::round(getNum("synth_model", 0.0)));
    if (activeSm != Model_LarusDefault)
        return;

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

AuditionCritique GeminiClient::auditionAndCritiquePatch(const juce::var& patchJson,
                                                        const juce::String& userPrompt,
                                                        const std::atomic<bool>* aliveFlag)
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

    // Offline 44.1 kHz studio-accuracy stereo audition render (~6 ms!) - heap-allocated to stay safe on ThreadPool stacks!
    // Safely destroy APVTS (which owns a juce::Timer) on the Message Thread when invoked from a worker thread!
    // Prevents TimerThread::callTimers() use-after-free & JUCE Timer::~Timer() background-thread assertion!
    struct SafeAuditionRig
    {
        std::shared_ptr<HeadlessAuditionProcessor> dummyProc;
        std::shared_ptr<juce::AudioProcessorValueTreeState> apvts;
        std::unique_ptr<LarusSynthEngine> engine;

        SafeAuditionRig()
            : dummyProc(std::make_shared<HeadlessAuditionProcessor>()),
              apvts(std::make_shared<juce::AudioProcessorValueTreeState>(*dummyProc, nullptr, "AUDITION", createParameterLayout())),
              engine(std::make_unique<LarusSynthEngine>()) {}

        ~SafeAuditionRig()
        {
            engine.reset(); // Release engine before APVTS!
            if (auto* mm = juce::MessageManager::getInstanceWithoutCreating())
            {
                if (!mm->isThisTheMessageThread())
                {
                    auto a = std::move(apvts);
                    auto p = std::move(dummyProc);
                    juce::MessageManager::callAsync([a = std::move(a), p = std::move(p)]() mutable
                    {
                        a.reset(); // ~APVTS() stops Timer safely on the Message Thread!
                        p.reset();
                    });
                    return;
                }
            }
            apvts.reset();
            dummyProc.reset();
        }
    };

    SafeAuditionRig rig;
    auto& apvts  = rig.apvts;
    auto& engine = rig.engine;
    const double sr = 44100.0;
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
    engine->ensureModelResourcesPrepared(auditionModel);
    if (auditionModel == Model_ModelV)
    {
        engine->getChimeraVocal().ensureInitialized();
        juce::String lyr = patchJson.getProperty("lyrics", "").toString().trim();
        int lg = static_cast<int>(std::round(static_cast<double>(patchJson.getProperty("lang", 0))));
        if (lyr.isNotEmpty()) engine->getChimeraVocal().setLyrics(lyr, juce::jlimit(0, 3, lg));
        if (patchJson.hasProperty("creature_idx"))
            engine->getChimeraVocal().setCreatureIndex(static_cast<int>(std::round(static_cast<double>(patchJson.getProperty("creature_idx", 0)))));
    }

    // Load optional AI 16-step sequence into audition engine so sequence patches audition accurately!
    {
        juce::var seqVar = patchJson.getProperty("sequence", juce::var());
        if (!seqVar.isObject()) seqVar = patchJson.getProperty("arp", juce::var());
        juce::var stepsVar = seqVar.isObject() ? seqVar.getProperty("steps", juce::var()) : patchJson.getProperty("steps", juce::var());
        if (seqVar.isObject() || (stepsVar.isArray() && stepsVar.size() > 0))
        {
            if (auto* p = apvts->getParameter(ParamID::arpOn)) p->setValueNotifyingHost(1.0f);
            auto setAudSeqP = [&](const char* pid, const char* key)
            {
                if (seqVar.isObject() && seqVar.hasProperty(key))
                    if (auto* p = apvts->getParameter(pid))
                        p->setValueNotifyingHost(juce::jlimit(0.0f, 1.0f, p->convertTo0to1(static_cast<float>(static_cast<double>(seqVar.getProperty(key, 0.0))))));
            };
            setAudSeqP(ParamID::arpMode, "arp_mode");
            setAudSeqP(ParamID::arpRate, "arp_rate");
            setAudSeqP(ParamID::arpGate, "arp_gate");
            setAudSeqP(ParamID::arpSwing, "arp_swing");
            if (stepsVar.isArray())
            {
                for (int i = 0; i < std::min(ArpChordEngine::kNumSteps, stepsVar.size()); ++i)
                {
                    auto sv = stepsVar[i];
                    if (!sv.isObject()) continue;
                    ArpChordEngine::Step st;
                    st.active         = static_cast<bool>(sv.getProperty("active", true));
                    st.semitoneOffset = juce::jlimit(-12, 12, static_cast<int>(sv.getProperty("semi", 0)));
                    st.velocity       = juce::jlimit(0.15f, 1.0f, static_cast<float>(static_cast<double>(sv.getProperty("vel", 0.85))));
                    st.accent         = static_cast<bool>(sv.getProperty("accent", false));
                    st.slide          = static_cast<bool>(sv.getProperty("slide", false));
                    engine->getArpEngine().setStep(i, st);
                }
            }
        }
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

    const int numBlocks = wantsPad ? 152 : 96; // 0.88s for slow-bloom pads, 0.55s for bass/lead/pluck @ 44.1 kHz
    const int noteOffBlock = wantsPluck ? 28 : (wantsPad ? 124 : 68);
    juce::AudioBuffer<float> fullBuf(2, numBlocks * blockSize);
    juce::AudioBuffer<float> blk(2, blockSize);

    double sumSq = 0.0;
    float peak = 0.0f;

    for (int b = 0; b < numBlocks; ++b)
    {
        if (aliveFlag != nullptr && !aliveFlag->load())
        {
            c.passed = true;
            return c;
        }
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

    // Evaluate objective studio acoustic flaws vs. user prompt (100% Synth-Model-Aware - never suggest Larus Default params on hardware synths!)
    const bool isDefaultModel = (auditionModel == Model_LarusDefault);
    if (peak < 0.07f || rms < 0.008f)
        c.flaws.add("Rendered sound is TOO QUIET/WEAK (peak=" + juce::String(peak, 2) + ", rms=" + juce::String(rms, 3)
                    + "). Raise oscillator levels (0.65..0.85), open filter cutoff or Filter Env depth, and ensure the main amp envelope sustains clearly!");

    if (peak > 0.97f)
        c.flaws.add("Rendered sound is CLIPPING (peak=" + juce::String(peak, 2) + "). Reduce oscillator/drive/master gain slightly so peak stays cleanly under 0.92!");

    if (wantsBass && !wantsPad && rep.valid && rep.subBassRatio < 0.20f)
        c.flaws.add("Bass sound lacks sub-bass weight (only " + juce::String(static_cast<int>(rep.subBassRatio * 100.0f))
                    + "% energy in 20-180 Hz). Lower osca_oct to -1 and strengthen low-end weight using THIS synth's real bass/sub controls"
                    + (isDefaultModel ? " (sub_on=1, sub_shape=0, sub_oct=-1, sub_direct=1, sub_level=0.48)." : " (avoid high-passing below 180 Hz)."));

    if (wantsBright && !wantsDark && rep.valid && rep.estimatedCutoffHz < 520.0f && (rep.highMidRatio + rep.airRatio) < 0.12f)
        c.flaws.add("Bright/modern sound rendered TOO MUFFLED (measured rolloff ~" + juce::String(static_cast<int>(rep.estimatedCutoffHz))
                    + " Hz). Open filter cutoff higher, increase filter/timbre envelope depth, or add brighter waveforms/harmonics!");

    if (wantsDark && !wantsBright && rep.valid && rep.estimatedCutoffHz > 7800.0f)
        c.flaws.add("Warm/dark sound rendered TOO BRIGHT/HARSH (measured cutoff ~" + juce::String(static_cast<int>(rep.estimatedCutoffHz))
                    + " Hz). Lower filter cutoff to 450..2400 Hz for creamy analog warmth!");

    if (wantsWide && rep.valid && rep.stereoWidth < 0.12f)
        c.flaws.add("Wide/lush sound rendered TOO NARROW/MONO (stereoWidth=" + juce::String(rep.stereoWidth, 2)
                    + "). Widen stereo image using THIS synth's native stereo/pan/chorus/ensemble or studio Hall Reverb!");

    if (wantsPluck && rep.valid && (rep.attackSec > 0.045f || rep.sustainLevel > 0.58f))
        c.flaws.add("Pluck/percussive sound rendered TOO SLUGGISH/SUSTAINED (attack=" + juce::String(static_cast<int>(rep.attackSec * 1000.0f))
                    + "ms, sustain=" + juce::String(static_cast<int>(rep.sustainLevel * 100.0f))
                    + "%). Set fast attack (0.002..0.005s), low sustain (0.0..0.18), and snappy filter/timbre decay!");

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
        const juce::ScopedLock sl(state->lock);
        keyCopy = state->apiKey;
        preferred = state->selectedModel;
        modelsCopy = state->models;
    }

    if (keyCopy.isEmpty())
    {
        GeminiGenerateResult r;
        r.success = false;
        r.errorMessage = "Please enter your Gemini API key first.";
        juce::MessageManager::callAsync([onComplete, r]() { onComplete(r); });
        return;
    }

    auto st = state;
    threadPool.addJob([st, keyCopy, preferred, modelsCopy, userPrompt, currentStateJsonOrEmpty,
                       onStatusUpdate = std::move(onStatusUpdate),
                       onComplete = std::move(onComplete)]() mutable
    {
        if (!st->alive.load()) return;

        // If models haven't been fetched yet, fetch them automatically first!
        if (modelsCopy.empty())
        {
            juce::MessageManager::callAsync([onStatusUpdate]()
            {
                if (onStatusUpdate) onStatusUpdate("Fetching latest Gemini models...");
            });
            auto mResp = httpRequest("GET", "generativelanguage.googleapis.com",
                                     "/v1beta/models?pageSize=100", keyCopy, {}, 12000, st);
            if (!st->alive.load()) return;
            if (mResp.statusCode == 200)
            {
                modelsCopy = parseAndRankModels(mResp.body);
                if (!modelsCopy.empty())
                {
                    if (preferred.isEmpty() || isExcludedModelId(preferred.toLowerCase()))
                        preferred = pickDefaultFlashLiteModel(modelsCopy);
                    const juce::ScopedLock sl(st->lock);
                    st->models = modelsCopy;
                    st->selectedModel = preferred;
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
            const juce::ScopedLock sl(st->lock);
            creativeTicket = ++st->designCounter;
        }
        juce::String antiRep = (!isEvolve && !isSpecialSchema) ? buildAntiRepetitionHintFromState(*st) : juce::String();
        juce::String fullPrompt;

        // Determine the SINGLE BEST target synthesizer BEFORE building the prompt so Gemini gets
        // a 10x cleaner, laser-focused per-synth manual guide + 2 calibrated real few-shot presets!
        int targetModel = Model_LarusDefault;
        if (isEvolve)
        {
            juce::var curState = juce::JSON::parse(currentStateJsonOrEmpty);
            if (curState.isObject())
            {
                if (auto* pObj = curState.getProperty("params", juce::var()).getDynamicObject())
                    if (pObj->hasProperty("synth_model"))
                        targetModel = juce::jlimit(0, static_cast<int>(Model_Count) - 1,
                                                   static_cast<int>(std::round(static_cast<double>(pObj->getProperty("synth_model")))));
            }
        }
        else if (!isSpecialSchema)
        {
            targetModel = selectBestSynthModelForPrompt(userPrompt, juce::var());
        }
        if (targetModel == Model_Vektor7) targetModel = Model_PhaseZ1;

        const bool isArpOnlySchema = isSpecialSchema && userPrompt.contains("\"arp_mode\"");
        const juce::String focusedSysPrompt = isArpOnlySchema
            ? juce::String("You are Larus AI Sequencer Designer. Return ONLY strict valid RFC-8259 JSON (NO comments, NO markdown fences, NO extra text) matching the exact arpeggiator/sequencer schema requested by the user.")
            : (isSpecialSchema ? buildSystemPrompt() : buildFocusedSystemPrompt(targetModel, isEvolve));

        if (isEvolve)
        {
            const juce::String evolveSeqHint = promptRequestsSequence(userPrompt)
                ? "SEQUENCE REQUEST DETECTED: Also set params.arp_on=1, params.arp_mode=5, and include a musical root \"sequence\" object with 16 \"steps\" ({active, semi -12..12, vel 0.3..1.0, accent, slide})!\n"
                : "";
            fullPrompt = "EVOLVE / REFINE MODE: Modify the user's current " + juce::String(getSynthModelProfile(targetModel).name) + " patch according to their request.\n"
                         "Return JSON with 'soundDesignPlan', 'synth_model': " + juce::String(targetModel) + ", 'name', 'description', optional 'macroNames', and 'params' containing ONLY the parameters you want to add or change (all other parameters are preserved automatically; set any FX module's '_on': 0 if you want to turn it off!).\n"
                         + evolveSeqHint
                         + "USER REQUEST: " + userPrompt + "\n\nCURRENT ACTIVE PATCH JSON:\n" + currentStateJsonOrEmpty;
        }
        else if (isSpecialSchema)
        {
            fullPrompt = userPrompt;
        }
        else
        {
            static const char* kCreativeAngles[6] = {
                "Focus on contrasting multi-oscillator / partial layering with expressive filter & harmonic sculpture.",
                "Focus on tactile transient & envelope expression (snappy filter/timbre contour, velocity dynamics, and musical stereo space).",
                "Focus on rich harmonic color (authentic hardware waveshaping, ring mod, cross-FM, or wavetable movement).",
                "Focus on organic analog hardware warmth (subtle vintage_drift, authentic filter saturation, BBD chorus or studio hall).",
                "Focus on evolving stereo movement (musical LFO/pan/cross-fade animation and dynamic spectral contrast).",
                "Focus on record-ready studio polish (clean headroom, purposeful FX only where needed, and expressive performance macros)."
            };
            const char* angle = kCreativeAngles[creativeTicket % 6];
            const bool wantsSeq = promptRequestsSequence(userPrompt);
            const juce::String seqDirective = wantsSeq
                ? "3. SEQUENCE REQUEST DETECTED: The user asked for a sequence/arpeggio! You MUST set params.arp_on=1, params.arp_mode=5 (16-Step Sequencer, or 0..3 for arpeggio), AND include a musical root \"sequence\" object with \"arp_mode\", \"arp_rate\" (2=1/16), \"arp_gate\", \"arp_swing\", and 16 \"steps\" objects ({active, semi -12..12, vel 0.3..1.0, accent, slide}) crafted specifically for this genre and groove!\n4. Return ONLY valid Larus JSON."
                : "3. Return ONLY valid Larus JSON.";

            fullPrompt = "USER SOUND DESIGN REQUEST (any language): " + userPrompt + "\n\n"
                         + antiRep
                         + "DESIGN DIRECTION #" + juce::String(creativeTicket) + ": " + angle + "\n"
                         "INSTRUCTIONS:\n"
                         "1. Architect a genuinely ORIGINAL, RECORD-READY patch specifically for " + juce::String(getSynthModelProfile(targetModel).name) + " (synth_model=" + juce::String(targetModel) + ") using its exact hardware parameters from the manual specification above.\n"
                         "2. Write a sharp 'soundDesignPlan' FIRST, then output EVERY active oscillator, filter, envelope, modulation, macroNames, and curated FX parameter in exact physical units.\n"
                         + seqDirective;
        }

        auto* sysPart = new juce::DynamicObject();
        sysPart->setProperty("text", focusedSysPrompt);
        juce::Array<juce::var> sysParts;
        sysParts.add(juce::var(sysPart));
        auto* sysInst = new juce::DynamicObject();
        sysInst->setProperty("parts", sysParts);
        // CRITICAL: Retain sysInst in a juce::var BEFORE the retry loop so attempt 0 does not delete it before attempt 1!
        const juce::var sysInstVar(sysInst);

        auto* userPart = new juce::DynamicObject();
        userPart->setProperty("text", fullPrompt);
        juce::Array<juce::var> userParts;
        userParts.add(juce::var(userPart));
        auto* contentObj = new juce::DynamicObject();
        contentObj->setProperty("role", "user");
        contentObj->setProperty("parts", userParts);
        juce::Array<juce::var> contentsArr;
        contentsArr.add(juce::var(contentObj));

        GeminiGenerateResult finalRes;
        finalRes.initialModel = fallbackQueue.empty() ? preferred : fallbackQueue[0];
        juce::StringArray historyLines;

        for (int attempt = 0; attempt < maxAttempts; ++attempt)
        {
            if (!st->alive.load()) return;

            const juce::String& modelId = fallbackQueue[static_cast<size_t>(attempt)];
            juce::String statusMsg = (attempt == 0)
                ? ("AI Designing on " + juce::String(getSynthModelProfile(targetModel).name) + " (" + modelId + ")...")
                : ("Fallback model -> " + modelId + "...");

            juce::MessageManager::callAsync([onStatusUpdate, statusMsg]()
            {
                if (onStatusUpdate) onStatusUpdate(statusMsg);
            });

            const double reqTemp = isEvolve ? 0.38 : (isSpecialSchema ? 0.84 : 0.68);
            const double reqTopP = isEvolve ? 0.90 : 0.94;
            bool usedThinking = true;
            juce::String payloadStr = buildGenerateRequestJson(sysInstVar, contentsArr, modelId, reqTemp, reqTopP, true);

            juce::String endpoint = "/v1beta/models/" + modelId + ":generateContent";
            auto resp = httpRequest("POST", "generativelanguage.googleapis.com",
                                    endpoint, keyCopy, payloadStr, 30000, st);

            if (!st->alive.load()) return;

            // Self-healing HTTP 400 retry: if a model rejects thinkingConfig, immediately retry cleanly WITHOUT thinkingConfig!
            if (resp.statusCode == 400)
            {
                const juce::String errLow = resp.body.toLowerCase();
                const bool isAuthErr = errLow.contains("api_key_invalid") || errLow.contains("api key not valid") || errLow.contains("invalid api key");
                if (!isAuthErr)
                {
                    usedThinking = false;
                    juce::String plainPayload = buildGenerateRequestJson(sysInstVar, contentsArr, modelId, reqTemp, reqTopP, false);
                    auto retryResp = httpRequest("POST", "generativelanguage.googleapis.com",
                                                 endpoint, keyCopy, plainPayload, 30000, st);
                    if (!st->alive.load()) return;
                    if (retryResp.statusCode == 200)
                        resp = retryResp;
                }
            }

            if (resp.statusCode == 200)
            {
                juce::String generatedText = extractTextFromGeminiResponse(resp.body);
                juce::String cleanJson = extractJsonFromText(generatedText);
                juce::var parsedPatch = juce::JSON::parse(cleanJson);
                if (parsedPatch.isObject())
                {
                    if (!isEvolve && !isSpecialSchema)
                    {
                        enforceTextPromptGuardrails(parsedPatch, userPrompt);
                        enhanceProfessionalPatchQuality(parsedPatch, userPrompt);

                        // CLOSED-LOOP ACOUSTIC AUDITION & SELF-CRITIQUE (44.1 kHz stereo render + FFT check!)
                        auto crit1 = auditionAndCritiquePatch(parsedPatch, userPrompt, &st->alive);
                        if (!crit1.passed && st->alive.load())
                        {
                            juce::String refStatus = "Acoustic Audition caught flaw -> AI Mastering Pass 2 (" + modelId + ")...";
                            juce::MessageManager::callAsync([onStatusUpdate, refStatus]()
                            {
                                if (onStatusUpdate) onStatusUpdate(refStatus);
                            });

                            juce::String refineUserText =
                                "CLOSED-LOOP AUDIO SELF-CRITIQUE (PASS 2 REFINEMENT):\n"
                                "Original User Request: " + userPrompt + "\n\n"
                                "I rendered your Pass 1 patch inside Larus (" + juce::String(getSynthModelProfile(targetModel).name) + ") at 44.1 kHz and measured its REAL stereo audio:\n"
                                "Measured Audio: " + crit1.summary + "\n"
                                "DETECTED ACOUSTIC FLAWS TO FIX:\n- " + crit1.flaws.joinIntoString("\n- ") + "\n\n"
                                "YOUR PASS 1 JSON:\n" + juce::JSON::toString(parsedPatch, false) + "\n\n"
                                "Return a COMPLETE, UPGRADED Larus JSON patch for " + juce::String(getSynthModelProfile(targetModel).name) + " that fixes EVERY detected flaw above while keeping your creative vision bold, lush, and studio-ready!";

                            auto* rUsrPart = new juce::DynamicObject(); rUsrPart->setProperty("text", refineUserText);
                            juce::Array<juce::var> rUsrParts; rUsrParts.add(juce::var(rUsrPart));
                            auto* rContent = new juce::DynamicObject(); rContent->setProperty("role", "user"); rContent->setProperty("parts", rUsrParts);
                            juce::Array<juce::var> rContents; rContents.add(juce::var(rContent));

                            juce::String rPayload = buildGenerateRequestJson(sysInstVar, rContents, modelId, 0.40, 0.90, usedThinking);

                            auto resp2 = httpRequest("POST", "generativelanguage.googleapis.com",
                                                     endpoint, keyCopy, rPayload, 25000, st);
                            if (!st->alive.load()) return;
                            if (resp2.statusCode == 200)
                            {
                                juce::String text2 = extractTextFromGeminiResponse(resp2.body);
                                juce::var patch2 = juce::JSON::parse(extractJsonFromText(text2));
                                if (patch2.isObject())
                                {
                                    enforceTextPromptGuardrails(patch2, userPrompt);
                                    enhanceProfessionalPatchQuality(patch2, userPrompt);
                                    auto crit2 = auditionAndCritiquePatch(patch2, userPrompt, &st->alive);
                                    if (crit2.flaws.size() <= crit1.flaws.size() && crit2.peak > 0.07f && crit2.peak < 0.98f)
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
                        recordRecentDesignInState(*st, parsedPatch);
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
                        const juce::ScopedLock sl(st->lock);
                        st->selectedModel = modelId;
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
                juce::String apiDetail = extractApiErrorMessage(resp.body);
                juce::String reason = resp.networkError.isNotEmpty()
                    ? resp.networkError
                    : ("HTTP " + juce::String(resp.statusCode) + (apiDetail.isNotEmpty() ? (": " + apiDetail) : ""));
                historyLines.add(modelId + " (" + reason + ")");

                if (isOverloadOrFallbackError(resp.statusCode, resp.body, resp.networkError)
                    && attempt + 1 < maxAttempts)
                {
                    const juce::String& nextModel = fallbackQueue[static_cast<size_t>(attempt + 1)];
                    juce::String fbMsg = modelId + " unavailable (HTTP " + juce::String(resp.statusCode) + ") -> trying fallback " + nextModel + "...";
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
                    const juce::String lowBody = resp.body.toLowerCase();
                    if (resp.statusCode == 401 || resp.statusCode == 403
                        || lowBody.contains("api_key_invalid") || lowBody.contains("api key not valid"))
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
        if (id.isNotEmpty() && !isExcludedModelId(id.toLowerCase())
            && std::find(order.begin(), order.end(), id) == order.end())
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
        order.push_back("gemini-helium");
        order.push_back("gemini-4-neon");
        order.push_back("gemini-3.5-flash-lite");
        order.push_back("gemini-3.1-flash-lite");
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

    // Respect the incoming patch's synth_model: only write Larus-Default-specific switches (osca_engine, sub_on,
    // sub_shape, sub_direct, flt_mode, customHarmonics) when the incoming patch targets Model_LarusDefault (or unset)!
    int incomingModel = Model_LarusDefault;
    if (rootObj->hasProperty("synth_model"))
        incomingModel = static_cast<int>(std::round(static_cast<double>(rootObj->getProperty("synth_model"))));
    else if (params->hasProperty("synth_model"))
        incomingModel = static_cast<int>(std::round(getNum("synth_model", 0.0)));
    const bool isDefaultModel = (incomingModel == Model_LarusDefault);

    // 1. BASS / SUB-BASS GUARDRAIL (Impossible to turn a bass into a high bell!)
    if (rep.isBass())
    {
        if (isDefaultModel)
        {
            int engA = static_cast<int>(std::round(getNum("osca_engine", 0.0)));
            // If AI hallucinated FM Bell or Physical Pluck for a clearly harmonic bass, switch to Analog VA!
            if ((engA == Engine_FM || engA == Engine_Physical) && rep.inharmonicity < 0.28f)
            {
                params->setProperty("osca_engine", static_cast<int>(Engine_Analog));
                params->setProperty("osca_wt_pos", rep.oddEvenRatio > 2.0f ? 0.92 : (rep.fundamentalDominance > 0.78f ? 0.08 : 0.66));
            }
        }

        int octA = static_cast<int>(std::round(getNum("osca_oct", 0.0)));
        if (octA > 0)
            params->setProperty("osca_oct", rep.fundamentalHz < 95.0f ? -1 : 0);

        int octB = static_cast<int>(std::round(getNum("oscb_oct", 0.0)));
        if (octB > 1)
            params->setProperty("oscb_oct", 0);

        // Ensure real sub weight ONLY on Larus Default (hardware synths repurpose sub_on / sub_shape / sub_direct!)
        if (isDefaultModel && rep.subBassRatio > 0.26f)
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
            if (isDefaultModel)
            {
                params->setProperty("flt_on", 1);
                params->setProperty("flt_mode", 1); // LP 24dB warm bass filter
            }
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

    // 4. Inject real FFT-extracted 16 harmonics into customHarmonicsAStart/End if missing (Larus Default wavetable)!
    if (isDefaultModel && !rep.harmonicsAttack.empty() && !rep.harmonicsBody.empty()
        && !rootObj->hasProperty("customHarmonicsAStart"))
    {
        juce::Array<juce::var> hStart, hEnd;
        for (float v : rep.harmonicsAttack) hStart.add(static_cast<double>(v));
        for (float v : rep.harmonicsBody)   hEnd.add(static_cast<double>(v));
        rootObj->setProperty("customHarmonicsAStart", hStart);
        rootObj->setProperty("customHarmonicsAEnd",   hEnd);
    }

    // 5. Auto-select best matching synth model if the incoming patch didn't already target a specific hardware synth!
    if (isDefaultModel)
    {
        const int bestAudioModel = selectBestSynthModelForAudio(rep, {}, patchJson);
        rootObj->setProperty("synth_model", bestAudioModel);
        params->setProperty("synth_model", bestAudioModel);
    }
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

    auto st = state;
    threadPool.addJob([st, keyCopy, preferred, modelsCopy, audioFile, extraHint,
                       onStatusUpdate = std::move(onStatusUpdate),
                       onComplete = std::move(onComplete)]() mutable
    {
        if (!st->alive.load()) return;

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

        // Build multimodal audio + exact DSP fingerprint JSON payload with focused per-synth system prompt!
        const int audioTargetModel = selectBestSynthModelForAudio(dspReport, extraHint, dspBasePatch);
        auto* sysPart = new juce::DynamicObject();
        sysPart->setProperty("text", buildFocusedSystemPrompt(audioTargetModel, false));
        juce::Array<juce::var> sysParts; sysParts.add(juce::var(sysPart));
        auto* sysInst = new juce::DynamicObject(); sysInst->setProperty("parts", sysParts);
        // CRITICAL: Retain sysInst in a juce::var BEFORE the retry loop so attempt 0 does not delete it before attempt 1!
        const juce::var sysInstVar(sysInst);

        auto* inlineData = new juce::DynamicObject();
        inlineData->setProperty("mime_type", mime);
        inlineData->setProperty("data", b64);
        auto* audioPart = new juce::DynamicObject();
        audioPart->setProperty("inline_data", juce::var(inlineData));

        juce::String promptText = (audioTargetModel == Model_LarusDefault)
            ? ("TASK: Refine our mathematically pre-fitted Larus synth patch so it matches this reference audio clip as closely as humanly possible!\n"
               "We already analyzed the waveform in C++ DSP and pre-fitted the exact pitch octave, ADSR envelope, filter cutoff, 16-harmonic wavetable, and stereo width into DSP_BASE_PATCH below.\n"
               "Listen carefully to the audio clip, keep the measured acoustic truth intact, and refine the musical details (layering Osc B, subtle warp/resonance/analog drift, chorus/VHS/delay/reverb, macroNames, and accurate name/description):\n\n")
            : ("TASK: Design an authentic patch for " + juce::String(getSynthModelProfile(audioTargetModel).name)
               + " (synth_model=" + juce::String(audioTargetModel) + ") that matches this reference audio clip as closely as humanly possible!\n"
               "Use ONLY the hardware parameters for this synth from your system instructions, honoring the measured acoustic report below:\n\n");
        if (dspReport.valid)
        {
            promptText += dspReport.toPromptReport() + "\n";
            if (audioTargetModel == Model_LarusDefault)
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

        GeminiGenerateResult finalRes;
        finalRes.initialModel = fallbackQueue.empty() ? preferred : fallbackQueue[0];
        juce::StringArray historyLines;

        for (int attempt = 0; attempt < maxAttempts; ++attempt)
        {
            if (!st->alive.load()) return;
            const juce::String& modelId = fallbackQueue[static_cast<size_t>(attempt)];
            juce::String statusMsg = (attempt == 0)
                ? ((dspReport.valid ? ("DSP: " + dspReport.soundFamily + " (" + dspReport.noteName + ") -> ") : "") + juce::String("Gemini Flash (") + modelId + ")...")
                : ("Audio fallback -> " + modelId + "...");
            juce::MessageManager::callAsync([onStatusUpdate, statusMsg]() { if (onStatusUpdate) onStatusUpdate(statusMsg); });

            juce::String payloadStr = buildGenerateRequestJson(sysInstVar, contentsArr, modelId, 0.20, 0.90, true);
            juce::String endpoint = "/v1beta/models/" + modelId + ":generateContent";

            auto resp = httpRequest("POST", "generativelanguage.googleapis.com",
                                    endpoint, keyCopy, payloadStr, 35000, st);
            if (!st->alive.load()) return;

            if (resp.statusCode == 400)
            {
                const juce::String errLow = resp.body.toLowerCase();
                if (!errLow.contains("api_key_invalid") && !errLow.contains("api key not valid"))
                {
                    juce::String plainPayload = buildGenerateRequestJson(sysInstVar, contentsArr, modelId, 0.20, 0.90, false);
                    auto retryResp = httpRequest("POST", "generativelanguage.googleapis.com",
                                                 endpoint, keyCopy, plainPayload, 35000, st);
                    if (!st->alive.load()) return;
                    if (retryResp.statusCode == 200)
                        resp = retryResp;
                }
            }

            if (resp.statusCode == 200)
            {
                juce::String generatedText = extractTextFromGeminiResponse(resp.body);
                juce::var parsedPatch = juce::JSON::parse(extractJsonFromText(generatedText));
                if (parsedPatch.isObject())
                {
                    // STEP 3: Merge DSP_BASE_PATCH ONLY for Model_LarusDefault (hardware synths repurpose sub_on/sub_direct/flt_mode!)
                    juce::var merged = (audioTargetModel == Model_LarusDefault && dspBasePatch.isObject())
                                     ? mergePatchOverlay(dspBasePatch, parsedPatch) : parsedPatch;
                    if (audioTargetModel != Model_LarusDefault)
                    {
                        if (auto* mo = merged.getDynamicObject())
                        {
                            mo->setProperty("synth_model", audioTargetModel);
                            if (auto* mp = mo->getProperty("params").getDynamicObject())
                                mp->setProperty("synth_model", audioTargetModel);
                        }
                    }
                    enforceAcousticGuardrails(merged, dspReport);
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
                juce::String apiDetail = extractApiErrorMessage(resp.body);
                juce::String reason = resp.networkError.isNotEmpty()
                    ? resp.networkError
                    : ("HTTP " + juce::String(resp.statusCode) + (apiDetail.isNotEmpty() ? (": " + apiDetail) : ""));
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
        "Each variation MUST use a DIFFERENT Larus Lab synthesizer ('synth_model': 0..40, never shelved 13!) AND contrasting synthesis architecture:\n"
        "- Variation 1: Classic Vintage Analog Hardware (choose best classic synth: e.g. Nordic Lead [32], Putney VCS3 [30], Colossus 55 [20], Monolith D [6], Oracle V [1], Aurelia 106 [4], Hexa 6 [15], Helios 8 [2], Solstice 80 [3], Nomad II [12], Acidline 303 [9], Viper 20 [8])\n"
        "- Variation 2: Digital FM / Multi-Machine / Wavemorph / Hybrid Wavetable / PCM (choose OpBox II [38], Leviathan 8 [37], Velotron D4 [34], Phase Z1 [22], Cobalt 2.2 [21], Clavier II [14], Page IIx [16], Linear 50 [17], Meridian M1 [18], OR Larus Default [0]; NEVER use shelved synth_model 13!)\n"
        "- Variation 3: Modern Flagship Analog / Matrix Modular / Binaural / Percussive (choose Matrix II [35], Subharmonix [33], Sub Station II [29], Brute 12 [27], Grand M [26], Titan X8 [25], Hyper Twin [23], Model V Vocal [11], or Larus Default Granular + FDN Hall + Shimmer)\n"
        "- Variation 4: Physical Modeling / Brass & Woodwind / Experimental / Microtonal / Tape (choose Bratty [40], Lowline [39], Cosmograph [36], Chroma Plane [31], Magne OM-1 [28], Clav [24], Virtuoso VL1 [19], Patchwerk 2600 [7], or Larus Default Physical Pluck)\n"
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
        "Field values: arp_mode (0=Up, 1=Down, 2=UpDown, 3=Random, 4=Chord, 5=StepSeq), "
        "arp_rate (0=1/4, 1=1/8, 2=1/16, 3=1/8T, 4=1/16T, 5=1/32), arp_octaves (1..4), arp_gate (0.1..0.95), arp_swing (0..0.4).\n"
        "steps MUST be an array of exactly 16 objects, each with {\"active\": true/false, \"semi\": -12..12, \"vel\": 0.3..1.0, \"accent\": true/false, \"slide\": true/false}.\n"
        "Return ONLY strict valid JSON (no comments, no synth oscillator params) matching this exact structure:\n"
        "{\n"
        "  \"name\": \"Pattern name\",\n"
        "  \"arp_mode\": 5,\n"
        "  \"arp_rate\": 2,\n"
        "  \"arp_octaves\": 2,\n"
        "  \"arp_gate\": 0.65,\n"
        "  \"arp_swing\": 0.08,\n"
        "  \"steps\": [ {\"active\": true, \"semi\": 0, \"vel\": 0.9, \"accent\": true, \"slide\": false} ]\n"
        "}";
    generateSynthPatchAsync(prompt, {}, std::move(onStatusUpdate), std::move(onComplete));
}

} // namespace larus
