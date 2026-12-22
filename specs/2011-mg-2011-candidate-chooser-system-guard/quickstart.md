# Quickstart: MG-2011
```
ctest --preset agent-ninja-release -R "^backlog\.cap_0436\.ac01_refuse_promotion_disabled_rejected_o$|^core\.(candidate_rejection_standalone|candidate_branch_promotion_standalone|workspace_candidate_promotion_standalone)$" -j 8 --timeout 900
```
Expected: stage and accept refuse with ws.promote.rejected; keep as alternative still succeeds (MG-509), main token and branch records unchanged, record count unchanged; reinstated candidate promotes; existing promotion and rejection tests pass.
