# Contract: `mg_evidence entry` for E42 and E47 (MG-941)

Command shape, envelope, exits and refusal codes as the shared M1 contract and the MG-940 contract
(specs/940-mg-940-migrate-e51-e48-e49-to-cli/contracts/entries-e51-e48-e49.md): `entry describe --entry E42|E47`,
`entry analyze --entry Exx --run DIR [--test-overrides FILE]`; exits 0, 2, 3, 5 (including `entry.validation.missing_key`),
7 (`recorded.*`, `entry.refused.overrides_registered`). `entry step --entry E42 --step pair-fields --run DIR` writes
`<run>/pair-fields.json` (pair rows with fields and statuses, no rate, no result) for the class I comparison only.

## Run files written (byte-identical to the old scripts)

| entry | files |
|---|---|
| E42 | result.json, pairs.json, agreement.json |
| E47 | result.json, raw.json (mg.multiverse.raw/1) |

## steps.json additions

- E42: `probe` {call, plan, plan_sha256}, `pairs` [{id, brief, original_call, original_plan, call, plan, plan_sha256}],
  `mock` {status, rows: [{id, setup_calls, reply_call, mock_call, plan, plan_sha256}]}.
- E47: `context.fallback_active`, `seed`, `songs` [{song, call}].

## Keys read from studio output (condition 9; condition 10 class from the emitter)

| entry | call | keys | class |
|---|---|---|---|
| both | `--help` | `result.commands[].id` | R |
| E42 | `song create` | exit code, written plan file | R |
| E42 | `song create` | `result.genre.used`, `result.genre.fallback_announced` | R (src/cli/studio_song.cpp:526, schema 719) |
| E42 | `song create` (mock) | `result.provider.is_mock` | O (src/cli/studio_song.cpp:363 mock and replay only; default False) |
| E47 | `critique counterfactual` | `ok`, `error.code` | `error.code` O (default `exit N`) |
| E47 | `critique counterfactual` | `result.mapping_sha256`, `result.pairs` | R (src/cli/studio_critique_counterfactual.cpp:82) |
| E47 | `critique counterfactual` | `pairs[].status`, `.class`, `.size`, `.reason`, `.arms.<arm>.status`, `.mentioned`, `.baseline`, `.persisted`, `.points_away` | `status`, `class`, `size` R; `reason` O (unscored only; default `unknown`); `arms` and arm keys to be cited at the merge-base (old default `{}` for `arms`) |

## Describe output

- E42 `constants`: THRESHOLD 0.90, RESAMPLES 10000 (overridable), BRIEFS main-01..24, SEED "20261203", SONG, SET_DIR,
  EXPLICIT (5), FIELDS (7), DEVIATIONS (3, verbatim); `methods`: cluster_bootstrap_ci.
- E47 `constants`: SONGS main-01..24 (overridable), SONG_DIR, CLASSES (6), SIZES [2, 8], ARMS (6), PRIMARY
  critic@0.15, RESAMPLES 10000 (overridable), BOOT_SEED 20261203, ALPHA 0.05, RT_C05_1_BAR 0.25, BH_Q 0.05,
  MAPPING_PIN, DEVIATIONS (1, verbatim); `methods`: wilcoxon_signed_rank_exact, sign_test, hodges_lehmann,
  percentile_bootstrap, wilson, binomial_exact.
