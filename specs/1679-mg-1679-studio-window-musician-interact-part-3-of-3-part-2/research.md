# Research: Energy target candidate

- Decision: deterministic velocity-then-density transform. Rationale: both terms of the measure (onsets per quarter,
  mean velocity) are raised directly and reproducibly; no AI path or spend. Alternative: regenerate the section with a
  generator (changes musical content, may lower energy, not reproducible across generator versions).
- Decision: cap every bar at the busiest bar's raw value before the change. Rationale: the shown values are relative to
  the busiest bar; passing it would rescale every other section and make "before/after" meaningless.
- Decision: split, not add, notes. Rationale: same pitches and rhythm positions keep the harmony; a split keeps the
  sounding span.
- Decision: refuse when nothing rose. Rationale: AC-2 asks for strictly higher measured energy.
- Decision: separate box, connected in StudioShell. Rationale: the Energy curve panel files are edited on another
  branch; a separate box keeps edits additive.
