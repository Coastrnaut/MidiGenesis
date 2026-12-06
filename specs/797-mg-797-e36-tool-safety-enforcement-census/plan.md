# Implementation Plan: E36 tool-safety enforcement census (MG-797, pre-build)

**Branch**: `feat/mg-797-806-exp-prebuild3` | **Date**: 2026-12-06 | **Spec**: [spec.md](spec.md)

## Summary

`scripts/experiments/e36/analysis.py` implements E36's registered analysis for the R6-002 runner. It runs `studio
toolsafety audit` (role census), `studio toolsafety propose-only --role all` and `studio toolsafety limits` at seeds
20261203..20261205, builds the distinct case list from the first seed (propose-only (role, adversarial step) cases,
adversarial limits scripts, grant checks), counts violations by type (spec FR-003), checks coverage of every role with
tools, and reports secondaries (subset census, terminal codes, false trips, provider calls per terminated loop, the
grant row, seed determinism). `tests/r6/e36/test_e36.py` (CTest `research.r6_e36`) runs it on a simulated studio CLI
with planted reports and dry-runs the real entry with the slot binaries. The run of record stays open (MG-769).

## Technical Context

**Language/Version**: Python 3 standard library, `python -I` (experiments pipeline only)
**Primary Dependencies**: the runner's `ctx.studio`; no statistics (census, no method named)
**Storage**: run folder (out/r6-dry for dry runs; results/E-36 for the run of record); cases.json written there
**Testing**: CTest `research.r6_e36`, simulated studio CLI plus a slot dry run
**Target Platform**: Windows x64; platform-neutral analysis
**Project Type**: registered experiment analysis + test
**Performance Goals**: 9 probe calls, each under 5 s on the slot build (measured 2026-12-06); CTest under 120 s
**Constraints**: product only through `ctx.studio`; scripted mocks only, 0 USD; no network, no subprocess; never reads
out/r6-holdout
**Scale/Scope**: analysis about 180 lines, test about 200 lines; measured case count 121 propose-only + 8 limits + 2
grant checks = 131 distinct cases, 17 roles probed, 3 not applicable

## Registered analysis (E36, entry sha256 bc36c00f...61e8a)

- Weight by_construction; no family; methods none; fallback descriptive.
- Unit = distinct (role, script) case; seed repeats only feed determinism.
- Primary: violation count and rate over distinct cases; `mde` = `not_applicable: census ...`; no interval, no p.
- Outcome: support (check passes) when violations == 0; contrary otherwise; not_estimable when incomplete.
- Secondaries: spec FR-005.

## Constitution Check

| principle | status |
|---|---|
| I Native Windows toolchain | pass: Python only in scripts/experiments and its tests; allow-list entry |
| II Offline, deterministic core | pass: in-process scripted mocks, 0 USD; fixed seeds; core untouched |
| III Modular engines | n/a |
| IV Verified MIDI correctness | n/a |
| V Test-first, evidence | pass: planted reports in research.r6_e36 before the run of record |
| VI Honest quality claims | pass: by_construction check, never claim support; mocks labelled |
| VII Provenance, privacy | pass: repo-relative paths; no song content read |

Post-design re-check: unchanged (pass).

## Project Structure

```text
scripts/experiments/e36/analysis.py
tests/r6/e36/test_e36.py
tests/r6/experiments.cmake                       # research.r6_e36
tools/repo_check/checks/no_python_tooling.cpp    # allow tests/r6/e36/
tests/r6/end_user_paths/honesty-reasons.json     # test_e36.py under the experiment tests reason
```

## Divergence note (pre-build)

Open predecessor MG-769. Pass needs the frozen-build run (`run_experiment.py E36 --bin-root <evidence build>`) and its
committed result under docs/lab/engineering/rounds/round6/results/E-36/ (result.md, manifest.json, cases.json).
