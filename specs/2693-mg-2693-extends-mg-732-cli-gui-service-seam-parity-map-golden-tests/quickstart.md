# Quickstart: MG-2693

1. Build `mg_core_tests` through the build token (`--target mg_core_tests`).
2. `ctest --preset agent-ninja-release -R "^(backlog\.r8_420\.|governance\.r6_cli_parity|cli\.r6_parity_golden)"`.
Expected: the three new tests pass; MG-732 tests unchanged. Planted checks: remove one command from a copy of the
reference in a scratch root (ac01 fails), drop one IA id from a copy of the map (ac02 fails); golden-planted itself
carries the per-command plant.
