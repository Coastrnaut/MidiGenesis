# Tasks: MG-213 Transition specialist

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/transition-api.md, quickstart.md
**Tests**: required (test-first; failing build recorded before implementation).

## Phase 1: Setup

- [X] T001 Declare include/midigenesis/orchestration/transition_specialist.h per contracts/transition-api.md: `TrDevice` (pickup, fill, harmonic, silence, thinning, sweep, ramp), `trDeviceName`, `trDeviceFromName`, `trDeviceStrategy`, `TrBoundary` (connection "dominant | common_tone | none | unknown"), `TrFinding` (codes tr.abrupt, tr.harmonic_gap, tr.hanging_note, tr.out_of_range), `TrOptions` (maxFindings 500), `TrReview`, `TrRequest` (candidates "1..8"), `TrCandidate`, `TrResult`, `analyseTransitions`, `proposeTransitions`, `transitionProposal`, `transitionReviewToJson` (FR-001..FR-007)

## Phase 2: User Story 1 - Boundary analysis (P1)

- [X] T002 [US1] Write failing tests in tests/unit/test_orch_transition.cpp: `roleProfile`, `deviceNames` (round-trip; strategy map), `boundariesListed` (three-section fixture -> two boundaries with bars 5 and 9, energy changes +0.5 and -0.4), `abruptAndFill` (hand-built energy jump without devices -> tr.abrupt at the next section's first bar; adding a tom fill on the drum track -> fill detected, no tr.abrupt), `pickupAndSilence` (lead notes in the last beat and first beat -> pickup; one-beat general pause -> silence), `harmonicConnection` (G -> C dominant; C -> F#m tr.harmonic_gap; C -> Am common_tone; no chords -> unknown), `hangingAndOutOfRange` (note across the boundary on a track not playing in the next section -> tr.hanging_note; lead note below its REGISTER near the boundary and a drum key 30 -> tr.out_of_range; a note past the score end -> tr.out_of_range), `noBoundaries` (orch.tr.no_boundaries) (FR-001, SC-002)

## Phase 3: User Story 2 - Bridge a boundary (P1)

- [X] T003 [US2] Write failing tests in tests/unit/test_orch_transition.cpp: `candidatesInRange` (all lead candidates into B: independent recount of window notes inside [ws, B), pitches in C5..C6, velocities 1..127, every other note of every track unchanged, plan engine of LEAD unchanged), `fillConfirmed` (drums, device fill -> fill detected at the boundary after applying), `pickupConfirmed` (lead, device pickup -> pickup detected), `deterministicDistinct`, `metricsReported`, `badRequests` (first section, unknown section/track/device/strategy, fill on the lead, pickup on the drums, 0 and 9 candidates, section override engine) (FR-002..FR-004, SC-001, SC-003)

## Phase 4: User Story 3 - Locks and proposals (P2)

- [X] T004 [US3] Write failing tests `lockedNotesSurvive` (a locked LEAD note in the window survives dry runs and approval), `lockedRefused` (track and the previous section -> orch.tr.locked), `proposalThroughState` (author transition_specialist; nothing before approval; approved window equals the candidate) in tests/unit/test_orch_transition.cpp (FR-005, FR-006, SC-004)

## Phase 5: User Story 4 - Commentary (P3)

- [X] T005 [US4] Write failing test `providerCommentary` (mock labelled; bad answer falls back; offline JSON stable) in tests/unit/test_orch_transition.cpp (FR-007)
- [X] T006 Add a transition step to tests/core_standalone/orchestration_check.cpp (device map; review of a two-section plan; a candidate stages)
- [X] T007 Record the failing build to .autonomy/evidence/MG-213/red-phase-build.log
- [X] T008 Implement src/orchestration/transition_specialist.cpp per spec Clarifications (detectors, boundary review, window transactions with engine restore, range and outside checks, device confirmation, ranking, metrics) and add the `transition_specialist` profile to src/orchestration/role.cpp

## Phase 6: Polish

- [X] T009 [P] Write docs/orchestration/transition-specialist.md (detectors, findings, devices, window, sources S017/S060) and add the MG-213 note to docs/research/round2-musical-intelligence.md
- [X] T010 Run the native checks (Debug and Release builds, Release ctest orch subset, core-only build and tests, research check) and save .autonomy/evidence/MG-213/feature-check.log (SC-004)
- [X] T011 Commit `feat(mg-213): ...` without attribution trailers

## Dependencies

T001 -> T002..T006 -> T007 red build -> T008 -> T009..T011.

## Parallel opportunities

T009 alongside T010 preparation.

## Implementation strategy

MVP = US1 + US2 (boundary analysis and in-range window bridges); then locks/proposals and commentary.
