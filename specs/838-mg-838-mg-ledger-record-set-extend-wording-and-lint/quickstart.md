# Quickstart: MG-838

```bash
cmake --preset windows-msvc
cmd //c 'start /belownormal /wait /b cmake --build --preset windows-msvc-release -j 8 & call exit %^errorlevel%'
ctest --preset windows-msvc-release -N -R "^(governance\.r6_ledger_cpp_record_diff|governance\.r6_ledger_cpp_set_diff|governance\.r6_ledger_cpp_lint_diff)"   # Total Tests: 3
ctest --preset windows-msvc-release -R "^governance\.r6_ledger_cpp_" -j 8
```

Expected: every case line `CASE <name>: SAME`; reports in `build/windows-msvc/ledger_cpp/*-report.md`. Manual check
on a copy: `MG_LEDGER_PATH=<copy> MG_LEDGER_NOW=2026-12-04T00:00:00+00:00 mg_ledger --root . set MG-869 in_progress`.
The live ledger is never written by the tests (its SHA-256 is unchanged after the run).
