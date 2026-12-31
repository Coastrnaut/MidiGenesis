# Tasks: Paused work shown apart from failed composition (MG-1592)

**Input**: spec.md, plan.md, data-model.md, contracts/
**Tests**: required by the ledger acceptance. Tests are written and compiled here, not run (build-1000 rule 1).

## Phase 1: Setup

- [x] T001 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB2.md, sha256 0a2ccb7c42, read at cd0451833d: converge.md, FR-001 to FR-003; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: backlog.cap_0216.ac01_separate_paused_work no. 6035 Passed) Register `paused_or_failed_check` as CTest `backlog.cap_0216.ac01_separate_paused_work_failed_composit` in tests/orchestration/song_outcome/song_outcome.cmake

## Phase 2: User Story 1 - paused is not failed (P1)

**Independent test**: see spec.md, this story.

- [x] T002 [US1] (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB2.md, sha256 0a2ccb7c42, read at cd0451833d: converge.md, FR-001 to FR-003; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: no. 6035 Passed) Add outcome paused, SectionState (planned = written + paused + failed + empty) and `sections` to include/midigenesis/orchestration/full_song_workflow.h
- [x] T003 [US1] (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB2.md, sha256 0a2ccb7c42, read at cd0451833d: converge.md, FR-001 to FR-003; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: no. 6035 Passed) Split paused and failed parts and fill the section states in src/orchestration/song_outcome.cpp and src/orchestration/full_song_workflow.cpp
- [ ] T004 [US1] Section lines in the text and JSON of `compose` (src/cli_ws/ws_cli.cpp) and in `song.compose_draft` (src/mcp/tools/song_workspace_tools.cpp)
- [x] T005 [US1] (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB2.md, sha256 0a2ccb7c42, read at cd0451833d: converge.md, FR-001 to FR-003; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: no. 6035 Passed) Write tests/orchestration/song_outcome/paused_or_failed_check.cpp: budget, mixed, failed only, sums per section, planted version that calls a budget stop a failure

## Phase 3: User Story 2 - the song flow shows the sections waiting for a decision (P2)

**Independent test**: see spec.md, this story.

- [x] T006 [US2] (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB2.md, sha256 0a2ccb7c42, read at cd0451833d; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: nos. 6035 and 2446 Passed) `sectionsWithChanges` in include/midigenesis/orchestration/section_changes.h and src/orchestration/section_changes.cpp
- [x] T007 [US2] (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB2.md, sha256 0a2ccb7c42, read at cd0451833d; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: nos. 6035 and 2446 Passed) Paused or failed and the waiting sections in the last step's text in src/gui/ai_song_flow.cpp
- [x] T008 [US2] (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB2.md, sha256 0a2ccb7c42, read at cd0451833d; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: nos. 6035 and 2446 Passed) Case `sections` in tests/orchestration/song_outcome/paused_or_failed_check.cpp and the paused text in tests/gui/status_text/test_status_text_outcome.cpp

## Phase 4: Polish

- [x] T009 (a text; independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB2.md, sha256 0a2ccb7c42, read at cd0451833d: tests/test-audit.tsv:5130-5131; note: the other list is now tests/governance/gate_core_step/core-step-dropped-tests.tsv:347) Add the rows of the new tests to tests/test-audit.tsv and, for names the core step leaves out, to docs/lab/engineering/gates/core-step-dropped-tests.tsv
- [x] T010 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB2.md, sha256 0a2ccb7c42, read at cd0451833d: built and run in gate 32; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: nos. 6035 and 2446 Passed) Compile the changed targets through the build token (quickstart.md)
- [x] T011 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB2.md, sha256 0a2ccb7c42, read at cd0451833d: built and run in gate 32; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: nos. 6035 and 2446 Passed) Run the tests named in quickstart.md (run deferred to the final test run)

## Dependencies

Phases in order; tasks in a phase in order. No task is marked [P]: most share one file.

## Implementation strategy

MVP = User Story 1. The other stories use its data.

## Phase 5: Convergence

- [ ] T012 Print the paused sentence and the "paused:" and "section:" lines in the `midigenesis_ws compose` text after a time stop (src/cli_ws/ws_cli.cpp:2510-2512), and add a gate test of the CLI and MCP song.compose_draft paused text per FR-004 (partial)
- [ ] T013 Add a case to tests/orchestration/song_outcome/paused_or_failed_check.cpp where a refusal ends the song and the parts never asked for count as failed in the section counts per FR-003 (partial)

As built (2026-12-31, branch fix/night-small-1), for the reader of T012 and T013: the CLI prints the paused sentence and all
detail lines after a time stop too, below the list of remaining parts; the wording is the one the JSON answer and the studio
already use. Its gate test is in cli.compose_progress (tests/cli/compose_progress.cmake). The MCP tool song.compose_draft has
no limit and no cancel, so it cannot return a paused song; its note is built from the same two functions
(songOutcomeSentence, songOutcomeDetails), whose paused text is checked in caseBudget of paused_or_failed_check. T013 is
caseRefusal of the same file. Compiled for syntax only; not built or run yet.
