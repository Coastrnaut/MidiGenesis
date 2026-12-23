# Contract: song.propose with a candidate (song server only)

Input, closed schema:

| Field | Needed | Meaning |
|---|---|---|
| `base_revision` | always | the revision token from `song.read` |
| `score` | one of the two ways | the changed score as text |
| `session_id` and `candidate_id` | the other way, always together | a candidate made from the song in this session |
| `reason` | no | one line |

Output: as before.

Refusals, in this order, nothing stored:

1. `ws.service.read_only`
2. `mcp.song.propose_input`: both ways, neither way, or half of the pair
3. `mcp.workspace.unavailable`, `mcp.workspace.unknown_session`
4. `mcp.song.candidate_discarded`, `mcp.song.candidate_other_session`, `mcp.workspace.unknown_candidate`
5. `mcp.song.candidate_not_from_song`
6. `ws.service.stale`: the message names the start revision and the current one
7. the refusals of a proposal by text, among them `ws.service.locked` with the locked material

`workspace.list_projects` on the song server: one more entry, `root_id` `song`, for the current revision of the main branch.
The entry of `song.propose` that the roles inside the studio get is unchanged.
