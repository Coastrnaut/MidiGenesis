# Quickstart: MG-3022

1. Build `mg_core_tests` through the build token.
2. `ctest --preset agent-ninja-release -R "^backlog\.mg_3022\.|^core\.regen_scope"`: all pass (the existing MG-1059 tests prove the old calls unchanged).
