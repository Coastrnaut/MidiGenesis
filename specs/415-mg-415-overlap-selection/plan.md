# Implementation Plan: MG-415 Overlap selection

**Branch**: `worktree-agent-a3091436b3dde4677` | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

Core (`gesture.h/.cpp`): `RollGesture::press` gains the ambiguity rule: two or more editable in-scope candidates with
none selected -> `GestureResult::Kind::Ambiguous` carrying `PickEntry` items (note, track, description), no press state
(so move/release cannot edit). Pick API: `picking()`, `pickList()`, `pickIndex()`, `cyclePick(int)`, `pickFirst()`,
`pickLast()`, `acceptPick(const Scene&)`, `pickNote(const Scene&, StableId)`, `cancelPick()`; repeated press at the
same pixel while picking cycles. `setScope`/`syncSelection` close the list. `describeCandidate(const NoteItem&)` and
`pitchName(int)` give entry texts. Qt: `LayeredRollWidget` shows a child `QListWidget` ("overlapPickList", accessible
name "Overlapping notes") near the press point, focuses it, maps Down/Up/Tab/Shift+Tab/Home/End/Enter/Escape to the
pick API, and highlights the candidate (Selection layer outline) while the list is open.

## Technical Context

C++20, Qt 6 Widgets. Tests: `core.pianoroll_overlap` (Qt-free: rule, cycling/wrap, accept/cancel/additive, stale
pick, >= 2,000 randomized gestures on songs with forced duplicates: no edit targets an unselected note; every
ambiguous press yields a pick list and no edit) and `test_layered_roll_overlap` (QTest keyboard-only workflow on the
widget with StudioDocument; mouse repeat-click cycling; Escape restores focus; no song change).

## Constitution Check

| Principle | Status |
|---|---|
| II Qt-free core | Pass |
| V Test-first | Pass |
| Accessibility (keyboard, text alternatives) | Pass: keyboard-only workflow and text entries |
| VI Honest claims | Pass: no screen-reader run claimed (automated keyboard tests only) |

## Project Structure

```text
include/midigenesis/pianoroll/gesture.h, src/pianoroll/gesture.cpp
src/gui/pianoroll_raster.h/.cpp
tests/core_standalone/pianoroll_overlap_check.cpp, tests/pianoroll.cmake, tests/gui/test_layered_roll_overlap.cpp
docs/round3/research/overlap-selection.md, source S503
```

## Complexity Tracking

None.
