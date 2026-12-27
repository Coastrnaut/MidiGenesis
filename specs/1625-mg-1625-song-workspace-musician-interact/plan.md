# Implementation Plan: Musician interactions with the song workspace

**Branch**: `feat/spec-ahead-4` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

Four small Qt-free pieces, one per AC, each with its own test; the studio parts are a split for the studio window slot.
Proposed split of the id (over 3 h): **part A** AC-1 and AC-3 (merge audition, onset-lock test, about 2.5 h);
**part B** AC-2 and AC-4 (library copy/relink, empty states, about 2 h). Both parts share this one spec folder.

## Technical Context

**Language/Version**: C++20 | **Primary Dependencies**: mg_core (workspace, export, pianoroll, core) |
**Storage**: workspace store read-only for AC-1; library JSON file for AC-2 (new optional key) | **Testing**: core standalone
checks | **Target Platform**: Windows x64 (CI Linux, macOS) | **Constraints**: offline; staged merge unchanged; library
files without the new key load and re-save byte-identically | **Scale/Scope**: about 4.5 h without the studio splits

## Code read

- include/midigenesis/workspace/merge_conflicts.h: `ConflictRow`, `conflictRows`, `ConflictResolution`, `resolveConflicts`
  (staged in, new staged out, nothing written); selective_merge.h:47-96 `MergeValue`, `MergeConflict{kind, identity,
  base, current, incoming}`, `StagedMerge{current, base, incoming, proposed, conflicts}`.
- include/midigenesis/core/loop_region.h:19-45 `LoopRegion`, `planLoopRegion(song, fromBar, toBar, leadIn, leadOut)`;
  include/midigenesis/export/loop_audition.h `renderLoopAudition(song, region, passes, semitones, options)` (built-in
  renderer, MG-1427). src/workspace already includes export headers (legacy_import.cpp, midi_reimport.cpp).
- include/midigenesis/workspace/library_index.h: `LibraryEntry{path, otherPaths, state, locations}` (MG-2214),
  `rebuildLibrary` (two locations -> Ambiguous, library_index.cpp:234-290), `resolveWorkspace`; JSON at 85-180.
  src/cli_ws/ws_cli.cpp:1470-1513 `library resolve`/`forget`; 1305-1312 prints locations in `library list`.
- include/midigenesis/core/region_locks.h:33-46 `RegionLock{aspect "time"}` (MG-1559); tests/arrangement.cmake:83-89 and
  tests/core_standalone/region_lock_aspects_check.cpp:77-84 (roll::applyEdit + orch::lockViolations), :145 pitch accepted.
  src/workspace/service.cpp:643 commit refuses lock violations.
- src/gui/panel_help.cpp:398-404 `EmptyKind::NoLibrarySongs` (one text for both cases); src/gui/panels.cpp:1337-1385
  `LibraryPanel` with `query_` and `search`; src/gui/merge_dialog.cpp (conflict rows, no play).

## Design

- **AC-1** include/midigenesis/workspace/conflict_audition.h + src/workspace/conflict_audition.cpp:
  `struct ConflictAudition { bool audible; std::string reason; LoopRegion region; std::vector<std::pair<std::string,
  Composition>> sides; }` (side names "current", "incoming", "base"); `Result<ConflictAudition> conflictAudition(const
  StagedMerge&, const std::string& key)`: each side = `resolveConflicts(staged, {key->side, others->KeepCurrent})`'s
  `proposed.score` (Manual/TakeBase only when allowed; base side omitted when absent or not an allowed option); bars from
  the item's ticks on every side (note start..end, chord span, section bars; track: first 8 bars holding that track's
  notes), `planLoopRegion(song, from, to, 1, 1)`; plan, constraint and lock rows: audible=false, reason "This conflict
  has no sound to play: <reason>". `Result<audio::Buffer> renderConflictSide(const ConflictAudition&, side)` calls
  `renderLoopAudition(song, region, 1)`. Errors: ws.merge.resolution (unknown key), those of planLoopRegion and the render.
- **AC-2** library_index.h: `LibraryEntry::linked` (optional path; JSON key "linked", written only when set);
  `rebuildLibrary`: when ambiguous and `linked` is one of the locations, `path = linked`, state Ok, locations kept;
  `struct DuplicateChoice { WorkspaceId id; std::vector<LocationFacts> locations; }`; `std::optional<DuplicateChoice>
  duplicateChoice(const LibraryIndex&, const WorkspaceSighting& opened)` (nullopt unless another location of the identity
  still holds it); `Status relinkEntry(LibraryIndex&, const WorkspaceId&, const std::string& path)` (ws.library.not_a_location
  when the path is not a sighted location of the identity). ws_cli.cpp: `library resolve` prints each candidate's facts
  (from `locations`); new verb `library relink ID PATH` saves the library.
- **AC-3** no product change: test only (workspace commit of a pitch edit under a time lock).
- **AC-4** include/midigenesis/shell/library_empty.h + src/shell/library_empty.cpp: `struct LibraryEmpty { std::string
  reason, actionId, actionLabel; }`; `std::optional<LibraryEmpty> libraryEmptyState(std::size_t stored, std::size_t shown,
  std::string_view query)`: nullopt when shown > 0; stored == 0: "No songs are stored on this computer yet." / actionNewSong;
  else "No song matches \"<query>\"." / actionClearSearch "Clear search".
- **Splits (studio window slot)**: merge_dialog.cpp play buttons per side; a copy/relink dialog on open from a second
  location; panel_help.cpp:398 uses `libraryEmptyState` and LibraryPanel gets `clearSearch()`.

## Constitution Check

Qt-free core; offline; no provider, spend or metric rows. PASS. Locks: AC-3 adds no path around locks; song kinds:
workspace songs, classic songs after MG-3928. PASS. Stored data: library files without "linked" load unchanged; staged
merges are not changed by audition. PASS. GUI split. PASS. Post-design: PASS.

## Project Structure

```text
include/midigenesis/workspace/conflict_audition.h, src/workspace/conflict_audition.cpp      (part A)
include/midigenesis/workspace/library_index.h, src/workspace/library_index.cpp             (part B)
src/cli_ws/ws_cli.cpp                                                                      (part B)
include/midigenesis/shell/library_empty.h, src/shell/library_empty.cpp                     (part B)
tests/core_standalone/conflict_audition_check.cpp, onset_lock_pitch_check.cpp              (part A)
tests/core_standalone/duplicate_identity_choice_check.cpp, library_empty_state_check.cpp   (part B)
tests/workspace/CMakeLists.txt, tests/workspace_import.cmake, tests/shell.cmake            (registrations)
src/gui/merge_dialog.cpp, src/gui/panel_help.cpp, src/gui/panels.cpp, src/gui/mainwindow.cpp (split)
```

## Complexity Tracking

Over 3 h, so split into part A and part B as above; each part under 3 h.
