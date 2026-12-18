# Tasks: Length-stop messages that state reasoning only when it was reported (MG-1293)

**Input**: spec.md, plan.md, data-model.md, contracts/length-stop.md, quickstart.md
**Tests**: requested by the acceptance (`backlog.cap_0007.ac01_length_stop_reasoning_breakdown`).

## Phase 1: Setup

- [ ] T001 Register `length_stop_reason_check` (mg_core_tests, links mg_core) as CTest `backlog.cap_0007.ac01_length_stop_reasoning_breakdown` with PASS_REGULAR_EXPRESSION "length_stop_reason_check: OK" in tests/core/CMakeLists.txt (beside the ai checks)

## Phase 2: Foundational

- [ ] T002 Add `bool reasoningReported = false;` ("true only when the provider gave a reasoning breakdown") at the end of ai::TokenUsage in include/midigenesis/ai/provider.h

## Phase 3: User Story 1 - The cut-off message says what is known and nothing more (P1)

- [ ] T003 [US1] Write tests/ai/length_stop_reason_check.cpp: a max_tokens no-answer reply with usage 8192 output / 8128 reasoning reported -> code response.truncated, kind LimitExceeded, stopReason MaxTokens kept, message names "output limit" and "8128 of the 8192 output tokens were reasoning tokens"; the planted same stop with no breakdown -> same code, message says "did not report how many were reasoning tokens" and contains none of "reasoning used", "spent on hidden reasoning", "reasoning models use"; known zero -> "0 of the ..."; no usage -> "did not report its token counts"; adviseFailure remediation names "output limit" and none of the banned phrases; a reply with text stays ok
- [ ] T004 [US1] Build the message in normalizeResponse and make the response.truncated remediation neutral in src/ai/provider/resilience.cpp (contract wording)
- [ ] T005 [US1] Set `out.usage.reasoningReported` when `completion_tokens_details` holds `reasoning_tokens` in src/qt/llm.cpp
- [ ] T006 [US1] Build and run the new test plus test_resilience, test_local_compatible and test_streaming_claude

## Phase 4: Polish

- [ ] T007 Grep tests and tools for the old message text ("reasoning models use part of it") and update any assertion

## Dependencies

T001, T002 -> T003, T004, T005 -> T006 -> T007. MVP = US1.

## Parallel opportunities

T004 and T005 touch different files.
