# Implementation Plan: Low-energy order profile for the album sequence (MG-1423)

**Branch**: `feat/r7-g147-album` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

Core (Qt-free): a new `include/midigenesis/composer/album_low_energy.h` / `src/composer/album_low_energy.cpp` with
`kLowEnergyProfileName = "low-energy-v1"`, `lowEnergyPlan(readings)` (low set and opener zone from the measured combined
energies) and `lowEnergyBreaks(plan, order)`. The constant is deliberately not named `kOrderProfile*` and lives outside
`album.h`, so the frozen catalogue check (governance.r6_order_profiles_frozen) still sees exactly the three catalogue
profiles. CLI: `studio album sequence --order-profile low-energy-v1` scores each order with breaks x 1,000,000 (the
MG-1418 user-profile weight, above any relation and seam total) and adds `low_energy` to the result. Other profiles and
no profile are unchanged. Test: G147 driver mode `lowenergy` -> `cli.studio.album_low_energy_profile`.

## Technical Context

**Language/Version**: C++20 | **Primary Dependencies**: mg_core (album readings, album sequence), mg_studio_cli
**Storage**: none (read-only) | **Testing**: CTest in-process driver | **Target Platform**: Windows x64 (+ Linux, macOS dev)
**Project Type**: library + CLI | **Performance Goals**: the sequence's own cost (one integer check per order)
**Constraints**: frozen catalogue untouched; byte-identical results for other profiles; Qt-free core; offline
**Scale/Scope**: exhaustive up to 8 measured tracks, the existing seeded sample above

## Constitution Check

- Qt-free core: new code in mg_core uses no Qt. Pass.
- Offline and deterministic: no provider; the sequence's seed rule is reused. Pass.
- Advisory, user approval: the album is never reordered. Pass.
- Frozen records: order-profile catalogue and freeze record unchanged. Pass.
- Interfaces: the changed option description is regenerated in the catalogues and interface index. Pass.
- No metric registry row (decision 325). Pass.

## Project Structure

```text
include/midigenesis/composer/album_low_energy.h   # kLowEnergyProfileName, LowEnergyPlan, lowEnergyPlan, lowEnergyBreaks, lowEnergyJson
src/composer/album_low_energy.cpp
src/cli/studio/studio_album_sequence.cpp          # accept low-energy-v1, scorer, low_energy member, messages
tests/cli/studio/album_g147/album_g147_check.cpp, tests/core/CMakeLists.txt, core-step-dropped-tests.tsv
generated: command-catalog.md, cli-reference.md, studio.py api block, interface-index.json
```

## Complexity Tracking

None.
