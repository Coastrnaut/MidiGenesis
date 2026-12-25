#pragma once
// MG-1453 (CAP-0133 part 3): a section reorder as a candidate. Contract:
// specs/1453-mg-1453-*/contracts/reorder-candidate.md. A permutation of all the song's sections is applied to the main
// head as MG-437 section moves (notes, controller events, chords and key changes follow their section; tempo changes stay
// at their ticks, as the move's notices say), the plan's sections follow in the same order (the plan state is kept), and
// the result is committed on a new draft branch "reorder/<n>" from main; main never moves. The permutation and its
// inverse are recorded in the version's scope ("reorder sections perm=0,2,1 inverse=0,2,1"), so the inverse can be
// requested from the candidate; applying it restores the plan and the exported SMF byte for byte. No provider is called.
// Part of mg_core: no Qt, no network.
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/core/result.h"
#include "midigenesis/workspace/service.h"

namespace mg::orch {

inline constexpr const char* kReorderBranchStem = "reorder/";

struct ReorderRequest {
    std::vector<int> permutation;  // new position i holds old section permutation[i]
};

struct ReorderCandidate {
    std::string branch;  // "reorder/1", "reorder/1-2", ...
    ws::RevisionId revision;
    std::vector<int> permutation, inverse;
    std::vector<std::string> sectionsBefore, sectionsAfter, notices;
    std::string plan;  // "permuted" | "no plan"
    std::string scopeText() const;  // "reorder sections perm=... inverse=..."
};

// From the main head. Errors (nothing stored): cand.reorder.permutation (not every index exactly once),
// cand.reorder.identity, cand.reorder.plan (plan sections not one to one with the song's), section.* (locks, metre),
// ws.*.
Result<ReorderCandidate> reorderSectionsCandidate(ws::WorkspaceService& song, const ReorderRequest& request, const ws::Actor& person);
// The recorded inverse of the reorder candidate at the head of `branch`, applied from that head on a new draft branch.
// Errors: cand.reorder.not_candidate (the head records no reorder), and those of reorderSectionsCandidate.
Result<ReorderCandidate> inverseReorderCandidate(ws::WorkspaceService& song, std::string_view branch, const ws::Actor& person);

}  // namespace mg::orch
