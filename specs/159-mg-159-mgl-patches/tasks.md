# Tasks: MG-159 MGL patches

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/transaction.md
**Tests**: required (test-first; red phase recorded before implementation)

## Phase 1: Setup

- [X] T001 Create tests/fixtures/mgl/transaction/ (unit tests are globbed from tests/unit/test_mgl_*.cpp) (FR-008)

## Phase 2: Foundational

- [X] T002 Declare `Project`, `revisionOf`, `TxOpKind`, `TxOp` (program 0..127, channel 1..16, transpose -127..127, velocity offset -126..126), `Transaction` (1..256 ops), `TxLoadResult`, `loadTransactionJson`, `transactionToJson`, `ScoreDiff`, `TxReceipt`, `applyTransaction`, `undoTransaction`, `diffProjects` in include/midigenesis/mgl/transaction.h (FR-001..FR-006)
- [X] T003 [P] Hand-write tests/fixtures/mgl/transaction/project.mgl (theme track, engine tracks, harmony with a repeat group and a lock, two sections) and the JSON negative manifest tests/fixtures/mgl/transaction/cases.json (SC-001)
- [X] T004 Write failing tests/unit/test_mgl_transaction.cpp (each op vs hand-computed expectations, atomicity at every op position, stale revision and stale undo, lock kind × op kind, diff, undo byte equality, JSON negatives, seeded random fuzz, timing) and the MG-159 step in tests/core_standalone/mgl_check.cpp; record the red build to .autonomy/evidence/MG-159/red-phase-build.log

## Phase 3: User Story 1 - typed operations, transactional (P1)

- [X] T005 [US1] Implement replace_motif, revise_chord, regenerate_phrase, adjust_track with the copy-then-swap transaction and plan re-validation in src/mgl/transaction.cpp (FR-001, FR-002, FR-007)

## Phase 4: User Story 2 - optimistic revision (P1)

- [X] T006 [US2] Implement `revisionOf` and the `mgl.tx.stale_revision` check in src/mgl/transaction.cpp (FR-003)

## Phase 5: User Story 3 - locks (P1)

- [X] T007 [US3] Implement lock checks (`mgl.tx.locked_track`, `locked_section`, `locked_chord`; locked notes retained) in src/mgl/transaction.cpp (FR-004)

## Phase 6: User Story 4 - diff and undo (P2)

- [X] T008 [US4] Implement `diffProjects`, receipts and `undoTransaction` in src/mgl/transaction.cpp (FR-005)
- [X] T009 [US4] Implement `loadTransactionJson` / `transactionToJson` with `mgl.tx.schema.*` diagnostics in src/mgl/transaction.cpp (FR-006)

## Phase 7: Polish

- [X] T010 [P] Append §9.8 (patch transactions) to specs/147-mg-147-mgl-design-contract/contracts/mgl-ast-v1.md (FR-008)
- [X] T011 Run Debug/Release/core gates; store raw logs with exit codes and test counts in .autonomy/evidence/MG-159/ (SC-006)

## Dependencies

T002-T003 → T004 (red) → US1 → US2 → US3 → US4 → Polish (one source file). T003 and T010 parallel.

## Implementation Strategy

MVP = US1-US3 (the acceptance criterion); US4 completes scope.

## Phase 8: Convergence

- [X] T012 Add a test in tests/unit/test_mgl_transaction.cpp where the score time map differs from the plan (tempo changed in the score) and assert `mgl.tx.timeline_mismatch` for regenerate_phrase, revise_chord and replace_motif with the project unchanged per Spec Clarifications / FR-002 (partial)
