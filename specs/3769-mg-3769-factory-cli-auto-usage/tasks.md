# Tasks: Factory CLI runner: automatic usage reader (MG-3769)

**Input**: specs/3769-mg-3769-factory-cli-auto-usage/ (spec.md, plan.md, research.md, data-model.md, contracts/, quickstart.md)

**Tests**: requested by the acceptance criteria (AC-1..AC-5); synthetic only, the fake Claude Code program.

## Phase 1: Setup

- [X] T001 Register the test program `factory_auto_usage` and CTest `cli.factory_auto_usage` (Qt, offscreen, timeout 600, MG_WS_EXE, MG_CLI_EXE, MG_FAKE_CLAUDE, MG_CLAUDE_CLI_FIXTURES) in tests/cli/CMakeLists.txt next to `cli.factory_cli_route`

## Phase 2: Foundational

- [X] T002 Add `using UsageReaderMaker = std::function<std::function<std::optional<ai::UsageReading>()>(const std::map<std::string, std::string>& options, const std::filesystem::path& logDir)>` and an optional `const UsageReaderMaker& usageReader = {}` parameter to `runFactoryCommand` in src/cli/factory_batch_cli.h
- [X] T003 Parse the flag `--auto-usage` in src/cli/factory_batch_cli.cpp (flags set; usage text lines for run, rerun and interleave); refuse it with `factory.route_unavailable` (exit 7, naming midigenesis_ws) when the host gives no reader (FR-010); nothing new is built without the flag (FR-002)

## Phase 3: User Story 1 - an unattended run reads its own usage (P1)

**Goal**: run, rerun and interleave gate and settle each send with reader readings. **Independent test**: AC-1 case.

- [X] T004 [US1] Implement `mg::wscli::factoryUsageReader()` in src/cli_ws/factory_host.cpp/.h: the program (fake with prefix `fake_claude_cli` and its test settings including FAKE_CLAUDE_USAGE_FIXTURE and FAKE_CLAUDE_USAGE_EXIT, else `CliStudioRoute::findProgram(--claude)` resolved at the first reading), a `CliStudioRoute` whose data folder is the log folder, a mutex around each `readUsage()` (FR-009), source set to `reader`; any failure returns no reading
- [X] T005 [US1] Set `ro.usage` for run and rerun (log folder: the run folder) and `io.base.usage` for interleave (log folder: `--out`) in src/cli/factory_batch_cli.cpp when `--auto-usage` is given; the `--detach` path already re-passes every argument except `--detach`, so the detached runner gets `--auto-usage` (FR-011)
- [X] T006 [US1] Pass `factoryUsageReader()` to `runFactoryCommand` in src/cli_ws/ws_cli.cpp
- [X] T007 [US1] Record source_documented false for usage_source `reader` in src/ai/factory/factory_run.cpp (FR-007, owner decision 218)
- [X] T008 [US1] Test AC-1 in tests/cli/factory/test_factory_auto_usage.cpp: 3-cell plan, consent, planted report 10%/20%, `run --auto-usage` with no typed reading: exit 0, 3 attempt records with budget usage_source `reader`, usage_before, usage_after, settled true, source_documented false; usage-log.jsonl has 6 ok lines and no report text; a `rerun --auto-usage` of a cell is gated the same way

## Phase 4: User Story 2 - the limits still hold (P1)

**Goal**: 79% weekly stop and five-hour pause from reader readings. **Independent test**: AC-2 cases.

- [X] T009 [US2] Test in tests/cli/factory/test_factory_auto_usage.cpp: `--cap-cells 1` sends one cell under the limits, then a planted weekly 79% report: exit 5 `cli.usage.weekly_stop`, no second attempt; a fresh run with five-hour at the arm's pause limit: exit 4 `cli.usage.five_hour_pause`, no attempt

## Phase 5: User Story 3 - a failed reading never guesses (P1)

**Goal**: failures pause with nothing sent. **Independent test**: AC-3 cases.

- [X] T010 [US3] Test in tests/cli/factory/test_factory_auto_usage.cpp: report exit 1, unparsable report, and an API-key variable set: each exit 4 `factory.usage_unknown`, no attempt folder; the log line carries `cli.usage.reader_failed` or `cli.usage.api_key_set` with the variable name only (timeout, no start and an unwritable log are MG-3662's `readUsage` paths, tested there)

## Phase 6: User Story 4 - nothing changes without the flag; no credentials touched (P1)

**Goal**: AC-4 and AC-5. **Independent test**: the no-flag and canary cases.

- [X] T011 [US4] Test in tests/cli/factory/test_factory_auto_usage.cpp: without the flag and with a planted report: exit 4 `factory.usage_unknown`, no usage-log.jsonl; `midigenesis factory run --auto-usage` exit 7 `factory.route_unavailable` naming midigenesis_ws; `midigenesis_ws factory interleave ... --auto-usage` on a 2-run plan settles every position; `run --detach --auto-usage` is accepted by the parser (FR-011, no runner left behind: checked with `--dry-run`)
- [X] T012 [US4] Credentials canary in tests/cli/factory/test_factory_auto_usage.cpp: every reader run uses a fake HOME, USERPROFILE and APPDATA holding `.claude/.credentials.json` (and `%APPDATA%/Claude/.credentials.json`) with a canary text; after all cases, the canary occurs in no output, no usage-log line and no file of any run folder, and each canary file's bytes and modification time are unchanged (FR-006, SC-005)

## Phase 6b: Scope addition (owner decision 322)

- [X] T015 [US2b] Accept weekly-only reports in src/ai/cli_usage_reader.cpp (`UsageReading::fiveHourReported` in include/midigenesis/ai/cli_send_guard.h; malformed session line and missing weekly still fail; the first line of each kind counts); log line five_hour_percent null + five_hour_reported false
- [X] T016 [US2b] Skip the five-hour pause when not reported in src/ai/factory/factory_run.cpp (`checkUsage`) and src/ai/cli_send_guard.cpp (`decideSend`); record usage_before/usage_after through one helper; the studio call record in src/qt/cli_studio_route.cpp writes the same form
- [X] T017 [US2b] Tests: tests/ai/cli_usage_reader_check.cpp (weekly-only valid, malformed session, two session lines, no all-models weekly) and the AC-6 block of tests/cli/factory/test_factory_auto_usage.cpp (weekly-only run continues, weekly-only 79% stops, no weekly pauses, malformed session pauses)

## Phase 7: Polish

- [X] T013 [P] Document `--auto-usage` in docs/cli/README.md (Song factory section): what it reads, the unchanged guard, failures pause, the usage log, credentials never read
- [X] T014 Build the needed targets and run `cli.factory_auto_usage`, `cli.factory_cli_route` and the factory/cli targeted tests, then `ctest --preset agent-ninja-product` once (tests/ and CMake changed). Lead decision 2026-12-19: the product-guard run is left to the gate (coordinator: "skip agent-ninja-product, the gate runs it"); targeted run 12/12 plus 7 factory regressions passed

## Dependencies

T001-T003 before the stories; T004-T007 before T008-T012; T013 any time; T014 last. User stories 2-4 depend on US1's plumbing only.

## Parallel opportunities

T013 runs beside the code tasks; test cases T008-T012 share one file and are written in order.

## Implementation strategy

MVP: US1 (T001-T008). Then the guard, failure and no-flag/credentials cases, docs, then the targeted run and the product guards.
