#pragma once
// The one merge-and-promote action (MG-690, R6-068; extracted from MG-654, R6-025). `midigenesis_ws merge|promote`,
// the MCP tools song.merge|song.promote and the studio family `studio branch merge|promote` all call runMergeAction, so
// no entry point has a second merge or promotion implementation. Sequence (the studio's "Merge from branch" and
// "Promote candidate"): stagePromotion / stageMerge (reads only) -> staged report -> without apply: done -> refused with
// ws.merge.conflicts while any conflict remains (locked material and plan changes included) -> DocumentBridge of the
// target as the person -> requireOrigin -> commitPromotion / commitMerge prepared against the token the caller reviewed
// (the service refuses a moved target with ws.service.stale and locked material with ws.service.locked) -> the stored
// version. Every refusal writes nothing. Callers keep their own pre-checks (usage, launch grant, project lock, health
// guard) and output framing. Part of mg_core: no Qt, no network, no provider.
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"
#include "midigenesis/workspace/candidate_promotion.h"
#include "midigenesis/workspace/merge_conflicts.h"
#include "midigenesis/workspace/selective_merge.h"
#include "midigenesis/workspace/service.h"

namespace mg::ws {

struct MergeActionRequest {
    bool promote = false;
    std::string into;           // target branch name or id (always named by the caller)
    std::string from;           // merge: source branch, revision id or named version
    std::string candidate;      // promote: candidate revision id
    std::string candidateHash;  // promote: the content hash the person reviewed
    bool apply = false;         // false: stage and report only (writes nothing)
    std::string baseToken;      // apply: the target token the person reviewed
    std::string label;          // stored version label
    bool acceptSemantic = false;  // MG-745: explicit approval of the merge's semantic findings (merge only; never prompted)
    // MG-3564: the questions of the studio's merge window, as parameters (merge only; never prompted). Contract:
    // specs/3564-mg-3564-merge-questions-by-command/contracts/merge-options.md.
    std::optional<StableId> track;                 // "Active track only": the track's number in the target version
    std::optional<std::pair<int, int>> bars;       // "Bar range": first and last bar, from 1, both included (chords and sections too)
    std::vector<std::pair<std::string, ConflictChoice>> answers;  // "Choice" per conflict, by its key ("note:42")
    std::optional<ConflictChoice> answerRest;      // the choice for every conflict not named (the window's default is keep_current)
};

// MG-3564: "FROM-TO" (whole numbers >= 1; swapped when reversed). Error: ws.merge.options.
Result<std::pair<int, int>> parseMergeBars(std::string_view text);
// MG-3564: "KEY=CHOICE[,KEY=CHOICE...]"; KEY is a conflict key or "*" (once); CHOICE is keep_current, take_incoming or take_base.
// Spaces around items are ignored. Error: ws.merge.options.
struct MergeAnswers {
    std::vector<std::pair<std::string, ConflictChoice>> named;
    std::optional<ConflictChoice> rest;
};
Result<MergeAnswers> parseMergeAnswers(std::string_view text);

struct MergeActionOutcome {
    std::optional<Json> report;           // the staged report (absent when staging itself failed)
    std::optional<Error> error;           // refusal or failure; nothing was written
    std::optional<CommitResult> committed;
    bool ok() const { return !error.has_value(); }
};

// MG-3564: a report of answered conflicts adds `answered` ("KEY=CHOICE" in the conflicts' order).
// Report of a staged merge or promotion: operation, applied, target {branch, branch_id, revision, token},
// incoming_revision, ancestor_revision, taken, conflicts [{kind, identity, reason}], renumbered [{from, to}] and, for a
// promotion, candidate {revision, hash, author}. The same keys MG-654 printed. MG-745: a merge report adds `semantic`
// (semanticFindingJson items) and `accept_semantic`; a flagged merge without approval is refused with ws.merge.semantic.
Json mergeActionReport(const StagedMerge& staged, const StagedPromotion* promotion, bool promote, bool acceptSemantic = false);

// Runs the action. On a commit the report gains `result` {revision, token, sequence, envelope_hash, score_hash} and
// `applied` true. Errors: those of stagePromotion / stageMerge, ws.merge.conflicts, DocumentBridge::attach,
// ws.bridge.branch, commitPromotion / commitMerge, and snapshot read errors after the commit.
MergeActionOutcome runMergeAction(WorkspaceService& service, const MergeActionRequest& request);

}  // namespace mg::ws
