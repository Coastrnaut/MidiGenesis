# Research: MG-3776

- Decision: the song tempo is the first tempo point (bar 1). Rationale: MGL's first TEMPO sets the song tempo; the
  card already calls it "tempo X BPM". Alternatives: the brief's tempo (not known for an accepted plan); the most
  frequent tempo (surprising for short reprises).
- Decision: compare tempos at the card's printing precision (the `number()` text). Rationale: what the musician reads
  as equal is equal. Alternative: exact double equality (would call 96.0000001 an override).
- Decision: the metre-conflict rule is `mgl::themeBars(...)` returning a value for the cell's theme. Rationale: it is
  exactly the condition under which the compiler regroups (MG-1400), so the card never names a conflict that
  generation does not act on, nor misses one. Alternative: comparing the theme's METER with the plan's first METER
  (misses mid-song metre changes, names conflicts in sections that match).
- Decision: an invalid plan (no timeline or arrangement) gives no conflict list. Rationale: the validator reports such
  plans; the card must not fail.
