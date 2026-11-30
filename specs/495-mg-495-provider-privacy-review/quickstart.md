# Quickstart: MG-495 validation

```powershell
python -I scripts/provider_privacy_check.py
python -I tests/scripts/test_provider_privacy_check.py
python -I scripts/research_check.py
ctest --preset windows-msvc-release -R "^governance\.provider_privacy"
```

Expected: `provider privacy: OK (...)`, `provider privacy selftest: all N defects detected`, register OK, 2/2 pass.
No provider is contacted.
