# Quickstart: MG-2575

1. Re-configure (new test sources); build mg_core_tests and mg_qt_tests through the build token.
2. `ctest --preset agent-ninja-release -R "^backlog\.r8_302\.|^core\.shell_start_screen$"`: all pass.
