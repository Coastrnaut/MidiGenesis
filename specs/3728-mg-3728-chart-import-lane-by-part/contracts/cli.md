# Contract: chart-import lane choice (MG-3728)

`midigenesis chart-import FILE.mid --out SONG.mgchart [--dialect funk|industrial] [--report REPORT.json]` (unchanged
options and exit codes: 0 written, 2 usage, 3 unreadable, 4 refusal, 6 write failure).

Report `mg.chart.import/1`, additive fields:
- `parts[]`: `track`, `track_name`, `channel`, `program`, `drum`, `notes`, `lane_from`, `lanes`.
- `diagnostics[]`: `{code, count, track}` for `chart.import.lane_by_program` and `chart.import.lane_by_order`.

Standard error, exit 0: `warning: chart.import.lane_by_order: <count> part(s) took a lane by order (no lane name, no
fitting program)` when that diagnostic is present.

MCP `chart.import_midi`: same chart and report as the core.
