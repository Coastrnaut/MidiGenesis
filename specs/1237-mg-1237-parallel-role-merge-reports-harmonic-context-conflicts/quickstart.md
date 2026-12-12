# Quickstart: MG-1237

Build (slot root, through the build token):
`cmake -P cmake/msvc_env.cmake -- cmake -P cmake/build_token.cmake -- cmd //c "start /belownormal /wait /b cmake --build --preset agent-ninja-release & call exit %^errorlevel%"`

Run: `ctest --preset agent-ninja-release -R "core\.parallel_role(s_standalone|_context_stale)" --timeout 900` (test pool).

Expected: `context_stale_check: OK` with lines for ac1 (bars 5-8 named, both plan orders, 1/2/8 workers), the planted
failure (check off: both merge) and ac2 (no conflict for disjoint bars, drums, bass+melody).
