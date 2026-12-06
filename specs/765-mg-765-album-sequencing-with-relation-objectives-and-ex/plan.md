# Implementation Plan: Album sequencing with relation objectives and exact permutation baseline

**Branch**: `feat/mg-702-765-album-arc` (MG-765, R6-101) | **Date**: 2026-12-06 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/765-mg-765-album-sequencing-with-relation-objectives-and-ex/spec.md`

**Pipelining**: specify..analyze run now on MG-759's fixed contracts (branch `feat/mg-759-751-relations-fixes`,
analyze done: `specs/759-mg-759-song-to-song-key-tempo-and-seam-relations/contracts/album-relations.md`); implement
waits until MG-759 is on main.

## Summary

`mg::analysis::albumSequence` (new `include/midigenesis/analysis/album_sequence.h`, `src/analysis/album_sequence.cpp`,
mg_core analysis, Qt-free) takes the measured tracks (id, composition, planned energy), the MG-759 relation plan and an
optional profile scorer. It measures every ordered pair of tracks once per distinct step declaration with MG-759
`measurePair` / `measureSeam`, builds per-step cost tables, and evaluates every order (n <= 8) or 100,000 seeded orders
plus the current order (n > 8). It returns the best order by the lexicographic objective, the current order's
objective, both percentiles, the violation distribution and the feature curves. A thin studio handler
(`src/cli/studio_album_sequence.cpp`, mg_studio_cli) resolves album, readings, relation plan and profile (MG-695
`orderProfileScore`, catalogue frozen by MG-702) and prints the report.

## Technical Context

**Language/Version**: C++20 (mg_core analysis; mg_studio_cli)

**Primary Dependencies**: MG-759 `analysis/album_relations.h` (`measurePair`, `measureSeam`, `album::RelationPlan`,
`defaultRelationPlan`), MG-695 `composer/album.h` (`orderProfiles`, `orderProfileScore`, `TrackReadings`),
`core/random.h` (`RandomStream`), `core/score.h`; CLI: `studio_album_common.h`, `workspace/album_store.h`

**Storage**: none (read-only)

**Testing**: `core.r6_album_sequence`, `core.r6_album_sequence_exact_null` (mg_core_tests programs, every preset incl.
core-only; sources `tests/r6/autonomy/album_sequence/`), `cli.r6_album_sequence` (cmake -P over `midigenesis_ws`,
registered only when it exists)

**Target Platform**: Windows x64 Release and the Qt-free core build

**Project Type**: library function + CLI command

**Performance Goals**: 8 tracks exhaustive in under 30 s (pair measurements at most (n-1) x n x (n-1) = 392 calls,
fewer when steps share a declaration; 40,320 orders x 7 table lookups)

**Constraints**: offline, deterministic (seeded portable RNG), no new detector or metric, no album write

**Scale/Scope**: albums of at most 16 tracks (the album limit); sampled above 8

## Constitution Check

| Principle | Status |
|---|---|
| I Native toolchain | Pass |
| II Offline deterministic core | Pass: pure functions, seeded portable RNG |
| III Modular | Pass: reuses MG-759 measurements and MG-695 profiles; the analysis takes a profile scorer, not the CLI |
| IV MIDI correctness | N/A |
| V Test-first | Pass: the three named tests are written before the implementation |
| VI Honest measurement | Pass: percentiles are positions among the album's own orders; sampled baselines labelled |
| VII Provenance | Pass: constructed albums built in the test; R6-004 songs frozen |

Post-design re-check: Pass.

## Design (contract: [contracts/album-sequence.md](contracts/album-sequence.md))

- **API**: `struct SeqTrack { std::string id; const Composition* song; std::optional<double> energy; }`;
  `using ProfileScorer = std::function<std::optional<std::size_t>(const std::vector<std::size_t>& order)>`;
  `struct SeqOptions { std::uint64_t seed = 20261203; std::size_t samples = 100000; int exactLimit = 8; }`;
  `Result<SeqReport> albumSequence(tracks, const album::RelationPlan& plan, const ProfileScorer* profile, options)`;
  `Json albumSequenceJson(const SeqReport&)`.
- **Step costs**: for step p (positions p, p+1) and ordered pair (i, j): violations = `keyOutcome == fail` +
  `tempoOutcome == fail` + number of seam metrics with outcome `fail`; seam distance = sum over banded seam metrics with a
  value of max(0, lo - v, v - hi) / max(hi - lo, 1e-9). Measured through `measurePair(plan.pairs[p], song_i, song_j)` and
  `measureSeam(...)`, cached by (declaration JSON, i, j). Not-measured fields add nothing.
- **Objective**: (violations + profile score (0 for none), seam distance rounded to 1e-9, input rank) lexicographic.
  Input rank is implicit: orders are enumerated in lexicographic order of input positions and the first best is kept.
- **Enumeration**: n <= 8: `std::next_permutation` from the identity; n > 8: `RandomStream(seed).substream("album-sequence")`
  Fisher-Yates per sample, plus the current (identity) order; method and seed reported.
- **Percentile**: over all evaluated orders, 100 x (worse + equal/2) / orders where equal compares (violations, seam
  distance) only; distribution = order count per violation total.
- **Curves**: per position of the chosen order: energy (planned, null when absent), tempo (first tempo of the song),
  density (notes per bar over pitched tracks), register (mean pitch of pitched notes).
- **Plan length**: the plan must have n - 1 steps for the n measured tracks; else the default all-`free` plan is used
  and the report says so (`plan_source: default`).
- **CLI** `album sequence` (persistent store; exit codes {0,1,2,3,4,5,7}; params `order_profile` (id or `none`),
  `album`, `seed`; outcomes `sequenced`, `nothing_to_order`); unknown profile -> `ws.album.order_profile`.

### Files

- `include/midigenesis/analysis/album_sequence.h`, `src/analysis/album_sequence.cpp`
- `src/cli/studio_album_sequence.cpp`, `src/cli/studio_core.h` + `src/cli/studio_commands.cpp` (registration)
- `tests/r6/autonomy/album_sequence/album_sequence_check.cpp`, `album_sequence_null_check.cpp`,
  `r6_album_sequence.cmake`, `fixtures/`, `README.md`; `tests/core/CMakeLists.txt`, `tests/cli/CMakeLists.txt`
- regenerated command catalogue and action audit; pins-manifest and honesty-reasons entries

## Assumptions

- Constructed albums are built in the test from short synthetic songs (one key, one tempo, a few bars each) so the best
  order is known by construction; the 6- and 9-track baselines use frozen R6-004 songs.
- MG-759 measurements depend only on the two songs and the step declaration.

## Known issues

- Implement waits on MG-759 (pipelined Spec Kit, schedule rule 2).

## Complexity Tracking

None.
