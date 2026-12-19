# Research: MG-1496

- **Decision**: apply controls to fresh candidates before the collision rule. **Rationale**: the collision rule only
  shortens or drops notes, so every limit met before it still holds after; locks and the scope check stay the last word.
  **Alternatives**: pass limits into every engine (rejected: 250+ engines, no shared contract); post-filter the committed
  track (rejected: would touch kept notes).
- **Decision**: range folds by octaves, else leaves out. **Rationale**: keeps the engine's pitch class and rhythm (the
  same rule the MG-1062 hard register uses); a range narrower than an octave may have no octave of a pitch class.
- **Decision**: drop by position strength (beat 2, half beat 1, other 0), then onset, then pitch. **Rationale**: keeps
  the pulse when thinning; deterministic.
- **Decision**: busyness as a fraction of the bar's sixteenth positions. **Rationale**: independent of meter and of
  note count (density covers counts).
- **Decision**: drums skip the range. **Rationale**: drum pitches are instruments.
