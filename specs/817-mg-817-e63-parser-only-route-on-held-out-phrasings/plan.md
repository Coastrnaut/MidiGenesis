# Implementation Plan: E63 parser-only route on held-out phrasings

**Branch**: `feat/mg-800-824-paper-pipeline` | **Date**: 2026-12-06 | **Spec**: [spec.md](spec.md)

## Summary

Run E63 through the R6-002 runner (`python -I scripts/experiments/run_experiment.py E63 --bin-root
<main>/out/r6-evidence/<commit>`, outside ctest, after the MG-776 unseal): a new registered analysis
scripts/experiments/e63/analysis.py realises every prompt of three sets (committed held-out P031..P040, the 30 sealed
briefs of the verified holdout folder, the tuning prompts P001..P030) with `studio lab arm --arm P-text` (text only)
at seeds 20261203..20261205, reads each realisation once with `studio adherence` (the E57 helper `realised`), and
judges it against the attributes its own text states. The primary is the held-out minus tuning difference of
prompt-level means with a within-set percentile bootstrap lower bound against the margin -0.15. Pre-built before
MG-769 and MG-776: the test drives the analysis on a simulated studio CLI and dry-runs the real entry on a planted root
whose holdout folder is a synthetic stand-in (MG-776 layout, briefs and brief_targets.v1 sidecars), bounded to a few
prompts and one seed (never of record).

## Technical Context

**Language/Version**: Python 3 standard library, `python -I` (scripts/experiments only)
**Primary Dependencies**: run_experiment.py Context (`studio`, `exclude`, `check`, `fallback_active`); the E57
analysis (MG-812) loaded by file path for `realised`, `derangement`, `key_miss`, `NEUTRAL`; corpus.py (`key_met`,
`scale_set`, `PITCH_CLASS`, `holdout_verify`, `holdout_hash_ok`, `HOLDOUT_DIR`, `UNSEAL_RECORD`, sidecar and prompt
paths); stats.py (`RandomStream` or `random.Random`, `quantile7`, `mean`, `wilson`, `wilcoxon_signed_rank`,
`hodges_lehmann`, `holm`, `_phi_inv` via a public helper where present)
**Storage**: results/E-63/ (result.md, prompts.json, derangement.json)
**Testing**: `research.r6_e63` (tests/r6/e63/test_e63.py, registered in tests/r6/experiments.cmake)
**Target Platform**: Windows x64
**Project Type**: experiment analysis
**Performance Goals**: registered run 70 prompts x 3 seeds x 2 calls = 420 studio calls plus 60 for the seed-2026
check; the dry run is bounded to about 10 calls
**Constraints**: no src/ change; offline; no process/socket module in the analysis; the real holdout never read before
the verified unseal; sealed brief text never written to the analysis' own evidence files (the runner's
attempts.jsonl records call arguments, FR-008); no helper name shadows a stats.py function
**Scale/Scope**: about 250 lines of analysis, 250 lines of test

## Constitution Check

- Qt-free core: PASS (no product change). Offline, 0 USD, no provider: PASS (P-text is the parser-only stand-in, no
  model). Python only in scripts/experiments and tests: PASS (one new analysis file per entry, as every E-NN; E57
  helpers reused, not copied).
- No fabricated evidence: PASS (dry runs never of record; synthetic stand-in holdout only; run of record open until
  MG-769 and MG-776). Mocks never count as real models: PASS (no model arm).

## Registered analysis (copied from E63, frozen entry sha256 `85ea91ddefbab8fcf81196705743220b8a7e09a78036ec8bf4a79922ba54f0d9`)

- **Primary metric**: prompt-level text-stated attribute satisfaction of P-text on the 40 held-out prompts minus the
  rate on the 30 tuning prompts, margin -0.15.
- **Analysis plan**: one-sided non-inferiority at margin 0.15 (lower side), one-sided 95% percentile bootstrap lower
  bound (10,000, seed 20261203, prompts resampled within each set); raw p only (Holm once in R6-090, family C01-R3);
  secondaries two-sided unless stated, Holm within the entry. Fallback: bootstrap lower bound above -0.15.
- **Methods**: tost, percentile_bootstrap_ci, wilcoxon_signed_rank_exact, hodges_lehmann, wilson_ci, holm.

## Preregistration mismatches (stated, the frozen entry is not edited)

1. Held-out sidecar path: scripts/r6/corpus/holdout_attributes.json is now scripts/experiments/holdout_attributes.json
   (folder rename 2026-12-05).
2. The lower-side test is the percentile bootstrap of the two-set mean difference (stats.py has no two-sample bootstrap
   TOST); its one-sided p is (count of resampled differences <= -0.15 + 1) / (10,000 + 1). The fallback method of the
   entry is the same bootstrap, so the fallback changes only the method label.
3. Outcome uses the raw p (Holm once in the evidence pack).
4. The E57 equality check runs P-text at seed 2026 on the tuning prompts in addition to the three primary seeds.
5. Development note: the committed held-out and tuning sidecars state no tempo in the text (0/40 committed prompts) and
   metre in 2/30 tuning prompts; held-out tempo and metre coverage can come only from the sealed briefs.

6. The entry says the derangement is "committed before the run": the map is a fixed function of the committed seed
   20261203 and the held-out id order (P031..P040, then the sealed brief file names listed in the committed
   sealed.sha256), so it is fixed before the run; derangement.json records it with the result.

## Project Structure

```text
scripts/experiments/e63/analysis.py     registered analysis (new)
scripts/experiments/README.md           E63 row
tests/r6/e63/test_e63.py                research.r6_e63 (new)
tests/r6/experiments.cmake              test registration
tests/r6/end_user_paths/honesty-reasons.json   test program entry
tools/repo_check/checks/no_python_tooling.cpp  tests/r6/e63/ allow-list row
```

## Design

1. Sources: `prompt_sets(ctx, holdout)` returns three lists of units {set, source, id, text, attrs} and a problems map.
   Committed held-out: holdout.json + holdout_attributes.json, `holdout_hash_ok` required. Sealed: with holdout None,
   `corpus.holdout_verify(ctx.root)` must be `verified` (else the source is not_estimable, zero calls); briefs =
   sorted briefs/*.md minus the unseal record's excluded files; attrs from sidecars/<id>.targets.json converted by
   `brief_attrs` (key "D minor" -> key_tonic {value, pc, source}, mode; tempo_bpm -> tempo; metre; source `text` when
   stated_in_text). Tuning: tuning.json + prompt_attributes.json.
2. `text_attrs(attrs)` keeps only source `text`; `verdicts(real, attrs)` gives per attribute True/False/None (key
   tonic and mode as in the clarifications; tempo within 0.5 BPM; metre by equality); `value` = met / stated.
3. Per unit and seed: `lab arm --arm P-text --prompt TEXT --prompt-id ID --seed S --out tmp --overwrite`; crash or
   timeout -> excluded (ctx.exclude); refusal -> the seed scores 0 on every stated attribute (listed with its exit code); then E57 `realised(ctx, smf, neutral)`.
   Record manifest.grammar and `defaulted`; any `round1` -> not_estimable.
4. Primary: `noninferiority(held, tuning)` -> difference, two-sided 95% and one-sided lower bound (quantile7 at 0.05),
   p = (#diff_b <= -0.15 + 1)/(B + 1); bootstrap with `random.Random(20261203)`, held-out then tuning resampled each
   draw. MDE: normal-theory (z0.95 + z0.80) x sqrt(s1^2/n1 + s2^2/n2) with observed prompt SDs (stated as the true
   difference above -0.15 needed for power 0.8).
5. Secondaries: derangement over the held-out ids (E57 Sattolo, seed 20261203) written to derangement.json; matched
   minus deranged per prompt, Wilcoxon p_greater, HL with bootstrap interval; Holm over three members (the derangement
   p and the committed-vs-tuning and sealed-vs-tuning two-sided bootstrap p, 2 x min of the two tail shares, capped at
   1; an uncomputable member enters with p = 1); Wilson per attribute (prompt met when >= 2
   of 3 seeds, or majority of its remaining seeds); key misses via E57 `key_miss`; tempo misses `announced_default`
   when `tempo` is in the arm's defaulted list; per-source rates; E57 check.
6. Write prompts.json (sealed units by id only, no text) and derangement.json; return the result dict.
