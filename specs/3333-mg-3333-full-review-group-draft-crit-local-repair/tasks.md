# Tasks: Resolved only when the bars changed as requested (MG-3333)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/round-resolution.md

## Phase 1: Setup

- [x] T001 Write RESUME.md in specs/3333-mg-3333-full-review-group-draft-crit-local-repair/

## Phase 2: User Story 1 - resolved only when the bars changed as requested (P1)

Goal: only real repairs count. Independent test: core.reviewer_dashboard, test_reviewer_dashboard_panel

- [x] T002 [US1] Declare RoundResolution, roundResolution() and NotResolvedFinding, notResolved, notResolvedCount() in include/midigenesis/orchestration/reviewer_dashboard.h (reasons exactly as in data-model.md)
- [x] T003 [US1] Implement roundResolution in src/orchestration/reviewer_dashboard.cpp: note diff by stable id, onset bar from the holding version (1-based, in [bar, bar + bars - 1]), track filter for kind "track", |deviationAfter| < |deviationBefore|
- [x] T004 [US1] In buildReviewerDashboard (src/orchestration/reviewer_dashboard.cpp) read the round's candidate version and its before version (previous kept round of the same task and loop in record order, else the candidate's first parent) with snapshotAt; one entry per citation key, first resolving round wins, else the first round's reason; NotResolvedFinding::text(), countsText() and text() list them
- [x] T005 [US1] Show not-resolved rows ("not counted as resolved", accessible text = NotResolvedFinding::text()) in src/gui/reviewer_dashboard_panel.cpp
- [x] T006 [US1] Update tests/core_standalone/reviewer_dashboard_check.cpp: the synthetic round without a version is now not resolved ("the round stored no version to compare"); add stored versions on a draft branch for a real repair (resolved), a change outside the bars, a worse deviation, a second kept round compared with the first, a track finding whose track was not changed, and a round naming a revision that does not exist ("the round's versions cannot be read")
- [x] T007 [US1] Extend tests/gui/test_reviewer_dashboard_panel.cpp only if its expectations on the "no longer flagged" rows change; otherwise record that it passes unchanged

## Phase 3: Polish

- [x] T008 Build mg_core_tests and mg_studio_tests through the token; run the quickstart regex; record results in quickstart.md
- [x] T009 Delete RESUME.md

## Dependencies

T002 -> T003 -> T004 -> T005/T006 -> T007 -> T008.

## Implementation strategy

Single story; core first, then panel.
