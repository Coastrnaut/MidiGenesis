# Research: Score dynamics marks (MG-3917)

- **Decision**: MusicXML `<wedge>` for hairpins, `<pedal line="yes">` for sustain and `<words>` for rit./accel., each in its own
  `<direction>`. **Rationale**: these are the standard MusicXML 4.0 direction types for these marks, and the exporter already
  writes `<dynamics>`, `<metronome>` and `<words>` directions the same way. **Alternatives**: `<sound damper-pedal>` only (not
  shown to a reader); slurs for swells (wrong meaning).
- **Decision**: place marks with the existing tempo placing rule (`flushTempi`, `<offset>` inside a note). **Rationale**: one rule
  for all directions; tempo marks already pass the structure check and read back. **Alternatives**: split notes at mark ticks
  (changes note bytes of every score with marks).
- **Decision**: a run's turning point belongs to both runs. **Rationale**: a swell up and down reads as `<` then `>` meeting at the
  peak, the usual way to write it. **Alternatives**: the peak only in the first run (the second run then starts one event late).
- **Decision**: thresholds 16 and one quarter note, from the parent clarification. **Rationale**: owner-approved scope; not tuned
  here. **Alternatives**: none considered.
- **Decision**: no reading of the new marks back into a song. **Rationale**: out of this part's scope. The reader already counts
  unknown direction marks as unread and reports no error.
