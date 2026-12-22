# Contract: the W7-106 flow checker (test-internal)

Requests (one JSON-RPC line each, written only after the previous reply arrived):
1. `{"id":1,"method":"initialize",...protocolVersion "2025-11-25"}` then the notification `notifications/initialized`
   → reply id 1 with `result.serverInfo.name` and `result.protocolVersion`.
2. `{"id":2,"method":"tools/list"}` → `result.tools[].name` contains `song.read` and `song.propose`.
3. `{"id":3,"method":"tools/call","params":{"name":"song.read","arguments":{"include_score":true}}}` → not an error;
   `structuredContent.revision_token` non-empty, `branch` = `main`, `summary.notes` = 4, `score` non-empty.
4. `{"id":4,"method":"tools/call","params":{"name":"song.propose","arguments":{"base_revision":<token>,
   "score":<score with note 1 raised by 2>,"reason":"W7-106 flow"}}}` → not an error; `candidate_revision` starts
   `rev_`, `candidate_hash` 64 hex, `candidate_branch` not `main`, `base_revision` = token.
5. Close input → exit code 0 within 15 s; stdout has exactly the 4 reply lines.
6. Reopen → `main` token equals the token of step 3; the candidate revision is on a draft branch, author
   `agent:assistant`.

Failure reasons: `cannot start`, `reply timeout`, `bad reply`, `wrong reply: <what>`, `exit timeout`, `exit code N`,
`extra stdout line`, `main changed`, `candidate missing`.
