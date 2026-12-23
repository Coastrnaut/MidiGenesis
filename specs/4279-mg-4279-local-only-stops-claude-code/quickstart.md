# Quickstart: MG-4279

Build `mg_studio_tests`, `mg_core_tests`, `mg_qt_tests` and the stand-in program, then:

```text
ctest --preset agent-ninja-release -R "^(test_local_only_stops_claude_code|test_offline_stops_claude_code|test_unchosen_network_mode|test_factory_ask|test_claude_cli_usage_reader|test_claude_cli_studio_route|core.factory_run|cli.factory_cli_route|cli.factory_auto_usage)$"
```

Expected: all pass. With planted-4279.patch applied and `MG_PLANT_4279_OFFLINE_ONLY=1` set, test_local_only_stops_claude_code fails.
No network and no real Claude Code are used.
