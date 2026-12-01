# Implementation Plan: MG-499 Side-by-side roll

**Branch**: `499-mg-499-side-by-side-roll` (worktree branch `worktree-agent-a32b142dbe05b8601`) | **Date**: 2026-12-01 | **Spec**: [spec.md](spec.md)

## Summary

Qt-free view logic in `mg_core` (`include/midigenesis/pianoroll/compare_sync.h`, `src/pianoroll/compare_sync.cpp`):
`syncViewport(source, target)` copies scroll x/y, zoom and row height and keeps the target's size; `mapSelection(ids,
otherScene)` keeps IDs present on the other side (unique, input order) and lists the rest; `ReadOnlyEditSink` refuses
every note and controller edit (`pianoroll.read_only`) and counts refusals. The undocked Qt `SideBySideRollPanel` holds
read-only copies of the base version (`snapshotAt(record.baseRevision)`) and the stored candidate (`loadCandidate`), two
`LayeredRollWidget`s with the refusing sinks and a multi-track selection scope, connects `viewportChanged` and
`selectionChanged` both ways with a re-entrancy guard, and a "Promote candidate..." button that asks for confirmation
(injectable for tests) and then emits `promotionRequested(recordHash)`.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX; Qt 6 Widgets for the panel only.

**Primary Dependencies**: MG-408 `Viewport`/`Zoom`, MG-407 `Scene::findNote`, MG-413 `EditSink`, MG-414
`multiTrackScope`, `LayeredRollWidget` (viewportChanged, selectionChanged, adoptSelection, setEditSink), MG-363
`loadCandidate`/`approveCandidate` (host path).

**Storage**: none. No migration.

**Testing**: `core.compare_sync` (Qt-free): sync copies exactly the four fields and keeps size; visible first tick and
top pitch equal; selection mapping (shared, only-one-side, duplicates); read-only sink refuses note, create and
controller edits with the code and counts. `test_side_by_side_panel` (offscreen): API and keyboard navigation sync both
ways, selection both ways with the no-counterpart text, delete/move/draw refused on both sides with unchanged song
bytes, candidate bytes, event count and main head, promotion declined (0 requests) and confirmed (1), then the person's
approval through the existing path.

**Constraints**: no writes from the panel; UI thread only (view state).

## Constitution Check

| Principle | Status |
|---|---|
| II Qt-free core | Pass: sync/mapping/sink in mg_core. |
| V Test-first | Pass. |
| Studio 2.0 single authority, human control | Pass: read-only copies; only the existing approval path changes the song, after explicit confirmation. |
| VII Provenance | Pass: S882 registered. |

Post-design re-check: pass.

## Project Structure

```text
include/midigenesis/pianoroll/compare_sync.h, src/pianoroll/compare_sync.cpp
src/gui/side_by_side_panel.{h,cpp}
tests/core_standalone/compare_sync_check.cpp, tests/candidate_comparison.cmake, tests/gui/test_side_by_side_panel.cpp
docs/round3/research/mg-499-side-by-side-roll.md, docs/research/*, docs/round3/ux/capability-map.md
```

## Complexity Tracking

None.
