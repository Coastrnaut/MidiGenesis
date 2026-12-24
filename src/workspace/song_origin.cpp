// Song origin label and history comparison (MG-1642 AC-2). Contract:
// specs/1642-mg-1642-song-workspace-musician-present-part-1-of-2/contracts/history-and-merge.md (research R3).
#include "midigenesis/workspace/song_origin.h"

#include <limits>
#include <set>

#include "midigenesis/core/json.h"
#include "midigenesis/workspace/revision_graph.h"
#include "midigenesis/workspace/utc_time.h"

namespace mg::ws {

Result<SongLabel> songLabel(StoreReader& reader) {
    auto events = reader.events(static_cast<std::size_t>(std::numeric_limits<std::int32_t>::max()));
    if (!events.ok()) return events.error();
    SongLabel label;
    label.text = "Original";
    std::size_t restored = 0;
    for (const auto& e : events.value()) {  // newest first
        if (e.kind != "workspace.restored") continue;
        if (++restored > 1) {
            label.fromRestoredCopy = true;
            break;
        }
        label.origin = SongOrigin::Restored;
        auto payload = Json::parse(e.payload);
        if (payload.ok()) {
            if (payload.value()["backup"].isString()) label.backupId = payload.value()["backup"].asString();
            if (payload.value()["backupCreatedAt"].isString())
                if (auto t = parseUtc(payload.value()["backupCreatedAt"].asString()); t.ok()) label.backupCreatedAt = t.value();
        }
    }
    if (label.origin == SongOrigin::Restored)
        label.text = "Restored copy of backup " + label.backupId + ", made " + formatUtc(label.backupCreatedAt) +
                     (label.fromRestoredCopy ? ", from a restored copy" : "");
    return label;
}

namespace {

struct Side {
    std::string song;
    std::vector<RevisionRecord> versions;  // ascending sequence
};

Result<Side> sideOf(WorkspaceStore& store) {
    auto rd = store.read();
    if (!rd.ok()) return rd.error();
    auto ws = rd.value()->workspace();
    if (!ws.ok()) return ws.error();
    if (!ws.value()) return Result<Side>::fail("ws.compare.unrelated", "a store holds no song");
    auto graph = RevisionGraph::load(*rd.value());
    if (!graph.ok()) return graph.error();
    return Side{ws.value()->id.str(), graph.value().records()};
}

}  // namespace

Result<HistoryComparison> compareHistories(WorkspaceStore& first, WorkspaceStore& second) {
    auto a = sideOf(first);
    if (!a.ok()) return a.error();
    auto b = sideOf(second);
    if (!b.ok()) return b.error();
    if (a->song != b->song) return Result<HistoryComparison>::fail("ws.compare.unrelated", "the two songs are not copies of one song");
    std::set<RevisionId> inA, inB;
    for (const auto& r : a->versions) inA.insert(r.id);
    for (const auto& r : b->versions) inB.insert(r.id);
    HistoryComparison out;
    for (const auto& r : a->versions) (inB.count(r.id) ? out.shared : out.onlyFirst).push_back(r.id);
    for (const auto& r : b->versions)
        if (!inA.count(r.id)) out.onlySecond.push_back(r.id);
    return out;
}

}  // namespace mg::ws
