# Quickstart: MG-301

```powershell
python -I scripts/final_reconcile.py verify                      # integrity; pending listed, exit 0 unless errors
python -I scripts/final_reconcile.py write                       # regenerate docs/release/final-reconciliation.{md,json}
python -I scripts/final_reconcile.py check                       # committed report current
python -I scripts/final_reconcile.py verify --require-complete   # lead's final run on main
ctest --preset windows-msvc-release -R "governance\.final_reconcile"
```

Expected on current main before MG-293/295/297..301 land: result `incomplete`, 0 errors, those IDs listed as pending.
