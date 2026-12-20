# Tasks: MG-2029 Form inference

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/form-inference.md, quickstart.md
**Tests**: requested by the ledger acceptance (`evaluation.form_inference`).

## Phase 1: Setup

- [ ] T001 Register `mg_test_program(mg_core_tests form_inference_check ...)` and the test `evaluation.form_inference` (PASS on "form_inference_check: OK", TIMEOUT 300) in tests/analysis/CMakeLists.txt

## Phase 2: Foundational

- [ ] T002 Declare `FormUnit`, `FormReading`, `inferForm`, `formReadingJson` in include/midigenesis/analysis/form_inference.h per contracts/form-inference.md ("letters in order of first appearance; a unit with fewer than 4 onsets has repeats = -1 and is never the target of a repeat; units of different tick length are never compared")

## Phase 3: User Story 1 - Infer the form (P1)

- [ ] T003 [US1] Implement units (sections, or 4-bar blocks), pitched onset multisets on a 1/8-beat grid (drums and percussion excluded by role or channel 10), the F-measure under transpositions -12..+12, the 0.8 threshold and letter assignment in src/analysis/form_inference.cpp
- [ ] T004 [US1] Write the 50 planted fixtures (fixed seed; forms AABA, ABAB, ABAC, AABB, ABCA, ABACABA, ABABCB; transposed repeats 0..+5; up to one changed note in ten; same drums in every section; a pedal in about a third) and the "match up to renaming" comparison in tests/analysis/form_inference_check.cpp; require at least 45 of 50

## Phase 4: User Story 2 - Transposed chorus (P1)

- [ ] T005 [US2] Add the case: last chorus = first chorus +2 semitones in every pitched part; same letter, transpose = 2, in tests/analysis/form_inference_check.cpp

## Phase 5: User Story 3 - Renamed labels (P1)

- [ ] T006 [US3] Add the case: the same song with labels renamed (and all labels equal) gives the identical reading and JSON, in tests/analysis/form_inference_check.cpp

## Phase 6: User Story 4 - Held pedal (P2)

- [ ] T007 [US4] Add the cases: two sections sharing only a held pedal under different material get different letters; two sections holding only the same pedal are not a repeat, in tests/analysis/form_inference_check.cpp

## Phase 7: Polish

- [ ] T008 Add `formReadingJson` (units, form, basis) and a determinism check (two runs, equal JSON) in src/analysis/form_inference.cpp and tests/analysis/form_inference_check.cpp
- [ ] T009 Build mg_core_tests, run `evaluation.form_inference`, and confirm no metric source file changed (git diff names only the new files and tests/analysis/CMakeLists.txt)

## Dependencies

T001, T002 → T003 → T004..T008 → T009.

## Implementation strategy

MVP is US1; US2-US4 are robustness cases in the same test program.
