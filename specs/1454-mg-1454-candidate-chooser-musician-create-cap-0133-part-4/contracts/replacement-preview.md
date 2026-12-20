# Contract: approval inbox replacement preview (MG-1454)

`Result<ReplacementPreview> ApprovalInboxActions::previewReplacement(const InboxItem& item, const TaskActor& actor)`

1. `actor` must be the person (`orch.inbox.not_permitted` otherwise).
2. `item` must be a patch (`orch.inbox.not_stale` for plans and milestones).
3. The item is re-read with `buildApprovalInbox`: not waiting any more -> `orch.inbox.gone`; waiting but not stale ->
   `orch.inbox.not_stale`.
4. MG-365 `rebaseCandidate(task, reads {}, IngestScope(task role, task region), stored, head of the session branch)`.
   Rebased -> kind offered, `replacement` = new record hash. Conflict -> kind refused with the reasons. Both recorded.
5. `ReplacementPreview::text()`: "replacement <12> waits on version #N" or "refused: <kind> <detail>; ...".

`Result<std::vector<std::pair<std::string, std::string>>> rebasedPairs(ws::WorkspaceStore&, const ws::TaskId&)`: every
(original, replacement) of the task's `candidate.rebased` records, oldest first.

Inbox listing: `InboxItem::replacedBy` / `replaces` from `rebasedPairs`; `text()` appends "replaced by <12>" and
"replaces <12>".

Panel: button `approvalInboxReplace` "Preview replacement (Alt+P)", enabled only for a selected stale patch;
`previewReplacementSelected()` returns true when offered, re-reads the list, selects the replacement and states the
outcome in the status line; a refusal is kept as `lastRefusal()` like a refused decision.
