# Quickstart: MG-2445
1. Build `mg_qt_tests` through the build token.
2. Run `ctest --preset agent-ninja-release -R "r8_172|test_ws_cli|workspace_legacy_import" --output-on-failure` through the test token.
3. Expect the `mg2445_large_import ac01: OK` line and the MG-333 tests passing.
