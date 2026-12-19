# Research: MG-1495

- **Decision**: move accents by changing velocities in a copy, not note times. **Rationale**: "accent grid shifted"
  is where the loud notes fall; moving notes would change the rhythm, not the accents. **Alternatives**: rotate notes
  in time (rejected: a different feature), a global accent template (rejected: ignores each part's own pattern).
- **Decision**: per-track, per-meter pattern of mean velocity at each sixteenth position; delta = pattern(s - N) -
  pattern(s). **Rationale**: keeps each note's own deviation from its position's mean (humanised velocities survive),
  and a flat pattern gives no change.
- **Decision**: render with `audio::render` (built-in oscillators). **Rationale**: offline, deterministic, already the
  preview path of the core; FluidSynth/DAW renders are optional integrations outside the core.
- **Decision**: refusal code `audition.empty` for a song without notes.
