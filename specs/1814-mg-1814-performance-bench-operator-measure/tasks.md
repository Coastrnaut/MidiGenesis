# Tasks: Bench three numbers (MG-1814 AC-1)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/edit-latency.md

## Phase 1: User Story 1 - three separate numbers against their budgets (P1)

**Goal**: every bench report carries `edit_latency` with completion, edit and first_playable, each with statistic,
budget_ms and within_budget. **Independent test**: `backlog.cap_0315.ac01_edit_latency_three_numbers`.

- [X] T001 [US1] Add `edit_latency` (project 128 x 8; completion median budget 20000; edit p50/p90/p95/p99 over 20 edits per iteration, statistic p95_ms, budget 250; first_playable median budget 5000; rule; budget_note) in src/cli/studio/studio_bench.cpp
- [X] T002 [US1] Add the `large_only` parameter (skips grid cells and engines) and list failed entries as `edit_latency/<entry>` in failed_stages in src/cli/studio/studio_bench.cpp
- [X] T003 [US1] Describe `edit_latency` and `large_only` in the command's catalog params/output text in src/cli/studio/studio_bench.cpp
- [X] T004 [P] [US1] Add the optional `edit_latency` property to resources/bench/bench-report.schema.json
- [X] T005 [P] [US1] Write the cmake -P driver tests/cli/bench/edit_latency_check.cmake (runs the bench with large_only, warmup 0, iterations 2; asserts fields, percentile order, edits = 40, within_budget consistent with the value and budget, no combined field; prints `edit latency check: OK`)
- [X] T006 [US1] Register `backlog.cap_0315.ac01_edit_latency_three_numbers` (TIMEOUT 120) in tests/cli/CMakeLists.txt and add its dropped-list row in tests/governance/gate_core_step/core-step-dropped-tests.tsv

## Phase 2: Polish

- [X] T007 Build midigenesis_ws and the tests, run the test plus `cli.r6_bench_smoke`, regenerate the interface index if the catalog changed

## Dependencies

T001 -> T002 -> T003; T004, T005 independent; T006 after T005; T007 last.
