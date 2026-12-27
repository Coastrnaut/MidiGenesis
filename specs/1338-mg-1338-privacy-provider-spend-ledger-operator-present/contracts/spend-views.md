# Contract: operator spend views (MG-1338)

## `studio budget show [--session LABEL] --json` (changed, additive)

Each session object gains `diagnostics` (see data-model). Exit codes unchanged ({0,1,2,3,4,5,7,9} as declared at
src/cli/studio/studio_provider.cpp:905). Text output: one line per diagnostic, "duplicate role budgets in session
'<label>': <role>, <role> (same role after case and spaces)".

## `real_validation spend-total [--key-ring-ledger FILE] [--out FILE]` (changed, additive)

`mg.real.spend_total/1` keeps every existing field; adds `shares.<share>.held[]`, `shares.<share>.unreadable_lines` (line numbers),
`key_ring.reserved_by_key[]`, `key_ring.held_attributed_micros`, `key_ring.unattributed_micros`,
`key_ring.overattributed_micros`, `key_ring.open_carryovers[]`. Exit codes unchanged (0, 2 usage, 3 error). Text lines
added: `share <name> held: <id> <utc> <usd> <role> <resolution>` per held reservation, and `key ring held: attributed
<usd>, unattributed <usd>`. Next steps named per resolution: `journal_settled` → "book with spend-total --reconcile-spend
<id>"; `awaiting_result` → "check the provider's usage for this request; it is never resent"; `journal_missing` →
"the share's journal has no line for this request". It never writes the spend file, the journal or the ring ledger.

## `factory song-cost --run DIR [--picks] [--json]` (new, split)

Read-only; exit 0 on a readable run, 2 usage, 3 `factory.run`, `factory.accepted_cost_mixed` or a picks error (MG-1376's
codes passed through). Text: one line per song, then run lines "per attempted song: <cost> over <n>", "per accepted
song: <cost> over <n>" (or "undefined: no accepted songs"), latency lines and one line per route.

## Ledger test names

`backlog.cap_0052.ac01_show_cost_accepted_output`, `backlog.cap_0052.ac02_show_cost_valid_output` (split),
`backlog.cap_0052.ac03_show_duplicate_role_budget_configura`, `backlog.cap_0052.ac04_show_share_ring_reservation_separate`,
`backlog.cap_0052.ac05_show_cost_accepted_output`.
