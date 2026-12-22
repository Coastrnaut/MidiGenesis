# MG-2216 planted fault

- Fault: ingestRoleResultJson (src/orchestration/result_ingestion.cpp) validated the claims but did not copy them into the result (`(void)claims;`).
- Build: mg_core_tests, rc 0 (one build with the other features' faults; independent tests).
- Result: core.mg2216_role_result_claims failed: "CHECK failed: ok.claims.size() == 2 (mg2216_claims_check.cpp:104)".
- Restored with `git checkout`; rebuilt before the final runs.
