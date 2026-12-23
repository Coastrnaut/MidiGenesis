# Research: MG-3953

**Decision 1**: The song server creates `WorkspaceSessions` without roots.
Rationale: read in the code: `src/cli_ws/mcp_main.cpp` never sets `ServerOptions::workspace`, so every session tool that it lists ends with
`mcp.workspace.unavailable`; `src/mcp/main.cpp:210` sets it but binds no song. Without this step no program can walk the chain.
Alternative: bind a song in the file server. Rejected: that server is documented as one that never opens a song workspace.

**Decision 2**: The song is an entry of `workspace.list_projects` with the root id `song`; `workspace.open_project` opens it.
Rationale: both answers already carry a free root id and name, so no schema changes and no tool is added.
Alternative: a new tool that opens the song. Rejected: one more tool for every assistant to learn.

**Decision 3**: The revision is fixed when the song is opened, together with its content; an entry not opened yet follows the song.
Rationale: the session then holds one consistent pair of token and music. When the song moves on, a new entry is offered; candidates of the
old entry keep the old token and are refused as stale.
Alternative: compare only the base revision of the call. Rejected: that is the planted fault of AC-2.

**Decision 4**: Two forms of the `song.propose` entry: score only (default) and score or candidate (song server).
Rationale: a role inside the studio has no session. A changed description or a session field would change its prompt and would make the tool
inadmissible for roles (`classifyTool` refuses a session field).
Alternative: one form and exceptions in the role bridge. Rejected: more places that must agree.

**Decision 5**: The candidate's score takes the same path as a parsed text.
Rationale: same envelope, same content hash, same lock check. A plan changed in the session is not attached, as with text.

**Decision 6**: Codes for the wrong ids are found in this order: this session's candidates, its discarded ids, other sessions, unknown.
Rationale: ids hold 128 random bits, so saying "another session" tells nothing to someone who does not already hold the id.
