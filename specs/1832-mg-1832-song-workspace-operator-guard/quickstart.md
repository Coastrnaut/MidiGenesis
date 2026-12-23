# Quickstart: MG-1832

1. Re-run `cmake --preset windows-msvc-ninja`; build `mg_qt_tests`.
2. `ctest --preset agent-ninja-release -R "^workspace\.archive_cross_machine_roundtrip$" --timeout 900`.
3. Rerun `-R "^test_workspace_archive_import$|^core\.workspace_archive_import_standalone$|^test_fault_archive_portability$"`.
