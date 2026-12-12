# Research: a time axis

- **Decision**: a display copy of the read model with places in time, 960 units per second. **Rationale**: the drawing, the
  hit tests, zoom and scroll work on one straight scale and stay unchanged; a quarter note at 120 beats a minute has 480
  units, as in most songs here, so both views start with a similar zoom. **Alternatives**: a curved scale inside the drawing
  code (every function would need it).
- **Decision**: places come from the exact tempo map in microseconds, rounded down. **Rationale**: both songs use the same
  rule, so the same second gives the same place. **Alternatives**: floating seconds (rounding differs after tempo changes).
- **Decision**: the beat axis counts quarter notes; songs with another resolution than the first keep the existing rule.
  **Rationale**: FR-007.
- **Decision**: a chosen place is translated back to the last tick that sounds at or before it, then to its bar.
