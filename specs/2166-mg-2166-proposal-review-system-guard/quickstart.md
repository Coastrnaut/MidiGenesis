# Quickstart: Proposal guard (MG-2166)

Build Release through the build token, then from the slot root:

```
ctest --preset agent-ninja-release -R "^backlog\.cap_0532\." -j 8 --timeout 900
ctest --preset agent-ninja-release -R "result_ingestion|conflict_resolution|region_instruction|parallel_roles" -j 8 --timeout 900
```

Expected: the three ledger tests print `proposal_guard_check <mode>: OK`; the existing suites pass.
