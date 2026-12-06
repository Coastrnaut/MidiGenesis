# Implementation Plan: E56 descriptive re-analysis of the MG-286 recorded arms

**Branch**: `feat/mg-783-812-experiment-prebuild2` | **Date**: 2026-12-06 | **Spec**: [spec.md](spec.md)

## Summary

Run E56 through the R6-002 runner (`python -I scripts/experiments/run_experiment.py E56 --bin-root
<main>/out/r6-evidence/<commit>`, outside ctest): a new registered analysis scripts/experiments/e56/analysis.py reads
the MG-286 cells through the R6-220 loader (corpus.py), realises each accepted plan with its cell seed (`studio
snapshot`), scores it with `studio adherence` against a brief_targets file built from the R6-220 attribute sidecar,
re-derives A4 with `studio lab critique-loop --mode a1`, and writes the prompt-level ITT and per-protocol rates, the
within-provider pairings (Hodges-Lehmann shift, percentile bootstrap 95%), the integrity census and the X8 agreement.
Two small shared helpers go into corpus.py (the sidecar owner), so E57 reuses them: `brief_targets(attrs)` and
`key_met(realised, attrs)`. Pre-built before MG-769: the test drives the analysis on a simulated studio CLI over a
synthetic 30-prompt corpus and dry-runs the real entry on a planted root with the slot binaries (never of record).

## Technical Context

**Language/Version**: Python 3 standard library, `python -I` (scripts/experiments only)
**Primary Dependencies**: run_experiment.py Context (`ctx.studio`, `ctx.exclude`, `ctx.check`); corpus.py (loader,
`prompt_attributes` sidecar, new `brief_targets`, `key_met`); stats.py `hodges_lehmann`, `mean`; studio `snapshot`,
`adherence` (R6-007), `lab critique-loop` (R6-011)
**Storage**: results/E-56/ (result.md, cells.json, arms.json, x8.json, deviations.md, manifest, attempts.jsonl)
**Testing**: `research.r6_e56` (tests/r6/e56/test_e56.py, registered in tests/r6/experiments.cmake)
**Target Platform**: Windows x64
**Project Type**: experiment analysis
**Performance Goals**: registered run about 270 cells x (snapshot + adherence) plus about 60 A4 refinements; the dry
run uses two cells and finishes in well under a minute
**Constraints**: no src/ change; offline; no process/socket module in the analysis; recorded sources never synthesised
**Scale/Scope**: about 200 lines of analysis, 30 lines of corpus.py helpers, 220 lines of test

## Constitution Check

- Qt-free core: PASS (no product change). Offline, 0 USD, no provider: PASS. Python only in scripts/experiments and
  tests, brief and in existing files where possible (helpers added to corpus.py): PASS.
- No fabricated evidence: PASS (dry runs never of record; run of record open until MG-769; recorded model ids and dates
  are labels; method notes for the loader path, reproduce vs snapshot and the A4 mode name).

## Registered analysis (copied unchanged from E56, frozen entry sha256 `b15a0d986f2479b4681a268d8272d3c0137b8934ad95110760df81fd4fd54680`)

- **Primary metric**: Prompt-level R6-007 adherence pass rate per arm and the paired difference claude-tools minus
  claude-direct-mgl, intention-to-treat (a cell without an accepted plan scores 0), with the per-protocol version
  beside it.
- **Secondary metrics**: Accepted-plan rate per arm; A4 vs claude-direct-mgl on score-level fields; local-llm-tools vs
  local-llm (ITT and per-protocol); integrity census (mgl_sha256 matches); Claude and Qwen descriptive tables, never
  compared.
- **Analysis plan**: Descriptive: paired prompt-level differences with Hodges-Lehmann shift and percentile bootstrap
  95% CI (10,000, seed 20261203, prompts resampled); no hypothesis test, no family; agreement with the X8 counts stated.
- **Methods**: hodges_lehmann, percentile_bootstrap_ci. **Fallback**: descriptive. **Support predicate**: none.
- **Stopping rule**: Fixed n (the stored cells); single pass; no new calls.
- **Exclusion rules**: Failed cells never excluded (ITT scores them 0); only a plan whose sha256 differs from its cell
  is excluded and listed in attempts.jsonl; no exclusion based on a metric value.

Cited from the entry (not restated): design, X8 counts, units and limits, seeds and pinning, falsifier, Back-to-the-paper fields.

## Project Structure

```text
scripts/experiments/e56/analysis.py     registered analysis (new); DEVIATIONS: loader path, reproduce/snapshot, A4 mode
scripts/experiments/corpus.py           + brief_targets(attrs), key_met(realised, attrs) (shared with E57)
scripts/experiments/README.md           E56 row
tests/r6/e56/test_e56.py                research.r6_e56 (new)
tests/r6/experiments.cmake, tests/r6/end_user_paths/honesty-reasons.json, tools/repo_check/checks/no_python_tooling.cpp
```

## Design

1. Sources absent (`corpus.missing_local_sources`) -> `not_estimable`, no studio call. Cells: loader records of kind
   cell with arm in LLM_ARMS or A4; attributes from `corpus.prompt_attributes` sidecar (scripts/experiments/prompt_attributes.json).
2. Excluded: LLM cells with reason `mgl_sha256_mismatch` (`ctx.exclude`, listed). Accepted: grade bindable.
3. Per accepted cell: `snapshot --input PLAN --seed S --out F.mid --overwrite`; crash/timeout -> exclusion (census
   incomplete); other non-zero -> status refused, pass 0. Then `adherence --plan PLAN --brief B --score F.mid` (B
   written once per prompt from `corpus.brief_targets`); verdicts: tempo/metre from `plan_vs_brief.<f>.pass`, key from
   `corpus.key_met(result.realised_key.key, attrs)`; declared (X8) from `plan_vs_brief` stated fields.
4. Rates per arm: prompt value = mean of its cells (ITT: non-accepted cells 0; PP: accepted, realised or refused,
   cells only); arm rate = mean over prompts present. Pairings (claude-tools vs claude-direct-mgl; local-llm-tools vs
   local-llm): per-prompt differences on prompts present in both arms, `stats.hodges_lehmann` (percentile bootstrap,
   10,000, seed 20261203), mean difference beside it.
5. A4: each A4 cell whose `shares_plan_with` names an accepted direct cell -> `lab critique-loop --song PLAN
   --compile-seed S --seed S --mode a1`; rows initial, final, improvement, accepted; prompt-level final minus initial
   with HL interval; others listed `not_refinable`.
6. Census per arm: matching, differing, no plan. X8 rows (FR-006) compared; outcome per FR-007; primary estimate = the
   ITT mean difference claude-tools minus claude-direct-mgl with the HL interval; mde "not_applicable: descriptive
   reanalysis (no test, no p)".

## Complexity Tracking

None.
