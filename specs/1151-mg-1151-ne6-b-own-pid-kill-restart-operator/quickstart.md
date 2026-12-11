# Quickstart: validating MG-1151

Prerequisites: Release build of the slot (agent-ninja-release), no quiet window active, MG-1150 merged on the group
branch. No key, no network; the mock adapter and transport spy are used throughout.

1. Platform cases: `ctest --preset agent-ninja-release -R "^core\.platform_(process_start_time|stop_recorded)$"`
   -> pass (see [contracts/ne6-restart.md](contracts/ne6-restart.md), platform seam).
2. Feature test: `ctest --preset agent-ninja-release -R "^ne6\.kill_restart_hold$" --timeout 900` -> pass; its log
   lists cases 1-16 each `ok` and `spy sends=0`.
3. Manual scan of a finished mock run: `mg_evidence ne6-operator-scan --run <run> --console <run>/console.txt
   --fields tests/fixtures/ne6/q-fields.txt` -> `0 hits`; copy `tests/fixtures/ne6/planted-q-operator.log` into
   `<run>/operator/` and rerun -> rc 1 with `planted-q-operator.log:<line>: Q3`.
4. Regression: `ctest -R "^(ne6\.reserve_last_2u|core\.util_run_bounded_.*|core\.budget_.*)$"` unchanged (SC-005).

Run every ctest through the test token (`cmake -P cmake/build_token.cmake -DPOOL=test -- ...`).
