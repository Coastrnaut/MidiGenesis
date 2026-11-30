# Data model: MG-185

- **WorkspaceConfig**: `roots` (absolute existing local directories, not a drive root, not UNC), `limits`.
- **WorkspaceLimits**: maxSessions 8, maxOpenProjects 16, maxCandidates 32, maxListedProjects 500, maxDepth 4,
  maxProjectBytes 1 MiB, maxCompiledNotes 200 000.
- **Session**: `id` `^s_[0-9a-f]{32}$`; `projects` (id → ProjectEntry); `open` (id → OpenProject); `candidates` (id → Candidate).
- **ProjectEntry**: `id` `^p_[0-9a-f]{32}$`, `rootId` `r1..rN`, `name` (root-relative, `/`-separated), `file` (canonical, server
  side only).
- **OpenProject**: `project` (MGL plan + compiled score), `revision` (`r1-` + 64 hex).
- **Candidate**: `id` `^c_[0-9a-f]{32}$`, `projectId`, `baseRevision`, `revision`, `diff` (notes added/removed/modified, tracks
  and sections changed), in-memory `project`.
- Lifecycle: open_session → list_projects → open_project → candidate.create* → candidate.discard* → close_session (all state
  dropped). Error codes: `mcp.workspace.{bad_root, unknown_session, unknown_project, not_open, unknown_candidate, unavailable,
  too_large, invalid_plan, transaction_refused, too_many_sessions, too_many_projects, too_many_candidates}`.
