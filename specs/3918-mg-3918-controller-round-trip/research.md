# Research: Controller curves survive the MIDI file (MG-3918)

- **Decision**: compare against the song's stored (canonical) control order. **Rationale**: the piano roll keeps the controls
  canonical (by tick, then by kind, stable), and V3 writes program and control changes at one rank in the order they were added,
  then pitch bend and pressure. So a canonical song should come back in the same order. **Alternatives**: compare as sets (would
  miss a reordering, the very fault AC-3 names).
- **Decision**: the dense curve file is built in the test with `SmfFile`/`writeSmf`. **Rationale**: no committed binary fixture;
  the input is visible in the code. **Alternatives**: a fixture under tests/fixtures (another file to keep).
- **Decision**: planted faults on a copy of the read-back data. **Rationale**: proves the comparison is strong enough without
  changing product code. **Alternatives**: a product switch (not needed for a comparison test).
