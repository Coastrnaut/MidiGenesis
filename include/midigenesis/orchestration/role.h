#pragma once
// Role contract shared by composer roles (MG-203; extended by MG-204..MG-218). Contract:
// specs/203-mg-203-lead-composer/contracts/lead-composer-api.md.
// A role reads an immutable MG-202 snapshot and returns proposals (MG-202 change requests) and critiques; it never
// receives the state object, so it cannot approve or mutate. Model use is optional and goes only through the public
// MG-167 ModelProvider interface: one bounded call per budget, minimized symbolic payloads, validated JSON answers,
// offline fallback, and provenance that labels mock providers as protocol tests, never as real models.
// Part of mg_core (ADR 0003): no Qt, no transport, no filesystem.
#include <cstddef>
#include <cstdint>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/ai/provider.h"
#include "midigenesis/core/json.h"
#include "midigenesis/orchestration/state.h"

namespace mg::orch {

struct RoleProfile {
    std::string id;     // role id used as change author, e.g. "lead_composer"
    std::string title;  // human-readable title
    std::vector<std::string> responsibilities;
    std::vector<std::string> outputs;  // e.g. "plan_revision proposal", "bar-level review"
    bool proposesChanges = false;      // produces MG-202 change requests
    bool mayUseProvider = false;       // may consult an enabled provider (always optional)
    // MG-218 role contract: session stage (plan | analysis | proposal | critique | revision | review | coordination),
    // what the role reads, and what it never does / its bounds.
    std::string stage;
    std::vector<std::string> inputs;
    std::vector<std::string> limits;
};
// MG-218: the 20 documented role contracts (MG-203..MG-217 roles, the analysts, the reviewer and the coordinator).
const std::vector<RoleProfile>& builtinRoleProfiles();
const RoleProfile* findRoleProfile(std::string_view id);
// MG-2534: false only for a built-in role whose profile does not propose changes (the critic, the analysts, the
// reviewers and the coordinator); any other id, built-in or not, returns true (unknown ids keep the old route).
bool roleMayPropose(std::string_view id);

// MG-832 (R6-256, RP-178 F5-03): the default role deadline is no shorter than the longest provider timeout in use
// (Claude 120 s, LM Studio preset 300 s), so a provider's own timeout ends a slow request first.
inline constexpr std::int64_t kRoleDeadlineMs = 300000;

struct ProviderBudget {
    int maxCalls = 1;
    int maxOutputTokens = 1024;
    std::size_t maxPromptBytes = 8192;  // system + all turns
    // Per request (per turn in a tool loop). MG-832: an ok answer arriving later is kept and marked late
    // (Provenance::lateMillis), never discarded: it was received in full and its tokens are spent or paid.
    std::int64_t maxMillis = kRoleDeadlineMs;
    // MG-832: optional clock in milliseconds for measuring answer times (null = steady clock); tests inject one.
    std::function<std::int64_t()> nowMs;
    // MG-611: output tokens a whole tool loop may use (0 = maxOutputTokens x remaining calls). The coordinator sets the
    // session's remaining output tokens.
    std::int64_t maxLoopOutputTokens = 0;
    // MG-1374: maxOutputTokens is the person's configured per-role limit (roleProviderBudget); every request of the role
    // then sends it, and a step's own smaller default does not apply (stepOutputLimit).
    bool outputLimitConfigured = false;
};

// MG-1374: the output limit a step sends: the configured limit when the role has one, else min(maxOutputTokens,
// stepDefault).
int stepOutputLimit(const ProviderBudget& budget, int stepDefault);

// MG-1374: one sent request's output limit and where it came from: "configured" (the role's configured limit),
// "step_default" (the step's documented default or the run's budget), "provider_max" (lowered to the provider's declared
// maximum) or "budget_left" (lowered to the tool loop's output tokens left).
struct OutputLimitSent {
    int tokens = 0;
    std::string source;
};

class RoleToolSession;  // MG-611, orchestration/role_tool_session.h

struct RoleContext {
    SnapshotPtr snapshot;                     // may be null for roles that need no snapshot (lead composer planning)
    ai::ModelProvider* provider = nullptr;    // null = offline
    std::string model;                        // model id passed to the provider ("" = provider default)
    ProviderBudget budget;
    std::uint64_t seed = 1;
    // MG-611: the role step's tool binding (null = no tools: the single-request path).
    std::shared_ptr<RoleToolSession> tools;
};

enum class ProvenanceSource { Offline, Mock, Model };
std::string provenanceSourceName(ProvenanceSource s);  // offline | mock | model

struct Provenance {
    std::string role;
    ProvenanceSource source = ProvenanceSource::Offline;
    std::string provider;  // provider name when consulted
    std::string model;
    int calls = 0;
    int toolCalls = 0;      // MG-611: tool calls executed in tool loops
    bool toolLoop = false;  // MG-611: the provider was consulted through a tool loop
    int callsPerTurn = 8;   // MG-1953: the run's calls-per-turn setting of the tool loop (recorded only when not 8)
    ai::TokenUsage usage;
    std::string fallbackReason;  // why a consulted provider's answer was not used
    // MG-832: answer time in ms when an ok answer arrived after the role deadline (0 = on time). The answer is kept; its
    // tokens are in `usage` and its cost in the budget ledger of the same send. JSON "late_ms" only when non-zero.
    std::int64_t lateMillis = 0;
    // MG-1141: answers that stopped at the output limit (single request and every tool-loop turn), the raw stop reason
    // of the last answer ("" when none arrived) and one fallback reason code (kFallback*; "" when the answer was used or
    // the role rejected an accepted answer). JSON "truncated_responses", "stop_reason_raw", "fallback_code" only when
    // set, so earlier records are unchanged.
    int truncatedResponses = 0;
    std::string stopReasonRaw;
    std::string fallbackCode;
    // MG-4554: a request of the role's tool loop went without tools because the loop's output tokens left were below one
    // turn allowance (so no tool round was cut off and paid for). JSON "tools_withheld" only when true.
    bool toolsWithheld = false;
    // MG-4207: the song record row of the exchange whose answer the role used (the last answer of a tool loop); nullopt
    // when none was recorded (offline, no song record, or turns replayed from an earlier run). Not in the JSON record.
    std::optional<std::int64_t> exchange;
    // MG-1372: sent calls without reported usage and the sum of their sent output limits. JSON usage "unreported_calls"
    // and "output_tokens_bound" (reported output tokens plus this sum) only when unreportedCalls > 0.
    int unreportedCalls = 0;
    std::int64_t unreportedOutputBound = 0;
    // MG-1374: the output limit of every sent request, in order. JSON "output_limits" only when non-empty.
    std::vector<OutputLimitSent> outputLimits;
    // "offline algorithmic (no model)" | "mock provider '<name>' (protocol test, not a real model)" |
    // "model '<model>' via provider '<name>'"; "; late answer kept (<n> ms)" (MG-832) and "; fallback: <reason>" appended
    // when set.
    std::string label() const;
};
Json provenanceToJson(const Provenance& p);

// MG-1141: fallback reason codes (one per fallback role outcome).
inline constexpr const char* kFallbackTruncated = "truncated";
inline constexpr const char* kFallbackContextExhausted = "context_exhausted";
inline constexpr const char* kFallbackRefusal = "refusal";
inline constexpr const char* kFallbackInvalidAnswer = "invalid_answer";
inline constexpr const char* kFallbackProviderFailure = "provider_failure";
inline constexpr const char* kFallbackBudget = "budget";
inline constexpr const char* kFallbackCancelled = "cancelled";
inline constexpr const char* kFallbackPolicy = "policy";

// First violation of payload minimization, if any: total size over budget, path-like text (drive letters, UNC,
// /home/, /Users/, file://) or secret-like text (sk-..., api_key, x-api-key, Bearer, password, BEGIN PRIVATE KEY).
std::optional<std::string> promptMinimizationViolation(const ai::StructuredRequest& req, const ProviderBudget& budget);

struct ProviderAnswer {
    bool ok = false;
    Json data;            // the answer object (structured text or first tool call input)
    std::string failure;  // stable reason when !ok
};

// One bounded provider call. Refuses before sending when the call budget is spent or the request is not minimized;
// caps maxTokens; rejects failed, refused, late or non-object answers. On success sets `prov.source` to Mock (mock
// provider or response) or Model. Never logs or stores prompt contents.
// MG-611: with `tools` (a role step's tool binding), a provider whose capabilities report tool use and at least two
// calls left in the budget, the call becomes a bounded strict tool loop: the role's guidance is appended to the system
// prompt, every turn goes through `provider` (the session's consent/budget/audit chain) and a local guard refuses
// further turns, unsent, once calls, loop output tokens or the cancellation flag say so; the final answer is parsed as
// above. Otherwise the single request is sent unchanged.
ProviderAnswer askProvider(ai::ModelProvider& provider, ai::StructuredRequest req, const ProviderBudget& budget, Provenance& prov,
                           RoleToolSession* tools = nullptr);

}  // namespace mg::orch
