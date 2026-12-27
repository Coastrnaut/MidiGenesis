# Quickstart: MG-1829

1. Build Release (slot). `ctest --preset agent-ninja-release -R "^backlog\.cap_0325\.ac01_import_json_export_back_song$"` passes.
2. Area: `ctest --preset agent-ninja-release -R "^(test_ws_cli|core\.workspace_legacy_import_standalone|backlog\.cap_0220|cli\.studio)"` passes.
