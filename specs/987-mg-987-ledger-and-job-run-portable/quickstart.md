# Quickstart: MG-987

1. Before editing tools/ledger: copy the slot's built mg_ledger.exe out (scratchpad) as the old binary.
2. Build (token wrapper), then `ctest --preset agent-ninja-release -R "ledger_cpp|^governance\.(r6_ledger|r6_mg_ledger|ledger_|owner_review|baseline|ci_evidence|round)" --timeout 900`.
3. `old validate` vs `new validate` on the repository ledger: `cmp` of stdout and stderr, equal exit codes.
4. `ctest ... -R "^ledger_cpp\.r7_portable$"` and `^governance\.r6_tooling_portable` pass.
5. After C23 is merged and job_run moved: `ctest ... -R "^governance\.(job_run|build_token)$"` pass unchanged (12 job-run cases).
