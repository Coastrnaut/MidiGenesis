# Quickstart: MG-1093b

From the slot root, through the build and test tokens (CLAUDE.md slot rules):

1. Build `mg_core_tests` and `mg_qt_tests` (`cmake --build --preset agent-ninja-release -j 8 --target mg_core_tests mg_qt_tests`).
2. `ctest --preset agent-ninja-release -j 8 --timeout 900 -R "^core\.r8_reliability_paths_|^test_export$|archive|campaign"`.
3. Expected: every `paths_*` case passes with `findings 0` for findings 1-4 (the informational notes stay);
   `paths_round_trip` reports every exported name accepted by the import rule; `test_export` passes unchanged.
