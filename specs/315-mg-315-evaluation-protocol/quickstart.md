# Quickstart: MG-315 validation

```powershell
python -I scripts/evaluation_protocol_check.py
python -I tests/scripts/test_evaluation_protocol_check.py
python -I scripts/research_check.py
ctest --preset windows-msvc-release -R "^governance\.evaluation_protocol"
```

Expected: `evaluation protocol: OK (...)`, `evaluation protocol selftest: all N defects detected`, research
register `OK`, 2/2 CTest pass. No product build change is involved.
