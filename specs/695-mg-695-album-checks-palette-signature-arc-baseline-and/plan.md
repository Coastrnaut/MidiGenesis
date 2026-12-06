# Implementation Plan: Album checks: palette, signature, arc baseline and order profiles

**Branch**: `feat/mg-695-743-album-dedup-lab` (MG-695, R6-056) | **Date**: 2026-12-06 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/695-mg-695-album-checks-palette-signature-arc-baseline-and/spec.md`

## Summary

Check every declared album constraint on the realised tracks. Qt-free mg_core composer code: palette and
harmonic-signature checks, the arc baseline with selectable order profiles and the cross-track duplication screen in
`src/composer/album_metrics.cpp` (declared in `album_metrics.h`); the order-profile catalogue, profile scoring, the
optional stored `order_profile` field and the relaxed `arc_template` validation in `src/composer/album.cpp`
(`album.h`). The stored choice persists through the existing `ws::AlbumService::commit` (album_store.cpp stores the
canonical album JSON, so no store change is needed). The duplication screen queries the MG-743 representations, which
are built on the R6-019 all-voices lines; it has no fingerprint code of its own.

## Technical Context

**Language/Version**: C++20, mg_core (Qt-free)

**Primary Dependencies**: `composer/album.h`, `composer/album_metrics.h`, `analysis/similarity_representations.h`
(MG-743), `core/random.h` (RandomStream, portable), `core/score.h`

**Storage**: album JSON `mg.album/1` gains the optional field `order_profile` (absent = none chosen; canonical bytes of
albums without it are unchanged)

**Testing**: three CTest programs in the `mg_core_tests` runner (every preset incl. core-only), sources in
`tests/r6/album_checks/`

**Target Platform**: Windows x64, Release and Qt-free core builds

**Project Type**: library (mg_core composer)

**Performance Goals**: exhaustive baseline of 8 tracks (40,320 orders) well under 1 s; sampled baseline 10,000 orders

**Constraints**: offline, deterministic (seeded RandomStream, default seed 20261203), no new CLI command

**Scale/Scope**: albums of at most 16 tracks

## Constitution Check

| Principle | Status |
|---|---|
| I Native toolchain | Pass |
| II Offline deterministic core | Pass: pure functions, seeded portable RNG, no I/O |
| III Modular | Pass: album checks query the shared detector library |
| IV MIDI correctness | N/A |
| V Test-first | Pass: the three named tests are written first |
| VI Honest measurement | Pass: guards and descriptions; `not_applicable` / `not_measured` / `no profile chosen` instead of a pass |
| VII Provenance | Pass: fixtures are the frozen R6-004 songs and hand-built readings |

Post-design re-check: Pass.

## Design (contract: [contracts/album-checks.md](contracts/album-checks.md))

- **Order profiles** (`album.h`): `orderProfiles()` returns {name, rule}; `classic-v1` score = sum of the MG-629
  order-dependent failures (opener_strongest, energy_alternates, tempo_peak_interior, closer_calmer, closer_not_weakest,
  neighbours_distinct); `rise-v1` score = steps i -> i+1 with energy[i+1] < energy[i] - margin; `arch-v1` score: p =
  position of the highest energy (first maximum); steps before p that fall by more than the margin plus steps after p
  that rise by more than the margin, plus 1 when p is the first or last position of an album of 3 or more tracks.
  `orderProfileScore(name, readings in order, margin)`. `isOrderProfile(name)`.
- **Album record**: `Album::orderProfile` (`std::optional<std::string>`), JSON `order_profile` written only when set,
  validated against the catalogue (`ws.album.order_profile`); `arc_template` accepts any catalogue name
  (others keep the existing `ws.album.field`, so the MG-629 check keeps its diagnostics). `checkArc` uses the classic rules for `classic-v1` and, for another template,
  one order-dependent rule `<profile>_order` with failures = the profile score; `sequenceAlbum` minimises the template's
  profile score (classic unchanged).
- **Arc baseline** (`album_metrics.h`): `arcBaseline(album, readings, std::optional<std::string> orderProfile, seed)`:
  profile = argument, else `album.orderProfile`, else outcome `no_profile` ("no profile chosen", 0 orders). Exhaustive
  over all permutations when n <= 8, otherwise 10,000 Fisher-Yates shuffles from RandomStream(seed). Reports observed
  score, orders, method, seed, distribution, percentile (mid-rank), best and worst score.
- **Palette check**: per produced track, every pitched part (role not Drums/Percussion, channel != 9) whose `program`
  is not in the palette's programs is a violation {track, part, program}; outcome per track pass/fail/not_measured;
  album outcome not_applicable when the palette is empty.
- **Signature check**: tokens of `harmonicSignature` split on '-'; realised sequence = the score's chord events in
  time order with romans read by the theory song adapter (`voicedPassageFromComposition`: chord root and quality
  against the key at the onset, stored roman as fallback; MGL-compiled songs store chord symbols only), each roman
  reduced to its numeral (leading accidentals `b`/`#`, then I/V letters in either case, then an
  optional `o`/`+` quality mark; figures and extensions dropped), consecutive duplicates merged; pass when the token
  list occurs contiguously, with the 1-based bar of its first chord.
- **Duplication screen**: `duplicationScreen(album, scores, threshold?)`: every pair of produced tracks, MG-743
  `interval` representation (n 6, voices all) of each whole song, resemblance and both containments, flagged when
  resemblance >= threshold; threshold default 0.5 `provisional` or `caller_set`; outside (0, 1] ->
  `ws.album.dup_threshold`; fewer than 2 produced tracks -> outcome not_applicable.
- **JSON**: `albumChecksToJson`, `arcBaselineToJson`, `duplicationScreenToJson` (canonical mg::Json).

### Files

- `include/midigenesis/composer/album.h`, `src/composer/album.cpp` (profiles, field, validation, checkArc/sequence)
- `include/midigenesis/composer/album_metrics.h`, `src/composer/album_metrics.cpp` (checks, baseline, screen)
- `tests/r6/album_checks/album_palette_check.cpp`, `album_arc_shuffle_check.cpp`, `album_dup_screen_check.cpp`
- `tests/core/CMakeLists.txt` (registration)

## Assumptions

- `src/workspace/album_store.cpp` needs no change: it persists `albumToJson`, which carries `order_profile`; the
  persistence scenario is tested through `AlbumService::commit` and a reopened service.
- The `--order-profile` CLI option is delivered with the studio arc command (MG-702); this feature ships the API.
- The 0.5 duplication threshold is provisional and uncalibrated.
- The duplication screen uses MG-743 (which is on the R6-019 all-voices lines) instead of the MG-270 fingerprint
  directly: one detector library for every guard (clarification Q2 read with MG-743's consumer rule).

## Known issues

- Roman numerals with modal or secondary-dominant spellings (V/V) are reduced to their first numeral.

## Project Structure

```text
specs/695-mg-695-album-checks-palette-signature-arc-baseline-and/{plan,research,data-model,quickstart}.md, contracts/
include/midigenesis/composer/{album,album_metrics}.h
src/composer/{album,album_metrics}.cpp
tests/r6/album_checks/
```

## Complexity Tracking

None.
