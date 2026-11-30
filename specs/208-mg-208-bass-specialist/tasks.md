# Tasks: MG-208 Bass specialist

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/bass-api.md, quickstart.md
**Tests**: required (test-first; failing build recorded before implementation).

## Phase 1: Setup

- [X] T001 Declare include/midigenesis/orchestration/bass_specialist.h per contracts/bass-api.md: `BassMeasures`, `BassFinding`, `BassOptions` (bass track, kick track, maxFindings 500), `BassReview`, `BassRequest` (candidates 1..8, optional strategies, optional kick track), `BassCandidate`, `BassResult`, `analyseBass`, `proposeBassLines`, `bassProposal`, `bassReviewToJson` (FR-001..FR-007)

## Phase 2: User Story 1 - Review (P1)

- [X] T002 [US1] Write failing tests `reviewFindsEachProblem` (hand-built G-major score: a C1 bass note -> bass.register; F# bass under a C chord -> bass.non_chord_tone; bass 10 ticks after a kick -> bass.flam naming DRUMS; a low CELLO note a semitone from the bass -> bass.collision naming CELLO; each in its bar), `cleanBassFullScores` (bass roots on every kick: register 1, root share 1, kick alignment 1, no findings), `octaveIsNotCollision`, `noBass` (orch.bass.no_bass), `noKickNotApplicable` (alignment -1), `fixtureAlignmentRecount` (fixture alignment equals an independent recount) in tests/unit/test_orch_bass.cpp (FR-001..FR-003, SC-002)

## Phase 3: User Story 2 - Candidates (P1)

- [X] T003 [US2] Write failing tests `candidatesInRegisterNoCollision` (fixture section B: every candidate's section notes inside E1..G2, zero collisions, measures equal an independent recount from the dry run, strategies of category bass, pairwise distance >= 0.1, deterministic), `badRequests` (non-bass track, unknown section, unknown kick track, 0 and 9 candidates, non-bass strategy) in tests/unit/test_orch_bass.cpp (FR-004, SC-001)

## Phase 4: User Story 3 - Locked patterns (P1)

- [X] T004 [US3] Write failing tests `lockedPatternSurvives` (lock the bass notes of the first bar of section B: kept in every dry run and after approval; lock invariant empty), `lockedTrackOrSectionRefused` (orch.bass.locked) in tests/unit/test_orch_bass.cpp (FR-005, SC-003)

## Phase 5: User Story 4 - Proposals (P2)

- [X] T005 [US4] Write failing test `proposalThroughState` (author bass_specialist; nothing before approval; approved section notes equal the candidate's notes) in tests/unit/test_orch_bass.cpp (FR-006)

## Phase 6: User Story 5 - Commentary (P3)

- [X] T006 [US5] Write failing test `providerCommentary` (mock kept and labelled; bad answer falls back; measures identical) in tests/unit/test_orch_bass.cpp (FR-007)
- [X] T007 Add a bass step to tests/core_standalone/orchestration_check.cpp (analysis of the core plan; a candidate stages)
- [X] T008 Record the failing build to .autonomy/evidence/MG-208/red-phase-build.log
- [X] T009 Implement src/orchestration/bass_specialist.cpp per spec Clarifications and research decisions; add the `bass_specialist` profile to src/orchestration/role.cpp

## Phase 7: Polish

- [X] T010 [P] Write docs/orchestration/bass-specialist.md and add the MG-208 note to docs/research/round2-musical-intelligence.md
- [X] T011 Run the native checks and save .autonomy/evidence/MG-208/feature-check.log (SC-004)
- [X] T012 Commit `feat(mg-208): ...` without attribution trailers

## Dependencies

T001 -> T002..T007 -> T008 red build -> T009 -> T010..T012.

## Parallel opportunities

T010 alongside T011 preparation.

## Implementation strategy

MVP = US1 + US3 (review and locked patterns); then candidates (US2), proposals (US4) and commentary (US5).

## Phase 8: Convergence

- [X] T013 Align the FR-003 wording in specs/208-mg-208-bass-specialist/spec.md with the clarified kick rule (every drums-role or channel-10 track) per FR-003 (contradicts)
