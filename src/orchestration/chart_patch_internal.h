#pragma once
// MG-3596: the staging core shared by chart_patch.cpp and chart_repair.cpp (not a public header).
#include <limits>
#include <set>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/orchestration/chart_patch.h"

namespace mg::orch::chartpatch::detail {

struct Scope {
    std::vector<StableId> lanes;  // ascending
    Tick begin = 0, end = 0;      // [begin, end); end = max(): to the end of the song
};
struct Counts {
    int notesAdded = 0, notesRemoved = 0, notesChanged = 0, controlLanes = 0;
};
struct Built {
    Composition score;  // the build of a text with the head's state carried over (plan decision 3)
};
struct Replaced {
    BlockRef ref;
    std::string oldSha, newSha;
};
struct StageOutcome {
    PatchResult result;
    std::string newText;
    std::vector<chart::Diagnostic> baseErrors, resultErrors;
    std::vector<std::string> baseKeys, resultKeys, fixedKeys;
};

// Plan decision 4 and 5: ok, chart.patch.out_of_scope or chart.patch.field_not_permitted.
Status compareScores(const Composition& base, const Composition& result, const Scope& scope, const std::set<std::string>& fields,
                     Counts* counts);
// Equal music: the song level and every note and control (ids, locks, mute, solo, group and metadata do not count).
bool sameMusic(const Composition& a, const Composition& b);
// Plan decision 3.
Composition carryOver(const Composition& head, Composition built);
// The build of `text` as MG-3573 does it for `head` (its dialect, writer and build date), with carry-over.
Result<Built> buildText(const Composition& head, std::string_view text);
// FR-003 keys of the text's F1 errors; blockLines are the replaced blocks' lines in this text, shiftAfter the line-count
// change of each block (0 for the head's own text).
std::vector<std::string> errorKeys(std::string_view text, chart::Dialect dialect, const std::vector<std::pair<int, int>>& blockLines,
                                   const std::vector<int>& shiftAfter, std::vector<chart::Diagnostic>* errors);
// Runs FR-003 and FR-005..FR-008 on `newText` (the head's text with `replaced` blocks changed) and keeps the candidate.
StageOutcome stageText(ws::WorkspaceService& service, CandidateFlow& flow, const ws::Snapshot& head, std::string_view headText,
                       const std::string& newText, const std::vector<Replaced>& replaced, const Scope& scope,
                       const std::set<std::string>& fields, CandidateSource source, const std::string& tool, const std::string& note);

inline constexpr Tick kSongEnd = std::numeric_limits<Tick>::max();

}  // namespace mg::orch::chartpatch::detail
