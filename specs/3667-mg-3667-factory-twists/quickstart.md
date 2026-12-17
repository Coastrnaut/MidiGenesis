# Quickstart: MG-3667

1. Build `midigenesis` and `mg_core_tests` (agent-ninja-release).
2. `ctest --preset agent-ninja-release -R "factory_twists"`: core golden (8 briefs, mod 4, map [none, a, b, c] → 6 twists, 2 none), seeded determinism, refusals; CLI sheet-file run.
3. Expected: both tests print `OK`; `core.factory_prompt` golden pins unchanged.
