# Tasks: `op plan` and `op run` take `--clock` (MG-892)

**Input**: specs/892-mg-892-op-plan-and-op-run-take-clock/ (spec, plan, research, data-model, contracts/op-clock.md,
quickstart)
**Tests**: test-first (governance.r6_operator_clock is written before the wrapper change and fails on today's wrapper
with `op.usage.unknown_option`).

## Phase 1: Setup

- [X] T001 Confirm the runner writes `--clock` verbatim into result.json `started_utc`/`ended_utc` and deviations.md (scripts/experiments/run_experiment.py); record any other wall-clock field in research.md

## Phase 2: Foundational

- [X] T002 Register governance.r6_operator_clock next to the MG-729 checks in tests/governance/CMakeLists.txt (Python and both studio hosts required, LABELS governance, TIMEOUT 600, PASS_REGULAR_EXPRESSION "r6_operator_clock: OK", same PATH/QT environment as cli.r6_operator_wrapper_smoke)

## Phase 3: User Story 1 - Pin the clock of a planned and run experiment (P1)

**Goal**: identical drafts and records; wall-clock fields equal T. **Independent test**: governance.r6_operator_clock.

- [X] T003 [US1] Write tests/r6/operator/wrapper/wrapper_clock.cmake: plant the MG-666 root once (tests/r6/runner/plant.py), sessions `clk` in two session folders, `op plan E93 --dev-bin BIN --clock 2026-01-01T00:00:00Z` and `op run --clock 2026-01-01T00:00:00Z` in each; plan.json, every file under scratch/plan and scratch/run, transcript.jsonl and chain-head.txt byte-identical; result.json `started_utc` and `ended_utc` equal the clock in both runner folders; plan.json runner_argv contains `--clock`; `op replay` of one session gives `replayed`
- [X] T004 [US1] Wrapper: scripts/experiments/studio.py `VERB_OPTIONS["plan"]` and `["run"]` gain `"clock": "value"`; `clock_args(opts)` validates "`YYYY-MM-DDTHH:MM:SSZ` or `YYYY-MM-DDTHH:MM:SS.mmmZ`, a real UTC date-time" and returns `["--clock", T]` or `[]`
- [X] T005 [US1] Templates `runner-dry-run` and `runner` gain the `{clock}` splice placeholder (fill treats it as a list like `{build}`); op_plan passes its clock args to both the dry run and the planned runner_argv, op_run to its runner child

## Phase 4: User Story 2 - Refuse an invalid clock (P1)

- [X] T006 [US2] In wrapper_clock.cmake: `op plan E93 ... --clock 2026-13-01T00:00:00Z` exits 5 with code `op.validation.clock` and message naming `field clock`, and no session folder exists; `op run --clock yesterday` on a planned session exits 5 with the same code and the transcript bytes are unchanged; `--clock` without a value exits 2
- [X] T007 [US2] clock_args is called before `Session(...)` in op_plan and op_run (no session created, no child started)

## Phase 5: User Story 3 - Unchanged without the option (P1)

- [X] T008 [US3] Guide: docs/lab/engineering/rounds/round6/operator/op-cli.md Verbs rows for `plan` and `run` show `[--clock T]`, the format, that each verb uses only its own clock, and exit 5; Templates rows show `[--clock T]`
- [X] T009 [US3] Run `ctest -R "^(governance\.r6_operator_wrapper_table|governance\.r6_operator_wrapper_schema|cli\.r6_operator_wrapper_smoke|governance\.r6_operator_clock)$"` on the slot Release build; the smoke test passes unchanged (no clock, replay_mismatch on deviations.md still expected)

## Phase 6: Polish

- [ ] T010 Run the governance/docs ctest on the slot build and regenerate any generated doc the change touches

## Dependencies

T001 -> T002 -> T003 (fails) -> T004 -> T005 -> T006/T007 -> T008 -> T009 -> T010.

## Implementation strategy

MVP is US1 (T003-T005); US2 and US3 are the refusal and no-change proofs in the same test and guide.

## Phase 7: Convergence

- [X] T011 Make governance.r6_operator_clock hold on the merged main: one planted root per session and one for the replay (the runner keeps song folders, so same-clock runs in one root get <utc>-N folders), read started_utc/ended_utc from the runner manifest.json, and expect one rejected op.validation.clock record and no child record for a refused run per SC-001, SC-002, FR-003 (partial)
