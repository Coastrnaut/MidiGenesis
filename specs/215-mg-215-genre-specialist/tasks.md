# Tasks: MG-215 Genre specialist

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/genre-api.md, quickstart.md
**Tests**: required (test-first; failing build recorded before implementation).

## Phase 1: Setup

- [X] T001 Declare include/midigenesis/orchestration/genre_specialist.h per contracts/genre-api.md: `artistReference`, `GenreException` (origin "request | intent", reason non-empty), `GenreTarget` (status "met | missed | excepted | unknown"; ids tempo, meter, key_mode, harmonic_rhythm, role:<role>, engine:<track>, metric:<id>), `GenreFinding` (codes genre.target_missed, genre.exception, genre.unknown_profile, genre.unused_exception), `GenreMatch`, `GenreOptions`, `GenreReview` (selection "request | intent | best_match"), `rankGenreProfiles`, `analyseGenre`, `genreReviewToJson`, `GenreRequest` (candidates "1..8"), `GenreCandidate`, `GenreResult`, `proposeGenre`, `genreProposal` (FR-001..FR-008)

## Phase 2: User Story 1 - Explicit style targets (P1)

- [X] T002 [US1] Write failing tests in tests/unit/test_orch_genre.cpp: `roleProfile`, `houseTargets` (100 BPM C-major fixture vs house: every core and advisory target listed with expected and actual; tempo missed, meter met, key_mode missed, role:drums/bass met, role:chords/pad missed, engine:BASS and engine:DRUMS present; statuses equal an independent recount from the score and `gen::findGenreProfile`), `metricTargets` (house style targets present with status met/missed/unknown; unknown never counted met; missed ones carry bars inside the piece), `unknownProfile` (orch.genre.unknown_profile), `harmonicRhythmUnknown` (no chords -> unknown) (FR-001, SC-001)

## Phase 3: User Story 2 - Select a profile (P1)

- [X] T003 [US2] Write failing tests `rankingAndSelection` (a song composed from a catalog profile's request ranks that profile at the top score; selection best_match), `intentSelection` (`genre` intent constraint naming a catalog profile -> selection intent; one naming no catalog profile -> genre.unknown_profile info and best match) in tests/unit/test_orch_genre.cpp (FR-002)

## Phase 4: User Story 3 - Transparent exceptions (P1)

- [X] T004 [US3] Write failing tests `intentException` (hard tempo constraint 100 with house -> tempo excepted, origin intent, owner user, reason naming the constraint, genre.exception finding), `requestException` (engine:BASS excepted with its reason; unknown target -> genre.unused_exception; empty reason -> orch.genre.bad_exception) in tests/unit/test_orch_genre.cpp (FR-003, SC-002)

## Phase 5: User Story 4 - Adapt (P2)

- [X] T005 [US4] Write failing tests `tempoCandidate` (house tempo candidate: plan revision, every note unchanged, tempo 118 after approval), `engineCandidates` (each switches one track to the profile strategy, notes of other tracks unchanged, plan engine equals the strategy), `exceptionsHonoured` (tempo and engine:BASS excepted -> no such candidate, listed in dropped with the reason), `outOfScope` (meter/key/roles listed in dropped), `badRequests` (unknown profile, unknown target name, 0 and 9 candidates, reasonless exception) in tests/unit/test_orch_genre.cpp (FR-004, FR-005, SC-002, SC-003)

## Phase 6: User Story 5 - No artist imitation (P1)

- [X] T006 [US5] Write failing tests `artistReferences` (phrases detected case-insensitively; neutral hints pass), `artistHintRefused` (review and proposal with "in the style of ..." -> orch.genre.artist_reference) in tests/unit/test_orch_genre.cpp (FR-006, SC-004)

## Phase 7: User Story 6 - Locks, proposals, commentary (P2)

- [X] T007 [US6] Write failing tests `lockedTrackSkipped` (locked BASS -> no engine candidate, dropped with reason; locked note of another track survives), `proposalThroughState` (author genre_specialist; nothing before approval; approved equals dry run), `providerCommentary` (mock labelled; bad answer falls back; offline JSON stable) in tests/unit/test_orch_genre.cpp (FR-005, FR-007, FR-008)
- [X] T008 Add a genre step to tests/core_standalone/orchestration_check.cpp (artist reference refused; house review lists tempo; a tempo candidate stages)
- [X] T009 Record the failing build to .autonomy/evidence/MG-215/red-phase-build.log
- [X] T010 Implement src/orchestration/genre_specialist.cpp per spec Clarifications (targets, metric style, localization, ranking, selection, exceptions, findings, tempo and engine candidates, dropped reasons, artist references, commentary) and add the `genre_specialist` profile to src/orchestration/role.cpp

## Phase 8: Polish

- [X] T011 [P] Write docs/orchestration/genre-specialist.md (targets, selection, exceptions, adaptation, imitation rule, sources S018/S020) and add the MG-215 note to docs/research/round2-musical-intelligence.md
- [X] T012 Run the native checks (Debug and Release builds, Release ctest orch subset, core-only build and tests, research check) and save .autonomy/evidence/MG-215/feature-check.log (SC-004)
- [X] T013 Commit `feat(mg-215): ...` without attribution trailers

## Dependencies

T001 -> T002..T008 -> T009 red build -> T010 -> T011..T013.

## Parallel opportunities

T011 alongside T012 preparation.

## Implementation strategy

MVP = US1 + US3 (explicit targets and transparent exceptions); then selection, adaptation, imitation refusal, locks and commentary.

## Phase 9: Convergence

- [X] T014 Record src/orchestration/specialist_util.cpp (planDryRun compiles a plan that changes tempo, PPQ or meter fresh, as MG-202 staging does; the lock invariant still applies) as a touch-point in specs/215-mg-215-genre-specialist/plan.md per plan: project structure (unrequested)

## Follow-up: soft ranges (research mismatch item 5, 2026-12-03)

Defect fix after the gate; spec.md and plan.md are left unchanged (gated evidence). Clarifications Q "How is each core
target measured?" describes tempo and harmonic rhythm as hard ranges; the implementation now treats them as soft.

- [X] T015 Soft range targets: tempo and harmonic rhythm outside their range report `deviation` (relative distance, `gen::rangeDeviation`) and `penalty` (`gen::softRangePenalty`, full at 25%); the profile score gives a missed range target 1 - penalty credit; the finding is info up to 10% (`gen::kSoftRangeWarnDeviation`) and a warning beyond; the AI constraint parser and composeSong use the same helpers; test `test_orch_genre::softTempoRange`; docs/orchestration/genre-specialist.md "Soft ranges"
