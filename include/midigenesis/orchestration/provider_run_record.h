#pragma once
// MG-2983 (new capability provider-privacy: run-record): the provider run record of an AI session, Qt-free and sending
// nothing. For every session role in run order (coordinatorRoles() limited to the session roles, empty = the default session,
// plus the review step): the effective route as the MG-484 dispatcher selects it (task > role > default; offline-only roles
// offline), its source and the profile's settings from the registry (`missing`, never another profile, when it is not
// there), and the MG-1141 fallback with one announcement line per fallback. The repair turns are derived from each role's
// answer attempts: every attempt after the first is a repair turn and carries the reason, JSON path and message of the
// rejection before it; the four outcome counts are kept apart. Contract:
// specs/2983-mg-2983-cap-provider-privacy-run-record-pcps/contracts/provider-run-record.md.
#include <map>
#include <string>
#include <vector>

#include "midigenesis/ai/provider_profile.h"
#include "midigenesis/core/json.h"
#include "midigenesis/orchestration/coordinator.h"
#include "midigenesis/orchestration/routing.h"

namespace mg::orch {

inline constexpr std::size_t kRepairMessageMaxBytes = 200;

struct AnswerAttempt {
    std::string role;
    int attempt = 1;        // 1..n in order per role
    bool accepted = false;
    std::string reason;     // the rejection's code (rejected attempts only)
    std::string path;       // JSON path of the rejected part; "/" = the whole answer
    std::string message;    // the rejection's message (clipped to 200 bytes in the record)
};

// Keys: roles, announcements, fallback_count, repair_turns, counts {first_answer_accepted, repaired_accepted, repair_rejected,
// not_repaired}, unknown_roles, problems. `taskByRole`: the task id each role ran under (absent = no task override applies).
Json providerRunRecord(const RoutingTable& table, const ai::ProviderProfileRegistry& registry, const std::vector<std::string>& sessionRoles,
                       const std::map<std::string, std::string>& taskByRole, const std::vector<RoleOutcome>& outcomes,
                       const std::vector<AnswerAttempt>& attempts);

}  // namespace mg::orch
