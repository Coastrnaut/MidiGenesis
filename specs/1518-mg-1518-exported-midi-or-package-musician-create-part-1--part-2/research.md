# Research: MG-1518

- **Decision**: move notes after the engine has played. **Reason**: there are many engines, and each voices chords in its own way; a step after
  them works for all and leaves them unchanged. **Rejected**: a new engine parameter (every engine would need it).
- **Decision**: CLOSE is a shape too, not "leave it". **Reason**: DROP2 is defined from the close position, so both need the same start.
- **Decision**: the shapes are those that the chord list already computed (`voiceChord` in src/mgl/harmony.cpp): OPEN, DROP2, DROP3, SPREAD.
