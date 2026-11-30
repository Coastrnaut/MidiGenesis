# Tasks: MG-164 MGL coverage

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/coverage.md
**Tests**: required (test-first; red phase recorded before implementation)

## Phase 1: Setup

- [X] T001 Create tests/unit/test_mgl_coverage.cpp (conformance suite) and reserve docs/mgl/coverage-matrix.md (FR-003, FR-005)

## Phase 2: Foundational

- [X] T002 Declare `ConstructKind`, `Realization` (compiled | validated | recorded), `ConstructInfo{id, kind, json, text, semantics, realization, since, aliases}`, `constructCatalog()`, `findConstruct()`, `countedConstructs()`, `coverageMatrix()`, `kMinCoveredConstructs = 100` in include/midigenesis/mgl/coverage.h (FR-001, FR-002)
- [X] T003 Write failing tests: catalog invariants (unique ids, unique identities, non-empty semantics, "≥ 100" counted, aliases not identities), schema cross-check (every MG-163 schema property appears in an identity), one conformance case per id (compiled: score effect; recorded: `mgl.compile.unrealized` at the entry path; validated: documented diagnostic), phrase-track and density cases (d = 0, 0.5, 1; theme/patch/locked unaffected; determinism), transaction re-tiling of a phrase track, historical compile output unchanged, in tests/unit/test_mgl_coverage.cpp; CTest cli.mgl_coverage_out/_drift/_usage in tests/CMakeLists.txt; MG-164 step in tests/core_standalone/mgl_check.cpp; record the red build to .autonomy/evidence/MG-164/red-phase-build.log

## Phase 3: User Story 1 - Catalog and matrix (P1)

- [X] T004 [US1] Implement the catalog (statements, fields, enumerated values incl. 13 roles, notations; realization and aliases) and the Markdown matrix in src/mgl/coverage.cpp (FR-001, FR-002, FR-004)

## Phase 4: User Story 3 - Useful gaps (P1)

- [X] T005 [US3] Accept phrase names for engine-less track THEME in src/mgl/semantic.cpp; tile resolved phrases in src/mgl/compiler.cpp (origin `phrase:<name>`); count phrase notes in src/mgl/preview.cpp; re-tile phrase tracks using a replaced theme in src/mgl/transaction.cpp; offer phrases after a track's THEME in src/mgl/editor.cpp (FR-006)
- [X] T006 [US3] Thin engine cell notes by effective DENSITY (`floor((i+1)d) > floor(id)`) before the base merge and drop the DENSITY unrealized notes in src/mgl/compiler.cpp (FR-007, FR-008)

## Phase 5: User Story 2 - Conformance (P1)

- [X] T007 [US2] Complete the per-id conformance cases until every catalog id passes in tests/unit/test_mgl_coverage.cpp (FR-003)

## Phase 6: Polish

- [X] T008 Add `mgl coverage [--out FILE]` to src/cli/mgl_cli.cpp; generate docs/mgl/coverage-matrix.md; update the model reference rules (phrases on tracks, DENSITY realized) and its pinned hash in src/mgl/examples.cpp / include/midigenesis/mgl/examples.h and regenerate docs/mgl/model-reference.md; update the completion expectation in tests/unit/test_mgl_editor_support.cpp (FR-005, FR-006)
- [X] T009 [P] Append §9.13 (coverage, phrase tracks, DENSITY realization; no syntax change) to specs/147-mg-147-mgl-design-contract/contracts/mgl-ast-v1.md (FR-009)
- [X] T010 Run Debug/Release/core gates; store raw logs with exit codes and test counts in .autonomy/evidence/MG-164/ (SC-003, SC-004)

## Dependencies

T002 → T003 (red) → T004 → T005-T006 (compiler edits, sequential) → T007 → T008-T009 → T010.

## Parallel Examples

T009 with T004-T008; T004 (coverage.cpp) independent of T005-T006 (compiler files).

## Implementation Strategy

MVP = US1 + US2 (honest matrix + conformance); US3 raises counted constructs by making phrases and DENSITY effective.

## Phase 7: Convergence

- [X] T011 Assert that a theme and a phrase sharing one name are refused (one namespace) in tests/unit/test_mgl_coverage.cpp per Spec Edge Cases (partial)
