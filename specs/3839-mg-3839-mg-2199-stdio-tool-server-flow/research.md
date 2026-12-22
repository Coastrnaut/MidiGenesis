# Research: W7-106 stdio tool server flow (MG-3839)

## R1 Which server program
- Decision: `midigenesis_ws_mcp` (src/cli_ws/mcp_main.cpp), the song-workspace stdio host with `song.info`,
  `song.read`, `song.history` and, with `--grant-propose`, `song.propose`.
- Rationale: W7-106 names the song workspace tool server; the legacy `midigenesis_mcp` has its own stdio tests.
- Alternatives: the in-process server harness of `mcp_song_workspace_check` (not end to end, no process, no exit).

## R2 How to plant faults
- Decision: reuse the MG-968 stand-in `mcp_buffering_standin` (tests/scripts/standins) in the `mg_core_tests` runner:
  `relay-empty=song.read`, `relay-error=song.propose`, `eof`, `relay-hang` (25 s after input closes), `relay-noise`
  and the faithful `relay` as the control.
- Rationale: the stand-in already exists for exactly this purpose and is never registered as a test itself.
- Alternatives: mutating replies inside the checker (would not prove the checker reads the real process output);
  a new stand-in (duplicate code).

## R3 Interactive talk and bounds
- Decision: `QProcess`, write one line, then `waitForReadyRead` in a loop until a complete line with the expected id
  arrives or 20 s pass; after closing the write channel, `waitForFinished(15000)`, then `kill()` of that process only.
- Rationale: piping a whole file hides buffering hangs (the `eof` mode); 15 s is under the 25 s planted hang, so the
  hang is caught, not waited out.

## R4 Workspace fixture
- Decision: `openWorkspaceDirectory(dir, ...)` and `WorkspaceService::create`, commit one track of four notes on
  `main`, then let the opened workspace go out of scope (lock released) before the server starts.
- Rationale: the same calls as `test_r6_ws_promote_merge.cpp`, no command-line step needed.

## R5 Runner and registration
- Decision: `mg_test_program(mg_qt_tests ws_stdio_flow ...)`, compile definitions with the paths of
  `midigenesis_ws_mcp` and `mg_core_tests`; environment PATH with the Qt bin folder, `QT_QPA_PLATFORM=offscreen`,
  `QT_PLUGIN_PATH`. Not RUN_SERIAL: own temporary folder, no port, no shared file.
