# Quickstart: MG-3028

1. Re-configure (new test source), build `mg_core_tests`, `mg_qt_tests`, `midigenesis_ws` and `midigenesis_ws_mcp` through the build token.
2. `ctest --preset agent-ninja-release -R "^backlog\.mg_3028\.|^backlog\.mg_1457\.|^cli\.compose_stop_|^backlog\.cap_0228\.ac02|^core\.full_song_standalone$"`: all pass.
3. By hand: `midigenesis_ws compose DIR --title Test`, press Ctrl+C once. The output has the lines of the
   [contract](contracts/cancel-stop.md), and the named draft opens in the studio with the finished parts.
