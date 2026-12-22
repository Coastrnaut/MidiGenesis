# Quickstart: MG-1788

1. Build `midigenesis_ws` (agent preset, build token).
2. `ctest --preset agent-ninja-release -R "^backlog\.cap_0301\.ac01_export_folder_rules_aligned$|^cli\.studio_export|^cli\.ws_export|^backlog\.cap_0172\."`
3. Expected: `export_folder_rules: OK` (5 commands x missing folder, existing destination, planted failure).
