# Quickstart: validate MG-3617

1. Build mg_core_tests and midigenesis (agent-ninja-release, build token, below normal, -j 8).
2. `ctest --preset agent-ninja-release -R "^(catalog\.(f04_census|f10_metadata|f10_metadata_negative)|cli\.catalog_metadata)$"`
   Expected: `0 problems, snapshot fresh and compatible`, `metadata selftest: all N checks passed`,
   `ids reconciled one-to-one, 0 duplicates`, `catalog_metadata: view equals tests/catalog/metadata.json`.
3. `midigenesis catalog --metadata` prints the document (docs/cli/README.md, "catalog --metadata").
4. To change a unit or remove an id: add a migration row with a reason, run `catalog_metadata_tool metadata-write <repo>`.
