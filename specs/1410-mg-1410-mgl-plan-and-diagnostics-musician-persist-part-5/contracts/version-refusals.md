# Contract: version refusals checked by mgl.load.version_migration

| Input | Route | Code | Message must contain |
|---|---|---|---|
| text `MGL 2` | parseText | mgl.parse.unsupported_version | `supports MGL 1` |
| JSON `mgl_version` 2 | fromJson | mgl.schema.unsupported_version | `supports version 1` |
| JSON `mgl_version` 2, target 1 | migrateJson | mgl.migrate.newer_version | `up to MGL 1` |
| JSON `mgl_version` 3, target 2 | migrateJson | mgl.migrate.newer_version | `up to MGL 2` |
| JSON `mgl_version` 0 | migrateJson | mgl.migrate.unsupported_version | `never released` |
| JSON `mgl_version` "1" | migrateJson | mgl.migrate.bad_version | `integer` |
| JSON version 1, target 3, steps only to 2 | migrateJson | mgl.migrate.no_path | `from version 2` |

No refused input returns a document. Codes and messages are the existing ones (unchanged).
