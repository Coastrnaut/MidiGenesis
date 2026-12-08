# Data model: E63 and E57 migration (MG-936)

## steps.json (`mg.entry.steps/1`)

| field | E63 | E57 |
|---|---|---|
| context | seeds, fallback_active, mode, problem, e57_check_enabled | mode, problem, primary_seed |
| units | {set, source, id, attrs (text-stated)} in old order; sealed by id only | cells {id, arm, provider, label, prompt, seed, grade, status, reason, plan_file}; stand-in units {prompt, seed} |
| calls | {call, unit, seed, step arm, adherence, check_arm, check_adherence; status; exit} | {call, unit, arm, seed, step snapshot, adherence, arm, reproduce, random_snapshot, random_adherence; status; attempt} |

## Recorded keys read

- adherence: `realised_key.key`, `score_vs_plan.tempo.actual`, `score_vs_plan.metre.actual`
- lab arm: `manifest.grammar`, `defaulted`, `constraint_set.key`, `constraint_set.genre`

## Run files

- E63: prompts.json (rows without text), derangement.json {seed, order, map}, result.json.
- E57: realisations.json, comparisons.json, controls.json {shuffled {derangement, arms}, random}, x8.json, result.json.

## Outcome transitions

- E63: problem -> not_estimable (no file); round1 grammar -> not_estimable; < 2 values in a set -> not_estimable; p <
  0.05 and lower bound > -0.15 -> support; upper bound < -0.15 -> contrary; else null.
- E57: sources absent -> not_estimable (no file); crash or no accepted claude-direct-mgl plan at seed 2026 ->
  not_estimable; P-hint parsed key differs -> contrary; else support.

## Constants

- E63: SEEDS, CHECK_SEED 2026, MARGIN -0.15, RESAMPLES 10000, BOOT_SEED 20261203, MAX_PROMPTS null, E57_CHECK true,
  ATTRS, E57_RESULT, E57_STATEMENT, RAW_TABLE_NOT_REPRESENTABLE, DEVIATIONS; overridable MAX_PROMPTS, SEEDS, RESAMPLES,
  E57_CHECK.
- E57: PRIMARY_SEED 2026, STAND_INS, RANDOM_SEEDS (2026, 7), RANDOM_PLANS 30, MAX_ATTEMPTS 10, DERANGEMENT_SEED
  20261203, GRAMMAR, NEUTRAL, TONICS, X8, CAUSE, DEVIATIONS; overridable RANDOM_PLANS.
