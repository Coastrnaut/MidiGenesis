# Quickstart: MG-252 Catalog integration

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -R "catalog|cli"
# core-only
cmake --preset windows-msvc-core
cmake --build --preset windows-msvc-core-debug -j 16
ctest --preset windows-msvc-core-debug -R "core|catalog"
```

Expected: `catalog.integration` prints `catalog integration: 292 strategies (target 250), 0 gaps, report fresh`;
`catalog.integration_negative` prints `integration selftest: all N defects detected (otherwise `integration selftest: FAILED, k of N defects detected`)`; `catalog.cli_reachability`
prints `catalog_reachability: 292 ids ok`.

Manual: `midigenesis catalog arp_up`; `midigenesis generate --preset ambient --strategy lead=contour_arch --out x.mid`.
Regenerate the report after an intended catalog change: `catalog_tool integration-report <repo root>`.
