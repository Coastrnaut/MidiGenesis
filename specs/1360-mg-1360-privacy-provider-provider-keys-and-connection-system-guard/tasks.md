# Tasks: MG-1360 Bounded local reasoning: complete plans, split usage and an honest limit reason

**Input**: Design documents from `specs/1360-mg-1360-privacy-provider-provider-keys-and-connection-system-guard/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/reasoning-pair.md, quickstart.md

**Tests**: required by the acceptance (planted faults below). Scripted mock providers only (`RealArmBudget::allowMock`);
no real model, no provider call, zero outbound connections; mock cells stay marked and never count.

**CTest regex** (targeted run after the final `git merge main`):
`^(backlog\.cap_0074\.ac0[12]_.*|cli\.bench_reasoning_pair|core\.bench_cell_turn_diagnostics|core\.bench_turns_full_diagnostics|governance\.interface_index)$`

**Planted faults** (each must make its test fail if the rule is removed):

- **P1** syntactically complete plan with an empty arrangement (sections and tracks, no notes): must not count as complete
  (SC-001).
- **P2** healthy short answer: stop `end_turn`, short valid plan, breakdown reported with a large reasoning share: limit
  reason must be `none`, never `reasoning` (SC-002).
- **P3** reasoning-heavy answer cut at the cap with a breakdown and blank text (`response.truncated`): `reasoning`.
- **P4** the same cut without a breakdown: `unknown`, and the message names no reasoning cause.
- **P5** answer cut while writing (visible text, stop `max_tokens`): `output`.
- **P6** unreported usage: split `not_reported`, never 0/0.
- **P7** reasoning greater than output in a response: split `inconsistent`, other fields kept.
- **P8** bounded report with one seed missing: pair refused `bench.pair_mismatch` naming the brief and seed.
- **P9** a bounded report whose cells carry no setting: refused `bench.pair_setting` ("reasoning setting not recorded").
- **P10** a Claude arm with a reasoning setting: `bench.reasoning_local_only` with zero sends on the mock.

## Phase 1: Setup

- [ ] T001 Create the test program skeleton tests/evolution/reasoning_pair_check.cpp (modes `ac01`, `ac02`; scripted
  mock provider scaffold copied from tests/evolution/cell_turns_check.cpp) and register it in
  tests/evolution/CMakeLists.txt as `mg_test_program(mg_core_tests bench_reasoning_pair_check evolution/reasoning_pair_check.cpp)`

## Phase 2: Foundational

- [ ] T002 Add `std::string reasoning` to `RealArmBudget` ("" | "off" | "low" | "medium" | "high"; other values
  bench.bad_config in `validateRealBudget`) in include/midigenesis/evolution/comparative_benchmark.h and
  src/evolution/comparative_benchmark.cpp
- [ ] T003 Add Cell fields `reasoningSetting`, `usageSplitState` ("reported" | "not_reported" | "inconsistent"),
  `visibleTokens`, `limitReason` ("none" | "reasoning" | "output" | "unknown"), `emptyArrangement` in
  include/midigenesis/evolution/comparative_benchmark.h
- [ ] T004 Write the new cell keys `reasoning_setting`, `usage_split` {state, visible, reasoning}, `limit_reason`,
  `empty_arrangement` in `reportToJson` only when `reasoningSetting` is non-empty, and read them in `reportFromJson` when
  present, in src/evolution/comparative_benchmark.cpp (old reports: no new key, bytes unchanged)

## Phase 3: User Story 1 - Same briefs, with and without bounded reasoning (P1)

**Goal**: complete-plan counts and a pair report over two runs. **Independent test**: `ac01` mode.

- [ ] T005 [US1] In `generateRealArm` (src/evolution/comparative_benchmark.cpp ~line 568) refuse a non-empty
  `b.reasoning` on an arm whose `provider` is "claude" with `bench.reasoning_local_only` before any send; for a local arm
  set `req.reasoning = b.reasoning` and `cell.reasoningSetting`
- [ ] T006 [US1] Set `cell.emptyArrangement` after compile when no track holds a note (status stays "ok") in
  src/evolution/comparative_benchmark.cpp
- [ ] T007 [US1] Add include/midigenesis/evolution/reasoning_pair.h and src/evolution/reasoning_pair.cpp (mg_core
  sources list) with `reasoningPairReport(off, bounded, arm)`: codes `bench.pair_arm`, `bench.pair_setting`,
  `bench.pair_mismatch`; schema `mg.bench.reasoning_pair/1`; rows sorted by prompt then seed; `complete` = status ok and
  not `empty_arrangement`; totals per side
- [ ] T008 [US1] Add the studio command `bench reasoning-pair --off FILE --bounded FILE --arm ARM [--json]` in new
  src/cli/studio/studio_bench_pair.cpp, registered in src/cli/studio/studio_commands.cpp beside `addBenchCommand`
  (exits 0, 2 usage, 3 io / bench.bad_report, 4 bench.pair_*; writes and sends nothing; songOptional)
- [ ] T009 [US1] Add `--reasoning off|low|medium|high` to the bench mode of tests/tools/real_validation.cpp (provider
  local only; `usage:` refusal exit 2 for claude, as `--effort` at ~line 6541) passed into `RealArmBudget::reasoning`
- [ ] T010 [US1] Test `backlog.cap_0074.ac01_compare_complete_parsable_local_plans` in tests/evolution/reasoning_pair_check.cpp
  mode `ac01`: two mock runs of `local-llm` on two dev briefs x two seeds (off and medium); faults P1, P6, P8, P9, P10;
  the off-side request carries reasoning "off"; an old report (no setting) rewrites byte for byte; register in
  tests/evolution/CMakeLists.txt with PASS_REGULAR_EXPRESSION "bench_reasoning_pair_check ac01: OK"
- [ ] T011 [US1] CLI check `cli.bench_reasoning_pair` in tests/cli/bench/reasoning_pair_cli.cmake (two report fixtures
  written by the test at run time: exit 0 with the JSON schema, exit 4 with bench.pair_mismatch, exit 3 on a missing file,
  exit 2 without --arm), registered in tests/cli/CMakeLists.txt

## Phase 4: User Story 2 - An honest reason when the limit is hit (P1)

**Goal**: typed limit reason and usage split. **Independent test**: `ac02` mode.

- [ ] T012 [US2] In `CellCounter::send` (src/evolution/comparative_benchmark.cpp ~line 375) track for the run with a
  setting: every response reported usage and `usage.reasoningReported`; any response with reasoning > output; and the
  last counted response's ending (limit hit: raw stop `max_tokens` / `length` or failure `response.truncated`; visible:
  non-blank text or a tool call; breakdown reported)
- [ ] T013 [US2] After the cell ends, set `usageSplitState`, `visibleTokens = outputTokens - reasoningTokens` (only
  "reported") and `limitReason` by FR-004 from the ending response, including a failure before any answer, in
  src/evolution/comparative_benchmark.cpp
- [ ] T014 [US2] Test `backlog.cap_0074.ac02_known_fixtures_reasoning_heavy_answers` in
  tests/evolution/reasoning_pair_check.cpp mode `ac02`: fixtures P2, P3, P4, P5, P7 under a bounded cap (maxTokens 256);
  each cell's stop reason, limit reason and whether a valid plan was kept are compared to the expected table; register
  with PASS_REGULAR_EXPRESSION "bench_reasoning_pair_check ac02: OK"

## Phase 5: Polish

- [ ] T015 Regenerate the interface index for comparative_benchmark.h and the new reasoning_pair.h
  (tests/resources/generated/reference/interfaces/interface-index.json; `governance.interface_index`)
- [ ] T016 Run the targeted regex above through the test token after the final `git merge main`; report per test

## Dependencies

- T001 -> T010, T014. T002-T004 block both stories. US1 (T005-T011) and US2 (T012-T014) touch the same source file:
  run US1 then US2. T015-T016 last.

## Parallel examples

- T007 (new files) and T009 (developer tool) can run beside T005-T006.
- T011 (cmake script) can be written beside T010.

## Implementation strategy

MVP is US1 plus US2 (both P1, one acceptance each). No split: about 3 h.
