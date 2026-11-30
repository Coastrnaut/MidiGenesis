# Quickstart: MG-155 validation

1. `cmake --preset windows-msvc` and `cmake --build --preset windows-msvc-debug`
2. `ctest --preset windows-msvc-debug -R mgl` runs `test_mgl_patch` (oracle, outside-region invariance, MIDI roundtrip + validation, lock refusals, negative manifest, 1,000 random patches) and `core.mgl_standalone`.
3. Expected: all pass; the composition is identical outside every patched region.
4. Core-only presets: `windows-msvc-core` configure, `windows-msvc-core-debug` build and test.
