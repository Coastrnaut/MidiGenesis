#pragma once
// Listening-sheet import (MG-632). Contract: specs/632-mg-632-owner-preference-loop/contracts/listening-loop.md.
// An owner-run listening sheet whose variants are stored candidates (MG-363) of one task becomes the person's pairwise
// choices (MG-504 candidate.preference records, reason "blind listening <package> trial <n>"), which the MG-506 variant
// ranking already weights as "your choices". Synthetic-test sheets are refused: they never count as owner listening.
// Everything is validated before the first write; trials already imported (active choices with the same reason) are
// skipped, so a re-run after a failure completes without duplicates. Nothing musical changes. Part of mg_core: no Qt,
// no network.
#include <cstddef>
#include <string>
#include <vector>

#include "midigenesis/analysis/preference_loop.h"
#include "midigenesis/orchestration/preference_feedback.h"

namespace mg::orch {

struct ListeningImport {
    ws::TaskId task;
    std::size_t recorded = 0;  // choices written now
    std::size_t skipped = 0;   // rated trials already active from this package
    std::size_t unrated = 0;   // blank trials
    std::vector<std::string> records;  // event ids written now
};

std::string listeningReason(const std::string& packageId, int trial);  // "blind listening <id> trial <n>"

// Errors: orch.listening.actor (not the person), orch.listening.synthetic (provenance not owner-run),
// orch.listening.empty (no rated trial), orch.preference.task (variants of different tasks), cand.*,
// orch.preference.*, ws.service.read_only, ws.store.*.
Result<ListeningImport> importListeningSheet(ws::WorkspaceService& song, ws::IdGenerator& ids, const pref::LoopPackage& package,
                                             const pref::ListeningSheet& sheet, const TaskActor& actor, ws::UtcTime at);

}  // namespace mg::orch
