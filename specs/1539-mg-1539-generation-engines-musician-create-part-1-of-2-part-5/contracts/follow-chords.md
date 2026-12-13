# Contract: chord-following mode

- `bool isLeadEngine(const StrategyInfo& s)`: true when `s.roles` contains `TrackRole::Lead`.
- `Result<std::vector<Note>> runFollowingChords(const GeneratorRegistry& reg, const std::string& id, StrategyInput input, const RandomStream& seedStream)`:
  1. `reg.info(id)`; an error is returned as is.
  2. If the strategy declares `chord_snap`, `input.params["chord_snap"] = 1`.
  3. `reg.run(id, input, seedStream)`; an error is returned as is.
  4. `snapStrongBeatsToChordTones(notes, input.ctx, input.low, input.high)`; return the notes.
