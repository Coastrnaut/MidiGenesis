# Contract: x8-results.json

Top-level keys (all required):
- `schema`: "midigenesis.paper.x8.v1"
- `manifest`: {binaries: {name: sha256}, scripts: {name: sha256}, inputs: {path: sha256}, plan_commit, first_command_utc,
  commands, failed_commands, usd: 0, provider_calls: 0}
- `m1_acceptance`: per arm {plans, validate_ok, compile_ok, rejected: [ids]} and totals
- `m2_determinism`: per arm {pairs, identical_bytes, identical_events}
- `m3_roundtrip`: per arm {realised, rt_ok, identical, median_preserved, min_preserved, overlap_warnings_total}
- `m4_census`: per arm {identical, drift, not_comparable}, `py_v2_selfcheck` {checked, matched}, `drift_rows`
- `m5_adherence`: {attributes, proxies, not_estimable: [{arm, reason}], per_arm_rates, pairs: [PairTable]}
- `m6_constructs`: {construct: {arm: {plans_using, plans, share}}}
- `notes`: list of plain-language caveats

`x8-results.md` reports the same numbers; every count in it is generated from the JSON.
