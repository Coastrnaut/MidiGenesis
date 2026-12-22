# Quickstart: MG-1622

1. `ctest --preset agent-ninja-release -R "^backlog\.cap_0225\.ac04_agent_cannot_change_lock$"` passes.
2. Area: `ctest --preset agent-ninja-release -R "^(backlog\.cap_0225|core\.workspace_lock_override_actor|core\.workspace_)"` passes, plus the
   CLI suites since every CLI path reaches the rule.
