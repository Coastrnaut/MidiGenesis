# Tasks: Ask for N songs (MG-3665)

**Input**: specs/3665-mg-3665-ask-for-n/ (spec, plan, research, data-model, contracts)
**Gate**: implement only after MG-3656 is on proto/1217 (lead). T001-T002 need only MG-3653 (already on proto/1217).
**Tests**: required (AC-2, FR-009); fake claude only.

## Phase 1: Foundational

- [x] T001 Batch request parser: `parseBatchRequest(sentence, knownKinds)` -> BatchRequest {count 1..1000, kind, note, sentence} | not a batch | `factory.ask.count`; counts as digits or one..twenty, the first count before the kind word; `pilotSize(n)` = min(4, n); `runFolderName(time, kind, n)` in include/midigenesis/ai/factory_ask.h and src/ai/factory_ask.cpp
- [x] T002 [P] Core check `factory_ask_check` for every row of contracts/ask-for-n-contract.md's sentence table, registered as `core.factory_ask` in tests/ai/factory_ask_check.cpp and tests/core/CMakeLists.txt

## Phase 2: User Story 1 - Plan for one approval (P1)

- [x] T003 [US1] FactoryAskView (`factoryAskView`): builds the pool (MG-3653, seed recorded) with the note attached to every brief as the person's `said` note (FR-002), plans with pilot min(4, N) through MG-3656's library in a new run folder under `<studio data>/factory-runs/`, shows N, pilot, sheet, arm label, jobs, guard figures and worst case; Approve (`factoryAskApprove`, never default), Close sends nothing (FR-012) in src/gui/factory_ask_view.h and src/gui/factory_ask_view.cpp
- [x] T004 [US1] Simple page: a batch sentence with an AI chosen and available opens the view (one at a time; a second request while a run is going is refused); non-batch sentences keep MG-3660 routing; unavailable AI keeps MG-3660's refusal; a changed sentence after the plan discards the shown plan (a new Create plans again) in src/gui/simple_compose_page.cpp and src/gui/studio_shell.cpp

## Phase 3: User Story 2 - Approve once, pilot, release (P1)

- [x] T005 [US2] Approve records the decision-201 approval (MG-3656 consent with the plan sha256) and runs the pilot on a worker thread; per-cell outcomes listed (`factoryAskStatus`); `factory.pilot_hold` shows "waiting for Release"; Release (`factoryAskRelease`) records the release (author = the person's OS user name) and runs the rest in src/gui/factory_ask_view.cpp
- [x] T006 [US2] Delivered songs listed; Open makes a new song as MG-3660 does (chart import into a new folder) in src/gui/factory_ask_view.cpp

## Phase 4: User Story 3 - Guards hold (P1)

- [x] T007 [US3] Before each run step on the CLI route: MG-3662 reading when due, written to the run's `usage.json`; reader failure, pause, weekly stop and spend refusal shown with their codes; Pause/Stop buttons write the runner's PAUSE/STOP files in src/gui/factory_ask_view.cpp

## Phase 5: Tests

- [x] T008 GUI rows (offscreen, fake claude): "make 12 funk songs" -> plan 12/pilot 4, 0 sends; Approve -> 4 sends, waiting; nothing -> 0 more; Release -> 8 more; "make 3 funk songs" -> 3 and no Release; planted week 79% -> stop, 0 further sends; Close before Approve -> 0 sends, no consent file in tests/gui/test_factory_ask.cpp

## Phase 6: Polish

- [x] T009 Panel hook for MG-3661 when it lands (same view, same runner) in src/gui/factory_ask_view.h
- [x] T010 Build and run `core.factory_ask`, `test_factory_ask`, `test_simple_mode`, the MG-3656 factory tests (targeted, test token)

## Dependencies

T001 -> T002, T004; MG-3656 on proto/1217 -> T003 -> T005 -> T006, T007 -> T008 -> T010; MG-3661 -> T009.

## Phase 7: Convergence

- [x] T011 Show each song's outcome as it arrives: the runner's per-attempt print callback posts a song-list refresh to the GUI thread in src/gui/factory_ask_view.cpp per FR-006 (partial)
- [x] T012 Record in plan.md the shared planning path (`mg::ai::planAsk`, `midigenesis factory ask`) and the factory CLI route moved to src/qt/factory_cli_route.cpp per plan: touch-points (unrequested)
