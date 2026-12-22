# Tasks: MG-3314 Edit impact review

**Input**: [spec.md](spec.md), [plan.md](plan.md), [data-model.md](data-model.md), [contracts/edit-impact.md](contracts/edit-impact.md)

## Phase 1: Setup

- [X] T001 Declare ImpactTarget, FieldCounts, TrackImpact, ImpactChange, Doubling, EditImpact, `editImpact` and `checkEditImpact` in include/midigenesis/orchestration/edit_impact.h

## Phase 2: User Story 1 - exact counts (P1)

- [X] T002 [US1] Implement the per-track note counts by stable id and field (onset, length, pitch, velocity, articulation, lock) and the controller counts keyed by (tick, type, number) in src/orchestration/edit_impact.cpp

## Phase 3: User Story 2 - outside the target and locks (P1)

- [X] T003 [US2] Implement the non-target change list (inside = target track and start in [start, end) on either side) and the lock change list (before-side track lock, note lock, notes region lock) in src/orchestration/edit_impact.cpp

## Phase 4: User Story 3 - doublings (P2)

- [X] T004 [US3] Implement new doublings (same onset, pitch distance a multiple of 12, other non-drum track, pair not doubled before), `summary()` and the oracle `checkEditImpact` (rules counts, outside_target, locks, doublings) in src/orchestration/edit_impact.cpp
- [X] T005 [US1] [US2] [US3] Write tests/core_standalone/edit_impact_check.cpp (velocity swap, controller add + pitch change, non-target Bass change, locked note, region lock, new and old doublings, empty target, read-only inputs; three planted faults refused) and register `core.edit_impact` in tests/candidate_comparison.cmake

## Phase 5: User Story 4 - reject keeps the selection (P2)

- [X] T006 [US4] Add slot `rejectKeepsTheSharedSelection` to tests/gui/test_composer_workbench.cpp: Studio 2.0 shell, set one track, active track, two notes and bars 1-2 in the shared selection, generate, select a proposal, focus Reject and press Space; the proposal is gone, the selection is unchanged and the focus is in the workbench; a planted changed selection is refused by the test's comparison

## Phase 6: User Story 5 - existing audition proof (P3)

- [X] T007 [US5] Run `^core\.ab_audition$` (MG-500) as the AC-1 proof; no code change

## Phase 7: Polish

- [X] T008 Build `mg_core_tests test_composer_workbench` and run `^(core\.edit_impact|core\.ab_audition|test_composer_workbench)$` through the test token (Qt test offscreen)

## Dependencies

T001 → T002 → T003 → T004 → T005; T006 and T007 are independent of T001-T005. MVP = US1 + US2.

## Phase 8: Convergence

- [ ] T009 Name in contracts/edit-impact.md the "changed: other" label for a note whose only differences are outside the six counted fields (motif, release velocity) per FR-001 (unrequested)
- [ ] T010 State in contracts/edit-impact.md that the offscreen test checks the focus only when the window is active (an offscreen window may have no focus widget) per FR-007 (partial)
