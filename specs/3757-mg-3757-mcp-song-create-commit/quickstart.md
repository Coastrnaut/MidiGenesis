# Quickstart: MG-3757

1. Start `midigenesis_mcp --root <dir> --grant candidate.write`; `workspace.open_session`.
2. `workspace.create_song` with an MGL brief -> song_id, revision.
3. `workspace.revise_song` with a transaction against the revision -> proposal_id.
4. `workspace.commit_song` -> new revision; `workspace.open_song` shows it.
5. `ctest --preset agent-ninja-release -R mcp_session_song_mg3757`.
