# Research: MG-1624

- Decision: count distinct versions over every branch's history. Rationale: branches share versions before they fork; the global sequence
  number is not a count once cleanup (MG-389) removed versions. Alternative: `maxSequence()` (rejected for that reason).
- Decision: note on the error stream, counts in JSON. Rationale: keeps stdout and scripts unchanged, like the MG-830 MIDI report.
- Decision: no confirmation prompt. Rationale: an export only writes a copy; prompts break non-interactive use.
- Decision (2026-12-31): the revision graph gives the versions. Rationale: `history()` ends at 1000 versions and misses other branches.
- Decision (2026-12-31): damaged drafts are found through the checkpoints that name them. Rationale: the studio writes an empty start
  mark at each opening, so the newest checkpoint does not show the older damaged one.
- Decision (2026-12-31): no sentence that nothing else is there. Rationale: briefs, prompts and settings are never counted, and a person may
  delete the folder after reading the note.
