# Tasks: MG-160 MGL preview and dry run

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/preview.md
**Tests**: required (test-first; red phase recorded before implementation)

## Phase 1: Setup

- [X] T001 Reuse the existing fixtures tests/fixtures/mgl/compile/exact.mgl, tests/fixtures/mgl/compile/reference.mgl, tests/fixtures/mgl/arrangement/five_minute.mgl and tests/fixtures/mgl/transaction/project.mgl (no new fixture files) (FR-007)

## Phase 2: Foundational

- [X] T002 Declare `PreviewOptions`, `ResourceEstimate`, `PlannedChange`, `PreviewReport`, `previewCompile`, `previewTransaction`, `kEngineNotesPerBeatBound = 32` in include/midigenesis/mgl/preview.h (FR-001..FR-004)
- [X] T003 Write failing tests/unit/test_mgl_preview.cpp (counting registry, hand-computed estimates for exact.mgl and project.mgl, invalid-plan codes, base diffs and lock conflicts, upper bound vs compiled counts for fixtures and 40 random plans, dry-run verdict = apply verdict for MG-159 scenarios and 60 random transactions, byte-identical inputs, 2,000-bar timing, too_large) and the MG-160 step in tests/core_standalone/mgl_check.cpp; record the red build to .autonomy/evidence/MG-160/red-phase-build.log

## Phase 3: User Story 1 - plan preview (P1)

- [X] T004 [US1] Implement `previewCompile` static stages, estimate and `mgl.preview.too_large` in src/mgl/preview.cpp (FR-001, FR-002, FR-006)

## Phase 4: User Story 2 - semantic diff against a base (P1)

- [X] T005 [US2] Implement base diff (sections, tracks, chords, regenerate/retile/retain) and compile lock/time-map conflicts in src/mgl/preview.cpp (FR-003, FR-005)

## Phase 5: User Story 3 - transaction dry run (P1)

- [X] T006 [US3] Thread a dry-run context through the MG-159 operations and implement `previewTransaction` in src/mgl/transaction.cpp (FR-004, FR-005)

## Phase 6: User Story 4 - bounded time (P2)

- [X] T007 [US4] Keep preview work linear in plan size (theme note counting without materializing notes) in src/mgl/preview.cpp (FR-006)

## Phase 7: Polish

- [X] T008 [P] Append §9.9 (preview and dry run) to specs/147-mg-147-mgl-design-contract/contracts/mgl-ast-v1.md (FR-007)
- [X] T009 Run Debug/Release/core gates; store raw logs with exit codes and test counts in .autonomy/evidence/MG-160/ (SC-006)

## Dependencies

T002 → T003 (red) → US1 → US2 → US3 → US4 → Polish. T008 parallel.

## Implementation Strategy

MVP = US1 + US2 + US3 (no mutation, no generation); US4 bounds the cost.

## Phase 8: Convergence

- [X] T010 Add preview tests in tests/unit/test_mgl_preview.cpp for muted override cells (tests/fixtures/mgl/arrangement/five_minute.mgl: DRUMS muted in INTRO gives 1 muted cell, STRINGS without engine or theme gives no change) and for a plan without sections (0 bars, 0 cells, ok) per Spec Edge Cases (partial)
