# Quickstart: MG-839

```bash
cmake --preset windows-msvc
cmd //c 'start /belownormal /wait /b cmake --build --preset windows-msvc-release --target mg_ledger -j 8 & call exit %^errorlevel%'
B=build/windows-msvc/tools/ledger/Release/mg_ledger.exe
$B owner-review --check            # owner review up to date
$B evidence --stdout | head        # same as python -I scripts/feature_evidence.py --stdout
$B baseline check                  # 136/136 historical records unchanged ...
$B baseline report --check-stale   # reconciliation report current
ctest --preset windows-msvc-release -R "^(governance\.owner_review|governance\.baseline_integrity|governance\.baseline_report|governance\.ci_evidence|governance\.r6_ledger_cpp_evidence_diff)"
```
Expected: 5/5 pass; build/windows-msvc/ledger_cpp/evidence_diff-report.md shows SAME for every case.
