# Research: MG-1684

- Decision: a journey transition `songEmptied()` called by the page when the composition has no notes. Rationale: the
  journey owns the next action; the page only reports facts. Alternative: hide buttons in the page (rejected: the
  status text and the journey would disagree).
- Decision: no transition back to Created when notes return. Rationale: the page cannot know the notes are the created
  song (an undo could restore anything); the brief state is always safe and honest.
- Decision: the clipping check uses `clipFindings()` (MG-371/MG-552 clip scan) on the page at 1280 x 720.
- Already met: next-action table and brief retention (MG-394/539 tests `gui.simple_mode.*`).
