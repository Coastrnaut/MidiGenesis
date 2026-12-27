# Quickstart: MG-3054

1. Re-configure (new sources), build `mg_core_tests` through the build token.
2. `ctest --preset agent-ninja-release -R "^backlog\.mg_3054\.|^core\.workspace_recovery_standalone$"`: all pass.
