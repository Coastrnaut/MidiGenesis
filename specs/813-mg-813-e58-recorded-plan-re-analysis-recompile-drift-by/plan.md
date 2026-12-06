# Implementation Plan: E58 recorded-plan re-analysis

**Branch**: `feat/mg-772-816-experiment-prebuild` | **Date**: 2026-12-06 | **Spec**: [spec.md](spec.md)

## Summary

Run E58 through the R6-002 runner (`python -I scripts/experiments/run_experiment.py E58 --bin-root
<main>/out/r6-evidence/<commit>`, outside ctest): a new registered analysis scripts/experiments/e58/analysis.py reads the
recorded cells only through the R6-220 corpus loader (scripts/experiments/corpus.py), realises every accepted plan with
its cell seed (`studio snapshot --input PLAN --seed S --out F.mid`), compares the SMF sha256 with the recorded
midi_sha256 and classifies each mismatch by the frozen causes; counts grammar-export keywords per arm; tabulates the
repair funnel per arm over all cells; and scores every accepted plan with five engine seeds (`studio metrics`, `studio
adherence`) to split the variance into prompt, plan-residual and engine-seed shares per provider. Pre-built before
MG-769: the test drives the analysis on a simulated studio CLI with a synthetic recorded corpus and dry-runs the real
entry on a planted root (never of record).

## Technical Context

**Language/Version**: Python 3 standard library, `python -I` (scripts/experiments only)
**Primary Dependencies**: run_experiment.py Context (`ctx.studio`, `ctx.exclude`, `ctx.seeds`); corpus.py (R6-220);
docs/mgl/grammar/mgl-1.grammar.json (R6-166); `studio snapshot`, `studio metrics` (R6-005), `studio adherence` (R6-007)
**Storage**: results/E-58/ (result.md, drift-causes.json, constructs.json, funnel.json, variance.json, deviations.md)
**Testing**: `research.r6_e58` (tests/r6/e58/test_e58.py, registered in tests/r6/experiments.cmake)
**Target Platform**: Windows x64
**Project Type**: experiment analysis
**Performance Goals**: registered run: 183 plans x (1 + 5 x 3) studio calls; the dry run takes seconds
**Constraints**: no src/ change; offline; recorded data only through the loader; no process/socket module in the analysis
**Scale/Scope**: about 180 lines of analysis, 200 lines of test

## Constitution Check

- Qt-free core: PASS (no product change). Offline, 0 USD, no provider: PASS. Python only in scripts/experiments and
  tests: PASS.
- No fabricated evidence: PASS (recorded data only via the loader, labelled `recorded <model> <date>`; Claude and local
  never pooled; dry runs never of record; run of record open).

## Registered analysis (copied unchanged from E58, entry sha256 `7e8132c4719d63fd41ad1f0639f4954f2f63ec2811d5e5ebe0258d8682aa5259`)

- **Primary metric**: Count of unexplained mismatches (accepted plans whose evidence-build realisation differs from the
  recorded midi_sha256 for no listed cause), beside the mismatch count per listed cause.
- **Secondary metrics**: Constructs used per arm (plans using / plans) and grammar productions never used; repair-turn
  funnel per arm; variance shares (prompt, engine seed) per metric; the LLM-sample component is not_estimable as a
  separate quantity (one recorded sample per cell, confounded with the seed) and is shown only as a descriptive
  residual; Claude and Qwen tables side by side, never compared.
- **Analysis plan**: Descriptive census: counts and proportions per arm and per cause; variance shares as point values;
  every drift row listed with its cause and the first differing event; no tests and no intervals.
- **Stopping rule**: Full census; no early stop.
- **Exclusion rules**: Failed cells are never excluded: intention-to-treat scores them as failures. Only a plan file
  whose sha256 differs from its cell is excluded, each listed in attempts.jsonl; no exclusion based on a metric value.

Cited from the entry (not restated): weight reanalysis, family none, moves none, methods none, fallback descriptive,
falsifier (not applicable; unexplained mismatches named by plan), seeds and pinning, Back-to-the-paper fields.

## Project Structure

```text
scripts/experiments/e58/analysis.py     registered analysis (new); DEVIATIONS lists the cause (c)/(d) and first-event limits
scripts/experiments/README.md           E58 row
tests/r6/e58/test_e58.py                research.r6_e58 (new)
tests/r6/experiments.cmake, tests/r6/end_user_paths/honesty-reasons.json, tools/repo_check/checks/no_python_tooling.cpp
```

## Design

1. Sources: `corpus.missing_local_sources(root)` non-empty -> `not_estimable`, missing sources listed, nothing
   synthesised. Cells = loader records of the LLM arms (`corpus.LLM_ARMS`); accepted = grade `bindable`; plans with
   reason `mgl_sha256_mismatch` are excluded (`ctx.exclude`) and listed.
2. Part 1: per accepted plan, `studio snapshot --input PLAN --seed <cell seed> --out F.mid --overwrite`; crash/timeout
   excluded (incomplete census -> `not_estimable`); sha256(F.mid) != midi_sha256 -> drift row with causes: (a) if the
   plan text has the word CADENCE, (b) if ENERGY or DENSITY (words outside string literals); (c) and (d) listed under
   `not_testable` with reasons; no applicable cause -> unexplained. First difference `not_estimable: hash only`.
3. Part 2: for each keyword of the grammar export `keywords`, plans of the arm whose text uses it as a word; keywords
   no plan uses listed as `never_used`.
4. Part 3: per arm over all cells (failed ones included): cells, requests, repairs, repairs per cell, status counts,
   accepted.
5. Part 4: seeds = first five of `ctx.seeds` (20261203 family); per plan and seed: `studio metrics --mgl PLAN --seeds S`
   values plus `adherence.pass_share` from `studio adherence --plan PLAN --score F.mid`; per provider and metric,
   population variances: seed share = mean within-plan variance / total; prompt share = between-prompt-mean variance /
   total; plan-residual share = rest (LLM sample and recorded seed confounded); `llm_sample` marked not_estimable.
6. Outcome: incomplete realisation -> `not_estimable`; unexplained > 0 -> `contrary` naming plans; else `support`.
   Primary carries `estimate` (unexplained count), `mismatches`, `by_cause`, `n_units` and `mde` "not_applicable".

## Known issues

- Causes (c) export version-1 re-encoding and (d) engine-version change cannot be tested through the studio CLI and the
  loader (no re-encoder; no recorded engine version in the loader's records): reported `not_estimable`.
- The first differing event is `not_estimable` (the loader keeps the recorded hash only).
- The entry cites scripts/r6/corpus/loader.py; the loader now lives at scripts/experiments/corpus.py (renamed folder).
- `studio analyze seeds` uses seeds 1..N, so per-seed `studio metrics` calls are used for the 20261203 family.

## Complexity Tracking

None.
