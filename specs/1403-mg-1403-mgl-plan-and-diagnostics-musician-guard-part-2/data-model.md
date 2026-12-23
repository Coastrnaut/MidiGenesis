# Data model: MG-1403

No new types. Inputs read by the rules:

- `TrackStmt.density`, `TrackStmt.overrides[k].density` and `.section` (plan AST).
- `ArrangementCell` (track, section, engine, muted): the material each track plays in each section.
- `SectionStmt.energy`, `.energyTo` and `ArrangementSection` (name, startBar, bars).
- `PatchStmt` (from, to): bars with written notes.

Output: `Diagnostic` warnings (existing type) with message, JSON path and source location of the directive:

| Rule | Path | Message (start) |
|------|------|-----------------|
| track DENSITY | /tracks/i/density | `track T: DENSITY has no effect (...)` |
| IN DENSITY | /tracks/i/overrides/k/density | `track T in S: DENSITY has no effect (the section ...)` |
| section ENERGY | /sections/i/energy | `section S: ENERGY has no effect (no track plays the section and no PATCH note falls in it)` |
