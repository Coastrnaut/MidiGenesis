# Tasks: Paid sends pause while saving fails (MG-4707)

**Input**: `specs/4707-mg-4707-pause-paid-sends-on-save-failure/` (spec.md, plan.md, research.md, data-model.md,
contracts/pause-refusal.md, quickstart.md)

**Tests**: requested by the spec (every FR has a planted-fault test).

## Phase 1: Setup

- [X] T001 Merge the current integration tip into the feature branch; run the baseline of the tests named in quickstart.md

## Phase 2: Foundational

- [X] T002 Add a studio test seam that puts an attached `StudioDocument`'s save tracker into the failed state and back (a store that refuses writes, as `tests/core_standalone/workspace_autosave_check.cpp` does for the tracker), usable from tests/gui; no studio test does this today (MG-833 has no GUI test)
- [X] T003 Add `StudioDocument::mayStartPaidWork()` (true when not attached; when attached, `criticalPersistenceAvailable()` and the workspace not read-only, FR-009) and `saveTracker()` accessor in src/gui/document.h/.cpp:445; add a studio-wide holder the window sets when a document opens or attaches, read by the transports and the route

## Phase 3: User Story 1 - No paid request starts while the song cannot be saved (P1) MVP

- [ ] T004 [US1] Window case in tests/gui/test_mg4051_compose_fallback_announced.cpp (or a sibling test): planted failing save → Generate > Compose with Claude sends zero requests and the status shows the pause text; save recovers → one request on the next action, zero without one (FR-001, FR-007); red first
- [X] T005 [US1] In `MainWindow::composeWithProvider` (src/gui/mainwindow.cpp:2208-2245) refuse after the provider gate and before private marks and consent when `!doc_->mayStartPaidWork()`; owner-wording status text from contracts/pause-refusal.md
- [ ] T006 [US1] Verb transport case in tests/gui/test_verb_reply_kept.cpp: planted failing save → API and Claude Code transports return `persistence.paused`, the fakes see zero requests (FR-002); red first
- [X] T007 [US1] Check the holder in the API and Claude Code verb transports' `send` (src/gui/api_verb_transport.cpp, src/gui/cli_verb_transport.cpp) and before the sends in src/gui/ai_connection.cpp:525 and :646; the AI panel, brief editor and AI song flow then show the refusal text they already show for transport refusals
- [ ] T007a [US1] Provider studio case in tests/gui/test_provider_studio.cpp: planted failing save, real provider over a counting fake → the real test call (`ProviderStudio::runProvider`) and the batch send (`sendBatch`) refuse `persistence.paused` with zero requests and show the pause text; the mock test call (`runMock`) still runs (FR-008); red first. Then in src/gui/provider_studio.cpp ask the studio holder in `runProvider` (before payload approval and consent, :1290-1359) and `sendBatch` (before consent, :690-717)
- [ ] T007b [US1] Read-only case in tests/gui/test_composer_session.cpp: open a song whose folder is made read-only (workspace opened read-only), a counting fake provider → starting the composer session with the provider is refused `persistence.paused` with zero requests and the read-only reason; then a run whose workspace turns read-only after the first answer stops before the second request (fake counts one) (FR-009); red first. Then in src/gui/composer_session.cpp use `doc_->mayStartPaidWork()` in `start` (:595) and return a reason from `keepAnswerNow` (:1255) for an attached read-only workspace (legacy no-bridge path still returns nullopt)
- [X] T008 [US1] Journal: call `journal.setSaveTracker(...)` for `ComposerServices::journal` (src/gui/composer_tabs.h:31 and its constructor) and the recovery journal (src/gui/document.cpp:1644); add a case under tests/workspace that records an intent through a journal with a failed tracker → `ws.journal.persistence` (FR-003)

## Phase 4: User Story 2 - The Claude Code route and the factory stop when their own records fail (P1)

- [X] T009 [US2] Route case in tests/qt/test_claude_cli_studio_route.cpp: plant a failing `calls.jsonl` write (read-only provider folder) → the next send is refused `persistence.paused` before the fake Claude Code starts; a later successful record clears it (FR-004)
- [X] T010 [US2] In src/qt/cli_studio_route.cpp: keep the `appendLine` result at :842 in a `recordFailed_` latch; refuse at the top of the send path (before :793) while the latch is set or the studio holder says no; clear the latch after a successful record write; declare in src/qt/cli_studio_route.h
- [ ] T011 [US2] Factory case in tests/core_standalone/factory_run_check.cpp: plant a failing events append for the `start` event (through the existing write seam, factory_run.cpp:1117) → run stops `factory.event_unsaved`, sender count zero (FR-005); red first
- [X] T012 [US2] In src/ai/factory/factory_run.cpp:1330 check the `appendEvent` result; on false set `halt = "stopped"`, `haltCode = "factory.event_unsaved"`, message (owner wording) and return before the send (:1369), as at :1325-1328

## Phase 5: User Story 3 - The workbench never offers an unsaved preview (P2)

- [X] T013 [US3] Case in tests/gui/test_workbench_workspace.cpp: plant a failing candidate save → after Compare, Approve and Audition candidate are disabled and the preview text says "Not saved" (FR-006); a saved preview enables both
- [X] T014 [US3] In `ComposerWorkbench::refreshButtons` (src/gui/composer_workbench.cpp:681-693) require `wsPreview_ && wsPreview_->saved` for `candidate` when `doc_->attached()`

## Phase 6: Planted faults and polish

- [ ] T015 Planted faults, one at a time, each restored: remove each check of T005, T007, T007a, T007b (read-only start check and keepAnswerNow reason, T007b red), T008, T010, T012, T014 and confirm its test turns red; add a resend-on-recovery hook and confirm T004's zero-without-action case turns red (FR-007); record outcomes in the commit message
- [x] T016 (`closeout/box-verdicts-g14.md`, second batch, outside reader at b8af58b861; the studio suites, core.factory_run, core.factory_drills, core.workspace_intent_standalone, the journal tests and the product guards green in gate 14, MG-1807 run 20261228T230637Z, test-product.log sha256 a774eb993d) Targeted tests per cycle-time rule 2: studio suites (src/gui, src/qt changed), `ctest -R "factory"`, the workspace journal tests, and `ctest --preset agent-ninja-product` because tests/ changed — Lead 2026-12-25: the agent skips `agent-ninja-product`; the joiner's check and the batch gate run the product guards. The box stays open until the gate log exists.
- [X] T017 Part user-path test: the studio offscreen with the song folder made read-only, press Compose with Claude, Ask and the Provider studio test call, read the pause text, restore the folder, send once; kill after the send and restart: nothing sent twice. Test: `TestApiVerbRoute::pausedThenSentOnceAcrossAKill` (AI panel by way of the Claude API; the folder refuses writes by the store's test hook)

## Dependencies

T001 → T002 → T003 → (T004 → T005), (T006 → T007 → T007a → T007b), T008 → (T009 → T010) → (T011 → T012) → (T013 → T014) → T015 → T016 → T017.

## Parallel opportunities

T011-T012 (factory, Qt-free) and T013-T014 (workbench) are disjoint from the window and transport files [P] after T003.

## Implementation strategy

MVP is US1 (window, transports, journal). US2 and US3 join in the same part.

## Phase 7: Convergence

- [X] T018 Wire the save-tracker source into the compare dock's ComposerServicesProvider (src/gui/compare_dock.cpp:45) so its journal refuses paid intents while saving fails, per FR-003 (partial)
- [X] T019 Add a studio journal case: with saving planted to fail, a new paid intent through ComposerServices::journal is refused and nothing is sent, per FR-003 (partial)
- [X] T020 Add a Provider studio batch-send case in tests/gui/test_provider_studio.cpp: saving fails, batch send makes 0 provider calls; after recovery nothing is sent by itself, per FR-008 (partial)
- [X] T021 Add the turns-read-only-mid-run case in tests/gui/test_composer_session.cpp: the next send pauses and the reason names the read-only folder, per FR-009 (partial)

## Phase 9: Research recheck 2026-12-25

- [X] T026 Compose with Claude (FR-001): the check before every request of the job, the repair included, through the provider chain's last check (branch feat/mg-4707c-compose-save-check 1cb4f16658, joins after MG-4883); window case composeRepairHeldWhileSavingFails
- [X] T027 [P] FR-002/FR-008: asked again directly before the request leaves in src/gui/provider_studio.cpp (batch, real test call) and src/gui/api_verb_transport.cpp (after consent); window cases with saving failing while the consent or payload window is open (zero requests): TestProviderStudio::savingFailsDuringConsentSendsNothing; no folder: TestProviderStudio::noFolderRealCheckSendsNothing
- [X] T028 [P] FR-004: the Claude Code route's last look before the start (src/qt/cli_studio_route.cpp beforeStart) asks about saving; route case TestClaudeCliStudioRoute::noFolderHoldsTheStart (with ruling 369's folder check)
- [X] T029 FR-005: the start-event seam makes the append itself fail; the attempt is rewritten as refused (not sent); tests/core_standalone/factory_drills_check.cpp checks state refused and that the next run sends the cell
- [X] T030 FR-007/FR-009: a composer run whose folder turns read-only ends with the reason (src/gui/composer_session.cpp savingFailsCheck, code persistence.paused, not a waiting code); window case TestComposerSession::unwritableFolderEndsTheRun
- [ ] T031 Plants for T026-T030 (C:/GIT/MidiGenesis-tmp/spec-handover/mg-4707/plant-recheck.md), each red then green
- [X] T032 FR-010 (ruling 369): qt::paidRequestPause and the window's folder check; Claude doors use it; no folder question at Compose and no case of its own for the composer run (clarification of 2026-12-27: MG-4802 and MG-4749 give those answers a stored place)
- [X] T033 FR-007/FR-009: unwritable folder (ws.store.permission or read-only) ends the run, other failures wait with the truthful text; window case TestComposerSession::unwritableFolderEndsTheRun
- [X] T034 FR-005: no attempt recorded for an unsent cell; factory_drills: next run sends exactly 2

- Moved to MG-5295 (ruling 499, 2026-12-28), was T035: only an empty folder is taken (src/gui/mainwindow.cpp folderForPaidWork); window case TestProviderStudio::folderWithAnotherSongIsRefused; plant mg-4707/plant-t035-any-folder.patch

- [X] T036 FR-010 (ruling 488): a send of the new-song window goes without a song folder when the place for its answer can be written: `answerKeptBesideSongs` in src/qt/cli_studio_route.cpp (set by src/gui/cli_verb_transport.cpp), `answerPlaceProblem` in src/ai/api_verb_route.cpp (asked by src/gui/api_verb_transport.cpp before the consent); the three tests named in FR-010

- [X] T037 FR-009 with MG-4650 FR-017 (ruling 489): `pauseUnlessReadOnly` in include/midigenesis/qt/paid_work_gate.h, used by the AI connection (after the chain's own read-only refusal) and by Check status; the read-only cases of tests/gui/test_mg4650_song_limits.cpp, unchanged, are the check

- [X] T038 Outside reading of 2026-12-28 (S1, S2, S5): the refusals name ways that exist, the repair's end is one clean sentence, an unstored end forgets that a request had left, Claude Code's words name the folder; tests `commandsNamedInMessagesExist`, `wayOutOfNoFolderWorks`, `repairWaitsWhileSavingFails`, `unsavedCallRecordHoldsTheNextSend`

- [X] T039 The tests the outside reading missed: `cancelWhileTheRunWaitsForASave`, `savingFailsDuringTheApiConsent`, `savingFailsDuringTheBatchConsent`, `batchWithoutAFolderSendsNothing`, Audition in `unsavedPreviewIsNotOffered`
- [X] T040 [US3] FR-007, FR-009 (lead's question, 2026-12-28): a Resume in a read-only song, or while saving fails, is refused before any question;
  the person reads that the stored answers stay in the song and how to go on (`ComposerSessionService::resumeRun`). Test:
  `TestMg4765ResumeModel::resumeWaitsForASong` (two rows; afterwards the run goes on and no answer is asked for twice).
- [X] T041 Fourth outside reading of 2026-12-28 (W1, W2, R1): a Resume in a damaged song names the damage first; the read-only sentence also names closing
  the song in the other program; FR-010 says how a batch is reached. Test: `TestMg4783CrashSaysSent::resumeInADamagedSong`.

## Where the ticks come from (2026-12-28)

Logs in C:/GIT/MidiGenesis-tmp/slot4-next: `lw-named15-test.log` (853f22313b, 84 of 84), `lw-final14-test.log` (853f22313b, 13 of 13) and
`lw-areas12-test.log` (2a54df7c13, 614 of 615; the one red is `ux.inventory_drift`). T001: gate 12's run of c7e3200f22
(.autonomy/evidence/MG-1807/20261228T161514Z). The tests that the tasks name are in: `test_mg4051_compose_fallback_announced`, `test_verb_reply_kept`,
`test_provider_studio`, `test_batch_control`, `test_claude_cli_studio_route`, `test_ai_song_flow` (T008, T018, T019: `journalsRefuseWhileSavingFails`),
`test_workbench_workspace`, `test_journey_followups`, `core.workspace_intent_standalone`, `core.factory_run`, `core.factory_drills` (T012, T029, T034);
in the 13: `test_composer_session`, `test_api_verb_route` (T017), `test_mg4650_song_limits` (T037), `test_mg4765_resume_model` (T040),
`test_mg4783_crash_says_sent` (T041; seen red before the repair, `lw-red13-test.log`). T036's `test_verb_api_route_follows_limits` is in the areas.
T020's case is in `test_batch_control`. T017 covers the AI panel; Compose and the Provider studio have cases of their own.
Open: T004, T006, T007a, T007b and T011 (their tests are green, but no log shows the red run that they ask for; it comes with the plants of T015),
T015 and T031 (plants), T016 (gate).

## How to go on (2026-12-27)

MG-4688, MG-4704, MG-4707, MG-4708 (without the box) and MG-4871 are joined; built and run on 2026-12-28 (see above).

1. After MG-4365 and MG-4353: merge the tip, then configure and build in the slot.
2. First the five programs that were red on the old branch (spec-handover/tests-18.log): test_mg4735_one_count (crash), test_provider_studio with
   `budgetFailsClosedWithoutApproval`, test_composer_session, test_composer_resume_run, test_run_controls_stop_sends.
3. The crash is explained (2026-12-28): the linker map of that build puts its address in the test's own helper `recordOn`. The helper looked for the
   session service among the panel's children, but the main window owns it, so it used a null pointer. 1c3d036991 repaired the helper; the old
   branch didn't have that commit. The product had no part in it.
4. `goingOnAfterThePlanWaitsWhileSavingFails` must be seen red with the old way of asking (the window's check instead of the run's own document).
5. Compose asks no folder question (ruling 472). The condition for leaving out `folderWithAnotherSongIsRefused`:
   `answerNeverLandsInAnotherSong` in tests/gui/test_mg4802_paid_plan_kept.cpp is green. It is new and was never compiled. If it stays red, the refusal comes back.
6. MG-4708: the second write never sends or books again: `core.role_tool_loop_resume`, cases "4708 retry" (requests and records) and
   "4708 booked once" (one request, its 27 tokens and its cost once, for each of the three ways a record fails).
7. Older tests with a window without a song folder may need one (ruling 369).
8. The ledger's spec_path differs from the folder names of 4688, 4704, 4707, 4708, 4723 and 4871.
