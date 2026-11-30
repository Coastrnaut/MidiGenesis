# Tasks: MG-209 Percussion specialist

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/percussion-api.md, quickstart.md
**Tests**: required (test-first; failing build recorded before implementation).

## Phase 1: Setup

- [X] T001 Declare include/midigenesis/orchestration/percussion_specialist.h per contracts/percussion-api.md: `isGmPercussionKey` (35..81), `PercFinding`, `PercBar`, `PercOptions` (track, maxFindings 500), `PercReview`, `PercRequest` (candidates 1..8, min/max hits per bar with 0 = unbounded, fill, optional strategies, genre), `PercCandidate`, `PercResult`, `analysePercussion`, `proposeGrooves`, `percussionProposal`, `percussionReviewToJson` (FR-001..FR-006)

## Phase 2: User Story 1 - Playability review (P1)

- [X] T002 [US1] Write failing tests `reviewFindsEachProblem` (hand-built: a drum track on channel 1 -> perc.channel; key 30 -> perc.unmapped_key; a hit 7 ticks off the grid -> perc.timing; a double snare -> perc.duplicate; three hand keys at one tick -> perc.limbs; 42 and 46 together -> perc.hihat; each in its bar), `cleanGroovePlayable` (no findings), `gridToleranceAndTriplets` (4 ticks off and sixteenth-triplet hits accepted), `barProfilesAndFill` (hits per bar recounted; last-bar fill by density and by toms), `noDrums` (orch.perc.no_drums) in tests/unit/test_orch_percussion.cpp (FR-001, SC-001)

## Phase 3: User Story 2 - Genre-sensitive grooves with density control (P1)

- [X] T003 [US2] Write failing tests `genreOrdersStrategies` (synthwave vs drum_and_bass: first candidate strategy equals each profile's drum strategy and they differ; techno's strategy tried first and dropped with its unplayability reason), `candidatesPlayable` (independent recount of keys 35..81, channel 10, grid offsets, limbs on every candidate's dry run), `densityRange` (all candidates inside a feasible range; impossible range -> orch.perc.infeasible), `fillRequested` (every candidate has a fill in the last bar), `channelFixed` (a drum track on channel 1 gets adjust_track channel 10), `deterministicDistinct`, `badRequests` (non-drum track, unknown section, unknown genre, min > max, 0 and 9 candidates, non-drum strategy) in tests/unit/test_orch_percussion.cpp (FR-002, FR-003, SC-001..SC-003)

## Phase 4: User Story 3 - Locks and proposals (P2)

- [X] T004 [US3] Write failing tests `lockedHitsSurvive` (locked kick hits of the first bar of section B survive dry runs and approval), `lockedRefused` (track and section -> orch.perc.locked), `proposalThroughState` (author percussion_specialist; nothing before approval; approved section hits equal the candidate) in tests/unit/test_orch_percussion.cpp (FR-004, FR-005, SC-004)

## Phase 5: User Story 4 - Commentary (P3)

- [X] T005 [US4] Write failing test `providerCommentary` (mock kept and labelled; bad answer falls back) in tests/unit/test_orch_percussion.cpp (FR-006)
- [X] T006 Add a percussion step to tests/core_standalone/orchestration_check.cpp (GM key predicate; review of a plan with drums; a candidate stages)
- [X] T007 Record the failing build to .autonomy/evidence/MG-209/red-phase-build.log
- [X] T008 Implement src/orchestration/percussion_specialist.cpp per spec Clarifications and research decisions; add the `percussion_specialist` profile to src/orchestration/role.cpp

## Phase 6: Polish

- [X] T009 [P] Write docs/orchestration/percussion-specialist.md and add the MG-209 note to docs/research/round2-musical-intelligence.md
- [X] T010 Run the native checks and save .autonomy/evidence/MG-209/feature-check.log (SC-004)
- [X] T011 Commit `feat(mg-209): ...` without attribution trailers

## Dependencies

T001 -> T002..T006 -> T007 red build -> T008 -> T009..T011.

## Parallel opportunities

T009 alongside T010 preparation.

## Implementation strategy

MVP = US1 + US2 (playability and genre grooves with density control); then locks/proposals (US3) and commentary (US4).
