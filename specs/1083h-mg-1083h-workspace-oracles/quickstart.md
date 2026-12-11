# Quickstart: MG-1083h
Build `mg_qt_tests` through the build token, then through the test token:
`ctest --preset agent-ninja-release -j 8 --timeout 900 -R "^^governance\.(workspace_sqlite_oracle^|workspace_fault_oracle^|r7_test_oracle_allowlist^|r8_python_census)"`.
Expected: all pass (the planted tests pass because the oracle fails on them).

## Results (2026-12-10, T006/T007)

- Oracle tests (ctest -V): governance.workspace_sqlite_oracle_native OK checks=87; _planted_schema fails with
  `FAIL WSO-080`; _planted_corrupt fails with `FAIL WSO-075` and `FAIL WSO-080`; Python governance.workspace_sqlite_oracle
  and governance.workspace_fault_oracle pass; governance.r7_test_oracle_allowlist OK (136 tests). Log:
  evidence/mutation-log.txt.
- `^((governance|docs)\.|test_workspace)` (425 tests): known failures only (r6_evidence_build_record, r8_dispositions,
  r8_spec_readers, r8_loc_census) plus governance.r6_pin_manifest (the oracle's 11 digests had no class: fixed by a
  determinism rule and `cmake -DCLASS=pins -P cmake/goldens_update.cmake`) and governance.r6_ledger_cpp_record_diff
  (passed alone, load flake). Rerun after the fix: pin manifest, census, census self-test, batch parity and the four
  SQLite oracle tests 8/8 pass.
