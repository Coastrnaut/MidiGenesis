# Implementation Plan: E47 critique counterfactual fault recall (MG-803, pre-build)

**Branch**: `feat/mg-747-804-critique-check` | **Date**: 2026-12-06 | **Spec**: [spec.md](spec.md)

## Summary

`scripts/experiments/e47/analysis.py` implements E47's registered analysis for the R6-002 runner. For each of the 24
R6-004 songs it calls `midigenesis_ws studio critique counterfactual --input <song.mgl> --song-id <id> --seed <first
manifest seed>` (all six classes, sizes 2 and 8, all six arms; the MG-748 harness plants each fault and scores the
faulted and original song). Per song it takes the critic@0.15 arm's recall over the scored pairs minus the mean exact
random-locator baseline of those pairs, runs one one-sided exact Wilcoxon signed-rank test over the 24 differences,
the Hodges-Lehmann shift with a song-resampling percentile bootstrap, and describes the secondaries in one exploratory
BH family. tests/r6/e47/frozen-mapping.json pins the mapping (path and sha256); `tests/r6/e47/test_e47.py` (CTest
`research.r6_e47`) runs the analysis on a simulated studio CLI with planted outcomes and dry-runs the real entry with
the slot binaries on two songs. The run of record stays open (MG-769).

## Technical Context

**Language/Version**: Python 3 standard library, `python -I` (experiments pipeline only)
**Primary Dependencies**: scripts/experiments/stats.py (`wilcoxon_signed_rank`, `hodges_lehmann`, `wilson`,
`binomial_exact`, `bh`, `sign_test`); the runner's `ctx.studio`
**Storage**: run folder written by the runner (a temp dry-run folder in tests; results/E-47 for the run of record)
**Testing**: CTest `research.r6_e47` (tests/r6/experiments.cmake): simulated studio CLI plus a slot-binary dry run
**Target Platform**: Windows x64; the analysis is platform-neutral
**Project Type**: registered experiment analysis + test
**Performance Goals**: the CTest under 600 s (two songs in the dry run)
**Constraints**: product only through `ctx.studio`; no network, no subprocess in the analysis; never reads
out/r6-holdout; offline, 0 USD
**Scale/Scope**: analysis about 200 lines, test about 200 lines, one CMake block, one allow-list line

## Registered analysis (E47, entry sha256 d7283f35...98c6)

- Units: 24 R6-004 songs x 6 fault classes x 2 sizes = 288 pairs; unit of analysis = song.
- Primary: per song, recall at threshold 0.15 over its scored pairs (mentioned = the critique names a mapped metric at
  the planted place) minus the song's expected recall under the random locator; one-sided exact Wilcoxon signed-rank
  (`p_greater`) over the 24 differences (one raw p); Hodges-Lehmann shift with percentile bootstrap 95% CI (10,000,
  seed 20261203). Holm in family C04-R3 is applied once in R6-090.
- Fallback when the runner refuses the Wilcoxon test: exact sign test on the same differences (`p_greater`).
- Secondaries (exploratory BH family `E47.secondary.*`, q 0.05): per-class recall with Wilson 95% and an exact
  binomial p against the class's mean baseline (six members, the only p values in the family); recall by size;
  post-fix persistence; guard-fact arm recall; threshold ablation 0.10 and 0.25; mock carry-through; RT-C05-1
  (points-away share of the diagnosis arm, upheld above 0.25). Descriptive values carry Wilson intervals and no p.
- Outcome: support (raw p < 0.05 and shift > 0), contrary (shift < 0 with the CI wholly below 0), otherwise null
  (margin not declared; MDE stated), not_estimable (command missing, mapping differs, or no song scored).
- MDE at the achieved n: standardised paired shift d = (z(0.95) + z(0.80)) / sqrt(n x 3/pi) (Wilcoxon ARE 3/pi),
  reported in SD units of the song differences and in recall points (d x SD).

## Lead decisions (reversible)

- D1: Random-locator baseline is the harness's exact expectation per pair, not 1,000 permutations (declared in
  `DEVIATIONS`; the exact value is the limit the permutations estimate, so the primary is unchanged in expectation and
  free of permutation noise).
- D2: `studio lab plant` (the registry's studio step) is reached through `critique counterfactual`, which plants the
  R6-161 classes itself; no separate `lab plant` call.
- D3: One seed per song (the first manifest seed): the entry's units are 24 songs x 12 pairs, not seeds.
- D4: The mapping file stays where MG-748 froze it; tests/r6/e47/frozen-mapping.json pins its path and sha256.

## Constitution Check

| principle | status |
|---|---|
| I Native Windows toolchain | pass: Python only in scripts/experiments and its tests; allow-list entry in the C++ repo check |
| II Offline, deterministic core | pass: no network or process module; fixed seeds; core untouched |
| III Modular engines | pass: no engine change |
| IV Verified MIDI correctness | n/a (songs reach the product as MGL) |
| V Test-first, evidence | pass: planted outcomes in research.r6_e47 before the run of record |
| VI Honest quality claims | pass: support only by the registered predicate; mock arm labelled mock, never a model |
| VII Provenance, privacy | pass: run files use repo-relative paths (runner) |

Post-design re-check: unchanged (pass).

## Project Structure

```text
scripts/experiments/e47/analysis.py
tests/r6/e47/frozen-mapping.json
tests/r6/e47/test_e47.py
tests/r6/experiments.cmake                       # research.r6_e47
tools/repo_check/checks/no_python_tooling.cpp    # allow tests/r6/e47/
```

## Divergence note (pre-build)

Open predecessor MG-769 (evidence build). Pass needs the frozen-build run (`run_experiment.py E47 --bin-root
<evidence build>`) and its committed result under results/E-47/.

## Known issues (analyze, 2026-12-06)

- F1: E47's contrary consequence also names a critic that "keeps flagging fixed ones". The outcome stays on the
  registered predicate (shift and raw p); post-fix persistence is reported as a secondary and quoted beside the
  outcome so the contrary consequence can be read from it.
- F2: exact baseline instead of 1,000 permutations: declared deviation (D1).
- F3: the MDE formula (Wilcoxon ARE 3/pi) gives d = 0.52 at n = 24 where the entry quotes about 0.55; both are stated.
