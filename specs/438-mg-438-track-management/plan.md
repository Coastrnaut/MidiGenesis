# Implementation Plan: MG-438 Track management

**Branch**: worktree branch (spec dir `438-mg-438-track-management`) | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

Track operations are Qt-free functions in the `arrange` module (added by MG-437). Song operations mutate a `Composition`
and are applied by the studio through `StudioDocument::apply`, one undo step each. This is the MG-327 seam: the
workspace bridge calls the same functions inside one revision transaction. Removal is a two-step protocol. First,
`prepareRemoval` returns a confirmation that names the track and its material and records the song fingerprint. Then
`removeTrack` refuses without it, for another track, or for a changed song. Colours use the existing MG-409 layer model and
the MG-410 contrast check. Groups are a new optional `Track::group` label. It is serialized only when non-empty, so
existing projects and fixture hashes are byte-identical.

- **Core**: `include/midigenesis/arrange/track_ops.h`, `src/arrange/track_ops.cpp` (namespace `mg::arrange`):
  - `renameTrack(Composition&, StableId, std::string)`: trims; refuses an empty name, more than 64 bytes, control
    characters, a locked track, or no change.
  - `moveTrack(Composition&, StableId, std::size_t index)`: the index is clamped to the end; the same position is
    `track.no_change`.
  - `struct NewTrack { std::string name; TrackRole role; int program; }`.
    `Result<AddedTrack> addTrack(Composition&, const NewTrack&)` returns the id, the channel and a notice for a shared
    channel. The id comes from `allocateId()`, and `nextId` is persisted, so ids are never reused.
  - `struct RemovalConfirmation { StableId track; std::string fingerprint, name; std::size_t notes, controls; std::string text() const; }`.
    `Result<RemovalConfirmation> prepareRemoval(const Composition&, StableId)` and
    `Status removeTrack(Composition&, const RemovalConfirmation&)`.
  - `setTrackInstrument(Composition&, StableId, int program)` refuses a locked track.
  - `setTrackGroup(Composition&, const std::vector<StableId>&, std::string group)` (empty clears; at most 64 bytes, no control
    characters) and `std::vector<std::string> trackGroups(const Composition&)`.
  - `setTrackColor(roll::TrackLayerModel&, const roll::TrackPalette&, roll::Theme, StableId, std::optional<std::string>)`:
    hex check and contrast check before `TrackLayerModel::setColor`.
- **Score schema**: `Track::group` (`std::string`) is written as `"group"` only when non-empty and read when present.
  `kSchemaVersion` stays 1. This is an additive optional key that older readers ignore.
- **GUI**: `src/gui/track_manager_panel.{h,cpp}` adds `TrackManagerPanel(StudioDocument*, roll::TrackLayerModel*)`. It is
  not docked. Controls: `trackManagerList` (list with name, group, program and lock in words), `trackManagerName`,
  `trackManagerRename`, `trackManagerUp`, `trackManagerDown`, `trackManagerAddName`, `trackManagerAddRole`,
  `trackManagerAdd`, `trackManagerRemove`, `trackManagerProgram`, `trackManagerSetProgram`, `trackManagerGroup`,
  `trackManagerSetGroup`, `trackManagerColor`, `trackManagerSetColor`, `trackManagerResetColor`, and
  `trackManagerStatus`. Removal shows a `QMessageBox` with "Remove track" and "Cancel" buttons, where Cancel is the
  default and Escape cancels. The panel uses a replaceable confirmer hook for tests.

## Technical Context

**Language/Version**: C++20 /W4 /WX, Qt 6 Widgets for the panel
**Storage**: the song through the existing save path; colours through the layer model's own document (unchanged)
**Testing**: `tests/core_standalone/track_ops_check.cpp` (`core.track_ops`) covers per-operation id invariants, undo
exactness through `UndoHistory`, removal protocol negatives (missing, other track, stale, locked), channel choice,
group round trip through save/load JSON, fixture JSON byte-identity without groups, and colour contrast refusal.
`tests/gui/test_track_manager_panel.cpp` covers names, keyboard operations, confirm and cancel, one undo step per
operation, and the locked refusal text.
**Constraints**: no change to existing saved bytes for songs without groups.

## Constitution Check

- II: Qt-free core functions. Pass.
- IV: locks fail closed; removal of locked tracks is refused. Pass.
- V: tests first; Release and core builds. Pass.
- Studio 2.0: single mutation path; destructive action requires explicit human confirmation bound to the current song.
  Pass.

## Project Structure

```text
include/midigenesis/core/score.h, src/core/score.cpp (Track::group)
include/midigenesis/arrange/track_ops.h, src/arrange/track_ops.cpp (new)
src/gui/track_manager_panel.{h,cpp} (new, not docked)
tests/core_standalone/track_ops_check.cpp, tests/gui/test_track_manager_panel.cpp, tests/arrangement.cmake
docs/round3/research/mg-438-track-management.md; S571 (new), S505 (also informs MG-438)
docs/round3/ux/capability-map.md (rows for the undocked controls)
```
