# Research: MG-3026

## R1 Run the same route without storing
Decision: split apply into `checkRerollArgs` (strategy, region, target, track and section override: lines 345-372) and a route step. The route step builds the result on a copy, the same way apply does: the context route calls regenerateRegion on a score copy; the transaction route copies the project and calls `mgl::applyTransaction`. Counts then come from the diff of the copy against the base. apply keeps calling storeCandidate/createCandidate as today.
Rationale: one code path for checks and results. Alternative considered: `mgl::previewTransaction` (the MG-159 dry-run). Rejected because it replaces generation with bookkeeping, so the note counts would not match apply.

## R2 Families
Decision: the family is the role group used by the convenience generators (melody; bass; drums = Drums and Percussion; chords = Chords, Piano, Pad and Strings; arpeggio), and "other" for any other role. A reroll touches one track, so one family changes; the other families present in the region are listed as unchanged.

## R3 Active parameters
Decision: list strategy (origin from ResolvedStrategy: explicit | recorded | role_default), seed (given), region (section or bars, given), context and context_section (only when true or given), guard_pad_bass (given, or recorded when the song stores it on), one_note_riff (only with the guard), and base_revision.

## R4 Write class
Decision: generator.preview is SideEffect ReadOnly, Produces dry_run, Keeps nothing, capability score.read. It is not in generateClassTools (it generates on a copy but keeps nothing; the MG-3577 check still holds).
