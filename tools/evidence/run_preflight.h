// The one registered-run preflight (owner decision 97, phase 2 wave 0; steer table "Both" row): every registered start,
// retry and resume of an evidence run passes these checks before any work or spend. It reuses the MG-915 runner
// checks (runPreflight: registration and freeze hashes, the analysis module, the claim rules, the evidence-build record
// against the binaries and the frozen bin-root with the running mg_evidence, the fixture manifest, the temporary
// folder, the clean tree and the method gate) and adds:
//   waiver              no gate waiver carries over to a run: a record or profile with a "waiver" key is refused
//   intended_revision   the evidence-build record is bound to the run's intended revision (Codex f68e4a38b): its
//                       source_commit must be that revision, and HEAD must be it or a descendant with no build input
//                       changed since, so an old record with its old binaries never serves another revision
//   profile             the registered run profile (mg.evidence.run_profile/1): kind, entries, credentials named only
//                       by label, required input hashes outside the sealed folders, and for the paid kinds the approved
//                       cap and remaining spend, the per-lane key, the arm and (rerun400) the tuning input or (jan1)
//                       its declared methods and its own allowance
//   lineage             retry: the new attempt is the same cell as the previous one, one attempt later, in its arm
//   journal             resume: the run-all journal reads back without a damaged record
//   dispatch            any phase with a spend journal: no dispatched request has an unknown outcome (a retry or
//                       resume would resend it), and the journal allows no more than the approved cap
// Refusal codes: not_registered, waiver_not_accepted, revision_missing, revision_unknown, revision_conflict,
// stale_build, changed_input, profile_invalid, profile_entry, credential_in_profile, sealed_boundary, input_changed,
// cap_missing, over_cap, wrong_key, arm_mixed, method_not_validated, allowance_inherited, lineage_broken,
// journal_missing, journal_damaged, run_dir_not_empty, spend_journal_unreadable, uncertain_dispatch, profile_required
// (a record declaring run_profile_kind rerun400 or jan1 without --profile, or a spend journal in the form without
// --revision and --profile).
// Paths the run reads (--profile, --cell, --previous-cell, --run-dir, --spend-journal) are refused sealed_boundary when
// they lie in a sealed folder as given or after junctions and symbolic links are resolved; a profile lists a non-empty
// "entries" array.
// L3 (known limit): the retry lineage check runs only when the lane driver calls the preflight with --phase retry and
// both cells; a driver that restarts a cell as a new start is caught only by run_dir_not_empty and the spend journal.
// The preflight reads only; it starts git (never a provider), writes nothing in the repository or the run folder, and
// authorizes no spend.
#pragma once
#include "files.h"
#include "runner_checks.h"

#include "midigenesis/core/json.h"

#include <optional>
#include <string>
#include <vector>

namespace mgevidence {

inline constexpr const char* kRunPreflightSchema = "mg.evidence.run_preflight/1";
inline constexpr const char* kRunProfileSchema = "mg.evidence.run_profile/1";

struct RunPreflightOptions {
    PreflightOptions base;           // entry, --bin-root, --cleanroom-record, tree
    std::string phase = "start";     // start | retry | resume
    std::optional<std::string> revision;  // the intended revision (also the profile's "revision")
    std::optional<fs::path> profile;      // the registered run profile
    std::optional<fs::path> runDir;       // retry/resume: the run folder continued; start: must be empty or absent
    std::optional<fs::path> spendJournal; // the lane's budget journal (mg.budget_journal/1); paid profiles need it
    std::optional<fs::path> cell, previousCell;  // retry: the new and the previous attempt (mg.evidence.lane_cell/1)
    // The MG-769 form of `run` and `run-all` without --revision or --profile: the record is bound to HEAD only when
    // its source_commit is HEAD or an ancestor of HEAD, and a passing check adds no step (their records stay
    // byte-identical). This form never refuses on revision grounds: a record not in HEAD's history (a sibling branch,
    // an unknown commit) stays unbound with the stable note "revision_unbound: ...", and an ancestor with build inputs
    // changed since gets "revision_stale: ... N build input(s) changed since <sha> ..."; run and run-all print the
    // report's "notes" on stderr, so neither is silent (lead decisions 2026-12-14, option 1, reversible). All revision
    // strictness lives in the --revision/--profile form, which the paid kinds require (profile_required).
    bool legacy = false;
};

// runPreflight plus the checks above, as one mg.evidence.preflight/1 report (exit 0 pass, 7 refused). A dry, mock or
// development run returns runPreflight's report unchanged (it authorizes nothing).
Preflight runSharedPreflight(const fs::path& root, const RunPreflightOptions& o);

// The entry-independent part (waiver .. dispatch) for `run-all`, whose entries each run `run` with the whole check:
// nullopt or {code, reason} ("code: detail"). Steps are not reported; notes (revision_unbound) go to *notes.
struct RunRefusal {
    std::string code, reason;
};
std::optional<RunRefusal> sharedRunChecks(const fs::path& root, const RunPreflightOptions& o,
                                          std::vector<std::string>* notes = nullptr);

}  // namespace mgevidence
