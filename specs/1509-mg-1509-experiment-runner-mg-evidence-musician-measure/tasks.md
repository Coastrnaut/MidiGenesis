# Tasks: The same passage of two candidates, with a switch between them (MG-1509)

**Input**: [spec.md](spec.md), [plan.md](plan.md). The work was on main before this list. Boxes are open for the independent
reader; the log is gate 43's `test-product.log` (see plan.md) or a later gate's.

## User Story 1 - Compare one passage (P1)

- [ ] T001 [US1] Chosen bars repeat and neither song changes: `setLoopRegion` in `src/gui/ab_audition_controller.cpp`, the fields in `src/gui/ab_audition_panel.cpp`; `tests/gui/test_loop_region_audition.cpp`, `tests/core_standalone/loop_region_check.cpp`. Tests `test_loop_region_audition`, `core.loop_region`.
- [ ] T002 [US1] A switch keeps the bars and the playback: `switchTo` in `src/gui/ab_audition_controller.cpp`; `exactLoopNoUnrelatedChanges` in `tests/gui/test_loop_region_audition.cpp`. Test `test_loop_region_audition`.
- [ ] T003 [US1] Two stored candidates as side A and side B: `setSideA` in `src/gui/compare_dock.cpp`; `compareDockSideA` in `tests/gui/test_ab_audition.cpp`. Test `test_ab_audition`.

## Dependencies

T002 rests on T001; T003 is independent.
