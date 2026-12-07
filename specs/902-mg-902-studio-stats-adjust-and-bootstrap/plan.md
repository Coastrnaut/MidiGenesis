# Implementation Plan: `studio stats adjust` and `studio stats bootstrap` (MG-902)

**Branch**: `feat/mg-898-902-stats-parity-1` | **Date**: 2026-12-07 | **Spec**: [spec.md](spec.md)

## Summary

Ports the multiplicity and bootstrap part of scripts/experiments/stats.py to the Qt-free core (MG-898 port
namespace): `holm`, `bh`, `adjust_families` and `bca_ci` (percentile_bootstrap_ci and cluster_bootstrap_ci exist from
MG-899). Adds `studio stats adjust` (registry form and list form) and `studio stats bootstrap` (percentile, cluster,
BCa of mean or median) on both hosts; `core.r7_stats_adjust` and `core.r7_stats_bootstrap` (reference files);
extends `core.r7_stats_draw_order` so the pinned 1,000 indices are recorded inside the C++ percentile, cluster and BCa
functions (plus a new BCa pin from make_pins.py); `cli.r7_stats_adjust` and `cli.r7_stats_bootstrap` (real captures,
key presence, refusals, registry bytes unchanged); grows `governance.r6_stats_parity`.

## Technical Context

**Language/Version**: C++20 (MSVC x64 primary); Python 3.12 standard library for the parity oracle and the pins
generator only (`python -I`)
**Primary Dependencies**: MG-898 base (pymath, pySum, drawIndices, drawClusterUnits, DrawRecordScope, RandomStream);
MG-899 bootstrap engine (bootValues, limits, quantile7, mean, median, phi, phiInv, effectRow,
percentileBootstrapCi, clusterBootstrapCi); mg::Json; studio registry (studio_stats.cpp, mergeData)
**Storage**: none; captures under tests/r6/stats/r7/captures/, hand-built registries under tests/r6/stats/r7/data/
**Testing**: `core.r7_stats_adjust`, `core.r7_stats_bootstrap`, `core.r7_stats_draw_order`, `cli.r7_stats_adjust`,
`cli.r7_stats_bootstrap`, `governance.r6_stats_parity`
**Target Platform**: Windows x64 dynamic C runtime (bit equality); other platforms under the Track B tolerance
**Project Type**: core library + studio commands + tests
**Performance Goals**: 10,000 resamples over 200 units under 10 s (SC-005)
**Constraints**: stats.py operation order (stable `sorted` by p, `max(running, min(1.0, k * p))` in Python min/max
argument order, BH `min(running, m * p / rank)`, CPython sum for the jackknife moments, `den ** 1.5` and `** 3` through
pymath::pow, `share` as an int/int true division); draws exactly as `_draw` / `_resample`; registry read only;
portable_math.cpp and the mg_core per-file compile options untouched (chore C18)
**Scale/Scope**: about 150 lines library, 300 lines commands, 80 lines check, 150 lines parity growth

## Constitution Check

| principle | status |
|---|---|
| I Native Windows toolchain | pass: C++/CMake; Python only as the parity oracle and pins generator |
| II Offline, deterministic core | pass: Qt-free, no network, seeded draws only, no clock or path in output |
| III Modular engines | pass: no engine touched |
| IV Verified MIDI correctness | n/a |
| V Test-first, evidence | pass: reference fixtures, draw-order pins, parity on every case, planted perturbation |
| VI Honest quality claims | pass: BCa reason rows kept; not-run members listed |
| VII Provenance, privacy | pass: synthetic data and hand-built registries only |

Post-design re-check: pass.

## Project Structure

### Documentation (this feature)

```text
specs/902-mg-902-studio-stats-adjust-and-bootstrap/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/stats-adjust.md, contracts/stats-bootstrap.md
└── checklists/requirements.md, review.md
```

### Source Code (repository root)

```text
include/midigenesis/analysis/experiment_stats.h      # + holm, bh, adjustFamilies, bcaCi
src/analysis/experiment_stats_adjust.cpp             # new: holm, bh, adjustFamilies, bcaCi
src/cli/studio_stats.cpp                             # + stats adjust, stats bootstrap
src/cli/studio_core.cpp                              # --registry, --p, --correction, --statistic mapping
tests/r6/stats/r7/r7_stats_check.cpp                 # + modes adjust, bootstrap; draw_order through the functions
tests/r6/stats/r7/make_pins.py, pins/draw_order.json # + bca pin (existing pins unchanged)
tests/core/CMakeLists.txt                            # core.r7_stats_adjust, core.r7_stats_bootstrap
tests/r6/stats/r7/cases/adjust.txt, bootstrap.txt, data/adjust-*.json, captures/
tests/r6/stats/r7/stats_cli.cmake                    # registry byte check for the adjust group
tests/cli/CMakeLists.txt                             # adjust, bootstrap in the cli.r7_stats_ foreach
tests/r6/runner/test_stats_parity.py                 # adjust and bootstrap cases vs stats.py
docs/lab/reference/cli/command-catalog.md, scripts/experiments/studio.py   # regenerated
```

**Structure Decision**: one new library file; the commands live beside the others in studio_stats.cpp.

## Complexity Tracking

None.
