# Tasks: Bench reports render tail, preemption, and edit and export latency for each fixture

**Input**: Design documents from `specs/3805-mg-3805-bench-render-tail-and-per-fixture/`

## Phase 1: Foundation

- [ ] T001 Add `part` to the command, its parameter and output formats in src/cli/studio/studio_bench.cpp; refuse it beside `large_only` when they differ (FR-007)
- [ ] T002 Add `part`, `render_latency` and `fixture_latency` to resources/bench/bench-report.schema.json (FR-009)

## Phase 2: User Story 1 - The operator sees tail and preemption apart (P1)

**Goal**: two separate numbers.

**Independent test**: `backlog.cap_0315.ac06_render_tail_and_preemption`

- [ ] T003 [US1] Write tests/cli/bench/render_latency_check.cmake: "0 < audible_ms <= rendered_ms", "p50 <= p95 <= max", "old silent p50 <= new audible p50", equal tails in two runs, no old frame after a claim; planted: one render time for both, a missing tail, old frames after the claim (FR-001..FR-004, FR-010, SC-001, SC-002, SC-004)
- [ ] T004 [US1] Add the tail and preemption to src/cli/studio/studio_bench.cpp and register the test in tests/cli/CMakeLists.txt

## Phase 3: User Story 2 - The operator compares edit and export across songs (P1)

**Goal**: two numbers for each fixture.

**Independent test**: `backlog.cap_0315.ac07_edit_export_latency_per_fixture`

- [ ] T005 [US2] Write tests/cli/bench/fixture_latency_check.cmake: five fixtures with their notes and both numbers, "no block holds a number over all fixtures, and no row holds one for edit and export together"; planted: one number over all, edit and export together, a fixture without its export (FR-005, FR-006, SC-003, SC-004)
- [ ] T006 [US2] Add the fixture rows to src/cli/studio/studio_bench.cpp and register the test in tests/cli/CMakeLists.txt

## Phase 4: Polish

- [ ] T007 Regenerate tests/resources/generated/reference/cli/cli-reference.md and command-catalog.md, and the interface index if its check asks
- [ ] T008 Build; run both tests, cli.r6_bench_smoke, backlog.cap_0315.ac01_edit_latency_three_numbers, the catalog tests and the governance checks; record them in specs/3805-mg-3805-bench-render-tail-and-per-fixture/evidence/run.md
- [ ] T009 Plant both ledger faults in a temporary build of src/cli/studio/studio_bench.cpp, record the failing lines in evidence/planted.md, and restore the file

## Dependencies

T001 and T002 first; T003 and T005 are independent files; T004 and T006 change the same source, one after the other; T007
after T006; T008 after T007; T009 last.

## Implementation strategy

Story 1, then story 2; each can be shown alone through `part`.
