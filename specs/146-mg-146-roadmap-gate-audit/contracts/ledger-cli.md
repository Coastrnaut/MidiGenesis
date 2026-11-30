# Contract additions: scripts/ledger.py
- `validate`: adds `ERROR MG-XXX: ...` lines for the round-2 rules. Exit codes are unchanged.
- `owner-review [--write | --check]`:
  - with no flag, prints the report;
  - `--write` writes `docs/round2-owner-review.md`;
  - `--check` exits 1 with `STALE docs/round2-owner-review.md` when the file differs from the ledger (CRLF-normalised).
