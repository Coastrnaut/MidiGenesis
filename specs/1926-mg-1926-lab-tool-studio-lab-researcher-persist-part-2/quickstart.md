# Quickstart: MG-1926

1. Build `mg_oracle_metric_family`.
2. `mg_oracle_metric_family hand tests/oracles/metric_family/hand/planted_song.json` -> lines include
   `pitch.range_semitones\t7` and `pitch.class_entropy_weighted\t1.5`.
3. `ctest --preset agent-ninja-release -R "^governance\.oracle_independence$"` passes with "hand-checked planted value: 2/2".
