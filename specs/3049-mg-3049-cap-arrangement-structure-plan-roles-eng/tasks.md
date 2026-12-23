# Tasks: Plan roles kept through the plan-to-MGL migration (MG-3049)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/plan-roles-migration.md

## Phase 1: Setup

- [x] T001 Write RESUME.md in specs/3049-mg-3049-cap-arrangement-structure-plan-roles-eng/RESUME.md (removed in the last commit)

## Phase 2: Foundational

- [x] T002 Write the shared loss rule (contract items 1-4: per-section chords item by item, no invented harmony, k-th track role and instrument, chords track program from theory::findInstrument) in tests/core_standalone/plan_roles_migration_check.cpp

## Phase 3: User Story 1 - harmonic map kept (P1)

- [x] T003 [US1] Planted harmonic map ("I V/V bVII ii7", "Am F C G" with extra spaces, one section without harmony) on the planner's plan for "slow hymn with choir chords" (seed 3); migrate, load, compare; an unreadable item ("I zz") refuses with mgl.migrate.invalid_legacy naming it, in tests/core_standalone/plan_roles_migration_check.cpp

## Phase 4: User Story 2 - choir chord role kept (P1)

- [x] T004 [US2] Chords track keeps role chords and instrument choir; compile and compare the program; a plan with two chords tracks keeps each, in tests/core_standalone/plan_roles_migration_check.cpp

## Phase 5: User Story 3 - losing runs rejected (P1)

- [x] T005 [US3] Four planted migrated documents (harmony dropped, chords reordered, instrument dropped, role changed) each give at least one loss; print "planted <name>: caught", in tests/core_standalone/plan_roles_migration_check.cpp
- [x] T006 [US3] Register mgl.plan_roles_migration in tests/core/CMakeLists.txt; add its sorted row to tests/governance/gate_core_step/core-step-dropped-tests.tsv

## Phase 6: Polish

- [x] T007 Reconfigure, build mg_core_tests through the token, run `^mgl\.plan_roles_migration$` and the MGL migration tests; fix src/mgl/format.cpp migration step only if a real loss is found
- [x] T008 Converge; remove RESUME.md in the last commit

## Dependencies

T001 -> T002 -> T003/T004 -> T005 -> T006 -> T007 -> T008 (one test file, so sequential).

## Strategy

MVP: US1 + US2 guard on the real path; US3 proves the guard rejects losses.
