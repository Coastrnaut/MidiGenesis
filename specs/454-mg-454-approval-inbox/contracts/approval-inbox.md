# Contract: approval inbox (`midigenesis/orchestration/approval_inbox.h`, namespace `mg::orch`)

- `DurableSessionStage stageForTaskKind(TaskKind)`, `int stageOrder(DurableSessionStage)`.
- `Result<ApprovalInbox> buildApprovalInbox(ws::WorkspaceService&, SessionService&)` — open sessions only; unreadable
  sessions become `notes`; errors ws.store.*.
- `ApprovalInboxActions(song, sessions, ids, clock)::decide(item, choice, actor, rationale)` — person only
  (orch.<guided|collab|auto>.not_permitted), orch.inbox.gone (no longer waiting), orch.inbox.choice (revise on a
  milestone), then the mode decision errors (e.g. ws.service.stale for a moved base: nothing stored).
- `Result<CandidateComparison> compareCandidates(song, a, b)` — `b` empty compares with the base; orch.inbox.compare
  when bases differ; cand.* for unknown candidates; stores nothing.
