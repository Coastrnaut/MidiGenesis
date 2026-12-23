# Tasks: Paused work shown apart from failed composition (MG-1592)

**Input**: spec.md, plan.md, data-model.md, contracts/
**Tests**: required by the ledger acceptance. Tests are written and compiled here, not run (build-1000 rule 1).

## Phase 1: Setup

- [ ] T001 Register `paused_or_failed_check` as CTest `backlog.cap_0216.ac01_separate_paused_work_failed_composit` in tests/orchestration/song_outcome/song_outcome.cmake

## Phase 2: User Story 1 - paused is not failed (P1)

**Independent test**: see spec.md, this story.

- [ ] T002 [US1] Add outcome paused, SectionState (planned = written + paused + failed + empty) and `sections` to include/midigenesis/orchestration/full_song_workflow.h
- [ ] T003 [US1] Split paused and failed parts and fill the section states in src/orchestration/song_outcome.cpp and src/orchestration/full_song_workflow.cpp
- [ ] T004 [US1] Section lines in the text and JSON of `compose` (src/cli_ws/ws_cli.cpp) and in `song.compose_draft` (src/mcp/tools/song_workspace_tools.cpp)
- [ ] T005 [US1] Write tests/orchestration/song_outcome/paused_or_failed_check.cpp: budget, mixed, failed only, sums per section, planted version that calls a budget stop a failure

## Phase 3: User Story 2 - the song flow shows the sections waiting for a decision (P2)

**Independent test**: see spec.md, this story.

- [ ] T006 [US2] `sectionsWithChanges` in include/midigenesis/orchestration/section_changes.h and src/orchestration/section_changes.cpp
- [ ] T007 [US2] Paused or failed and the waiting sections in the last step's text in src/gui/ai_song_flow.cpp
- [ ] T008 [US2] Case `sections` in tests/orchestration/song_outcome/paused_or_failed_check.cpp and the paused text in tests/gui/status_text/test_status_text_outcome.cpp

## Phase 4: Polish

- [ ] T009 Add the rows of the new tests to tests/test-audit.tsv and, for names the core step leaves out, to docs/lab/engineering/gates/core-step-dropped-tests.tsv
- [ ] T010 Compile the changed targets through the build token (quickstart.md)
- [ ] T011 Run the tests named in quickstart.md (run deferred to the final test run)

## Dependencies

Phases in order; tasks in a phase in order. No task is marked [P]: most share one file.

## Implementation strategy

MVP = User Story 1. The other stories use its data.
