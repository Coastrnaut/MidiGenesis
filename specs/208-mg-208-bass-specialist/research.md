# Research: MG-208 Bass specialist

## Decision 1: collision rule

- **Decision**: a bass note collides with an overlapping note below MIDI 60 on another pitched (non-drum) track at
  the same pitch or at a semitone pitch-class interval. Octave doublings are allowed.
- **Rationale**: McAdams et al. (S060) group orchestral effects by auditory fusion and masking, and Huron (S061)
  discusses voice denumerability in homogeneous timbres. Unisons and semitone clashes in the low register blur the
  bass line. The rule is a conservative symbolic flag, not a perceptual claim.
- **Alternatives**: any interval smaller than a third (too strict for walking lines); a spectral model (out of scope,
  no audio).

## Decision 2: bass and kick relationship

- **Decision**: alignment means an exact shared onset, and a flam means a kick start within a thirty-second note of
  a bass onset but not on it.
- **Rationale**: groove studies (S020, S025) link coordinated low-frequency events to groove. Near-misses smear the
  attack. A shared onset is the simplest exact symbolic criterion.

## Decision 3: candidates

- **Decision**: catalog bass strategies (bass_*, tresillo_bass, bi_*) through MGL `adjust_track` +
  `regenerate_phrase` dry runs. Register violations and collisions are hard filters; harmony and kick measures
  rank the rest.
- **Rationale**: the state applies exactly the same transaction, and locks are enforced by MGL and checked by the
  MG-202 invariant.

## Sources

S020, S025, S060, S061 (register). No transcribed bass line or artist style.
