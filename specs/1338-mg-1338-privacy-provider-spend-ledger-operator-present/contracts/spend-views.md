# Contract: operator spend views (MG-1338)

## `studio budget show [--session LABEL] --json` (changed, additive)

Each session object gains `diagnostics` (see data-model). Exit codes unchanged ({0,1,2,3,4,5,7,9} as declared at
src/cli/studio/studio_provider.cpp:905). Each diagnostic has a
`message`: "The budgets of <"role", "role"> differ only in upper and lower case or in spaces around the name, so session "<label>" holds
<2> limits for one role. Nothing was changed." A role that looks like a key reads "(not shown)".

## `real_validation spend-total [--key-ring-ledger FILE] [--out FILE]` (changed, additive)

`mg.real.spend_total/1` keeps every existing field; adds `shares.<share>.held[]`, `shares.<share>.unreadable_lines` (line numbers),
`key_ring.reserved_by_key[]`, `key_ring.held_attributed_micros`, `key_ring.unattributed_micros`,
`key_ring.overattributed_micros`, `key_ring.open_carryovers[]`. Exit codes unchanged (0, 2 usage, 3 error). Text lines
added: `share <name> held: <id>, <utc>, <usd>, role <role>, <resolution>: <next step>` per held reservation (without the role when there is
none); `share <name>: line(s) <n> of the spend file can't be read`; and `key ring held: <usd> belongs to the requests listed above, <usd>
to none of them` with `, <usd> more is listed above than the key ring holds` when that is so. The key ring line is left out when nothing
is held. Next steps: `journal_settled` → "the budget journal has its result; to book the higher of the two amounts: spend-total --spend-file
<the spend file of this share> --reconcile-spend "<id>"", or "the budget journal has its result and needs no correction; the amount stays
booked here"; `awaiting_result` → "no result was recorded; look for this request in the provider's usage. It is never sent again";
`journal_missing` → "the budget journal can't be read or doesn't name this request; look for it in the provider's usage". It never writes the spend file, the journal or the ring ledger.

## `factory song-cost --run DIR [--picks] [--json]` (new, split)

Read-only; exit 0 on a readable run, 2 usage, 3 `factory.run`, `factory.accepted_cost_mixed` or a picks error (MG-1376's
codes passed through). Text: one line per song, then run lines "per attempted song: <cost> over <n>", "per accepted
song: <cost> over <n>" (or "undefined: no accepted songs"), latency lines and one line per route.

## Ledger test names

`backlog.cap_0052.ac01_show_cost_accepted_output`, `backlog.cap_0052.ac02_show_cost_valid_output` (split),
`backlog.cap_0052.ac03_show_duplicate_role_budget_configura`, `backlog.cap_0052.ac04_show_share_ring_reservation_separate`,
`backlog.cap_0052.ac05_show_cost_accepted_output`.
