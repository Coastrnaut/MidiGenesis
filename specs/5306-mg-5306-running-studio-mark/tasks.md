# Tasks: A running studio stays marked as running for as long as it runs

**Input**: Design documents from `specs/5306-mg-5306-running-studio-mark/`

**Tests**: requested (tests first). Each test task is red on the code before its fix; the red and green logs go in
C:/GIT/MidiGenesis-tmp/spec-handover/mg-5306/. A box is ticked only from its log or a reader's written report.

## Phase 1: Setup

- [x] T001 Register the case `running_mark` as `backlog.mg_5306.running_mark` (PASS_REGULAR_EXPRESSION "api_verb_route_check: OK \(running_mark\)", TIMEOUT 300) in tests/core/CMakeLists.txt, and add it to the case list `all` and to a `running_mark` branch of the runner in tests/ai/budget/api_verb_route_check.cpp

## Phase 2: Foundational

- [x] T002 In tests/ai/budget/api_verb_route_check.cpp, a helper that holds the named lock of a run file's token on its own thread until it goes away (also when a check fails), with the lock name of the route: `mg-claude-api-run-` + the first 16 hex of sha256(limitLockName(folder) + "|" + token)

## Phase 3: User Story 1 - A running studio keeps its booked amounts booked (P1)

**Independent test**: a child studio marks itself on a thread that ends at once and keeps running; a reservation made after its start is not given back while it runs, and is given back once after it ended.

- [x] T003 [US1] Child `studio_marked_on_thread` (marks itself on a `std::thread` that is joined at once, writes running.flag, waits for the stop flag) and the first part of case `running_mark` in tests/ai/budget/api_verb_route_check.cpp: with the child running, a stopped reservation (child `reserve_stop`) gives back nothing and writes nothing; after the child ended, it is given back once [red on the code before T004 on Windows only: the lock was abandoned with its thread] (FR-001, SC-001)
- [x] T004 [US1] The holding thread in src/ai/api_verb_route.cpp: started with the first mark, never ended, its state made once and never destroyed; markStudioRunning asks it to take the token's lock and waits for the answer; a thread that can't start, or a lock that can't be taken, leaves the studio unmarked as before, and a thread that couldn't start is tried again at the next mark (F1, 0ffce9286c; its test, child `mark_retry`, passed on aff57733c8; it can't be red on the old code, which lacks the test's seam) (FR-001)

## Phase 4: User Story 2 - A stray file doesn't stop the give-back (P2)

**Independent test**: `notes.txt` and `x.run` beside an ended studio's run file don't stop the give-back and stay.

- [x] T005 [US2] Second part of case `running_mark` in tests/ai/budget/api_verb_route_check.cpp: a stopped reservation, `running/notes.txt` and `running/x.run` beside it: the amount is given back once and both stray files are still there, unchanged [red on the code before T006: nothing is given back] (FR-002, SC-002)
- [x] T006 [US2] In src/ai/api_verb_route.cpp, one reading of a run file's name (`<start time of 1 to 18 digits>-<token>.run`, token not empty), used by earliestRunningStart, which passes over every other name instead of giving up (FR-002)

## Phase 5: User Story 3 - The folder is read only when needed, and kept tidy (P3)

**Independent test**: a studio that marks itself removes an ended studio's run file and keeps a running one's and a stray file.

- [x] T007 [US3] Third part of case `running_mark` in tests/ai/budget/api_verb_route_check.cpp: in a fresh folder, the run file of an ended studio, the run file of a studio whose lock another thread holds (T002) and `notes.txt`; markStudioRunning in the check's own process: the ended one is gone, the held one, `notes.txt` and the new own run file are there [red on the code before T008: the ended file stays] (FR-004, SC-004)
- [x] T008 [US3] In src/ai/api_verb_route.cpp, markStudioRunning removes, after writing its own run file, every run file of the folder whose lock it can take, and leaves every other file; a removal that fails is left (FR-004)
- [x] T009 [US3] In src/ai/api_verb_route.cpp, giveBackNeverSent first collects the reservations that pass every rule but the start-time rule and returns before reading `running/` when there are none; then it keeps those older than the earliest running start (FR-003, SC-003; checked by reading, no test can see it)

## Phase 6: Polish

- [x] T010 Syntax check of src/ai/api_verb_route.cpp and tests/ai/budget/api_verb_route_check.cpp through the quick pool, log in spec-handover/mg-5306/ (in w-5306, which has no build folder)
- [x] T011 Build mg_core_tests and run backlog.mg_5306.running_mark, core.api_verb_route, backlog.mg_5277.reserve_without_record and backlog.mg_4803.record where the lead says; the reds of T003 (Windows), T005 and T007 on the route before T004/T006/T008, then green (FR-005: the existing case reserve_without_record still shows that an opening that gives nothing back writes nothing)
- [x] T012 Set .specify/feature.json back to main's line

## Dependencies

T001 and T002 before the test tasks. T003 before T004, T005 before T006, T007 before T008. T009 after T006. T010 after the code; T011 where the lead says; T012 last.

## Parallel example

T005 and T007 touch the same test file and are written one after the other; T004, T006 and T008 touch one source file, one after the other.

## Implementation Strategy

User Story 1 first (the money rule MG-5284 rests on), then 2, then 3. One commit for the tests, then one per code task.
