# Research: MG-2592

- Decision: new descriptive fields beside `TrackChordFit`, not inside it. Rationale: `melodyChordFitByTrack` feeds registry
  song metrics (and `midigenesis analyze` melodyChordFit); changing it would change values the CHART can read. Alternative:
  extend the struct (rejected: evaluation rule).
- Decision: section key from `sectionCadencesLocalKey`. Rationale: already deterministic and modulation-aware (MG-2035).
- Decision: RELATIVE as a third follow mode. Rationale: the MGL already carries a per-track mode word after the harmony
  name; a new keyword family would cost more grammar. Alternative: chord-tone syntax in THEME notes (larger grammar change).
- Decision: the reference chord is the start-key tonic triad. Rationale: matches TRANSPOSE's reference; a theme written in
  the key reads naturally.
- Not needed: research or owner ruling (no metric or CHART change).
