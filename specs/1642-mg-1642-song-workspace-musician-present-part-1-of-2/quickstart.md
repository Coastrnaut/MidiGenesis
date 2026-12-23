# Quickstart: MG-1642

1. Re-run `cmake --preset windows-msvc-ninja`; build `mg_core_tests` and `mg_qt_tests`.
2. `ctest --preset agent-ninja-release -R "^backlog\.cap_0230\.ac0[1235]_" --timeout 900`.
3. Rerun `-R "^core\.workspace_history_search_standalone$|^core\.workspace_version_diff_standalone$|^core\.r6_studio_branch$|^test_workspace_restore$"`.
