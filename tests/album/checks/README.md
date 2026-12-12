# MG-695 album checks (R6-056)

What this is: the album checks tests: every declared album constraint is measured on the realised tracks.
How to run it: build the Release preset and run `ctest --preset windows-msvc-release`; the tests are listed in the
table below.

Checks that every declared album constraint is measured on the realised tracks
(contract: `specs/695-mg-695-album-checks-palette-signature-arc-baseline-and/contracts/album-checks.md`).

| Test | Source | What it proves |
|---|---|---|
| `core.r6_album_palette` | `album_palette_check.cpp` | a program outside the declared palette on a pitched part is reported (album track, song part, program); drums never; clean tracks give no flag; the harmonic signature is found with the bar of its first chord, a miss is reported |
| `core.r6_album_arc_shuffle` | `album_arc_shuffle_check.cpp` | the arc baseline of a chosen order profile (classic-v1, rise-v1, arch-v1) against all 720 orders of 6 tracks (or 10,000 seeded orders above 8 tracks); best order percentile >= 99 and worst <= 1 for classic-v1; "no profile chosen" without a profile; the stored `order_profile` survives commit and reopen and is named in the export manifest |
| `core.r6_album_dup_screen` | `album_dup_screen_check.cpp` | every pair of produced tracks in the MG-743 interval representation; a transposed copy is flagged at the provisional 0.5 threshold, no unrelated pair is; threshold value and status are stated |

Fixtures: the frozen R6-004 songs (`tests/fixtures/r6/main/songs`, compiled with seed 20261203), the MG-629 album
fixture and readings built in the tests. No goldens, no hashes. Offline; Qt-free core.
