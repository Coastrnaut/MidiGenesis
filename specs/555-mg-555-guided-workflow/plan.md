# Implementation Plan: MG-555 Guided workflow

**Branch**: `worktree-agent-ad2e94b6b074f298b` | **Date**: 2026-12-01 | **Spec**: [spec.md](spec.md)

## Summary

Journey `guided` (`tests/tools/task_harness/journeys_guided.cpp`): untimed setup stores the 20-bar mode fixture song
(`tests/core_standalone/session_mode_fixture.h`) on main and creates a guided session with the fixture plan through
`orch::SessionService` on the studio's own workspace store. Timed: View > Composer workbench, Approvals tab, approve the
plan; MOCK agent step (scripted: song-wide tasks succeed, three bass tasks each store one candidate through
`orch::storeIngestedCandidate`, moved to waiting-approval via `orch::GuidedMode::transition`); Refresh, approve candidate
1, reject candidate 2; Ctrl+Q; reopen; Approvals tab, approve candidate 3. Oracles read main from the workspace service
and decisions from the store (`orch::sessionDecisions`).

## Technical Context

**Language/Version**: C++20 (MSVC /W4 /WX), Python 3.10+
**Primary Dependencies**: MG-552..554 harness; mg_gui (ApprovalInboxPanel in the AI composer via WorkspacePanelHost);
mg_core orchestration (SessionService, GuidedMode, candidate storage) for setup and the MOCK agent only
**Storage**: the studio's song workspace (one SQLite store shared with the studio's services)
**Testing**: smoke (all journeys), `usability.guided_record`
**Constraints**: offline, no provider; -j 6 (lead)

## Constitution Check

| Principle | Status |
|---|---|
| II Core Qt-free | Pass (test tool only) |
| III / V Mocks never real | Pass: agent steps labelled MOCK, method `mock`, no provider object |
| VI Honest | Pass: decisions read back from the database after reopen |
| Studio 2.0 human control | Pass: main changes only via the person's approvals; checked after every step |

## Design

- Setup: `doc->setComposition(mgtest::modeSong())` + flush; `SessionService sessions(store, ids)`; `createModeSession(...,
  Guided, "main")`; record session id.
- `approvalsTab(h)`: AI composer tabs; click when the tab rect is inside the bar, else Ctrl+Tab on the tab widget
  until current (counted); the panel is found by object name `approvalInboxPanel`.
- `selectRow(panel, predicate)`: click the tree item's visual rect for the inbox item matching the predicate (kind Plan
  or candidate hash).
- MOCK step: GuidedMode over the studio's workspace service and a fresh SessionService; move song-wide tasks to
  succeeded and three bass tasks to waiting-approval with one candidate each (fixture `produceCandidate`).
- Oracles: `mainHead(h)` = `workspaceService()->snapshot("main")` token; decisions count/choices/actor; observation of
  the studio's displayed head after approvals (reported in the step detail, not an acceptance condition).
- Acceptance: `main_only_when_authorized`, `decisions_saved`.

## Project Structure

```text
tests/tools/task_harness/journeys_guided.cpp, harness.h, main.cpp; tests/usability.cmake
docs/round3/evaluation/task-success.md (MG-555), docs/round3/research/guided-workflow.md
.autonomy/evidence/MG-555/
```

## Complexity Tracking

None.
