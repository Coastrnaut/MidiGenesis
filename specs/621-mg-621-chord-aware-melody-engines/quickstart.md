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

## Amendment 2026-12-03 (sentence redesign)

5. `python -I .autonomy/evidence/MG-621/measure_snap.py` - phrase_sentence defaults snap 1: chord tones >= 0.85,
   recurrence >= 0.75; unit_bars 4 >= 0.85 / 0.7; the other four engines unchanged.
6. `python -I .autonomy/evidence/MG-621/measure_sentence_guards.py BUILD_DIR BASELINE_EXE` - per-song chord tones >= 0.82,
   every run's recurrence >= 0.70, snap-on mean >= snap-off mean - 0.02, max consecutive bar copies <= 1, and 0 snap-off
   differences against the pre-change binary.
7. `ctest --preset windows-msvc-release -R core.chord_aware_engines` - floors, design check (reuse, fragments, anti-loop).

## Amendment 2026-12-03, second (authored-lead snap)

8. `ctest --preset windows-msvc-release -R "core.authored_leads|core.ai_song_flow|catalog\."` and the same with
   `windows-msvc-core-release`: authored paths add `chord_snap = 1` to chord-aware lead engines only, explicit 0 kept,
   hand-written plan text identical, catalogue fingerprints unchanged.
