# Tasks: MG-5223, a factory job looks at the stop again before a paid song starts

**Input**: [spec.md](spec.md), [plan.md](plan.md), [research.md](research.md), [data-model.md](data-model.md), [contracts/start-rule.md](contracts/start-rule.md)

A box is ticked only from a reader's report or a test log, and the line names it. Logs: C:/GIT/MidiGenesis-tmp/slot4-next/. Stand-in programs only. No code before T001 is done.

## Phase 1: Setup

- [x] T001 (judge-5223.md: first reading at d42f41ed26, second look at 9c9ee030fd, its one sentence changed in b8d0778282) An outside reader reads the specs folder before any code; findings go into spec.md and plan.md, and the ticks of checklists/ come from the report

## Phase 2: Foundational

- [x] T002 (green5223-ctest.log: the cases that wait for `reply` and `waits` pass) Add the test-only field `onStep` and `closingLineMs` (60000) to `RunOptions` in include/midigenesis/ai/factory.h and call it with `"reply"` right after the send returned in src/ai/factory/factory_run.cpp; no change of behaviour (contract, last paragraph)
- [x] T003 (green5223-ctest.log: cli.factory_stop_during_usage passes) [P] Add `FAKE_CLAUDE_USAGE_WAIT_FILE=PATH@N` with its 60 s end to tests/tools/fake_claude_cli.cpp and its header comment, and the name to the list for `--fake-claude` in src/cli_ws/factory_host.cpp

## Phase 3: User Story 1 - no paid song after a reply that ends the run (P1)

**Goal**: FR-001, FR-002, FR-004, FR-009. **Independent test**: `core.factory_run`, one run per kind of reply, song 2 never starts.

- [x] T004 (red5223-ctest.log: red in every one of these cases with the runner of 9516629eb9; green5223-ctest.log: green) [US1] Red first: the barrier and one case for each code in the rows "another job's reply", "with `--wait-for-reset`" and "closing another job's song" of the table "Stops", and the money cap (`factory.cap_usd`), in tests/core_standalone/factory_run_check.cpp; each case names its kind in its message; every one red before T007, log kept
- [x] T005 (red5223-ctest.log: "ends-during-reading" red; green5223-ctest.log: green) [US1] Red first: song 2 ends while the usage after song 1 is read (weekly), in tests/core_standalone/factory_run_check.cpp
- [x] T006 (red5223-ctest.log: "no-reading-record" and "no-reading-weekly" red; green5223-ctest.log: green) [US1] Red first: the route without a reading, song 1's record cannot be rewritten (a folder with a file stands in its place; not `failWriteAt`), in tests/core_standalone/factory_run_check.cpp
- [x] T007 (green5223-ctest.log: core.factory_run green) [US1] Split `gate()` into `look()` and `readUsage()`, look again after the reading, add `closing`, `closed`, `kClosing`, the wait and its line after `closingLineMs` in src/ai/factory/factory_run.cpp (plan, Design 1 to 7 and 10); T004 to T006 turn green

## Phase 4: User Story 2 - a person's STOP or PAUSE counts until the song is booked (P1)

**Goal**: FR-001 for the person, the other runner and the machine. **Independent test**: one job, the file is written during the reading, nothing is sent.

- [x] T008 (red5223-ctest.log: each case red; green5223-ctest.log: green) [US2] Cases STOP, PAUSE, Offline, consent removed, taken over and QUIET, each set by the reading itself, in tests/core_standalone/factory_run_check.cpp; written and seen red before T007 is built, so no planted fault is needed for that. One more case: STOP is set while a start waits (from `onStep("waits", ..)`): no song starts
- [x] T009 (red5223-ctest.log: red; green5223-ctest.log, fix5223-ctest.log: green, five times in a row) [US2] New `cli.factory_stop_during_usage` in tests/cli/factory/test_factory_stop_during_usage.cpp (PATH block of spec.md with KILL and NOT), registered in tests/cli/CMakeLists.txt beside `cli.factory_unsaved_two_jobs`; needs T003. Taken over from that test: keys and other providers' variables removed, its own home folder, its own usage folders, the stand-in by full path with `--fake-claude`

## Phase 5: User Story 3 - a batch without a stop runs as before (P2)

**Goal**: FR-003, FR-006, FR-007. **Independent test**: 4 songs, 1, 2 and 3 jobs: 4 sends, each song once.

- [x] T010 (green5223-ctest.log: green; "good-2-jobs", "good-3-jobs" and "reset" red in red5223-ctest.log, "good-1-job" green in both) [US3] Good reply behind the same barrier with 2 and 3 jobs; one job; a limit whose reset is waited for; after a wait the usage is read again (the readings are counted), in tests/core_standalone/factory_run_check.cpp
- [x] T011 (red5223-ctest.log: "line", "line-no-reading" and "hold-gone" red; green5223-ctest.log: green) [US3] The line of FR-010 (one for one wait, none without a wait) and the hold that is gone after the wait (FR-011), in tests/core_standalone/factory_run_check.cpp
- [x] T012 (area5223-ctest.log: 78 of 80 green at 0de724a6f8; the two others, cli.factory_auto_usage and cli.factory_unsaved_two_jobs, counted by the old rule and are green five times in a row at 7e9e2d6adb in fix5223-ctest.log, spec SC-005) [US3] Run `core.factory_run`, `core.factory_reset_wait`, `core.factory_drills`, `cli.factory_auto_usage`, `cli.factory_unsaved_two_jobs` and the other factory tests; expected texts unchanged (FR-005, SC-005)

## Phase 6: Polish

- [x] T013 (judge-5223-join.md, read at 651a69266c) [P] The sentence of the spec's Assumptions in docs/cli/README.md, after "Before each send it checks, in order ..."
- [x] T014 (judge-5223-join.md, read at 651a69266c) [P] Bring the MG-5223 comment in tests/cli/factory/test_factory_unsaved_two_jobs.cpp up to date
- [x] T015 (judge-5223-join.md: 18 patches, all apply to 651a69266c, none run) Write planted faults A to G as patches (text, `git apply --check` only) in C:/GIT/MidiGenesis-tmp/slot4-next/; after the join with MG-4562 cut anew in its folder join-faults/
- [x] T016 (judge-faults-34a.md and judge-faults-18.md: A, C, D and E ran on 69ac74aed6 from the newer copies slot4-next/second/patches/5223-A.patch, -C, -D and -E, logs second/logs/5223-<fault>-test.log; B, F and G ran on bbeace9d79, logs slot4-next/pl5223-5223-<fault>-test.log; each red, green before and after) After the owner's yes: run each fault; the named tests are red, the program is green before and after (SC-004)
- [x] T017 (gate 10, MG-1807 run 20261227T200616Z at 69ac74aed6, product guards green; the generated lists in their own commit, judge-faults-34a.md) Product guards (`agent-ninja-product`), then the generated lists as a separate last commit
- [x] T018 (closeout/converge-5223.md, outside reader a23c8, code 69ac74aed6; later commits on this folder change only boxes and converge.md) Another agent converges on the last commit: converge.md in this folder

## Dependencies

T001 before all. T002 before T004 to T006 and T008; those before T007. T007 before T009 to T012. T003 before T009. T015 after T007. T017 after T013 and T014. T018 last.
Parallel: T003 beside T002; T013 and T014 beside T010.

## Strategy

US1 alone already ends the known loss; US2 comes with the same change (T007). All join as one part.
