# Research: MG-1486

- **Decision**: a separate report, not a hard-gate change. **Rationale**: the hard gate's verdicts and reason lists
  feed goldens and the compile path (MG-618); adding polyphony failures would change verdicts of existing songs.
  **Alternatives**: extend `hardGate` (rejected: changes verdicts and goldens); add a field to `InstrumentProfile`
  (rejected: aggregate initialisations across the codebase and the frozen table entries).
- **Decision**: hand span 14 semitones (a major ninth) per hand, two hands, keyboard instruments only.
  **Rationale**: a ninth is the common comfortable reach quoted for adult pianists; larger reaches (tenths) are not
  general. Recorded as a playable estimate, like the table's ranges. **Alternatives**: 12 (too strict for common
  ninth voicings), 16 (accepts tenths few players reach); guitars (fret stretch is not a pitch span; not checked).
- **Decision**: greedy hand grouping from the lowest pitch. **Rationale**: for covering points on a line with
  intervals of fixed length, the greedy left-to-right cover is minimal, so "hands needed" is exact.
- **Decision**: sounding = start <= t < start + length, positive lengths only, the MG-030 `checkInstrument` rule.
