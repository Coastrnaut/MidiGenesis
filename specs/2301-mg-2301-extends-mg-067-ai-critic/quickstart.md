# Quickstart: MG-2301

1. Build `mg_core_tests` (agent-ninja-release, through the build token).
2. `ctest --preset agent-ninja-release -R "^backlog\.r8_028\."`: 3 tests pass with the OK lines of
   [contracts/critique-exceptions.md](contracts/critique-exceptions.md).
3. Regression: `ctest -R "^core\.durable_critique_standalone$"` still passes.
