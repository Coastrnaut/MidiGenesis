# Research: MG-1440

- Decision: medians and most-frequent values. Rationale: robust to one odd file, readable, no fitting. Alternatives:
  means (pulled by outliers), learned priors (rejected by the AC: no model, no weights).
- Decision: key per file by the existing notes-only estimate, then the most frequent. Rationale: the same estimate the
  adherence report uses; declared key fields in MIDI files are often missing or wrong.
- Decision: the declaration is a required flag checked before any file is read. Rationale: AC fail condition; it cannot be
  verified, so the profile says "not verified".
- Decision: `generate` applies only tempo and key now. Rationale: they map to existing options; density and programs need
  generator changes outside this group (recorded for later).
