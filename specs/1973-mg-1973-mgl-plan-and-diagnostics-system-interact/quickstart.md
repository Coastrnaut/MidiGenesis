# Quickstart: MG-1973

Build `mg_core_tests` and `midigenesis` (agent-ninja-release, -j 5, build token), re-running the configure preset first (new source file).
Test: `ctest --preset agent-ninja-release -j 8 --timeout 900 -R "^(mgl\.transition_report|cli\.mgl_transitions_.*)$"`
Manual: `midigenesis mgl transitions tests/fixtures/mgl/mg1973` lists 6 songs, names none_a, none_b and muted_riser as having none, reports invalid as not checked, exits 0.
