#pragma once
// MG-1275 (research ask RP-331 A): the matched-budget comparison of role agents plans a single-agent arm on the same partition
// and budget as the multi-agent arm. The multi-agent arm has one agent per role; the single-agent arm one agent that works the
// same parts in the same order, each part with that role's in-app tool list, under the same five limits. Plan and check only:
// no provider is taken, called or named (offline; a run needs owner approval and its own id). Qt-free.
#include <cstdint>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"

namespace mg::orch {

struct ArmLimits {
    int maxSteps = 16;                         // 1..32
    int providerCallsPerSession = 4;           // 0..32
    int providerCallsPerRole = 1;              // 0..4 (per part)
    std::int64_t outputTokensPerSession = 8192;  // 0..65536
    int toolTurnsPerRole = 4;                  // 2..8 (per part)
};

// {offline: true, provider: null, provider_calls: 0, arms: [{id: multi_agent | single_agent, agents, parts: [{role, tools}], limits}]}.
// Refusals: orch.arms.empty, orch.arms.unknown_role, orch.arms.repeated_role, orch.arms.bad_limits.
Result<Json> planMatchedArms(const std::vector<std::string>& roles, const ArmLimits& limits);
// Refuses a plan whose single-agent arm differs from the multi-agent arm: orch.arms.partition_differs, orch.arms.tools_differ,
// orch.arms.budget_differs, orch.arms.agents (single arm not exactly 1 agent, multi arm not one per part), orch.arms.not_offline
// (a provider named or a call recorded), orch.arms.bad_plan (missing fields).
Status checkMatchedArms(const Json& plan);

}  // namespace mg::orch
