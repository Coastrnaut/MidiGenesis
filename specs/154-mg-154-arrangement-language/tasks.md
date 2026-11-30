# Tasks: MG-154 Arrangement language

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/arrangement-language.md
**Tests**: required (test-first; red phase recorded before implementation)

## Phase 1: Setup

- [X] T001 Create tests/fixtures/mgl/arrangement/ (unit tests are globbed from tests/unit/test_mgl_*.cpp) (FR-009)

## Phase 2: Foundational

- [X] T002 Declare `SectionOverride` (section id, engine?, density? 0..1, params, variation? 0..1, mute), `TrackStmt` += instrument?, density? (0..1), overrides; `SectionStmt` += energyTo? (0..1, requires energy) in include/midigenesis/mgl/ast.h (FR-001, FR-002)
- [X] T003 Declare `ArrangementSection`, `ArrangementTrack`, `ArrangementCell`, `Arrangement`, `ArrangementResult`, `checkArrangement`, `assignChannels`, `compileArrangement`, `arrangementSkeleton` in include/midigenesis/mgl/arrangement.h (FR-003..FR-006)
- [X] T004 [P] Write tests/fixtures/mgl/arrangement/five_minute.mgl (seven roles; sections 8+32+24+16+32+24+14 bars; 120 BPM 4/4), hand-computed tests/fixtures/mgl/arrangement/oracle.json and negative manifest tests/fixtures/mgl/arrangement/cases.json (SC-001, SC-002, SC-004)
- [X] T005 Write failing tests/unit/test_mgl_arrangement.cpp and the MG-154 step in tests/core_standalone/mgl_check.cpp; record the red build to .autonomy/evidence/MG-154/red-phase-build.log
- [X] T006 JSON schema and canonical dump for `instrument`, `density`, `overrides`, `energy_to` in src/mgl/ast_json.cpp (FR-001, FR-002, FR-008)
- [X] T007 Keywords DENSITY, IN, INSTRUMENT, MUTE, TO in src/mgl/lexer.cpp; track items INSTRUMENT/DENSITY/IN-block and section `ENERGY a TO b` in src/mgl/parser.cpp (FR-001, FR-002)

## Phase 3: User Story 1 - compile the five-minute plan (P1)

- [X] T008 [US1] Implement `assignChannels`, section table (exact ticks, seconds from the score time map), track table (role/instrument/program defaults) and `compileArrangement` in src/mgl/arrangement.cpp (FR-003)
- [X] T009 [US1] Implement `arrangementSkeleton` (sections, tracks, time map, key; no notes) in src/mgl/arrangement.cpp (FR-006)

## Phase 4: User Story 2 - section-specific strategies and density (P1)

- [X] T010 [US2] Cells with override merging (engine, density, params, variation, mute) in src/mgl/arrangement.cpp; `checkArrangement` rules (`mgl.arr.inactive_section`, `mgl.arr.duplicate_override`, unknown section/engine/param, ranges) wired into src/mgl/semantic.cpp (FR-004, FR-007)

## Phase 5: User Story 3 - instrumentation and energy curves (P2)

- [X] T011 [US3] Instrument validation (`mgl.arr.unknown_instrument` with nearest-name hint, `mgl.arr.instrument_role` warning), energy ramps (`mgl.arr.energy_to_without_energy`, ranges) and per-bar energy in src/mgl/arrangement.cpp (FR-001, FR-002, FR-005)

## Phase 6: Polish

- [X] T012 [P] Append §9.3 MG-154 additions to specs/147-mg-147-mgl-design-contract/contracts/mgl-ast-v1.md (FR-008)
- [X] T013 Run Debug/Release/core gates; store raw logs with exit codes and test counts in .autonomy/evidence/MG-154/ (SC-005)

## Dependencies

T002-T004 → T005 (red) → T006-T007 → US1 → US2 → US3 → Polish (US tasks share src/mgl/arrangement.cpp). T004 and T012 are parallel.

## Implementation Strategy

MVP = US1 (acceptance: five-minute plan with exact boundaries); US2 and US3 complete scope.

## Phase 7: Convergence (gate regression)

- [X] T014 Keep plans valid before MG-154 valid: report channel exhaustion (`mgl.arr.too_many_tracks`) as a warning in validateSemantics and refuse it only in compileArrangement (historical `test_mgl_semantic::longChainsAreBounded` declares 1000 tracks) per FR-008 (contradicts)
