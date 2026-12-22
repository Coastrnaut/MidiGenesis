# Tasks: Album motif map exact sites (MG-2674)

**Input**: spec.md, plan.md, research.md, data-model.md, quickstart.md in this folder.

## Phase 1: Setup

- [X] T001 Keep RESUME.md current in specs/2674-mg-2674-extends-mg-703-album-motif-map-with-chance-baseline/RESUME.md

## Phase 2: Foundational

- [X] T002 Create tests/r6/autonomy/album_motif/album_motif_exact_check.cpp with a builder for the planted song (track "plant": the MG-703 motif at bars 2, 6 (+5) and 10 (-3), at least one empty bar between sites, and no other track) and the no-op song (one held C4 for 12 bars), each built fresh on every call
- [X] T003 Register mg_test_program album_motif_exact_check and CTest core.album_motif_map_exact_sites (PASS_REGULAR_EXPRESSION "album_motif_exact_check: OK") beside MG-703's tests in tests/core/CMakeLists.txt

## Phase 3: User Story 1 - exact sites (P1)

- [X] T004 [US1] In album_motif_exact_check.cpp assert the 3 whole uses on track "plant" (bar, form prime, semitones 0/+5/-3, one shared voice) and no other whole use on that track
- [X] T005 [US1] In album_motif_exact_check.cpp classify each whole use by the FR-003 rule and assert exact, transposed, transposed

## Phase 4: User Story 2 - no-op song (P1)

- [X] T006 [US2] In album_motif_exact_check.cpp assert the no-op song's cell has 0 occurrences, 0 whole uses, chance rate null and songs searched 1

## Phase 5: User Story 3 - expected count, band, repeat (P2)

- [X] T007 [US3] In album_motif_exact_check.cpp assert expected count == sum of chance rates (1e-12) and band upper count == poissonBinomialUpper(rates, band level)
- [X] T008 [US3] In album_motif_exact_check.cpp rebuild both songs and the motif fresh and assert the dump(2) JSON artifact is byte-identical

## Phase 6: Polish

- [X] T009 List the new test in tests/r6/autonomy/album_motif/README.md (if present) and confirm MG-703's golden planted-map.json is unchanged (git diff empty)
- [ ] T010 Build mg_core_tests through the build token; run core.album_motif_map_exact_sites and core.r6_album_motif_(map|chance) through the test token
- [ ] T011 Delete RESUME.md in the last commit of this id

## Dependencies

T002 → T003 → T004..T008 (same file, sequential) → T009 → T010 → T011. No [P] tasks: one file.

## Implementation strategy

US1 first (MVP), then US2 and US3 in the same file.
