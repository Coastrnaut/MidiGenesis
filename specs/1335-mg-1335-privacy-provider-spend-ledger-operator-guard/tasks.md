# Tasks: Paid-run guards before the first send and after a spend refusal (MG-1335)

**Targeted tests** (agent, after the final `git merge main`, through the test token):
`ctest --preset agent-ninja-release -R "^(backlog\.cap_0049\.ac01_refuse_paid_run_wrong_dirty_build|backlog\.cap_0049\.ac02_stop_driver_after_consecutive_zero_t|evidence\.run_preflight_selftest|backlog\.cap_0272\.ac03_run_from_freeze_record|core\.factory_run|cli\.factory_cli_route|test_resilience_http|governance\.(r6_test_honesty|cmake_script_policy))$"`
plus `ctest --preset agent-ninja-product` (the change touches tests/ and CMake files).

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/guard-tests.md, quickstart.md
**Never**: a live run, a real provider, a real key or any spend. Loopback mock server, stand-in CLI and a test key value
only; every record is a mock. Paid runs stay owner/operator-run.

## Phase 1: Setup

- T001 dropped (research, 2026-12-25): the planted runner script counts the starts.

## Phase 2: Foundational

- [x] T002 (outside reader, closeout/reads-night-2.md section 26) In tests/evidence/run_preflight/run_preflight.cmake generalise the case-group switch (today `if(NOT CASES STREQUAL "freeze_record")`, line ~191): the default cases run only when `CASES` is empty, the `freeze_record` group when `CASES` is empty or `freeze_record`, the new `paid_run_build` group when `CASES` is empty or `paid_run_build`; so `evidence.run_preflight_selftest` runs all three and each acceptance test runs only its own group; existing cases unchanged

## Phase 3: User Story 1 - A paid run on a wrong or dirty build never starts (P1)

**Goal**: AC-1 on the run command. **Independent test**: three refusals with zero stand-in starts and an unchanged
spend journal; the clean control starts.

- [x] T003 (outside reader, closeout/reads-night-2.md section 26) [US1] In the `paid_run_build` group of tests/evidence/run_preflight/run_preflight.cmake write a `jan1` profile and a planted spend journal. The group plants its own runner script, passed with --runner and --python; its first act is to append one line to starts.txt in the case folder. "No entry started" means that starts.txt does not exist after the refusal; the clean control has exactly one line
- [x] T004 (outside reader, closeout/reads-night-2.md section 26) [US1] Add a helper `run_paid(case want_code)` in the same file: run `mg_evidence run --entry E03` with the profile, the journal, --out, --runner and --python; then assert exit 7, that result.json in --out has outcome not_run and a reason that starts with the expected code, that starts.txt does not exist, and that the spend journal's SHA-256 is unchanged
- [x] T005 (outside reader, closeout/reads-night-2.md section 26) [US1] Cases `paid_version_mismatch` (plant as `version_mismatch` → exit 7 `wrong_build`), `paid_not_frozen_folder` (as `not_frozen_folder` → 7 `wrong_build`), `paid_dirty_tree` (as `dirty_tree` → 7 `dirty_tree`) in tests/evidence/run_preflight/run_preflight.cmake
- [x] T006 (outside reader, closeout/reads-night-2.md section 26) [US1] Control case `paid_clean` in the same file: starts.txt has exactly one line (the run may end later for planted reasons)
- [x] T007 (outside reader, closeout/reads-night-2.md section 26) [US1] Register `backlog.cap_0049.ac01_refuse_paid_run_wrong_dirty_build` in tests/evidence/CMakeLists.txt after `backlog.cap_0272.ac03_run_from_freeze_record` with the same arguments, `-DWORK=${CMAKE_BINARY_DIR}/evidence/cap0049_paid_run_build`, `-DCASES=paid_run_build`, `LABELS evidence TIMEOUT 900`, comment `# MG-1335 (CAP-0049 AC-1)`
- [x] T008 (outside reader, closeout/reads-night-2.md section 26; not needed, nothing started) [US1] Only if T005 shows a start before the refusal (FR-010): move the refusal in tools/evidence/run.cpp before the first entry start (the `runSharedPreflight` call, ~line 464, already precedes entries; keep MG-1334's lock-then-preflight order if that feature is merged)

## Phase 4: User Story 2 - The driver stops at a zero-token spend refusal (P1)

**Goal**: AC-2 end to end over loopback. **Independent test**: 2 requests for 4 cells, cells 3-4 unstarted, 429 and
plain 400 not spend refusals.

- [x] T009 (outside reader, closeout/reads-night-2.md section 26) [US2] Create tests/qt/spend_stop_http_check.cpp: `HttpMockRoute` (a `mg::ai::factory::Route`, `name()` "mock", `isMock()` true, `usesSubscriptionGuard()` false, identity `{"route":"http-mock"}`) whose `RouteSender::send` calls `ClaudeMessagesProvider::send` (include/midigenesis/qt/claude.h) configured like `claudeFor` in tests/qt/test_resilience_http.cpp:22 (loopback `MockHttpServer`, test key value) and returns `SendOutcome{response}`; never retries
- [x] T010 (outside reader, closeout/reads-night-2.md section 26) [US2] In the same file, case `spend_400`: `MockHttpServer` scripted replies [200 message, 400 `invalid_request_error` "You have reached your specified API usage limits. You will regain access later."]; a mock arm and four cells as in tests/core_standalone/factory_run_check.cpp (`mockArm`, `pool`); `runFactory(..., RunOptions{jobs = 1})`; assert code `factory.spend_refusal`, exit code 5, `srv.requests.size() == 2`, no attempt folder for cells 3 and 4, cell 2's record `state` `refused` with zero reported input and output tokens and no attempt-2 folder, and the test key value in no file of the run folder. Case `credit_400`: reply 2 is a 400 invalid_request_error "Your credit balance is too low to access the Anthropic API."; same expectations as `spend_400`
- [ ] T011 [US2] Cases `rate_429` (reply 2 = 429 `rate_limit_error` with `retry-after: 1`: the run pauses, code is not `factory.spend_refusal`, request count 2, row 2 is rate_limit/refused, rows 3 and 4 have no attempt) and `plain_400` (reply 2 = 400 "messages: field required": code is not `factory.spend_refusal`) in tests/qt/spend_stop_http_check.cpp; print `spend_stop_http_check: OK` only when every case passed. Case `all_good`: four 200 replies give 4 requests and 4 replied cells. Case `plain_400`: 2 requests; cell 1 is replied, cell 2 is other/failed, cells 3 and 4 are not sent, and the halt does not name a spend refusal (`factory.unknown_failure`, exit 5, MG-5006 FR-003; clarified 2026-12-30). In `spend_400` and `credit_400` cell 2 is spend/refused. The planted fault "a plain 400 classed as spend" must turn `plain_400` red; it waits for the owner's word. Case `two_jobs`: jobs = 2, 6 rows, row 2 refused: no start after the refusal in events.log
- [x] T012 (outside reader, closeout/reads-night-2.md section 26) [US2] Threads (research R4): the `MockHttpServer` lives in the main thread, whose event loop runs, and `runFactory` goes in its own `std::thread` in tests/qt/spend_stop_http_check.cpp; the sender is made per worker by `makeSender`
- [x] T013 (outside reader, closeout/reads-night-2.md section 26) [US2] Register in tests/qt/CMakeLists.txt after the `_qt_tests` loop, inside `if(MIDIGENESIS_BUILD_QT)`: `mg_test_program(mg_qt_tests spend_stop_http_check qt/spend_stop_http_check.cpp)`, link `mg_core mg_qtsupport Qt6::Core Qt6::Network Qt6::Test`, `AUTOMOC ON`, `mg_apply_flags`, `add_test(NAME backlog.cap_0049.ac02_stop_driver_after_consecutive_zero_t COMMAND mg_qt_tests spend_stop_http_check)` with the same ENVIRONMENT as `mg_add_qtest`, `PASS_REGULAR_EXPRESSION "spend_stop_http_check: OK"`, `TIMEOUT 300`, comment `# MG-1335 (CAP-0049 AC-2)`; the file has no `test_` prefix so the glob does not register it twice
- [x] T014 (outside reader, closeout/reads-night-2.md section 26; not needed, nothing was sent after the refusal) [US2] Only if T010 shows a send after the refusal (FR-010): stop the run at the refusal in src/ai/factory/factory_run.cpp (`spendLike`, ~line 76, and the halt at ~line 808); MG-1378 also edits this file

## Phase 5: Polish

- [ ] T015 Run the targeted tests above and `ctest --preset agent-ninja-product`; confirm `evidence.run_preflight_selftest`, `core.factory_run`, `cli.factory_cli_route` and `test_resilience_http` pass unchanged; record the logs in the feature report; never run a paid lane

## Dependencies

T002 → US1 (T003-T008). US2 (T009-T014) depends on nothing in US1 and can run beside it. T015 last.

## Parallel opportunities

US1 (cmake script) and US2 (Qt program) touch disjoint files.

## Implementation strategy

MVP: US1 and US2 together (each is one ledger acceptance); T008 and T014 only if a test fails.
