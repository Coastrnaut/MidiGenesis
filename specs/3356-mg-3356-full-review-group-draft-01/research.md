# Research: MG-3356

- **Decision**: Recompute the two melody notes in the row builder with the seam metric's rule (melody line = `analysis::melodyNotes`; section spans from `c.sections` startBar/bars through the time map; last onset in [before.start, B), first onset in [B, after.end)) and accept the attribution only when |first - last| equals the reported `seam.pitch_jump`.
  **Rationale**: the metric file is frozen; reproducing and cross-checking avoids naming a wrong track. **Alternatives**: add track names to SeamBoundary (rejected: frozen header).
- **Decision**: The track of a melody note is the first melody track (from `melodySource(c).tracks`, score order) that holds a note with that start and pitch. **Rationale**: melodyNotes keeps the highest note per onset; ties across tracks go to score order (spec edge case).
- **Decision**: Per-track density from the SMF view already read for the density step, SMF track index i+1 = score track i (compositionToSmf writes the conductor first, then every score track in order); the name is the score track name, or its role name when empty (the export's track name). **Rationale**: the per-track changes then sum exactly to `density_step_signed`.
- **Decision**: Audition bars are `max(1, bar - 1)` and `bar`, from the row's existing 1-based `bar`.
