# Quickstart: MG-1619

1. Build Release (slot). `ctest --preset agent-ninja-release -R "^backlog\.cap_0225\.ac01_take_filter_finds_sustained_changes$"` passes.
2. Area: `ctest --preset agent-ninja-release -R "^(backlog\.cap_0225|core\.workspace_history_search_standalone)"` passes.
