# Quickstart: validating MG-621

Prerequisites: slot configured (`cmake --preset windows-msvc`, `cmake --preset windows-msvc-core`).

1. Build: `cmake --build --preset windows-msvc-release -j 16`; `cmake --build --preset windows-msvc-core-release -j 16`.
2. Regression check: `ctest --preset windows-msvc-release -R "core.chord_aware_engines|catalog\.|core.mgl_standalone|test_catalog|test_melody_search|test_mgl|test_mcp_generators|cli.mgl_examples_drift"`
   and `ctest --preset windows-msvc-core-release -R "core.chord_aware_engines|catalog\.|core.mgl_standalone"`.
   Expected: all pass; catalogue fixture fingerprints unchanged.
3. Lab acceptance: `python -I .autonomy/evidence/MG-621/measure_snap.py` (four `*_E` songs x 3 seeds x 5 engines,
   `chord_snap = 1`). Expected: each engine mean strong-beat chord tones >= 0.85 and motif recurrence >= 0.7; the folk
   song compiles with `search_cadence_target; PARAM phrase_bars = 3`.
4. Refusal: a plan with `PARAM length = 4.5` fails `midigenesis mgl validate` with `mgl.sem.param_integer`.
