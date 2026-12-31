# Research: A locked note stays in its track

- **Decision**: use the track match of the lock check. **Rationale**: one rule for "the same track"; it already handles tracks without a
  number and tracks of one name (MG-829). **Alternatives**: compare the track number only: fails for songs without numbers.
- **Decision**: refuse, don't put the note back. **Rationale**: ruling 296, and every other lock works so. **Alternatives**: repair in silence.
- **Decision**: name words in the result, not in the compiler. **Rationale**: the three other ways already say it themselves; a compiler
  message would say it twice there. **Alternatives**: a compiler diagnostic.
