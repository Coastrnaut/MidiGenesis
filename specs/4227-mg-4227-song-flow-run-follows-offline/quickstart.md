# Quickstart: MG-4227

From the slot root, after building mg_studio_tests and mg_core_tests (the stand-in program):

```text
cmake -P cmake/msvc_env.cmake -- cmake -DPOOL=test -DMAX_WAIT=3000 -P cmake/build_token.cmake -- ctest --preset agent-ninja-release -j 8 --timeout 900 -R "^(test_running_work_follows_offline|test_offline_stops_claude_code|test_verb_api_route_follows_limits)$"
```

Expected: all pass. With `MG_PLANT_4227_OVERRIDE_OPEN=1` set, test_running_work_follows_offline fails in
`offlineEndsHandedInRun` (the planted fault is caught).

Layer 2 (targets mg_studio_tests, mg_qt_tests, mg_core_tests, midigenesis_ws and the stand-in program): the same command with

```text
-R "^(test_offline_stops_claude_code|test_factory_ask|test_studio_chain_live_network|test_offline_switch_stops_sending|test_running_work_follows_offline|core.api_verb_route|test_claude_cli_usage_reader|core.factory_run|core.studio_provider_exit_table_contract|core.studio_provider_exit_table_runs|core.studio_provider_exit_table_census|cli.studio_critique.local_qwen|cli.studio_critique_s5a_loopback|governance.connection_sites)$"
```

Expected: all pass. With planted-4227-and-4279.patch applied, each switch set alone makes the cases named in tasks.md and converge.md fail.
