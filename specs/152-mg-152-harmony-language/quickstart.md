# Quickstart: MG-152 validation

1. `cmake --preset windows-msvc` and `cmake --build --preset windows-msvc-debug`
2. `ctest --preset windows-msvc-debug -R mgl` runs `test_mgl_harmony` (fixtures vs oracle, transposition -11..+11, lock boundaries under mixed meter, negative manifest, locked-chord refusal, fuzz) and `core.mgl_standalone`.
3. Expected: all pass; spans in `tests/fixtures/mgl/harmony/oracle.json` equal the resolved spans; historical MGL tests unchanged.
4. Core-only: `cmake --preset windows-msvc-core`, `cmake --build --preset windows-msvc-core-debug`, `ctest --preset windows-msvc-core-debug`.
