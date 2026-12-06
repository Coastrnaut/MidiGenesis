# Tasks: Album near-duplicate guard with intended-reuse exemption (MG-746, R6-102)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/album-duplicates.md, quickstart.md
**Tests**: test-first; named tests `core.r6_album_dup_guard`, `core.r6_album_dup_mask`, `cli.r6_album_duplicates`.

## Phase 1: Setup

- [X] T001 Create tests/r6/autonomy/album_duplicates/README.md naming the three tests, the copy-planting construction (kinds labelled with the R6-018 names transpose, re_rhythm, inner_voice plus section transplant) and the fixtures
- [X] T002 Declare the API in include/midigenesis/analysis/album_duplicates.h (AlbumDupOptions, MaskedSpan, DupThreshold {representation, whole, span, status "provisional"}, DupFlag, DupPair, AlbumDupReport, albumDuplicates, albumDuplicatesJson, maskMotifOccurrences, albumDupThresholds, kAlbumDupSchema "mg.album.duplicates/1", kAlbumDupVersion "mg-746/1", kDupMinSpanSet 8) with a stub in src/analysis/album_duplicates.cpp so tests compile; re-run `cmake --preset windows-msvc-ninja`

## Phase 2: Foundational

- [X] T003 Write tests/r6/autonomy/album_duplicates/album_dup_fixture.h: compile a frozen R6-004 song, copy the notes of the pitched tracks (or one track) in a bar range of one song onto new tracks of another song at a target bar, with transforms transpose (+k), re_rhythm (durations permuted, onsets re-spaced), inner_voice (copied line under a held upper note) and none (transplant)
- [X] T004 Register `core.r6_album_dup_guard` and `core.r6_album_dup_mask` in tests/core/CMakeLists.txt (mg_core_tests programs, PASS_REGULAR_EXPRESSION "<program>: OK", TIMEOUT 600)

## Phase 3: User Story 1 - planted near-copies flagged on pair and span (P1)

**Independent test**: `core.r6_album_dup_guard`

- [X] T005 [US1] Write the failing test tests/r6/autonomy/album_duplicates/album_dup_guard_check.cpp: album main-01..main-04 unplanted -> verdict clear, 0 flags (print the per-representation maxima for the threshold record); for each kind (transpose, re_rhythm, inner_voice, transplant) a copy of a main-01 section into main-03 -> pair (main-01, main-03) flagged with a span flag whose span_a contains the source bars and span_b contains the target bars; transpose flagged by interval or contour, re_rhythm by contour, inner_voice flagged while the reference screen reports clear for that pair; every report names the library versions and the three thresholds with status provisional; reruns byte-identical; under 60 s
- [X] T006 [US1] Implement spans (sections by label, else type; 8-bar spans when no section; one span set per pitched track and span), whole and span comparisons over `representation`/`compareRepresentations` (all voices; span value = the larger containment with its direction; both sets >= 8 elements else too_small), flags against thresholds (inclusive), pair and album verdicts in src/analysis/album_duplicates.cpp
- [X] T007 [US1] Implement the reference screen per pair with `originalityScreenJson` both directions (unmasked songs, default threshold; outcome and max overlap) and `albumDuplicatesJson` (canonical order per data-model.md) in src/analysis/album_duplicates.cpp
- [X] T008 [US1] Set the provisional thresholds (lowest 0.05-grid value strictly above the unplanted maxima, not above the planted copies) in src/analysis/album_duplicates.cpp and record the measured maxima in contracts/album-duplicates.md and research.md R4

## Phase 4: User Story 2 - declared motif reuse not flagged (P1)

**Independent test**: `core.r6_album_dup_mask`

- [X] T009 [US2] Write the failing test tests/r6/autonomy/album_duplicates/album_dup_mask_check.cpp: main-02 and main-04 each with several planted uses (exact and transposed) of one five-note motif -> declared: pair clear and masked spans listed (song, motif, track, voice, bar, bar_last, notes); not declared: masked empty and the report states no bible motif was declared; a copied section that contains a motif use -> motif notes masked (masked span inside the section) and the section still flagged; maskMotifOccurrences removes exactly the occurrence's voice-line notes; a 2-note motif is not_searchable and masks nothing
- [X] T010 [US2] Implement maskMotifOccurrences (voiceLines of the track, the line with the occurrence's voice label, notes with onset in [startTick, endTick), remove the first equal (start, pitch) note each) and the motif-map call (chanceDraws 0, whole uses only) in src/analysis/album_duplicates.cpp

## Phase 5: User Story 3 - studio CLI (P1)

**Independent test**: `cli.r6_album_duplicates`

- [X] T011 [US3] Move the bible-motif-to-notes conversion into src/cli/studio_album_common.h (`albumcmd::motifInput`) and use it from src/cli/studio_album_motifs.cpp
- [X] T012 [US3] Write the failing CLI test tests/r6/autonomy/album_duplicates/r6_album_duplicates.cmake (fixtures under tests/r6/autonomy/album_duplicates/fixtures/: album holding one MGL song twice, a full transplant -> outcome flagged with pair, spans, detector, representation, threshold, value; album whose songs share only a bible motif -> clear with masked spans; one song -> too_few_songs; no album -> ws.album.none exit 7; unknown --album token -> ws.album.token exit 2; Qt-free host refused; rerun byte-identical; source check: the three guard files contain none of ngram, n-gram, shingle, hash, fingerprint, sha256, minhash outside comment lines) and register `cli.r6_album_duplicates` in tests/cli/CMakeLists.txt (only with midigenesis_ws; skip message when absent)
- [X] T013 [US3] Implement the handler and catalogue row (`album duplicates`, params {album}, outcomes flagged|clear|too_few_songs, side effect read, codes {0,1,2,3,4,5,7}, output schema in the catalogue subset) in src/cli/studio_album_duplicates.cpp; declare in src/cli/studio_core.h and register in src/cli/studio_commands.cpp

## Phase 6: Polish

- [X] T014 Regenerate docs/lab/reference/cli/command-catalog.md and the studio action audit; honesty-reasons entry for r6_album_duplicates.cmake; pins-manifest entry for the unknown-token case (cmake -DCLASS=pins -P cmake/goldens_update.cmake)
- [X] T015 Test-count check: `ctest --preset agent-ninja-release -N -R "^(core\.r6_album_dup_guard|core\.r6_album_dup_mask|cli\.r6_album_duplicates)$"` gives 3; run them green (the core-release build and core tests run in the lead's gate; agents never build windows-msvc-core*)
- [X] T016 Evidence under .autonomy/evidence/MG-746/ (command, exit code, log sha256, revision); checklist count 0; final report

## Dependencies

T002 -> all; T003 -> T005, T009; US1 (T005-T008) before US2 (T009-T010) since both edit album_duplicates.cpp; T011 -> T013; US3 after US1/US2; Polish last.

## Parallel examples

T001 and T003 [different files]; T009 can be written while T006 is implemented; T011 alongside T009.

## Implementation strategy

MVP = US1 (guard on unmasked songs); then the mask (US2); then the CLI (US3).

## Phase 7: Convergence

- [X] T017 Add the representation unit (`unit`, from simReprUnit) to every flag of albumDuplicatesJson in src/analysis/album_duplicates.cpp and check it in tests/r6/autonomy/album_duplicates/album_dup_guard_check.cpp per FR-004 (partial)
