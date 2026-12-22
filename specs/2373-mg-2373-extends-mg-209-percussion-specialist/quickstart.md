# Quickstart: MG-2373

Build `mg_core_tests midigenesis` through the build token, then run through the test token:
`ctest --preset agent-ninja-release -R "^backlog\.r8_100\.|^orch\.percussion|test_orch_percussion|^cli\.analyze"`.
Expected: `perc_fill_ranking_check: OK` (both ids), the CLI script prints `analyze_drums: OK`, MG-209 tests pass.
