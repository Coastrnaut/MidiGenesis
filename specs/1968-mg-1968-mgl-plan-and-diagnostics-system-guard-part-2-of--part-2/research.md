# Research: MG-1968

- **Decision**: A separate schema `mg.brief_form/1` rather than new fields in `midigenesis.brief/1`. **Rationale**: the
  brief/1 reader refuses unknown fields and is a pinned public contract; a section range and a length tolerance are new
  concepts. **Alternative**: extending brief/1 (contract change for every reader).
- **Decision**: Tempo compared in microseconds per quarter note. **Rationale**: the song stores tempo that way, so
  "exactly" has a precise meaning. **Alternative**: a BPM tolerance (would let 120.4 pass as 120).
- **Decision**: Declared key, not the notes-only estimate. **Rationale**: the form check is about what the song states;
  the notes-only verdict exists (MG-1054) and can be ambiguous.
- **Decision**: Default length tolerance 10% of the target. **Rationale**: a song "about three minutes" ends within
  about 18 s; the brief can state its own tolerance.
