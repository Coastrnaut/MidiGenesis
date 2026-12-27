# Quickstart: check MG-4573 (offline)

1. Build Release; run `ctest --preset windows-msvc-release -R "^(cli\.factory_usage_headroom|core\.factory_usage_estimate|gui\.factory_run_page_usage_headroom)$"`.
2. Expected: at 93% five-hour, a 4-point estimate and limit 95, cell 3 is not started (0 attempt folders), the line names 93, 4, 95 and cell 3; at 85% cell 3 is sent.
3. Kill after the pause and run again: still 0 sends for cell 3.
4. `cli.factory_auto_usage` and `cli.factory_reset_wait` still pass (runs below the limit unchanged).
