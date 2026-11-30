# Tasks: MG-210 Counterpoint specialist

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/counterpoint-api.md, quickstart.md
**Tests**: required (test-first; failing build recorded before implementation).

## Phase 1: Setup

- [X] T001 Declare include/midigenesis/orchestration/counterpoint_specialist.h per contracts/counterpoint-api.md: `CpStyle` (name, allowCrossings, forbidParallelPerfects, strongDissonance none|prepared|free, weakStepwise, maxDissonance "0..1", maxSpacing "1..48", maxSimilarRun "1..64"), `counterpointStyle`, `validateStyle`, `CpFinding`, `CpMeasures`, `CpPair`, `CpOptions` (maxFindings 500), `CpReview`, `CpRequest` (candidates "1..8"), `CpCandidate`, `CpResult`, `analyseCounterpoint`, `proposeCounterpoint`, `counterpointProposal`, `counterpointReviewToJson` (FR-001..FR-007)

## Phase 2: User Story 1 - Counterpoint review (P1)

- [X] T002 [US1] Write failing tests in tests/unit/test_orch_counterpoint.cpp: `roleProfile`, `stylePresets` (species/free values, unknown -> nullopt, invalid overrides rejected by validateStyle), `reviewFindsEachProblem` (hand-built UP/LO tracks: crossing, parallel fifths, parallel octaves, unprepared strong dissonance, leaping weak dissonance, spacing, similar run, dissonance share, each in its bar with both tracks named), `cleanPassage` (consonant contrary note-against-note: zero findings), `allowedCrossing` (allowCrossings -> Info, allowed=true, no warnings), `preparedSuspension` (held note resolving down by step accepted under species; same note re-struck -> cp.strong_dissonance), `twoVoiceSplit` (one track with two voices and a late imitative entry split by continuity; a three-note chord track named explicitly -> cp.texture), `noVoices` (orch.cp.no_voices) (FR-001..FR-003, SC-003)

## Phase 3: User Story 2 - Compose under a style (P1)

- [X] T003 [US2] Write failing tests in tests/unit/test_orch_counterpoint.cpp: `candidatesSatisfyStyle` (independent oracle in the test: continuity split, crossings, parallel perfects, dissonance share recounted from the applied transaction's notes; all zero / within ceiling), `ceilingControlsDissonance` (lower ceiling never admits a higher share; ceiling 0 with strategies that need dissonance -> orch.cp.infeasible with drop reasons), `overrideChangesSurvivors` (free style admits at least the species survivors), `metricsReported` (voice.crossing_rate and voice.parallel_perfect_rate present from the registry), `deterministicDistinct`, `badRequests` (unknown track/section/style, drum track, 0 and 9 candidates, non-counterpoint strategy, ceiling 1.5) (FR-002, FR-004, SC-001, SC-002)

## Phase 4: User Story 3 - Locks and proposals (P2)

- [X] T004 [US3] Write failing tests `lockedNotesSurvive` (locked notes of the target section kept in every dry run and after approval), `lockedRefused` (track and section -> orch.cp.locked), `proposalThroughState` (author counterpoint_specialist; nothing before approval; approved section equals the candidate) in tests/unit/test_orch_counterpoint.cpp (FR-005, FR-006, SC-004)

## Phase 5: User Story 4 - Commentary (P3)

- [X] T005 [US4] Write failing test `providerCommentary` (mock kept and labelled not a real model; bad answer falls back offline; offline JSON stable) in tests/unit/test_orch_counterpoint.cpp (FR-007)
- [X] T006 Add a counterpoint step to tests/core_standalone/orchestration_check.cpp (style preset; review of a two-track plan; a candidate stages)
- [X] T007 Record the failing build to .autonomy/evidence/MG-210/red-phase-build.log
- [X] T008 Implement src/orchestration/counterpoint_specialist.cpp per spec Clarifications (split, checkPair, review, proposals, metrics through analysis::computeExtendedMetrics) and add the `counterpoint_specialist` profile to src/orchestration/role.cpp

## Phase 6: Polish

- [X] T009 [P] Write docs/orchestration/counterpoint-specialist.md (rules, presets, within-track crossing limitation, sources S001/S002/S061) and add the MG-210 note to docs/research/round2-musical-intelligence.md
- [X] T010 Run the native checks (Debug and Release builds, Release ctest orch subset, core-only build and tests) and save .autonomy/evidence/MG-210/feature-check.log (SC-004)
- [X] T011 Commit `feat(mg-210): ...` without attribution trailers

## Dependencies

T001 -> T002..T006 -> T007 red build -> T008 -> T009..T011.

## Parallel opportunities

T009 alongside T010 preparation.

## Implementation strategy

MVP = US1 + US2 (review and style-constrained composition); then locks/proposals (US3) and commentary (US4).
