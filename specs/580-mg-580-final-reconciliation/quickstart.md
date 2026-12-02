# Quickstart: MG-580 Final reconciliation

1. `python -I scripts/final_reconcile.py verify` - 581 plan IDs, 581 ledger entries, `final reconciliation: incomplete` while features are pending.
2. `python -I tests/scripts/test_final_reconcile.py` - MG-301 suite unchanged, all pass.
3. `python -I tests/scripts/test_final_reconcile_round3.py` - extended-scope suite, all pass.
4. Lead, after the last gate and ledger record: regenerate the evidence index and owner review, then
   `python -I scripts/final_reconcile.py verify --require-complete` (or accept "incomplete" with the listed reasons),
   `write`, commit, `check`.
