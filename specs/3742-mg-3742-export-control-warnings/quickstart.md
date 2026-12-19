# Quickstart: MG-3742

1. Build `midigenesis` (agent-ninja-release).
2. `ctest --preset agent-ninja-release -R "^cli\.chart_control_warnings$"`; it writes a planted chart with 20 dips after
   the last note of their pattern and checks: export prints `unplayed_controls=20` and exits 0 (AC-1); with
   `--strict-warnings` exit 5 and no file (AC-2); `chart lint` lists 20 `chart.control.outside` lines and exits 5, and
   its JSON is the same twice (AC-3); a clean chart exports the same bytes with and without `--strict-warnings`.
