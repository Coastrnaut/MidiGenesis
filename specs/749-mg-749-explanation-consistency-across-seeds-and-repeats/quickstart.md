# Quickstart: MG-749

1. Build `agent-ninja-release` (through the build token for agents).
2. `ctest --preset agent-ninja-release -R "^core\.r6_critique_consistency$"`: constructed pairs match fixtures.json;
   repeat identity holds; identical scores give 0 flips; a median-shift score pair keeps its unchanged slice.
3. `midigenesis_ws studio critique consistency --input tests/fixtures/r6/main/songs/main-01.mgl --seeds 1,2 --json`:
   exit 0, outcome measured, one pair; a second run gives identical stdout.
4. `ctest --preset agent-ninja-release -R "^(core\.r6_critique_consistency|cli\.r6_critique_consistency)$"` (2 tests).
