# Research: Expression strategies shape the notes of an existing part

## R1. Separate path or refactor
- Decision: a separate shaping function; the generating strategies stay as they are.
- Rationale: the strategies' legato rule (end at the next onset) is wrong for a part with chords (zero durations),
  and any refactor risks moving bytes of the MG-248 fixtures.
- Alternatives: refactor `expressionStrategy` to call the shaper on its base line (byte risk).

## R2. Durations under timing maps
- Decision: map the note end with the same rule as the onset; duration = max(1, new end - new start).
- Rationale: the maps fix bar lines (x = 0 and x = 1 map to themselves), so ends at bar lines stay put and notes keep
  their relative length; chords keep positive durations.

## R3. Order of the result
- Decision: note i of the result is note i of the input.
- Rationale: callers can match shaped notes to their originals (ids are kept too).
