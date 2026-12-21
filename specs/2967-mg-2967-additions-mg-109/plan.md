# Implementation Plan: MG-2967 arrangement additions

**Branch**: `feat/g-pianoroll-3` | **Date**: 2026-12-21 | **Spec**: [spec.md](spec.md)

## Summary

The five panels exist and are docked. New: the studio shell listens to the motif lane and puts the chosen occurrence into the
shared selection; the capability map names the real places; one window test program checks all five additions.

## Technical Context

C++20, Qt 6 Widgets, offscreen; runner `mg_studio_tests`; no storage, network, sound or timing.

## Constitution Check

- Qt-free core: unchanged. Offline: yes. Locks and undo: the existing document path only; the new link is view state.
- Keyboard and names: no new control; the occurrence list is already reached and read by keyboard. No violation.

## Design

- `StudioShell::buildShellDocks` (src/gui/studio_shell.cpp): `MotifLanePanel::occurrenceActivated(track, begin, end)` ->
  the roll's active track, `SharedSelection::selectTrack`, then `tl::selectTicks` over the current song on that track and
  `SharedSelection::setRange`. A refused range changes nothing.
- tools/repo_check/data/ux/capability-map.md: 46 rows (track manager 18, harmony lane 14, motif lane 4, energy curve 10) get the
  dock's place, as MG-395 gave it to the section inspector.
- Test `gui.arrangement_additions`, program `test_arrangement_additions` (tests/gui/), slots `sectionInspector`,
  `trackManager`, `harmonyLane`, `motifLane`, `energyCurve`; song with sections, chords, a stored motif placed twice.
- Planted failures: one throwaway patch switches all five off; each slot must fail; reverted.

## Project Structure

```text
src/gui/studio_shell.cpp                       link
tests/gui/test_arrangement_additions.cpp       new
tests/qt/CMakeLists.txt                        one test
tools/repo_check/data/ux/capability-map.md     46 rows
docs/guides/professional.md                    one sentence
```

No data model and no contract: nothing is stored and no interface is added.
