#pragma once
// MG-530 custom piano accessibility: the notes of the layered roll as an ordered, bounded list of accessible items and
// their spoken wording. Qt-free, part of mg_core. Derived view state only: building the list never changes the scene,
// the layer order, the viewport, the scope or the selection, and nothing is persisted. The Qt layer (src/gui/
// pianoroll_accessible.*) exposes each entry as a child of the roll's accessibility interface.
#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/core/region_locks.h"
#include "midigenesis/core/score.h"
#include "midigenesis/core/time.h"
#include "midigenesis/pianoroll/edit.h"
#include "midigenesis/pianoroll/hittest.h"
#include "midigenesis/pianoroll/scene.h"
#include "midigenesis/pianoroll/viewport.h"

namespace mg::roll {

// At most this many notes in view are listed (earliest first); the note cursor is always added.
inline constexpr std::size_t kMaxAccessibleNotes = 512;

struct NoteStates {
    bool cursor = false;       // the keyboard note cursor (MG-419)
    bool selected = false;
    bool locked = false;       // note lock or track lock
    bool context = false;      // track outside the edit scope: shown, not editable
    bool outsideView = false;  // only the cursor note can be listed while outside the view
    bool operator==(const NoteStates&) const = default;
};

struct NoteWording {
    const TimeMap* timeMap = nullptr;  // null: positions and lengths in ticks only
    int trackNumber = 0;               // 1-based song order; 0 = unknown
    std::string trackName;
    bool drumNames = false;            // MG-426 drum lanes on this track: add the GM percussion name
};

// Track number (song order), name (from `song` when given) and drum naming for `trackId`.
NoteWording noteWording(const Scene& scene, const Composition* song, StableId trackId, const TimeMap* map, bool pitchView);

// "bar 3 beat 2" (1-based, meter-aware) plus ", tick 240" when the start is not on a beat; "tick 5" without a map.
std::string positionWords(Tick start, const TimeMap* map);
// Beats of the meter in force at `start`, whole or reduced fraction, then the ticks: "1 beat (480 ticks)",
// "1/2 beat (240 ticks)", "3 1/2 beats (1680 ticks)"; "7 ticks" without a map.
std::string lengthWords(Tick duration, Tick start, const TimeMap* map);
// "C4 (60)[ Acoustic Snare], bar 1 beat 1, length 1 beat (480 ticks), velocity 96, track 1 Piano[, note cursor]
// [, selected][, locked][, context, not editable][, outside the view]".
std::string describeNote(const NoteItem& n, const NoteWording& w, const NoteStates& s);

// MG-2522: the region lock (MG-443) that protects a note, in words. A note is protected when the lock covers its track,
// names notes among its kinds and its sounding interval [start, start + max(duration, 1)) overlaps the lock's range (the
// rule of the edit path). A full lock (aspect "all") wins over time and edit locks; among equals the first by id.
struct RegionLockState {
    bool protects = false;
    bool full = false;   // aspect "all": the note is read-only
    std::string words;   // "locked by a region lock: <reason>", "start and length locked by a region lock: <reason>",
                         // "pitch and velocity locked by a region lock: <reason>"; empty when not protected
};
RegionLockState regionLockState(const std::vector<RegionLock>& locks, const NoteItem& n);

struct AccessibleNote {
    StableId noteId = 0;
    StableId trackId = 0;
    NoteStates states;
    PixelRect rect;  // drawn note rectangle in view pixels (may extend past the view edges)
    bool operator==(const AccessibleNote&) const = default;
};

struct AccessibleNoteList {
    std::vector<AccessibleNote> notes;  // start, pitch descending, track ID, note ID; an extra cursor entry last
    std::size_t inView = 0;             // notes in view before the cap
    std::size_t listed = 0;             // min(inView, cap): notes in view that are listed in order
    bool capped = false;                // inView > cap
};

// Notes of visible layers whose drawn rectangle intersects the view. `selected` must be ascending.
AccessibleNoteList accessibleNotes(const Scene& scene, const LayerOrder& order, const Viewport& vp, const EditScope& scope,
                                   const std::vector<StableId>& selected, StableId cursor,
                                   std::size_t cap = kMaxAccessibleNotes);

// "Note cursor: <words>." or "No note cursor." then " 2 notes selected. Active track: <words>. 5 notes in view."
// (";" "first 512 listed" when capped).
std::string accessibleSummary(const AccessibleNoteList& list, std::string_view cursorWords, std::size_t selectedCount,
                              std::string_view activeTrackWords);

// MG-530 Alt+Down / Alt+Up: the next (step > 0) or previous visible, editable track in song order, wrapping; when
// `from` is not a candidate, the first (or last). 0 when there is no candidate.
StableId nextEditableLayer(const Scene& scene, const LayerOrder& order, StableId from, int step);

}  // namespace mg::roll
