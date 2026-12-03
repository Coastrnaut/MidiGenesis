# MG-635 evidence: genre presets

Branch `feat/mg-635-genre-presets` (warm slot 5). Spec Kit: `specs/635-mg-635-genre-presets/`.

## Acceptance mapping
| Criterion | Evidence |
|---|---|
| Pop, rock, lofi/hip-hop, R&B, trap presets with cited conventions | `src/generators/genre_profiles.cpp` (ids `pop`, `rock`, `lofi_hiphop`, `rnb`, `trap`, appended after the 52); `docs/round5/research/genre-presets.md`; sources S1250..S1258 (plus existing S1120/S1121) in `docs/research/sources.json` and `source-register.md` |
| Calibrated bands | `GenreProfile::bands` (5 per preset); method and observed ranges in `calibration.log` |
| Analysis weights | `src/analysis/analysis.cpp` `genreWeightProfiles()` five appended entries, each normalised to 1, every band metric weighted |
| Gate-passing MGL fixture per preset, MG-619 lint 0 errors | `tests/fixtures/mgl/genres/*.mgl`; `fixtures.log` (CLI lint/compile); `core.genre_presets` |
| Existing presets/hashes unchanged except appended entries | earlier 52 profiles untouched and asserted bandless; MG-060 fixtures untouched; catalogue change is the regenerated counts line of `docs/catalog/integration.md` (57 profiles, 221 role assignments, 105 distinct strategies) and the docs count markers 52 -> 57 |
| No copied songs, no artist imitation | original fixtures; forbidden-word scan over profile text and fixtures in `core.genre_presets` |
| Test-first | `red-phase.log` (6 failures with presets absent) |

## Fixtures (seed 1)
| Fixture | MGL sha256 (prefix) | Notes | Bars | MIDI sha256 (prefix) |
|---|---|---|---|---|
| pop | 4741217f44f252b6 | 1865 | 64 | b011f09c21326cd1 |
| rock | e64228edc946af2f | 1729 | 56 | 6ce78917bd3cc1e3 |
| lofi_hiphop | c85a1ca9198a428f | 1721 | 36 | c13aace945b4713e |
| rnb | 6315ddfc8086a3ad | 1979 | 52 | 3b0045feb3834f2a |
| trap | 53fc5cbdf81a99b6 | 1460 | 48 | 706731204d493bb2 |

All five lint with 0 errors and 0 lint warnings; lofi, rnb and rock keep one semantic `role_mismatch`
warning each for cross-role engine uses the presets themselves make.

## Calibration method
Each preset's default request generated with seeds 1..8 (`genre_presets_check calibrate`); per metric the
observed min..max widened by 0.05 and clamped to [0,1]. Bands are guards, not quality judgements; no listening
was performed or claimed.

## Limitations
- Several sources are cited at abstract level only (see `docs/round5/research/genre-presets.md`).
- Bands are calibrated on the generator's own output, so they detect drift, not genre authenticity.
- Prompt aliases are out of scope (MG-634).

## Logs
`red-phase.log`, `calibration.log`, `fixtures.log`, `ctest-release-first.log`, `ctest-release-final.log`,
`ctest-core-release-final.log`.
