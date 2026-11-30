# Data model: MG-137

## FrozenDigest (`.autonomy/baseline/round1-records.json`)
- `schema`: "midigenesis.baseline-digest", `version`: 1
- `snapshot`: full commit id 6de8bf2…; `count`: 136
- `records`: map ID → SHA-256 hex of canonical JSON
- Validation: exactly MG-001..MG-136, 64-hex values. Created once; never regenerated silently (`freeze` refuses to overwrite without `--force`).

## Reconciliation (`.autonomy/baseline/reconciliation.json`)
- `historical`: {count, by_state, unchanged: bool, differences: [...], evidence: {checked, missing, mismatched}}
- `blocked`: [{id, name, blocker, next_action}]
- `superseded_in_scope`: [{id, name, state}]
- `real_validation`: [{id, state, scope, note}] (pending/blocked only)
- `active`: {first, last, count, ids_contiguous}
- Deterministic: no timestamps; sorted keys.
