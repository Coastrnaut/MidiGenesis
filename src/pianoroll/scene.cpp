// Layered piano roll scene and interval index (MG-407). Qt-free.
#include "midigenesis/pianoroll/scene.h"

#include <algorithm>
#include <string>

namespace mg::roll {

namespace {
bool itemLess(const NoteItem& a, const NoteItem& b) {
    if (a.start != b.start) return a.start < b.start;
    if (a.pitch != b.pitch) return a.pitch < b.pitch;
    return a.noteId < b.noteId;
}
}  // namespace

void IntervalIndex::build(const std::vector<NoteItem>& items) {
    blockMaxEnd_.assign((items.size() + kBlock - 1) / kBlock, 0);
    maxDuration_ = 0;
    for (std::size_t i = 0; i < items.size(); ++i) {
        auto& m = blockMaxEnd_[i / kBlock];
        m = std::max(m, items[i].end());
        maxDuration_ = std::max(maxDuration_, items[i].duration);
    }
}

void IntervalIndex::query(const std::vector<NoteItem>& items, TickRange r, PitchRange p,
                          std::vector<std::uint32_t>& out, std::size_t* examined) const {
    std::size_t ex = 0;
    if (!r.empty() && !items.empty() && p.low <= p.high) {
        // Candidates: start < r.end (upper bound) and start > r.begin - maxDuration (an item starting earlier
        // cannot reach r.begin). Blocks whose maximum end does not pass r.begin are skipped whole.
        auto hiIt = std::lower_bound(items.begin(), items.end(), r.end,
                                     [](const NoteItem& n, Tick t) { return n.start < t; });
        const std::size_t hi = std::size_t(hiIt - items.begin());
        const Tick lowStart = r.begin - maxDuration_;
        auto loIt = std::upper_bound(items.begin(), hiIt, lowStart,
                                     [](Tick t, const NoteItem& n) { return t < n.start; });
        std::size_t i = std::size_t(loIt - items.begin());
        while (i < hi) {
            const std::size_t b = i / kBlock;
            const std::size_t blockEnd = std::min(hi, (b + 1) * kBlock);
            if (blockMaxEnd_[b] <= r.begin) {
                i = blockEnd;
                continue;
            }
            for (; i < blockEnd; ++i) {
                ++ex;
                const NoteItem& n = items[i];
                if (n.end() > r.begin && n.pitch >= p.low && n.pitch <= p.high) out.push_back(std::uint32_t(i));
            }
        }
    }
    if (examined) *examined = ex;
}

Result<Scene> Scene::build(const Composition& song, std::size_t maxNotes) {
    Scene s;
    std::vector<StableId> trackIds, noteIds;
    std::size_t total = 0;
    for (const auto& t : song.tracks) total += t.notes.size();
    if (total > maxNotes)
        return Result<Scene>::fail("pianoroll.too_many_notes",
                                   std::to_string(total) + " notes exceed the scene bound of " + std::to_string(maxNotes));
    noteIds.reserve(total);
    s.tracks_.reserve(song.tracks.size());
    for (const auto& t : song.tracks) {
        trackIds.push_back(t.id);
        TrackItems ti;
        ti.trackId = t.id;
        ti.trackLocked = t.locked;
        ti.channel = t.channel;  // MG-426
        ti.role = t.role;
        ti.items.reserve(t.notes.size());
        for (const auto& n : t.notes) {
            if (n.duration <= 0 || n.pitch < kMinPitch || n.pitch > kMaxPitch || n.start < 0 || n.start > kMaxTick - n.duration) {
                ++s.rejected_;
                continue;
            }
            noteIds.push_back(n.id);
            ti.items.push_back({n.id, t.id, n.start, n.duration, n.pitch, n.velocity, n.locked || t.locked});
            s.endTick_ = std::max(s.endTick_, n.end());
        }
        std::sort(ti.items.begin(), ti.items.end(), itemLess);
        ti.index.build(ti.items);
        s.noteCount_ += ti.items.size();
        s.tracks_.push_back(std::move(ti));
    }
    std::sort(trackIds.begin(), trackIds.end());
    if (auto d = std::adjacent_find(trackIds.begin(), trackIds.end()); d != trackIds.end())
        return Result<Scene>::fail("pianoroll.duplicate_track_id", "track id " + std::to_string(*d) + " appears twice");
    std::sort(noteIds.begin(), noteIds.end());
    if (auto d = std::adjacent_find(noteIds.begin(), noteIds.end()); d != noteIds.end())
        return Result<Scene>::fail("pianoroll.duplicate_note_id", "note id " + std::to_string(*d) + " appears twice");
    return s;
}

const TrackItems* Scene::track(StableId trackId) const {
    for (const auto& t : tracks_)
        if (t.trackId == trackId) return &t;
    return nullptr;
}

const NoteItem* Scene::findNote(StableId noteId) const {
    for (const auto& t : tracks_)
        for (const auto& n : t.items)
            if (n.noteId == noteId) return &n;
    return nullptr;
}

}  // namespace mg::roll
