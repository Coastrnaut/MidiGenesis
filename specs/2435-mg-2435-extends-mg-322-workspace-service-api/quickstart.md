# Quickstart: MG-2435

1. Re-configure (new sources), build through the build token.
2. `ctest --preset agent-ninja-release -R "^backlog\.r8_162\.|^core\.workspace_service_standalone$|^core\.shell_presentation$|^test_workspace_sqlite$"` (Qt test with QT_QPA_PLATFORM=offscreen).
3. Any failure on current code is a finding: fix it minimally and note it.
