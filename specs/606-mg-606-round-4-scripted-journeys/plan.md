# Implementation Plan: MG-606 Round 4 scripted journeys

**Branch**: `606-mg-606-round-4-scripted-journeys` | **Date**: 2026-12-02 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/606-mg-606-round-4-scripted-journeys/spec.md`

## Summary

Add eight Round 4 journeys to the MG-552 task success harness (`tests/tools/task_harness`) in one new file,
`journeys_round4.cpp`, registered from `main.cpp` through `registerRound4Journeys`. Each journey drives the real
Studio 2.0 window offscreen with synthetic input and ends with oracles over the connection state, the mocks' counters
and the committed song workspace. All providers are mocks at the seams the Round 4 integration test already uses
(`StudioAiConnection::setModelsPortFactory`, `setDetectPorts`, `ProviderFactory::setAdapterBuilder/setObserver`, the
loopback `mgtest::MockHttpServer`). Two small harness changes: a per-journey credential store that keeps what is
written (the Claude journeys need the fake key read back) and treating a modal dialog already handled in the run as
known when it returns to the front. The report schema (`mg.task.success.v1`) and checker are unchanged; a timed
Release record with 3 runs is committed under `.autonomy/evidence/MG-606/` and checked by CTest
`usability.round4_journeys_record` with required acceptance conditions; the counts-only smoke includes the new ids.
`scripts/round4_journeys_report.py` renders `docs/round4/scripted-journeys.md` from the record and checks it is fresh
(CTest `docs.round4_scripted_journeys` and `docs.round4_scripted_journeys_negative`, the script's own `--self-test`; both registered in tests/CMakeLists.txt beside the MG-605 docs checks).

## Technical Context

**Language/Version**: C++20 (MSVC, /W4 /WX), Qt 6 Widgets/Test/Network (harness only); Python 3 standard library

**Primary Dependencies**: `mg_gui` (studio window), `tests/support/mock_http_server.h`, the MG-552 harness

**Storage**: per-run temporary folders (settings, song workspace, journal); record JSON and rendered Markdown committed

**Testing**: CTest `usability.task_success_smoke` (counts-only, extended), `usability.round4_journeys_record`,
`docs.round4_scripted_journeys` (+ `_negative`)

**Target Platform**: Windows x64, offscreen Qt platform only (the harness refuses any other platform)

**Project Type**: test harness extension plus evidence and generated doc

**Performance Goals**: each Round 4 journey run under 60 s offscreen; the smoke stays within its 900 s timeout

**Constraints**: no real provider, no non-loopback connection, never port 1234; the core stays Qt-free (no core
change); timed runs refuse to start while another benchmark/harness runs

**Scale/Scope**: 8 journeys, 3 recorded runs each

## Journeys (ids and paths)

| Id | Launch | Path | Key oracles / acceptance |
|---|---|---|---|
| `r4_start_offline` | legacy (no song) | launch rule shows the start screen -> Compose offline | composing state, offline announced, 0 contacts (`nothing_contacted`) |
| `r4_claude_connect` | workspace | File > Start screen... -> Compose with AI -> (MOCK loopback without model) -> Connect Claude -> fake key -> Connect | connected newest MOCK Opus, key only in the run store, consent recorded (`connected_with_consent`) |
| `r4_local_detect` | workspace | File > Start screen... -> Compose with AI -> local model offer -> Use local model | local target, derived context, only the mock port contacted (`loopback_only`) |
| `r4_fallback` | workspace | ... Connect with a failing MOCK model list -> announced -> Continue offline | one announcement, model list asked once, offline mode (`fallback_announced_once`) |
| `r4_ai_song` | workspace | connect local MOCK (untimed) -> brief -> Ask AI for a plan -> Approve plan and generate -> approve one change | main unchanged before approval, new committed version after (`main_unchanged_until_approval`) |
| `r4_tool_loop` | workspace | connect MOCK Claude (untimed) -> brief -> plan -> approve -> generation with tools | tools switch on by default, requests offered tools, a tool result followed, log says tool loop, proposals staged, main unchanged (`tool_loop_offered`) |
| `r4_tabs` | workspace | Ctrl+Tab, open a panel in Panels, Ctrl+Tab back | song/revision/transport unchanged, panel opened with its help header |
| `r4_review` | workspace | Ctrl+4 Review (Approvals), Ctrl+5 History, back with Ctrl+4 | sections reached, revision unchanged |

The untimed setup of the AI song and tool-loop journeys prepares the connection through the same production seams
the timed connection journeys measure, so those two journeys measure only the song flow.

## Constitution Check

| Principle | Status |
|---|---|
| I Native Windows toolchain | Pass: MSVC/CMake/Qt test executable |
| II Offline deterministic core | Pass: core untouched; mocks only, loopback only, never the owner's LM Studio port |
| III Safe optional integrations | Pass: exercises consent, announced fallback, no resend; nothing real contacted |
| IV MIDI correctness | Not affected |
| V Test-first evidence | Pass: red phase (harness rejects the unknown r4 ids; doc checker rejects the missing record); record and checkers in CTest |
| VI Honest claims | Pass: label "scripted automation of the UI; not a usability result"; mocks labelled; no human result |
| VII Provenance/privacy/license | Pass: fake key text contains "fake"; no paths or e-mail in the record (checker) |
| Studio 2.0 durable composition | Pass: oracles read committed workspace state; approval is the person's |

Re-check after design: unchanged (pass).

## Project Structure

### Documentation (this feature)

```text
specs/606-mg-606-round-4-scripted-journeys/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/round4-journeys.md
├── checklists/requirements.md, checklists/review.md
└── tasks.md
```

### Source Code (repository root)

```text
tests/tools/task_harness/journeys_round4.cpp   # 8 journeys (new)
tests/tools/task_harness/harness.{h,cpp}       # keeping credential store option, known-modal rule, register decl
tests/tools/task_harness/main.cpp              # registerRound4Journeys
tests/usability.cmake                          # sources, smoke ids, record test
scripts/round4_journeys_report.py              # render/check docs/round4/scripted-journeys.md
docs/round4/scripted-journeys.md               # generated, committed
.autonomy/evidence/MG-606/                     # red/green logs, round4-journeys.json record
```

**Structure Decision**: reuse the MG-552 harness and report contract; no parallel framework.

## Complexity Tracking

None.
