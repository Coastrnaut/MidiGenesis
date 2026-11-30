# Research: MG-206 Harmony specialist

## Decision 1: progression source

- **Decision**: catalog hp_* harmonic maps (MG-227) through `GeneratorRegistry::builtin()` with registry defaults.
- **Rationale**: the maps already encode root-motion families, cadences and applied dominants with documented
  provenance; reusing them keeps one implementation and lets candidates differ by family.
- **Alternatives**: `theory::generateProgression` grammars (fewer families, genre-specific); a new chord grammar
  (duplicate logic).

## Decision 2: voicing validity rule

- **Decision**: FR-002 (>= min(3, tones) pitches, chord tones only, root present, upper adjacent gaps <= 12,
  register respected).
- **Rationale**: chord-tone completeness and spacing are the textbook four-part rules; Huron (S002) derives spacing
  and doubling rules from perception, Tymoczko (S014) measures movement. The rule checks what a regenerated track
  plays, so it is independent of the engine that produced it.
- **Alternatives**: the MG-226 enumerator's rules (includes a low-interval limit that pad engines do not follow;
  would make the check engine-specific).

## Decision 3: evaluation by dry run

- **Decision**: `mgl::applyTransaction` on a copy of the snapshot project, then `lockViolations` and voicing checks.
- **Rationale**: the state applies the same transaction, so the candidate reports exactly what approval yields; the
  shared state is never touched.
- **Alternatives**: predicting voicings with the voice-leading optimiser (would not match the regenerated notes).

## Decision 4: modulation

- **Decision**: plan revision adding MGL MODULATE plus pivot/V/I bars from `theory::planModulation`.
- **Rationale**: MG-159 transactions cannot add modulations; plan revisions are compiled over the current score by
  MG-202 with the independent lock invariant. Pivot chords are motivated by shared regions of neighbouring keys
  (S008), used only as a rationale.

## Sources

S002, S008, S014, S016 (register). No progression, voicing table or corpus is copied.
