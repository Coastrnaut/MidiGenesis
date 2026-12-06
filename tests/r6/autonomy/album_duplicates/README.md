# MG-746 album near-duplicate guard tests

- `album_dup_guard_check.cpp` - CTest `core.r6_album_dup_guard`: frozen R6-004 songs main-01..main-04 (album ids
  one..four). Unplanted: verdict clear, no flag; the largest whole and span values per representation are printed (the
  record behind the provisional thresholds). Planted: main-01 LEAD bars 13-20 copied into main-03 at bar 21 as one of
  the R6-018 kinds `transpose` (+3), `re_rhythm` (durations rotated, onsets re-spaced) and `inner_voice` (the line
  under a held upper note), or every pitched track of those bars transplanted unchanged; the pair (one, three) carries
  a span flag on the right spans and no other pair is flagged. Reruns are byte-identical; each album runs under 60 s.
- `album_dup_mask_check.cpp` - CTest `core.r6_album_dup_mask`: a five-note motif planted four times in main-02 and
  main-04 is masked when declared (pair clear, masked spans listed) and flagged when not; the exact mask removes only
  the occurrence's voice-line notes; a transplant holding a motif use is masked on both sides and still flagged; a
  2-note motif is not_searchable.
- `album_dup_fixture.h` - compiles a frozen song and copies bars of one song onto new tracks of another (`copy`, or
  `copy_<track>` for a transplant) with the transforms above.
- `r6_album_duplicates.cmake` - CTest `cli.r6_album_duplicates`: `midigenesis_ws studio album duplicates` (flagged
  when main-02 appears twice, clear with the bible motif TUNE masked, too_few_songs, refusals, byte-identical rerun)
  and a source check that the guard files name no near-literal mechanism outside comments. Registered only when
  `midigenesis_ws` is built.
- `fixtures/album-dup.json` - `mg.album/1` album whose bible motif is main-02's TUNE theme; tracks are added by the test.
