# Data model: MG-1788

## MadeFolders (moved, unchanged)
| Field | Rule |
|---|---|
| made | folders this export created, outermost first |
| keep | false until the export succeeded; when false, the destructor removes them deepest first, only while empty |

## Destination per command
| Command | Destination | Existing destination code (exit 7) |
|---|---|---|
| midigenesis_ws export | the file --out | ws.cli.exists |
| midigenesis_ws album export | the folder --out | ws.cli.exists |
| studio export | files planned inside --out | studio.output.exists |
| studio album export | files planned inside --out | studio.output.exists |
| studio album export-lanes | files planned inside --out | studio.output.exists |
