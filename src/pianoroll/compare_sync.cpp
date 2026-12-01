// Side-by-side roll synchronization (MG-499). See include/midigenesis/pianoroll/compare_sync.h.
#include "midigenesis/pianoroll/compare_sync.h"

#include <unordered_set>

namespace mg::roll {

Viewport syncViewport(const Viewport& source, const Viewport& target) {
    Viewport v = target;
    v.scrollX = source.scrollX;
    v.scrollY = source.scrollY;
    v.zoom = source.zoom;
    v.rowHeight = source.rowHeight;
    return v;
}

MappedSelection mapSelection(const std::vector<StableId>& selected, const Scene& otherSide) {
    MappedSelection m;
    std::unordered_set<StableId> seen;
    for (StableId id : selected) {
        if (!seen.insert(id).second) continue;
        if (otherSide.findNote(id)) m.ids.push_back(id);
        else m.withoutMatch.push_back(id);
    }
    return m;
}

Status ReadOnlyEditSink::submit(const NoteEdit&, const EditScope&) {
    ++refused_;
    return Status::fail("pianoroll.read_only", kReadOnlyCompareMessage);
}

Status ReadOnlyEditSink::submitExpression(const ExpressionEdit&, const EditScope&) {
    ++refused_;
    return Status::fail("pianoroll.read_only", kReadOnlyCompareMessage);
}

}  // namespace mg::roll
