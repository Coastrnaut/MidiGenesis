# Tasks: MG-439 Harmony lane

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/harmony-lane.md, quickstart.md
**Tests**: required (test-first). Real validation: none (no listening, device or provider claim).

## Phase 1: Setup

- [X] T001 Add docs/round3/research/mg-439-harmony-lane.md and S572 to docs/research/sources.json, docs/research/source-register.md and docs/round3/research/research-review.md
- [X] T002 Declare the API in include/midigenesis/arrange/harmony_lane.h (errors and validation from data-model.md: "bar >= 0, 0 <= beat < numerator of the meter at that bar", "lengthBeats >= 1", "tonic 0..11 and theory::findScale(scale) succeeds", "SetKeyChange replaces an existing key change at the same bar")

## Phase 2: Foundational (tests first)

- [X] T003 Write tests/core_standalone/harmony_lane_check.cpp and register `core.harmony_lane` in tests/arrangement.cmake
- [X] T004 Build to record the red phase in .autonomy/evidence/MG-439/red-phase-build.log

## Phase 3: User Story 1 - Lane aligned to bars (P1)

- [X] T005 [US1] Implement keyName, keyAtBar, buildHarmonyLane and HarmonyLane::text in src/arrange/harmony_lane.cpp
- [X] T006 [US1] Tests: positions and keys vs an independent oracle on a 4/4 -> 3/4 fixture with a key change; overlap and zero-length flags; empty lane text (SC-001)

## Phase 4: User Story 2 - Inspector edits with preview (P1)

- [X] T007 [US2] Implement chordRef, previewHarmonyEdit and commitHarmonyEdit for all seven edit kinds in src/arrange/harmony_lane.cpp
- [X] T008 [US2] Tests: each kind preview == commit, undo exact, notes/tracks/sections/tempo byte-identical; locked refusals and allowed lock/unlock; invalid symbol/position/length/key/duplicate key; new overlap refused; regions (SC-003, SC-004)

## Phase 5: User Story 3 - No stale references (P1)

- [X] T009 [US3] Tests: references refused after delete, move, re-symbol and unrelated changes; fresh references accepted; stale preview refused at commit (SC-002)

## Phase 6: Studio panel (FR-009)

- [X] T010 Write tests/gui/test_harmony_lane_panel.cpp: naming scan, keyboard select + symbol edit + preview + commit as one undo step, outside edit makes the pending preview disappear and a stale commit is refused, locked refusal text
- [X] T011 Implement src/gui/harmony_lane_panel.{h,cpp} (`HarmonyLanePanel`, not docked)
- [X] T012 Add capability-map rows in docs/round3/ux/capability-map.md

## Phase 7: Polish

- [X] T013 Release build, targeted + regression ctest, Qt-free core build and core ctest; logs and README in .autonomy/evidence/MG-439/
- [X] T014 Research, architecture and UX capability checks

## Dependencies

Setup -> red tests -> US1 -> US2 -> US3 -> panel -> polish. MVP: US1-US3 (all P1).

## Phase 8: Convergence

- [X] T015 Show the bass of slash chords ("bass X" when it differs from the root) in the lane description in src/arrange/harmony_lane.cpp, with a test in tests/core_standalone/harmony_lane_check.cpp, per research R1 decision (partial)
