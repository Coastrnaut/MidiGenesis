# Quickstart: MG-3953

`ctest --preset agent-ninja-release -R "^mcp\.propose_candidate$|mcp_song_workspace|ws_host|toolsafety|mcp_role|ws_stdio_flow|test_mcp_workspace|interface_index"`: all pass.

By hand, with `midigenesis_ws_mcp --workspace DIR --grant-propose`:

1. `workspace.open_session`, `workspace.list_projects`: the song is listed with the root id `song`.
2. `workspace.open_project`, `evolve.refine_keep`: a candidate id comes back.
3. `song.read` gives the revision token; `song.propose` with the token, the session and the candidate id gives a draft branch.
4. Approve it in the studio; the notes are those of the candidate.

Contract: [contracts/song-propose.md](contracts/song-propose.md).
