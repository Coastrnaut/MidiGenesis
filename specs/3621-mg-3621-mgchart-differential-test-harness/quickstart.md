# Quickstart: validate MG-3621

1. Build mg_core_tests, midigenesis, midigenesis_mcp and midigenesis_studio_core (agent-ninja-release, build token,
   below normal, -j 8). The test needs MG_EXPERIMENT_PYTHON configured (Windows).
2. `ctest --preset agent-ninja-release -R "^core\.differential_harness$"` -> `differential_test: OK`; the log shows
   `contracts: 50 cases, N through stdio, 0 new mismatches`, export, store and memory counts.
3. Replay one record: `python -I -B scripts/experiments/review/tests/differential_test.py --native ... --cli ...
   --export ... --mcp ... --fixtures tests/fixtures --out <dir> --replay <record.json>`.
