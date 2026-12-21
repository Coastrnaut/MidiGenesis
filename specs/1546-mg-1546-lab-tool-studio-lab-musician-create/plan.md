# Implementation Plan: brass, guitar and winds have strategies of their own

**Feature**: MG-1546 | **Date**: 2026-12-21 | **Spec**: [spec.md](spec.md)

## Summary

Six new catalog strategies (two per family) and one table that lists each family's own strategies, with a check. The
command `generate --strategy ROLE=own` looks the first one up. Existing strategies, genres and songs are unchanged.

## Technical Context

**Language/Version**: C++20 | **Dependencies**: none new | **Storage**: none new (the song stores the strategy id, as today)
**Testing**: CTest, a standalone check in `mg_core_tests` | **Platforms**: Windows, Linux, macOS (ordered containers, whole-number arithmetic)
**Cost**: at most 8192 half-beat steps; guitar shapes are listed once per chord

## Constitution Check

- Qt-free, offline, deterministic core: kept. Draws come from the strategy's own random stream only.
- Provenance: common instrumental practice; no song, artist or corpus.
- Honest claims: the properties are checked from the notes; nothing is claimed about how good it sounds.

## Structure

- `include/midigenesis/generators/family_strategies.h`, `src/generators/textures/family_strategies.cpp` (new): the six
  strategies, `familyProfiles()`, `familyProfile(role)`, `familyProfileGaps(profile, registry)`, `ownStrategyFor(role)`.
- `include/midigenesis/generators/instrument_idioms.h`, `src/generators/textures/instrument_idioms.cpp`: the existing list of
  guitar shapes gets a public name (`guitarShapes`); no output changes.
- `src/generators/catalog.cpp` (shared file): one include and one registration line, after MG-3643 and before the seed policies.
- `src/cli/main.cpp` (shared file): `own` in the `--strategy` parser.
- `tests/core_standalone/family_strategies_check.cpp`, `tests/generators/CMakeLists.txt`.
- `pickedOnlyByName(id)` in `family_strategies.h`: true for the six new strategies. Read by the two places that choose by
  themselves, `src/orchestration/specialists/form_specialist.cpp` and `src/generators/engine_limits.cpp`.
- `docs/lab/engineering/rounds/round6/contracts/engine-families.md`: the rule names the exception; the picks stay as they were.
- Documents: `docs/guides/engines.md`, `docs/cli/README.md`, the counts 293 → 299.
- Regenerated from the build: the catalog snapshots listed in [quickstart.md](quickstart.md).
