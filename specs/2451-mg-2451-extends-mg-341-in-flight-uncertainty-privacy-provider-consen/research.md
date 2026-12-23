# Research: MG-2451

- R1 States: `classifyOutcome` (request_journal.cpp) already maps intent -> never_sent, uncertain -> unknown, failed +
  incomplete -> response_incomplete; recovery turns dispatched into uncertain. Decision: no state change; prove per state
  after reopen. Alternative (a new persisted column) rejected: the states are already persisted.
- R2 Reopen: `WorkspaceService::open` on the same `MemoryWorkspaceStore`, then `RequestJournal(store).recover()`.
- R3 Status note: an overload of `connectionStatusText` keeps every existing caller byte-identical; the host passes the
  count from `pendingDecisions` (unknown + response_incomplete). Alternative (a field in ConnectionStatus) rejected: it
  would change the status sequence numbers and announcements.
- R4 Child: the refusal path of `resolve` looks up the journal entry whose retry_of is the attempt (read only).
