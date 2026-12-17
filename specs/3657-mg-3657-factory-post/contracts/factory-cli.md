# Contract: `midigenesis factory post|event|check` (MG-3657)

```
midigenesis factory post REPLY.txt --dialect funk|industrial --song DIR [--number NNN]
        [--kind first|join|repair|hand|rebuild] [--parent-attempt N] [--author AUTHOR] [--reason TEXT]
        [--catalogue FILE_OR_DIR]... [--parent PARENT.mgchart --binding BINDING.json [--coverage RECEIPT.json]]
        [--owner-order REF] [--pin NAME=FILE]... [--credit TEXT] [--json]
midigenesis factory event DIR --kind join|repair|hand|rebuild|override|render|deliver --attempt N --author AUTHOR
        --reason TEXT [--rule CODE] [--owner-order REF] [--from-version V --to-version V] [--file PATH]... [--json]
midigenesis factory check DIR [--json]
```

- `post` prints `mg.factory.post/1` (with `--json`; else one line `factory post NNN attempt N ready|held [codes]`).
  Exit 0 ready, 5 held, 2 usage (`factory.usage`), 3 input/output (`factory.io`, `factory.attempt_exists`).
- `event` appends one line and prints it; an override needs `--rule`, author and reason. `--file PATH` (relative to the
  song folder) records before = the file's last recorded hash ("" when new) and after = its current sha256 on disk.
  Exit 0, 2, 3, 5 (`factory.record_mismatch` when the folder is already inconsistent).
- `check` prints `{schema: "mg.factory.check/1", state, attempt, reasons, overrides, problems}`; exit 0 clean, 5
  `factory.record_mismatch` / `factory.event_chain_broken`.
- Default author of `post`: `tool:midigenesis@VERSION`; default kind `first` for attempt 1, else required.
- `--credit TEXT` is the MIDI's credit text (default `MG Chart`, as midi-export), not a credit label: the post record
  always says `credit: none` (FR-016).
- Every path passes the holdout guard (`factory.holdout_path`, exit 3).
- A `repair` or `hand` post without `--owner-order` is held `factory.repair.no_owner_order` (FR-015); a `repair` event needs
  `--owner-order`, a `rebuild` event needs `--from-version` and `--to-version` (`factory.usage` otherwise).
