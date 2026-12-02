#pragma once
// Layered piano roll: immutable musical scene and interval index (MG-407). Qt-free, part of mg_core.
// The scene is a derived read model of a Composition snapshot: building or querying it never mutates the song,
// and it is never persisted. A song change produces a new scene.
#include <cstddef>
#include <cstdint>
#include <unordered_map>
#include <vector>

#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"

namespace mg::roll {

inline constexpr int kMinPitch = 0;
inline constexpr int kMaxPitch = 127;
inline constexpr std::size_t kMaxSceneNotes = 2'000'000;
inline constexpr Tick kMaxTick = Tick(1) << 40;  // MG-408 tick domain 0..2^40; notes outside are rejected

struct NoteItem {
    StableId noteId = 0;
    StableId trackId = 0;
    Tick start = 0;
    Tick duration = 0;
    int pitch = 60;
    int velocity = 90;
    bool locked = false;  // note lock OR track lock
    Tick end() const { return start + duration; }
    bool operator==(const NoteItem&) const = default;
};

struct TickRange {  // half-open [begin, end)
    Tick begin = 0;
    Tick end = 0;
    bool empty() const { return end <= begin; }
    bool operator==(const TickRange&) const = default;  // MG-428
};

struct PitchRange {  // inclusive
    int low = kMinPitch;
    int high = kMaxPitch;
};

// Static interval index over one track's items (items sorted by (start, pitch, noteId)). MG-430: the items are
// partitioned into pitch bands of kBandPitches rows; within a band the item indices stay in start order, grouped in
// blocks of kBlock with their maximum end, and the band's longest duration bounds the earliest candidate start. A
// query visits only the bands intersecting the pitch range and, in each, only the start window
// (r.begin - longest, r.end), skipping blocks that end before r.begin. Results are exact and ascending.
class IntervalIndex {
public:
    static constexpr std::size_t kBlock = 64;
    static constexpr int kBandPitches = 8;  // MG-430: 16 bands over 0..127
    void build(const std::vector<NoteItem>& sortedItems);
    // Appends to `out` the indices (ascending) of items with start < r.end, end > r.begin and pitch in p.
    // `examined`, when given, receives the number of items whose fields were inspected.
    void query(const std::vector<NoteItem>& items, TickRange r, PitchRange p, std::vector<std::uint32_t>& out,
               std::size_t* examined = nullptr) const;
    Tick maxDuration() const { return maxDuration_; }

private:
    struct Band {
        std::vector<std::uint32_t> idx;  // item indices of this band, ascending (= start order)
        std::vector<Tick> blockMaxEnd;   // per kBlock entries of idx
        Tick maxDuration = 0;
    };
    std::vector<Band> bands_;  // (kMaxPitch + 1) / kBandPitches
    Tick maxDuration_ = 0;
};

inline constexpr std::uint32_t kSkippedNote = 0xFFFFFFFFu;  // MG-551 follow-up: sourceOrder entry of a skipped note

struct TrackItems {
    StableId trackId = 0;
    bool trackLocked = false;
    int channel = 0;                    // MG-426: copied from Track::channel (percussion classification)
    TrackRole role = TrackRole::Other;  // MG-426: copied from Track::role (channel-mismatch notice only)
    std::vector<NoteItem> items;  // sorted by (start, pitch, noteId): also the draw order (later = on top)
    IntervalIndex index;
    // MG-551 follow-up (incremental scene): for each note of the source track, in song order, its index in `items`
    // (kSkippedNote when it was skipped), plus this track's skipped count and latest end. Scene::rebuild compares a
    // track of the new song with these exactly and reuses the whole entry when nothing it was built from changed.
    std::vector<std::uint32_t> sourceOrder;
    std::size_t skipped = 0;
    Tick endTick = 0;
    void query(TickRange r, PitchRange p, std::vector<std::uint32_t>& out, std::size_t* examined = nullptr) const {
        index.query(items, r, p, out, examined);
    }
};

class Scene {
public:
    // Errors: pianoroll.duplicate_track_id, pianoroll.duplicate_note_id, pianoroll.too_many_notes.
    // Notes with duration <= 0, pitch outside 0..127, start < 0 or end > kMaxTick are skipped and counted in rejected().
    static Result<Scene> build(const Composition& song, std::size_t maxNotes = kMaxSceneNotes);
    // MG-551 follow-up (1M-note edits): the same scene as build(song, maxNotes), reusing every track of `previous` whose
    // source (track id, lock, channel, role and every note field the scene keeps, in song order) is exactly unchanged;
    // only the other tracks are sorted and indexed again. Same errors as build().
    static Result<Scene> rebuild(const Composition& song, const Scene& previous, std::size_t maxNotes = kMaxSceneNotes);
    std::size_t reusedTracks() const { return reused_; }  // tracks taken over from `previous` by the last rebuild

    const std::vector<TrackItems>& tracks() const { return tracks_; }  // song order
    const TrackItems* track(StableId trackId) const;     // MG-430: O(1) expected
    const NoteItem* findNote(StableId noteId) const;     // MG-430: O(1) expected
    std::size_t noteCount() const { return noteCount_; }
    std::size_t rejected() const { return rejected_; }
    Tick endTick() const { return endTick_; }

private:
    static Result<Scene> assemble(const Composition& song, const Scene* previous, std::size_t maxNotes);
    bool adoptIdentity(const Scene& previous, std::size_t cap, const std::vector<char>& reusedTrack);
    std::vector<TrackItems> tracks_;
    struct NoteLoc {
        std::uint32_t track = 0, index = 0;
    };
    // MG-551 follow-up: note identity as an open-addressing table (one allocation; built in a fraction of the time of a
    // node-based map for a million notes). Key 0 marks an empty slot; a note id 0 is kept aside.
    struct NoteSlot {
        StableId id = 0;
        NoteLoc loc;
    };
    std::vector<NoteSlot> noteSlots_;
    bool hasZeroId_ = false;
    NoteLoc zeroLoc_;
    std::unordered_map<StableId, std::uint32_t> trackIndex_;  // MG-430
    std::size_t noteCount_ = 0;
    std::size_t rejected_ = 0;
    std::size_t reused_ = 0;
    Tick endTick_ = 0;
};

}  // namespace mg::roll
