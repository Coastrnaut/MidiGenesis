# Quickstart (MG-4736)

Build `mg_core_tests`, then:

    ctest --preset agent-ninja-release -R "^(mcp\.mg4736\.|core\.mcp_session_song_mg3757)"

- `mcp.mg4736.older_proposal_refused`: A and B on one revision, A committed, B refused whichever revision is named, A's change still in
  the song, the same call refused again in the same words, history unchanged.
- `mcp.mg4736.proposed_again_commits`: the advice of the refusal is followed; both changes are in the song.
- `mcp.mg4736.current_proposal_commits`: one proposal commits as before; the same one again is unknown and stores nothing.

Fault to put back: remove the comparison from `commitSong`. `older_proposal_refused` must fail.
