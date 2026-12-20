# Tasks: Studio action audit rows relabelled to existing studio commands (MG-1860)

**Input**: [plan.md](plan.md), [spec.md](spec.md), [research.md](research.md), [contracts/audit-rules.md](contracts/audit-rules.md)

## Phase 1: Setup

- [X] T001 Confirm the slot build has `midigenesis`, `midigenesis_ws` and `mg_repo_check` (Release, agent-ninja preset) and capture the studio catalog for the mapping in research.md (build/windows-msvc-ninja/Release)

## Phase 2: User Story 1 - The audit names the existing studio command (P1)

Independent test: `governance.r6_studio_action_audit` and `docs.r6_studio_action_audit` pass; no planned row names MG-685 or MG-691.

- [X] T002 [US1] Relabel the 27 rows of the research.md table to `studio:<command>`, point the 8 rows without a command at `planned:MG-3783` (exact MCP keys `export.audio_preview`, `export.lanes`, `metrics.styles`, `metrics.catalog`; `export.*` to `studio:export`), and remove the planned_commands entries `analyze`, `bench`, `lab`, `theory` in tests/cli/studio/audit/coverage-map.json
- [X] T003 [US1] Regenerate tests/resources/generated/reference/cli/studio-action-audit.json and .md with tests/cli/studio/audit/studio_action_audit.cmake MODE=write

## Phase 3: User Story 2 - The audit refuses a stale or false label (P1)

Independent test: the repo_check self-test of studio-action-audit and `backlog.cap_0342.ac01_cover_remaining_studio_action_headle` pass.

- [X] T004 [US2] Read the ledger's passed ids and add the `planned_passed` defect for row values and every planned_commands entry in tools/repo_check/checks/studio_action_audit.cpp (contract text in contracts/audit-rules.md)
- [X] T005 [US2] Add self-test cases (row naming a passed id, planned_commands entry naming a passed id, pending id accepted) in tools/repo_check/checks/studio_action_audit.cpp
- [X] T006 [US2] Write the acceptance driver tests/cli/studio/audit/cap_0342_ac01.cmake (`cmake_minimum_required(VERSION 3.25)` first; real run expects 0 defects; scratch-root copy with a planted studio row without a command and a planted planned row naming MG-691 expects exit 1, `unknown_command` and `planned_passed`; prints `cap_0342 ac01: OK`)
- [X] T007 [US2] Register `backlog.cap_0342.ac01_cover_remaining_studio_action_headle` in tests/cli/CMakeLists.txt beside the audit tests; add its reviewed entry to tests/r6/end_user_paths/honesty-reasons.json and, if the core filter drops it, its row to tests/governance/gate_core_step/core-step-dropped-tests.tsv

## Phase 4: Polish

- [X] T008 Build the touched targets, run the targeted tests (`studio_action_audit`, `cap_0342`, repo_check self-test, `governance.(interface_index|r6_test_honesty|cmake_script_policy)`, `core.gate_core_step_dropped_list`) and record the results in the hand-back

## Dependencies

T001 -> T002 -> T003; T004 -> T005; T003 and T005 -> T006 -> T007 -> T008. US1 and US2 touch different files (map vs check) and may proceed in parallel after T001.
