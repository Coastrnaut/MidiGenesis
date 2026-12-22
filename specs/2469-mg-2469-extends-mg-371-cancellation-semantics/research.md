# Research: MG-2469

- Decision: the stale check compares revision texts of the whole list (per list, not per command).
  Rationale: the palette's availability and reasons were computed for one revision; any later commit can change them.
  Alternatives: per-command "edits" flag (no reliable classification exists for every window command; rejected).
- Decision: the studio reads the revision from `ShellPresentation::revision()` (MG-392), the same revision-tagged view
  every entry point uses. Alternatives: reading the workspace service directly from the palette (wider coupling).
- Decision: late = candidate of a task listed as cancelled in the cancel record with `createdAt >= record.at`.
  Rationale: the record already names cancelled tasks and its time; candidates carry `createdAt`; nothing new is stored.
  Alternatives: a new `session.late_result` event (needs a write path in the candidate store; rejected as wider than the
  acceptance); store order across tasks (not exposed by the store).
- Decision: AC-2 is proved by a test over existing behaviour (the late candidate goes to its own candidate branch). The
  planted fault applies the late patch to the draft branch to show the test catches a mutation.
