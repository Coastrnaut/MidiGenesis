# Quickstart: Audibility receipts (MG-3608)

Prerequisite: Release build (`agent-ninja-release` preset), which builds `mg_core_tests` and `midigenesis_studio_core`.

1. `ctest --preset agent-ninja-release -R "^(analysis\.audibility_|cli\.audibility$)"` → 7 analysis cases print
   `audibility_check <case>: OK`; `cli.audibility` prints `audibility: OK` (simulated render; REAPER not needed).
2. Live use (Music session; see "Running the probe in REAPER" in [contracts/audibility.md](contracts/audibility.md)):
   `studio audibility check CHILD --parent PARENT --setup S --receipts R --cells cells.json` → operator permit →
   `studio audibility plan` → REAPER script → `studio audibility receipt --root ROOT` → `studio audibility check` again.
3. SC-005: run `studio audibility receipt` over the four private calibration floor readings locally and confirm each is
   `unavailable`; report the result, commit nothing from them.
