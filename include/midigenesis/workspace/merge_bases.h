#pragma once
// Merge base report (MG-1642 AC-3). Contract:
// specs/1642-mg-1642-song-workspace-musician-present-part-1-of-2/contracts/history-and-merge.md.
// Before a merge the person sees every candidate base the two sides started from (RevisionGraph::mergeBases: a
// criss-cross history gives two) and, for each base, what the current side and the incoming side changed since it
// (MG-383 identity diffs). Read only: nothing is written; no provider, no network. Part of mg_core: no Qt.
#include <string_view>
#include <vector>

#include "midigenesis/core/result.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/version_diff.h"

namespace mg::ws {

struct BaseChanges {
    RevisionId base;
    VersionDiff current;   // base -> current side
    VersionDiff incoming;  // base -> incoming side
};

struct MergeBaseReport {
    std::vector<BaseChanges> bases;  // ascending base sequence
};

// Each side is named as resolveVersionRef names a version (revision id, branch name or id, version name).
// Errors: ws.merge.unrelated (no common version), the resolveVersionRef errors, ws.store.*.
Result<MergeBaseReport> mergeBaseReport(WorkspaceService& service, std::string_view currentRef, std::string_view incomingRef);

}  // namespace mg::ws
