# Tasks: Exact section repeat share metric

**Input**: Design documents from `specs/1253-mg-1253-exact-section-repeat-share-metric/`

**Tests**: asked for by the acceptance rows. They are written and compiled in this work; every run is deferred to the final test run (build-1000 rules).

## Phase 1: Setup

- [x] T001 Read the family file, the registry hooks and the relation table rows of MG-1248..MG-1252 (src/analysis/metric_literature.cpp, src/analysis/metric_relations_data.cpp)

## Phase 2: Foundational

- [x] T002 Nothing to add: family, registry hooks and test programs exist (src/analysis/metric_literature.cpp)

## Phase 3: User Story 1 - how often a section is played again (Priority: P1)

**Independent test**: CTest `core.literature_section_repeat`.

- [x] T003 [US1] Add mode `section_repeat` to tests/core_standalone/literature_metrics_check.cpp: A A B 0.5; A B A 0 (planted failure); A A A 1; one pitch, one duration, a semitone shift and another bar count changed 0; drums and loudness ignored; silent transitions left out; unknown cases with reasons (FR-002..FR-006)
- [x] T004 [US1] Register `core.literature_section_repeat` in tests/core/CMakeLists.txt
- [x] T005 [US1] Add the registry entry to `literatureSpecs()` in src/analysis/metric_literature.cpp (FR-001, FR-007)
- [x] T006 [US1] Compute the value in src/analysis/metric_literature.cpp as in plan.md (FR-002..FR-006)
- [x] T007 [US1] Add the relation row to src/analysis/metric_relations_data.cpp (FR-008)

## Phase 4: User Story 2 - the catalog (Priority: P1)

**Independent test**: CTest `mcp.literature_metrics`.

- [x] T008 [US2] Extend tests/core_standalone/literature_metrics_mcp_check.cpp: the catalog lists the id once with formula and a source naming arXiv:2010.07518; evaluation returns it

## Phase 5: Polish

- [x] T009 Compile mg_core and the touched test programs; record it in evidence/build.txt
- [X] T010 (2026-12-26, .autonomy/evidence/MG-1807/20261226T010817Z/test-product.log (gate 6 at c4f3744e99): core.literature_section_repeat #73, mcp.literature_metrics #3324, test_metric_registry #1228 and test_mcp_registry #1209 Passed) Run `core.literature_section_repeat`, `mcp.literature_metrics` and the registry tests (run deferred to the final test run)
- [X] T011 (2026-12-26, .autonomy/evidence/MG-1807/20261226T010817Z/test-product.log (gate 6 at c4f3744e99): the checks of the committed generated lists Passed: core.r6_metric_relation_declarations #486, core.r6_metric_cards #487, core.r6_metric_validity #5078, test_metric_catalog #1220, core.metric_catalog_target #2925) Regenerate the generated catalogs, cards and tables that list every metric (handed to the lead; list in evidence/build.txt)

## Dependencies

Phase 3 before Phase 4; Phase 5 last.

## Parallel opportunities

Test files and core files are different files and can be written side by side.

## Implementation strategy

User story 1 alone is a usable first version; the later stories add cases to the same files.

Note 2026-12-30: spec.md and the ticks T010 and T011 come from 25941c3a56 (2026-12-26), which had not reached main. All nine tests named there also Passed in gate MG-1807 run 20261230T071838Z at 28eb1d3d34, test-product.log.
