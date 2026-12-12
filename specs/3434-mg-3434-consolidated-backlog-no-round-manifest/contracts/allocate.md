# Contract: mg_ledger allocate after MG-3434

- `allocate [--count N]`: dry run, unchanged.
- `allocate --apply --name T --slug S --deps LIST --scope T --acceptance T --note T [--phase T]`: appends the plan
  entry to the backlog plan (or the MG_PLAN_PATH plan), appends the pending record to the ledger and raises
  `backlog.count` by one (creating the block with first_id = the new id when absent). Writes no other file. Output:
  `allocated <id> (<slug>): plan entry in <plan>, pending record in <ledger>; backlog count <n>`.
- `allocate --from-tsv FILE [--apply]`: same per row; `backlog.count` raised by the row count; output lines
  `<key>\t<id>` then `allocated <k> entries <first>..<last>: ...; backlog count <n>`.
- `--manifest` is removed: exit 2 (usage error).
- Refusals (exit 1, nothing written): bad rows, malformed backlog block, new validator violations, a plan another run
  changed since this run read it ("stale plan"; that run's bytes are kept).
- A `--from-tsv` file that cannot be read or is not valid UTF-8: exit 2, nothing written, the line named.
- Writing commands (allocate, amend-acceptance, note with `--apply`; record, set, wording, repath, current, real, extend,
  amend-round6) take one lock per ledger file. While another run holds it: one line on stderr, then a wait of up to
  10 minutes, then exit 1 with nothing written. A lock the system cannot create: exit 1 at once, nothing written.
- A ledger or plan another program changes while the replace is being tried again: exit 1 ("stale ledger" or "stale
  plan"), that program's bytes kept.
- "plan ids without a ledger record: <ids>; ..." with the repair (validate again; restore the records from a commit that has
  them; delete the entries only when none has): reported by validate and by every form of allocate, after taking the lock
  and reading both files again (exit 1, nothing written).
- `MG_LEDGER_NOW` set and used: one warning line on stderr.
