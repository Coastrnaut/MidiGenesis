# Research: MG-3577

## R1 - Where the write rule already holds
- Decision: the declared SideEffect is the source of the keeps label; the check reads registrations and role admission.
- Rationale: CandidateWrite tools already only store candidates (STEER inventory; role_tools.cpp admission).
  A check catches a future registration that breaks this.
- Alternatives: a run-time dispatch guard (rejected for now: registry and dispatch are shared files, rule 10; reported to lead).

## R2 - How a theme is tiled
- Decision: a cell's theme is the section override's theme, else the track's theme; replace_motif rewrites the
  ThemeStmt, so every cell resolving to it changes (transaction.cpp:180-204).
- Rationale: cloning the ThemeStmt and pointing one override at it limits the edit with no change to transaction.cpp.
- Alternatives: a per-cell motif op inside the transaction (rejected: changes the patch format, needs a version bump).

## R3 - Phrase use
- Decision: refuse cloning a cell that plays the theme through a phrase (`mgl.clone.via_phrase`).
- Rationale: phrases are shared too; cloning a phrase is a larger change; refusing keeps the result exact.

## R4 - AI provenance
- Decision: none here. MG-3573 (slot-3) owns the marking; extraProtected in the edit helpers is the seam.
