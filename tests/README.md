# Tests: what five groups of tests prove

What this is: one page about five groups of tests whose folders hold only test programs, one part for each folder.
How to run it: build the Release preset and run `ctest --preset windows-msvc-release`; each part names its tests.

A folder with test data keeps its own note beside the data: how the data was made, what each file must give and when it may change.

## MG-695 album checks (R6-056)

Folder: `tests/album/checks/`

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

## MG-691 (R6-069) studio album, export, analyze and metrics tests

Folder: `tests/cli/studio/album_export/`

What this is: the tests of the studio album, export, analyze and metrics commands.
How to run it: build the Release preset and run `ctest --preset windows-msvc-release`; the tests are listed below.

- `studio_album_export_check.cpp`: `core.r6_studio_export_manifest` (mode `export`) and `core.r6_studio_album`
  (mode `album`), Qt-free, in process on an in-memory persistent host.
- `r6_studio_analyze.cmake`: `cli.r6_studio_analyze` through `midigenesis_ws` (temporary project) and
  `midigenesis_studio_core`.

Fixtures: the frozen R6-004 songs `tests/fixtures/r6/main/songs/main-01.mgl`, `main-02.mgl`, `main-03.mgl` (MG-659;
LLM-written plans, provenance in tests/fixtures/r6/README.md). Album files are written by the tests from those songs.

## MG-676 (R6-023) archive data-only renders

Folder: `tests/core/r6_archive/`

What this is: the tests of the data-only renders inside a portable archive.
How to run it: build the Release preset and run `ctest --preset windows-msvc-release`; the two tests are named below.

`core.r6_archive_data_only` and `core.r6_archive_cross_version` check the data-only renders of a portable archive
(`renders/<revision-id>.mid`, `renders/<revision-id>.notes.json`, `renders/index.json`; contract:
specs/676-mg-676-archive-data-only-renders-and-cross-version-fixt/contracts/archive-renders.md).

| File | Role |
|---|---|
| `r6_archive_checks.h` | Shared checks and the independent SMF reader (no MidiGenesis code parses the MIDI oracle). |
| `r6_archive_check.cpp` | Qt-free program (mg_core_tests), registered when the build has no Qt (core-only presets). |
| `r6_archive_sqlite_check.cpp` | Full-build program (mg_qt_tests): the Qt-free checks plus real SQLite exports with renders on and off, inspection and import, and the re-render of the committed fixture's archived snapshot. |
| `archive_replace_check.cpp` | Full-build program (MG-1282): `core.archive_replace_existing` (a failed replace keeps the old archive and gives the system's reason; without replace, a file that appears just before the last step is kept) and `core.archive_manifest_not_saved` (the old export manifest is removed when the new one was not saved; a folder that could not be flushed is only a warning). |

The committed fixture lives in `tests/fixtures/r6/archive/` (see its README for the commands that wrote it). Both
tests pass with `r6_archive_check: OK`; a core-only build prints that scenario 2.3 (project store) is skipped.

## MG-746 album near-duplicate guard tests

Folder: `tests/r6/autonomy/album_duplicates/`

What this is: the album near-duplicate guard tests.
How to run it: build the Release preset and run `ctest --preset windows-msvc-release`; the tests are listed below.

- `album_dup_guard_check.cpp` - CTest `core.r6_album_dup_guard`: frozen R6-004 songs main-01..main-04 (album ids
  one..four). Unplanted: only the pre-existing near-copy main-02/main-03 (`TUNE` and `VERSE_LINE` share an interval
  sequence) is flagged, on `LEAD` verse spans; without main-03 the album is clear with 0 flags; per-pair whole and span
  maxima are printed (the record behind the provisional thresholds). Planted: main-01 `LEAD` bars 13-20 copied into main-03 at bar 21 as one of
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
  when main-01 appears twice, clear for main-01 and main-04 with the bible motif `RIFF` masked, too_few_songs, refusals,
  byte-identical rerun; MG-3008: the branch and song version of every album track, and a completeness check that rejects
  planted alerts without versions, exempted motif uses or the status of a limit)
  and a source check that the guard files name no near-literal mechanism outside comments. Registered only when
  `midigenesis_ws` is built.
  `fixtures/album-dup-report.txt` is the recorded report of its album. When the comparison itself is changed on purpose, record it
  again from the new program, together with the checksum in the script.
- `fixtures/album-dup.json` - `mg.album/1` album whose bible motif is main-04's `RIFF`; tracks are added by the test.

## MG-765 album sequencing tests (R6-101)

Folder: `tests/r6/autonomy/album_sequence/`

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
