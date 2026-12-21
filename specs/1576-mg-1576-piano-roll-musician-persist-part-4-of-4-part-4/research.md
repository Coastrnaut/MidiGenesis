# Research: MG-1576

- Decision: three-way merge on stable note ids (before, after, current). Rationale: ids survive moves and edits, so
  "the same note" is exact; a later change is detected as current != after for that id. Alternative: diff by
  pitch/time (rejected: a moved note looks like delete plus create).
- Decision: refuse whole on any conflict. Rationale: AC-4 forbids silent loss; partial undo would leave the passage
  half reverted. Alternative: keep later edits and skip conflicting notes (rejected: silent drop).
- Decision: overlap = same track, same pitch, time ranges intersect. Rationale: the roll treats that as a collision.
- Decision: target step = latest step at or before the history cursor whose before/after differ inside the scope.
- Decision: attached workspace refuses for now (`doc.ws.scoped_undo_unsupported`); the workspace service has its own
  revision history and would need a separate id.
