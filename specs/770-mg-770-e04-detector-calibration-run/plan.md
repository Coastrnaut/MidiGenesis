# Implementation Plan: E04 detector calibration run

**Branch**: `feat/mg-765-781-album-seq-exp` | **Date**: 2026-12-06 | **Spec**: [spec.md](spec.md)

## Summary

Run E04 through the R6-002 runner (`python -I scripts/experiments/run_experiment.py E04`): a new registered analysis
scripts/experiments/e04/analysis.py plants the 672 cases with `studio lab plant` (frozen seeds), runs `studio lab
detect` (motif and development detectors) and `studio screen` on each case and on 504 negatives from three sources,
and reports the motif finder's mean per-song recall against 0.8 (primary), the secondaries with intervals, and the
false-positive rates in two views (without and with the related-by-construction pairs, list copied from research
commit 2f4ad7b85). Pre-built before MG-769: the test drives the analysis on a simulated studio CLI, runs it bounded on
the slot's binaries, and dry-runs the real entry on a planted root (refused `not_run: method_not_validated` until MG-721).

## Technical Context

**Language/Version**: Python 3 standard library, `python -I` (scripts/experiments only)
**Primary Dependencies**: run_experiment.py Context; stats.py (`wilson`, `cluster_bootstrap_ci`, `auc_mann_whitney`;
MG-721 `cluster_mean_t`); corpus.py (`missing_local_sources`, `load`) for the MG-286 negatives; studio CLI binaries
(`lab plant`, `lab detect`, `screen`)
**Storage**: results/E-04/ (result.md, cases.json) on the run of record; out/r6-dry for dry runs
**Testing**: `research.r6_e04` (tests/r6/e04/test_e04.py, registered in tests/r6/experiments.cmake)
**Target Platform**: Windows x64
**Project Type**: experiment analysis
**Performance Goals**: run of record about 4,000 studio calls (about 20-30 minutes); test within 600 s
**Constraints**: no src/ change; offline; no process or socket module in the analysis
**Scale/Scope**: about 250 lines of analysis, about 200 lines of test

## Constitution Check

- Qt-free core: PASS (no product change). Offline, 0 USD: PASS. Python only in scripts/experiments and its tests: PASS.
- No fabricated evidence: PASS (dry runs never of record; the run of record stays an open task).
- Preserve fixture hashes: PASS (songs, seeds and genre plans are read, never changed; no new fixture file).
- Recorded LLM output read only through the R6-220 corpus loader: PASS.

## Registered analysis (E04, entry sha256 `3fb19d7d…92bf`)

Primary: mean per-song recall of the R6-019 motif finder at the shipped threshold (n = 24 songs), cluster-level one-sided
t test against 0.8 (`cluster_mean_t`, raw p), song-cluster bootstrap interval, MDE d 0.52 x per-song SD. Secondaries:
development detector and screen recall, false-positive rate per source (Wilson), recall by transform, ROC AUC with
bootstrap CI, calibrated threshold (calibration fold) with test-fold recall and false-positive rate. Falsifier: any
transform type with recall below 0.5. Fallback sign_test (never automatic). Exclusions: crash and timeout only.

## Project Structure

```text
scripts/experiments/e04/analysis.py
scripts/experiments/README.md            (E04 row)
tests/r6/e04/test_e04.py
tests/r6/experiments.cmake               (research.r6_e04)
tests/r6/end_user_paths/honesty-reasons.json (test_e04.py)
specs/770-mg-770-e04-detector-calibration-run/contracts/e04-cases.md
```

## Design

1. `discover(catalog)`: `lab plant`, `lab detect` and `screen` in the catalog, otherwise `not_estimable` with coverage.
2. Plant: for each song, transform and level 1..4 one `lab plant` call (`--out <case>.mgproj --labels-out <case>.json
   --overwrite`); the labels' `occurrences` are the targets. No occurrence -> excluded (technical failure, reason).
3. Detect: `lab detect --song <case>.mgproj --detector motif|development --labels <case>.json`; `result.matches[i]`
   pairs with `result.report.occurrences[i]` (same order, checked by bar and source flag). Detected when every target
   occurrence is overlapped on its track by a non-source match; score = the smallest over targets of the largest
   overlapping match score (0 when one target is missed).
4. Screen positive: references manifest {original song} (copied into the case folder), `--score <case>.mgproj`; hit =
   `outcome == "hit"`, score = `max_overlap`.
5. Negatives: the level-1 labels of song s and transform t run against (a) song ((s+t) mod 24)+1, (b) genre plan
   (7s+t) mod 5, (c) MG-286 plan (7s+t) mod count; flagged = any match (screen: references {song s}, hit); score =
   largest match score (screen: `max_overlap`). Related flag from RELATED_BY_CONSTRUCTION.
6. Stats: per-song recall = detected / observed cases; primary via `cluster_mean_t(clusters, 0.8)` (p_greater; when all
   per-song recalls are equal and above 0.8 the limit p = 0 is used and named), `cluster_bootstrap_ci` over songs;
   rates via `wilson`; AUC via `auc_mann_whitney` with a song-cluster bootstrap (positives and negatives drawn by motif
   song); calibrated threshold over the candidate scores on the calibration fold.
7. Outcome order: not_estimable, support, contrary, null. cases.json written beside the result.
