# Quickstart: checking MG-4409

Only the stand-in for Claude Code and the mock route; never the real `claude`, no provider.

1. Build `midigenesis midigenesis_ws mg_core_tests mg_qt_tests` in Release.
2. `ctest --preset agent-ninja-release -R "^(core\.factory_run|cli\.factory_rerun_uncertain|cli\.factory_rerun_stored|cli\.factory_ask|cli\.factory_held_files|cli\.factory_stop_key|core\.factory_ended_now|backlog\.cap_0087\.ac01|cli\.factory_status_live|cli\.factory_cli_route|cli\.factory_auto_usage|cli\.factory_reset_wait|cli\.factory_config_dir|test_factory_panel)$"`:
   all green.
3. By hand, in a planned mock folder: write `cells/001/attempt-1/record.json` with `{"schema":"mg.factory.attempt/1","state":"sending","cell":1,"attempt":1}`
   and `events.log` with the line `2027-01-15T08:00:00Z	start	1	1	sending	` (without it the start is refused because of a lost record).
   - `midigenesis factory rerun ... --cell 1` → exit 2, `factory.rerun_uncertain`, no `attempt-2`.
   - the same in `midigenesis_ws`, and with `--detach` → the same answer, no `runner.log`.
   - with `--pay-again` → one send, `attempt-2`, one `uncertain_accepted` line.
4. Planted faults: one build each, taken back afterwards; the table in [spec.md](spec.md) names the test that turns red. A fault that turns no test red, or another one, is a finding.
