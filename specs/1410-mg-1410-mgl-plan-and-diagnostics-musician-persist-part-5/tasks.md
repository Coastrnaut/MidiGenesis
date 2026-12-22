# Tasks: MGL loader version migration (MG-1410)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/version-refusals.md
**Tests**: the feature is the test `mgl.load.version_migration`.

## Phase 1: Setup

- [ ] T001 Register `mgl_version_migration_mg1410_check` (mg_core only) and test `mgl.load.version_migration` (PASS_REGULAR_EXPRESSION "mgl_version_migration_mg1410_check: OK", argument: the source root) in tests/mgl/CMakeLists.txt

## Phase 2: User Story 1 - version 1 plans keep loading (P1)

**Independent test**: identity and note keeping on tests/fixtures/mgl/patch/patches.mgl (read unchanged).

- [ ] T002 [US1] In tests/core_standalone/mgl_version_migration_mg1410_check.cpp: parse the fixture, toJson, builtin migrateJson must give fromVersion 1, no applied step and the same JSON; fromJson(migrated) must print the same canonical text (formatText) as the parsed plan
- [ ] T003 [US1] Same file: a registry with the builtin steps plus a synthetic step 1->2 (sets mgl_version 2), target 2: result version 2, applied ends with the synthetic step, every `patches[].ops[]` element with op "note" equal and in the same order (3 notes)
- [ ] T004 [US1] Same file: planted fault, a 1->2 step that removes the first note op, must be reported by the note comparison

## Phase 3: User Story 2 - unknown versions refused (P1)

- [ ] T005 [US2] Same file: the seven refusals of contracts/version-refusals.md, each with its code, the message text and no returned document
- [ ] T006 [US2] Same file: planted fault, a stand-in version check that maps 2 to 1, must be reported by the refusal check

## Phase 4: Polish

- [ ] T007 Build mg_core_tests, run `ctest -R "^mgl\.load\.version_migration$"`, check `mg_repo_check test-honesty` and the gate core-step list (tests/governance/gate_core_step/core-step-dropped-tests.tsv) for the new test; record results in evidence/run.md

## Dependencies

T001 -> T002..T006 (one file, sequential) -> T007. No parallel tasks (one source file).

## Implementation Strategy

US1 first (identity and notes), then US2 refusals; one commit for T001-T006, then T007.
