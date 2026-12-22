# MG-703 album motif map tests

What this is: the album motif map tests.
How to run it: build the Release preset and run `ctest --preset windows-msvc-release`; the tests are listed below.

- `album_motif_map_check.cpp` - CTest `core.r6_album_motif_map`: frozen R6-004 main-01 with a track `plant` carrying
  the five-note test motif at bars 2 (exact), 6 (transposed +5), 10 (inverted), 14 (retrograde), 18 (re-rhythmed) and
  22 (augmented x2), and a track `inner` whose lower voice carries it under a held upper line (bar 26); main-02 as a
  second song, a planned track without a song version (not_measured) and a two-note motif (not_searchable). Every
  planted use is located by form or type, track, voice and bar; the JSON equals `golden/planted-map.json` (50 chance
  draws there).
- `album_motif_chance_check.cpp` - CTest `core.r6_album_motif_chance`: the Poisson-binomial band rule on hand-built
  rates; the frozen songs main-01..main-04 without the test motif stay within the chance band, the same songs with the
  motif planted twice each are above it (1,000 draws, seed 20261203); a song with no interval pool is not counted;
  4 songs x 2 motifs under 60 s.
- `album_motif_exact_check.cpp` - CTest `core.album_motif_map_exact_sites` (MG-2674): a synthetic song with the test
  motif at bars 2 (unchanged), 6 (+5) and 10 (-3) has exactly those whole uses, classified exact, transposed,
  transposed; a one-note song has no occurrence and no chance rate; the expected count equals the sum of the per-song
  chance rates and the band upper count their Poisson-binomial upper end; the map is byte-identical on repeat.
- `album_motif_fixture.h` - the five-note test motif and the helpers that plant it on a new track.
- `r6_album_motif_map.cmake` - CTest `cli.r6_album_motif_map`: `midigenesis_ws studio album motif-map` (mapped with
  coverage, band and verdict, occurrences with place, no_motifs, refusals, byte-identical rerun). Registered only when
  `midigenesis_ws` is built.
- `fixtures/album-tune.json` - album whose bible motifs are main-02's `TUNE` and a two-note `TWO`;
  `fixtures/album-empty-bible.json` - album without bible motifs.
- `golden/planted-map.json` - the reviewed map of the planted album.
