# Tasks: MG-158 MGL decompiler

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/decompiler.md
**Tests**: required (test-first; red phase recorded before implementation)

## Phase 1: Setup

- [X] T001 Create tests/fixtures/mgl/decompile/ (unit tests are globbed from tests/unit/test_mgl_*.cpp) (FR-008)

## Phase 2: Foundational

- [X] T002 Declare `DecompileResult`, `decompile`, `decompileMidi`, `RoundtripProjection` (+ `describe`), `roundtripProjection` in include/midigenesis/mgl/decompiler.h (FR-001..FR-006)
- [X] T003 [P] Hand-write tests/fixtures/mgl/decompile/rich_composition.json (meter and tempo change, sections with a gap, chords incl. a two-bar chord, tuplet lengths, CC, bend, a bad name, every unsupported kind), its expected report tests/fixtures/mgl/decompile/expected_report.json (code, severity, count) and expected plan text tests/fixtures/mgl/decompile/rich_composition.expected.mgl (SC-001, SC-002)
- [X] T004 Write failing tests/unit/test_mgl_decompiler.cpp (fixture plan text and report, roundtrips for the fixture, three generated songs and the MG-157 compile fixtures, MIDI roundtrip, malformed MIDI, names, empty composition, chord edge cases, seeded property test, canonical formatting) and the MG-158 step in tests/core_standalone/mgl_check.cpp; record the red build to .autonomy/evidence/MG-158/red-phase-build.log

## Phase 3: User Story 1 - editable plan with exact notes (P1)

- [X] T005 [US1] Implement time map, key, sections (fillers), per-section harmony, tracks and exact-note PATCH generation with exact duration/tuplet encoding in src/mgl/decompiler.cpp (FR-001, FR-002, FR-007)
- [X] T006 [US1] Implement `roundtripProjection` and `decompileMidi` (import warnings as notes, `mgl.decompile.midi` refusal) in src/mgl/decompiler.cpp (FR-006)

## Phase 4: User Story 2 - unsupported events reported (P1)

- [X] T007 [US2] Report pressure, program changes, overlaps, duplicate controls, unrepresentable values, chords, sections, locks, motifs, key changes, mute/solo, engines, metadata with counts and first paths in src/mgl/decompiler.cpp (FR-003)

## Phase 5: User Story 3 - readable structure (P2)

- [X] T008 [US3] Implement name sanitizing/dedup with `mgl.decompile.rename` and ensure the plan validates and formats canonically in src/mgl/decompiler.cpp (FR-004, FR-005)

## Phase 6: Polish

- [X] T009 [P] Append §9.7 (decompiler) to specs/147-mg-147-mgl-design-contract/contracts/mgl-ast-v1.md (FR-008)
- [X] T010 Run Debug/Release/core gates; store raw logs with exit codes and test counts in .autonomy/evidence/MG-158/ (SC-004)

## Dependencies

T002-T003 → T004 (red) → US1 → US2 → US3 → Polish (one source file, sequential). T003 and T009 parallel.

## Implementation Strategy

MVP = US1 + US2 (the acceptance criterion); US3 completes scope.

## Phase 7: Convergence

- [X] T011 Add a hand-built SMF with an unmatched note-off to tests/unit/test_mgl_decompiler.cpp and assert the import warning is forwarded as `mgl.decompile.import` per US1/AC2 (partial)
- [X] T012 Add a composition with a velocity-0 note and channel 20 to tests/unit/test_mgl_decompiler.cpp and assert `mgl.decompile.unrepresentable` with count 2 per SC-002 (partial)
- [X] T013 Cover the refined `mgl.compile.empty_track` rule (not reported for a PATCH-filled track; justified in mgl-ast-v1.md 9.7) in tests/unit/test_mgl_compiler.cpp per plan: Constraints (unrequested)
