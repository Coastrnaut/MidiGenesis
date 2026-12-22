# Quickstart: MG-2369

1. Build `mg_core_tests midigenesis` through the build token (agent-ninja-release, `-j 5`).
2. Run `ctest --preset agent-ninja-release -R "^backlog\.r8_096\.ac0[12]$"` through the test token.
3. Expected: `validate_page_parity_check: OK validate (N compared, K skipped by name; planted shape caught)` and
   `validate_page_parity_check: OK paging (...; planted repeat and skip caught)`.
4. Regression: `ctest -R "^(unit\.r6_mcp_validate_matches_cli|mcp\.stdio_.*|mcp\.end_to_end)$"` and the cli mgl tests.
