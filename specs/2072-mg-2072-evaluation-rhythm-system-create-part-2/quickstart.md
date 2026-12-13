# Quickstart: MG-2072 AC-4

Tests (deferred to the final test run): `ctest --preset agent-ninja-release -R "^(engines\.drum_feel|cli\.mgl_drum_feel_flag|test_mcp_rhythm)$"`

By hand: `midigenesis mgl compile plan.mgl --out plain.mid --seed 2` and the same with `--drum-feel 60 --out feel.mid`. Only the drum
tracks differ.
