# Tasks: MG-206 Harmony specialist

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/harmony-api.md, quickstart.md
**Tests**: required (test-first; failing build recorded before implementation).

## Phase 1: Setup

- [X] T001 Declare include/midigenesis/orchestration/harmony_specialist.h per contracts/harmony-api.md: `voicingProblem`, `HarmonyReviewOptions`, `HarmonyChord`, `VoicingCheck`, `HarmonicRhythm`, `HarmonyFinding`, `HarmonyReview`, `HarmonyRequest` (candidates 1..8, chordsPerBar 1..2, engine "" = keep), `HarmonyCandidate`, `HarmonyPlanResult`, `ModulationRequest`, `ModulationResult`, `reviewHarmonyPlan`, `planProgressions`, `harmonyProposal`, `modulationProposal`, `harmonyReviewToJson` (FR-001..FR-009)
- [X] T002 Declare the private helper src/orchestration/specialist_util.h (dry run of a transaction on a project copy with lock check, 1-based bar of a tick, section label of a bar, plan track lookup, track plays in section with an engine, symbolic provider commentary) shared by MG-206..MG-209 (FR-006, FR-009)
- [X] T003 [P] Write the original fixture tests/fixtures/orchestration/harmony_project.mgl (G major, PPQ 96, 4/4; sections A 4 bars and B 4 bars; harmony with 4 bars; CHORDS track with ENGINE vl_shortest_path ROLE chords; PADS track; BASS track)

## Phase 2: User Story 1 - Review linked to bars and tracks (P1)

- [X] T004 [US1] Write failing tests `reviewLinksEveryChord` (bar = start / 384, chord symbol equals the score, section A/B, lock flag), `voicingRuleOracle` (hand-built pitches: valid C major triad, missing root, non-chord tone, gap > 12, register, two-note chord), `invalidVoicingReported` (hand-built score with an out-of-chord note names bar, chord, track and rule), `harmonicRhythmRates` (two chords per bar section flagged fast; one chord over 8 bars flagged slow) in tests/unit/test_orch_harmony.cpp (FR-001, FR-002, SC-001)

## Phase 3: User Story 2 - Candidates that respect locks (P1)

- [X] T005 [US2] Write failing tests `candidatesKeepLockedBars` (chord 1 locked by the user: harmony bar 2 identical in every candidate; at least one other bar changed; dry run lock invariant), `candidatesDeterministicDistinct` (same seed identical, distinct bar lists, at most 8, strategy ids from the registry), `twoChordsPerBar` (each changed bar holds two chords), `voiceLeadingCandidatesValid` (every candidate has voicingsValid == voicingsChecked > 0), `badRequests` (unknown harmony, 0 or 9 candidates, chords per bar 3, unknown engine, all bars locked -> `orch.harmony.all_locked`) in tests/unit/test_orch_harmony.cpp (FR-003..FR-006, FR-010)

## Phase 4: User Story 3 - Proposals through the state (P1)

- [X] T006 [US3] Write failing tests `proposalThroughState` (author harmony_specialist, nothing applied before approval, after approval chords of changed bars equal the candidate, locked chord identical, review voicings 100% valid on CHORDS), `lockedTrackNotRegenerated` (locked PADS track: no regenerate op for PADS, staging succeeds, PADS identical), `lockedNotesSurvive` (locked CHORDS notes identical after approval) in tests/unit/test_orch_harmony.cpp (FR-007, SC-002, SC-003)

## Phase 5: User Story 4 - Modulation and voicing style (P2)

- [X] T007 [US4] Write failing tests `modulationThroughState` (D major at harmony bar 3: plan holds the modulation, review reports a key change at the bar, pivot reported), `modulationSkipsLockedBars` (locked arrival chord kept and named), `modulationBadBars` (bar 1 and beyond the harmony refused) in tests/unit/test_orch_harmony.cpp (FR-008)

## Phase 6: User Story 5 - Provider commentary (P3)

- [X] T008 [US5] Write failing test `providerCommentary` (valid mock commentary kept with label "not a real model", minimized request; non-JSON and artist-referencing answers fall back with a reason; findings identical) in tests/unit/test_orch_harmony.cpp (FR-009)
- [X] T009 Add a harmony step to tests/core_standalone/orchestration_check.cpp (review links chords; a candidate stages)
- [X] T010 Record the failing build to .autonomy/evidence/MG-206/red-phase-build.log
- [X] T011 Implement src/orchestration/specialist_util.cpp and src/orchestration/harmony_specialist.cpp per spec Clarifications and research decisions; add the `harmony_specialist` profile to src/orchestration/role.cpp

## Phase 7: Polish

- [X] T012 [P] Write docs/orchestration/harmony-specialist.md (review, voicing rule, candidates, locks, proposals, modulation, provider policy, sources) and add the MG-206 note to docs/research/round2-musical-intelligence.md
- [X] T013 Run the native checks (Debug and Release builds, Release ctest for orch tests, core-only build and tests) and save .autonomy/evidence/MG-206/feature-check.log (SC-004)
- [X] T014 Commit `feat(mg-206): ...` without attribution trailers

## Dependencies

T001, T002, T003 -> T004..T009 -> T010 red build -> T011 -> T012..T014.

## Parallel opportunities

T003 alongside T001/T002; T012 alongside T013 preparation.

## Implementation strategy

MVP = US1 + US2 (review and lock-respecting candidates); then proposals (US3), modulation (US4) and commentary (US5).
