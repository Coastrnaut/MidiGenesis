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

namespace {
bool skippedNote(const Note& n) {
    return n.duration <= 0 || n.pitch < kMinPitch || n.pitch > kMaxPitch || n.start < 0 || n.start > kMaxTick - n.duration;
}

std::size_t slotOf(StableId id, std::size_t mask) {  // splitmix64 finalizer
    std::uint64_t x = id + 0x9E3779B97F4A7C15ull;
    x = (x ^ (x >> 30)) * 0xBF58476D1CE4E5B9ull;
    x = (x ^ (x >> 27)) * 0x94D049BB133111EBull;
    return std::size_t(x ^ (x >> 31)) & mask;
}

TrackItems buildTrack(const Track& t) {
    TrackItems ti;
    ti.trackId = t.id;
    ti.trackLocked = t.locked;
    ti.channel = t.channel;  // MG-426
    ti.role = t.role;
    struct Keyed {
        NoteItem item;
        std::uint32_t source;
    };
    std::vector<Keyed> keyed;
    keyed.reserve(t.notes.size());
    ti.sourceOrder.assign(t.notes.size(), kSkippedNote);
    for (std::size_t i = 0; i < t.notes.size(); ++i) {
        const Note& n = t.notes[i];
        if (skippedNote(n)) {
            ++ti.skipped;
            continue;
        }
        keyed.push_back({{n.id, t.id, n.start, n.duration, n.pitch, n.velocity, n.locked || t.locked}, std::uint32_t(i)});
        ti.endTick = std::max(ti.endTick, n.end());
    }
    std::sort(keyed.begin(), keyed.end(), [](const Keyed& a, const Keyed& b) { return itemLess(a.item, b.item); });
    ti.items.reserve(keyed.size());
    for (std::size_t k = 0; k < keyed.size(); ++k) {
        ti.sourceOrder[keyed[k].source] = std::uint32_t(k);
        ti.items.push_back(keyed[k].item);
    }
    ti.index.build(ti.items);
    return ti;
}

// True when building `t` again would give exactly `prev` (same id, lock, channel, role, and every kept note field of
// every note in the same song order, skipped notes still skipped).
bool sameSource(const Track& t, const TrackItems& prev) {
    if (prev.trackId != t.id || prev.trackLocked != t.locked || prev.channel != t.channel || prev.role != t.role ||
        prev.sourceOrder.size() != t.notes.size())
        return false;
    for (std::size_t i = 0; i < t.notes.size(); ++i) {
        const Note& n = t.notes[i];
        const std::uint32_t k = prev.sourceOrder[i];
        const bool skip = skippedNote(n);
        if (k == kSkippedNote) {
            if (!skip) return false;
            continue;
        }
        if (skip || k >= prev.items.size()) return false;
        const NoteItem& it = prev.items[k];
        if (it.noteId != n.id || it.start != n.start || it.duration != n.duration || it.pitch != n.pitch ||
            it.velocity != n.velocity || it.locked != (n.locked || t.locked))
            return false;
    }
    return true;
}
}  // namespace

Result<Scene> Scene::build(const Composition& song, std::size_t maxNotes) { return assemble(song, nullptr, maxNotes); }

Result<Scene> Scene::rebuild(const Composition& song, const Scene& previous, std::size_t maxNotes) {
    return assemble(song, &previous, maxNotes);
}

Result<Scene> Scene::assemble(const Composition& song, const Scene* previous, std::size_t maxNotes) {
    Scene s;
    std::vector<StableId> trackIds;
    std::size_t total = 0;
    for (const auto& t : song.tracks) total += t.notes.size();
    if (total > maxNotes)
        return Result<Scene>::fail("pianoroll.too_many_notes",
                                   std::to_string(total) + " notes exceed the scene bound of " + std::to_string(maxNotes));
    s.tracks_.reserve(song.tracks.size());
    std::vector<char> reusedTrack;  // per track of `s`: copied from the same track id of `previous`
    reusedTrack.reserve(song.tracks.size());
    for (const auto& t : song.tracks) {
        trackIds.push_back(t.id);
        const TrackItems* prev = previous ? previous->track(t.id) : nullptr;
        if (prev && sameSource(t, *prev)) {
            s.tracks_.push_back(*prev);
            ++s.reused_;
            reusedTrack.push_back(1);
        } else {
            s.tracks_.push_back(buildTrack(t));
            reusedTrack.push_back(0);
        }
        const TrackItems& ti = s.tracks_.back();
        s.rejected_ += ti.skipped;
        s.endTick_ = std::max(s.endTick_, ti.endTick);
        s.noteCount_ += ti.items.size();
    }
    // MG-430: O(1) identity lookups. MG-551 follow-up: one flat table, which also detects a repeated note id.
    s.trackIndex_.reserve(s.tracks_.size());
    for (std::size_t t = 0; t < s.tracks_.size(); ++t) s.trackIndex_.emplace(s.tracks_[t].trackId, std::uint32_t(t));
    std::size_t cap = 16;
    while (cap < 2 * s.noteCount_) cap <<= 1;
    const std::size_t mask = cap - 1;
    if (previous && s.adoptIdentity(*previous, cap, reusedTrack)) return s;
    s.noteSlots_.assign(cap, NoteSlot{});
    bool repeatedNote = false;
    for (std::size_t t = 0; t < s.tracks_.size(); ++t) {
        const auto& items = s.tracks_[t].items;
        for (std::size_t i = 0; i < items.size(); ++i) {
            const StableId id = items[i].noteId;
            const NoteLoc loc{std::uint32_t(t), std::uint32_t(i)};
            if (id == 0) {
                if (s.hasZeroId_) repeatedNote = true;
                else s.zeroLoc_ = loc;
                s.hasZeroId_ = true;
                continue;
            }
            std::size_t k = slotOf(id, mask);
            while (s.noteSlots_[k].id != 0 && s.noteSlots_[k].id != id) k = (k + 1) & mask;
            if (s.noteSlots_[k].id == id) {
                repeatedNote = true;  // the first occurrence keeps the slot (as the node map did)
                continue;
            }
            s.noteSlots_[k] = {id, loc};
        }
    }
    std::sort(trackIds.begin(), trackIds.end());
    if (auto d = std::adjacent_find(trackIds.begin(), trackIds.end()); d != trackIds.end())
        return Result<Scene>::fail("pianoroll.duplicate_track_id", "track id " + std::to_string(*d) + " appears twice");
    if (repeatedNote) {  // name the smallest repeated id, as before
        std::vector<StableId> noteIds;
        noteIds.reserve(s.noteCount_);
        for (const auto& ti : s.tracks_)
            for (const auto& it : ti.items) noteIds.push_back(it.noteId);
        std::sort(noteIds.begin(), noteIds.end());
        if (auto d = std::adjacent_find(noteIds.begin(), noteIds.end()); d != noteIds.end())
            return Result<Scene>::fail("pianoroll.duplicate_note_id", "note id " + std::to_string(*d) + " appears twice");
    }
    return s;
}

// MG-551 follow-up: after an edit that keeps every track's note ids (move, transpose, velocity, lock), the identity
// table of `previous` is copied and only the entries of the rebuilt tracks are re-pointed. Taken only when the tracks
// are the same in the same order with the same note counts, neither scene has a note id 0, and every note of a rebuilt
// track claims a distinct note of the same track of `previous` (so the id sets are equal and, `previous` having been
// built without repeated ids, none repeats now). Otherwise false: the caller builds the table from scratch.
bool Scene::adoptIdentity(const Scene& previous, std::size_t cap, const std::vector<char>& reusedTrack) {
    if (previous.noteSlots_.size() != cap || previous.hasZeroId_ || previous.tracks_.size() != tracks_.size()) return false;
    for (std::size_t t = 0; t < tracks_.size(); ++t)
        if (previous.tracks_[t].trackId != tracks_[t].trackId || previous.tracks_[t].items.size() != tracks_[t].items.size())
            return false;
    const std::size_t mask = cap - 1;
    std::vector<std::uint8_t> claimed;
    std::vector<std::size_t> slotOfItem;
    std::vector<std::pair<std::size_t, std::vector<std::size_t>>> repoint;  // rebuilt track -> slot of each item
    for (std::size_t t = 0; t < tracks_.size(); ++t) {
        if (reusedTrack[t]) continue;  // a copy of the same track of `previous`: its entries stay valid
        const auto& items = tracks_[t].items;
        claimed.assign(items.size(), 0);
        slotOfItem.assign(items.size(), 0);
        for (std::size_t i = 0; i < items.size(); ++i) {  // read-only pass over the previous table
            const StableId id = items[i].noteId;
            if (id == 0) return false;
            std::size_t k = slotOf(id, mask);
            while (previous.noteSlots_[k].id != 0 && previous.noteSlots_[k].id != id) k = (k + 1) & mask;
            const NoteSlot& slot = previous.noteSlots_[k];
            if (slot.id != id || slot.loc.track != t || slot.loc.index >= claimed.size() || claimed[slot.loc.index]) return false;
            claimed[slot.loc.index] = 1;
            slotOfItem[i] = k;
        }
        repoint.emplace_back(t, slotOfItem);
    }
    noteSlots_ = previous.noteSlots_;
    for (const auto& [t, ks] : repoint)
        for (std::size_t i = 0; i < ks.size(); ++i) noteSlots_[ks[i]].loc.index = std::uint32_t(i);
    return true;
}

const TrackItems* Scene::track(StableId trackId) const {
    const auto it = trackIndex_.find(trackId);
    return it == trackIndex_.end() ? nullptr : &tracks_[it->second];
}

const NoteItem* Scene::findNote(StableId noteId) const {
    if (noteId == 0) return hasZeroId_ ? &tracks_[zeroLoc_.track].items[zeroLoc_.index] : nullptr;
    if (noteSlots_.empty()) return nullptr;
    const std::size_t mask = noteSlots_.size() - 1;
    for (std::size_t k = slotOf(noteId, mask);; k = (k + 1) & mask) {
        const NoteSlot& slot = noteSlots_[k];
        if (slot.id == noteId) return &tracks_[slot.loc.track].items[slot.loc.index];
        if (slot.id == 0) return nullptr;
    }
}

}  // namespace mg::roll
