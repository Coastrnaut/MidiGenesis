# Quickstart: MG-569

```powershell
python -I scripts/owner_walkthrough_check.py
python -I scripts/owner_walkthrough_check.py --self-test
ctest --preset windows-msvc-release -R "^(governance|docs)\."
```

Expected: `owner_walkthrough_check: OK (...)`, `owner_walkthrough_check self-test: OK (...)`, governance/docs suite
passes. The owner then follows `docs/round3/evaluation/owner-walkthrough.md`; every item stays pending until a record
exists.
