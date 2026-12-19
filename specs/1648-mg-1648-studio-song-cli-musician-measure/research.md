# Research: motif discovery

- **Decision**: literal repeats only (pitch, onset offset from the figure start, duration all equal).
  **Rationale**: the acceptance asks for a literal repeat; transposed and varied repeats are the carried research items
  MG-1884..1886. **Alternatives**: interval-based matching (finds transposed motifs but over-reports scales).
- **Decision**: the melody line (highest note per start) of each part. **Rationale**: same line as MG-1647; chords
  would otherwise multiply figures. **Alternatives**: every note (chord parts produce noise).
- **Decision**: ostinato = three or more places, each starting on the note right after the previous place ends.
  **Rationale**: an A A pair is a common motif statement (call and repeat); three back-to-back is a pattern.
  **Alternatives**: a time-gap threshold (depends on tempo and is less exact).
- **Decision**: search lengths from 8 down to 4 and mark covered notes, so the longest figure wins and its sub-figures
  are not listed again. **Alternatives**: report all lengths (redundant output).
- **Decision**: `tagged` true only when every note of a place has a motif tag; a figure's `tagged` true when any place is
  tagged. Both shown so untagged discovery is visible.
