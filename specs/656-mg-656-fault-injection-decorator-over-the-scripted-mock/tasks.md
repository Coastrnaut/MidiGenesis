# Tasks: Fault-injection decorator over the scripted mock provider (MG-656, R6-032)

**Input**: Design documents from `specs/656-mg-656-fault-injection-decorator-over-the-scripted-mock/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/

**Tests**: Required (test-first). Named test: `core.r6_mock_provider` (Qt-free core_standalone check in `mg_core_tests`).
Each acceptance scenario has a test section in `tests/core_standalone/r6_mock_provider_check.cpp` that is written before
the code it guards and fails (does not compile / reports FAIL) without it.

## Format: `[ID] [P?] [Story] Description`

## Phase 1: Setup

- [ ] T001 Create authored-reply fixture `tests/r6/mock_llm/replies.json` (`{"replies":[{"text","stop_reason","tool_calls"}]}`, at least 12 distinct authored texts) and schedule fixtures `tests/r6/mock_llm/schedule_all_classes.json` (one entry per schedulable class: refusal, malformed_output, truncated_stream, timeout, rate_limited, server_error 503, uncertain_delivery, latency 60000 ms, usage 120/80, plus one entry for a call never made), `tests/r6/mock_llm/schedule_empty.json` and `tests/r6/mock_llm/invalid_schedules.json` (one case per error code of contracts/fault-schedule.md with its expected code)
- [ ] T002 Register `core.r6_mock_provider` in new `tests/r6_mock_provider.cmake` (mg_test_program in mg_core_tests, link mg_core only, argument `${CMAKE_CURRENT_SOURCE_DIR}/r6/mock_llm`, PASS_REGULAR_EXPRESSION `r6_mock_provider_check: OK`) and include it from `tests/CMakeLists.txt`

## Phase 2: Foundational

- [ ] T003 Declare the public API in `include/midigenesis/ai/fault_injection_provider.h`: `FaultClass` (none, refusal, malformed_output, truncated_stream, timeout, rate_limited, server_error, uncertain_delivery, latency, usage), `faultClassName`, `FaultEntry` (call ">= 1, unique within a schedule"; http_status "rate_limited: 429 only; server_error: 500-599 (default 500)"; retry_after_ms "rate_limited only, >= 0"; latency_ms ">= 0, default 0"; input_tokens/output_tokens "usage only, both required, >= 0"; text "malformed_output only"; cost_usd "must be 0"), `FaultSchedule`, `FaultRecord`, `FaultInjectionProvider`, `faultScheduleFromJson`, `parseFaultSchedule`, `authoredRepliesFromJson`, `faultRecordsToJson`, `mockLabelViolations` (response, records JSON, SessionAudit), `ModelProviderFactory`, `faultInjectionProviderFactory`
- [ ] T004 Write the test skeleton `tests/core_standalone/r6_mock_provider_check.cpp` (fixture loading from argv[1], check helper, `r6_mock_provider_check: OK` only with 0 failures); re-run `cmake --preset windows-msvc`

## Phase 3: User Story 1 - Dry-run a provider arm offline with declared faults (P1) MVP

**Goal**: every fault class returns its declared outcome; all other calls return their authored reply; deterministic records at 0 USD.
**Independent Test**: `core.r6_mock_provider` sections US1-AS1..AS4.

- [ ] T005 [US1] Test US1-AS1 in `tests/core_standalone/r6_mock_provider_check.cpp`: with `schedule_all_classes.json`, each scheduled call returns the plan's failure kind/code/status (refusal `mock.refusal` + stop reason refusal; truncated `stream.incomplete`; timeout `provider.timeout`; 429 `http.429` RateLimited; 503 `http.503` ServerError; uncertain `mock.uncertain_delivery` Network not retryable; malformed ok with the declared text and no tool calls) and unscheduled calls return their authored reply text unchanged
- [ ] T006 [US1] Test US1-AS2: records export lists every counted call with fault, code, latency and `cost_usd` 0; a second provider over the same fixtures gives a byte-identical export; `not_reached` lists the unreached call
- [ ] T007 [US1] Test US1-AS3: the uncertain call is reported `delivery: uncertain`, `retryable` false, and the inner scripted provider saw exactly one send per counted call (no resend)
- [ ] T008 [US1] Test US1-AS4 and SC-004: latency 60000 ms and usage 120/80 appear in the records, cost stays 0, and the whole run takes < 1 s wall time
- [ ] T009 [US1] Implement schedule parsing and the decorator `send` in `src/ai/fault_injection_provider.cpp` per plan §Design (one authored reply consumed per counted call; invalid/cancelled requests not counted; no retries, no sleeps, no clock reads; capabilities forced to kind mock, not remote, no credential/consent)
- [ ] T010 [US1] Implement `faultRecordsToJson` (canonical JSON, contract fault-records.md) and `authoredRepliesFromJson` in `src/ai/fault_injection_provider.cpp`

## Phase 4: User Story 2 - Mock results always labelled `mock` (P1)

**Goal**: every response and record is labelled mock; unlabelled items are detected.
**Independent Test**: `core.r6_mock_provider` sections US2-AS1..AS3.

- [ ] T011 [US2] Test US2-AS1: every response (success and failure, plus a cancelled and an invalid request) has isMock true and provider kind mock; `isMock()` is true; `mockLabelViolations(response)` is empty
- [ ] T012 [US2] Test US2-AS2: wrapped in `RecordingProvider`, every audit record has `mock: true`, provider kind `mock`; `mockLabelViolations(audit)` is empty
- [ ] T013 [US2] Test US2-AS3 (planted negatives): a response with isMock false, a response with kind claude, a records export with `label` changed and one with `cost_usd` 1, and an audit record with `mock` false each yield at least one violation
- [ ] T014 [US2] Implement `mockLabelViolations` overloads in `src/ai/fault_injection_provider.cpp`

## Phase 5: User Story 3 - Invalid schedules refused (P2)

**Goal**: typos never become a fault-free dry run.
**Independent Test**: `core.r6_mock_provider` sections US3-AS1..AS3.

- [ ] T015 [US3] Test US3-AS1/AS2: every case of `invalid_schedules.json` is refused with its expected code (`fault.schedule_format`, `fault.unknown_class`, `fault.unknown_key`, `fault.call_range`, `fault.duplicate_call`, `fault.status_range`, `fault.negative_value`, `fault.cost_nonzero`, `fault.missing_tokens`) and the message names the entry
- [ ] T016 [US3] Test US3-AS3: `schedule_empty.json` gives no faults, every call returns its authored reply and is labelled mock
- [ ] T017 [US3] Implement the remaining validation codes in `faultScheduleFromJson` in `src/ai/fault_injection_provider.cpp`

## Phase 6: Factory registration (FR-010) and polish

- [ ] T018 Test in `tests/core_standalone/r6_mock_provider_check.cpp`: `faultInjectionProviderFactory` returns a fresh provider per call (each restarts at call 1), assignable to `mg::orchestration::ProviderFactory`; the existing `ScriptedModelProvider` behaviour is unchanged when used directly
- [ ] T019 Implement `faultInjectionProviderFactory` in `src/ai/fault_injection_provider.cpp`
- [ ] T020 Build `windows-msvc-release` (below-normal priority, `-j 8`); core-release build/tests skipped in the slot (lead override B6; the gate covers them)
- [ ] T021 Test-count check: `ctest --preset windows-msvc-release -N -R "^(core\.r6_mock_provider)"` reports Total Tests: 1; run it with `R6RX='^^(core\.r6_mock_provider)'`
- [ ] T022 Merge main (committed at once), rebuild Release, run the full Release ctest (`-j 8`, below-normal), rerun load-related timeouts alone
- [ ] T023 Write evidence under `.autonomy/evidence/MG-656/<UTC>/` (commands.txt with command, exit code, log sha256, revision; r6_mock_provider.log; ctest-release-full.log)
- [ ] T024 Confirm `grep -c "\- \[ \]" specs/656-mg-656-fault-injection-decorator-over-the-scripted-mock/checklists/*.md` prints 0 for each file and send the P9 report

## Dependencies

- Phase 1-2 before all stories. US1 (T005-T010) is the MVP; US2 and US3 depend on the T003 API and T009 decorator; Phase 6 last.
- Tests precede their implementation within each phase (T005-T008 before T009-T010; T011-T013 before T014; T015-T016 before T017; T018 before T019).

## Parallel Opportunities

- T001 and T003 touch disjoint files ([P] not marked because the slot is single-agent; they may run in any order).
- All test sections share one test file, so they are sequential.

## Implementation Strategy

MVP = US1 (fault classes and records). Then US2 labelling, US3 validation, factory, evidence.
