#pragma once
// MG-2922 (new capability under MG-1141): the recovery view of an AI song run, built from the session's role list and the role
// outcomes alone (Qt-free, sends nothing). Requested and optional follow the MG-2826 work record: requested = the session's
// roles (empty = the default session) plus the review step; optional = runnable (coordinatorRoles()) but not listed. Run
// order = coordinatorRoles(). All keys are always present:
//   complete          every requested role has an outcome
//   optional_skipped  optional roles without an outcome, in run order (listed even when complete)
//   damaged           {role, code} of the first role in run order with a fallback outcome (code = the recorded fallback reason
//                     code, else "fallback"), or null
//   damaged_count     roles with at least one fallback outcome
//   never_attempted   requested roles after the damaged role in run order without an outcome (empty without damage)
//   recover           the damaged role (if any), then every requested role without an outcome, in run order, no duplicates
//   unknown_roles     outcome roles outside the run order, first-seen order; they change no other key
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/orchestration/coordinator.h"

namespace mg::orch {

Json roleRecoveryView(const std::vector<std::string>& sessionRoles, const std::vector<RoleOutcome>& outcomes);

}  // namespace mg::orch
