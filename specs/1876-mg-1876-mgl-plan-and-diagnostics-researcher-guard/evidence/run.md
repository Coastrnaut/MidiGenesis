# MG-1876 run evidence (slot 6, 2026-12-22, branch feat/r7-g049-mgl at e963a3f199)

Build: mg_evidence, midigenesis_ws, midigenesis_studio_core, mg_core_tests (agent-ninja-release, through the build token): clean.
Tests (agent-ninja-release, test token): governance.r6_experiment_design_guards, governance.r6_experiment_scaffold,
governance.r6_experiment_script_lint, governance.r6_test_honesty, governance.interface_index: passed.
Planted faults caught (experiment_design_guards.cmake): 8 planted designs (unvalidated method, method below its minimum,
identical arms, unregistered difference, design check failure, credential in the design, a changed design after freeze
giving freeze_mismatch, and the valid design passing). Shared files: tests/r6/operator/client/client.cmake,
tests/r6/end_user_paths/honesty-reasons.json, tests/gate_scope.cmake (MG_GATE_RUN_CHECKS entry).
