# Quickstart: MG-1201

1. Commands: `cmake -DMG_SIMULATE_HOST=windows -DGATE_ACTION=commands -P cmake/gate.cmake` shows the core-test-release
   line with `-R ^(core|unit|regression|policy|perf)\.`.
2. Full build checks (slot, through the test token):
   `ctest --preset agent-ninja-release -R "^governance\.(gate_core_step|r6_gate_workflow|test_audit)"` passes.
3. Planted cases: governance.gate_core_step_dropped_list_selftest prints `selftest: OK`.
4. Gate (lead): the run folder holds core-test-release-inventory.txt (632 names at base) and
   core-test-release-dropped.txt (446); core.gate_core_step_dropped_list passes in the core step.
