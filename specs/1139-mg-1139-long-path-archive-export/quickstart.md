# Quickstart: MG-1139

Through the build token, after a Release build:
1. `ctest --preset agent-ninja-release -R "^(test_workspace_archive|core\.workspace_archive_standalone)$"` (QT_QPA_PLATFORM=offscreen)
   - expect `longFolderExport` PASS (it prints the folder length, >= 200).
2. `ctest --preset agent-ninja-release -R "^cli\.r6_studio_client_cli_parity"` - e057 passes in this slot's deep path.
