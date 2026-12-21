# Implementation Plan: Passage and track undo that keeps later independent changes

**Branch**: `feat/g-pianoroll-2` | **Date**: 2026-12-20 | **Spec**: [spec.md](spec.md)

## Summary

A Qt-free three-way merge, `roll::scopedUndo(before, after, current, scope)`, reverts one past step inside a scope
(tracks, optional 1-based bar range). For each scope track it compares the step's before and after notes by stable id:
notes created, deleted or edited by the step whose start (before or after) is in the bar range are the step's changes.
Every one must still be in the after-state in the current song (else a conflict: a later change touched it). Restoring
puts the before-state back (edited notes replaced, deleted ones re-added, created ones removed); a restored note that
would overlap a later note of the same pitch on the same track is a conflict. With a whole-track scope the track's
settings the step changed come back too, unless they changed again (conflict). Everything else in the current song is
kept. Locked tracks and notes refuse. `UndoHistory` gains read-only accessors (state, label, cursor) so the studio can
find the latest step touching the scope; `StudioDocument::undoScoped` applies the result through `apply()` as one new
undo step (legacy history; an attached workspace refuses with `doc.ws.scoped_undo_unsupported` for now), and the layered
roll binds Ctrl+Alt+Z to the active track or its selected bars.

## Technical Context

**Language/Version**: C++20; Qt 6 Widgets for the roll

**Primary Dependencies**: UndoHistory (full snapshots), stable note ids, StudioDocument::apply

**Storage**: none new

**Testing**: `backlog.cap_0204.ac04_scoped_undo_keeps_independent_changes` (Qt-free: track scope, bar scope, conflict on
edited/deleted note, overlap conflict, settings restore, other tracks untouched, one undo); Qt slot `scopedUndo` in
`test_layered_roll_interact` (Ctrl+Alt+Z on the active track, one document step)

**Target Platform**: all; Windows x64 record

**Project Type**: desktop application with Qt-free core

**Performance Goals**: linear in the notes of the scope tracks

**Constraints**: mg_core Qt-free; refuse whole on any conflict (no partial undo); no silent loss

**Scale/Scope**: songs up to the MG-548 history cap

## Constitution Check

- I (Qt-free core): merge in mg_core pianoroll. Pass.
- II (deterministic): same inputs, same result and conflict order. Pass.
- Studio 2.0 rules: one durable undo step, lock checks, stale (conflicting) material refused. Pass. Attached workspace
  mode refuses explicitly rather than bypassing the workspace service.

Re-checked after design: no violation.

## Project Structure

```text
include/midigenesis/pianoroll/scoped_undo.h, src/pianoroll/scoped_undo.cpp
include/midigenesis/core/project.h, src/core/project.cpp     # UndoHistory accessors
src/gui/document.h/.cpp                                       # undoScoped
src/gui/pianoroll_raster.h/.cpp                               # Ctrl+Alt+Z
tests/core_standalone/pianoroll_scoped_undo_check.cpp, tests/pianoroll.cmake
tests/gui/test_layered_roll_interact.cpp
```

**Structure Decision**: merge logic in the piano roll module, history lookup in the document.

## Complexity Tracking

None.
