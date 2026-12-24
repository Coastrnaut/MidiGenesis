# Tasks: MG-1342 Accept on check in the song window tool arm

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/accept-on-check.md
**Tests**: requested by AC-2. Scripted mock provider only (no real model, no connection, 0 USD).
**AC-1 (arm D)**: out of scope, carried by MG-4212 (spec "Out of scope"); no tasks here.

**Targeted CTest regex**:

```
^(backlog\.cap_0056\.ac02_.*|core\.full_song_standalone|ai\.plan_loop_stops_on_valid|fullsong\.fsa_.*|fullsong\.fsd_.*|governance\.interface_index)$
```

**Planted faults** (each must fail its test; proved once by hand, then reverted):
- A1: the workflow ignores `acceptedDraftOf` (the accept-on-check step skipped) -> ac02 fails: the mock's third reply is
  requested and its text becomes the answer.
- A2: the answer is the model's later text or a re-serialised copy of the draft (for example `Json::dump` of the parsed
  draft) -> ac02 fails: the bytes differ from the accepted draft (the planted draft has unusual spacing and key order).
- A3: the harness validation is skipped for a check-taken answer -> ac02 fails: `validation_calls` is one short.
- A4: a rejected check is taken as accepted -> ac02 fails (the first check's draft is rejected and must not be the answer).
- A5: `--accept-on-check yes` accepted on the plan-only arm or the CLI backend -> ac02_cli fails (usage error expected,
  no send).

## Phase 1: Setup

- [ ] T001 `git merge main` once; read src/orchestration/full_song_workflow.cpp:590-700, include/midigenesis/ai/toolloop.h:66-120, src/orchestration/plan_tool_loop.cpp, src/orchestration/fullsong_records.cpp:265-290 and :440-460, tests/tools/real_validation.cpp:3895-3960 and :4720-4770

## Phase 2: Foundational

- [ ] T002 Add to include/midigenesis/orchestration/full_song_workflow.h: `FullSongOptions::acceptedDraftOf` (`std::function<std::optional<std::string>(const ai::ToolCall&, const ai::ToolOutcome&)>`, empty = unchanged behaviour, comment naming MG-1342) and `WindowAttempt::fromCheck` (int, `-1` = the answer is the model's final text; `n >= 1` = the draft of the attempt's n-th tool call)

## Phase 3: User Story 1 - the checked draft is the answer (P1)

**Goal**: FR-001..FR-008. **Independent test**: backlog.cap_0056.ac02_accept_on_check_harness_takes_the_ch.

- [ ] T003 [US1] In the tool arm of src/orchestration/full_song_workflow.cpp: when `options.acceptedDraftOf` is set, copy `options.toolLoop`, keep any existing `stopAfterTool` (called first; either stopping ends the loop), count executed calls of the attempt, and on the first call for which `acceptedDraftOf` returns a draft store it with its order number and stop; after the loop, when `lr.ok && lr.stoppedByTool` and a draft is stored, set `text` to it exactly and `att.fromCheck` to the number; the existing `checkDraft(text)` then runs once. Empty `acceptedDraftOf`: the code path is unchanged
- [ ] T004 [US1] In src/orchestration/fullsong_records.cpp write `answer_source` = `"check"` and `from_check` = n for attempts with `fromCheck >= 1` (request id = the attempt's last request); every other row keeps its bytes
- [ ] T005 [US1] Core cases in tests/core_standalone/full_song_check.cpp (new mode `accept-on-check`) with a scripted provider: turn 1 calls a test check tool with a rejected draft, turn 2 with an accepted draft whose text has unusual spacing and key order, turn 3 (must never be requested) answers different text; expect provider calls 2, answer bytes == the turn-2 draft, `fromCheck` 2, validation calls 1 for that answer; two accepted checks in one turn: the first is taken; the same script with `acceptedDraftOf` empty gives today's result (3 calls, turn-3 text checked). Register `backlog.cap_0056.ac02_accept_on_check_harness_takes_the_ch` in tests/workspace/CMakeLists.txt beside `core.full_song_standalone` (PASS_REGULAR_EXPRESSION "full_song_check: OK accept-on-check"). Planted A1..A4
- [ ] T006 [US1] In tests/tools/real_validation.cpp add `--accept-on-check yes|no` (default no) beside `--check-draft-metric`: refuse `yes` with a usage error before any send unless the check tool is offered (`tool_use`, `--rich-tools yes`, no comparison or GEN set) and the backend is not the CLI backend; with `yes` set `acceptedDraftOf` to return `call.input["draft"].asString()` when `call.name == "window_check_draft"` and the result JSON parses with `"accepted": true`; write `accept_on_check: true` into result.json, and the setting into the checkpoint's settings, only when on; leave `kWindowCheckDraftBehaviourVersion` unchanged
- [ ] T007 [US1] Harness case in tests/qt/fs/fsd_same_call.cpp (new slot `acceptOnCheck`, mock script `accept_on_check`) registered in tests/qt/CMakeLists.txt as `backlog.cap_0056.ac02_accept_on_check_cli` (local scripted mock `tool_use` script: rejected check, accepted check, never-reached answer): answers.jsonl shows `answer_source` "check" and the accepted bytes; result.json has `accept_on_check: true`; `--accept-on-check yes` with `--arm plan_only` and with the CLI backend exits with the usage code and the transport spy shows 0 sends; without the option result.json and answers.jsonl equal today's run of the same script. Planted A5
- [ ] T008 [US1] Regenerate tests/resources/generated/reference/interfaces/interface-index.json for full_song_workflow.h (governance.interface_index)

## Phase 4: Polish

- [ ] T009 Run the targeted regex after the final `git merge main` through the test token; prove A1..A5 by hand and revert
- [ ] T010 Report to research that `--accept-on-check` exists, is off by default and changes the request count of a tool-arm attempt, so its use in a registered arm is a protocol decision

## Dependencies

- T002 before T003-T007. T005 needs T003; T007 needs T003, T004 and T006.
- AC-1 (arm D) is MG-4212 and not a dependency of this feature.

## Parallel examples

- T004 beside T006 (different files) once T002 is in.

## Implementation strategy

One story: T002-T005 give the core behaviour and the acceptance test; T006-T007 bring it to the harness.

## Phase 5: Convergence

- [ ] T011 Compare the off run's answers.jsonl and result.json byte for byte with a run of the same script without the option (or a pinned golden) in backlog.cap_0056.ac02_accept_on_check_cli; the test now checks only answer_source, from_check and accept_on_check absence per SC-002 (partial)
