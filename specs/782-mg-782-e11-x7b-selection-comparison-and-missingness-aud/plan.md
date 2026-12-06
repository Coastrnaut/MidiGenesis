# Implementation Plan: E11 X7b selection comparison and missingness audit

**Branch**: `feat/mg-696-819-headless-flows` | **Date**: 2026-12-05 | **Spec**: [spec.md](spec.md)

## Summary

Run E11 through the R6-002 runner (`python -I scripts/experiments/run_experiment.py E11`): a new registered analysis
scripts/experiments/e11/analysis.py builds 48 pools (24 R6-004 songs x 2 seed blocks of 32), ranks each with the four
rankers through `studio lab rank` (MG-720) and reports the census. Pre-built before MG-769: the test drives the analysis
against a simulated studio CLI and dry-runs the real entry on a planted root with the slot binaries; the build has no
`lab rank` yet, so the dry run ends `not_estimable` with all 192 cells listed.

## Technical Context

**Language/Version**: Python 3 standard library, run with `python -I` (scripts/experiments only)
**Primary Dependencies**: run_experiment.py Context (ctx.studio, ctx.check, ctx.exclude), studio CLI binaries
**Storage**: result files under docs/lab/engineering/rounds/round6/results/E-11/ (written by the runner on the run of record)
**Testing**: `research.r6_e11` (tests/r6/e11/test_e11.py, registered in tests/r6/experiments.cmake)
**Target Platform**: Windows x64
**Project Type**: experiment analysis
**Performance Goals**: dry run under the 300 s test timeout
**Constraints**: no src/ change; offline; no process or socket module in the analysis; no prompt/reply text in results
**Scale/Scope**: about 200 lines of analysis, about 150 lines of test

## Constitution Check

- Qt-free core: PASS (no product change).
- Offline, 0 USD, mocks never count as real models: PASS (no provider is reached; census of engine output).
- Python only in scripts/experiments (and its tests): PASS; brief and readable, one analysis file.
- No fabricated evidence: PASS (dev dry runs are labelled never of record; the run of record stays open).

## Registered analysis (from E11, entry sha256 `ca4a2b6a…6fb1`)

Descriptive census of a frozen set: 48 pools of 32 candidates, all ranked by Pareto, composite, Chebyshev and weight
sweep. Primary: adherence pass rate (R6-007) of each ranker's top pick, with the count of pools where the top picks
differ in pass value. Secondaries: missingness rate per pool; Kendall tau of objectives per pool; objective-conflict
diagnostic per pool; composite top-3 non-dominated share beside the random-ranking expectation (RT-C13-1), as counts.
No hypothesis test, no p, no interval. Exclusions: only crashes (exit recorded) and timeouts, counted and listed.
Falsifier: not applicable; a missing pool or ranker output is an incomplete census (`not_estimable`).

## Project Structure

```text
scripts/experiments/e11/analysis.py      # analyze(ctx): discover, pools, rank, census, outcome
tests/r6/e11/test_e11.py                 # research.r6_e11
tests/r6/experiments.cmake               # registration
specs/782-.../contracts/e11-census.md    # result fields and outcome rules
```

## Design

1. `discover(catalog)`: the catalogued command whose id is `lab rank` (from `midigenesis_ws studio --help`); none ->
   `not_estimable`, reason "no studio lab rank in this build", coverage 192 rows `no_rank_command`.
2. Pools: for song main-NN and block a|b, a folder `pools/main-NN-<block>/` with `pool.json`
   `{plan: <song.mgl>, seeds: [base+1..base+32] (a) or [base+33..base+64] (b)}`, base 20261203; the adapter passes
   `--pool DIR --ranker R` (argument names from the catalog example; verified on the frozen build).
3. Pass value: `studio adherence --plan song --brief sidecar --score song` once per pool (plan-level, R6-007); a
   ranking entry's own `pass` wins when present.
4. Per cell: ranking order, top pick, `missing_objectives`. Per pool: discordance of the four top picks' pass values,
   missingness rate (missing objective slots / (32 x objectives)), Kendall tau between each pair of objectives over the
   candidates (point values), conflict diagnostic (any negative tau), composite top-3 non-dominated count vs expected
   under random ranking (3 x non-dominated / 32).
5. Outcome: incomplete -> `not_estimable` with coverage; provided paper figures differ -> `contrary`; else `support`.

## Complexity Tracking

None.
