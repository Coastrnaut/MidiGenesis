# Implementation Plan: E52 key-estimation accuracy, agreement and chord-map circularity (MG-809, pre-build)

**Branch**: `feat/mg-809-793-exp-tooling-guards` | **Date**: 2026-12-06 | **Spec**: [spec.md](spec.md)

## Summary

`scripts/experiments/e52/analysis.py` implements E52's registered analysis for the R6-002 runner: it materialises the
R6-176 key passages and contradiction cases (test split for the run of record: only the `key` and `contradiction`
items of the fixture plan, built with `validity.make_item` and checked against the frozen group hashes; the committed
development split in tests), asks the product for each passage's key with `studio theory key --input <passage MGL,
or SMF when there is no MGL> --mode ... --profile ... --bass-weight ...`, runs the frozen reference key finder and a
most-frequent-pitch-class baseline in-process on the note list, and scores every estimator against the labels
(theory definitions section 12). The primary is notes_only (KK, bass 2.0) exact accuracy on K1 at 8 bars with Wilson
and seed-cluster bootstrap intervals and the one-sided exact binomial raw p against 0.90.
`tests/r6/e52/test_e52.py` (CTest `research.r6_e52`) runs it on a simulated studio CLI with planted estimators and
dry-runs the real entry with the slot binaries. The run of record stays open (MG-769, MG-721).

## Technical Context

**Language/Version**: Python 3 standard library, `python -I` (experiments pipeline only)
**Primary Dependencies**: scripts/experiments/stats.py (`wilson`, `mcnemar_exact`, `cluster_bootstrap_ci`,
`_binom_cdf`), validity.py (`plan_split`, `make_item`, `set_hash`, `sha256`, `definitions_sha`),
theory_reference/theory_reference.py (frozen reference, imported by path: `load_passage`, `estimate_key`)
**Storage**: run folder written by the runner (out/r6-dry for dry runs; results/E-52 for the run of record)
**Testing**: CTest `research.r6_e52` (tests/r6/experiments.cmake), simulated studio CLI plus slot-binary dry run
**Target Platform**: Windows x64; the analysis is platform-neutral
**Project Type**: registered experiment analysis + test
**Performance Goals**: the CTest under 600 s (the dry run is bounded to a few passages per class)
**Constraints**: product only through `ctx.studio`; no network, no subprocess in the analysis; never reads
out/r6-holdout; offline, 0 USD
**Scale/Scope**: run of record 4,896 passages x 4-5 product estimators (about 24,000 studio calls); analysis about
250 lines, test about 200 lines, one CMake block, one allow-list line

## Registered analysis (E52, entry sha256 2d4cbe11...9e06)

- Estimators: `notes_only` (KK, bass 2.0; primary), `notes_only_bass1` (KK, bass 1.0), `notes_only_temperley`,
  `notes_only_as` (refused by the product until MG-876: probed once, then listed as refused), `shipped` (KK, bass
  2.0, final-root boost), `reference` (frozen R6-178 finder, KK, bass 1.0 by its definition), `baseline`
  (most-frequent pitch class by duration as tonic, major).
- Primary: notes_only exact accuracy on K1, 8 bars (n = 240); Wilson 95%; seed-cluster percentile bootstrap (cluster
  = variant, 10 clusters of 24 keys; 10,000 resamples, seed 20261203); raw p = P(X >= k | n, 0.90); MDE = smallest
  accuracy gain over 0.90 detected with 80% power at the achieved n (one-sided alpha 0.05, exact binomial).
- Outcome mapping: spec FR-004.
- Secondaries (spec FR-005): accuracy per class x length x estimator (K4 tonic-only; K5 and K6 separate), partial
  credit, chord-following per estimator with Wilson, kappa over 25 categories (shipped vs reference, notes_only vs
  reference; seed-cluster bootstrap), exact McNemar notes_only vs shipped on contradictions and on K1-8 bars
  (`secondaries` list with ids `E52.secondary.mcnemar_contradiction`, `E52.secondary.mcnemar_clear`, raw p only).

## Constitution Check

| principle | status |
|---|---|
| I Native Windows toolchain | pass: Python only in scripts/experiments and its tests; allow-list entry in the C++ repo check |
| II Offline, deterministic core | pass: no network or process module; fixed seed; core untouched |
| III Modular engines | pass: no engine change |
| IV Verified MIDI correctness | n/a (reads fixture MGL/SMF through the product) |
| V Test-first, evidence | pass: planted outcomes in research.r6_e52 before the run of record |
| VI Honest quality claims | pass: raw p only, agreement descriptive, mismatches reported |
| VII Provenance, privacy | pass: run files use repo-relative paths (runner) |

Post-design re-check: unchanged (pass).

## Project Structure

```text
scripts/experiments/e52/analysis.py
tests/r6/e52/test_e52.py
tests/r6/experiments.cmake                       # research.r6_e52
tools/repo_check/checks/no_python_tooling.cpp    # allow tests/r6/e52/
```

## Divergence note (pre-build)

Open predecessors MG-769 (evidence build) and MG-721 (validated methods; code in slot-5, not on main). Pass needs the
frozen-build run (`run_experiment.py E52 --bin-root <evidence build>`), its committed result under results/E-52/ and
MG-721's validated `exact_binomial` and `cohen_kappa` (the local versions are compared then; a difference is a
deviation).
