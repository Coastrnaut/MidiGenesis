# Tasks: No paid request from records that can be read only in part

**Input**: Design documents from `/specs/5313-mg-5313-events-read-whole/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/, quickstart.md

**Tests**: asked for. Each test is committed before the code that it checks. Red sides are runs of whole old commits; no fault is planted.

A task is ticked only with a build or test log that is named beside it. T001 is ticked from the outside reader's report only.

Sources of the ticks, set by hand on 2026-12-29: **R0** = closeout/converge-5313-spec.md, "Last look, at dd130d6fb5"; **R** = closeout/converge-5313-code.md, part 5, the outside reader's report on 823b1d30d3;
**log G** = slot4-next/g15-g5313d-test.log (the head, green); **log O** = slot4-next/g15-r5313e-test.log (the old code).

## Phase 1: Setup

- [x] T001 (R0) An outside reader has read the spec, the plan and `checklists/`; their open points are settled. **No code before this**
- [x] T002 (R, by reading; no log can show it) Merge MG-5309 (or the integration branch that holds it) into this branch; go through table 5 of `research.md` again with `eventsFor(`, `events(`, `sessions(`, `tasks(`, `attemptsForSession(` and `branches(` in `src/` and add new readers
- [x] T003 (R; log G) New file `tests/gui/test_mg5313_records_whole.cpp` with the helpers only: a made-up song with 60 entries, a middle page of one list damaged and put back, a stand-in provider that counts; register it in `tests/qt/CMakeLists.txt` as `backlog.mg_5313.*`

---

## Phase 2: Foundational (blocks every story)

- [x] T004 (R; log G) Test `readerSaysWhole` in `tests/gui/test_mg5313_reader.cpp`, committed with T006 because it can't be built earlier: one row per list of `data-model.md`, whole and broken off; the first reason stays; the next read begins empty; test `reasonHoldsNoText` (FR-001, FR-011)
- [x] T005 (R; log G) `StoreReader::whole()` without a default in `include/midigenesis/workspace/store.h`; always whole in `src/workspace/store.cpp`; passed on in `tests/core_standalone/damage_context_check.cpp` and `tests/core_standalone/workspace_durability_check.cpp`
- [x] T006 (R; log G) One step function for the lists of `data-model.md` in `src/workspace_qt/sqlite_store.cpp`; it notes the first failed step; `read()` and `write()` begin empty; `whole()` gives `ws.store.part_read` as in `contracts/records-whole.md` (FR-001)

**Checkpoint**: nothing refuses yet; every existing test is green.

---

## Phase 3: User Story 1 - Resume and the next request of a run (P1)

**Goal**: a sent request can't look unsent.

**Independent test**: a run that was cut off after its request left; the list is damaged; Resume; the stand-in counts 0.

- [x] T007 [US1] (R; log G, red in log O except `wholeRecordsAsBefore`) Tests in `tests/gui/test_mg5313_records_whole.cpp`: `resumeSendsNothing`, `runningRunSendsNothing` (rows: the run's status, the role's own records), `readableAgainGoesOn`, `nothingIsTriedByItself`, `wholeRecordsAsBefore`, `freeModelSendsNothing`; each in which nothing had been started also compares the song's requests, plan attempts, sessions and run entries (FR-002, FR-005, FR-006, FR-007, FR-010)
- [x] T008 [US1] (R; log G, red in log O) Test `arrivedAnswerIsUsed` in the same file (FR-013)
- [x] T009 [US1] (R; log G) `readLog`, `openLoops` and `recordedLoops` ask in `src/workspace/durable_tool_loop.cpp`; after an answer the last look at the status can't take the answer away (FR-002, FR-013)
- [x] T010 [US1] (R; log G) `storedRunStatus` asks in `src/orchestration/run_send_gate.cpp`, after a cancel or pause that it found; in `src/gui/composer_session.cpp` the gate and Resume of a run without a model take that error as "go on". The gate looks at the run's provider at the moment of asking and still asks its other questions; a saved record without `use_provider` counts as "with a model" for this rule only (FR-002, FR-003, FR-009)
- [x] T011 [US1] (R; log G) In `src/orchestration/durable_role_loops.cpp` and `include/midigenesis/orchestration/durable_role_loops.h`: `sessionRoleTask`, `ensureRoleTasks` and `answerSession` ask; "no place" and "can't be told" are two answers, and with the second nothing is sent for any model; each failed load means "can't be told", with `ws.store.part_read` as the reason when the reader wasn't whole; a role whose records break off tells the run. In `src/gui/composer_session.cpp` the run ends there with the sentence that is there, and the start with a free model looks through the earlier records (FR-002, FR-005)

---

## Phase 4: User Story 4 - The song stays usable (P1)

**Goal**: nobody is locked out.

**Independent test**: open, undo, edit, save and export the damaged song, stop a run in it and generate offline, before and after.

- [x] T012 [US4] (R; log G, green in log O too) Tests `songStaysUsable`, `offlineRunGoesOn` and `aStopIsNeverRefused` (with `viewsStayUsable`, `aSendCanBeClosed` and `offlineWorkGoesOn` for the other rows) in the test files below, with the rows of the plan's table (FR-008, FR-009, FR-014). They are green on the old code and must stay green with each later commit

---

## Phase 5: User Story 2 - A new run or a new plan (P1)

**Goal**: no second payment because an earlier request isn't seen.

**Independent test**: the same song; start a run, ask for a plan, approve it, start it.

- [x] T013 [US2] (R; log G, red in log O except `looksBeforeItAsks`) Tests in `tests/gui/test_mg5313_plans.cpp` (`newRunSendsNothing` in `test_mg5313_records_whole.cpp`): `newRunSendsNothing`, `planSendsNothing`, `retryPlanSendsNothing`, `approvedPlanIsNotApprovedAgain`, `startedPlanIsNotStartedAgain`, `sentenceSongSendsNothing`, `startButtonNamesTheReason`, `looksBeforeItAsks`, `repairLineNamesTheReason`, `cliNamesTheReason` (FR-002, FR-005)
- [x] T014 [US2] (R; log G) In `src/orchestration/llm_song_plan.cpp`: `begin` and `retryRateLimited` ask; `adoptAndStart` and `resumeApproved` ask when their new argument says that the generation will ask a model; `resumeApproved` reads through one reader and returns "has run" before the new error; `history()` stays as it is. The callers `src/gui/ai_song_flow.cpp` and `src/cli/studio/studio_song.cpp` give the argument, by the plan's one definition; Approve and Start keep the plan's order and hand the connection to `startRun`; the refresh uses the quiet look, a second source of the flow that `src/gui/studio_shell.cpp` fills from `peek` in `src/gui/ai_connection.cpp`; `planRunTrace` in `src/composer/ai_song_flow.cpp` answers "not clear" (FR-002, FR-008, FR-009)
- [x] T015 [US2] (R; log G) `repairChart` asks in `src/orchestration/chart_repair.cpp`; `startRun` and the check before each step in `src/orchestration/sentence_song.cpp`, which read the versions through one reader; the "Close" button and the closing don't (FR-002, FR-014)

---

## Phase 6: User Story 3 - Limits, pause, permissions and campaigns (P2)

**Goal**: the person's last word isn't missed.

**Independent test**: one list per kind of entry, its last entry behind the damaged page.

- [x] T016 [US3] (R; log G, red in log O except `retryIsNotSentTwice` and one row of `limitIsNotMissed`) Tests in `tests/gui/test_mg5313_rules.cpp` (`pausedRunStaysPaused`, the run paused in this window, in `test_mg5313_plans.cpp`): `pauseIsNotMissed`, `cancelIsNotMissed`, `limitIsNotMissed`, `permissionHoldsTheChange`, `campaignSendsNothing`, `variantIsNotSentAgain`, `retryIsNotSentTwice`, `runControlsNameTheReason`, `refusedRulesStay` (FR-002, FR-003, FR-005)
- [x] T017 [P] [US3] (R; log G) Only the side that goes on asks: `resume`, `admit`, `admitTask` and `checkTransition` in `src/orchestration/pause_resume.cpp`, `resume` in `src/orchestration/session_controls.cpp`, `admit` in `src/orchestration/cancellation.cpp`. `SessionControls::resume` gets the argument "does the run use a model?", and its callers give it: `src/gui/session_controls_bar.cpp` (:242 asks the run that is going on, :383 the saved record, otherwise "with a model") and `src/gui/composer_session.cpp` (:987, the record that is resumed); pause, settle, cancel, save and close and the views stay as they are (FR-003, FR-009, FR-014)
- [x] T018 [P] [US3] (R; log G) `apply` asks before its first write and `stage` holds the change in `src/orchestration/run_policy.cpp`; `admit` and `checkTransition` ask and `stage` holds the change, before it asks whether the session was started, in `src/orchestration/autonomy/autonomous_mode.cpp`; the cause `records_unread` in `src/orchestration/collaborative_mode.cpp` and `src/orchestration/approval_inbox.cpp`; `usage`, `status`, `current` and `history` stay as they are. After T017, the start of an autonomous run in `src/orchestration/session_controls.cpp` asks (FR-003, FR-008)
- [x] T019 [P] [US3] (R; log G) Before something that asks a model: `run` asks in `src/orchestration/batch_campaign.cpp` and releases no reservation while the list isn't whole, `next` in `src/orchestration/variants/variant_jobs.cpp`, `recordIntent` and a retry with a limit in `src/workspace/request_journal.cpp`, `successorOf` in `src/workspace/retry_policy.cpp` (FR-002, FR-003, FR-009)

---

## Phase 7: Words, evidence, end

- [x] T020 (R; log G, the guide by reading; the words still wait for the owner's yes) The new sentences in `src/gui/ai_song_flow.cpp` (a plan; the reason in place of "Start generation"), `src/gui/brief_editor.cpp` (the "Repair" line), `src/gui/session_controls_bar.cpp` (Resume and Start in the run controls), `src/gui/run_policy_panel.cpp` (refused rules) and `src/orchestration/approval_inbox.cpp` (the cause), the endings in `src/orchestration/sentence_song.cpp` and `src/cli/studio/studio_song.cpp`, and the paragraph with the cancel that couldn't be saved and the known limit in `docs/guides/ai-composer.md`, on a commit of their own; all in `closeout/words-5313.md` for the owner; read with the wording list (FR-005, FR-012)
- [x] T021 (R; logs G and O) Build and run the tests of `quickstart.md` at the head, and once at the commit that holds all story tests and no code; note for each test whether it was red there (SC-001 to SC-007)
- [x] T022 (R is that reading) An outside reader compares the code with table 5 of `research.md` (FR-004) and does the converge
- [X] T023 (2026-12-30: the lists on main hold the feature, 43 rows in tests/test-audit.tsv; governance.interface_index and test_audit Passed in gate MG-1807 run 20261230T071838Z at 28eb1d3d34, test-product.log) Generated lists on a last commit of their own

---

## Dependencies

- T001 before everything. T002 before T003.
- **Order of the commits**: the story tests (T003, T007, T008, T012, T013, T016) come first, in three files that build with the old code (`test_mg5313_records_whole.cpp`, `test_mg5313_rules.cpp`, `test_mg5313_plans.cpp`, with the shared helper `mg5313_records.h`). One run there shows the red side of all of them. Then
  T004 to T006, then the code of each story. Phase 2 before the code of each story.
- T011, T014 and T017 change a function that existing tests call. Those tests change in the same commit, only for the new argument or answer (plan, "Existing tests").
- T010 and T017 both change `src/gui/composer_session.cpp`; T017 comes after T010.
- US1 and US2 share `recordedLoops` (T009), so US2 comes after US1. US3 and US4 need phase 2 only.
- The tests share three files and one helper, so the test tasks aren't parallel with each other. T017, T018 and T019 are, except for the start of an autonomous run in T018, which shares a file with T017.

## Implementation strategy

US1 and US4 together are the smallest useful part: the only known way to a second payment without a question is closed, and nobody is locked out. US2 and US3 follow in the
same join. Every commit builds.

## Evidence

The logs are in `MidiGenesis-tmp/slot4-next/`. Stand-ins only; nothing was sent to a model.

**T002**: MG-5309 is in this branch since merge 84d5b1a8c4. Its new readers (`providerAttempts` and `eventsFor` in `src/gui/compose_record.cpp`) have their own check (`requestsReadInPartMakeNoRoom`, MG-5309 FR-020), so table 5 needs no new line.

**T021, green**: commit 00b3052b41, 298 of 298 (`g15-g5313d-test.log`), 36 of them of this feature. The others are the tests of MG-5309, 4749, 4765, 4783, 4871, 4735 and of the areas that this feature touches.

**T021, on the old code**: the corrected tests on the whole old commit 171719045a (branch `test/mg-5313-red`, 456065ae6e; `g15-r5313e-test.log`). 24 of 34 are red there. No fault was planted.

| Test | On the old code |
|---|---|
| `resumeSendsNothing`, `nothingIsTriedByItself`, `newRunSendsNothing` | red: 7 requests reached the stand-in, 0 expected |
| `runningRunSendsNothing` (both rows) | red: 7 requests, 1 expected |
| `freeModelSendsNothing` | red: 9 requests, 1 and 0 expected |
| `planSendsNothing`, `retryPlanSendsNothing` | red: 2 requests for 1, 3 for 2 |
| `startedPlanIsNotStartedAgain`, `pausedRunStaysPaused` | red: 7 requests, 1 expected |
| `sentenceSongSendsNothing` (both rows), `repairLineNamesTheReason` (the request that corrects the chart) | red: 1 request for 0, 2 for 1, 2 for 1 |
| `campaignSendsNothing` (both rows) | red: 5685 requests, 1 and 0 expected |
| `cliNamesTheReason` | red: 2 booked requests, 1 expected |
| `arrivedAnswerIsUsed` | red: 7 answered requests, 1 expected |
| `variantIsNotSentAgain`, `readableAgainGoesOn`, `pauseIsNotMissed`, `cancelIsNotMissed`, `limitIsNotMissed` (autonomous mode, rules of the run), `runControlsNameTheReason`, `refusedRulesStay` | red: the old code says yes |
| `permissionHoldsTheChange` (both rows) | red: the change is taken in, not held |
| `startButtonNamesTheReason`, `approvedPlanIsNotApprovedAgain` | red: the button is offered; the reason isn't named |
| `retryIsNotSentTwice`, `limitIsNotMissed` (the request journal) | **green**: the old code refuses both already, for another reason. The plan expected red. They only guard what was there; no second request was shown for them |
| `songStaysUsable`, `offlineRunGoesOn`, `offlineWorkGoesOn`, `aStopIsNeverRefused`, `aSendCanBeClosed`, `viewsStayUsable`, `looksBeforeItAsks`, `ownConnectionIsNotAsked`, `wholeRecordsAsBefore` | green, as planned: they guard against going too far |
| `readerSaysWhole`, `reasonHoldsNoText` | can't be built there: the function is new |

The run at f8b85019b2 before (`g15-g5313b-test.log`) had 14 red tests of this feature. One was a fault in the code: `SessionCanceller::admit` named a session that doesn't fit together in place of the records (b481978378). The others were faults of the tests: an open song kept the damaged page in its memory after it was put back, the last words of a run were read too early, and two rows expected an offline approval that the old code can't store either (plan, FR-009).

**Product run** at bc56393c7c, together with MG-5309 (`g15-p5313-test.log`): 7 of 5506 red; the whole list, and the 22 tests that only the gate runs, stand in MG-5309's T029.
Of this feature: `test_role_tool_option` and its `backlog.cap_0217` copy. The test wrote a session record by hand (policy `{}`) that can't be loaded, and from such a session no request
leaves now (T011). The test gets a whole session; no code changed. Green at 9b9ed15462 (`g15-p5313b-test.log`).

**Known limit**: a song that is damaged already when it is opened is opened read-only, as before this feature.

**Open**: the owner's yes to the words of T020.
