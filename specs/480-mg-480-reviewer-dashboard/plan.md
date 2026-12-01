# Implementation Plan: MG-480 Reviewer dashboard

**Branch**: `480-mg-480-reviewer-dashboard` (worktree branch `worktree-agent-aa2062de963221829`) | **Date**: 2026-12-01 | **Spec**: [spec.md](spec.md)

## Summary

A Qt-free read model in `mg_core` (`include/midigenesis/orchestration/reviewer_dashboard.h`,
`src/orchestration/reviewer_dashboard.cpp`). `buildReviewerDashboard(song, sessions, branch)` takes the branch head
snapshot, runs the MG-216 `critique(criticInputFrom(snapshot))` with default options (offline, deterministic), maps
every finding to the song sections it overlaps (sections 1-based from `Section::startBar`), collects review-kind tasks
of every session on that branch and computes per-section coverage (best status; base revision vs head), reads
`critique.round` events of those sessions' tasks (via `critiqueRoundFromJson`) and lists kept-round citations not
measured at this version as "no longer flagged" (match on metric, kind, track, first bar), and lists unknown metrics.
Every count is a method returning the size of its id list. `verifyDashboardFindings` re-checks each unresolved finding
with the MG-374 `verifyFindingCitation`. The undocked Qt `ReviewerDashboardPanel` shows the basis sentence, counts,
coverage, findings and not-measured metrics as text rows, with a branch chooser and Refresh (Alt+U).

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX; Qt 6 Widgets for the panel.

**Primary Dependencies**: `critique`, `criticInputFrom`, `CriticReport` (MG-216), `critiqueRoundFromJson`,
`verifyFindingCitation`, `kMeasurementBasis` (MG-374), `SessionService` (MG-359), `WorkspaceService::snapshot`.

**Storage**: none (read only).

**Testing**: `core.reviewer_dashboard` (Qt-free) on a 20-bar fixture with sections, sessions with review tasks in
different states (one on another branch), kept critique round records written with the MG-374 record codec (one
citing a finding measured now, one citing a finding not present): unresolved findings verified by re-measurement,
counts equal list sizes, coverage oracle, no-longer-flagged listing, unknown metrics separate, empty song, wording scan
(no score/taste words), nothing written. `test_reviewer_dashboard_panel` (offscreen): names, text rows, basis
visible, Refresh.

**Constraints**: Qt-free, no network, no writes, no quality score.

## Constitution Check

| Principle | Status |
|---|---|
| II Qt-free core, deterministic | Pass. |
| VI Honest measurable quality, no unsupported claims | Pass: measurements only, unknowns kept unknown, basis always shown. |
| V Test-first | Pass. |
| VII Provenance | Pass: S866 registered; S807 reused. |

Post-design re-check: pass.

## Project Structure

```text
include/midigenesis/orchestration/reviewer_dashboard.h, src/orchestration/reviewer_dashboard.cpp
src/gui/reviewer_dashboard_panel.{h,cpp}
tests/core_standalone/reviewer_dashboard_check.cpp, tests/agent_controls.cmake, tests/gui/test_reviewer_dashboard_panel.cpp
docs/round3/research/mg-480-reviewer-dashboard.md, docs/research/*, docs/round3/ux/capability-map.md
```

## Thread and transaction boundaries

Read snapshots only; the critic runs on the caller's thread (bounded by the score; the panel runs it on Refresh).

## Complexity Tracking

None.
