# Tasks: MG-383 Version diff

**Input**: specs/383-mg-383-version-diff/ (plan.md, spec.md, data-model.md, contracts/version-diff.md, research.md)
**Tests**: required (test-first; red phase recorded before implementation).

## Phase 1: Setup

- [X] T001 [P] Register source S731 (git-diff rename detection) in docs/research/sources.json, docs/research/source-register.md, docs/round3/research/research-review.md; write docs/round3/research/mg-383-version-diff.md

## Phase 2: Foundational

- [X] T002 Declare the contract in include/midigenesis/workspace/version_diff.h with stub definitions in src/workspace/version_diff.cpp
- [X] T003 Write tests/core_standalone/workspace_version_diff_check.cpp and register `core.workspace_version_diff_standalone` in tests/workspace_alternatives.cmake; record red phase in .autonomy/evidence/MG-383/

## Phase 3: User Story 1 - what changed (P1)

- [X] T004 [US1] Implement note diff by stable ID (added, removed, moved on start or track, modified; fields sorted) and track diff (fields: channel, controls, engine, group, muted, name, program, role, solo) in src/workspace/version_diff.cpp
- [X] T005 [US1] Implement diffVersions resolution (revision id, branch, named version; ws.diff.unknown) and summary()
- [X] T006 [US1] Tests: hand-built add/remove/move/move-track/field fixtures; identity -> empty; 500 seeded oracle sequences; determinism; resolution and refusal; nothing written

## Phase 4: User Story 2 - locks (P1)

- [X] T007 [US2] Implement lock changes for note, track, chord (by start), section (by start bar) and region entries; lock flag excluded from content fields
- [X] T008 [US2] Tests: each lock kind toggled alone yields exactly one LockChange and no content change

## Phase 5: User Story 3 - song-level differences (P2)

- [X] T009 [US3] Implement chord (by start), section (by start bar), constraint (by id), plan (state/hash/detach reason) and song settings (key, key_changes, meters, ppq, tempos, title) comparison
- [X] T010 [US3] Tests: one change of each kind reported once in its category

## Phase 6: Polish

- [X] T011 100,000-note comparison timing reported (bound asserted only in optimized builds)
- [X] T012 Release build, targeted Release ctest, Qt-free core build and core ctest (-j 16); evidence README in .autonomy/evidence/MG-383/

## Dependencies

T002-T003 before US phases; US1 before US2 (shared note pass); US3 independent of US2. T001 parallel.

## Phase 7: Convergence

- [X] T013 Report controller-event counts (before/after) for tracks whose controls changed in src/workspace/version_diff.cpp per FR-002 (partial)
- [X] T014 Add a plan-state fixture (attached vs detached with detach reason) to tests/core_standalone/workspace_version_diff_check.cpp per FR-005 (partial)
