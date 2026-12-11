# Quickstart: MG-1098

1. `ctest --preset agent-ninja-release -R "^governance\.r8_final_readiness$"` through the test token: expected
   `final_readiness_fixture: OK`.
2. On the X06 candidate: run modes lineage, integration, ci; collect signoff files from PM, QA and research and the
   owner's merge authorization; run handoff; run record.
3. Expected: `final readiness: decision=HOLD` until every area is complete and the owner authorization names the SHA;
   then `authorized: merge`. The merge itself stays a separate lead action.
