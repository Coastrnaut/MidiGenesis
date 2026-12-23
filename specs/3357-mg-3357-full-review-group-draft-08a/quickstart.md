# Quickstart: check MG-3357

1. Build mg_core_tests and midigenesis_ws.
2. `ctest -N -R "^(core\.limit_stop|cli\.ws_history_limit_stop|backlog\.cap_0228\.ac02_time_stop_keeps_last_section|backlog\.cx016_0216\.ac01_stage_progress_and_time|cli\.compose_locked|regress\..*)$"` (not empty), then the same regex.
3. Expected: `core.limit_stop` prints its OK line and both planted-fault lines; `cli.ws_history_limit_stop` passes; the
   MG-1631, stage-progress, compose and regression tests stay green.
