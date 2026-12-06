# Quickstart: MG-717

1. Build Release (agent-ninja-release) after `cmake --preset windows-msvc-ninja`.
2. Regenerate (only for a deliberate change, then add a deviation entry):
   `build/windows-msvc-ninja/Release/mg_core_tests.exe r6_construct_levels_check --write tests/fixtures/r6/main/songs tests/r6/metamorphic/levels`
3. Check: `ctest --preset agent-ninja-release -R "^(core\.r6_construct_levels|core\.r6_construct_levels_labels|governance\.r6_construct_levels_frozen)$"` -> 3 tests pass.
4. Expected: every level-0 output equals its input; every label equals the recount; manifest sha256 equals frozen.json.
