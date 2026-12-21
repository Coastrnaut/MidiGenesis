#pragma once
// MG-2826 (rule-8 additions to MG-1141): records built from a finished AI session, Qt-free and sending nothing.
// - The role run summary: one line per role outcome ("bass: truncated, fallback used", "lead_composer: model-written") and the
//   all_roles_model_written aggregate the caller computed with its rule (this unit does not decide what counts).
// - The work record: every runnable role classed `requested` (the session listed it, or the always-run review step) or
//   `optional` (runnable but not listed), whether it ran, the optional roles skipped and the requested roles not run.
// - The paired output-limit comparison: two runs of the same request (same request hash) at two session output limits, each
//   arm's truncated and fallback roles joined with the notes its approved result added and removed (per track).
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"
#include "midigenesis/orchestration/coordinator.h"

namespace mg::orch {

// The role id without a trailing "_specialist" ("bass_specialist" -> "bass"); other ids unchanged.
std::string shortRoleName(std::string_view role);
// "<short role>: <reason code>, fallback used" for a fallback (code `truncated` when cut at the output limit; `fallback` when no
// code was recorded); else "<short role>: model-written" (source model), ": mock" (source mock) or ": offline".
std::string roleOutcomeLine(const RoleOutcome& o);
// {"lines": [...], "all_roles_model_written": b, "text": "<lines joined by '; '>; all_roles_model_written=<true|false>"}.
Json roleRunSummary(const std::vector<RoleOutcome>& outcomes, bool allRolesModelWritten);
// The work record. `sessionRoles` empty means the default session roles.
Json roleWorkRecord(const std::vector<std::string>& sessionRoles, const std::vector<RoleOutcome>& outcomes);

struct LimitArm {
    std::int64_t outputLimit = 0;  // the session output limit of this run (> 0)
    std::string requestHash;       // identifies the edit request (song, seed, roles); both arms must match
    std::vector<RoleOutcome> outcomes;
    Composition after;             // the song after the run's approved proposals
};
// Arms sorted by limit (smaller first): {output_limit, request_hash, truncated_roles, fallback_roles, notes_added, notes_removed,
// by_track: [{track, added, removed}]}. Refusals: orch.compare.bad_limit (a limit < 1), orch.compare.same_limit,
// orch.compare.request_differs.
Result<Json> pairedLimitComparison(const Composition& before, const LimitArm& a, const LimitArm& b);

}  // namespace mg::orch
