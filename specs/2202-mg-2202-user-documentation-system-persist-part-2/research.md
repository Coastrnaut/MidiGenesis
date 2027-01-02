# Research: A patch that fails leaves the song unchanged

- **Decision**: record the earlier work as it stands; build nothing. **Rationale**: both kinds of patch work on a copy that
  replaces the song in one step after the last directive, so the place of the failure doesn't matter; the tests confirm it.
  **Alternative**: a fixed case for each place of a PATCH statement; the random patches reach those places already.
- **Decision**: count both kinds of patch. **Rationale**: the row says "any directive of a patch", and T20 names tests of
  both. **Alternative**: PATCH statements only; that would leave out what an AI proposes.
