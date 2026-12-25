# Implementation Plan: A cut-off or empty Claude Code reply is a typed failure, never a complete answer

**Branch**: `spec/t1-cli-cutoff` (MG-4619) | **Date**: 2026-12-24 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/4619-mg-4619-cli-cut-off-reply-refused/spec.md`; research R170 (callers) and
R174 (per-caller checks), both under `C:/GIT/MidiGenesis-tmp/research-r/`.

## Summary

The Claude Code stream reader stops inventing an end-of-turn stop and fails an empty success reply as `cli.empty_reply`.
The Claude Code verb transport refuses max_tokens and context-window replies as `route.cli.reply_cut_off` (the API route's
rule) and names empty replies `route.cli.reply_empty`, carrying the stop reason up. The Proof E writer refuses a cut song
before the draft commit. Proof E repair refuses a shorter block when no stop was reported. The studio call record keeps the
stop reason. Ask marks an answer with no reported ending. The factory holds a song with no reported ending and no END OF SONG
line as truncated. The tool loop handles the "not reported" case. Nothing is resent, and no new copy of reply text is stored.

## Technical Context

**Language/Version**: C++20 (MSVC primary; GCC/Clang for Linux and macOS CI)

**Primary Dependencies**: mg_core (Qt-free: `src/ai`, `src/ai/provider`, `src/ai/factory`, `src/orchestration`); Qt 6 Widgets
for `src/gui` and `src/qt`

**Storage**: the studio call record `calls.jsonl` (`mg.studio_cli_call/1`) and the Proof E run events, both append-only, plus
the existing reply `.txt` file (unchanged)

**Testing**: CTest. Qt tests run offscreen (`tests/qt/test_claude_cli_stream.cpp`, `tests/qt/test_claude_cli_studio_route.cpp`,
`tests/gui/test_verb_reply_kept.cpp`, `tests/gui/test_mg4048_verb_reply_refused.cpp` regression). Core tests:
`tests/core/test_proof_e_flow.cpp`, `tests/core_standalone/factory_run_check.cpp`, `tests/core_standalone/role_tool_use_check.cpp`.
Synthetic streams are replayed by `tests/tools/fake_claude_cli.cpp` (`FAKE_CLAUDE_FIXTURE`).

**Target Platform**: Windows x64 (record), Linux and macOS (development CI)

**Project Type**: desktop studio plus Qt-free core library

**Performance Goals**: no measurable change. Each added check is one pass over the reply text, and the repair length compare
reads one block.

**Constraints**: mg_core stays Qt-free; no automatic resend; no silent switch; no new raw-text storage; changed texts wait for
the owner's yes; Windows outputs unchanged except the fields named here.

**Scale/Scope**: 8 source files, about 7 test files and 2 new synthetic fixtures

## Constitution Check

| Principle | Check | Result |
|---|---|---|
| I Native toolchains | C++/CMake only; no new scripting | pass |
| II Local-first, offline, deterministic core | core changes are pure functions over text; no network; the tests use the fake CLI only | pass |
| III Safe optional integrations | Claude Code stays opt-in and announced; no silent fallback or switch (FR-012) | pass |
| IV Verified MIDI correctness | a cut song never reaches a draft (FR-007) | pass |
| V Proportionate verification | one plant per FR, each turning a named test red | pass |
| VI Honest quality | a cut or empty reply is never called complete or declined | pass |
| VII Provenance and privacy | the record gains hashes, codes and the stop reason only, no new text copy (FR-013) | pass |
| Studio 2.0 | the paid reply stays visible and is never applied; no auto-resend; draft branch untouched on refusal | pass |

Post-design re-check: unchanged, pass.

## Design by FR (placement follows R174)

| FR | Where | Change |
|---|---|---|
| FR-001 | `src/ai/provider/claude_cli_stream.cpp:489-495` | drop the `"end_turn"` default; raw "" → `StopReason::None`, `stopReasonInferred = true` |
| FR-002 | same function, after `resp.text` is set | ok + whitespace-only text + no tool calls + stop not MaxTokens/ContextWindowExceeded → `fail(MalformedResponse, "cli.empty_reply", …)`, `retryable=false`, usage kept; an empty cut reply stays ok (keeps `factory_truncated_empty.jsonl` held `truncated` in `cli.factory_cli_route`, tests/cli/factory/test_factory_cli_route.cpp:305-310) |
| FR-003 | same function | no change for max_tokens/context (no `normalizeResponse` in `claude_cli_provider.cpp`) |
| FR-004 | `src/gui/cli_verb_transport.cpp:121-130`; field in `src/gui/ai_verb_transport.h` | ok + MaxTokens/ContextWindowExceeded → ok=false, `route.cli.reply_cut_off`, T1; `reply` kept as shown-never-applied; new `stopReasonRaw`, `stopReasonInferred` |
| FR-005 | same transport | failure code `cli.empty_reply` → `route.cli.reply_empty`, T2; the panel's existing "did not complete" path shows it |
| FR-006 | `src/qt/cli_studio_route.cpp` `studioCliCallRecord` (:848) and the caller (:819-822) | add `stop_reason`, `stop_reason_inferred`; `failure_code` `route.cli.reply_cut_off` for a cut ok reply |
| FR-007 | `include/midigenesis/ai/verbs.h` `VerbCheck` (new `cutOff`), set in `src/ai/verb_reply.cpp` Create; check in `src/orchestration/sentence_song.cpp:262` before the commit at :271 | outcome `cut_off`, code `proof_e.reply_cut_off`, T3, `endRun`, no commit, no repair |
| FR-008 | `include/midigenesis/orchestration/chart_patch.h` `Dispatch` (new `stopReported`, default true); set in `src/gui/brief_editor.cpp:700-730`; check in `src/orchestration/chart_repair.cpp` after :432 | stop not reported and reply block length < sent block length → `refuseAttempt("chart.repair.reply_cut_off", T4)`; both lengths are summed from the rows as written, so a refused pitch (`Q4 4`) still counts its length |
| FR-009 | `src/gui/ai_verb_panel.cpp` Ask branch (after :706) | `stopReasonInferred` → append T5 below the answer |
| FR-010 | `src/ai/factory/factory_run.cpp` `StreamFacts` + `classify` (:270-280, :1221) | ok + stream facts say not reported + no `END OF SONG` line → `{"truncated","held","",T6}`; planted answers with no stream are unchanged |
| FR-011 | `src/ai/provider/toolloop.cpp:162` and the final-turn check at :304 | add `case StopReason::None:` next to EndTurn/StopSequence; at :304 accept `None` beside EndTurn/StopSequence |
| FR-012 | all of the above | no new send call on any refusal; tests count fake CLI starts (`programStarts()` in test_verb_reply_kept) |
| FR-013 | `cli_studio_route.cpp`, `sentence_song.cpp`, `chart_repair.cpp` | records hold codes, hashes and stop reasons only |

"Not reported" means the raw stop reason is empty. `StopReason::Unknown` (a reported value we don't know) is not
"not reported" and keeps today's handling.

## Project Structure

### Documentation (this feature)

```text
specs/4619-mg-4619-cli-cut-off-reply-refused/
├── spec.md
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/cli-cut-off.md
├── checklists/
└── tasks.md            (speckit-tasks)
```

### Source Code (repository root)

```text
include/midigenesis/ai/verbs.h                    VerbCheck.cutOff
include/midigenesis/orchestration/chart_patch.h   Dispatch.stopReported
src/ai/provider/claude_cli_stream.cpp             FR-001, FR-002
src/ai/provider/toolloop.cpp                      FR-011
src/ai/verb_reply.cpp                             FR-007 (cutOff)
src/ai/factory/factory_run.cpp                    FR-010
src/orchestration/sentence_song.cpp               FR-007
src/orchestration/chart_repair.cpp                FR-008
src/gui/ai_verb_transport.h, cli_verb_transport.cpp   FR-004, FR-005
src/gui/ai_verb_panel.cpp                         FR-009
src/gui/brief_editor.cpp                          FR-008 (Dispatch.stopReported)
src/qt/cli_studio_route.cpp                       FR-006
tests/fixtures/claude_cli/max_tokens.jsonl, empty_result.jsonl (new, synthetic) + README.md rows
tests/qt/test_claude_cli_stream.cpp, tests/qt/test_claude_cli_studio_route.cpp
tests/gui/test_verb_reply_kept.cpp
tests/core/test_proof_e_flow.cpp
tests/core_standalone/factory_run_check.cpp, role_tool_use_check.cpp
```

**Structure Decision**: existing layout; no new targets. New tests are cases in existing executables, so CMake lists change
only if a fixture needs registering.

## Complexity Tracking

None. Two fields are added to existing contracts (`VerbSendResult`, `Dispatch`, `VerbCheck`, the call record) because R174
needs the stop signal to reach callers that cannot see it today.
