# Tasks: A paid AI answer has a place in a song that already holds AI notes

**Input**: Design documents from `specs/4378-mg-4378-paid-new-song-has-a-place-to-be-stored/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/proposal-line.md; **MG-4447 and MG-4443 are merged**

**Tests**: asked for by the task; written before the code and seen red. They go the person's way (windows offscreen, the command in-process) with stand-ins.

**Planted faults**: one patch each, kept outside the repository.

## Phase 1: Setup

- [ ] T001 Read MG-4447 as merged (`createRunBranch`, `ownRun`, `runMarkOf` in src/workspace/service.cpp) and MG-4443's sending in src/orchestration/contextual_actions.cpp; correct plan.md where a name differs
- [ ] T002 List again who calls `saveCandidate` and `storeIngestedCandidate` in src/ and whether a paid AI reaches it; correct research.md R2 when a caller was added

## Phase 2: The proposal of a step (all studio stories need it)

- [ ] T003 [P] Core check in tests/core_standalone/mg4378_proposal_in_ai_song_check.cpp, `ws.mg4378_proposal_in_ai_song` in tests/merge_faults_r7.cmake: a proposal with a step over AI notes is stored with its line; the main line is the
  same byte for byte; Approve and Undo; a refusal leaves neither line nor version
- [ ] T004 `commitOnNewBranch` with the person and the step's id in include/midigenesis/workspace/service.h and src/workspace/service.cpp (FR-001, FR-002): mark written with the line in the same transaction, `ws.service.not_permitted` for
  everybody but the person in an interactive program
- [ ] T005 `saveCandidate` with the optional step in include/midigenesis/workspace/workbench_bridge.h and src/workspace/workbench_bridge.cpp; an empty leftover line without the mark isn't used again
- [ ] T006 `CandidateStoreOptions` hands the step on in include/midigenesis/orchestration/candidate_store.h and src/orchestration/candidates/candidate_store.cpp

## Phase 3: User Story 4 - The owner's rule holds everywhere else (P1)

**Goal**: the exception covers one version of one line. **Independent test**: `ws.mg4378_proposal_in_ai_song`, second half. Built before the stories that use the exception.

- [ ] T007 [US4] Cases in tests/core_standalone/mg4378_proposal_in_ai_song_check.cpp: agent on the main line; a second change of the proposal's line; a line of the person, an agent, a command or a file import that claims a step; a candidate through
  the MCP server's caller and through a command, without a line left behind; locks, outdated base and private marks as before (FR-002, FR-003)

## Phase 4: User Story 1 - The roles can write a song over an AI song (P1)

**Goal**: every role's answer waits for approval. **Independent test**: slots rolesOfAPlan and session of tests/gui/test_ai_answer_in_ai_song.cpp.

- [ ] T008 [US1] Tests in tests/gui/test_ai_answer_in_ai_song.cpp (registered in tests/qt/CMakeLists.txt): rolesOfAPlan (brief, plan, Approve plan and generate by its button; requests counted; main line compared; approve, reject, Undo; close and open again)
  and session ("Compose with AI" without a plan)
- [ ] T009 [US1] src/gui/composer_session.cpp: both `saveCandidate` calls give the session's id and the person (FR-001, FR-005)

## Phase 5: User Story 2 - Regenerate, Vary and Revise work on AI notes (P1)

**Goal**: one request each, the answer waits in Approvals. **Independent test**: slot actions of tests/gui/test_ai_answer_in_ai_song.cpp, and the refused cases of the core check.

- [ ] T010 [US2] Tests in tests/gui/test_ai_answer_in_ai_song.cpp: actions (three actions, stand-in model and offline engine; Vary with three alternatives: three requests, no row "interrupted"). In
  tests/core_standalone/mg4378_proposal_in_ai_song_check.cpp: an action and a Vary job that no person started (no step given): reason in words, answer among the refused answers, row not interrupted, requests unchanged after Continue
- [ ] T011 [US2] The person's step from the window to the store: include/midigenesis/orchestration/contextual_actions.h, include/midigenesis/orchestration/variant_jobs.h, src/orchestration/contextual_actions.cpp, src/orchestration/variants/variant_jobs.cpp, src/gui/context_action_dialog.cpp,
  src/gui/variant_generation_panel.cpp (FR-005)
- [ ] T012 [US2] A refusal by the song is kept as a refused answer in src/orchestration/contextual_actions.cpp and as a result row plus a kept answer in src/orchestration/variants/variant_jobs.cpp; codes `ws.store.*`, `ws.blob.*`, `ws.id.*` and `ws.service.read_only` stop as today (FR-006)

## Phase 6: User Story 3 - The command says it before it costs anything (P1)

**Goal**: 0 requests and 0 booked attempts. **Independent test**: the new cases of tests/cli/studio/song/song_cli_check.cpp and song_launch_check.cpp.

- [ ] T013 [US3] Cases in tests/cli/studio/song/song_cli_check.cpp (real project file with an imported chart): with a stand-in provider, without a provider, `--until plan` without a provider (works), `--branch` with a line without AI notes (works), a
  flow with a paid plan and `--until review --plan-out FILE --resume` (file written, 0 calls); in each: exit code, message, calls, attempts, branches; the dry run in tests/cli/studio/song/song_launch_check.cpp
- [ ] T014 [US3] `chartproj::holdsAiNotes` in include/midigenesis/workspace/chart_project.h and src/workspace/chart_project.cpp, used by `checkAiChartNotes` too
- [ ] T015 [US3] The check before `createBranch` and the message of contracts/proposal-line.md in src/cli/studio/studio_song.cpp (FR-007, FR-008)
- [ ] T016 [US3] `--plan-out` written at review when `--until review` is given, in src/cli/studio/studio_song.cpp (FR-009)
- [ ] T017 [US3] Exit 7 for `ws.service.ai_notes_protected` in src/cli/studio/studio_core.cpp; tests that name 3 for it are corrected

## Phase 7: User Story 5 - The person's own Apply counts (P2)

**Goal**: the button works, and the mark stays. **Independent test**: slot applyPlan of tests/gui/test_ai_answer_in_ai_song.cpp and the command's case in the core check.

- [ ] T024 [US5] Tests: slot applyPlan (Preview and Apply by their buttons, one version, writer's name, Undo, a lock) in tests/gui/test_ai_answer_in_ai_song.cpp; the same plan by a command and by an agent, and an agent's change after Apply, in tests/core_standalone/mg4378_proposal_in_ai_song_check.cpp (FR-012)
- [ ] T025 [US5] `personAccepts` in include/midigenesis/workspace/plan_bridge.h, src/workspace/plan_bridge.cpp, src/gui/document.cpp and src/gui/mgl_editor.cpp; honoured in src/workspace/chart_project.cpp for the person in an interactive program only; writer's name taken over; all notes of a song with a writer and no chart text are protected (FR-012)
- [ ] T026 [US5] Amendment in the folder of MG-3573: the person's Apply is an acceptance (FR-012)

## Phase 8: Pages and proof

- [ ] T018 [P] docs/guides/ai-composer.md: AI steps in a song that the AI made (FR-011)
- [ ] T019 [P] docs/cli/README.md: when song create refuses and the ways on; `--plan-out` at review; the generated command list when its text changed (FR-011)
- [ ] T020 Register backlog.mg_4378.ac01 and ac03 in tests/qt/CMakeLists.txt (window) and ac02 in tests/merge_faults_r7.cmake (the rule)
- [ ] T027 After a refusal by the song the remaining alternatives aren't requested, and the record and the window say how many: `judge` in src/orchestration/contextual_actions.cpp; cases "refused action is kept" and "refused at the second" of ws.mg4378_proposal_in_ai_song (FR-006)
- [ ] T021 Planted faults, each seen red in exactly the check that spec.md names: the step left out for the session; the step left out for the actions; the exception for the whole line; the mark taken from the line's name; the
  rule off for agents; the proposal stored on the main line; Vary's early return; the check of song create after the plan; the plan file only behind generate; a second request after a refusal; Apply refused as today; the mark dropped at Apply; the acceptance given to a command
- [ ] T022 Targeted run: `^(core\.chart_project|ws\.mg4378_proposal_in_ai_song|ws\.mg4109_draft_together.*|test_ai_answer_in_ai_song|test_ai_song_flow.*|test_composer_session.*|test_context_ai_actions|test_variant_generation_panel|cli\.r6_studio_song|cli\.studio_song_launch|backlog\.mg_4378\.ac0[1-3])$`
- [ ] T023 Converge: a table of each FR, SC and AC to file:line and check in specs/4378-mg-4378-paid-new-song-has-a-place-to-be-stored/converge.md

## Dependencies

T001, T002 -> T003 -> T004 -> T005 -> T006 -> T007 -> (T008 -> T009) and (T010 -> T011 -> T012). T013 -> T014 -> T015, T016, T017; User Story 3 needs nothing from phase 2. T024 -> T025 -> T026 need nothing from the other stories. T018 to T020 after the code; T021, T022, T023 last.

**Parallel**: User Story 3 beside User Stories 1 and 2 (other files); T018 beside T019.

## Implementation strategy

User Story 3 alone stops the needless cost of the command. Phase 2 with User Stories 4 and 1 gives the AI song flow its place. User Story 2 comes last, because it needs MG-4443.
