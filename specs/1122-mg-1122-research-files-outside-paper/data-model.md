# Data model: MG-1122

- **Map row** (`map-rows.tsv`): `path`, `action` (move | merge | retire | keep), `target` (path or empty). Rows naming a registration file, a record or `deviations.md` are refused (routed to MG-1123/MG-1124).
- **Reader row** (`reader-table.tsv`): `path`, `reader` (`file:line` or `none`), `source` (`fixture:<tests path>` | `pin:<commit>:<path>:<sha256>` | `-`), `test` (CTest name or `-`), `before`, `after` (result strings; must be equal).
- **Protected set**: registration files, the 8 records, `deviations.md`, with sha256 at the base.
