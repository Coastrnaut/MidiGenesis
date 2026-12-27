# Quickstart: MG-1335

Prerequisite: an agent Release build (`agent-ninja-release`) with Qt.

1. `ctest --preset agent-ninja-release -R "^backlog\.cap_0049\.ac01_refuse_paid_run_wrong_dirty_build$"` → the three
   refusals with zero stand-in starts and an unchanged spend journal; the clean control starts.
2. `ctest --preset agent-ninja-release -R "^backlog\.cap_0049\.ac02_stop_driver_after_consecutive_zero_t$"` → the mock
   server sees 2 requests; cells 3-4 never start; 429 and plain 400 are not spend refusals.
3. Regression: `ctest -R "^(evidence\.run_preflight_selftest|backlog\.cap_0272\.ac03_run_from_freeze_record|core\.factory_run|cli\.factory_cli_route|test_resilience_http)$"`.
No step contacts a provider, reads a real key or spends.
