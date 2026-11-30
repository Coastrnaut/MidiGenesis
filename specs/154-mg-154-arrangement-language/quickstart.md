# Quickstart: MG-154 validation

1. `cmake --preset windows-msvc` and `cmake --build --preset windows-msvc-debug`
2. `ctest --preset windows-msvc-debug -R mgl` runs `test_mgl_arrangement` (reference five-minute plan vs oracle, overrides, energy curve, channels, skeleton roundtrip, negative manifest, fuzz) and `core.mgl_standalone`.
3. Expected: all pass; the reference plan ends at 288,000 ticks = 300.000000 s with seven distinct roles.
4. Core-only presets: `windows-msvc-core` configure, `windows-msvc-core-debug` build and test.
