# Quickstart: MG-1831

1. Build Release (slot). `ctest --preset agent-ninja-release -R "^backlog\.cap_0327\.ac0[12]_"` passes.
2. Area: `ctest --preset agent-ninja-release -R "^(test_ws_cli|core\.workspace_legacy_import_standalone|r6\.studio|cli\.studio)"` passes.
