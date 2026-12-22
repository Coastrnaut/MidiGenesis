# Tasks: Correct an imported song's notation without changing its timing (extends MG-017)

**Input**: specs/2277-mg-2277-extends-mg-017-import-and-normalization/ (plan, spec, research, data-model, contracts/notation-correction.md)
**Tests**: requested (backlog.r8_004.ac01).

## Phase 1: Setup

- [ ] T001 Declare `NotationCorrection`, `CorrectionOutcome` and `correctNotation` per contracts/notation-correction.md in include/midigenesis/analysis/notation_correction.h

## Phase 2: User Story 1 - fix a wrong key or meter before opening (P1)

- [ ] T002 [US1] Implement key validation ("tonic 0..11, scale known to the theory library") and the opening-key correction (keyDeclared = true; later key changes and chords untouched) in src/analysis/notation_correction.cpp
- [ ] T003 [US1] Implement the meter correction: validate ("numerator 1..64, denominator power of two dividing 4 x PPQ"), rebuild the time map from the same PPQ and tempos, re-anchor later meter changes in order, then key changes and section start/end, by tick; refuse `notation.would_move` naming the item and bar when a tick is not a bar start; on any refusal the song is unchanged, in src/analysis/notation_correction.cpp
- [ ] T004 [US1] No-change outcome ("The song already has this notation; nothing was changed.") in src/analysis/notation_correction.cpp
- [ ] T005 [US1] Test program building its own format 0 SMF bytes (3/4 opening meter, a later 4/4 meter, a key signature, notes), read with readSmf/smfToComposition (MG-017 pairing asserted), plus a section; cases: key fix, allowed meter fix with re-anchoring, refused meter fix, bad key, bad meter, no change, undeclared key, in tests/core_standalone/mg2277_notation_correction.cpp
- [ ] T006 [US1] Register `backlog.r8_004.ac01` (PASS_REGULAR_EXPRESSION "mg2277_notation_correction ac01: OK") in tests/analysis/CMakeLists.txt

## Phase 3: Polish

- [ ] T007 Reconfigure, build mg_core_tests through the token, run `r8_004|import_preview|midi\.`
- [ ] T008 Planted control: re-anchor by bar number instead of tick → ac01 fails; revert
- [ ] T009 Test-honesty and interface index check; remove RESUME.md

## Dependencies

T001 → T002-T004 → T005-T006 → T007-T009.

## Implementation Strategy

One story; MVP is the whole feature.
