# CLI contract: MG-2084

## `mg_evidence run-all ... [--status-records FILE]`

- New option `--status-records FILE`: the status records document (default: the results registry under `--root` when it
  exists).
- Before the preflight, the output folder or any entry (new run and `--resume`; not `--dry-run`): exit 7
  `evidence.refused.sealed` or `evidence.refused.paid` when the closure holds such an entry; exit 3
  `evidence.io.status_records` for a malformed or unreadable named file. Nothing is written.
- Otherwise unchanged output.

## `mg_evidence run --entry Exx ... [--status-records FILE]`

- Same option. Refused (exit 7, same codes) only when the entry itself is sealed or paid, before the output folder is
  touched. Its dependencies are never re-run and never cause a refusal.

No option overrides the guard.
