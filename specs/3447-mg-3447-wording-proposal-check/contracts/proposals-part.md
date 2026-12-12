# Contract: `mg_repo_check research-records --part proposals`

`mg_repo_check research-records --part proposals [--proposal <review file>] [--literature-dir <folder>] [--root <dir>]`

Pass, exit 0: `research proposals: OK, 8 of <n> review files hold 98 proposals` or, with `--proposal`,
`research proposals: OK, 17 old texts found, 4 additions without old text`.

Failure, exit 1, `DEFECT <review file> <place>: <reason>` per finding:

| Reason | Rule |
|---|---|
| `unknown field "<name>"` / `no place (field or path)` / `new text is empty` / `old text is empty` / `old and new text are the same` | FR-002 |
| `no target file for this place` / `target file <path> does not exist` | FR-003 |
| `old text not found in <target>` (with `; the new text is already there` when it is) | FR-005 |

Note, exit 0: `note: <review file> <place>: old text found <n> times in <target>`.

Exit 2: a review file is missing or not JSON; `--proposal` names a file without any proposal; the
folder cannot be listed; no review file holds a proposal (`no proposal in <n> review files; nothing was checked`).
