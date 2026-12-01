# Implementation Plan: MG-422 Copy paste duplicate

**Branch**: `worktree-agent-af14609098ad1970f` | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

Core (`include/midigenesis/pianoroll/clipboard.h`, `src/pianoroll/clipboard.cpp`, mg_core, Qt-free):
- `ClipNote {sourceTrack, offset, duration, pitch, velocity, articulation}`; `NoteClipboard {notes, inBarOffset,
  firstBar, lastBar, sourceTracks}` with `describe()` ("5 notes from 2 tracks, bars 3-4").
- `copyNotes(song, selection)`: snapshot (offset = start - earliest start; ordered by start, pitch, track, id);
  `inBarOffset = earliest - barToTick(firstBar)`; `lastBar = tickToBar(latest end - 1).bar`. Errors:
  `pianoroll.empty_selection`, `pianoroll.note_missing`.
- `TrackMapping {mode: SameTracks | ActiveTrack | Explicit, activeTrack, pairs}` with `describe()` and
  `target(sourceTrack) -> optional<StableId>`.
- `pasteEdit(song, clip, bar, mapping, scope)`: one `EditKind::Create` edit (MG-420 path) whose `creations` place each
  note at `barToTick(bar) + inBarOffset + offset` in its mapped track. Errors (no edit): `pianoroll.clipboard_empty`,
  `pianoroll.paste_unmapped_track` (no target, or the target track does not exist / is not in the scope, naming it),
  `pianoroll.paste_out_of_range` (bar < 0 or a note past `kMaxTick`). Apply-time checks stay in `validateEdit`
  (scope token, track missing / out of scope / locked).
- `duplicateEdit(song, selection, scope)`: copy + paste at `lastBar + 1` with SameTracks.
- `NewNote` gains `articulation` (default Normal, appended member; existing aggregate initialisers unchanged) and
  `applyEdit(Create)` copies it.
- `newNotesAfter(before, after)`: IDs present in `after` but not in `before` (ascending) for re-selection.

Qt (`pianoroll_raster.*`): Ctrl+C (copy -> status "Copied ..."), Ctrl+V (paste same tracks), Ctrl+Shift+V (paste into
the active track), Ctrl+D (duplicate); paste bar = bar under the pointer when over the roll, else the bar after the
last paste (first paste: after the copied group). `setPasteMapping(TrackMapping)`/`pasteMapping()`,
`pasteAtBar(int bar)`, `clipboard()`. After a successful submit the new notes are selected (`newNotesAfter`, limited to
the target tracks). The clipboard and mapping text are in the accessible description. Ctrl+D/C/V are checked before
the MG-419 Ctrl selection keys (which use arrows/Space/Home/End only, so no conflict); Ctrl+A unchanged.

## Technical Context

C++20 MSVC /W4 /WX; Qt 6 Widgets. Tests: `core.pianoroll_clipboard` (Qt-free): copy snapshot, paste positions for
fixed meters and a 4/4 -> 3/4 -> 7/8 song, mappings (same / active / explicit / unmapped / out of scope), randomized
>= 2,000 paste/duplicate operations applied through `UndoHistory` checking pairwise start differences and attributes,
ID novelty/distinctness, target tracks and byte-identical undo; lock at apply refused. `test_layered_roll_clipboard`
(widget): Ctrl+D through StudioDocument (one change, new notes selected, undo exact), Ctrl+C then Ctrl+V at the bar
under the pointer, Ctrl+Shift+V into the active track, empty clipboard and unmapped refusals.

## Constitution Check

| Principle | Status |
|---|---|
| II Qt-free core | Pass |
| V Test-first | Pass |
| Transactional edits / locks (one Create edit via EditSink; locks re-checked at apply) | Pass |
| Offline / no new persistence (no system clipboard) | Pass |
| VI Honest claims | Pass |

## Project Structure

```text
include/midigenesis/pianoroll/clipboard.h, src/pianoroll/clipboard.cpp (new)
include/midigenesis/pianoroll/edit.h, src/pianoroll/edit.cpp (NewNote::articulation)
src/gui/pianoroll_raster.{h,cpp}
tests/core_standalone/pianoroll_clipboard_check.cpp, tests/pianoroll.cmake, tests/gui/test_layered_roll_clipboard.cpp
docs/round3/research/copy-paste-duplicate.md; sources S612, S613
```

## Complexity Tracking

None. Post-design re-check: all gates pass.
