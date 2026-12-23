# Quickstart: MG-4165

Build: `cmake -P cmake/msvc_env.cmake -- cmake -DSLOTS=6 -DMAX_WAIT=3000 -P cmake/build_token.cmake -- cmake --build
--preset agent-ninja-release -j 5 --target mg_studio_tests`

Run: `ctest --preset agent-ninja-release -R "^backlog\.mg4165\." --output-on-failure`

Expected: `ac01_local_route_offered` (3 candidates naming the local profile), `ac02_no_paid_route` (Claude stand-in 0
requests; failure shown, no switch), `ac03_reason_shown` (no model / no model id), `ac04_local_only` (loopback only).

Plant (scratch `slot7-plant-4165.patch`, `MG_PLANT_MG4165`): the binding offers a route only when Claude is chosen; ac01
and ac04 fail. Neighbours: `backlog.mg4048.`, `test_context_ai_actions`, `test_ai_connection`.
