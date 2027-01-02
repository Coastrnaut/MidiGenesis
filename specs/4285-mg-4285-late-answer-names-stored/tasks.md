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

## Phase 5: User Story 4 - A merge is never done twice because its answer was lost (P1)

**Goal**: whatever comes after the storing, the answer names what is there.

**Independent Test**: `mcp.mg4285.stored_merge`, `mcp.mg4285.lost_answers`.

- [ ] T010 [US4] Test: a real `song.merge` in a song in memory, its answer late, too large, in a wrong form and lost by an error: each answer holds the revision token that the branch has afterwards and no "retry"; a merge refused because the song moved is unchanged, tests/core_standalone/mcp_late_answer_check.cpp and tests/mcp/CMakeLists.txt
- [ ] T011 [US4] Test: the same losses for `edit.apply`, `workspace.create_song`, `workspace.close_session` and `song.propose`; a tool that stored nothing says so; a draft that fails after storing keeps its words and names the draft, tests/core_standalone/mcp_late_answer_check.cpp and tests/mcp/CMakeLists.txt
- [ ] T012 [US4] The list of open sessions, include/midigenesis/mcp/workspace.h and src/mcp/workspace.cpp
- [ ] T013 [US4] Compare what is stored before and after the call, and name the difference in every lost answer, src/mcp/tool_registry.cpp
- [ ] T014 [US4] The same difference behind a storing tool's own refusal, and nothing added when there is none, src/mcp/tool_registry.cpp

- [ ] T017 [US4] Test: `chart.patch` keeps a patch and its answer is too large, in a wrong form, lost by an error or refused by a later stage; a save that is reported as failed although it was stored; a patch that is not kept, tests/core_standalone/mcp_late_answer_check.cpp (`mcp.mg4285.kept_patch`)
- [ ] T018 [US4] Count the song's kept candidates, and name them behind the verdict "refused", src/mcp/tool_registry.cpp
- [ ] T019 [US4] The four places of docs/mcp/README.md (research.md R5)

## Phase 6: Polish

- [ ] T015 Planted fault: lost answers without what was stored, as a patch in C:/GIT/MidiGenesis-tmp/spec-handover/planted-4285-stored-not-named-r2.patch; T010, T011 and T017 must fail with it
- [ ] T020 Planted faults: kept candidates not counted (planted-4285-kept-patch-not-counted.patch) and the verdict "refused" without what was stored (planted-4285-refused-verdict-not-named.patch), in the same folder; T017 must fail with each
  Note 2027-01-01: the second patch no longer fitted, since MG-4114 changed the lines beside it. The same fault, made anew: C:/GIT/MidiGenesis-tmp/closeout/plants-small/4285-refused-verdict-not-named.patch (not run)
- [ ] T008 Planted fault: the late refusal for every tool again, as a patch in C:/GIT/MidiGenesis-tmp/spec-handover/planted-4285-late-answer-dropped.patch; T002 and T005 must fail with it
- [ ] T016 Compare both recorded tool lists before and after (quickstart.md of MG-4283, step 2): only its nine descriptions differ, tests/fixtures/mcp/interop/tools.catalog.txt and tests/cli/studio/toolsafety/census.golden.json
  Note 2027-01-01: no log of this comparison exists, and it can't be made from the recorded lists any more. They were renewed for several features at once (327f0a5ff7 and 3efd6dfc8a, 2026-12-23) and
  later for others, so the nine lines can't be told apart there. What stands for it: FR-005 is checked at every gate by `mcp.stdio_modern` and `mcp.stdio_legacy`, which compare each tool with its recorded line
- [ ] T009 Run the tests of quickstart.md, specs/4285-mg-4285-late-answer-names-stored/quickstart.md

## Dependencies & Execution Order

T002 before T003 and T004, T005 before T006, T010 and T011 before T012 to T014, T012 before T013. T017 comes before T018. T008, T015, T020 and T009 come last.

## Parallel Example

T004 touches another file than T003 and can be written beside it.

## Implementation Strategy

T003 alone repairs the first two P1 stories; T004 and T006 make "nothing was stored" certain. T013 then covers every other way to lose an answer.
