# Contract: song.read over any branch (MG-2057)

Tool `song.read` (grant `score.read`, read only). Input: `branch` (optional, default `main`, pattern unchanged),
`include_score` (optional boolean). Output fields unchanged: `branch`, `revision`, `revision_token`, `plan_state`,
`summary`, `score` (only with `include_score`).

Behaviour:
1. The read is the shared workspace command `snapshot.read {branch}` run as the MCP host's assistant actor.
2. For any existing branch (main, draft, alternative) the answer is that branch's head: `revision`, `revision_token`,
   `plan_state` and `score` equal the command-line route's `snapshot.read` result for the same branch
   (`revision`, `token`, `planState`, canonical `score`).
3. An unknown branch: tool error whose code is the shared handler's error code; the command-line route gives the same code.
4. No read changes any branch head, revision, checkpoint or lock.

Test: `mcp.score_reader_draft` (fails when a draft name returns main's content or the routes disagree).
