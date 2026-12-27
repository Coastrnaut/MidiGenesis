# Quickstart: check MG-4462 (offline)

1. `ctest --preset windows-msvc-release -R "^(cli\.factory_hold_before_start|gui\.factory_run_page_hold)$"`.
2. Expected: a mark after cell 1 gives 1 start of 3; a mark during the program check gives 1 start; an unreadable state gives 1 start; no mark gives 3.
3. `cli.factory_auto_usage` and `cli.factory_cli_route` unchanged.
