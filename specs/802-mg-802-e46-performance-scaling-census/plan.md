# Implementation Plan: E46 performance scaling census

**Branch**: `feat/mg-772-816-experiment-prebuild` | **Date**: 2026-12-06 | **Spec**: [spec.md](spec.md)

## Summary

Run E46 through the R6-002 runner (`python -I scripts/experiments/run_experiment.py E46 --bin-root
<main>/out/r6-evidence/<commit>`, outside ctest): a new registered analysis scripts/experiments/e46/analysis.py calls
`studio bench run --params {"grid": "full", "warmup": 2, "iterations": 30}` twice (census and same-host repeat) on the
release build, reads the mg.bench.v1 reports from the JSON envelopes, and describes the scaling: least-squares slopes of
log median wall time against log note count per stage and for the full pipeline (primary), with the range over the two
censuses, stage shares, repeat ratios and engine timings. Pre-built before MG-769: the test drives the analysis on a
simulated studio CLI and dry-runs the real entry on a planted root with the grid bounded to `smoke` and 2 iterations
(never of record).

## Technical Context

**Language/Version**: Python 3 standard library, `python -I` (scripts/experiments only)
**Primary Dependencies**: run_experiment.py Context (`ctx.studio`); `studio bench run` (mg.bench.v1 report)
**Storage**: results/E-46/ (result.md, cells.tsv, bench-census-1.json, bench-census-2.json, deviations.md)
**Testing**: `research.r6_e46` (tests/r6/e46/test_e46.py, registered in tests/r6/experiments.cmake)
**Target Platform**: Windows x64, one stated host
**Project Type**: experiment analysis
**Performance Goals**: registered run unbounded by design (hours for the 512-bar cells); per-invocation timeout 24 h;
the dry run (smoke grid, 2 iterations) takes seconds
**Constraints**: no src/ change; offline; no process/socket module in the analysis; never timed inside ctest
**Scale/Scope**: about 150 lines of analysis, 150 lines of test

## Constitution Check

- Qt-free core: PASS (no product change). Offline, 0 USD: PASS. Python only in scripts/experiments and tests: PASS.
- No fabricated evidence: PASS (dry runs never of record; timings labelled without load control; run of record open).

## Registered analysis (copied unchanged from E46, entry sha256 `4d83efef7191cf173b5f47f859ebd60df4c38e339799936569cbe622f86c013b`)

- **Primary metric**: Log-log slope of full-pipeline median wall time against note count (least squares over the 35
  cell medians), described with its range over the repeat census.
- **Secondary metrics**: Per-stage slopes; peak working set slope; time and memory at 160 bars x 8 tracks; stage share
  of total time; repeat-census ratio of medians per cell.
- **Analysis plan**: Least-squares slopes on log medians per cell, reported descriptively next to the repeat census; no
  hypothesis test, no interval presented as inference and no comparison with a threshold (Georges et al. 2007 for
  reporting repeated timings). Timings are single-process measurements on one host without load control.
- **Support predicate**: descriptive: slopes and timings reported for the stated host and build; void if a stage is
  missing; never moves a claim
- **Stopping rule**: Stop after the full census; no early stop and no abort on load.
- **Exclusion rules**: Only pre-declared technical failures (crash with recorded exit code, timeout) are excluded;
  every exclusion is counted and listed in attempts.jsonl; no exclusion based on a metric value.

Cited from the entry (not restated): weight census, family none, moves none, methods none, fallback descriptive,
falsifier, seeds and pinning, Back-to-the-paper fields.

## Project Structure

```text
scripts/experiments/e46/analysis.py     registered analysis (new); DEVIATIONS lists the bench mismatches
scripts/experiments/README.md           E46 row
tests/r6/e46/test_e46.py                research.r6_e46 (new)
tests/r6/experiments.cmake, tests/r6/end_user_paths/honesty-reasons.json, tools/repo_check/checks/no_python_tooling.cpp
```

## Design

1. Catalog (`--help`): `bench run` required, else `not_estimable` with a coverage row.
2. Two censuses: `studio bench run --params '{"grid": GRID, "warmup": 2, "iterations": 30}'` (GRID = "full"), timeout
   86400 s each; the second is the same-host repeat. A timeout or crash is excluded (ctx.exclude) and the run is void
   (`not_estimable`). Each report (envelope `result`) is written to bench-census-N.json.
3. Void checks: report `outcome` must be `ok` with empty `failed_stages`; every cell must carry all six stages
   (mgl_compile, analyze_all, critic, export_smf, export_musicxml, pipeline) with `ok` true and a median; the cells must
   be the frozen 35 (bars x tracks). Any miss -> `not_estimable` naming census, cell and stage.
4. Slopes: per census and stage, least squares of log(median_ms) on log(notes) over cells with median > 0 and notes > 0
   (others listed as left out). Primary = pipeline slope of census 1, range = [min, max] over the two censuses.
5. Secondaries: per-stage slopes and ranges; stage share of the summed medians of the five component stages per census
   (pipeline reported apart, since it contains the other stages); repeat ratio census 2 / census 1 per cell and stage (median and range
   over cells per stage); engine medians per census; peak working set per invocation (per-cell peak and its slope
   `not_estimable`: the bench reports it once per invocation); 160 x 8 point `not_estimable` (not in the grid); metric-set
   ablation `not_estimable` (no default-set stage); R6-004 realism points `not_estimable` (the bench takes no song).
6. Outcome: void -> `not_estimable`; else `support` (descriptive). Stages (or the pipeline) with slope > 1.0 in both
   censuses are listed under `slope_above_1` only (no threshold decides the outcome). Primary carries
   `estimate` (slope), `range`, `n_units` 35 and `mde` "not_applicable: descriptive census".
7. Labels: host (cpu, logical_processors, ram_bytes, os), build, load note, "single-process timings taken without load
   control" on the result and on cells.tsv.

## Assumptions

- Grid, warm-up and iteration counts are bench parameters; the bench's full grid is exactly the frozen 35 cells.
- The seed is the bench's (20261203).

## Known issues

- The entry asks for one process invocation per cell; the bench has no cell selection, so all 35 cells run in one
  process per census (deviation, listed in DEVIATIONS and reported as a preregistration mismatch).
- The entry counts seven stages; the bench reports six per-cell stages plus engine timings (taken as the seventh).
- Per-cell peak memory, the 160 x 8 point, the metric-set ablation and the realism points are not measurable with this
  build (`not_estimable`).

## Complexity Tracking

None.
