# Quickstart: MG-2479

1. Re-configure (new sources), build `mg_core_tests` through the build token.
2. `ctest --preset agent-ninja-release -R "^backlog\.r8_206\.|^core\.workspace_revision_restore"`: all pass.
