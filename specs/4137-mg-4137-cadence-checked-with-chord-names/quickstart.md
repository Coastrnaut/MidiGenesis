# Quickstart: MG-4137

Build (after the gate, through the token): targets `midigenesis mg4137_cadence_names_check direction_effects_check`.

1. `ctest --preset agent-ninja-release -R "mg4137|r8_366" --timeout 900` (through the test pool).
2. By hand: write `KEY C_MAJOR` + `HARMONY { C | Am | Dm | F; CADENCE AUTHENTIC }` (+ a track) to a.mgl;
   `midigenesis mgl validate a.mgl` -> exit non-zero with `mgl.harm.cadence_mismatch ... Dm -> F is not a cadence`.
3. `{ C | F | Bb | C; CADENCE AUTHENTIC }`: validate passes; `mgl effects` prints `goal not checked (Bb cannot be read
   in C major)` and `--json` has `"goal": "not_checked"`.
