# Quickstart: validate MG-3615

From a configured slot (agent-ninja presets, build token, below-normal priority, see CLAUDE.md):

1. Build: `cmake --build --preset agent-ninja-release --target mg_core_tests`
2. Run: `ctest --preset agent-ninja-release -R "^catalog\.(f08_params|f10_metadata)$"`
   Expected: `params: contracts agree across interfaces`, `0 problems, snapshot fresh and compatible`.
3. Full case table: `mg_core_tests catalog_verify_tool params out.tsv` (one row per case and policy probe).
4. After a deliberate parameter or unit change: `mg_core_tests catalog_verify_tool params - <repo> --write`, review the
   diff of tests/catalog/parameter-contracts.tsv, commit it with the change.
