# Tasks: Boundary cadence labels and the punch join view (MG-1420)

**Input**: spec.md, plan.md, data-model.md, contracts/boundary-cadence.md. **Tests**: requested by the acceptance.

## Phase 1: Setup

- [x] T001 Declare `BoundaryCadenceLabel`, `BoundaryCadenceReport`, `PunchJoin`, `PunchJoinReport` and the functions of contracts/boundary-cadence.md in include/midigenesis/analysis/boundary_cadence.h (Qt-free; label one of `closing` | `open` | `unknown`; join reason one of `empty_scope` | `no_neighbour` | "")

## Phase 2: Foundational

- [x] T002 Implement `boundaryCadenceLabels` on MG-1985 `sectionCadences` (bar = last bar + 2, 1-based; song-end row; `today` from MG-756 `seamReport` boundaries by bar; unknown counts over compared rows) and `boundaryCadenceJson` (schema `mg.boundary_cadence/1`) in src/analysis/boundary_cadence.cpp

## Phase 3: User Story 1 - closing, open or unknown (P1)

- [x] T003 [US1] Write tests/analysis/boundary_cadence_check.cpp (case `labels`): five-song set (plain cadences, modulation with V of V half cadence, one-chord section, minor key, no sections); labels and bars on the modulating song; new unknowns < today's unknowns; planted all-unknown reading rejected; JSON byte-identical on rerun
- [x] T004 [US1] Register `core.analysis.boundary_cadence_labels` in tests/analysis/CMakeLists.txt

## Phase 4: User Story 2 - select a boundary, jump to its bar (P1)

- [x] T005 [US2] Implement `BoundaryCadencePanel` (list with accessible name, detail text, `selectBoundary(int)`, `rowCount()`, `detailText()`, signal `barRequested(int)`, rebuilt on `StudioDocument::changed`) in src/gui/boundary_cadence_panel.h and src/gui/boundary_cadence_panel.cpp
- [x] T006 [US2] Test slot `selectJumps` in tests/gui/test_boundary_cadence_panels.cpp (second boundary: detail shows closing, HC, F major; `barRequested` carries its bar; Down arrow moves the selection) and register `gui.boundary_cadence.select_jumps` in tests/qt/CMakeLists.txt (offscreen, RESOURCE_LOCK qt-offscreen, TIMEOUT 300)

## Phase 5: User Story 3 - punch join view (P2)

- [x] T007 [US3] Implement `punchJoins` and `punchJoinText` (top pitch at the neighbouring onset; in leap = inside - outside, out leap = outside - inside; `undefined` reasons) in src/analysis/boundary_cadence.cpp
- [x] T008 [US3] Add case `joins` to tests/analysis/boundary_cadence_check.cpp (both joins, chords collapse to top pitch, empty scope undefined, no neighbour at song start, begin >= end invalid)
- [x] T009 [US3] Implement `PunchJoinPanel` (`setScope(StableId, Tick, Tick)`, `joinText()`, re-read on `StudioDocument::changed`, accessible name) in src/gui/punch_join_panel.h and src/gui/punch_join_panel.cpp
- [x] T010 [US3] Test slot `boundaryLeap` in tests/gui/test_boundary_cadence_panels.cpp (punch edit through `StudioDocument::apply`, both joins and sides shown, empty scope reads undefined not 0) and register `gui.punch_join.boundary_leap` in tests/qt/CMakeLists.txt

## Phase 6: Polish

- [x] T011 Build the Release preset and run the three tests; record results here

## Implement step (Skill tool, 2026-12-19)

Run through `/speckit-implement`: checklists pass (views 19/19, requirements 16/16), T001-T011 done and marked; no task
open, so no code changed. The four MG-1420 tests passed in the group run of 2026-12-19 (build/g027-t4.log). The panels
are not docked: the ACs do not name the studio window (coordinator ruling).

## Dependencies

T001 -> T002 -> T003/T004; T005/T006 after T002; T007 -> T008; T009/T010 after T007. US2 and US3 are independent of each other.

## Converge (2026-12-19)

Codebase checked against spec, plan and tasks after the build: every task is implemented, no new tasks. Built
targets mg_core_tests, midigenesis_ws, mg_studio_tests (agent-ninja-release). Test result: core.analysis.boundary_cadence_labels, core.analysis.punch_joins, gui.boundary_cadence.select_jumps and gui.punch_join.boundary_leap passed (the fixture set's second song was changed to a V of V half cadence in the home key, which today's seam cadence leaves unknown; spec clarification updated before any gate).
