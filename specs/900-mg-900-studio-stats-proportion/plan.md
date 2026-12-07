# Implementation Plan: `studio stats proportion` (MG-900)

**Branch**: `feat/mg-898-902-stats-parity-1` | **Date**: 2026-12-07 | **Spec**: [spec.md](spec.md)

## Summary

Ports the proportion part of scripts/experiments/stats.py to the Qt-free core (the MG-898 port namespace): `wilson`,
`clopper_pearson`, `binomial_exact` (with `_tails`), `rule_of_three`, `mcnemar_exact`, `fisher_exact`,
`risk_difference`, `paired_risk_difference`, `mcnemar_odds_ratio`, `power_binomial_less` and `binomial_mde` (over the
MG-899 `mde` bisection and `_binom_cdf`). Python's exact integers are reproduced by a small unsigned big-integer layer
(binomial coefficients, sums, powers of two, correctly rounded int-to-float conversion and int/int true division, the
OverflowError of a too-large conversion). Adds `studio stats proportion` on both hosts, `core.r7_stats_proportion`
(reference files), `cli.r7_stats_proportion` (real captures, key presence, refusals) and grows
`governance.r6_stats_parity` to compare the command with stats.py field by field.

## Technical Context

**Language/Version**: C++20 (MSVC x64 primary); Python 3.12 standard library for the parity oracle test only (`python -I`)
**Primary Dependencies**: MG-898 base (pymath, pySum, isPyNumber); MG-899 shared numerics (zOf, binomCdf, effectRow,
mde); mg::Json; studio registry (studio_stats.cpp, mergeData and the stats option mapping of MG-899)
**Storage**: none; captures committed under tests/r6/stats/r7/captures/
**Testing**: `core.r7_stats_proportion` (r7_stats_check mode `proportion` over tests/r6/stats/reference/*.json plus
big-integer rounding cases), `cli.r7_stats_proportion` (stats_cli.cmake group `proportion`),
`governance.r6_stats_parity` (field-by-field against stats.py)
**Target Platform**: Windows x64 dynamic C runtime (bit equality); other platforms under the Track B tolerance
**Project Type**: core library + studio command + tests
**Performance Goals**: single form with MDE at n = 200 under 10 s (SC-004); Fisher at the 10,000 bound in seconds
**Constraints**: stats.py operation order (CPython sum over floats, exact integer sums, Python min/max argument order,
dict insertion order in `_tails`); no standard-library distributions; portable_math.cpp and the mg_core per-file
compile options untouched (chore C18)
**Scale/Scope**: about 200 lines big integer, 250 lines proportion library, 250 lines command, 100 lines tests, 120
lines parity test growth

## Constitution Check

| principle | status |
|---|---|
| I Native Windows toolchain | pass: C++/CMake; Python only as the parity oracle |
| II Offline, deterministic core | pass: Qt-free, no network, no randomness in this feature |
| III Modular engines | pass: no engine touched |
| IV Verified MIDI correctness | n/a |
| V Test-first, evidence | pass: reference fixtures, parity on every case, planted perturbation, CTests named |
| VI Honest quality claims | pass: stats.py overflow reported as an error; not-estimable inputs say so |
| VII Provenance, privacy | pass: synthetic data only |

Post-design re-check: pass.

## Project Structure

### Documentation (this feature)

```text
specs/900-mg-900-studio-stats-proportion/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/stats-proportion.md
└── checklists/requirements.md, review.md
```

### Source Code (repository root)

```text
include/midigenesis/analysis/experiment_stats.h   # + proportion API and the PyInt big integer
src/analysis/experiment_stats_int.cpp             # new: PyInt (comb, add, pow2, toDouble, trueDivide)
src/analysis/experiment_stats_proportion.cpp      # new: the proportion functions
src/cli/studio_stats.cpp                          # + stats proportion (forms, validation, result, catalog)
src/cli/studio_core.cpp                           # option mapping additions (--p0, --mde-power reuse)
tests/r6/stats/r7/r7_stats_check.cpp              # + mode proportion
tests/core/CMakeLists.txt                         # core.r7_stats_proportion
tests/r6/stats/r7/cases/proportion.txt, captures/proportion-*.json
tests/cli/CMakeLists.txt                          # proportion in the cli.r7_stats_ foreach
tests/r6/runner/test_stats_parity.py              # proportion cases vs stats.py
docs/lab/reference/cli/command-catalog.md, scripts/experiments/studio.py  # regenerated
```

**Structure Decision**: two new library files (the big integer is reusable by MG-901's exact tests); the command
lives beside describe and paired in studio_stats.cpp.

## Complexity Tracking

None.
