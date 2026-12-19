# Research: MG-1471

## R1 Clash definition
- Decision: reuse `edit::isClash` (1 or 11 semitones modulo 12).
- Rationale: one definition across the product (selective regeneration already uses it). Alternatives: adding the
  tritone or the major second: rejected; they are common in tonal music and would flood the report.

## R2 Location of a finding
- Decision: the first tick both notes sound (max of the two starts); bar and beat from the time map; the section is the
  one containing that tick; each note's start section is recorded and the boundary flag is set when they differ.
- Rationale: the boundary case is exactly a held note against the next section's onset; naming both sections locates it.

## R3 Surface
- Decision: core API and text only (no CLI command in this feature), as for MG-1467.

## R4 Note names
- Decision: a local sharp-name helper (C4 = 60), the convention of the piano roll's names, so the analysis does not
  depend on GUI-side code.
