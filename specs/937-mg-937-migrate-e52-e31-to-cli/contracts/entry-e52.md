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
