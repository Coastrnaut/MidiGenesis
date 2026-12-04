# Contract: scripts/r6/runner/frozen.json (midigenesis.r6.runner_frozen.v1)

`{"schema", "runner_version", "claim_table_rules": {"path": "docs/lab/engineering/rounds/round6/claim-table-rules.md",
"sha256"}, "entries": {"E01": "<sha256>", ...}}`, keys sorted, 2-space indent, LF.
Writer: `python -I scripts/r6/runner/freeze.py --write [--root DIR]`, add-only (refuses to change a recorded entry hash
or rules hash; exit 7). `--check` exits 0 when every Index hash and the rules hash equal the recorded values.
The rules hash is the sha256 of the rules file with CRLF normalised to LF.
