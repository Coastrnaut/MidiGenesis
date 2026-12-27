# Quickstart: MG-3515

1. Build `mg_evidence` through the build token (no re-configure needed unless a new CMake file is added; the test script is new, so re-configure).
2. `ctest --preset agent-ninja-release -R "^backlog\.mg_3515\.|^evidence\.r8_token_bound"`: all pass.
