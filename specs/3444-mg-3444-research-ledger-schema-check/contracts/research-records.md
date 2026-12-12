# Contract: `mg_repo_check research-records`

`mg_repo_check research-records --part ledger [--ledger <file>] [--root <dir>]`; `--self-test` runs all parts' planted cases.

Parts: `ledger` (MG-3444); `rules` (MG-3445), `registers` (MG-3446), `proposals` (MG-3447) are added by those features.

Pass, exit 0:

```text
note: 22 items have the field "outcome", which the schema does not name
research ledger: OK, 771 items (pending 563, in_progress 1, done 187, superseded 20)
```

Failure, exit 1, one line each:

| Reason text | Rule |
|---|---|
| `top level: missing field <name>` / `top level: unknown schema "<text>"` / `top level: no items` | FR-003 |
| `<id>: missing field <name>` / `<id>: field <name> has the wrong type or is empty` | FR-004 |
| `item <n>: malformed id "<text>"` / `duplicate id <id>` | FR-005 |
| `<id>: unknown status "<text>"` | FR-006 |
| `<id>: parent <id> does not exist` / `<id>: parent chain leads back to it` | FR-007 |
| `<id>: superseded without superseded_by` | FR-008 |

An item without an id is named by its position (`item <n>`, counted from 1). `evidence` may be an empty list. Exit 2:
file missing, not JSON, or an unknown part or option.
