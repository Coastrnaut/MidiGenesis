# Tasks: Empty and cut-off replies are provider failures (MG-1366)

**Input**: spec.md, plan.md, data-model.md, contracts/reply-classification.md, research.md
**Tests**: requested (ledger names, planted faults).

**CTest regex**: `^backlog\.cap_0080\.|^backlog\.cap_0521\.|^core\.plan_continuation$|^backlog\.cap_0007\.ac01_length_stop_reasoning_breakdown$|^ai\.long_plan_outline$`

**Planted faults**:
- PF-1 empty reply treated as success: the empty rule removed from `normalizeResponse`; the ac01 case sees `ok` true and fails.
- PF-2 16-note reference run not flagged: existing planted run in `reference_guard_check ac01` (MG-2153).
- PF-3 truncated step skipped: the partial-text rule removed; the ac03 case sees a cut-off reply accepted and fails.
- PF-4 continuation lost: `canContinue` reading only `reply.ok`; the new plan continuation case sees no continuation and fails.

## Phase 1: Setup

- [ ] T001 Read `src/ai/provider/resilience.cpp:147-175`, `include/midigenesis/ai/provider.h:157-185`, `src/orchestration/llm_song_plan.cpp:760-770,850-880`, `src/orchestration/long_plan.cpp:80-100`, `tests/ai/length_stop_reason_check.cpp`, `tests/core_standalone/plan_continuation_check.cpp` and `tests/mgl/long_plan_outline_check.cpp` to confirm plan.md references.

## Phase 2: Foundational

- [ ] T002 Add `std::string truncatedText;` to `StructuredResponse` in `include/midigenesis/ai/provider.h` ("empty unless a cut-off reply was turned into a failure; never serialised to a provider").

## Phase 3: User Story 1 - empty answer (P1) MVP

- [ ] T003 [US1] Add argument dispatch to `tests/ai/length_stop_reason_check.cpp` (`ac01`, `ac03`; each prints "length_stop_reason_check acNN: OK"; no argument keeps today's run and its "length_stop_reason_check: OK" line), then add case `ac01` to `tests/ai/length_stop_reason_check.cpp` (argument `ac01`): end_turn with "", end_turn with "  \n", stop None with "", stop_sequence with "" become `response.empty` with usage kept; end_turn with one tool call and no text stays ok; refusal with "" stays a refusal; PF-1.
- [ ] T004 [US1] In `normalizeResponse` (`src/ai/provider/resilience.cpp`) add the empty rule: `makeFailure(FailureKind::MalformedResponse, "response.empty", "the provider returned an empty answer", 200)`, usage kept.
- [ ] T005 [US1] Register `backlog.cap_0080.ac01_classify_empty_success_reply_failure` (`mg_core_tests length_stop_reason_check ac01`, PASS_REGULAR_EXPRESSION "length_stop_reason_check ac01: OK", TIMEOUT 120) in `tests/core/CMakeLists.txt` next to lines 2183-2188, keeping the existing no-argument run of `backlog.cap_0007.ac01_length_stop_reasoning_breakdown` unchanged.

## Phase 4: User Story 2 - cut-off answer (P1)

- [ ] T006 [US2] Add case `ac03` to `tests/ai/length_stop_reason_check.cpp`: max_tokens with `{"notes": [` becomes `response.truncated` with `truncatedText` == that text and `text` empty and its usage kept; max_tokens with tool calls unchanged; context-window stop still `context.exhausted`; PF-3.
- [ ] T007 [US2] In `normalizeResponse` add the partial-text rule (kind LimitExceeded, status 200, the MG-1293 usage wording), moving the text to `truncatedText`.
- [ ] T008 [US2] In `src/orchestration/llm_song_plan.cpp` let `canContinue` also accept `!reply.ok && reply.failure.code == "response.truncated" && !reply.truncatedText.empty()` and continue from `truncatedText`; map that failure to `kPlanStopMaxTokens` in `planStopCode`.
- [ ] T009 [US2] In `src/orchestration/long_plan.cpp` map a `response.truncated` failure to `truncatedReason` before the `kOutlineStopSendFailed` branch.
- [ ] T010 [US2] Add a case to `tests/core_standalone/plan_continuation_check.cpp` whose scripted cut-off reply is passed through `normalizeResponse` first; still exactly one continuation and the joined text (PF-4); add the same normalised input to `tests/mgl/long_plan_outline_check.cpp` and expect the truncation reason.
- [ ] T011 [US2] Register `backlog.cap_0080.ac03_empty_or_truncated_success_replies_c` (`mg_core_tests length_stop_reason_check ac03`, PASS_REGULAR_EXPRESSION "length_stop_reason_check ac03: OK", TIMEOUT 120) in `tests/core/CMakeLists.txt`.

## Phase 5: User Story 3 - reference material (P2, existing)

- [ ] T012 [US3] Register `backlog.cap_0080.ac02_scan_request_injected_reference_mate` as a second name for `mg_core_tests reference_guard_check ac01` with PASS_REGULAR_EXPRESSION "reference_guard_check ac01: OK" in `tests/analysis/CMakeLists.txt` after line 268. No code change.

## Phase 6: Polish

- [ ] T013 Build through the build token; run the regex through the test token; enable each planted fault once.
- [ ] T014 Confirm journal replay (`savedResponse` in `src/ai/provider/toolloop.cpp:86-89`) does not call `normalizeResponse`; mg_core links no Qt; no metric rows.

## Dependencies

T001 → T002 → US1 (T003-T005) and US2 (T006-T011); US3 (T012) independent → T013 → T014.

## Parallel

T003/T006 share a file (sequential); T012 [P] with everything.

## Strategy

MVP: US1. 14 tasks (US1 3, US2 6, US3 1). About 1.5-2 h.
