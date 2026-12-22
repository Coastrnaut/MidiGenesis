# Contract: take names and `studio export verify` (MG-3524)

`studio export --format mid --export-report --out D`: song.mid gains the take text (data-model); the report gains
`take_sha256`, `midi_sha256`. Without `--export-report` nothing changes.

`midigenesis_ws studio export verify --file F [--json]` (no song needed; read-only)

Result: `{pair, midi_take (string or null), report_take (string or null), midi_sha256, report_midi_sha256 (string or null), report}`
where `report` is the path name of the report it read (file name only).

| exit | codes |
|---|---|
| 0 | pair same_take, no_report, unmarked, unmarked_report |
| 2 | studio.usage.params (no --file) |
| 3 | studio.io.file (F unreadable), studio.io.export_report |
| 4 | studio.parse.midi, studio.parse.export_report |
| 5 | studio.validation.export_pair_mixed (message names the reason and both takes) |

Test-only: `Host::ExportFaults::reportSave` fails the report save at that step.
