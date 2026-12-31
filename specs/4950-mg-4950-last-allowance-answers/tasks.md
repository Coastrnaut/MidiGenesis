# Tasks: The last request a role can pay for asks for its answer

**Input**: Design documents from `specs/4950-mg-4950-last-allowance-answers/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/

**Tests**: required (every fix needs a test and a planted fault)

## Phase 1: Setup

- [ ] T001 Read which requests MG-4554 lets a role send, in `src/orchestration/roles/role.cpp` and `src/ai/provider/toolloop.cpp`, and note the callers of the loop in `specs/4950-mg-4950-last-allowance-answers/research.md`

## Phase 2: Foundational

- [ ] T002 Name in `include/midigenesis/ai/toolloop.h` what the options `minToolCallTokens` and `withholdOnUnreportedUsage` mean for a reply without a token count

## Phase 3: User Story 1 - The last affordable request gives the answer (P1)

**Goal**: a role with tokens for one full request asks for the answer at once.

**Independent test**: 400 tokens left and an allowance of 400: one request, no tools, its answer is used.

- [ ] T003 [US1] Test: a table of tokens left (one allowance, one token less than two, exactly two, more), each with and without token counts, in `tests/core_standalone/role_tool_use_check.cpp` (FR-001 to FR-004, SC-001, SC-002, SC-004)
- [ ] T004 [US1] The minimum is two allowances, in `src/orchestration/roles/role.cpp` (FR-001, FR-002, FR-006)
- [ ] T005 [US1] A reply without a token count counts with its request's limit, on the role path only, in `src/ai/provider/toolloop.cpp` (FR-003)
- [ ] T006 [US1] The three rows of MG-4554 that relied on one allowance get other numbers in `tests/core_standalone/role_tool_use_check.cpp`; what they show stays
- [ ] T007 [P] [US1] Test through the session window with a little more than one allowance left, in `tests/gui/test_composer_session.cpp`, registered as `backlog.mg_4950.ac01` in `tests/qt/CMakeLists.txt` (SC-001)
- [ ] T008 [P] [US1] The log text in `src/orchestration/coordinator.cpp` and the sentence in `docs/guides/ai-composer.md` (FR-007)

## Phase 4: User Story 2 - Work saved by an earlier version goes on (P1)

**Goal**: a saved tool call is used, whatever the new rule says.

**Independent test**: resume a run whose saved reply is a tool call made with one allowance left.

- [ ] T009 [US2] Test: the saved tool call runs, one new request is sent, without tools, and the note is about the new request only, in `tests/core_standalone/role_tool_use_check.cpp` (FR-005, SC-003)
- [ ] T010 [US2] A saved reply with tool calls counts as offered tools in `src/ai/provider/toolloop.cpp` (FR-005, FR-006)

## Phase 5: Polish and proof

- [ ] T011 Build, and run the tests of `specs/4950-mg-4950-last-allowance-answers/quickstart.md`; name the logs in the report
- [ ] T012 Run the planted faults P1 to P4 of `specs/4950-mg-4950-last-allowance-answers/plan.md`: each named test turns red
- [ ] T013 List the changed log text and guide sentence for the owner in the report

## Dependencies

T001 and T002 first. US1 before US2: both change `src/ai/provider/toolloop.cpp`. Phase 5 last.

## Parallel example

T007 and T008 can be written side by side: other files.

## Implementation strategy

US1 ends the paid request without an answer. US2 must join with it, because the new rule would otherwise refuse a saved tool call.
