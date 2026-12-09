# CLI contract: MG-1003

All commands: `mg_ledger [--root DIR] spec-history ...` (the global `--root` is the repository and holds
`.autonomy/ledger.json`; `MG_LEDGER_PATH` overrides the ledger file as for every command) with `--rev REV` (default `HEAD`). Exit 0 ok, 1 findings, 2 usage (bad arguments, not a Git repository, bad citation
file). Read-only; every Git call carries `-c protocol.allow=never`.

| Command | Output |
|---|---|
| `spec-history map [--feature ID] [--out FILE]` | citation file to FILE or stdout; stderr-free; then (with --out) `spec history: mapped <n> citations (<m> without history)` |
| `spec-history show --citations FILE ID FILE_IN_FOLDER` | raw bytes of the record at the cited commit; exit 1 `SPEC_...` if unreadable or digest differs |
| `spec-history verify --citations FILE` | findings, then `spec history: OK (<n> citations)` or `spec history: <n> findings` |
| `spec-history audit` | `SPEC_NO_HISTORY` + `remedial:` lines, then `spec history audit: OK (<n> cited, <k> without spec_path)` or `spec history audit: <n> blocked` |

`mg_repo_check spec-readers [--root DIR] [--files LIST] [--list REL] [--self-test]`: `UNDECLARED <path>`,
`STALE <path>`, `BAD <path>: <why>`; then `spec readers: OK (<n> declared, incomplete until MG-1006)` or
`spec readers: FAILED (<n> problems)`; self-test prints `spec-readers self-test: OK`.
