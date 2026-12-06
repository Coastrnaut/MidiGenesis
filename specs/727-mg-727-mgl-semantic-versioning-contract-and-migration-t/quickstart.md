# Quickstart: MG-727

From the slot root (agent presets):

1. Build: `cmake --build --preset agent-ninja-release` (through the build token).
2. Count: `ctest --preset agent-ninja-release -N -R "^(core\.r6_mgl_version_corpus|governance\.r6_mgl_grammar_diff|core\.r6_mgl_migration_registry)"` -> Total Tests: 3.
3. Run the same regex without -N: 3/3 pass.
4. Diff two grammars: `build/windows-msvc-ninja/Release/mg_repo_check mgl-grammar-diff --old A.json --new B.json`.
5. Re-record after an intended change (contract §Update): `mg_core_tests r6_mgl_versions record tests/r6/mgl/versions`,
   review the diff, record the reason in versioning.md.
