# Quickstart: MG-540

```powershell
python -I scripts/accessibility_review_check.py
python -I scripts/accessibility_review_check.py --self-test
cmake --build --preset windows-msvc-release -j 16 --target test_accessibility_review
ctest --preset windows-msvc-release -R "accessibility_review|governance.evaluation_protocol" -j 16
```

Expected: checker OK with all scripts pending; self-test reports every bad fixture rejected; the announcement test
matches every table row. The walkthrough itself is the owner's (records in docs/round3/evaluation/records/).
