# Tasks: brass, guitar and winds have strategies of their own (MG-1546)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/family-strategies.md, quickstart.md

## Phase 1: Foundation

- [x] T001 Give the list of guitar shapes a public name in include/midigenesis/generators/instrument_idioms.h and src/generators/textures/instrument_idioms.cpp

## Phase 2: User Story 1 - each family names its own strategies (P1)

**Independent test**: the profile part of tests/core_standalone/family_strategies_check.cpp

- [x] T002 [US1] Family profiles and `familyProfileGaps` in include/midigenesis/generators/family_strategies.h and src/generators/textures/family_strategies.cpp (FR-001, FR-002)
- [x] T003 [US1] Register the strategies after the existing ones in src/generators/catalog.cpp (FR-004)
- [x] T004 [US1] Test: three profiles in order, three planted faulty profiles, the lab brief per role, in tests/core_standalone/family_strategies_check.cpp and tests/generators/CMakeLists.txt

## Phase 3: User Story 2 - the strategies play like their family (P1)

**Independent test**: the property part of the same check

- [x] T005 [US2] `ii_brass_chorale` and `ii_brass_section_hits` in src/generators/textures/family_strategies.cpp (FR-003)
- [x] T006 [US2] `ii_picked_guitar` and `ii_strummed_guitar` in src/generators/textures/family_strategies.cpp (FR-003)
- [x] T007 [US2] `ii_wind_runs` and `ii_wind_thirds` in src/generators/textures/family_strategies.cpp (FR-003)
- [x] T008 [US2] Test: the six properties in four settings and five seeds, and their refusal of a generic pattern, in tests/core_standalone/family_strategies_check.cpp

## Phase 4: User Story 3 - a song asks for them by family (P2)

**Independent test**: `cli.generate_strategy_own`

- [x] T009 [US3] `--strategy ROLE=own` in src/cli/main.cpp (FR-005)
- [x] T010 [US3] Test in tests/cli/generate_strategy_own.cmake and tests/cli/CMakeLists.txt; a composed song per family in tests/core_standalone/family_strategies_check.cpp
- [x] T011 [P] [US3] Guide text in docs/guides/engines.md

## Phase 5: Catalog and records

- [x] T012 [P] Second contrast pick of the three roles in tests/r6/engine_family/engine_family_check.cpp and docs/lab/engineering/rounds/round6/contracts/engine-families.md
- [x] T013 [P] Count 293 to 299 in README.md, docs/README.md, docs/guides/engines.md, docs/guides/quickstart.md, tests/cli/CMakeLists.txt; both tests in tests/governance/gate_core_step/core-step-dropped-tests.tsv
- [x] T014 Build, write the catalog snapshots again as in quickstart.md, and check that every older fingerprint in tests/catalog/fixtures.json is unchanged (FR-004, SC-003) Done 2026-12-21: the 293 older fingerprints are unchanged, 6 were added.
- [x] T015 Run both feature tests and the catalog, engine-family, CLI and MCP tests (SC-001, SC-002) Done 2026-12-21: both feature tests pass; the CLI, MCP, studio, catalogue, engine and replay tests pass (629 tests, one skipped: mcp.export_musicxml_xsd; core.r6_mt_engines failed first, see T020).

## Phase 6: Old picks stay (lead, 2026-12-21)

- [x] T016 Test first, in tests/core_standalone/family_strategies_check.cpp: form contrast proposals and `--engine-family contrast` for the three roles (FR-007, SC-004), with a planted pick from the grown list
- [x] T017 `pickedOnlyByName` in family_strategies.h and .cpp, read in src/orchestration/specialists/form_specialist.cpp and src/generators/engine_limits.cpp (FR-007)
- [x] T018 Undo T012: old second contrast picks in tests/r6/engine_family/engine_family_check.cpp and the contract table (FR-007)
- [x] T019 After the build: old songs. Replay the recorded songs of the existing replay and golden tests, and compare the form and contrast results with a build from before MG-1546 (FR-007, SC-004) Done 2026-12-21: `generate` for 59 presets at 2 seeds, `studio reproduce` for 5 plans in 4 engine families and 12 composed songs with the critique rounds give the same hashes as the build of 72a288fd49, which has no MG-1546 code.

## Phase 7: Found by the first test run

- [x] T020 `core.r6_mt_engines`: the two guitar strategies do not move exactly with a transposed key. Declare them in tests/r6/metamorphic/engines/engines_check.cpp like `ii_guitar_voicing`, each with a bound that is checked on every shifted case and planted refusals for the new bound (FR-004) Done 2026-12-21: both bounds hold on every shifted case; the check passes.

## Order

T001, then T005 to T007 with T002 and T003, then the tests; T014 needs a build, T015 follows it. T011 to T013 are independent.
First useful step: Phases 1 to 3.
