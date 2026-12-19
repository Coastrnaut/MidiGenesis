# Contract: MCP session song tools

| Tool | Input | Output | Capabilities | Side effect |
|------|-------|--------|--------------|-------------|
| workspace.create_song | session_id, title, mgl | song_id, revision, summary | workspace.session, candidate.write | candidate_write |
| workspace.open_song | session_id, song_id | song_id, revision, mgl, summary | workspace.session, score.read | read_only |
| workspace.revise_song | session_id, song_id, base_revision, transaction | proposal_id, base_revision, diff | workspace.session, candidate.write | candidate_write |
| workspace.commit_song | session_id, song_id, proposal_id, base_revision | revision, summary | workspace.session, candidate.write | candidate_write |

summary = {title, tracks:[{name, notes}], notes}. Refusals: mcp.workspace.unknown_session, mcp.workspace.unknown_song,
mcp.workspace.unknown_proposal, mcp.workspace.too_many_projects, mcp.workspace.too_many_candidates,
mcp.workspace.invalid_plan, mcp.workspace.propose_only, transaction errors (lock refusals), ws.service.stale,
ws.service.noop. No property names a file, path, directory, root or actor.
