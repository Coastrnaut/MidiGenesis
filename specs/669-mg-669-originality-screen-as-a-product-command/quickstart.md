# Quickstart: MG-669

1. Build Release (agent-ninja-release).
2. `midigenesis_ws studio screen --score tests/fixtures/r6_screen/song.mgl --references tests/fixtures/r6_screen/refs.json --json`
   -> exit 0, `result.outcome` `hit` (self and transposed sources overlap 1, unrelated source clear).
3. `ctest --preset agent-ninja-release -R "^(core\.r6_screen|cli\.r6_studio_screen|mcp\.r6_screen)"` -> 3 tests pass.
