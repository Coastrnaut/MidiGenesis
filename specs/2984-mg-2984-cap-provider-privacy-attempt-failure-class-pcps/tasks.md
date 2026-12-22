# Tasks: MG-2984 Attempt response class

**Input**: [spec.md](spec.md), [plan.md](plan.md), [data-model.md](data-model.md), [contracts/attempt-class.md](contracts/attempt-class.md)
**Tests**: requested by the spec (FR-007, CTest `backlog.mg2984.ac01`).

## Phase 1: Setup

- [X] T001 Declare `AttemptClass`, `AttemptResponseClass`, `attemptClassName()`, `classifyAttemptResponse(const StructuredResponse&, std::string_view requestedModel, std::int64_t elapsedMs)` and `attemptResponseClassToJson()` in include/midigenesis/ai/attempt_class.h (Qt-free, includes only provider.h and core/json.h)

## Phase 2: User Story 1 - every attempt is classified with the served model, runtime and visible bytes (P1)

**Independent test**: one synthetic response per class gives the expected record.

- [X] T002 [US1] Implement the FR-001 class order (failed > refusal > context_exhausted > truncated > empty > answered) in src/ai/attempt_class.cpp; refusal and context also from failure kinds Refusal / ContextExhausted
- [X] T003 [US1] Record served model "at most 128 bytes; `unreported` when empty", requested model "at most 128 bytes", provider name "at most 64 bytes", elapsed_ms "-1 when unknown or negative", visible_bytes = UTF-8 byte size of `text` (contentBlocks never read), tool_calls, stop_reason_raw "at most 64 bytes", failure_kind/failure_code only for `failed` ("none" when the kind is none) in src/ai/attempt_class.cpp
- [ ] T004 [US1] Write tests/ai/privacy/mg2984_attempt_class_check.cpp: six synthetic responses (answered, truncated with a tool call, context_exhausted, refusal, empty, failed timeout), a served model differing from the requested one, an unreported model, multi-byte text, an over-long model name, a negative time, a not-ok response with failure kind none (fail closed to `failed`, kind `none`); an independent oracle recomputes each record from the fixture
- [ ] T005 [US1] Planted faults in the same test: a record whose served model is replaced by the requested model, and a record whose visible byte count includes the hidden content block bytes; the oracle must reject both and print `planted fault (...): caught`

## Phase 3: User Story 2 - a mock answer is never shown as a real model's (P1)

- [X] T006 [US2] Runtime kind `mock` and mock true whenever `isMock` or provider kind Mock, in src/ai/attempt_class.cpp; the test adds a scripted response that claims kind claude with isMock true

## Phase 4: Polish

- [ ] T007 Register `backlog.mg2984.ac01` (PASS_REGULAR_EXPRESSION `mg2984_attempt_class_check: OK`, TIMEOUT 300) in tests/privacy_provider_r7.cmake
- [ ] T008 Add the sorted row for `backlog.mg2984.ac01` to tests/governance/gate_core_step/core-step-dropped-tests.tsv
- [ ] T009 Build mg_core_tests through the build token and run `^backlog\.mg2984\.ac01$` through the test token (quickstart.md)

## Dependencies

T001 → T002/T003/T006 → T004/T005 → T007/T008 → T009. US2 depends only on T001-T003.

## Parallel

T007 and T008 touch different files and can be done together.

## Strategy

MVP is User Story 1; User Story 2 is one rule in the same function.
