# Implementation Plan: Album arc check command and order-profile catalogue

**Branch**: `feat/mg-702-765-album-arc` (MG-702, R6-057) | **Date**: 2026-12-06 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/702-mg-702-album-arc-check-command-and-order-profile-catalo/spec.md`

## Summary

Ship `midigenesis_ws studio album arc` as a thin studio handler in mg_studio_cli (`src/cli/studio_album_arc.cpp`,
collected by the `studio_*.cpp` glob) over the Qt-free MG-695 functions in mg_core (`mg::album::arcBaseline`,
`orderProfiles`, `arcBaselineToJson`). The handler adds no scoring rule. Publish and freeze the order-profile catalogue
(`docs/lab/engineering/rounds/round6/contracts/order-profiles.md` plus `order-profiles.frozen.json`) and guard it with
`governance.r6_order_profiles_frozen` (cmake -P script with self-test cases, the MG-756 seam-contract pattern).

## Technical Context

**Language/Version**: C++20 (mg_studio_cli, Qt-free, links mg_core); CMake script mode for tests

**Primary Dependencies**: `composer/album.h`, `composer/album_metrics.h` (MG-695), `workspace/album_store.h`
(`ws::AlbumService`: head, history, readings), `src/cli/studio_core.h` (Registry, CommandRow, CatalogInfo)

**Storage**: reads the workspace album store; writes nothing

**Testing**: `cli.r6_studio_album_arc` (cmake -P driving `midigenesis_ws` on a temporary project; registered only when
`midigenesis_ws` exists), `governance.r6_order_profiles_frozen` (cmake -P, no binary)

**Target Platform**: Windows x64 Release; the Qt-free core build compiles the handler (mg_studio_cli) and its host
refuses album commands (no persistent store)

**Project Type**: CLI command + governance contract

**Performance Goals**: an 8-track album (40,320 orders) answers within the existing studio command time (well under
5 s); 9+ tracks sample 10,000 orders

**Constraints**: offline, read-only, deterministic, R6-061 envelope and exit table (no new codes)

**Scale/Scope**: albums of at most 16 tracks

## Constitution Check

| Principle | Status |
|---|---|
| I Native toolchain | Pass: C++ and CMake only |
| II Offline deterministic core | Pass: no network, no provider; seeded sampling |
| III Modular | Pass: handler over mg_core functions; mg_core untouched |
| IV MIDI correctness | N/A |
| V Test-first | Pass: both named tests written before the handler and the catalogue |
| VI Honest measurement | Pass: `no_profile_chosen` instead of a score; percentile null for 0 orders; guards, not quality |
| VII Provenance | Pass: fixtures are hand-built album files with planned energies; catalogue hash recorded |

Post-design re-check: Pass.

## Design (contract: [contracts/studio-album-arc.md](contracts/studio-album-arc.md))

- **Command row** `album arc` (persistent store needed, never writes, exit codes {0,1,2,3,4,5,7}), params
  `order_profile` (enum of the catalogue names), `album` (album revision token), `seed` is the studio `--seed` option
  read through `Invocation::seed`. Catalogue entry: closed params schema, output schema, outcomes
  `scored|no_profile_chosen`, side effect `read`, examples.
- **Handler**: chosen album revision (`album` token, else head; `ws.album.none`, `ws.album.token`); readings by
  `AlbumService::readings`; a copy of the album with `orderProfile` cleared (the stored profile never substitutes,
  FR-004) is passed to `arcBaseline` with the option's profile and the seed (default `kArcBaselineSeed`). Unknown
  profile: `ws.album.order_profile` from mg_core. Result JSON:
  `{outcome, album, order: [ids], tracks: [{id, measured}], album_order_profile?, arc, note}` where `arc` is
  `arcBaselineToJson` (scored) or `{statement: "no profile chosen"}`; for 0 orders `percentile` is null.
- **Option wiring**: `--order-profile` and `--album` must map into params in the studio argument parser (check
  `src/cli/studio_core.cpp` option table; add the mapping if absent).
- **Catalogue** `order-profiles.md`: each profile (name, rule text as in `orderProfiles()`), the percentile rule, the
  exhaustive limit (8), sample size (10,000), default seed (20261203), "lower score is better", and the governance rule.
- **Freeze record** `order-profiles.frozen.json` (`midigenesis.r6.order_profiles_frozen.v1`): feature, contract path,
  sha256, recorded_utc, guarded_experiments ["E31", "E32"], deviations [{date, reason, old, new, experiment_reference}].
- **Governance script** `tests/r6/album_arc/order_profiles_frozen.cmake`: (1) hash accepted (frozen or last complete
  deviation's new); (2) every `results/E-31|E-32/manifest.json` file time (its `recorded_utc`/`started_utc` field when
  present) is after recorded_utc; (3) the set of `` `name` `` profile headings in the catalogue equals the set of
  profile names in `src/composer/album.cpp` `orderProfiles()`; self-tests plant 5 failures.
- **CLI test** `tests/r6/album_arc/r6_studio_album_arc.cmake` with fixtures `tests/r6/album_arc/fixtures/
  rising6.json`, `falling6.json`, `nine.json`, `stored-profile.json`; golden `golden/rising6-rise-v1.json` (the
  `result.arc` object) compared byte for byte; reruns compared byte for byte; negative cases (unknown profile, no
  album, Qt-free host refusal).

### Files

- `src/cli/studio_album_arc.cpp` (new), `src/cli/studio_core.h` (declaration), `src/cli/studio_commands.cpp` or the
  registry builder (registration call), `src/cli/studio_core.cpp` (option mapping if needed)
- `docs/lab/engineering/rounds/round6/contracts/order-profiles.md`, `order-profiles.frozen.json`
- `tests/r6/album_arc/` (scripts, fixtures, golden, README), `tests/cli/CMakeLists.txt`,
  `tests/governance/CMakeLists.txt`
- regenerated `docs/lab/reference/cli/command-catalog.md`, studio action audit, `tests/fixtures/pins-manifest.json`,
  `tests/r6/end_user_paths/honesty-reasons.json` entries where those checks require them

## Assumptions

- `--album` is the album revision token (a workspace holds one album); `--album-revision` of `album check` stays as
  it is (reversible lead decision).
- The stored `order_profile` is shown as `album_order_profile` but never used (FR-004 literal reading).
- "Registered run" = a result folder `E-31` or `E-32` with `manifest.json` under
  docs/lab/engineering/rounds/round6/results/ (results/README.md layout).
- Fixtures use planned readings (tracks without song versions), so the known best/worst orders depend only on the
  stated energies; measured readings are exercised by the existing `cli.r6_studio_analyze` album path.

## Known issues

- The 8-track exhaustive boundary (40,320 orders) is covered by MG-695's `core.r6_album_arc_shuffle`, not by
  this feature's CLI test (analyze C3, LOW).

## Project Structure

```text
specs/702-mg-702-album-arc-check-command-and-order-profile-catalo/{plan,research,data-model,quickstart}.md, contracts/
src/cli/studio_album_arc.cpp
docs/lab/engineering/rounds/round6/contracts/order-profiles.{md,frozen.json}
tests/r6/album_arc/
```

## Complexity Tracking

None.
