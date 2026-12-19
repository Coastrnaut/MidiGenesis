# Quickstart: MG-2057

Build and run the check (agent slot, through the build and test tokens):

```text
cmake --build --preset agent-ninja-release --target mcp_score_reader_draft_core_check mcp_song_workspace_core_check
ctest --preset agent-ninja-release -R "^(mcp\.score_reader_draft|core\.mcp_song_workspace_standalone)$"
```

Expected: both pass; `mcp.score_reader_draft` prints `mcp_score_reader_draft_check: OK` after checking that the draft read
shows the draft's notes, both routes agree on branch, revision, token, plan state and score, an unknown branch gives one
error code on both routes, and no branch head moved. See [contracts/song-read-draft.md](contracts/song-read-draft.md).
