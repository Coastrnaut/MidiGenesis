# Tasks: A resumed AI run asks before it goes on with another model (MG-4765)

**Input**: Design documents from `/specs/4765-mg-4765-resume-same-model/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/resume-question.md, quickstart.md

**Tests**: asked for. Each test names the plant that turns it red (quickstart.md). A task is ticked only from a build or test log.

## Phase 1: Setup

- [x] T001 Register `test_mg4765_resume_model` with one test per case, `backlog.mg_4765.*`, in tests/qt/CMakeLists.txt

## Phase 2: Foundational

- [x] T002 Add `model`, `provider` and `earlier_models` (list of `{model, provider}`) to the resume record: written with the record before the first request, read as "no model" when absent, kept by every later save, in src/gui/composer_session.cpp and src/gui/composer_session.h
- [x] T003 Add `ProviderAccess::model`; the consent request's model is the fallback, then `unreported`, in src/gui/composer_session.h and src/gui/composer_session.cpp

**Checkpoint**: every new run's record names its model.

## Phase 3: User Story 1 - Another model is chosen now (P1)

**Goal**: both models named, asked before anything is sent.

**Independent Test**: interrupt with A, choose B, Resume: a question with A and B, 0 requests.

- [x] T004 [US1] Tests `anotherModelIsAsked`, `sameNameOtherKind`, `windowThatCannotAsk` (plants 1 and 2): 0 requests at the question; No leaves the record's bytes and the song unchanged; Yes goes on with 0 repeated turns; the record names B and, as earlier, A; with B again no question; with A again a question; same name from the other kind of provider asks; without a prompter the run is not resumed and both names are said, in tests/gui/test_mg4765_resume_model.cpp
- [x] T005 [US1] Compare "Names are compared without the spaces around them, otherwise byte for byte" and ask through a new prompter in `resumeRun`, before the pay-again and lost-answer questions, in src/gui/composer_session.cpp and src/gui/composer_session.h
- [x] T006 [US1] The question box with the texts of contracts/resume-question.md, Cancel as default and Escape, in src/gui/composer_session.cpp

## Phase 4: User Story 2 - The same model goes on without a question (P1)

**Goal**: the ordinary case stays as it is.

**Independent Test**: interrupt with A, Resume with A: no question.

- [x] T007 [US2] Tests `sameModelIsNotAsked` (plant 6) and `flowNamesItsModel` (plant 3): a run of the Session tab and one of "Compose with AI", in tests/gui/test_mg4765_resume_model.cpp
- [x] T008 [US2] Hand the flow's model name to the run (`startFromPlanText`) in src/gui/ai_song_flow.cpp, src/gui/composer_session.h and src/gui/composer_session.cpp
- [x] T009 [US2] Test `localModelHasItsName` (plant 6) through the studio's window, with the real question's text and default button, in tests/gui/test_mg4765_resume_model.cpp
- [x] T010 [US2] Name the local and the Claude model in the session's provider supplier in src/gui/mainwindow.cpp

## Phase 5: User Story 3 - The model is not there, or the record is older (P2)

**Goal**: no silent offline run, no silent choice for an older record.

**Independent Test**: Resume without an AI: refused with the model's name. An older record: asked.

- [x] T011 [US3] Tests `noAiIsNotResumed` (plant 4), `consentRefused` (plant 7) and `olderRecordIsAsked` (plant 5), in tests/gui/test_mg4765_resume_model.cpp
- [x] T012 [US3] Refuse the resume of an AI run without an AI, before the record or the song changes, in src/gui/composer_session.cpp

## Phase 6: Polish

- [x] T013 [P] One sentence at "Resume interrupted run" in docs/guides/ai-composer.md
- [x] T014 Existing tests that resume a run with another or no provider answer the new question or keep the same names, in tests/gui/test_composer_resume_run.cpp, tests/gui/test_run_controls_stop_sends.cpp and tests/gui/test_mg4783_crash_says_sent.cpp
- [x] T015 Plants 1 to 7 outside the repository; each turns its test red (log), then green again without it
- [x] T016 Area tests of quickstart.md green; `.specify/feature.json` as on the base

## Phase 7: User Story 4 - A stored answer can't be used again (P1)

**Goal**: no answered role is asked and paid for again without the person's Yes.

**Independent Test**: interrupt a run, switch the tools of its roles off, Resume: a question names the roles, 0 requests.

- [x] T017 [US4] Tests `toolsSwitchedOffAsks`, `otherAbilitiesAsk` and `toolsOffKeepsAnswersAndPlan` with the real question (Cancel, Enter, Escape, "Ask again"; a window that can't ask), in tests/gui/test_mg4765_resume_model.cpp and tests/qt/CMakeLists.txt
- [x] T018 [P] [US4] Checks of the look (names the role, sends 0 requests, records 0 events), of No and Yes before a later generation, and of "Abandon" under a changed request, in tests/core_standalone/role_loop_resume_check.cpp
- [x] T019 [US4] `rolesAskedAgain` (the look) and `mayAskAgain` before a later generation is begun, in include/midigenesis/orchestration/durable_role_loops.h and src/orchestration/durable_role_loops.cpp
- [x] T020 [US4] The question with the texts of contracts/resume-question.md, after consent and before the record changes; the recorder also for a free model and with the tools off, in src/gui/composer_session.cpp and src/gui/composer_session.h

## Phase 8: User Story 5 - The model gives no answer (P1)

**Goal**: a resumed run is never finished offline in the place of its model.

**Independent Test**: resume while the provider says that the model doesn't exist: one request, the run stops and stays resumable.

- [x] T021 [US5] Tests `modelGoneKeepsTheRun`, `limitKeepsTheRun`, `noPriceIsNotResumed` and `decisionStoredAfterConsent`, in tests/gui/test_mg4765_resume_model.cpp and tests/qt/CMakeLists.txt
- [x] T022 [P] [US5] Checks that a refused request leaves the loop open, that a request without an answer waits for the person, and that a cut-off answer is an answer, in tests/core_standalone/role_loop_resume_check.cpp
- [x] T023 [US5] `noAnswerFromModel`, `refusedByProvider` and `priceRefusal` in include/midigenesis/ai/budget.h and src/ai/keys/budget.cpp; the price in the session's provider supplier in src/gui/mainwindow.cpp
- [x] T024 [US5] A resumed run stops at the first request without an answer, in include/midigenesis/orchestration/coordinator.h and src/orchestration/coordinator.cpp; the loop stays open, in src/workspace/durable_tool_loop.cpp
- [x] T025 [US5] The lines of contracts/resume-question.md for a stopped run and a usage limit; lost-answer decisions and the end of a stored pause stored after consent and the saved record (FR-014), in src/gui/composer_session.cpp

## Phase 8b: Every sent request counts (rulings 377 and 392)

- [x] T031 [US4] Checks for a lost and a refused request, for "Retry" without a second question, for the calls that are left and for none left, in tests/core_standalone/role_loop_resume_check.cpp (FR-013, FR-016)
- [x] T032 [US4] Count the sent requests of every generation, one limit over all of them, in src/workspace/durable_tool_loop.cpp, src/orchestration/durable_role_loops.cpp and src/orchestration/roles/role.cpp (FR-013, FR-016)
- [x] T033 [US4] Name roles without an answer apart, and say when no call is left, in src/gui/composer_session.cpp, with `lostRequestAsksToo` and `noCallsLeftIsNotResumed` in tests/gui/test_mg4765_resume_model.cpp (FR-013, FR-016)
- [x] T034 [US5] Cancel as default and for Escape in "Answer lost", in src/gui/composer_session.cpp, with the real box in `decisionStoredAfterConsent` in tests/gui/test_mg4765_resume_model.cpp (FR-017)

## Phase 8c: Settings back, the run's limit, a first part without an answer (ruling 412)

- [x] T035 [US4] Checks for settings A, B, A (B complete, its answer lost, Abandon, and A complete), in tests/core_standalone/role_loop_resume_check.cpp, and `goingBackToTheSettingsAsks` in tests/gui/test_mg4765_resume_model.cpp (FR-016, SC-007)
- [x] T036 [US4] Read all requests of a role before it sends; the question before the first new request, not before stored answers; list a lost answer of an earlier setting, in src/orchestration/durable_role_loops.cpp and src/workspace/durable_tool_loop.cpp (FR-016)
- [x] T037 [US5] Checks that stored answers are used with no calls and no output tokens left, and that a role that needs a request stops the run by name, in tests/core_standalone/role_loop_resume_check.cpp, and `runLimitStopsByName` and `noRunCallsLeftIsNotResumed` in tests/gui/test_mg4765_resume_model.cpp (FR-018)
- [x] T038 [US5] Hand the requests that the run still allows to the role's requests, ask a role as it was asked before, and record the "output limit of the role's first request" as `max_tokens`, in src/orchestration/coordinator.cpp, src/orchestration/roles/role.cpp, src/ai/provider/toolloop.cpp, src/orchestration/durable_role_loops.cpp and src/workspace/durable_tool_loop.cpp (FR-018)
- [x] T039 [US5] Checks for a first part without an answer (no answer in time, a server fault, stopped, refused by the provider) with Retry and Abandon, in tests/core_standalone/role_loop_resume_check.cpp, and `lostRequestAsksToo` with unchanged settings in tests/gui/test_mg4765_resume_model.cpp (FR-007)
- [x] T040 [US5] List such a request at Resume only, let the person's decision reopen its loop, and stop the run at the role, in src/workspace/durable_tool_loop.cpp, src/orchestration/durable_role_loops.cpp and src/orchestration/coordinator.cpp (FR-007)
- [x] T041 [US5] The lines and questions of contracts/resume-question.md that name the role, the calls that are left and a request without an answer, in src/gui/composer_session.cpp (FR-007, FR-018)
- [x] T042 [P] docs/guides/ai-composer.md: a resumed run uses stored answers with no calls left, and stops by name at a role that needs another request
- [x] T043 [US5] Checks with several roles and a limit of four (three answered and changed: one more request; one lost and three answered: none), and `fewerCallsThanRolesIsSaid`, in tests/core_standalone/role_loop_resume_check.cpp and tests/gui/test_mg4765_resume_model.cpp; then count the run's limit from the records before each new request, in src/orchestration/durable_role_loops.cpp, src/orchestration/coordinator.cpp and src/orchestration/roles/role.cpp (FR-016)
- [x] T044 [US5] "Answer lost" without Retry when the run has no calls left, and the lines for two Retries and for too many changes, with `lostAnswerWithoutCallsHasNoRetry`, in src/gui/composer_session.cpp and tests/gui/test_mg4765_resume_model.cpp (FR-017)
- [x] T045 [US4] Recognise a later request of a role whose own name holds "-g" (genre_specialist), with its check, in src/orchestration/durable_role_loops.cpp and tests/core_standalone/role_loop_resume_check.cpp (FR-016)

## Phase 9: The author of a change, and the guide

- [x] T026 Checks that a change of an earlier answer keeps its model, also for an answer stored without a name, and that a change of this part isn't given to the earlier one (FR-012), in tests/core_standalone/role_loop_resume_check.cpp
- [x] T027 `model` and `provider` ("the kind of provider, as in the resume record") with each stored answer, carried to the change and its approval, in src/workspace/durable_tool_loop.cpp, src/ai/provider/toolloop.cpp, src/orchestration/roles/role.cpp, src/orchestration/roles/role_tool_session.cpp and src/orchestration/coordinator.cpp
- [x] T028 [P] docs/guides/ai-composer.md: when a resumed run asks again, and that it stops at a usage limit and can be resumed
- [x] T029 The plants of C:/GIT/MidiGenesis-tmp/w-4783/plants-4765/README.txt: each turns its named test red (log), then green again without it
- [x] T030 Area tests of quickstart.md green with the new behaviour of a resumed run

## Dependencies

- Phase 8c after T025 and T033: T035, T037 and T039 can be written beside the code; T036 before T038, T038 and T040 before T041; T043 to T045 after T041.

- Phases 7 and 8 need US1 (T005) and US3 (T012). T019 before T020; T031 to T034 after T025; T023 before T024, T024 before T025. T026 and T027 need T024 only for their
  test's resumed run. T018 and T022 can be written beside the window tests.

- Phase 2 before all stories. US1 (T005) before US3 (T012), which uses the same place. US2 needs only Phase 2.
- T013 can run beside everything else. All tests share one file, so they are written one after another.

## Implementation Strategy

US1 first (the fault itself), then US2, so that the ordinary case asks nothing, then US3. They join together: US1 alone would ask at
every resume of a flow's run. US4 and US5 join with them: without US4 a Yes to another model could pay again for finished roles.

## Phase 10: Convergence

- [x] T046 Use the stored answer of a role's second review in a resumed run however few calls or tokens are left, ask for it as it was asked before, and send nothing beyond the role's limit, in src/orchestration/coordinator.cpp and src/orchestration/durable_role_loops.cpp, with the run ids df, dg and dh in tests/core_standalone/role_loop_resume_check.cpp, per FR-018, US5/AC7, SC-006 (contradicts)
- [x] T047 Name a second review that can't be asked for as made offline, with its reason, or stop when the run's own limit is used up, in src/orchestration/coordinator.cpp and contracts/resume-question.md per SC-006 (partial)
- [x] T048 Store several decisions about lost answers together or not at all, in src/workspace/durable_tool_loop.cpp and src/gui/composer_session.cpp, with run id di in tests/core_standalone/role_loop_resume_check.cpp, per FR-014 (partial)
- [x] T049 Take out the wrapper around the model of a resumed run and the second number of turns of a stored loop, so that the plants goes-on-offline and 412-stored-turns-cut-by-the-limit turn a test red, in src/orchestration/coordinator.cpp and src/orchestration/durable_role_loops.cpp per plan: a resumed run stops without an answer (unrequested)

## Phase 11: User Story 6 - The plan of another run waits

**Goal**: a run whose plan waits keeps its own connection. **Independent test**: `backlog.mg_4765.waiting_plan_keeps_its_connection`.

- [x] T050 [US6] `waitingPlanKeepsItsConnection`, red on the code before: a plan waits on one branch, an interrupted run is on the other; Resume with the consent refused, Resume cancelled at the question about asking again, a start with refused settings, another model chosen; then Approve and Reject, in tests/gui/test_mg4765_resume_model.cpp and tests/qt/CMakeLists.txt (FR-019, SC-008)
- [x] T051 [US6] Refuse Resume before anything else while a run waits, with the line of contracts/resume-question.md, in src/gui/composer_session.cpp (FR-019)
- [x] T052 [US6] Check the settings of a start before its connection is chosen, in src/gui/composer_session.cpp (FR-019)
- [x] T053 [US6] `cancelledPlanAllowsResume`: the way out that the refusal names, in tests/gui/test_mg4765_resume_model.cpp and tests/qt/CMakeLists.txt (US6/AC4)
- [x] T054 [P] [US6] docs/guides/ai-composer.md: Resume interrupted run waits until the plan of the other run is decided or that run is cancelled
- [x] T055 [US5] `runLimitStopsByName` reads the role's name in "Stopped at ROLE", in tests/gui/test_mg4765_resume_model.cpp (FR-018)
- [x] T056 The plants 4765-resume-over-a-waiting-plan, 4765-settings-refused-too-late, 4765-resume-refused-after-cancel and 4765-stopped-role-unnamed: each turns its test in quickstart.md red (log); the tests of quickstart.md are green without them
- [x] T057 [US6] Put the settings, the number and the model's names of the run before back when a start or Resume is refused, in src/gui/composer_session.cpp and src/gui/composer_session.h, with the record's check in `waitingPlanKeepsItsConnection` and `refusedResumeKeepsTheEndedRun` in tests/gui/test_mg4765_resume_model.cpp, and the plant 4765-refused-start-renames-the-run (FR-019)

T050 before T051 and T052; T053 and T057 after T051; T054 and T055 beside them; T056 last.

## Open points for a later id

- F8 of the outside reader was a real fault: a refused start or Resume dropped the connection of a run whose plan waited. Phase 11 repairs it; research R10 lists every place that drops one.
- A Resume that is refused late (consent, or Cancel at the question about asking again) while a run that has ended is still shown: (1) the line with the AI can name the wrong one until the next refresh;
  (2) the reasons of the ended run ("that answer is lost and may have been charged") are not said again at the next decision. The song's records keep them. Not checked by a test: the
  model that such a run's approved change names, and the origin in its record.
