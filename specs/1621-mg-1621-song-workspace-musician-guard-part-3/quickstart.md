# Quickstart: MG-1621

1. `ctest --preset agent-ninja-release -R "^backlog\.cap_0225\.ac03_merge_waits_for_finding_approval$"` passes.
2. Area: `ctest --preset agent-ninja-release -R "^(backlog\.cap_0225|core\.r6_semantic_merge)"` passes (MG-745 unchanged).
