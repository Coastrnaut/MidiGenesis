# Contract: REAPER report schema 2 and comparator output

## Report additions (written by tools/daw/reaper_import_check.lua)
```json
{
  "schema_version": 2,
  "tracks": [{"items": [{"is_midi": true, "midi": {
    "note_list": [{"channel": 0, "pitch": 60, "velocity": 90, "start_ppq": 0, "end_ppq": 240,
                   "start_qn": 0.0, "end_qn": 0.5, "muted": false}],
    "event_list": [{"kind": "cc", "channel": 0, "number": 1, "value": 10, "ppq": 0, "qn": 0.0},
                   {"kind": "pitch_bend", "channel": 0, "value": -4096, "ppq": 480, "qn": 1.0}]
  }}]}]
}
```
All schema 1 fields are unchanged.

## Comparator (`mg_repo_check daw-reaper-reports RUN_DIR [--write]`)
- Schema 1 (no `schema_version` or 1): output and `comparison.json` exactly as before.
- Schema 2: after the existing lines, `<file>: notes_exact agree|DIFFER[ - diffs]` and
  `<file>: controls_exact agree|DIFFER[ - diffs]`.
- Difference text (joined by "; "):
  - `<track>: file note missing in host: ch C pitch P vel V start Q (tick T) end Q (tick T)`
  - `<track>: host note not in file: ch C pitch P vel V start Q end Q[ muted][ off grid]`
  - `<track>: file event missing in host: <kind> ch C[ num N] value V at Q (tick T)`
  - `<track>: host event not in file: <kind> ch C[ num N] value V at Q[ off grid]`
  - `<track>: schema 2 report has no note list` / `... no event list`
  - `<track>: ... and N more` after 20 lines per track and check
- Unknown schema: `<file>: unsupported report schema N` (counted as an unexplained disagreement).
- Division > 500000: `<file>: division D too fine for the 1e-6 QN tolerance`.
- Exit 0 when nothing is DIFFER, else 1 (unchanged).

## CTest
- `daw.reaper_schema2_exact`: prints `reaper schema2 exact: OK (agree + 7 planted + 2 malformed)` on success.
- `daw.reaper_schema1_unchanged`: passes on `daw_reaper_reports`-style "unexplained_disagreements=0" and exit 0.
