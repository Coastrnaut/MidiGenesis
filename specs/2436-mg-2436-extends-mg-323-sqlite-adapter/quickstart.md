# Quickstart: MG-2436

1. Re-configure (new test program); build `mg_qt_tests` through the build token.
2. `ctest --preset agent-ninja-release -R "^backlog\.r8_163\.|^test_workspace_sqlite$"`: both pass.
