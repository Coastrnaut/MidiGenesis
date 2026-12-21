# Research: MG-3050

- **Decision**: the state comes from the functions the acceptance already uses. **Rationale**: a second rule could say "fits" where the acceptance
  refuses. **Alternatives**: a dry run of the accept command (it records nothing then, but reports by refusal code only and stops at the first proposal).
- **Decision**: stale parts of a merge are a warning, not a refusal. **Rationale**: the limits of this feature forbid weaker refusals, and a new refusal
  would break merges that work today; the musician keeps the decision (constitution, human control). **Alternatives**: a new conflict kind.
- **Decision**: per part and bar, the notes of the merged song are looked up in the song merged into; when they are the same there, that is where they
  come from, else they come from the draft. Then the chords, key and metre of the bar are compared between that version and the merged song. **Rationale**: it finds both
  directions (new bass over new chords, new chords under an old bass) with one rule. **Alternatives**: only the draft's changed notes (misses the second).
- **Decision**: chords are compared by notes, bass, start and length. **Rationale**: "Bb" and "A#" are the same chord to a bass player.
- **Decision**: drum parts are compared by metre only. **Rationale**: they do not follow chords or key.
- **Limit**: a scoped proposal of the studio's own critique panel has its own check already (MG-1238/1239); this feature does not touch it.
