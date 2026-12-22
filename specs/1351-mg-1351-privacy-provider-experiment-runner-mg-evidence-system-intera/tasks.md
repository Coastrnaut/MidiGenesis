# Tasks: Provider outage decision and pre-dispatch pacing check (MG-1351)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/provider-outage.md, contracts/pacing.md

**Test regex (targeted run)**: `^(backlog\.cap_0065\.ac0[12]_(decide_provider_outage_script|pre_dispatch_pacing_driver_waits_on_)|evidence\.r7_skeleton|governance\.(interface_index|r6_test_honesty|cmake_script_policy|r7_evidence_no_qt))$`

Build target: `mg_evidence` only. Spec ahead: a later build agent implements; nothing here is done yet.

## Phase 1: Setup

- [ ] T001 Write RESUME.md (stage, open tasks) in specs/1351-mg-1351-privacy-provider-experiment-runner-mg-evidence-system-intera/RESUME.md

## Phase 2: Foundational

- [ ] T002 Create tools/evidence/provider_outage.h (namespace `mgevidence::outage`): `struct Sent {std::int64_t utcMs; bool answered; std::string kind; bool beforeSending; std::int64_t inputUpper; /* snapshot, optional */}`, `struct Incident {std::string id; bool confirmed; std::int64_t startMs; std::optional<std::int64_t> endMs;}`, `struct Verdict`, `std::optional<std::int64_t> parseUtc(const std::string&)` (accept `YYYY-MM-DDTHH:MM:SS[.fff]Z` and `+00:00`, nothing else; research R6), `readWire(path)`, `readFeed(path, provider)`, `decide(sequence, feed)`; header comment cites MG-1351 and names MG-1323 as a caller of `decide`/`readFeed`
- [ ] T003 In tools/evidence/provider_outage.cpp implement `parseUtc` with `std::chrono::sys_days` (no regex, no Qt) and `readWire`: split LF lines, require a final line break and JSON objects (else exit 7 `evidence.outage.damaged`, file base name and line), a `utc` that `parseUtc` rejects is also `evidence.outage.damaged`; pair each `dispatch` line (provider, input_upper_estimate, utc) with the next `result` line (ok, failure_code, failure_kind, failed_before_sending, utc and the optional `ratelimit_requests_remaining` "int >= 0", `ratelimit_tokens_remaining` "int >= 0", `ratelimit_reset_utc` "valid UTC")
- [ ] T004 Append `Command providerOutageCommand();`, `Command pacingWaitCommand();`, `Command pacingCheckCommand();` (comment `// MG-1351`) to tools/evidence/commands.h and the three `all.push_back(...)` lines to tools/evidence/commands.cpp; append `provider_outage.cpp` and `pacing.cpp` (comment `# MG-1351: provider-outage, pacing wait|check`) to the mg_evidence_lib sources in tools/evidence/CMakeLists.txt (shared lists, append only)

## Phase 3: User Story 1 - decide whether the provider is down (P1)

**Goal**: outage only on a confirmed incident covering the latest counted failure or 3 consecutive provider-side failures.
**Independent test**: `backlog.cap_0065.ac01_decide_provider_outage_script`.

- [ ] T005 [US1] In tools/evidence/provider_outage.cpp implement `decide` per research R2: count `failure_kind` in {overloaded, server_error, timeout, network} with `failed_before_sending` false; reset on an answered request (`ok` true or `failure_code` `response.truncated`); skip `rate_limited`, other kinds and requests failed before sending; outage `consecutive_failures` at count >= 3, keeping the streak's UTC times
- [ ] T006 [US1] In tools/evidence/provider_outage.cpp implement `readFeed` for `mg.evidence.status_feed/1` ("`id` non-empty and unique; `confirmed` boolean; `start_utc` valid UTC; `end_utc` valid UTC >= start or null"; malformed → exit 7 `evidence.outage.feed`; provider differs from the wire logs' → exit 7 `evidence.outage.feed_provider`) and the status rule of research R3: a confirmed incident whose span (inclusive; null end = open) holds the latest counted failure gives outage `status_incident`; unconfirmed or older-only incidents go to `notes`
- [ ] T007 [US1] In tools/evidence/provider_outage.cpp implement `providerOutageCommand()` (options `wire` repeatable, `status-feed`, `mock`; usage per contracts/provider-outage.md): `refusedPath` on every path first, exit 3 on unreadable, exit 7 `evidence.outage.providers` when wire logs name two providers, exit 0 with the text line or `--json` schema `mg.evidence.provider_outage/1` (fields of data-model.md; mock label `mock`/`real`/`unknown`, always declared); no prompt, request id or path in the report
- [ ] T008 [US1] Create tests/evidence/provider_outage/outage.cmake (first line `cmake_minimum_required(VERSION 3.25)`; `-DEXE -DWORK`) planting wire logs in the client's line format and checking: one overloaded failure → no outage consecutive 1 (AC-1 planted fault); three failures over three logs → outage `consecutive_failures`; two failures, an answer, one failure → consecutive 1; confirmed incident covering the latest failure → `status_incident` with its id; unconfirmed incident → no outage with a note; three 429s → no outage; feed of another provider and wire logs of two providers → exit 7; empty sequence → consecutive 0; print `provider outage: OK` only when all met
- [ ] T009 [US1] Register `backlog.cap_0065.ac01_decide_provider_outage_script` in tests/evidence/CMakeLists.txt (`${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:mg_evidence>" "-DWORK=${CMAKE_BINARY_DIR}/evidence/cap_0065_outage" -P .../provider_outage/outage.cmake`, LABELS evidence, TIMEOUT 300, PASS_REGULAR_EXPRESSION "provider outage: OK"), comment naming MG-1351 (CAP-0065)

## Phase 4: User Story 2 - how long to wait before the next request (P1)

**Goal**: an exact advised wait from a snapshot and the current time.
**Independent test**: the wait cases of `backlog.cap_0065.ac02_pre_dispatch_pacing_driver_waits_on_`.

- [ ] T010 [US2] Create tools/evidence/pacing.cpp with a pure `waitMs(now, inputTokens, snapshot)` per research R4 (basis `no_snapshot`, `enough`, `reset_past`, `requests_exhausted`, `tokens_short`; refuse a reset more than 24 h after now with exit 7 `evidence.pacing.time`) and `pacingWaitCommand()` (name `pacing wait`; `--now` and `--input-tokens` required; `--requests-remaining`, `--tokens-remaining`, `--reset` all or none, else exit 2); reads no clock

## Phase 5: User Story 3 - prove from the record that the driver waited (P1)

**Goal**: an early dispatch after a "not enough" answer fails; records without snapshots make no claim.
**Independent test**: the check cases of the same test.

- [ ] T011 [US3] In tools/evidence/pacing.cpp implement `pacingCheckCommand()` (name `pacing check`, options `wire`, `mock`) per research R5 using `outage::readWire`: for each result with all three snapshot fields, the next dispatch in the log must have `utc >= ratelimit_reset_utc` when `waitMs` for its `input_upper_estimate` is above 0; exit 5 `evidence.pacing.skipped` with position and `short_ms`; exit 0 `pass` with `waits_needed`, or `not_recorded` when no result line has the fields; `--json` schema `mg.evidence.pacing/1`
- [ ] T012 [US3] Create tests/evidence/provider_outage/pacing.cmake (first line `cmake_minimum_required(VERSION 3.25)`) covering the five wait inputs of spec User Story 2 (expect 0, 1500, 3000, 0, 0 with the right basis), an invalid UTC and a reset 25 h ahead (exit 7), a paced record (pass, waits_needed 2), a record with one dispatch 200 ms early (exit 5, position and short_ms 200; AC-2 planted fault) a record without snapshot fields (`not_recorded`, exit 0) and a second run whose first dispatch follows an exhausted answer of the previous run's log (each log checked alone: pass); print `pacing: OK` only when all met
- [ ] T013 [US3] Register `backlog.cap_0065.ac02_pre_dispatch_pacing_driver_waits_on_` in tests/evidence/CMakeLists.txt (WORK `${CMAKE_BINARY_DIR}/evidence/cap_0065_pacing`, LABELS evidence, TIMEOUT 300, PASS_REGULAR_EXPRESSION "pacing: OK")

## Phase 6: Polish

- [ ] T014 Build `--target mg_evidence` through the build token; run the targeted regex through the test token; interface-index check mode (expect 0 defects), `mg_repo_check test-honesty` (OK) and `mg_repo_check cmake-script-policy` (OK)
- [ ] T015 Run `/speckit-converge`, tick finished tasks, update RESUME.md, commit; record the proposed split (rate-limit recording in the paid client) in the hand-back

## Dependencies

T001 → T002 → T003 → T004 → US1 (T005, T006 → T007 → T008 → T009); US2 (T010) after T003; US3 (T011 → T012 → T013)
after T010; T014 → T015.

## Parallel opportunities

US1 (provider_outage.cpp) and US2 (pacing.cpp) are different files and can run in parallel after T004; the two test
scripts T008 and T012 can be drafted in parallel.

## Implementation strategy

MVP is US1 (AC-1). US2 and US3 together give AC-2; both are required before merge.
