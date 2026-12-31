# Tasks: Results go to the branch the person asked on (paid path)

**Input**: Design documents from `/specs/4958-mg-4958-result-to-asking-branch/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/window.md, quickstart.md

**Tests**: asked for. The test file of the window builds on the code before, so the fault is shown first.

A box is ticked only from a reviewer's written report or a test log that names its source.

## Phase 1: Setup

- [ ] T001 Take over `tests/gui/mg4958_song.h` from d2fb3973af: "idea" differs from "main" in tempo and in the bass notes; the stand-in keeps the text it was sent

## Phase 2: Foundational

- [ ] T002 In `src/gui/studio_shell.cpp`, hand the branch in front to a tab when it is built and on the document's `changed`, only while the tab's song is the open song (FR-001)

## Phase 3: User Story 1 - The AI gets the song the person sees (P1)

**Goal**: request, answer and Apply on the branch in front. **Independent test**: two branches with other tempos and notes.

- [ ] T003 [US1] Test in `tests/gui/test_mg4958_results_follow_branch.cpp`: the prepared and the sent text hold the music of "idea" and none of "main" (SC-002); red on the code before
- [ ] T004 [US1] Tests in the same file: a section change and a new song asked for on "idea" change "idea" only (SC-001); with main in front all is as before
- [ ] T005 [US1] Tests in the same file: a switch after Prepare, and one after Send but before the request leaves, send nothing (SC-004, W1)
- [ ] T020 [US1] Tests: the scope line names the branch before the send, while the request runs and while its answer waits (`tests/gui/test_mg4958_results_follow_branch.cpp`); one branch isn't named (`tests/gui/test_mg4958_answer_waits.cpp`) (FR-010, W5)
- [ ] T022 [US1] Test in `tests/gui/test_mg4958_results_follow_branch.cpp`: a second, read-only window on another branch changes neither the text that the first one sends nor the branch its answer goes to
- [ ] T021 [US1] In `src/gui/ai_verb_panel.{h,cpp}`: the scope line with the branch of the request (FR-010)
- [ ] T006 [US1] In `src/gui/ai_verb_panel.{h,cpp}`: `setBranch`, the branch fixed at Prepare and used by text, checks, record, candidate and Apply (FR-002); a prepared text ends at a switch (FR-003)

## Phase 4: User Story 2 - The answer stays with its branch (P1)

**Goal**: the paid answer waits for its branch. **Independent test**: the stand-in holds the answer back during a switch.

- [ ] T007 [US2] Test in `tests/gui/test_mg4958_results_follow_branch.cpp`: switch while the answer is on its way: Apply off, "idea" named, nothing changed; back on "idea" Apply works; 1 request (SC-003, W2, W4)
- [ ] T008 [US2] Test in the same file: the program ends with a stored answer for "idea"; the reopened window offers it there; with main in front it is named and waits (SC-005)
- [ ] T009 [US2] Tests in `tests/gui/test_mg4958_answer_waits.cpp`: the branch is gone when the answer arrives (W3); an answer to a question is judged against its own branch
- [ ] T010 [US2] In `src/gui/ai_verb_panel.{h,cpp}`: a result is offered only while its branch is in front (FR-004, FR-005); a stored answer refused only for its branch is looked at again after a switch (FR-006)

- [ ] T023 [US2] Tests in `tests/gui/test_mg4958_answer_waits.cpp`: a request on another branch leaves the waiting answer alone, for an answer in a file and one only in the tab; two answers; closing asks; the branch goes meanwhile. In `tests/gui/test_mg4958_results_follow_branch.cpp`: the same through the window with the route's file, fresh and after a restart (FR-011, SC-008); red on the code before
- [ ] T024 [US2] In `src/gui/ai_verb_panel.{h,cpp}` and `src/gui/ai_answer_box.{h,cpp}`: the waiting answer is laid aside at Prepare and comes back with its branch (FR-011)
- [ ] T025 [US1] Test in `tests/gui/test_mg4958_answer_waits.cpp`, then the guard in `src/gui/ai_verb_panel.cpp`: a switch while Send asks something sends nothing (FR-012). Not shown red: the code before compares the branches after the question and probably stops as well, so the test only guards
- [ ] T026 [US2] Test in `tests/gui/test_mg4958_answer_waits.cpp`, then in `src/gui/ai_verb_panel.cpp`: the sentence names only what the tab offers (W2, W7), and a waiting result whose branch goes can be shown, copied and deleted (W3)

- [ ] T027 [US2] Test in `tests/gui/test_mg4958_results_follow_branch.cpp` (`anAnswerNobodySawIsOfferedAgain`), then in `src/gui/ai_verb_panel.{h,cpp}`: a decline or a plain answer counts as seen once the tab shows it (FR-011); red on the code before
- [ ] T028 [US2] Test in the same file (`theNextStoredAnswerFollowsTheFirst`), then in `src/gui/ai_verb_panel.{h,cpp}` and `src/gui/ai_answer_box.{h,cpp}`: the next stored answer after the first was applied, put aside or deleted (FR-013); red on the code before
- [ ] T029 [US2] Test in the same file (`anAnswerLaidAsideIsNotOfferedTwice`), then in `src/gui/ai_verb_panel.cpp`: an answer of this session that waits in the tab unseen isn't offered again as a stored one (FR-013); red on the commit of the test

## Phase 5: User Story 4 - The plan editor starts on the branch the person sees (P1)

**Goal**: the field follows until it is edited. **Independent test**: start a session with "idea" in front.

- [ ] T011 [US4] Tests in `tests/gui/test_mg4958_results_follow_branch.cpp`: the field and the started session name "idea" (SC-006); the field follows a switch; a typed name stays
- [ ] T012 [US4] In `src/gui/plan_editor_panel.{h,cpp}`: `setBranch` (FR-001, FR-008)

## Phase 6: User Story 3 - The candidate list shows the branch in front (P2)

**Goal**: list, Apply, Discard and Undo act on the branch in front. **Independent test**: one candidate on each of two branches.

- [ ] T013 [US3] Test in `tests/gui/test_mg4958_results_follow_branch.cpp`: the list and Apply on "idea", an unconfirmed Apply closed by a switch; red on the code before
- [ ] T014 [US3] Test in `tests/gui/test_mg4958_answer_waits.cpp`: an open edit window keeps its child on its own branch
- [ ] T015 [US3] In `src/gui/candidate_flow_panel.{h,cpp}`: `setBranch`, and the list of the edit window's branch kept alive (FR-007)

## Phase 7: Polish & Cross-Cutting Concerns

- [ ] T016 Test in `tests/gui/test_mg4958_results_follow_branch.cpp`: "Brief and Write" still writes the main line with "idea" in front
- [ ] T017 Say in `docs/guides/professional.md` that the AI verbs, the candidate list and the plan editor follow the branch in front
- [ ] T018 Write one plant per repair as a patch outside the repository; they are not run (decision 484)
- [ ] T019 Red run at the test commit, green run of `quickstart.md` at the tip; logs named in the report

## Dependencies & Execution Order

T001 and the test tasks come first, then T002. T021 needs T006. Story 2 needs T006; T024 needs T010 and T023; T027 and T028 need T024; T029 needs T028. Stories 3 and 4 need only T002. T016 to T019 come last.

## Parallel Example

T006, T012 and T015 touch different files.

## Implementation Strategy

Stories 1 and 2 go together: they concern the paid request. Story 4 is next. Story 3 makes the sentence after Apply true.
