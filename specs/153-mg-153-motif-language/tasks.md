# Tasks: MG-153 Motif language

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/motif-language.md
**Tests**: required (test-first; red phase recorded before implementation)

## Phase 1: Setup

- [X] T001 Create tests/fixtures/mgl/motif/ (unit tests are globbed from tests/unit/test_mgl_*.cpp) (FR-009)

## Phase 2: Foundational

- [X] T002 Declare `MotifTransform` (op transpose|invert|retrograde|augment|diminish|fragment; semitones?, axis?, factor? positive rational, from?, to?), `IntervalMotif` (start pitch, steps int|rest, ≥1), `PhraseItem` (exactly one of ref/rest), `PhraseStmt` (items ≥1); `ThemeStmt` += intervals, transforms; `Document` += phrases in include/midigenesis/mgl/ast.h (FR-001..FR-003)
- [X] T003 Declare `MotifNote`, `ResolvedMotif`, `Recurrence`, `ResolvedPhrase`, `MotifResolution`, `MotifOptions`, `motifIdentity`, `applyTransform`, `resolveMotifs` in include/midigenesis/mgl/motif.h (FR-004..FR-006)
- [X] T004 [P] Write fixtures tests/fixtures/mgl/motif/motifs.mgl, hand-computed tests/fixtures/mgl/motif/oracle.json, golden identities tests/fixtures/mgl/motif/golden.json (computed outside the implementation) and negative manifest tests/fixtures/mgl/motif/cases.json (SC-001..SC-004)
- [X] T005 Write failing tests/unit/test_mgl_motif.cpp and the MG-153 step of tests/core_standalone/mgl_check.cpp; record the red build to .autonomy/evidence/MG-153/red-phase-build.log (all FRs)
- [X] T006 JSON schema and canonical dump for `intervals`, `transforms`, `phrases` in src/mgl/ast_json.cpp (FR-001..FR-003, FR-008)
- [X] T007 Keywords INTERVALS, PHRASE, REST, TRANSFORM in src/mgl/lexer.cpp; theme items INTERVALS/TRANSFORM and the PHRASE statement in src/mgl/parser.cpp (FR-001..FR-003)

## Phase 3: User Story 1 - pitch and interval motifs (P1)

- [X] T008 [US1] Resolve own MOTIF/INTERVALS content, rhythm defaults (1/4) and `mgl.motif.contradiction`, `mgl.motif.range` in src/mgl/motif.cpp (FR-001, FR-004)

## Phase 4: User Story 2 - stable identity (P1)

- [X] T009 [US2] Implement `motifIdentity` (`mot1-` FNV-1a-64 of `mot1|` + `<midi>:<n>/<d>`/`r:<n>/<d>` items joined by `;`) in src/mgl/motif.cpp (FR-005)

## Phase 5: User Story 3 - exact transforms (P1)

- [X] T010 [US3] Implement `applyTransform` (transpose −127..127, invert axis, retrograde, augment/diminish factor 1/64..64, fragment 1-based inclusive) with `mgl.motif.argument`, `mgl.motif.factor`, `mgl.motif.fragment_range`, `mgl.motif.range` in src/mgl/motif.cpp (FR-002)
- [X] T011 [US3] Apply FROM derivation and theme transforms in order, with lineage, in src/mgl/motif.cpp (FR-004)

## Phase 6: User Story 4 - phrases, recurrences, cycles (P1)

- [X] T012 [US4] Resolve phrases (refs with transforms, rests), recurrences (direct and nested with offsets and depth), limits (`mgl.motif.too_deep` at depth 64, `mgl.motif.too_long` at 10,000 items) in src/mgl/motif.cpp (FR-003, FR-006)
- [X] T013 [US4] Cycle refusal (`mgl.motif.cycle`, rotated path), unknown references, duplicate names (`mgl.motif.duplicate_name`, `mgl.sem.duplicate_name`) in src/mgl/motif.cpp; wire `resolveMotifs(reportThemeGraph=false)` and `SymbolTable.phrases` into src/mgl/semantic.cpp and phrase locations into src/mgl/parser.cpp (FR-007)

## Phase 7: Polish

- [X] T014 [P] Append §9.2 MG-153 additions to specs/147-mg-147-mgl-design-contract/contracts/mgl-ast-v1.md (FR-008)
- [X] T015 Run Debug/Release/core gates; store raw logs with exit codes and test counts in .autonomy/evidence/MG-153/ (SC-005)

## Dependencies

T002-T004 → T005 (red) → T006-T007 → US1 → US2 → US3 → US4 → Polish. All story tasks touch src/mgl/motif.cpp (sequential); T004 and T014 are parallel.

## Implementation Strategy

MVP = US1 + US2 (resolved motifs with stable identity); US3 and US4 complete the acceptance criterion.

## Phase 8: Convergence

- [X] T016 Document in specs/153-mg-153-motif-language/contracts/motif-language.md that nested phrase recurrences are flattened only for untransformed phrase references (positions would be wrong after retrograde/fragment) and cover it in tests/unit/test_mgl_motif.cpp per plan: Design Notes (partial)
- [X] T017 Add a test in tests/unit/test_mgl_motif.cpp for a FROM theme with its own pitches (own content wins, transforms apply, lineage starts with the source) per Spec Edge Cases (partial)
