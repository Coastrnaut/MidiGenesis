# Tasks: MG-284 Blind listening protocol

**Input**: Design documents from `specs/284-mg-284-blind-listening-protocol/`
**Tests**: requested (test-first)

## Phase 1: Setup

- [X] T001 Record existing scope (MG-145 preregistration v1 blinding rules, MG-093 sessions, offline renderer), decisions and register sources S037, S038, S034, S040 in specs/284-mg-284-blind-listening-protocol/research.md (FR-010)

## Phase 2: Foundational

- [X] T002 Declare Prompt, RatingScale, OrderMode, StudyDesign ("1..200 prompts", "2..8 arms", "1..10 seeds", "1..500 rater slots", "trim 1..600 s", "target -60..-6 dBFS", "ceiling -20..0 dBFS", "fade 0..5 s and shorter than the trim", "at most 2 000 stimuli"), StimulusSource, PreparedStimulus, TrialEntry, RaterSchedule, StudyPackage, Rating, ResponseSet ("provenance owner-run | synthetic-test"), DataExport and the contract API in include/midigenesis/analysis/blind_listening.h (FR-001..FR-009)
- [X] T003 Write tests/unit/test_blind_listening.cpp before the implementation (2 arms x 3 original test prompts x 1 seed, 4 rater slots, 2 s trim; synthetic-test forms only)
- [X] T004 Build the test against the missing implementation and record .autonomy/evidence/MG-284/red-phase-build.log

## Phase 3: User Story 1 - Blinded, randomized trial package (P1)

- [X] T005 [US1] Test slots `scalesMatchPreregistration`, `stimuliTrimmedAndLoudnessMatched`, `studyBlindedAndCounterbalanced`, `designAndSetErrors` in tests/unit/test_blind_listening.cpp (FR-001..FR-005, SC-001, SC-002, SC-004)
- [X] T006 [US1] Implement design validation, prepareStimulus (render, trim/pad, fade, RMS match with peak ceiling), buildStudy (set checks, codes, schedules with the no-neighbour rebuild, reverse pairs, position diagnostics), manifestJson and keyJson in src/analysis/blind_listening.cpp (FR-001..FR-005)

## Phase 4: User Story 2 - Forms and data export (P1)

- [X] T007 [US2] Test slot `formsImportAndExportWithoutFakeParticipants` (blank form refused, wrong rater, rating 8, bad provenance, not locked, duplicate rater, synthetic export not eligible, human-evidence record still pending) in tests/unit/test_blind_listening.cpp (FR-006..FR-008, FR-010, SC-003)
- [X] T008 [US2] Implement ratingFormCsv, parseFilledForm and exportData in src/analysis/blind_listening.cpp (FR-006..FR-008)

## Phase 5: User Story 3 - Package on disk (P2)

- [X] T009 [US3] Test slot `writesPackage` (manifest, sealed key, forms, WAV length and hash) in tests/unit/test_blind_listening.cpp (FR-005)
- [X] T010 [US3] Implement writeStudyPackage in src/analysis/blind_listening.cpp (FR-005)

## Phase 6: Polish

- [X] T011 [P] Write docs/protocol/blind-listening.md (procedure, blinding, ordering, loudness, forms, export, analysis plan restated from preregistration v1, no fake participants) and an MG-284 note in docs/research/round2-musical-intelligence.md; do not modify preregistration-v1.json, index.json or human-evidence.json
- [X] T012 Verify: configure, build Debug and Release, ctest Release `blind_listening|audio_listening|metric|protocol`, core-only build and `blind|core` tests, `python scripts/protocol_check.py check`; save .autonomy/evidence/MG-284/feature-check.log
- [X] T013 Tick tasks and commit `feat(mg-284): ...` with the evidence logs

## Dependencies

T001 -> T002 -> T003 -> T004 -> T006 -> T008 -> T010 -> T012 -> T013; test slots written in T003; T011 parallel.

## Parallel example

T011 (protocol doc) alongside T006..T010.

## Implementation strategy

MVP = US1 + US2 (manifest and export without participants); US3 writes the package. One commit.
