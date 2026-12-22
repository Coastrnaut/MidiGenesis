# Quickstart: MG-1643

1. Re-run `cmake --preset windows-msvc-ninja`; build `mg_core_tests` and `mg_qt_tests`.
2. `ctest --preset agent-ninja-release -R "^backlog\.cap_0231\.ac0[1-4]_" --timeout 900`.
3. Rerun `-R "^core\.workspace_history_search_standalone$|^test_mgl_transaction$|^test_workspace_restore$"`.
