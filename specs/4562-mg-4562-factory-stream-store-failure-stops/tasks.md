# Tasks: A factory run whose stream cannot be stored sends nothing more (MG-4562)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/unsaved-stop-order.md, quickstart.md
**Tests**: required; each red test is seen failing on today's late stop first.

## Phase 1: Setup

- [X] T001 Add a test-only delay to the fake Claude program's planted usage report (tests/fixtures/claude_cli/ and the fake in mg_core_tests); no product option (log: MidiGenesis-tmp/t1-build-logs/t1.log, cli.factory_unsaved_two_jobs passed)
- [X] T002 Register `cli.factory_unsaved_two_jobs` in tests/cli/CMakeLists.txt beside `cli.factory_auto_usage` (MG_WS_EXE, MG_FAKE_CLAUDE, offscreen, TIMEOUT 600) (log: t1.log)

## Phase 2: User Story 1 - No paid send after a reply that could not be stored (P1)

**Independent test**: two jobs, cell 1's stream blocked, a slow after-send read: exit 5 and no start after the stop; exactly 2 sends and no cell 3 in `core.factory_run`, where cell 2's send is held under way.

- [X] T003 [US1] (logs: t1.log core.factory_run passed; red with planted-4562-late-stop, spec-handover/4562-plants-run-2026-12-24/round-A.txt) Red test in tests/core_standalone/factory_run_check.cpp: a planted route with `usesSubscriptionGuard()` true, jobs 2, cell 1 `streamUnsaved`, `opt.usage` for cell 1's after-send read held until cell 2's gate has asked; expects `factory.reply_unsaved`, exit 5, planted sends 2, no cells/003/attempt-1; the same with reply.txt blocked instead of the stream (FR-007); cell 1's record has `budget.settled` true after the stop (FR-007)
- [X] T003a [US1] (logs: t1.log; red with planted-4562-weekly-hidden, round-B.txt) Red test in tests/core_standalone/factory_run_check.cpp (FR-005): cell 1 unsaved and refused with the weekly limit ends with `factory.weekly_limit` (exit 5), no send after it; the same with a session limit ends with `factory.reply_unsaved`; a weekly stop set by cell 2 before cell 1's failure is kept
- [X] T004 [US1] (log: t1.log cli.factory_unsaved_two_jobs passed; red with late-stop, round-A.txt) Red test tests/cli/factory/test_factory_unsaved_two_jobs.cpp over `midigenesis_ws factory run --auto-usage --jobs 2` with the fake program and the 5 s delay (T001); NOT case without the blocking folder: 4 sends; kill during the delay and run again: cell 1 held, not resent
- [X] T005 [US1] (log: t1.log) In src/ai/factory/factory_run.cpp right after the store (:1168) take the lock and apply MG-3930's rule (halt empty, paused or model_limit -> stopped, `factory.reply_unsaved`) for every unsaved file of the reply; keep the block at :1548-1551 as a guard
- [X] T005b [US1] (log: t1.log; red with weekly-hidden, round-B.txt) In the spend block (factory_run.cpp:1498) accept the halt set by this cell's own early unsaved stop, so only a weekly, credit or login refusal of the same cell replaces `factory.reply_unsaved` (a claude-check or unknown spend refusal leaves it) (plan Design 2a); T003a turns green
- [X] T006 [US1] (log: t1.log) Same test (T003): a weekly stop reached at the same time keeps its code (FR-005); the going cell 2 is stored with state replied (FR-003)

## Phase 3: User Story 2 - The stop is said at once (P2)

- [X] T007 [US2] (log: t1.log; red with planted-4562-event-after-read, round-D.txt) Write the `reply_unsaved` event in the same locked block as T005, before the after-send read; assert the order in tests/core_standalone/factory_run_check.cpp (event before the reading's end) and the printed line in tests/cli/factory/test_factory_unsaved_two_jobs.cpp

## Phase 4: Polish

- [X] T008 (log: t1-build-logs/final-targeted.log cli.factory_unsaved_two_jobs, cli.factory_cli_route passed; reset-wait4.log core.factory_run passed; auto-usage3.log cli.factory_auto_usage passed) Run the targeted tests and the existing MG-3930 cases of `core.factory_run` (one job unchanged except the event's place, FR-006), `cli.factory_auto_usage`, `cli.factory_cli_route`
- [X] T009 [P] (no page text changed; the promise is held by cli.factory_unsaved_two_jobs, t1.log) The sentence of docs/cli/README.md:1162 ("The run stops before the next send") names `cli.factory_unsaved_two_jobs` in the promise list (A8); no new page text

## Dependencies

T001-T002, then the red tests T003-T004 (and T003a) before T005 and T005b; T006 and T007 after T005.

## Implementation strategy

MVP: US1. Lands with part F (MG-4573, MG-4574, MG-4462) on one gate.

## Phase 5: Convergence

The code and the tests are written (fdbc28a4eb, a99e09ae8e, fc94127a2c, 3d869669f9, 446a2734cb); no build or run of them has a log yet. The plants are
in C:/GIT/MidiGenesis-tmp/closeout-usage/plants/. After the join with MG-5223 (27 December 2026) they no longer fit factory_run.cpp. The same faults, cut anew, and one more
(4562-no-stop-coming: the last look doesn't ask for an ended song's stop) are in C:/GIT/MidiGenesis-tmp/slot4-next/join-faults/. None has been run; each needs the owner's yes.

- [X] T010 (log: join-r2/g9/join5223-test.log at 651a69266c, 82 of 82; judge-5223-join.md) Build and run core.factory_run, core.factory_model_alias, core.factory_reset_wait, cli.factory_hold_before_start and cli.factory_unsaved_two_jobs with a saved log per FR-008, FR-009, SC-004 (partial)
- [x] T011 (judge-faults-34a.md: no-stop-file at 69ac74aed6; judge-faults-18.md: today, no-consent-look, model-after-lock at bbeace9d79) Show that 4562-today, 4562-no-stop-file, 4562-no-consent-look and 4562-model-after-lock turn the usage-reading cases of core.factory_run or core.factory_model_alias red, one saved log per plant per FR-008 (partial)
- [x] T012 (judge-faults-18.md: no-look-after-wait and today at bbeace9d79) Show that 4562-no-look-after-wait and 4562-today turn the cases of core.factory_reset_wait red, one saved log per plant per FR-008 (partial)
- [x] T013 (judge-faults-18.md: no-last-look and no-pause-before-start at bbeace9d79; judge-faults-34a.md: route-no-look at 69ac74aed6) Show that 4562-no-last-look, 4562-no-pause-before-start and 4562-route-no-look turn the cases of the check of the program red (core.factory_run, core.factory_model_alias, cli.factory_hold_before_start), one saved log per plant per FR-008, FR-009 (partial)
- [x] T014 (judge-faults-18.md: weekly-waits at bbeace9d79) Show that 4562-weekly-waits turns the unsaved-and-weekly case of core.factory_run red, with a saved log per FR-005 (partial)
- [X] T015 (log: join-r2/g9/join5223-test.log at 651a69266c; judge-5223-join.md) Check in cli.factory_unsaved_two_jobs that cell 1 is shown as uncertain (exit 3) after the kill and the second start, with a saved log per US1 KILL (partial)
- [X] T016 Name the second look and its places (gate, last look of the runner and of the route) in plan.md, "Design", and correct converge.md's note that the test removes the folder per plan: Design (partial)
- [x] T017 The last song is booked and its program is being checked when STOP or PAUSE comes: the run ends with the code of the reason, not with `factory.uncertain` (cases "last song" of core.factory_run, red before the repair, green with it, saved logs) per FR-009 (partial) (red4562-test.log at acc7186705: both cases red; green4562-test.log at 2812ba1a48: core.factory_run passed; 12-27)
