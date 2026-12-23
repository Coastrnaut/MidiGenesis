# Tasks: the album's duplicate check shows weak signs as hints (MG-4196)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/album-duplicates-v2.md, quickstart.md
**Tests**: requested (planted faults for AC-1 and AC-3).

## Phase 1: Setup

- [ ] T001 Synthetic song builders in tests/core_standalone/album_dup_hints_check.cpp: a melody A; B with A's contour and other intervals and rhythm; A moved from major to minor; a bible motif and a song B whose prime reprise of it on one track has two notes moved by 1 and 2 semitones in the motif's rhythm; two near misses (a note left out; a note moved by 3)

## Phase 2: Foundational

- [ ] T002 include/midigenesis/analysis/album_duplicates.h: kAlbumDupSchema "mg.album.duplicates/2", kAlbumDupVersion "mg-4196/1", `std::string kind = "whole";` in MaskedSpan ("whole" | "bent"), verdict comments "flagged | worth_a_look | clear" on DupPair and "flagged | worth_a_look | clear | too_few_songs" on AlbumDupReport

## Phase 3: User Story 1 - contour-only is a hint (P1)

- [ ] T003 [US1] Case `contour` in album_dup_hints_check.cpp: the A/B pair is worth_a_look with its contour flags and values, the album worth_a_look, albumFindings gives 0 near_duplicate for it; planted: the same report with the pair verdict set to "flagged" must be rejected by the case's checker
- [ ] T004 [US1] Register album_dup_hints_check in mg_core_tests and the tests core.album_dup_hints_{contour,mode,bent,studio} in tests/core/CMakeLists.txt (PASS_REGULAR_EXPRESSION "album_dup_hints_check: OK", TIMEOUT 300)
- [ ] T005 [US1] src/analysis/album/album_duplicates.cpp: pair verdict "flagged" when a flag of interval (whole or span) or onset (whole) exists, "worth_a_look" when all flags are contour, "clear" without flags; album verdict flagged > worth_a_look > clear; the threshold rule text adds "a pair whose flags are all contour is worth a look"
- [ ] T006 [US1] Readers: src/composer/album_findings.cpp:129 keeps `verdict != "flagged"` (comment MG-4196); src/analysis/album/album_duplicate_controls.cpp:262 keeps the baseline over `verdict == "clear"` (comment: pairs without flags, as before)

## Phase 4: User Story 2 - a copy in another mode is shown (P1)

- [ ] T007 [US2] Case `mode` in album_dup_hints_check.cpp: the A/minor-A pair is not clear and lists a contour flag

## Phase 5: User Story 3 - a bent reprise counts as declared (P1)

- [ ] T008 [US3] Case `bent` in album_dup_hints_check.cpp: masked lists the reprise with kind "bent" and the pair is clear; with no bible motif the pair is not clear; the two near misses are not masked; planted: a report without the bent entry (the mask of today) must be rejected
- [ ] T009 [US3] src/analysis/album/album_duplicates.cpp: for each fragmented prime occurrence of a searched motif, try each alignment k of the motif ("for every i, V has a note with onset s + (M[i].start - M[0].start) and length M[i].duration; at least ceil(n/2) have d_i = 0 and every |d_i| <= 2"); the first that holds removes those notes and adds a MaskedSpan with kind "bent"; whole uses keep kind "whole"; no word from the source check's list (r6_album_duplicates.cmake:147) outside comments
- [ ] T010 [US3] albumDuplicatesJson: `kind` on each masked entry; the detector's `mask` text names whole and bent uses

## Phase 6: User Story 4 - values unchanged, versioned (P2)

- [ ] T011 [US4] Case `studio` in album_dup_hints_check.cpp: `studio album duplicates --json` through the in-process studio on a project the test builds in a memory store from the T001 songs (as tests/cli/studio/album_versions/album_versions_check.cpp does) gives schema mg.album.duplicates/2 and the verdict words of the contract
- [ ] T012 [US4] src/cli/studio/studio_album_duplicates.cpp:85 output description "mg.album.duplicates/2"; tests/r6/autonomy/album_duplicates/album_dup_controls.cmake:77 expects /2; docs/cli/README.md row of `studio album duplicates` says that contour-only pairs are worth a look and bent reprises are masked

## Phase 7: Polish

- [ ] T013 Header comments naming MG-4196 in album_duplicates.h/.cpp and the new test
- [ ] T014 With the next shared build (a77): record tests/fixtures/album_duplicates/album-dup-report.txt and the Windows checksum in tests/r6/autonomy/album_duplicates/r6_album_duplicates.cmake:322 again (tests/README.md:90); show that the new report differs from the old one only in schema, guard version, verdict words, masked kinds and rule text; regenerate the catalog pages; then `ctest -R "^core\.album_dup_hints_|album_dup|r6_album_duplicates|album_findings|auto_album|catalog"`

## Dependencies

T001 → T003, T007, T008, T011. T002 → T005, T009, T010. US1 before US3 (same file). T014 last.

## Strategy

MVP = US1. US3 adds the bent mask in the same file.
