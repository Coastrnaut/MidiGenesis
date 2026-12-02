# Implementation Plan: MG-557 Autonomous workflow

**Branch**: `worktree-agent-ad2e94b6b074f298b` | **Date**: 2026-12-01 | **Spec**: [spec.md](spec.md)

## Summary

Journey `autonomous` (`tests/tools/task_harness/journeys_autonomous.cpp`): untimed setup stores the mode fixture song
on main, creates `draft-auto` and an autonomous session on it. Timed: View > Composer workbench; Run policy tab:
Autonomous, request limit 4 typed, Apply; Run controls tab: Start; MOCK agent: before each simulated request
`orch::AutonomousMode::admit`, then a `ws::RequestJournal` intent (nothing sent), task moves, bass results staged on the
draft, stop at the first refusal; Run controls: Cancel, confirmation Yes; MOCK agent tries once more (refused); gap step
for the session's own Promote (owner MG-369); Edit > Merge from branch: source `draft-auto`, Prepare, Merge.

## Technical Context

**Language/Version**: C++20 (MSVC /W4 /WX)
**Primary Dependencies**: MG-552..556 harness and helpers; mg_gui (RunPolicyPanel, SessionControlsBar via
WorkspacePanelHost; MergeDialog via Edit menu); mg_core orchestration and workspace (SessionService, AutonomousMode,
RequestJournal, candidate storage) for setup and the MOCK agent only
**Testing**: smoke (all journeys), `usability.autonomous_record`
**Constraints**: offline, no provider, nothing sent; -j 6

## Constitution Check

| Principle | Status |
|---|---|
| II Core Qt-free | Pass (test tool only) |
| III No unapproved calls / no hidden fallback | Pass: admission before every simulated request; counts checked against the limit and after cancellation |
| V Mocks never real | Pass: MOCK steps labelled; request intents are journal records only |
| Studio 2.0 human control | Pass: main checked after every step; promotion by the person only |

## Design

- Requests: `journalRequests()` = `AutonomousMode::usage().requests` (journal attempts of the session).
- Cancellation: the Run controls' confirmation (QMessageBox Yes) answered by the dialog handler.
- Promotion: MergeDialog handler chooses the draft in `mergeSource` (combo), clicks `mergePrepare`, then `mergeCommit`.
- Oracles and acceptance as in the spec; evidence lists the request log ("admitted (journal intent only; nothing sent)",
  "refused (orch.auto.limit / orch.session.closed)").

## Project Structure

```text
tests/tools/task_harness/journeys_autonomous.cpp, harness.h, main.cpp; tests/usability.cmake
docs/round3/evaluation/task-success.md (MG-557), docs/round3/research/autonomous-workflow.md
.autonomy/evidence/MG-557/
```

## Complexity Tracking

None.
