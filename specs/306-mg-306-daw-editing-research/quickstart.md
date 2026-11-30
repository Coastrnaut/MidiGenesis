# Quickstart: MG-306

```powershell
python -I scripts/round3_research_check.py --feature MG-306
python -I tests/scripts/test_round3_research_check.py
```
Expected OK; self-test detects missing no-copy sentence, unmarked unverified source, fewer than 8 conventions and an
empty decision cell.
