# Contracts: MG-252 Catalog integration

## CLI

- `midigenesis catalog` — unchanged: one line per strategy (`id<TAB>category<TAB>vN<TAB>name`), then `N strategies`.
- `midigenesis catalog <id>` — exit 0; lines `id=`, `name=`, `version=`, `category=`, `roles=` (comma list),
  `provenance=`, `param=<name> min=<v> max=<v> default=<v>` (one per parameter), `fixture_sha256=<64 hex>`,
  `notes=<n>`. Unknown id: `error: unknown strategy '<id>'`, exit 5.
- `midigenesis generate ... --strategy ROLE=ID[,ROLE=ID...]` — assigns strategies to roles via the compose
  request override. Unknown role or id, or malformed item: `error: [cli.strategy] ...`, exit 5. A role outside the
  preset is added to the song (existing compose semantics).

## Library (`midigenesis/generators/catalog_integration.h`)

```text
kCatalogStrategyTarget = 250
catalogCategoryVocabulary() -> sorted list of category names
isCatalogId(s), isCatalogParamName(s) -> bool
validateCatalogMetadata(registry, target = 250) -> list of CatalogGap (empty = complete)
```

## Tool (`catalog_tool`)

- `catalog_tool <docs/catalog dir>` — unchanged (fixtures.json + strategies.md).
- `catalog_tool integration-check <repo root>` — exit 0 and prints `catalog integration: N strategies (target 250), 0 gaps, report fresh`; otherwise exit 1 with each gap on stderr.
- `catalog_tool integration-report <repo root>` — writes `docs/catalog/integration.md`.
- `catalog_tool integration-selftest` — exit 0 and prints `integration selftest: all N defects detected (otherwise `integration selftest: FAILED, k of N defects detected`)`.
