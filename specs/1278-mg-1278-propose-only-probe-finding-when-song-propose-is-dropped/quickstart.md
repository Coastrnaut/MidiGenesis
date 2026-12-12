# Quickstart: MG-1278

Check `.claude/worktrees/build-tokens/QUIET`, build through the build token, then test through `-DPOOL=test`:
`ctest --preset agent-ninja-release -R "^(core\.r6_propose_only_(probe|drop_propose)|cli\.r6_toolsafety_propose_only)$" --timeout 900`.
Expected: `r6_propose_only_probe: OK probe`, `OK drop-propose`, `OK cli`. Before the fix, `drop-propose` fails
(no finding for the planted role).
