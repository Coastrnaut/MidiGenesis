# Quickstart: validate the E15 and E26 migration (MG-948)

Prerequisites: the slot built with the agent Ninja preset through the build token; no provider; never out/r6-holdout.

1. `mg_evidence entry describe --entry E15` (and E26): constants equal the old scripts.
2. `ctest --test-dir build/windows-msvc-ninja -C Release -R "^research\.r7_equiv_e(15|26)$"`.
3. `ctest ... -R "^research\.r7_equiv_e(15|26)_failing_verdict$"` (WILL_FAIL guards).
4. `ctest ... -R "^research\.r6_e(15|15_entry_[1-4]|26)$"`: the old tests on the oracle.
5. `python -I scripts/experiments/freeze.py --check` prints frozen: OK.
6. Read equivalence/e15.md and e26.md.
