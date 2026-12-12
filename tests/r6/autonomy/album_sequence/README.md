# MG-765 album sequencing tests (R6-101)

What this is: the album sequencing tests.
How to run it: build the Release preset and run `ctest --preset windows-msvc-release`; the three tests are listed
below.

Three tests, offline, 0 USD:

- `core.r6_album_sequence` (`album_sequence_check.cpp`): constructed albums whose best order is known by construction.
  The songs are short synthetic songs built in code (`album_sequence_fixture.h`): one key, one tempo, four bars, a
  scale melody plus a chord track. Cases: five songs in C, G, D, A, E (shuffled) with `dominant` declared at every step
  (best order C G D A E, 0 violations); a tempo-band chain with one feasible order; two relation-feasible orders that
  differ in seam distance; a full tie (the input order wins); profile `rise-v1` with an all-`free` plan; profile `none`
  where planned energies change nothing (SC-004); an 8-track album sequenced exhaustively in under 30 s (SC-005).
- `core.r6_album_sequence_exact_null` (`album_sequence_null_check.cpp`): the permutation baseline on the frozen R6-004
  songs (`tests/fixtures/r6/main/songs`, compiled at seed 1): 6 tracks enumerate exactly 720 orders (method
  `exhaustive`), the distribution sums to 720, both percentiles lie in [0, 100], identical on rerun; 9 tracks sample
  100,000 orders with seed 20261203 (method `sampled`), identical on rerun; 0 and 1 tracks have nothing to order.
- `cli.r6_album_sequence` (`r6_album_sequence.cmake`): `midigenesis_ws studio album sequence --json` on scratch
  projects (outcome `sequenced` with the chosen and current order, percentiles, method and curves; the album is not
  changed; `nothing_to_order`; `ws.album.none` 7, `ws.album.order_profile` 5, `ws.album.token` 2; byte-identical rerun).

Spec: `specs/765-mg-765-album-sequencing-with-relation-objectives-and-ex/`.
