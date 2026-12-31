# Tasks: A later answer that can't be stored doesn't hide the earlier ones (MG-4400)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/earlier-answers.md, quickstart.md
**Rule**: a task is ticked only from a log; the log is named beside the tick. Logs: C:/GIT/MidiGenesis-tmp/spec6-logs/kept-answers/.

## Phase 1: Setup

- [X] T001 Register the cases as `backlog.mg4400.*`: the core check in tests/ai_actions.cmake, the window's cases in tests/qt/CMakeLists.txt (own-3.log)

## Phase 2: Foundation

- [X] T002 Write the hand-over as `finish()` with `UnfinishedAction` (in memory only) in include/midigenesis/orchestration/contextual_actions.h
  and src/orchestration/contextual_actions.cpp (own-3.log)
- [X] T003 Read and write the optional fields `failureReason` ("why storing failed, in words") and `unstored` ("whole number, 1 or more"),
  absent in older records, in src/orchestration/contextual_actions.cpp (own-3.log)

## Phase 3: User Story 1 - The answers that were stored are listed at once (P1)

**Independent test**: laterStoreFails and the core check

- [X] T004 [P] [US1] Write the core cases "later store fails", "first store fails" and "refused, then store fails" in
  tests/core_standalone/mg4400_earlier_answers_check.cpp (own-3.log)
- [X] T005 [US1] Write laterStoreFails (Vary window, three alternatives, a song that refuses the third; Approvals, the record, approve one) in
  tests/gui/test_mg4400_earlier_answers_listed.cpp (own-3.log)
- [X] T006 [US1] Go on to the hand-over after a storing failure when something was kept in src/orchestration/contextual_actions.cpp (own-3.log)
- [X] T007 [US1] Say what arrived but couldn't be stored in src/gui/context_action_dialog.cpp (own-3.log)

## Phase 4: User Story 2 - The song can't be written at all any more (P2)

**Independent test**: handOverFails

- [X] T008 [US2] Write handOverFails (the song file stays locked; "Open approvals" while locked and when free) in
  tests/gui/test_mg4400_earlier_answers_listed.cpp and the core case "hand-over again" in tests/core_standalone/mg4400_earlier_answers_check.cpp (own-3.log)
- [X] T009 [US2] Return `ctx.kept_unlisted` with the data for another try in src/orchestration/contextual_actions.cpp (own-3.log)
- [X] T010 [US2] Show the message and try again on "Open approvals" in src/gui/context_action_dialog.h and src/gui/context_action_dialog.cpp (own-3.log)

## Phase 5: Finish

- [x] T011 (`closeout/boxes-gate12.md` at 6ce317f03b: the paragraph "Several alternatives, and the song can't be saved any more" read; docs.guide_ai_composer green in gate 11, MG-1807 run 20261228T052659Z) [P] Say it in docs/guides/ai-composer.md
- [X] T012 Run all `backlog.mg4400` cases green on a build with nothing left to do (own-3.log)
- [X] T015 [US2] Write endNotRecorded (the answers are listed, only the end is refused) in tests/gui/test_mg4400_earlier_answers_listed.cpp and show listed
  answers in an open Approvals tab at once in src/gui/context_action_dialog.cpp (own-3.log)
- [X] T013 Make each planted fault of quickstart.md fail its case, and put the code back (plants-table.txt, plants-table-2.txt)
- [x] T014 (`closeout/boxes-gate12.md` at 6ce317f03b; the mg4048, mg_4131, context action, approval inbox and AI activity tests and governance.interface_index, ux.inventory_drift, docs.guide_ai_composer green in gate 11, MG-1807 run 20261228T052659Z) Run the neighbours (mg4048, mg4131, context action, approval and AI activity tests) and the list, guide and rule tests

## Dependencies

T001 to T003 first. T004, T005 -> T006, T007. T008 -> T009, T010 (they use T002). T012 -> T013 -> T014. T011 at any time.

## Parallel example

T004 (core) beside T005 (window); T011 beside any task.

## Strategy

US1 alone already brings the paid answers back to the screen. US2 covers the harder failure.

## Phase 6: Convergence

- [x] T016 (`closeout/small-g14-runs/names-ctest.log` at 41fc77d7d2: backlog.mg4400.only_refused_end_not_recorded green) Add a registered case where only refused answers were kept and the failed end itself cannot be written, and check that the window gives the reason (src/orchestration/contextual_actions.cpp, src/gui/context_action_dialog.cpp storeCandidates; tests/core_standalone/mg4400_earlier_answers_check.cpp or tests/gui/test_mg4400_earlier_answers_listed.cpp) per FR-007 (partial). All in one request: every answer is refused and kept, then the song refuses the end. The case reads the words after "Not created: " and finds the song's reason in them. MG-4448's refusedAnswerEndNotRecorded isn't this case: there a refused answer is stored later by hand, and the reason itself isn't read. Written: `onlyRefusedEndNotRecorded`, run as `backlog.mg4400.only_refused_end_not_recorded`. It guards words that the program has already; it isn't red on older code. Its plant is `C:/GIT/MidiGenesis-tmp/spec-handover/mg-4400-plant-reason-dropped.patch`, not run. Open until a log shows it green
- [x] T017 (`closeout/box-verdicts-g14.md`, outside reader at b8af58b861: the words are C16 of closeout/wording-gate-14.md, approved unchanged by owner decision 480 in `closeout/owner-answers-gate-14.txt`; red in closeout/small-g14-runs/D1-run.log, sha256 b8703efa62, green in E-run.log, sha256 8570c0ae2b, both at 9e52859469, the touched files byte-equal to b8af58b861; backlog.mg4400.refused_before_unstored green in gate 14, MG-1807 run 20261228T230637Z) Close the gap of FR-007 that MG-4448 opened: a refused answer is kept and the next one can't be stored. In src/gui/context_action_dialog.cpp `storeCandidates` (the branch without a usable answer in the song) and `mayLoseAnswer` (after Discard) say where the refused answer is kept, and give the reason when `discardUnstored` fails, with a case for each in tests/gui/test_mg4400_earlier_answers_listed.cpp. The words need the owner's yes: the program's own sentence `refusedAnswerPlace` ("The answer is kept: AI activity, Refused AI answers. Nothing was sent again.") after today's text, led in by "An earlier answer was refused.", because the window has just said that another answer isn't stored; and "The end of the action isn't recorded yet: <reason>." Written: `UnfinishedAction::refusedText` and `refusedBeforeUnstored`, run as `backlog.mg4400.refused_before_unstored`. Open until the owner has said yes and logs show it red without the program's change and green with it
- [x] T018 (`closeout/small-g14-runs/`: the one red case in D2-run.log, 9e52859469 with the older contextual_actions.cpp; green in E-run.log at 9e52859469) Close the first case of FR-007 (outside reading of 2026-12-28): only refused answers were kept and the end can't be written. `ContextActionService::create` in src/orchestration/contextual_actions.cpp adds the program's own sentence `refusedAnswerPlace` after the reason, so the window says why and where the answers are; no new sentence. `finish` there also gives its reason when the action's result can't be read (it was empty). Test: `onlyRefusedEndNotRecorded` checks the end of the text; red with src/orchestration/contextual_actions.cpp from before this commit. Open until logs show both runs
