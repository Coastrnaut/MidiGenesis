# Implementation Plan: E08 kill-and-recover over real histories

**Branch**: `feat/mg-765-781-album-seq-exp` | **Date**: 2026-12-06 | **Spec**: [spec.md](spec.md)

## Summary

Run E08 through the R6-002 runner (`python -I scripts/experiments/run_experiment.py E08`): a new registered analysis
scripts/experiments/e08/analysis.py runs 20 calibration histories and then 1,000 scripted histories, each on a fresh
song workspace, stops one write operation per history at a moment uniform in time (the call's timeout ends the
process), reopens the workspace and reads every accepted revision back. Workspaces come from the runner's recorded
`workspace_import` (on main for E60; an own `setup_project` was dropped at the merge to avoid a second setup path). Pre-built before MG-769: the test drives the analysis on a simulated CLI and runs it bounded on the
slot's binaries; the real-entry dry run is refused `not_run: method_not_validated` until MG-721.

## Technical Context

**Language/Version**: Python 3 standard library, `python -I` (scripts/experiments only)
**Primary Dependencies**: run_experiment.py Context (`studio`, `workspace_import`); stats.py (`wilson`; MG-721
`binomial_exact`, `rule_of_three`); studio CLI (`info`, `plan apply`, `branch create`, `branch merge`, `revision show`)
**Storage**: results/E-08/ (result.md, histories.json) on the run of record; workspaces under the run's out folder
**Testing**: `research.r6_e08` (tests/r6/e08/test_e08.py); the runner's own tests stay green
**Target Platform**: Windows x64
**Project Type**: experiment analysis 
**Performance Goals**: run of record about 1,000 x 8 calls (about 15 minutes); test within 600 s
**Constraints**: no src/ change; offline; no process or socket module in the analysis
**Scale/Scope**: about 200 lines of analysis, about 200 lines of test

## Constitution Check

- Qt-free core: PASS (no product change). Offline, 0 USD: PASS. Python only in scripts/experiments and its tests: PASS.
- No fabricated evidence: PASS (dry runs never of record; autosave and promote reported as unreachable, never invented).
- The product only through its CLI: PASS (studio commands plus the catalog's own setup step, recorded).

## Registered analysis (E08, entry sha256 `814c6f18…0fa5`)

Primary: accepted-revision loss count over n = 1,000 kills; loss rate with Wilson 95% interval; raw one-sided exact
binomial p against 0.01; rule of three when no loss. Support `holm_p < 0.05 and loss_count == 0`; falsifier any loss.
Secondaries: recovery time, partial-write detection rate. Exclusions: crash and timeout of non-stop calls only.

## Project Structure

```text
scripts/experiments/e08/analysis.py
scripts/experiments/README.md            (E08 row)
tests/r6/e08/test_e08.py
tests/r6/experiments.cmake               (research.r6_e08)
tests/r6/end_user_paths/honesty-reasons.json (test_e08.py)
specs/773-mg-773-e08-kill-and-recover-over-real-histories/contracts/e08-histories.md
```

## Design

1. `discover`: `info`, `plan apply`, `branch create`, `branch merge`, `revision show` in the catalog, else
   not_estimable; `ctx.workspace_import` present, else not_estimable.
2. `script(h)`: seeded generator gives the 4 steps after the first commit and the stopped step (contract table).
3. `run_step`: `plan apply --project P --mgl SONG --replace --base-revision TOKEN [--branch B]`; `branch create --name
   d1 --project P`; `branch merge --branch main --from d1 --base-revision TOKEN --accept-semantic`. Exit 0 with a
   revision -> accepted (revision, content_hash, score_hash from `revision show`).
4. Calibration: 20 histories with no stop record durations per operation type (analysis wall clock); d = median.
5. Stop: the stopped step runs with timeout uniform(0, d); exit None -> real stop, exit 0 -> missed kill.
6. Recovery: `info` up to 3 tries 1 s apart (time to first success = recovery time); `revision show --revision R` for
   every accepted revision; state classification (consistent, detected, undetected) per spec.
7. Statistics and outcome per spec; histories.json beside the result.
