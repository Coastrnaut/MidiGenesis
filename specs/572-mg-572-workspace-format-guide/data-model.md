# Data model: MG-572 Workspace format guide

No database or file-format change. Entities used by the checker:

| Entity | Source | Fields |
|---|---|---|
| Migration | `src/workspace/schema/NNNN_name.sql` | number (from file name and `PRAGMA user_version`), file name, tables created, columns added |
| Guide migration row | guide table under `## Schema by migration` | number, file name, tables (code spans) |
| Menu path | guide text `Menu > Item` | path string, line |
| Command | `docs/round3/ux/keyboard.md` Command column; `inventory.json` action texts | path string |
| Cited test | guide text `` `name` `` matching a registered CTest name pattern | name, line |
| Link | Markdown relative link | target, anchor |

Validation rules: every migration has exactly one guide row with the same number and file name; the row's tables equal
the migration's created tables; no row names a missing migration; every menu path exists; every cited test is
registered; every link resolves.
