# Contract: x8-results.json

Top-level keys (all required):
- `schema`: "midigenesis.paper.x8.v1"
- `manifest`: {binaries: {name: sha256}, scripts: {name: sha256}, inputs: {path: sha256}, plan_commit, first_command_utc,
  last_command_utc, commands, nonzero_exit_commands, presets, plan_commit_time, usd: 0, provider_calls: 0,
  provider_note}
- `m1_acceptance`: per arm {plans, validate_ok, compile_ok, rejected: [ids]} and totals
- `m2_determinism`: per arm {pairs, identical_bytes, identical_events}
- `m3_roundtrip`: per arm {realised, rt_ok, identical_events, median_preserved_fraction, min_preserved_fraction,
  events_added_total, events_lost_total, overlap_warnings_total, overlap_notes_dropped_total, non_identical_ids}
- `m4_census`: per arm {identical, drift, not_comparable}, `py_v2_selfcheck` {checked, matched}, `drift_rows`
- `m5_adherence`: {stated_attributes, proxies, not_estimable: [{arm, measure, reason}], per_arm, pairs: [PairTable],
  proxy_key_misses_seed2026}
- `m6_constructs`: {constructs: {construct: {arm: {plans_using, plans, share}}}, sizes}
- `inputs_coverage`, `recorded_llm_cell_keys_unique`: input counts and the duplicate-key check
- `notes`: list of plain-language caveats

`x8-results.md` reports the same numbers; every count in it is generated from the JSON.
