# Research (MG-2888)

- Cause: `ArrangementTimelineView::rebuild` works the range out again after each change; its fingerprint is made from the whole song, so it differs after any edit, and
  `LayeredRollEditor::adoptShared` took another fingerprint for another choice.
- Decision: the shared selection counts choices; working a range out again does not count. Alternative: compare bars and tracks; rejected, choosing the same bars again would
  select nothing, and a deleted track would look like a choice.
- Decision: after a chosen range the roll publishes what it selected. Rationale: the shared notes were still those from before the range, and any later change of the shared
  selection would have brought them back.
- Callers that choose: timeline click, key and marker (`setScope`), motif occurrence (`studio_shell.cpp`), task region (`task_event_strip.cpp`). Callers that renew: the
  timeline's rebuild, `applyCarried` (change of branch).
