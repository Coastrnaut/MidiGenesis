# Contract: the ledgers step

`python -I manual/_env/docs.py ledgers [--commit REV] [--snapshot FILE ...]`

- Default commit: the commit being built. Reads `.autonomy/ledger.json` and `docs/lab/paper/ledger.json` with
  `git show <commit>:<path>`; with `--snapshot`, reads that file instead for its kind and marks the view stale when the
  snapshot's commit differs.
- Writes only under `build/manual/`: the MG view, the RP view and the coverage verdicts.
- Findings: `ledgers: <source>: <kind>: <plain message>`.
- Exit codes: 0 no findings; 1 findings (unknown ledger item, unavailable ledger, digest changed); 2 bad option.
- Finishes in under 20 seconds for both ledgers.
- Never writes, re-saves or locks a ledger; never reads `research/paper` or any other branch.
