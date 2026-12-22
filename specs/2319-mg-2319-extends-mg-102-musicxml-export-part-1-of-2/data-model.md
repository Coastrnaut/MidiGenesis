# Data model: MG-2319

## Interchange (export_report.json `interchange`)
| Field | Type | Rule |
|-------|------|------|
| level | string | `none`, `structure` or `read_back`: the last check passed in that order |
| structure.run | bool | true when a score was written |
| structure.issues | int | count of structure issues (the list stays in `musicxmlStructure`) |
| read_back.run | bool | true when a score and its song were given |
| read_back.ok | bool | the score was read back without error |
| read_back.notes / kept / losses | int | from the read-back loss report; 0 when not run |
| read_back.error | string | reader error code when not ok, else empty |
| schema | string | always "not checked by the product" |

## Performed offset
- `attack` (ticks, integer, non-zero) on the first written piece of a note: performed start minus written start.

## Score reimport
- MidiReimport gains `kind` (`midi` or `musicxml`). The LegacyRead of a score: format `musicxml`, file name, SHA-256 of the
  bytes, dropped = not-read findings (`musicxml.<kind>`), warnings = notation findings.
