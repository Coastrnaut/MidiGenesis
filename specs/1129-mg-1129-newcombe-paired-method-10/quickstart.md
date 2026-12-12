# Quickstart: MG-1129 validation

From the slot root, through the test token (CLAUDE.md wrapper):

1. Build: `cmake --build --preset agent-ninja-release` (Release only).
2. `ctest --preset agent-ninja-release -R "r6_stats_effects|r6_stats_tost|r6_stats_parity|stats_methods|r8_stats_oracle_coverage|r7_stats_proportion"`
   - expected: all pass; the contract reports 33 ids.
3. `ctest --preset agent-ninja-release -R "^(governance|docs)\."` passes.
4. Manual check: `midigenesis_studio_core studio stats proportion --params '{"a":20,"b":12,"c":2,"d":16,"newcombe_method":10}' --json`
   -> risk_difference.interval about [0.0562, 0.3292]; without the option -> [0.0618, 0.3242].
5. Planted swap (local only, not committed): give the method-10 function plain phi; the effects test, the oracle
   contract and both parity tests fail.
