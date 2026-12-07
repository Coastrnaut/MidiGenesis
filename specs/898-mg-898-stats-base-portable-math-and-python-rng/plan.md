# Implementation Plan: Experiment statistics base (MG-898)

**Branch**: `feat/mg-898-902-stats-parity-1` | **Date**: 2026-12-07 | **Spec**: [spec.md](spec.md)

## Summary

Adds the determinism base of the stats.py C++ port (group G7a): Python-equal elementary functions (C runtime calls as
CPython makes them, plus a port of CPython's Lanczos lgamma), CPython 3.12 `sum()`, Python `repr` and `format(x, "g")`
printing through `std::to_chars`, an exact port of `random.Random`, the stats.py draw routines over the existing
RandomStream, `studio stats describe` (registered constants, B1) and `governance.r7_stats_no_std_distributions`. Pins
come from the oracle (`tests/r6/stats/r7/make_pins.py`, stats.py only) and are re-derived by `governance.r6_stats_parity`.

## Technical Context

**Language/Version**: C++20 (MSVC 2022 x64 primary; GCC/Clang later through L1); Python 3.12 standard library for the
oracle pin generator and the governance parity test only (`python -I`)
**Primary Dependencies**: mg_core (`mg::Json`, `mg::RandomStream`, sha256 helper); mg_studio_cli registration table
**Storage**: none; pins are committed JSON under tests/r6/stats/r7/pins/
**Testing**: `core.r7_stats_portable_math`, `core.r7_stats_python_rng`, `core.r7_stats_draw_order` (mg_core_tests
programs, Qt-free); `cli.r7_stats_describe` (both hosts, cmake -P); `governance.r7_stats_no_std_distributions`
(cmake -P with a planted case); `governance.r6_stats_parity` (re-derives pins and checks describe against stats.py)
**Target Platform**: Windows x64 (dynamic C runtime, the project default); Linux reported under Track B tolerance
**Project Type**: core library + studio command + tests
**Performance Goals**: pins test under 2 s; 30,000 MT draws and 6,000 function values are trivial
**Constraints**: Qt-free mg_core; no std:: distributions or engines; -ffp-contract=off on GCC/Clang (mg_core already
passes it); no clock or path in output; portable_math.cpp and the mg_core per-file compile options untouched (chore C18
owns them)
**Scale/Scope**: about 450 lines C++ library, 150 lines command, 300 lines tests, 120 lines Python oracle generator

## Constitution Check

| principle | status |
|---|---|
| I Native Windows toolchain | pass: C++/CMake; Python only as the stats parity oracle (allowed until r6_stats_parity covers every method) |
| II Offline, deterministic core | pass: Qt-free, no network, seeded draws only, no clock |
| III Modular engines | pass: no engine touched |
| IV Verified MIDI correctness | n/a: no MIDI path |
| V Test-first, evidence | pass: pinned oracle values, planted governance case, CTests named in the spec |
| VI Honest quality claims | pass: the C runtime limitation (exp not correctly rounded) is stated, Linux reported as library differences |
| VII Provenance, privacy | pass: no personal data; MIT; no copied corpora |

Post-design re-check: pass.

## Project Structure

### Documentation (this feature)

```text
specs/898-mg-898-stats-base-portable-math-and-python-rng/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/stats-describe.md
└── checklists/requirements.md, review.md
```

### Source Code (repository root)

```text
include/midigenesis/core/python_math.h          # Python-equal exp, erfc, lgamma, log, log1p, sqrt, pow, atanh, tanh, sin, cos
src/core/python_math.cpp
include/midigenesis/analysis/experiment_stats.h # base (pysum, repr, PyRandom, draws, constants) + later method APIs
src/analysis/experiment_stats_base.cpp
src/cli/studio_stats.cpp                        # studio stats describe (later: paired, proportion, association, adjust, bootstrap)
src/cli/studio_core.cpp                         # one option-mapping line for the stats options; studio_core.h one declaration
src/cli/studio_commands.cpp                     # addStatsCommands(r)
tests/r6/stats/r7/make_pins.py                  # oracle pin generator (stats.py, math, random only)
tests/r6/stats/r7/pins/*.json                   # committed pins
tests/r6/stats/r7/r7_stats_check.cpp            # mg_core_tests programs
tests/r6/stats/r7/stats_cli.cmake               # cli.r7_stats_* on both hosts
tests/r6/stats/r7/no_std_distributions.cmake    # governance check with a planted file
tests/r6/runner/test_stats_parity.py            # grows: pins re-derived, describe constants, later every reference case
```

**Structure Decision**: new files only in src/core and src/analysis (mg_core), one new studio command file picked up
by the studio_*.cpp glob, test registration in tests/core, tests/cli and tests/governance CMakeLists.

## Complexity Tracking

None.
