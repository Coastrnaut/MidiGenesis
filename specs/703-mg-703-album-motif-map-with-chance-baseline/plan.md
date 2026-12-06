# Implementation Plan: Album motif map with chance baseline

**Branch**: `feat/mg-702-765-album-arc` (MG-703, R6-099) | **Date**: 2026-12-06 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/703-mg-703-album-motif-map-with-chance-baseline/spec.md`

## Summary

`mg::analysis::albumMotifMap` (new `include/midigenesis/analysis/album_motif_map.h`, `src/analysis/album_motif_map.cpp`,
mg_core analysis, Qt-free) takes the album's songs (compositions, nullptr = no song version) and the bible motifs as
note lists and queries the one detector library: `searchMotifAllVoices` (MG-687, R6-019) runs the MG-680 (R6-016)
development detector on every voice line. Inverted and retrograde uses are found by querying the same function with the
inverted or retrograde motif. A chance baseline per song and motif draws 1,000 interval patterns from the song's own
interval distribution and searches them the same way. A thin studio handler (`src/cli/studio_album_motifs.cpp`,
mg_studio_cli) resolves the album's bible motifs (composer `motifShape`) into notes and prints the map.

## Technical Context

**Language/Version**: C++20 (mg_core analysis; mg_studio_cli)

**Primary Dependencies**: `analysis/motif_search.h`, `analysis/development_detector.h`, `core/random.h`
(`RandomStream`, portable), `core/score.h`; CLI: `composer/album_metrics.h` (`motifShape`), `workspace/album_store.h`

**Storage**: none (read-only)

**Testing**: `core.r6_album_motif_map`, `core.r6_album_motif_chance` (C++ programs in the `mg_core_tests` runner, every
preset incl. core-only; sources `tests/r6/autonomy/album_motif/`), `cli.r6_album_motif_map` (cmake -P over
`midigenesis_ws`, registered only when it exists)

**Target Platform**: Windows x64 Release and the Qt-free core build

**Project Type**: library function + CLI command

**Performance Goals**: an album of 4 R6-004 songs and 2 motifs maps in under 60 s in Release (1,000 chance draws x 3
forms per song and motif); tests stay within their 600 s ctest timeout

**Constraints**: offline, deterministic (seeded RandomStream), no new detector, no new error code

**Scale/Scope**: albums of at most 16 tracks; motifs of 3..64 notes (the detector's limits)

## Constitution Check

| Principle | Status |
|---|---|
| I Native toolchain | Pass |
| II Offline deterministic core | Pass: pure functions, seeded portable RNG, no I/O |
| III Modular | Pass: a query of the one detector library; analysis takes songs and note lists, not composer types |
| IV MIDI correctness | N/A |
| V Test-first | Pass: the three named tests are written before the implementation |
| VI Honest measurement | Pass: every coverage figure beside a chance band and a verdict; fragments never counted as uses |
| VII Provenance | Pass: fixtures are the frozen R6-004 songs with planted uses built in the test |

Post-design re-check: Pass.

## Design (contract: [contracts/album-motif-map.md](contracts/album-motif-map.md))

- **API**: `struct AlbumMotifInput { std::string name; std::vector<Note> notes; }` (pitched notes in time order, ticks
  at the songs' ppq); `struct AlbumSongInput { std::string id; const Composition* song; }`; `struct AlbumMotifOptions {
  int chanceDraws = 1000; std::uint64_t seed = 20261203; double band = 0.95; double songChance = 0.05; }`;
  `Result<AlbumMotifMap> albumMotifMap(songs, motifs, options)`; `Json albumMotifMapJson(const AlbumMotifMap&)`.
- **Query placement**: the motif notes are shifted to start one bar after the song's end tick, so the detector's
  "source" rule (an exact occurrence at the motif's own onset) can never claim a song note.
- **Forms**: prime = the motif; inverted = pitches mirrored around the first pitch (2*p0 - p), same rhythm; retrograde
  = notes reversed in time (onset' = end - (onset + duration)), same durations. Each form is one
  `searchMotifAllVoices` call. Finds of a later form that repeat (same track, start, end) a find of an earlier form are
  dropped (prime > inverted > retrograde).
- **Place**: bar, beat, last bar from the detector occurrence; section = the song section whose bar range
  (`startBar` 0-based, `bars`) contains bar - 1, else absent; voice label from the voice line (top1.., bottom1..).
- **Counting**: whole use = type != `fragmented`. Per song-motif cell: whole, fragments, by form, by type.
- **Chance**: interval pool of the song = consecutive pitch differences within every voice line (`voiceLines`) of every
  pitched track (drum and percussion excluded), in deterministic order. Per draw: k-1 intervals by
  `RandomStream::below(pool.size())`, starting pitch 60, the motif's onsets and durations; search in the three forms;
  `hit` when at least one whole use. Stream: `RandomStream(seed).substream("motif-map/" + songId + "/" + motifName)`.
  Pool with fewer than 1 interval: chance null, song excluded from the band.
- **Band**: Poisson-binomial distribution of the number of songs with a use (independent per-song rates), computed
  exactly by dynamic programming; upper = smallest c with P(X <= c) >= 0.95; expected = sum of rates; verdict
  `above_chance` iff observed > upper.
- **CLI** `album motif-map` (persistent store; exit codes {0,1,2,3,4,5,7}; params `album`; outcomes `mapped`,
  `no_motifs`): album revision via the shared `studio_album_common.h`; songs from `AlbumService::trackSources`
  (snapshot envelope score, nullptr when no song version); each bible motif through composer `motifShape` (pitches and
  whole-note onsets) to notes at the songs' ppq: onset = whole-note onset x 4 x ppq, duration = the gap to the next
  pitched onset (the last note lasts a quarter); a motif body that does not resolve fails with `ws.album.bible`.

### Files

- `include/midigenesis/analysis/album_motif_map.h`, `src/analysis/album_motif_map.cpp`
- `src/cli/studio_album_motifs.cpp`, `src/cli/studio_core.h` + `src/cli/studio_commands.cpp` (registration)
- `tests/r6/autonomy/album_motif/album_motif_map_check.cpp`, `album_motif_chance_check.cpp`,
  `r6_album_motif_map.cmake`, `fixtures/`, `golden/`, `README.md`; `tests/core/CMakeLists.txt`,
  `tests/cli/CMakeLists.txt`
- regenerated command catalogue and action audit; pins-manifest and honesty-reasons entries if required

## Assumptions

- Planted uses are built by the core test from frozen R6-004 songs (main-01..main-04) by adding a track with the
  planted notes at known bars, so the expected place is exact.
- The chance pool uses all voice lines, matching the observed search (all voices).
- The CLI fixture project uses `album add-track` with MGL plans that carry the motif in a MOTIF/THEME use.
- Motif notes for the CLI come from the composer's motif resolution; motif durations are the MGL rhythm lengths.

## Known issues

- Voice lines follow pitch rank, not musical lines, where voices cross (MG-687 known limit).
- Planted exact-form uses over the host song's chords come back as `reharmonised` (measured on main-01: bars 2, 10, 14
  and the lower-voice plant); the test accepts `exact` or `reharmonised` for those plants (spec Edge Cases).

## Project Structure

```text
specs/703-mg-703-album-motif-map-with-chance-baseline/{plan,research,data-model,quickstart}.md, contracts/
include/midigenesis/analysis/album_motif_map.h
src/analysis/album_motif_map.cpp
src/cli/studio_album_motifs.cpp
tests/r6/autonomy/album_motif/
```

## Complexity Tracking

None.
