# Quickstart: MG-3051

1. Re-configure (new test source), build `mg_core_tests` through the build token.
2. `ctest --preset agent-ninja-release -R "^backlog\.mg_3051\.|^core\.regen_scope"`: all pass.
