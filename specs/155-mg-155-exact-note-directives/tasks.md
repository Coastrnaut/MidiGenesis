# Tasks: MG-155 Exact note directives

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/patch-directives.md
**Tests**: required (test-first; red phase recorded before implementation)

## Phase 1: Setup

- [X] T001 Create tests/fixtures/mgl/patch/ (unit tests are globbed from tests/unit/test_mgl_*.cpp) (FR-009)

## Phase 2: Foundational

- [X] T002 Declare `PatchOp` (op clear|note|velocity|articulation|cc|bend; target? notes|controls|all; pitch?; at?; length?; velocity? 1..127; articulation?; controller? 0..127; value?) and `PatchStmt` (track, from, to, ops ≥1); `Document` += patches in include/midigenesis/mgl/ast.h (FR-001)
- [X] T003 Declare `PatchReport`, `PatchResult`, `checkPatches`, `applyPatches`, `articulationFromName` in include/midigenesis/mgl/patch.h (FR-002..FR-007)
- [X] T004 [P] Write fixture composition tests/fixtures/mgl/patch/base_composition.json, tests/fixtures/mgl/patch/patches.mgl, hand-computed tests/fixtures/mgl/patch/oracle.json and negative manifest tests/fixtures/mgl/patch/cases.json (SC-001..SC-004)
- [X] T005 Write failing tests/unit/test_mgl_patch.cpp and the MG-155 step in tests/core_standalone/mgl_check.cpp; record the red build to .autonomy/evidence/MG-155/red-phase-build.log
- [X] T006 JSON schema and canonical dump for `patches` in src/mgl/ast_json.cpp (FR-001, FR-008)
- [X] T007 Keywords ARTICULATION, BEND, CC, CLEAR, LENGTH, NOTE, PATCH, VELOCITY in src/mgl/lexer.cpp; PATCH statement in src/mgl/parser.cpp (FR-001)

## Phase 3: User Story 1 - exact notes in a bounded region (P1)

- [X] T008 [US1] Implement `checkPatches` (`mgl.patch.region`, `mgl.patch.argument`, ranges) wired into src/mgl/semantic.cpp, and `applyPatches` with region computation, `mgl.patch.timeline_mismatch`, `mgl.patch.unknown_track`, `mgl.patch.outside_region`, CLEAR and NOTE, transactional commit and report in src/mgl/patch.cpp (FR-001..FR-003, FR-005..FR-007)

## Phase 4: User Story 2 - locks (P1)

- [X] T009 [US2] Enforce `mgl.patch.locked_track`, `locked_note`, `locked_section`, `locked_chord` in src/mgl/patch.cpp (FR-004)

## Phase 5: User Story 3 - expression edits (P2)

- [X] T010 [US3] Implement VELOCITY, ARTICULATION, CC (replace same controller/tick) and BEND (replace same tick), boundary-note warnings, in src/mgl/patch.cpp (FR-001, FR-002)

## Phase 6: Polish

- [X] T011 [P] Append §9.4 MG-155 additions to specs/147-mg-147-mgl-design-contract/contracts/mgl-ast-v1.md (FR-008)
- [X] T012 Run Debug/Release/core gates; store raw logs with exit codes and test counts in .autonomy/evidence/MG-155/ (SC-006)

## Dependencies

T002-T004 → T005 (red) → T006-T007 → US1 → US2 → US3 → Polish (story tasks share src/mgl/patch.cpp). T004 and T011 are parallel.

## Implementation Strategy

MVP = US1 + US2 (the acceptance criterion with lock safety); US3 completes scope.

## Phase 7: Convergence

- [X] T013 Justify the same-pitch overlap refusal (`mgl.patch.overlap`) in specs/155-mg-155-exact-note-directives/research.md and keep it covered by tests/fixtures/mgl/patch/cases.json per FR-005 (unrequested)
