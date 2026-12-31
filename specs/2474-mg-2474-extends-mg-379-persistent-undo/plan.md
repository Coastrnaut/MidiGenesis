# Implementation Plan: MG-2474 Extends MG-379 Persistent undo

**Branch**: `feat/spec-ahead-4` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

Test addition over the passed undo path. One new Qt-free check program drives the person's gestures through
`EditAutosave` (include/midigenesis/workspace/autosave.h: `completed()` with a debounce so several gestures are pending,
then `flush()`; and the MG-547 async path `takeDue()` plus the writer answer), restarts by destroying every object and
reopening the same store (pattern of tests/core_standalone/workspace_persistent_undo_check.cpp), then undoes and redoes
through `DocumentBridge::undo/redo` and compares each step with an independent oracle. A second mode builds a history
across three actors and compares the playable identity (`midi::writeSmf(midi::compositionToSmf(c))` bytes, the
full-song export of include/midigenesis/export/production_midi.h, plus a field list) of the undone head with the target.
No product code changes (research, 2026-12-26: test only); a defect that the test finds gets its own id.

## Technical Context

**Language/Version**: C++20 · **Primary Dependencies**: mg_core (workspace, midi) · **Storage**: existing store,
unchanged · **Testing**: `tests/core_standalone/undo_boundaries_check.cpp` (mg_core_tests), CTest ·
**Target Platform**: Windows/Linux/macOS · **Project Type**: library tests · **Performance Goals**: none (flush of
10 gestures) · **Constraints**: Qt-free, no provider · **Scale/Scope**: ~2 h

## Constitution Check

- II deterministic core, IV MIDI correctness (byte comparison of the export), V proportionate tests with planted cases,
  Studio 2.0 one workspace service and atomic commits (the flush is one transaction, all or nothing). PASS. Post-design:
  PASS.

## Project Structure

```text
tests/core_standalone/undo_boundaries_check.cpp   # new: modes ac01, ac02 with planted cases
tests/workspace_versions.cmake                    # registers backlog.r8_201.ac01, backlog.r8_201.ac02
```

## Test plan

- Feature regex: `^backlog\.r8_201\.ac0[12]$`; regression: `^core\.workspace_persistent_undo_standalone$|autosave`.
- Planted cases (inside each mode, must be rejected):
  - ac01 `merged-boundaries`: the same three gestures committed as one `edit()` (one version) give 1 undo step, not 3.
  - ac02 `tempo-kept`: a restore to the target score with the later tempo kept (a manual edit built from the target's
    notes and the current tempo) has an equal note list but different export bytes and must be detected.

## Splits

- Studio window slot: mapping of piano-roll mouse/keyboard input to one `completed()` per gesture (src/gui).

## Complexity Tracking

None.
