# Quickstart: MG-1421 part 1

1. Build `mg_core_tests` and `midigenesis_ws` (agent-ninja-release) through the token.
2. `ctest --preset agent-ninja-release -R "^(cli\.studio\.album_arc_deciding_pair|cli\.r6_studio_album_arc|cli\.album_arc_recorded_rerun)$"`
3. Expected: all pass; `album_g146_check: OK deciding`; the MG-702 goldens unchanged.
