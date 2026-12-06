# Implementation Plan: E60 X4c stale-base refusal on planted edit cases

**Branch**: `feat/mg-772-816-experiment-prebuild` | **Date**: 2026-12-06 | **Spec**: [spec.md](spec.md)

## Summary

Run E60 through the R6-002 runner (`python -I scripts/experiments/run_experiment.py E60 --bin-root
<main>/out/r6-evidence/<commit>`, outside ctest): a new registered analysis scripts/experiments/e60/analysis.py checks
the frozen case set scripts/experiments/e60/cases.json against its generator, creates one workspace per R6-004 song
with the catalog's documented setup (`midigenesis_ws import`, through a new runner method `ctx.workspace_import`
recorded as a `setup` attempt), and runs each case with `studio info`, `studio snapshot --out` and `studio edit apply
--ops --base-revision`. It reports refusal and commit counts per class with the documented property of
src/workspace/service.cpp. Pre-built before MG-769: the test drives the analysis on a simulated workspace CLI with
planted defects and dry-runs the real entry, bounded to one workspace and one case per class, on a planted root with
the slot binaries (never of record).

## Technical Context

**Language/Version**: Python 3 standard library, `python -I` (scripts/experiments only)
**Primary Dependencies**: run_experiment.py Context (`ctx.studio`, new `ctx.workspace_import`, `ctx.exclude`);
`midigenesis_ws import`; `studio info`, `studio snapshot`, `studio edit apply` (R6-061, R6-067)
**Storage**: results/E-60/ (result.md, cases-result.json, cases.json copy, deviations.md); workspaces in a temporary
folder removed after the run
**Testing**: `research.r6_e60` (tests/r6/e60/test_e60.py, registered in tests/r6/experiments.cmake)
**Target Platform**: Windows x64
**Project Type**: experiment analysis
**Performance Goals**: 120 cases x about 4 studio calls; seconds per case
**Constraints**: no src/ change; offline; no process/socket module in the analysis (the runner owns processes)
**Scale/Scope**: about 170 lines of analysis, 180 lines of test, 25 lines of runner extension

## Constitution Check

- Qt-free core: PASS (no product change). Offline, 0 USD, no provider: PASS. Python only in scripts/experiments and
  tests: PASS.
- No fabricated evidence: PASS (the rate is stated as a design property, never a measured false-refusal rate; dry runs
  never of record; run of record open).

## Registered analysis (copied unchanged from E60, entry sha256 `3d9fbb96770576e838b1fc485990d355a0d1f3389dd299a727f272ad8866d15f`)

- **Primary metric**: Refusal rate on stale-but-non-conflicting cases (documented property 1.0; any commit is a deviation from the design and is reported as a defect).
- **Secondary metrics**: Refusal rate on stale-conflicting cases (expected 1.0) and commit rate on control cases (expected 1.0); refusal codes per class; counts per workspace.
- **Analysis plan**: Descriptive census: counts and proportions per class and workspace; no tests and no intervals.
- **Support predicate**: none
- **Stopping rule**: Fixed n; single pass.
- **Exclusion rules**: Only pre-declared technical failures (crash with recorded exit code, timeout) are excluded; every exclusion is counted and listed in attempts.jsonl; no exclusion based on a metric value.
- **Falsifier**: A stale case commits, or a control case is refused.

Cited from the entry (not restated): weight by_construction, family none, moves none, methods none, fallback
descriptive, seeds and pinning, Back-to-the-paper fields.

## Project Structure

```text
scripts/experiments/e60/analysis.py     registered analysis (new); DEVIATIONS: workspace setup and `studio do` notes
scripts/experiments/e60/cases.json      frozen case set (new; output of make_cases())
scripts/experiments/run_experiment.py   Context.workspace_import (new method; `setup` attempt, not a studio call)
scripts/experiments/README.md           E60 row
tests/r6/e60/test_e60.py                research.r6_e60 (new)
tests/r6/experiments.cmake, tests/r6/end_user_paths/honesty-reasons.json, tools/repo_check/checks/no_python_tooling.cpp
```

## Design

1. Freeze: cases.json must equal make_cases() (8 songs main-01, 04, 07, 10, 13, 16, 19, 22; 5 cases per class per
   workspace; order shuffled with random.Random("20261203|<song>")); otherwise `not_estimable` before any edit.
2. Per song: `ctx.workspace_import("release", <song>.mgl, <tmp>/ws-<song>, 20261203)`; a failure leaves its 15 cases
   not observed (crash/timeout excluded).
3. Per case: head from `studio info --project WS` (result.head.revision); editable notes from `studio snapshot --project
   WS --out song.json --overwrite` (notes of unlocked tracks whose locked flag is false), sorted by id; A = note at
   rank `note_rank` mod n, B = the next one. Stale classes first commit an intervening velocity edit of A against the
   head; the case then edits A (control, stale_conflict) or B (stale_disjoint) against the read base with a velocity
   that differs from the current one, via `studio edit apply --project WS --ops ops.json --base-revision BASE`.
4. Rates per class (observed cases only): stale refusal = not committed; control commit = exit 0 and ok. Refusal codes
   per class; observed cases per class per workspace.
5. Outcome: any case not observed -> `not_estimable`; a stale commit or a refused control -> `contrary` (each named as
   a design deviation (defect)); else `support`. Primary carries `estimate`, `refused`, `n_units`, `mde`
   "not_applicable: by-construction census".

## Known issues

- The entry says `studio do`; edits use `studio edit apply` (R6-067 edit-op command that takes `--base-revision`).
- No studio command creates a workspace; the catalog's documented setup `midigenesis_ws import` runs through the new
  runner method (attempt kind `setup`, excluded from the studio call count).
- The head is read with `studio info` rather than `studio do`.

## Complexity Tracking

None.
