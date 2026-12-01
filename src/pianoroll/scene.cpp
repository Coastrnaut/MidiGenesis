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
    bands_.assign((kMaxPitch + 1) / kBandPitches, Band{});
    maxDuration_ = 0;
    for (std::size_t i = 0; i < items.size(); ++i) {
        Band& b = bands_[std::size_t(items[i].pitch / kBandPitches)];
        if (b.idx.size() % kBlock == 0) b.blockMaxEnd.push_back(0);
        b.idx.push_back(std::uint32_t(i));
        b.blockMaxEnd.back() = std::max(b.blockMaxEnd.back(), items[i].end());
        b.maxDuration = std::max(b.maxDuration, items[i].duration);
        maxDuration_ = std::max(maxDuration_, items[i].duration);
    }
}

void IntervalIndex::query(const std::vector<NoteItem>& items, TickRange r, PitchRange p,
                          std::vector<std::uint32_t>& out, std::size_t* examined) const {
    std::size_t ex = 0;
    if (!r.empty() && !items.empty() && p.low <= p.high && !bands_.empty()) {
        const std::size_t first = out.size();
        const int b0 = std::max(p.low, kMinPitch) / kBandPitches, b1 = std::min(p.high, kMaxPitch) / kBandPitches;
        int contributing = 0;
        for (int bi = b0; bi <= b1; ++bi) {
            const Band& band = bands_[std::size_t(bi)];
            if (band.idx.empty()) continue;
            // Candidates: start < r.end and start > r.begin - longest note of the band (an item starting earlier
            // cannot reach r.begin). Blocks whose maximum end does not pass r.begin are skipped whole.
            auto hiIt = std::lower_bound(band.idx.begin(), band.idx.end(), r.end,
                                         [&items](std::uint32_t k, Tick t) { return items[k].start < t; });
            const std::size_t hi = std::size_t(hiIt - band.idx.begin());
            const Tick lowStart = r.begin - band.maxDuration;
            auto loIt = std::upper_bound(band.idx.begin(), hiIt, lowStart,
                                         [&items](Tick t, std::uint32_t k) { return t < items[k].start; });
            std::size_t i = std::size_t(loIt - band.idx.begin());
            const std::size_t before = out.size();
            while (i < hi) {
                const std::size_t b = i / kBlock;
                const std::size_t blockEnd = std::min(hi, (b + 1) * kBlock);
                if (band.blockMaxEnd[b] <= r.begin) {
                    i = blockEnd;
                    continue;
                }
                for (; i < blockEnd; ++i) {
                    ++ex;
                    const NoteItem& n = items[band.idx[i]];
                    if (n.end() > r.begin && n.pitch >= p.low && n.pitch <= p.high) out.push_back(band.idx[i]);
                }
            }
            contributing += out.size() > before ? 1 : 0;
        }
        if (contributing > 1) std::sort(out.begin() + std::ptrdiff_t(first), out.end());  // ascending = draw order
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
    // MG-430: O(1) identity lookups (built after validation below would not change their content).
    s.trackIndex_.reserve(s.tracks_.size());
    s.noteIndex_.reserve(s.noteCount_);
    for (std::size_t t = 0; t < s.tracks_.size(); ++t) {
        s.trackIndex_.emplace(s.tracks_[t].trackId, std::uint32_t(t));
        for (std::size_t i = 0; i < s.tracks_[t].items.size(); ++i)
            s.noteIndex_.emplace(s.tracks_[t].items[i].noteId, NoteLoc{std::uint32_t(t), std::uint32_t(i)});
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
    const auto it = trackIndex_.find(trackId);
    return it == trackIndex_.end() ? nullptr : &tracks_[it->second];
}

const NoteItem* Scene::findNote(StableId noteId) const {
    const auto it = noteIndex_.find(noteId);
    return it == noteIndex_.end() ? nullptr : &tracks_[it->second.track].items[it->second.index];
}

}  // namespace mg::roll
