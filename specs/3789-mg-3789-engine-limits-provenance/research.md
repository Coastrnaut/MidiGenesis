# Research: engine limits in two contexts

- **Decision**: the second situation is one fixed input: C major, I V vi IV, 100 BPM, 4/4, the section starts at bar 9 of a 16-bar song, register and seed as in the catalogue fixture.
  **Rationale**: it differs from the fixture in the things that change inside a song (key and mode, chords, position), and it stays reproducible. Finding 3 of `docs/lab/engine-cookbook.md` reports engines that pass alone and fail there.
  **Alternatives considered**: the limits over every preset's sections: hours of measuring and no single provenance. The register of each preset: two things change at once, so the limits could not be compared.
- **Decision**: the hint `fallbackHint` and the planner prompt keep the first measurement.
  **Rationale**: their texts are fixed by pinned hashes and by stored diagnostics.
  **Alternatives considered**: the stricter of the two: a new prompt version, for a later id if the comparison shows a need.
- **Decision**: the proof of the filled section uses the engines of finding 3: every `af_*` engine, `cpx_contrary_motion`, `vl_register_aware`, `vl_contrary_outer`, `cnf_fugal_exposition`, `expect_phrase_arch`.
  **Rationale**: the check of MG-636 compiles short sections and reads the warning, but it does not look at the notes in the section and covers the form engines only.
