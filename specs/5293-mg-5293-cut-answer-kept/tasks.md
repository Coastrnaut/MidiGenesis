---
description: "Tasks for MG-5293"
---

# Tasks: The words of a cut-off or failed AI answer are kept and shown, not only its failure code

**Input**: Design documents from `specs/5293-mg-5293-cut-answer-kept/`

**Prerequisites**: MG-5292 finished on the branch; plan.md, spec.md, research.md, data-model.md, contracts/cut-answer.md, quickstart.md

**Tests**: asked for by the spec (SC-001 to SC-005, FR-013). "Red first" means: the new window cases run red on the branch before this feature's
sources. They find the box and the button by object name inside their tab, so that they compile there. Core cases that read new fields have no
red run of their own, only the plants, which wait for the owner's yes.

**Box rule**: a task is ticked only from an outside reader's written report or a test log, with the source named. No script ticks.

## Phase 1: Setup

- [ ] T001 The owner's yes to U1 to U13 and P2 to P4 (FR-012) in `C:/GIT/MidiGenesis-tmp/closeout/words-5292-g15.md` is noted, with changes taken into `specs/5293-mg-5293-cut-answer-kept/contracts/cut-answer.md`. Until then the code may be written with the drafts, but the part doesn't join.
- [ ] T002 Outside reader answers `specs/5293-mg-5293-cut-answer-kept/checklists/requirements.md` and `specs/5293-mg-5293-cut-answer-kept/checklists/kept-words.md` item by item; open points go into spec.md or plan.md before T004 begins.
- [ ] T003 Register `tests/gui/test_cut_answer_kept.cpp` in `tests/qt/CMakeLists.txt` beside `test_unstored_paid_answer` (links Qt6::Sql, offscreen, `RESOURCE_LOCK qt-offscreen`, TIMEOUT 300), one CTest name `backlog.mg5293.<case>` per case below.

## Phase 2: Foundational

- [ ] T004 `bool refusedRaw = false` in `StructuredResponse` (`include/midigenesis/ai/provider.h`), set in the two places of `src/qt/claude.cpp` that put a server's body into `refusedText`; the comment of `refusedText` names this feature's exception. A case in `tests/qt/test_streaming_claude.cpp` asserts the flag for a body that broke off, for one that can't be read, and its absence for a broken stream (FR-007, FR-009).

## Phase 3: User Story 1 - A plan that was cut off can be read and repaired (P1)

**Goal**: the song keeps the text of a failed or unreadable plan reply; the tab says so and opens it. **Independent test**: `ctest -R "backlog\.mg5293\.plan"`.

### Tests

- [ ] T005 [P] [US1] Core cases "5293 kept" in `tests/core_standalone/plan_continuation_check.cpp`, switch on: cut twice (both parts joined), continuation refused by the reserve, by a lock, after Cancel and by a pause, continuation that fails without text and with a part; the kept text is byte-equal, status `provider_failed` and the code are those of today, 0 further requests (FR-001, FR-004, FR-010, SC-001, SC-004, SC-005).
- [ ] T006 [P] [US1] Core cases "5293 kept" in `tests/core_standalone/llm_song_plan_check.cpp`: stream broken after a part; declined with text; repair failed without text, with a part, and not sent (the plan that came whole is the kept text; the part stays in `unstoredText`); reply without a line "MGL 1" (kept whole); reply over 64 KiB, also of another model (kept: at most 64 KiB, cut at a whole character; `unstoredText`: all of it); failed without any text (nothing kept); usable plan after a first reply without a plan (`unstoredText` empty). With the switch off each stored event is the same as before this feature (FR-001, FR-001a, FR-001b, FR-011, SC-001).
- [ ] T007 [P] [US1] Core cases "5293 repair" in `tests/core_standalone/refused_plan_check.cpp`: a failed attempt with a kept text takes a person's repair; not valid yet: new text and reasons kept, status still `provider_failed`; valid: proposed, marked as repaired by the person; a failed attempt without a text is refused as today; an agent may not repair; the portable archive leaves the text out and lists it (FR-001, FR-002, FR-011).
- [ ] T008 [US1] Window cases in `tests/gui/test_cut_answer_kept.cpp`: `planCutTwiceOpens`, `planStreamBrokeOpens`, `planFailedRepairOpensFirst` (U4, U5b, and with a part U4b, U9 and the box), `planWithoutMglOpens`, `planTooLongBox` (U2, U6; the box holds all of it, the dialog the beginning), `planReopened` (the song opened again: U13, the button, the text), `planCompletedByHand` ("Check again" with a completed text: plan review, 0 requests), `planFailedWithoutTextAsToday` (no button, no box, today's message), `planLockedKeepsText`, `planRepairRateLimited` (the first plan is kept and named, Retry this step stays) (FR-001 to FR-003, SC-001, SC-004).

### Implementation

- [ ] T009 [US1] `SongSessionPlanner::setKeepUnusedText(bool)` (off by default) in `include/midigenesis/orchestration/llm_song_plan.h` and `src/orchestration/llm_song_plan.cpp`; `receive()` fills `out.refusedMgl` as in plan.md, Design 3; never from a reply that is `isolationDenied` or `refusedRaw`.
- [ ] T010 [US1] `storeResult` in `src/orchestration/llm_song_plan.cpp` writes `localOnlyDraft` and its blob also for `ProviderFailed`; `planTextCanBeRepaired(view)`, used by `repairRefused` and by the reading of the repair event in `history()`; `stageRefusedFix` and `rejectedTurns` unchanged.
- [ ] T011 [US1] `PlanAsk::unstoredText` after a stored result as in plan.md, Design 5, in `src/orchestration/llm_song_plan.cpp`.
- [ ] T012 [US1] `flowSnapshot` in `src/composer/ai_song_flow.cpp`: U13 for a failed attempt with a kept text, and the existing sentence for a copy without it.
- [ ] T013 [US1] `src/gui/ai_song_flow.{h,cpp}`: the switch on; "Show refused plan" and `refusedAttempt()` by `planTextCanBeRepaired`, the planner made in one helper with the switch on; U1 to U4b after the message in every branch of `showOutcome`, also about a lock, a rate limit, a request held back and after Cancel; the box with `unstoredText`, `storeFailed` false, `setUnused()` and U6 to U9; "The reply held no MGL text to keep" only for an empty reply.
- [ ] T014 [US1] `src/gui/refused_plan_dialog.cpp`: U5 or U5b above the reasons of a failed attempt.

**Checkpoint**: user story 1 can be shown alone.

## Phase 4: User Story 2 - A role's answer that couldn't be used is shown (P1)

**Goal**: the Session tab shows it in MG-5292's box. **Independent test**: `ctest -R "backlog\.mg5293\.role"`.

### Tests

- [ ] T015 [P] [US2] Core cases "5293 unused" in `tests/core_standalone/role_loop_resume_check.cpp`: with tools and without: cut off, declined, broken after a part, refused by a check, not readable, unusable final turn; a resumed run whose answer broke off on the network (the turn stays open, no record, the text is handed on); an answer that the role used, calls used up, and a refusal before the send give none; `held` true for a recorded answer and one from the record, else false; the outcome's JSON is the same as before this feature (FR-005, FR-006, FR-010, FR-011).
- [ ] T016 [US2] Window cases in `tests/gui/test_cut_answer_kept.cpp`: `roleCutShown` (U12, role named, Copy and Save byte-equal), `roleTwoShown` (U12b), `roleUsedNoBox`, `roleResumedBrokeOffShown` (Resume still offered), `roleHeldInSong` (U10, question U11), `roleUnrecordedOnce` (an answer that MG-5292 shows already appears once), `roleNextSessionAsks`, `roleCloseAsks`, `roleWordsNotWritten` (an answer that broke off: its marker word is in no file of the song folder or the data folder) (FR-005, FR-006, FR-008, SC-002, SC-003).

### Implementation

- [ ] T017 [US2] `ToolLoopResult::unusedAnswer` in `src/ai/provider/toolloop.cpp` and its header, by `answerForThePerson`, set where the loop ends because of its last reply; not for `tool.loop_limit`, a budget stop or a refusal before the send.
- [ ] T018 [US2] `Provenance::unusedAnswer {text, held}` in `include/midigenesis/orchestration/role.h`, filled by `askProvider` in `src/orchestration/roles/role.cpp` for the loop and for a single request, also for a reply it accepted; `held` from the recording in `src/orchestration/durable_role_loops.cpp`. Not in the JSON record.
- [ ] T019 [US2] `RoleOutcome::unusedAnswer` in `include/midigenesis/orchestration/coordinator.h` and `roleOutcomeOf` in `src/orchestration/coordinator.cpp`: only for a fallback outcome. Not in the JSON record.
- [ ] T020 [US2] `src/gui/composer_session.{h,cpp}`: at the end of the run's thread the unused answers of this stretch join MG-5292's list, the same role and text once; U12, U12b; `storeFailed` only with a text of MG-5292's list; `held` when every text is held.
- [ ] T021 [US2] `AiAnswerBox::Answer::heldInSong` in `src/gui/ai_answer_box.{h,cpp}`: U10 as the place, U11 as the question.

**Checkpoint**: user stories 1 and 2 each work alone.

## Phase 5: User Story 3 - What a safety check refused is shown and written nowhere (P2)

**Goal**: a denied answer or a raw reply is only in the window. **Independent test**: `ctest -R "backlog\.mg5293\.denied"`.

### Tests

- [ ] T022 [US3] Window cases in `tests/gui/test_cut_answer_kept.cpp`: `deniedPlanOnlyInBox` (U3, U7, no button), `deniedRestKeepsFirstPart` (U3b, U7, the button opens the first part), `deniedRoleOnlyInBox`, `deniedRawReplyOnlyInBox` (U8); each searches every file under the song folder and the test's data folder for a marker word of the answer, plain and in the stored blobs: 0 hits; `deniedReasoningNotShown` (a reply with a reasoning block: its marker word is in no box and no kept text) (FR-007, FR-009, SC-003).
- [ ] T023 [P] [US3] Core case "5293 denied" in `tests/core_standalone/llm_song_plan_check.cpp`: a denied continuation after a cut-off part: the part is kept, the denied text isn't, `unstoredText` holds both (FR-007).

### Implementation

- [ ] T024 [US3] Nothing beyond T004, T009, T013 and T020. An outside reader confirms that no other path in `src/orchestration/llm_song_plan.cpp` or `src/gui/composer_session.cpp` stores such a text.

## Phase 6: Polish

- [ ] T025 [P] Rows for "Show refused plan" on a failed attempt in `tools/repo_check/data/ux/capability-map.md`, if the map's row names refused plans only.
- [ ] T026 [P] Guide texts P2 to P4 in `docs/guides/privacy-security.md` and `docs/guides/ai-composer.md`, after T001 (FR-012).
- [ ] T027 The command line stays as it is: `tests/cli/studio/song/song_flow_check.cpp` is green unchanged ("not kept in the song") (FR-004).
- [ ] T028 Plants P1 to P9 of plan.md as patches in `C:/GIT/MidiGenesis-tmp/spec-handover/mg-5293/`; `git apply --check` passes. They run only after the owner's own yes; the log then goes beside them.
- [ ] T029 Red run: the window cases of T008, T016 and T022 before this feature's sources; log kept. A case that is green at once is named with its plant.
- [ ] T030 Green run of quickstart.md steps 2 to 4 on the finished branch; log kept.
- [ ] T031 The lead renews the generated lists (test audit, interface list, UX inventory) for the names of T003, `setKeepUnusedText`, `planTextCanBeRepaired`, `refusedRaw` and the three `unusedAnswer`; proof: their rows at the gated commit.

## Dependencies & Execution Order

- MG-5292's code comes first. T001 to T003, then T004.
- User story 1: T005 to T008, then T009, T010, T011, T012, T013, T014 in this order.
- User story 2: T015 and T016, then T017 to T021 in this order. It needs nothing of user story 1.
- User story 3 needs T004, T009, T013 and T020.
- T025 to T031 last.

## Parallel Example

```text
T005 (plan_continuation_check.cpp), T006 (llm_song_plan_check.cpp), T007 (refused_plan_check.cpp), T015 (role_loop_resume_check.cpp)
```

## Implementation Strategy

Smallest useful step: Phases 1 to 3 (a cut-off plan opens and can be repaired). Then a role's answers. User story 3 joins with both: without
its tests nobody knows that a denied answer stays out of the song. One commit per task or per pair of test and code.
