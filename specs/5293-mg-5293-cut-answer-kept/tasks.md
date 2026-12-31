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

- [x] T001 (a text; independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d: the owner's yes of 12-29 18:33, words-gate-16.md:57 and :107) The owner's yes to U1 to U14 and P2 to P5 (FR-012) in `C:/GIT/MidiGenesis-tmp/closeout/words-5292-g15.md` is noted, with changes taken into `specs/5293-mg-5293-cut-answer-kept/contracts/cut-answer.md`. Until then the code may be written with the drafts, but the part doesn't join.
- [x] T002 (the answers: closeout/converge-5293-g15.md; independent reader of today: yes, its points are in the files, C:/GIT/MidiGenesis-tmp/closeout/reads-g34c.md, sha256 81016a0246, read at cd0451833d; the owner's answer of 12-30 21:08, closeout/owner-answers-gate-17.txt) Outside reader answers `specs/5293-mg-5293-cut-answer-kept/checklists/requirements.md` and `specs/5293-mg-5293-cut-answer-kept/checklists/kept-words.md` item by item; open points go into spec.md or plan.md before T004 begins.
- [x] T003 (gate 30, run 20261230T205951Z at 1071ab1513, C:/GIT/MidiGenesis-tmp/evidence-backup-g30/test-product.log, sha256 cd67b8a57e: the 27 names backlog.mg5293.<case> no. 3091 to 3117 Passed) Register `tests/gui/test_cut_answer_kept.cpp` in `tests/qt/CMakeLists.txt` beside `test_unstored_paid_answer` (links Qt6::Sql, offscreen, `RESOURCE_LOCK qt-offscreen`, TIMEOUT 300), one CTest name `backlog.mg5293.<case>` per case below.

## Phase 2: Foundational

- [ ] T004 The words arrive (FR-007a, FR-009). In eight places the text and the tool calls as far as they came go into `refusedText`, in the form of `answerForThePerson` (plan.md, Design 1): `MessageStreamAccumulator::result()` in `src/ai/provider/stream.cpp` (declined; cut inside a tool call; invalid tool calls), `src/qt/claude.cpp` (declined, not streamed), `src/qt/llm.cpp` (arguments cut or invalid, invalid tool calls), `src/qt/provider_factory.cpp` (denied) and `src/ai/consent/audit.cpp` (another model); and in two more: the tool calls that had come when a stream breaks (`arrivedText()` in `include/midigenesis/ai/stream.h`, also used by `src/qt/claude.cpp`), and those of an answer cut off by a full context (`normalizeResponse` in `src/ai/provider/resilience.cpp`). Tests at the adapter first, red on the branch before it, with recorded bytes and no connection: `tests/qt/test_streaming_claude.cpp` (declined after words, streamed and not; cut inside a tool call, streamed and not; an invalid tool call; a reasoning block is never in the text), `tests/qt/test_local_compatible.cpp` (the cut), a stream that breaks inside and after a tool call, a full context with a tool call, `tests/qt/test_response_isolation_chain.cpp` (a denied answer that is only a tool call), and the test of the pinned model in `tests/qt` or `tests/ai` (another model's answer that is only a tool call). Codes, usage and stop reasons stay as they are.
- [x] T004a (the log of gate 30: test_response_isolation no. 1441 Passed) `bool ai::partMayBeKept(std::string_view)` in `include/midigenesis/ai/response_isolation.h` and `src/ai/provider/response_isolation.cpp`: the size, character and instruction checks of `isolateResponse` for a part; case in `tests/unit/test_response_isolation.cpp` (clean, hidden character, instruction text, over 256 KiB, a character cut in the middle: an incomplete last character is left off, the rest is judged) (FR-007).
- [x] T004b (the log of gate 30: test_streaming_claude no. 1567 Passed) `bool refusedRaw = false` in `StructuredResponse` (`include/midigenesis/ai/provider.h`), set in the two places of `src/qt/claude.cpp` that put a server's body into `refusedText`; the comment of `refusedText` names this feature's exception. A case in `tests/qt/test_streaming_claude.cpp` asserts the flag for a body that broke off, for one that can't be read, and its absence for a broken stream (FR-007, FR-009).

## Phase 3: User Story 1 - A plan that was cut off can be read and repaired (P1)

**Goal**: the song keeps the text of a failed or unreadable plan reply; the tab says so and opens it. **Independent test**: `ctest -R "backlog\.mg5293\.plan"`.

### Tests

- [x] T005 [P] [US1] (the log of gate 30: core.plan_continuation no. 6017 Passed) Core cases "5293 kept" in `tests/core_standalone/plan_continuation_check.cpp`, switch on: cut once without a continuation (the way of the window), cut twice (both parts joined), continuation refused by the reserve, by a lock, after Cancel and by a pause, continuation that fails without text and with a part; the kept text is byte-equal, status `provider_failed` and the code are those of today, 0 further requests (FR-001, FR-004, FR-010, SC-001, SC-004, SC-005).
- [x] T006 [P] [US1] (gate 32, run 20261230T231236Z at cd0451833d, C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log, sha256 a8c23d45e4: core.llm_song_plan no. 6019 Passed) Core cases "5293 kept" in `tests/core_standalone/llm_song_plan_check.cpp`: stream broken after a part; declined with text; repair failed without text, with a part, and not sent (the plan that came whole is the kept text; the part stays in `unstoredText`); repair answered without a line "MGL 1", and with more than 64 KiB (both: the first plan stays the kept text, `keptPart` `earlier_plan`, the second answer in `unstoredText`, the last rejected turn still "no_plan"); first reply without a line "MGL 1" (kept whole); reply over 64 KiB, also of another model (kept: at most 64 KiB, cut at a whole character, `keptPart` `beginning`; `unstoredText`: all of it); over 256 KiB and denied (nothing kept); failed without any text (nothing kept); usable plan after a first reply without a plan (`unstoredText` empty); two replies without a plan (the second kept, no `keptPart`, the first in `unstoredText`); a first reply without a plan and a repair that fails without words (the first kept, no `keptPart`). With the switch off each stored event is the same as before this feature (FR-001, FR-001a, FR-001b, FR-011, SC-001).
- [x] T007 [P] [US1] (the log of gate 30: core.refused_plan no. 6033, test_refused_plan_archive no. 6036 Passed) Core cases "5293 repair" in `tests/core_standalone/refused_plan_check.cpp`: a failed attempt with a kept text takes a person's repair; not valid yet: new text and reasons kept, status still `provider_failed`; valid: proposed, marked as repaired by the person; a failed attempt without a text is refused as today; an agent may not repair; the stored result names the text as a local draft, by which the portable archive leaves it out and lists it (FR-001, FR-002, FR-011).
- [x] T008 [US1] (the log of gate 30: backlog.mg5293.plan* no. 3091 to 3102 Passed) Window cases in `tests/gui/test_cut_answer_kept.cpp`: `planCutOpens` (cut off once: U1, U5a, U5, 1 request), `planStreamBrokeOpens`, `planDeclinedOpens`, `planFailedRepairOpensFirst` (U4, U5b, and with a part U4b, U9 and the box), `planSecondWithoutMglKeepsFirst` (U4, U4b, U5c, U9), `planWithoutMglOpens`, `planTooLongBox` (U2, U6; the box holds all of it, the dialog the beginning), `planReopened` (the song opened again: U13, the button, the text; over 64 KiB, failed and refused, U13b; after a failed repair U4), `planCompletedByHand` ("Check again" with a completed text: plan review, 0 requests), `planFailedWithoutTextAsToday` (no button, no box, today's message), `planLockedKeepsText`, `planRepairRateLimited` (the first plan is kept and named, Retry this step stays) (FR-001 to FR-003, SC-001, SC-004).

### Implementation

- [x] T009 [US1] (gate 31, run 20261230T222057Z at 7a6ffd4fdd, C:/GIT/MidiGenesis-tmp/evidence-backup-g31/test-product.log, sha256 690cf4d1ce: core.llm_song_plan no. 6019, core.plan_continuation no. 6020 Passed) `SongSessionPlanner::setKeepUnusedText(bool)` (off by default) in `include/midigenesis/orchestration/llm_song_plan.h` and `src/orchestration/llm_song_plan.cpp`; `receive()` fills `out.refusedMgl` as in plan.md, Design 3; never from a reply that is `isolationDenied` or `refusedRaw`, and a part (cut off, broken off or declined) or a text joined from parts only when `partMayBeKept` says yes for the joined text.
- [x] T010 [US1] (the log of gate 30: core.llm_song_plan no. 6016, core.plan_continuation no. 6017, core.refused_plan no. 6033, ai.refused_plan_fix_staged no. 6034 Passed) `storeResult` in `src/orchestration/llm_song_plan.cpp` writes `localOnlyDraft` and its blob also for `ProviderFailed`, and `keptPart` when it isn't the whole last answer; `planTextCanBeRepaired(view)`, used by `repairRefused` and by the reading of the repair event in `history()`; `stageRefusedFix` unchanged; `rejectedTurns` keeps "no_plan" for a kept text without a plan (plan.md, Design 4).
- [x] T011 [US1] (the log of gate 30: core.llm_song_plan no. 6016, core.plan_continuation no. 6017 Passed) `PlanAsk::unstoredText` after a stored result as in plan.md, Design 5, in `src/orchestration/llm_song_plan.cpp`.
- [x] T012 [US1] (gate 31, 7a6ffd4fdd, the log of T009: backlog.mg5293.planReopened no. 3101, test_refused_plan_archive no. 6039 (failedAttemptTextStaysLocal) Passed) `flowSnapshot` in `src/composer/ai_song_flow.cpp`: U13b for every attempt, failed or refused, whose kept text is a beginning; U4 for one that keeps the earlier plan; else U13, and the existing sentence for a copy without it.
- [x] T013 [US1] (gate 32, cd0451833d, the log of T006: backlog.mg5293.planWithoutMglOpens no. 3099, planFailedWithoutTextAsToday no. 3103 Passed; the other clauses: backlog.mg5293.plan* no. 3094 to 3105 Passed) `src/gui/ai_song_flow.{h,cpp}`: the switch on; "Show refused plan" and `refusedAttempt()` by `planTextCanBeRepaired`, the planner made in one helper with the switch on; U1 to U4b after the message in every branch of `showOutcome`, also about a lock, a rate limit, a request held back and after Cancel; the box with `unstoredText`, `storeFailed` false, `setUnused()` and U6 to U9; "The reply held no MGL text to keep" only for an empty reply.
- [x] T014 [US1] (gate 31, 7a6ffd4fdd, the log of T009: backlog.mg5293.planCutOpens no. 3094, planStreamBrokeOpens no. 3095, planFailedRepairOpensFirst no. 3097, planSecondWithoutMglKeepsFirst no. 3098 Passed) `src/gui/refused_plan_dialog.cpp`: U5a as the first line of a failed attempt, U5 or U5b below it, U5c for a refused attempt that keeps the earlier plan; no line about reasons when none is stored.

**Checkpoint**: user story 1 can be shown alone.

## Phase 4: User Story 2 - A role's answer that couldn't be used is shown (P1)

**Goal**: the Session tab shows it in MG-5292's box. **Independent test**: `ctest -R "backlog\.mg5293\.role"`.

### Tests

- [x] T015 [P] [US2] (gate 31, 7a6ffd4fdd, the log of T009: core.role_tool_loop_resume no. 240 Passed) Core cases "5293 unused" in `tests/core_standalone/role_loop_resume_check.cpp`: with tools and without: cut off, cut off inside a tool call, declined, broken after a part, refused by a check, not readable, cancelled while it came, given by another model, unusable final turn; a resumed run whose answer broke off on the network (the turn stays open, no record, the text is handed on); an answer that the role used, calls used up, and a refusal before the send give none; `held` true for a recorded answer and one from the record, else false; the outcome's JSON is the same as before this feature (FR-005, FR-006, FR-010, FR-011).
- [x] T016 [US2] (the log of gate 30: backlog.mg5293.role* no. 3103 to 3112 Passed) Window cases in `tests/gui/test_cut_answer_kept.cpp`: `roleCutShown` (U12, role named, Copy and Save byte-equal), `roleTwoShown` (U12b, U14, each under its role's title), `roleUsedNoBox`, `roleResumedBrokeOffShown` (Resume still offered), `roleHeldInSong` (U10, question U11), `roleUnrecordedOnce` (an answer that MG-5292 shows already appears once), `roleNextSessionAsks`, `roleCloseAsks`, `roleWordsNotWritten` (an answer that broke off: its marker word is in no file of the song folder or the data folder) (FR-005, FR-006, FR-008, SC-002, SC-003).

### Implementation

- [x] T017 [US2] (gate 31, 7a6ffd4fdd, the log of T009: core.role_tool_loop_resume no. 240 Passed) `ToolLoopResult::lastAnswer` in `src/ai/provider/toolloop.cpp` and its header, by `answerForThePerson`, set where the loop ends because of its last reply; not for `tool.loop_limit`, a budget stop or a refusal before the send.
- [x] T018 [US2] (the log of gate 30: core.role_tool_loop_resume no. 240, roleContentRefusedShown no. 3104 Passed) `Provenance::lastAnswer` (`ai::UnusedAnswer {text, held, ...}`), which also says whether a safety check refused the text or whether it is a server's raw reply, in `include/midigenesis/orchestration/role.h`, filled by `askProvider` in `src/orchestration/roles/role.cpp` for the loop and for a single request, also for a reply it accepted; `held` from the recording in `src/orchestration/durable_role_loops.cpp`. Not in the JSON record.
- [x] T019 [US2] (the log of gate 30: core.role_tool_loop_resume no. 240 Passed) `RoleOutcome::unusedAnswer` in `include/midigenesis/orchestration/coordinator.h` and `roleOutcomeOf` in `src/orchestration/coordinator.cpp`: only for a fallback outcome. Not in the JSON record.
- [x] T020 [US2] (gate 32, cd0451833d, the log of T006: backlog.mg5293.roleHeldInSong no. 3111 Passed; the other clauses: backlog.mg5293.role* no. 3106 to 3115 and denied* no. 3116 to 3120 Passed) `src/gui/composer_session.{h,cpp}`: at the end of the run's thread the unused answers of this stretch join MG-5292's answer, each under its role's title when there is more than one, the same role and text once; U12, U12b, U14; U7 or U8 for a text that a safety check refused or a raw reply; `storeFailed` only with a text of MG-5292; `held` when every text is held.
- [x] T021 [US2] (the log of gate 30: roleHeldInSong no. 3108 Passed) `AiAnswerBox::Answer::heldInSong` in `src/gui/ai_answer_box.{h,cpp}`: U10 as the place, U11 as the question.

**Checkpoint**: user stories 1 and 2 each work alone.

## Phase 5: User Story 3 - What a safety check refused is shown and written nowhere (P2)

**Goal**: a denied answer or a raw reply is only in the window. **Independent test**: `ctest -R "backlog\.mg5293\.denied"`.

### Tests

- [x] T022 [US3] (the log of gate 30: no. 3113 to 3117 Passed) Window cases in `tests/gui/test_cut_answer_kept.cpp`: `deniedPlanOnlyInBox` (U3, U7, no button), `brokenPartRefusedByCheck` (a plan that broke off, with instruction text or a hidden character in the part: U3, U7, no button), `deniedRoleOnlyInBox`, `deniedRawReplyOnlyInBox` (U8); each searches every file under the song folder and the test's data folder for a marker word of the answer, plain and in the stored blobs: 0 hits; `deniedReasoningNotShown` (a reply with a reasoning block: its marker word is in no box and no kept text) (FR-007, FR-009, SC-003).
- [x] T023 [P] [US3] (the log of gate 30: core.llm_song_plan no. 6016, core.plan_continuation no. 6017 Passed) Core cases "5293 denied" in `tests/core_standalone/llm_song_plan_check.cpp`, and those with a continuation in the table "5293 kept" of `tests/core_standalone/plan_continuation_check.cpp`: a denied continuation after a cut-off part: the part is kept, the denied text isn't, `unstoredText` holds both; a broken-off part with instruction text, one with a hidden character, and one whose two halves make the instruction text only when joined, also when both parts stopped at the output limit: not kept, in `unstoredText` (FR-007).

### Implementation

- [x] T024 [US3] (a reading; independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34c.md, sha256 81016a0246, read at cd0451833d; his limit: a plan joined from two parts would be recorded unchecked if somebody switches the continuation on, as the spec's Edge Cases say; the owner's answer of 12-30 21:08, closeout/owner-answers-gate-17.txt) Nothing beyond T004 to T004b, T009, T013 and T020. An outside reader confirms that no other path in `src/orchestration/llm_song_plan.cpp` or `src/gui/composer_session.cpp` stores such a text.

## Phase 6: Polish

- [x] T025 [P] (the log of gate 30: ux.capability_map no. 3615 Passed; the row aiSongRefused names the failed request) Rows for "Show refused plan" on a failed attempt in `tools/repo_check/data/ux/capability-map.md`, if the map's row names refused plans only.
- [x] T026 [P] (a text; independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d: privacy-security.md:171, :235, :241; ai-composer.md:226, :253) Guide texts P2 to P5 in `docs/guides/privacy-security.md` and `docs/guides/ai-composer.md`, after T001 (FR-012).
- [x] T027 (the log of gate 30: core.r6_studio_song_flow no. 434, core.mg4205.cut_reply no. 436 Passed; later changes to the file are other features') The command line stays as it is: `tests/cli/studio/song/song_flow_check.cpp` is green unchanged ("not kept in the song") (FR-004).
- [ ] T028 Plants P1 to P11 of plan.md as patches in `C:/GIT/MidiGenesis-tmp/spec-handover/mg-5293/`; `git apply --check` passes. They run only after the owner's own yes; the log then goes beside them.
- [ ] T029 Red run: the window cases of T008, T016 and T022 before this feature's sources; log kept. A case that is green at once is named with its plant.
- [x] T030 (the log of gate 30, on the joined tree: every test that the patterns of steps 2 to 4 name Passed) Green run of quickstart.md steps 2 to 4 on the finished branch; log kept.
- [x] T031 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d: the rows are in tests/test-audit.tsv; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: governance.interface_index no. 877 Passed) The lead renews the generated lists (test audit, interface list, UX inventory) for the names of T003, `setKeepUnusedText`, `planTextCanBeRepaired`, `partMayBeKept`, `refusedRaw`, the two `lastAnswer` and `unusedAnswer`; proof: their rows at the gated commit.

## Dependencies & Execution Order

- MG-5292's code comes first. T001 to T003, then T004, T004a, T004b.
- User story 1: T005 to T008, then T009, T010, T011, T012, T013, T014 in this order.
- User story 2: T015 and T016, then T017 to T021 in this order. It needs nothing of user story 1.
- User story 3 needs T004 to T004b, T009, T013 and T020.
- T025 to T031 last.

## Parallel Example

```text
T005 (plan_continuation_check.cpp), T006 (llm_song_plan_check.cpp), T007 (refused_plan_check.cpp), T015 (role_loop_resume_check.cpp)
```

## Implementation Strategy

Smallest useful step: Phases 1 to 3 (a cut-off plan opens and can be repaired). Then a role's answers. User story 3 joins with both: without
its tests nobody knows that a denied answer stays out of the song. One commit per task or per pair of test and code.
