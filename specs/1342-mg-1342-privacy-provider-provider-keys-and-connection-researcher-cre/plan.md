# Implementation Plan: MG-1342 Accept on check in the song window tool arm (arm D held)

**Branch**: `feat/spec-ahead-3` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

AC-2 only (AC-1 waits for a research or owner ruling; see spec "Held part").

The song window tool arm runs `ai::runToolLoop` in `runFullSongWorkflow` (src/orchestration/full_song_workflow.cpp, the
`else` branch at about line 656). The tool loop already has the stop hook `ToolLoopOptions::stopAfterTool`
(include/midigenesis/ai/toolloop.h:88-90, MG-1953): returning true ends the loop after that turn's tool results, ok and
`stoppedByTool`, with no further request and empty text. The MGL plan loop uses it the same way
(src/orchestration/plan_tool_loop.cpp:57-74: the valid plan source is kept and returned byte for byte).

1. **Core (Qt-free)**: a new `FullSongOptions::acceptedDraftOf` (include/midigenesis/orchestration/full_song_workflow.h):
   `std::function<std::optional<std::string>(const ai::ToolCall&, const ai::ToolOutcome&)>`; empty = today's behaviour.
   In the tool arm the workflow copies `options.toolLoop`, sets `stopAfterTool` to a function that asks
   `acceptedDraftOf` for each executed call, keeps the first accepted draft (and the order number of that check among
   the attempt's tool calls) and returns true; an existing `stopAfterTool` on the options is called first and kept
   (either stops). After the loop, when `lr.ok && lr.stoppedByTool` and a draft was kept, `text` is that draft, then the
   usual `checkDraft(text)` runs once (FR-004, the MG-1144 one-validation-per-received-answer rule); a disagreement
   quarantines the window as any rejected answer does today.
2. **Records**: `WindowAttempt::fromCheck` (int, -1 = no) in full_song_workflow.h; src/orchestration/fullsong_records.cpp
   writes `answer_source` = `"check"` (beside today's `"checkpoint"` and `"provider"`, line 457) and `from_check` (the
   order number) only for such attempts; the request id is that of the last request of the attempt (the turn whose tool
   call held the check). Every other record keeps its bytes.
3. **Harness (tests/tools/real_validation.cpp, the song experiment runner)**: option `--accept-on-check yes|no` (default
   no; parsed beside `--check-draft-metric`, line 4762). `yes` without the check tool (another arm than `tool_use`, no
   `--rich-tools yes`, a `--comparison` or `--tool-subset` run), or with the
   CLI backend (its loop runs as one Claude Code process through `toolLoopRunner` and cannot stop between turns), is a
   usage error. With `yes`, `acceptedDraftOf` returns `call.input["draft"]` (the exact string) when the call is
   `window_check_draft` and its result JSON has `"accepted": true`. The run record (result.json) gets
   `accept_on_check: true` only when on. `kWindowCheckDraftBehaviourVersion` is unchanged (the handler does not change).

## Technical Context

**Language/Version**: C++20
**Primary Dependencies**: mg_core (orchestration, ai tool loop), mg_real_validation (tests/tools)
**Storage**: run folder records (result.json, answers.jsonl); fields added only when the option is on
**Testing**: mg_core_tests (full_song_check), mg_qt_tests (fs route tests over mg_real_validation, scripted local mock)
**Target Platform**: Windows x64, Linux and macOS dev
**Project Type**: desktop application with an experiment harness
**Performance Goals**: one request fewer per accepted attempt
**Constraints**: mocks only in tests; no provider call; Qt-free core
**Scale/Scope**: about 3 h (MG-1342); MG-1342-d (arm D) held

## Constitution Check

- Qt-free core: the hook and records are in src/orchestration. PASS
- Offline, consent, no silent fallback or resend: no new send path; the option only removes a request. PASS
- Mocks never count as real models; tests use the scripted mock. PASS
- Replay unchanged: option absent = off; record fields only when on. PASS
- No metric registry rows, nothing the CHART reads. PASS
- Study protocol: the option is off by default; using it in a registered arm is research's protocol decision (noted in
  the report). PASS

## Project Structure

```text
include/midigenesis/orchestration/full_song_workflow.h   FullSongOptions::acceptedDraftOf, WindowAttempt::fromCheck
src/orchestration/full_song_workflow.cpp                  tool arm: stopAfterTool wrapper, text from the check
src/orchestration/fullsong_records.cpp                    answer_source "check", from_check
tests/tools/real_validation.cpp                           --accept-on-check, acceptedDraftOf for window_check_draft
tests/core_standalone/full_song_check.cpp                 core cases (scripted provider)
tests/workspace/CMakeLists.txt                            backlog.cap_0056.ac02_accept_on_check_harness_takes_the_ch
tests/qt/fs/fsd_same_call.cpp + tests/qt/CMakeLists.txt   harness case backlog.cap_0056.ac02_accept_on_check_cli
```

## Splits

- MG-1342 (about 3 h): AC-2 as above.
- MG-1342-d (held): AC-1, the arm-D planner route (design-gap-routes.md section 3), after the ruling; it would depend on
  MG-1109 (scoped request builder) and MG-1061 (RegionContext).

## Complexity Tracking

None.
