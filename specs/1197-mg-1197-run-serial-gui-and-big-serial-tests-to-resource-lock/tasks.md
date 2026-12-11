# Tasks: MG-1197 RUN_SERIAL GUI and big serial tests to RESOURCE_LOCK

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/test-properties.md, quickstart.md
**Tests**: the proof runs of FR-006/FR-007 (no new test programs).

## Phase 1: Setup

- [X] T001 Record the before listing (`ctest --show-only=json-v1`) and serial set/serial wall from CTestCostData in specs/1197-mg-1197-run-serial-gui-and-big-serial-tests-to-resource-lock/evidence/serial-before.txt

## Phase 2: Foundational

- [X] T002 Confirm every name in specs/1197-mg-1197-run-serial-gui-and-big-serial-tests-to-resource-lock/evidence/move1-tests.txt is RUN_SERIAL in the before listing and find its CMake site (tests/**/*.cmake, tests/**/CMakeLists.txt)

## Phase 3: User Story 1 - GUI tests no longer stop the whole suite (P1)

**Independent test**: before/after property diff shows only the 96 names changed; 20 repetitions at -j 24 pass.

- [X] T003 [US1] Replace RUN_SERIAL TRUE with RESOURCE_LOCK qt-offscreen and a reason comment in tests/qt/CMakeLists.txt (39 tests incl. gui.r6_*, ux.r6_metric_tooltip, ux.usability_baseline, ux.studio2_first_song)
- [X] T004 [P] [US1] Same in tests/shell.cmake (15 loop tests, responsive_layout_150/200, theme_tokens_200, palette_catalogue, panel_help)
- [X] T005 [P] [US1] Same in tests/round4_workspace.cmake, tests/round4_online.cmake, tests/round4_docs.cmake, tests/round4_ai_song.cmake, tests/round4_ai_flow.cmake
- [X] T006 [P] [US1] Same in tests/composer.cmake, tests/composer_controls.cmake, tests/candidate_comparison.cmake, tests/round5_refused_plan.cmake (test_refused_plan_view only), tests/agent_controls.cmake
- [X] T007 [P] [US1] Same in tests/usability.cmake, tests/workspace_saving.cmake (test_studio_shutdown, test_studio_recovery, test_studio_disk_fault, test_studio_backup only), tests/r7/linux_qt/linux_qt.cmake, tests/r6/end_user_paths/end_user_paths.cmake, tests/repo_check/batches/r6-268.cmake, tests/repo_check/batches/r6-271.cmake
- [X] T008 [P] [US1] Update the header comments that say RUN_SERIAL in tests/gui/test_accessible_naming.cpp, tests/gui/test_focus_traversal.cpp, tests/gui/test_keyboard_action_map.cpp
- [X] T009 [US1] Reconfigure, write the after listing and the property diff (contract checks 1-4) to evidence/props-diff.txt and evidence/serial-after.txt
- [ ] T010 [US1] Build Release through the build token; run the 96 converted tests with --repeat until-fail:20 -j 24 through the test pool; log summary in evidence/proof.md
- [ ] T011 [US1] Run the neighbour set (tests/gui tests without RUN_SERIAL or the lock) together with the converted tests at -j 24; summary in evidence/proof.md

## Phase 4: User Story 2 - The three big serial tests carry a named reason (P2)

- [X] T012 [P] [US2] Extend the RUN_SERIAL comment of cli.r6_studio_client_cli_parity and cli.r6_operator_authored_replay in tests/r6/operator/client/client.cmake with "no shared file, folder, port or registry key; serial for CPU contention; MG-1200"
- [X] T013 [P] [US2] Extend the RUN_SERIAL comment of governance.r6_journal_kill_points_3 in tests/r6/experiments.cmake with "kept serial: process-tree kill timing (MG-1197 review)"

## Phase 5: Polish

- [ ] T014 Run `^(governance|docs)\.` and `^build\.tier` through the test pool; record in evidence/proof.md
- [ ] T015 Record serial count and serial wall before -> after in evidence/proof.md; push the branch

## Dependencies

T001 -> T002 -> T003..T008 -> T009 -> T010, T011 -> T014 -> T015. T012/T013 independent of US1.

## Implementation Strategy

MVP = US1 (the time saving). US2 is comments only.
