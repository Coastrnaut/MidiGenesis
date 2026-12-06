# Data model: MG-878

## Migration note
| field | type | rule |
|---|---|---|
| from_format | string | `mgproj`, `midi`, `mgl`, `journal` (legacyFormatName of the primary source) |
| from_version | string or null | mgproj `formatVersion N`; midi `smf format N`; null when not recorded |
| to_schema | integer | workspace schema version (kSchemaVersion) |
| dropped | integer >= 0 | dropped items of the primary source plus the journal |

`LegacyRead.sourceVersion` (string, empty when not recorded) feeds `from_version`.
