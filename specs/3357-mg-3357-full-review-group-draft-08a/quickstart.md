# Quickstart: check MG-3357

1. Build mg_core_tests and midigenesis_ws.
2. `ctest -N -R "^(backlog\.cap_0228\.ac02_time_stop_keeps_last_section|core\.limit_stop|core\.stage_progress.*|cli\.ws_history.*|cli\.ws_compose.*)$"` (not empty), then the same regex.
3. Expected: `core.limit_stop` prints its OK line and both planted-fault lines; the MG-1631 test stays green.
