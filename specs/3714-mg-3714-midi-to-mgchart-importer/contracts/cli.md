# CLI: chart-import

`midigenesis chart-import FILE.mid --out SONG.mgchart [--dialect funk|industrial] [--report REPORT.json]`

- Reads FILE.mid (64 MiB limit), imports, writes SONG.mgchart atomically, prints the report JSON plus newline to
  standard output, and writes it to REPORT.json when given.
- Exit codes: 0 written; 2 usage (missing --out, unknown dialect, --out or --report naming the input); 3 input
  unreadable; 4 refusal (stderr `<code>: <message>`, report printed, nothing written); 6 write failure.
- `midi-export FILE.mgchart --dialect D` now reads charts up to 16 MiB.

Refusal codes: chart.import.parse_failed, no_notes, too_many_lanes, no_section_cut, too_large, roundtrip_mismatch.
Report-only codes: chart.import.controllers_dropped, pitch_bend_dropped, aftertouch_dropped, program_change_dropped,
sysex_dropped, text_dropped, meta_dropped, track_names_dropped, unterminated_note, unmatched_note_off,
release_velocity_dropped.
