# Contract: take names and `studio export verify` (MG-3524)

`studio export --format mid --export-report --out D`: the report gains `take_sha256` (sha256 of song.mid). song.mid is
unchanged, with or without `--export-report`.

`midigenesis_ws studio export verify --file F [--json]` (no song needed; read-only, writes nothing)

Result: `{pair, reason (only when refused), midi_take, report_take (string or null), report}` where `report` is the
report's file name.

| exit | codes |
|---|---|
| 0 | pair same_take, no_report, unmarked_report |
| 2 | studio.usage.params (no --file) |
| 3 | studio.io.file (F unreadable), studio.io.export_report |
| 4 | studio.parse.midi (F is not a MIDI file), studio.parse.export_report (report not a JSON object) |
| 5 | studio.validation.export_pair_mixed (message names both takes) |

Test-only: `Host::ExportFaults::reportSave` fails the report save at that step.
