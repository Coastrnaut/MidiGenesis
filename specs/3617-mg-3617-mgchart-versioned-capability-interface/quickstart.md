# Quickstart: validate MG-3617

1. Build mg_core_tests and midigenesis (agent-ninja-release, build token, below normal, -j 8).
2. `ctest --preset agent-ninja-release -R "^(catalog\.(f04_census|f10_metadata|f10_metadata_negative)|cli\.catalog_metadata)$"`
   Expected: `0 problems, snapshot fresh and compatible`, `metadata selftest: all N checks passed`,
   `ids reconciled one-to-one, 0 duplicates`, `catalog_metadata: view equals tests/catalog/metadata.json`.
3. `midigenesis catalog --metadata` prints the document (docs/cli/README.md, "catalog --metadata").
4. To change a unit or remove an id: add a migration row with a reason, run `catalog_metadata_tool metadata-write <repo>`.

## Re-verification (2026-12-18, slot-6, feat/mg-3615-3617)

Base: proto/1217 04e217e1b. Release build is clean. Every task T001-T019 was checked against the built code and ticked.

Results:
- The new `cli.catalog_metadata` passes (amendment 001 A3).
- `catalog.f10_metadata` passes: 293 entries, schema 1, 0 problems, snapshot fresh and compatible.
- These also pass:
  - `catalog.f04_census`;
  - `catalog.f10_metadata_negative`;
  - `cli.catalog`;
  - `catalog.cli_reachability`;
  - `catalog.integration`;
  - `mcp.chart_cli_parity`;
  - `core.experiment_entry_points`.
- Every test finishes within 120 s (SC-5).
- tests/catalog/metadata-migrations.json is still empty.

The catalogue census here reconciles registry ids against tests/catalog/fixtures.json. It is not a song census, and it
moves no number in Music's lane. Plan predecessor MG-3616 is still pending.
