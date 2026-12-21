# Contract: song start state (mg_core, composer)

- `Composition songStartState(const SongBrief&)`: as data-model.md.
- `std::string songStateHash(const Composition&)`: SHA-256 hex of the canonical song JSON.
- `Status checkSongStart(const Composition& start, const SongBrief&)`: ok, or
  `composer.start.carried_notes` ("the start state holds N notes from a prior song"),
  `composer.start.carried_material` (chords or motifs), `composer.start.structure` (anything else differs).
