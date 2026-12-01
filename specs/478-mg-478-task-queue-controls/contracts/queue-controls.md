# Contract: queue controls (`midigenesis/orchestration/queue_controls.h`, namespace `mg::orch`)

- `Result<QueueView> readQueue(SessionService&, const ws::SessionId&)` — errors orch.session.*.
- `std::vector<std::string> unfinishedDependents(const SessionView&, std::string_view key)` — transitive, queue order.
- `enum class QueueMove { Earlier, Later }`.
- `QueueControls(ws::WorkspaceStore&, SessionService&, ws::IdGenerator& = processIdGenerator(), Clock = {})`:
  - `Result<QueueView> move(session, key, QueueMove, expectedVersion, actor)` — one transaction (two task rows + event).
  - `Result<TaskTransition> retry(session, key, expectedVersion, actor, bool acknowledgeCharge, std::string reason = {})`.
  - `Result<TaskTransition> skip(session, key, expectedVersion, actor, std::string reason = {})`.
  - Every call: orch.queue.actor (not the person), ws.store.read_only, orch.queue.closed (completed/cancelled),
    orch.queue.stale (version differs), orch.queue.unknown (no such key), then the rule errors in data-model.md.
- Nothing sends a request, starts a task, changes an assignment or writes a song version.

Panel (`src/gui/queue_controls_panel.h`, `mg::gui::QueueControlsPanel(ws::WorkspaceStore&, SessionService&, ws::SessionId)`):
object names `queueControlsPanel`, `queueControlsList`, `queueControlsEarlier` (Ctrl+Up), `queueControlsLater` (Ctrl+Down),
`queueControlsRetry` (Alt+R), `queueControlsSkip` (Alt+K), `queueControlsAcknowledge`, `queueControlsReason`,
`queueControlsPreview`, `queueControlsStatus`, `queueControlsRefresh` (Alt+U).
