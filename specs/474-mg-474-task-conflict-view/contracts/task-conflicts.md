# Contract: task conflicts (`midigenesis/orchestration/task_conflicts.h`, namespace `mg::orch`)

- `Result<TaskConflictView> buildTaskConflictView(ws::WorkspaceService&, SessionService&, const ws::SessionId&)` —
  errors orch.session.*, ws.*; damaged records become notes; stores nothing.
- `std::vector<std::string> changeOverlap(const std::vector<std::string>& a, const std::vector<std::string>& b)` — sorted
  shared items ("*" overlaps everything and is reported as "*"; "track:X" overlaps "X@n" and is reported as "track:X").
- `const std::vector<ConflictAction>& conflictActions()` — exactly compare, rebase, reject; `conflictActionName`.
- `TaskConflictActions(song, sessions, ids, clock)`:
  - `compare(a, b)` -> `CandidateComparison` (stores nothing).
  - `rebase(session, record)` -> `RebaseOutcome`; errors orch.conflicts.unknown (record not a candidate of the session),
    ws.service.read_only, cand.*, ws.*.
  - `reject(session, record, actor, rationale)` -> `ModeDecision`; errors orch.conflicts.not_waiting, the mode decision
    errors (orch.<mode>.not_permitted for agents and the system), ws.service.read_only.

## Panel (`src/gui/task_conflict_panel.h`)
Object names `taskConflictPanel`, `taskConflictOverlaps`, `taskConflictProposals`, `taskConflictCompare`,
`taskConflictRebaseA`, `taskConflictRebaseB`, `taskConflictRejectA`, `taskConflictRejectB`, `taskConflictResult`,
`taskConflictText`, `taskConflictStatus`.
