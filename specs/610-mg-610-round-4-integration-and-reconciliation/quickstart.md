# Quickstart: validate MG-610

From the repository root (PowerShell or Git Bash):

```powershell
python -I tests/scripts/test_final_reconcile_round4.py      # synthetic 611-ID repos: incomplete -> complete, R13
python -I tests/scripts/test_release_readiness.py           # includes the round4 area cases
python -I scripts/handoff_check.py                           # handoff: OK
python -I scripts/handoff_check.py --self-test               # all defects detected (Round 4 cases included)
python -I scripts/final_reconcile.py verify                  # live: final reconciliation: incomplete (MG-607/609/610)
python -I scripts/release_readiness.py check
python -I scripts/final_reconcile.py check
ctest --preset windows-msvc-release -R "^(governance|docs)\." -j 6
```

Expected: the live verify shows `round 4 summary MG-582..MG-611: passed 27 of 30; open MG-607 (pending), MG-609
(pending), MG-610 (pending); result incomplete` and exits 0. After the lead records MG-607, MG-609 and MG-610 as pass
and regenerates the reports, `verify --require-complete` exits 0 with `final reconciliation: complete`.
