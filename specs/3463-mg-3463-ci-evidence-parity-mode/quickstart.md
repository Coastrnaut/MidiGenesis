# Quickstart: MG-3463

1. `git grep -n "PARITY" -- tests/ledger_cpp` finds nothing.
2. `git diff` of the script shows removed lines and the shorter head only.
3. In the full test run: `governance.ci_evidence` passes with `ci_evidence.cmake: all cases ok`.
