# Implementation Plan: MG-3494 Note difference after reject or undo

**Branch**: `feat/spec-ahead-4` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

A new Qt-free reader `include/midigenesis/orchestration/restore_difference.h` (mg_core) gives a `RestoreDifference`
(action, the two versions, sorted added / removed / changed note ids) built on MG-498's `orch::diffNotes`
(candidate_note_diff.h:50, itself on the MG-427 roll proposal diff):

- `undoDifference(ws::WorkspaceService&, std::string_view revision)`: reads `snapshotAt(revision)` and
  `snapshotAt(revision.parents[0])` (service.h:277; RevisionRecord.parents, store.h:72) and diffs the head before with
  the version the undo or redo wrote (`WorkspaceService::restore` with ChangeKind::Undo/Redo, service.h:296).
- `rejectDifference(const edit::ProposalSet&, edit::ProposalId)`: requires state rejected (edit.h:206-232) and diffs
  `ScopedProposal::base` with `result` (edit.h:190-197); marked not applied.

Nothing is stored; no stored data or replay changes. The tests compare each list with MG-383's `ws::diffEnvelopes`
(version_diff.h:99), separate code, restricted to the five fields (track, start, pitch, duration, velocity), with
`Moved` counted as changed.

## Technical Context

**Language/Version**: C++20 · **Primary Dependencies**: mg_core (orchestration, workspace, generators) · **Storage**:
none new · **Testing**: `tests/core_standalone/restore_difference_check.cpp` on mg_core_tests with an in-memory store
(as tests/core_standalone/regen_undo_check.cpp) · **Target Platform**: Windows, Linux, macOS · **Project Type**:
library · **Performance Goals**: linear in note count · **Constraints**: Qt-free, read-only, offline · **Scale/Scope**:
~2 h

## Constitution Check

- Qt-free core, no network, read-only: PASS. Tests with planted cases and an independent oracle: PASS.
- No metric registry rows; no provider. Studio display is a split. PASS. Post-design: PASS.

## Project Structure

```text
include/midigenesis/orchestration/restore_difference.h  # new
src/orchestration/restore_difference.cpp                # new (mg_core module glob, src/CMakeLists.txt:12-22)
tests/core_standalone/restore_difference_check.cpp      # new: modes ac01, ac02
tests/regen_scope.cmake                                 # registers backlog.mg3494.ac01, backlog.mg3494.ac02
```

## Test plan

- Feature regex: `^backlog\.mg3494\.ac0[12]$`
- Regression: `^core\.regen_undo_standalone$|candidate_note_diff|version_diff|^backlog\.r8_201\.`
- Planted in the product (local, taken back; each must turn the test red): `planted-missing-field` (roll::sameContent without velocity: ac01
  and ac02), `planted-wrong-way` (rejectDifference from the result to the base: ac01), `planted-nonempty-empty` (an equal proposal lists its
  notes: ac01).

## Splits

Studio display beside the undo and reject actions (src/gui): studio window slot.

## Complexity Tracking

None.
