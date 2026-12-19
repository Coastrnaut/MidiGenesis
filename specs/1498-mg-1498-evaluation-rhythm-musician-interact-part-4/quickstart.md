# Quickstart: MG-1498

Build and run the feature test from the slot root (through the build and test tokens):

```text
cmake --build --preset agent-ninja-release --target phase_step_check mg_core_tests
ctest --preset agent-ninja-release -R "ac04_phase_step_length_setting|minimalism"
```

Expected: `phase_step_check: OK`; for L = 1..4 the upper voice's offset changes only at group starts; the song text
with `PARAM step_bars = 3` reopens with 3 and regenerates the same notes; with no setting the notes equal the old rule
on seeds 1..20.
