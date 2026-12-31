# Tasks: Pace provider calls from the rate-limit headers (MG-1369)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/header-pace.md
**Tests**: requested (ledger test name, planted fault).

**CTest regex**: `^backlog\.cap_0083\.|^core\.r6_cap_hits$|^core\.budget_deadline$`

**Planted faults** (as patches, not run before they are approved; each must make the named case fail):
- PF-1 fixed sleep: the pace wait replaced by a fixed 1000 ms that ignores the reading; the 1500 ms case fails.
- PF-2 token limit ignored: only requestsRemaining is read; the tokens case (10 000 left, worst case 12 000) fails.
- PF-3 429 resent: the RateLimited early return skipped with `maxRateLimitRetries = 2`; the 1-send case fails.
- PF-4 wait not logged: `paceSource` left empty; the log case fails.

## Phase 1: Setup

- [ ] T001 Re-read `src/ai/keys/budget.cpp:120-135,461-474,515-555`, `include/midigenesis/ai/budget.h:95-154`, `include/midigenesis/ai/provider.h:157-181`, `src/qt/claude.cpp:340-392`, `src/qt/llm.cpp:410-490`; confirm MG-1363 status (shared `sendOnce`): if MG-1363 is merged first, rebase the hold on top; otherwise leave its hook point free.

## Phase 2: Foundational

- [ ] T002 [P] Create `include/midigenesis/ai/rate_limit.h` and `src/ai/provider/rate_limit.cpp` (mg_core, Qt-free): `RateLimitReading` (family Claude|Compatible; optional requestsRemaining "≥ 0", requestsResetInMs "≥ 0; a past time reads as 0", tokensRemaining, tokensResetInMs; `unreadable` names) and `parseRateLimitHeaders(headers, nowUtcMs)` for both families (research R1); RFC 3339 against the `date` header when present, durations "250ms", "1s", "6m0s" and plain seconds; nullopt when none of the headers is present.
- [ ] T003 Add `std::optional<RateLimitReading> rateLimit;` to `StructuredResponse` in `include/midigenesis/ai/provider.h` ("never serialised to a provider, hashed or shown as model text").
- [x] T004 (outside reader, closeout/reads-night-2.md section 26) Add `bool paceFromHeaders = false;` to `BudgetLimits` and `std::string paceSource;` to `AttemptRecord` in `include/midigenesis/ai/budget.h`; in `src/ai/keys/budget.cpp` `stricterLimits` takes the OR of `paceFromHeaders`.

## Phase 3: User Story 1 - wait as long as the provider says (P1) MVP

- [x] T005 (outside reader, closeout/reads-night-2.md section 26) [US1] In `src/qt/claude.cpp` `send` fill `out.rateLimit` / `r.rateLimit` from `res.headers` on the success, stream and error paths (convert the QByteArray map to std::string names/values first); same in `OpenAiCompatibleProvider::sendOnce` (`src/qt/llm.cpp:575`) on its success and error returns. The batch route (`src/qt/claude_batch.cpp`) is out of scope: batch results carry no per-call rate-limit headers.
- [x] T006 (outside reader, closeout/reads-night-2.md section 26) [US1] In `src/ai/keys/budget.cpp`: store the last reading with its receipt time (`clock_.nowMs()`) in `recordResult`; add `headerPace(req, &waited, &source)` called next to `pace()` in `sendOnce`: wait = max(local, requests, tokens) per contract step 1; worst case = `estimateInputTokensUpperBound(req) + max(req.maxTokens, 0)`; refuse with `budget.pace_header` (LimitExceeded) past `maxRetryWaitMs` or `maxDurationMs`; cancellable sleep (`budget.cancelled`); set `waitBeforeMs` and `paceSource`.
- [x] T007 (outside reader, closeout/reads-night-2.md section 26) [US1] Ledger summary in `src/ai/keys/budget.cpp:225-231`: append ` pace=<ms>(<source>)` only when `paceSource` is non-empty.
- [ ] T008 [US1] Write `tests/ai/budget/mg1369_header_pace_check.cpp` (Qt-free, scripted inner provider returning chosen readings, `FakeClock` like `tests/unit/test_budget.cpp:19`): requests case: logged `waitBeforeMs == 1500` exactly on the fake clock (SC-001); tokens case; no-wait case; past reset; local + header (longer wins, both named); too-long wait refused with 0 sends; cancel during wait; parser cases for both families and an unreadable value; PF-1, PF-2, PF-4.

## Phase 4: User Story 2 - a 429 stops the run (P1)

- [x] T009 (outside reader, closeout/reads-night-2.md section 26) [US2] In `sendOnce` (`src/ai/keys/budget.cpp`), when `limits_.paceFromHeaders` and `r.failure.kind == FailureKind::RateLimited`, return at once (no `decideRetry`), appending "; the provider asks to wait <n> s; not sent again" (or "no wait given").
- [ ] T010 [US2] Extend the check: 429 with `retry-after: 20`, `maxRateLimitRetries = 2` and pacing on gives 1 send, 0 resends, failure kind `RateLimited`, `httpStatus == 429`, the adapter's code unchanged, message naming 20 s; pacing off keeps MG-176/177 behaviour (retry happens); PF-3.
- [ ] T011 [US2] Register in `tests/privacy_provider_r7.cmake` (outside the Qt guard): `mg_test_program(mg_core_tests mg1369_header_pace_check ai/budget/mg1369_header_pace_check.cpp)`, link mg_core, `backlog.cap_0083.ac01_pace_provider_call_rate_limit_header` with PASS "mg1369_header_pace_check: OK".

## Phase 5: Polish

- [x] T012 Build through the build token; run the regex through the test token. (test log closeout/group-1-logs/t12-named-tests.log, 2026-12-31: green)
- [ ] T013 Confirm a stored budget limit set without the field reads off and that `core.r6_cap_hits` and `core.budget_deadline` are unchanged; mg_core links no Qt; no metric rows.

## Phase 6: Research's sentences and the way in (2026-12-31)

- [x] T014 (outside reader, closeout/reads-night-2.md section 26) One `RateLimitBook` for the program, by address, key and model; the key is read only with the person's consent (`src/qt/provider_factory.cpp`); cases in the check and `connectionsShareTheReadingOfOneKey` in `tests/qt/test_mg1369_adapter_headers.cpp`
- [ ] T015 Fractions of a second, `pace=none(...)`, the hold of MG-1363 set by the 429: cases in the check
- [x] T016 (outside reader, closeout/reads-night-2.md section 26) The box "Wait as long as the provider asks" (`src/gui/provider_studio.cpp`), its setting, and `backlog.cap_0083.ac01_window_waits_by_the_headers` through the real window

## Dependencies

T001 → T002..T004 → US1 (T005-T008) → US2 (T009-T011) → T012 → T013. Shares `sendOnce` with MG-1363: build in the same group.

## Parallel

T002 ‖ T003 ‖ T004; T005 ‖ T006.

## Strategy

MVP: US1. 13 tasks (US1 4, US2 3). About 2 h; no split.
