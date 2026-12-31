# Contract: workspace.commit_song and an older proposal (MG-4736)

Extends specs/3757-mg-3757-mcp-song-create-commit/contracts/session-song-tools.md. Input, output, capabilities and descriptions are
unchanged.

| Proposal made on | Caller names | Answer |
|---|---|---|
| the current revision | the current revision | committed (as before) |
| the current revision | another revision | `ws.service.stale` from the service (as before); the proposal is kept |
| an older revision | any revision | `ws.service.stale` with MG-4670's text; the proposal is kept |

The text on main is MG-4670's (specs/4670-mg-4670-commit-song-proposal-base): it names both revisions, says that nothing was stored and
names `workspace.open_song` and `workspace.revise_song` as the way on. The text below was this feature's own draft and is not in the product:

    ws.service.stale: the proposal was made on P and the song is now at C, so committing it would undo what changed since. Nothing was
    changed. Make the same change again with workspace.revise_song on C and commit that proposal

A refusal stores nothing: the song's revision, its history and the proposal stay as they were.
