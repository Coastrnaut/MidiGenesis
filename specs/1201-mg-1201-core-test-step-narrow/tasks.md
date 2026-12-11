# Tasks: MG-1201 core test step narrowed to Qt-free-sensitive tests

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/gate-core-step.md
**Tests**: required by the spec (FR-006..FR-008, FR-010).

## Phase 1: Setup

- [X] T001 Record the core inventory derivation and its MG-769 validation in specs/1201-mg-1201-core-test-step-narrow/evidence/core-inventory-derivation.md

## Phase 2: Foundational

- [X] T002 Define `_GATE_CORE_TEST_FILTER` = `^(core|unit|regression|policy|perf)\.` once in cmake/gate.cmake (header comment names MG-1201)
- [X] T003 Write docs/lab/engineering/gates/core-step-dropped-tests.tsv: header `test<TAB>reason<TAB>in_release_suite`, one row per dropped test, reason "same test, same sources, runs in test-release", in_release_suite "yes", sorted, unique, LF

## Phase 3: User Story 1 - Shorter core test step (P1)

**Independent test**: `cmake -DMG_SIMULATE_HOST=windows -DGATE_ACTION=commands -P cmake/gate.cmake` shows the filter on core-test-release only.

- [X] T004 [US1] In cmake/gate.cmake `_gate_step_command`, add `-R <filter>` to core-test-release when GATE_TEST_REGEX is empty (FR-001, FR-002)
- [X] T005 [US1] Update tests/r6/gate_workflow/fixtures/default-step-commands.txt (core-test-release line) and its README.md note (FR-010)

## Phase 4: User Story 2 - Nothing silently lost (P1)

**Independent test**: a gate run folder holds core-test-release-inventory.txt and core-test-release-dropped.txt; a dropped name absent from test-release fails the step.

- [X] T006 [US2] In cmake/gate.cmake add a core-step listing function: ctest -N of the core-release preset (all and filtered) and of the release preset; write both files; fail the step without running tests on a missing name; log "not run" on an empty release listing (FR-003, FR-004)
- [X] T007 [US2] In cmake/gate.cmake `_gate_waiver_inventory`, apply the step's include pattern for core-test-release (research R5)

- [X] T014 [US2] In tools/repo_check/checks/gate_evidence.cpp, narrow the preset's ctest -N list by a step's `-R` pattern before comparing; self-test: a narrowed core step passes, a missing filter-matching test is refused (FR-012)

## Phase 5: User Story 3 - The list and the filter cannot drift (P2)

**Independent test**: governance.gate_core_step_dropped_list_selftest passes every planted case.

- [X] T008 [P] [US3] Write tests/governance/gate_core_step/dropped_list.cmake with MODE=release|core|selftest (FR-006, FR-007, FR-008), the filter read from cmake/gate.cmake
- [X] T009 [P] [US3] Planted cases under tests/governance/gate_core_step/planted/ (good, filter-matching name, duplicate, unsorted, wrong header, wrong reason, absent from Release suite, missing dropped, extra listed) with a README table
- [X] T010 [US3] Register governance.gate_core_step_dropped_list, governance.gate_core_step_dropped_list_selftest and (only when MIDIGENESIS_BUILD_QT is OFF) core.gate_core_step_dropped_list in tests/governance/gate_core_step/gate_core_step.cmake; one include line in tests/CMakeLists.txt
- [X] T011 [US3] Add the two release-config tests to tests/test-audit.tsv with `mg_repo_check test-audit --write`

## Phase 6: Polish

- [X] T012 Build Release (token) and run targeted tests: feature tests, `^(governance|docs)\.`, the gate workflow tests; save the log as specs/1201-mg-1201-core-test-step-narrow/evidence/targeted-tests.log
- [X] T013 Confirm FR-009 and FR-011: no change to CMakePresets.json, .github/workflows/, CLAUDE.md, governance.qt_free_core or the mg_core link check (git diff --stat against the base)

## Dependencies

T001 -> T003; T002 -> T004, T006, T008; T003 -> T008..T011; T004 -> T005; T006 -> T007; T010 -> T011 -> T012; T012 -> T013.
US1 and US2 share cmake/gate.cmake (sequential); US3 is independent of US1/US2 apart from T002.

## Parallel examples

T008 and T009 (different files) together; T005 beside T008.

## Implementation strategy

MVP: US1 (filter on the step). Then US2 (gate listing and cross-check), then US3 (committed list checks), then polish.

## Phase 7: Convergence

- [X] T015 Justify the edits outside the plan list per plan: structure (unrequested): tests/governance/dispositions.json gets the rows governance.r8_dispositions requires for the two new governance tests, and tests/governance/portability/cmake_scripts_portable_test.cmake expects the core filter on the recorded core-test-release command (FR-001); both are required consequences, no other change

## Phase 8: Amendment 001

- [X] T016 Add `^cli\.(version|r6_version_json|reproduce)$` to `_GATE_CORE_TEST_FILTER` in cmake/gate.cmake, the commands fixture and the portable-scripts expected commands (amendments/001.md)
- [X] T017 Remove the three rows from docs/lab/engineering/gates/core-step-dropped-tests.tsv (443 left)
- [X] T018 Explicit keeps in tests/governance/gate_core_step/dropped_list.cmake with planted cases keep-listed, keep-missing, keep-not-in-filter
- [X] T019 Amendment notes in spec.md, plan.md and the dispositions row
