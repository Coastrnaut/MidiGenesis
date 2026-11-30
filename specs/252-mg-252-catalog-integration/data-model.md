# Data model: MG-252 Catalog integration

- **StrategyInfo** (existing, unchanged in this feature): id, name, version, category, roles, description,
  provenance, params (name, min, max, def, description).
- **CatalogGap**: `id` (strategy id or `*` for catalog-wide), `kind` (`metadata` | `vocabulary` | `parameter` |
  `count` | `duplicate` | `run` | `fixture` | `mgl` | `profile`), `detail` (human-readable).
- **Category vocabulary**: sorted list of 36 strings; membership required.
- **Integration report** (`docs/catalog/integration.md`): total vs target; counts per category and per role;
  path table (catalog list, CLI describe/run, CLI compose, MGL semantic, MGL compile, MCP generator.run, studio);
  genre-profile references (profiles, distinct strategies referenced, gaps); gaps found and fixed; gap list
  (must be empty).

Validation rules: see spec FR-001..FR-006. A strategy is counted towards the target only when it has no gap.
