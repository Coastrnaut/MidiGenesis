# Tasks: MG-3612 · F05 Independent source review

**Input**: Design documents from `specs/3612-mg-3612-mgchart-independent-source-review/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/review-row.md, quickstart.md

**Note**: retrospective. Review work is in `C:/GIT/MidiGenesis-tmp/f-programme/F05/` (outside git, cited by SHA-256 in
quickstart.md); fixes in 6dd9bbc20 and 512ba8ba5. Tasks are ticked only after verification against the records, code
and tests.

## Phase 1: Setup

- [X] T001 Take the 292 census IDs from MG-3611 (C:/GIT/MidiGenesis-tmp/f-programme/F04/census.tsv) and split them by family into slice_A_ids.txt (130) and slice_B_ids.txt (162) in C:/GIT/MidiGenesis-tmp/f-programme/F05/

## Phase 2: Foundational

- [X] T002 Fix the review row columns and the four dispositions ("confirmed, confirmed-with-notes, defect, claim-overstated") per contracts/review-row.md for C:/GIT/MidiGenesis-tmp/f-programme/F05/review_slice_A.tsv and review_slice_B.tsv

## Phase 3: User Story 4 - Time before scaling (Priority: P3, done first by design)

- [X] T003 [P] [US4] Time a stratified sample and re-estimate in C:/GIT/MidiGenesis-tmp/f-programme/F05/slice_A_timing.md
- [X] T004 [P] [US4] Time a stratified sample and re-estimate in C:/GIT/MidiGenesis-tmp/f-programme/F05/slice_B_timing.md

## Phase 4: User Story 1 - A reviewed row for every census ID (Priority: P1)

**Independent Test**: joined slices have 292 rows, 292 distinct IDs equal to the census, each with source and disposition.

- [X] T005 [P] [US1] Review slice A in source only, one row per ID with all FR-002 fields, in C:/GIT/MidiGenesis-tmp/f-programme/F05/review_slice_A.tsv
- [X] T006 [P] [US1] Review slice B in source only, one row per ID with all FR-002 fields, in C:/GIT/MidiGenesis-tmp/f-programme/F05/review_slice_B.tsv
- [X] T007 [US1] State the source-only method and the disposition counts (167/101/14/10) and list untested claims per ID (FR-009) in C:/GIT/MidiGenesis-tmp/f-programme/F05/F05-summary.md

## Phase 5: User Story 2 - Independent second review (Priority: P1)

**Independent Test**: second_review.tsv holds all 24 disputed IDs and at least one row per family (44 families).

- [X] T008 [US2] Re-read every defect and claim-overstated row plus family samples, verdict and reason per row, in C:/GIT/MidiGenesis-tmp/f-programme/F05/second_review.tsv
- [X] T009 [US2] Feed new findings back as defects and record agreement counts in C:/GIT/MidiGenesis-tmp/f-programme/F05/F05-summary.md

## Phase 6: User Story 3 - Defects and overstated claims acted on (Priority: P2)

**Independent Test**: `catalog.f05_defect_regressions` passes; verification-exceptions.json lists no exceptions; fixtures unchanged.

- [X] T010 [US3] Declare, with its reproducer, each defect that an F09 edge context reaches (10 rows: 5 empty_scale_register source-only, sp_weighted_grammar meter_12_8 skipped, 4 at_* single_pc_chords skipped) in tests/catalog/verification-exceptions.json (MG-3616 reads it); the other 4 (tintinnabuli, ax_register_exchange, rg_additive_grouping, rg_metric_displacement) are reached by no edge context and go straight to T011/T012
- [X] T011 [US3] Fix the 14 defects (register guards, empty sieve, tintinnabuli triad, at_*/ax_* one-pitch-class chords, 1/x and 2/x refusals, sp_weighted_grammar range) in src/generators/catalog.cpp, src/generators/rhythm_grammar.cpp, src/generators/engines/stochastic_phrases.cpp, src/generators/textures/accompaniment_textures.cpp and src/generators/textures/arpeggio_extensions.cpp
- [X] T012 [US3] Add the `defects` regression command in tests/tools/catalog_verify_tool.cpp and the CTest catalog.f05_defect_regressions in tests/catalog/CMakeLists.txt; empty the exception list in tests/catalog/verification-exceptions.json
- [X] T013 [US3] Correct the 10 overstated descriptions or seed-policy reasons in src/generators/catalog.cpp and the melody_search, narrative_energy, phrase_architecture and voice_leading sources, with no output change

## Phase 7: Polish & Cross-Cutting

- [X] T014 Confirm fixture byte-identity (catalog.f09_matrix) and that no private review file is tracked in git, per quickstart.md

## Dependencies & Execution Order

T001 → T002 → T003/T004 → T005/T006 → T007 → T008 → T009 → T010 → T011 → T012/T013 → T014.
Parallel: T003 ∥ T004; T005 ∥ T006 (separate slices and reviewers).

## Implementation Strategy

MVP is US1 (a disposition for every ID). US2 adds independence; US3 acts on the findings.

## Verification notes (2026-12-17)

- T001: slice ID lists 130 + 162, disjoint, union equal to the F04 census (292).
- T002/T005/T006: both tables have the 15 contract columns; 292 rows, IDs equal to the census; every field except
  notes is filled in every row (56 rows have no notes); dispositions 167/101/14/10.
- T003/T004: both timing notes hold a stratified sample and a re-estimate.
- T007/T009: F05-summary.md states "Source-only review; no execution", the counts, 24/24 disputed agreement and
  3 new findings; 103 rows name an untested claim.
- T008: second_review.tsv has 63 rows covering all 24 disputed IDs and 44 families, each with a reason.
- T010: 54c7b45c4 held the 10 rows; 6dd9bbc20 emptied the list.
- T011/T012: guards present (generator.register, rhythm.infeasible); `mg_core_tests catalog_verify_tool defects`
  (copied gate binary of 4e3baefae) prints "defect regressions: 30 checks, 0 failures"; the test passed in gate
  20261217T051341Z.
- T013: 512ba8ba5 changes 10 text lines only (catalog.cpp and four engine sources).
- T014: catalog.f09_matrix passed in the same gate; no F05 file is tracked in git; this branch differs from 4e3baefae in
  src/ and tests/ by nothing (only a generated backlog page).
