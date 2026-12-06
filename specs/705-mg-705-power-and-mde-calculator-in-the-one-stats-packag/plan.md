# Implementation Plan: Power and MDE calculator in the one stats package

**Branch**: `feat/mg-705-730-metric-verification` | **Date**: 2026-12-06 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/705-mg-705-power-and-mde-calculator-in-the-one-stats-packag/spec.md` (MG-705, R6-121)

## Summary

A power section appended to the one experiments statistics package `scripts/experiments/stats.py` (the "power.py" of
the prompt, kept in the same file by the owner's few-files rule): Wilcoxon signed-rank and sign-test power by seeded
simulation (10,000 replications, `random.Random(20261203)` passed explicitly), exact McNemar power by enumeration over
discordant counts, Wilson/Newcombe and Spearman half-widths, TOST power, the cluster design effect, n-for-power and MDE
searches, and the Gelman-Carlin design analysis (power, type S, type M). Every power figure calls the package's own
tests. `python -I scripts/experiments/stats.py E-NN [--json]` sizes an entry; `freeze.py --write` refuses a new
underpowered entry unless labelled `precision-only` with a target half-width. A separate closed-form enumeration script
`tests/r6/stats/power_reference.py` writes `tests/r6/stats/power_reference.json`; `tests/r6/stats/test_power.py`
(`governance.r6_stats_power`) checks the package against it.

## Technical Context

**Language/Version**: Python 3 standard library (run with `python -I`); CMake for the ctest registration only

**Primary Dependencies**: scripts/experiments/stats.py (R6-002 package: wilcoxon_signed_rank, mcnemar_exact, wilson),
scripts/experiments/freeze.py (entry reader, add-only freeze)

**Storage**: committed reference table `tests/r6/stats/power_reference.json`; local evidence
`.autonomy/evidence/MG-705/power-selftest.json`

**Testing**: `governance.r6_stats_power` (tests/governance/CMakeLists.txt, Python3 `-I`, PASS_REGULAR_EXPRESSION
`r6_stats_power: OK`, TIMEOUT 900)

**Target Platform**: Windows x64 (any Python 3.10+)

**Project Type**: experiment pipeline scripts (no product code)

**Performance Goals**: sizing one Wilcoxon entry (power at n with 10,000 replications plus two bisection searches at
2,000 replications) in under 60 s; the governance test in under 300 s

**Constraints**: offline, 0 USD; no numpy; no global random state; no second statistical test; at most 4 helper
processes at once (the test runs its subprocesses one at a time)

**Scale/Scope**: Round 6 designs listed in FR-001; entries are read from docs/lab/round6/experiments-r6.md

## Constitution Check

| Principle | Status | How |
|-----------|--------|-----|
| I Native Windows toolchain | PASS | owner's experiments exception for Python; ctest registration only |
| II Offline deterministic core | PASS | mg_core untouched; seeded simulation, explicit generator |
| III Modular engines | PASS | one package, power section reuses its tests |
| IV Verified MIDI correctness | N/A | no MIDI |
| V Test-first | PASS | reference table and test written before the power section |
| VI Honest quality | PASS | MC SE printed; not_sized claims nothing; precision-only label explicit |
| VII Provenance/privacy | PASS | no recorded data; reference values generated, never typed in |

Post-design re-check: PASS.

## Design

### Power section (`scripts/experiments/stats.py`)

- `design_effect(m, icc=0.3)`, `effective_n(units, m, icc)`.
- `power_wilcoxon(n, effect, alpha, reps=10000, seed=20261203, rng=None)`: draws N(effect, 1) differences; the critical
  W+ is found by bisection over W+ with the package's `wilcoxon_signed_rank(...)["p_greater"]` on canonical rank
  vectors (`_wilcoxon_critical`); each replicate's W+ comes from the package's `_signed_ranks`; a replicate with ties
  or zeros goes through `wilcoxon_signed_rank` itself. Returns power, mc_se, reps, prob_positive = Phi(effect).
- `power_sign(...)`: positive vs negative counts through `mcnemar_exact(pos, neg, "greater")`.
- `power_mcnemar(n, p_b, p_c, alpha, alternative)`: exact, summing Binomial(n, p_b + p_c) x Binomial(d, q) over the
  rejection set of `mcnemar_exact`.
- `wilson_halfwidth`, `newcombe_halfwidth` (Newcombe 1998 method 10 from `wilson`), `spearman_halfwidth` (Fisher z,
  Bonett-Wright SE), `power_tost` (normal theory, known SD).
- `retrodesign(true_effect, se, alpha)`: Gelman-Carlin closed form (truncated-normal means for type M).
- `n_for_power(f, target=0.8)`, `mde(f, target=0.8)`: bisection.
- `size_entry(units_text)`: reads the entry field (census, precision-only + half-width, Wilcoxon signed-rank, sign test,
  McNemar with p_b/p_c, n, one-sided alpha, d, optional ICC and m); returns the sizing; `freeze_problem(sizing)`.
- `main()`: `stats.py E-NN [--root DIR] [--json]` (inserts its own directory on sys.path, reads entries with
  `freeze.load`).

### Freeze gate (`scripts/experiments/freeze.py`)

`write()` sizes each entry being added for the first time (never a recorded one) and returns EXIT_REFUSED with the
`freeze_problem` text when it is not None; nothing is written then.

### Reference (`tests/r6/stats/power_reference.py` → `power_reference.json`)

Separate code paths: exact binomial enumeration (sign test), trinomial enumeration (McNemar), the quadratic formula
(Wilson), Simpson integration (TOST, design analysis), Wilcoxon critical values from all 2^n sign patterns plus an
independent simulation (seed 20261204); the published Newcombe 1998 Table I Wilson interval 81/263 → 0.2553-0.3662.

### Test (`tests/r6/stats/test_power.py`)

Reference agreement (exact within 0.01 or the stated tolerance; simulated within 3 combined MC SE), byte-identical
regeneration, one-definition check by AST over scripts/experiments/*.py, the power section calls the package tests,
no global random use, the CLI on a temporary entry (`python -I`), the freeze gate on three temporary roots; writes the
evidence JSON with `--evidence`.

## Project Structure

```text
scripts/experiments/stats.py        (power section + CLI)
scripts/experiments/freeze.py       (freeze gate)
scripts/experiments/README.md       (one row and a paragraph)
tests/r6/stats/power_reference.py   (new; reference generator)
tests/r6/stats/power_reference.json (new; generated)
tests/r6/stats/test_power.py        (new)
tests/governance/CMakeLists.txt     (registration)
tests/r6/runner/test_raw_p_only.py  (freeze.py power-gate exception)
tools/repo_check/checks/no_python_tooling.cpp (allowed place)
```

## Assumptions

- Who calls size_entry? The feature agent of each experiment, before freeze. Writing the MDE and type S/M into each
  result.json is the runner owner's wiring (functions provided here); the runner's result shape and its tests are not
  changed by this feature (reversible lead decision).

- freeze.py imports the package for the power gate: governance.r6_runner_raw_p_only (MG-666) forbade any stats
  import in freeze.py; its check is narrowed so freeze.py may use only `stats.size_entry` and `stats.freeze_problem`
  and still never Holm (run_experiment.py keeps the full ban). Reversible lead decision.
- tests/r6/stats/ is added as a permanent allowed place to mg_repo_check no-python-tooling
  (tools/repo_check/checks/no_python_tooling.cpp, with its selftest case), like tests/r6/runner/.
- The freeze gate sizes without the n/MDE searches (power at n only), so planted runner roots stay fast.

## Complexity Tracking

None.
