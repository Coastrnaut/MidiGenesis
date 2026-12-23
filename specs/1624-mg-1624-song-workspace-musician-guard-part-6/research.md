# Research: MG-1624

- Decision: count distinct versions over every branch's history. Rationale: branches share versions before they fork; the global sequence
  number is not a count once cleanup (MG-389) removed versions. Alternative: `maxSequence()` (rejected for that reason).
- Decision: note on the error stream, counts in JSON. Rationale: keeps stdout and scripts unchanged, like the MG-830 MIDI report.
- Decision: no confirmation prompt. Rationale: an export only writes a copy; prompts break non-interactive use.
