# Research: DAW qualification and claims (MG-1091)

## R1 - Tracked summaries
- Decision: `tests/daw/evidence/<host>-<yyyymmdd>-v<N>.json` (`mg.daw.summary/1`), written by the comparator after a
  run; raw reports local in `.autonomy/evidence/MG-1091/`, named by sha256.
- Rationale: `.autonomy/evidence` is gitignored, so today's check has no data on a clean clone (F22 note §2).
- Alternative: commit raw reports (rejected: size and profile paths).

## R2 - Check and claim rule
- Decision: `mg_repo_check daw-support --generate|--check`; plain-word claim rule outside the marker region; version
  gate on `kSmfExportVersion` (3).
- Alternative: free-text review only (rejected: AC06 needs a mechanical check).

## R3 - Existing REAPER report check
- `governance.daw_reaper_reports` (tests/repo_check/batches/r6-280.cmake) reads `.autonomy/evidence/MG-104`; repoint
  to `tests/daw/evidence/` and report `not run` when empty. The version 2 history rows are imported from the MG-104
  comparison.json files as two summaries.

## R4 - Ableton
- Manual for Round 8 (F22 §9.4); Live's Object Model cannot read programs, controllers or the tempo map
  (daw_reports.cpp:20-22): these are listed as unreadable.

## R5 - Pack text
- Product cannot read docs; a compiled-in `{exportVersion, hosts}` list in production_midi.cpp; the check compares it
  with the generated table. Handoff text: open the export folder; no drag-and-drop or Open in REAPER (OD-R8-12).
