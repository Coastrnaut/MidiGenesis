# Quickstart: MG-2549

1. Build `mg_qt_tests` through the build token (see CLAUDE.md agent build line, `--target mg_qt_tests`).
2. `ctest --preset agent-ninja-release -R "^(backlog\.r8_276\.ac01|test_transport_release_tail|test_transport_state|test_transport_service)$"`
3. Expected: the song claimed, played from inside its tail, advanced by reading samples, then the instrument preview
   claims: the song's preempted entry has the player's position and `releaseTail` true; owner = preview at 0.
   See [contract](contracts/transport-cut-point.md).
