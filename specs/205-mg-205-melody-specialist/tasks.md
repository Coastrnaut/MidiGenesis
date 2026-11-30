# Tasks: MG-205 Melody specialist

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/melody-api.md, quickstart.md
**Tests**: required (test-first; failing build recorded before implementation).

## Phase 1: Setup

- [X] T001 Declare include/midigenesis/orchestration/melody_specialist.h per contracts/melody-api.md: `CandidateKind` (hook, phrase_arc, contrast, revision), `MelodyRequest` (range span 12..48, bars 1..4, candidates 1..16), `MelodyCandidate`, `MelodyError`, `MelodyResult`, `RevisionConstraints` (maxLeap 3..24, raiseApexBy 0..4), generators, `reviseTheme`, relation helpers, `themeNotes`, `melodyProposal` (FR-001..FR-008)

## Phase 2: User Story 1 - Exact-note candidates (P1)

- [X] T002 [US1] Write failing tests `hooksAreExactAndInKey` (G major oracle pitch-class set, length 1 whole note, stable ending G/B/D, ranking), `hooksDeterministicAndDistinct` (seed 11 twice identical, distinct identities, 2-bar length, seed 12 differs), `phraseArcsHaveSingleApex` (4 bars, unique apex in 50..80 %, ends on G), `contrastsOpposeTheTheme` (contour <= 0, at least 1.5x sparser, centre shift >= 3), `badRequests` in tests/unit/test_orch_melody.cpp (FR-001..FR-003, SC-001)

## Phase 3: User Story 2 - Constrained revision with motif preservation (P1)

- [X] T003 [US2] Write failing tests `revisionPreservesMotif` (G4 B4 D5 C5 B4 A4 G4 F#4; locked 3 and 5, head 3, tonic ending, max leap 7, apex +1: all properties per candidate), `revisionInfeasibleExplained` (locked F#4 ending -> "tonic"; head leap > 3 -> "leap"; all fixed + apex -> infeasible), `relationsOracle` (head with transposition, length change, locks, contour +1/-1) in tests/unit/test_orch_melody.cpp (FR-004..FR-006, SC-002)

## Phase 4: User Story 3 - Proposals through the state (P2)

- [X] T004 [US3] Write failing tests `proposalThroughState` (MG-202 fixture HOOK with a rest; revision with head 2; replace_motif by melody_specialist; nothing before approval; HOOK identity equals candidate; ANSWER phrase identity changes), `lockedNotesSurviveProposal`, `lockedTrackRefusesProposal` (orch.state.mgl, state unchanged) in tests/unit/test_orch_melody.cpp (FR-007, SC-003)

## Phase 5: User Story 4 - Optional provider hooks (P3)

- [X] T005 [US4] Write failing test `providerHooks` (valid mock idea kept with source mock and id containing "mock", label not a real model, minimized request; bar-length mismatch, degree range, count mismatch and non-JSON answers fall back with identical offline candidates) in tests/unit/test_orch_melody.cpp (FR-008)
- [X] T006 Add a melody step to tests/core_standalone/orchestration_check.cpp (hook candidates in range; a revision preserves its head)
- [X] T007 Record the failing build to .autonomy/evidence/MG-205/red-phase-build.log
- [X] T008 Implement src/orchestration/melody_specialist.cpp per spec Clarifications and research decisions

## Phase 6: Polish

- [X] T009 [P] Write docs/orchestration/melody-specialist.md (kinds, constraints, scoring, revision, proposals, provider policy, sources)
- [X] T010 Run `python -I scripts/threat_check.py`, `python -I scripts/arch_check.py` and the native gates (Debug, Release, core-only); evidence under .autonomy/evidence/MG-205/ (SC-004)
- [X] T011 Commit `feat(mg-205): ...` without attribution trailers

## Dependencies

T001 -> T002..T006 -> T007 red build -> T008 -> T009..T011.

## Parallel opportunities

T009 alongside T010 preparation.

## Implementation strategy

MVP = US1 + US2 (candidates and constrained revision); then proposals (US3) and provider hooks (US4).
