# Quickstart

1. Build `mg_core_tests`.
2. `ctest -R "^(mcp\.(chord_snap_candidate_gate|authoring)|core\.chord_aware_engines)$"`: all pass.
3. The new test prints the number of engines and the two chord-tone shares.
