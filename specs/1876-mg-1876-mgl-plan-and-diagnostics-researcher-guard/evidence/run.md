# MG-1876 run evidence (slot 6, 2026-12-22, branch feat/r7-g049-mgl at e963a3f199)

Build: mg_evidence, midigenesis_ws, midigenesis_studio_core, mg_core_tests (agent-ninja-release, through the build token): clean.
Tests (agent-ninja-release, test token): governance.r6_experiment_design_guards, governance.r6_experiment_scaffold,
governance.r6_experiment_script_lint, governance.r6_test_honesty, governance.interface_index: passed.
Planted faults caught (experiment_design_guards.cmake): 8 of 8 planted designs refused (exit 7, no lock), each with
its own code: an ill-typed field, a method not in validated_methods.json, 8 clusters below cluster_bootstrap_ci's 12,
the cluster count not stated, arms differing in an unlisted field, two identical arms, a credential field (value never
echoed) and a duplicated arm id; a design edited after the seal is refused by the runner (freeze_mismatch). Shared files: tests/r6/operator/client/client.cmake,
tests/r6/end_user_paths/honesty-reasons.json, tests/gate_scope.cmake (MG_GATE_RUN_CHECKS entry).
