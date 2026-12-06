# Implementation Plan: E42 brief-paraphrase robustness of the offline parser

**Branch**: `feat/mg-783-812-experiment-prebuild2` | **Date**: 2026-12-06 | **Spec**: [spec.md](spec.md)

## Summary

Run E42 through the R6-002 runner (`python -I scripts/experiments/run_experiment.py E42 --bin-root
<main>/out/r6-evidence/<commit>`, outside ctest): a new registered analysis scripts/experiments/e42/analysis.py checks
the frozen paraphrase set against its manifest, runs the neutral probe, each original brief and its 10 paraphrases
through the MG-716 plan path (`studio song create --until generate --plan-out`, prose-only brief, harness song
main-01) via `ctx.studio`, reads the fields with the MG-716 helpers of validity.py (`plan_fields`, `compare`), and
reports explicit-field agreement with a brief-cluster bootstrap 95% interval (stats.cluster_bootstrap_ci) against the
frozen 0.90 threshold; per-field, per-class, silent-default and parse-failure rates; and a labelled mock pipeline check
on main-01. Pre-built before MG-769: the test drives analyze() on a simulated studio CLI (a parser that honours the
frozen targets, with planted defects) and dry-runs the real entry on two briefs with the slot binaries.

## Technical Context

**Language/Version**: Python 3 standard library, `python -I` (scripts/experiments only)
**Primary Dependencies**: run_experiment.py Context (`ctx.studio`, `ctx.workspace_import`, `ctx.exclude`); validity.py
MG-716 helpers (`plan_fields`, `compare`, `ROBUST_FIELDS`, `ROBUST_PROBE_TEXT`); stats.py `cluster_bootstrap_ci`
**Storage**: results/E-42/ (result.md, pairs.json, agreement.json, deviations.md)
**Testing**: `research.r6_e42` (tests/r6/e42/test_e42.py, registered in tests/r6/experiments.cmake)
**Target Platform**: Windows x64
**Project Type**: experiment analysis
**Performance Goals**: registered run: 1 + 24 x 11 offline plan calls plus 2 mock calls (each a few seconds)
**Constraints**: no src/ change; offline; no process/socket module in the analysis
**Scale/Scope**: about 170 lines of analysis, 200 lines of test

## Constitution Check

- Qt-free core: PASS. Offline, 0 USD, no provider (mock is a labelled pipeline check): PASS. Python only in
  scripts/experiments and tests: PASS.
- No fabricated evidence: PASS (dry runs never of record; mocks never model results; run of record open).

## Registered analysis (copied unchanged from E42, entry sha256 `0d8db23f325031ccc532440779596767c807b8d7b30eee97828a2a0933acf883`)

- **Primary metric**: Offline-parser explicit-field agreement rate (tempo, metre, key, length, section count all equal
  to the original's), brief-cluster bootstrap 95% CI.
- **Secondary metrics**: Per-field agreement including genre (which explains part of the X2 genre misses);
  silent-default rate (field filled by fallback rather than the brief); per-class agreement; parse-failure rate.
- **Analysis plan**: Weight check (pass/fail against the threshold 0.90 frozen before the run; no p-value, no claim
  family): percentile brief-cluster bootstrap 95% CI (10,000 resamples, seed 20261203) for the primary, passed when
  the lower bound is at least 0.90; pre-named fallback if the runner refuses the cluster bootstrap at 24 clusters: t
  interval on the 24 brief means; per-field and per-class agreement reported with brief-cluster bootstrap intervals,
  descriptively.
- **Methods**: cluster_bootstrap_ci. **Fallback**: cluster_mean_t.
- **Support predicate**: check passes when the brief-cluster 95% CI lower bound of explicit-field agreement >= 0.90
  and every field agreement >= 0.90.
- **Stopping rule**: Fixed n; no interim looks.
- **Exclusion rules**: Only pre-declared technical failures (crash with recorded exit code, timeout) are excluded;
  every exclusion is counted and listed in attempts.jsonl; no exclusion based on a metric value.

Cited from the entry (not restated): design, units, seeds and pinning, falsifier, Back-to-the-paper fields.

## Project Structure

```text
scripts/experiments/e42/analysis.py     registered analysis (new); DEVIATIONS: path, manifest pin, class tags
scripts/experiments/README.md           E42 row
tests/r6/e42/test_e42.py                research.r6_e42 (new)
tests/r6/experiments.cmake, tests/r6/end_user_paths/honesty-reasons.json, tools/repo_check/checks/no_python_tooling.cpp
```

## Design

1. Set check: sha256 of each LF-normalised `main-NN.json` against manifest `files`; any difference ->
   `not_estimable` naming the files, no studio call. BRIEFS = all 24 (the dry run bounds it).
2. `plan(text, name)`: write `{"schema": "mg.composer.brief/1", "prompt": text}` to out_dir/cells/<name>/brief.json;
   `ctx.studio(... ["song", "create", "--brief", F, "--until", "generate", "--seed", "20261203", "--input", SONG,
   "--plan-out", P, "--overwrite"] (+ "--project", "--provider" for mock))`; timeout/crash (None, or no envelope) ->
   `ctx.exclude`; other non-zero -> parse failure; else `validity.plan_fields(P text, result.genre.used)` and the
   `fallback_announced` flag.
3. Probe "A song." -> defaults (failure -> `not_estimable`). Per brief: original, then each paraphrase;
   `validity.compare(orig, para, targets, text, defaults, announced)` -> per field verdict and target check; agree =
   all five explicit fields `same`; parse failure -> agree False and every field disagree.
4. Rates: clusters = per brief list of 0/1; `stats.cluster_bootstrap_ci(clusters, mean, 10000, 20261203)` for the
   primary, each field, each class (pairs carrying the class), silent defaults (stated field-pairs) and parse failures.
5. Verdict (FR-006) on lower/upper bounds and the five field point rates.
6. Mock check: `ctx.workspace_import(SONG -> out_dir/mock-project)`, `consent record --scope mock --i-agree`, `budget
   set --max-requests 6`, then main-01 original and paraphrase 1 with `--provider mock:<script>` whose reply is the
   offline plan text; rows `label: mock`, `is_model_result: false`, `provider_is_mock` from the result.
7. Primary: estimate, interval, lower_bound, threshold 0.90, n_units (pairs observed), n_clusters, fields, mde
   "not_applicable: check against a frozen threshold (precision only)".

## Known issues

- Path: `--until generate --plan-out` instead of the entry's `--until plan` (no field values printed at plan); same as
  MG-716 (method note).
- The entry's manifest hash is pinned by the MG-713 manifest (method note).
- Class tags: three Bhagat and Hovy tags in the set for six entry class names (method note).

## Complexity Tracking

None.
