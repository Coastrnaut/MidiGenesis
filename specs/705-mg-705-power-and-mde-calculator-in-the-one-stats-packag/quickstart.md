# Quickstart: MG-705

1. `python -I tests/r6/stats/power_reference.py` prints the reference table; `--write` regenerates power_reference.json.
2. `python -I tests/r6/stats/test_power.py --evidence .autonomy/evidence/MG-705/power-selftest.json` → `r6_stats_power: OK`.
3. `ctest --preset agent-ninja-release -R r6_stats_power` → pass; `-N` count 1.
4. `python -I scripts/experiments/stats.py E05` prints an entry's sizing (offline, 0 USD).
5. Regression: `ctest -R r6_stats_parity`, `-R r6_runner`, `-R ^governance\.`.
