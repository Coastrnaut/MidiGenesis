# Quickstart: MG-2491

1. Re-configure (new test source); build mg_core_tests through the build token.
2. `ctest --preset agent-ninja-release -R "^backlog\.r8_218\.|^core\.shell_view_session$"`: all pass.
