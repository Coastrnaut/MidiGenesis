# Quickstart: MG-2526

1. Build `mg_core_tests` (agent-ninja-release, through the build token).
2. `ctest --preset agent-ninja-release -R "^backlog\.mg_2526\."`: 2 tests pass with the OK lines of
   [contracts/revision-link.md](contracts/revision-link.md).
3. Regression: `ctest -R "^core\.agent_findings$"` still passes.
