# Quickstart: MG-573 validation

```powershell
python -I scripts/round3_guides_check.py --feature MG-573 --ctest ctest --build-dir build/windows-msvc --config Release
python -I tests/scripts/test_round3_guides_check.py
ctest --preset windows-msvc-release -R "^(governance|docs)\." -j 16
```

Expected: `round3 guide MG-573: OK (... N screenshots, M pending ...)`, the self-test reports every injected defect
(including OBSOLETE and SHOT), and docs tests pass.
