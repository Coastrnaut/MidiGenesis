# Quickstart: MG-2693

1. Build `mg_core_tests` through the build token (`--target mg_core_tests`).
2. `ctest --preset agent-ninja-release -R "^(backlog\.r8_420\.|governance\.r6_cli_parity|cli\.r6_parity_golden)"`.
Expected: the three new tests pass; MG-732 tests unchanged. Each mode carries its own in-process plants (FR-008,
golden-planted): no file is copied or changed.
