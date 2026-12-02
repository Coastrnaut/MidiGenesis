# Implementation Plan: MG-556 Collaborative workflow

**Branch**: `worktree-agent-ad2e94b6b074f298b` | **Date**: 2026-12-01 | **Spec**: [spec.md](spec.md)

## Summary

Journey `collaborative` (`tests/tools/task_harness/journeys_collaborative.cpp`): untimed setup stores the mode fixture
song on main, creates draft branch `draft-1` and a collaborative session on it. Timed: View > Composer workbench;
Approvals tab: approve the plan; Run policy tab: Collaborative, Suggest milestones, Apply; MOCK agent finishes the
first milestone's tasks; Approvals tab: Refresh, approve that milestone; MOCK agent works the second milestone (bass
candidates staged on the draft through `orch::RunPolicyService::stage`); Ctrl+Q; reopen; Approvals tab: approve the
second milestone; later milestones stay unapproved. Oracles: main unchanged at every step; draft one version per staged
result; draft head and stagings identical across the reopen.

## Technical Context

**Language/Version**: C++20 (MSVC /W4 /WX)
**Primary Dependencies**: MG-552..555 harness and helpers; mg_gui (RunPolicyPanel, ApprovalInboxPanel via
WorkspacePanelHost); mg_core orchestration (SessionService, CollaborativeMode, RunPolicyService, candidate storage) for
setup and the MOCK agent only
**Testing**: smoke, `usability.collaborative_record`
**Constraints**: offline, no provider; -j 6

## Constitution Check

| Principle | Status |
|---|---|
| II Core Qt-free | Pass (test tool only) |
| V Mocks never real | Pass: MOCK steps labelled, method `mock` |
| VI Honest | Pass: draft and stagings read back from the database after the reopen |
| Studio 2.0 human control | Pass: main checked at every step; draft is the only target of agent work |

## Design

- Shared: move the guided journey's inbox helpers (`inbox`, `selectItem`, `decide`) to `journey_helpers.h` as inline
  functions; the guided journey keeps its behaviour.
- Milestones come from the Run policy panel's suggestion; the journey reads the applied milestones from
  `orch::CollaborativeMode::status` to know which tasks the MOCK agent works in each milestone.
- MOCK agent per milestone: tasks whose key starts with `bass@` get a candidate (`mgtest::produceCandidate` on
  `draft-1`) and `RunPolicyService::stage`; other tasks are moved to succeeded through `CollaborativeMode::transition`.
- Oracles: `head("main")`, `head("draft-1")`, version counts via `history`; `orch::sessionStagings` before closing and
  after reopening; milestone states via `CollaborativeMode::status`.
- Acceptance: `draft_persists`, `main_protected`.

## Project Structure

```text
tests/tools/task_harness/journeys_collaborative.cpp, journey_helpers.h, journeys_guided.cpp (helpers moved),
harness.h, main.cpp; tests/usability.cmake
docs/round3/evaluation/task-success.md (MG-556), docs/round3/research/collaborative-workflow.md
.autonomy/evidence/MG-556/
```

## Complexity Tracking

None.
