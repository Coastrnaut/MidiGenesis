#pragma once
// Side-by-side roll synchronization (MG-499). Contract: specs/499-mg-499-side-by-side-roll/contracts/side-by-side.md.
// Two read-only rolls show the base version and a candidate. Moving one view (scroll, time zoom, row zoom) moves the
// other to exactly the same ticks and pitches; its own size is kept. Selecting notes in one view selects the same
// stable note IDs in the other where they exist; notes only on one side (added or removed) have no counterpart and are
// reported, never guessed. Pure view state: no song, candidate or workspace is read or written here. Part of mg_core.
#include <vector>

#include "midigenesis/core/score.h"
#include "midigenesis/pianoroll/edit.h"
#include "midigenesis/pianoroll/scene.h"
#include "midigenesis/pianoroll/viewport.h"

namespace mg::roll {

enum class CompareSide { Base, Candidate };

// `target` with `source`'s scroll, zoom and row height; width and height of `target` are kept.
Viewport syncViewport(const Viewport& source, const Viewport& target);

struct MappedSelection {
    std::vector<StableId> ids;           // selected IDs present on the other side (input order, unique)
    std::vector<StableId> withoutMatch;  // selected IDs absent on the other side
};
// Maps a selection made on one side to the other side's scene (by stable note ID).
MappedSelection mapSelection(const std::vector<StableId>& selected, const Scene& otherSide);

inline constexpr const char* kReadOnlyCompareMessage =
    "This view compares versions and cannot be edited; promote the candidate to change the song.";

// The edit sink of a comparison roll: every note or controller edit is refused (pianoroll.read_only) and counted.
class ReadOnlyEditSink : public EditSink {
public:
    Status submit(const NoteEdit&, const EditScope&) override;
    Status submitExpression(const ExpressionEdit&, const EditScope&) override;
    int refused() const { return refused_; }

private:
    int refused_ = 0;
};

}  // namespace mg::roll
