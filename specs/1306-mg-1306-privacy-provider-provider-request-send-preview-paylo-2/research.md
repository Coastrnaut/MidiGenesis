# Research: MG-1306

- **Decision**: treat the song's chord list as harmony content in bars where only private harmony tracks sound.
  **Rationale**: the chord list can carry exactly what the private part plays (it is often estimated from those notes,
  MG-1602); the conservative reading follows the security rule of the runbook. **Alternatives**: always share the chord
  list (leaks the private part); withhold the chord list whenever any private track exists (removes shared harmony too).
- **Decision**: a fixed statement instead of a generated one. **Rationale**: a fixed sentence cannot carry a guess.
  **Alternatives**: a summary of the private part (exactly the invented-claims fault).
- **Decision**: the marker from a separate local-only step. **Rationale**: if it were built into the context it could be
  serialized; a separate step makes "never on the wire" structural. **Alternatives**: a `local` flag in the context JSON
  (one bug away from being sent).
- **Decision**: a local copy of the harmony roles with an equality test. **Rationale**: src/ai includes no orchestration
  header today; the test keeps the two lists equal. **Alternatives**: include orchestration from ai (a new module edge).
