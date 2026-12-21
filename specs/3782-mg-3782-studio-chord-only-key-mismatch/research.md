# Research: MG-3782

## R1. Estimate per span
- Decision: run `analysis::estimateKeyWith(copy, {mode NotesOnly})` on a copy of the song keeping only notes whose start
  lies in the span and whose track is pitched (not Drums/Percussion role, not channel 10).
- Rationale: the existing estimator, unchanged; notes-only mode never reads chords or the declared key, so the
  comparison is not circular.
- Alternatives: the shipped mode (reads the last chord root; would partly echo the declared harmony); a new estimator
  (not needed).

## R2. Mismatch rule
- Decision: strict: tonic differs, or major/minor class differs (scales classed by their third).
- Rationale: AC-7 asks a transposed copy to be flagged and a matching song not; relative major/minor counts as a
  different key, stated in the row text so nothing is hidden.

## R3. Where it shows
- Decision: a read-only text label in the Inspector dock, one line per row.
- Rationale: the Inspector is the studio's song detail view and already refreshes on every song change.
