# Implementation Plan: E44 effective number of metrics on untouched realisations (MG-801, pre-build)

**Branch**: `feat/mg-797-806-exp-prebuild3` | **Date**: 2026-12-06 | **Spec**: [spec.md](spec.md)

## Summary

`scripts/experiments/e44/analysis.py` implements E44's registered analysis for the R6-002 runner. It realises the 24
R6-004 songs at the five run seeds 20261203..20261207 through `studio validity matrix` (one call each, 120 untouched
realisations), builds the Spearman matrix over realisations with the MG-718 toolkit (`correlation_matrix`,
`effective_number`, `clusters_at`), reports the participation ratio with a two-stage song-cluster bootstrap interval
(MG-721 `cluster_bootstrap_ci`, 10,000 resamples, seed 20261203) computed through an exact fast form of the same ratio,
checks the duplicated-metric control, adds the column-shuffle null, the eigenvalue profile, clusters, redundancy
partners and per-seed cluster stability, and analyses the recorded-plan stratum (R6-220 corpus loader) separately.
`tests/r6/e44/test_e44.py` (CTest `research.r6_e44`) runs it on a simulated studio CLI and dry-runs the real entry
bounded to a few songs and resamples. The run of record stays open (MG-769).

## Technical Context

**Language/Version**: Python 3 standard library, `python -I` (experiments pipeline only)
**Primary Dependencies**: scripts/experiments/stats.py (MG-718 toolkit, MG-721 `cluster_bootstrap_ci`,
`RandomStream`, `quantile7`), scripts/experiments/corpus.py (R6-220 loader), the runner's `ctx.studio`
**Storage**: run folder (out/r6-dry or results/E-44): realisations.json, matrix.json
**Testing**: CTest `research.r6_e44`, simulated studio CLI plus a bounded slot dry run
**Target Platform**: Windows x64; platform-neutral analysis
**Project Type**: registered experiment analysis + test
**Performance Goals**: measured 2026-12-06 on the slot build: one `validity matrix` call about 0.5 s (120 calls about
1 min); toolkit matrix plus Jacobi for 117 metrics a few seconds; the fast ratio must keep 10,000 resamples to well
under an hour; CTest under 300 s
**Constraints**: product only through `ctx.studio`; no network, no subprocess; never reads out/r6-holdout; 0 USD
**Scale/Scope**: analysis about 250 lines, test about 250 lines

## Registered analysis (E44, entry sha256 e89739ee...91e)

- Weight census; no family; methods `spearman` and `cluster_bootstrap_ci` (validated); fallback descriptive.
- Unit = realisation clustered by song (24 clusters); primary: participation ratio with its 95% song-cluster interval.
- Baselines: column-shuffle null (reported beside, no test); duplicated-metric control (void when it does not cluster).
- Outcome: support (descriptive estimate) or not_estimable; mde not_applicable; never moves a claim.

## Constitution Check

| principle | status |
|---|---|
| I Native Windows toolchain | pass: Python only in scripts/experiments and its tests; allow-list entry |
| II Offline, deterministic core | pass: no provider; fixed seeds; core untouched |
| III Modular engines | pass: engines only realise songs |
| IV Verified MIDI correctness | n/a |
| V Test-first, evidence | pass: planted structures in research.r6_e44 before the run of record |
| VI Honest quality claims | pass: census weight, moves no claim; exclusions listed, no imputation; mismatches stated |
| VII Provenance, privacy | pass: piece sha256 per realisation, registry size, recorded plans labelled |

Post-design re-check: unchanged (pass).

## Project Structure

```text
scripts/experiments/e44/analysis.py
tests/r6/e44/test_e44.py
tests/r6/experiments.cmake                       # research.r6_e44
tools/repo_check/checks/no_python_tooling.cpp    # allow tests/r6/e44/
tests/r6/end_user_paths/honesty-reasons.json     # test_e44.py under the experiment tests reason
```

## Divergence note (pre-build)

Open predecessor MG-769. Pass needs the frozen-build run (`run_experiment.py E44 --bin-root <evidence build>`) and its
committed result under docs/lab/engineering/rounds/round6/results/E-44/ (result.md, manifest.json, realisations.json,
matrix.json).
