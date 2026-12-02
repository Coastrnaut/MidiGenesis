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

struct ProviderBudget {
    int maxCalls = 1;
    int maxOutputTokens = 1024;
    std::size_t maxPromptBytes = 8192;  // system + all turns
    std::int64_t maxMillis = 60000;     // answers arriving later are discarded (fallback); per turn in a tool loop
    // MG-611: output tokens a whole tool loop may use (0 = maxOutputTokens x remaining calls). The coordinator sets the
    // session's remaining output tokens.
    std::int64_t maxLoopOutputTokens = 0;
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
    ai::TokenUsage usage;
    std::string fallbackReason;  // why a consulted provider's answer was not used
    // "offline algorithmic (no model)" | "mock provider '<name>' (protocol test, not a real model)" |
    // "model '<model>' via provider '<name>'"; "; fallback: <reason>" appended when set.
    std::string label() const;
};
Json provenanceToJson(const Provenance& p);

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
