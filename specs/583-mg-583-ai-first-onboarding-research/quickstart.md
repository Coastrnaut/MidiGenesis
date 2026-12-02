# Quickstart: validate MG-583

Prerequisites: Python 3.10+, an existing Release build tree (`cmake --preset windows-msvc` once, so CTest knows the new tests).

```powershell
python -I scripts/round4_research_check.py --feature MG-583     # expect "... 0 defects", exit 0
python -I tests/scripts/test_round4_research_check.py            # expect "N/N mutations rejected, 0 failures"
python -I scripts/research_check.py                              # expect "OK: ... sources"
python -I scripts/research_review_check.py                       # expect "... 0 defects"
ctest --preset windows-msvc-release -R "^(governance|docs|research)\."
```

Expected: all pass. Read `docs/round4/research/onboarding-and-ia.md`: every decision row names sources, a verification
and owners; the "No user research" statement and the limits section are present.
