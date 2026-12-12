# MG-748 counterfactual critique fixtures

What this is: the frozen fault-to-metric mapping and fixtures of the counterfactual critique tests.
How to run it: nothing to run here; the counterfactual critique tests read them (run with `ctest --preset
windows-msvc-release`).

- `mapping.json`: the frozen fault-to-metric mapping table (fault list version 1). Its sha256 over these LF bytes is
  frozen in `src/orchestration/critique_counterfactual.cpp`; the harness refuses any other table. Changing it needs a
  new MG id and a new fault list version.
- `answer-key.json`: hand-built scoring cases for the pure pair scorer (mention, persistence, exact random-locator
  baseline, points away); each expected value was worked out by hand from the formula in the file's note.
- Fault classes (planted in memory only, never written): register_collision, off_key_notes, leap_insertion,
  density_spike, flattened_velocity, bass_non_chord_tones; sizes 2 and 8 bars.
