# Contract: MG-2276 length report and stream check

## export_report.json (only with `--length-report` / BundleOptions::lengthReport)

Key "length", after the existing keys, fields as in data-model.md (keys sorted by the JSON writer). Without the option
the key is absent and the report bytes are unchanged.

## CLI

`midigenesis export FILE --dir DIR --length-report` prints, after the export_summary line:

`export_length: arranged_bars=<n> sounded_bars=<a>-<b> silent_lead_ticks=<x> silent_tail_ticks=<y> end_of_track_tick=<t>`

`sounded_bars=none`, `silent_lead_ticks=none`, `silent_tail_ticks=none` for a song without notes. `--length-report` with
`--out` is refused (exit 2) like the other bundle options.

## Library (Qt-free)

- `midi::compareEventStreams(const SmfFile& before, const SmfFile& after) -> std::vector<StreamChange>`
- `midi::untouchedStreamChanges(const std::vector<StreamChange>&, const std::set<int>& touchedTracks) -> std::vector<StreamChange>`
- `exporter::lengthReport(const Composition&, const midi::SmfFile& full) -> Json`

## Tests

- `backlog.r8_003.ac01`: driver `mg2276_length_report_check`, prints "mg2276_length_report_check: OK".
- `backlog.r8_003.ac02`: driver `mg2276_stream_diff_check`, prints "mg2276_stream_diff_check: OK".
