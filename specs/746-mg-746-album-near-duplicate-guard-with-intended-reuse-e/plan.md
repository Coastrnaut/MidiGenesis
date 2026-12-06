# Implementation Plan: Album near-duplicate guard with intended-reuse exemption

**Branch**: `feat/mg-702-765-album-arc` (MG-746, R6-102) | **Date**: 2026-12-06 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/746-mg-746-album-near-duplicate-guard-with-intended-reuse-e/spec.md`

## Summary

`mg::analysis::albumDuplicates` (new `include/midigenesis/analysis/album_duplicates.h`,
`src/analysis/album_duplicates.cpp`, mg_core analysis, Qt-free) takes the album's songs (compositions, nullptr = no song
version) and the bible motifs as note lists. It (1) locates bible-motif occurrences with the MG-703 `albumMotifMap`
(chance draws 0) and masks their notes (the notes of the reported voice line inside the occurrence's tick range, taken
from MG-687 `voiceLines`); (2) compares every pair of masked songs with the MG-743 `representation` /
`compareRepresentations` (interval, contour, onset; all voices) whole and section by section; (3) runs the MG-669
`originalityScreenJson` (R6-008) on each pair of unmasked songs as the reference detector; (4) raises flags against
provisional thresholds per representation. A thin studio handler (`src/cli/studio_album_duplicates.cpp`, mg_studio_cli)
resolves the album and its bible motifs (shared with MG-703) and prints the report.

## Technical Context

**Language/Version**: C++20 (mg_core analysis; mg_studio_cli)

**Primary Dependencies**: `analysis/album_motif_map.h` (MG-703), `analysis/similarity_representations.h` (MG-743),
`analysis/motif_search.h` (MG-687 `voiceLines`), `analysis/originality_screen.h` (MG-669), `core/score.h`; CLI:
`studio_album_common.h`, the MG-703 bible-motif-to-notes helper, `workspace/album_store.h`

**Storage**: none (read-only)

**Testing**: `core.r6_album_dup_guard`, `core.r6_album_dup_mask` (C++ programs in the `mg_core_tests` runner, every
preset incl. core-only; sources `tests/r6/autonomy/album_duplicates/`), `cli.r6_album_duplicates` (cmake -P over
`midigenesis_ws`, registered only when it exists; it also runs the source check over the guard's own files)

**Target Platform**: Windows x64 Release and the Qt-free core build

**Project Type**: library function + CLI command

**Performance Goals**: an album of 4 R6-004 songs completes in under 60 s in Release (6 pairs x 3 representations x
sections^2 span comparisons plus one motif search per song and motif)

**Constraints**: offline, deterministic, no n-gram / hash / fingerprint code of its own, no new error code, thresholds
not caller-settable in this feature

**Scale/Scope**: albums of at most 16 tracks (120 pairs); sections per song as declared (8-bar spans otherwise)

## Constitution Check

| Principle | Status |
|---|---|
| I Native toolchain | Pass |
| II Offline deterministic core | Pass: pure functions, no I/O, no randomness (chance draws 0) |
| III Modular | Pass: a query of the one detector library; analysis takes songs and note lists, not composer types |
| IV MIDI correctness | N/A |
| V Test-first | Pass: the three named tests are written before the implementation |
| VI Honest measurement | Pass: thresholds reported with status `provisional`; a similarity measurement, never an originality judgement; unknown comparisons never flagged and never zero |
| VII Provenance | Pass: fixtures are the frozen R6-004 songs with copies built in the test from another frozen song |

Post-design re-check: Pass.

## Design (contract: [contracts/album-duplicates.md](contracts/album-duplicates.md))

- **API**: `struct AlbumDupOptions { bool screen = true; }`; `Result<AlbumDupReport> albumDuplicates(const
  std::vector<AlbumSongInput>& songs, const std::vector<AlbumMotifInput>& bibleMotifs, const AlbumDupOptions& = {})`;
  `Json albumDuplicatesJson(const AlbumDupReport&)`; `const std::vector<DupThreshold>& albumDupThresholds()`;
  `Composition maskMotifOccurrences(const Composition&, const std::vector<AlbumMotifOccurrence>&,
  std::vector<MaskedSpan>*)` (exposed for `core.r6_album_dup_mask`).
- **Mask**: `albumMotifMap(songs, motifs, {chanceDraws = 0})`; for every whole-use occurrence (type not `fragmented`)
  take `voiceLines(track)`, the line whose label is the occurrence's voice, and its notes with onset in
  [startTick, endTick); remove from the track the first note with the same onset and pitch for each. One masked span per
  occurrence: song, motif, track, voice, bar, last bar, notes removed. Motifs that are not searchable mask nothing and
  are listed with their reason.
- **Spans**: a song's spans are its declared sections (label, else type; bars startBar+1 .. startBar+bars; ticks from
  the time map); a song without sections gets consecutive 8-bar spans over its length.
- **Whole comparison**: per pair and representation, `representation(masked, repr)` of each song (all voices, every
  pitched track) and `compareRepresentations`; flag kind `whole` when known and resemblance >= whole threshold.
- **Span comparison**: per pair, representation, span a of song A and span b of song B: sets with
  `ReprSelection{track=t, spanStart, spanEnd}` per pitched track t (a track span: one track inside one section); `known` requires both sets to hold at least `kDupMinSpanSet` (8)
  distinct elements (else `too_small`, counted, not flagged); value = max(containment a in b, containment b in a), the
  direction reported; flag kind `span` when value >= span threshold. All flags are listed (sorted by pair, kind,
  representation, span a, span b).
- **Provisional thresholds** (`status: provisional`, version `mg-746/1`): set in implementation as the lowest value on a
  0.05 grid strictly above the maximum observed on every unplanted pair of the frozen songs main-01..main-04 (masked
  with no motif) and at most the value of the planted copies in `core.r6_album_dup_guard`; recorded in the contract and
  research.md with the measured maxima. The frozen values come from E32 later (versioned change).
- **Reference detector**: per pair, `originalityScreenJson(A, {source B})` and `(B, {source A})` on the unmasked songs,
  default threshold; reported as `reference` with outcome and max overlap per direction; never part of the verdict.
- **Verdicts**: pair `flagged` iff >= 1 flag; album `flagged` iff any pair flagged, else `clear`; fewer than two songs
  with a version: outcome `too_few_songs`, no pair.
- **CLI** `album duplicates` (persistent store; exit codes {0,1,2,3,4,5,7}; params `album`; outcomes `flagged`, `clear`,
  `too_few_songs`): album revision via `studio_album_common.h`; songs from `AlbumService::trackSources`; bible motifs to
  notes through the MG-703 helper moved to `studio_album_common.h` (`albumcmd::motifInput`) so both commands share one
  conversion.
- **Source check**: `cli.r6_album_duplicates` reads `src/analysis/album_duplicates.cpp`,
  `include/midigenesis/analysis/album_duplicates.h` and `src/cli/studio_album_duplicates.cpp` and fails on any of the
  words `ngram`, `n-gram`, `shingle`, `hash`, `fingerprint`, `sha256`, `minhash` (case-insensitive) outside comment
  lines.

### Files

- `include/midigenesis/analysis/album_duplicates.h`, `src/analysis/album_duplicates.cpp`
- `src/cli/studio_album_duplicates.cpp`, `src/cli/studio_album_common.h` (shared motif conversion),
  `src/cli/studio_album_motifs.cpp` (uses the shared helper), `src/cli/studio_core.h` + `src/cli/studio_commands.cpp`
  (registration)
- `tests/r6/autonomy/album_duplicates/album_dup_guard_check.cpp`, `album_dup_mask_check.cpp`, `album_dup_fixture.h`,
  `r6_album_duplicates.cmake`, `fixtures/`, `README.md`; `tests/core/CMakeLists.txt`, `tests/cli/CMakeLists.txt`
- regenerated command catalogue and action audit; pins-manifest and honesty-reasons entries if required

## Assumptions

- Cross-song copies are built by the core test: a span of one frozen song's pitched tracks (or its melody line) is
  copied into another frozen song on new tracks at known bars, transposed, re-rhythmed (durations permuted, onsets
  re-spaced), re-voiced (placed below a held upper line) or unchanged (section transplant). The R6-018 transform names
  label the kinds; `plantTransform` itself plants within one song and is not used.
- The masking uses the same voice lines as the motif map, so masked notes are exactly the occurrence's notes.

## Known issues

- Voice lines follow pitch rank, not musical lines, where voices cross (MG-687 known limit); a masked occurrence in a
  crossing passage may leave a note.

## Project Structure

```text
specs/746-mg-746-album-near-duplicate-guard-with-intended-reuse-e/{plan,research,data-model,quickstart}.md, contracts/
include/midigenesis/analysis/album_duplicates.h
src/analysis/album_duplicates.cpp
src/cli/studio_album_duplicates.cpp
tests/r6/autonomy/album_duplicates/
```

## Complexity Tracking

None.
