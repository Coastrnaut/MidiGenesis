# Implementation Plan: A locked track is named as the reason, with the step that unlocks it

**Branch**: `feat/g17-small-faults` (MG-5334) | **Date**: 2026-12-29 | **Spec**: [spec.md](spec.md)

## Summary

The roll's press and the three checks of direct edits use the code that already exists for a locked track. The next step follows from the code,
so the window needs no change.

## Technical Context

C++20; the roll's rules are Qt-free. No new dependency, nothing stored, no network. Testing: the core checks of the roll, and Qt Test with the
studio window (offscreen).

## Constitution Check

Principles I to V: pass (offline; core without Qt; no lock check removed or weakened; tests first). Post-design re-check: unchanged, pass.

## Design by FR

| FR | Where | Change |
|---|---|---|
| FR-001, FR-002 | `src/pianoroll/gesture.cpp` (press, empty scope) | the first exclusion for a lock wins: `pianoroll.track_locked`, "Nothing can be edited here: track N is locked." |
| FR-002 | `src/pianoroll/gesture.cpp` (press, note outside the scope) | a note under the pointer of a chosen, locked track: `pianoroll.track_locked`, "Track N is locked."; looked for before other tracks' notes |
| FR-003 | `src/gui/accessible_alerts.cpp` | no change: the code gives the step |
| FR-004 | `src/pianoroll/edit.cpp` (validateCreate, validateEdit), `src/pianoroll/expression.cpp` | the lock is asked before the scope |
| FR-005 | all | only refusals change |
| FR-006 | `src/pianoroll/gesture.cpp` (refuseWithoutSelection), `src/gui/pianoroll_raster.cpp`, `src/gui/pianoroll_edit.cpp` | one function gives the refusal for an empty selection; the keys, duplicate, velocity and quantize use it |

## Project Structure

`specs/5334-mg-5334-locked-track-named/` (spec, plan, research, contracts/locked-track.md, quickstart, tasks, checklists);
`src/pianoroll/{gesture,edit,expression}.cpp`; `include/midigenesis/pianoroll/gesture.h` (comment);
`tests/core_standalone/pianoroll_{focus,multiedit,create,expression}_check.cpp`, `tests/gui/test_composer_accessibility_ext.cpp`,
`tests/gui/test_layered_roll_move.cpp`, `tests/qt/CMakeLists.txt`. There is no data-model.md: nothing is stored.
