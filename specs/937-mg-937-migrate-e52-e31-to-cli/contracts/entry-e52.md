# Contract: `mg_evidence entry` for E52 (MG-937)

| command | arguments | exits |
|---|---|---|
| `entry describe --entry E52 [--json] [--test-overrides FILE]` | constants census | 0, 2, 7 |
| `entry step --entry E52 --step passages --run DIR --root DIR [--test-overrides FILE]` | frozen group-hash check (test split), then writes steps/passages.json or the mismatch problem | 0, 2, 3, 5, 7 |
| `entry analyze --entry E52 --run DIR [--root DIR] [--test-overrides FILE]` | writes per-passage.jsonl, result.json | 0, 2, 3, 5, 7 |

Studio calls (old plus declared): `--help`; (test split) `theory fixtures generate --split test --out WORK` (declared,
replaces the Python item builder); per product estimator in ESTIMATORS order `theory key --batch --inputs steps/key-inputs.json
--estimator kk|temperley|as --mode M --bass-weight W` (rows id, file, exit, key, tied, tied_keys, error; the `as` call
exits 2 with `key.unknown_option`) (declared, replaces the per-passage `theory key --input P --mode M
--profile X --bass-weight W` calls; call map in equivalence/e52.md). Reference estimates: theory_reference in the step
list, no studio call. Refusals: recorded.no_manifest, unlisted, other_run, missing, hash_mismatch;
entry.refused.overrides_registered, entry.refused.not_overridable.

Optional keys (strict-reader rule, condition 10): filled at implementation from the emitter source, one row per key read: key | emitter src file:line | omission condition | old default kept. Every key not listed here is required (missing = exit 5, technical-failure record naming key and file).

## Implementation revision (2026-12-07)

No `entry step` and no `--root`. Studio calls are the old ones in the old order: `--help`, then per passage and
estimator `theory key --input P --mode M --profile X --bass-weight W`; the step list stores the call numbers and the
reference estimates in steps.json (`help_call`, `bad_groups`, `passages[]{label, notes, src, calls, reference}`).
Overridable: SPLIT, LIMIT, PRIMARY_BARS, RESAMPLES, FOLLOW_BAR, BAR_P0 (test only); others
`entry.validation.override_fixed` (exit 5).

| key read | required/optional | emitter | omission condition | old default kept |
|---|---|---|---|---|
| `result.commands[].id` (help) | required | studio catalog | never | - |
| `result.key.key{tonic,mode}`, `result.key.tied` | required | src/analysis/key_estimate.cpp:154 | never on exit 0 | - |
| `result.key.tied_keys` | required when tied | src/analysis/key_estimate.cpp:154 | written with tied | - |
| `error.code` (exit 2) | optional | studio usage errors | absent on a crash | None (estimator not refused) |
