# Quickstart: Read-only ledger views (MG and RP)

Prerequisites: MG-1171 and MG-1173 in place (MG-1174 optional).

1. Record the digests of both ledger files; run `python -I manual/_env/docs.py ledgers`; compare digests → equal; both
   views marked current.
2. `ledgers --snapshot manual/_env/fixtures/ledgers/stale-snapshot/MG-<old commit>.json` → MG view marked stale with
   both commits.
3. Run the step on `unreadable/` and `unknown-item/` → exit 1 with the named finding.
4. Build on `positive/` → both views current and its requirement covered; build on the three coverage fixtures →
   verdicts missing, unverified and stale.
5. Count items: every MG and RP id appears once in its own view.
