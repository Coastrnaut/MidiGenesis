# Implementation Plan: Independent stats oracle, part b (MG-1048, F33-b)

**Branch**: `round8/mg-1047-1050-oracles` | **Date**: 2026-12-09 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/1048-mg-1048-stats-oracle-adjustments-bootstrap-parity/spec.md`

## Summary

Extend MG-1047's `mg_oracle_stats_methods` with `holm`, `bh_fdr`, `percentile_bootstrap_ci` and
`cluster_bootstrap_ci` (exact mode on the MG-1042 index export, Monte Carlo mode on an own PCG32), `bca_ci` (research
objection 2026-12-09 via PM: paired mean difference, percentile fallback below 20 non-zero differences, own normal
functions) and `icc_oneway` (research interim ruling: one-way ANOVA ICC(1) with n0), written from cited sources; add hand goldens, planted rows and two mutation switches to MG-1047's contract; add a Monte Carlo test
against the MG-721 exact distributions; add a CMake three-way parity driver (product surfaces, `stats.py` on the
pinned CPython, native oracle) over every committed case of the 17 methods, registered as
`governance.r6_stats_parity_native` beside the unchanged Python test; extend the independence guard after MG-1047.

## Technical Context

**Language/Version**: C++20 standard library only; CMake 3.25 script mode
**Primary Dependencies**: MG-1047's oracle (`main.cpp`, `out.cpp`, contract driver); `metric_family/json.cpp`;
MG-1042's index export format (merged before implement)
**Storage**: new `tests/oracles/stats_methods/{adjust,bootstrap,bca,normal,icc,pcg32}.h/.cpp`; goldens/planted/invalid added to
`contract/`; `tests/oracles/stats_methods/parity/ThreeWayParity.cmake`; `tests/oracles/stats_methods/StatsBootstrapMc.cmake`
**Testing**: `oracle.stats_methods_contract` (extended), `oracle.stats_bootstrap_mc` (new, TIMEOUT 600),
`governance.r6_stats_parity_native` (new, TIMEOUT 900), `governance.oracle_independence`, `^(governance|docs)\.`,
`governance.r6_stats_parity` (unchanged, regression)
**Target Platform**: Windows x64 of record; Linux/macOS same code
**Project Type**: test oracle and test registration
**Performance Goals**: Monte Carlo 200,000 resamples per case on n <= 10 units: well under the 600 s timeout
**Constraints**: author does not read product stats sources or `stats.py` bodies (MG-1047 FR-016); `stats.py` and
MG-721 reference files unchanged; inputs are committed files only; no product compile definitions, forced includes,
product include directories or product data reads in the oracle target (FR-017)
**Scale/Scope**: about 900 lines of C++, about 300 lines of CMake, at least 19 goldens

## Constitution Check

| Principle | Status |
|-----------|--------|
| I Native toolchains | Pass: C++ and CMake; Python only as the kept parity leg. |
| II Offline, deterministic | Pass: Monte Carlo seeded and fixed; exact mode deterministic. |
| IV Verified correctness | Pass: goldens, mutations, published PCG32 vector, three-way parity. |
| V Test-first with evidence | Pass: goldens and planted rows before code; per-group parity and mutation logs. |
| VI Honest quality | Pass: unimplemented ids listed; tolerance failures are findings. |
| Product untouched | Pass: product values via existing command surfaces only. |

Post-design re-check: unchanged, Pass.

## Project Structure

### Documentation (this feature)

```text
specs/1048-mg-1048-stats-oracle-adjustments-bootstrap-parity/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md
├── contracts/oracle-stats-methods-cli-additions.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
tests/oracles/stats_methods/
├── adjust.h/.cpp            # Holm (1979) step-down, Benjamini-Hochberg (1995) step-up, ties by original index
├── bootstrap.h/.cpp         # percentile and cluster intervals; exact (index matrix) and Monte Carlo modes
├── pcg32.h/.cpp             # PCG32 (O'Neill 2014, pcg32 XSH RR) and bounded draw by rejection
├── main.cpp                 # + four methods, --indices, --mc-seed/--mc-resamples, --plant holm-step|index-off-by-one
├── PROTOCOL.md              # + sources, quantile rule quote, R2 case per new method
├── StatsBootstrapMc.cmake   # Monte Carlo vs MG-721 exact distributions
├── parity/ThreeWayParity.cmake  # three legs, tolerances, planted product values, not-in-oracle list
├── contract/goldens/{holm,bh_fdr,percentile_bootstrap_ci,cluster_bootstrap_ci}.json, indices/*.txt, planted/*, invalid/*
└── Register.cmake           # + oracle.stats_bootstrap_mc
tests/governance/CMakeLists.txt  # + governance.r6_stats_parity_native beside r6_stats_parity (S11)
cmake/OracleIndependence.cmake   # comparison set for the new files (S18, after MG-1047)
```

**Structure Decision**: same target and contract as MG-1047, new files per method family.

## Complexity Tracking

None.

## Research rulings 2026-12-10 section 21 (applied before the gate)

PD-01/PD-01b are product defects fixed by two boundary branches in the product and `stats.py` together (FR-019; the
FR-011 exception is limited to those branches); PD-02 is resolved for null with reason `no trials`, adopted by the
oracle (FR-020); the R10 index format is accepted by dated amendment with its conditions (FR-021). Tasks T020-T024.
No tolerance is widened; the wilson boundary fields move from rel:1e-12 to exact.
