# Research

## R1 Key source
- Decision: track declaration index (the arrangement's track index) and the index of the first arrangement section
  with the same name.
- Rationale: stable under renames, shared by repeated sections as today.
- Alternatives: stable ids in the MGL text (not in the grammar today); a hash of the cell's settings (would reseed on
  every parameter edit, against AC-2's intent of keeping other cells and arguably the edited cell's seed).

## R2 Default
- Decision: keep `Name` as default (fixture hashes). Switching is a separate version decision.
