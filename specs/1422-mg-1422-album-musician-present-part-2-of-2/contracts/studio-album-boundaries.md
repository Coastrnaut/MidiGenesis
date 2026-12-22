# Contract: studio album boundaries

`studio album boundaries --track ID [--select N] [--around BARS] [--out DIR] [--overwrite] [--album TOKEN] --json`

- Reads the song version of album track ID (side effect read; with --out also writes one MIDI file outside the
  project). Never changes the song or the album.
- Result: outcome `reported` (no selection) or `selected`; `album` (revision summary), `track`, `report`
  (mg.boundary_report/1, see data-model.md), `selection` (PlayRange, only with --select), `excerpt` (file name and
  sha256, only with --select and --out), `note`.
- Errors: ws.album.none (exit 7), studio.usage.track (missing or unknown track), ws.album.export_track (no song version),
  studio.usage.select (--out without --select), analysis.boundary.select, analysis.boundary.around,
  studio.io.output, studio.output.inside_project, studio.output.exists.
