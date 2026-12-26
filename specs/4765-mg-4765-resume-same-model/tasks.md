# Tasks: A resumed AI run asks before it goes on with another model (MG-4765)

**Input**: Design documents from `/specs/4765-mg-4765-resume-same-model/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/resume-question.md, quickstart.md

**Tests**: asked for. Each test names the plant that turns it red (quickstart.md). A task is ticked only from a build or test log.

## Phase 1: Setup

- [ ] T001 Register `test_mg4765_resume_model` with one test per case, `backlog.mg_4765.*`, in tests/qt/CMakeLists.txt

## Phase 2: Foundational

- [ ] T002 Add `model`, `provider` and `earlier_models` (list of `{model, provider}`) to the resume record: written with the record before the first request, read as "no model" when absent, kept by every later save, in src/gui/composer_session.cpp and src/gui/composer_session.h
- [ ] T003 Add `ProviderAccess::model`; the consent request's model is the fallback, then `unreported`, in src/gui/composer_session.h and src/gui/composer_session.cpp

**Checkpoint**: every new run's record names its model.

## Phase 3: User Story 1 - Another model is chosen now (P1)

**Goal**: both models named, asked before anything is sent.

**Independent Test**: interrupt with A, choose B, Resume: a question with A and B, 0 requests.

- [ ] T004 [US1] Tests `anotherModelIsAsked`, `sameNameOtherKind`, `windowThatCannotAsk` (plants 1 and 2): 0 requests at the question; No leaves the record's bytes and the song unchanged; Yes goes on with 0 repeated turns; the record names B and, as earlier, A; with B again no question; with A again a question; same name from the other kind of provider asks; without a prompter the run is not resumed and both names are said, in tests/gui/test_mg4765_resume_model.cpp
- [ ] T005 [US1] Compare "Names are compared without the spaces around them, otherwise byte for byte" and ask through a new prompter in `resumeRun`, before the pay-again and lost-answer questions, in src/gui/composer_session.cpp and src/gui/composer_session.h
- [ ] T006 [US1] The question box with the texts of contracts/resume-question.md, Cancel as default and Escape, in src/gui/composer_session.cpp

## Phase 4: User Story 2 - The same model goes on without a question (P1)

**Goal**: the ordinary case stays as it is.

**Independent Test**: interrupt with A, Resume with A: no question.

- [ ] T007 [US2] Tests `sameModelIsNotAsked` (plant 6) and `flowNamesItsModel` (plant 3): a run of the Session tab and one of "Compose with AI", in tests/gui/test_mg4765_resume_model.cpp
- [ ] T008 [US2] Hand the flow's model name to the run (`startFromPlanText`) in src/gui/ai_song_flow.cpp, src/gui/composer_session.h and src/gui/composer_session.cpp
- [ ] T009 [US2] Test `localModelHasItsName` (plant 6) through the studio's window, with the real question's text and default button, in tests/gui/test_mg4765_resume_model.cpp
- [ ] T010 [US2] Name the local and the Claude model in the session's provider supplier in src/gui/mainwindow.cpp

## Phase 5: User Story 3 - The model is not there, or the record is older (P2)

**Goal**: no silent offline run, no silent choice for an older record.

**Independent Test**: Resume without an AI: refused with the model's name. An older record: asked.

- [ ] T011 [US3] Tests `noAiIsNotResumed` (plant 4), `consentRefused` (plant 7) and `olderRecordIsAsked` (plant 5), in tests/gui/test_mg4765_resume_model.cpp
- [ ] T012 [US3] Refuse the resume of an AI run without an AI, before the record or the song changes, in src/gui/composer_session.cpp

## Phase 6: Polish

- [ ] T013 [P] One sentence at "Resume interrupted run" in docs/guides/ai-composer.md
- [ ] T014 Existing tests that resume a run with another or no provider answer the new question or keep the same names, in tests/gui/test_composer_resume_run.cpp, tests/gui/test_run_controls_stop_sends.cpp and tests/gui/test_mg4783_crash_says_sent.cpp
- [ ] T015 Plants 1 to 7 outside the repository; each turns its test red (log), then green again without it
- [ ] T016 Area tests of quickstart.md green; `.specify/feature.json` as on the base

## Dependencies

- Phase 2 before all stories. US1 (T005) before US3 (T012), which uses the same place. US2 needs only Phase 2.
- T013 can run beside everything else. All tests share one file, so they are written one after another.

## Implementation Strategy

US1 first (the fault itself), then US2, so that the ordinary case asks nothing, then US3. They join together: US1 alone would ask at
every resume of a flow's run.
