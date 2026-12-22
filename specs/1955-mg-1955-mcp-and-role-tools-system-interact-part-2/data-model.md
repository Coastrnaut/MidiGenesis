# Data Model: MG-1955

## RoleToolBinding
| field | type | default | rule |
|-------|------|---------|------|
| branch | string | "main" | must name an existing branch (else mcp.roletools.branch); "main" = today's behaviour |

## BoundSongVersion (from boundSongVersion)
branch (name), revision (opaque id, rev_...), token (revision token), snapshot (orch::SnapshotPtr; null when the head
cannot be read as a project: core song tools are then not offered, as today).

## RoleToolRun additions
boundBranch (string), readRevision (string). Existing mainToken keeps the bound head's token (name kept for callers).

## Read note
`"read_from": {"branch": <name>, "revision": <id>}` on every successful song-reading result under a draft binding; a
non-object result becomes `{"read_from": {...}, "result": <text>}`.

## Identity
snapshotRead = "draft_branch" for song-reading and propose tools under a draft binding; "base" (main) and "stateless"
unchanged otherwise.
