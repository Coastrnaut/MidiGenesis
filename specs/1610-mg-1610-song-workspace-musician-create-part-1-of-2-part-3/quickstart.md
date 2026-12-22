# Quickstart: MG-1610

1. Build Release (slot). `ctest --preset agent-ninja-release -R "^backlog\.cap_0223\.ac03_lock_clear_then_edit_two_commits$"` passes.
2. Area: `ctest --preset agent-ninja-release -R "^(backlog\.cap_0223|core\.workspace_service_standalone)"` passes.
