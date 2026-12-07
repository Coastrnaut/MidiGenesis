# Implementation Plan: E32 near-duplicate guard calibration and album duplicate rate (MG-792, R6-105)

**Branch**: `feat/mg-792-c5-regex-token` | **Date**: 2026-12-06 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/792-mg-792-e32-near-duplicate-guard-calibration-and-album-d/spec.md`

## Summary

E32 runs through the R6-002 runner (`python -I scripts/experiments/run_experiment.py E32`): the analysis
`scripts/experiments/e32/analysis.py` checks the studio command catalog for every step it needs (the route), builds the
planted positives and the negatives for the 24 R6-004 songs, asks the album near-duplicate guard (`studio album
duplicates`, MG-746) about every pair, calibrates one scale factor k over the guard's provisional thresholds on one
E04 fold, tests it on the other (both ways), and grades the outcome by the E32 support predicate and falsifier. Part 2
runs the album loop (`studio auto album`, MG-768) with the guard off and on. Pre-build: the analysis and its tests run
on a simulated studio CLI; the run of record waits for MG-768, MG-769 and the route items below.

## Technical Context

**Language/Version**: Python 3 (experiments only, `python -I`, standard library), per CLAUDE.md (scripts/experiments/).

**Primary Dependencies**: scripts/experiments/run_experiment.py (runner Context: `studio`, `exclude`, `check`, `log`),
scripts/experiments/stats.py (validated methods: cluster_mean_t, wilson, mcnemar_exact, wilcoxon_signed_rank,
hodges_lehmann, auc_mann_whitney, sign_test).

**Storage**: run files written by the runner (manifest.json, attempts.jsonl, deviations.md, result.json, result.md)
under docs/lab/engineering/rounds/round6/results/E-32/ for the run of record; dry runs under out/r6-dry; songs under
out/experiments/E-32/ (gitignored).

**Testing**: CTest `research.r6_e32` (tests/r6/e32/test_e32.py, `python -I`, simulated studio CLI, no product binary).

**Target Platform**: Windows x64 (the evidence build of R6-230).

**Project Type**: experiment (scripts, tests, docs; no src/ code).

**Performance Goals**: the test finishes within 600 s (bootstrap resamples lowered in the test only).

**Constraints**: offline, zero outbound connections, 0 USD; studio CLI only, JSON in and out; no product source change
(P2); no edits to docs/lab/paper/, the ledger, the evidence index or the owner review.

**Scale/Scope**: 24 songs, 240 positives, 200 intended-reuse negatives, unrelated pairs; part 2: 24 briefs x 3 seeds x
arms guard off, guard on, arm C.

## Registered analysis

Copied unchanged from E32 (docs/lab/round6/experiments-r6.md#e32, entry sha256
`f6124d8e94f0c3a6060eba1d1850085d1fdfbb2033e629604cbca6957b239119`):

- **Primary metric**: Recall of the frozen guard on planted near-duplicates, per-song mean over the 24 songs, each song scored under the threshold frozen on the other fold.
- **Analysis plan**: One-sided t test on per-song recall means against 0.8 (24 cross-fit test songs, cluster level), raw p recorded by the runner and adjusted once in R6-090 within family C18-R4; Wilson intervals for rates; exact McNemar for detector comparisons; Wilcoxon signed-rank with Hodges-Lehmann CI for part 2; Holm across secondaries; pre-named fallback: sign test on per-song recall above 0.8.
- **Stopping rule**: Fixed n; each fold's threshold frozen before its test fold is read.
- **Exclusion rules**: Only pre-declared technical failures (crash with recorded exit code, timeout) are excluded; every exclusion is counted and listed in attempts.jsonl; no exclusion based on a metric value.
- **Seeds and pinning**: Seeds from the 20261203 family listed in the manifest; run on the R6-230 evidence build (source commit, preset, compiler full version and flags, engine version; binary sha256 informational, R6-003); fixture set pinned by its manifest hash (R6-004); entry hash checked by the R6-002 runner. Offline only; no provider call; zero outbound connections.

Further entry fields used as written: methods cluster_mean_t, wilson_ci, exact_mcnemar, wilcoxon_signed_rank_exact,
hodges_lehmann, mann_whitney_auc, holm; fallback sign_test; support predicate `holm_p < 0.05 and mean_song_recall > 0.8
and false_flag_upper <= 0.1`; falsifier "Mean per-song recall not above 0.8 (Holm-adjusted p >= 0.05), or the
intended-reuse false-flag Wilson upper bound above 0.1"; MDE d 0.52 at the family level; weight contrast; family C18-R4.

How the analysis applies it (no change to the entry; decisions from spec Clarifications):
- Threshold: scale factor k over every provisional guard threshold (pair score = largest ratio of a whole-song
  resemblance or largest track-span value to its provisional threshold; flagged when score >= k). Calibration = the
  smallest candidate k (the calibration fold's pair scores) whose intended-reuse false-flag share is <= 0.05.
- Primary p = `cluster_mean_t` one-sided greater against 0.8 over the 24 per-song recalls (one value per song). When
  every per-song recall is equal the t test has no variance: the limit p (0 when above 0.8, else 1) is used and noted,
  as in E04. The sign test (H1: recall > 0.8, zeros dropped) is always reported and becomes the primary p only when the
  t test returns no p (fewer than 2 songs is not_estimable instead).
- `holm_p` in the support predicate is the raw p here; Holm runs once in R6-090 (P6). `support_raw` records the raw
  predicate.
- Secondaries (raw p only): false-flag rate with Wilson interval over the 200 intended-reuse test pairs; recall per
  type; comparison detectors (R6-008 reference screen at 0.35 from the guard report; whole-track fingerprint Jaccard
  when the report carries it, else not_estimable with the reason) with exact McNemar (two-sided) on the same positives;
  part 2 paired Wilcoxon (two-sided, exact) with HL interval on per-brief mean flagged pairs, guard on minus off, and
  arm C counts; RT-C18-1 AUC (Mann-Whitney) of the pair score, shared-bible pairs versus near-duplicate pairs.

## Studio route (checked from the catalog before any call)

| Step | Catalog requirement | On main 2026-12-06 |
|---|---|---|
| plant a copy of each type | `lab plant` whose `transform` schema enumerates `exact`, `transpose`, `re_rhythm`, `inner_voice`, `section_transplant` and whose output can become an album track | missing (free-string transform; R6-018 plants motif occurrences, no exact or section-transplant copy) |
| album from planted songs | `album create`, `album add-track` with a `song` parameter (a composition file, not only an MGL plan) | `album create` present; `add-track` takes `--mgl` only |
| the guard | `album duplicates` | present (MG-746) |
| album loop | `auto album` with `album_brief`, `seed` and a `guard` switch (`off`, `on`) | missing (MG-768 in slot 3; its contract has no guard switch) |
| reuse pairs | fixture `tests/fixtures/r6/album-reuse/pairs.json` | missing |
| album briefs | fixture `tests/fixtures/r6/album-briefs/*.json` (E31 arm A) | missing |

A missing item refuses the run before anything else is called (FR-002); the refusal names every missing item. The
names in this table are the analysis's one route adapter (`ROUTE`); reconciling them with the product features that
add the steps is a Known issue.

## Constitution Check

- Qt-free core: no src/ change, nothing links Qt. PASS.
- Offline default: studio CLI only, no provider, mock-free part 1; part 2 uses the offline provider. PASS.
- Test-first: `research.r6_e32` is written before the analysis. PASS.
- No attribution, no copied music: fixtures are the R6-004 songs and generated plants. PASS.
- Python limited to scripts/experiments/ and its test (CLAUDE.md). PASS.

## Project Structure

### Documentation (this feature)

```text
specs/792-mg-792-e32-near-duplicate-guard-calibration-and-album-d/
├── spec.md
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/e32-analysis.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
scripts/experiments/e32/analysis.py      # registered analysis (route adapter, pairs, calibration, grading)
tests/r6/e32/test_e32.py                 # research.r6_e32 on a simulated studio CLI
tests/r6/experiments.cmake               # registers research.r6_e32
docs/lab/engineering/rounds/round6/results/E-32/   # run of record (after MG-768, MG-769)
```

**Structure Decision**: one analysis file and one test file, as the sibling experiments (E04, E17).

## Assumptions

- The E04 fold rule (`random.Random(20261203).shuffle` of main-01..main-24, first 12 calibration) is the frozen split;
  the test checks E32 uses the same folds.
- Planting seeds: two seeds per type from the 20261203 family (20261203 and 20261204), listed in the manifest.
- Intended-reuse negatives: per fold, 100 pairs of independent fold songs (not related by construction) that each carry
  the same declared bible motif, read from the frozen fixture `tests/fixtures/r6/album-reuse/pairs.json` (pair id, kind
  reuse or unrelated, song files, album file declaring the bible); unrelated negatives come from the same fixture.
  Part 2 briefs: `tests/fixtures/r6/album-briefs/*.json`. Both fixtures are route items: absent, the run is refused.
- Part 2 arms: guard off and guard on from the album loop, arm C as the E31 entry names it; the album loop uses the
  offline provider and its default budget.

## Known issues

- Route gaps (table above): the run of record needs `lab plant` copy types, `album add-track --song` and `auto album
  --guard`; these are product steps outside this feature (P2) and go to the lead as a proposal (new Round 6 id).
- The route names are this feature's proposal; when the product steps land under other names, the one `ROUTE` table
  changes (a wording-level change, recorded as a deviation if after the freeze).

- Analyze round 1 (LOW F1): the entry says "Holm across secondaries" while the multiplicity registry declares
  `E32:exploratory` with BH; the analysis records raw secondary p only, and the adjustment is R6-090's.

- Arm C counts of part 2 are E31's albums; no studio step here builds them, so that secondary is reported
  not_estimable with the reason until E31's albums are available to the guard (implementation note).

## Complexity Tracking

None.
