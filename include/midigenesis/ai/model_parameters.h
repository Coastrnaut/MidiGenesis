#pragma once
// Automatic provider parameters (MG-588). Pure C++20 in the composition core: no Qt, no network, no I/O. One derivation
// for Claude and for detected local models (MG-589): the context window, the model's output ceiling, the per-request
// output cap, the reasoning effort, structured output and tool use are taken from model metadata (Claude: the official
// Models API fields max_input_tokens, max_tokens and capabilities, register S1030/S1032; local: the context length and
// flags the local server reports), else from a documented capability table per Claude model family (S1032, S1033),
// else from conservative defaults. Budget defaults are modest and editable. Every derived value carries its source, and
// every value can be overridden (persisted as overrides, never as a secret). Nothing here contacts a provider.
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/ai/budget.h"
#include "midigenesis/ai/claude_connect.h"
#include "midigenesis/ai/provider.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"

namespace mg::ai {

enum class ParameterSource { ModelsApi, LocalServer, CapabilityTable, Default, Override };
std::string parameterSourceName(ParameterSource s);   // models_api | local_server | capability_table | default | override
std::string parameterSourceLabel(ParameterSource s);  // human: "from the Claude model list", ...

template <class T>
struct DerivedValue {
    T value{};
    ParameterSource source = ParameterSource::Default;
    std::string note;  // why (e.g. "Claude models overview, capability table, family Claude Opus 4.5")
};

// What is known about one model. 0 / nullopt / empty = unknown.
struct ModelMetadata {
    ProviderKind kind = ProviderKind::Claude;
    std::string modelId;
    std::string displayName;             // the provider's display name (the family table key)
    std::int64_t contextTokens = 0;      // Claude: max_input_tokens; local: the server's loaded context length
    std::int64_t maxOutputTokens = 0;    // Claude: max_tokens
    std::optional<bool> structuredOutput;
    std::optional<bool> toolUse;
    std::optional<bool> reasoning;       // local: the server reports a reasoning (thinking) model; reasoning counts as output
    bool effortKnown = false;            // the metadata says whether effort is supported
    bool effortSupported = false;
    std::vector<std::string> effortLevels;  // supported levels (low..max) when known
    // MG-1362: the provider's scheduled retirement (UTC calendar date YYYY-MM-DD, empty = not stated), the model's state
    // ("deprecated" | "retired" | empty for active or not stated) and the stored date a refresh replaced (empty = none).
    // Each is written to the snapshot only when set, so snapshots from before read and write back unchanged.
    std::string retiresOn;
    std::string lifecycle;
    std::string previousRetiresOn;
};
ModelMetadata metadataFromListedModel(const ListedClaudeModel& m);
// MG-1362: the UTC calendar date (YYYY-MM-DD) of UTC seconds; empty for 0 or less.
std::string utcDateOf(std::int64_t epochSeconds);
// MG-589 helper: a local OpenAI-compatible model with the context length the server reports (0 = unknown) and optional
// capability flags (nullopt = not reported).
ModelMetadata metadataFromLocalModel(std::string_view modelId, std::int64_t contextTokens, std::optional<bool> toolUse = std::nullopt,
                                     std::optional<bool> structuredOutput = std::nullopt, std::optional<bool> reasoning = std::nullopt);

// One row of the documented per-family table (fallback when the Models API omits a field). Keyed by the display-name
// family (e.g. "Claude Opus 4.5") the provider reports, never by a model id: product sources hold no model ids (MG-172).
struct CapabilityTableRow {
    const char* family;
    std::int64_t contextTokens;
    std::int64_t maxOutputTokens;
    bool effort;
    bool xhighEffort;
};
const std::vector<CapabilityTableRow>& claudeCapabilityTable();
// Longest family that prefixes the display name and ends at a version boundary (the next character is not a digit, so
// "Claude Opus 4" does not match "Claude Opus 45"); nullptr if none.
const CapabilityTableRow* findCapabilityRow(std::string_view displayName);
inline constexpr const char* kCapabilityTableCitation =
    "Claude models overview and effort documentation (platform.claude.com, read 2026-12-01; register S1032, S1033)";

// Modest, editable defaults.
inline constexpr int kClaudeDefaultRequestOutputTokens = 8192;
// Local output limit (owner follow-up 2026-12-02, after the measured MG-375 runs where a local reasoning model filled
// max_tokens 8192 with reasoning on many answers): from the LOADED context, min(max(context/4, 8192), 32768); a model
// that reports reasoning gets min(max(context/2, 16384), 32768). Always leaving max(1024, context/4) tokens for the
// input (else context/2). Unknown context: 8192 (16384 for a reasoning model).
inline constexpr int kLocalDefaultRequestOutputTokens = 8192;
inline constexpr int kLocalReasoningRequestOutputTokens = 16384;
inline constexpr int kLocalMaxRequestOutputTokens = 32768;
inline constexpr int kLocalMinInputReserveTokens = 1024;
// Local timeout follows the output: 60 s + output / 40 tokens per second, within 300..900 s (MG-375 measured about 70
// output tokens per second on the owner's computer; 40 is the conservative rate; 900 s = the MG-178 maximum).
inline constexpr int kLocalTimeoutTokensPerSecond = 40;
inline constexpr int kLocalTimeoutBaseSeconds = 60;
inline constexpr int kLocalMaxDerivedTimeoutSeconds = 900;
inline constexpr int kClaudeDefaultTimeoutSeconds = 120;
inline constexpr int kLocalDefaultTimeoutSeconds = 300;
inline constexpr int kClaudeDefaultMaxRequestsPerSession = 50;
inline constexpr std::int64_t kClaudeDefaultSessionTokenBudget = 2'000'000;
inline constexpr std::int64_t kFallbackContextTokens = 200'000;   // conservative, the smallest current Claude window
inline constexpr std::int64_t kFallbackMaxOutputTokens = 32'000;
inline constexpr int kMaxRequestOutputTokens = 64000;  // = the provider settings limit (MG-172)
inline constexpr const char* kDefaultEffort = "medium";

struct ParameterOverrides {
    std::optional<std::int64_t> contextTokens;
    std::optional<int> requestOutputTokens;
    std::optional<std::string> effort;  // "" = do not send effort (the model's default)
    std::optional<bool> structuredOutput;
    std::optional<bool> toolUse;
    std::optional<int> timeoutSeconds;
    std::optional<int> maxRequestsPerSession;
    std::optional<std::int64_t> sessionTokenBudget;
    bool empty() const;
};
Json overridesToJson(const ParameterOverrides& o);
Result<ParameterOverrides> overridesFromJson(const Json& j);  // unknown keys ignored; wrong types -> params.json
// Metadata snapshot (saved with the settings so parameters can be re-derived without contacting the provider).
Json metadataToJson(const ModelMetadata& m);
Result<ModelMetadata> metadataFromJson(const Json& j);  // params.json on wrong shape

struct DerivedParameters {
    std::string modelId;
    ProviderKind kind = ProviderKind::Claude;
    DerivedValue<std::int64_t> contextTokens;
    DerivedValue<std::int64_t> modelMaxOutputTokens;
    DerivedValue<int> requestOutputTokens;   // per-request cap sent as max_tokens
    DerivedValue<std::string> effort;        // "" = not sent
    DerivedValue<bool> structuredOutput;
    DerivedValue<bool> toolUse;
    DerivedValue<int> timeoutSeconds;
    DerivedValue<int> maxRequestsPerSession;  // 0 = no limit
    DerivedValue<std::int64_t> sessionTokenBudget;  // 0 = no limit
    std::vector<std::string> effortLevels;   // offered in the override picker ("" + supported levels)
};
// Codes for invalid overrides: params.context, params.output, params.effort, params.timeout, params.requests,
// params.budget. Never fails for metadata (unknown values fall back).
Result<DerivedParameters> deriveParameters(const ModelMetadata& m, const ParameterOverrides& o = {});
// Session budget for the MG-176 budget layer: maxRequests and maxTotalTokens from the derived values.
BudgetLimits budgetLimitsFrom(const DerivedParameters& p);
// Display snapshot: every value with its source name and note.
Json derivedToJson(const DerivedParameters& p);

struct ParameterRow {
    std::string key;     // context_tokens, model_max_output_tokens, request_output_tokens, effort, structured_output,
                         // tool_use, timeout_seconds, max_requests_per_session, session_token_budget
    std::string label;   // human label
    std::string value;   // human value
    std::string source;  // parameterSourceLabel
    std::string note;
    bool editable = true;
};
std::vector<ParameterRow> describeParameters(const DerivedParameters& p);

// MG-657 (R6-044): the capability-probe result written into every audit record and run record. Always
// kCapabilityProbeNotProbed ("not_probed"): MidiGenesis sends no probe request; every capability above is declared
// (Models API fields, the documented capability table or defaults, each with its ParameterSource), never measured.
std::string capabilityProbeResult();

// ---- MG-2577 (extends MG-588) ----
// The plan's input per request: the full-song workflow's planned input estimate (FullSongOptions::inputTokenEstimate).
inline constexpr std::int64_t kPlannedRequestInputTokens = 2000;

// Whether one planned request (the plan's input plus the output limit per request) fits in the context window.
// unknown: the context is 0 (not known); too_small: input + output limit > context; fits otherwise (equal fits).
enum class ContextFitState { Fits, TooSmall, Unknown };
std::string contextFitStateName(ContextFitState s);  // fits | too_small | unknown
struct ContextFit {
    ContextFitState state = ContextFitState::Unknown;
    std::int64_t context = 0, plannedInput = 0, outputLimit = 0;
    std::string message;  // set only when too_small: the context, the needed input, the output limit and what to do
};
ContextFit contextFit(const DerivedParameters& p, std::int64_t plannedInputTokens = kPlannedRequestInputTokens);

// The model's limits as the provider or the person stated them, or "unknown" with the working assumption named apart:
// a value from the documented model table or a default is never shown as the model's limit (being listed or matching a
// table family says nothing about a limit). Two rows: context_tokens, model_max_output_tokens.
enum class LimitAuthority { Provider, YourSetting, Unknown };
std::string limitAuthorityName(LimitAuthority a);  // provider | your_setting | unknown
struct LimitView {
    std::string key, label;
    LimitAuthority authority = LimitAuthority::Unknown;
    std::string value;       // "1,000,000 tokens" (provider or your setting) or "unknown"
    std::string source;      // parameterSourceLabel of the value, empty when unknown
    std::string assumption;  // unknown only: "working assumption N tokens (<source label>)" or "none"
};
std::vector<LimitView> limitsView(const DerivedParameters& p);

// MG-1362: the retirement line of the parameters screen (contracts/retirement-view.md). Rules in order: retired ->
// not_stated -> changed -> overdue -> scheduled. `todayUtc` is YYYY-MM-DD (the panel passes the current UTC date).
struct RetirementView {
    std::string state;     // not_stated | scheduled | changed | overdue | retired
    std::string date;      // YYYY-MM-DD or empty
    std::string previous;  // YYYY-MM-DD or empty
    std::string text;
};
RetirementView retirementView(const ModelMetadata& m, std::string_view todayUtc);

}  // namespace mg::ai
