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

## Options added in implementation (converge T028)

- `--require-authorization yes|no` (default no): a mock run needs a record only when yes.
- `--consent granted|denied` (default granted; the authorization record is the owner's consent for the tool): denied
  stops a Claude run with `consent.denied` (exit 3) before any adapter; a local run is unaffected and never falls back
  to the cloud. Any other value is a usage error (exit 2).
- `fullsong --mock-script ok|local_fail` (test seam, T030; `--mock yes` only, otherwise exit 2; any other value exit 2): a mock
  fullsong builds its chains over the scripted adapters, never a transport; `local_fail` makes every local request fail
  (http.500) so the test can show that no Claude chain is built and nothing reaches a cloud adapter (FR-010, SC-005).
