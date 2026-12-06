# Implementation Plan: E65 X2c adherence over the non-default genre presets

**Branch**: `feat/mg-696-819-headless-flows` | **Date**: 2026-12-05 | **Spec**: [spec.md](spec.md)

## Summary

Run E65 through the R6-002 runner (`python -I scripts/experiments/run_experiment.py E65`): a new registered analysis
scripts/experiments/e65/analysis.py realises each R6-004 brief re-targeted to each non-default preset with `studio song
create --until generate` (MG-696; offline, `--input` the brief's song, `--out`, `--plan-out`), reads the preset used,
scores the stated attributes with `studio adherence` and reports silent fallbacks (primary) and per-preset adherence.
Pre-built before MG-769: the test drives the analysis on a simulated studio CLI (two presets and two briefs as the plan
asks, plus planted violations) and dry-runs the real entry on a planted root; without `song create` on main the dry run
ends `not_estimable`.

## Technical Context

**Language/Version**: Python 3 standard library, `python -I` (scripts/experiments only)
**Primary Dependencies**: run_experiment.py Context; studio CLI binaries
**Storage**: results/E-65/ (result.md, per-preset.json) on the run of record
**Testing**: `research.r6_e65` (tests/r6/e65/test_e65.py, tests/r6/experiments.cmake)
**Target Platform**: Windows x64
**Project Type**: experiment analysis
**Performance Goals**: dry run within the 300 s test timeout
**Constraints**: no src/ change; offline; no process/socket module in the analysis
**Scale/Scope**: about 150 lines of analysis, about 130 lines of test

## Constitution Check

- Qt-free core: PASS (no product change). Offline, 0 USD: PASS. Python only in scripts/experiments and its tests: PASS.
- No fabricated evidence: PASS (dry runs never of record; the run of record stays open).

## Registered analysis (from E65, entry sha256 `8ff4caa5…6351`)

For each of the 23 non-default genre presets, the 24 R6-004 briefs re-targeted to that preset (genre replaced, all other
targets kept) are realised offline with one seed of the 20261203 family and scored with `studio adherence`; the preset
used is read from the realisation record. Primary: count of realisations that silently used another preset (invariant
0). Secondaries: stated-attribute adherence pass rate per preset; announced fallbacks per preset; presets whose pass
rate is below the default preset's (named). Descriptive census: no tests, no intervals. Exclusions: crashes and
timeouts only, counted and listed. Support predicate: `silent_fallbacks == 0`; falsifier: any silent fallback.

## Project Structure

```text
scripts/experiments/e65/analysis.py
tests/r6/e65/test_e65.py
tests/r6/experiments.cmake
specs/819-.../contracts/e65-check.md
```

## Design

1. `discover(catalog)`: the catalogued `song create`; none -> `not_estimable` "no offline realisation command".
2. Probe: one realisation of brief main-01 with its own genre gives `genre.default` and `genre.available`; missing ->
   `not_estimable` "realisation result has no genre block". Non-default = available minus default; a count other than
   23 is a recorded deviation.
3. Baseline: the default preset's pass rate over the 24 briefs (re-targeted to the default) for the "below default"
   secondary.
4. Cell: write the re-targeted brief (sidecar with `hints.genre` = preset, schema unchanged) to the output folder; run
   `song create --brief F --until generate --input <song.mgl> --seed 20261203 --out cell.mid --plan-out cell.mgl`;
   then `adherence --plan cell.mgl --brief F --score cell.mid`. Silent = used != requested and not announced.
5. Outcome: any cell not observed -> `not_estimable`; silent > 0 -> `contrary`; else `support`. Writes
   per-preset.json in ctx.out_dir.

## Complexity Tracking

None.
