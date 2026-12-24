#pragma once
// Section move detection for history (MG-1643 AC-3). Contract:
// specs/1643-mg-1643-song-workspace-musician-present-part-2-of-2/contracts/recovery-and-history.md.
// A version made by moving a section (MG-437 move, which keeps note ids and shifts them) shows in the identity diff
// (MG-383) as many moved notes. detectSectionMoves recognises it: the two versions hold the same sections (label, bars,
// type), only their order changed, and every note shift of the version is explained by that reorder (each note, control
// and chord of a section shifted by exactly that section's offset). The moved sections are the fewest that leave their
// place (the rest keep their relative order; on a tie the earlier one is named), each with its old and new 1-based start
// bar and the notes it carries. Anything else gives no move and the history entry stays as before. Pure; reads only;
// VersionDiff and `studio branch diff` output are unchanged. Part of mg_core: no Qt, no network.
#include <cstddef>
#include <string>
#include <vector>

#include "midigenesis/workspace/envelope.h"
#include "midigenesis/workspace/version_diff.h"

namespace mg::ws {

struct SectionMove {
    std::string label;
    int fromBar = 0, toBar = 0;  // 1-based start bars before and after
    std::size_t notes = 0;       // notes the section carried
    bool operator==(const SectionMove&) const = default;
};

// Moves in the older version's section order; empty when the version is not a section reorder. With `rest`, the
// changes of the version that the moves do not explain (the identity diff of the moved older version against `to`).
std::vector<SectionMove> detectSectionMoves(const RevisionEnvelope& from, const RevisionEnvelope& to, VersionDiff* rest = nullptr);

// "Moved section '<label>' from bar <a> to bar <b> (<n> notes)".
std::string sectionMoveText(const SectionMove& m);

}  // namespace mg::ws
