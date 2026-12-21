# Tasks: MG-3081 zoom frame budget

**Input**: [spec.md](spec.md), [plan.md](plan.md)

## Phase 1: Setup

- [X] T001 Write the measurement in tests/tools/zoom_frame_budget_check.cpp and register `gui.zoom_frame_budget` in tests/performance.cmake (FR-002, FR-003)

## Phase 2: User Story 1 - zoom out over a very large song (P1)

- [X] T002 [US1] Measure before the change and record it in specs/3081-mg-3081-bundled-rr04-0029/research.md
- [X] T003 [US1] Look up a track's style once in src/pianoroll/palette.cpp (FR-001, FR-004)
- [X] T004 [US1] Fill notes and velocity bars directly into a kept picture: src/gui/pixel_fill.*, pianoroll_raster.cpp, velocity_lane.cpp, timeline_view.cpp (FR-001, FR-004)
- [X] T005 [US1] Pixel identity check `framedPaintMatchesDirect` in tests/gui/test_layered_roll_raster.cpp (FR-004, SC-003)
- [X] T006 [US1] Measure after the change; record it in research.md and docs/lab/engineering/rounds/round3/performance/measured-results.md (SC-001)

## Phase 3: Close

- [X] T007 Planted failures: a skipped zoom step, a slow frame, a wrong pixel; see each fail, revert (SC-002)
- [X] T008 Run `gui.zoom_frame_budget`, `core.pianoroll_*`, `test_layered_roll_raster` and `backlog.cap_0010.*` (SC-001, SC-003)

**Order**: T001, T002, then T003 to T005; T006 to T008 last. **First useful part**: all of User Story 1.
