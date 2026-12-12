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
