# Quickstart: MG-1038
1. Build `mg_core_tests` and `mg_oracle_smf` through the build token (agent-ninja-release, -j 8).
2. `ctest --preset agent-ninja-release -R "^(export\.smf_contract|oracle\.smf_contract)$"` through the test token.
3. Targeted: SMF and goldens tests (`-R "smf|midi|golden|regression"`) and `^(governance|docs)\.`; all unchanged.

## Results (slot-8, round8/mg-1037-1041-smf)

- `export.smf_contract`: passed, 22 checks, 5 planted wrong values rejected; `oracle.smf_contract` passed. The driver prints its rule (FR-001) first (T020).
- Combined targeted run of the group (MG-1038..1041 code at 15508e7e0, `ctest --preset agent-ninja-release -j 4 --timeout 900 -R "smf|midi|golden|regression|mgl|import|decompile|production|export|bundle|album|parity|drop_report|gate_reasons|studio|^(governance|docs|oracle|cli)\." -E journal_kill_points`, test token, below normal): 884 of 887 passed. The 3 failures are not from this group: `governance.r6_evidence_build_record` (EBR-007, known), `governance.r8_dispositions` (16 r8 governance tests of other Round 8 features missing from tests/governance/dispositions.json), `governance.r8_loc_census` (no class-table row for resources/*, 20 paths, including files this group did not touch).
