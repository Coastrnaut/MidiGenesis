# Tasks: Dynamics curve and articulation (MG-1064)

**Input**: `specs/1064-mg-1064-dynamics-curve-articulation/` (plan, spec, research, data-model, contracts/expression.md)
**Tests**: requested (hand values, planted faults); written before the code. Implementation starts after MG-1063's
implement step (same files).

## Phase 1: Setup

- [X] T001 Register `core.dynamics_articulation` (mg_core_tests runner, PASS regex `dynamics_articulation_check: OK`, TIMEOUT 300) in tests/dynamics_articulation.cmake, included from tests/CMakeLists.txt

## Phase 2: Foundational

- [X] T002 Declare VelocityCurve (points "(tick >= 0, factor 0.25..2.0) strictly increasing ticks", spanEnd "> first tick", tracks), ExpressionReport (edited, clamped, lockedSkipped), ArticulationKind, ArticulationRequest (ratio "(0,1]", overlap "0..60 ticks"), applyVelocityCurve and applyArticulation in include/midigenesis/generators/rhythm_guide.h
- [X] T003 Declare ArticulationViolation and articulationOracle in include/midigenesis/analysis/rhythm_relationship.h

## Phase 3: User Story 1 - Velocity curve (P1)

- [X] T004 [US1] Write the curve section of tests/core_standalone/dynamics_articulation_check.cpp: locked lead + chords/bass at velocity 80 over 4 bars, curve (0, 0.6) -> (5760, 1.4), spanEnd 7680; lead byte-identical, an unlocked non-target pad track, the time map and every note start/pitch/duration unchanged, every edited velocity equals clamp(round(80 x factor(start))) computed by hand formula in the test, per-bar mean strictly rising; clamping at both ends reported; refusals dynamics.locked_track (lead), dynamics.bad_track, dynamics.bad_curve (empty, unsorted, factor 2.5, spanEnd <= first tick), dynamics.zero_velocity (names the note); input composition unchanged after every call
- [X] T005 [US1] Implement applyVelocityCurve in src/generators/textures/rhythm_guide.cpp (copy-on-success, locked notes skipped and counted)

## Phase 4: User Story 2 - Articulation and oracle (P1)

- [X] T006 [US2] Write the articulation section: four C2 quarters -> staccato 0.5 gives 240-tick notes; 200-tick C2s + legato overlap 20 end exactly at the next same-pitch onset; C2-E2-C2 legato overlap 20 gives 20-tick overlaps between different pitches only; chord track (two notes per onset) uses the next distinct onset; last note ends at spanEnd; notes outside the span (one starting before it and ending inside it, one after it) unchanged; refusals articulation.bad_track, .locked_track, .bad_span, .bad_ratio (0, 1.5), .bad_overlap (61, -1); oracle reports 0 violations on every product output
- [X] T007 [US2] Write the planted oracle faults: same-pitch overlap -> articulation.hanging_note; moved start and an in-span note extended past spanEnd -> articulation.boundary_drift x2; duration 0 -> articulation.nonpositive_duration
- [X] T008 [US2] Implement applyArticulation in src/generators/textures/rhythm_guide.cpp
- [X] T009 [US2] Implement articulationOracle in src/analysis/rhythm_relationship.cpp (per-pitch sweep over the after state; before/after matched by note id; no call into the transforms)

## Phase 5: Polish

- [ ] T010 Build and run `^core\.(dynamics_articulation|rhythm_guide)$` and `^(governance|docs)\.` through the tokens; log under specs/1064-mg-1064-dynamics-curve-articulation/evidence/
- [X] T011 Run quickstart.md; tick tasks

## Dependencies

T001-T003 first; US1 and US2 independent; T009 independent of T008 (oracle written without the transform).

## Parallel examples

T004 with T006/T007 (test sections); T005 with T009.

## Implementation strategy

MVP = US1 (curve with locked lead exact), then US2 with the oracle.

## Phase 6: Convergence

- [X] T012 Add an articulation fixture with a locked note inside the editable target track to tests/core_standalone/dynamics_articulation_check.cpp: the locked note keeps its duration and mark and is counted in lockedSkipped, per Spec Edge Cases / FR-006 (partial)
- [X] T013 Compare the whole time map (tempo and meter events, via the SMF bytes of a composition holding only the non-target tracks) before and after the curve in tests/core_standalone/dynamics_articulation_check.cpp, per FR-004 (partial)
