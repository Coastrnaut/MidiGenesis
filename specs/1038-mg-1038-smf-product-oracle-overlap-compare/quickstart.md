# Quickstart: MG-1038
1. Build `mg_core_tests` and `mg_oracle_smf` through the build token (agent-ninja-release, -j 8).
2. `ctest --preset agent-ninja-release -R "^(export\.smf_contract|oracle\.smf_contract)$"` through the test token.
3. Targeted: SMF and goldens tests (`-R "smf|midi|golden|regression"`) and `^(governance|docs)\.`; all unchanged.
