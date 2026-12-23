# Tasks: A late tool answer names what was stored (MG-4285)

**Input**: Design documents from `specs/4285-mg-4285-late-answer-names-stored/`

**Prerequisites**: plan.md, spec.md, research.md, contracts/late-answers.md

**Tests**: asked for: a red test first.

**A box is ticked only when a test result shows the task.**

## Phase 1: Setup

- [ ] T001 Bind MG-4285 to this folder when the id is in the ledger (lead), .autonomy/ledger.json

## Phase 2: User Story 1 - A search that ran out of time still gives its result (P1)

**Goal**: the answer of `evolve.search` names what it stored.

**Independent Test**: `mcp.mg4285.late_answers`.

- [ ] T002 [US1] Test with the real server and real tool calls: a search that stops at the deadline names every candidate that `candidate.list` shows; red with the old program, tests/core_standalone/mcp_late_answer_check.cpp and tests/mcp/CMakeLists.txt
- [ ] T003 [US1] Send a storing tool's own answer when it comes late, src/mcp/tool_registry.cpp
- [ ] T004 [US1] A search that found nothing in time answers `mcp.tool.timeout`, "nothing was stored", src/mcp/tools/evolution_tools.cpp

## Phase 3: User Story 2 - No storing tool hides what it stored (P1)

**Goal**: the same for every storing tool.

**Independent Test**: `mcp.mg4285.late_answers`.

- [ ] T005 [US2] Test: a slow test tool that stores a candidate; its late result and its late refusal are sent; with no time left a storing tool does not run and `candidate.list` is unchanged, tests/core_standalone/mcp_late_answer_check.cpp
- [ ] T006 [US2] Do not start a storing tool when the time is over, src/mcp/tool_registry.cpp

## Phase 4: User Story 3 - Reading tools keep their time limit (P2)

**Goal**: unchanged.

**Independent Test**: `test_mcp_fuzz`.

- [ ] T007 [US3] Test: a slow reading tool and a slow export tool still answer `mcp.tool.timeout`, tests/core_standalone/mcp_late_answer_check.cpp and the unchanged tests/unit/test_mcp_fuzz.cpp

## Phase 5: Polish

- [ ] T008 Planted fault: the late refusal for every tool again, as a patch in C:/GIT/MidiGenesis-tmp/spec-handover/planted-4285-late-answer-dropped.patch; T002 and T005 must fail with it
- [ ] T009 Run the tests of quickstart.md, specs/4285-mg-4285-late-answer-names-stored/quickstart.md

## Dependencies & Execution Order

T002 before T003 and T004, T005 before T006. T008 and T009 come last.

## Parallel Example

T004 touches another file than T003 and can be written beside it.

## Implementation Strategy

T003 alone repairs both P1 stories; T004 and T006 make "nothing was stored" certain.
