# Research: A damage message names the version and its date

## R1 Version number
- Decision: `RevisionRecord.sequence` (global to the workspace, strictly increasing, store.h:62).
- Rationale: stable across branches and reopenings; already stored; no new counting.
- Alternatives: position in one branch's `history` (differs per branch; rejected); position among all revisions counted
  at report time (changes when a revision is deleted; rejected).

## R2 Listing the versions
- Decision: walk every branch head through all parents (`StoreReader::branches`, `revision`), collecting each revision
  once.
- Rationale: the store has no "all revisions" call; a walk reaches every committed version that any branch can show.
- Alternatives: a new store method (changes the store interface owned by many; rejected).

## R3 Names
- Decision: expose the service's existing fold of naming events (`activeNames`, service.cpp:273) as a public free function;
  names of the newest version in the order given.
- Rationale: same names the person sees in `versions`; works without opening a WorkspaceService (which may itself fail on
  the damage).

## R4 Where the words are appended
- Decision: `ws_cli` `refuse()` (every command refusal; read-only store open from the song directory, as `openReadOnly`),
  `validate`/`health` problem lines starting with `ws.blob.`, `studio_core.cpp` `fail` (the `studio` command on
  `--project`), the MCP song tools' error replies (R6), the `command` answer, `StudioDocument::attachWorkspace` error returns after the store opens.
- Rationale: these are the single exits of each surface; codes and exits are computed before the words are added.
- Alternatives: change the store's own message (no version knowledge there, and it would change stored-text tests;
  rejected).

## R5 Damage codes
- Decision: codes starting `ws.blob.` or `ws.envelope.`; the hash is the first 64-hex-digit word of the message.
- Rationale: exactly the codes `exitCodeFor` maps to validation for stored-object damage (studio_core.cpp:259).

## R6 MCP
- Decision: `midigenesis_ws_mcp --workspace DIR` binds one stored song (src/cli_ws/mcp_main.cpp) and serves the song tools
  (src/mcp/tools/song_workspace_tools.cpp); their errors get the words where a tool turns an error into a reply (one
  helper over the bound service's store), so FR-001's MCP place is that server.
- Correction 2026-12-23 (independent reading of 30c79867be): this decision first said the MCP songs are in memory only
  and that MCP reaches stored songs through the studio tools over `studio_core`. Both were wrong: `studio::run` is called
  only by `midigenesis_ws studio` and the studio core host, and no MCP server calls it. The `studio_core` change covers
  the `studio` command only.
