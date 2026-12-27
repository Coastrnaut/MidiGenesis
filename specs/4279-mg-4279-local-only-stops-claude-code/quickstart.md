# Quickstart: MG-4279

Build `mg_studio_tests`, `mg_core_tests`, `mg_qt_tests` and the stand-in program, then:

```text
ctest --preset agent-ninja-release -R "^(test_local_only_stops_claude_code|test_local_offer_asks_first|test_offline_stops_claude_code|test_unchosen_network_mode|test_factory_ask|test_claude_cli_usage_reader|test_claude_cli_studio_route|core.factory_run|cli.factory_cli_route|cli.factory_auto_usage)$"
```

Expected: all pass. With planted-4227-and-4279.patch applied: `MG_PLANT_4279_OFFLINE_ONLY=1` or `MG_PLANT_4279_NO_BUTTON=1` makes
test_local_only_stops_claude_code fail, and `MG_PLANT_4279_MODE_NOT_ASKED=1` makes test_local_offer_asks_first fail.
No network and no real Claude Code are used.
