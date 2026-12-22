# Quickstart: MG-1639

1. Re-run `cmake --preset windows-msvc-ninja`; build `mg_qt_tests`.
2. `QT_QPA_PLATFORM=offscreen ctest --preset agent-ninja-release -R "^backlog\.cap_0229\.ac04_" --timeout 900`.
3. Rerun `-R "^test_workspace_archive_import$|^core\.workspace_archive_import_standalone$"`.
