# Contract: MCP `song.merge` and `song.promote` (MG-654)

Host: `midigenesis_ws_mcp --workspace DIR --grant-merge BRANCH`. Only then are the tools registered and
`project.mutate` granted; the workspace is opened as writer (exit 7 while held elsewhere).

## song.merge (project_mutation, project.mutate)
Input (closed): `from` (branch/revision/version, required), `into` (branch, required), `base_revision` (token, required
when `apply`), `apply` (bool, default false).

## song.promote (project_mutation, project.mutate)
Input (closed): `candidate_revision`, `candidate_hash`, `into` (required), `base_revision`, `apply`.

Output: the report of data-model.md (without `ok`).

Errors (isError, text starts with the code): `mcp.permission.denied` (no grant), `mcp.song.merge_target` (into differs
from the granted branch), `mcp.song.base_required` (apply without base_revision), `ws.service.stale`,
`ws.merge.conflicts` (structured result lists the conflicts), `ws.promote.hash`, `ws.promote.candidate`,
`ws.merge.nothing`, `ws.merge.unknown`, `ws.merge.locked` (change inside a locked region). Refusals write nothing. Commits are the person's (launch grant).
