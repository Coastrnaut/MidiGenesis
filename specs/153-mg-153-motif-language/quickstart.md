# Quickstart: MG-153 validation

1. `cmake --preset windows-msvc` and `cmake --build --preset windows-msvc-debug`
2. `ctest --preset windows-msvc-debug -R mgl` runs `test_mgl_motif` (golden identities, transform oracle, algebraic laws, phrases/recurrences, cycles, negative manifest, fuzz) and `core.mgl_standalone`.
3. Expected: all pass; identities equal `tests/fixtures/mgl/motif/golden.json`.
4. Core-only presets: `windows-msvc-core` configure, `windows-msvc-core-debug` build and test.
