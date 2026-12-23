# Research: MG-4182

- **Decision**: "clean" = `chart::compileChart` of the chart part (from `SONG ` to the first "\n```"), credit "MG Chart", no
  SOUND programs, no reader Error, MIDI not empty; then the bar rule, FR-028 and FR-029. **Rationale**: research's check used
  `midi-export` (two.py, truth.py); the reader alone misses a PAT header swallowed into a comment (w486 shape).
  **Alternatives**: reader errors on the seam lines only (rejected: misses damage away from the seam).
- **Decision**: the reading with a break = left text without trailing spaces and tabs, "\n", right text (as two.py).
- **Decision**: more than two pieces: earlier seams as decided, later pieces as sent; the whole text must be clean at the end.
  **Alternatives**: try all combinations (rejected: 2^n, and research ruled "each seam alone").
- **Decision**: in a pattern with drum grid lines, the grid's bars 1..k count as present for the bar rule; BAR lines are still
  checked for repeats and steps back among themselves and for a gap beyond k (lead 2026-12-22).
- **Decision**: mixed dialect tries funk, then industrial; unknown is not read (held as today).
- **Decision**: a taken seam is not open for `factory accept-join` (the rule decided it); its record names the reading.
