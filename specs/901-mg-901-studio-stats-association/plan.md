# Implementation Plan: `studio stats association` (MG-901)

**Branch**: `feat/mg-898-902-stats-parity-1` | **Date**: 2026-12-07 | **Spec**: [spec.md](spec.md)

## Summary

Ports the association part of scripts/experiments/stats.py to the Qt-free core (MG-898 port namespace): `_ranks`,
`spearman`, `kendall_tau_b`, `spearman_row` / `kendall_row` (over the MG-899 bootstrap engine, generalised to index
draws), `_icc1_parts` and `icc1`, `auc_mann_whitney`, `cliffs_delta`, `known_groups`, `cohen_kappa`, `_betacf`,
`_betai`, `t_sf`, `cluster_mean_t`, `pearson_r`, `correlation_matrix`, `jacobi_eigenvalues`, `average_linkage`,
`clusters_at`, `effective_number`, `effective_number_ci`, `song_means` and `mtmm`. Adds `studio stats association`
on both hosts, `core.r7_stats_association` (reference files), `cli.r7_stats_association` (real captures, key
presence, refusals) and grows `governance.r6_stats_parity`.

## Technical Context

**Language/Version**: C++20 (MSVC x64 primary); Python 3.12 standard library for the parity oracle test only (`python -I`)
**Primary Dependencies**: MG-898 base (pymath, pySum, drawIndices, drawClusterUnits, RandomStream); MG-899 numerics
(mean, quantile7, limits, finite, effectRow); mg::Json; studio registry (studio_stats.cpp, mergeData)
**Storage**: none; captures committed under tests/r6/stats/r7/captures/
**Testing**: `core.r7_stats_association` (r7_stats_check mode `association`), `cli.r7_stats_association`
(stats_cli.cmake group `association`), `governance.r6_stats_parity`
**Target Platform**: Windows x64 dynamic C runtime (bit equality); other platforms under the Track B tolerance
**Project Type**: core library + studio command + tests
**Performance Goals**: 10 metrics x 40 songs matrix with effective number and linkage under 5 s (SC-004)
**Constraints**: stats.py operation order (CPython sum, plain-loop mean, `x ** 2` through pymath::pow, Python min/max
order, stable sorts, `sorted(..., reverse=True)` stability, Python string ordering by code point = UTF-8 byte order);
bootstrap draws exactly as `_draw` / `_resample`; portable_math.cpp and the mg_core per-file compile options untouched
**Scale/Scope**: about 650 lines library, 300 lines command, 120 lines tests, 150 lines parity test growth

## Constitution Check

| principle | status |
|---|---|
| I Native Windows toolchain | pass: C++/CMake; Python only as the parity oracle |
| II Offline, deterministic core | pass: Qt-free, no network, seeded draws only |
| III Modular engines | pass: no engine touched |
| IV Verified MIDI correctness | n/a |
| V Test-first, evidence | pass: reference fixtures, parity on every case, planted perturbation, CTests named |
| VI Honest quality claims | pass: undefined correlations stay null; not-estimable rows carry the stats.py reason |
| VII Provenance, privacy | pass: synthetic data only |

Post-design re-check: pass.

## Project Structure

### Documentation (this feature)

```text
specs/901-mg-901-studio-stats-association/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/stats-association.md
└── checklists/requirements.md, review.md
```

### Source Code (repository root)

```text
include/midigenesis/analysis/experiment_stats.h      # + association API, index bootstrap
src/analysis/experiment_stats_association.cpp        # new
src/cli/studio_stats.cpp                             # + stats association
src/cli/studio_core.cpp                              # --method mapping
tests/r6/stats/r7/r7_stats_check.cpp                 # + mode association
tests/core/CMakeLists.txt                            # core.r7_stats_association
tests/r6/stats/r7/cases/association.txt, data/association-*.json, captures/association-*.json
tests/cli/CMakeLists.txt                             # association in the cli.r7_stats_ foreach
tests/r6/runner/test_stats_parity.py                 # association cases vs stats.py
docs/lab/reference/cli/command-catalog.md, scripts/experiments/studio.py   # regenerated
```

**Structure Decision**: one new library file; the command lives beside the others in studio_stats.cpp.

## Complexity Tracking

None.
