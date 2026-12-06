# Implementation Plan: Multiverse and specification-curve engine

**Branch**: `feat/mg-714-733-multiverse-cards` | **Date**: 2026-12-06 | **Spec**: [spec.md](spec.md)

**Input**: specs/714-mg-714-multiverse-and-specification-curve-engine/spec.md (MG-714, R6-125)

## Summary

A new "Multiverse" section in `scripts/experiments/stats.py` (the one statistics package): pure functions that take a
dimension declaration (`mg.multiverse.declaration/1`) and a stored raw table (`mg.multiverse.raw/1`), enumerate the
specifications (full factorial, or a seeded stratified sample of 512 above 512), re-run only the analysis for each
specification, and return a specification curve (`mg.multiverse.curve/1`): per specification the chosen options,
effect, interval, n units, raw two-sided p and `significant` (p < 0.05); in summary the same-sign share against the
frozen primary estimate (read from the results folder's `result.json`, never written), the significant share, the
median effect and range, the dimension that moves the effect most and the label `robust` / `mixed` / `fragile`. An
SVG is drawn from the table with string formatting only. The command
`python -I scripts/experiments/stats.py multiverse <results_dir> --declaration FILE` writes
`multiverse-<primary>.json` and `.svg` inside `<results_dir>` (or a sub-folder named by `--out`) and refuses anything
else with exit 2. The tests and the planted tables live in `tests/r6/stats/test_multiverse.py` and
`tests/r6/stats/multiverse_reference.json`; ctest `governance.r6_multiverse`.

The tests named by the dimensions that are missing from the package today (sign test, permutation test of the mean,
Wilcoxon with Pratt zero handling) are added to the same package section, once each: `sign_test` (exact binomial on
the non-zero signs) and `permutation_test` (sign-flip permutation of the mean, exact enumeration up to 2^16
arrangements, otherwise 9,999 seeded flips with `random.Random(seed)` passed explicitly), and a `zero_method`
argument (`"wilcox"` default, `"pratt"`) on the signed-rank computation (default results unchanged; parity with
paired_stats.h is held by governance.r6_stats_parity).

## Technical Context

**Language/Version**: Python 3 standard library, `python -I`; CMake only for the ctest registration line
**Primary Dependencies**: stats.py (wilcoxon_signed_rank, percentile_bootstrap_ci, bca_ci, quantile7, mean, median)
**Storage**: JSON files: the declaration and raw table (inputs), the curve JSON and SVG (outputs in the results folder);
tests/r6/stats/multiverse_reference.json (planted tables and their expected labels); evidence
`.autonomy/evidence/MG-714/multiverse-selftest.json`
**Testing**: governance.r6_multiverse; governance.r6_stats_parity, r6_stats_effects, r6_stats_power stay green
**Target Platform**: Windows x64, Python 3.10+
**Project Type**: experiment statistics package (scripts/experiments)
**Performance Goals**: test under 120 s; a 216-specification curve over 24 units with 1,999 resamples in a few minutes
**Constraints**: offline (no socket, no subprocess, no studio CLI call); deterministic; writes only in the results folder
**Scale/Scope**: about 10 functions and one CLI sub-command in stats.py, one test file, one reference file

## Constitution Check

| Principle | Status | How |
|-----------|--------|-----|
| I Native Windows toolchain | PASS | experiments Python exception (CLAUDE.md); ctest registration only |
| II Offline deterministic | PASS | no network or CLI; seeded RandomStream (bootstrap) and random.Random(20261203) (sampling, permutation) |
| III Modular | PASS | one package, no second Holm/Wilcoxon/bootstrap; mg_core untouched |
| V Test-first | PASS | planted robust / fragile / mixed tables, no-write-outside and no-change checks fail without the code |
| VI Honest quality | PASS | descriptive only, no joint test, frozen primary stays the reported result |
| VII Provenance | PASS | raw table sha256 checked against the declaration; curve records the inputs' sha256 |

Post-design re-check: PASS.

## Project Structure

```text
scripts/experiments/stats.py                (+ sign_test, permutation_test, zero_method on the signed ranks,
                                               multiverse section: load/validate declaration, enumerate, sample,
                                               analyse_specification, specification_curve, curve_svg, multiverse CLI)
scripts/experiments/README.md               (multiverse paragraph)
tests/r6/stats/multiverse_reference.json    (new: planted robust, fragile, mixed, large and refusal declarations)
tests/r6/stats/test_multiverse.py           (new)
tests/governance/CMakeLists.txt             (governance.r6_multiverse)
tests/r6/end_user_paths/honesty-reasons.json (test_multiverse.py beside the other stats checks)
tests/fixtures/pins-manifest.json           (pins classes of the new files, regenerated)
```

## Assumptions

- A1 (reversible lead default): the specification analysis pipeline, in this order: choose the reference column;
  technical-failure rows are dropped (`as_registered`) or take the failure value (`failures_as_failures`); unknown
  values are dropped (`exclude`), take the failure value (`pessimistic`) or become 0, a tie (`incomparable`); seeds
  are aggregated per unit by mean or median; zero unit values are dropped (`drop`) or kept (`pratt`); the test runs on
  the unit values; the effect is the test's own location estimate (Hodges-Lehmann for Wilcoxon, median for the sign
  test, mean for the permutation test) with a percentile or BCa interval of that statistic.
- A2: the failure value is the declaration's `failure_value`, else the smallest observed value of that reference (the
  most unfavourable difference, since raw values are signed treatment minus baseline differences).
- A3: Pratt for the sign test keeps zeros in n and splits them evenly between the signs, an odd one to the minority
  side (conservative); for the permutation test zeros are kept as units.
- A4: Sampling above 512: strata are the options of the dimension with the most options (first in declaration order
  on ties); 512 is shared as evenly as possible (remainder to the first strata); each stratum is sampled without
  replacement with one `random.Random(20261203)`; the preregistered specification is always kept (it replaces the
  last sampled member of its stratum when not drawn).
- A5: Bootstrap resamples default to 1,999 for the multiverse (descriptive; each specification has its own run of the
  package's RandomStream with seed 20261203); a declaration may set `resamples`.
- A6: Same sign compares `sign(effect)` with `sign(frozen estimate)`; a not-estimable specification never agrees.
- A7: The frozen estimate comes from `result.json` → `primary.estimate` in the results folder; the declaration may
  give `frozen_estimate` only when no result.json exists (planted tables); both present and different is a refusal.
- A8: The "dimension that moves the effect most" is the dimension with the largest range of per-option median effects.

## Known issues

- Analyze LOW T1: the data model names the zero-handling dimension `zeros` (machine name); the spec says "zero handling".

## Complexity Tracking

None.
