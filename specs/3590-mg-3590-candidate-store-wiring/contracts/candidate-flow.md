# Contract: CandidateFlow (Qt-free)

| Call | Success | Refusals (song unchanged) |
|---|---|---|
| keep(proposal, details, source) | id; saved as mg.candidate/2 | candidate.unchanged, candidate.duplicate, regen.outside_scope, regen.lock_violation |
| list(song) | records with state, source, legacy flag | — |
| apply(id, approver, label) | reserve → workspace commit (base token) → confirm; new version id | candidate.unknown, candidate.altered, candidate.applied, candidate.reserved, candidate.sibling_approved, candidate.stale, candidate.orphan; commit failure → release |
| discard(id) | removed from list | candidate.unknown, candidate.approved |
| undo(id) | base restored as a new version; approval cleared | candidate.unknown, candidate.stale |
| reopen | records restored with the same ids; none applied; crash window resolved per research R2 | — |

MCP: candidate.create/list/discard map to keep/list/discard and return the record fields; no apply tool. AI callers
calling merge/promote: `mcp.tool.host_control_closed` unless the server was started with `--grant-merge`.
