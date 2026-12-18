# Tasks: The quiet marker stops gates, builds and tests

**Input**: spec.md, plan.md, research.md, data-model.md, quickstart.md.

## Phase 1: User Story 1 - A gate does not start in a quiet window (P1)

**Independent test**: a gate run with QUIET in its private token folder.

- [ ] T001 [US1] In cmake/gate.cmake, inside the token-dir block after `_gate_tokdir` is known and before `file(LOCK ... gate.lock)`: when GATE_ACTION is run or prepare and `${_gate_tokdir}/QUIET` exists, read its first line with `cmake -E cat` and stop with FATAL_ERROR "Gate refused: quiet stretch: <path> exists (<first line>); ..." (FR-001, FR-002, FR-004); document it in the block's comment

## Phase 2: User Story 2 and 3 - Nothing changes without the marker; started runs go on (P1, P2)

- [ ] T002 [US2] [US3] Create tests/r6/gate_workflow/quiet_test.cmake (pattern of unknown_option_test.cmake): private repo with copies of cmake/gate.cmake and cmake/msvc_flags_guard.cmake, private token folder; cases 1-7 of plan.md (run and prepare refused with path and first line, no run folder, no gate.owner; empty marker refused; step and commands not refused; no marker passes pass-probe; GATE_TOKEN_DIR=OFF not refused); print "gate_quiet: OK (N checks)" (FR-003, FR-006)
- [ ] T003 [US2] Register governance.gate_quiet in tests/governance/CMakeLists.txt after governance.gate_unknown_option (TIMEOUT 300, PASS_REGULAR_EXPRESSION "gate_quiet: OK", FAIL_REGULAR_EXPRESSION "FAIL "), and add gate_quiet to MG_GATE_GOVERNANCE in tests/gate_scope.cmake beside gate_unknown_option (analysis A1), and add a reason entry for quiet_test.cmake to tests/r6/end_user_paths/honesty-reasons.json (governance.r6_test_honesty requires one for every pass-pattern test)

## Phase 3: Polish

- [ ] T004 Reconfigure; run governance.gate_quiet, governance.build_token (FR-005, unchanged) and governance.gate_unknown_option; record the results in specs/3465-mg-3465-quiet-marker-refusal/quickstart.md

## Dependencies

T001 -> T002 -> T003 -> T004. MVP: T001 with the test of T002.
