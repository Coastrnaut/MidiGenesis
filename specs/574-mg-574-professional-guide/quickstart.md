# Quickstart: MG-574 validation

```powershell
python -I scripts/round3_guides_check.py --feature MG-574 --ctest ctest --build-dir build/windows-msvc --config Release
python -I tests/scripts/test_round3_guides_check.py
ctest --preset windows-msvc-release -R "^(governance|docs)\." -j 16
```

Expected: `round3 guide MG-574: OK (... N workflows ...)` with every workflow traced; the self-test detects the TRACE
mutation.
