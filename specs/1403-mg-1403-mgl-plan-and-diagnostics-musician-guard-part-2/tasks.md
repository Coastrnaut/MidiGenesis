# Tasks: MGL plan and diagnostics, musician guard (part 2: MGL lint)

**Input**: Design documents from `specs/1403-mg-1403-mgl-plan-and-diagnostics-musician-guard-part-2/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/no-effect-warnings.md, quickstart.md
**Tests**: requested (FR-007, test-first).

## Phase 1: Setup

- [X] T001 Register the check program `mgl_density_energy_no_effect_mg1403_check` (mg_core_tests, links mg_core) and ctest `mgl.validate.density_drum_energy_no_effect` with PASS_REGULAR_EXPRESSION `mgl_density_energy_no_effect_mg1403_check: OK` and TIMEOUT 300 after mgl.r6_decompile_overlap_lossless in tests/mgl/CMakeLists.txt; add its sorted row to tests/governance/gate_core_step/core-step-dropped-tests.tsv

## Phase 2: Foundational

- [X] T002 Write the test skeleton in tests/core_standalone/mgl_density_energy_no_effect_mg1403_check.cpp: helpers that parse an MGL text, run the validate lint (`lint.directive.no_effect` findings) and compile (`mgl.compile.no_effect` diagnostics and the composition), and compare note lists of two compositions

## Phase 3: User Story 1 - dead DENSITY (P1)

**Goal**: track DENSITY and IN DENSITY that thin nothing are warned. **Independent test**: planted plans give one warning each.

- [X] T003 [US1] Add planted cases to the check: track DENSITY on a theme-only track; track DENSITY with every ENGINE section overridden; IN CHORUS DENSITY on a section the track does not play (stays the error mgl.arr.inactive_section); on a muted section; on a theme section of a DRUMS track. Expect exactly 1 warning each with the contract message (contracts/no-effect-warnings.md) and the path `/tracks/<i>/density` or `/tracks/<i>/overrides/<k>/density`; compile notes equal those of the plan without the directive
- [X] T004 [US1] Implement the track DENSITY and IN DENSITY rules in directiveNoEffectDiagnostics, src/mgl/directives.cpp, next to the VARIATION rule (DENSITY acts only on unmuted ENGINE cells; the track value acts only in cells without their own IN density)

## Phase 4: User Story 2 - dead section ENERGY (P1)

**Goal**: a non-neutral ENERGY on a section where nothing sounds is warned. **Independent test**: planted plan gives one warning.

- [X] T005 [US2] Add planted cases: section BREAK with ENERGY 0.9 that no track plays and no PATCH reaches (1 warning, path `/sections/<i>/energy`); the same with ENERGY 0.5 (0 new warnings); the same with a PATCH note in BREAK (0 new warnings)
- [X] T006 [US2] Implement the section ENERGY rule in directiveNoEffectDiagnostics, src/mgl/directives.cpp (non-neutral or ramp; no unmuted cell in any occurrence of the section; no PATCH range overlapping its bars)

## Phase 5: User Story 3 - acting directives untouched (P1)

- [X] T007 [US3] Add the acting-directive plan to the check (DENSITY on an ENGINE track, IN DENSITY on a played ENGINE section, ENERGY on a played section): 0 new no-effect warnings; print `mgl_density_energy_no_effect_mg1403_check: OK` only when every check passed

## Phase 6: Polish

- [X] T008 Build midigenesis and mg_core_tests through the token and run quickstart.md's regex; record results in specs/1403-mg-1403-mgl-plan-and-diagnostics-musician-guard-part-2/evidence/tests.md (corpus goldens unchanged)
- [X] T009 Run governance.interface_index and governance.r6_test_honesty (honesty entry if the new pass-pattern program needs one)

## Dependencies

T001 -> T002 -> (T003 -> T004) -> (T005 -> T006) -> T007 -> T008 -> T009. All tasks touch the same two files, so nothing runs in parallel.

## Implementation strategy

MVP is US1 (DENSITY). US2 and US3 follow in the same build.

## Phase 7: Convergence

- [X] T010 Remove the unreachable "is not played by the track" reason from the IN DENSITY rule in src/mgl/directives.cpp (an unplayed IN section is already the error mgl.arr.inactive_section) per FR-002 (unrequested)
