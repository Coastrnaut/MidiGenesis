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

#include "midigenesis/analysis/findings.h"
#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"
#include "midigenesis/timeline/range.h"

namespace mg::midi {
struct ImportReport;
}

namespace mg::shell {

inline constexpr int kInspectorMaxTranspose = 24;

struct InspectorSelection {
    std::vector<StableId> tracks;  // sorted unique
    StableId activeTrack = 0;      // 0 = none
    std::optional<tl::RangeScope> range;
    std::vector<StableId> notes;   // sorted unique
    bool barsFirst = false;        // MG-4079: the range was chosen after the notes, so it is described instead of them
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

// ---------------- MG-1055 (Round 8 F13-b): inspector findings ----------------
// Findings of one published song, computed once (inspect() is unchanged and never computes them):
//  - note.hanging (hard): one per import.dangling_note_on warning of the SMF import report, located at the closed note
//    when exactly one note starts at the warning's tick and ends at its track's last note end, else song-wide at the
//    tick (extra smf_track); repair preview extra "repair" {kind "set_end", note_id, from_end, end_tick, text} with the
//    end at the next onset of the same pitch in the track, else start + one beat; never applied. Without a report
//    (a .mgproj or workspace song) one not_estimable finding, song-wide, no ticks.
//  - register.clash (advisory): per pair of pitched tracks (not Drums/Percussion, not channel 10) and declared section
//    (or [0, last note end) without sections) whose sounding pitch ranges over the co-sounding time overlap by at least
//    kClashMinOverlap semitones while both sound for at least kClashMinShare of the section. Measured, never "wrong".
// Order: hanging notes, then clashes (section, track pair). Deterministic, read-only.
inline constexpr int kClashMinOverlap = 7;
inline constexpr double kClashMinShare = 0.25;
std::vector<analysis::Finding> inspectorFindings(const Composition& song, const midi::ImportReport* report);
// The findings that overlap the selection (the inspect() precedence: notes by id, else the range by tick span (the range first with barsFirst), else
// the selected/active tracks plus song-wide findings; nothing selected = all), hard first, otherwise in input order.
std::vector<analysis::Finding> findingsForSelection(const Composition& song, const std::vector<analysis::Finding>& findings,
                                                    const InspectorSelection& selection);

}  // namespace mg::shell
