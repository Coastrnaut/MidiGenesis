# Implementation Plan: MG-454 Approval inbox

**Branch**: `454-mg-454-approval-inbox` (worktree branch `worktree-agent-aa5f99a4c8f0de530`) | **Date**: 2026-12-01 | **Spec**: [spec.md](spec.md)

## Summary

A Qt-free read model and action helper in `mg_core` (`include/midigenesis/orchestration/approval_inbox.h`,
`src/orchestration/approval_inbox.cpp`). `buildApprovalInbox(song, sessions)` reads every open MG-359 session:
plan items (guided/collaborative sessions whose current plan digest has no approval: `planChoiceFor`), patch items
(MG-363 candidates of tasks in `WaitingApproval` not named by a patch decision: `sessionDecisions`), milestone items
(MG-368 `CollaborativeMode::status` milestones in `Review`). Each item carries stage (`stageForTaskKind`), task region,
tracks touched (from the stored patch on the base version), provenance and stale state (base token vs the session
branch head), and is sorted by stage, scope, queue, time. `ApprovalInboxActions::decide` re-reads the inbox (refuses
`orch.inbox.gone`), then calls the existing decisions: `decidePlanFor`, `decideCandidate` with a `DocumentBridge` on the
session's branch and the mode's area, or `CollaborativeMode::decideMilestone`. `compareCandidates(a, b)` loads two
stored candidates (or one vs its base) and reports exact patch operation differences and measures. The undocked Qt
`ApprovalInboxPanel` lists items as text rows with Approve (Alt+A), Reject (Alt+R), Compare (Alt+C), Refresh.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX; Qt 6 Widgets for the panel.

**Primary Dependencies**: MG-359 SessionService, MG-363 candidate store (`listCandidates`, `loadCandidate`), MG-367
guided helpers (`planDigest`, `planChoiceFor`, `sessionDecisions`, `checkPersonDecision`, `decidePlanFor`,
`decideCandidate`), MG-368 `CollaborativeMode`, MG-327 `DocumentBridge`.

**Storage**: none new: decisions are the existing MG-338 decision records and `mode.decision` events.

**Testing**: `core.approval_inbox` (Qt-free): guided + collaborative sessions on the shared mode fixture; plan items,
ordering oracle, fields, refusals (agent, system, gone), durable decisions, stale candidate refused then rejected,
compare exact differences with no stored records, reopen identical, no attempts. `test_approval_inbox_panel`
(offscreen): names, row texts, Alt+A/Alt+C/Space on Reject, reopen.

**Performance Goals**: bounded by session/task counts (MG-358 limits); no measured target claimed.

**Constraints**: Qt-free, no network, person-only decisions.

## Constitution Check

| Principle | Status |
|---|---|
| II Qt-free core | Pass. |
| V Test-first | Pass: red phase. |
| VI Honest claims | Pass: measures labelled as estimates; unknown kept unknown; mock labelled. |
| VII Provenance | Pass: S812 registered; S310 reused. |
| Studio 2.0 (person approvals, compare-and-commit, no request) | Pass: reuses the mode decisions. |

Post-design re-check: pass.

## Project Structure

```text
include/midigenesis/orchestration/approval_inbox.h, src/orchestration/approval_inbox.cpp
src/gui/approval_inbox_panel.{h,cpp}
tests/core_standalone/approval_inbox_check.cpp, tests/composer_review.cmake, tests/gui/test_approval_inbox_panel.cpp
docs/round3/research/mg-454-approval-inbox.md, docs/research/*, docs/round3/ux/capability-map.md
```

## Thread and transaction boundaries

Reads open one snapshot at a time (released before listing candidates, as the collaborative status does). Each
decision is the existing single transaction of its mode. UI thread only.

## Complexity Tracking

None: no new persistence or decision path.
