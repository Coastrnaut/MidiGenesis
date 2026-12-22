# Quickstart: MG-2481

Build `mg_core_tests`, then `ctest --preset agent-ninja-release -R "^(backlog\.r8_208\.|core\.workspace_candidate_promotion_standalone$)"`.
Expected: ac01 and ac02 pass; their planted variants pass only because the same oracle fails on the hash-only preview
and the all-candidate lineage; MG-388's test still passes.
