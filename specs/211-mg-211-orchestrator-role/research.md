# Research: MG-211 Orchestrator role

## Decision 1: instrument constraints

- **Decision**: reuse the MG-030 instrument table (range, polyphony, articulations, GM program) and its
  `checkInstrument` rules; resolve plan instrument, then program within the role, then role default.
- **Rationale**: one source of instrument knowledge in the project; values are documented as playable estimates.
- **Alternatives**: a new orchestration table (rejected: duplicate data, no better source in the register).

## Decision 2: layers, masking and doubling

- **Decision**: four layers by role; masking when an accompanying track's median pitch is within 3 semitones of the
  foreground's; doubling when 75% of the smaller part's notes coincide in onset and pitch class.
- **Rationale**: S060 (McAdams et al., orchestral grouping effects) describes how concurrent grouping fuses parts that
  share onsets and register, and segregates parts separated in register; S002 (Huron) gives the streaming basis.
  Coincident onsets in the same pitch class are the simplest symbolic cue for doubling (fusion), proximity of
  register for masking. Thresholds are original defaults, not perceptual measurements.
- **Alternatives**: spectral masking models (rejected: audio-level, out of scope for symbolic MIDI).

## Decision 3: generation

- **Decision**: candidates from the registered orchestration texture (`ot_*`, MG-246), instrument idiom (`ii_*`,
  MG-247) and voice-leading (`vl_*`) strategies supporting the role, filtered by the same checks as the review.
- **Rationale**: those strategies already encode texture roles and idiomatic constraints; filtering keeps guarantees
  exact.

## Decision 4: metrics

- **Decision**: report `arrangement.register_collisions` and `texture.register_occupancy` from the metric registry for
  each candidate's dry-run score, as descriptive context only.

## Sources

S060, S002 (register); MG-030 instrument table (project data, playable estimates). No recordings or artist styles.
