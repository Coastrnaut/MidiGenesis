# Data Model: MG-5012

- **Result pair**: `results[-NAME].csv` (text, one line per item) and `counts[-NAME].json` (pretty JSON), in the key folder.
  - State per file before the write: absent, equal (same bytes as this run), different.
  - Any `different` → refused, nothing written. Both `equal` → nothing written, `written: false`. Otherwise the absent ones
    are written → `written: true`.
- **NAME** (optional): 1-40 of `A-Z a-z 0-9 - _`; not `results`, not `counts`.
- **Output** `mg.listen.unblind/1` gains `written` (bool), `results_file`, `counts_file` (file names only).
