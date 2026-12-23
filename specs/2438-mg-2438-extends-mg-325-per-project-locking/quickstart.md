# Quickstart: MG-2438

1. Re-configure (new test source), build `mg_qt_tests` and `workspace_lock_holder` through the build token.
2. `ctest --preset agent-ninja-release -R "^backlog\.r8_165\.|^test_workspace_lock$"`: all pass (QT_QPA_PLATFORM=offscreen is set by the registration).
