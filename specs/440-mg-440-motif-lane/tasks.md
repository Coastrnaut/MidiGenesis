# Tasks: MG-440 Motif lane

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/motif-lane.md, quickstart.md
**Tests**: required (test-first). Real validation: none (no listening or user claim).

## Phase 1: Setup

- [X] T001 Add docs/round3/research/mg-440-motif-lane.md and S573 to docs/research/sources.json, docs/research/source-register.md and docs/round3/research/research-review.md
- [X] T002 Declare the API in include/midigenesis/arrange/motif_lane.h (unknown reason precedence "MotifNotStored, SimultaneousNotes, OutsideScale, PitchesDoNotMatch, RhythmDoesNotMatch")

## Phase 2: Foundational (tests first)

- [X] T003 Write tests/core_standalone/motif_lane_check.cpp (oracle = applied generator transform) and register `core.motif_lane` in tests/arrangement.cmake
- [X] T004 Build to record the red phase in .autonomy/evidence/MG-440/red-phase-build.log

## Phase 3: User Story 1 - Occurrences (P1)

- [X] T005 [US1] Implement occurrence building ("A note continues the current run iff its start equals the previous note's end, or equals the previous note's start (then the occurrence is marked simultaneous notes)"; split every `length` notes) and MotifLane::text in src/arrange/motif_lane.cpp
- [X] T006 [US1] Tests: three placements on two tracks; every tagged note in exactly one occurrence; untagged notes never included; positions; song unchanged; determinism (SC-001, SC-004)

## Phase 4: User Story 2 - Relations and unknowns (P1)

- [X] T007 [US2] Implement relateToMotif (scale steps in the key in force; pitch then rhythm relation; fragments; also-matches) in src/arrange/motif_lane.cpp
- [X] T008 [US2] Tests: original, transposed, inverted, retrograde, retrograde inversion, augmented, diminished, combinations, fragment; unknown for altered note, rhythm mismatch, out-of-scale, simultaneous notes, unstored motif (SC-002, SC-003)

## Phase 5: User Story 3 - Readable panel (P2)

- [X] T009 [US3] Write tests/gui/test_motif_lane_panel.cpp: naming scan, filter, keyboard selection emits occurrenceActivated with the exact range, rebuild on document change
- [X] T010 [US3] Implement src/gui/motif_lane_panel.{h,cpp} (`MotifLanePanel`, read-only, not docked)
- [X] T011 [US3] Add capability-map rows in docs/round3/ux/capability-map.md

## Phase 6: Polish

- [X] T012 Release build, targeted + regression ctest, Qt-free core build and core ctest; logs and README in .autonomy/evidence/MG-440/
- [X] T013 Research, architecture and UX capability/inventory checks

## Dependencies

Setup -> red tests -> US1 -> US2 -> US3 -> polish. MVP: US1 + US2.

## Phase 7: Convergence

- [X] T014 Align the relateToMotif signature (extra scaleSize argument for the octave-free shift) in specs/440-mg-440-motif-lane/contracts/motif-lane.md and plan.md with include/midigenesis/arrange/motif_lane.h per plan: contract (partial)
