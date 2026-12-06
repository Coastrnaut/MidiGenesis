# Implementation Plan: E59 trivial-generator controls for the headline metrics, per provider and one import path

**Branch**: `feat/mg-866-e59` | **Date**: 2026-12-06 | **Spec**: [spec.md](spec.md)

## Summary

Run E59 through the R6-002 runner (`python -I scripts/experiments/run_experiment.py E59`). A new registered analysis,
scripts/experiments/e59/analysis.py, (1) realises the 24 R6-004 songs to SMF with `studio snapshot --seed 20261203`,
(2) writes the three trivial generators as SMF with the standard library at each song's length, tempo and metre for
three seeds (216 controls, sha256 list written before scoring), (3) realises the accepted recorded plans of each
provider read through the R6-220 loader (scripts/experiments/corpus.py), (4) scores every SMF with `studio analyze
--all --input FILE.mid` (the legacy MIDI import into a fresh in-memory workspace), (5) computes the composite AUC per
generator against 0.75 (primary) and the per-metric AUC table per reference set (secondaries), and writes
per-metric.json and controls.json. Pre-built before MG-769: the test drives the analysis on a simulated studio CLI with
planted outcomes and dry-runs the real entry on a planted root with the slot binaries (bounded to two songs and one
seed); on this build the studio analysis reports no composite, so the dry run ends `not_estimable` with that reason.

## Technical Context

**Language/Version**: Python 3 standard library, `python -I` (scripts/experiments only)
**Primary Dependencies**: run_experiment.py Context (studio, exclude, check, keep_song); stats.py (validated
`mann_whitney_auc`, RandomStream, the package's resampling routine `_draw`, `quantile7`); smf.py (reader); corpus.py
(R6-220 loader)
**Storage**: results/E-59/ (result.md, per-metric.json, controls.json) on the run of record
**Testing**: `research.r6_e59` (tests/r6/e59/test_e59.py, registered in tests/r6/experiments.cmake)
**Target Platform**: Windows x64
**Project Type**: experiment analysis
**Performance Goals**: bounded dry run within the 300 s test timeout; run of record about 1 h (10,000 resamples, a
rank-based AUC inside the bootstrap equal to `auc_mann_whitney`)
**Constraints**: no src/ change; offline; no process or socket module in the analysis; studio programs only
**Scale/Scope**: about 250 lines of analysis, about 200 lines of test

## Constitution Check

- Qt-free core: PASS (no product change; no src/, CMake only for the test registration).
- Offline, 0 USD, no provider: PASS (recorded data through the loader only).
- Python only in scripts/experiments and its tests (owner 2026-12-05): PASS; one analysis file, one test file.
- No fabricated evidence: PASS (dry runs never of record; the run of record stays open until MG-769).
Post-design re-check: PASS.

## Registered analysis (from E59, entry sha256 `f6f839ce…de40`)

Primary: per generator (chord, arpeggio, random) a one-sided percentile-bootstrap test of H0: composite AUC <= 0.75
(Mann-Whitney AUC of the 24 R6-004 songs over the 72 controls in the composite's claimed direction; 10,000 resamples,
seed 20261203, items resampled within set; p = share of resampled AUCs at or below 0.75); intersection-union: the
primary raw p is the largest of the three; the runner records the raw p and R6-090 adjusts once within family C13-R1.
Mann-Whitney AUC with percentile bootstrap 95% CI (recorded plans resampled by prompt cluster). Secondaries: per-metric
AUC per generator with intervals for each headline metric (raw p with ids; Holm in R6-090), the same per provider on
the recorded plans with prompt-cluster intervals, metrics ranking a generator above the reference median (named),
registry-wide share (descriptive), permutation test of AUC = 0.5 for the composite (see deviation D4). Support
predicate: `holm_p < 0.05 and composite_auc > 0.75 against every trivial generator`. Falsifier: the composite's AUC
against some generator is not above 0.75. MDE: AUC 0.90 (family level, RP-175). Exclusions: crashes and timeouts
only, counted and listed. Fallback: `mann_whitney_auc` (one-sided 95% bootstrap lower bound of each AUC above 0.75).

## Project Structure

```text
scripts/experiments/e59/analysis.py      registered analysis and the three trivial generators (SMF writer)
tests/r6/e59/test_e59.py                 simulated CLI with planted outcomes + bounded dry run of the real entry
tests/r6/experiments.cmake               research.r6_e59
tools/repo_check/checks/no_python_tooling.cpp   allow tests/r6/e59/ (beside tests/r6/e65/)
specs/815-.../contracts/e59-result.md
```

## Design

1. References: `snapshot --input tests/fixtures/r6/main/songs/main-NN.mgl --seed 20261203 --out ref.mid --overwrite`;
   length, first tempo and first metre read with smf.py.
2. Controls: `make_control(kind, ref_shape, seed)` writes a one-track SMF (480 ticks per quarter, tempo, metre, C major
   key signature); seeds 20261203, 20261204, 20261205 per song; controls.json (unit, kind, seed, sha256) is written
   before the first score; each file kept with `ctx.keep_song` when the context offers it.
3. Recorded plans: `corpus.missing_local_sources` -> recorded sets `not_estimable`; else bindable cells of the LLM arms,
   grouped by provider (never pooled), realised with `snapshot --input PLAN --seed <cell seed>`, clustered by prompt.
4. Scoring: `analyze --all --input X.mid` for every item; values from `result.report.metrics[]` (`value`, null when
   unknown); composite from `result.composite.score` or a report metric `composite` (adapter).
5. Directions: `metrics card --all`: kind conformance/guard -> higher; descriptor -> none (two-sided, descriptive).
6. AUC: point estimate `stats.auc_mann_whitney(ref, ctrl)` (oriented: higher is better); bootstrap per sample (each
   sample resampled with `stats._draw` from one `stats.RandomStream(20261203)`; clusters drawn first then items for
   recorded plans, count appended to `stats.CLUSTER_BOOTSTRAPS`); p = share of resampled AUC <= 0.75; 95% percentile
   interval with `stats.quantile7`.
7. Outcome: composite missing or a primary cell not observed -> `not_estimable`; a generator's composite AUC interval
   wholly below 0.5 -> `contrary`; primary p < 0.05 and every AUC > 0.75 -> `support`; else `null`.

## Deviations recorded in the result (DEVIATIONS)

- D1 file mapping (scripts/r6/controls/trivial.py -> scripts/experiments/e59/analysis.py).
- D2 composite not exposed by the studio CLI on this build (primary `not_estimable` until a product change).
- D3 headline list absent from the entry (fallback: directed metrics).
- D4 two-sample permutation test not a validated method (stats.permutation_test is a paired sign-flip): not computed.
- D5 secondaries' Holm runs in R6-090 (raw p only in the result).
- D6 loader path scripts/r6/corpus/loader.py -> scripts/experiments/corpus.py.

## Complexity Tracking

None.
