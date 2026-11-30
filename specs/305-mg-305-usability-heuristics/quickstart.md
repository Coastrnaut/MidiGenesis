# Quickstart: MG-305

```powershell
python -I scripts/round3_research_check.py --feature MG-305
python -I tests/scripts/test_round3_research_check.py
ctest --preset windows-msvc-release -R "research.round3"
```
Expected: OK; self-test detects unknown identifier, missing file, line out of range, unsorted severity, missing
heuristic row and missing reproduction steps.
