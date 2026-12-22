# Quickstart: MG-2377

1. Build `mg_core_tests` through the build token (agent-ninja-release, `-j 5`).
2. `ctest --preset agent-ninja-release -R "^backlog\.r8_104\."` - 2 tests pass.
3. MG-215 regression: `ctest -R "orch_genre"` unchanged.
