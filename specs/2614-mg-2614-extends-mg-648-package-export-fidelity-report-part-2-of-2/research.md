# Research: MG-2614

- **Decision**: one matching rule for every format (MG-2991's). **Rationale**: counts compare across formats.
- **Decision**: the block is always written. **Rationale**: AC-4 asks the bundle to hold it; MG-2319 already changes the
  report in this batch. **Alternative**: opt-in (rejected: AC-4).
- **Decision**: per-track files paired by index, each compared with its own track as a one-track song. **Rationale**: the
  bundle writes `tracks/NN_name.mid` from track NN.
- **Decision**: the test checker lives in the test. **Rationale**: the planted faults are report edits; the product writes
  the counts, the test proves they are complete and consistent.
- **Decision**: overlaps counted in the read-back file (emitted incidence), not in the song.
