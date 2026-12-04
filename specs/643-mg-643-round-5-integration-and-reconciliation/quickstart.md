# Quickstart: MG-643 validation

From the repository root (offline):

```powershell
python -I scripts/round5_handoff_check.py              # round5 handoff: OK (...)
python -I scripts/round5_handoff_check.py --self-test  # round5 handoff selftest: all N defects detected
python -I tests/scripts/test_final_reconcile_round5.py # Round 5 summary unit tests, all OK
python -I scripts/final_reconcile.py verify            # final reconciliation: incomplete (until the lead records)
ctest --preset windows-msvc-release -R "^(governance|docs)\."
```

Expected while Round 5 records are pending: the reconciliation prints `round 5 summary MG-612..MG-643: passed 0 of 32;
... result incomplete` and exits 0. After the lead records every Round 5 ID as pass (or an owner hold), the handoff
rows are updated to `pass` and the checker prints no stale info lines.

Lead end-of-round commands are listed in `docs/lab/engineering/rounds/round5/handoff.md` and `.autonomy/evidence/MG-643/README.md`.
