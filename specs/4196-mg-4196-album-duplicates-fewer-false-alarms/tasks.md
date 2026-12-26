# Tasks: the album's duplicate check shows weak signs as hints (MG-4196)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/album-duplicates-v2.md, quickstart.md
**Tests**: requested (planted faults for AC-1, AC-3 and AC-4). Rewritten after the lead ruling of 2026-12-22 (verdict stays).

## Phase 1: Setup

- [X] T001 Synthetic song builders in tests/core_standalone/album_dup_hints_check.cpp: a melody A; B with A's contour and other intervals and rhythm; A moved from major to minor; a bible motif and a song B whose prime reprise of it on one track has two notes moved by 1 and 2 semitones in the motif's rhythm; two near misses (a note left out; a note moved by 3); two unrelated songs for an album without hints

## Phase 2: Foundational

- [X] T002 include/midigenesis/analysis/album_duplicates.h: kAlbumDupHintsVersion "mg-4196/1"; `std::string level;` in DupPair ("worth_a_look" or empty) and AlbumDupReport; `std::string kind = "whole";` in MaskedSpan ("whole" | "bent"); comments

## Phase 3: User Story 1 - contour-only is a hint (P1)

- [X] T003 [US1] Case `contour`: the A/B pair has verdict flagged and level worth_a_look with its contour flags, the album level worth_a_look, albumFindings gives the same number of near_duplicate findings and their statements start "worth a look"; the count of pairs with verdict flagged equals the count with flags; planted: the pair without level must be rejected
- [X] T004 [US1] Register album_dup_hints_check in mg_core_tests and the tests core.album_dup_hints_{contour,mode,bent,same,studio} in tests/core/CMakeLists.txt (PASS_REGULAR_EXPRESSION "album_dup_hints_check: OK", TIMEOUT 300) and its honesty reason
- [X] T005 [US1] src/analysis/album/album_duplicates.cpp: pair level "worth_a_look" when every flag's representation is contour; album level when the verdict is flagged and every flagged pair has the level; JSON `level` only when set; verdict unchanged
- [X] T006 [US1] src/composer/album_findings.cpp: a worth-a-look pair's finding statement "worth a look: contour resembles OTHER (...)"; kind and count unchanged

## Phase 4: User Story 2 - a copy in another mode is shown (P1)

- [X] T007 [US2] Case `mode`: the A/minor-A pair has verdict flagged and lists a contour flag

## Phase 5: User Story 3 - a bent reprise counts as declared (P1)

- [X] T008 [US3] Case `bent`: masked lists the reprise with kind "bent" and the pair is clear; with no bible motif the pair is not clear; the two near misses are not masked; planted: the report without the bent entry must be rejected
- [X] T009 [US3] album_duplicates.cpp: for each fragmented prime occurrence of a searched motif, try each alignment k ("for every i, V has a note with onset s + (M[i].start - M[0].start) and length M[i].duration; at least ceil(n/2) have d_i = 0 and every |d_i| <= 2"); the first that holds removes those notes and adds a MaskedSpan with kind "bent"; no word of the source check's list (r6_album_duplicates.cmake:147) outside comments
- [X] T010 [US3] albumDuplicatesJson: `"kind": "bent"` on bent entries only; `detector.hints_version` only when a level or a bent entry exists; the `mask` text names bent uses only then

## Phase 6: User Story 4 - other reports keep their bytes (P2)

- [X] T011 [US4] Cases `same` (no level, kind or hints_version key in the JSON of an album without hints; planted: the stored verdict changed to "worth_a_look" must be rejected) and `studio` (`studio album duplicates --json` through the in-process studio on a project built in a memory store from the T001 songs, as tests/cli/studio/album_versions/album_versions_check.cpp does: level and verdict as the library)
- [X] T012 [US4] src/cli/studio/studio_album_duplicates.cpp output description names `level` and `hints_version`; docs/cli/README.md row of `studio album duplicates` says that contour-only pairs carry the level worth_a_look and bent reprises are masked -> reopened (reader II, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md): the output description names the level (studio_album_duplicates.cpp:85), but the command row summary (:100) is unchanged and the catalog has no worth_a_look yet; the README row now names it by hand (records/gate-1), the summary and the catalog wait for T014 (reader tick01, 2026-12-24: src/cli/studio/studio_album_duplicates.cpp:85, :99-101; docs/cli/README.md:3944; command-catalog.md:22360, :22422; governance.r6_studio_catalog_docs Passed)

## Phase 7: Polish

- [X] T013 Header comments naming MG-4196 in album_duplicates.h/.cpp and the new test
- [x] T014 With the next shared build (a77): `ctest -R "^core\.album_dup_hints_|album_dup|r6_album_duplicates|album_findings|auto_album|catalog"`; the recorded guard report (tests/fixtures/album_duplicates/album-dup-report.txt) must keep its bytes; regenerate the catalog pages (reader judge B, 2026-12-24: right; gate 3 20261224T145510Z; the tests Passed, no test named album_findings is registered, and the catalog pages are shown only by the green catalog checks, not by a regenerated file)

T001-T013: written, not yet compiled or run.
- T004 (in tests/r6/autonomy/album_duplicates/album_dup_hints_check.cpp, linked with mg_studio_cli; the honesty row is the existing mg_core_tests.exe entry)
- T012 (the output description only: the command row and docs/cli/README.md are generated from the catalog and are regenerated in T014)

## Dependencies

T001 → T003, T007, T008, T011. T002 → T005, T009, T010. US1 before US3 (same file). T014 last.

## Phase 8: Convergence

- [x] T015 Turn core.album_dup_hints_* red with the code plants planted-4196-no-level.patch, planted-4196-no-bent.patch and planted-4196-near-miss.patch (outside the repository), beside the in-test answer plants, per FR-009, SC-005 and group brief rule 4 (missing) (logs read 2026-12-25 in C:/GIT/MidiGenesis-tmp/spec-handover/g6-plants-run-2026-12-24/, each with its build log, rc=0, naming the patch: near-miss, round1-test.log:1050-1053, core.album_dup_hints_bent Failed, "a note moved by 3 is not bent"; no-level, round3-test.log:731-735 and 752-755, core.album_dup_hints_contour Failed, "the pair has no level worth_a_look", and core.album_dup_hints_studio Failed, "pair one-two breaks the level rule"; no-bent, round9-test.log:663-666, core.album_dup_hints_bent Failed, "0 bent entries in four, expected 2")
