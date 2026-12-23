---

description: "Task list for MG-2447 (extends MG-338 Atomic revision commit)"
---

# Tasks: MG-2447 Extends MG-338 Atomic revision commit

**Input**: Design documents from `specs/2447-mg-2447-extends-mg-338-atomic-revision-commit/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/save-resolution.md, quickstart.md

**Tests**: requested by the acceptance (backlog.r8_174.ac01..ac03).

## Phase 1: Setup

- [X] T001 Confirm the build tree is configured (`cmake --preset windows-msvc-ninja`) and MG-338's statement hook API in include/midigenesis/workspace_qt/sqlite_store.h is unchanged

## Phase 2: Foundational

- [X] T002 Extend the save status in include/midigenesis/workspace/durability.h and src/workspace/durability.cpp: `SaveView::confirmedByReadBack` (bool, default false), `SaveTracker::confirmedFromReadBack(RevisionToken)` (valid only from Failed: Saved, token set, error cleared, commits + 1, failures unchanged, mark true); `committed()` clears the mark

## Phase 3: User Story 1 - lost acknowledgement resolved from the stored head (P1)

**Goal**: a failed save whose version reached the file ends saved, confirmed by read-back; otherwise it stays failed.

**Independent Test**: backlog.r8_174.ac01 and core.mg2447_lost_save.

- [X] T003 [US1] Add include/midigenesis/workspace/save_resolution.h and src/workspace/save_resolution.cpp: `LostSaveQuery{branch, baseToken, intendedEnvelopeHash}`, `LostSaveOutcome` (nothing_to_resolve | persisted | not_persisted | diverged) with a name function, `LostSaveResolution{outcome, head, statusChanged}`, `resolveLostSave(WorkspaceService&, const LostSaveQuery&, SaveTracker&)` exactly as contracts/save-resolution.md steps 1-5 (reads only)
- [X] T004 [P] [US1] Add the Qt-free check tests/core_standalone/mg2447_lost_save_check.cpp on the memory store (persisted then resolved twice, not persisted, diverged by a second commit, same content from another base, nothing to resolve, unknown branch error, committed() clears the mark) and register `core.mg2447_lost_save` in tests/workspace/CMakeLists.txt
- [X] T005 [US1] Add tests/workspace_qt/mg2447_atomic_components.cpp with the MG-338 deterministic fixture (setup, approval with an attached MGL plan) and case `ac01`: after-COMMIT fault then resolve = persisted with the stored head token and the mark; before-COMMIT fault = not persisted, still failed, billable work paused; a second writer after the lost acknowledgement = diverged; the planted MG-338-only path (no resolution) stays failed

## Phase 4: User Story 2 - linked components agree (P1)

**Independent Test**: backlog.r8_174.ac02.

- [X] T006 [US2] Add case `ac02` to tests/workspace_qt/mg2447_atomic_components.cpp: for every statement k = 1..N and both timings on fresh files, reopen and check the invariants of spec User Story 2 (head exists; approve decision iff head moved, naming base, result and proposal; proposal approved iff decision; each revision's score, plan, constraint and lock hashes equal its decoded envelope's components; one `revision.committed` event per revision); require at least one fault before and one after

## Phase 5: User Story 3 - component hashes equal before or after (P2)

**Independent Test**: backlog.r8_174.ac03.

- [X] T007 [US3] Add case `ac03` to tests/workspace_qt/mg2447_atomic_components.cpp: a component digest read through the product (summarizeSnapshot plus revision hash columns and parents, decisions, proposals with status, version events, session/task/candidate counts); baseline digest != clean digest; every failed run with nothing committed equals baseline; the after-COMMIT run equals clean
- [X] T008 [US1] Register `backlog.r8_174.ac01`, `backlog.r8_174.ac02`, `backlog.r8_174.ac03` in tests/qt/CMakeLists.txt beside MG-338's block (PASS_REGULAR_EXPRESSION "mg2447_atomic_components acNN: OK", TIMEOUT 300, offscreen environment)

## Phase 6: Polish

- [X] T009 Add a reviewed entry for the new driver program to tests/r6/end_user_paths/honesty-reasons.json and rows for any test dropped by the gate core filter to tests/governance/gate_core_step/core-step-dropped-tests.tsv (sorted)
- [X] T010 Reconfigure, build `mg_core_tests mg_qt_tests` through the build token, run `^(backlog\.r8_174\.|core\.mg2447_|test_workspace_atomic$|governance\.workspace_fault_oracle$|governance\.(interface_index|r6_test_honesty)$)` through the test token, and regenerate/check the interface index if it reports a defect

## Dependencies

T002 -> T003 -> (T004, T005) -> T006 -> T007 -> T008 -> T009 -> T010. T004 and T005 touch different files.

## Implementation Strategy

MVP is User Story 1 (T002-T005, T008). Stories 2 and 3 add cases to the same program.
