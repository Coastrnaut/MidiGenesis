# Quickstart: MG-316

```powershell
python -I scripts/research_check.py
python -I scripts/research_review_check.py
python -I tests/scripts/test_research_review_check.py
ctest --preset windows-msvc-release -R "^(research|governance|docs)\."
```

Expected: `research review: N verified Round 3 sources (>=40), M co-creation studies (>=5), 13/13 plan sources,
D decisions mapped, 0 defects`; the negative suite reports every mutation rejected.
