# Contract: `studio metrics batch` part mode (MG-3708)

```text
studio metrics batch --list LIST --all --out TABLE.tsv --part drums [--drum-map MAP.tsv] [--window-bars N]
                     [--jobs N] [--overwrite] [--json]
```

- `--part drums` is the only part. `--drum-map` and `--window-bars` need it; it refuses `--lead-lane-from`
  (studio.usage, exit 2). `--window-bars` is 1..64 (studio.usage, exit 2).
- MAP: `FROM<TAB>TO` lines, `TO` empty or `-` = drop; blank and `#` lines skipped; trailing CRs removed. A bad line or a
  repeated FROM: `studio.validation.drum_map` (exit 5), naming the line. Unreadable: `studio.io.drum_map` (exit 3).
- Table header in part mode:
  `file sha256 scorer_sha256 lead_track part window window_start_bar notes dropped_notes row_status <metric ids...>
  status:<metric ids...>` (tab-separated, LF).
- Rows: per file in list order; per window in window order. Failed file: one row, `error: io|parse|drum-part|window:
  <message>`.
- Summary (JSON envelope result): MG-3703 fields plus `part` and `partial_windows_skipped`; `drum_map_sha256` only with
  --drum-map, `window_bars` and `windows` only with --window-bars (absent, not null: one type per field in the catalogue).
  `rows` counts table rows; `scored` rows with status ok; `failed` the failed rows.
- Exit codes unchanged: 0, 1, 2, 3, 5, 7.
- Without the three options the command is MG-3703 byte for byte.
