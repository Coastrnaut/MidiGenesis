# Quickstart: validate the E13, E60 and E14 migration (MG-947)

Prerequisites: the slot built with the agent Ninja preset through the build token. No step reads out/r6-holdout or its
backup; no provider is enabled.

1. `mg_evidence entry describe --entry E13` (and E60, E14): the constants census matches the old scripts.
2. `ctest --test-dir build/windows-msvc-ninja -C Release -R "^research\.r7_equiv_e(13|60|14)$"`: equivalence on the old
   tests' simulators and synthetic corpus, refusals, overrides, key presence and the real-binary dry run.
3. `ctest ... -R "^research\.r7_equiv_e(13|60|14)_failing_verdict$"`: each passes only because the planted difference
   fails the comparison (`WILL_FAIL`).
4. `ctest ... -R "^research\.r6_e(13|13_loader_parity|60|14)$"`: the old tests on the exported oracle.
5. `python -I scripts/experiments/freeze.py --check` prints frozen: OK.
6. Read equivalence/e13.md, e60.md, e14.md: 0 fields different, inputs within the allowed classes.
