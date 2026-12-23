# Tasks: A composer run without tools keeps each paid proposal as it arrives (MG-4103)

**Input**: specs/4103-mg-4103-composer-run-keeps-each-proposal/ (spec, plan, research, data-model, contracts, quickstart)
**Tests**: requested (FR-008, a planted fault). Tests before code.
**Branch**: fix/mg-4103-composer-keeps-each (from main), slot 7.

## Phase 1: Setup

- [X] T001 Read how the end of the run turns a proposal into a candidate score (composer_session.cpp persist ->
  state_->pendingResult after Coordinator::review/stageKept) and record in research.md R3 how one collected proposal is
  applied to the run's base without staging it (or staged in a scratch copy of the session state)
- [X] T002 Read the MG-611 resume record (composer_session.cpp saveResumeRecord, resumeInfo, restoreFromWorkspace) and
  record in research.md R4 whether it can mark an interrupted tools-off run without offering Resume, or a new draft key

## Phase 2: Foundational

- [X] T003 Add the answer hook to CoordinatorConfig in include/midigenesis/orchestration/coordinator.h
  (`std::function<Status(const std::string& role, const std::vector<SessionProposal>& answer)>`, empty = none) and call
  it in src/orchestration/coordinator.cpp right after `collect` of a tools-off role with proposals; an error sets the
  run's error and ends it as failed before the next role
  (done as `SessionConfig::keepAnswer`, the config type's real name; it also receives the run's base snapshot, which the
  scratch scoring of research R6 needs, and returns the reason as `std::optional<std::string>`; error code orch.coord.keep)
- [X] T004 [P] Core check tests/core_standalone/mg4103_answer_hook_check.cpp (scripted provider good, good, failure; the
  hook sees two answers before the third send; a hook error after the first answer stops before the second send);
  register it in tests/orchestration (or the matching CMakeLists) as backlog.mg4103.ac03_hook_core with a sorted row in
  tests/governance/gate_core_step/core-step-dropped-tests.tsv
  (registered in tests/task_runs.cmake beside the MG-2975 coordinator check; also a planted record without the hook,
  which the judge must reject)

## Phase 3: User Story 1 - kept when a later role fails (P1)

**Independent test**: `backlog.mg4103.ac01_kept_as_they_arrive`.

- [X] T005 [US1] Studio test slot `keptAsTheyArrive` in tests/gui/test_mg4103_composer_keeps_each.cpp: composer session
  on a new song folder, tools off, MOCK provider behind the real chain answering good, good, failure; at the third request
  the folder holds 2 candidates; after the run 2 proposals are listed for approval, the song is unchanged, and the run's
  record counts 3 requests and names the failure
  (written with the count the song gives: every proposal answered before the third request; the run is not ended by the
  failure, so the later roles may still send)
- [X] T006 [US1] Implement the hook in src/gui/composer_session.cpp (functions of their own): hand the answer to the GUI
  thread and wait (ending early with an error when the session closes); there, score each proposal in a scratch
  composition state from the run's base and save it as a candidate (stem "session/<proposal id>", the end-of-run reason
  and author reference) into saved_; waitForRun processes events while it waits (research R6)
- [X] T007 [US1] At the end of the run, reuse the candidate stored during the run for the same proposal (persist's
  saved_ map) so each proposal is stored once
  (and analysis U1: a proposal stored during the run that the review does not keep is recorded withdrawn, with the
  review's reason in its summary)

## Phase 4: User Story 2 - reopening after a crash (P1)

**Independent test**: `backlog.mg4103.ac02_reopen_after_crash`.

- [X] T008 [US2] Slot `reopenAfterCrash`: the MOCK blocks at the third request, the window and session are torn down
  without the normal end (crash stand-in), a new window on the same folder lists 2 candidates for approval, its status
  says the run was interrupted and nothing was sent again, and the MOCK receives 0 further requests
- [X] T009 [US2] After each stored answer write the session record (status running, stored proposals staged with their
  candidates); on restoring a record that was running, the status says the run was interrupted and nothing was sent
  again (src/gui/composer_session.cpp, per research R6; no new stored item)

## Phase 5: User Story 3 - storing fails (P2)

**Independent test**: `backlog.mg4103.ac03_storing_fails`.

- [X] T010 [US3] Slot `storingFails`: a song folder that refuses the second candidate write; 2 requests sent in total, 1
  candidate kept, the run ends as failed and the status names the storage reason
  (the refusal: another program holds the song file's write lock after the first answer, ws.store.busy)
- [X] T011 [US3] Return the save error from the hook (T006) so the coordinator stops (T003); name it in the status

## Phase 6: Polish

- [X] T012 Register the three slots in tests/qt/CMakeLists.txt (RESOURCE_LOCK qt-offscreen, TIMEOUT 300, offscreen env)
- [X] T013 Plant patch `slot7-plant-4103.patch` (scratch, `MG_PLANT_MG4103`: the hook stores nothing)
- [X] T014 Build, run `^backlog\.mg4103\.` and the neighbours (test_composer_session, the MG-611 durable loop tests,
  core.orchestration coordinator tests); apply the plant, confirm ac01 and ac02 fail, revert

## Dependencies

T001, T002 before T006/T009; T003 before T006; tests (T004, T005, T008, T010) before their code; T012 with the tests; T014 last.

## Parallel opportunities

T004 beside T005 (different files); T013 beside T012.

## Implementation strategy

MVP: US1 (T001, T003, T005-T007). Then US2 (reopen), US3 (storing failure).

## Phase 7: Convergence

- [X] T015 In buildRecord, write "withdrawn" only for a stored proposal whose status is not_staged or withdrawn; an applied or rejected proposal keeps its own status (src/gui/composer_session.cpp) per FR-007 (contradicts)
- [X] T016 Keep the proposals stored during the run after it ends: buildRecord and proposalRows list every runKept_ proposal the coordinator does not list (after Cancel, a storing failure, or a panel closed during the run), approvable and rejectable through the stored candidate, as a restored proposal is (src/gui/composer_session.cpp) per FR-002, SC-003 (partial)
- [X] T017 When the song was edited during the run, store the answer's candidates on the version the run was made from (taken when the run starts); when the branch changed, end the run before the next request with a reason that says so; count the proposals really stored and log that count, naming those not stored (src/gui/composer_session.cpp, src/orchestration/coordinator.cpp) per FR-001, FR-006 (partial)
- [X] T018 List each proposal id once in the record: a runKept_ proposal the coordinator already lists is not added again (a session from a brief, second part) (src/gui/composer_session.cpp) per FR-002 (partial)
- [X] T019 Studio tests on the person's way that fail on 4c0a0b809f (tests/gui/test_mg4103_composer_keeps_each.cpp): decisionsKeepTheirStatus (reject one and approve another, then read the record: rejected and applied, tools off and offline), cancelKeepsStored (cancel at the third request: the stored proposals are listed, approvable, in the record and again after a later save, and one is approved), editDuringRun (an edit while the first request is in flight: the answer is stored on the run's version, its approval is refused as stale), branchChangeStops (a branch change while a request is in flight: the run stops before the next request with the reason), briefPlanOnce (a session from a brief: during its second part the plan is listed once); storingFails also checks the list on screen and after a later save; register them (tests/qt/CMakeLists.txt) per FR-008, SC-004 (partial)
- [X] T020 Build, run `^backlog\.mg4103\.` and the neighbours (test_composer_session, test_composer_session_ext, the coordinator tests); apply a plant for each of T015-T018, confirm the matching test fails, revert per SC-004 (partial)

## Phase 8: Convergence

- [ ] T021 When an answer cannot be stored, or the branch changed during the run, review the queued proposals before the run ends as failed, so that answer is listed for approval; after the run's save, the status says how many listed proposals are not saved yet and that the next save tries again (src/orchestration/coordinator.cpp at the keepAnswer call, src/gui/composer_session.cpp after persist at the run's end) per FR-006, US3/AC1 (contradicts)
- [ ] T022 Tests that fail without T021: storingFails asserts the second answer is listed and, once the song file takes writes again, stored with a candidate; branchChangeStops asserts the answer in flight is listed; mg4103_answer_hook_check expects the refused answer's proposals waiting instead of 0; a planted fault (no review before the failed end) turns them red (tests/gui/test_mg4103_composer_keeps_each.cpp, tests/core_standalone/mg4103_answer_hook_check.cpp) per SC-003, FR-006 (partial)
- [ ] T023 keptAsTheyArrive asserts the session's record of requests (the coordinator's usage provider calls) equals the requests the stand-in received, the failed one included per FR-003 (partial)
- [ ] T024 reopenAfterCrash asserts the status says nothing was sent again, not only "interrupted" per FR-005 (partial)
- [ ] T025 Correct spec.md and contracts/composer-answers.md: Clarification 1 (a new run lists only its own answers; earlier stored answers stay in the song as draft versions), the answer that could not be stored (listed, saved by the next save that succeeds), the edge cases of an edit and of a branch change during the run, and FR-008's wording (the composer session service on a studio document offscreen, the scripted stand-in passed to the session) per Clarification 1, FR-008 (contradicts)
- [ ] T026 Correct plan.md steps 2 and 4 and its last table: the answer is handed to the window's thread and stored there while the run waits; no run marker is written (the session record says "running") per plan (contradicts)
- [ ] T027 Correct docs/guides/ai-composer.md:60: with tools off and a provider, each answer's proposals are stored in the song as they arrive per FR-001 (contradicts)
- [ ] T028 Build, run `^backlog\.mg4103\.`, test_composer_session(_ext), the orchestration, role and tool-loop neighbours with full logs in C:/GIT/MidiGenesis-tmp/spec6-logs/slot7/; apply the T022 plant, confirm its tests fail, revert per SC-004 (partial)
