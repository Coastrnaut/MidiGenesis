# Research (MG-2888)

- Cause: `ArrangementTimelineView::rebuild` works the range out again after each change; its fingerprint is made from the whole song, so it differs after any edit, and
  `LayeredRollEditor::adoptShared` took another fingerprint for another choice.
- Decision: the shared selection counts choices; working a range out again does not count. Alternative: compare bars and tracks; rejected, choosing the same bars again would
  select nothing, and a deleted track would look like a choice.
- Decision: choosing a range empties the shared notes, and the roll adopts shared notes only when they changed. Rationale: inspector and AI actions prefer notes to a range, so
  a roll that hands on its part would turn "Bars 1-2" into "8 notes in 1 track" (ruling 406); and notes from before the range must not come back.
- Decision: a repeated choice counts like the first. Alternative: set the range's notes; rejected, they include tracks that the roll does not edit, and the inspector would
  change those.
- Callers that choose: timeline click, key and marker (`setScope`), motif occurrence (`studio_shell.cpp`), task region (`task_event_strip.cpp`). Callers that renew: the
  timeline's rebuild, `applyCarried` (change of branch).
