# Tasks: Factory page asks before rerunning an uncertain cell (MG-3914)

## Phase 1: User Story 1 - ask before an uncertain rerun (P1)

- [x] T001 [US1] `setRerunAsk` decider and the question of contracts/rerun-question.md in src/gui/factory_run_page.h and src/gui/factory_run_page.cpp; uncertain only; No returns false with code factory.rerun_cancelled
- [x] T002 [US1] Uncertain-rerun steps appended to the `runPlanApproveStartRerun` slot in tests/gui/test_factory_panel.cpp: planted uncertain cell; No sends nothing and adds no attempt; Yes adds exactly one attempt; a held cell is rerun with no question

## Phase 2: User Story 2 - live cells not shown uncertain (P2)

- [x] T003 [P] [US2] Pass `runnerAlive(run, now).value_or(false)` to `cellStates` in src/gui/factory_run_page.cpp refresh and src/gui/factory_ask_view.cpp (both calls)
- [x] T004 [US2] Live-cell steps appended to the same slot in tests/gui/test_factory_panel.cpp: runner lock taken by this process, cell in mid-send reads sending with Rerun off; lock released, it reads uncertain

## Phase 3: Polish

- [x] T005 Build mg_studio_tests and run quickstart.md's regex

## Dependencies

T001 before T002; T003 before T004. US1 and US2 independent. MVP: US1.
