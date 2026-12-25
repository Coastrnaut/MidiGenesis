#pragma once
// MG-1057 (Round 8 F13-b): a repair of one finding is refused inside protected scope. A finding that carries a repair
// preview (extra "repair": {kind "set_end", note_id, end_tick, text}; MG-1055 note.hanging) is applied to a copy of the
// song; the copy is checked with the workspace's lock rule (orch::lockViolations: note, track, chord, section and
// region locks, no exemptions) and with an event diff that allows only the finding's notes and only the field the
// preview names. The input song is never modified; committing a repaired copy is the caller's choice.
// Refusal order: repair.unavailable (no preview) -> repair.no_target (note id not in the song) -> copy built ->
// repair.no_change -> repair.locked -> repair.outside_scope. Deterministic, offline, Qt-free.
// Contract: specs/1057-mg-1057-repair-inside-protected-scope-refused/contracts/findings-repair.md.
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/analysis/findings.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/score.h"

namespace mg::shell {

// Lowercase sha256 hex of the compact canonical song JSON (toJson(c).dump()).
std::string songHash(const Composition& c);

struct RepairResult {
    std::string status;                       // repaired | refused
    std::string code;                         // "" | repair.not_permitted (MG-3493) | repair.locked | repair.outside_scope | repair.no_target |
                                              // repair.unavailable | repair.no_change
    std::vector<std::string> violatedLocks;   // sorted lock keys (repair.locked)
    std::string scopeChange;                  // what would have to change for the repair to be allowed
    std::string message;
    std::string originalHash;
    std::string repairedHash;                 // empty on refusal
    std::string diff;                         // "note 17: end 3840 -> 1440"
    std::optional<Composition> repaired;
};

RepairResult requestRepair(const Composition& song, const analysis::Finding& finding);

// MG-3493: who asks for a repair. Empty role = the person; otherwise a role id.
struct RepairRequester {
    std::string role;
};
inline constexpr const char* kRepairNotPermitted = "repair.not_permitted";
// The same repair, asked by `who`. Refusal order: repair.not_permitted first (a role that is not a known role proposing
// changes, before any copy is made: status refused, the original hash, nothing else), then requestRepair's refusals. A
// permitted role, and the person, get exactly requestRepair's result.
RepairResult requestRepair(const Composition& song, const analysis::Finding& finding, const RepairRequester& who);
// Scope and lock check of a caller-made copy against the finding (no preview needed for the note scope; the preview,
// when present, names the only field that may change, else only the finding's notes may differ at all).
RepairResult checkRepairScope(const Composition& original, const Composition& proposed, const analysis::Finding& finding);
// {status, code, violated_locks, scope_change, message, original_hash, repaired_hash, diff}
Json toJson(const RepairResult& r);

// MG-3779: what the studio loads to audition one finding before and after its repair (contract:
// specs/3779-mg-3779-finding-audition-before-after/contracts/finding-audition.md). The repaired copy is requestRepair's
// (locks and scope checked); bars are 1-based: startBar holds the finding's start tick, lastBar its last tick (end tick
// minus one). Refusal order: finding.no_location (no tick span), then requestRepair's refusals. The song is never changed.
struct FindingAudition {
    std::string status;    // planned | refused
    std::string code;      // "" | finding.no_location | repair.*
    std::string message;   // the refusal reason ("" when planned)
    std::optional<Composition> repaired;  // only when planned
    std::string diff;      // the repair's change, e.g. "note 17: end 3840 -> 1440"
    std::string location;  // analysis::locationText of the finding
    int startBar = 0, lastBar = 0;
    std::string text;      // one sentence: code, location, bars, change (or the refusal)
};
FindingAudition planFindingAudition(const Composition& song, const analysis::Finding& finding);

}  // namespace mg::shell
