# Contract: `mg_repo_check research-records --part rules`

`mg_repo_check research-records --part rules [--rules-dir <folder>] [--ledger <file>] [--root <dir>]`
(default folder `docs/lab/paper/rules`).

Pass, exit 0: `research rules: OK, 9 rules files, 101 source notes` or `research rules: OK, 0 rules files, nothing to check`.

Failure, exit 1, `DEFECT <file>:<line> <reason>` per finding (line 0 for the file name):

| Reason | Rule |
|---|---|
| `file name does not start with a research id and "-"` / `file name: <id> is not in the research ledger` | FR-002 |
| `malformed source note, expected "source: RP-NNN"` (also for `RP331`, `rp-331` and `331`) | FR-003 |
| `empty From note` | FR-004 |
| `malformed research id "<text>"` / `<id> is not in the research ledger` | FR-005 |

Exit 2: the ledger cannot be read, or the folder named with `--rules-dir` does not exist.
