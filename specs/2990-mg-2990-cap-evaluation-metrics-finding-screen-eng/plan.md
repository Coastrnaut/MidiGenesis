# Implementation Plan: MG-2990 Findings screen: bar anchor and fix status

**Branch**: `feat/spec-ahead-10` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/2990-mg-2990-cap-evaluation-metrics-finding-screen-eng/spec.md`

## Summary

Add a read-only, opt-in fix status to the MG-472 findings view: for a finding shown in a view built on revision R
(MG-2526), compare its cited notes at R and at the branch head, walk the branch history for the first revision in which
a cited note is gone, and print the anchor with R.

## Technical Context

**Language/Version**: C++20 | **Primary Dependencies**: mg_core `orchestration` (agent_findings), `workspace` (service history and snapshots) | **Storage**: read only

**Testing**: CTest; check program `findings_fix_status_check` with modes `fixed` and `planted`, modelled on `findings_revision_link_check` (tests/agent_insight.cmake:101-110)

**Target Platform**: Windows x64 of record; Linux and macOS | **Project Type**: Qt-free core library

**Performance Goals**: 64 findings x 50 revisions under 1 s (one history walk shared by all findings of a view)

**Constraints**: `buildFindingsView`, `FindingsView::text`, `AgentFinding::text`, `resolveFindingAt`, `findingsViewStale` unchanged; nothing recomputed or stored; no provider; Qt-free

**Scale/Scope**: about 2 h (agent findings panel display is a studio window split)

## Constitution Check

II PASS (deterministic walk); V PASS (planted mode); VI PASS (no measurement claims; status rests on cited note ids); offline PASS. Post-design PASS.

## Files (opened and checked)

| File | Change |
|------|--------|
| `include/midigenesis/orchestration/agent_findings.h` | add `enum class FixKind { Present, PartlyRemoved, Removed, CannotTell }`, `struct FixStatus { FixKind kind; std::vector<StableId> removed; std::string removedAt; bool beyondCap; std::string reason; std::string text() const; }`, `std::string anchorText(const AgentFinding&)` and `Result<std::vector<FixStatus>> findingFixStatus(ws::WorkspaceService&, const FindingsView&)` (one status per finding, view order) |
| `src/orchestration/agent_findings.cpp` | implement: `NavigationTarget` notes at R from `resolveFindingAt(song, view.revision, f)` (existing, MG-2526); head notes from `resolveFindingAt(song, headRevision, f)`; removal revision from `historyFrom`/`history` (`include/midigenesis/workspace/service.h:308-311`, newest first; reversed, cut at R, capped at 500) with `snapshotAt` per revision checked for the missing ids |
| `tests/core_standalone/findings_fix_status_check.cpp` (new) | `fixed`: session with a critic finding on Bass bar 6 citing note 12; edit another track, then delete note 12; statuses present -> removed at the deleting revision; anchor unchanged; finding without notes -> cannot tell; `planted`: a status computed with the head equal to R must be rejected |
| `tests/agent_insight.cmake` | after line 110: program and tests `backlog.mg_2990.ac01_anchor_fix_removed`, `backlog.mg_2990.ac01_planted` |

## Design

- Head revision: `history(view.branch, 1)`; when it equals R every finding with notes is Present.
- Walk: `historyFrom(branch, head, 500)` newest first until R is reached; reversed, each revision's score is checked once for all missing ids of all findings (shared cost).
- R missing from storage -> CannotTell "recorded revision not available"; R not on the branch's first-parent line -> CannotTell "recorded revision not on this branch".
- Anchor: "Bass, bar 6 (recorded at revision 1a2b3c4d)" using the first 8 characters of R; whole song unchanged.

## Planted faults

- `planted` mode feeds the check a status built with head := R (the MG-2526-only behaviour) and requires the comparison to report "fact present" as wrong for the deleted note.

## Complexity Tracking

None.
