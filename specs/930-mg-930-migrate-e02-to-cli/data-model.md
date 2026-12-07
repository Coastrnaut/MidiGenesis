# Data model: E02 migration (MG-930)

## steps.json (`mg.entry.steps/1`, written by the step list)

| field | type | rule |
|---|---|---|
| schema | string | `mg.entry.steps/1` |
| run_id | string | equals the recorded listing's run id, else refused `recorded.other_run` |
| entry | string | `E02` |
| context | object | `seeds` (runner seeds), `fallback_active` (bool), `dry_run` (bool) |
| units | array | per unit: stratum, unit, group, target (canonical token list or null), seeds, attrs (key tonic/mode or {}), plans (arm -> {status, file, sha256} from `mgl ablate`) |
| excluded | array | loader exclusions (id, reason, plan_file) as today |
| absent | array or null | missing recorded MG-286 sources (coverage rows) |
| calls | array | {call, unit, arm, seed or null, step} where step is one of `cards`, `compile`, `snapshot`, `form`, `adherence`, `metrics`, `swap`, `swap_adherence` |

## Recorded listing (MG-909)

One line per studio call: run id, call, seq, path, sha256, program, configuration, argv, exit. The analysis takes the
last attempt seq per call.

## Arm record (ablations.json `plans[]`)

stratum, unit, arm, status (`ablated`, `not_ablatable`, `uncompilable`, `excluded`), file, sha256. Transitions:
ablated -> uncompilable (compile refused) or excluded (compile crash or timeout).

## Realisation row (realisations.json)

stratum, unit, arm, seed, status (`scored`, `refused`, `excluded`), boundaries, labels, count_ok, order_ok, score,
realised_key, key_met, tempo_pass, metre_pass, sections_pass (keys present exactly when the old script set them).

## Per-arm values (internal)

score (seed mean or null), key (seed mean or null), metrics (numeric registry values), sections (declared count).

## Constants description (`mg.entry.describe/1`)

entry, constants (name -> value, overridable flag), methods (R6-127 ids), deviations (method notes).

## Run files written by `entry analyze`

ablations.json, realisations.json, the C13 raw table, pairs.json, offtarget.json, redteam.json, result.json (the
result is also printed in the envelope); with test overrides, `overrides` in result.json and an `overrides` block in manifest.json.
