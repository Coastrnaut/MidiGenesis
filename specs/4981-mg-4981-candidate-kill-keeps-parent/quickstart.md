# Quickstart: MG-4981

From a built tree (targets mg_qt_tests and mg_core_tests): `ctest --preset agent-ninja-release -R "^(test_workspace_crash|core\.mg5278_correction_link)$"`

Expected: 2 tests, passed; the output of `core.mg5278_correction_link` has eight PASS lines.
