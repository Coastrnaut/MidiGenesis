# Quickstart: MG-4858

Build `midigenesis_ws` and the test runners, then `ctest -R "cli_usage_reader|claude_cli_studio_route|cli_send_preview|factory_hold_before_start|factory_auto_usage|factory_ask|local_only_stops_claude_code|factory_reset_wait"`.
Expected: all pass. With each plant applied, the test named in tasks.md fails.
