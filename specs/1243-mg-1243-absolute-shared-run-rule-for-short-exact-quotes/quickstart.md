# Quickstart: absolute shared-run rule

1. `ctest --preset agent-ninja-release -R "^core\.screen_shared_run$"` - two bars of a 64-bar reference: overlap < 0.35,
   run >= 8 notes and 8 beats, outcome hit; a one-beat overlap: clear; a run one note short: no run_hit.
2. `ctest --preset agent-ninja-release -R "^cli\.screen_shared_run$"` - quote_song.mgl against refs_long.json twice:
   identical bytes, outcome hit by run_hit, overlap below 0.35.
3. MG-669 tests pass with the regenerated golden.
