# Quickstart: check MG-4573 (offline)

1. Build Release; run `ctest --preset windows-msvc-release -R "^(cli\.factory_usage_headroom|core\.factory_usage_estimate|gui\.factory_run_page_usage_headroom)$"`.
2. Expected: at 93% five-hour, a 4-point estimate and limit 95, cell 3 is not started (0 attempt folders), the line names 93, 4, 95 and cell 3; at 85% cell 3 is sent.
3. Kill after the pause and run again: still 0 sends for cell 3.
4. `cli.factory_auto_usage` and `cli.factory_reset_wait` still pass (runs below the limit unchanged).
5. (2026-12-25) Weekly 97% with a weekly rise of 4: cell 3 is sent (no weekly headroom check). 8 overlapping songs with a five-hour rise of 4 each give an estimate
   of 0.5 (`core.factory_usage_estimate`). With `--jobs 2`, a song that fits alone but not beside the going one waits for it (event `usage_wait_own`), then is sent.
