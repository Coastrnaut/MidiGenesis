# Quickstart: MG-304 validation

```powershell
python -I scripts/round3_research_check.py --feature MG-304   # expect: round3 research MG-304: OK (18/18 guidelines ...)
python -I tests/scripts/test_round3_research_check.py         # expect: all seeded defects detected
python -I scripts/research_check.py                           # expect: OK ... 165/165 features covered
cmake --preset windows-msvc
ctest --preset windows-msvc-release -R "research"
```
Expected: all pass offline. A copy of the note with a removed row, blank cell, unknown source, out-of-range
feature ID or "our users preferred" fails with a named error.
