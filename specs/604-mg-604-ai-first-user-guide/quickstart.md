# Quickstart: MG-604 validation

```powershell
python -I scripts/round3_guides_check.py --feature MG-604 --ctest ctest --build-dir build/windows-msvc --config Release
python -I scripts/round3_guides_check.py --feature MG-573 --ctest ctest --build-dir build/windows-msvc --config Release
python -I tests/scripts/test_round3_guides_check.py
ctest --preset windows-msvc-release -R "^docs\.(round4_guide_mg604|round3_guide_mg573|round3_guides_negative)$"
```

Expected: both guide checks print OK with the pending-screenshot count; the self-test reports every defect detected.
