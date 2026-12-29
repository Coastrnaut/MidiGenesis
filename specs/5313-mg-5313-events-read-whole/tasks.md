# Tasks: No paid request from records that can be read only in part

**Input**: Design documents from `/specs/5313-mg-5313-events-read-whole/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/, quickstart.md

**Tests**: asked for. Each test is committed before the code that it checks. Red sides are runs of whole old commits; no fault is planted.

A task is ticked only with a build or test log that is named beside it. T001 is ticked by the outside reader only.

## Phase 1: Setup

- [ ] T001 An outside reader has read the spec, the plan and `checklists/`; their open points are settled. **No code before this**
- [ ] T002 Merge MG-5309 (or the integration branch that holds it) into this branch; go through table 5 of `research.md` again with `eventsFor(` and `events(` in `src/` and add new readers
- [ ] T003 New file `tests/gui/test_mg5313_records_whole.cpp` with the helpers only: a made-up song with 60 entries, a middle page of one list damaged and put back, a stand-in provider that counts; register it in `tests/qt/CMakeLists.txt` as `backlog.mg_5313.*`

---

## Phase 2: Foundational (blocks every story)

- [ ] T004 Test `readerSaysWhole` in `tests/gui/test_mg5313_reader.cpp`, committed with T006 because it can't be built earlier: one row per list of `data-model.md`, whole and broken off; the first reason stays; the next read begins empty; test `reasonHoldsNoText` (FR-001, FR-011)
- [ ] T005 `StoreReader::whole()` without a default in `include/midigenesis/workspace/store.h`; always whole in `src/workspace/store.cpp`; passed on in `tests/core_standalone/damage_context_check.cpp` and `tests/core_standalone/workspace_durability_check.cpp`
- [ ] T006 One step function for the lists of `data-model.md` in `src/workspace_qt/sqlite_store.cpp`; it notes the first failed step; `read()` and `write()` begin empty; `whole()` gives `ws.store.part_read` as in `contracts/records-whole.md` (FR-001)

**Checkpoint**: nothing refuses yet; every existing test is green.

---

## Phase 3: User Story 1 - Resume and the next request of a run (P1)

**Goal**: a sent request can't look unsent.

**Independent test**: a run that was cut off after its request left; the list is damaged; Resume; the stand-in counts 0.

- [ ] T007 [US1] Tests in `tests/gui/test_mg5313_records_whole.cpp`: `resumeSendsNothing`, `runningRunSendsNothing` (rows: the run's status, the role's own records), `readableAgainGoesOn`, `nothingIsTriedByItself`, `wholeRecordsAsBefore`; each in which nothing had been started also compares the song file (FR-002, FR-005, FR-006, FR-007, FR-010)
- [ ] T008 [US1] Test `arrivedAnswerIsUsed` in the same file (FR-013)
- [ ] T009 [US1] `readLog`, `openLoops` and `recordedLoops` ask in `src/workspace/durable_tool_loop.cpp`; after an answer the last look at the status can't take the answer away (FR-002, FR-013)
- [ ] T010 [US1] `storedRunStatus` asks in `src/orchestration/run_send_gate.cpp` (FR-002, FR-003)
- [ ] T011 [US1] A role whose records break off tells the run in `src/orchestration/durable_role_loops.cpp` and `include/midigenesis/orchestration/durable_role_loops.h`; the run ends there with the sentence that is there in `src/gui/composer_session.cpp` (FR-002, FR-005)

---

## Phase 4: User Story 4 - The song stays usable (P1)

**Goal**: nobody is locked out.

**Independent test**: open, undo, edit, save and export the damaged song before and after.

- [ ] T012 [P] [US4] Tests `songStaysUsable` (rows: open, undo, edit and save, export) and `offlineRunGoesOn` in `tests/gui/test_mg5313_records_whole.cpp` (FR-008, FR-009)

---

## Phase 5: User Story 2 - A new run or a new plan (P1)

**Goal**: no second payment because an earlier request isn't seen.

**Independent test**: the same song; start a run, ask for a plan, approve it, start it.

- [ ] T013 [US2] Tests in `tests/gui/test_mg5313_records_whole.cpp`: `newRunSendsNothing`, `planSendsNothing`, `retryPlanSendsNothing`, `approvedPlanIsNotApprovedAgain`, `startedPlanIsNotStartedAgain`, `sentenceSongSendsNothing`, `cliNamesTheReason` (FR-002, FR-005)
- [ ] T014 [US2] `begin`, `retryRateLimited`, `adoptAndStart` and `resumeApproved` ask in `src/orchestration/llm_song_plan.cpp`; `resumeApproved` compares the number of tasks of its two reads; `history()` stays as it is (FR-002, FR-008)
- [ ] T015 [US2] `openSends` asks in `src/orchestration/chart_repair.cpp`; `openSongSends` in `src/orchestration/sentence_song.cpp` reads the versions through one reader and asks (FR-002)

---

## Phase 6: User Story 3 - Limits, pause, permissions and campaigns (P2)

**Goal**: the person's last word isn't missed.

**Independent test**: one list per kind of entry, its last entry behind the damaged page.

- [ ] T016 [US3] Tests in `tests/gui/test_mg5313_records_whole.cpp`: `pauseIsNotMissed`, `cancelIsNotMissed`, `limitIsNotMissed`, `campaignSendsNothing`, `variantIsNotSentAgain` (FR-002, FR-003)
- [ ] T017 [P] [US3] `PauseControl::pending` asks in `src/orchestration/pause_resume.cpp`, `SessionCanceller::record` in `src/orchestration/cancellation.cpp` (FR-003)
- [ ] T018 [P] [US3] `storedVersions` and the session's first mode ask in `src/orchestration/run_policy.cpp`; `usage`, `admit` and `checkTransition` in `src/orchestration/autonomy/autonomous_mode.cpp` (FR-003)
- [ ] T019 [P] [US3] `fold` asks in `src/orchestration/batch_campaign.cpp`, `load` and `list` in `src/orchestration/variants/variant_jobs.cpp` (FR-002)

---

## Phase 7: Words, evidence, end

- [ ] T020 The new sentence in `src/gui/ai_song_flow.cpp` and the paragraph with the known limit in `docs/guides/ai-composer.md`, on a commit of their own; both in `closeout/words-5313.md` for the owner; read with the wording list (FR-005, FR-012)
- [ ] T021 Build and run the tests of `quickstart.md` at the head, and once at the commit that holds all story tests and no code; note for each test whether it was red there (SC-001 to SC-006)
- [ ] T022 An outside reader compares the code with table 5 of `research.md` (FR-004) and does the converge
- [ ] T023 Generated lists on a last commit of their own

---

## Dependencies

- T001 before everything. T002 before T003.
- **Order of the commits**: the story tests (T003, T007, T008, T012, T013, T016) come first, all in one file that builds with the old code. One run there shows the red side of all of them. Then
  T004 to T006, then the code of each story. Phase 2 before the code of each story.
- US1 and US2 share `recordedLoops` (T009), so US2 comes after US1. US3 and US4 need phase 2 only.
- All tests are in one file, so the test tasks aren't parallel with each other. T017, T018 and T019 are.

## Implementation strategy

US1 and US4 together are the smallest useful part: the only known way to a second payment without a question is closed, and nobody is locked out. US2 and US3 follow in the
same join. Every commit builds.
