# Quickstart: MG-2011
```
ctest --preset agent-ninja-release -R "^backlog\.cap_0436\.ac01_refuse_promotion_disabled_rejected_o$|^core\.(candidate_rejection_standalone|candidate_branch_promotion_standalone|workspace_candidate_promotion_standalone)$" -j 8 --timeout 900
```
Expected: three paths refuse with ws.promote.rejected, main token and branch records unchanged, record count unchanged; reinstated candidate promotes; existing promotion and rejection tests pass.
