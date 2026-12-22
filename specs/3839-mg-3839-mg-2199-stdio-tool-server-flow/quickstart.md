# Quickstart: W7-106 stdio tool server flow (MG-3839)

From the slot root, through the build and test tokens:

```text
cmake -P cmake/msvc_env.cmake -- cmake -DSLOTS=5 -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release -j 5 --target mg_qt_tests mg_core_tests midigenesis_ws_mcp
cmake -P cmake/msvc_env.cmake -- cmake -DPOOL=test -DSLOTS=3 -P cmake/build_token.cmake -- ctest --preset agent-ninja-release -j 8 --timeout 900 -R "^(mcp\.ws_stdio_flow|docs\.user_flows)$"
```

Expected: both pass. `mcp.ws_stdio_flow` runs the real flow, the faithful relay and the five planted modes; each planted
mode prints its caught step and reason (QDEBUG lines) and the test still passes because the failure was expected.

## Evidence

Run 2026-12-21, slot 6, Release Ninja build, test token: `mcp.ws_stdio_flow` passed in 38-40 s (realServerFlow,
faithfulRelay and the five planted rows: relay-empty=song.read and relay-error=song.propose caught as "wrong reply" at
their steps, eof caught as "reply timeout" at initialize, relay-hang caught as "exit timeout", relay-noise caught as
"extra stdout line"). In the same run the 40 `mcp.*` tests, `docs.user_flows` (19 rows, covered 14, open 5, 6 planted
copies refused), `governance.interface_index` (0 defects) and `governance.r6_test_honesty` passed.
