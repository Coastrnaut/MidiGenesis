# Quickstart: MG-1830

1. Build Release (slot). `ctest --preset agent-ninja-release -R "^backlog\.cap_0326\.ac01_refuse_header_only_plan$"` passes.
2. Area: `ctest --preset agent-ninja-release -R "^(test_ws_cli|core\.workspace_legacy_import_standalone|cli\.studio)"` passes.
