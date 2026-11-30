# Tasks: MG-207 Rhythm specialist

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/rhythm-api.md, quickstart.md
**Tests**: required (test-first; failing build recorded before implementation).

## Phase 1: Setup

- [X] T001 Declare include/midigenesis/orchestration/rhythm_specialist.h per contracts/rhythm-api.md: `MetricGrid`, `metricGrid`, `onsetDistance`, `BarProfile`, `TrackPair`, `RhythmFinding`, `RhythmReviewOptions` (maxFindings 500), `RhythmReview`, `RhythmRequest` (candidates 1..8, optional strategies, optional partner), `RhythmCandidate`, `RhythmResult`, `reviewRhythm`, `proposeRhythms`, `rhythmProposal`, `rhythmReviewToJson` (FR-001..FR-007)

## Phase 2: User Story 1 - Meter-aware grid (P1)

- [X] T002 [US1] Write failing tests `gridWeightTables` (hand tables for 4/4, 3/4, 6/8, 7/8; 12/8 middle group; unit = PPQ/4) and `meterChangeBarByBar` (a 4/4 then 7/8 plan: profiles carry each bar's meter and position counts 16 and 14) in tests/unit/test_orch_rhythm.cpp (FR-001, SC-001)

## Phase 3: User Story 2 - Review (P1)

- [X] T003 [US2] Write failing tests `syncopationAndCoincidence` (hand-built: drums on beats, lead on off-beat eighths: lead syncopation > drums, coincidence 0), `accentsAgainstMeter` (3/4 with loud off-beat eighths and soft beats, plus one off-grid onset), `unisonReported` (two identical tracks over a 2-bar section), `missingDownbeat` (bass bar without onset at position 0), `profilesLinked` (every profile names an existing track, a 1-based bar and its meter) in tests/unit/test_orch_rhythm.cpp (FR-002, FR-003)

## Phase 4: User Story 3 - Distinct candidates (P1)

- [X] T004 [US3] Write failing tests `distinctCandidatesPerMeter` (4/4, 3/4, 6/8, 7/8 fixtures: candidates exist, onsets inside the section, on-grid share >= 0.95 for grid-aligned strategies (hemiola and cross-rhythm report theirs), pairwise and current distance >= 0.2 recomputed in the test, deterministic), `partnerCoincidence` (partner DRUMS: coincidence reported and ranking favours lower coincidence), `lockedRefused` (locked track and locked section -> orch.rhythm.locked), `lockedNotesKept` (locked notes in the section survive in every candidate dry run), `badRequests` (unknown track, unknown section, 0 and 9 candidates, incompatible strategy, unknown partner) in tests/unit/test_orch_rhythm.cpp (FR-004, FR-005, SC-002, SC-003)

## Phase 5: User Story 4 - Proposals (P2)

- [X] T005 [US4] Write failing test `proposalThroughState` (author rhythm_specialist; nothing applied before approval; approved track onsets in the section equal the candidate's onsets) in tests/unit/test_orch_rhythm.cpp (FR-006)

## Phase 6: User Story 5 - Commentary (P3)

- [X] T006 [US5] Write failing test `providerCommentary` (mock kept and labelled; bad answers fall back; profiles identical) in tests/unit/test_orch_rhythm.cpp (FR-007)
- [X] T007 Add a rhythm step to tests/core_standalone/orchestration_check.cpp (6/8 grid weights; a candidate stages)
- [X] T008 Record the failing build to .autonomy/evidence/MG-207/red-phase-build.log
- [X] T009 Implement src/orchestration/rhythm_specialist.cpp per spec Clarifications and research decisions; add the `rhythm_specialist` profile to src/orchestration/role.cpp

## Phase 7: Polish

- [X] T010 [P] Write docs/orchestration/rhythm-specialist.md and add the MG-207 note to docs/research/round2-musical-intelligence.md
- [X] T011 Run the native checks and save .autonomy/evidence/MG-207/feature-check.log (SC-004)
- [X] T012 Commit `feat(mg-207): ...` without attribution trailers

## Dependencies

T001 -> T002..T007 -> T008 red build -> T009 -> T010..T012.

## Parallel opportunities

T010 alongside T011 preparation.

## Implementation strategy

MVP = US1 + US3 (grid and distinct candidates); then review (US2), proposals (US4) and commentary (US5).

## Phase 8: Convergence

- [X] T013 Make the MG-207 standalone step in tests/core_standalone/orchestration_check.cpp request a candidate for the lead track MEL and require that it stages per T007 (partial)
- [X] T014 Profile every track in reviewRhythm (src/orchestration/rhythm_specialist.cpp), empty tracks with zero density, keeping pairs to non-empty tracks per spec Edge Cases (partial)
