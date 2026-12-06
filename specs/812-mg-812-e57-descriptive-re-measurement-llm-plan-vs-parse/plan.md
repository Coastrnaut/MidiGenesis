# Implementation Plan: E57 descriptive re-measurement, LLM plan vs parser-only route

**Branch**: `feat/mg-783-812-experiment-prebuild2` | **Date**: 2026-12-06 | **Spec**: [spec.md](spec.md)

## Summary

Run E57 through the R6-002 runner (`python -I scripts/experiments/run_experiment.py E57 --bin-root
<main>/out/r6-evidence/<commit>`, outside ctest): a new registered analysis scripts/experiments/e57/analysis.py reads
the MG-286 LLM cells through the R6-220 loader, realises each accepted plan with its cell seed (`studio snapshot`),
runs the stand-ins P-text, P-hint and A0-A3 (`studio lab arm`) at every (prompt, seed) with an LLM cell, reads the
realised key, tempo and metre of every realisation once with `studio adherence`, and judges them against any
prompt's sidecar attributes in Python (R6-007 tolerances; key by corpus.key_met from MG-811). It writes the primary
(claude-direct-mgl and P-hint realised-key satisfaction at seed 2026, Wilson 95%, b and c), every arm-vs-stand-in
comparison per provider and seed (ITT and per protocol), the shuffled-brief and random valid-plan controls, the key
miss classes, stand-in genre, and the X8 rows; the decisive check is P-hint's parsed key equal to P-text's. Pre-built
before MG-769: the test drives the analysis on a simulated studio CLI over a synthetic corpus and dry-runs the real
entry on one prompt with a reduced random baseline (never of record).

## Technical Context

**Language/Version**: Python 3 standard library, `python -I` (scripts/experiments only)
**Primary Dependencies**: run_experiment.py Context; corpus.py (loader, sidecar, `key_met` from MG-811); stats.py
`wilson`; studio `snapshot`, `reproduce` (R6-009), `adherence` (R6-007), `lab arm` (R6-011); the R6-166 grammar export
docs/mgl/grammar/mgl-1.grammar.json; prompts docs/lab/engineering/protocol/prompts/tuning.json (text and hints)
**Storage**: results/E-57/ (result.md, realisations.json, comparisons.json, controls.json, x8.json, deviations.md)
**Testing**: `research.r6_e57` (tests/r6/e57/test_e57.py, registered in tests/r6/experiments.cmake)
**Target Platform**: Windows x64
**Project Type**: experiment analysis
**Performance Goals**: registered run about 230 LLM realisations, about 6 x 90 stand-in runs and 60 random plans, each
with one adherence call; the dry run uses one prompt and 2 random plans per seed
**Constraints**: no src/ change; offline; no process/socket module in the analysis; recorded sources never synthesised
**Scale/Scope**: about 250 lines of analysis, 250 lines of test

## Constitution Check

- Qt-free core: PASS (no product change). Offline, 0 USD, no provider: PASS. Python only in scripts/experiments and
  tests, reusing corpus.py helpers: PASS.
- No fabricated evidence: PASS (dry runs never of record; run of record open until MG-769; method notes for the loader
  path, reproduce vs snapshot, scoring outside the call and the sampler).

## Registered analysis (copied unchanged from E57, frozen entry sha256 `c75912caa8b034fe5da8d568b44cd2d93767028ceb5bef944867209751f74a0d`)

- **Primary metric**: Prompt-level realised-key satisfaction of claude-direct-mgl and of P-hint at seed 2026,
  intention-to-treat (a cell without an accepted plan counts as not satisfied), with the discordant counts b and c
  beside the X8 counts.
- **Secondary metrics**: Per-protocol version; claude-tools vs P-hint; local-llm and local-llm-tools vs P-hint (ITT
  and per-protocol, Qwen paired only with Qwen-seed stand-ins); each LLM arm vs P-text and vs the current-build A0-A3;
  seed 7; shuffled-brief: matched minus deranged adherence per plan; random valid-plan baseline: chance-level
  satisfaction per attribute; key misses classified (hyphenated accidentals, bare tonics, mode); genre for the
  stand-ins only.
- **Analysis plan**: Descriptive: discordant-pair counts and proportions with Wilson 95% intervals; no hypothesis test,
  no family; ITT and per-protocol side by side; no comparison across providers.
- **Methods**: wilson_ci. **Fallback**: descriptive. **Support predicate**: none.
- **Stopping rule**: Fixed n; single pass; no new provider call. **Exclusion rules**: failed cells never excluded;
  only a plan whose sha256 differs from its cell is excluded and listed in attempts.jsonl.

Cited from the entry (not restated): design, X8 counts, seeds and pinning, falsifier, Back-to-the-paper fields.

## Project Structure

```text
scripts/experiments/e57/analysis.py     registered analysis (new); DEVIATIONS: loader path, reproduce/snapshot,
                                        scoring outside the call, grammar sampler, evidence-build prompt grammar
scripts/experiments/README.md           E57 row
tests/r6/e57/test_e57.py                research.r6_e57 (new)
tests/r6/experiments.cmake, tests/r6/end_user_paths/honesty-reasons.json, tools/repo_check/checks/no_python_tooling.cpp
```

## Design

1. Sources absent -> `not_estimable`, no studio call. Cells of LLM_ARMS; exclusions for `mgl_sha256_mismatch`.
2. `realised(ctx, smf, plan)`: `adherence --plan plan --score smf` -> {key: realised_key.key, tempo: float of
   score_vs_plan.tempo.actual, metre: score_vs_plan.metre.actual}; neutral plan for stand-ins and random plans written
   once (`MGL 1 / TEMPO 120 / METER 4/4 / SECTION A 8 BARS`).
3. `judge(real, attrs)` -> {tempo: |t - stated| <= 0.5, metre: equal, key: corpus.key_met} for stated fields, None
   otherwise; `share` = met / stated.
4. LLM rows: snapshot with the cell seed; crash/timeout -> excluded; refusal -> refused (not satisfied).
5. Stand-ins at the (prompt, seed) set of the LLM cells: `lab arm --arm X --prompt TEXT --prompt-id P --seed S --out
   F.mid [--tempo-hint T --genre-hint G]` (P-text no hints; P-hint, A0-A3 both); parsed {key: constraint_set.key,
   genre: constraint_set.genre}; realised fields as in 2; genre verdict for stand-ins (parsed genre equals the stated
   genre, case-insensitive).
6. Comparisons per provider, LLM arm, seed and stand-in: ITT over the prompts that have a stand-in at that seed (LLM
   missing or not accepted = not met), PP over prompts with an accepted plan; counts, Wilson (stats.wilson) on each
   rate and on b/n, c/n.
7. Shuffled-brief: Sattolo single-cycle permutation of P001..P030 with random.Random(20261203); per accepted plan
   matched share minus share against the deranged prompt's attributes; per arm mean, positive/zero/negative.
8. Random baseline: per seed in (2026, 7) draw plans with random.Random(f"E57-random-{seed}") (tempo 40..200, KEY
   tonic_mode from 12 tonics x the sidecar's modes, METER n/4 or n/8, 1-4 SECTIONs of 2/4/8 bars, an example
   `harmony` sentence of the export with probability 1/2) until RANDOM_PLANS (30) compile under `reproduce --mgl F
   --seed S` (at most 10 attempts per kept plan); realise with snapshot; judge against every prompt; per attribute
   met/judged.
9. Key-miss classes for stand-in misses; X8 rows (FR-006, the parsed-key equality decisive); outcome per FR-007;
   primary {claude-direct-mgl, P-hint} rates and intervals, b, c, n, mde "not_applicable: descriptive reanalysis".

## Complexity Tracking

None.
