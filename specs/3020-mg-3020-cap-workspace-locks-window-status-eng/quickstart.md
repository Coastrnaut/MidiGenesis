# Quickstart: MG-3020

1. Build `mg_core_tests` through the build token (`--target mg_core_tests mg_qt_tests midigenesis_ws midigenesis_ws_mcp`).
2. `ctest --preset agent-ninja-release -R "^backlog\.mg_3020\.|^backlog\.mg_3028\.tool_limit$|^cli\.compose_stop_limit$|^core\.fullsong_records$"`: all pass (the old records test proves the old fields unchanged).
3. By hand: `midigenesis_ws compose DIR --title Test --time-limit 1`: the lines of the [contract](contracts/window-state.md).
