# Data model (RP-171)

- **Finding**: id (F1..F17), section (R6 id), property (existence | provision | testability | contradiction | completability), evidence (path, commit or command), class (S feature-specific | T template-wide), fix (generator file and change), validator check (name or "none: feature-specific").
- **Sampled section**: R6 id, kind, predecessors, named tests, named files, consumed artefacts.
- A finding is closed when its fix is in the generator, the re-render no longer shows it and (class T) a validator check exists.
