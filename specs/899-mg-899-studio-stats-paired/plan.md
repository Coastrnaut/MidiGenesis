# Implementation Plan: `studio stats paired` (MG-899)

**Branch**: `feat/mg-898-902-stats-parity-1` | **Date**: 2026-12-07 | **Spec**: [spec.md](spec.md)

## Summary

Ports the paired part of scripts/experiments/stats.py to the Qt-free core (namespace of the MG-898 port): the shared
numerics (`quantile7`, `mean`, `median`, `_finite`, `_phi`, `_phi_inv`, `_z`, `_binom_cdf`, `effect_row`), the
bootstrap engine (`_boot_values`, `_limits`, percentile and cluster intervals; MG-902 reuses it), `wilcoxon_signed_rank`
(wilcox and pratt zeros), `sign_test`, `permutation_test`, `hodges_lehmann` (plain and clustered),
`hl_exact_interval`, `tost_paired`, `power_wilcoxon` (with `_wilcoxon_critical`) and `mde`. Adds `studio stats paired`
on both hosts, `core.r7_stats_paired` (reference files), `cli.r7_stats_paired` (real captures, key presence, refusals)
and grows `governance.r6_stats_parity` to compare the command with stats.py field by field on every reference case of
the five methods and on synthetic cases.

## Technical Context

**Language/Version**: C++20 (MSVC x64 primary); Python 3.12 standard library for the parity oracle test only (`python -I`)
**Primary Dependencies**: MG-898 base (python_math, pySum, pyRepr, pyFormatG, PyRandom, drawIndices, drawClusterUnits,
drawFlips); mg::Json; studio registry (studio_stats.cpp)
**Storage**: none; captures committed under tests/r6/stats/r7/captures/
**Testing**: `core.r7_stats_paired` (mg_core_tests program over tests/r6/stats/reference/*.json), `cli.r7_stats_paired`
(stats_cli.cmake group `paired`), `governance.r6_stats_parity` (field-by-field against stats.py)
**Target Platform**: Windows x64 dynamic C runtime (bit equality); other platforms under the Track B tolerance
**Project Type**: core library + studio command + tests
**Performance Goals**: HL (10,000 resamples) plus MDE on 50 differences under 30 s (SC-004); the critical W+ search is
cached per (n, alpha) because it is a pure function called once per power evaluation
**Constraints**: same operation order as stats.py (CPython sum where stats.py calls sum, plain loops where it loops,
Python min/max argument order, stable sorts); no standard-library distributions; no clock or path in output;
portable_math.cpp and the mg_core per-file compile options untouched (chore C18)
**Scale/Scope**: about 600 lines library, 250 lines command, 150 lines tests, 120 lines parity test growth

## Constitution Check

| principle | status |
|---|---|
| I Native Windows toolchain | pass: C++/CMake; Python only as the parity oracle |
| II Offline, deterministic core | pass: Qt-free, no network, seeded draws only |
| III Modular engines | pass: no engine touched |
| IV Verified MIDI correctness | n/a |
| V Test-first, evidence | pass: reference fixtures, parity on every case, planted perturbation, CTests named |
| VI Honest quality claims | pass: stats.py defect (Pratt above 300) reported as an error, not hidden; not-estimable inputs say so |
| VII Provenance, privacy | pass: synthetic and development data only |

Post-design re-check: pass.

## Project Structure

### Documentation (this feature)

```text
specs/899-mg-899-studio-stats-paired/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/stats-paired.md
└── checklists/requirements.md, review.md
```

### Source Code (repository root)

```text
include/midigenesis/analysis/experiment_stats.h   # + shared numerics, bootstrap engine, paired API
src/analysis/experiment_stats_paired.cpp          # new
src/cli/studio_stats.cpp                          # + stats paired (params, data merge, overrides, result)
src/cli/studio_core.cpp                           # stats option mapping (--data, --test, --hl, ...); "hl" flag
tests/r6/stats/r7/r7_stats_check.cpp              # + mode reference_paired over the reference files
tests/core/CMakeLists.txt                         # core.r7_stats_paired
tests/r6/stats/r7/cases/paired.txt, captures/paired-*.json
tests/cli/CMakeLists.txt                          # paired in the cli.r7_stats_ foreach
tests/r6/runner/test_stats_parity.py              # paired cases vs stats.py
docs/lab/reference/cli/command-catalog.md, scripts/experiments/studio.py  # regenerated
```

**Structure Decision**: one new library file; the command lives beside describe in studio_stats.cpp.

## Complexity Tracking

None.
