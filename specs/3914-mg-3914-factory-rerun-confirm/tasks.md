# Tasks: Factory page asks before rerunning an uncertain cell (MG-3914)

Regenerated 2026-12-22 after the checklist review added US2 scenario 3 (the ask view song list).

## Phase 1: User Story 1 - ask before an uncertain rerun (P1)

Goal: an uncertain cell is rerun only after a yes. Independent test: a planted uncertain cell on the synchronous page.

- [x] T001 [US1] `setRerunAsk` decider and the question of contracts/rerun-question.md in src/gui/factory_run_page.h and src/gui/factory_run_page.cpp: uncertain cells only; No (the default) returns false with code factory.rerun_cancelled and sends nothing; Yes launches the cell once
- [x] T002 [US1] Uncertain-rerun steps in the `runPlanApproveStartRerun` slot of tests/gui/test_factory_panel.cpp: No sends nothing and adds no attempt; Yes adds exactly one attempt; the asked cell number is checked after the call; a held cell reruns with no question

## Phase 2: User Story 2 - live cells not shown uncertain (P2)

Goal: a live runner's in-flight cell reads sending on the page and in the ask view. Independent test: a runner lock taken by the test process over a planted sending attempt.

- [x] T003 [P] [US2] Pass `runnerAlive(run, now).value_or(false)` to `cellStates` in `FactoryRunPage::refresh` (src/gui/factory_run_page.cpp) and in `refreshSongs` and `openDelivered` (src/gui/factory_ask_view.cpp)
- [x] T004 [US2] Live-cell steps in the same slot of tests/gui/test_factory_panel.cpp: with the lock, state "sending", no "rerun --cell" advice, Rerun off and `rerunSelected` refused; after release, "uncertain"
- [X] T005 [US2] Public `refreshSongList()` on `FactoryAskView` (src/gui/factory_ask_view.h) that re-reads the song list, so a test (or the shell) can refresh it without a run step
- [X] T006 [US2] New slot `liveCellReadsSending` in tests/gui/test_factory_ask.cpp: plan 3 songs (nothing sent), plant cell 1 attempt 1 as sending, take the runner lock: the song line reads "sending"; release the lock: it reads "uncertain"

## Phase 3: Polish

- [X] T007 Build mg_studio_tests (-j 5, token) and run `^(test_factory_panel|test_factory_ask)$` plus the batch's targeted regex `test_project|autosave|journal|recovery|factory|failure_paths|test_audit`

## Dependencies

T001 before T002; T003 before T004; T005 before T006. US1 and US2 independent. MVP: US1.
Parallel: T003 and T005 touch different files.

## Phase 4: Convergence

- [X] T008 Build the rerun question in one function (title, text and No as the default button) in src/gui/factory_run_page.h and src/gui/factory_run_page.cpp, and check its title, text and default in tests/gui/test_factory_panel.cpp per FR-002 (partial)
- [X] T009 Count questions during the first held rerun in tests/gui/test_factory_panel.cpp (expect 0) and drop the conditional held step per FR-004 (partial)
