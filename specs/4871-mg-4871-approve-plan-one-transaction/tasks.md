# Tasks: Approving a paid AI plan is one step (MG-4871)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/approve-plan.md, quickstart.md
**Tests**: requested (research sweep AC-3: a planted failure at each step, then approve again). Tests come first in
each story.

## Phase 1: Setup

- [ ] T001 Write the plant note in C:/GIT/MidiGenesis-tmp/spec-handover/mg-4871/plant.md: restore separate commits for save and create inside adoptAndStart (src/orchestration/llm_song_plan.cpp), so that T004 goes red.

## Phase 2: Foundational (in-transaction forms)

- [ ] T002 Add `SessionService::createIn(ws::StoreTransaction&, const DurableSessionConfig&, const TaskGraph&, const TaskActor&)` in include/midigenesis/orchestration/session_service.h and src/orchestration/session_service.cpp; `create` = write + createIn + commit + load, with behaviour unchanged.
- [ ] T003 Add `PlanEditor::saveIn` and `PlanEditor::recordStartIn` (include/midigenesis/orchestration/plan_editing.h, src/orchestration/plan_editing.cpp), plus a `decidePlanIn` form of decidePlanFor (src/orchestration/guided_mode.cpp, include/midigenesis/orchestration/guided_mode.h). save, start and decidePlan keep their behaviour through them.

## Phase 3: User Story 1 - all of it or none of it (P1) MVP

**Independent test**: a failed commit at each index stores nothing; approving again gives one plan and one session; zero provider requests.

- [ ] T004 [US1] Test (built as the MG-4871 block of tests/core_standalone/llm_song_plan_check.cpp). For k = 0..5, with failCommitAfterForTest(k) on the MemoryWorkspaceStore: the approval either succeeds with one commit, or fails storing no plan, session, link or decision. Then approving again gives exactly one plan and one session, and the provider's request count does not change.
- [ ] T005 [US1] Test that a failure inside the transaction (a planted failing write) stores nothing and keeps the proposal approvable, in tests/core_standalone/llm_song_plan_check.cpp.
- [ ] T006 [US1] Rewrite `SongSessionPlanner::adoptAndStart` (src/orchestration/llm_song_plan.cpp) as one `store().write()`: saveIn, createIn, recordStartIn, the llm_plan.adopted event, decidePlanIn (guided), transitionIn for tasks without prerequisites, then one commit. Read the records back afterwards for PlanAdoption.
- [ ] T007 [US1] Studio failure text (owner wording, draft) "Not approved: %1. Nothing was stored or sent; the plan is kept, approve it again." in src/gui/ai_song_flow.cpp.
- [ ] T008 [US1] Window test `TestAiSongFlow::approvalFailureStoresNothing` in tests/gui/test_ai_song_flow.cpp: the store fails the approval's commit. Expect the text of T007, no session, no request. Then approve again: one session and the generation starts.

## Phase 4: User Story 2 - Start generation (P2)

**Independent test**: an approved plan with no run offers "Start generation"; two presses give one run.

- [ ] T009 [US2] Core test (the same MG-4871 block of tests/core_standalone/llm_song_plan_check.cpp): an adopted attempt with no run returns its adoption and writes nothing; after a task starts, it returns orch.llmplan.has_run; an unadopted attempt returns orch.llmplan.not_adopted; on a read-only song resumeApproved still writes nothing and the run start is refused with ws.service.read_only (FR-006).
- [ ] T010 [US2] Implement `SongSessionPlanner::resumeApproved(attempt, sessions)` in include/midigenesis/orchestration/llm_song_plan.h and src/orchestration/llm_song_plan.cpp. "No run" means no task beyond Queued/Ready and no stored attempt for the session.
- [ ] T011 [US2] Studio: on reopen, an adopted proposal with no run shows "Start generation" (owner wording) instead of Approve. Pressing it calls resumeApproved, then the shared adoption-to-run function (src/gui/ai_song_flow.cpp). If refused: "Not started: %1. Nothing was sent."
- [ ] T012 [US2] User-path window test `TestAiSongFlow::startGenerationAfterReopen` in tests/gui/test_ai_song_flow.cpp. Store an approved plan with no run, close and reopen the window, and expect the button. Press it twice: one run, and the second press is refused or hidden. No request from the approval itself. A read-only reopen shows the read-only reason and starts nothing (FR-006).
- [ ] T013 [US2] CLI: in src/cli/studio/studio_song.cpp (~941), a repeated approval of an adopted attempt with no run calls resumeApproved and goes on. Output "the plan was already approved; starting its generation" (owner wording, draft). Add a test in the existing CLI song test.

## Phase 5: Polish

- [ ] T014 Plant: apply T001's plant; T004 red; restore; green. Logs in C:/GIT/MidiGenesis-tmp/spec-handover/mg-4871/.
- [ ] T015 Targeted tests after the final merge: core.llm_song_plan, core.ai_song_flow, core.plan_divergence, core.proposal_review, core.refused_plan, the AI song window tests and the CLI song tests. The lead skips `agent-ninja-product`; the box stays open until the gate log exists.

## Dependencies

T002-T003 come before T006 and T010. US1 (T004-T008) comes before US2 (T009-T013); US2 depends on the single-commit adoption. T014 comes after T004 and T006.

## Parallel

T002 and T003 touch different files ([P] in principle). T004/T005 can be written while T002/T003 build.

## MVP

User Story 1 (T002-T008).
- [ ] T016 Judge 2026-12-26: recorded tool turns and the resume record count as a run (src/orchestration/llm_song_plan.cpp resumeApproved, src/gui/ai_song_flow.cpp); a text per approval failure; core case in llm_song_plan_check; window test (to write): end after one answered turn, reopen, Resume offered, Start generation refused, request count unchanged; plant C:/GIT/MidiGenesis-tmp/spec-handover/mg-4871/plant-recorded-turn-ignored.patch

- [ ] T017 Outside reading of 2026-12-28 (S3): the event `plan.llm.run` for every generation, studio and command line (src/orchestration/llm_song_plan.cpp noteRunStarted, src/gui/ai_song_flow.cpp noteRun, src/cli/studio/studio_song.cpp); window case finishedOfflineRunIsNotOffered, core case (c) in tests/core_standalone/llm_song_plan_check.cpp, tests/cli/studio/song/song_flow_check.cpp
- [ ] T018 Outside reading of 2026-12-28 (S4): a run that can't be resumed names what can be done; window case runWithoutResumeNamesTheWay
- [ ] T019 Second outside reading of 2026-12-28 (N1): `planRunTrace` in src/composer/ai_song_flow.cpp, the `never_ran` field in src/gui/composer_session.cpp, the offer and the question in src/gui/ai_song_flow.cpp; core cases in tests/core_standalone/ai_song_flow_check.cpp; window cases olderRunIsNotOfferedAgain, refusedStartOfAPaidRunIsOffered, unclearRunIsAskedOnce
- [ ] T023 Ruling 502: the approval says that runs are noted (`runs_noted`, src/orchestration/llm_song_plan.cpp); a plan without it is unclear; core case in tests/core_standalone/ai_song_flow_check.cpp; window case olderPlanWithoutATraceIsAskedAbout
- [ ] T020 Second outside reading of 2026-12-28 (N2): a note that fails twice is told in the window (src/gui/ai_song_flow.cpp composerUpdated); window case runThatCouldNotBeNotedIsTold
- [ ] T021 Second outside reading of 2026-12-28 (N3): the command line's words for a note that could not be stored (src/cli/studio/studio_song.cpp, `plan_run_note`); the failure at each write in tests/cli/studio/song/song_flow_check.cpp
- [ ] T024 Third outside reading of 2026-12-28 (N5): the command line stores the note before it makes the song, and its session before the note (src/cli/studio/studio_song.cpp); the same test
- [ ] T022 Second outside reading of 2026-12-28 (N4): an unfinished run has words of its own (src/gui/ai_song_flow.cpp ranAlreadyText); window case runWithoutResumeNamesTheWay

## How to go on (2026-12-27)

See "How to go on" in the tasks of MG-4707: these ids are one part.
