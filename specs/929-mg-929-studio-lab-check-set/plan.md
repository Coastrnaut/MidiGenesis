# Implementation Plan: `studio lab check-set` and `studio validity levels --summary rho`

**Branch**: `feat/mg-927-929-validity-sets` | **Date**: 2026-12-07 | **Spec**: [spec.md](spec.md)

## Summary

Port E43's level summaries (`control_value`, the raw table of `stratum_songs`, `signed_rho`, `song_rows`, `verdict`,
`cluster_rows`, `metric_rows`), its level manifest and freeze check (`level_manifest`, `freeze_check`) and the E06/E60
`make_cases()` into the Qt-free core, with the stats.py methods they use, and expose them as two studio commands:
`studio lab check-set` and `studio validity levels --summary rho`. Equivalence is proven by Python goldens produced by
running E43's own functions (fake context returning recorded synthetic results) and the E06/E60 `make_cases()`.

## Technical Context

**Language/Version**: C++20 (MSVC, Ninja presets); Python 3.12 only as the golden reference (scratch generator,
`python -I`).
**Primary Dependencies**: mg_core (Json, RandomStream, sha256Hex, mgl parse/compile, plantConstruct); mg_studio_cli for
the commands.
**Storage**: none (reads given files; writes nothing).
**Testing**: CTest core programs (`mg_test_program`) and `cmake -P` CLI scripts, offscreen.
**Target Platform**: Windows x64 (primary); the core stays portable (no `_WIN32`).
**Project Type**: CLI command + core library.
**Performance Goals**: in-process level regeneration of the 24 development songs within the 900 s test timeout.
**Constraints**: Qt-free core; deterministic; no clock, host or absolute path in results; Python 3.12 float `sum`
(Neumaier) and `random.Random` (MT19937, version 2 string seeding through SHA-512) reproduced bit for bit.
**Scale/Scope**: 3 new core modules, 2 commands, 5 tests.

## Constitution Check

- Qt-free core (mg_core never links Qt): the new modules live in src/analysis and include only core headers. PASS.
- Offline, no network, no provider: pure computation over local files. PASS.
- Determinism and reproducibility: seeded streams only; outputs canonical. PASS.
- No fabricated evidence: equivalence on development, synthetic and planted inputs; no holdout, no registered run. PASS.
- Spec Kit workflow, commit per step: followed. PASS.

## Project Structure

```text
include/midigenesis/analysis/py_random.h      Python random.Random (MT19937) port: int/str seeding, random, getrandbits,
src/analysis/py_random.cpp                    randbelow, randrange, shuffle; SHA-512 for str seeds
include/midigenesis/analysis/level_summary.h  E43 summaries + level manifest + freeze check + private stats port
src/analysis/level_summary.cpp
include/midigenesis/analysis/case_sets.h      E06/E60 make_cases and the value comparison
src/analysis/case_sets.cpp
src/cli/studio_validity_sets.cpp              cmdLabCheckSet, cmdLevelsSummary (+ catalog)
src/cli/studio_validity.cpp                   cmdLevels dispatches --summary; row song-optional
src/cli/studio_core.cpp                       option mapping for --recorded
tests/r7/validity_sets/check_set_check.cpp    core.r7_check_set, core.r7_check_set_level_mismatch,
                                              core.r7_levels_summary
tests/r7/validity_sets/check_set_cli.cmake    cli.r7_check_set
tests/r7/validity_sets/levels_summary_cli.cmake  cli.r7_levels_summary
tests/r7/validity_sets/fixtures/mg929/        synthetic recorded results + Python goldens
```

**Structure Decision**: extend the G5b files of MG-927/928; new core modules per concern.

## Complexity Tracking

The stats port is private to level_summary.cpp (re-bound to the G7 stats module when MG-935 migrates E43); no other
module depends on it.
