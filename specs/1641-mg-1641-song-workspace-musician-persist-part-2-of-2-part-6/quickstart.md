# Quickstart: MG-1641

1. Re-run `cmake --preset windows-msvc-ninja`; build `mg_qt_tests`.
2. `ctest --preset agent-ninja-release -R "^backlog\.cap_0229\.ac06_" --timeout 900`.
3. Rerun `-R "^test_workspace_restore$|^test_fault_corruption$"` (strict restore and damage handling unchanged).
