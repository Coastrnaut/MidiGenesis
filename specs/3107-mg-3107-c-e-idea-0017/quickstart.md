# Quickstart: MG-3107

1. Build `mg_core_tests` (agent-ninja-release) through the build token.
2. `ctest --preset agent-ninja-release -R "^cli\.studio\.album_cue_cumulative$"`
3. Expected: 1 test passed, output `album_g146_check: OK cues`. Audio stays in the build tree's scratch folder.
