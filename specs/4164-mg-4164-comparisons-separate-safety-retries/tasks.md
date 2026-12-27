# Tasks: Answers after a safety stop are their own group in comparisons of arms (MG-4164)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/ in `specs/4164-mg-4164-comparisons-separate-safety-retries/`

**Tests**: requested by the spec (SC-001..SC-006); each story's tests are listed with it.

## Phase 1: Setup

- [ ] T001 Read the MG-4119 readers this feature reuses (`safetyStopOf`, `streamFacts`, `withAcceptedJoin`, `readRunCells`, `checkBenchCellsJsonl`) in src/ai/factory/factory_cells.cpp and src/ai/factory/factory_join.cpp; no change

## Phase 2: Foundational

- [ ] T002 Declare `std::string safetyGroupOf(const std::filesystem::path& runDir, int cell, const std::string& route)` and the `withCells` switch of `checkBenchCellsJsonl` in include/midigenesis/ai/factory.h
- [ ] T003 Implement `safetyGroupOf` in src/ai/factory/factory_cells.cpp by the six rules of data-model.md ("answer" = bench done or `safety_retried` with a valid acceptance; block or bench mark first; only route `cli` reads `stream.jsonl`, at most 64 MiB; "missing, empty, unreadable or over 64 MiB → `safety_stop_unknown`"; stop, event or retry line with no other model → `answered_after_safety_stop`)

## Phase 3: User Story 1 - the summary of a run shows the group (P1)

Goal: export marks the group; check counts it with and without; `--json` lists the cells.
Independent test: `core.factory_cells` planted run with 2 answers, 1 answer after a stop, 1 refusal; `cli.factory_cells`.

- [ ] T004 [US1] In `readRunCells` (src/ai/factory/factory_cells.cpp) read the route from run.json's arm and add `"group"` to a line only when `safetyGroupOf` names one; other lines unchanged (FR-001, FR-003)
- [ ] T005 [US1] In `checkBenchCellsJsonl` accept `group` only as `answered_after_safety_stop` or `safety_stop_unknown` (else `factory.cell_incomplete`, line and `group`); count `groups` and `without_groups` {lines, old, states}; add both only when a group count is above zero; with `withCells` add the two cell lists in file order (FR-004..006, FR-013)
- [ ] T006 [US1] Pass `--json` to the check in src/cli/factory_batch_cli.cpp (`factory cells --check FILE [--json]`; `--json` with `--run` changes nothing) and update the usage line
- [X] T007 [P] [US1] Add planted cases to tests/core_standalone/factory_cells_check.cpp: record block, bench mark, accepted retry, unaccepted retry (no group), refusal (no group), and the export of a run without a stop byte for byte as before (SC-001, SC-002) (reader QQ at 0d91772b89, C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-qq-verdicts.md: text and code right, all six cases at factory_cells_check.cpp:263-321; open until a log shows `core.factory_cells` passed) **Result**: core.factory_cells passed in gate 1 on 336579c95f, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T204027Z/test-release.log (the test and the factory files are the same there as on 02ccc5a8ff; the later comparison of the unknown cells with 1, 2, 3 still needs a run)
- [ ] T008 [P] [US1] Extend tests/cli/factory_cells.cmake: a list with one group line gives `groups` 1, done 3 with and 2 without; the planted pooled list (mark removed) has no `groups`; `--json` lists `[3]` whose length equals the count; a wrong `group` gives exit 2 `factory.cell_incomplete`; today's good.jsonl output is byte for byte the same with and without `--json` (SC-001, SC-002, SC-006) (written 2026-12-23, not run)

## Phase 4: User Story 2 - old records decided by their stream (P1)

Goal: answers without a mark are decided from `stream.jsonl`; a missing stream is unknown.
Independent test: planted old records in `core.factory_cells`.

- [ ] T009 [P] [US2] Add planted old records to tests/core_standalone/factory_cells_check.cpp using tests/fixtures/claude_cli/safety_stop_retry_ok.jsonl (group), a missing stream and an empty stream (`safety_stop_unknown`), a normal stream (no group) and an API-route run without a stream (no group) (SC-003)

## Phase 5: User Story 3 - the backend check never pools the group silently (P2)

Goal: optional cell mark, unit declaration, `backend_check.safety_pooled`, per-unit groups in the report.
Independent test: `evidence.cli_backend_fields`, `evidence.cli_backend_check`.

- [ ] T010 [US3] Add `safetyStopGroup` to `CellRecord` (tools/evidence/cli_backend.h) and accept `safety_stop_group` only as `answered_after_safety_stop` or `safety_stop_unknown` in tools/evidence/cli_backend.cpp (else `backend_fields.safety_stop_group`, naming the line); the `backend-fields` report is unchanged (FR-007)
- [ ] T011 [US3] In tools/evidence/cli_backend_check.cpp parse the unit field `safety_stop_group` (only `included`, else `backend_check.plan`), add the `safety_pooled` rule for every unit after its existing rules, and add `safety_stop_groups` and the two totals in `counts` only when a cell record has the mark (FR-008..010)
- [ ] T012 [P] [US3] Add fixtures tests/evidence/cli_backend/fixtures/safety-cells.jsonl, plans/safety-mixed.json, plans/safety-included.json, plans/safety-only.json and a bad-safety-group.jsonl; extend tests/evidence/cli_backend/check.cmake (fail `backend_check.safety_pooled`, pass declared with counts, pass group-only, today's report bytes unchanged) and tests/evidence/cli_backend/fields.cmake (refused value) (SC-004) (written 2026-12-23, not run; the reports from before the change are plans/split.expected.json and plans/switched.expected.json)

## Phase 6: Polish

- [ ] T013 [P] Update docs/cli/README.md (factory cells section) and the help text of `mg_evidence backend-check` for the groups
- [ ] T014 Combined build (needed targets only) and the targeted tests of quickstart.md: `^(core\.factory_cells|cli\.factory_cells|evidence\.cli_backend_fields|evidence\.cli_backend_check|core\.factory_run|cli\.factory_.*)$`, plus `governance.interface_index` for the header change (SC-005: no test starts Claude Code or sends)

## Dependencies

T001 → T002 → T003 → US1 (T004..T008) and US2 (T009, needs T004); US3 (T010..T012) depends only on T001. T013 any time after T006
and T011. T014 last.

## Parallel examples

- After T003: T007, T008 and T010 touch different files.
- T012 beside T004..T006.

## Implementation strategy

MVP is US1 plus US2 (the summaries research reads); US3 follows in the same branch. One combined build and test at the end (T014).

## Phase 7: Convergence

- [ ] T015 Put `evidence.cli_backend_check` and `evidence.cli_backend_fields` (labels `evidence,full,tier_gate`, so they are outside the gate's product suite) into the gate's product guards, or add a gate-scope test that runs the MG-4164 cases of tests/evidence/cli_backend/check.cmake and fields.cmake, so `backend_check.safety_pooled`, the per-unit `safety_stop_groups` report and the refused cell value are proven in the gate per FR-007, FR-008, FR-009, SC-004 (partial)
- [ ] T016 Add a plan fixture with a unit `"safety_stop_group"` other than `included` (expect `backend_check.plan`) and a mixed unit that also pools API and CLI cells (expect both `pooled` and `safety_pooled`) to tests/evidence/cli_backend/check.cmake per FR-010, FR-008 (missing)
