# Implementation Plan: E03 X3b parameter adherence

**Branch**: `feat/mg-866-e03` | **Date**: 2026-12-06 | **Spec**: [spec.md](spec.md)

## Summary

Run E03 through the R6-002 runner (`python -I scripts/experiments/run_experiment.py E03`): a new registered analysis
scripts/experiments/e03/analysis.py edits each R6-004 song's MGL plan to set one parameter to one grid level, realises
it offline with `studio export --format mid --seed S` and reads the measured counterpart from the MIDI file
(scripts/experiments/smf.py). Statistics come from scripts/experiments/stats.py (MG-721). Pre-built before MG-769: the
test drives the analysis on a simulated studio CLI with planted responses and dry-runs the real entry, bounded to two
songs and one seed, on a planted root with the slot's Release binaries (never of record).

## Technical Context

**Language/Version**: Python 3 standard library, `python -I` (scripts/experiments only)
**Primary Dependencies**: run_experiment.py Context; stats.py; smf.py; the studio CLI binaries (`midigenesis_ws`)
**Storage**: results/E-03/ (result.md, result.json, per-song.json, manifest, attempts.jsonl) on the run of record
**Testing**: `research.r6_e03` (tests/r6/e03/test_e03.py, registered in tests/r6/experiments.cmake)
**Target Platform**: Windows x64
**Project Type**: experiment analysis
**Performance Goals**: bounded dry run within the 300 s test timeout; run of record about 4608 realisations
**Constraints**: no src/ change; offline; no process or socket module in the analysis; holdout never read
**Scale/Scope**: about 200 lines of analysis, about 200 lines of test

## Constitution Check

- Qt-free core: PASS (no product change). Offline, 0 USD: PASS. Python only in scripts/experiments and its tests: PASS
  (tests/r6/e03/ gets a permanent allow-list entry in governance.r6_no_python_tooling).
- No fabricated evidence: PASS (dry runs are never of record; the run-of-record task stays open until MG-769).
- Raw p only in the result (MG-709): PASS (Holm runs once in R6-090).

## Registered analysis (from E03, entry sha256 `af5c7f5c…c14b`)

Grid over each of density, energy, swing, velocity and TENSION (11 levels including fractional values) on the 24 R6-004
songs x 3 seeds of the 20261203 family; unit = song, n = 24. Per parameter and song: Spearman rho between set and
measured value over its 33 points. Primary: per parameter a one-sided exact Wilcoxon signed-rank test of (rho - 0.9)
over the 24 songs (H1 above 0.9); the entry p is the largest of the five (intersection-union), recorded raw and adjusted
once in R6-090 within family C16-R1. Median rho per parameter with a percentile bootstrap interval (songs resampled).
Secondaries: permutation test of rho = 0 per parameter; dead-zone detection (adjacent levels with identical output);
share of no-effect changes; RT-C16-2 (dead-zone share > 0.25 upheld); TENSION x ENERGY 3 x 3 interaction coefficient.
Fallback: sign test of rho above 0.9 (intersection-union). Support predicate: p < 0.05 and median rho > 0.9 for every
parameter. Falsifier: entry p >= 0.05 or any dead zone. Exclusions: crashes and timeouts only, counted and listed.
Methods: spearman, wilcoxon_signed_rank_exact, percentile_bootstrap_ci, permutation_test, holm (R6-090).

## Project Structure

```text
scripts/experiments/e03/analysis.py
tests/r6/e03/test_e03.py
tests/r6/experiments.cmake                       (research.r6_e03)
tools/repo_check/checks/no_python_tooling.cpp    (tests/r6/e03/ allow-list entry)
tests/r6/end_user_paths/honesty-reasons.json     (test_e03.py in the python-checks list)
specs/784-.../contracts/e03-analysis.md
```

## Design

1. `discover(catalog)`: the catalogued `export` command; none -> `not_estimable` "no studio export".
2. Plan edit (the adapter, contracts/e03-analysis.md): one parameter per arm, all else unchanged; the edited plan is
   written to the output folder.
3. Cell: `export --input <edited.mgl> --format mid --out <cell dir> --seed S`; a crash or timeout is excluded through
   `ctx.exclude`; any other non-zero exit or a missing MIDI is an unobserved cell (`refused`, `no_output`).
4. Measure from the MIDI file (contracts/e03-analysis.md); output identity by the file's sha256.
5. Unit rho per parameter x song (nan -> 0, listed); Wilcoxon (or the sign test when the runner activated the
   fallback) of rho - 0.9; entry p = max; estimate = smallest median; interval = bootstrap interval of that median;
   MDE at the achieved n by `stats.mde` over `power_wilcoxon(n, d)^5` (family alpha 0.05).
6. Outcome: any unobserved cell -> `not_estimable`; some median rho < 0 -> `contrary`; p < 0.05, every median > 0.9
   and no dead zone -> `support`; otherwise `null`. Writes per-song.json beside the result.

## Complexity Tracking

None.
