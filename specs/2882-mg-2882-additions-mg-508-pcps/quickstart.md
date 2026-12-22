# Quickstart: MG-2882

1. Build `mg_core_tests` (agent-ninja-release, through the build token).
2. `ctest --preset agent-ninja-release -R "^backlog\.mg_2882\."`: 3 tests pass with the OK lines of
   [contracts/propose-selection.md](contracts/propose-selection.md).
3. Regression: `ctest -R "^core\.selective_acceptance_standalone$"` still passes.
