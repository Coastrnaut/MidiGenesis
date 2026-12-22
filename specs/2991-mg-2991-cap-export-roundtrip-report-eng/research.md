# Research: MG-2991

- **Decision**: MIDI read-back uses `midi::readSmf` and `smfToComposition`, tracks with notes paired in order. **Rationale**:
  the plain reader is what `ws reimport` and the CLI use; the export writes one track per song track. **Alternative**: the
  song_open lenient path (adds guesses; rejected).
- **Decision**: articulations are `carried: false` for MIDI. **Rationale**: the SMF writer holds no articulation (grep of
  src/midi finds none). **Alternative**: infer staccato from length (a guess; rejected).
- **Decision**: loudness pairs only across dynamics levels. **Rationale**: the score writes eight levels (MG-1266), so two
  velocities of one level must read back equal; across levels the order must survive. Equal read-back across levels is a
  failure, which is what a score without dynamics gives (all 80).
- **Decision**: the test seam is the three-argument function (song, score text, MIDI bytes). **Rationale**: no test hook in
  product code; the test edits the written score.
- **Decision**: "ord." (ordinario) closes a legato run. **Rationale**: standard performance text; schema-valid `<words>`.
- **Decision**: matching by part, pitch and nearest start within a 1/32 note (ppq/8), as musicXmlLosses does.
