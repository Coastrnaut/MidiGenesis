# Contract: real_validation options (this feature)

Common names (every command): out, work, share, mock, preflight, key-ring-ledger, authorization, require-authorization,
cap, spend-file; `dry-run` on fullsong, bench, aisong, production.
Per-command names: the names each command reads today (listed in the tool's option table, one row per command; the
table is the single source and the unit test compares it with every `a.get`/`a.num`/`a.dbl` name in the command).

Exit codes: 2 `real.unknown_option` / `real.duplicate_option` (stderr names the option); 3 `auth.*`, `consent.denied`,
`real.dry_run_send`; dry run 0 accepted / 3 refused.

New options: `--authorization FILE`, `--require-authorization yes|no` (mock tests only meaningful).
New record fields: `authorization` {id, sha256, verdict, code, field} and `transport_spy` {chain_builds, adapter_sends,
transport_attempts, host_lookups, network_objects} in `result.json` and `dry-run.json`.
`fullsong --dry-run yes`: `mg.real.dry_run/1` with `cells` = provider windows (`worst_usd` each) and `run_worst_usd`.
