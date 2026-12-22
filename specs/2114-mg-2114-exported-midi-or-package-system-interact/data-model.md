# Data model: MG-2114

## Folder guard
| Field | Rule |
|---|---|
| name | "mg-export-" + 32 hex of sha256(full normalized folder path, ASCII case folded where the disk ignores case) |
| held by | one export process at a time; released when the handler returns or the process ends |
| dry run | no guard |

## Refusals
| Code | Exit | When |
|---|---|---|
| studio.output.busy | 7 | the guard is held by another export |
| studio.output.exists | 7 | a planned file exists, or appeared before placement, without --overwrite |
| studio.io.output | 3 | the guard cannot be created, or the save failed |
