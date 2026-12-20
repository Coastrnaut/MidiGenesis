# Quickstart: Factory status live send (MG-3772)

1. Build midigenesis and mg_core_tests (agent-ninja-release).
2. `ctest --preset agent-ninja-release -R "^cli\.factory_status_live$"`: planted folder, lock on another host with a
   fresh heartbeat: `sending (live)`, no rerun advice; lock removed: uncertain with `factory rerun --cell 1` (AC-1, AC-2).
3. `ctest --preset agent-ninja-release -R "^core\.factory_run$"`: a rerun on a live run is `factory.runner_busy` with
   0 sends; status, watch and attention with the Liveness seam (AC-3, AC-4).
