# Quickstart: MG-4072

Build (from the slot root): `cmake --build --preset agent-ninja-release -j 5 --target mg_qt_tests` through the build token.
Run: `ctest --preset agent-ninja-release -R "^(test_endpoint_policy|test_local_compatible|test_netpolicy)$"` through the test
token. Expected: all pass; the stand-in proxy logs 0 connections for the LAN decision; each planted fault
(plan.md) makes its case fail.
