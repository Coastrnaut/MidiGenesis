# Research: the bass role from the register

- Decision: the rule runs after the song is built, not inside `inferRole`. Rationale: it needs all notes of all tracks and must know whether
  another bass exists; and `smfToComposition` is also the reader of the scoring tools, whose results must stay repeatable. Alternative: a flag
  on `smfToComposition`; rejected, it would add a second behaviour to the plain reader.
- Decision: the middle pitch, not the average. Rationale: one high fill does not move it.
- Who hashes the role: `toJson` of the song contains it, so the score hash of a newly imported file differs when the rule applies. Stored
  versions are not read again, so no stored hash changes.
