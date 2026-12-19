# Tasks: Album transition detectors (MG-1986)

**Input**: spec.md, plan.md, data-model.md, contracts/transition-detectors.md. **Tests**: requested (SC-001..SC-003).

## Phase 1: Setup

- [x] T001 Declare `TransitionDevice`, `BoundaryTransitions`, `TransitionReport`, `AlbumTransitionReport`, `transitions(c)`, `albumTransitions(songs)` and the JSON functions (schemas `mg.transitions/1`, `mg.album_transitions/1`) in include/midigenesis/analysis/transition_detectors.h

## Phase 2: Foundational

- [x] T002 Boundaries (section starts after the first, sections with no bars skipped), window and window before from the time map, in src/analysis/transition_detectors.cpp

## Phase 3: User Story 1 - stated rules (P1)

- [x] T003 [US1] Thinning (sounding tracks or onsets fewer than the window before; `no_window_before` at the first bar) in src/analysis/transition_detectors.cpp
- [x] T004 [US1] Sweep (top line of pitched tracks; at least 3 onsets one direction, each step non-zero, at least 1 beat) in src/analysis/transition_detectors.cpp
- [x] T005 [US1] Ramp (beats with onsets, at least 3; velocity then density; non-decreasing with net rise) in src/analysis/transition_detectors.cpp
- [x] T006 [US1] Planted songs and controls for each device, the no-window-before boundary and a song without sections in tests/album/checks/transition_detectors_check.cpp; register `album.transition_detectors` in tests/composer.cmake

## Phase 4: User Story 2 - album view (P2)

- [x] T007 [US2] `albumTransitions` in album order with the presence-not-quality note and the album JSON in src/analysis/transition_detectors.cpp; album case (two songs, order, byte-identical JSON) in tests/album/checks/transition_detectors_check.cpp

## Phase 5: Polish

- [x] T008 Build and run `album.transition_detectors`; confirm the design doc thresholds match the code constants (SC-002)

## Tasks step (Skill tool, 2026-12-19)

Re-run through `/speckit-tasks`: every user story, entity and contract clause maps to T001-T008 in the required
format; the not-evaluated report of data-model.md (reason only, no evidence) is part of T003 and T006. No task added.

## Implement step (Skill tool, 2026-12-19)

Re-run through `/speckit-implement`: checklists pass (detectors 22/22, requirements 16/16), T001-T008 are done and
marked; no task open, so no code changed. `album.transition_detectors` is rerun with the group's final test run.

## Dependencies

T001 -> T002 -> T003..T005 -> T006; T007 after T002. US2 needs only the song reading.

## Converge (2026-12-19)

Codebase checked against spec, plan and tasks after the build: every task is implemented, no new tasks. Built
targets mg_core_tests, midigenesis_ws, mg_studio_tests (agent-ninja-release). Test result: album.transition_detectors passed.
