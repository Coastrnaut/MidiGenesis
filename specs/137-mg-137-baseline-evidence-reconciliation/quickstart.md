# Quickstart: MG-137

1. `python -I scripts/baseline_check.py check` → `136/136 historical records unchanged; evidence N checked, 0 missing, 0 mismatched`, exit 0.
2. `python -I scripts/baseline_check.py report --check-stale` → exit 0 (report current).
3. `ctest --preset windows-msvc-debug -R governance.baseline` → both tests pass.
4. Negative: the unittest edits a temp copy of the ledger / an evidence file and expects exit 1 naming the item.
5. Full regression: `scripts/run-gates.ps1 -Feature MG-137 -Steps configure,build-debug,test-debug,build-release,test-release,core-configure,core-build,core-test`.
