# Tasks: MG-204 Music theorist role

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/theorist-api.md, quickstart.md
**Tests**: required (test-first; failing build recorded before implementation).

## Phase 1: Setup

- [X] T001 [P] Write the original fixture tests/fixtures/orchestration/theorist_project.mgl (G major, PPQ 96; section A 8 bars `G | B7 | Em | Cm | D | C | Ab | D`; section B 6 bars over `IV | IV | V | I ; CADENCE AUTHENTIC`; one pad track) with the planted events listed in its header
- [X] T002 Declare include/midigenesis/orchestration/theorist.h per contracts/theorist-api.md: `FindingSeverity` (info, warning, error), `TheoryFinding`, `ChordAnalysis`, `TheoryOptions` (staticBars 8, expectTonicEnding true, maxFindings 500), `TheoryReview`, `reviewHarmony`, `theoristProposal`, `theoryReviewToJson`, `findingSeverityName` (FR-001..FR-008)

## Phase 2: User Story 1 - Explained review linked to bars and chords (P1)

- [X] T003 [US1] Write failing tests `everyFindingLinkedToBarAndChord` (bar recomputed as start/384 + 1, chord symbol equal, explanation contains both, sections A/B, ordering), `analysisRomanAndFunction`, `keyChangeAware` (A7 after MODULATE D_MAJOR at bar 5 is V7, diatonic, tonal target met), `deterministicAndJson` in tests/unit/test_orch_theorist.cpp (FR-001, FR-002, FR-007, SC-001)

## Phase 3: User Story 2 - Grammar, tonal targets, exceptions (P1)

- [X] T004 [US2] Write failing tests `secondaryDominantException` (bar 2 V7/vi, info, exception), `borrowedChordException` (bar 4 iv), `retrogressionFlagged` (bar 6, suggestion G), `nonDiatonicSuggested` (bar 7 Ab bII, suggestion G), `cadenceGoalMissed` (bar 14, explanation names authentic and "multiple of 4"; bar 8 cadence info), `tonalTarget` (bar 14 warning; option off; maxFindings 2 truncates), `openEndingException`, `cleanProgression` (I IV V I: 0 warnings, met, no proposal) in tests/unit/test_orch_theorist.cpp (FR-003..FR-005, SC-002)

## Phase 4: User Story 3 - Lock-respecting proposals (P2)

- [X] T005 [US3] Write failing tests `lockedChordNotProposed` (lock chord 6 via MG-202; finding locked without suggestion; proposal excludes verse bar 7 and stages) and `proposalThroughState` (author music_theorist, revise_chord only, nothing before approval, fewer warnings after, exceptions kept) in tests/unit/test_orch_theorist.cpp (FR-006, SC-003)

## Phase 5: User Story 4 - Optional commentary (P3)

- [X] T006 [US4] Write failing test `providerCommentary` (scripted mock: commentary used, label not a real model, symbolic minimized request, findings unchanged; invalid JSON, non-string and artist-reference commentary fall back) in tests/unit/test_orch_theorist.cpp (FR-008)
- [X] T007 Add a theorist step to tests/core_standalone/orchestration_check.cpp (review of the core-check plan: every finding linked to a score chord; proposal absent or stageable)
- [X] T008 Record the failing build to .autonomy/evidence/MG-204/red-phase-build.log
- [X] T009 Implement src/orchestration/theorist.cpp per spec Clarifications and research decisions

## Phase 6: Polish

- [X] T010 [P] Write docs/orchestration/music-theorist.md (analysis, codes, exceptions, proposals, provider policy, sources)
- [X] T011 Run `python -I scripts/threat_check.py`, `python -I scripts/arch_check.py` and the native gates (Debug, Release, core-only); evidence under .autonomy/evidence/MG-204/ (SC-004)
- [X] T012 Commit `feat(mg-204): ...` without attribution trailers

## Dependencies

T001, T002 -> T003..T007 -> T008 red build -> T009 -> T010..T012.

## Parallel opportunities

T001 alongside T002; T010 alongside T011 preparation.

## Implementation strategy

MVP = US1 + US2 (linked, explained review with exceptions); then proposals (US3) and commentary (US4).
