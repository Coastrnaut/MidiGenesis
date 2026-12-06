# Implementation Plan: E50 diagnostic information and fix effectiveness (MG-806, pre-build)

**Branch**: `feat/mg-797-806-exp-prebuild3` | **Date**: 2026-12-06 | **Spec**: [spec.md](spec.md)

## Summary

`scripts/experiments/e50/analysis.py` implements E50's registered analysis for the R6-002 runner. It reads the
diagnostic registry (`studio mgl diagnostics --list`, `--explain CODE`), builds the declared item set (registry plan
examples plus their bodies re-seeded into the 24 R6-004 songs, kept when `studio mgl validate --fixes` reports the
seeded code first), records the repairer pin and item-set hash, runs `studio mgl repair --provider mock --info
code|locator|hint|fix` on every item, and computes the code-level paired contrast C minus B (validated
`cluster_mean_t` one-sided, `cluster_bootstrap_ci` interval), secondaries D minus C and B minus A, exact McNemar,
per-arm/stage/code success, new errors and the collateral proxy. `tests/r6/e50/test_e50.py` (CTest `research.r6_e50`)
runs it on a simulated studio CLI and dry-runs the real entry bounded to a few codes. The run of record stays open
(MG-769).

## Technical Context

**Language/Version**: Python 3 standard library, `python -I` (experiments pipeline only)
**Primary Dependencies**: scripts/experiments/stats.py (MG-721: `cluster_mean_t`, `cluster_bootstrap_ci`,
`mcnemar_exact`, `sign_test`), the runner's `ctx.studio`
**Storage**: run folder (out/r6-dry for dry runs; results/E-50 for the run of record); items written to the run folder
**Testing**: CTest `research.r6_e50`, simulated studio CLI plus a bounded slot dry run
**Target Platform**: Windows x64; platform-neutral analysis
**Project Type**: registered experiment analysis + test
**Performance Goals**: CTest under 300 s; registered run about 83 reachable codes x up to 25 items x (1 validate + 4
repair) calls, each under 0.1 s on the slot build (measured 2026-12-06: 83 codes reachable bare, 51 re-seeded into
main-01)
**Constraints**: product only through `ctx.studio`; mock provider only; no network, no subprocess; never reads
out/r6-holdout; 0 USD
**Scale/Scope**: analysis about 250 lines, test about 250 lines

## Registered analysis (E50, entry sha256 ebefe73b...628d35)

- Items: declared seeding procedure (spec FR-003); unit = item, clustered by code; at least 25 reachable codes.
- Arms within item: A code, B locator, C hint, D fix (`--info`; product levels per spec FR-002).
- Primary: one-turn repair success (no error remains) per code, mean of C minus B over codes; one-sided paired t on
  code-level differences (`cluster_mean_t`, p_greater) -> `primary.p_raw`; code-cluster percentile bootstrap (10,000,
  seed 20261203) `cluster_bootstrap_ci` of the item-level differences -> interval; MDE 0.51 (d, family level).
- Secondaries (raw p with ids `E50.d_minus_c`, `E50.b_minus_a`; McNemar descriptions without p keys in the registry
  sense are recorded under the same list with ids `E50.mcnemar_*`): success per arm, per stage, per code; new-error
  rate; collateral proxy.
- Fallback: sign test on code-level differences when the method gate activates it or t is undefined.
- Outcome on raw p (spec FR-005); Holm in R6-090.

## Constitution Check

| principle | status |
|---|---|
| I Native Windows toolchain | pass: Python only in scripts/experiments and its tests; allow-list entry |
| II Offline, deterministic core | pass: mock provider in process, 0 USD; fixed seeds; core untouched |
| III Modular engines | n/a |
| IV Verified MIDI correctness | n/a: MGL text only |
| V Test-first, evidence | pass: planted outcomes in research.r6_e50 before the run of record |
| VI Honest quality claims | pass: mechanism result about diagnostics, never a model result; proxies named |
| VII Provenance, privacy | pass: repo-relative paths; repairer and item set pinned by sha256 |

Post-design re-check: unchanged (pass).

## Project Structure

```text
scripts/experiments/e50/analysis.py
tests/r6/e50/test_e50.py
tests/r6/experiments.cmake                       # research.r6_e50
tools/repo_check/checks/no_python_tooling.cpp    # allow tests/r6/e50/
tests/r6/end_user_paths/honesty-reasons.json     # test_e50.py under the experiment tests reason
```

## Divergence note (pre-build)

Open predecessor MG-769. Pass needs the frozen-build run (`run_experiment.py E50 --bin-root <evidence build>`) and its
committed result under docs/lab/engineering/rounds/round6/results/E-50/ (result.md, manifest.json, per-code.json).
MG-721 methods are merged on main (record pending).
