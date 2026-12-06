# Tasks: Album motif map with chance baseline (MG-703)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/album-motif-map.md
**Tests**: required (test-first): `core.r6_album_motif_map`, `core.r6_album_motif_chance`, `cli.r6_album_motif_map`

## Phase 1: Setup

- [X] T001 Create tests/r6/autonomy/album_motif/README.md naming the three tests, the planted album construction and the golden file
- [X] T002 Declare the API (AlbumMotifInput, AlbumSongInput, AlbumMotifOptions{chanceDraws 1000, seed 20261203, band 0.95, songChance 0.05}, AlbumMotifMap, albumMotifMap, albumMotifMapJson, schema `mg.album.motif_map/1`) in include/midigenesis/analysis/album_motif_map.h with a stub in src/analysis/album_motif_map.cpp so tests compile

## Phase 2: Foundational

- [X] T003 Register the two core test programs in tests/core/CMakeLists.txt (`core.r6_album_motif_map`, `core.r6_album_motif_chance`, PASS_REGULAR_EXPRESSION "<program>: OK", TIMEOUT 600) and re-run `cmake --preset windows-msvc-ninja`

## Phase 3: User Story 1 - locate uses (P1)

- [X] T004 [US1] Write the failing test tests/r6/autonomy/album_motif/album_motif_map_check.cpp: from frozen R6-004 main-01 add a track with the motif planted at known bars as exact, transposed (+5), inverted, retrograde, re-rhythmed and augmented (x2); assert each is found with the planted form/type and bar (and its section); a lower-voice plant (motif under a sustained higher line in one track) is found in a `bottom`/lower voice; a 2-note motif is `not_searchable`; a nullptr song is `not_measured`; reruns give identical JSON; the JSON equals golden/planted-map.json byte for byte
- [X] T005 [US1] Implement occurrence search: query placement after the song end, three forms via searchMotifAllVoices, duplicate drop by (track, start, end) with prime > inverted > retrograde, section lookup (startBar 0-based), per-cell counts (whole = type != "fragmented") in src/analysis/album_motif_map.cpp
- [X] T006 [US1] Implement albumMotifMapJson (canonical order, data-model.md fields) and write golden tests/r6/autonomy/album_motif/golden/planted-map.json after review; add its pins-manifest entry

## Phase 4: User Story 2 - chance baseline (P1)

- [X] T007 [US2] Write the failing test tests/r6/autonomy/album_motif/album_motif_chance_check.cpp: album of frozen songs main-01..main-04 and a motif none of them uses -> songs_with_use <= band_upper_count and verdict within_chance; album of 4 songs with planted uses -> above_chance; chance_rate and chance_mean present per cell and identical on rerun; a hand-built Poisson-binomial case (rates {0.5,0.5}: upper count 2; rates {0.1,0.1,0.1,0.1}: upper 2, since P(X<=1) = 0.9477) checks the band rule; the map of 4 songs x 2 motifs takes < 60 s (SC-005); a song with one pitched note has chance_rate null and is excluded from the band
- [X] T008 [US2] Implement the interval pool (voiceLines of pitched tracks), seeded draws (RandomStream(seed).substream("motif-map/<song>/<motif>")), chance rate and mean, Poisson-binomial band and verdicts, found_above_chance in src/analysis/album_motif_map.cpp; expose the band helper for the test

## Phase 5: User Story 3 - studio CLI (P1)

- [X] T009 [US3] Write the failing CLI test tests/r6/autonomy/album_motif/r6_album_motif_map.cmake (project, album create from fixtures/album.json with one bible motif, add-track of two MGL plans carrying the motif; outcome mapped with uses; empty-bible album -> no_motifs; no album -> ws.album.none exit 7; unknown --album token -> ws.album.token exit 2; a bible motif body that does not resolve cannot be stored, so ws.album.bible is covered by the core resolution path; Qt-free host refused; rerun byte-identical) and register `cli.r6_album_motif_map` in tests/cli/CMakeLists.txt (only with midigenesis_ws)
- [X] T010 [US3] Implement the handler and catalogue row (`album motif-map`, params {album}, outcomes mapped|no_motifs, side effect read, codes {0,1,2,3,4,5,7}) in src/cli/studio_album_motifs.cpp; register in src/cli/studio_core.h and src/cli/studio_commands.cpp

## Phase 6: Polish

- [X] T011 Regenerate docs/lab/reference/cli/command-catalog.md and the studio action audit; pins-manifest and honesty-reasons entries (tests/fixtures/pins-manifest.json, tests/r6/end_user_paths/honesty-reasons.json) as their checks require
- [X] T012 Test-count check: `ctest --preset agent-ninja-release -N -R "^(core\.r6_album_motif_map|core\.r6_album_motif_chance|cli\.r6_album_motif_map)$"` gives 3; run them green (the core-release build and core tests run in the lead's gate; agents never build windows-msvc-core*)
- [ ] T013 Evidence under .autonomy/evidence/MG-703/ (command, exit code, log sha256, revision); checklist count 0; final report

## Dependencies

T002 -> T003 -> T004/T007; T004 -> T005 -> T006; T007 -> T008; T005, T008 -> T009 -> T010 -> T011 -> T012 -> T013.

## Parallel Example

T004 and T007 (different test files) can be written together.

## Implementation Strategy

MVP = US1 (located uses); then the chance baseline (US2); then the CLI (US3).
