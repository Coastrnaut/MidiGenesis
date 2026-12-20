# Tasks: Build job limits in the CMake presets (MG-1742)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/job-limit-test.md
**Tests**: the feature is a test (CTest `backlog.cap_0272.ac02_job_limit_in_presets`).

## Phase 1: Foundational

- [ ] T001 Create tests/cmake/preset_job_limits_test.cmake (first line `cmake_minimum_required(VERSION 3.25)`; -DROOT required) with a function that takes a presets JSON text and returns its problems: refuses an `include` field; checks every `buildPresets` entry named `agent-*` for `jobs` = 8; resolves every `testPresets` entry named `agent-*` to `execution.jobs` from itself or "the nearest preset of its `inherits` chain (string or first list element, depth-first, at most 10 levels)" and requires 8; reports an unknown inherited preset and "no agent <kind> preset"

## Phase 2: User Story 1 - agent builds follow the limit from the preset (P1)

- [ ] T002 [US1] In the script, run the check on `${ROOT}/CMakePresets.json`, print each checked preset with its limit, and require 0 problems (FR-001..003)

## Phase 3: User Story 2 - a dropped limit is caught (P1)

- [ ] T003 [US2] In the script, build two planted copies with string(JSON): `jobs` removed from the first agent build preset, and the `agent-ninja-release` test preset's `execution.jobs` set to 16; require a problem naming each (FR-004); end with FATAL_ERROR on problems, else `job limits in presets: OK`

## Phase 4: Polish and registration

- [ ] T004 Register CTest backlog.cap_0272.ac02_job_limit_in_presets in tests/build.cmake (PASS_REGULAR_EXPRESSION "job limits in presets: OK", TIMEOUT 120)
- [ ] T005 [P] Add the sorted row to tests/governance/gate_core_step/core-step-dropped-tests.tsv and add `preset_job_limits_test.cmake` to a reviewed entry in tests/r6/end_user_paths/honesty-reasons.json
- [ ] T006 Reconfigure and run the new test plus governance.r6_test_honesty, governance.cmake_script_policy and the gate_core_step dropped-list checks; record results

## Dependencies

T001 → T002 → T003 → T004 → T006; T005 beside T004.

## Implementation Strategy

MVP is US1; US2 proves the check can fail. One script, one commit per unit.
