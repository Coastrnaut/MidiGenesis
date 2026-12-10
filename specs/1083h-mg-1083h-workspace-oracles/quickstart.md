# Quickstart: MG-1083h
Build `mg_qt_tests` through the build token, then through the test token:
`ctest --preset agent-ninja-release -j 8 --timeout 900 -R "^^governance\.(workspace_sqlite_oracle^|workspace_fault_oracle^|r7_test_oracle_allowlist^|r8_python_census)"`.
Expected: all pass (the planted tests pass because the oracle fails on them).
