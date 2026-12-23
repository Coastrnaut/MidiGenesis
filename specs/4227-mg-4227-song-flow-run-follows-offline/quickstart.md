# Quickstart: MG-4227

From the slot root, after building mg_studio_tests and mg_core_tests (the stand-in program):

```text
cmake -P cmake/msvc_env.cmake -- cmake -DPOOL=test -DMAX_WAIT=3000 -P cmake/build_token.cmake -- ctest --preset agent-ninja-release -j 8 --timeout 900 -R "^(test_running_work_follows_offline|test_offline_stops_claude_code|test_verb_api_route_follows_limits)$"
```

Expected: all pass. With `MG_PLANT_4227_OVERRIDE_OPEN=1` set, test_running_work_follows_offline fails in
`offlineEndsHandedInRun` (the planted fault is caught). Layer 2 runs on its own branch after MG-2335 is merged.
