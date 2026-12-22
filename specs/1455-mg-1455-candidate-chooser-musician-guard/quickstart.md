# Quickstart: MG-1455
```
ctest --preset agent-ninja-release -R "^backlog\.cap_0134\.ac01_quarantine_failed_candidate_diagnost$|^core\.(approval_inbox|result_summaries|result_ingestion)$" -j 8 --timeout 900
```
Expected: the quarantined result is in the diagnostics list with the planted bars, not approvable; old-record fixture shows "no bar"; the existing inbox and summary tests pass unchanged.
