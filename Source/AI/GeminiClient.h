#pragma once
#include <juce_core/juce_core.h>
#include <juce_events/juce_events.h>
#include "../DSP/AudioAnalyzer.h"
#include <vector>
#include <functional>
#include <atomic>
#include <memory>

namespace larus
{

struct GeminiModelInfo
{
    juce::String id;            // e.g. "gemini-3.1-flash-lite"
    juce::String displayName;   // e.g. "Gemini 3.1 Flash-Lite"
    int majorVer = 0;
    int minorVer = 0;
    int patchVer = 0;
    int tier = 3;               // 0=flash-lite, 1=flash, 2=pro, 3=other
    bool isPreview = false;
    bool isExperimental = false;
    bool isLatestAlias = false;
};

struct GeminiGenerateResult
{
    bool success = false;
    juce::String usedModel;
    juce::String initialModel;
    bool didFallback = false;
    juce::String fallbackHistory;
    juce::String errorMessage;
    juce::var parsedJson;
    juce::String rawText;
};

struct HttpResponse
{
    int statusCode = 0;
    juce::String body;
    juce::String networkError;
};

struct AuditionCritique
{
    bool passed = true;
    float peak = 0.0f;
    float rms = 0.0f;
    float cutoffHz = 2000.0f;
    float subBassRatio = 0.0f;
    float stereoWidth = 0.0f;
    float attackSec = 0.01f;
    float sustainLevel = 0.5f;
    juce::String summary;
    juce::StringArray flaws;
};

class GeminiClient
{
public:
    GeminiClient();
    ~GeminiClient();

    void setApiKey(const juce::String& key);
    juce::String getApiKey() const;

    void setSelectedModel(const juce::String& modelId);
    juce::String getSelectedModel() const;

    std::vector<GeminiModelInfo> getAvailableModels() const;

    // Persist/load API key in %APPDATA%/Larus/config.json
    void saveConfig() const;
    void loadConfig();

    // Async: Fetch latest models from Gemini API and auto-select newest flash-lite
    void fetchModelsAsync(std::function<void(bool success,
                                             const std::vector<GeminiModelInfo>& models,
                                             const juce::String& defaultModel,
                                             const juce::String& statusMsg)> callback);

    // Async: Generate or refine a Larus synth patch with automatic heavy-load fallback
    void generateSynthPatchAsync(const juce::String& userPrompt,
                                 const juce::String& currentStateJsonOrEmpty,
                                 std::function<void(const juce::String& liveStatus)> onStatusUpdate,
                                 std::function<void(const GeminiGenerateResult& result)> onComplete);

    // Async: Audio-to-Synth! Upload WAV/MP3/OGG/FLAC clip -> Gemini multimodal analysis -> Larus synth patch
    void analyzeAudioToPatchAsync(const juce::File& audioFile,
                                  const juce::String& extraHint,
                                  std::function<void(const juce::String& liveStatus)> onStatusUpdate,
                                  std::function<void(const GeminiGenerateResult& result)> onComplete);

    // Async: Generate 4 distinct creative variations of a prompt in one call
    void generateVariationsAsync(const juce::String& userPrompt,
                                 std::function<void(const juce::String& liveStatus)> onStatusUpdate,
                                 std::function<void(const GeminiGenerateResult& result)> onComplete);

    // Async: Generate a 16-step Synthwave/Arp sequence pattern from natural language
    void generateArpPatternAsync(const juce::String& userPrompt,
                                 std::function<void(const juce::String& liveStatus)> onStatusUpdate,
                                 std::function<void(const GeminiGenerateResult& result)> onComplete);

    // Pure helpers (exposed for unit testing)
    static std::vector<GeminiModelInfo> parseAndRankModels(const juce::String& jsonResponse);
    static juce::String pickDefaultFlashLiteModel(const std::vector<GeminiModelInfo>& rankedModels);
    static std::vector<juce::String> buildFallbackOrder(const std::vector<GeminiModelInfo>& rankedModels,
                                                        const juce::String& preferredModel);
    // Audio-to-Synth prioritizes full Flash -> Pro -> Flash-Lite (much stronger native audio perception!)
    static std::vector<juce::String> buildAudioFallbackOrder(const std::vector<GeminiModelInfo>& rankedModels,
                                                             const juce::String& preferredModel);
    // Enforces measured acoustic ground truth on AI JSON (prevents Bass -> Bell hallucinations!)
    static void enforceAcousticGuardrails(juce::var& patchJson, const AudioAnalysisReport& report);
    // RAG-Synth Bilingual (TR/EN) Studio Template Matcher, Smart Synth-Model Auto-Router & Text-Prompt Guardrails!
    static int matchBestFactoryPreset(const juce::String& userPrompt);
    static bool promptRequestsSequence(const juce::String& userPrompt);
    static int selectBestSynthModelForPrompt(const juce::String& userPrompt, const juce::var& patchJson);
    static int selectBestSynthModelForAudio(const AudioAnalysisReport& report, const juce::String& extraHint, const juce::var& patchJson);
    static juce::var mergePatchOverlay(const juce::var& basePatch, const juce::var& aiOverlay);
    static void enforceTextPromptGuardrails(juce::var& patchJson, const juce::String& userPrompt, bool preserveSynthModel = false);
    static void enhanceProfessionalPatchQuality(juce::var& patchJson, const juce::String& userPrompt);
    static AuditionCritique auditionAndCritiquePatch(const juce::var& patchJson,
                                                     const juce::String& userPrompt,
                                                     const std::atomic<bool>* aliveFlag = nullptr);
    static juce::String summarizePatchSignature(const juce::var& patchJson);
    static bool isExcludedModelId(const juce::String& lowerId);
    static juce::var buildGenerationConfig(const juce::String& modelId,
                                           double temperature,
                                           double topP,
                                           bool includeThinking = true);
    static juce::String buildGenerateRequestJson(const juce::var& sysInstVar,
                                                 const juce::Array<juce::var>& contentsArr,
                                                 const juce::String& modelId,
                                                 double temperature,
                                                 double topP,
                                                 bool includeThinking = true);
    static juce::String extractApiErrorMessage(const juce::String& responseBody);
    static bool isOverloadOrFallbackError(int httpStatus, const juce::String& responseBody, const juce::String& networkError);
    static juce::String extractJsonFromText(const juce::String& text);
    static juce::String extractTextFromGeminiResponse(const juce::String& responseBody);
    static juce::String buildSystemPrompt();
    static juce::String buildFocusedSystemPrompt(int targetModel, bool isEvolve = false);

private:
    struct SharedState
    {
        mutable juce::CriticalSection lock;
        juce::String apiKey;
        juce::String selectedModel;
        std::vector<GeminiModelInfo> models;
        std::vector<juce::String> recentDesigns;
        uint32_t designCounter = 0;
        std::atomic<bool> alive { true };
#if JUCE_WINDOWS
        std::vector<void*> activeHttpHandles; // In-flight HINTERNET request handles cancelled in ~GeminiClient()
#endif
    };

    static HttpResponse httpRequest(const juce::String& method,
                                    const juce::String& host,
                                    const juce::String& path,
                                    const juce::String& apiKey,
                                    const juce::String& jsonBody,
                                    int timeoutMs,
                                    const std::shared_ptr<SharedState>& cancelState = nullptr);

    static juce::File getConfigFile();
    static void saveConfigValues(const juce::String& key, const juce::String& modelId);
    static void recordRecentDesignInState(SharedState& st, const juce::var& patchJson);
    static juce::String buildAntiRepetitionHintFromState(const SharedState& st);

    std::shared_ptr<SharedState> state = std::make_shared<SharedState>();
    juce::ThreadPool threadPool { 2 };
};

} // namespace larus
