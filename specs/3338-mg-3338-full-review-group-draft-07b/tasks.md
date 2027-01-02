# Tasks: Mark an intended reprise in the album near-duplicate guard (MG-3338)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/album-reprise.md
**Tests**: required. CTest regex:
`^(cli\.album_reprise_marks|cli\.r6_album_duplicates|cli\.album_dup_controls|governance\.r6_studio_catalog_docs|governance\.r6_cli_parity)$`
**Planted fault**: "clear from the mark alone": the test runs the displaced-return album (mark at 17-20, material at
21-24) and requires the pair to stay flagged; a guard that lifts every flag of a marked pair would clear it.

## Phase 1: Setup

- [x] T001 Plant fixtures in tests/r6/autonomy/album_duplicates/fixtures (all songs declare 4-bar sections; one copy has none): three songs A, B, C where C repeats A's lead bars 1-4 at bars 17-20, B holds an unmarked copy of A's bars 9-12, and C2 (variant) repeats it at bars 21-24 instead

## Phase 2: Foundational

- [x] T002 Add `RepriseMark` and `Album::repriseMarks` in include/midigenesis/composer/album.h; parse, validate and write `reprise_marks` in src/composer/album.cpp only when non-empty ("at most 16", part "1..64 bytes", bars "1..2048, first <= last", note "<= 200 bytes", no two equal; codes ws.album.reprise.count, ws.album.reprise.field, ws.album.reprise.duplicate; `onlyKeys` gains `reprise_marks`; the 12 KiB cap stays `ws.album.size`)

## Phase 3: User Story 1 - mark a flagged pair (P1)

- [x] T003 [US1] New src/cli/studio/studio_album_reprise.cpp (`addAlbumRepriseCommand` in src/cli/studio/studio_core.h, parity row in tests/cli/studio/parity/parity-map.json): list; `--mark --from T:PART:A-B --to T:PART:A-B [--note] --base TOKEN`; `--unmark N --base TOKEN`; writes through `ws::AlbumService::commit` (stale base and assistant refusals unchanged)
- [x] T004 [US1] In src/analysis/album/album_duplicates.cpp and include/midigenesis/analysis/album_duplicates.h, `albumDuplicates(songs, motifs, marks = {})`: per mark statuses honoured / unused / stale; flags no longer raised without the passages move to the mark; too_short and not_covering as in FR-006; whole-song flags only by the Edge Case rule; `albumDuplicatesJson` adds `reprise_marks` only when marks are given
- [x] T005 [US1] Pass `al.repriseMarks` in src/cli/studio/studio_album_duplicates.cpp
- [x] T006 [US1] tests/r6/autonomy/album_duplicates/album_reprise.cmake: mark A-C, pair A-C clear with mark honoured, A-B still flagged; unmark, A-C flagged again; list mode read-only; stale base exit 7; 17th mark refused; a mark on an unflagged pair is `unused`; after removing
  track C from the album the mark is `stale` and the album stays valid; the song files' bytes are unchanged by every
  run (FR-009); after an edit that removes the reprise from C the same mark becomes not_in_notes (no cache)

## Phase 4: User Story 2 - the mark is checked against the notes (P1)

- [x] T007 [US2] In src/analysis/album/album_duplicates.cpp, the passage test: the two marked passages compared alone reach the span threshold of the flagging representation, else not_in_notes with `located` (the pair's flagged span references) or empty with reason "no flagged span"
- [x] T008 [US2] In album_reprise.cmake: displaced-return album keeps the pair flagged, mark not_in_notes, located bars 21-24 (planted fault "clear from the mark alone" caught); a mark on a part or bars the song lacks is not_in_notes with its reason; a pair flagged whole and per span (C a
  near-copy of A) keeps its whole flag when only one span is marked (Edge Case rule)

## Phase 5: Polish

- [x] T009 Register `cli.album_reprise_marks` in tests/cli/CMakeLists.txt beside `cli.r6_album_duplicates` (PASS_REGULAR_EXPRESSION "album_reprise: OK", TIMEOUT 900)
- [x] T010 Regenerate tests/resources/generated/reference/cli/command-catalog.md and cli-reference.md (golden named in the commit); `cli.r6_album_duplicates` and `cli.album_dup_controls` outputs for albums without marks unchanged byte for byte
- [x] T011 Build midigenesis_ws, run `ctest -N` then the regex through the test token; commit

## Dependencies

T001-T002 first; T004 before T005-T008; T003 before T006; T009-T011 last.
