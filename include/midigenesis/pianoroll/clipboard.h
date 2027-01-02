#pragma once
// Layered piano roll: copy, paste and duplicate of note groups (MG-422). Qt-free, part of mg_core.
// A NoteClipboard is an in-memory snapshot of selected notes (never persisted, never the system clipboard). A paste is
// one EditKind::Create edit through the normal edit path (EditSink -> StudioDocument::apply, one undo step; one
// workspace version in workspace mode); the song allocates new stable IDs when the edit is applied. Notes keep their
// relative timing, pitch, length, velocity, release velocity (MG-5324) and articulation; the group keeps its offset within
// the bar. Target tracks come from an explicit TrackMapping: unmapped or unavailable targets refuse the whole paste (never
// re-targeted).
#include <cstdint>
#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/core/private_marks.h"
#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"
#include "midigenesis/pianoroll/edit.h"

namespace mg::roll {

struct ClipNote {
    StableId sourceTrack = 0;
    Tick offset = 0;  // from the group's earliest start (>= 0)
    Tick duration = 1;
    int pitch = 60;
    int velocity = 100;
    Articulation articulation = Articulation::Normal;
    int releaseVelocity = 0;  // MG-5324: as in Note; 0 = none
    bool operator==(const ClipNote&) const = default;
};

struct NoteClipboard {
    std::vector<ClipNote> notes;  // ordered by offset, pitch, source track, original note ID
    Tick inBarOffset = 0;         // earliest start minus the start of its bar
    int firstBar = 0, lastBar = 0;  // 0-based; lastBar = bar of (latest end - 1)
    std::vector<StableId> sourceTracks;  // ascending, distinct
    bool isPrivate = false;       // MG-4340: a copied note lies in a place that has a private mark in its song
    bool fromClosedSong = false;  // MG-4303: the song as a whole was closed to AI. pasteEdit marks the new notes for it too; a caller that knows for certain
                                  // that it pastes into the same song clears it first
    std::optional<std::string> source;   // MG-4036: the `source` of the song the notes were copied from; unset = own song
    bool empty() const { return notes.empty(); }
    std::string describe() const;  // "3 notes from 2 tracks, bar 1" / "5 notes from 1 track, bars 3-4" (1-based)
    bool operator==(const NoteClipboard&) const = default;
};

// Errors: pianoroll.empty_selection, pianoroll.note_missing (a selected note no longer exists).
// `present`: the marks that hold for the song now, beside those in `song` (a closed copy has none of its own; MG-4303).
Result<NoteClipboard> copyNotes(const Composition& song, const std::vector<NoteTarget>& selection, const PrivateMarks& present = {});

enum class MappingMode : std::uint8_t { SameTracks, ActiveTrack, Explicit };

struct TrackMapping {
    MappingMode mode = MappingMode::SameTracks;
    StableId activeTrack = 0;              // ActiveTrack
    std::map<StableId, StableId> pairs;    // Explicit: source track -> target track
    std::optional<StableId> target(StableId sourceTrack) const;
    std::string describe() const;  // "same tracks" / "into track 7" / "mapped: 1->7, 3->9"
    bool operator==(const TrackMapping&) const = default;
};

// One Create edit placing every clipboard note at barToTick(bar) + inBarOffset + offset in its mapped track.
// Errors (no edit): pianoroll.clipboard_empty, pianoroll.paste_unmapped_track (no target, or the target track is
// missing or not in the scope; names the source and target), pianoroll.paste_out_of_range (bar < 0 or past kMaxTick).
// Locks and the scope are checked again when the edit is applied (validateEdit).
Result<NoteEdit> pasteEdit(const Composition& song, const NoteClipboard& clip, int bar, const TrackMapping& mapping,
                           const EditScope& scope);
// MG-3777 paste modes. Merge = the paste above (EditKind::Create). The span is the target tracks (those receiving notes)
// x [barToTick(bar), barToTick(bar + lastBar - firstBar + 1)). Replace = EditKind::PasteReplace removing the target-track
// notes that start in the span; Insert = EditKind::PasteInsert moving the target-track notes that start at or after the
// span's first tick later by the span length. Same errors as pasteEdit; locks and range are checked by validateEdit.
enum class PasteMode : std::uint8_t { Merge, Replace, Insert };
std::string_view pasteModeName(PasteMode mode);  // "merge", "replace", "insert"
PasteMode nextPasteMode(PasteMode mode);         // merge -> replace -> insert -> merge
Result<NoteEdit> pasteEdit(const Composition& song, const NoteClipboard& clip, int bar, const TrackMapping& mapping,
                           const EditScope& scope, PasteMode mode);
// copyNotes + pasteEdit at lastBar + 1 into the same tracks.
Result<NoteEdit> duplicateEdit(const Composition& song, const std::vector<NoteTarget>& selection, const EditScope& scope);
// Note IDs present in `after` but not in `before` (ascending): the notes a paste created.
std::vector<StableId> newNotesAfter(const Composition& before, const Composition& after);

}  // namespace mg::roll
