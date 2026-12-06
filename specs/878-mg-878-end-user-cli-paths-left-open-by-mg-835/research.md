# Research: MG-878

- **Where the files come from.** Decision: `openWorkspaceDirectory` (writable) takes the lock and creates
  `workspace.sqlite` on first open; compose reaches it with any folder. Rationale: confirmed in src/cli_ws/ws_cli.cpp
  `openForWrite` (line ~472). Alternative: delete the files after a failure; rejected (cleanup after the fact races with
  a real concurrent opener and still changes a missing folder into an empty one).
- **Which codes.** Decision: reuse `ws.cli.not_found` / `ws.cli.not_workspace` (both map to exit 3 in
  `studio::exitCodeFor`). Alternative: a new `ws.cli.no_workspace_write` code; rejected (no new code needed).
- **midi-export.** Decision: same rule as `cmdExport` (line ~275): `io.*` read errors exit 3, everything else 4.
  Rationale: docs/cli/README.md and the R6-061 table list 3 for I/O.
- **Source version.** Decision: mgproj `formatVersion` (always 1 for readable projects), SMF `format`, none for MGL and
  journal (the plan grammar has no version field). Alternative: hash or file date; rejected (not a version).
