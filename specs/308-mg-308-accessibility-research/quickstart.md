# Quickstart: MG-308

```powershell
python -I scripts/round3_research_check.py --feature MG-308
python -I tests/scripts/test_round3_research_check.py
```
Expected OK; self-test detects a wrong ratio, a wrong result, a missing required criterion and an unlabelled test.
