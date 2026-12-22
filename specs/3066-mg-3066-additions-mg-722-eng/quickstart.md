# Quickstart: MG-3066

Build `mg_core_tests` through the build token, then run:

    ctest --preset agent-ninja-release -j 8 --timeout 900 -R "^(backlog\.mg3066\.ac01_max_seconds_incomplete|core\.r6_studio_catalog_schema|core\.r6_studio_options|governance\.r6_studio_catalog_docs|governance\.r6_studio_cli_reference)$"

Expected: pass. Manual: `midigenesis_studio_core studio validity metamorphic --max-seconds 0 --json` prints outcome
`incomplete`, every pair skipped with `time_budget`. See [contracts/time-budget.md](contracts/time-budget.md).
