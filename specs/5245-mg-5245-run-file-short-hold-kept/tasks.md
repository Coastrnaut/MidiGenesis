# Tasks: A short hold on a run file by another program doesn't end a batch

**Input**: Design documents from `specs/5245-mg-5245-run-file-short-hold-kept/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/held-files.md
**Tests**: asked for by the lead; written first and seen red.

A box is ticked only from a log or an outside reader's written report. Source of the ticks of 27 December 2026: the reader's report `converge-5245.md`, section 11, with its logs:

- T001, T003, T004, T006, T007, T008b, T008c, T008d, T009, T011, T013a, T015 to T019: `q13-area.log`
- T002, T005, T012, T014: red in `q1-red.log` and `q2-red.log`, green in `q13-area.log`
- T008: `q2-red.log`, the commit note of ff6e8e734d, `q13-area.log`
- T020: 489b23f8c4 and `q13-area.log`
- T026, T027: 9d3ec550e1 and `q13-area.log`
- T025: `lists-final.log`: after the last test commit (50e383a4d4) and the wording commit 001242fa96 all lists were renewed from the programs of 50e383a4d4, and none changed. Only the commit with this line comes after it
- T022: the reader's report, and for the last line of docs/guides/troubleshooting.md the commit 7c673796b6 with the owner's yes (`owner-yes-wording-2.txt`)
- T010, T013, T023: the same report, "Second look", with `g3.log`
- T008a: `t008a-red.log`: M0, M1, M3 and C1 are red with the runner of 851ca8d32c, before the change, and M2, M4 and M7 green; all green in `g3.log`. No planted fault

## Phase 1: Setup

- [x] T001 Register the new test programs `held_file_check` and `factory_held_check` (`core.held_file`, `core.factory_held`) in tests/core/CMakeLists.txt

## Phase 2: Foundational (blocks all stories)

- [x] T002 Write the holds of a file in tests/core_standalone/held_file_check.cpp: replace, read, check; 0.5 s and 2 s; sharing everything and nothing; two holders in a row; the new file held; see them red
- [x] T003 `tryWhileHeld`, `heldFile`, `setHeldFileWait`, `renameFolder` in include/midigenesis/core/platform.h, src/platform/platform.cpp, src/platform/platform_windows.cpp, src/platform/platform_posix.cpp (FR-001, FR-002)
- [x] T004 `replaceDurably`, `checkReplaceable`, `readLimited` use it; the text "another program has it open" in src/platform/platform_windows.cpp and src/platform/platform.cpp (FR-003, FR-004)

## Phase 3: User Story 1 - The batch goes on (P1)

**Goal**: a hold of up to 2 seconds changes nothing. **Independent test**: `core.factory_held`, H1 to H4 and E1.

- [x] T005 [US1] Write H1 to H4 and E1 in tests/core_standalone/factory_held_check.cpp and see them red
- [x] T006 [US1] The log line waits, the lock's removal waits, `checkRunnerLock` without the file mutex, in src/ai/factory/factory_watch.cpp and include/midigenesis/ai/factory.h (FR-004, FR-005)
- [x] T007 [US1] `renew()` with the next try after at most 5 s in src/ai/factory/factory_run.cpp (FR-005, FR-010)

## Phase 4: User Story 2 - No song is paid twice (P1)

**Goal**: a runner starts a song only when the folder is surely its own. **Independent test**: `core.factory_held`, T1 to T6.

- [x] T008 [US2] Write T1 to T6 in tests/core_standalone/factory_held_check.cpp; note which are red and which guard today's behaviour
- [x] T008a [US2] Write M0 to M4, M6, M7 and C1 in tests/core_standalone/factory_held_check.cpp and see M0, M1, M3, C1 red; M2, M4 and M7 are guards (FR-015 to FR-018, FR-020)
- [x] T008c [US2] Write B1, G1, G2 and F1 there, and the end of a runner whose booked song waits in tests/cli/factory/test_factory_held_files.cpp (FR-010, FR-015, FR-017)
- [x] T008b [US2] The expected attempt and the attempt's folder made in one step that fails when it is there, in src/ai/factory/factory_run.cpp (FR-015); before every other step on the lock
- [x] T008d [US2] `attemptsSeen` with "can't tell" in src/ai/factory/factory_guards.cpp and its wait at the gate (FR-015)
- [x] T009 [US2] The claim as one struct for the takeover and for a renewal that is 90 s late or more in src/ai/factory/factory_watch.cpp; no wait between reading and replacing; the claim given back by its maker only (FR-009, FR-016)
- [x] T010 [US2] `lockLook()` at the gate, at the last look and in the wait for a reset in src/ai/factory/factory_run.cpp; the wait outside the start lock; Stop and Pause obeyed; a booked song waits in its place and everything is asked again; both clocks (FR-006, FR-007, FR-017, FR-018)
- [x] T011 [US2] No status written over a new owner's at the end of a run in src/ai/factory/factory_run.cpp (FR-007)

## Phase 5: User Story 3 - A long hold is told truly (P2)

**Goal**: the text names the file, nothing paid is lost. **Independent test**: `core.factory_held`, L1 and L2.

- [x] T012 [US3] Write L1 and L2 in tests/core_standalone/factory_held_check.cpp (L2 with two jobs: the song under way ends and is saved; once held, once damaged) and see them red
- [x] T013 [US3] `factory.lock_held` after 120 s of failing, `factory.runner_lost`, the line after 5 s, the record's text, the held approval in src/ai/factory/factory_run.cpp (FR-008, FR-011, FR-013, FR-020)
- [x] T013a [US3] The waiting line and the reason of the end in src/gui/factory_run_page.cpp with a test under tests/gui (FR-019)

## Phase 6: User Story 4 - Backups and upgrades (P2)

**Goal**: the final rename waits. **Independent test**: `test_held_folder`.

- [x] T014 [US4] Write tests/workspace_qt/test_held_folder.cpp (backup, upgrade copy, restore; 0.5 s, 2 s, longer) with its registration in tests/workspace_saving.cmake and see it red
- [x] T015 [P] [US4] `renameFolder` in src/workspace_qt/sqlite_store.cpp (FR-012)
- [x] T016 [P] [US4] `renameFolder` in src/workspace/backup.cpp and src/workspace/restore.cpp (FR-012)

## Phase 7: User Story 5 - The window stays usable (P2)

**Goal**: at most half a second on the window's thread. **Independent test**: `core.held_file`, the window case.

- [x] T017 [US5] Write the window case in tests/core_standalone/held_file_check.cpp (a guard: green with today's 31 ms, it must stay green with the longer wait)
- [x] T018 [US5] The limit of 250 ms in `registerUiThread` in src/core/jobs.cpp (FR-001)

## Phase 8: Polish

- [x] T019 The user path through the real `midigenesis_ws` with the stand-in in tests/cli/factory/test_factory_held_files.cpp (`cli.factory_held_files`, gate tier): holds, a hold beyond the limit, restart, one send per song (FR-014); two processes, a late renewal against a taking (M5, FR-009)
- [x] T020 Adapt the older core.factory_* tests that expect the old rule (core.factory_reset_wait and core.factory_model_alias: the planted clock); name each change in the commit
- [x] T021 Measure SC-006: a mock batch of 50 songs before and after, without a hold, 5 runs each in turn, middle values, at most 5% or 1 s more; the program from before the change (commit 69ac74aed6, no product change up to this branch's start) is kept beside the worktree for it. Runs of 27 December 2026, middle values before and after:
  - 18:21, `compare.log`, program at 5113a67238: 13.13 s and 15.19 s, missed by 1.06 s; the five old runs alone lay up to 6.6 s apart
  - 18:40, `compare2.log`, program at 9d3ec550e1: 13.80 s and 13.63 s, met
  - 21:31, `compare3.log`, program at fd6da369cb (after the repairs O1 to O5): 10.12 s and 10.49 s, met (0.37 s more, 3.7%)
- [x] T022 The guide's lines about a stopped batch in docs/cli/README.md and the user guide's page about song batches
- [x] T023 The plan's wording list equals the product's texts in specs/5245-mg-5245-run-file-short-hold-kept/plan.md
- [ ] T024 Planted faults of plan.md, only on the lead's order: limit 31 ms, one failure as a takeover, Unreadable as Mine, no claim, no 90 s; each turns its named test red (AC-5, SC-005)
- [x] T025 Generated lists in a last commit of their own

## Dependencies

T002 → T003 → T004 → everything else. US1 before US2 and US3 (same file). US4 and US5 need only T003. T019 to T023 after all stories. T025 last.

## Parallel example

T015 and T016 after T003, beside US1.

## Implementation strategy

First US1 and US2 together: patience without the stricter start rule must not join alone. Then US3, US4, US5.

## Phase 9: Convergence

- [x] T026 Let a waiting song not stand behind the heartbeat's own try to renew (up to 2.5 s) in src/ai/factory/factory_run.cpp, so that Stop and Pause are obeyed within 3 s per FR-006 (partial)
- [x] T027 Take "another program has the approval open" from the failed reading itself, not from a second look at the file, in src/ai/factory/factory_run.cpp per FR-020 (partial)
