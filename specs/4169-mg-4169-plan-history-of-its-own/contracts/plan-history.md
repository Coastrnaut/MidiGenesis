# Contract: plan history read (MG-4169)

- PlanEditor::list/load/save/reject/createAlternative/start fold the plan history from all records of the workspace's
  subject; the result does not depend on the number of other records.
- Read failure: `orch.plan.history_unreadable`, message "the plan history of this workspace could not be read (<code>:
  <message>); no plan is listed until it can be read". Nothing is written.
- Unreadable plan record: `orch.plan.record` (unchanged).
- Plan editor panel: a list error shows "Not done: <message>" in the status line (`planEditorStatus`); the plan box
  holds only "(new unsaved plan)".
- Test hook: `MemoryWorkspaceStore::failSubjectReadsForTest()` makes every later `eventsFor` return `ws.store.io`.
