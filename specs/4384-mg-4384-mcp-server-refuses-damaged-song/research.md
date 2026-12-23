# Research: MG-4384

## R1 Where the check lives

- Decision: a new function `ws::recheckBeforeWrite(HealthGuardedStore&, SqliteWorkspaceStore&)` in mg_workspace_qt
  (include/midigenesis/workspace_qt/write_check.h). On main its body is that of `midigenesis_ws`: the store's integrity
  problems give ok, problems or unknown, then `guard.recheck(state)`, which also checks free space.
- Rationale: `midigenesis_ws_mcp` may link only mg_mcp and mg_workspace_qt (src/cli_ws/CMakeLists.txt:33), so it cannot
  call `wscli::recheckForWrite` (mg_ws_cli, MG-4050 on fix/history-damage) or the file-local `guardIntegrity` in ws_cli.cpp.
- Alternatives: link mg_ws_cli into the server (refused by the link guard and widens the server); copy the four lines into
  mcp_main.cpp (two copies drift, the reader's fault returns).
- MG-4050 merge: its history check (`ws::historyProblems`, mg_core) moves into this function, and `wscli::recheckForWrite`
  calls it; written as a task. Until then the history part is absent on main (spec edge case).

## R2 Start or refuse

- Decision: start, give no write grant to the song, refuse song-writing tools (clarification 1).
- Rationale: AC-2 asks for reading with the grant; a client with nothing would only see "server exited".

## R3 Which tools are refused

- Decision: tools named `song.*` whose side effect is `candidate_write` or `project_mutation` (song.propose,
  song.propose_change, song.compose_draft, song.merge, song.promote), checked in the server before the tool runs.
- Rationale: they are the ones that reach the song's store. Other candidate tools write in-memory sessions, not the song.
  The guarded store (R4) is the backstop for any write the list misses.

## R4 Recheck before each write

- Decision: the service runs over a `HealthGuardedStore`; `songWriteCheck` calls `recheckBeforeWrite` before each
  song-writing tool. The guard's gate refuses any store write while the state is not ok.
- Rationale: `midigenesis_ws` checks once per command, and a long-running server is many commands.

## R5 Same words

- Decision: the refusal text is `CODE: message; action` exactly as `guard.recheck` returns it, which is what
  `midigenesis_ws command` prints after `error: `. The test compares the two on one planted song.
