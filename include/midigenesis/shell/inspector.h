#pragma once
// Studio 2.0 context inspector (MG-398). Qt-free, network-free (mg_core).
// Contract: specs/398-mg-398-context-inspector/contracts/inspector-contract.md.
//
// inspect() describes what the window's single shared selection (tl::SharedSelection: tracks with an active track,
// one range, note IDs) points at in the published song: notes (when any selected note exists), else the range, else the
// active track, else nothing - with properties and lock lines as text. The inspector holds no selection and no copy of
// the song. applyInspectorEdit() is the pure song operation of one inspector edit (all-or-nothing, the song unchanged on
// every refusal); the studio commits it through StudioDocument::apply, i.e. one undo step and, in a song workspace, one
// compare-and-commit version whose service re-checks locks and the base revision.
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"
#include "midigenesis/timeline/range.h"

namespace mg::shell {

inline constexpr int kInspectorMaxTranspose = 24;

struct InspectorSelection {
    std::vector<StableId> tracks;  // sorted unique
    StableId activeTrack = 0;      // 0 = none
    std::optional<tl::RangeScope> range;
    std::vector<StableId> notes;   // sorted unique
};

enum class InspectKind : std::uint8_t { Nothing, Track, Notes, Range };
std::string_view inspectKindId(InspectKind k);  // nothing | track | notes | range

struct InspectorRow {
    std::string id;     // stable row id, e.g. "velocity"
    std::string label;  // "Velocity"
    std::string value;  // "64-100"
    bool locked = false;
    bool operator==(const InspectorRow&) const = default;
};

struct Inspection {
    InspectKind kind = InspectKind::Nothing;
    std::string title;                     // "Nothing selected", "3 notes in 2 tracks", "Bars 5-8", "Track Bass"
    std::vector<InspectorRow> rows;
    std::vector<std::string> lockLines;    // lock state as text
    std::vector<StableId> notes;           // selected notes that exist (Notes kind)
    std::size_t missingNotes = 0;          // selected IDs no longer in the song
    std::size_t lockedNotes = 0;           // locked, on a locked track or under a region lock covering notes
    StableId trackId = 0;                  // active track (any kind) when it exists
    bool trackLocked = false;
    std::string rangeLine;                 // range summary when notes are inspected and a range is also selected
    bool canEditNotes = false;
    std::string notesReason;               // why note edits are unavailable
    bool canEditTrack = false;             // an active track exists (rename/instrument refused while locked)
    std::string trackReason;
};

Inspection inspect(const Composition& song, const InspectorSelection& selection);

enum class InspectorEditKind : std::uint8_t {
    SetVelocity, Transpose, LockNotes, UnlockNotes, RenameTrack, SetInstrument, LockTrack, UnlockTrack
};

struct InspectorEdit {
    InspectorEditKind kind = InspectorEditKind::SetVelocity;
    std::vector<StableId> notes;  // note kinds
    StableId track = 0;           // track kinds
    int value = 0;                // velocity 1..127, semitones -24..+24 (not 0), program 0..127
    std::string text;             // RenameTrack
};

// Codes: inspector.empty, inspector.range, inspector.missing, inspector.note_locked, inspector.track_locked,
// inspector.region_locked, inspector.no_change; MG-438 track.* codes for rename and instrument.
Status applyInspectorEdit(Composition& song, const InspectorEdit& edit);
// "Set velocity of 3 notes to 96", "Transpose 3 notes by +2", "Lock 3 notes", "Unlock 1 note",
// "Rename track to 'Bass 2'", "Set instrument to 33", "Lock track", "Unlock track".
std::string inspectorEditLabel(const InspectorEdit& edit);

}  // namespace mg::shell
